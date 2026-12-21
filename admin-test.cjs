'use strict';
const {spawn}=require('node:child_process');
const {once}=require('node:events');
const {randomBytes}=require('node:crypto');
const {setTimeout:wait}=require('node:timers/promises');
const assert=require('node:assert/strict');
const profile=process.argv[2]||'home-server';
const port=17349;
const base='http://127.0.0.1:'+port;
async function test(key,ap){
 const proc=spawn(process.execPath,[profile+'/server.cjs'],{env:{...process.env,TADC_AP:ap,TADC_CODE:key,TADC_BIND:'127.0.0.1',PORT:String(port)},stdio:['ignore','pipe','inherit']});
 const admin=(route,data={},token='')=>fetch(base+'/admin/'+route,{method:'POST',headers:{'X-TADC-Admin':'1','content-type':'application/json',authorization:'Bearer '+token},body:JSON.stringify(data)});
 const game=(route,token)=>fetch(base+'/v1/'+route,{method:'POST',headers:{authorization:'Bearer '+token}});
 try{
  await Promise.race([once(proc.stdout,'data'),once(proc,'exit').then(()=>{throw Error('Server startup failed');})]);
  for(let n=0;n<30;n++){if((await fetch(base+'/health')).ok)break;await wait(100);}
  const html=await (await fetch(base+'/')).text();
  assert.match(html,/Server admin/);
  assert.equal((await fetch(base+'/admin/app.js')).status,200);
  assert.equal((await (await fetch(base+'/admin/config')).json()).enabled,!!ap);
  assert.equal((await admin('state')).status,ap?401:503);
  if(!ap){assert.equal((await admin('login',{password:''})).status,503);return;}
  assert(!html.includes(ap));
  assert.equal((await admin('login',{password:key})).status,401);
  const token=(await (await admin('login',{password:ap})).json()).token;
  assert(token);
  assert.equal((await game('play',token)).status,401);
  const player=(await (await game('join',key)).text()).slice(1);
  assert.equal(player.length,32);
  assert.equal((await admin('state',{},player)).status,401);
  const data=await (await admin('lock',{locked:true},token)).json();
  assert(data.locked&&data.players[0]);
  assert(!JSON.stringify(data).includes(player));
  assert.equal((await game('join',key)).status,409);
  const id=data.players[0].id;
  assert.equal((await admin('kick',{id},token)).status,200);
  assert.equal((await game('leave',player)).status,401);
  assert.equal((await admin('lock',{locked:false},token)).status,200);
  assert.equal((await game('join',key)).status,200);
  assert.equal((await admin('kick',{id},token)).status,409);
  assert.equal((await admin('logout',{},token)).status,200);
  assert.equal((await admin('state',{},token)).status,401);
  for(let i=0;i<9;i++)assert.equal((await admin('login',{password:'wrong'})).status,401);
  assert.equal((await admin('login',{password:'wrong'})).status,429);
 }finally{if(proc.exitCode===null){proc.kill();await once(proc,'exit');}}
}
(async()=>{
 await test('public','');
 await test('public',randomBytes(18).toString('hex'));
 await test(randomBytes(8).toString('hex'),'Mixed case & '+randomBytes(12).toString('hex'));
 console.log(profile+' admin checks passed');
})().catch(e=>{console.error(e);process.exitCode=1;});
