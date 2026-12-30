# Ovládá appku ve virtuálním telefonu přes DevTools a ověří funkce, které obrázek neukáže
import subprocess,json,time,urllib.request,websocket,sys
sh=lambda c:subprocess.run(c,shell=True,capture_output=True,text=True,timeout=60).stdout.strip()
pid=sh('adb shell pidof cz.sperlich.kytara'); sh(f'adb forward tcp:9222 localabstract:webview_devtools_remote_{pid}'); time.sleep(1)
u=json.load(urllib.request.urlopen('http://localhost:9222/json'))[0]['webSocketDebuggerUrl']; w=websocket.create_connection(u,suppress_origin=True,timeout=120); n=0; out=open('/tmp/vysl/funkce.txt','w'); bad=0
def J(e):
    global n; n+=1; w.send(json.dumps({'id':n,'method':'Runtime.evaluate','params':{'expression':e,'returnByValue':True,'awaitPromise':True}}))
    while True:
        m=json.loads(w.recv())
        if m.get('id')==n: r=m['result']; return r['result'].get('value') if 'exceptionDetails' not in r else 'VYJIMKA '+json.dumps(r['exceptionDetails'])[:400]
def ck(ok,t):
    global bad; bad+=not ok; print(('OK    ' if ok else 'CHYBA ')+t,file=out,flush=True)
def wait(e,s=20):
    t=time.time()
    while time.time()-t<s:
        v=J(e)
        if v and not str(v).startswith('VYJIMKA'): return v
        time.sleep(.3)
    return None
T0=time.time()
def snim(n,e='',t=1.2):
    if e: J(e)
    time.sleep(t); a=time.time()
    try: open(f'/tmp/vysl/{n}.png','wb').write(subprocess.run('adb exec-out screencap -p',shell=True,capture_output=True,timeout=25).stdout); ok=True
    except subprocess.TimeoutExpired: ok=False
    print(f'INFO  {time.time()-T0:5.0f} s snimek {n} za {time.time()-a:.1f} s, okno odpovida: {J("1+1")==2}',file=out,flush=True); return ok
# virtuální telefon je anglicky: appka se má sama otevřít anglicky, zbytek zkoušky běží česky
ck(J("LNG+'|'+document.querySelector('#w-demo b').textContent+'|'+(document.querySelector('nav button:last-child')||{}).innerText")=='en|I just want to listen for now|Settings','jazyk podle telefonu: '+str(J("LNG+'|'+document.querySelector('#w-demo b').textContent+'|'+(document.querySelector('nav button:last-child')||{}).innerText"))); snim('0-anglicky')
def jazyk(l,pred="save('lang','%s')"): J(pred%l if '%s' in pred else pred); J("setTimeout(()=>A.reload(),50);0") if '%s' in pred else 0; time.sleep(1.5); return wait(f"typeof LNG!=='undefined'&&LNG==='{l}'&&document.readyState==='complete'&&typeof cur!=='undefined'&&!!cur",25)
ck(jazyk('cs') is not None,'prepnuti do cestiny')
import os
if os.environ.get('STYL'): J("(()=>{const e=document.createElement('style');e.textContent="+json.dumps(os.environ['STYL'])+";document.head.append(e)})()")
ck(J("document.querySelector('#wel').classList.contains('on')")==True,'uvitani pri prvnim spusteni'); snim('1-uvitani'); snim('2-poslech',"document.querySelector('#w-demo').click()",5)
ck(J("document.fonts.check('20px Stitek')&&document.fonts.check('20px Barlow')")==True,'vlastni pisma'); ck(J("Promise.all(['kozenka','platno','zrno','prouzky','dirky','kov','prkna','knof-c','knof-k','spinac','krabicka','kontrolka','repro'].map(n=>new Promise(r=>{const i=new Image;i.onload=()=>r(1);i.onerror=()=>r(0);i.src='g/'+n+'.webp'}))).then(a=>a.every(Boolean))")==True,'textury')
snim('3-pedaly',"pick('zakk');view('board')"); snim('4-ladeni',"sel=1;draw();document.querySelector('main').scrollTop=9999"); snim('5-podium',"page('pod')"); snim('6-vybava',"onNative('back','');page('lib')"); snim('7-nastaveni',"page('set')"); J("page('rig');view('list')"); snim('8-seznam')
r=J("(async()=>{let n=0,t0=performance.now(),l=t0,m=0;return await new Promise(r=>{const f=t=>{n++;m=Math.max(m,t-l);l=t;performance.now()-t0>4000?r([Math.round(n/4),Math.round(m)]):requestAnimationFrame(f)};requestAnimationFrame(f)})})()"); print('INFO  snimku za sekundu, nejdelsi mezera ms:',r,file=out,flush=True)
J("window.EV=[];const _o=onNative;onNative=(e,d)=>{EV.push([e,typeof d==='string'?d:JSON.stringify(d)]);return _o(e,d)};if(!on)start()"); ck(wait('on') is not None,'zvuk bezi')
r=[]
for k in range(0,J("F.length"),12): r+=J("(async()=>{const R=[];for(const p of F.slice(%d,%d)){pick(p.id);let o=0,s;for(let i=0;i<10;i++){await new Promise(r=>setTimeout(r,90));s=JSON.parse(A.status());o=Math.max(o,s.out||0)}R.push([p.id,+o.toFixed(2),+s.cpu.toFixed(2)])}return R})()"%(k,k+12))
ck(isinstance(r,list) and len(r)>80 and all(x[1]>.01 for x in r),f'prepnuti {len(r)} zvuku, ticho u {[x[0] for x in r if x[1]<=.01]}, zatez {min(x[2] for x in r)} az {max(x[2] for x in r)}'); ck(not J("EV.some(e=>e[0]==='missing')"),'zadny soubor nechybi')
mer="(async()=>{A.measure(1);await new Promise(r=>setTimeout(r,2600));return A.measure(0).split(',').slice(0,10).map(Number)})()"
J("setSrc('power');pick('angus')"); time.sleep(1.5); m0=J(mer); J("setOn(cur.r.find(b=>b.t==='cab'),0)"); time.sleep(.4); m1=J(mer); J("setOn(cur.r.find(b=>b.t==='cab'),1);setP(amps(),'treble',.05)"); time.sleep(.4); m2=J(mer); roz=lambda a,b:max(abs(x-y) for x,y in zip(a,b)); ck(roz(m0,m1)>6,f'vypnuti reproboxu meni zvuk o {roz(m0,m1):.0f} dB'); ck(roz(m0,m2)>4,f'knoflik vysky meni zvuk o {roz(m0,m2):.0f} dB'); J("dirty=false;setSrc('auto')")
J("dirty=false;pick('blink')"); time.sleep(1); d0=json.loads(J("A.status()")); time.sleep(60); d1=json.loads(J("A.status()")); ck(d1['drops']-d0['drops']<8,f"minuta ukazky, vypadky {d1['drops']-d0['drops']}, xruns {d1['xruns']-d0['xruns']}, zatez {d1['cpu']:.2f}, jadro {d1['core']}, rychle {d1['big']}")
J("pick('zakk');A.recStart(true)"); time.sleep(3); ck(J("JSON.parse(A.status()).rec")==1,'nahravani bezi'); J("A.recStop('Zkouska',true)"); ck(wait("EV.some(e=>e[0]==='rec')") is not None,'nahravka ulozena: '+str(J("(EV.find(e=>e[0]==='rec')||[])[1]")))
J("A.recToTrack(recs[0].u)"); ck(wait("EV.some(e=>e[0]==='track')") is not None,'rozbaleni skladby'); time.sleep(.5); ck((J("JSON.parse(A.status()).tt") or 0)>90000,'delka skladby '+str(J("JSON.parse(A.status()).tt")))
J("tr.play=1;tr.sp=.7;trk()"); time.sleep(2); ck((J("JSON.parse(A.status()).tp") or 0)>20000,'skladba hraje zpomalene'); J("tr.play=0;trk()")
J("const g=Object.keys(IRS.g)[0];A.download(IRS.u+[g,IRS.g[g][0]].join('/').split('/').map(encodeURIComponent).join('/'),IRS.g[g][0],'Zkusebni bedna','','test')"); ck(wait("EV.some(e=>e[0]==='import')",40) is not None,'stazeni bedny z GitHubu: '+str(J("JSON.stringify(EV.filter(e=>/import|noDown/i.test(e[0])))")))
J("EV=[];A.download('https://raw.githubusercontent.com/pelennor2170/NAM_models/main/Tim%20R%20JCM2000%20Crunch.nam','c.nam','Zkusebni aparat','','test')"); ck(wait("EV.some(e=>e[0]==='import')",60) is not None,'stazeni aparatu .nam: '+str(J("JSON.stringify(EV)"))[:200])
J("EV=[];A.download('https://raw.githubusercontent.com/tone-3000/nam-wasm/main/library/models/jcm.nam','j.nam','Zkusebni A2','','test')"); 
if wait("EV.some(e=>e[0]==='import'||e[0]==='noDownload')",60) and J("EV.some(e=>e[0]==='noDownload')"): time.sleep(8); J("EV=[];A.download('https://raw.githubusercontent.com/tone-3000/nam-wasm/main/library/models/jcm.nam','j.nam','Zkusebni A2','','test')");   # GitHub občas vrátí 503
ck(wait("EV.some(e=>e[0]==='import')",60) is not None,'stazeni modelu A2: '+str(J("JSON.stringify(EV)"))[:200])
ck(J("A.pkce().split(' ').length")==2,'prihlasovaci klice'); J("dOn=true;dp.p=1;drumsGo()"); time.sleep(1.5); ck((J("JSON.parse(A.status()).beat") or 0)>=0,'bici'); J("dOn=false;drumsGo();A.loop(1)"); time.sleep(1.5); J("A.loop(1)"); time.sleep(.5); ck((J("JSON.parse(A.status()).ll") or 0)>40000 and J("JSON.parse(A.status()).ls")==2,'looper'); J("A.loop(3)")
J("A.stop()"); time.sleep(.5); e=J("(()=>{const m=devs().find(d=>d.in&&d.kind==='mic'),o=devs().find(d=>!d.in);A.source(0);return A.start(m?m.id:0,o?o.id:0,true,false,0)})()"); time.sleep(2); s=json.loads(J("A.status()")); ck(e=='' and s['live']==1 and s['on']==1,f'zivy vstup z mikrofonu: {e} {s}')
for md in range(4):
    e=J("(()=>{const c=devs().find(d=>d.in&&d.kind==='mic'),o=devs().find(d=>!d.in);want=false;A.stop();A.mode(%d);A.beep(1);return A.start(c?c.id:0,o?o.id:0,true,false,0)})()"%md); time.sleep(1.5); a1=json.loads(J("A.status()")); time.sleep(1); a2=json.loads(J("A.status()")); ck(e=='' and a2['on']==1 and a2['md']==md and a2['cb']>a1['cb'] and a2['gi']>a1['gi'],f"zpusob prehravani {md}: {e} volani {a2['cb']-a1['cb']}, vstup {a2['gi']-a1['gi']}")
J("A.beep(0);A.mode(0)"); ck(len(str(J("A.vol()")).split('|'))==3,'hlasitost telefonu '+str(J("A.vol()")))
J("EV=[];A.rig('0\\n7|amp|1|neexistuje||1,1')"); ck(wait("EV.some(e=>e[0]==='missing')",5) is not None,'chybejici soubor ohlasen')
ck(J("page('rig');qf='all';view('list');(e=>{e.firstChild.click();return cur.id===e.dataset.id})(document.querySelectorAll('#qi .qr')[7])")==True,'rychly seznam zvuku');
# Kytarová škola a podkresy ve skutečném zvukovém jádře
J("EV=[];src='auto';dirty=false;pick('may');SK.from='zac';schoolPage();stop()"); time.sleep(1); J("start()"); time.sleep(1); wait('on'); ck(json.loads(J("A.status()"))['live']==0,'skola bez kytary bezi s naskokem'); snim('10-skola',"page('sko')")
J("skV=[];SK.own=1;lesson('drzeni');SK.xdrzeni=0;skDraw();document.querySelector('#les .ctl .btn').click()"); ck(wait("S.sm===1&&S.sp>0",20) is not None,'priklad zni po odpocitani'); hz=[J("A.pitch()") or 0 for _ in range(6) if time.sleep(.25) is None]; ck(any(abs(h-82.4)<2 for h in hz),f'lekce hraje strunu E: {[round(h,1) for h in hz]}'); snim('11-lekce')
J("SK.own=0;skV=[];SK.xkapela=1;lesson('kapela');document.querySelector('#les .ctl .btn').click()"); wait("S.sm===1&&S.sp>0",20); d0=json.loads(J("A.status()")); tl=[]
for _ in range(10): time.sleep(2); tl.append(json.loads(J("A.status()"))['drops']-d0['drops'])
d1=json.loads(J("A.status()")); print('INFO  vypadky po 2 s',tl,file=out,flush=True); ck(d1['sm']==1 and d1['out']>.01 and d1['drops']-d0['drops']<4,f"20 s cviceni pres aparat, vypadky {d1['drops']-d0['drops']}, zatez {d1['cpu']:.2f}")
J("document.querySelectorAll('#les .ctl .btn')[1].click()"); ck(wait("S.sm===2&&S.sp>0",20) is not None,'hrani s bicimi'); J("skV=[];skLeave()"); ck(wait("S.sm===0",5) is not None,'zavreni skoly zastavi cviceni')
for l in ['blues','t-intervaly','jmay','sweep']: ck(not str(J(f"skV=[];lesson('{l}')")).startswith('VYJIMKA'),'lekce '+l)
J("skV=[];krFree()"); time.sleep(.5); J("krPlay(5,3)"); hz=[J("A.pitch()") or 0 for _ in range(12) if time.sleep(.15) is None]; ck(any(abs(h-130.8)<3 for h in hz),f'kurz tonu zahraje C na strune A: {[round(h) for h in hz]}'); snim('17-krk',"skV=[];krStep(5)"); ck(not str(J("skV=[];krHome();krRun(2,12)")).startswith('VYJIMKA'),'zkouska tonu'); J("skV=[];skLeave()")
J("skV=[];skLeave();EV=[];page('too');tl='bck';pb.v='kap';pb.c='bal';pk.id='metbal';pk.s={};tools()"); t1=time.time(); J("pkMake(1)"); ck(wait("EV.some(e=>e[0]==='band'&&e[1]==='ok')",40) is not None,f'podkres spocitany za {time.time()-t1:.1f} s'); ck(wait("S.tr&&S.tp>48000",15) is not None and abs(J("S.tt")/48000-83.5)<1,'podkres hraje'); snim('12-podkres')
J("EV=[];document.querySelectorAll('#p-too .tp .btn')[1].click()"); ck(wait("EV.some(e=>e[0]==='band'&&e[1]==='ok')&&S.tr",40) is not None,'transpozice podkresu'); d0=json.loads(J("A.status()")); time.sleep(15); d1=json.loads(J("A.status()")); ck(d1['out']>.02 and d1['drops']-d0['drops']<4,f"15 s s podkresem, vypadky {d1['drops']-d0['drops']}, zatez {d1['cpu']:.2f}")
# Red Special ve skutečném jádře: hraje, přepnutí snímačů mění zvuk a neudělá výpadek
J("tr.play=0;trk();dirty=false;setSrc('auto');pick('may-solo');if(!on)start()"); ck(wait("S.out>.02",20) is not None,'Red Special hraje'); d0=json.loads(J("A.status()"))
for q in ['1,1,0','0,1,1','2,0,1','0,0,0','1,2,0']*2: J(f"rsSet(fst('rsp'),{q})"); time.sleep(.6)
time.sleep(5); d1=json.loads(J("A.status()")); ck(d1['out']>.02 and d1['drops']-d0['drops']<4,f"prepinani snimacu, vypadky {d1['drops']-d0['drops']}, zatez {d1['cpu']:.2f}"); J("page('rig');view('board');sel=0;draw();document.querySelector('#ed').scrollIntoView()"); snim('14-red-special'); J("dirty=false;pick('may');view('list')")
# nožní pedál ve skutečném jádře: hlasitost na patě ticho, na špičce zase hraje, kvákadlo se vloží za hry bez výpadku; hledání Bluetooth nespadne
J("dirty=false;pick('slash');map=[{s:'c11',a:'exp',lo:0,hi:127},{s:'c23',a:'wah'}];if(!on)start()"); wait("S.out>.02",20); d0=json.loads(J("A.status()"))
J("onNative('midi',[176,11,0])"); time.sleep(1.5); o0=J("S.out"); J("onNative('midi',[176,11,127])"); o1=wait("S.out>.02",8); ck(o0<.001 and o1,f'hlasitost nohou: pata {o0}, spicka {o1}')
J("onNative('midi',[176,23,127]);onNative('midi',[176,23,0])"); [(J(f"onNative('midi',[176,11,{v}])"),time.sleep(.05)) for v in list(range(0,128,8))*2]; time.sleep(1); d1=json.loads(J("A.status()")); ck(J("cur.r.some(b=>b.t==='wah'&&b.on)") is True and d1['out']>.01 and d1['drops']-d0['drops']<4,f"kvakadlo nohou, vypadky {d1['drops']-d0['drops']}")
J("window.MS=[];(o=>{window.onNative=function(e,d){if(e==='midiState')MS.push(d);return o(e,d)}})(onNative);A.midiBluetooth()"); time.sleep(4); print('INFO  hledani pedalu',J("JSON.stringify(MS)"),file=out,flush=True); ck(len(json.loads(J("JSON.stringify(MS)") or '[]'))>0,'hledani Bluetooth pedalu odpovi'); J("map=[];volSet(1)")
# ovládání z jiného zařízení: skutečný server v telefonu, přes adb se k němu připojí počítač jako tablet
J("dalSheet()"); time.sleep(1); inf=json.loads(J("N.dalInfo()")); ck(inf['on']==1 and len(inf['code'])==6 and len(inf['a'])>0,f"server pro tablet: {inf['a']}"); snim('15-tablet'); J("shut()")
import subprocess as sp, urllib.request as ur; sp.run(['adb','forward','tcp:8777',f"tcp:{inf['port']}"]); pg=ur.urlopen(f"http://127.0.0.1:8777/?k={inf['code']}",timeout=15).read().decode(); ck('const DST=' in pg and '"t3"' not in pg,'stranka pro tablet'); ck('const DST=' not in ur.urlopen('http://127.0.0.1:8777/?k=1',timeout=15).read().decode(),'bez kodu nic')
wt=websocket.create_connection(f"ws://127.0.0.1:8777/ws?k={inf['code']}",origin='http://127.0.0.1:8777',timeout=15)
def wz(t):
    for _ in range(200):
        m=json.loads(wt.recv())
        if m['t'] in t: return m
m=wz('s'); wz(['st']); v=m['v']; i=[b['t'] for b in v['c']['r']].index('amp') if 'amp' in [b['t'] for b in v['c']['r']] else 0; v['c']['r'][i]['v'][0]=.77; t1=time.time(); wt.send(json.dumps({'t':'s','v':v,'b':m['r'],'n':1})); r=wz(['r','s'])
while r.get('n')!=1: r=wz(['r','s'])
dt=(time.time()-t1)*1000; ck(abs(J(f"cur.r[{i}].v[0]")-.77)<1e-6,f'zmena z tabletu, odezva {dt:.0f} ms'); wt.send(json.dumps({'t':'cmd','f':'stop','a':[]})); time.sleep(1.5); ck(json.loads(J("A.status()"))['on']==0,'vypnuti z tabletu'); wt.send(json.dumps({'t':'cmd','f':'start','a':[]})); ck(wait("S.on===1",10) is not None,'zapnuti z tabletu')
J("dark()"); time.sleep(1); snim('16-tma'); J("dark(0)"); wt.close(); time.sleep(1); ck(J("dalN")==0,'tablet odpojeny'); J("N.dalStop();opt.dal=0;save('opt',opt)")
# přehrávač YouTube: když ho YouTube ve virtuálním telefonu zablokuje, není to chyba appky, ale zapíše se to
J("tr.play=0;trk();pb.v='sola';EV=[];tools();ytOpen(PB.sola[0])"); pl=wait("yt&&yt.s===1&&yt.t>1.5",50); time.sleep(2); er=J("JSON.stringify(EV.filter(e=>e[0]==='yt'&&/\"e\"/.test(e[1])).map(e=>e[1]))"); print('INFO  youtube hraje',pl,'nacteny',J("yt&&yt.ok"),'stav',J("yt&&yt.s"),'cas',J("yt&&yt.t"),'delka',J("yt&&yt.d"),'chyby',er,'text',J("$('#ytv').innerText"),file=out,flush=True); ck('153' not in str(er) and '"e":2' not in str(er).replace('\\',''),'youtube appku pozna'); ck(J("EV.some(e=>e[0]==='yt'&&/\"ok\":1/.test(e[1]))") is True,'prehravac YouTube se nacte'); snim('13-youtube')
if pl:
    J("yt.a=4;yt.b=7;ytLoop();A.ytDo('seek',5,0)"); m=[]; t2=time.time()
    while time.time()-t2<14: m.append(J("yt.t")); time.sleep(.3)
    m=m[8:]; ck(max(m)<7.9 and min(m)>3.4 and sum(b<a-1 for a,b in zip(m,m[1:]))>=2,f'smycka ve videu {min(m):.1f} az {max(m):.1f} s'); J("yt.r=.5;A.ytDo('rate',.5,0);yt.a=yt.b=-1;ytLoop();A.ytDo('seek',10,0)"); time.sleep(3); x=J("yt.t"); t2=time.time(); time.sleep(6); r=(J("yt.t")-x)/(time.time()-t2); ck(.4<r<.62,f'polovicni tempo {r:.2f}')
    d0=json.loads(J("A.status()")); time.sleep(6); d1=json.loads(J("A.status()")); print('INFO  vypadky pri videu',d1['drops']-d0['drops'],file=out,flush=True)
J("ytLeave()"); ck(J("ytO")==0 and J("$('#yt.on')===null"),'zavreni prehravace')
sh("adb shell am start -a android.intent.action.SEND -t text/plain --es android.intent.extra.TEXT 'https://youtu.be/Z2lxuGLb5Qw' -n cz.sperlich.kytara/.MainActivity"); ck(wait("pb.my.length===1&&pb.my[0].id==='Z2lxuGLb5Qw'&&ytO===1",10) is not None,'sdileni z YouTube prida video'); wait("yt&&yt.ok",25); print('INFO  nazev',J("pb.my[0].n"),file=out,flush=True); J("ytLeave();pb.my=[];pbSave()"); ck(sh('adb shell pidof cz.sperlich.kytara')==pid,'appka po videu bezi')
J("tr.play=0;trk();EV=[];A.recToTrack(recs[0].u)"); wait("EV.some(e=>e[0]==='track')"); J("tr.play=1;trk();A.transpose(3)"); time.sleep(1.5); ck((J("JSON.parse(A.status()).tp") or 0)>10000,'transponovana skladba hraje'); J("tr={n:'',play:0,sp:1,v:.7,a:-1,b:-1};trk();page('rig')")
for p in ['rig','lib','too','sko','set']: ck(not str(J(f"page('{p}')")).startswith('VYJIMKA'),'stranka '+p)
ck(sh('adb shell pidof cz.sperlich.kytara')==pid,'appka nespadla'); print('chyb zatim',bad,file=out,flush=True)
J("dirty=false;pick('slash');page('set');if(!on)start()"); wait('on'); z0=J("JSON.parse(A.status()).on"); ck(jazyk('de',"[...document.querySelectorAll('#p-set button')].find(b=>b.textContent==='Deutsch').click()") is not None,'prepnuti do nemciny v nastaveni'); time.sleep(2); ck(J("(document.querySelector('nav button:last-child')||{}).innerText")=='Optionen' and J("cur.id")=='slash' and J("!document.querySelector('#wel.on')")==True,'po prepnuti zustal zvuk a neni uvitani'); ck(z0==1 and J("JSON.parse(A.status()).on")==1 and wait('on',5) is not None,'po prepnuti jazyka hraje dal'); snim('16-nemecky',"page('rig');view('list')"); ck(jazyk('cs') is not None,'zpatky do cestiny')
J("dirty=false;setSrc('auto')"); snim('9-pruvodce',"guide()"); J("onNative('back','')"); ck(J('src')=='auto','pruvodce bez karty vrati ukazku'); print('chyb',bad,file=out); out.close()
