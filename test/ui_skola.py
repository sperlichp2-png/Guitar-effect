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
# podkresy
J("LOG=[];tl='bck';page('too')");sh('p1');g.locator('#p-too .pad').click();g.wait_for_timeout(120);assert J("tr.play")==1 and J("LOG.filter(x=>x[0]==='track').pop()[1]")==1;a=J("LOG.filter(x=>x[0]==='band').pop()[1]")
g.locator('#p-too .tp').first.locator('.btn').nth(1).click();g.wait_for_timeout(700);assert 'F moll' in g.inner_text('#p-too .tp >> nth=0') and J("LOG.filter(x=>x[0]==='band').pop()[1]")!=a;J("ST.tr=1;ST.tp=ST.tt*.3");g.wait_for_timeout(200);assert g.locator('#pkg .on').count()==1;sh('p2');g.evaluate("document.querySelector('main').scrollTop=520");sh('p3')
g.fill('#p-too input[type=search]','Nothing Else Matters');g.locator('#p-too >> text=Hledat na YouTube').click();assert 'Nothing%20Else%20Matters' in J("LOG.filter(x=>x[0]==='link').pop()[1]")
for q in J('PODK.map(p=>p.id)'): J("i=>{pk.id=i;tools()}",q);assert J("document.documentElement.scrollWidth<=innerWidth"),q
J("tl='trk';tools()");assert not g.is_visible('#tkp');J("onNative('track','Skladba.mp3')");g.locator('#p-too .tp .btn').nth(1).click();assert J("LOG.filter(x=>x[0]==='transpose').pop()[1]")==1 and 'půltón výš' in g.inner_text('#p-too .tp');g.evaluate("document.querySelector('main').scrollTop=400");sh('p4')
J("tr={n:'',play:0,sp:1,v:.7,a:-1,b:-1};ST.tr=0;ST.sm=0;src='auto';page('rig')")
