# Kytarová škola a podkresy, spouští se z ui.py
J("src='auto';dirty=false;pick('may')")
g.click('nav [data-p=sko]');sh('s0');assert g.locator('#p-sko .op').count()==4;g.locator('#p-sko .op').first.click();assert J("SK.from")=='zac';sh('s1')
g.locator('.skh .btn').first.click();assert g.is_visible('#les') and J('skO')==1;sh('s2')
# každá lekce i cvičení se vykreslí a vejde na šířku
for l in J('LEK.map(l=>[l.id,l.ex.length])'):
    J('i=>{skV=[];lesson(i)}',l[0])
    for e in range(l[1]): J('e=>{SK["x"+skV_id]=e;skDraw()}'.replace('skV_id','"%s"'%l[0]),e);assert J("[...document.querySelectorAll('#les svg')].filter(s=>!s.closest('.ccs')).every(s=>s.getBoundingClientRect().right<=innerWidth+1)"),l[0];w=J("(()=>{const t=[...document.querySelectorAll('#les .tab .n')].map(e=>e.getBoundingClientRect());let m=99;for(let i=1;i<t.length;i++)if(Math.abs(t[i].top-t[i-1].top)<2)m=Math.min(m,t[i].left-t[i-1].right);return m})()");assert w>-1,(l[0],e,w)
    assert J("document.querySelector('#les .bd').scrollWidth<=document.querySelector('#les .bd').clientWidth+1"),l[0]
for i in ('kapela','emam','dotah','unik','blues','t-intervaly','jmay'): J('i=>{skV=[];lesson(i)}',i);sh('l_'+i)
# přehrání: zvuk lekce, odpočítání, ukazatel, zastavení
J("skV=[];LOG=[];skZ='';SK.xriff1=0;SK.bpm={};lesson('riff1')");g.click('#les .ctl .btn >> nth=0');L=J("LOG.filter(x=>x[0]==='lesson').pop()");assert L[2]==1 and L[3]==4 and len(L[1].split('\n'))>8,L;assert J("LOG.some(x=>x[0]==='rig')")
J("ST.sm=1;ST.sp=-40000");g.wait_for_timeout(200);assert g.inner_text('#les .pct') in '1234';J("ST.sp=5000");g.wait_for_timeout(200);assert J("P.i")>=0;sh('s3');g.click('#les .ctl .btn >> nth=0');print('stop',J('P.mode'),J("LOG.filter(x=>x[0]==='lesson').map(x=>x[2]).join()"));assert J('P.mode')==0
g.click('#les .tp .btn >> nth=1');assert J("SK.bpm['riff1-0']")==85
# hraní s bicími: přesnost ze zachycených úderů
J("src='live';dirty=false");g.click('#les .ctl .btn >> nth=1');J("ST.sm=2;ST.lat=20;HT=P.p.bars.flat().map(e=>Math.round(e.t*60/P.bpm*48000+20*48+(Math.random()-.5)*900)).join();ST.sp=Math.round(P.p.beats*60/P.bpm*48000)+9600");g.wait_for_timeout(250);t=g.inner_text('#les .pm0');print('presnost:',t);assert ' z ' in t and 'Jde ti to' in t;sh('s4');J("skStop()")
# po jednom tónu: čeká na správnou výšku
g.click('#les .ctl .btn >> nth=2');assert 'Struna E' in g.inner_text('#les .pm0');J("window.HZ=110;HT='1'");g.wait_for_timeout(220);assert J('P.k')==0;J("window.HZ=82.41;HT='2'");g.wait_for_timeout(250);assert J('P.k')==1,J('P.k');g.wait_for_timeout(200);assert J('P.k')==1;J("HT='3'");g.wait_for_timeout(250);assert J('P.k')==2;J("skStop();window.HZ=0")
g.locator('#les .fin .btn').first.click();assert J("!!SK.done.riff1");g.locator('#les .fin .btn').nth(1).click();assert g.inner_text('#les .hd b')=='Power akord'
# nástroje: návrat zpět na lekci
J("skV=[];lesson('emam')");g.locator('#les >> text=Zkontrolovat struny akordu').click();assert g.inner_text('#les .hd .btn')=='Zpět';sh('t1');g.locator('#les >> text=Zkontrolovat struny').last.click()
for h in (82.41,123.47,164.81,196,246.94,329.63): J('h=>{window.HZ=h}',h);g.wait_for_timeout(140)
sh('t1b');print('struny',g.locator('.sts b.on').count(),J('src'),J('!!skT'),g.inner_text('#les .hd b'));assert g.locator('.sts b.on').count()==6;J("window.HZ=0;onNative('back','')");assert g.inner_text('#les .hd b')=='Em a Am'
J("skV=[];minTool(['Em','Am'])");g.locator('#les >> text=Start').click();g.wait_for_timeout(3300);J("HT='1,2,3'");g.wait_for_timeout(250);assert g.inner_text('#les .big')=='3';sh('t2');J("skT.off()")
J("skV=[];bendTool()");g.locator('#les >> text=Zkusit').click();J('window.HZ=293.66*Math.pow(2,2/12)');g.wait_for_timeout(700);assert '1 z 5' in g.inner_text('#les .ctr');sh('t3');J("skT.off();window.HZ=0")
J("skV=[];neckTool()");sh('t4');J("skT.off();src='auto';skV=[];neckTool()");sh('t5');k=J('[...document.querySelectorAll("#les .ans button")].length');assert k==4
J("skV=[];skLeave()");assert not g.is_visible('#les') and J('skO')==0
# dnešní cvičení
g.click('nav [data-p=sko]');sh('s5');g.locator('.skh .btn').nth(1).click();g.locator('#bs .op').first.click();assert g.is_visible('#plan');n=J('plan.s.length');sh('s6')
for _ in range(n-1): g.click('#plan .btn')
assert J('pg')=='too' and J('tl')=='bck' and J('plan')is None;assert not g.is_visible('#les')
# odkazy
J("skV=[];LOG=[];lesson('power')");g.locator('#les summary',has_text='Videa').click();g.locator('#les .vi').first.click();assert J("LOG.filter(x=>x[0]==='link')[0][1]")=='https://www.youtube.com/watch?v=ZBYoI7e3v5Y';sh('s7');J('skLeave()')
# podkresy: katalog sól
def yt(o): J("o=>onNative('yt',JSON.stringify(o))",o)
def last(k): return J("k=>LOG.filter(x=>x[0]===k).pop()",k)
J("pb={v:'sola',f:{},c:'bal',sc:'pent',vol:100,k:{},my:[]};LOG=[];tl='bck';page('too')");sh('p1');n=J('SOLA.length');assert g.locator('#p-too .vr').count()==n
for q,c in (('metallica',5),('acdc',3),('bb king',1),("don't stop",1),('stairway',1),('zzzz',0)): g.fill('#p-too input[type=search]',q);assert g.locator('#p-too .vr').count()==c,q
g.fill('#p-too input[type=search]','Eruption');sh('p1b');g.locator('#p-too >> text=Hledat „Eruption“').click();assert 'Eruption%20guitar%20backing' in last('link')[1]
g.fill('#p-too input[type=search]','');g.locator('#p-too .chips button',has_text='Blues').first.click();assert g.locator('#p-too .vr').count()==J("SOLA.filter(s=>s[4]==='blu').length");J("pb.f={};tools()")
# přehrávač: otevření, stav, smyčka, rychlost, stupnice, verze
g.locator('#p-too .vr',has_text='Nothing Else Matters').click();assert g.is_visible('#yt') and J('ytO')==1;L=last('ytOpen');assert L[1]=='VfV7O0AYQvE' and abs(L[4]/L[5]-16/9)<.02 and L[6]==J('innerWidth'),L;assert last('source')[1]==0
sh('y1');yt({'ok':1,'n':'x'});yt({'t':10.5,'d':46,'s':1});assert g.inner_text('#ytp')=='Pauza';g.click('#yta');yt({'t':21,'d':46,'s':1});g.click('#ytb');assert last('ytDo')[1:]==['loop',10.5,21];g.locator('#yt .tg button',has_text='75').click();assert last('ytDo')[1:]==['rate',.75,0];g.click('#ytp');assert last('ytDo')[1]=='pause';sh('y2')
assert 'E moll pentatonika' in g.inner_text('#yt .bd');g.locator('#yt .tg button',has_text='Celá stupnice').click();assert g.locator('#yt .nk circle').count()==17;g.locator('#yt .tp .btn').first.click();assert 'E♭ moll' in g.inner_text('#yt .tp') and 'původně E moll' in g.inner_text('#yt .tp');g.locator('#yt .tp .btn').nth(1).click();g.evaluate("document.querySelector('#yt .bd').scrollTop=430");sh('y3')
g.locator('#yt .chips button').nth(2).click();assert last('ytOpen')[1]=='ou32yaVxc64';J("onNative('back','')");assert not g.is_visible('#yt') and J('ytO')==0 and last('ytClose') and last('source')[1]==1
# chyby: zakázané vložení, bez internetu, vlastní kapela ve stejné tónině
J("LOG=[]");g.locator('#p-too .vr',has_text='Stairway').click();assert not last('ytOpen') and 'uvnitř appky nepustí' in g.inner_text('#ytv');sh('y4');g.locator('#ytv .btn').click();assert last('link')[1].endswith('2scGAlF_fQE');J('ytLeave()')
g.locator('#p-too .vr',has_text='Time').first.click();yt({'e':150});assert J('yt.i')==1 and last('ytOpen')[1]=='6PINDPmw4Iw' and 'zkouším' in g.inner_text('#toast');yt({'e':101});assert 'nepustí' in g.inner_text('#ytv');J("src='live';ST.on=1;LOG=[]");g.wait_for_timeout(150);g.locator('#ytv .btn').click();assert last('background')[1] is True and last('link')[1].endswith('6PINDPmw4Iw');J("onNative('resume','')");assert last('background')[1] is False;J("src='auto';ytLeave()");g.locator('#p-too .vr',has_text='Paranoid').click();yt({'e':'net'});assert 'internet' in g.inner_text('#ytv') and g.locator('#ytv .btn').count()==2;g.locator('#ytv .btn').first.click();assert last('ytOpen')[1]=='sgo1ptlYcx8';J("onNative('yt','<x>');onNative('yt','5')");J('ytLeave()')
J("LOG=[]");g.locator('#p-too .vr',has_text='Californication').click();g.locator('#yt >> text=Hrát s kapelou v appce').click();g.wait_for_timeout(150);assert J("pb.v")=='kap' and J("tr.play")==1 and 'A dur' in g.inner_text('#p-too .tp >> nth=0'),g.inner_text('#p-too .tp >> nth=0')
# kapela v appce
J("pk.id='metbal';pk.s={};pb.c='bal';tr.play=0;LOG=[];tools()");sh('p2');g.locator('#p-too .pad').click();g.wait_for_timeout(120);assert J("tr.play")==1 and last('track')[1]==1;a=last('band')[1]
g.locator('#p-too .tp').first.locator('.btn').nth(1).click();g.wait_for_timeout(700);assert 'F moll' in g.inner_text('#p-too .tp >> nth=0') and last('band')[1]!=a;J("ST.tr=1;ST.tp=ST.tt*.3");g.wait_for_timeout(200);assert g.locator('#pkg .on').count()==1;g.evaluate("document.querySelector('main').scrollTop=520");sh('p3')
for q in J('PODK.map(p=>[p.id,p.c])'):
    for z in ('pent','blues','cela'): J("q=>{pk.id=q[0];pb.c=q[1];pb.sc=q[2];tools()}",[*q,z]);assert J("document.documentElement.scrollWidth<=innerWidth"),q;assert J("[...document.querySelectorAll('#p-too .nk circle')].every(c=>+c.getAttribute('cx')>20&&+c.getAttribute('cx')<skW())"),(q,z)
J("pb.sc='pent';tr.play=0;trk()")
# každé sólo se vykreslí a vejde na šířku
for i in range(n): J("i=>{ytOpen(PB.sola[i])}",i);assert J("(b=>b.scrollWidth<=b.clientWidth+1)(document.querySelector('#yt .bd'))"),i
J("ytLeave()")
# moje: odkaz, sdílení z YouTube, název z přehrávače, odebrání
g.locator('#p-too .sg2 button').nth(3).click();sh('p5');g.fill('#p-too input[type=text]','nesmysl');g.locator('#p-too >> text=Přidat').last.click();assert 'není odkaz' in g.inner_text('#toast') and J('pb.my.length')==0
J("onNative('share','Super jam https://youtu.be/btAvJJT9kys?si=abc')");assert last('ytOpen')[1]=='btAvJJT9kys' and g.is_visible('#yt');yt({'ok':1,'n':'Můj <b>jam</b>'});assert g.inner_text('#yt .hd b')=='Můj <b>jam</b>';g.locator('#yt .tp .btn').nth(1).click();assert 'E moll' in g.inner_text('#yt .tp');g.locator('#yt .tg button',has_text='Dur').click();assert 'E dur pentatonika' in g.inner_text('#yt .bd');sh('y5');J("onNative('back','')");assert 'E dur' in g.inner_text('#p-too .vr em');sh('p6')
g.locator('#p-too .vr').click();g.locator('#yt >> text=Odebrat z mých').click();assert J('pb.my.length')==0;g.click('#toast button');assert J('pb.my.length')==1;J("pb.my=[];pb.k={};pb.v='sola';pbSave()")
assert J("['https://www.youtube.com/watch?v=VfV7O0AYQvE&t=3','https://m.youtube.com/watch?app=x&v=VfV7O0AYQvE','https://youtube.com/shorts/VfV7O0AYQvE?x','https://youtube.com/live/VfV7O0AYQvE'].every(u=>ytFind(u)==='VfV7O0AYQvE')&&!ytFind('https://example.com/')")
J("tl='trk';tools()");assert not g.is_visible('#tkp');J("onNative('track','Skladba.mp3')");g.locator('#p-too .tp .btn').nth(1).click();assert J("LOG.filter(x=>x[0]==='transpose').pop()[1]")==1 and 'půltón výš' in g.inner_text('#p-too .tp');g.evaluate("document.querySelector('main').scrollTop=400");sh('p4')
J("tr={n:'',play:0,sp:1,v:.7,a:-1,b:-1};ST.tr=0;ST.sm=0;src='auto';page('rig')")
# Red Special: vypínače, fáze, polohy podle skladeb, vlastní kytara, varianty; výměna aparátu z hlavní obrazovky
J("dirty=false;pick('may-solo');LOG=[]");R_=lambda:J("fst('rsp').v.slice(0,4).join()");assert R_()=='0,1,2,0' and J("cur.r[0].t")=='rsp';J("view('board');sel=0;draw()");assert g.locator('.rs .on').count()==5 and 'Bohemian' in g.inner_text('.fc .chips.sc .on')
g.locator('.rc').nth(2).locator('button').first.click();assert R_()=='0,1,2,1' and 'Vlastní' in g.inner_text('.fc .rn') and J("LOG.filter(x=>x[0]==='param').length")>=3;g.locator('.rc').nth(1).locator('button').nth(1).click();assert R_()=='0,1,1,1' and 'You Take' in g.inner_text('.fc .chips.sc .on');g.click('#und');assert R_()=='0,1,2,1'
g.locator('.fc .chips.sc button',has_text='Stone Cold').click();assert R_()=='0,2,0,1';g.locator('.fc .chips button',has_text='Singl u krku').click();assert J("fst('rsp').v[0]")==3 and J("opt.gtr")==3;J("dirty=false;pick('may')");assert R_()=='3,0,1,1' and J("rigText(gtr(cl(byId('may').r)),0).split('\\n')[1].split('|')[5].split(',')[0]")=='3';g.click('#und') if g.is_enabled('#und') else None
J('sel=0;draw()')
for i in range(3): g.locator('.rc').nth(i).locator('button').first.click() if J("i=>fst('rsp').v[1+i]",i) else None
assert R_()=='3,0,0,0' and 'beze změny' in g.inner_text('#toast');J("opt.gtr=0;save('opt',opt);dirty=false;pick('may')");J("scene(1)");assert J("getP(fst('rsp'),'vol')")==.45 and J("fst('drv').on")==1;J("scene(3)");assert R_()=='0,1,2,0';J("scene(0)");assert R_()=='0,0,1,1' and J("getP(fst('rsp'),'vol')")==1
J("dirty=false;pick('may');view('list')");assert 'Vox AC15' in g.inner_text('#aw');g.click('#aw');assert g.is_visible('#p-lib') and g.inner_text('#p-lib .chips .on')=='Slavné' and g.locator('#p-lib .it').count()>=24;g.locator('#p-lib .it',has_text='Marshall JCM800').first.locator('button').first.click();assert J("amps().a")=='marshall-jcm800';g.click('nav [data-p=rig]');assert 'JCM800' in g.inner_text('#aw');J("undo(-1)");assert 'Vox' in g.inner_text('#aw')
J("LOG=[];t3={key:'',tok:null};page('lib')");g.locator('#p-lib .op',has_text='AC30').click();g.locator('#p-lib .op',has_text='AC30 naplno').click();assert 'klíč' in g.inner_text('#toast') and not J("LOG.some(x=>x[0]==='auth')");J("t3={key:'t3k_pub_x',tok:null};library()");g.locator('#p-lib .op',has_text='AC30 naplno').click();u=J("LOG.filter(x=>x[0]==='auth')[0][1]");assert 'prompt=load_tone' in u and 'tone_id=34629' in u,u
J("t3={key:'',tok:null};save('t3',t3);dirty=false;pick('may');page('rig')")
for w,h in ((360,640),(320,568),(393,800)): g.set_viewport_size({'width':w,'height':h});J("view('board');sel=0;draw()");assert J("document.documentElement.scrollWidth<=innerWidth"),w;assert J("[...document.querySelectorAll('.rc button')].every(b=>b.scrollWidth<=b.clientWidth+1)"),w;J("view('list')");sh('rs%d'%w);assert J("$('#qi').clientHeight")>90,(w,J("$('#qi').clientHeight"))
