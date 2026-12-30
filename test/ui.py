# Projde celé ovládání v prohlížeči s náhradním zvukovým jádrem: python3 test/ui.py  (pip install playwright, Chrome v CHROME)
import os
O=os.environ.get('SNIMKY','/tmp');CH=os.environ.get('CHROME','/usr/bin/google-chrome')
from playwright.sync_api import sync_playwright as SP
import json
R=os.path.abspath(os.path.join(os.path.dirname(__file__),'../app/src/main/assets'))+'/'; A={n:open(R+n).read() for n in ('katalog.json','urovne.json','irs.json')}
STUB='''window.LOG=[];window.DV=[{id:3,in:true,kind:'usb',name:'UMC22'},{id:4,in:false,kind:'usb',name:'UMC22'},{id:1,in:true,kind:'mic'},{id:2,in:false,kind:'speaker'}];window.ST={on:0,lat:13.4,xruns:0,drops:0,burst:96,fast:1,in:0,out:0,cpu:0.21,cpuMax:.3,c1:.01,c2:.3,test:0,testMs:0,ls:0,ll:0,lp:0,lt:0,lm:0,beat:0,tp:0,tt:0,tr:0,rec:0,live:1};const M=window.MEM||{},AS=%s;M.lang??=window.LG||'"cs"';window.M_=M;window.A=new Proxy({version:()=>window.VR||'18|1.0.18',updInstall:()=>{LOG.push(['updInstall']);return true},devices:()=>JSON.stringify(DV),askMic:()=>true,start:(...a)=>{LOG.push(['start',...a]);ST.on=1;ST.in=.3;ST.out=.4;return window.BAD&&BAD(a)||''},vol:()=>window.VOL||'9|15|0',stop:()=>{ST.on=0},status:()=>JSON.stringify(ST),pitch:()=>window.HZ||0,save:(k,v)=>{M[k]=v},load:k=>M[k]||'',asset:n=>AS[n]||'',midiList:()=>'',pkce:()=>'verif1234567890123456789012345 chall',measure:g=>g?'':'-30,-28,-26,-27,-29,-31,-33,-36,-40,-50,',trackBands:()=>'-36,-26,-25,-26,-28,-29,-30,-32,-36,-44,',recStart:()=>{ST.rec=1;return true},recStop:()=>{ST.rec=0},lesson:(t,m,c,p,v)=>{ST.sm=m;ST.sp=-1e6;LOG.push(['lesson',t,m,c,p,v])},lessonHits:()=>{const h=window.HT||'';window.HT='';return h},band:t=>{LOG.push(['band',t]);ST.tt=48000*60;setTimeout(()=>onNative('band','ok'),30)}},{get:(t,k)=>t[k]||((...a)=>{LOG.push([k,...a])})});'''%json.dumps(A)
with SP() as p:
    b=p.chromium.launch(executable_path=CH,args=['--no-sandbox']);g=b.new_page(viewport={'width':393,'height':800},device_scale_factor=1.5,has_touch=True);er=[]
    g.on('pageerror',lambda e:er.append(str(e)));g.on('console',lambda m:m.type=='error' and er.append(m.text));g.add_init_script(STUB);g.goto('file://'+R+'index.html');J=g.evaluate;sh=lambda n:(g.wait_for_timeout(250),g.screenshot(path=f'{O}/u{n}.png'));NM=lambda:g.inner_text('#nm b')
    if er: print('NAČTENÍ',er)
    # uvítání: poslech
    assert g.is_visible('#wel') and NM()=='Brian May'; g.click('#w-demo'); assert not g.is_visible('#wel') and J('ST.on')==1 and J('src')=='auto' and J("load('seen',0)")==1
    for i in J('F.map(p=>p.id)'): J('i=>pick(i)',i)
    # zkouška „Neslyším zvuk“
    J("DV.push({id:9,in:false,kind:'jack'});srcSheet()");g.click('#bs >> text=Neslyším zvuk nebo chrastí');sh('zvuk1');LOGm=lambda k:J("k=>LOG.filter(x=>x[0]===k).map(x=>x[1])",k)
    J('LOG=[]');g.click('text=Začít zkoušku');assert LOGm('mode')==[0] and LOGm('start')==[3] and LOGm('beep')==[1],J('LOG');sh('zvuk2');J('tick()');[g.click('#bs >> text=Nic neslyším') for _ in range(7)];assert LOGm('mode')==[0,0,1,1,3,2,0,1] and J("LOG.filter(x=>x[0]==='start').at(-1)[2]")==9
    g.click('#bs >> text=Ano, čistě');assert J('dev.mode')==1 and J('snd')==None and LOGm('beep')[-1]==0 and g.is_visible('#gui') and J("LOG.filter(x=>x[0]==='start').at(-1)[2]")==9,J('[dev,LOG.slice(-6)]');J('leave();DV.pop();ST.on=0');J("DV=DV.filter(d=>d.kind!=='usb')");J("setSrc('auto')")
    J('sndTest()');assert g.locator('#bs >> text=Telefon kartu nevidí').count()==1;J('LOG=[];want=true');g.click('text=Začít zkoušku');[g.click('#bs >> text=Chrastí nebo praská') for _ in range(3)];sh('zvuk3');assert g.is_visible('text=Čistě to nehrálo') and J('want')==True and LOGm('beep')[-1]==0;J('shut()')
    J("sndTest();document.querySelector('#bs .pri').click();shut();tick()");assert J('snd')==None and J('ST.on')==1
    J("window.VOL='0|15|0';stop();start()");assert 'na nule' in g.inner_text('#toast');J("window.VOL='';dev.mode=0;wayUp=0;window.BAD=a=>LOG.filter(x=>x[0]==='mode').at(-1)[1]<2?'nejde':'';LOG=[];start()");assert LOGm('mode')==[0,1,2] and J('want');J("window.BAD=0;wayUp=0;ST.cb=5;start();tick();cbT-=3000;LOG=[];tick()");assert LOGm('mode')==[1];J("delete ST.cb;wayUp=0;dev.mode=-1;DV=[{id:3,in:true,kind:'usb',name:'UMC22'},{id:4,in:false,kind:'usb',name:'UMC22'},{id:1,in:true,kind:'mic'},{id:2,in:false,kind:'speaker'}];src='auto';dev.out='auto';LOG=[];start()");assert LOGm('mode')==[1],J('LOG')
    # seznam
    J("qf='all';plOn.clear();pick('nofx');quick()");n0=g.locator('#qi .qr').count();assert J('F.length')==239 and n0<150,n0
    # zvuky jednoho hráče: složené, rozbalit, složit, vybraný zvuk se ukáže sám
    e=g.locator('#qi .qr[data-id=slash] .pl');assert e.inner_text()=='6';e.click();assert g.locator('#qi .qr.va').count()==5 and g.locator('#qi .qr[data-id=slash-cisty] b').inner_text()=='Čistý' and 'Paradise City' in g.locator('#qi .qr[data-id=slash-cisty]').inner_text();g.locator('#qi .qr[data-id=slash] .pl').scroll_into_view_if_needed();sh('hraci');g.locator('#qi .qr[data-id=slash] .pl').click();assert g.locator('#qi .qr.va').count()==0
    J("pick('edge-den')");assert g.locator('#qi .qr.on').get_attribute('data-id')=='edge-den' and g.locator('#qi .qr.va').count()==12;g.locator('#qi .qr[data-id=edge] .pl').click();assert g.locator('#qi .qr.va').count()==0;J("pick('hetfield-cisty')");assert g.locator('#qi .qr[data-id=hetfield-cisty].on').count()==1;J("plOn.clear();pick('nofx');quick()");g.locator('#qi .qr button').first.scroll_into_view_if_needed();g.locator('#qi .qr').nth(3).locator('button').first.click();assert J('byId(cur.id).n')==NM() and g.locator('#qi .qr.on').get_attribute('data-id')==J('cur.id');[g.click('#nxt') for _ in range(9)]
    vis="(()=>{const o=document.querySelector('#qi .on'),L=document.querySelector('#qi');return o.offsetTop>=L.scrollTop&&o.offsetTop+o.offsetHeight<=L.scrollTop+L.clientHeight})()";assert J(vis)
    s0=NM();c=g.locator('#nm').bounding_box();g.mouse.move(c['x']+200,c['y']+40);g.mouse.down();g.mouse.move(c['x']+60,c['y']+42,steps=4);g.mouse.up();assert NM()!=s0,'přejetí prstem'
    g.locator('#qi .qr.on .st').click();assert J('fav.size')==1;J("qf='fav';quick()");assert g.locator('#qi .qr').count()==1;J("qf='all';quick()")
    g.click('#qc [aria-label=Hledat]');g.fill('#qc input','metal');n=g.locator('#qi .qr').count();print('hledani metal',n);assert 5<n<150 and not g.is_visible('#amp');sh('hled');J("onNative('back','')");assert g.is_visible('#amp')
    # knoflíky nahoře a nápověda
    J("pick('blink')");k=g.locator('#hk .k').first.bounding_box();v0=J('amps().v[0]');g.mouse.move(k['x']+20,k['y']+20);g.mouse.down();g.mouse.move(k['x']+20,k['y']-20,steps=4);assert g.is_visible('#hro') and 'Gain' in g.inner_text('#hro b');g.mouse.up();assert not g.is_visible('#hro') and J('amps().v[0]')>v0
    g.click('#und');assert abs(J('amps().v[0]')-v0)<.01;g.click('#red');assert J('amps().v[0]')>v0
    assert J("!fst('dly')");J("fxSet('dly',.4)");assert J("fst('dly').on&&cur.r.findIndex(b=>b.t==='dly')>cur.r.findIndex(b=>b.t==='cab')");J("fxSet('dly',0)");assert J("fst('dly').on")==0
    # neuložené úpravy se dají vrátit
    v1=J('amps().v[0]');J("pick('may')");assert 'neuložil' in g.inner_text('#toast span');g.click('#toast button');assert NM()=='Blink-182' and J('dirty') and J('amps().v[0]')==v1
    # vrátit původní
    J("dirty=false;pick('slash');view('list')");assert not g.is_visible('#org');v0=J("JSON.stringify(cur.r.map(b=>[b.t,b.on,b.v]))");k=g.locator('#hk .k').first.bounding_box();g.mouse.click(k['x']+20,k['y']+20);assert not J('dirty'),'pouhe klepnuti neni uprava'
    g.wait_for_timeout(350);g.mouse.move(k['x']+20,k['y']+20);g.mouse.down();g.mouse.move(k['x']+20,k['y']-20,steps=4);g.mouse.up();assert g.is_visible('#org');sh('o1');g.click('#und');assert not J('dirty') and not g.is_visible('#org');g.click('#red');assert g.is_visible('#org')
    J("fxSet('dly',.4);commit()");g.click('[data-sc="3"]');v1=J("JSON.stringify(cur.r.map(b=>[b.t,b.on,b.v]))");g.click('#org');assert J("JSON.stringify(cur.r.map(b=>[b.t,b.on,b.v]))")==v0 and J('cur.si')==0 and J("cur.sc.every(x=>!x)") and not g.is_visible('#org')
    g.click('#toast button');assert J("JSON.stringify(cur.r.map(b=>[b.t,b.on,b.v]))")==v1 and g.is_visible('#org');J("view('board')");sh('o2');g.click('#org');assert J("JSON.stringify(cur.r.map(b=>[b.t,b.on,b.v]))")==v0
    J("view('list');fxSet('rev',.9);commit();write(null,'Slash – můj')");assert J("user[user.length-1].base")=='slash' and not g.is_visible('#org');J("fxSet('rev',.1);commit()");g.click('#org');assert g.locator('#bs .op').count()==2;sh('o3');g.locator('#bs .op').first.click();assert NM()=='Slash – můj' and abs(J("getP(fst('rev'),'mix')")-.9)<.001;J("fxSet('rev',.1);commit()");g.click('#org');g.locator('#bs .op').nth(1).click();assert NM()=='Slash' and J('user.length')==1
    J("user=[];save('user',user);dirty=false;pick('slash')")
    # varianty
    J("dirty=false;pick('zakk')");v=J("getP(amps(),'vol')");g.click('[data-sc="3"]');assert J("getP(amps(),'vol')")>v and J("fst('dly').on")==1 and J("fst('wah').on")==1 and J("demoN()")=='hammer';g.click('[data-sc="0"]');assert abs(J("getP(amps(),'vol')")-v)<.001 and J("(fst('dly')||{on:0}).on")==0;g.click('[data-sc="1"]');assert J("cur.r.every(b=>b.t!=='drv'&&b.t!=='cap'||!b.on)");g.click('[data-sc="0"]');assert J("cur.r.some(b=>(b.t==='drv'||b.t==='cap')&&b.on)")
    # Sólo u všech továrních zvuků: stejné jako v tools/sola.js (podle něj je změřená hlasitost), návrat na základ nic nezanechá
    import subprocess as _sp
    SO=json.loads(_sp.check_output(['node','-e',"const {solo,F}=require('./tools/sola.js');console.log(JSON.stringify(Object.fromEntries(F.map(p=>{const s=solo(p);return[p.id,[s.di,s.r.map(b=>[b.t,b.on?1:0,b.v.map(x=>+x.toFixed(3))])]]}))))"],text=True,cwd=os.path.dirname(os.path.abspath(__file__))+'/..'))
    RG="cur.r.map(b=>[b.t,b.on?1:0,b.v.map(x=>+x.toFixed(3))])"
    for i_,(d_,r_) in SO.items():
        J("i=>{dirty=false;pick(i)}",i_);z_=J(RG);n_=J('demoN()');J("scene(3)");q_=J(RG);assert J('demoN()')==d_,(i_,d_)
        if z_[0][0]=='rsp': q_[0][2][0]=r_[0][2][0]
        assert q_==r_,(i_,q_,r_);assert q_!=z_;J("scene(0)");assert [x for x in J(RG) if x[1] or x in z_]==[x for x in z_ if x[1] or x in z_] and J('demoN()')==n_,i_
    J("dirty=false;pick('white');scene(2)");assert J("[fst('oct').on,fst('cap').on]")==[0,1];J("scene(3)");assert J("[fst('oct').on,fst('cap').on,getP(fst('oct'),'up')>.9]")==[1,1,True];J("scene(0)");assert J("[fst('oct').on,fst('cap').on]")==[1,0]
    # pedály: výběr, sešlápnutí, tažení
    J("dirty=false;pick('zakk')");g.click('.seg [data-v=board]');sh(3);T=lambda i:g.locator('#gr .pd').nth(i).bounding_box();a=T(0);g.mouse.click(a['x']+40,a['y']+30);assert J('sel')==0 and J('cur.r[0].on')==1;g.wait_for_timeout(500);J("document.querySelector('main').scrollTop=0");a=T(0);g.mouse.click(a['x']+40,a['y']+95);assert J('cur.r[0].on')==0 and 'tiší šum' in g.inner_text('#toast span');J("toggle(cur.r[0]);putIn(blk('eq'),1);toggle(cur.r[1]);toggle(cur.r[1])");assert 'na nule' in g.inner_text('#toast span');J("dirty=false;pick('zakk')")
    J("document.querySelector('main').scrollTop=0");a=T(0);c=T(2);o=J('cur.r.map(b=>b.t).join()');g.mouse.move(a['x']+20,a['y']+80);g.mouse.down();g.wait_for_timeout(450);g.mouse.move(c['x']+30,c['y']+50,steps=5);g.mouse.up();assert J('cur.r.map(b=>b.t).join()')!=o;print(o,'->',J('cur.r.map(b=>b.t).join()'))
    for i in range(J('cur.r.length')): J('i=>{sel=i;draw()}',i)
    J("dirty=false;pick('may');sel=cur.r.findIndex(b=>b.t==='drv');draw()");k=g.locator('#ed .k').first;k.scroll_into_view_if_needed();q=k.bounding_box();g.mouse.move(q['x']+30,q['y']+30);g.mouse.down();g.mouse.move(q['x']+30,q['y']-60,steps=4);assert 'Gain' in g.inner_text('#ro');g.mouse.up()
    # paleta: zařazení na místo, vrácení
    J("dirty=false;pick('slash');palette()");sh(4);n=J('cur.r.length');g.locator('#pal .pr').nth(3).click();assert J("cur.r[sel].t==='drv'&&sel<cur.r.indexOf(amps())") and J('cur.r.length')==n+1;g.click('#toast button');assert J('cur.r.length')==n
    J("palette(1)");g.locator('#pal .pr').nth(3).click();assert J('cur.r[1].t')=='drv'
    # ukládání
    g.click('#sav');g.fill('#dlg input','Můj Slash');g.click('#dy');assert J('user.length')==1 and not J('dirty');J("fxSet('dly',.3);commit()");g.click('#sav');assert g.is_visible('#bs');g.locator('#bs .op').nth(1).click();g.fill('#dlg input','Můj Slash');g.click('#dy');assert 'přepsat' in g.inner_text('#dw') and J('user.length')==1;g.click('#dn');assert J('dirty')
    g.click('#sav');g.locator('#bs .op').first.click();assert not J('dirty') and J("user[0].r.some(b=>b.t==='dly')");J("dirty=false;pick('may')");J("pick(user[0].id)");assert NM()=='Můj Slash'
    v=J("getP(amps(),'vol')");g.click('nav [data-p=rig]');J("view('list')");g.click('[data-sc="3"]');J("write(user[0],user[0].n);dirty=false;pick('may');pick(user[0].id)");assert J('cur.si')==0 and abs(J("getP(amps(),'vol')")-v)<.001;g.click('[data-sc="3"]');assert J("getP(amps(),'vol')")>v+.01
    # výbava
    g.click('nav [data-p=lib]');sh(6);assert g.locator('#p-lib .it').count()==J("REC.amp.length");g.fill('#p-lib input','jcm800');g.locator('#p-lib .it button').first.click();print('pouzit',J('cur.r.map(b=>b.a).join()'))
    J("lt='get';library()");J("t3.key='t3k_pub_x';library();t3open('nam','')");u=[x for x in J('LOG') if x[0]=='auth'][-1][1]
    J("st=>onNative('oauth','aparatovestudio://oauth/callback?code=abc&tone_id=42&state='+st)",J('oa.st'));g.wait_for_timeout(50);h=[x for x in J('LOG') if x[0]=='http'][-1];J("i=>onNative('http',{id:i,code:200,body:JSON.stringify({access_token:'AT',refresh_token:'RT',expires_in:3600})})",h[1]);g.wait_for_timeout(80);hs=[x for x in J('LOG') if x[0]=='http'][-2:]
    J("i=>onNative('http',{id:i,code:200,body:JSON.stringify({id:42,title:'Plexi 1968',user:{username:'tomas'}})})",hs[0][1]);J("i=>onNative('http',{id:i,code:200,body:JSON.stringify({data:[{name:'G6',model_url:'https://www.tone3000.com/x/1',size:'standard'},{name:'G8',model_url:'https://www.tone3000.com/x/2'}]})})",hs[1][1]);g.wait_for_timeout(100);sh(8);g.locator('.get').first.click();g.wait_for_timeout(50);print([x for x in J('LOG') if x[0]=='download'][-1])
    J("onNative('import',{id:'u:ab-plexi.nam',n:'Plexi 1968 – G6',k:'amp',t:3,src:'TONE3000, tomas'})");assert 'u:ab-plexi.nam' in J('cur.r.map(b=>b.a).join()')
    for i,t in enumerate(['tun','loop','drum','trk','rec','match']): J("t=>{tl=t;page('too')}",t);(J('HZ=110.4') if t=='tun' else None);sh(f'9{t}')
    J("onNative('track','Skladba.mp3');ST.tt=48000*200;ST.tp=48000*50");sh('9trk2');J("tl='match';page('too');match()");g.wait_for_timeout(8300);print('match',J("cur.r.map(b=>b.t).join()"))
    g.click('nav [data-p=set]');exec(open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'ui_nohy.py')).read())
    J("importJson(JSON.stringify({studio:1,zvuky:[{n:'X|<b>',r:[{t:'amp',a:'marshall-jcm800\\n1|x',v:[9,.5]},{t:'zle',v:[]}]}]}))");print('import',J('JSON.stringify(user[user.length-1].r)'));assert J("pg==='rig'&&qf==='user'");J("importJson('nesmysl')")
    exec(open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'ui_skola.py')).read())
    # návod: kapitoly, hledání, odkazy
    g.click('nav [data-p=man]');assert g.is_visible('#man');J("onNative('back','')")
    g.click('nav [data-p=set]');g.locator('#p-set .op',has_text='Zapojení karty').click();assert g.is_visible('#man') and g.locator('#man .ch').count()==27;sh('m1')
    J("manual('karta')");g.wait_for_timeout(200);assert g.locator('#man .ch[open]').count()==1;sh('m2');J("document.querySelector('#man .bd').scrollTop+=620");sh('m3');J("manual('slovnik')");sh('m4');J("manual('potize')");sh('m5')
    # doporučené vybavení: součty, odškrtnutí, odkazy jen na povolené obchody
    import re
    J("document.querySelector('#man').classList.remove('on');page('set');LOG=[];hwO=null");g.locator('#p-set .op',has_text='Doporučené vybavení').click();assert 'zbývá 403 Kč' in g.inner_text('#man') and 'zbývá 1 855 Kč' in g.inner_text('#man') and 'zbývá 638 Kč' in g.inner_text('#man'),g.inner_text('#man')[:900];sh('hw1')
    g.click('[aria-label="Nemám: Kabel USB-C na USB-B, 1,5 m"]');assert 'zbývá 274 Kč' in g.inner_text('#man') and J("load('hw',{}).usb")==1;g.locator('text=129 Kč, Alza').click();assert J("LOG.filter(x=>x[0]==='link').pop()[1]")=='https://www.alza.cz/?dq=6684744';g.locator('text=Ovládání nohou').last.scroll_into_view_if_needed();sh('hw2')
    jv=open(R+'../java/cz/sperlich/kytara/MainActivity.java').read();ok_=re.search(r'LINKS = .*',jv).group(0);bad_=[u for u in J("HW.flatMap(g=>g[2].map(x=>x.u).filter(Boolean))") if '"'+u.split('/')[2]+'"' not in ok_];assert not bad_,bad_;J("save('hw',{});hwO=null;document.querySelector('#man').classList.remove('on')")
    for d in J("NAVOD.flatMap(g=>g[1].map(c=>c[0]))"): J("d=>manual(d)",d);assert g.locator('#man .ch[open] > div > *').count()>0,d
    g.fill('#man input','praská');assert 0<g.locator('#man .ch').count()<20 and 'Řešení potíží' in g.inner_text('#man .bd');g.fill('#man input','xyzq');assert g.locator('#man .ch').count()==0
    for k in J("NAVOD.flatMap(g=>g[1].flatMap(c=>c[3].filter(b=>b[0]==='>').map(b=>b[2])))"):
        J("k=>{manual('start');manGo(k)}",k);assert k=='hw' or not g.is_visible('#man'),k
        if k.startswith('set-'): assert g.locator(f'#p-set [data-s="{k[4:]}"][open]').count()==1,k
        J("shut();document.querySelectorAll('.sh.on').forEach(e=>e.classList.remove('on'));gs=null")
    J("page('too')");g.click('#p-too .hw');assert g.is_visible('#man');J("onNative('back','')");assert not g.is_visible('#man');J("setSrc('auto')")
    # aktualizace
    g.click('nav [data-p=set]');J("sop.add('upd');settings();onUpd({st:'info',code:18,name:'1.0.18',notes:'',size:1})");assert not J('isNew()') and not g.is_visible('#bs')
    J("updCheck(true);onNative('upd',{st:'info',code:18,name:'1.0.18',notes:'',size:1})");assert 'nejnovější' in g.inner_text('#toast span')
    J("updCheck(false);onNative('upd',{st:'info',code:21,name:'1.0.21',notes:'- Rychlejší ladička\\n- **Nové** zvuky\\ntext',size:36000000})");assert '1.0.21' in g.inner_text('#toast span');g.click('#toast button');assert g.locator('#bs .nt').count()==2 and '34 MB' in g.inner_text('#ub');sh('a1')
    g.click('#ub');J("onNative('upd',{st:'get',p:42})");assert '42 %' in g.inner_text('#up') and g.is_disabled('#ub');sh('a2');J("onNative('upd',{st:'ready'})");assert J("LOG.some(x=>x[0]==='updInstall')") and g.inner_text('#ub')=='Nainstalovat'
    J("shut()");sh('a3');assert g.evaluate("document.querySelector('nav .nw')!==null");J("updP=5;onNative('upd',{st:'err',t:'Soubor se stáhl poškozený.'})");assert 'poškozený' in g.inner_text('#toast span') and J('updP')==-1;J("updSheet();LOG=[]");g.click('#ub');assert J("LOG.some(x=>x[0]==='updGet')");J("onNative('upd',{st:'err',t:'GitHub neodpověděl (403, 500).'})");assert '403' in g.inner_text('#ue') and g.inner_text('#ub')=='Zkusit znovu';sh('a4');g.locator('#bs >> text=Stáhnout v prohlížeči').click();assert J("LOG.filter(x=>x[0]==='link').pop()[1]").endswith('/releases/latest/download/aparatove-studio.apk');g.click('#ub');J("onNative('upd',{st:'ready'});onNative('updPerm','')");assert 'Povol instalaci' in g.inner_text('#ue') and g.inner_text('#ub')=='Nainstalovat';J("onNative('upd',{st:'info',code:22,name:'1.0.22',notes:'',size:0})");assert '1.0.22' in g.inner_text('#bs h3') and J('updP')==-1;J('shut()');J("onNative('upd',{st:'info',code:21,name:'1.0.21',notes:'- Rychlejší ladička\\n- **Nové** zvuky\\ntext',size:36000000})")
    # pódium
    g.click('nav [data-p=rig]');g.click('#pod');sh('t');s0=J('cur.id');g.locator('#stage .g button').last.click();assert J('cur.id')!=s0 and g.inner_text('#stage .nm')==J('cur.n');g.locator('#stage .g button').nth(3).click();assert J('cur.si')==3;J("onNative('back','')");assert not g.is_visible('#stage')
    # průvodce: karta, sám najde vstup, změří sílu; bez karty se vrátí k ukázce
    J("ST.on=0;ST.c1=0;ST.c2=0;ST.im=0;DV=DV.slice(2);dev.ch=0;src='auto';usbW=false");J("setSrc('live')");assert g.is_visible('#gui') and J('ST.on')==0;sh('g1');J("onNative('back','')");assert J('src')=='auto'
    J("setSrc('live');DV=[{id:3,in:true,kind:'usb'},{id:4,in:false,kind:'usb'}];onNative('devices','')");assert J('ST.on')==1;J("ST.c2=.3");g.wait_for_timeout(900);assert J('dev.ch')==1 and J('gs.ch')==1;J("ST.im=.09");g.click('#gcal');g.wait_for_timeout(6400);assert J('gs.ok') and abs(J('G.in')-12)<.6,J('G.in');sh('g2');g.locator('#gui .btn.pri').last.click();assert not g.is_visible('#gui') and J('src')=='live'
    # kytara v druhém vstupu, než je zvolený: appka přepne sama; hluk na obou nepřepíná
    J("dev.ch=0;ST.c1=.001;ST.c2=.2");g.wait_for_timeout(2500);assert J('dev.ch')==1 and 'vstupu 2' in g.inner_text('#toast span');J("dev.ch=0;ST.c1=.05;ST.c2=.2");g.wait_for_timeout(2000);assert J('dev.ch')==0;J("ST.c1=.2;ST.c2=.001")
    # výstup do kytarového aparátu vynechá reprobox
    J("shut();page('set');sop=new Set(['dev']);settings();LOG=[]");g.locator('text=Aparát, zvuk z appky').first.click();assert J("opt.amp")==1 and J("LOG.some(x=>x[0]==='global'&&x[1]===6&&x[2]===1)"),J('LOG');sh('amp');J("page('rig')");assert J("(mute(cur.r.find(b=>b.t==='cab'))||[''])[0]").startswith('Reprobox teď appka');J("opt.amp=0;save('opt',opt);globals()")
    # dlouhý stisk pedálu, když prst už zmizel: nic nespadne a nezůstane tažení
    J("page('rig');view('board')");assert J("(()=>{const e=document.querySelector('.pd[data-i=\"0\"]');e.dispatchEvent(new PointerEvent('pointerdown',{bubbles:true,pointerId:77,clientX:50,clientY:300}));return !!e})()");g.wait_for_timeout(700);assert J("!drag");J("view('list')")
    # praskání nabídne zklidnění
    J("dev.buf=0;ST.xruns=0;xr=null");g.wait_for_timeout(6300);J("ST.xruns=40");g.wait_for_timeout(6400);assert 'vynechává' in g.inner_text('#toast span');g.click('#toast button');assert J('dev.buf')==3
    # rozepsaná úprava přežije zavření
    J("dirty=false;pick('blink');setP(amps(),'gain',.9);commit()");g.wait_for_timeout(600);m=J('M_');q=b.new_page(viewport={'width':360,'height':640});q.on('pageerror',lambda e:er.append(str(e)));q.add_init_script('window.MEM='+json.dumps(m)+';'+STUB);q.goto('file://'+R+'index.html');assert q.evaluate("dirty&&amps().v[0]===.9&&cur.n==='Blink-182'")
    m=J('M_');z=b.new_page(viewport={'width':393,'height':800});z.on('pageerror',lambda e:er.append(str(e)));z.add_init_script("window.VR='21|1.0.21';window.MEM="+json.dumps(m)+';'+STUB);z.goto('file://'+R+'index.html');assert 'Aktualizováno na 1.0.21' in z.inner_text('#toast span');z.click('#toast button');assert z.locator('#bs .nt').count()==2 and not z.evaluate('isNew()');z.close()
    for w_,h_ in ((360,640),(320,568),(412,915)):
        q.set_viewport_size({'width':w_,'height':h_})
        for t in ["page('rig');view('list')","view('board')","page('lib')","page('too')","page('set');sop=new Set(['vol','dev','lat','ped']);settings()","page('rig');palette()","document.querySelector('#pal').classList.remove('on');guide()","onNative('back','');stage();document.querySelector('#stage').classList.add('on')","onNative('back','');srcSheet()","shut();fw={sw:[1,2,3,4,5,6].map(i=>({s:'c'+i,l:i%2})),x:{s:'c11'},lay:1};footLay()","shut();welcome()","NAVOD.flatMap(g=>g[1]).forEach(c=>manual(c[0]));document.querySelectorAll('#man .ch').forEach(e=>e.open=true)"]:
            q.evaluate(t);q.wait_for_timeout(80);z=q.evaluate("w=>[...document.querySelectorAll('body *')].filter(e=>{const r=e.getBoundingClientRect();return r.width&&(r.right>w+1||r.left<-1)&&!e.closest('.sc')&&!e.closest('svg')&&!e.closest('#hro')}).map(e=>e.tagName+'.'+e.className).slice(0,4)",w_);assert not z,(w_,t,z)
            c_=q.evaluate("[...document.querySelectorAll('button')].filter(e=>e.offsetParent&&e.scrollWidth>e.clientWidth+1&&!e.closest('.sc')&&e.id!=='org').map(e=>e.textContent.slice(0,30))");
            if c_: print('orez',w_,t[:20],c_)
        q.evaluate("document.querySelectorAll('.sh.on').forEach(e=>e.classList.remove('on'))")
    print('chyby',er);b.close()
