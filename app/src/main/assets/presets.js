'use strict';
// Tovární zvuky. Názvy kytaristů a kapel říkají, čím se zvuk inspiroval; nejde o jejich produkty.
if(typeof require!=='undefined')Object.assign(globalThis,require('./fx.js'));
const {F,applyTuning}=(()=>{
const V30='v30-i5',FEN='eminence',VOX='univerzal-b',GRB='celestion',MES='mesa';
const rs=(n,m,b,o={})=>blk('rsp',{n,m,b,...o}),gt=(t=-56)=>blk('gate',{thr:t}),am=(a,o)=>blk('amp',o,a),cb=(a,o,b='')=>blk('cab',o,a,b),dv=(v,g,t,l,on=1)=>blk('drv',{voice:v,gain:g,tone:t,lev:l},'','',on),cp=(a,o,on=1)=>blk('cap',o,a,'',on),
 dl=(time,mix,o={},on=1)=>blk('dly',{time,mix,...o},'','',on),rv=(type,mix,o={},on=1)=>blk('rev',{type,mix,...o},'','',on);
const F=[];const P=(id,g,n,note,di,r,tags='')=>F.push({id,g,n,note,di,r,tags,lev:0});
// ---------- KYTARISTÉ ----------
let G='Kytaristé';
P('may',G,'Brian May','Kobylka a střed ve fázi, treble booster a Vox naplno. Čistí se hlasitostí na kytaře.','brit',[rs(0,1,1),gt(-62),dv(0,.68,.5,.68),am('vox-ac15-nastaveni-1',{gain:.8}),cb(VOX,{mix:.45},GRB),dl(420,.25,{mode:4},0),rv(2,.14,{dec:.45})],'queen vox rock');
P('may-solo',G,'Brian May – sólo','Jako v Bohemian Rhapsody: krk a střed s obrácenou fází.','solo',[rs(1,2,0),gt(-64),dv(0,.85,.5,.7),am('vox-ac15-nastaveni-1',{gain:.88}),cb(VOX,{mix:.45},GRB),dl(330,.12,{mode:1,fb:.2,tone:.5}),rv(2,.17,{dec:.5})],'queen vox lead somebody to love champions');
P('may-jemne',G,'Brian May – jemné sólo','Krk a střed ve fázi. Kulatý tón skoro jako housle.','slide',[rs(1,1,0),gt(-64),dv(0,.6,.4,.65),am('vox-ac15-nastaveni-1',{gain:.76}),cb(GRB,{mix:.35},VOX),rv(2,.17,{dec:.5})],'queen dont stop me now spread your wings killer queen');
P('may-riff',G,'Brian May – ostrý riff','Kobylka a krk s obrácenou fází. Kousavé jako Telecaster.','hotrod',[rs(2,0,1),gt(-60),dv(0,.6,.55,.66),am('vox-ac15-nastaveni-1',{gain:.78}),cb(VOX,{mix:.3},GRB),rv(0,.12)],'queen stone cold crazy keep yourself alive');
P('may-funk',G,'Brian May – čistý funk','Všechny tři snímače, krk obrácený a kytara ztlumená.','stroke',[rs(2,1,1,{vol:.8}),blk('comp',{sus:.45}),am('vox-ac15-nastaveni-2',{gain:.5}),cb(VOX),rv(0,.1)],'queen another one bites the dust');
P('may-echa',G,'Brian May – kánon','Dvě echa po 800 ms vlevo a vpravo. Hraj proti nim.','solo',[rs(0,1,1),gt(-62),dv(0,.7,.5,.68),am('vox-ac15-nastaveni-1',{gain:.82}),cb(VOX,{mix:.45},GRB),dl(800,.8,{mode:4,fb:.35,tone:.75}),rv(2,.1)],'queen');
P('may-sbor',G,'Brian May – kytarový sbor','Tříhlas v tónině a úzké pásmo malého tranzistorového aparátku.','solo',[rs(1,1,0),gt(-60),dv(0,.7,.45,.66),am('vox-ac15-nastaveni-1',{gain:.8}),cb(GRB,{low:210,high:4300}),blk('har',{key:9,scale:1,int:6,mix:.75,wide:.8}),rv(2,.16)],'queen harmonie');
P('zakk',G,'Zakk Wylde','Marshall s krabičkou SD-1 a lehkým chorusem.','groove',[gt(-54),blk('wah',{pos:.6},'','',0),cp('boss-sd-1',{lev:2}),am('marshall-jcm800',{gain:.58,tight:.3}),cb(GRB,{mix:.5},V30),blk('cho',{rate:.18,depth:.4,mix:.5}),rv(0,.18)],'ozzy black label metal');
P('zakk-solo',G,'Zakk Wylde – sólo','Kvákadlo zapnuté, delay a víc gainu.','hammer',[gt(-56),blk('wah',{pos:.62,q:.35}),cp('boss-sd-1',{lev:4}),am('marshall-jcm800',{gain:.62,mid:.55}),cb(V30),dl(420,.22),rv(2,.12)],'ozzy');
P('slash',G,'Slash','Marshall JCM800, skoro bez efektů.','hotrod',[gt(-58),blk('wah',{pos:.55},'','',0),am('marshall-jcm800',{gain:.5,mid:.55}),cb(GRB,{mix:.45},V30),dl(440,.2,{},0),rv(0,.18)],'guns n roses');
P('slash-solo',G,'Slash – sólo','Krční snímač, stažená clona, delay.','slide',[gt(-58),cp('boss-sd-1',{lev:0}),am('marshall-jcm2000-lead',{gain:.5,mid:.6,treble:.46}),cb(GRB,{mix:.4},V30),dl(440,.24,{fb:.32,tone:.5}),rv(2,.16,{dec:.45})],'guns n roses november rain');
P('nofx',G,'NOFX','Mesa Mark IV: stažené, rychlé, prokreslené.','pop-punk',[gt(-52),am('mesa-mark-iv',{gain:.46,tight:.4}),cb(MES,{mix:.35},V30),rv(0,.2)],'punk mike melvin');
P('nofx-2',G,'NOFX – dva kytaristi','Mark IV vlevo, 5150 vpravo.','pop-punk',[gt(-52),blk('dual',{gain:.46,gain2:.42,wide:1,tight:.45},'mesa-mark-iv','peavey-5150-block-letter'),cb(MES),rv(0,.2)],'punk');
P('blink',G,'Blink-182','Rectifier a JCM900 zároveň, jako na desce.','pop-punk',[gt(-54),blk('dual',{gain:.42,gain2:.6,bal:.5,wide:.7,tight:.4},'mesa-mini-rectifier','marshall-jcm900-kanal-b-gain-12'),cb(MES,{mix:.4},V30),rv(0,.2)],'tom delonge punk enema');
P('blink-cisty',G,'Blink-182 – čistý','Vybrnkávání s flangerem a echem.','celestial',[blk('comp',{sus:.4}),am('fender-twin-normal'),cb(VOX),blk('fla',{rate:.14,depth:.45,fb:.3,mix:.45}),dl(430,.25,{mode:3}),rv(2,.2)],'tom delonge angels airwaves');
P('hendrix',G,'Jimi Hendrix','Fuzz Face do vytočeného lampáku.','cream',[gt(-64),blk('wah',{pos:.5},'','',0),dv(9,.5,.55,.55),am('magnatone-super-59-pribuzeny',{gain:.46,treble:.55}),cb(GRB),blk('vib',{rate:.42,depth:.75},'','',0),rv(3,.22)],'fuzz strat');
P('hendrix-vibe',G,'Jimi Hendrix – univibe','Pomalá modulace na hraně zkreslení.','mayer',[blk('vib',{rate:.38,depth:.85}),dv(9,.2,.5,.55),am('magnatone-super-59-propojene-kanaly',{gain:.62}),cb(GRB),rv(3,.2)],'machine gun');
P('gilmour',G,'David Gilmour – sólo','Muff, dlouhé echo a obrovský sustain.','lunar',[gt(-60),blk('comp',{sus:.55}),cp('little-big-muff',{lev:-4}),am('fender-twin-normal',{gain:.52,mid:.62}),cb(GRB),blk('fla',{rate:.08,depth:.35,fb:.15,mix:.25}),dl(440,.32,{fb:.42,mode:1,tone:.55}),rv(1,.2,{dec:.4})],'pink floyd comfortably');
P('gilmour-cisty',G,'David Gilmour – čistý','Kompresor, chorus a tři vrstvy ozvěn.','celestial',[blk('comp',{sus:.5}),am('fender-twin-normal',{gain:.52}),cb(GRB),blk('cho',{rate:.18,depth:.4,mix:.4}),dl(480,.3,{fb:.45,mode:1}),rv(1,.24,{dec:.5})],'pink floyd shine on');
P('evh',G,'Eddie Van Halen','Phaser do vytočeného Marshallu, stereo ozvěna.','hotrod',[gt(-58),blk('pha',{rate:.22,depth:.6,fb:.1,mix:.8}),am('marshall-jvm-od1',{gain:.5,mid:.54}),cb(GRB),dl(90,.15,{fb:.1}),rv(2,.3,{dec:.35})],'brown sound');
P('angus',G,'Angus Young','Skoro žádný efekt, jen hlasitý Marshall.','power',[gt(-66),am('marshall-jcm800',{gain:.33,mid:.54}),cb(GRB),rv(0,.15)],'acdc ac dc');
P('page',G,'Jimmy Page','Špinavý lampák s trochou místnosti.','cream',[gt(-64),dv(0,.3,.5,.6),am('magnatone-super-59-naplno',{gain:.36}),cb(GRB),rv(0,.34,{dec:.62})],'led zeppelin');
P('iommi',G,'Tony Iommi','Laney s treble boosterem, tmavé a těžké.','tomb',[gt(-58),dv(0,.4,.4,.64),am('laney-gh100s-crunch',{gain:.6,bass:.58,treble:.46}),cb(V30,{high:6500}),rv(0,.12)],'black sabbath doom');
P('hetfield',G,'James Hetfield','Mark IIC+ s vykousnutými středy.','groove',[gt(-52),cp('tube-screamer-mini-boost',{lev:1}),am('mesa-mark-iic-bez-eq',{gain:.45,tight:.45}),blk('eq',{b1:2,b4:-4,b5:-2,b7:1.5}),cb(MES),rv(0,.09)],'metallica master of puppets');
P('hammett',G,'Kirk Hammett – sólo','Kvákadlo a vysoký gain s ozvěnou.','hammer',[gt(-54),blk('wah',{mode:1,pos:.5,sens:.45}),am('mesa-mark-iic-drive-8',{gain:.5,mid:.58}),cb(V30),dl(380,.22),rv(2,.12)],'metallica');
P('hetfield-cisty',G,'James Hetfield – čistý','Čistá vybrnkávačka jako Nothing Else Matters. Krční snímač, hraj prsty.','arpeggio',[blk('comp',{sus:.38,att:.6}),am('roland-jc-120',{gain:.42,bass:.56,mid:.5,treble:.5}),cb(FEN,{mix:.35,high:9500},VOX),blk('cho',{rate:.12,depth:.32,mix:.3}),dl(390,.12,{fb:.2,mode:1,tone:.45}),rv(2,.27,{dec:.55,pre:28})],'metallica nothing else matters clean ballad');
P('hetfield-osmdesat',G,'James Hetfield – čistý z osmdesátých let','Studenější tón s hlubším chorusem, jako začátek One nebo Fade to Black.','arpeggio',[blk('comp',{sus:.45}),am('roland-jc-120',{gain:.46,bass:.5,mid:.42,treble:.6}),cb(VOX),blk('cho',{rate:.22,depth:.55,mix:.48}),dl(450,.18,{fb:.28}),rv(1,.26,{dec:.5})],'metallica one fade to black sanitarium clean');
P('hetfield-akustika',G,'Metallica – akustické vrstvy','Elektrika jako dvě akustiky vedle sebe.','arpeggio',[blk('comp',{sus:.35}),blk('aco',{body:.6,top:.55}),blk('dbl',{time:.4,wide:.8}),rv(2,.24,{dec:.5})],'metallica nothing else matters acoustic');
P('hetfield-balada',G,'James Hetfield – sólo v baladě','Teplý zpívající lead s krčním snímačem, jako sólo v Nothing Else Matters.','slide',[gt(-58),blk('wah',{pos:.45,q:.25},'','',0),am('mesa-mark-iic-drive-5-5',{gain:.5,mid:.6,treble:.44,bass:.52}),cb(MES,{mix:.45},GRB),dl(430,.24,{fb:.3,mode:1,tone:.5}),rv(2,.22,{dec:.5})],'metallica nothing else matters solo');
P('mustaine',G,'Dave Mustaine','Ostrý, suchý thrash.','thrash',[gt(-52),am('marshall-jvm-od2',{gain:.52,treble:.55,tight:.55}),cb(V30),rv(0,.08)],'megadeth thrash');
P('dimebag',G,'Dimebag Darrell','Tranzistorově studený gain s ekvalizérem do V.','groove',[gt(-46),blk('eq',{b3:-2,b4:-3,b7:3}),am('yerasov-5000-booster',{gain:.5,tight:.5}),blk('eq',{b1:3,b4:-5,b5:-3,b8:1.5}),cb(V30),rv(0,.08)],'pantera');
P('petrucci',G,'John Petrucci – sólo','Zpívající Boogie se stereo ozvěnou.','hammer',[gt(-54),cp('ibanez-ts9',{lev:3}),am('mesa-mark-iic-drive-8',{gain:.48,mid:.58}),cb(V30),blk('cho',{rate:.15,depth:.3,mix:.25}),dl(480,.25,{mode:3}),rv(2,.18)],'dream theater');
P('satriani',G,'Joe Satriani','Hladký lead s delayem.','slide',[gt(-56),cp('boss-ds-1',{lev:0}),am('marshall-jcm2000-cisty',{gain:.56,mid:.56}),cb(GRB),dl(450,.28,{fb:.35}),rv(2,.16)],'surfing');
P('vai',G,'Steve Vai','Bohatý lead s harmonizérem po ruce.','hammer',[gt(-56),am('jet-city-soldano-gain-9-booster',{gain:.5}),cb(V30),blk('har',{int:0,mix:.6},'','',0),dl(500,.28,{mode:3,fb:.4}),rv(1,.2)],'ibanez');
P('page-santana',G,'Carlos Santana','Mesa se sustainem, plné středy.','lunar',[gt(-60),am('mesa-mark-iib-high-gain',{gain:.48,mid:.6}),cb(GRB),dl(380,.2,{mode:1}),rv(2,.2)],'latin');
P('srv',G,'Stevie Ray Vaughan','Tube Screamer do čistého Fenderu, pružina.','john',[cp('ibanez-ts9',{lev:-4}),am('fender-deluxe-reverb',{gain:.36,treble:.53}),cb(FEN),rv(3,.2,{dec:.4})],'blues texas');
P('clapton',G,'Eric Clapton','Hladký blues-rock s kulatou horní částí.','cream',[gt(-64),am('magnatone-super-59-naplno',{gain:.52,treble:.42,mid:.58}),cb(GRB),rv(0,.22)],'cream bluesbreaker');
P('king',G,'B. B. King','Čistý tón na hraně, kousek prostoru.','mayer',[am('fender-deluxe-reverb',{gain:.26,mid:.55}),cb(FEN),rv(2,.2)],'blues');
P('knopfler',G,'Mark Knopfler','Mezipoloha snímačů, kompresor, čistý Fender.','mayer',[blk('comp',{sus:.45}),am('fender-twin-vibrato',{gain:.54}),cb(FEN),rv(2,.2)],'dire straits sultans');
P('edge',G,'The Edge','Tečkované osminy do Voxu a trocha nebe v dozvuku.','echo',[blk('comp',{sus:.35}),am('vox-ac10',{gain:.3}),cb(VOX),dl(357,.42,{fb:.4,mode:1,mod:.3}),rv(4,.2,{dec:.4})],'u2');
P('edge-ulice',G,'The Edge – dvě ozvěny','Dvě ozvěny za sebou, jako Where the Streets Have No Name. Hraj rovné osminy.','echo',[blk('comp',{sus:.5}),am('vox-ac10',{gain:.36,treble:.56}),cb(VOX),dl(357,.55,{fb:.34,mode:0,tone:.72,mod:.35}),dl(476,.2,{fb:.2,mode:0,tone:.5,mod:.3}),rv(2,.16,{dec:.45})],'u2 streets joshua tree');
P('edge-pride',G,'The Edge – Pride','Nakopnutý Vox a ozvěna skoro stejně silná jako kytara.','echo',[dv(4,.3,.55,.62),am('vox-ac15-top-boost',{gain:.42,treble:.54}),cb(VOX),dl(424,.5,{fb:.32,mode:0,tone:.66,mod:.25}),rv(2,.15)],'u2 in the name of love');
P('edge-bez-tebe',G,'The Edge – nekonečný tón','Táhlé tóny jako With or Without You. Drž jeden tón a nech ho plavat.','lunar',[blk('comp',{sus:.85}),dv(8,.35,.35,.5),blk('vol',{swell:.55}),am('vox-ac15-nastaveni-2',{gain:.42,treble:.46}),cb(VOX,{high:6500}),dl(409,.45,{fb:.5,mode:1,tone:.5,mod:.35}),rv(4,.34,{dec:.6})],'u2 with or without you infinite');
P('edge-nenasel',G,'The Edge – zvonivé akordy','Jasný čistý Vox jako I Still Haven’t Found What I’m Looking For.','stroke',[blk('comp',{sus:.45}),am('vox-ac15-nastaveni-2',{gain:.46,treble:.6,bass:.42}),cb(VOX),blk('cho',{rate:.14,depth:.25,mix:.22}),dl(445,.32,{fb:.3,mode:1,tone:.65}),rv(2,.2,{dec:.5})],'u2 still havent found');
P('edge-nedele',G,'The Edge – pochod','Syrový a skoro bez ozvěny, jako Sunday Bloody Sunday.','brit',[gt(-62),am('vox-ac15-nastaveni-1',{gain:.5,mid:.56,treble:.56}),cb(VOX),dl(120,.12,{fb:.1,mode:1}),rv(0,.24,{dec:.5})],'u2 sunday bloody war');
P('edge-tajemny',G,'The Edge – funky filtr','Automatické kvákadlo a fuzz jako Mysterious Ways.','behy',[blk('comp',{sus:.6}),dv(9,.5,.55,.58),blk('wah',{mode:1,pos:.4,sens:.65,q:.55,range:.45}),am('vox-ac15-nastaveni-1',{gain:.42}),cb(VOX),dl(300,.16,{fb:.2}),rv(0,.16)],'u2 mysterious ways achtung baby');
P('edge-moucha',G,'The Edge – bzučivý lead','Rozpadající se fuzz s kvákadlem jako The Fly.','solo',[gt(-54),dv(8,.62,.62,.58),blk('wah',{mode:3,pos:.5,sens:.16,q:.35,range:.4}),am('vox-ac15-nastaveni-1',{gain:.55}),cb(VOX),dl(330,.24,{fb:.3,mode:3}),rv(2,.18)],'u2 fly achtung baby');
P('edge-vytah',G,'The Edge – špinavý riff','Fuzz s oktávou a filtrem jako Elevation.','jednohlas',[gt(-50),blk('oct',{d1:.5,up:0,dry:.8}),dv(10,.55,.5,.56),blk('wah',{mode:1,pos:.3,sens:.5,q:.45,range:.35}),am('vox-ac15-nastaveni-1',{gain:.5}),cb(V30),rv(0,.14)],'u2 elevation');
P('edge-lepsi',G,'The Edge – Whammy','Oktáva nahoru jako Even Better Than the Real Thing. Hýbej pruhem pedálu.','behy',[blk('comp',{sus:.45}),blk('pit',{semi:12,pos:1,mix:.55}),dv(4,.4,.5,.6),am('vox-ac15-nastaveni-1',{gain:.48}),cb(VOX),dl(400,.3,{fb:.35,mode:3}),rv(2,.2)],'u2 even better real thing pitch');
P('edge-den',G,'The Edge – krásný den','Třpytivá ozvěna a široký prostor jako Beautiful Day.','echo',[blk('comp',{sus:.4}),am('vox-ac10',{gain:.44,treble:.55}),cb(VOX),dl(331,.4,{fb:.38,mode:3,tone:.7}),rv(4,.26,{dec:.5}),blk('trm',{rate:9,depth:.7,shape:0},'','',0)],'u2 beautiful day');
P('edge-zavrat',G,'The Edge – Vertigo','Hlasitý, suchý a rovně do zdi.','power',[gt(-54),dv(2,.35,.5,.66),am('vox-ac15-top-boost',{gain:.6,mid:.56}),cb(VOX,{mix:.4},V30),rv(0,.12)],'u2 vertigo');
P('edge-mesto',G,'The Edge – světla města','Shimmer a ozvěna přes celé stereo, na dlouhé plochy.','celestial',[blk('comp',{sus:.5}),am('vox-ac10',{gain:.32}),cb(VOX),dl(430,.45,{fb:.48,mode:3,tone:.62,mod:.4}),rv(4,.42,{dec:.65})],'u2 city of blinding lights bad ambient');
P('cobain',G,'Kurt Cobain','DS-1 do čistého aparátu. Vypni krabičku na sloku.','power',[gt(-56),cp('boss-ds-1',{lev:2}),blk('cho',{rate:.3,depth:.6,mix:.6},'','',0),am('fender-twin-normal',{gain:.55}),cb(V30),rv(0,.12)],'nirvana grunge');
P('morello',G,'Tom Morello','JCM800 zvuk a Whammy pod nohou.','riff',[gt(-54),blk('wah',{pos:.5},'','',0),blk('pit',{semi:12,pos:0}),am('marshall-jcm800',{gain:.42}),cb(MES),dl(320,.2,{},0),rv(0,.12)],'rage against');
P('frusciante',G,'John Frusciante','Čistý až křupavý Marshall, Strat.','john',[blk('wah',{pos:.5},'','',0),cp('boss-ds-1',{lev:-3},0),am('marshall-jcm900-kanal-a-gain-8',{gain:.56,mid:.55}),cb(GRB),rv(3,.15)],'rhcp chili peppers');
P('billie',G,'Billie Joe Armstrong','Dookie: Plexi s boostnutými středy.','pop-punk',[gt(-56),dv(1,.4,.5,.6),am('marshall-jvm-od1',{gain:.52,mid:.62}),cb(GRB),rv(0,.12)],'green day punk');
P('ramones',G,'Johnny Ramone','Samé údery dolů, žádné sólo.','pop-punk',[gt(-60),am('sovtek-mig-50-samotny',{gain:.54,treble:.56}),cb(GRB),rv(0,.12)],'ramones punk');
P('offspring',G,'The Offspring','Hutná Mesa z devadesátek.','pop-punk',[gt(-52),am('mesa-mark-iv',{gain:.52,mid:.53,tight:.35}),cb(MES),blk('dbl',{wide:.8}),rv(0,.12)],'noodles punk');
P('rammstein',G,'Rammstein','Studená stěna, tvrdý gate.','metalcore',[gt(-44),am('mesa-mini-rectifier',{gain:.48,tight:.45}),cb(MES),blk('dbl',{wide:.9})],'industrial');
P('korn',G,'Korn','Podladěné, s vykousnutými středy.','metalcore',[gt(-48),am('mesa-mini-rectifier',{gain:.5,bass:.56,mid:.42,treble:.56}),cb(MES),blk('cho',{rate:.4,depth:.4,mix:.3},'','',0),rv(0,.12)],'nu metal');
P('gibbons',G,'Billy Gibbons','Křupavé, s kompresí.','honky',[gt(-60),am('friedman-dirty-shirley-crunch',{gain:.45,mid:.58}),cb(GRB),rv(0,.12)],'zz top');
P('johnson',G,'Eric Johnson','Housle: Tube driver a dvojitá ozvěna.','slide',[gt(-58),cp('ibanez-ts9-vic-gainu',{lev:3}),am('magnatone-super-59-naplno',{gain:.52,treble:.44}),cb(GRB),dl(430,.3,{mode:1,fb:.4}),rv(1,.18)],'cliffs of dover');
P('bellamy',G,'Matt Bellamy','Fuzz s oktávou, na hraně kontroly.','jednohlas',[gt(-50),dv(10,.55,.6,.55),am('marshall-jcm2000-crunch',{gain:.5}),cb(V30),rv(0,.12)],'muse');
P('white',G,'Jack White','Riff o oktávu níž, skoro jako basa. Refrén přidá Muff, Sólo oktávu nahoru.','jednohlas',[gt(-54),blk('oct',{d1:.85,dry:.5}),cp('little-big-muff',{lev:-4},0),am('fender-deluxe-reverb',{gain:.55,treble:.55}),cb(GRB),rv(3,.12)],'white stripes seven nation');
P('buckethead',G,'Buckethead','Rychlý lead s killswitchem.','behy',[gt(-50),blk('trm',{rate:9,depth:1,shape:1},'','',0),am('marshall-jcm2000-lead-naplno',{gain:.5}),cb(V30),dl(320,.2),rv(1,.15)],'shred');
P('marr',G,'Johnny Marr','Zvonivé arpeggio s chorusem.','pluck',[blk('comp',{sus:.5}),am('roland-jc-120',{gain:.52}),cb(VOX),blk('cho',{rate:.22,depth:.5,mix:.5,mode:1}),rv(2,.18)],'smiths');
P('summers',G,'Andy Summers','Kompresor, flanger a krátké echo.','pluck',[blk('comp',{sus:.6}),am('marshall-jvm-cisty',{gain:.55}),cb(VOX),blk('fla',{rate:.12,depth:.5,fb:.35,mix:.6}),dl(375,.25),rv(2,.15)],'police');
P('scholz',G,'Tom Scholz','Rockman: uhlazený, zdvojený rock.','power',[gt(-54),am('rockman-xpr-distortion',{gain:.5}),blk('dbl',{wide:.9}),blk('cho',{rate:.15,depth:.35,mix:.35}),rv(2,.16)],'boston');
P('malmsteen',G,'Yngwie Malmsteen','Overdrive do vytočeného Plexi, sál.','behy',[gt(-56),cp('boss-sd-1',{lev:1}),am('magnatone-super-59-naplno',{gain:.5,mid:.55}),cb(GRB),dl(480,.2),rv(1,.32,{dec:.45})],'neoclassical');
// ---------- STYLY ----------
G='Styly';
P('s-cisty',G,'Křišťálově čistý','Fender Twin a deska.','smooth',[blk('comp',{sus:.35}),am('fender-twin-normal'),cb(FEN),rv(2,.2)],'clean');
P('s-jazz',G,'Jazz','Tmavý, kulatý, bez výšek.','jazz',[am('fender-princeton-ii-cisty',{gain:.42,treble:.36,pres:.35,mid:.55}),cb(FEN,{high:4500}),rv(0,.14)],'clean');
P('s-funk',G,'Funk','Kompresor a obálkový filtr.','stroke',[blk('comp',{sus:.65,att:.7}),blk('wah',{mode:1,pos:.3,sens:.5,q:.35}),am('fender-twin-vibrato',{gain:.52,bass:.45}),cb(FEN),rv(0,.12)],'clean');
P('s-country',G,'Country','Rychlé echo a kompresor.','honky',[blk('comp',{sus:.6}),am('fender-blues-junior-volume-3',{gain:.56,treble:.56}),cb(FEN),dl(110,.3,{fb:.1,mode:1}),rv(3,.14)],'clean slapback');
P('s-surf',G,'Surf','Mokrá pružina a tremolo.','pluck',[am('fender-twin-vibrato',{gain:.54}),blk('trm',{rate:6.5,depth:.5}),cb(FEN),rv(3,.5,{dec:.6})],'clean');
P('s-blues',G,'Blues na hraně','Reaguje na sílu úderu.','john',[am('dumble-overdrive-special',{gain:.5}),cb(FEN),rv(3,.18)],'crunch');
P('s-rocknroll',G,'Rock’n’roll','Malé kombo a slapback.','honky',[am('fender-deluxe-reverb',{gain:.48}),cb(FEN),dl(120,.28,{fb:.1,mode:1}),rv(3,.1)],'crunch');
P('s-britpop',G,'Britpop','Vox s tremolem.','brit',[am('vox-ac10',{gain:.42}),cb(VOX),blk('trm',{rate:5,depth:.35},'','',0),rv(2,.14)],'crunch');
P('s-rock',G,'Klasický rock','Univerzální crunch.','power',[gt(-60),am('marshall-jcm900-kanal-b-gain-12',{gain:.52}),cb(GRB,{mix:.4},V30),rv(0,.12)],'crunch');
P('s-hardrock',G,'Hard rock osmdesátek','Chorus, delay, velký sál.','hotrod',[gt(-56),am('jet-city-soldano-gain-6',{gain:.52}),cb(V30),blk('cho',{rate:.2,depth:.4,mix:.35}),dl(400,.15),rv(1,.15)],'80s');
P('s-punk',G,'Punk','Rychlý a otevřený.','pop-punk',[gt(-54),am('marshall-jcm900-kanal-b-gain-16',{gain:.5,mid:.55}),cb(V30),rv(0,.12)],'');
P('s-skate',G,'Skate punk','Utažený rytmus, dvě kytary.','pop-punk',[gt(-52),blk('dual',{gain:.48,gain2:.5,wide:1,tight:.45},'mesa-mark-iv','marshall-jvm-od1'),cb(V30),rv(0,.12)],'melodic');
P('s-metal',G,'Moderní metal','6505+ s OD před ním.','metalcore',[gt(-46),cp('maxon-od808',{lev:4}),am('peavey-6505-cerveny',{gain:.44,tight:.55}),cb(MES,{mix:.45},V30),blk('dbl',{wide:.9})],'metalcore');
P('s-djent',G,'Djent','Extrémně utažený, tvrdý gate.','metalcore',[gt(-42),cp('horizon-precision-drive',{lev:4}),am('evh-5153-booster',{gain:.42,tight:.6}),cb(MES),blk('dbl',{wide:.9})],'');
P('s-thrash',G,'Thrash','Suchý a řezavý.','thrash',[gt(-50),cp('tube-screamer-mini-boost',{lev:2}),am('ksr-ceres-fialovy',{gain:.48,tight:.55}),cb(V30)],'');
P('s-death',G,'Švédský death','HM-2 se vším na doraz.','thrash',[gt(-46),cp('boss-hm-2-svedsky',{lev:2}),am('marshall-jcm2000-cisty',{gain:.55}),cb(V30)],'');
P('s-doom',G,'Doom / stoner','Muff, pomalu a nahlas.','tomb',[gt(-54),cp('little-big-muff',{lev:-2}),am('sovtek-mig-50-samotny',{gain:.5,bass:.6}),cb(GRB,{high:6000}),rv(0,.12)],'');
P('s-grunge',G,'Grunge','RAT a špinavý lampák.','power',[gt(-56),cp('proco-rat',{in:6,lev:-4}),am('friedman-dirty-shirley-nizky-drive',{gain:.5}),cb(V30),rv(0,.12)],'');
P('s-indie',G,'Indie','Křupavé kombo a krátký prostor.','stroke',[am('matchless-sc30',{gain:.58}),cb(VOX),rv(2,.16),blk('trm',{rate:4,depth:.4},'','',0)],'');
P('s-shoegaze',G,'Shoegaze','Fuzz utopený v ozvěnách.','power',[gt(-60),cp('little-big-muff',{lev:-4}),am('vox-ac15-nastaveni-1',{gain:.55}),cb(VOX),blk('cho',{mode:2,rate:.3,depth:.35}),dl(420,.35,{fb:.5,mode:1}),rv(1,.45,{dec:.7})],'ambient');
P('s-lead',G,'Univerzální lead','Hladký, zpívající, s delayem.','hammer',[gt(-56),am('soldano-high-gain',{gain:.52,mid:.56}),cb(V30),dl(420,.25,{mode:3}),rv(2,.16)],'solo');
P('s-fusion',G,'Fusion','Dumble a hladké legato.','slide',[cp('wampler-tumnus',{in:-6,lev:-4}),am('dumble-overdrive-special',{gain:.6}),cb(GRB),dl(380,.18,{mode:1}),rv(2,.18)],'solo');
P('s-dumble',G,'Hladký boutique','Dumble Overdrive Special, měkký a hutný.','mayer',[am('dumble-overdrive-special',{gain:.46}),cb(GRB),rv(2,.16)],'crunch blues');
P('s-worship',G,'Atmosférický čistý','Vox, tečkovaná ozvěna a shimmer.','celestial',[blk('comp',{sus:.35}),am('vox-ac10',{gain:.24}),cb(VOX),dl(420,.35,{fb:.42,mode:3}),rv(4,.28,{dec:.55})],'clean worship');
P('s-jc',G,'Čistý chorus osmdesátek','Roland JC-120 ve stereu.','pluck',[blk('comp',{sus:.45}),am('roland-jc-120'),cb(VOX),blk('cho',{rate:.24,depth:.5,mix:.6}),rv(2,.18)],'clean metallica');
P('s-garage',G,'Garážový rock','Malé kombo na doraz.','brit',[gt(-60),am('fender-deluxe-reverb',{gain:.6}),cb(FEN),rv(3,.12)],'crunch');
// ---------- NÁLADY A EFEKTY ----------
G='Nálady a efekty';
P('e-ambient',G,'Ambient plocha','Pozvolný náběh a nekonečný prostor.','celestial',[blk('vol',{swell:.5}),blk('comp',{sus:.6}),am('fender-twin-normal'),cb(FEN),dl(600,.45,{fb:.6,mode:3}),rv(4,.55,{dec:.7})],'swell');
P('e-shimmer',G,'Shimmer','Vysoké oktávy v dozvuku.','lunar',[blk('comp',{sus:.4}),am('fender-princeton-cisty',{gain:.55}),cb(FEN),dl(480,.25),rv(4,.5,{dec:.6})],'worship');
P('e-pozpatku',G,'Pozpátku','Echo hrající obráceně.','solo',[dv(4,.4,.5,.6),am('vox-ac15-nastaveni-1',{gain:.55}),cb(VOX),dl(700,.6,{mode:5,fb:.2}),rv(1,.25)],'');
P('e-leslie',G,'Varhany','Oktávy a rotační repro.','smooth',[blk('comp',{sus:.55}),blk('oct',{d1:.6,up:.8,dry:.45}),am('rockman-xpr-cisty',{gain:.4}),blk('rot',{fast:1,mix:1,drive:.1}),rv(2,.2)],'hammond');
P('e-akustika',G,'Akustická kytara','Elektrika jako akustika, rovnou bez aparátu.','pluck',[blk('comp',{sus:.35}),blk('aco'),blk('cho',{rate:.15,depth:.25,mix:.2}),rv(2,.18)],'acoustic');
P('e-basa',G,'Basa z kytary','Oktáva dolů bez přímého signálu.','jednohlas',[blk('comp',{sus:.6}),blk('pit',{semi:-12,pos:1,mix:1}),am('mesa-mark-iib-cisty',{gain:.55,bass:.6}),cb(GRB,{high:3500})],'bass');
P('e-robot',G,'Robot','Ring modulátor a lo-fi.','riff',[blk('rng',{freq:.45,mix:.6}),blk('lof',{bits:.4,rate:.45}),am('marshall-jcm900-kanal-a-gain-6'),cb(V30),dl(250,.2)],'noise');
P('e-radio',G,'Staré rádio','Úzké pásmo a praskavý zvuk.','riff',[dv(6,.4,.5,.55),blk('eq',{b0:-15,b1:-15,b2:-8,b4:4,b5:6,b6:3,b8:-15,b9:-15}),blk('lof',{bits:.55,rate:.4}),rv(0,.12)],'lofi');
P('e-dvanact',G,'Dvanáctistrunka','Oktáva nahoru, rozladění a chorus.','pluck',[blk('comp',{sus:.5}),blk('pit',{semi:12,pos:1,mix:.4,cent:6}),am('vox-ac15-nastaveni-2'),cb(VOX),blk('cho',{rate:.2,depth:.45,mix:.45}),rv(2,.16)],'12');
P('e-sekane',G,'Sekané akordy','Tremolo s ostrou hranou v tempu.','power',[gt(-56),am('marshall-jcm2000-crunch',{gain:.5}),cb(V30),blk('trm',{rate:8,depth:1,shape:1}),dl(375,.2,{mode:3}),rv(2,.12)],'');
P('e-synth',G,'Syntezátor','Oktávový fuzz a filtr.','solo',[gt(-50),dv(10,.8,.6,.5),blk('wah',{mode:1,pos:.3,sens:.7,q:.7}),am('fender-twin-normal'),cb(FEN),dl(400,.3,{mode:3}),rv(2,.2)],'');
G='Hudební nástroje';
P('n-hammond',G,'Hammondky','Tónová kola a rotační repro. Přepni ho na Rychle pro refrén.','akordy',[blk('ins',{kind:0}),blk('rot',{fast:0,mix:.9,drive:.35}),rv(2,.16)],'organ leslie deep purple');
P('n-varhany',G,'Kostelní varhany','Drž celé akordy a nech je doznít v lodi.','akordy',[blk('ins',{kind:1,att:.55}),rv(1,.42,{dec:.75,tone:.5,pre:30})],'organ kostel bach');
P('n-rhodes',G,'Elektrické piano','Měkké zvonivé akordy s tremolem do stran.','akordy',[blk('ins',{kind:2,dry:.12}),blk('trm',{rate:4.2,depth:.35,shape:3}),blk('cho',{rate:.15,depth:.3,mix:.25}),rv(2,.18)],'rhodes ep');
P('n-klavir',G,'Klavír','Hraj zřetelně a nech tóny doznít.','arpeggio',[blk('ins',{kind:3,dry:.12}),rv(1,.22,{dec:.45})],'piano');
P('n-cembalo',G,'Cembalo','Baroko z kytary.','arpeggio',[blk('ins',{kind:4,dry:.1}),rv(0,.24,{dec:.5})],'harpsichord');
P('n-vibrafon',G,'Vibrafon','Kovové kameny s chvěním.','arpeggio',[blk('ins',{kind:5}),blk('trm',{rate:5,depth:.45,shape:0}),rv(1,.26)],'vibraphone zvonky');
P('n-smycce',G,'Smyčce','Celá sekce. Drž akordy, hlasitost naběhne sama.','akordy',[blk('ins',{kind:6}),blk('cho',{rate:.12,depth:.3,mix:.3,mode:1}),rv(1,.34,{dec:.6})],'strings orchestr');
P('n-housle',G,'Housle','Sólo po jednom tónu. Dotahování a klouzání slyšíš.','melodie',[blk('ins',{kind:7}),rv(1,.28,{dec:.5})],'violin');
P('n-cello',G,'Violoncello','Hluboké a teplé, o oktávu níž.','melodie',[blk('ins',{kind:8,oct:1}),rv(1,.28,{dec:.55})],'cello apocalyptica');
P('n-fletna',G,'Flétna','O oktávu výš, s dechem.','melodie',[blk('ins',{kind:9,oct:3}),rv(1,.3,{dec:.5})],'flute');
P('n-trubka',G,'Trubka','Hrábni víc a zjasní se. V akordu je z ní sekce.','melodie',[blk('ins',{kind:10}),rv(1,.22)],'trumpet brass zeste');
P('n-saxofon',G,'Saxofon','Chraplavé sólo osmdesátých let.','melodie',[blk('ins',{kind:11}),dl(380,.2,{mode:1}),rv(2,.24)],'sax');
P('n-klarinet',G,'Klarinet','Dutý a jemný tón.','melodie',[blk('ins',{kind:12}),rv(1,.24)],'clarinet');
P('n-sbor',G,'Sbor','Zpívají tvoje akordy.','akordy',[blk('ins',{kind:13}),blk('cho',{rate:.1,depth:.35,mix:.35,mode:1}),rv(1,.42,{dec:.7})],'choir aah');
P('n-akordeon',G,'Akordeon','Dva rozladěné jazýčky, šanson i lidovka.','akordy',[blk('ins',{kind:14}),rv(0,.22,{dec:.45})],'accordion harmonika');
P('n-synt',G,'Syntezátor','Pilový lead s ozvěnou.','jednohlas',[blk('ins',{kind:15}),dl(375,.28,{mode:3,fb:.35}),rv(2,.18)],'synth lead saw');
P('n-plocha',G,'Syntezátorová plocha','Pomalu nabíhající koberec do shimmeru.','akordy',[blk('ins',{kind:16}),blk('cho',{rate:.1,depth:.5,mix:.4}),rv(4,.42,{dec:.6})],'pad ambient');
P('n-kytara-smycce',G,'Kytara a smyčce','Čistá kytara vpředu, orchestr za ní.','arpeggio',[blk('ins',{kind:6,dry:.75,lev:.5}),blk('cho',{rate:.12,depth:.25,mix:.2}),rv(1,.32,{dec:.6})],'strings layer balada');
P('n-synt-basa',G,'Basa ze syntezátoru','Tlustá basa o oktávu níž.','jednohlas',[blk('ins',{kind:17,oct:1}),blk('comp',{sus:.4})],'bass moog');
// Korekce barvy a hlasitosti změřené v tools/ladeni.py
function applyTuning(L){for(const p of F){const t=L[p.id];if(!t)continue;p.lev=t.l||0;p.sl=t.s;if(t.e)for(const b of p.r)if(b.t==='amp'||b.t==='dual')t.e.forEach((d,i)=>b.v[1+i]=Math.min(.95,Math.max(.05,b.v[1+i]+d)))}}
return{F,applyTuning}})();
// ---------- SÓLO ----------
// Co kytarista (nebo styl) pro sólo opravdu mění. Zápis: [blok, hodnoty, zapnuto]; blok, který v řetězu není, se přidá.
// Hodnota jako text '+.1' se přičte. Neznámý zvuk dostane plán podle toho, jak moc zkresluje jeho aparát.
const SOLO={
 'edge-ulice':{as:'edge'},'edge-nenasel':{as:'edge'},'edge-den':{as:'edge'},'edge-mesto':{as:'edge'},
 'hetfield-cisty':{as:'hetfield-osmdesat'},'hetfield-osmdesat':{di:'slide',o:[['comp',{sus:.6}],['drv',{voice:4,gain:.35,lev:.62}],['cho',{mix:.2}],['dly',{time:430,mix:.26}]]},'hetfield-akustika':{di:'melodie',o:[['comp',{sus:.55}],['dly',{time:400,mix:.2}]]},
 'may':{di:'solo',o:[['drv',{gain:'+.15'}],['amp',{gain:'+.06'}],['dly',{time:330,mix:.16,mode:1,fb:.2}]]},
 'may-riff':{as:'may'},'may-funk':{di:'solo',o:[['comp',{},0],['drv',{voice:0,gain:.75,lev:.68}],['amp',{gain:'+.25'}],['dly',{time:330,mix:.16,mode:1,fb:.2}]]},
 'zakk':{di:'hammer',o:[['wah',{pos:.62,q:.35}],['cho',{},0],['cap',{lev:'+2'}],['amp',{gain:'+.06',mid:'+.12'}],['dly',{time:420,mix:.24}]]},
 'slash':{di:'slide',o:[['wah',{},0],['drv',{voice:3,gain:.35,tone:.4,lev:.68}],['amp',{gain:'+.08',mid:'+.12',treble:'-.12'}],['dly',{time:440,mix:.26}]]},
 'hendrix':{di:'solo',o:[['wah',{pos:.6,q:.3}],['drv',{gain:'+.2'}],['amp',{gain:'+.08'}],['dly',{time:300,mix:.2,mode:1}]]},
 'hendrix-vibe':{di:'solo',o:[['drv',{gain:'+.3',lev:'+.08'}],['amp',{gain:'+.15',mid:'+.1'}],['dly',{time:360,mix:.24,mode:1}]]},
 'gilmour-cisty':{di:'slide',o:[['cho',{},0],['drv',{voice:8,gain:.6,tone:.45,lev:.55}],['amp',{mid:'+.12'}],['dly',{time:440,mix:.34,fb:.4}]]},
 'evh':{di:'behy',o:[['drv',{voice:1,gain:.4,lev:.7}],['amp',{gain:'+.08',mid:'+.1'}],['dly',{time:400,mix:.26,mode:1}]]},
 'angus':{di:'solo',o:[['drv',{voice:1,gain:.45,lev:.74}],['amp',{gain:'+.12',mid:'+.15'}],['rev',{mix:'+.06'}]]},
 'page':{di:'solo',o:[['drv',{gain:'+.2',lev:'+.05'}],['amp',{mid:'+.12'}],['dly',{time:320,mix:.26,mode:1}]]},
 'iommi':{di:'solo',o:[['drv',{gain:'+.2'}],['amp',{gain:'+.1',mid:'+.12'}],['dbl',{time:.45,wide:.7}]]},
 'hetfield':{di:'hammer',o:[['eq',{},0],['wah',{pos:.6,q:.35}],['amp',{gain:'+.05',mid:'+.25',treble:'-.08'}],['dly',{time:400,mix:.26}]]},
 'dimebag':{di:'hammer',o:[['eq',{},0],['dbl',{time:.3,wide:.8}],['amp',{mid:'+.25'}],['dly',{time:360,mix:.24}]]},
 'cobain':{di:'slide',o:[['cap',{in:'+3'}],['cho',{rate:.2,depth:.6,mix:.55}],['amp',{mid:'+.15'}]]},
 'morello':{di:'solo',o:[['pit',{semi:12,pos:1,mix:1}],['amp',{gain:'+.06',mid:'+.1'}],['dly',{time:330,mix:.2}]]},
 'frusciante':{di:'solo',o:[['wah',{pos:.6,q:.3}],['drv',{voice:8,gain:.6,tone:.5,lev:.55}],['amp',{mid:'+.1'}],['dly',{time:360,mix:.18}]]},
 'bellamy':{di:'solo',o:[['drv',{voice:8,gain:.75,tone:.55}],['wah',{pos:.65,q:.35}],['amp',{mid:'+.15'}],['dly',{time:380,mix:.26}]]},
 'white':{ref:[['oct',{},0],['cap',{}]],di:'solo',o:[['oct',{d1:0,up:.95,dry:.6}],['cap',{}],['amp',{mid:'+.1'}],['dly',{time:300,mix:.16,mode:1}]]},
 'srv':{di:'solo',o:[['cap',{in:'+4'}],['amp',{gain:'+.15',mid:'+.15'}],['rev',{mix:'+.05'}]]},
 'clapton':{di:'slide',o:[['drv',{voice:9,gain:.55,tone:.4,lev:.6}],['amp',{gain:'+.1',mid:'+.1',treble:'-.2'}]]},
 'king':{di:'mayer',o:[['drv',{voice:1,gain:.4,lev:.7}],['amp',{gain:'+.15',mid:'+.15'}],['rev',{mix:'+.06'}]]},
 'knopfler':{di:'mayer',o:[['drv',{voice:4,gain:.35,lev:.65}],['amp',{mid:'+.12'}],['dly',{time:420,mix:.22}]]},
 's-jazz':{di:'mayer',o:[['comp',{sus:.4}],['amp',{mid:'+.15'}],['rev',{mix:'+.05'}]]},
 's-country':{di:'mayer',o:[['comp',{sus:.6}],['drv',{voice:4,gain:.35,lev:.68}],['dly',{time:125,mix:.34,fb:.12}]]},
 's-funk':{di:'mayer',o:[['drv',{voice:4,gain:.4,lev:.66}],['wah',{}],['dly',{time:360,mix:.18}]]},
 'e-leslie':{di:'slide',o:[['oct',{d1:.3,up:1}],['rot',{fast:1,drive:.4}]]},
};
const amt=(r,cat)=>{const a=r.find(b=>b.t==='amp'||b.t==='dual');return a?((cat[a.a]||{}).d||0):0},leadDi=d=>['solo','behy','hammer','slide'].includes(d);
// Vrátí {di: ukázka, o: změny}; r = bloky základní varianty, cat = katalog aparátů podle id
function soloPlan(id,di,r,cat){let s=SOLO[id];if(s&&s.as)s=SOLO[s.as];if(s)return s;const d=amt(r,cat),on=t=>r.find(b=>b.t===t&&b.on),amp=r.some(b=>b.t==='amp'||b.t==='dual'),dist=on('drv')||on('cap'),o=[];
 // zvuk, který už sólový je: jen přidat
 if(leadDi(di)&&(on('dly')||on('drv')||on('cap')))return{di,o:[...(on('drv')?[['drv',{gain:'+.12'}]]:on('cap')?[['cap',{in:'+3'}]]:[]),['amp',{gain:'+.08',mid:'+.12'}],['dly',on('dly')?{mix:'+.08'}:{time:420,mix:.24}]]};
 if(on('ins'))return{di:'melodie',o:[['ins',{vib:'+.2',dyn:'+.15',lev:'+.1'}],['dly',{time:400,mix:.2}]]};
 if(!amp)return{di:id.startsWith('e-')?di:'slide',o:[['comp',{sus:.55}],['dly',{time:400,mix:.24}]]};
 o.push(['dbl',{},0],['trm',{},0],['eq',{},0]);
 if(d>7.5)o.push(...(dist?[]:[['drv',{voice:2,gain:.2,tone:.5,lev:.72}]]),['amp',{gain:'+.05',mid:'+.22',treble:'-.05',tight:'+.1'}],['dly',{time:420,mix:.28}]);
 else if(d>3||dist)o.push(dist?(on('drv')?['drv',{gain:'+.18',lev:'+.05'}]:['cap',{in:'+4'}]):['drv',{voice:3,gain:.45,tone:.5,lev:.66}],['amp',{gain:'+.12',mid:'+.16'}],['dly',{time:400,mix:.26}]);
 else o.push(['comp',{sus:.55}],['drv',{voice:2,gain:.6,tone:.5,lev:.62}],['amp',{gain:'+.12',mid:'+.14'}],['dly',{time:380,mix:.26}]);
 return{di:d>7.5?'hammer':d>3||dist?'solo':'slide',o}}
// Jedna změna: vrátí nové hodnoty bloku
const soloVals=(t,v,set)=>FX[t].p.map((p,i)=>{const x=set[p.k];return x===undefined?v[i]:p.o?x:Math.min(p.b,Math.max(p.a,typeof x==='string'?v[i]+ +x:x))});
if(typeof module!=='undefined'){try{applyTuning(JSON.parse(require('fs').readFileSync(__dirname+'/urovne.json')))}catch(e){}module.exports={F,rigText,soloPlan,soloVals,SOLO}}
