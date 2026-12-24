// Nožní ovládání: přepínače s krátkým a dlouhým stiskem, expresní pedál s měřením rozsahu, nastavení krok za krokem.
// Přiřazení (map): s = zdroj (k klávesa, c MIDI CC, n nota, p program), a = funkce, h = dlouhý stisk, l = přepínač drží stav, lo/hi/inv = rozsah expresního pedálu
const VN=['Základ','Sloka','Refrén','Sólo'];
const ACT=[['Zvuky',[['prev','Předchozí zvuk'],['next','Další zvuk'],...VN.map((n,i)=>['s'+i,'Varianta '+n]),['sol','Sólo tam a zpět']]],
 ['Efekty',[['wah','Kvákadlo'],['fdrv','Zkreslení'],['fmod','Chorus, phaser a podobné'],['fdly','Ozvěna'],['frev','Dozvuk'],['byp','Vypnout všechny efekty'],['tap','Naťukat tempo'],...Array.from({length:8},(_,i)=>['b'+i,`${i+1}. pedál v řetězci`])]],
 ['Nástroje',[['tun','Ladička potichu'],['loop','Looper: hlavní'],['lstop','Looper: stop'],['lundo','Looper: vrstva zpět'],['drum','Bicí'],['play','Skladba: přehrát a pauza']]],
 ['Expresní pedál',[['exp','Hlasitost, a když je zapnuté, tak kvákadlo'],['xvol','Jen hlasitost'],['xwah','Jen kvákadlo, zapne se pohybem']]]],
 AN=Object.fromEntries(ACT.flatMap(g=>g[1])),isX=a=>a==='exp'||a[0]==='x',
 SN=s=>({k:'tlačítko ',c:'MIDI CC ',n:'MIDI nota ',p:'MIDI program '})[s[0]]+s.slice(1);
const GR={fdrv:['drv','cap'],fmod:['cho','pha','fla','rot','vib','trm'],fdly:['dly'],frev:['rev']};
// ---------- co noha udělá ----------
// Změna nohou není úprava zvuku: nehlásí se jako neuložená, jen si ji pamatuje krok zpět
function quiet(){hist[hi]=cl(cur);N.tick();draw();if($('#stage.on'))stage()}
let volP=1,volH=false,wahF=0,wahT=0,solB=0,tunF=false,tunB='rig',gOn={};
function volSet(v){volP=v;const b=cur.r.find(b=>b.t==='vol'&&b.on);if(b){b.v[0]=v;param(b,0)}N.global(7,b?1:v*v)}
// jeden expresní pedál pro kvákadlo i hlasitost; s druhým, jen na kvákadlo, dělá první čistě hlasitost
const one=()=>map.some(m=>m.a==='exp')&&!map.some(m=>m.a==='xwah');
const hasX=()=>map.some(m=>m.a==='exp'||m.a==='xwah'),wahB=()=>cur.r.find(b=>b.t==='wah'&&b.v[0]===0)||(hasX()?null:cur.r.find(b=>b.t==='wah'));
function wahSet(x,talk){let b=wahB();
 if(x&&!b){if(cur.r.length>=20)return toast('Do řetězce se vejde 20 bloků, kvákadlo už ne.');b=blk('wah',{mode:hasX()?0:1});putIn(b,place('wah'),0)}
 if(b)setOn(b,x);wahF=x?1:0;if(one()){if(x)volSet(1);else volH=true}quiet();
 if(talk)toast(!x?'Kvákadlo vypnuté.':hasX()?'Kvákadlo zapnuté, hýbej pedálem.':b.v[0]===0?'Kvákadlo stojí na místě. Připoj expresní pedál, nebo mu v nastavení zvol režim Auto.':'Kvákadlo zapnuté, otevírá se podle síly úderu.',1)}
function group(a){const l=cur.r.filter(b=>GR[a].includes(b.t)),k=cur.id+a;if(!l.length)return toast(`${AN[a]}: v tomhle zvuku není.`);const o=l.filter(b=>b.on);
 if(o.length){gOn[k]=o.map(b=>b.id);o.forEach(b=>setOn(b,0))}else{const w=l.filter(b=>(gOn[k]||[]).includes(b.id));(w.length?w:[l[0]]).forEach(b=>setOn(b,1))}quiet();toast(`${AN[a]}: ${o.length?'vypnuto':'zapnuto'}.`,1)}
function footTune(){tunF=!tunF;if($('#stage.on')){N.global(4,tunF?1:0);toast(tunF?'Ladíš potichu. Dalším sešlápnutím hraješ dál.':'Hraješ dál.',1);return}
 if(tunF){tunB=pg==='too'?'rig':pg;tl='tun';page('too');tunF=true;N.global(4,1)}else page(tunB)}
function act(a){if(tunF&&a!=='tun')footTune();
 if(a==='next')step(1);else if(a==='prev')step(-1);else if(a==='sol'){if(cur.si===3)scene(solB);else{solB=cur.si;scene(3)}}else if(a[0]==='s')scene(+a[1]);else if(a==='wah')wahSet(!(wahB()||{}).on,1);else if(GR[a])group(a);
 else if(a==='byp')bypass();else if(a==='tap')tap();else if(a==='loop')N.loop(1);else if(a==='lstop')N.loop(2);else if(a==='lundo')N.loop(4);else if(a==='drum'){dOn=!dOn;drumsGo();if(pg==='too')tools()}
 else if(a==='play'){tr.play=tr.play?0:1;trk();if(pg==='too')tools()}else if(a==='tun')footTune();else if(a[0]==='b'){const b=cur.r[+a[1]];if(b){setOn(b,!b.on);quiet();toast(`${bname(b,cat)}: ${b.on?'zapnuto':'vypnuto'}.`,1)}}
 if($('#stage.on'))stage()}
function expo(a,v){const w=cur.r.find(b=>b.t==='wah'&&b.v[0]===0),mv=(b,i)=>{b.v[i]=v;param(b,i);if(pg==='rig'&&cur.r[sel]===b){const e=$('#ed .exp i');if(e)e.style.transform=`scaleX(${v})`}};
 if(a==='xwah'){if(v>.06&&!(w&&w.on))wahSet(1);clearTimeout(wahT);if(v<.03)wahT=setTimeout(()=>{const b=wahB();if(b&&b.on)wahSet(0)},350);const b=wahB();if(b)mv(b,1);return}
 if(a==='exp'){const p=cur.r.find(b=>b.t==='pit'&&b.on),b=w&&w.on&&one()?w:p;if(b)return mv(b,FX[b.t].exp)}
 if(volH&&one()&&v<.93)return;volH=false;volSet(v)}                 // po kvákadle hlasitost počká, až pedál dojde na špičku, jinak by zvuk skočil
// Nový zvuk nebo varianta: poloha pedálů platí dál
function footSync(neu){if(neu){if(wahF&&one())volH=true;wahF=0}else if(wahF){const b=wahB();if(b&&!b.on)setOn(b,1)}if(volP!==1||cur.r.some(b=>b.t==='vol'&&b.on&&map.some(m=>m.a==='exp'||m.a==='xvol')))volSet(volP)}
function footGone(n){const q=volP<.98;for(const s in sws){clearTimeout(sws[s].t);delete sws[s]}if(map.some(m=>m.a==='xwah')&&wahF)wahSet(0);volH=false;if(q)volSet(1);toast(`Pedál ${n} se odpojil.${q?' Hlasitost je zpátky naplno.':''} Až se ozve, připojím ho sám.`)}
const footTxt=()=>[tunF&&'ladíš potichu',(wahB()||{}).on&&'kvákadlo zapnuté',volP<.98&&`hlasitost ${Math.round(volP*100)} %`].filter(Boolean).join(', ');
// ---------- signály z pedálu ----------
const sws={};let lastS='';const said=(s,v)=>{lastS=SN(s)+(v===undefined?'':', hodnota '+v);const e=$('#mlast');if(e)e.textContent='Poslední signál: '+lastS};
const fire=(s,h)=>{for(const m of map)if(m.s===s&&!!m.h===h&&!isX(m.a))act(m.a)};
function swi(s,down){said(s);if(learn)return learnSw(s,down);const M=map.filter(m=>m.s===s);if(!M.length)return;const t=performance.now(),o=sws[s];
 // Přepínač, který drží stav, posílá při každém sešlápnutí jen jednu zprávu. Třikrát po sobě rychlé puštění znamená, že stav nedrží.
 if(M[0].l){const q=M[0].q||(M[0].q={n:0,t:0});if(!down&&t-q.t<450){if(++q.n>2){M.forEach(m=>{delete m.l;delete m.q});save('map',map)}return}if(t-q.t>1500)q.n=0;q.t=t;return fire(s,false)}
 if(down){if(o)clearTimeout(o.t);const w=sws[s]={},H=M.some(m=>m.h);if(!H)return fire(s,false);w.t=setTimeout(()=>{w.h=1;fire(s,true)},550)}
 else if(o){clearTimeout(o.t);delete sws[s];if(M.some(m=>m.h)&&!o.h)fire(s,false)}}
const xval=(m,b)=>{const lo=m.lo??0,hi=m.hi??127;let x=hi>lo?(b-lo)/(hi-lo):0;if(m.inv)x=1-x;return Math.min(1,Math.max(0,x*1.06-.03))};
function cc(a,b){const s='c'+a;if(a>119)return;if(learn){said(s,b);return learnCc(s,b)}const m=map.find(m=>m.s===s&&isX(m.a));if(m){said(s,b);return expo(m.a,xval(m,b))}const o=b>=64,M=map.find(m=>m.s===s);if(o||sws[s]||M&&M.l)swi(s,o);else said(s,b)}
// Číslo programu bez přiřazení vybírá zvuk podle pořadí, ale jen dokud si uživatel nepřiřadil vlastní tlačítka: některé pedály posílají program i CC najednou
function prg(a){const s='p'+a;said(s);if(learn){const L=learn;if(L.x||L.s||performance.now()-lrnT<300)return;clearTimeout(L.q);L.q=setTimeout(()=>{if(learn===L&&!L.s)learnDone(s,1)},250);return}if(map.some(m=>m.s===s))return fire(s,false);if(map.some(m=>!isX(m.a)))return;const l=pool();if(l[a])pick(l[a].id)}
function midi([st,a,b]){const t=st&0xf0;if(t===0xb0)cc(a,b);else if(t===0x90||t===0x80)swi('n'+a,t===0x90&&b>0);else if(t===0xc0)prg(a)}
// ---------- učení ----------
let lrnT=0,learn=null;   // {x: čeká na expresní pedál, f: hotovo(zdroj, údaje), p: průběh(0–1)}
const unlearn=()=>{if(learn){clearTimeout(learn.t);clearTimeout(learn.q);clearInterval(learn.i);learn=null}};
function learnDone(s,l){const L=learn;if(!L||L.x)return;unlearn();lrnT=performance.now();L.f(s,{l:l?1:0})}
function learnSw(s,down){const L=learn;if(L.x||performance.now()-lrnT<120)return;if(down){if(L.s&&L.s!==s)return;L.s=s;clearTimeout(L.t);if(L.w)L.w();L.t=setTimeout(()=>learnDone(s,1),1500)}else if(L.s===s)learnDone(s,0)}
function learnCc(s,b){const L=learn,z=(L.z??={}),q=(z[s]??={v:new Set(),lo:127,hi:0});q.v.add(b);q.lo=Math.min(q.lo,b);q.hi=Math.max(q.hi,b);
 if(!L.x){if(q.v.size>3){if(L.s===s){clearTimeout(L.t);L.s=null}if(!q.no){q.no=1;toast('Tohle je expresní pedál. Teď sešlápni přepínač.')}return}return learnSw(s,b>=64)}
 if(q.v.size<4||L.s&&L.s!==s)return;L.s=s;L.b=b;L.at=performance.now();if(L.p)L.p(b/127);L.i??=setInterval(()=>{const q=z[L.s];if(performance.now()-L.at<900)return;if(q.hi-q.lo<40){if(!L.no){L.no=1;L.p&&L.p(L.b/127,1)}return}const d={lo:q.lo,hi:q.hi,inv:L.b<(q.lo+q.hi)/2?1:0};unlearn();L.f(L.s,d)},150)}
function assign(s,a,d={},h=0){const x=isX(a);map=map.filter(m=>m.s!==s||!x&&!isX(m.a)&&!!m.h!==!!h);if(!x)map.forEach(m=>{if(m.s===s){if(d.l)m.l=1;else delete m.l}});map.push({s,a,...(x?{lo:d.lo,hi:d.hi,inv:d.inv}:{...(d.l?{l:1}:{}),...(h?{h:1}:{})})});mapSave()}
// Bez přiřazeného pedálu nesmí zůstat stažená hlasitost
const mapSave=()=>{save('map',map);if(volP<1&&!map.some(m=>m.a==='exp'||m.a==='xvol')){volH=false;volSet(1)}};
const XW='Pedál skoro nemění hodnotu. Zkontroluj, že má stereo (TRS) konektor, a zkus na něm přepínač polarity.';
// ---------- nastavení krok za krokem ----------
const LAY=[['Zvuky a kvákadlo','Na písničky, kde měníš sloku a sólo.',['s0','s2','s3','wah','tap','loop'],['prev','next','tun','byp','fdly','lstop']],
 ['Jako pedalboard','Každé tlačítko zapíná jeden efekt.',['fdrv','fmod','fdly','wah','tap','loop'],['prev','next','tun','sol','byp','lstop']],
 ['Střídání zvuků','Na procházení seznamu zvuků.',['prev','next','sol','wah','tap','loop'],['tun','byp','fdly','fdrv','frev','lstop']]],
 LAS={1:[['next'],['wah']],2:[['next','wah'],['prev','tun']],3:[['prev','next','wah'],['tun','sol','byp']]};
let fw=null;
function foot(){fw={sw:[],x:null,lay:0};footSw()}
const footSheet=(t,...n)=>{sheet(t,n);$('#bs').dataset.foot=1};
function footSw(){const i=fw.sw.length,m=el('p','',`Sešlápni ${i+1}. tlačítko zleva a hned ho pusť.`);m.className='ft';
 const D=el('div','fdots');for(let k=0;k<Math.max(4,i+1);k++)D.append(el('i',k<i?'ok':k===i?'on':'',k+1));
 const n=[D,m];if(!i)n.push(el('p','',N.midiList()?'Připojeno: '+N.midiList():'Pedál zatím nevidím. Bluetooth MIDI nejdřív najdi, pedál na otáčení stránek spáruj v nastavení telefonu.'));if(!i&&!N.midiList())n.push(bt('Najít Bluetooth MIDI pedál',()=>N.midiBluetooth(),'btn w'));
 n.push(bt(i?'Víc tlačítek nemám':'Mám jen expresní pedál',()=>{unlearn();footX()},'btn w'));footSheet('Přepínač',...n);
 learn={w:()=>m.textContent='Mám ho, pusť…',f:(s,d)=>{if(fw.sw.some(x=>x.s===s)){toast('Tohle tlačítko už mám. Jestli posílají všechna totéž, nastav je v aplikaci pedálu.');return footSw()}fw.sw.push({s,...d});N.tick();fw.sw.length<6?footSw():footX()}}}
function footX(){const m=el('p','ft','Přejeď expresním pedálem od paty ke špičce a nech ho sešlápnutý dopředu.'),b=el('div','exp'),i=el('i');i.style.transform='scaleX(0)';b.append(i,el('span','','Pedál'));
 footSheet('Expresní pedál',m,b,bt('Nemám ho',()=>{unlearn();footLay()},'btn w'));
 learn={x:1,p:(v,bad)=>{i.style.transform=`scaleX(${v})`;if(bad)m.textContent=XW},f:(s,d)=>{fw.x={s,...d};N.tick();footLay()}}}
function footLay(){const n=fw.sw.length;if(!n&&!fw.x){shut();return}const few=n&&n<4,L=few?LAS[n]:LAY[fw.lay].slice(2),T=el('div','ftab');
 fw.sw.forEach((x,i)=>{const r=el('div'),h=!x.l&&L[1][i];r.append(el('i','',i+1),el('b','',AN[L[0][i]]));if(h)r.append(el('small','','Podržet: '+AN[h]));T.append(r)});if(fw.x){const r=el('div');r.append(el('i','','↕'),el('b','',n&&L[0].includes('wah')||n&&L[1].includes('wah')?'Hlasitost. Zapnuté kvákadlo ho převezme.':'Kvákadlo, zapne se pohybem'));T.append(r)}
 const N_=[];if(n>=4)N_.push(chips(LAY.map((l,i)=>[l[0],i]),fw.lay,v=>{fw.lay=v;footLay()}),el('p','',LAY[fw.lay][1]));N_.push(T);if(fw.sw.some(x=>x.l))N_.push(el('p','','Některá tlačítka drží stav nebo neposílají puštění, proto na nich dlouhý stisk nejde. V aplikaci pedálu jim můžeš nastavit režim momentary.'));
 N_.push(bt('Použít',()=>{map=[];fw.sw.forEach((x,i)=>{assign(x.s,L[0][i],x);if(!x.l&&L[1][i])assign(x.s,L[1][i],x,1)});if(fw.x)assign(fw.x.s,n?'exp':'xwah',fw.x);mapSave();shut();if(pg==='set')settings();toast('Pedál je nastavený.',1)},'btn w pri'),bt('Začít znovu',foot,'btn w'));footSheet('Co budou dělat',...N_)}
// ---------- část v Nastavení ----------
let addA='wah',addH=0;
function footSec(){const n=[el('p','',mst||(N.midiList()?'Připojeno: '+N.midiList():'USB MIDI pedál stačí zapojit. Bluetooth pedál na otáčení stránek spáruj v nastavení telefonu.')),bt('Nastavit krok za krokem',foot,'btn w pri'),bt('Najít Bluetooth MIDI pedál',()=>N.midiBluetooth(),'btn w'),el('p','','Které zvuky pedál prochází'),chips([['Všechny','all'],['Oblíbené','fav'],['Moje','user']],opt.step,v=>{opt.step=v;save('opt',opt);settings()})];
 for(const m of map){if(!AN[m.a])continue;const r=el('div','it'),b=el('button'),t=el('span');t.append(el('b','',(isX(m.a)?'Expresní pedál: ':'')+AN[m.a]),el('small','',SN(m.s)+(m.h?', podržet':'')+(m.inv?', obráceně':'')));b.append(t);if(isX(m.a))b.onclick=()=>{m.inv=m.inv?0:1;save('map',map);settings();toast('Směr pedálu je otočený.',1)};r.append(b,Object.assign(bt('×',()=>{map=map.filter(y=>y!==m);mapSave();settings()},'x'),{ariaLabel:'Zrušit '+AN[m.a]}));n.push(r)}
 const s=el('select');s.style.width='100%';for(const [g,l] of ACT){const o=document.createElement('optgroup');o.label=g;for(const [v,t] of l)o.append(new Option(t,v));s.append(o)}s.value=addA;s.onchange=()=>{unlearn();addA=s.value;settings()};
 const x=isX(addA),idle=x?'Přiřadit pohybem pedálu':'Přiřadit sešlápnutím',b=bt(learn?'Čekám na pedál…':idle,()=>{if(learn){unlearn();b.textContent=idle;b.classList.remove('pri');return}b.classList.add('pri');b.textContent=x?'Přejeď od paty ke špičce a nech dopředu…':'Teď sešlápni a pusť…';
  learn={x:x?1:0,p:(v,bad)=>{b.textContent=bad?'Rozsah je moc malý, pohni víc':`Pedál ${Math.round(v*100)} %`;if(bad)toast(XW)},f:(z,d)=>{if(d.l&&addH&&!x)toast('Tohle tlačítko neposílá puštění, dlouhý stisk na něm nejde. Přiřadil jsem krátký.');else toast('Přiřazeno.',1);assign(z,addA,d,!x&&addH&&!d.l?1:0);settings()}}},'btn w'+(learn?' pri':''));
 n.push(el('p','','Přidat jednu funkci'),s);if(!x)n.push(chips([['Krátký stisk',0],['Podržet',1]],addH,v=>{addH=v;settings()}));n.push(b,Object.assign(el('p','',lastS?'Poslední signál: '+lastS:'Žádný signál z pedálu zatím nepřišel.'),{id:'mlast'}));return n}
