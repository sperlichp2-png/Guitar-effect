'use strict';
// Podkresy: katalog, přehrávač videa a kapela v appce. Data jsou v podklady.js a podkresy.js, pomocné funkce v app.js a skola-ui.js.
let pb=load('podklady',{v:'sola',f:{},c:'bal',sc:'pent',vol:100,k:{},my:[]}),pbQ='',yt=null;
const pbSave=()=>save('podklady',pb),keyT=(k,min)=>k===null||k===undefined?'':`${keyN(k,min)[k]} ${min?'moll':'dur'}`,ytUrl=id=>'https://www.youtube.com/watch?v='+id;
// styl volného hraní: [zvuk, podobná kapela, rada]
const JAMT={blu:['king','mollblues','Zahraj větu, mlč stejně dlouho a pak odpověz.'],pohoda:['s-cisty','ctyri','Málo zkreslení a hodně pauz.'],bal:['gilmour','prog','Začni jedním tónem na takt a teprve pak přidávej.'],hard:['slash-solo','hard','Krátké věty, pevný rytmus.'],met:['s-metal','galop','Rozděl si to: čtyři takty melodie, čtyři takty běhů.'],funk:['s-funk','funk','Rytmus je tu důležitější než výběr tónů.'],mody:['satriani','jeden','Drž se tónů, které modus odlišují od obyčejné stupnice.']};
const PB={sola:SOLA.map(([a,n,key,min,st,z,pd,t,v])=>({a,n,key,min,st,z,pd,t,v})),jam:JAMY.map(([n,key,min,st,id,len,a])=>({a,n,key,min,st,z:JAMT[st][0],pd:JAMT[st][1],t:JAMT[st][2],v:[['Celý podkres',id,len]]}))};
for(const l of Object.values(PB))for(const p of l)p.q=norm([p.a,p.a.replace(/\W/g,''),p.n,keyT(p.key,p.min),T(keyT(p.key,p.min)),STYLY[p.st],T(STYLY[p.st])].join(' ').replace(/[’‘]/g,"'"));
const myVid=m=>({a:'Moje podkresy',n:m.n||'Video '+m.id,key:null,min:1,st:'',z:'',pd:'',t:'',v:[['Video',m.id]],my:m});
const ytFind=t=>{const m=String(t).match(/(?:youtu\.be\/|[?&]v=|\/shorts\/|\/embed\/|\/live\/)([\w-]{11})(?![\w-])/);return m?m[1]:''};
const ytSearch=t=>N.link('https://www.youtube.com/results?search_query='+encodeURIComponent(t+' guitar backing track'));
function seg2(l,on,f){const c=chips(l,on,f);c.className='sg2';return c}
function vidRow(p){const b=el('button','vr'),s=el('span');s.append(el('b','',p.n),el('small','',p.a+(p.v.length>1?`, ${p.v.length} verze`:p.v[0][2]?', '+p.v[0][2]:'')));b.append(s);const k=pb.k[p.v[0][1]],t=k?keyT(k[0],k[1]):keyT(p.key,p.min);if(t)b.append(el('em','',t));b.onclick=()=>ytOpen(p);return b}
function backing(D){D.append(seg2([['Sóla','sola'],['Volné hraní','jam'],['Kapela','kap'],['Moje','my']],pb.v,v=>{pb.v=v;pbQ='';pbSave();tools()}));({kap:band2,my:mine}[pb.v]||catalog)(D)}
// ---------- katalog ----------
function catalog(D){const jam=pb.v==='jam',A=PB[pb.v],f=pb.f[pb.v]||'',i=el('input'),L=el('div','vl');i.type='search';i.placeholder=jam?'Nálada nebo tónina, třeba A moll':'Písnička, kapela nebo tónina';i.value=pbQ;typ(i);
 const fill=()=>{const w=norm(pbQ.replace(/[’‘]/g,"'")).split(/\s+/).filter(Boolean),l=A.filter(p=>w.length?w.every(x=>p.q.includes(x)):!f||p.st===f);L.replaceChildren(...l.map(vidRow));if(!l.length)L.append(el('p','',`„${pbQ}“ v seznamu nemám.`));const q=pbQ.trim();L.append(bt(q?`Hledat „${q}“ na YouTube`:'Hledat jiný na YouTube',()=>{if(q)ytSearch(q);else{i.focus();toast('Napiš nahoru písničku nebo kapelu.',1)}},'btn w'),el('p','','Našel jsi na YouTube něco dobrého? Dej u videa Sdílet, vyber Aparátové studio a zůstane ti v části Moje.'))};
 i.oninput=()=>{pbQ=i.value;C.style.display=pbQ.trim()?'none':'';fill()};const C=chips([['Všechno',''],...Object.entries(STYLY).filter(([k])=>A.some(p=>p.st===k)).map(([k,n])=>[n,k])],f,v=>{pb.f[pb.v]=v;pbSave();tools()},true);if(pbQ.trim())C.style.display='none';
 D.append(i,C,L);fill()}
// ---------- moje videa a soubory ----------
function addVid(t){const id=ytFind(t);if(!id)return toast('V tom, co jsi vložil, není odkaz na video z YouTube.');if(!pb.my.some(m=>m.id===id))pb.my.unshift({id,n:''});pb.v='my';pbSave();if(skO){skV=[];skLeave()}for(const s of $$('.sh.on'))if(s.id!=='yt')s.classList.remove('on');tl='bck';page('too');ytOpen(myVid(pb.my.find(m=>m.id===id)))}
function mine(D){const i=el('input');i.type='text';i.placeholder='https://youtu.be/…';i.setAttribute('aria-label','Odkaz na video');typ(i);const r=el('div','row');r.append(i,Object.assign(bt('Přidat',()=>addVid(i.value),'btn pri'),{style:'flex:none'}));
 D.append(par('V YouTube dej u videa **Sdílet** a vyber **Aparátové studio**. Nebo sem vlož odkaz.'),r);const L=el('div','vl');L.append(...pb.my.map(m=>vidRow(myVid(m))));D.append(L);if(!pb.my.length)L.append(el('p','','Zatím tu nic není.'));
 D.append(h3('Podkres jako soubor'),par('Soubor z telefonu otevři ve **Skladbě**. Jako jediný jde transponovat i zpomalit po procentech. Na Pixabay jsou tisíce podkresů, které se smějí stáhnout zadarmo.'),bt('Otevřít Skladbu',()=>{tl='trk';tools()},'btn w'),bt('Podkresy zdarma na Pixabay',()=>N.link('https://pixabay.com/music/search/guitar%20backing%20track/'),'btn w'))}
// ---------- kde hrát ----------
const stp=(t,v,sub,f)=>{const r=el('div','tp'),c=el('span');c.append(el('b','cn',v),el('small','',sub));r.append(bt('−',()=>f(-1)),c,bt('+',()=>f(1)));r.setAttribute('aria-label',t);return r};
function scale(p,semi,redraw){const w=el('div'),b=podkBox(p,semi,pb.sc),n=el('div','ppr');n.innerHTML=neck(b.dots,b.a,5,skW());w.append(tabs([['Pentatonika','pent'],['Blues','blues'],[p.mod?'Celý modus':'Celá stupnice','cela']],pb.sc,v=>{pb.sc=v;pbSave();redraw()},3),par(`**${b.name[0].toUpperCase()+b.name.slice(1)}**, ukazovák na pražec **${b.f}**. Červené tečky jsou základní tón, na něm věty končí.`),n);return w}
const sndBtn=(z,f)=>{const s=byId(z);return bt(cur.id===z?`Hraješ zvukem ${s.n}`:`Nastavit zvuk ${s.n}`,()=>{pick(z);f()},'btn w')};
// ---------- přehrávač ----------
// YouTube v popředí: s připojenou kytarou nechá zvuk běžet, po návratu se nastavení vrátí
let ytBg=0;function ytApp(){if(live()&&on&&!opt.bg){N.background(true);ytBg=1}N.ytDo('pause',0,0);N.link(ytUrl(yt.id))}const ytBack=()=>{if(ytBg){ytBg=0;N.background(opt.bg)}};
function ytOpen(p,i=0,bad=[]){const q=p.v[i];yt={p,i,bad,id:q[1],s:-1,t:0,d:0,a:-1,b:-1,r:1};if(!ytO){ytO=1;if(dOn){dOn=false;drumsGo()}if(tr.play){tr.play=0;trk()}if(!live())N.source(0);else if(usbIn()&&!on&&!want)start()}
 $('#toast').style.display='none';$('#yt').classList.add('on');$('#yt .bd').scrollTop=0;ytDraw();if(q[3])return ytNo();ytGo()}
// video, které YouTube v appce nepustí: zkusí se další verze, pak zbývá aplikace YouTube
function ytNo(){const {p,i}=yt,bad=[...yt.bad,i],k=p.v.findIndex((v,j)=>!bad.includes(j)&&!v[3]);if(k<0)return ytFail(YTNO);ytOpen(p,k,bad);toast(`Verzi „${p.v[i][0]}“ YouTube v appce nepustil, zkouším „${p.v[k][0]}“.`,1)}
const YTNO='YouTube tohle video uvnitř appky nepustí. V aplikaci YouTube hrát může, kytara přitom poběží dál.';
const ytRect=()=>{const r=$('#ytv').getBoundingClientRect();return[r.left,r.top,r.width,r.height,innerWidth]};
function ytGo(){const id=yt.id;$('#ytv').replaceChildren(el('p','','Načítám video…'));if(navigator.onLine===false)return ytFail('Telefon není připojený k internetu.');N.ytOpen(id,...ytRect());N.ytDo('vol',pb.vol,0);clearTimeout(yt.w);yt.w=setTimeout(()=>{if(yt&&yt.id===id&&!yt.ok)ytFail('Video se nenačetlo. Zkontroluj internet.',1)},15000)}
function ytFail(t,again){N.ytClose();const v=$('#ytv'),r=el('div','row');if(again)r.append(bt('Zkusit znovu',ytGo));r.append(bt('Otevřít v YouTube',ytApp,'btn pri'));v.replaceChildren(el('p','',t),r)}
function ytLeave(){if(!ytO)return;clearTimeout(yt&&yt.w);N.ytClose();$('#yt').classList.remove('on');ytO=0;yt=null;demo();if(pg==='too'&&tl==='bck')tools()}
const ytBtns=()=>{const a=$('#ytp');if(!a||!yt)return;a.textContent=yt.s===1||yt.s===3?'Pauza':'Přehrát';$('#yta').textContent=yt.a>=0?'Od '+mmss(yt.a):'Smyčka od';$('#ytb').textContent=yt.b>0?'Do '+mmss(yt.b):'Smyčka do'};
// zprávy z přehrávače: čas, stav, název a chyby. Obsah je cizí, proto se z něj berou jen čísla a text.
function onYt(d){let o;try{o=JSON.parse(d)}catch(e){return}if(!yt||!o||typeof o!=='object')return;const n=x=>typeof x==='number'&&isFinite(x)?x:0;
 if(o.e){const e=String(o.e);if(yt.ok&&e==='net')return;clearTimeout(yt.w);if(e==='100'||e==='101'||e==='150')return ytNo();return ytFail({net:'Nedostanu se na YouTube. Zkontroluj internet.'}[e]||`Video tady nejde přehrát (chyba ${e.slice(0,12)}).`,e==='net'||e==='5')}
 if(o.ok&&!yt.ok){yt.ok=1;clearTimeout(yt.w)}if(typeof o.n==='string'&&o.n&&yt.p.my&&!yt.p.my.n){yt.p.my.n=o.n.slice(0,90);pbSave();yt.p.n=yt.p.my.n;$('#yt .hd b').textContent=yt.p.n}
 if('t'in o){yt.t=n(o.t);yt.d=n(o.d);const s=n(o.s);if(s!==yt.s){yt.s=s;ytBtns()}}}
const ytLoop=()=>{N.ytDo('loop',yt.a,yt.b);ytBtns()};
function ytDraw(){const {p,i}=yt,B=$('#yt .bd'),top=B.scrollTop,ov=pb.k[p.v[0][1]],key=ov?ov[0]:p.key,min=ov?ov[1]:p.min,setK=(k,m)=>{const id=p.v[0][1];if(k===p.key&&m===p.min)delete pb.k[id];else pb.k[id]=[k,m];pbSave();ytDraw()};$('#yt .hd b').textContent=p.n;B.replaceChildren();
 B.append(elT('p','ysu',p.a,p.my?'':'. ',p.my?'':p.t));if(p.v.length>1)B.append(chips(p.v.map((v,k)=>[v[0]+(v[2]?' '+v[2]:''),k]),i,k=>ytOpen(p,k)));
 const r=el('div','row ctl');r.append(bt('− 5 s',()=>N.ytDo('seek',Math.max(0,yt.t-5),0)),Object.assign(bt('Přehrát',()=>N.ytDo(yt.s===1||yt.s===3?'pause':'play',0,0),'btn pri'),{id:'ytp'}),bt('+ 5 s',()=>N.ytDo('seek',yt.t+5,0)));
 const l=el('div','row');l.append(Object.assign(bt('',()=>{yt.a=yt.t;if(yt.b<=yt.a)yt.b=-1;ytLoop()}),{id:'yta'}),Object.assign(bt('',()=>{if(yt.a<0)yt.a=0;yt.b=yt.t;if(yt.b<yt.a+1)yt.b=-1;ytLoop()}),{id:'ytb'}),bt('Zrušit',()=>{yt.a=yt.b=-1;ytLoop()}));
 B.append(r,l,tabs([['50 % tempa',.5],['75 % tempa',.75],['Plné tempo',1]],yt.r,v=>{yt.r=v;N.ytDo('rate',v,0);ytDraw()},3),sld('Hlasitost',pb.vol,0,100,v=>Math.round(v)+' %',v=>{pb.vol=Math.round(v);pbSave();N.ytDo('vol',pb.vol,0)}));
 B.append(h3('Čím hrát sólo'));if(key===null)B.append(par('Tóninu téhle nahrávky neznám. Najdi na nejtlustší struně tón, který sedí jako domov, a nastav ho.'));
 B.append(stp('Tónina',key===null?'?':keyT(key,min),key===null?'nastav tóninu':ov&&p.key!==null?'upravená, původně '+keyT(p.key,p.min):p.my?'':'nesedí o půltón? Posuň ji',d=>setK(key===null?4:(key+d+12)%12,min)));if(p.key===null&&key!==null)B.append(tabs([['Moll',1],['Dur',0]],min,m=>setK(key,m),2));
 if(key!==null)B.append(scale({k:key,min},0,ytDraw));if(p.z)B.append(sndBtn(p.z,ytDraw));
 if(p.pd){const q=PODK.find(x=>x.id===p.pd);B.append(h3('V jiné tónině'),par(`Video transponovat nejde. Kapela **${q.n}** přímo v appce má podobnou náladu a tóninu i tempo jí změníš.`),bt('Hrát s kapelou v appce',()=>{pk.id=q.id;if(key!==null){const g=q.min===min?key:min?key+3:key+9;pk.s[q.id]=((g-q.k)%12+18)%12-6}save('podkres',pk);pb.v='kap';pb.c=q.c;pbSave();ytLeave();pkMake(1);tl='bck';page('too')},'btn w'))}
 B.append(bt('Otevřít v YouTube',ytApp,'btn w'));if(p.my)B.append(bt('Odebrat z mých',()=>{const o=pb.my;pb.my=o.filter(m=>m.id!==p.my.id);pbSave();ytLeave();toast('Video je odebrané.',1,'Vrátit',()=>{pb.my=o;pbSave();tools()})},'btn w'));ytBtns();B.scrollTop=top}
addEventListener('resize',()=>{if(ytO&&yt)N.ytMove(...ytRect())});
// ---------- kapela v appce ----------
function band2(D){const p=pkP(),s=pk.s[p.id]||0,b=pk.b[p.id]||p.b,mine=tr.pk===p.id,key=(p.k+s+120)%12,B=podkBars(p),A=podkA(p),pl=mine&&tr.play;if(pb.c!==p.c&&!band2.c)pb.c=p.c;band2.c=1;
 D.append(chips(PKC,pb.c,v=>{pb.c=v;pbSave();tools()},true),chips(PODK.filter(q=>q.c===pb.c).map(q=>[q.n,q.id]),p.id,v=>{const w=tr.pk&&(tr.play||pkB);pk.id=v;save('podkres',pk);if(w){tr.play=0;trk();pkMake(1)}tools()},true));
 D.append(h3(p.n,'cn bn2'),elT('p','',p.l,'. ',p.t),bt(pkB?'Skládám kapelu…':pl?'Zastavit':'Spustit kapelu',()=>{if(pkB)return;if(pl){tr.play=0;trk();tools()}else{pkMake(1);tools()}},'pad cn'+(pl?' play':'')));
 D.append(h3('Tónina'),stp('Tónina',keyT(key,p.min),semiT(s),d=>{pk.s[p.id]=Math.max(-6,Math.min(6,s+d));pkSet()}),h3('Tempo'),stp('Tempo',b,'dob za minutu',d=>{pk.b[p.id]=Math.max(p.lo,Math.min(p.hi,b+d*4));pkSet()}));
 const g=el('div','bars');g.id='pkg';B.slice(0,A.length>1&&A[0][0]===A[1][0]?B.length/2:B.length).forEach(x=>{const c=el('div');x.c.forEach(q=>c.append(el('span','',chN(key,q,p.min))));g.append(c)});D.append(h3('Akordy'),g,h3('Čím hrát sólo'),scale(p,s,tools),sndBtn(p.s,tools));
 D.append(h3('Kdo hraje'),chips([['Kytara','g'],['Basa','b'],['Bicí','d']],0,k=>{pk.m[k]=pk.m[k]?0:1;pkSet()}));$$('.chips:last-child button',D).forEach((e,i)=>{const o=!!pk.m['gbd'[i]];e.classList.toggle('on',o);e.setAttribute('aria-pressed',o)});D.append(sld('Hlasitost',pk.v,0,1.2,pct,v=>{pk.v=v;save('podkres',pk);if(tr.pk){tr.v=v;trk()}}))}
{const s=N.shared&&N.shared();if(s)addVid(s)}
