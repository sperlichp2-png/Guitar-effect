'use strict';
// Vlastní pedál: několik efektů za sebou v jedné krabičce s vybranými knoflíky. Pro zbytek appky je to další druh bloku (FX['my:…']),
// do zvukového jádra se rozepíše na jednotlivé efekty (fx.js: inner).
// Uložení v nastavení „ped“: {id,n,c,fx:[{t,a,v}],kn:[{id,n,m:[[efekt,parametr,obráceně]]}]}
const PEDMAX=8,PEDC=['#2f7f86','#8a241b','#c7842b','#3f8f6b','#4b6f8f','#9a4fa3','#5a4fa3','#b3262b','#6b7f3a','#23282a','#cfd2c9','#d9b21e'],PEDNO=['amp','dual','cab','rsp'],PCAP='ibanez-ts9';
// parametry na pedálu: jeden cíl si nechá své jednotky, víc cílů najednou se točí od 0 do 10
const kdef=(d,k)=>{const [i,j]=k.m[0],p=FX[d.fx[i].t].p[j],v=d.fx[i].v[j];return p.o?O(k.id,k.n,v,p.o):k.m.length===1?K(k.id,k.n,v,p.a,p.b,p.f):K(k.id,k.n,(v-p.a)/(p.b-p.a))};
function pedReg(d,hide){const t='my:'+d.id,p=d.kn.map(k=>kdef(d,k)),names=d.fx.map(f=>f.t==='drv'?VOICES[f.v[0]]:FX[f.t].n),h={};
 for(const k of d.kn)h[k.id]=k.m.map(([i,j])=>`${T(names[i])}: ${T(FX[d.fx[i].t].p[j].n)}`).join(' + ');
 const e=d.kn.findIndex(k=>k.m.length===1&&FX[d.fx[k.m[0][0]].t].exp===k.m[0][1]);
 FX[t]={n:d.n,g:hide?'':'Moje pedály',c:d.c,p,box:d,...(e>=0?{exp:e}:{})};HELP[t]=[names.map(x=>T(x)).join(' → '),h];RANK[t]=d.fx.length?RANK[d.fx[0].t]:3;return t}
// jen známé efekty a čísla v mezích; data můžou přijít ze sdíleného souboru
function pedOk(d,empty){if(!d||!Array.isArray(d.fx)||!Array.isArray(d.kn))return null;const fx=d.fx.filter(f=>f&&Object.hasOwn(FX,f.t)&&!FX[f.t].box&&!PEDNO.includes(f.t)&&Array.isArray(f.v)).slice(0,PEDMAX).map(f=>({t:f.t,a:FX[f.t].lib?String(f.a||PCAP).replace(/[|\n]/g,'').slice(0,120):'',v:FX[f.t].p.map((p,i)=>{const x=+f.v[i];return!Number.isFinite(x)?p.d:p.o?Math.min(p.o.length-1,Math.max(0,Math.round(x))):Math.min(p.b,Math.max(p.a,x))})}));if(!fx.length&&!empty||fx.length!==d.fx.length)return null;
 const kn=d.kn.slice(0,PEDMAX).map((k,x)=>({id:/^\w{1,16}$/.test(k.id)?k.id:'k'+x,n:String(k.n||'Knoflík').slice(0,24),m:(Array.isArray(k.m)?k.m:[]).filter(m=>fx[m[0]]&&FX[fx[m[0]].t].p[m[1]]).slice(0,8).map(m=>[+m[0],+m[1],m[2]?1:0])})).filter(k=>k.m.length);
 return{id:/^\w{1,24}$/.test(d.id)?d.id:'p'+Date.now(),n:String(d.n||'Můj pedál').slice(0,30),c:/^#[0-9a-f]{6}$/i.test(d.c)?d.c:PEDC[0],fx,kn}}
let ped=[];const pedLoad=l=>{ped=(Array.isArray(l)?l:[]).map(pedOk).filter(Boolean);for(const t in FX)if(FX[t].box&&!ped.some(d=>'my:'+d.id===t))FX[t].g='';ped.forEach(d=>pedReg(d))};
// Po úpravě pedálu dostanou všechny jeho výskyty nové knoflíky; stejný knoflík si nechá polohu.
function pedMap(t,old,nd,blocks){const p=FX[t].p;for(const b of blocks)if(b.t===t||b.my===t){const o=b.v;b.v=nd.kn.map((k,i)=>{const j=old.kn.findIndex(x=>x.id===k.id&&(x.m.length>1)===(k.m.length>1)&&JSON.stringify(x.m[0])===JSON.stringify(k.m[0]));const x=j<0?p[i].d:o[j];return x===undefined?p[i].d:x})}}
// totéž pro celý stav zvuku i s jeho variantami
const pedMapAll=(c,t,o,d,skip)=>{const ids=c.r.filter(b=>b.t===t).map(b=>b.id);if(!skip)pedMap(t,o,d,c.r);for(const s of c.sc||[])if(s)for(const q of s.r)if(ids.includes(q.id)){q.my=t;pedMap(t,o,d,[q]);delete q.my}return ids.length};
// Pedály, které právě hrají, i rozdělané v dílně. Druhé zařízení je potřebuje znát dřív než zvuk, který je používá (dalka.js).
const pedUsed=()=>{const o={};for(const b of cur.r)if(FX[b.t]&&FX[b.t].box)o[b.t]=FX[b.t].box;return Object.values(o)};
function pedSync(l){let c=0;if(Array.isArray(l))for(let d of l.slice(0,20)){d=pedOk(d,1);if(!d)continue;const f=FX['my:'+d.id];if(f&&JSON.stringify(f.box)===JSON.stringify(d))continue;pedReg(d,!ped.some(x=>x.id===d.id));if(wks&&wks.d.id===d.id)wks.d=d;c=1}return c}
// Rozepsání na samostatné efekty, třeba když se pedál maže a zvuky ho používají
const pedSplit=(b,uid)=>inner(b).map(x=>({...x,id:uid()}));
const TPL=[
 ['Prázdný','Začneš od nuly.',null],
 ['Nebeské echo','Tečkovaná ozvěna do shimmeru, jako The Edge.',{c:'#2f7f86',fx:[['comp',{sus:.35}],['dly',{time:375,fb:.4,mix:.45,mode:1,mod:.3}],['rev',{type:4,mix:.25,dec:.45}]],kn:[['Čas',[[1,0]]],['Opakování',[[1,1]]],['Ozvěna',[[1,2]]],['Nebe',[[2,3],[2,1]]]]}],
 ['Sólo na jedno šlápnutí','Boost, ozvěna a prostor. Zapneš a jsi vepředu.',{c:'#c7842b',fx:[['drv',{voice:4,gain:.35,lev:.72}],['dly',{time:420,fb:.3,mix:.25}],['rev',{type:2,mix:.18}]],kn:[['Síla',[[0,3]]],['Drive',[[0,1]]],['Prostor',[[1,2],[2,3]]]]}],
 ['Funky filtr','Automatické kvákadlo se sevřenou dynamikou.',{c:'#6b7f3a',fx:[['comp',{sus:.6}],['wah',{mode:1,sens:.6,q:.5}],['pha',{rate:.2,mix:.4}]],kn:[['Sevření',[[0,0]]],['Citlivost',[[1,2]]],['Kvákání',[[1,3]]],['Točení',[[2,4]]]]}],
 ['Vesmír','Oktáva nahoru, chorus a nekonečný prostor.',{c:'#5a4fa3',fx:[['oct',{d1:.2,up:.6,dry:.8}],['cho',{rate:.15,depth:.6,mix:.6}],['dly',{time:600,fb:.55,mix:.4,mode:3}],['rev',{type:4,dec:.7,mix:.45}]],kn:[['Oktáva',[[0,2]]],['Vlnění',[[1,1],[1,2]]],['Ozvěna',[[2,2]]],['Prostor',[[3,3],[3,1]]]]}],
 ['Rozbité rádio','Fuzz, málo bitů a úzké pásmo.',{c:'#d9b21e',fx:[['drv',{voice:9,gain:.7}],['lof',{bits:.55,rate:.45,mix:.8}],['eq',{b0:-15,b1:-12,b2:-6,b4:4,b5:5,b8:-10,b9:-15}]],kn:[['Fuzz',[[0,1]]],['Rozpad',[[1,0],[1,1]]],['Podíl',[[1,2]]],['Hlasitost',[[0,3]]]]}]];
const tplDef=(n,o)=>{const d={id:'p'+Date.now().toString(36),n,c:o?o.c:PEDC[0],fx:(o?o.fx:[]).map(([t,v])=>({t,a:'',v:blk(t,v).v})),kn:(o?o.kn:[]).map(([n,m],i)=>({id:'k'+i,n:T(n),m:m.map(x=>[...x,0])}))};return d};
if(typeof module!=='undefined')module.exports={pedReg,pedOk,pedLoad,pedMap,pedSplit,tplDef,TPL,kdef};

// ---------- dílna ----------
let wks=null;                                            // {d: návrh, b: blok v řetězci, neu, before, od: původní podoba}
const shopOn=()=>wks&&$('#stv').classList.contains('on');
function pedNew(at){const B=[el('p','','Vyber začátek. Každý efekt i knoflík pak můžeš změnit.')];TPL.forEach(([n,s,o],i)=>B.push(card(n,s,()=>pedOpen(tplDef(i?T(n):T('Můj pedál'),o),at,1),0,i===1)));$('#pal').classList.remove('on');sheet('Postavit vlastní pedál',B)}
function pedOpen(d,at,neu){const before=cl(cur),was=dirty;let b;pedReg(d,neu);const t='my:'+d.id;if(neu){if(cur.r.length>=20)return toast('Do řetězce se vejde 20 bloků.');b=blk(t);const i=at??place(t);putIn(b,i);sel=i}else b=cur.r[at];wks={d:cl(d),b,neu,before,was,od:cl(d),open:0};send();shopDraw();$('#stv').classList.add('on');$('#stv .bd').scrollTop=0;if(!on)start()}
// každá změna v dílně je hned slyšet
function shopSet(f){const o=cl(wks.d);f(wks.d);const t=pedReg(wks.d,wks.neu);pedMap(t,o,wks.d,cur.r);send();shopDraw()}
const shopName=()=>wks.d.fx.map(f=>f.t==='drv'?VOICES[f.v[0]]:f.t==='cap'?(cat[f.a]||{n:FX.cap.n}).n:FX[f.t].n);
function kname(d,i,j){const n=FX[d.fx[i].t].p[j].n;return d.kn.some(k=>k.n===T(n))?`${T(FX[d.fx[i].t].n)} ${T(n)}`.slice(0,24):T(n)}
function shopDraw(){const S=wks,d=S.d,B=$('#stv .bd'),y=B.scrollTop,N0=shopName();B.replaceChildren();
 const top=el('div','stp'),nm=el('button','as'),s=el('span');s.append(el('small','','Název'),d.n);s.lang='cs';nm.append(s,el('em','','Změnit'));nm.onclick=()=>ask('Název pedálu',d.n,n=>shopSet(d=>{d.n=n.slice(0,30)}));const sw=el('div','sws');for(const c of PEDC){const x=el('button',c===d.c?'on':'');x.style.background=c;x.setAttribute('aria-label',T('Barva')+' '+c);x.onclick=()=>shopSet(d=>{d.c=c});sw.append(x)}const r=el('div');r.append(nm,sw);top.append(tile({...S.b,on:1}),r);B.append(top);
 B.append(el('h3','','Efekty v pedálu'),el('p','',d.fx.length?'Zvuk jde shora dolů. Klepni na efekt a nastav ho. Hvězdičkou vyvedeš knoflík ven na pedál.':'Přidej první efekt.'));
 d.fx.forEach((f,i)=>{const F1=FX[f.t],op=S.open===i,w=el('div','stf'+(op?' on':'')),h=el('div','sth'),t=el('button','stt',N0[i]);t.setAttribute('aria-expanded',op);t.onclick=()=>{S.open=op?-1:i;shopDraw()};
  const mv=(q)=>shopSet(d=>{const[x]=d.fx.splice(i,1);d.fx.splice(i+q,0,x);for(const k of d.kn)for(const m of k.m)m[0]=m[0]===i?i+q:m[0]===i+q?i:m[0];S.open=S.open===i?i+q:S.open===i+q?i:S.open}),ab=(tx,l,fn,dis)=>{const b=el('button','stb',tx);b.setAttribute('aria-label',T(l)+' '+T(N0[i]));b.disabled=dis;b.onclick=fn;return b};
  h.append(t,ab('↑','Posunout výš',()=>mv(-1),!i),ab('↓','Posunout níž',()=>mv(1),i===d.fx.length-1),ab('×','Odebrat',()=>shopSet(d=>{d.fx.splice(i,1);d.kn=d.kn.map(k=>({...k,m:k.m.filter(m=>m[0]!==i).map(m=>[m[0]>i?m[0]-1:m[0],m[1],m[2]])})).filter(k=>k.m.length);S.open=-1})));w.append(h);
  if(op){if(f.t==='cap'){const c=cat[f.a],a=el('button','as'),q=el('span');q.append(el('small','','Krabička'),c?c.n:'Žádný');a.append(q,el('em','','Změnit'));a.onclick=()=>shopCap(i);w.append(a)}
   const g=el('div','kn');F1.p.forEach((p,j)=>{const ki=d.kn.findIndex(k=>k.m.some(m=>m[0]===i&&m[1]===j)),star=el('button','sta'+(ki>=0?' on':''),ki>=0?'★':'☆');star.setAttribute('aria-pressed',ki>=0);star.setAttribute('aria-label',T('Knoflík na pedál')+': '+T(p.n));
     star.onclick=()=>{if(ki<0&&d.kn.length>=PEDMAX)return toast('Na pedál se vejde 8 knoflíků. Dva můžeš spojit do jednoho.');shopSet(d=>{if(ki>=0){d.kn[ki].m=d.kn[ki].m.filter(m=>m[0]!==i||m[1]!==j);if(!d.kn[ki].m.length)d.kn.splice(ki,1)}else d.kn.push({id:'k'+Date.now().toString(36)+j,n:kname(d,i,j),m:[[i,j,0]]})})};
     // hodnota uvnitř: posílá se rovnou do jádra, uloží se do návrhu; knoflík na pedálu se srovná
     const put=v=>{d.fx[i].v[j]=v;const x=wks.b;if(ki>=0){const k=d.kn[ki];x.v[ki]=k.m.length===1||p.o?v:(m=>{const u=(v-p.a)/(p.b-p.a);return m[2]?1-u:u})(k.m.find(m=>m[0]===i&&m[1]===j));pedReg(d,S.neu);param(x,ki)}else{pedReg(d,S.neu);N.param(inId(x.id,i),j,v)}};
     const c=el('div','stk'+(p.o?' o':''));if(p.o){c.append(el('p','',p.n),chips(p.o.map((n,x)=>[n,x]),f.v[j],v=>{put(v);if(f.t==='drv')send();shopDraw()},p.o.length>4))}else c.append(knob({...p,h:HELP[f.t][1][p.k]},()=>d.fx[i].v[j],put,()=>shopTop()));c.append(star);g.append(c)});w.append(g)}
  B.append(w)});
 if(d.fx.length<PEDMAX)B.append(bt('Přidat efekt',shopAdd,'btn w'+(d.fx.length?'':' pri')));
 if(d.kn.length){B.append(el('h3','','Knoflíky na pedálu'),el('p','','Klepnutím knoflík přejmenuješ. Jeden knoflík může ovládat víc věcí najednou.'));
  d.kn.forEach((k,i)=>{const w=el('div','stf'),h=el('div','sth'),t=el('button','stt');t.append(el('b','',k.n),el('small','',HELP['my:'+d.id][1][k.id]));t.firstChild.lang='cs';t.onclick=()=>ask('Název knoflíku',k.n,n=>shopSet(d=>{d.kn[i].n=n.slice(0,24)}));h.append(t);const opt=o=>FX[d.fx[o.m[0][0]].t].p[o.m[0][1]].o,it=[];if(i)it.push(['Posunout dopředu',()=>shopSet(d=>{const[x]=d.kn.splice(i,1);d.kn.splice(i-1,0,x)})]);
   if(!opt(k))d.kn.forEach((o,q)=>{if(q!==i&&!opt(o))it.push([`Spojit s knoflíkem ${o.n}`,()=>shopSet(d=>{d.kn[i].m.push(...d.kn[q].m);d.kn.splice(q,1)})])});
   if(k.m.length>1){k.m.forEach((m,q)=>it.push([`Otočit směr: ${T(N0[m[0]])} ${T(FX[d.fx[m[0]].t].p[m[1]].n)}`,()=>shopSet(d=>{d.kn[i].m[q][2]^=1})]));it.push(['Rozpojit',()=>shopSet(d=>{const o=d.kn[i],r=o.m.slice(1);o.m=o.m.slice(0,1);r.forEach((m,q)=>{if(d.kn.length<PEDMAX)d.kn.push({id:o.id+'x'+q,n:kname(d,m[0],m[1]),m:[m]})})})])}
   it.push(['Odebrat z pedálu',()=>shopSet(d=>d.kn.splice(i,1))]);h.append(menu(it));w.append(h);B.append(w)})}
 const row=el('div','row');row.append(bt('Zrušit',shopQuit),bt('Uložit pedál',shopSave,'btn pri'));B.append(row);if(!S.neu)B.append(bt('Smazat pedál',()=>pedDel(d.id),'btn w'));B.scrollTop=y}
const shopTop=()=>{const e=$('#stv .stp .pd');if(e)e.replaceWith(tile({...wks.b,on:1}))};
function shopAdd(){const B=$('#pal .bd'),gs=FXG.filter(g=>g!=='Moje pedály'&&g!=='Aparát a bedna'&&g!=='Kytara');B.replaceChildren(el('p','','Klepnutím efekt přidáš do pedálu.'));for(const g of gs){B.append(el('h3','',g));const add=(t,o)=>{const x=blk(t,o,t==='cap'?PCAP:''),r=el('button','pr'),s=el('span');s.append(el('b','t',t==='drv'?VOICES[o.voice]:FX[t].n),el('small','',t==='drv'?VHELP[o.voice]:HELP[t][0]));r.append(tile({...x,on:1}),s);r.onclick=()=>{$('#pal').classList.remove('on');shopSet(d=>{d.fx.push({t,a:x.a,v:x.v});wks.open=d.fx.length-1})};B.append(r)};for(const t in FX){if(FX[t].g!==g||FX[t].box||PEDNO.includes(t))continue;if(t==='drv')VOICES.forEach((v,i)=>add('drv',{voice:i}));else add(t,{})}}$('#pal').classList.add('on');B.scrollTop=0}
const shopCap=i=>{const l=Object.values(cat).filter(c=>c.k==='pedal'),rec=REC.pedal.map(x=>x[0]);l.sort((a,b)=>(rec.indexOf(b.id)>=0)-(rec.indexOf(a.id)>=0));sheet('Krabička',l.map(c=>card(c.n,(REC.pedal.find(x=>x[0]===c.id)||[])[1]||'',()=>shopSet(d=>{d.fx[i].a=c.id}),wks.d.fx[i].a===c.id)))};
function shopSave(){const S=wks,d=S.d;if(!d.fx.length)return toast('Přidej do pedálu aspoň jeden efekt.');const t='my:'+d.id,i=ped.findIndex(x=>x.id===d.id);if(i<0)ped.push(d);else ped[i]=d;pedReg(d);save('ped',ped);
 if(!S.neu){if(user.filter(p=>pedMapAll(p,t,S.od,d)).length)save('user',user);for(const h of hist)pedMapAll(h,t,S.od,d)}
 pedMapAll(cur,t,S.od,d,1);
 wks=null;$('#stv').classList.remove('on');send();commit();draw();toast(`Pedál ${d.n} je uložený. Najdeš ho v Přidat → Moje pedály.`,1)}
function shopQuit(){const S=wks;if(!S)return;wks=null;$('#stv').classList.remove('on');if(!S.neu)pedReg(S.od);restore(S.before);dirty=S.was;heads()}
function pedDel(id){const t='my:'+id,d=ped.find(x=>x.id===id);if(!d)return;const u=user.filter(p=>p.r.some(b=>b.t===t)),go=()=>{const sp=(r,sc)=>{const n=[],m={};for(const b of r)if(b.t===t){const x=pedSplit(b,()=>uid++);m[b.id]=x;n.push(...x)}else n.push(b);for(const s of sc||[])if(s)s.r=s.r.flatMap(q=>m[q.id]?inner({...q,t}).map((x,i)=>({id:m[q.id][i].id,on:x.on,v:x.v})):[q]);return n};
  for(const p of u)p.r=sp(p.r,p.sc);if(u.length)save('user',user);if(wks){wks=null;$('#stv').classList.remove('on')}cur.r=sp(cur.r,cur.sc);ped=ped.filter(x=>x.id!==id);FX[t].g='';save('ped',ped);sel=0;send();commit();draw();toast(`Pedál ${d.n} je smazaný.`,1)};
 sheet('Smazat pedál',[el('p','',u.length?`Používají ho tvoje zvuky: ${u.map(p=>p.n).join(', ')}. Zůstanou stejné, pedál se v nich rozloží na jednotlivé efekty.`:'Z nabídky pedálů zmizí. Zvuky se nezmění.'),card('Smazat pedál',d.n,go),card('Nechat být','',()=>{})])}
if(typeof document!=='undefined')document.addEventListener('DOMContentLoaded',()=>{const x=$('#stvx');if(x)x.onclick=shopQuit});
