'use strict';
const {createHash, randomBytes, timingSafeEqual} = require('node:crypto');
const fs = require('node:fs');
const path = require('node:path');
const hash = value => createHash('sha256').update(value,'utf8').digest();
const lifetime = 30 * 60 * 1000;

module.exports = function createAdmin({slots,isPublic,interval,pauseEmpty}) {
  const password = process.env.TADC_AP;
  const expected = password && password.trim() ? hash(password) : null;
  const sessions = new Map();
  const players = new WeakMap();
  const failures = [];
  let locked = false;
  const html = fs.readFileSync(path.join(__dirname,'admin.html'));
  const script = fs.readFileSync(path.join(__dirname,'admin.js'));
  function playerInfo(slot,index) {
    if(!slot) return null;
    if(!players.has(slot)) players.set(slot,randomBytes(12).toString('hex'));
    const area = slot.input?.readInt32LE(64);
    const ride = slot.input?.readInt32LE(4);
    const location = !slot.input ? 'Connecting' :
      ['Swan boat','Sky wheel','Carousel','Coaster'][ride] ||
      (area===0?'Circus grounds':area===1?'Hallway':'Bedroom');
    return {id:players.get(slot),slot:index,location};
  }
  function handle(req,res,healthy) {
    const url = req.url.split('?')[0];
    if(url!=='/' && !url.startsWith('/admin/'))return false;
    const send = (status,body={},type='application/json') => {
      res.writeHead(status,{'Content-Type':type+'; charset=utf-8'});
      res.end(Buffer.isBuffer(body)?body:JSON.stringify(body));
      return true;
    };
    res.setHeader('Content-Security-Policy',"default-src 'none'; script-src 'self'; style-src 'unsafe-inline'; connect-src 'self'; img-src data:; base-uri 'none'; form-action 'none'; frame-ancestors 'none'");
    res.setHeader('Referrer-Policy','no-referrer');
    res.setHeader('X-Content-Type-Options','nosniff');
    res.setHeader('X-Frame-Options','DENY');
    if(req.method==='GET'||req.method==='HEAD'){
      if(url==='/')return send(200,html,'text/html');
      if(url==='/admin/app.js')return send(200,script,'text/javascript');
      if(url==='/admin/config')return send(200,{enabled:!!expected});
    }
    if(!expected)return send(503);
    // No cookies or credentials in URLs. Only same-origin JSON requests.
    if(req.method!=='POST'||req.headers['content-type']!=='application/json'||
       req.headers['x-tadc-admin']!=='1'||(req.headers['sec-fetch-site']&&req.headers['sec-fetch-site']!=='same-origin'))
      return send(403);
    const length = Number(req.headers['content-length']);
    if(!Number.isInteger(length)||length<2||length>4096)return send(413);
    const parts=[];
    req.on('data',chunk=>parts.push(chunk));
    req.on('end',()=>{
      let body;
      try {body=JSON.parse(Buffer.concat(parts).toString('utf8'));}catch{return send(400);}
      if(!body||typeof body!=='object')return send(400);
      const now=Date.now();
      for(const [token,end] of sessions)if(now>=end)sessions.delete(token);
      if(url==='/admin/login'){
        while(failures.length&&now-failures[0]>=60000)failures.shift();
        if(failures.length>=10)return send(429);
        if(typeof body.password!=='string'||!timingSafeEqual(hash(body.password),expected)){
          failures.push(now);
          return send(401);
        }
        if(sessions.size>=16)sessions.delete(sessions.keys().next().value);
        const token=randomBytes(32).toString('hex');
        sessions.set(token,now+lifetime);
        return send(200,{token});
      }
      const token=req.headers.authorization?.match(/^Bearer ([a-f0-9]{64})$/)?.[1];
      if(!token||!sessions.has(token))return send(401);
      switch(url){
        case '/admin/logout': sessions.delete(token);return send(200);
        case '/admin/lock':
          if(typeof body.locked!=='boolean')return send(400);
          locked=body.locked;
          break;
        case '/admin/kick': {
          const i=slots.findIndex(slot=>slot&&players.has(slot)&&players.get(slot)===body.id);
          if(i<0)return send(409);
          slots[i]=null;
          break;
        }
        case '/admin/state': break;
        default:return send(404);
      }
      send(200,{healthy,locked,public:isPublic,rate:1000/interval,uptime:Math.floor(process.uptime()),
        idle:pauseEmpty&&!slots.some(Boolean),players:slots.map(playerInfo)});
    });
    return true;
  }
  return {handle,get locked(){return locked;}};
};
