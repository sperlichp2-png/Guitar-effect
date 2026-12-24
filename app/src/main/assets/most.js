'use strict';
// Stránka otevřená na druhém telefonu nebo tabletu: místo mostu do Androidu mluví přes síť s telefonem u kytary.
// Zvuk se tu nepočítá. Volání, která na dálku nejdou, jen řeknou proč. DST vkládá telefon u kytary.
const DL={ws:null,on:false,st:'{"busy":true}',hz:0,q:[],
 send(m){const s=JSON.stringify(m);if(this.on)this.ws.send(s)},
 open(){const w=this.ws=new WebSocket(`ws://${location.host}/ws?k=${DST.k}`);w.onopen=()=>{this.on=true;this.t0=Date.now();if(this.up)this.up(true)};
  w.onmessage=e=>{this.seen=Date.now();const m=JSON.parse(e.data);if(m.t==='st'){this.st=m.s;this.hz=m.h||0;return}if(this.msg)this.msg(m);else this.q.push(m)};
  w.onclose=()=>{const was=this.on;this.on=false;this.st='{"on":0}';if(this.up)this.up(false,was);setTimeout(()=>this.open(),1200)}}};
setInterval(()=>{if(DL.on){DL.ws.send('p');if(DL.seen&&Date.now()-DL.seen>9000)DL.ws.close()}},3000);
{let mu=false;const mem=DST.p,nope=()=>window.toast?toast('Tohle jde jen na telefonu u kytary.'):0,cmd=f=>(...a)=>{DL.send({t:'cmd',f,a})},none=()=>{},no=new Set(['pickGear','pickTrack','pickJson','saveFile','shareText','web','remove','download','auth','http','recStart','recStop','openRec','recToTrack','midiBluetooth','dnd','latencyTest','measure','band','ytOpen','lesson','updGet','updInstall']);
 const M={load:k=>mem[k]||'',save:(k,v)=>{mem[k]=v},status:()=>DL.st,pitch:()=>DL.hz,devices:()=>DST.d,version:()=>DST.v,midiList:()=>DST.m||'',askMic:()=>true,start:()=>'',tick:()=>navigator.vibrate&&navigator.vibrate(8),
  asset:n=>{const x=new XMLHttpRequest();x.open('GET',n,false);x.send();return x.status===200?x.responseText:''},global:(i,v)=>{if(i===4&&!!v!==mu){mu=!!v;DL.send({t:'cmd',f:'mute',a:[v]})}},loop:cmd('loop'),loopVol:cmd('loopVol'),link:u=>window.open(u,'_blank','noopener'),updReady:()=>false,shared:()=>'',lessonHits:()=>'',trackBands:()=>'',pkce:()=>''};
 window.A=new Proxy(M,{get:(t,k)=>t[k]||(no.has(k)?nope:none)})}
DL.open();
