// Single-world gateway. No npm dependencies. The C++ child owns game state.
'use strict';
const http = require('node:http');
const { randomBytes, timingSafeEqual } = require('node:crypto');
const { spawn } = require('node:child_process');
const path = require('node:path');
module.exports = function serve({folder, interval, pauseEmpty}) {
  const port = Number(process.env.PORT || 10000);
  const bind = process.env.TADC_BIND || '127.0.0.1';
  const code = (process.env.TADC_CODE || randomBytes(8).toString('hex')).toLowerCase();
  const isPublic = code === 'public';
  if (!isPublic && !/^[a-f0-9]{16}$/.test(code)) throw Error('Use public or 16 hex digits for TADC_CODE');
  if (process.env.RENDER && !process.env.TADC_CODE) throw Error('Configure TADC_CODE in Render');
  const inputSize = 112, frameSize = 5800;
  const slots = [null, null];
  const admin=require('./admin.cjs')({slots,isPublic,interval,pauseEmpty});
  const exe = process.platform === 'win32' ? 'tadc-world.exe' : 'tadc-world';
  const childEnv={...process.env};delete childEnv.TADC_AP;delete childEnv.TADC_CODE;
  const world = spawn(path.join(folder,exe), [String(interval)], {env:childEnv,stdio:['pipe','pipe','inherit']});
  world.on('error', e => { console.error(e.message); process.exit(1); });
  world.on('exit', () => process.exit(1));
  world.stdin.on('error', () => process.exit(1));
  process.on('exit', () => world.kill());
  let output = Buffer.alloc(0), lastFrame = 0, waiting = false;
  // Schedule against a monotonic clock. Recover from short scheduling delays
  // without queuing snapshots behind a slow simulation or replaying long sleeps.
  let idle=false, timer, deadline=performance.now();
  function tick(){
    const now = Date.now();
    for (let i=0;i<2;i++) if (slots[i] && now-slots[i].seen>10000) slots[i]=null;
    // Send a final empty tick to clear departed players before going idle.
    const empty = !slots[0] && !slots[1];
    if (pauseEmpty && empty && idle) return;
    idle = empty;
    waiting = true;
    deadline = Math.max(deadline+interval,performance.now()-200);
    const data = Buffer.alloc(2*inputSize);
    slots.forEach((s,i) => s?.input?.copy(data,i*inputSize));
    world.stdin.write(data);
  }
  world.stdout.on('data', chunk => {
    output = Buffer.concat([output,chunk]);
    if (output.length < frameSize*2) return;
    for (let i=0;i<2;i++){
      const frame = output.subarray(i*frameSize,(i+1)*frameSize);
      const size = frame.readInt32LE(5220) ? 5224 + 32*frame.readInt32LE(5220) : 420 + 24*frame.readInt32LE(416);
      if (!slots[i]) continue;
      const packet = Buffer.allocUnsafe(size+1);
      packet[0] = slots[1-i]?.input ? 1 : 0;
      frame.copy(packet,1,0,size);
      slots[i].frame = packet;
    }
    output = Buffer.alloc(0);
    waiting = false;
    lastFrame = Date.now();
    if(!pauseEmpty || !idle || slots.some(Boolean))
      timer=setTimeout(tick,Math.max(0,deadline-performance.now()));
  });
  tick();
  const same = (a,b) => a.length===b.length && timingSafeEqual(Buffer.from(a,'latin1'),Buffer.from(b,'latin1'));
  const server = http.createServer({requestTimeout:10000,headersTimeout:8000},(req,res)=>{
    res.setHeader('Cache-Control','no-store');
    const send = (status,body='') => {res.writeHead(status);res.end(body);};
    const healthy = lastFrame>0 && ((pauseEmpty && idle && !waiting) || Date.now()-lastFrame<3000);
    if(admin.handle(req,res,healthy))return;
    if(req.method==='GET' && req.url==='/health')return send(healthy?200:503,healthy?'ok':'starting');
    if(req.method==='GET' && req.url==='/v1/status'){
      res.setHeader('Content-Type','application/json');
      return send(healthy?200:503,JSON.stringify({public:isPublic,locked:admin.locked,players:slots.filter(Boolean).length,capacity:slots.length}));
    }
    if(req.method!=='POST'||req.headers.origin||req.headers['transfer-encoding'])return send(400);
    if(!healthy)return send(503);
    const auth=req.headers.authorization||'';
    if(req.url==='/v1/join'){
      if(!isPublic && !same(auth,'Bearer '+code))return send(403);
      if(admin.locked)return send(409);
      if(idle)lastFrame=Date.now();
      const i=slots.indexOf(null);
      if(i<0)return send(409);
      const token=randomBytes(16).toString('hex');
      slots[i]={token,seen:Date.now()};
      if(pauseEmpty && idle && !waiting){
        clearTimeout(timer);
        deadline=performance.now();
        tick();
      }
      return send(200,String(i+1)+token);
    }
    const i=slots.findIndex(s=>s&&same(auth,'Bearer '+s.token));
    if(i<0)return send(401);
    const s=slots[i];
    if(req.url==='/v1/leave'){slots[i]=null;return send(204);}
    if(req.url!=='/v1/play'||Number(req.headers['content-length'])!==inputSize)return send(400);
    let data=Buffer.alloc(0);
    req.on('data',c=>{data=Buffer.concat([data,c]);});
    req.on('end',()=>{
      if(slots[i]!==s)return send(401);
      if(data.length!==inputSize||data.readUInt32LE()!==0x54414403)return send(400);
      s.seen=Date.now();s.input=data;
      if(!s.frame)return send(204);
      send(200,s.frame);
    });
  });
  server.maxConnections=64;
  server.setTimeout(15000,s=>s.destroy());
  server.listen(port,bind,()=>{
    console.log('TADC Sandbox on '+bind+':'+port+' | '+(1000/interval)+' Hz | '+(pauseEmpty?'pause when empty':'always running'));
    if(isPublic)console.log('PUBLIC - anyone with the address can join and build.');
    else if(!process.env.TADC_CODE)console.log('Private join code: '+code);
  });
  function shutdown(){clearTimeout(timer);server.close();process.exit(0);}
  process.on('SIGTERM',shutdown);
  process.on('SIGINT',shutdown);
};
