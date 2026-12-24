# Nožní ovládání: napodobuje různé pedály (momentary, s držením stavu, jen stisk, klávesy, obrácený expresní pedál) a výpadky. Spouští se z ui.py
W=g.wait_for_timeout;CC=lambda c,v:J("a=>onNative('midi',[176,...a])",[c,v]);MAP=lambda:J("map.map(m=>[m.s,m.a,m.h||0,m.l||0].join())")
def tap_(c,ms=40): CC(c,127);W(ms);CC(c,0);W(130)
VOL=lambda:J("(LOG.filter(x=>x[0]==='global'&&x[1]===7).pop()||[])[2]")
wah=lambda:J("(b=>b?[b.on,b.v[0],+b.v[1].toFixed(2)]:null)(cur.r.find(b=>b.t==='wah'))")
J("map=[];dirty=false;src='live';ST.c1=.2;start();pick('slash')")
g.click('nav [data-p=set]');J("sop=new Set(['ped']);settings()");sh('n0')
# krok za krokem: čtyři momentary přepínače a expresní pedál s obrácenou polaritou a rozsahem 6–118
g.click('text=Nastavit krok za krokem');W(100);sh('n1')
for i,c in enumerate((20,21,22,23)):
    assert f'{i+1}. tlačítko' in g.inner_text('#bs .ft'),g.inner_text('#bs .ft');CC(11,60+i);tap_(c)      # pata pedálu se přitom chvěje, nesmí se chytit
CC(21,127);W(30);CC(21,0);assert 'už mám' in g.inner_text('#toast span')
g.click('text=Víc tlačítek nemám');W(50);sh('n2')
for v in list(range(118,5,-7))+[6]: CC(11,v);W(12)
W(1300);assert g.inner_text('#bs h3')=='Co budou dělat',g.inner_text('#bs h3');sh('n3');assert 'Podržet: Předchozí zvuk' in g.inner_text('#bs')
g.click('#bs .btn.pri');W(50);m=MAP();assert 'c20,s0,0,0' in m and 'c23,wah,0,0' in m and 'c20,prev,1,0' in m and any(x.startswith('c11,exp') for x in m),m;x=J("map.find(m=>m.a==='exp')");assert x['inv']==1 and x['lo']==6 and x['hi']==118,x;sh('n4')
# varianty, sólo a dlouhý stisk
g.click('nav [data-p=rig]');n0=J('cur.id');tap_(21);assert J('cur.si')==2 and not J('dirty'),(J('cur.si'),J('dirty'));tap_(22);assert J('cur.si')==3;tap_(20);assert J('cur.si')==0 and J('cur.id')==n0
CC(21,127);W(700);assert J('cur.id')!=n0;CC(21,0);W(30);assert J('cur.si')==0;CC(20,127);W(700);CC(20,0);assert J('cur.id')==n0
# hlasitost: špička = naplno (pedál je obrácený), pata = ticho; při změně zvuku zůstává
CC(11,6);assert VOL()==1;CC(11,118);assert VOL()==0;CC(11,62);v=VOL();assert .15<v<.4,v;J("LOG=[]");CC(21,127);W(700);CC(21,0);assert abs(VOL()-v)<.001
CC(20,127);W(700);CC(20,0)
# kvákadlo ve zvuku, který ho nemá: vloží se, hlasitost jde naplno, pedál hýbe kvákadlem a zvuk není „neuložený“
J("cur.r=cur.r.filter(b=>b.t!=='wah');send()");assert wah() is None;tap_(23);assert wah()[:2]==[1,0] and VOL()==1 and not J('dirty'),(wah(),VOL());CC(11,118);assert wah()[2]==0 and VOL()==1;CC(11,6);assert wah()[2]==1;CC(11,62);z=J("(r=>r.indexOf('wah')<r.indexOf('amp'))(cur.r.map(b=>b.t))");assert z
tap_(21);assert J('cur.si')==2 and wah()[0]==1,'kvákadlo drží přes varianty';J("stage();$('#stage').classList.add('on')");W(400);assert 'vákadlo zapnuté' in g.inner_text('#stage .nx');sh('n5')
# po vypnutí kvákadla hlasitost neskočí, chytí se až na špičce
tap_(23);assert wah()[0]==0;J("LOG=[]");CC(11,70);assert VOL() is None;CC(11,6);assert VOL()==1;CC(11,62);assert VOL()<.4;W(400);assert 'lasitost' in g.inner_text('#stage .nx')
# zrušení přiřazení staženého pedálu vrátí hlasitost
J("MB=map;map=map.filter(m=>m.a!=='exp');mapSave()");assert VOL()==1;J("map=MB");CC(11,62);assert VOL()<.4
# odpojení vrátí hlasitost
J("onNative('midiOff','FootCtrl')");assert VOL()==1 and 'zpátky naplno' in g.inner_text('#toast span')
# ladička nohou na Pódiu i mimo něj
T=lambda:J("LOG.filter(x=>x[0]==='global'&&x[1]===4).pop()[2]")
CC(22,127);W(700);CC(22,0);assert T()==1 and J('tunF');CC(22,127);W(700);CC(22,0);assert T()==0;J("$('#stage').classList.remove('on')");CC(22,127);W(700);CC(22,0);assert T()==1 and J("pg==='too'&&tl==='tun'");tap_(20);assert T()==0 and J('pg')=='rig' and J('cur.si')==0
J("act('tun')");g.click('nav [data-p=lib]');assert T()==0 and not J('tunF')
# přepínač, který drží stav: pozná se při učení a bere každé sešlápnutí
def learn_(a,h=0): W(150);J("a=>{addA=a[0];addH=a[1];sop=new Set(['ped']);page('set')}",[a,h]);g.locator('text=Přiřadit').first.click()
learn_('next');CC(30,127);W(1700);assert 'c30,next,0,1' in MAP(),MAP();i0=J("pool().findIndex(p=>p.id===cur.id)")
for v in (0,127,0): CC(30,v);W(600)
assert J("pool().findIndex(p=>p.id===cur.id)")==i0+3
# pedál, který posílá jen 127 bez puštění
learn_('prev');CC(31,127);W(1700);i0=J("pool().findIndex(p=>p.id===cur.id)");CC(31,127);W(600);CC(31,127);W(100);assert J("pool().findIndex(p=>p.id===cur.id)")==i0-2
# omylem dlouze držený obyčejný přepínač se po třech rychlých stiscích opraví
learn_('byp');CC(32,127);W(1700);CC(32,0);assert 'c32,byp,0,1' in MAP()
for _ in range(3): W(200);tap_(32,60)
assert 'c32,byp,0,0' in MAP(),MAP();J("byp&&bypass()")
# dlouhý stisk na pedálu bez puštění nejde a appka to řekne
learn_('loop',1);CC(33,127);W(1700);assert 'c33,loop,0,1' in MAP() and 'dlouhý stisk na něm nejde' in g.inner_text('#toast span')
# nota, program a klávesa pedálu na otáčení stránek (stisk i puštění hned po sobě)
learn_('wah');J("onNative('midi',[144,60,90]);onNative('midi',[144,60,0])");assert 'n60,wah,0,0' in MAP();W(320);learn_('fdly');J("onNative('midi',[192,5,0])");W(320);assert 'p5,fdly,0,1' in MAP();learn_('next');J("onNative('key',[93,1]);onNative('key',[93,0])");assert 'k93,next,0,0' in MAP()
i0=J("pool().findIndex(p=>p.id===cur.id)");J("onNative('key',[93,1]);onNative('key',[93,0]);onNative('key',[93,1]);onNative('key',[93,0])");assert J("pool().findIndex(p=>p.id===cur.id)")==i0+2
q=J('cur.id');J("onNative('midi',[192,2,0])");assert J("cur.id")==q;J("MB=map;map=[];onNative('midi',[192,2,0])");assert J("cur.id===pool()[2].id");J("map=MB")
# pedál, který při jednom sešlápnutí pošle program i CC (v obou pořadích): zapíše se jen CC, druhé tlačítko se nepřeskočí
J("foot()");W(350)
for i,c in enumerate((40,41,42,43)):
    a=lambda:J("i=>onNative('midi',[192,i,0])",i);W(320);(a() if i%2 else None);CC(c,127);(None if i%2 else a());W(60);CC(c,0);W(30);assert J('fw.sw.length')==i+1,(i,J('JSON.stringify(fw.sw)'))
assert J("fw.sw.map(x=>x.s+x.l).join()")=='c400,c410,c420,c430',J('JSON.stringify(fw.sw)');J("shut()")
# expresní pedál s mono kabelem skoro nemění hodnotu
learn_('xvol');[(CC(12,v),W(20)) for v in (60,61,62,63,64,65)];W(1200);assert 'TRS' in g.inner_text('#toast span'),g.inner_text('#toast span');[(CC(12,v),W(10)) for v in range(0,128,6)];W(1300);assert any(x.startswith('c12,xvol') for x in MAP()) and J("map.find(m=>m.s==='c12').inv")==0,(MAP(),J('JSON.stringify(map)'),J('!!learn'))
# samostatné kvákadlo: zapne se pohybem, na patě se vypne
learn_('xwah');[(CC(13,v),W(10)) for v in list(range(0,128,6))+[127]];W(1300);J("dirty=false;pick('slash')");CC(13,60);assert wah()[0]==1,(wah(),MAP());CC(13,0);W(500);assert wah()[0]==0,wah();CC(13,90);assert wah()[0]==1 and .6<wah()[2]<.8,wah();CC(13,0);W(500)
# skupiny efektů a chybějící efekt
J("cur.r=cur.r.filter(b=>!GR.fmod.includes(b.t));act('fmod')");assert 'není' in g.inner_text('#toast span');d=J("JSON.stringify(cur.r.filter(b=>b.t==='rev').map(b=>b.on))");J("act('frev');act('frev')");assert J("JSON.stringify(cur.r.filter(b=>b.t==='rev').map(b=>b.on))")==d
# přiřazení ze starší verze appky
J("map=[{s:'c11',a:'exp'},{s:'k21',a:'next'},{s:'c64',a:'b0'}];dirty=false;pick('zakk')");w0=J("cur.r.find(b=>b.t==='wah').on");J("setOn(cur.r.find(b=>b.t==='wah'),1)");CC(11,127);assert wah()[2]==1;J("onNative('key',[21,1])");J("onNative('midi',[176,64,127])");J("sop=new Set(['ped']);page('set')");sh('n6')
# volume pedál přímo v řetězci má přednost před celkovou hlasitostí
J("dirty=false;pick('slash');putIn(blk('vol'),0);map=[{s:'c11',a:'exp',lo:0,hi:127}]");CC(11,64);assert J("cur.r[0].v[0]")<.6 and VOL()==1;J("dirty=false;pick('blink')");assert 0<VOL()<.4;CC(11,127)
# dva expresní pedály: jeden kvákadlo, druhý čistě hlasitost, navzájem si nepřekážejí
J("dirty=false;pick('slash');map=[{s:'c11',a:'exp',lo:0,hi:127},{s:'c13',a:'xwah',lo:0,hi:127}]");CC(11,64);v=VOL();CC(13,80);assert wah()[0]==1 and VOL()==v;CC(11,90);assert VOL()>v and .55<wah()[2]<.75;CC(13,0);W(500);assert wah()[0]==0;CC(11,64);assert VOL()==v;CC(11,127)
# kvákadlo bez expresního pedálu se otevírá samo
J("map=[{s:'c23',a:'wah'}];dirty=false;pick('slash');cur.r=cur.r.filter(b=>b.t!=='wah')");tap_(23);assert wah()[:2]==[1,1];tap_(23);assert wah()[0]==0;tap_(23);assert J("cur.r.filter(b=>b.t==='wah').length")==1
# karta vypadne při hraní a vrátí se: appka hraje dál sama. Po ručním vypnutí ne.
J("ST.on=1;src='live';start()");W(300);J("window.DV0=DV;DV=DV.filter(d=>d.kind!=='usb'&&d.kind!=='mic');dev.in='auto';ST.lost=1;onNative('devices','')");assert J('ST.on')==0 and 'odpojila' in g.inner_text('#toast span');W(300);J("ST.lost=0;DV=DV0;onNative('devices','')");assert J('ST.on')==1 and 'zpátky' in g.inner_text('#toast span')
W(300);g.click('#pwr');W(300);assert J('ST.on')==0;J("DV=DV0.filter(d=>d.kind!=='usb');onNative('devices','');DV=DV0;onNative('devices','')");assert J('ST.on')==0;J("start()");W(300)
# aparát: tři režimy
J("sop=new Set(['dev']);page('set')");g.click('text=Aparát, jen pedály');assert J("LOG.filter(x=>x[0]==='global'&&x[1]===6).pop()[2]")==2 and 'hraje ten tvůj' in J("mute(amps())")[0];g.locator('text=Co je na konci kabelu').scroll_into_view_if_needed();W(200);sh('n7');g.click('text=Vypnout zvuky oznámení');assert J("LOG.some(x=>x[0]==='dnd')");J("opt.amp=0;save('opt',opt);globals()")
J("map=[];volP=1;dirty=false;pick('may')")
print('nohy',er)
