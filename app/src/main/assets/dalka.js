// Ovládání z druhého telefonu nebo tabletu. Stejný soubor běží na obou stranách.
// RM = tahle stránka je ta vzdálená. Řídí vždycky telefon u kytary: vzdálená strana mu posílá stav (zvuk, tempo, bicí…), on ho uplatní ve zvuku a rozešle ostatním.
const RM=typeof DST!=='undefined';
const dalPack=()=>({y:pedUsed(),c:cur,d:dirty,b:byp,bp:bpm,dn:dOn,dp,s:src,tr:{n:tr.n,play:tr.play,v:tr.v},ch:hi===ch,f:[volP,wahF,tunF]});
// Obě strany můžou měnit naráz. Telefon u kytary čísluje stavy (dalR) a tablet posílá, ze kterého vycházel. Když se změny zkříží, dostane tablet zpátky výsledný stav.
let dalR=0,dalS=0,dalO=0;
let dalN=0,dalL='',dalTun=false,dalPtr=false,dalW=null;
const dalTx=(m,x=-1)=>RM?DL.send(m):N.dalSend(JSON.stringify(m),x,m.t==='st');
const DALP=['ped','user','fav','glob','opt','lib'];
// Uložené věci: změna na jedné straně se hned objeví na druhé
function dalSaved(k,v){if(DALP.includes(k)&&(RM?DL.on&&k!=='lib':dalN))dalTx({t:'p',k,v})}
function dalPref(k,v,x){const s=JSON.stringify(v);if(k==='ped'&&Array.isArray(v))pedLoad(v);else if(k==='user'&&Array.isArray(v))user=v;else if(k==='fav'&&Array.isArray(v))fav=new Set(v);else if(k==='glob'){G=v;if(!RM){N.global(0,G.in);N.global(1,G.out)}}else if(k==='opt'){const o=opt;opt=RM?v:{...o,amp:v.amp,step:v.step,gtr:v.gtr};if(!RM&&o.amp!==opt.amp)N.global(6,opt.amp||0)}else if(k==='lib'&&RM){lib=v;recat()}else return;
 N.save(k,k==='opt'?JSON.stringify(opt):s);if(!RM&&dalN>1)N.dalSend(JSON.stringify({t:'p',k,v}),x,false);if(pg==='set')settings();else if(pg==='rig'&&lOn()&&k!=='glob')quick()}
const dalOk=c=>c&&Array.isArray(c.r)&&c.r.length&&c.r.length<=20&&c.r.every(b=>FX[b.t]&&Array.isArray(b.v)&&b.v.length===FX[b.t].p.length&&b.v.every(Number.isFinite)&&Number.isInteger(b.id))&&Array.isArray(c.sc);
// Převzetí stavu od druhé strany. Na telefonu u kytary změní i zvuk, a jen to, co se opravdu změnilo.
function dalAdopt(p){const py=pedSync(p.y);if(!dalOk(p.c))return;if(JSON.stringify(p)===JSON.stringify(dalPack())){dalL=JSON.stringify(dalPack());return}const o=cur,c=p.c,same=!py&&o&&o.r.length===c.r.length&&o.lev===c.lev&&o.r.every((b,i)=>b.id===c.r[i].id&&b.t===c.r[i].t&&b.a===c.r[i].a&&b.b===c.r[i].b),nid=!o||o.id!==c.id;
 cur=c;uid=Math.max(uid,...c.r.map(b=>b.id+1));dirty=!!p.d;if(nid||!same||sel>=c.r.length)sel=Math.max(0,c.r.findIndex(b=>b.t==='amp'||b.t==='dual'));hist[hi]=cl(cur);ch=p.ch?hi:-1;
 if(!RM){if(same)c.r.forEach((b,i)=>{b.v.forEach((v,k)=>v!==o.r[i].v[k]&&param(b,k));if(!b.on!==!o.r[i].on)bOnOff(b,b.on)});else send();if(nid){save('cur',cur.id);demo();footSync(1)}else if(o.si!==c.si&&!live()&&src==='auto')demo();draft()}
 if(byp!==!!p.b){byp=!!p.b;if(!RM)N.global(2,byp?1:0)}
 const dr=bpm!==p.bp||dOn!==p.dn||JSON.stringify(dp)!==JSON.stringify(p.dp);bpm=p.bp;dOn=p.dn;dp=p.dp;if(dr&&!RM)drumsGo();
 if(tr.play!==p.tr.play||tr.v!==p.tr.v){tr.play=p.tr.play;tr.v=p.tr.v;if(!RM)trk()}if(RM){tr.n=p.tr.n;src=p.s;srcName();[volP,wahF,tunF]=p.f}
 if(wks){const b=c.r.find(x=>x.id===wks.b.id&&x.t===wks.b.t);if(b){wks.b=b;if(py)shopDraw()}else{wks=null;$('#stv').classList.remove('on')}}
 dalL=JSON.stringify(dalPack());
 draw();if(lOn()&&pg==='rig')mark();if($('#stage.on'))stage();if(pg==='too'&&(dr||RM))tools()}
const dalPush=s=>{dalL=s;dalO=++dalS;DL.send({t:'s',v:JSON.parse(s),b:dalR,n:dalO})};
// Zavolá se s každým tiknutím ovládání (80 ms)
function dalTick(raw){if(RM?!DL.on||!dalL:!dalN)return;if(!RM)dalTx({t:'st',s:raw,h:dalTun?N.pitch():0});const s=JSON.stringify(dalPack());if(s!==dalL){dalL=s;if(RM)dalPush(s);else N.dalSend(JSON.stringify({t:'s',v:JSON.parse(s),r:++dalR}),-1,false)}
 if(RM){const w=!!$('#stage.on')||pg==='too'&&tl==='tun';if(w!==dalTun){dalTun=w;DL.send({t:'cmd',f:'tun',a:[w?1:0]})}}}
const DALC={start:()=>{backU=0;start()},stop:()=>{backU=0;stop()},loop:a=>N.loop(a|0),loopVol:a=>{lv=+a;N.loopVol(lv)},tun:a=>dalTun=!!a,src:a=>{if(a==='auto'||a==='live'||DEMO[a])setSrc(a)},mute:a=>N.global(4,a?1:0)};
function dalMsg(m,x){if(m.t==='s'&&RM){if(dalO&&m.n!==dalO)return;const s=JSON.stringify(dalPack());if(dalL&&s!==dalL&&!dalPtr){dalPush(s);return}dalO=0;dalR=m.r;if(dalPtr)dalW=m.v;else dalAdopt(m.v)}
 else if(m.t==='r'&&RM){if(m.n===dalO)dalO=0;dalR=m.r}
 else if(m.t==='s'){const ok=m.b===dalR;dalAdopt(m.v);dalR++;const v=dalPack();N.dalTo(x,JSON.stringify(ok&&dalOk(m.v.c)?{t:'r',r:dalR,n:m.n}:{t:'s',v,r:dalR,n:m.n}));if(dalN>1)N.dalSend(JSON.stringify({t:'s',v,r:dalR}),x,false)}else if(m.t==='p'){if(DALP.includes(m.k)&&(RM||m.k!=='lib'))dalPref(m.k,m.v,x)}else if(m.t==='cmd'&&!RM&&Object.hasOwn(DALC,m.f))DALC[m.f](...(m.a||[]));else if(m.t==='say'&&RM)toast(m.x,m.g)}
// ---------- telefon u kytary ----------
let dalI={on:0},dalT=0;
const dalInfo=()=>{try{return JSON.parse(N.dalInfo()||'{}')}catch(e){return{on:0}}};
function onDal([e,x,d]){if(e==='msg'){try{dalMsg(JSON.parse(d),x)}catch(r){}return}const was=dalN;dalN=d;if(e==='in'){dalL='';N.dalTo(x,JSON.stringify({t:'s',v:dalPack(),r:dalR}));if(d>was)PC?toast('Druhé zařízení je připojené a ovládá zvuk.',1):toast('Druhé zařízení je připojené a ovládá zvuk.',1,'Ztmavit displej',dark)}else if(!d){dalTun=false;dark(0)}if($('#bs.on #dkey'))dalSheet();else if(pg==='set')settings()}
// QR kód: verze 3, úroveň L, jeden blok. Stačí na adresu do 53 znaků.
function qrSvg(t){const n=29,m=Array.from({length:n},()=>Array(n).fill(null)),B=[...t].map(c=>c.charCodeAt(0)),bits=[];const put=(v,k)=>{for(let i=k-1;i>=0;i--)bits.push(v>>i&1)};if(B.length>53)return'';
 put(4,4);put(B.length,8);B.forEach(b=>put(b,8));put(0,4);while(bits.length%8)bits.push(0);const D=[];for(let i=0;i<bits.length;i+=8)D.push(parseInt(bits.slice(i,i+8).join(''),2));for(let i=0;D.length<55;i++)D.push(i%2?17:236);D.length=55;
 const E=[],LG=[];for(let i=0,x=1;i<255;i++){E[i]=x;LG[x]=i;x<<=1;if(x>255)x^=285}const mul=(a,b)=>a&&b?E[(LG[a]+LG[b])%255]:0;let g=[1];for(let i=0;i<15;i++){const h=Array(g.length+1).fill(0);g.forEach((c,j)=>{h[j]^=c;h[j+1]^=mul(c,E[i])});g=h}const R=[...D,...Array(15).fill(0)];for(let i=0;i<55;i++){const c=R[i];if(c)g.forEach((y,j)=>R[i+j]^=mul(y,c))}const W=[...D,...R.slice(55)];
 const fin=(r,c)=>{for(let i=-1;i<8;i++)for(let j=-1;j<8;j++){const y=r+i,x=c+j;if(y<0||x<0||y>=n||x>=n)continue;m[y][x]=i>=0&&i<7&&j>=0&&j<7&&(i===0||i===6||j===0||j===6||i>1&&i<5&&j>1&&j<5)?1:0}};fin(0,0);fin(0,n-7);fin(n-7,0);for(let i=8;i<n-8;i++){m[6][i]=m[i][6]=i%2?0:1}for(let i=-2;i<3;i++)for(let j=-2;j<3;j++)m[22+i][22+j]=Math.max(Math.abs(i),Math.abs(j))===1?0:1;m[n-8][8]=1;
 let f=1<<3|0,q=f<<10;for(let i=14;i>=10;i--)if(q>>i&1)q^=0x537<<(i-10);const F=(f<<10|q)^0x5412,fb=i=>F>>i&1;for(let i=0;i<15;i++){const b=fb(i);if(i<6)m[i][8]=b;else if(i<8)m[i+1][8]=b;else m[n-15+i][8]=b;if(i<8)m[8][n-1-i]=b;else if(i<9)m[8][7]=b;else m[8][14-i]=b}m[n-8][8]=1;
 let k=0,up=true;for(let c=n-1;c>0;c-=2){if(c===6)c--;for(let s=0;s<n;s++){const r=up?n-1-s:s;for(let j=0;j<2;j++){const x=c-j;if(m[r][x]!==null)continue;const b=k<560?W[k>>3]>>(7-k%8)&1:0;k++;m[r][x]=b^((r+x)%2===0?1:0)}}up=!up}
 let d='';m.forEach((r,y)=>r.forEach((v,x)=>v&&(d+=`M${x+4} ${y+4}h1v1h-1z`)));return `<svg viewBox="0 0 37 37" shape-rendering="crispEdges" role="img" aria-label="QR kód s adresou"><path fill="#fff" d="M0 0h37v37H0z"/><path fill="#000" d="${d}"/></svg>`}
let dalA=0;
function dalSheet(){clearInterval(dalT);dalI=dalInfo();if(!dalI.on)dalI=(N.dalStart(),dalInfo());const n=[],a=dalI.a||[];if(dalA>=a.length)dalA=0;
 if(!dalI.on)n.push(el('p','','Spojení se nepodařilo spustit. Zavři appku a otevři ji znovu.'));
 else if(!a.length)n.push(el('p','','Telefon není v žádné síti. Připoj ho k domácí Wi-Fi, nebo na něm zapni hotspot a tablet připoj k němu. Internet není potřeba.'));
 else{const u=`${a[dalA]}:${dalI.port}`,q=el('div');q.id='dqr';q.innerHTML=qrSvg(`http://${u}/?k=${dalI.code}`);const ol=manBlock(['1','Tablet nebo druhý telefon připoj ke stejné Wi-Fi. Kde není, zapni na tomhle telefonu hotspot a připoj se k němu.','Fotoaparátem na něm načti kód a otevři odkaz.','Nebo do prohlížeče napiš adresu a pak kód:']);n.push(q,...ol);const z=el('div','dadr');z.append(el('b','',u),el('b','',dalI.code.replace(/(...)/,'$1 ')));n.push(z);if(a.length>1)n.push(el('p','','Když se stránka neotevře, zkus jinou adresu'),chips(a.map((x,i)=>[x,i]),dalA,v=>{dalA=v;dalSheet()}))}
 const row=el('div','row');n.push(el('p','',dalN?`Připojená zařízení: ${dalN}`:'Zatím není nic připojené.'));if(dalN&&!PC)n.push(bt('Ztmavit displej',()=>{shut();dark()},'btn w pri'));row.append(bt('Vypnout',()=>{N.dalStop();opt.dal=0;save('opt',opt);shut();if(pg==='set')settings()}),bt('Změnit kód',()=>{N.dalRenew();dalSheet()}));n.push(row);if(opt.dal!==1){opt.dal=1;save('opt',opt)}
 row.id='dkey';sheet('Ovládat z jiného zařízení',n);const last=JSON.stringify(dalI);dalT=setInterval(()=>{if(!$('#bs.on #dkey'))return clearInterval(dalT);if(JSON.stringify(dalInfo())!==last)dalSheet()},1500)}
// Ztmavení: AMOLED s černou obrazovkou skoro nebere proud, zvuk i pedály běží dál
function dark(x=1){let e=$('#tma');if(!x){if(e)e.remove();N.dim(false);return}if(e)return;e=el('div','','Dotkni se dvakrát a displej se rozsvítí');e.id='tma';let t0=0;e.onclick=()=>{const t=Date.now();if(t-t0<700)dark(0);t0=t};document.body.append(e);N.dim(true);setTimeout(()=>e.classList.add('z'),2500)}
const dalCard=()=>card('Ovládat z tabletu nebo jiného telefonu',dalN?`Připojená zařízení: ${dalN}`:'Telefon u kytary nech na zemi a zvuky měň odjinud.',dalSheet,dalN>0);
// Po změně jazyka se stránka načte znovu, připojený tablet ale zůstává
if(!RM&&opt.dal===1&&N.dalStart){N.dalStart();try{dalN=JSON.parse(N.dalInfo()).n||0}catch(e){}}
// ---------- vzdálená strana ----------
if(RM){document.body.classList.add('rm');const say=t=>toast(t),far='Tohle jde jen na telefonu u kytary.';
 start=()=>DL.send({t:'cmd',f:'start',a:[]});stop=()=>DL.send({t:'cmd',f:'stop',a:[]});setSrc=v=>DL.send({t:'cmd',f:'src',a:[v]});guide=()=>say('Kartu připoj na telefonu u kytary.');updStart=()=>{};foot=()=>say(far);
 const s0=settings;settings=()=>{s0();$$('#p-set>*').forEach(e=>{if(!['vol','lng'].includes(e.dataset.s))e.style.display='none'});const d=el('p','',DL.on?`Ovládáš telefon na adrese ${location.host}. Ostatní nastavení je na něm.`:'Spojení vypadlo, zkouším ho obnovit.');$('#p-set').append(card('Návod','Ovládání, pedály, nástroje a řešení potíží.',()=>manual()),d);if($('#p-set [data-s="vol"]'))$('#p-set [data-s="vol"]').open=true};
 $('nav [data-p=sko]').remove();$('nav [data-p=man]').remove();{const b=el('button','','');b.dataset.p='pod';b.append(svg('<path d="M4 10V4h6M20 14v6h-6M4 4l7 7M20 20l-7-7"/>'),'Pódium');b.onclick=()=>page('pod');$('nav').insertBefore(b,$('nav [data-p=set]'))}
 addEventListener('pointerdown',()=>dalPtr=true,true);for(const e of ['pointerup','pointercancel'])addEventListener(e,()=>{dalPtr=false;const w=dalW;dalW=null;if(w&&JSON.stringify(dalPack())===dalL)setTimeout(()=>dalAdopt(w),0)},true);
 // Prohlížeč na nezabezpečené adrese nesmí zakázat zhasínání displeje, tiché video ho ale nechá svítit
 const v=el('video');v.id='bdi';v.loop=true;v.setAttribute('playsinline','');for(const x of ['webm','mp4']){const s=el('source');s.src='ticho.'+x;s.type='video/'+x;v.append(s)}document.body.append(v);addEventListener('click',()=>{if(v.paused)v.play().catch(()=>{})},true);
 const o=el('div','','');o.id='odp';o.append(el('b','','Hledám telefon u kytary…'),el('p','','Musí být zapnutý, s otevřenou appkou a ve stejné síti.'));document.body.append(o);
 DL.up=(x,was)=>{if(!x){o.classList.add('on');dalL='';dalO=0}};DL.msg=m=>{if(m.t==='s')o.classList.remove('on');dalMsg(m)};o.classList.toggle('on',true);DL.q.splice(0).forEach(DL.msg)}
