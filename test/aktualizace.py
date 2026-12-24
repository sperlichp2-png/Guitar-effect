# Vyzkouší aktualizaci z appky ve virtuálním telefonu: poškozený soubor, cizí podpis a pak skutečnou instalaci přes starší verzi
import subprocess,json,time,urllib.request,websocket,sys
sh=lambda c:subprocess.run(c,shell=True,capture_output=True,text=True,timeout=60).stdout.strip()
pid=sh('adb shell pidof cz.sperlich.kytara'); sh(f'adb forward tcp:9222 localabstract:webview_devtools_remote_{pid}'); time.sleep(1)
u=json.load(urllib.request.urlopen('http://localhost:9222/json'))[0]['webSocketDebuggerUrl']; w=websocket.create_connection(u,suppress_origin=True,timeout=120); n=0; out=open('/tmp/vysl/aktualizace.txt','w'); bad=0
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

import threading,http.server,hashlib,re,os
P='cz.sperlich.kytara'; A={n:open(f'/tmp/{n}.apk','rb').read() for n in('nova','cizi')}; kde={'tag':'v1.0.9999','apk':'nova','hash':None,'limit':False}; dotazy=[]
class H(http.server.BaseHTTPRequestHandler):
    def log_message(s,*a): pass
    def do_GET(s):
        b=A[kde['apk']]; dotazy.append(s.path)
        if s.path=='/latest' and kde['limit']: s.send_response(403); s.send_header('Content-Length','0'); s.end_headers(); return
        if s.path=='/web': s.send_response(302); s.send_header('Location','http://10.0.2.2:8099/releases/tag/'+kde['tag']); s.send_header('Content-Length','0'); s.end_headers(); return
        if s.path=='/latest': b=json.dumps({'tag_name':kde['tag'],'body':'- Prvni novinka\n- Druha novinka','assets':[{'name':'aparatove-studio.apk','size':len(b),'digest':'sha256:'+(kde['hash'] or hashlib.sha256(b).hexdigest()),'browser_download_url':'http://10.0.2.2:8099/a.apk'}]}).encode()
        s.send_response(200); s.send_header('Content-Length',str(len(b))); s.end_headers(); s.wfile.write(b)
threading.Thread(target=http.server.ThreadingHTTPServer(('0.0.0.0',8099),H).serve_forever,daemon=True).start()
def snimek(n):
    try: open(f'/tmp/vysl/{n}.png','wb').write(subprocess.run('adb exec-out screencap -p',shell=True,capture_output=True,timeout=25).stdout)
    except subprocess.TimeoutExpired: pass
ver=lambda:sh(f"adb shell dumpsys package {P} | grep versionCode | head -1")
def klepni(vzor,cas=40):
    t=time.time()
    while time.time()-t<cas:
        x=sh('adb shell uiautomator dump /sdcard/u.xml >/dev/null 2>&1; adb shell cat /sdcard/u.xml')
        for m in re.finditer(r'<node [^>]*?text="([^"]*)"[^>]*?bounds="\[(\d+),(\d+)\]\[(\d+),(\d+)\]"',x):
            if re.fullmatch(vzor,m[1],re.I): a=[int(v) for v in m.groups()[1:]]; sh(f'adb shell input tap {(a[0]+a[2])//2} {(a[1]+a[3])//2}'); return m[1]
        time.sleep(1)
    return None
print('INFO  pred:',ver(),J('A.version()'),file=out,flush=True)
x=J("A.save('updTest','http://10.0.2.2:8099/latest');dirty=false;pick('zakk');write(null,'Muj zvuk po aktualizaci');0"); print('INFO  priprava',x,file=out,flush=True)
J("document.querySelectorAll('.sh.on').forEach(e=>e.classList.remove('on'));page('set');updCheck(true)"); ck(wait("isNew()&&document.querySelector('#bs.on')&&document.querySelector('#bs h3').textContent",15)=='Nová verze 1.0.9999','najde novou verzi'); ck(J("document.querySelectorAll('#bs .nt').length")==2,'ukaze novinky'); snimek('a1-nova-verze')
kde['hash']='0'*64; J("updCheck(true)"); time.sleep(3); J("updGo()"); ck(wait("document.querySelector('#toast span').textContent.includes('poškozený')",60) is not None,'poskozeny soubor odmitne'); kde['hash']=None
kde['apk']='cizi'; J("updCheck(true)"); time.sleep(3); J("updGo()"); ck(wait("document.querySelector('#toast span').textContent.includes('jiný podpis')",60) is not None,'cizi podpis odmitne')
def pripoj():
    global w
    for _ in range(20):
        pid=sh(f'adb shell pidof {P}')
        if pid:
            sh(f'adb forward tcp:9222 localabstract:webview_devtools_remote_{pid}')
            try: w=websocket.create_connection(json.load(urllib.request.urlopen('http://localhost:9222/json',timeout=5))[0]['webSocketDebuggerUrl'],suppress_origin=True,timeout=120); return pid
            except Exception: pass
        time.sleep(1)
navrchu=lambda:sh("adb shell dumpsys activity activities | grep -m1 -i 'topResumedActivity\\|mResumedActivity'")
# Appka ví o nové verzi, ale mezitím se zavřela: stažení se musí povést bez nové kontroly. GitHub přitom odmítá dotazy.
kde['apk']='nova'; J("updCheck(true)"); time.sleep(3); sh(f'adb shell am force-stop {P}'); time.sleep(1); sh(f'adb shell am start -n {P}/.MainActivity'); time.sleep(6); pripoj(); ck(J('isNew()') is True,'po restartu si pamatuje, ze je nova verze')
kde['limit']=True; dotazy.clear(); J("document.querySelectorAll('.sh.on').forEach(e=>e.classList.remove('on'));page('set');updSheet();updGo()"); k0=wait("updP===100||updE",60); print('INFO  dotazy',dotazy,J('updE'),file=out,flush=True); ck('/web' in dotazy and any('/download/' in d for d in dotazy) and J('updP')==100,'stahne po restartu i kdyz GitHub odmita dotazy'); time.sleep(3)
# První instalace: telefon chce povolení a appku přitom ukončí
t=navrchu(); print('INFO  navrchu',t,file=out,flush=True); snimek('a2-povoleni'); ck('ettings' in t,'otevre nastaveni povoleni'); pid0=sh(f'adb shell pidof {P}'); k=klepni('Allow from this source|Povolit z tohoto zdroje.*',15); print('INFO  povoleno klepnutim na',k,file=out,flush=True); time.sleep(3); print('INFO  appka po povoleni bezi',sh(f'adb shell pidof {P}')==pid0,sh(f'adb shell appops get {P} REQUEST_INSTALL_PACKAGES'),file=out,flush=True); sh('adb shell input keyevent BACK'); time.sleep(8)
t=navrchu(); print('INFO  navrchu',t,file=out,flush=True); snimek('a2-instalator'); ck('nstall' in t,'po navratu se instalator otevre sam')
k=klepni('Update|Install|Aktualizovat|Nainstalovat'); print('INFO  v instalatoru klepnuto na',k,file=out,flush=True); time.sleep(12); snimek('a3-po-instalaci'); ck('versionCode=9999' in ver(),'nainstalovano pres starsi: '+ver())
k=klepni('Open|Otevřít',15); print('INFO  po instalaci',k,file=out,flush=True)
if not k: sh(f'adb shell am start -n {P}/.MainActivity')
time.sleep(10); pripoj()
ck(J("user.some(p=>p.n==='Muj zvuk po aktualizaci')")==True,'zvuky zustaly'); ck(J('vNow.code')==9999 and not J('isNew()'),'appka vi, ze je nova'); ck('Aktualizováno' in str(J("document.querySelector('#toast span').textContent")) ,'ohlasi aktualizaci'); snimek('a4-po-spusteni')
print('chyb',bad,file=out); out.close()
