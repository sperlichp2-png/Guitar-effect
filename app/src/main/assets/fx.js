'use strict';
// Popis všech bloků. Pořadí parametrů musí sedět s fx.h.
const pc=v=>(v*10).toFixed(1).replace('.',','),dB=v=>(v>0?'+':'')+(Math.abs(v)<10?v.toFixed(1).replace('.',','):Math.round(v))+' dB',hz=v=>v>=1000?(v/1000).toFixed(1).replace('.',',')+' kHz':Math.round(v)+' Hz',ms=v=>Math.round(v)+' ms';
const K=(k,n,d,a=0,b=1,f=pc)=>({k,n,d,a,b,f}),O=(k,n,d,o)=>({k,n,d,o});
const VOICES=['Treble booster','Čistý boost','Tube Screamer','Super Overdrive','Klon','Bluesbreaker','Distortion','RAT','Muff','Fuzz Face','Oktávový fuzz','Švédský metal'];
const INS=['Hammondky','Kostelní varhany','Elektrické piano','Klavír','Cembalo','Vibrafon','Smyčce','Housle','Violoncello','Flétna','Trubka','Saxofon','Klarinet','Sbor','Akordeon','Syntezátor','Plocha','Basa ze syntezátoru'];
const EQN=['63','125','250','400','700','1,2k','2k','3,2k','5k','8k'],KEYS=['C','C♯','D','D♯','E','F','F♯','G','G♯','A','A♯','H'];
// Red Special: polohy přepínačů podle skladeb [název, další, krk, střed, kobylka]; 0 vypnutý, 1 zapnutý, 2 obrácená fáze (seznam: Guitar World)
const RSQ=[['Riffy','Tie Your Mother Down, Hammer to Fall, One Vision',0,1,1],['Bohemian Rhapsody – sólo','Také sóla Somebody to Love, Save Me a We Are the Champions',1,2,0],['Don’t Stop Me Now – sólo','Také sólo Spread Your Wings',1,1,0],['Killer Queen – sólo','Druhá půlka sóla, jen krk',1,0,0],['Stone Cold Crazy','Také riff Keep Yourself Alive',2,0,1],['Another One Bites the Dust','Čisté funkové sekání',2,1,1],['You Take My Breath Away','Sólo, všechny tři snímače',1,1,1],['I Want to Break Free','Sólo naživo',1,0,1],['Now I’m Here','Části hlavního riffu',0,0,1]];
const FX={
 rsp:{n:'Red Special',g:'Kytara',c:'#8a241b',p:[O('src','Tvoje kytara',0,['Humbucker u kobylky','Singl u kobylky','Humbucker u krku','Singl u krku']),O('n','Krk',0,['Vypnutý','Zapnutý','Obrácený']),O('m','Střed',1,['Vypnutý','Zapnutý','Obrácený']),O('b','Kobylka',1,['Vypnutý','Zapnutý','Obrácený']),K('vol','Hlasitost',1),K('tone','Tón',1)]},
 gate:{n:'Noise gate',g:'Dynamika',c:'#5d6a70',p:[K('thr','Práh',-58,-85,-20,dB),K('rel','Dojezd',.4)]},
 comp:{n:'Kompresor',g:'Dynamika',c:'#3d7ea6',p:[K('sus','Sustain',.45),K('att','Náběh',.5),K('mix','Podíl',1),K('lev','Hlasitost',0,-15,15,dB)]},
 vol:{n:'Volume pedál',g:'Dynamika',c:'#4a4f52',exp:0,p:[K('lev','Hlasitost',1),K('swell','Pozvolný náběh',0),K('min','Minimum',0)]},
 wah:{n:'Kvákadlo',g:'Filtry',c:'#23282a',exp:1,p:[O('mode','Režim',0,['Pedál','Auto','Opačné','LFO']),K('pos','Poloha',.5),K('sens','Citlivost',.5),K('q','Ostrost',.4),K('range','Rozsah',.3)]},
 eq:{n:'Ekvalizér',g:'Filtry',c:'#2f5d8a',p:[...EQN.map((n,i)=>K('b'+i,n,0,-15,15,dB)),K('lev','Hlasitost',0,-15,15,dB)]},
 aco:{n:'Akustika',g:'Filtry',c:'#a8743c',p:[K('body','Tělo',.6),K('top','Lesk',.5),K('lev','Hlasitost',0,-15,15,dB)]},
 lof:{n:'Lo-fi',g:'Filtry',c:'#7a6a9b',p:[K('bits','Bity',.5),K('rate','Vzorkování',.5),K('mix','Podíl',1)]},
 drv:{n:'Zkreslení',g:'Zkreslení',c:'#c7842b',p:[O('voice','Druh',2,VOICES),K('gain','Gain',.4),K('tone','Tón',.5),K('lev','Hlasitost',.62)]},
 cap:{n:'Nasnímaná krabička',g:'Zkreslení',c:'#b4552d',lib:'pedal',p:[K('in','Vstup',0,-20,20,dB),K('mix','Podíl',1),K('lev','Hlasitost',0,-20,20,dB)]},
 amp:{n:'Aparát',g:'Aparát a bedna',c:'#c9a45c',lib:'amp',p:[K('gain','Gain',.5),K('bass','Basy',.5),K('mid','Středy',.5),K('treble','Výšky',.5),K('pres','Presence',.5),K('vol','Hlasitost',.5),K('tight','Utažení',.2)]},
 dual:{n:'Dva aparáty',g:'Aparát a bedna',c:'#d6bf87',lib:'amp',lib2:'amp',p:[K('gain','Gain A',.5),K('bass','Basy',.5),K('mid','Středy',.5),K('treble','Výšky',.5),K('pres','Presence',.5),K('vol','Hlasitost',.5),K('tight','Utažení',.2),K('gain2','Gain B',.5),K('bal','Poměr A/B',.5),K('wide','Stereo',0)]},
 cab:{n:'Reprobox',g:'Aparát a bedna',c:'#6d5a45',lib:'ir',lib2:'ir',p:[K('mix','Poměr A/B',.5),K('low','Dolní řez',75,20,250,hz),K('high','Horní řez',9000,2500,16000,hz),K('lev','Hlasitost',0,-15,15,dB),K('wide','Stereo',0)]},
 cho:{n:'Chorus',g:'Modulace',c:'#4aa3c7',p:[K('rate','Rychlost',.25),K('depth','Hloubka',.45),K('mix','Podíl',.5),O('mode','Druh',0,['Chorus','Ensemble','Vibrato'])]},
 pha:{n:'Phaser',g:'Modulace',c:'#e08a2e',p:[K('rate','Rychlost',.3),K('depth','Hloubka',.6),K('fb','Rezonance',.3),O('st','Stupně',0,['4','6','8']),K('mix','Podíl',1)]},
 fla:{n:'Flanger',g:'Modulace',c:'#9a4fa3',p:[K('rate','Rychlost',.2),K('depth','Hloubka',.6),K('fb','Rezonance',.5),K('mix','Podíl',.7),K('man','Střed',.4)]},
 trm:{n:'Tremolo',g:'Modulace',c:'#3f8f6b',p:[K('rate','Rychlost',5,.5,14,v=>v.toFixed(1).replace('.',',')+' Hz'),K('depth','Hloubka',.6),O('shape','Tvar',0,['Sinus','Sekání','Harmonické','Panorama'])]},
 vib:{n:'Univibe',g:'Modulace',c:'#6b7f3a',p:[K('rate','Rychlost',.4),K('depth','Hloubka',.7),K('vib','Vibrato',0)]},
 rot:{n:'Rotační repro',g:'Modulace',c:'#8a5a2b',p:[O('fast','Rychlost',0,['Pomalu','Rychle']),K('mix','Podíl',.8),K('drive','Drive',.2)]},
 rng:{n:'Ring modulátor',g:'Modulace',c:'#5a4fa3',p:[K('freq','Kmitočet',.5),K('mix','Podíl',.5)]},
 oct:{n:'Oktáver',g:'Výška tónu',c:'#7b3f3f',p:[K('d1','−1 oktáva',.6),K('d2','−2 oktávy',0),K('up','+1 oktáva',0),K('dry','Přímý signál',1)]},
 pit:{n:'Whammy',g:'Výška tónu',c:'#b3262b',exp:1,p:[K('semi','Rozsah',12,-24,24,v=>Math.round(v)+' půlt.'),K('pos','Pedál',0),K('mix','Podíl',1),K('cent','Rozladění',0,-50,50,v=>Math.round(v)+' centů')]},
 har:{n:'Harmonizér',g:'Výška tónu',c:'#a33b6f',p:[O('key','Tónina',9,KEYS),O('scale','Stupnice',1,['Dur','Moll','Harmonická moll','Mixolydická']),O('int','Interval',0,['Tercie nahoru','Kvinta nahoru','Sexta nahoru','Kvarta dolů','Oktáva nahoru','Oktáva dolů','Tercie + kvinta','Sexta dolů + tercie']),K('mix','Podíl',.7),K('wide','Stereo',.5)]},
 dly:{n:'Delay',g:'Prostor',c:'#2f7f86',p:[K('time','Čas',400,40,1300,ms),K('fb','Opakování',.35),K('mix','Podíl',.3),O('mode','Druh',0,['Digitální','Páskový','Analogový','Ping-pong','Dvě echa','Pozpátku']),K('tone','Tón',.6),K('mod','Rozkolísání',.15),K('duck','Ustoupit hře',0)]},
 rev:{n:'Reverb',g:'Prostor',c:'#4b6f8f',p:[O('type','Druh',2,['Místnost','Sál','Deska','Pružina','Shimmer']),K('dec','Délka',.4),K('tone','Tón',.55),K('mix','Podíl',.2),K('pre','Předstih',15,0,120,ms),O('hold','Zmrazit',0,['Ne','Ano'])]},
 ins:{n:'Nástroj',g:'Hudební nástroje',c:'#7a4b86',p:[O('kind','Druh',0,INS),O('oct','Oktáva',2,['−2','−1','0','+1']),K('att','Náběh',.5),K('rel','Doznění',.5),K('tone','Barva',.5),K('vib','Vibrato',.5),K('lev','Hlasitost',.7),K('dry','Čistá kytara',0),K('dyn','Dynamika',.5)]},
 dbl:{n:'Zdvojení',g:'Prostor',c:'#5f7f5a',p:[K('time','Odstup',.4),K('wide','Šířka',.7)]},
};
const FXG=['Moje pedály','Kytara','Zkreslení','Aparát a bedna','Dynamika','Filtry','Modulace','Výška tónu','Prostor','Hudební nástroje'];
const PCOL=['#cfd2c9','#d8d8d8','#3f9a4b','#d9b21e','#b99a4a','#4a78b5','#d9731e','#2c2c2c','#7d8a92','#4568b0','#6a4bb0','#30343a'];
let UID=1;
const blk=(t,o={},a='',b='',on=1)=>({id:UID++,t,on,a,b,v:FX[t].p.map(p=>o[p.k]??p.d)});
const bname=(b,cat)=>b.t==='drv'?VOICES[b.v[0]]:b.t==='ins'?INS[b.v[0]]:(b.t==='cap'||b.t==='amp')&&b.a?(cat&&cat[b.a]||{n:b.a}).n:FX[b.t].n;
// Vlastní pedál (mujpedal.js) se pro zvukové jádro rozepíše na efekty, které jsou v něm
const inId=(id,i)=>1000000+id*8+i,inner=b=>{const d=FX[b.t].box;if(!d)return[b];const r=d.fx.map((f,i)=>({id:inId(b.id,i),t:f.t,on:b.on,a:f.a||'',b:'',v:[...f.v]}));d.kn.forEach((k,i)=>{for(const[f,j,inv]of k.m)r[f].v[j]=knIn(d,k,f,j,inv,b.v[i])});return r},
 knIn=(d,k,f,j,inv,v)=>{const p=FX[d.fx[f].t].p[j];return p.o||k.m.length===1?v:p.a+(p.b-p.a)*(inv?1-v:v)};
const rigText=(r,lev)=>[lev,...r.flatMap(inner).map(b=>[b.id,b.t,b.on?1:0,b.a||'',b.b||'',b.v.map(x=>+x.toFixed(4)).join(',')].join('|'))].join('\n');
if(typeof module!=='undefined')module.exports={INS,inner,inId,knIn,K,O,RSQ,FX,FXG,VOICES,EQN,KEYS,blk,bname,rigText};
