// Exercise a real server without a graphical game client.
'use strict';
const assert = require('node:assert/strict');
const {spawn} = require('node:child_process');
const {randomBytes} = require('node:crypto');
const {setTimeout: wait} = require('node:timers/promises');
const profile = process.argv[2];
assert(['render','home-server'].includes(profile));
const code=randomBytes(8).toString('hex');
const child=spawn(process.execPath,[profile+'/server.cjs'],{
  env:{...process.env,TADC_BIND:'127.0.0.1',TADC_CODE:code,PORT:'17347'},
  stdio:['ignore','pipe','inherit']
});
const url='http://127.0.0.1:17347';
function post(route,key,body){
  return fetch(url+'/v1/'+route,{method:'POST',headers:{authorization:'Bearer '+key},body});
}
async function join(){
  const r=await post('join',code);
  assert.equal(r.status,200);
  return (await r.text()).slice(1);
}
async function clock(key,ride){
  const data=Buffer.alloc(112);
  data.writeUInt32LE(0x54414403);
  data.writeInt32LE(ride,4);
  data.writeInt32LE(-1,68);
  for(let i=0;i<40;i++){
    const r=await post('play',key,data);
    if(r.status===204){await wait(50);continue;}
    assert.equal(r.status,200);
    const f=Buffer.from(await r.arrayBuffer());
    assert.equal(f.readUInt32LE(1),0x54414403);
    return f.readFloatLE(9)*23;
  }
  throw Error('Timed out waiting for a world snapshot');
}
async function test(){
  await new Promise((resolve,reject)=>{
    child.stdout.once('data',resolve);
    child.once('exit',()=>reject(Error('Startup failed')));
  });
  await wait(3500);
  assert.equal((await fetch(url+'/health')).status,200);
  assert.equal((await post('join','invalid')).status,403);
  const key=await join();
  await clock(key,0);
  await wait(500);
  const before=await clock(key,0);
  assert(before>0);
  assert.equal((await post('leave',key)).status,204);
  await wait(3500);
  assert.equal((await fetch(url+'/health')).status,200);
  const rejoined=await join();
  const delta=(await clock(rejoined,-1))-before;
  console.log(profile,'ride seconds elapsed while empty:',delta.toFixed(2));
  if(profile==='render')assert(delta<0.4);
  else assert(delta>0.6);
}
test().catch(e=>{console.error(e);process.exitCode=1;}).finally(()=>child.kill());
