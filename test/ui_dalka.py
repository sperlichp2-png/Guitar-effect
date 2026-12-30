# Dvě zařízení proti sobě: telefon u kytary (náhradní zvukové jádro) a tablet v prohlížeči, mezi nimi skutečný server Dalka.java. python3 test/ui_dalka.py
import os,json,subprocess,threading,queue,urllib.request,urllib.error,socket,base64,time
from playwright.sync_api import sync_playwright as SP
D=os.path.dirname(os.path.abspath(__file__));O=os.environ.get('SNIMKY','/tmp');CH=os.environ.get('CHROME','/usr/bin/google-chrome');R=os.path.join(D,'../app/src/main/assets')+'/'
A={n:open(R+n).read() for n in ('katalog.json','urovne.json','irs.json')};src=open(D+'/ui.py').read();i=src.index("STUB='''");exec(src[i:src.index("\nwith SP()")])
subprocess.run(['javac','-nowarn','-d','/tmp/dz',D+'/../app/src/main/java/cz/sperlich/kytara/Dalka.java',D+'/dalka/Zkouska.java'],check=True,stderr=subprocess.DEVNULL)
BT='/tmp/dst.js';open(BT,'w').write('');P=subprocess.Popen(['java','-cp','/tmp/dz','cz.sperlich.kytara.Zkouska',R,BT,'048213'],stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=subprocess.DEVNULL,text=True);Q=queue.Queue()
port=int(P.stdout.readline().split()[1]);threading.Thread(target=lambda:[Q.put(l.rstrip('\n')) for l in P.stdout],daemon=True).start();U=f'http://127.0.0.1:{port}'
def get(p,h={}):
    try: r=urllib.request.urlopen(urllib.request.Request(U+p,headers=h));return r.status,r.read(),dict(r.headers)
    except urllib.error.HTTPError as e: return e.code,e.read(),{}
# server: bez kódu nic nevydá, cizí cesty odmítne, cizí stránka se nepřipojí
assert b'Zadej k' in get('/')[1] and b'DST' not in get('/?k=111111')[1] and 'Kód nesedí'.encode() in get('/?k=111111')[1]
for p in ('/../AndroidManifest.xml','/%2e%2e/x.js','/amp/marshall-jcm800.bin','/demo/riff.wav','/trims.txt','/skola/kytara.bin','/index.html','/../../x.json'): assert get(p)[0]==404,p
assert get('/styl.css')[0]==200 and get('/g/kozenka.webp')[0]==200;st_,b_,h_=get('/ticho.mp4',{'Range':'bytes=0-1'});assert st_==206 and len(b_)==2,(st_,len(b_))
def hs(origin,k):
    s=socket.create_connection(('127.0.0.1',port));s.sendall(f'GET /ws?k={k} HTTP/1.1\r\nHost: 127.0.0.1:{port}\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nOrigin: {origin}\r\nSec-WebSocket-Key: {base64.b64encode(b"0"*16).decode()}\r\nSec-WebSocket-Version: 13\r\n\r\n'.encode());r=s.recv(200).decode();s.close();return r.split()[1]
assert hs(U,'048213')=='101' and hs('http://zly.example','048213')=='403' and hs(U,'000000')=='403'
for _ in range(9): get('/?k=222222')
assert 'Moc pokusů'.encode() in get('/')[1] and b'DST' not in get('/?k=048213')[1],'po hádání se kód na minutu zamkne'
P.stdin.write('Q\n');P.stdin.flush();P.wait();P=subprocess.Popen(['java','-cp','/tmp/dz','cz.sperlich.kytara.Zkouska',R,BT,'048213'],stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=subprocess.DEVNULL,text=True);port=int(P.stdout.readline().split()[1]);Q=queue.Queue();threading.Thread(target=lambda:[Q.put(l.rstrip('\n')) for l in P.stdout],daemon=True).start();U=f'http://127.0.0.1:{port}'
with SP() as p:
    b=p.chromium.launch(executable_path=CH,args=['--no-sandbox','--autoplay-policy=no-user-gesture-required']);er=[]
    def new(w,h,**k):
        c=b.new_context(viewport={'width':w,'height':h},has_touch=True,device_scale_factor=1.5,locale='cs-CZ');q=c.new_page();q.on('pageerror',lambda e:er.append((e.stack or str(e))[:300]));return q
    t=new(393,800);out=lambda s:(P.stdin.write(s+'\n'),P.stdin.flush())
    t.expose_function('pyS',lambda s,x,d:out(f"S {x} {1 if d else 0} {s}"));t.expose_function('pyT',lambda i,s:out(f"T {i} {s}"))
    t.add_init_script(STUB+f";{{const A0=window.A;window.INF={{on:1,port:{port},code:'048213',n:+(window.name||0),a:['192.168.1.23']}};window.A=new Proxy({{}},{{get:(o,k)=>k==='dalSend'?(s,x,d)=>pyS(s,x,!!d):k==='dalTo'?(i,s)=>pyT(i,s):k==='dalInfo'?()=>JSON.stringify(INF):A0[k]}})}}")
    t.goto('file://'+R+'index.html');T=t.evaluate;T("document.querySelector('#wel').classList.remove('on');save('seen',1);src='auto';start();dirty=false;pick('may')")
    def pump():
        while not Q.empty():
            l=Q.get()
            if l.startswith('kod'): continue
            k,i_,x=(l+' ').split(' ',2);x=x.strip();T("d=>onNative('dal',d)",[k,int(i_),x if k=='msg' else int(x)])
    def W(ms,*pg):
        e=time.time()+ms/1000;n=0
        while time.time()<e or n<ms/14: n+=1;pump();t.wait_for_timeout(8);[q.wait_for_timeout(4) for q in pg]
    boot=lambda:open(BT,'w').write('const DST='+json.dumps({'k':'048213','p':{**{k:T('k=>window.M_[k]||""',k) for k in ('user','fav','opt','glob','lib','bpm','qf','dp','src','cur')},'seen':'1'},'d':T('A.devices()'),'v':'46|1.0.46','m':'FootCtrl'}))
    # karta s QR kódem v Nastavení
    T("page('set')");t.locator('#p-set .op',has_text='Ovládat z tabletu').click();t.wait_for_timeout(200);assert t.locator('#dqr svg').count()==1 and '192.168.1.23:8777' in t.inner_text('#bs') and '048 213' in t.inner_text('#bs');t.screenshot(path=O+'/ud1.png')
    boot();r=new(1180,820);r.goto(U+'/?k=048213');RJ=r.evaluate;W(900,r);assert RJ('DL.on') and T('dalN')==1 and not r.is_visible('#odp') and RJ('cur.id')=='may' and RJ('RM') and not T('RM');r.screenshot(path=O+'/ud2.png')
    assert 'připojené' in t.inner_text('#toast span');T("shut();page('rig')")
    # tablet vybere zvuk: hraje na telefonu, vrátí se stejný stav a nic se neopakuje
    T('LOG=[]');RJ("pick('slash')");W(400,r);assert T('cur.id')=='slash' and RJ('cur.id')=='slash' and T("LOG.filter(x=>x[0]==='rig').length")==1;same=lambda:T('JSON.stringify(cur)')==RJ('JSON.stringify(cur)');assert same() and T("load('cur','')")=='slash'
    # knoflík: změní jen jeden parametr, zvuk se nepřerušuje
    T('LOG=[]');RJ("setP(amps(),'gain',.83);commit()");W(300,r);assert T("getP(amps(),'gain')")==.83 and T("LOG.some(x=>x[0]==='param')") and not T("LOG.some(x=>x[0]==='rig')") and T('dirty') and same()
    # skutečné tažení knoflíku prstem na tabletu
    k=r.locator('#hk .k').first.bounding_box();g0=T("getP(amps(),'gain')");m=r.mouse;m.move(k['x']+k['width']/2,k['y']+30);m.down()
    for j in range(12): m.move(k['x']+k['width']/2,k['y']+30+j*5);W(30,r)
    m.up();W(300,r);assert T("getP(amps(),'gain')")<g0-.05 and same(),(T("getP(amps(),'gain')"),g0)
    # pedál, varianta, tempo, bicí, vypnutí efektů, hlasitost, oblíbené
    RJ("toggle(cur.r.find(b=>b.t==='dly')||cur.r[0])");W(250,r);assert same();RJ('scene(3)');W(250,r);assert T('cur.si')==3 and same();T('LOG=[]');RJ('bpm=141;dOn=true;drumsGo()');W(250,r);assert T('bpm')==141 and T("LOG.some(x=>x[0]==='drums'&&x[2]===141&&x[1]>=0)");RJ('dOn=false;drumsGo()');W(200,r);assert T("LOG.filter(x=>x[0]==='drums').pop()[1]")==-1
    RJ('bypass()');W(200,r);assert T('byp') and T("LOG.some(x=>x[0]==='global'&&x[1]===2&&x[2]===1)");RJ('bypass()');W(200,r);assert not T('byp')
    RJ("G.out=-11;save('glob',G)");W(200,r);assert T('G.out')==-11 and T("LOG.some(x=>x[0]==='global'&&x[1]===1&&x[2]===-11)") and json.loads(T('window.M_.glob'))['out']==-11;RJ("fav.add('zakk');save('fav',[...fav])");W(200,r);assert T("fav.has('zakk')")
    # druhým směrem: nohou nebo na telefonu, tablet se překreslí
    T("pick('zakk');map=[{s:'c23',a:'wah'},{s:'c11',a:'exp',lo:0,hi:127}]");W(300,r);assert RJ('cur.id')=='zakk' and 'Zakk' in r.inner_text('#nm b');T("onNative('midi',[176,11,40])");W(300,r);assert abs(RJ('volP')-T('volP'))<1e-6;RJ("page('pod')");W(200,r);assert 'lasitost' in r.inner_text('#stage .nx');r.screenshot(path=O+'/ud3.png');T("HZ=110");W(400,r);assert 'centů' in r.inner_text('#s-t');T('HZ=0')
    r.locator('#stage .g button',has_text='Sloka').click();W(300,r);assert T('cur.si')==1;r.locator('#stage [data-cl]').click();T("onNative('midi',[176,11,127])")
    # uložení vlastního zvuku na tabletu se zapíše v telefonu
    n0=T('user.length');RJ("write(null,'Z tabletu')");W(300,r);assert T('user.length')==n0+1 and T('user[user.length-1].n')=='Z tabletu' and T('cur.n')=='Z tabletu' and 'Z tabletu' in T('window.M_.user') and same(),(T('user.length'),n0,T('cur.n'),RJ('cur.n'),T('JSON.stringify(cur)')[:150],RJ('JSON.stringify(cur)')[:150],same())
    # vlastní pedál postavený na tabletu: telefon ho hraje už během stavby, uloží se a jde smazat
    RJ("dirty=false;pick('may');pedOpen(tplDef('Z tabletu',TPL[1][2]),undefined,1)");W(400,r);assert same() and T("cur.r.some(b=>FX[b.t].box)&&rigText(cur.r,0).split('\\n').filter(l=>l.includes('|dly|')).length>0") and T('ped.length')==0,(T('JSON.stringify(cur)')[:200],RJ('JSON.stringify(cur)')[:200])
    RJ("shopSet(d=>{d.fx[1].v[0]=555;d.kn.splice(0,1)})");W(400,r);assert same() and '555' in T('rigText(cur.r,0)');RJ("shopSet(d=>{d.fx=[];d.kn=[]})");W(300,r);assert same();RJ("shopSet(d=>{d.fx.push({t:'pha',a:'',v:blk('pha').v})})");W(300,r);RJ('shopSave()');W(500,r);assert same() and T('ped.length')==1 and 'pha' in T('window.M_.ped') and not RJ("document.querySelector('#stv').classList.contains('on')")
    T("pedOpen(ped[0],cur.r.findIndex(b=>FX[b.t].box),0);shopSet(d=>{d.kn.push({id:'a',n:'A',m:[[0,0,0]]})});shopSave()");W(500,r);assert same() and RJ('ped[0].kn.length')==1 and RJ("cur.r.find(b=>FX[b.t].box).v.length")==1
    RJ("pedDel(ped[0].id);[...document.querySelectorAll('#bs .op')][0].click()");W(500,r);assert same() and T('ped.length')==0 and T("!cur.r.some(b=>FX[b.t].box)");RJ("dirty=false;pick('zakk')");W(300,r)
    # změny z obou stran naráz: ať to dopadne jakkoli, obě strany skončí stejně a nic nekmitá
    import random;rnd=random.Random(5)
    for j in range(40):
        T(f"setP(amps(),'mid',{rnd.random():.2f})") if rnd.random()<.6 else T("scene((cur.si+1)%4)");RJ(f"setP(amps(),'treb' in {{}}?'treb':'bass',{rnd.random():.2f})") if rnd.random()<.7 else RJ("pick(['zakk','slash','may'][Math.floor(Math.random()*3)])");W(rnd.choice([5,20,90,150]),r)
    W(900,r);assert same(),(T('JSON.stringify(cur)'),RJ('JSON.stringify(cur)'));m0=T('dalR');W(700,r);assert T('dalR')==m0,'stavy se nepřetahují'
    # looper a zapínání zvuku na dálku, věci mimo dosah to řeknou
    T('LOG=[]');RJ("tl='loop';page('too')");W(100,r);r.click('#lpb');W(200,r);assert T("LOG.some(x=>x[0]==='loop'&&x[1]===1)");assert r.locator('#p-too button',has_text='Podkresy').count()==0;r.click('#pwr');W(300,r);assert T('ST.on')==0;r.click('#pwr');W(400,r);assert T('ST.on')==1
    RJ("page('set')");W(150,r);r.screenshot(path=O+'/ud4.png');assert not r.is_visible('#p-set [data-s="ped"]');RJ('A.pickTrack()');assert 'telefonu u kytary' in r.inner_text('#toast span')
    # druhý tablet: změna z jednoho dojde i na druhý
    boot();r2=new(393,800);r2.goto(U+'/?k=048213');W(900,r,r2);assert T('dalN')==2 and r2.evaluate('cur.id')==T('cur.id');RJ("dirty=false;pick('blink')");W(400,r,r2);assert r2.evaluate('cur.id')=='blink' and T('cur.id')=='blink';r2.evaluate("page('rig');view('board')");W(200,r2);r2.screenshot(path=O+'/ud5.png');r2.evaluate("setP(amps(),'bass',.2);commit()");W(300,r,r2);assert RJ("getP(amps(),'bass')")==.2;r2.context.close();W(500,r);assert T('dalN')==1
    # chybná data z tabletu appku nerozbijí
    q0=T('JSON.stringify(cur)');RJ("""(()=>{const s=v=>DL.send(v);s({t:'s',v:{c:{r:[{t:'zle',v:[],id:1}],sc:[]}}});s({t:'s',v:{c:null}});s({t:'cmd',f:'constructor',a:[]});s({t:'cmd',f:'src',a:['<b>']});s({t:'p',k:'t3',v:{tok:1}});DL.ws.send('nesmysl')})()""");W(300,r);assert T('JSON.stringify(cur)')==q0 and T('ST.on')==1
    # výpadek sítě: tablet to ukáže, znovu se připojí a převezme, co se mezitím změnilo
    RJ('DL.ws.close()');W(150,r);assert r.is_visible('#odp');r.screenshot(path=O+'/ud6.png');T("dirty=false;pick('may')");W(2200,r);assert not r.is_visible('#odp') and RJ('cur.id')=='may' and same()
    # ztmavení displeje telefonu: ovládání běží dál, dvojí dotek rozsvítí
    T('LOG=[];dark()');t.wait_for_timeout(100);assert t.is_visible('#tma') and T("LOG.some(x=>x[0]==='dim'&&x[1]===true)");RJ("pick('korn')");W(300,r);assert T('cur.id')=='korn';t.click('#tma');t.click('#tma');assert T("document.querySelector('#tma')===null")
    # tablet s jiným jazykem než telefon: stejný stav, jen přeložený; stránka s kódem taky
    c=b.new_context(viewport={'width':820,'height':1180},locale='en-US');q=c.new_page();q.on('pageerror',lambda e:er.append(str(e)[:300]));q.goto(U+'/');assert 'Enter the code' in q.inner_text('form') and q.inner_text('button')=='Connect'
    boot();q.goto(U+'/?k=048213');W(900,q);QJ=q.evaluate;assert QJ('LNG')=='en' and QJ('DL.on') and q.inner_text('nav button:last-child')=='Settings' and T('LNG')=='cs';QJ("pick('may-solo')");W(400,q);assert T('cur.id')=='may-solo'==QJ('cur.id') and q.inner_text('#nm b')=='Brian May – solo' and t.inner_text('#nm b')=='Brian May – sólo' and T('JSON.stringify(cur)')==QJ('JSON.stringify(cur)');q.screenshot(path=O+'/ud9.png')
    # telefon po změně jazyka načte stránku znovu: tablet zůstane připojený a dál se s ním srovná
    T("window.name=String(dalN)");n0=T('dalN');t.add_init_script("M_.opt='{\"dal\":1}';M_.seen='1';M_.lang='\"de\"'");t.reload();W(900,r);assert n0>=2 and T('dalN')==n0 and T('LNG')=='de' and RJ('LNG')=='cs';T("dirty=false;pick('gilmour')");W(400,r);assert RJ('cur.id')=='gilmour';RJ("dirty=false;pick('slash')");W(500,r);assert T('cur.id')=='slash' and T('JSON.stringify(cur)')==RJ('JSON.stringify(cur)')
    # nový kód odpojí všechny
    out('N');W(1800,r);assert T('dalN')==0
    # úzké a široké displeje bez přetečení
    boot();P.stdin.write('Q\n');P.stdin.flush()
    print('dalka',er);b.close()
