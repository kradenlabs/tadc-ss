'use strict';
const el=id=>document.getElementById(id);
el('address').textContent=location.host;
let token='',locked=false,busy=false,roster='';
function showLogin(){
  token='';roster='';
  el('gate').hidden=false;
  el('dashboard').hidden=true;
  el('players').replaceChildren();
  el('password').value='';
}
function display(data){
  el('gate').hidden=true;
  el('dashboard').hidden=false;
  el('health').textContent=!data.healthy?'Starting':data.idle?'Idle':'Online';
  el('health').dataset.warn=String(!data.healthy);
  el('count').textContent=data.players.filter(Boolean).length+' / '+data.players.length;
  el('access').textContent=data.public?'Public':'Private';
  el('rate').textContent=data.rate+' Hz';
  const mins=Math.floor(data.uptime/60);
  el('uptime').textContent=mins>=60?Math.floor(mins/60)+'h '+mins%60+'m':mins+'m '+data.uptime%60+'s';
  locked=data.locked;
  el('lock').textContent=locked?'Allow joins':'Pause joins';
  el('admission').textContent=locked?'New joins paused':'Accepting players';
  el('sync').textContent='Updated '+new Date().toLocaleTimeString();
  const key=JSON.stringify(data.players);
  if(key===roster)return;
  roster=key;
  el('players').replaceChildren();
  data.players.forEach((player,i)=>{
    const row=document.createElement('div'),info=document.createElement('div');
    row.className='slot row';
    const name=document.createElement('strong'),detail=document.createElement('span');
    name.textContent=i?'Jax':'Pomni';
    detail.textContent=player?player.location:'Empty slot';
    info.append(name,detail);row.append(info);
    if(player){
      const button=document.createElement('button');
      button.textContent='Disconnect';
      button.setAttribute('aria-label','Disconnect '+name.textContent);
      button.onclick=()=>{
        if(confirm('Disconnect '+name.textContent+' from the game?'))request('kick',{id:player.id});
      };
      row.append(button);
    }
    el('players').append(row);
  });
}
async function request(action,body={}){
  if(busy)return;
  busy=true;
  const headers={'Content-Type':'application/json','X-TADC-Admin':'1'};
  if(token)headers.Authorization='Bearer '+token;
  try{
    const r=await fetch('/admin/'+action,{method:'POST',headers,body:JSON.stringify(body),signal:AbortSignal.timeout(8000)});
    if(r.status===401){showLogin();throw Error(action==='login'?'Incorrect admin password.':'Session expired. Sign in again.');}
    if(r.status===429)throw Error('Too many attempts. Try again in one minute.');
    if(r.status===409)throw Error('That player has already left.');
    if(!r.ok)throw Error('Request failed. Refresh the page and try again.');
    const data=await r.json();
    el('message').textContent='';
    if(action==='logout')showLogin();
    else if(action==='login'){
      token=data.token;busy=false;return request('state');
    }else display(data);
  }catch(e){
    if(action==='logout')showLogin();
    el('message').textContent=e.name==='Error'?e.message:'Server unavailable. Check your connection.';
  }finally{busy=false;}
}
el('login').onsubmit=e=>{
  e.preventDefault();
  const password=el('password').value;
  el('password').value='';
  request('login',{password});
};
el('lock').onclick=()=>request('lock',{locked:!locked});
el('logout').onclick=()=>request('logout');
setInterval(()=>{if(token&&!document.hidden)request('state');},3000);
fetch('/admin/config').then(r=>r.json()).then(({enabled})=>{
  el('login').hidden=!enabled;
  el('disabled').hidden=enabled;
  el('submit').disabled=!enabled;
}).catch(()=>{el('message').textContent='Unable to reach the server. Refresh to retry.';});
