'use strict';
// Podkresy: vlastní doprovody v náladě známých sól. Akordy jsou zapsané v půltónech od tóniny, takže jdou transponovat.
if(typeof require!=='undefined')Object.assign(globalThis,require('./skola.js'));
const PKEY=['C','C♯','D','E♭','E','F','F♯','G','G♯','A','B','H'],KSH=['C','C♯','D','D♯','E','F','F♯','G','G♯','A','B','H'],KFL=['C','D♭','D','E♭','E','F','G♭','G','A♭','A','B','H'],keyN=(k,min)=>(min?[0,2,3,5,7,10]:[1,3,5,8,10]).includes(k)?KFL:KSH,QN={'':'','m':'m','7':'7','m7':'m7','5':'5','h':'m7♭5'};
// tvary barré akordů: [od struny E], [od struny A]; čísla jsou pražce nad ukazovákem, null = nehrát
const SHP={'':[[0,2,2,1,0,0],[null,0,2,2,2,0]],m:[[0,2,2,0,0,0],[null,0,2,2,1,0]],'7':[[0,2,0,1,0,0],[null,0,2,0,2,0]],m7:[[0,2,0,0,0,0],[null,0,2,0,1,0]],h:[[0,1,0,0,null,null],[null,0,1,0,1,null]],'5':[[0,2,2,null,null,null],[null,0,2,2,null,null]]};
function voice(pc,q){const e=(pc-4+12)%12,a=(pc-9+12)%12,[f,s]=e<=a?[e,0]:[a,1];return SHP[q][s].map((x,i)=>x===null?null:{s:6-i,m:OPN[5-i]+f+x}).filter(Boolean)}
const bassM=pc=>28+(pc-4+12)%12;
// doprovodná kytara: funkce dostane akord a začátek taktu, vrací noty [čas, délka, struna, výška, síla, příznaky]
const strum=(c,t,d,v,up,f=0)=>(up?c.slice().reverse().slice(0,4):c).map((n,i)=>[t+i*.012,d-i*.012,n.s,n.m,v,f]);
const GT={
 arp12:(c,t)=>{const o=c.length>5?[0,2,3,4,3,2,1,2,3,4,3,2]:[0,1,2,3,2,1,0,1,2,3,2,1];return o.map((k,i)=>{const n=c[Math.min(k,c.length-1)];return[t+i/3,1/3,n.s,n.m,i%6?.62:.85,64]})},
 arp8:(c,t)=>{const o=c.length>5?[0,2,3,4,5,4,3,2]:[0,1,2,3,4,3,2,1];return o.map((k,i)=>{const n=c[Math.min(k,c.length-1)];return[t+i/2,.5,n.s,n.m,i%4?.62:.82,64]})},
 pad:(c,t)=>[...strum(c,t,2.5,.8),...strum(c,t+2.5,.5,.5,1),...strum(c,t+3,1,.62)],
 str12:(c,t)=>[...strum(c,t,1.33,.85),...strum(c,t+4/3,.33,.5,1),...strum(c,t+5/3,.33,.6),...strum(c,t+2,1.33,.75),...strum(c,t+10/3,.33,.5,1),...strum(c,t+11/3,.33,.6)],
 stab12:(c,t)=>{const h=c.slice(-4);return[1,3].flatMap(b=>[...strum(h,t+b,.3,.8),...strum(h,t+b+2/3,.28,.5,1)])},
 str8:(c,t)=>[[0,1,.85,0],[1,.5,.7,0],[1.5,1,.55,1],[2.5,.5,.6,1],[3,.5,.75,0],[3.5,.5,.55,1]].flatMap(([a,d,v,u])=>strum(c,t+a,d,v,u)),
 hold:(c,t)=>[...strum(c.slice(0,3),t,2,1),...strum(c.slice(0,3),t+2,1.5,.9),...strum(c.slice(0,3),t+3.5,.5,.8)],
 pow8:(c,t)=>[0,1,2,3,4,5,6,7].flatMap(i=>strum(c.slice(0,3),t+i/2,.5,i%2?.75:.92)),
 chug:(c,t,q)=>[0,1,2,3,4,5,6,7].flatMap(i=>i%8===0||i===3||i===6?strum(c.slice(0,3),t+i/2,.5,1):strum(c.slice(0,1),t+i/2,.5,.85,0,1)),
 rock:(c,t)=>[[0,.5],[1,.5],[1.5,1],[3,.5],[3.5,.5]].flatMap(([a,d])=>strum(c.slice(0,3),t+a,d,.95)),
 boog:(c,t)=>[0,1,2,3].flatMap(b=>{const r=c[0],k=c[1],x=b%2?2:0;return[[t+b,.62,r.s,r.m,.85,0],[t+b,.62,k.s,k.m+x,.85,0],[t+b+2/3,.3,r.s,r.m,.6,0],[t+b+2/3,.3,k.s,k.m+x,.6,0]]}),
 funk:(c,t)=>{const h=c.slice(-4);return[0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15].flatMap(i=>[0,3,6,10,13].includes(i)?strum(h,t+i/4,.22,i%4?.75:.95,i%2):h.slice(-3).map(n=>[t+i/4,.2,n.s,45,.4,16]))},
 none:()=>[]};
const BS={
 long:(r,t)=>[[t,2,r,1],[t+2,1.5,r,.85],[t+3.5,.5,r+7,.8]],
 bal12:(r,t)=>[[t,1.6,r,1],[t+5/3,.33,r,.7],[t+2,1.3,r+7,.85],[t+10/3,.66,r+12,.7]],
 e8:(r,t)=>[0,1,2,3,4,5,6,7].map(i=>[t+i/2,.46,r,i%2?.8:.95]),
 rock:(r,t)=>[[t,.9,r,1],[t+1.5,.45,r,.85],[t+2,.9,r,.95],[t+3,.45,r+7,.85],[t+3.5,.45,r+10,.8]],
 walk:(r,t)=>[[t,.95,r,1],[t+1,.95,r+4,.85],[t+2,.95,r+7,.9],[t+3,.62,r+9,.85],[t+11/3,.3,r+7,.6]],
 funk:(r,t)=>[[t,.4,r,1],[t+.75,.2,r,.8],[t+1.5,.4,r+12,.8],[t+2.25,.2,r,.85],[t+2.75,.2,r+10,.8],[t+3.25,.3,r+7,.8],[t+3.75,.2,r,.7]],
 six:(r,t)=>[[t,1.4,r,1],[t+1.5,.45,r,.8],[t+2,1.4,r+7,.85],[t+3.5,.45,r+5,.75]],
 none:()=>[]};
// bicí: 0 kopák, 1 virbl, 2 hihat, 3 otevřená hihat, 4 crash, 6 ride, 7 hrana virblu, 8 tichý virbl
const st=(k,g,n,v=1)=>g.split('').map((x,i)=>x==='.'?0:[i*4/n,k,x==='X'?v:v*.62]).filter(Boolean);
const DR={
 b12:()=>[...st(0,'X....x......',12),...st(7,'......X.....',12,.8),...st(6,'x.xx.xx.xx.x',12,.62)],
 b12f:()=>[...st(0,'X....xX....x',12),...st(1,'...X.....X..',12),...st(3,'X..X..X..X..',12,.6)],
 blues:()=>[...st(0,'X.....X.x...',12),...st(1,'...X.....X..',12,.85),...st(2,'xxxxxxxxxxxx',12,.75)],
 bal:()=>[...st(0,'X.........X.....',16),...st(7,'....X.......X...',16,.8),...st(2,'x.x.x.x.x.x.x.x.',16,.7)],
 balf:()=>[...st(0,'X.......X.X.....',16),...st(1,'....X.......X...',16),...st(6,'X.x.X.x.X.x.X.x.',16,.7)],
 rock:()=>[...st(0,'X.......X.X.....',16),...st(1,'....X.......X...',16),...st(2,'X.x.X.x.X.x.X.x.',16)],
 shuf:()=>[...st(0,'X..x..X..x..',12),...st(1,'...X.....X..',12),...st(2,'X.xX.xX.xX.x',12,.9)],
 punk:()=>[...st(0,'X...X...X...X...',16),...st(1,'..X...X...X...X.',16,.95),...st(3,'X...X...X...X...',16,.65)],
 metal:()=>[...st(0,'X.xxX.xxX.xxX.xx',16),...st(1,'....X.......X...',16),...st(3,'X...X...X...X...',16,.65)],
 funk:()=>[...st(0,'X..x..x...x.....',16),...st(1,'....X..x.x..X..x',16,.9),...st(2,'xxxxxxxxxxxxxxxx',16,.6)],
 none:()=>[]};
const FILL12=()=>[...st(1,'......xxXXXX',12,.9),...st(0,'X...........',12)],FILL16=()=>[...st(1,'........X.xxXXXX',16,.9),...st(0,'X.......X.......',16)];
// k = tónina (0 = C), prog: "stupeň v půltónech + druh", | odděluje takty, čárka dělí takt napůl; části: [prog, kytara, basa, bicí, zvuk se bere z typu g]
const b12A='0:7|5:7|0:7|0:7|5:7|5:7|0:7|0:7|7:7|5:7|0:7|7:7';
const PODK=[
 {id:'metbal',n:'Metalová balada',l:'K sólům typu Nothing Else Matters',k:4,min:1,b:46,lo:38,hi:62,g:1,m:12,s:'hammett',a:[['0:m|8:|3:|10:|0:m|8:|5:m|7:7','arp12','bal12','b12'],['0:m|8:|3:|10:|0:m|8:|5:m|7:7','str12','bal12','b12f']],t:'První polovina je tichá, druhá zesílí. Sólo stav stejně: málo tónů, pak víc.'},
 {id:'hrbal',n:'Hardrocková balada',l:'K sólům typu November Rain',k:9,min:1,b:74,lo:58,hi:92,g:1,m:16,s:'slash-solo',a:[['0:m|8:|3:|10:|0:m|8:|10:|10:','arp8','long','bal'],['0:m|8:|3:|10:|0:m|8:|10:|7:','hold','six','balf']],t:'Dlouhé dotahy a vibrato. Větu začni až na druhé době.'},
 {id:'prog',n:'Pomalý psychedelický rock',l:'K sólům typu Comfortably Numb',k:11,min:1,b:64,lo:50,hi:80,g:0,m:16,s:'gilmour',a:[['0:m|0:m|10:|10:|8:|8:|5:m|0:m','pad','six','bal'],['0:m|0:m|10:|10:|8:|10:|5:m|7:m','pad','six','balf']],t:'Hodně místa. Tón nech doznít celý takt.'},
 {id:'smutne',n:'Smutný kruh akordů',l:'K sólům typu Still Got the Blues',k:9,min:1,b:62,lo:48,hi:80,g:0,m:16,s:'page-santana',a:[['5:m7|10:7|3:|8:|2:h|7:7|0:m|0:m','arp8','long','bal'],['5:m7|10:7|3:|8:|2:h|7:7|0:m|7:7','pad','six','balf']],t:'Nad předposledním akordem zvyš sedmý tón stupnice o pražec. To je ten bolavý tón.'},
 {id:'blues12',n:'Pomalé blues',l:'Jako B. B. King a Stevie Ray Vaughan',k:9,min:1,b:58,lo:44,hi:80,g:0,m:12,s:'king',a:[[b12A,'stab12','walk','blues']],t:'Zahraj větu, pauzu, stejnou větu a pak odpověď. Čtyři takty na každou.'},
 {id:'boogie',n:'Rokenrol shuffle',l:'Jako ZZ Top a SRV',k:4,min:1,b:126,lo:96,hi:160,g:1,m:12,s:'srv',a:[[b12A.replace('5:7|0:7|0:7','0:7|0:7|0:7'),'boog','walk','shuf']],t:'Durovou a mollovou pentatoniku můžeš míchat.'},
 {id:'hard',n:'Hard rock',l:'Jako AC/DC a Guns N’ Roses',k:9,min:1,b:118,lo:92,hi:140,g:1,m:16,s:'angus',a:[['0:5|0:5|5:5|3:5,5:5|0:5|0:5|10:5|5:5,10:5','rock','rock','rock']],t:'Rytmus v sólu musí být stejně pevný jako riff.'},
 {id:'metal',n:'Metal',l:'Jako Metallica a Zakk Wylde',k:4,min:1,b:120,lo:90,hi:160,g:2,m:16,s:'zakk-solo',a:[['0:5|0:5|1:5|0:5|0:5|0:5|3:5|5:5,6:5','chug','e8','metal']],t:'Nízký druhý stupeň dává temnotu. Zkus tón o pražec nad základním.'},
 {id:'punk',n:'Punkrock',l:'Jako Blink-182, NOFX a Green Day',k:7,min:0,b:168,lo:130,hi:200,g:2,m:16,s:'blink',a:[['0:5|7:5|9:5|5:5|0:5|7:5|9:5|5:5','pow8','e8','punk']],t:'Místo běhů hraj melodii v oktávách. Zpívatelnou.'},
 {id:'kral',n:'Královská balada',l:'Jako Brian May a Queen',k:2,min:0,b:60,lo:48,hi:76,g:0,m:12,s:'may',a:[['0:|9:m|5:|7:|0:|9:m|5:,7:|0:','str12','bal12','b12'],['0:|9:m|5:|7:|4:m|9:m|5:,7:|0:','str12','bal12','b12f']],t:'Hraj melodii, kterou by šlo zazpívat, a pak k ní přidej tercii.'},
 {id:'jih',n:'Jižanský rock',l:'Jako Lynyrd Skynyrd a Allman Brothers',k:2,min:0,b:98,lo:80,hi:120,g:1,m:16,s:'s-rock',a:[['0:|10:|5:|5:|0:|10:|5:|5:','str8','rock','rock']],t:'Durová pentatonika. Na druhém akordu zkus tón o dva pražce pod základním.'},
 {id:'funk',n:'Funk',l:'Jako John Frusciante a Santana',k:4,min:1,b:98,lo:80,hi:116,g:0,m:16,s:'frusciante',a:[['0:m7|5:7|0:m7|5:7|0:m7|5:7|0:m7|5:7','funk','funk','funk']],t:'Dórská nálada: k pentatonice přidej vyšší šestý tón.'}];
const chN=(key,c,min)=>{const [d,q]=c.split(':');return keyN(key,min)[(key+ +d)%12]+QN[q||'']};
function podkBars(p){return p.a.flatMap(a=>a[0].split('|').map((b,i,l)=>({c:b.split(','),g:a[1],b:a[2],d:a[3],end:i===l.length-1,st:i===0})))}
function podkText(p,semi,bpm,mix){const key=(p.k+semi+120)%12,B=podkBars(p),o=[`${B.length*4} ${bpm} ${p.g} ${mix.g} ${mix.b} ${mix.d}`],f=x=>+x.toFixed(4);
 B.forEach((b,i)=>{const t=i*4,n=b.c.length;b.c.forEach((c,j)=>{const [d,q]=c.split(':'),pc=(key+ +d)%12,v=voice(pc,q||''),a=t+j*4/n,z=a+4/n,cut=(e,at,ln)=>e.filter(x=>x[at]>=a-1e-6&&x[at]<z-1e-6).map(x=>{const y=x.slice();y[ln]=Math.min(y[ln],z-y[at]);return y});
   for(const x of cut(GT[b.g](v,t),0,1))o.push(`g ${f(x[0])} ${f(Math.max(.05,x[1]))} ${x[2]} ${x[3]} ${x[4]} ${x[5]} 0`);const r=bassM(pc);for(const x of cut(BS[b.b](r,t),0,1))o.push(`b ${f(x[0])} ${f(x[1])} ${x[2]>50?x[2]-12:x[2]} ${x[3]}`)});
  const dr=b.end&&b.d!=='none'?(p.m===12?FILL12():FILL16()):DR[b.d]();if(b.st)dr.push([0,4,.75]);for(const x of dr)o.push(`d ${f(t+x[0])} ${x[1]} ${f(x[2])}`)});
 return o.join('\n')}
// kde hrát: první poloha pentatoniky na struně E
function podkBox(p,semi){const key=(p.k+semi+120)%12;let r=(key-4+12)%12,f=p.min?r:r-3;if(f<1)f+=12;return{key,f,min:p.min,dots:[[6,0,p.min],[6,3,!p.min],[5,0],[5,p.min?2:2],[4,0],[4,2,p.min],[3,0,!p.min],[3,2],[2,0],[2,3],[1,0,p.min],[1,3,!p.min]].map(([s,d])=>{const m=OPN[s-1]+f+d;return{s,f:f+d,root:m%12===key}}),name:`${keyN(key,p.min)[key]} ${p.min?'moll':'dur'} pentatonika`}}
if(typeof module!=='undefined')module.exports={PODK,podkText,podkBox,podkBars,chN,voice,PKEY,keyN};
