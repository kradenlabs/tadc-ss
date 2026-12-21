// Run after compiling both targets. Uses loopback only and no saved games.
const {spawn}=require('node:child_process');
const assert=require('node:assert/strict');
const path=require('node:path');
const os=require('node:os');
const {setTimeout:delay}=require('node:timers/promises');
const {once}=require('node:events');
const game=path.resolve(process.argv[2]||'../TADC - Sandbox.exe');
const open=process.argv.includes('--public');
const key=open?'public':'0123456789abcdef';
const proc=spawn(process.execPath,[path.join(process.argv[3]||'home-server','server.cjs')],{env:{...process.env,TADC_BIND:'127.0.0.1',TADC_CODE:key,PORT:'17346'},stdio:['ignore','pipe','inherit']});
const url='http://127.0.0.1:17346';
function post(resource,token,body){
 return fetch(url+'/v1/'+resource,{method:'POST',headers:token?{authorization:'Bearer '+token}:{},body});
}
function client(role){
 const child=spawn(game,['--server-'+role,...(open?['--public']:[])],{cwd:os.tmpdir(),windowsHide:true});
 return once(child,'exit').then(([code])=>code);
}
async function test(){
 await once(proc.stdout,'data');
 for(let i=0;i<50;i++){
  if((await fetch(url+'/health')).ok)break;
  await delay(50);
 }
 assert.equal((await fetch(url+'/health')).status,200);
 const status=await (await fetch(url+'/v1/status')).json();
 assert.equal(status.public,open);
 assert.equal((await post('play',null)).status,401);
 if(!open){
   assert.equal((await post('join','wrong')).status,403);
   assert.equal((await post('join',null)).status,403);
 }
 const a=await (await post('join',open?null:key)).text();
 const b=await (await post('join',open?null:key)).text();
 assert.equal(a[0],'1');assert.equal(b[0],'2');
 assert.equal((await post('join',key)).status,409);
 assert.equal((await post('play',a.slice(1),Buffer.alloc(2))).status,400);
 for(const t of [a,b])assert.equal((await post('leave',t.slice(1))).status,204);
 assert.equal((await post('play',a.slice(1))).status,401);
 console.log('Health, auth, capacity, invalid packets and leave passed');
 const first=client('one');
 await delay(800);
 const result=await Promise.all([first,client('two')]);
 console.log('Game clients',result);
 assert.deepEqual(result,[0,0]);
 await delay(200);
 const resumed=await (await post('join',key)).text();
 assert.equal(resumed[0],'1');
 const input=Buffer.alloc(112);input.writeUInt32LE(0x54414403);input.writeInt32LE(-1,4);input.writeInt32LE(-1,68);
 await delay(300);
 const frame=Buffer.from(await (await post('play',resumed.slice(1),input)).arrayBuffer());
 assert.equal(frame.readInt32LE(417),1);
 console.log('World still contains the shared prop after both players left');
}
test().catch(e=>{console.error(e);process.exitCode=1;}).finally(()=>proc.kill());
