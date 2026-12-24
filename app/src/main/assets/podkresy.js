'use strict';
// Podkresy: vlastní doprovody v náladě známých sól. Akordy jsou zapsané v půltónech od tóniny, takže jdou transponovat.
if(typeof require!=='undefined')Object.assign(globalThis,require('./skola.js'));
const PKEY=['C','C♯','D','E♭','E','F','F♯','G','G♯','A','B','H'],KSH=['C','C♯','D','D♯','E','F','F♯','G','G♯','A','B','H'],KFL=['C','D♭','D','E♭','E','F','G♭','G','A♭','A','B','H'],keyN=(k,min)=>(min?[0,2,3,5,7,10]:[1,3,5,8,10]).includes(k)?KFL:KSH,QN={'':'','m':'m','7':'7','m7':'m7','5':'5','h':'m7♭5',M:'maj7',x:'7♯9',s:'sus2'};
// tvary barré akordů: [od struny E], [od struny A]; čísla jsou pražce nad ukazovákem, null = nehrát
const SHP={'':[[0,2,2,1,0,0],[null,0,2,2,2,0]],m:[[0,2,2,0,0,0],[null,0,2,2,1,0]],'7':[[0,2,0,1,0,0],[null,0,2,0,2,0]],m7:[[0,2,0,0,0,0],[null,0,2,0,1,0]],h:[[0,1,0,0,null,null],[null,0,1,0,1,null]],'5':[[0,2,2,null,null,null],[null,0,2,2,null,null]],M:[[0,2,1,1,0,0],[null,0,2,1,2,0]],s:[[0,2,4,4,0,0],[null,0,2,2,0,0]],x:[[0,2,0,1,3,3]]};
function voice(pc,q){const e=(pc-4+12)%12,a=(pc-9+12)%12,[f,s]=e<=a||!SHP[q][1]?[e,0]:[a,1];return SHP[q][s].map((x,i)=>x===null?null:{s:6-i,m:OPN[5-i]+f+x}).filter(Boolean)}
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
 arp16:(c,t)=>[0,1,2,3,4,3,2,1,0,1,2,3,4,3,2,1].map((k,i)=>{const n=c[Math.min(k?k+c.length-5:0,c.length-1)];return[t+i/4,.5,n.s,n.m,i%4?.55:.8,64]}),
 slow:(c,t)=>strum(c.slice(0,3),t,4,1),
 pm8:(c,t)=>[0,1,2,3,4,5,6,7].flatMap(i=>i===0||i===5?strum(c.slice(0,3),t+i/2,.5,.95):strum(c.slice(0,2),t+i/2,.45,.82,0,1)),
 gal:(c,t)=>[0,1,2,3].flatMap(i=>[...(i===0?strum(c.slice(0,3),t,.5,1):strum(c.slice(0,1),t+i,.5,.92,0,1)),...strum(c.slice(0,1),t+i+.5,.25,.75,0,1),...strum(c.slice(0,1),t+i+.75,.25,.8,0,1)]),
 boog8:(c,t)=>[0,1,2,3,4,5,6,7].flatMap(i=>{const a=c[0],k=c[1],x=(i>>1)%2?2:0;return[[t+i/2,.45,a.s,a.m,i%2?.68:.88,0],[t+i/2,.45,k.s,k.m+x,i%2?.68:.88,0]]}),
 trav:(c,t)=>{const h=c.slice(-3);return[[0,c[0]],[1,c[1]],[2,c[0]],[3,c[1]]].map(([a,n])=>[t+a,.9,n.s,n.m,.85,0]).concat([[.5,0],[1.5,1],[2,2],[2.5,1],[3.5,0]].map(([a,k])=>[t+a,.6,h[k].s,h[k].m,.6,64]))},
 skank:(c,t)=>[.5,1.5,2.5,3.5].flatMap(a=>strum(c.slice(-4),t+a,.17,.85)),
 four:(c,t)=>[0,1,2,3].flatMap(a=>strum(c.slice(-4),t+a,a%2?.35:.6,a%2?.72:.58)),
 bossa:(c,t)=>[[0,.9],[1.5,.9],[3,.7]].flatMap(([a,d])=>strum(c.slice(-4),t+a,d,.68)).concat([[t,1.4,c[0].s,c[0].m,.7,0],[t+2,1.4,c[0].s,c[0].m,.62,0]]),
 lat:(c,t)=>[[0,.4,.85],[.75,.2,.6],[1.5,.4,.8],[2.25,.2,.55],[2.5,.4,.75],[3.25,.6,.8]].flatMap(([a,d,v],i)=>strum(c.slice(-4),t+a,d,v,i%2)),
 hen:(c,t)=>[[t,.5,c[0].s,c[0].m,1,0],...strum(c.slice(-4),t+.5,.75,.85),...strum(c.slice(-4),t+1.5,.3,.7,1),[t+2,.5,c[0].s,c[0].m,.95,0],[t+2.5,.25,c[0].s,c[0].m,.7,1],...strum(c.slice(-4),t+2.75,.5,.8),...strum(c.slice(-4),t+3.5,.4,.65,1)],
 none:()=>[]};
const TERC=q=>/^(m|h|x)/.test(q)?3:4,BS={
 long:(r,t)=>[[t,2,r,1],[t+2,1.5,r,.85],[t+3.5,.5,r+7,.8]],
 bal12:(r,t)=>[[t,1.6,r,1],[t+5/3,.33,r,.7],[t+2,1.3,r+7,.85],[t+10/3,.66,r+12,.7]],
 e8:(r,t)=>[0,1,2,3,4,5,6,7].map(i=>[t+i/2,.46,r,i%2?.8:.95]),
 rock:(r,t)=>[[t,.9,r,1],[t+1.5,.45,r,.85],[t+2,.9,r,.95],[t+3,.45,r+7,.85],[t+3.5,.45,r+10,.8]],
 walk:(r,t,q)=>[[t,.95,r,1],[t+1,.95,r+TERC(q),.85],[t+2,.95,r+(q==='h'?6:7),.9],[t+3,.62,r+(q[0]==='m'||q==='h'?10:9),.85],[t+11/3,.3,r+(q==='h'?6:7),.6]],
 slow:(r,t)=>[[t,3.9,r,1]],
 gal:(r,t)=>[0,1,2,3].flatMap(i=>[[t+i,.45,r,1],[t+i+.5,.22,r,.8],[t+i+.75,.22,r,.8]]),
 rf:(r,t)=>[[t,1.6,r,1],[t+2,1.6,r+7,.88],[t+3.5,.45,r,.6]],
 regg:(r,t)=>[[t,.7,r,1],[t+1,.45,r+7,.8],[t+2,.7,r+12,.95],[t+3,.45,r+7,.8],[t+11/3,.3,r,.75]],
 bossa:(r,t)=>[[t,1.4,r,.95],[t+1.5,.45,r+7,.75],[t+2,1.4,r+7,.9],[t+3.5,.45,r,.7]],
 lat:(r,t)=>[[t,.7,r,1],[t+1.5,.9,r+7,.9],[t+2.5,.45,r+7,.7],[t+3,.9,r+12,.9]],
 okt:(r,t)=>[0,1,2,3].flatMap(i=>[[t+i,.4,r,.95],[t+i+.5,.4,r+12,.75]]),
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
 half:()=>[...st(0,'X.........X.....',16),...st(1,'........X.......',16),...st(3,'X...X...X...X...',16,.62)],
 thr:()=>[...st(0,'X.X.X.X.X.X.X.X.',16,.9),...st(1,'....X.......X...',16),...st(6,'X.x.X.x.X.x.X.x.',16,.65)],
 gal:()=>[...st(0,'X.xxX.xxX.xxX.xx',16,.9),...st(1,'....X.......X...',16),...st(2,'X.x.X.x.X.x.X.x.',16,.8)],
 stad:()=>[...st(0,'X...X...X...X...',16),...st(1,'....X.......X...',16),...st(2,'x.X.x.X.x.X.x.X.',16,.85)],
 grg:()=>[...st(0,'X..X......X.....',16),...st(1,'....X.......X...',16),...st(3,'X...X...X...X...',16,.72)],
 rnr:()=>[...st(0,'X.......X.X.....',16),...st(1,'....X.......X...',16),...st(6,'X.x.X.x.X.x.X.x.',16,.75)],
 train:()=>[...st(8,'XxxxXxxxXxxxXxxx',16,.8),...st(1,'....X.......X...',16,.6),...st(0,'X...X...X...X...',16,.75)],
 regg:()=>[...st(0,'......X.....',12),...st(7,'......X.....',12),...st(2,'X.xX.xX.xX.x',12,.75)],
 swing:()=>[...st(6,'X..X.xX..X.x',12,.8),...st(2,'...X.....X..',12,.7),...st(0,'x.....x.....',12,.6)],
 bossa:()=>[...st(0,'X..xX..xX..xX..x',16,.65),...st(7,'X..X..X...X..X..',16,.7),...st(2,'x.x.x.x.x.x.x.x.',16,.75)],
 lat:()=>[...st(0,'X...X...X...X...',16,.8),...st(7,'X..X..X...X.X...',16,.8),...st(6,'X.xxX.xxX.xxX.xx',16,.6)],
 none:()=>[]};
const FILL12=()=>[...st(1,'......xxXXXX',12,.9),...st(0,'X...........',12)],FILL16=()=>[...st(1,'........X.xxXXXX',16,.9),...st(0,'X.......X.......',16)];
// k = tónina (0 = C), prog: "stupeň v půltónech + druh", | odděluje takty, čárka dělí takt napůl; části: [prog, kytara, basa, bicí, zvuk se bere z typu g]
const b12A='0:7|5:7|0:7|0:7|5:7|5:7|0:7|0:7|7:7|5:7|0:7|7:7';
const PODK=[
 {id:'metbal',c:'bal',n:'Metalová balada',l:'K sólům typu Nothing Else Matters',k:4,min:1,b:46,lo:38,hi:62,g:1,m:12,s:'hammett',a:[['0:m|8:|3:|10:|0:m|8:|5:m|7:7','arp12','bal12','b12'],['0:m|8:|3:|10:|0:m|8:|5:m|7:7','str12','bal12','b12f']],t:'První polovina je tichá, druhá zesílí. Sólo stav stejně: málo tónů, pak víc.'},
 {id:'hrbal',c:'bal',n:'Hardrocková balada',l:'K sólům typu November Rain',k:9,min:1,b:74,lo:58,hi:92,g:1,m:16,s:'slash-solo',a:[['0:m|8:|3:|10:|0:m|8:|10:|10:','arp8','long','bal'],['0:m|8:|3:|10:|0:m|8:|10:|7:','hold','six','balf']],t:'Dlouhé dotahy a vibrato. Větu začni až na druhé době.'},
 {id:'prog',c:'bal',n:'Pomalý psychedelický rock',l:'K sólům typu Comfortably Numb',k:11,min:1,b:64,lo:50,hi:80,g:0,m:16,s:'gilmour',a:[['0:m|0:m|10:|10:|8:|8:|5:m|0:m','pad','six','bal'],['0:m|0:m|10:|10:|8:|10:|5:m|7:m','pad','six','balf']],t:'Hodně místa. Tón nech doznít celý takt.'},
 {id:'smutne',c:'bal',n:'Smutný kruh akordů',l:'K sólům typu Still Got the Blues',k:9,min:1,b:62,lo:48,hi:80,g:0,m:16,s:'page-santana',a:[['5:m7|10:7|3:|8:|2:h|7:7|0:m|0:m','arp8','long','bal'],['5:m7|10:7|3:|8:|2:h|7:7|0:m|7:7','pad','six','balf']],t:'Nad předposledním akordem zvyš sedmý tón stupnice o pražec. To je ten bolavý tón.'},
 {id:'blues12',c:'blu',n:'Pomalé blues',l:'Jako B. B. King a Stevie Ray Vaughan',k:9,min:1,b:58,lo:44,hi:80,g:0,m:12,s:'king',a:[[b12A,'stab12','walk','blues']],t:'Zahraj větu, pauzu, stejnou větu a pak odpověď. Čtyři takty na každou.'},
 {id:'boogie',c:'blu',n:'Rokenrol shuffle',l:'Jako ZZ Top a SRV',k:4,min:1,b:126,lo:96,hi:160,g:1,m:12,s:'srv',a:[[b12A.replace('5:7|0:7|0:7','0:7|0:7|0:7'),'boog','walk','shuf']],t:'Durovou a mollovou pentatoniku můžeš míchat.'},
 {id:'hard',c:'rock',n:'Hard rock',l:'Jako AC/DC a Guns N’ Roses',k:9,min:1,b:118,lo:92,hi:140,g:1,m:16,s:'angus',a:[['0:5|0:5|5:5|3:5,5:5|0:5|0:5|10:5|5:5,10:5','rock','rock','rock']],t:'Rytmus v sólu musí být stejně pevný jako riff.'},
 {id:'metal',c:'met',n:'Metal',l:'Jako Metallica a Zakk Wylde',k:4,min:1,b:120,lo:90,hi:160,g:2,m:16,s:'zakk-solo',a:[['0:5|0:5|1:5|0:5|0:5|0:5|3:5|5:5,6:5','chug','e8','metal']],t:'Nízký druhý stupeň dává temnotu. Zkus tón o pražec nad základním.'},
 {id:'punk',c:'rock',n:'Punkrock',l:'Jako Blink-182, NOFX a Green Day',k:7,min:0,b:168,lo:130,hi:200,g:2,m:16,s:'blink',a:[['0:5|7:5|9:5|5:5|0:5|7:5|9:5|5:5','pow8','e8','punk']],t:'Místo běhů hraj melodii v oktávách. Zpívatelnou.'},
 {id:'kral',c:'bal',n:'Královská balada',l:'Jako Brian May a Queen',k:2,min:0,b:60,lo:48,hi:76,g:0,m:12,s:'may',a:[['0:|9:m|5:|7:|0:|9:m|5:,7:|0:','str12','bal12','b12'],['0:|9:m|5:|7:|4:m|9:m|5:,7:|0:','str12','bal12','b12f']],t:'Hraj melodii, kterou by šlo zazpívat, a pak k ní přidej tercii.'},
 {id:'jih',c:'rock',n:'Jižanský rock',l:'Jako Lynyrd Skynyrd a Allman Brothers',k:2,min:0,b:98,lo:80,hi:120,g:1,m:16,s:'s-rock',a:[['0:|10:|5:|5:|0:|10:|5:|5:','str8','rock','rock']],t:'Durová pentatonika. Na druhém akordu zkus tón o dva pražce pod základním.'},
 {id:'funk',c:'gr',n:'Funk',l:'Jako John Frusciante a Santana',k:4,min:1,b:98,lo:80,hi:116,g:0,m:16,s:'frusciante',a:[['0:m7|5:7|0:m7|5:7|0:m7|5:7|0:m7|5:7','funk','funk','funk']],t:'Dórská nálada: k pentatonice přidej vyšší šestý tón.',mod:'dor'},
 {id:'osud',c:'bal',n:'Osudový závěr',l:'K sólům typu Fade to Black',k:11,min:1,b:116,lo:80,hi:150,g:2,m:16,s:'hammett',a:[['0:5|8:5|10:5|0:5|0:5|8:5|5:5|7:5','pm8','e8','stad'],['0:5|8:5|10:5|0:5|0:5|8:5|5:5|7:5','pow8','e8','rock']],t:'Prvních osm taktů zpívej, dalších osm zrychli.'},
 {id:'kruh',c:'bal',n:'Barokní kruh',l:'K sólům typu Mr. Crowley',k:2,min:1,b:88,lo:60,hi:120,g:1,m:16,s:'zakk-solo',a:[['0:m|5:m|10:|3:|8:|2:h|7:7|0:m','arp8','six','bal'],['0:m|5:m|10:|3:|8:|2:h|7:7|0:m','hold','e8','balf']],t:'Ke každému akordu zahraj jeho tři tóny. Sólo se pak skládá samo.',mod:'harm'},
 {id:'kadence',c:'bal',n:'Španělský sestup',l:'K sólům typu Hotel California a Sultans of Swing',k:9,min:1,b:112,lo:80,hi:150,g:0,m:16,s:'s-cisty',a:[['0:m|10:|8:|7:|0:m|10:|8:|7:7','str8','six','rock']],t:'Nad posledním akordem zvyš sedmý tón o pražec.',mod:'harm'},
 {id:'dur',c:'bal',n:'Rocková balada v dur',l:'K sólům typu Knockin’ on Heaven’s Door',k:7,min:0,b:70,lo:54,hi:92,g:1,m:16,s:'slash-solo',a:[['0:|5:|9:m|7:|0:|5:|2:m|7:','arp8','long','bal'],['0:|5:|9:m|7:|0:|5:|2:m|7:','hold','six','balf']],t:'Durová pentatonika a dlouhé dotahy. Nespěchej na druhou půlku.'},
 {id:'ctyri',c:'bal',n:'Čtyři akordy',l:'Základ stovek rockových a popových písniček',k:0,min:0,b:88,lo:66,hi:130,g:0,m:16,s:'s-rock',a:[['0:|7:|9:m|5:|0:|7:|9:m|5:','str8','six','balf']],t:'Najdi melodii ze tří tónů a jen měň, na kterém skončíš.'},
 {id:'sneni',c:'bal',n:'Snění',l:'Jako Joe Satriani',k:11,min:0,b:92,lo:70,hi:112,g:0,m:16,s:'satriani',a:[['0:M|5:M|0:M|5:M|9:m7|7:|5:M|7:','arp16','long','bal'],['0:M|5:M|0:M|5:M|9:m7|7:|5:M|7:','arp16','six','balf']],t:'Legato a dlouhé tóny. Zkus celou větu na jednu strunu.'},
 {id:'post',c:'bal',n:'Rozlehlé plochy',l:'Jako U2 a post-rock',k:2,min:0,b:84,lo:64,hi:120,g:0,m:16,s:'edge',a:[['0:s|0:s|9:m7|9:m7|5:M|5:M|7:s|7:s','arp16','slow','bal'],['0:s|0:s|9:m7|9:m7|5:M|5:M|7:s|7:s','arp16','e8','balf']],t:'Nech pracovat ozvěnu. Jeden tón na takt stačí.'},
 {id:'soul',c:'bal',n:'Soulová balada',l:'Jako Queen a gospel',k:8,min:0,b:56,lo:44,hi:72,g:0,m:12,s:'may',a:[['0:|4:7|9:m|5:|0:|9:7|2:m7|7:7','str12','bal12','b12'],['0:|4:7|9:m|5:|0:|9:7|2:m7|7:7','str12','bal12','b12f']],t:'Nad dominantními akordy hledej tón o pražec výš, než čekáš.'},
 {id:'stadion',c:'rock',n:'Stadionový rock',l:'Jako Bon Jovi a Boston',k:7,min:0,b:124,lo:100,hi:150,g:1,m:16,s:'s-lead',a:[['0:|0:|5:|5:|9:m|7:|5:|7:','pm8','e8','stad'],['0:|0:|5:|5:|9:m|7:|5:|7:','rock','e8','rock']],t:'Hraj refrén, který si diváci zapamatují.'},
 {id:'osmdes',c:'rock',n:'Osmdesátky',l:'K sólům typu The Final Countdown',k:6,min:1,b:118,lo:90,hi:140,g:0,m:16,s:'s-lead',a:[['0:m|8:|5:m|7:|0:m|8:|10:|7:7','arp16','okt','stad']],t:'Ideální na střídavé trsání: osm tónů na dobu a půl, pak dlouhý tón.'},
 {id:'hendrix',c:'rock',n:'Psychedelický blues rock',l:'Jako Jimi Hendrix',k:4,min:1,b:96,lo:76,hi:120,g:1,m:16,s:'hendrix',a:[['0:x|0:x|3:|5:|0:x|0:x|10:,5:|0:x','hen','rock','rnr']],t:'Pentatonika, dotahy a kvákadlo. Mezi větami hraj kousky akordů.'},
 {id:'bluesrock',c:'rock',n:'Blues rock',l:'Jako Cream a Led Zeppelin',k:9,min:1,b:104,lo:80,hi:130,g:1,m:16,s:'clapton',a:[['0:7|0:7|5:7|0:7|0:7|0:7|7:7,5:7|0:7','rock','rock','rock']],t:'Střídej mollovou a durovou pentatoniku po dvou taktech.'},
 {id:'rokenrol',c:'rock',n:'Rokenrol',l:'Jako Chuck Berry',k:9,min:0,b:160,lo:120,hi:190,g:1,m:16,s:'s-rocknroll',a:[[b12A,'boog8','walk','rnr']],t:'Dvojhmaty na dvou tenkých strunách a krátké skluzy.'},
 {id:'grunge',c:'rock',n:'Grunge',l:'Jako Nirvana a Pearl Jam',k:5,min:1,b:114,lo:90,hi:136,g:2,m:16,s:'s-grunge',a:[['0:5|8:5|3:5|5:5|0:5|8:5|1:5|1:5','pm8','e8','bal'],['0:5|8:5|3:5|5:5|0:5|8:5|1:5|1:5','pow8','e8','grg']],t:'Tichá část a výbuch. Sólo může být jednoduché a špinavé.'},
 {id:'doom',c:'met',n:'Doom',l:'Jako Black Sabbath',k:2,min:1,b:64,lo:48,hi:84,g:2,m:16,s:'s-doom',a:[['0:5|0:5|1:5|0:5|0:5|3:5|6:5|5:5','slow','slow','half']],t:'Snížená kvinta v sedmém taktu je ta slavná temná barva.'},
 {id:'thrash',c:'met',n:'Thrash',l:'Jako Metallica a Megadeth',k:4,min:1,b:176,lo:130,hi:210,g:2,m:16,s:'mustaine',a:[['0:5|0:5|0:5|3:5,1:5|0:5|0:5|6:5|5:5,1:5','gal','gal','thr']],t:'Cvič na nejnižším tempu. Rychlost přidej, až bude každý tón čistý.'},
 {id:'galop',c:'met',n:'Metalový cval',l:'Jako Iron Maiden',k:4,min:1,b:152,lo:110,hi:190,g:2,m:16,s:'s-metal',a:[['0:5|0:5|8:5|10:5|0:5|0:5|8:5|10:5','gal','gal','gal']],t:'Melodie v terciích: nahraj první hlas do Looperu a přidej druhý.'},
 {id:'moderni',c:'met',n:'Moderní metal',l:'Jako Rammstein a Korn',k:2,min:1,b:100,lo:80,hi:130,g:2,m:16,s:'s-djent',a:[['0:5|0:5|1:5|1:5|0:5|0:5|3:5|1:5','chug','e8','half']],t:'Těžký rytmus a nad ním pomalá melodie s ozvěnou.',mod:'fryg'},
 {id:'mollblues',c:'blu',n:'Mollové blues',l:'K sólům typu The Thrill Is Gone',k:11,min:1,b:92,lo:66,hi:120,g:0,m:12,s:'king',a:[['0:m7|5:m7|0:m7|0:m7|5:m7|5:m7|0:m7|0:m7|8:7|7:7|0:m7|7:7','stab12','walk','blues']],t:'Hraj málo a nech větu dopovědět kapelu.'},
 {id:'country',c:'gr',n:'Country',l:'Jako Brad Paisley a Nashville',k:7,min:0,b:112,lo:84,hi:150,g:0,m:16,s:'s-country',a:[['0:|0:|5:|0:|0:|0:|7:7|0:','trav','rf','train']],t:'Durová pentatonika s tercií sníženou skluzem.'},
 {id:'jazz',c:'gr',n:'Jazz',l:'Jako Wes Montgomery',k:0,min:0,b:132,lo:92,hi:200,g:0,m:12,s:'s-jazz',a:[['2:m7|7:7|0:M|9:7|2:m7|7:7|0:M|0:M','four','walk','swing']],t:'Na první dobu každého taktu dej tercii akordu.'},
 {id:'bossa',c:'gr',n:'Bossa nova',l:'Klidná Brazílie',k:9,min:1,b:126,lo:96,hi:150,g:0,m:16,s:'s-jazz',a:[['0:m7|0:m7|2:h|7:7|0:m7|0:m7|2:h|7:7','bossa','bossa','bossa']],t:'Čistý zvuk, krátké tóny a synkopy.',mod:'harm'},
 {id:'reggae',c:'gr',n:'Reggae',l:'Jako The Police a Bob Marley',k:9,min:1,b:76,lo:60,hi:92,g:0,m:12,s:'s-cisty',a:[['0:m|5:m|0:m|5:m|0:m|5:m|10:|7:m','skank','regg','regg']],t:'Hraj za dobou a hodně vynechávej.'},
 {id:'latin',c:'gr',n:'Latinský rock',l:'Jako Carlos Santana',k:2,min:1,b:122,lo:96,hi:140,g:0,m:16,s:'page-santana',a:[['0:m7|5:7|0:m7|5:7|0:m7|5:7|0:m7|5:7','lat','lat','lat']],t:'Dlouhý tón přes dva takty a po něm rychlý běh.',mod:'dor'},
 {id:'disko',c:'gr',n:'Disko funk',l:'Jako Nile Rodgers',k:11,min:1,b:116,lo:96,hi:128,g:0,m:16,s:'s-funk',a:[['0:m7|0:m7|5:7|5:7|0:m7|0:m7|5:7|7:m7','funk','okt','stad']],t:'Sólo klidně v oktávách.',mod:'dor'},
 {id:'mdor',c:'mody',n:'Dórská',l:'Moll s nadějí. Santana, Pink Floyd',k:2,min:1,b:92,lo:66,hi:120,g:0,m:16,s:'gilmour',a:[['0:m7|0:m7|5:7|5:7|0:m7|0:m7|5:7|5:7','str8','six','balf']],t:'Její tón je zvýšený šestý stupeň. Zastav se na něm nad druhým akordem.',mod:'dor'},
 {id:'mfryg',c:'mody',n:'Frygická',l:'Temná a španělská. Metal i flamenco',k:4,min:1,b:88,lo:64,hi:120,g:1,m:16,s:'hammett',a:[['0:m|0:m|1:|1:|0:m|0:m|1:|10:m','hold','e8','half']],t:'Její tón leží hned jeden pražec nad základním.',mod:'fryg'},
 {id:'mlyd',c:'mody',n:'Lydická',l:'Vzdušná a filmová. Satriani, Vai',k:5,min:0,b:80,lo:60,hi:110,g:0,m:16,s:'satriani',a:[['0:M|0:M|2:|2:|0:M|0:M|2:|2:','arp8','long','bal']],t:'Její tón je zvýšený čtvrtý stupeň.',mod:'lyd'},
 {id:'mmix',c:'mody',n:'Mixolydická',l:'Rockový dur. AC/DC, Grateful Dead',k:2,min:0,b:108,lo:80,hi:130,g:1,m:16,s:'s-rock',a:[['0:|10:|5:|0:|0:|10:|5:|0:','str8','rock','rnr']],t:'Její tón je snížený sedmý stupeň.',mod:'mix'},
 {id:'mharm',c:'mody',n:'Harmonická moll',l:'Klasika a orient. Malmsteen, Blackmore',k:9,min:1,b:100,lo:70,hi:140,g:0,m:16,s:'malmsteen',a:[['0:m|5:m|7:7|0:m|8:|5:m|7:7|7:7','str8','six','balf']],t:'Velká mezera mezi šestým a sedmým stupněm dělá ten orient.',mod:'harm'},
 {id:'jeden',c:'mody',n:'Jeden akord',l:'Na zkoušení čehokoli',k:4,min:1,b:84,lo:60,hi:130,g:1,m:16,s:'s-lead',a:[['0:5|0:5|0:5|0:5','slow','long','balf']],t:'Bez tercie, takže sem sedí moll, dur i všechny mody.'}];
const PKC=[['Balady','bal'],['Rock','rock'],['Metal','met'],['Blues','blu'],['Groove a jazz','gr'],['Mody','mody']];
const chN=(key,c,min)=>{const [d,q]=c.split(':');return keyN(key,min)[(key+ +d)%12]+QN[q||'']};
// krátká smyčka dostane druhou půlku s jiným doprovodem, ať se neomrzí
const GALT={str8:'arp8',rock:'pow8',chug:'gal',gal:'pow8',pow8:'pm8',arp16:'str8',slow:'chug',hen:'rock',lat:'str8',trav:'str8',arp8:'str8',hold:'pow8'},DALT={rock:'stad',half:'rock',thr:'metal',gal:'rock',punk:'rock',rnr:'rock',stad:'rnr',balf:'rock',bal:'balf',metal:'thr'};
const podkA=p=>p.a.length>1||p.a[0][0].split('|').length>8?p.a:[p.a[0],[p.a[0][0],GALT[p.a[0][1]]||p.a[0][1],p.a[0][2],DALT[p.a[0][3]]||p.a[0][3]]];
function podkBars(p){return podkA(p).flatMap(a=>a[0].split('|').map((b,i,l)=>({c:b.split(','),g:a[1],b:a[2],d:a[3],end:i===l.length-1,st:i===0})))}
function podkText(p,semi,bpm,mix){const key=(p.k+semi+120)%12,B=podkBars(p),o=[`${B.length*4} ${bpm} ${p.g} ${mix.g} ${mix.b} ${mix.d}`],f=x=>+x.toFixed(4);
 B.forEach((b,i)=>{const t=i*4,n=b.c.length;b.c.forEach((c,j)=>{const [d,q]=c.split(':'),pc=(key+ +d)%12,v=voice(pc,q||''),a=t+j*4/n,z=a+4/n,cut=(e,at,ln)=>e.filter(x=>x[at]>=a-1e-6&&x[at]<z-1e-6).map(x=>{const y=x.slice();y[ln]=Math.min(y[ln],z-y[at]);return y});
   for(const x of cut(GT[b.g](v,t),0,1))o.push(`g ${f(x[0])} ${f(Math.max(.05,x[1]))} ${x[2]} ${x[3]} ${x[4]} ${x[5]} 0`);const r=bassM(pc);for(const x of cut(BS[b.b](r,t,q||''),0,1))o.push(`b ${f(x[0])} ${f(x[1])} ${x[2]>50?x[2]-12:x[2]} ${x[3]}`)});
  const dr=b.end&&b.d!=='none'?(p.m===12?FILL12():FILL16()):DR[b.d]();if(b.st)dr.push([0,4,.75]);for(const x of dr)o.push(`d ${f(t+x[0])} ${x[1]} ${f(x[2])}`)});
 return o.join('\n')}
// kde hrát: první poloha od struny E. sc: pent, blues, cela (celá stupnice, u modů ta jejich)
const MOD={dor:[[0,2,3,5,7,9,10],'dórská'],fryg:[[0,1,3,5,7,8,10],'frygická'],lyd:[[0,2,4,6,7,9,11],'lydická'],mix:[[0,2,4,5,7,9,10],'mixolydická'],harm:[[0,2,3,5,7,8,11],'harmonická moll']},SCT={pent:[[0,2,4,7,9],[0,3,5,7,10]],blues:[[0,2,3,4,7,9],[0,3,5,6,7,10]],cela:[[0,2,4,5,7,9,11],[0,2,3,5,7,8,10]]};
function podkBox(p,semi,sc='pent'){const key=(p.k+semi+120)%12,md=sc==='cela'&&MOD[p.mod],set=md?md[0]:SCT[sc][p.min],r=(key-4+12)%12;let f=p.min?r:r-3;if(f<(sc==='pent'?1:2))f+=12;const dots=[];let last=0;
 for(let s=6;s;s--)for(let d=sc==='pent'?0:-1;d<4;d++){const m=OPN[s-1]+f+d;if(m>last&&set.includes((m-key+120)%12)){dots.push({s,f:f+d,root:m%12===key});last=m}}
 const n=keyN(key,p.min)[key];return{key,f,min:p.min,dots,a:Math.min(...dots.map(d=>d.f))-1,name:md?n+' '+md[1]:sc==='cela'?n+(p.min?' moll':' dur'):`${n} ${p.min?'moll':'dur'} ${sc==='blues'?'blues':'pentatonika'}`}}
if(typeof module!=='undefined')module.exports={PODK,podkA,PKC,MOD,SCT,podkText,podkBox,podkBars,chN,voice,PKEY,keyN};
