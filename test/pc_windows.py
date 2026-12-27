#!/usr/bin/env python3
"""Zkouška programu na skutečných Windows (server GitHubu): pc_windows.py aparatove-studio.exe asio_zkouska.dll snímky
Projde obrazovky, zvuk přes ovladač ASIO i běžný zvuk Windows (virtuální kabel), okno WebView2 a výměnu programu při aktualizaci."""
import json, os, shutil, subprocess, sys, time, urllib.request, winreg
EXE, DLL, OUT = map(os.path.abspath, sys.argv[1:4]); os.makedirs(OUT, exist_ok=True); bad = []; W = os.path.join(os.environ['RUNNER_TEMP'], 'Zkouška ščř'); shutil.rmtree(W, ignore_errors=True); os.makedirs(W)
def ok(n, c, d=''):
    if not c: bad.append(n)
    print(('v poradku  ' if c else 'CHYBA      ') + n, d, flush=True)
def reg(path, name, val): k = winreg.CreateKeyEx(winreg.HKEY_LOCAL_MACHINE, path, 0, winreg.KEY_WRITE); winreg.SetValueEx(k, name, 0, winreg.REG_SZ, val)
G = '{5A7D10AA-1C4E-4B7F-9A11-223344556677}'; reg(r'SOFTWARE\ASIO\Zkusebni ASIO', 'CLSID', G); reg(r'SOFTWARE\ASIO\Zkusebni ASIO', 'Description', 'Zkusebni ASIO'); reg(rf'SOFTWARE\Classes\CLSID\{G}\InprocServer32', '', DLL); reg(rf'SOFTWARE\Classes\CLSID\{G}\InprocServer32', 'ThreadingModel', 'Apartment')
class App:
    def __init__(s, name, *arg, **env):
        s.dir = os.path.join(W, name); os.makedirs(s.dir, exist_ok=True); s.exe = os.path.join(s.dir, 'Studio.exe'); shutil.copy(EXE, s.exe); s.p = subprocess.Popen([s.exe, *arg], env=dict(os.environ, STUDIO_DATA=s.dir, ASIO_ZPRAVA=os.path.join(s.dir, 'asio.txt'), **env)); s.wait()
    def wait(s, old=''):
        for _ in range(150):
            try:
                s.url = open(os.path.join(s.dir, 'adresa.txt')).read()
                if s.url and s.url != old: s.base = s.url.split('/?')[0]; s.t = s.url.split('t=')[1]; time.sleep(.5); return
            except OSError: pass
            time.sleep(.2)
        raise SystemExit('program se neohlásil')
    def __call__(s, m, *a): return json.load(urllib.request.urlopen(urllib.request.Request(f'{s.base}/a/{m}', json.dumps(a).encode(), {'X-T': s.t}), timeout=30))['r']
    def st(s): return json.loads(s('status'))
    def end(s): subprocess.run(['taskkill', '/f', '/im', 'Studio.exe'], capture_output=True); time.sleep(1)
ok('podpis plati', subprocess.run([EXE, '--overit=' + os.path.abspath('test/podpis-vzorek.txt')]).returncode == 0)
shutil.copy('test/podpis-vzorek.txt.podpis', os.path.join(W, 'a.txt.podpis')); open(os.path.join(W, 'a.txt'), 'w').write('jiny text'); ok('zmeneny soubor podpis neprojde', subprocess.run([EXE, '--overit=' + os.path.join(W, 'a.txt')]).returncode == 3)
os.makedirs(os.path.join(W, 'zvuk')); json.dump({'updCode': '999999'}, open(os.path.join(W, 'zvuk', 'nastaveni.json'), 'w'))
a = App('zvuk', '--bez-okna'); D = json.loads(a('devices')); [print('   ', 'vstup ' if d['in'] else 'vystup', d['kind'], d['name'], '*' if d['def'] else '') for d in D]
f = lambda i, asio: next((d for d in D if d['in'] == i and d['asio'] == asio and (asio or 'CABLE' in d['name'])), None)
i, o = f(True, True), f(False, True); a('rig', '0\n'); a('source', 0); a('channel', 0)
for b in (1, 0, 3, 6):
    e = a('start', i['id'], o['id'], True, True, b); time.sleep(3); s = a.st(); h = a('pitch'); ok(f'ASIO rezerva {b}', e == '' and s['live'] and abs(h - 220) < .5 and abs(s['c1'] - .25) < .03, f"{e} blok {s['burst']} zpozdeni {s['lat']:.1f} ms ton {h:.1f} vypadky {s['drops']}")
a('stop'); i, o = f(True, False), f(False, False)
if i and o:
    for b in (1, 0, 3, 6):
        e = a('start', i['id'], o['id'], True, True, b); time.sleep(4); d0 = a.st(); time.sleep(5); s = a.st(); a('latencyTest'); time.sleep(6); s2 = a.st(); ok(f'Windows zvuk, kabel, rezerva {b}', e == '' and s['on'] and s2['test'] == 2 and s2['testMs'] > 0, f"{e} blok {s['burst']} odhad {s['lat']:.1f} ms zmereno {s2['testMs']:.1f} ms vypadky za 5 s {s['drops'] - d0['drops']}")
    a('demo', 'riff'); a('source', 1); e = a('start', 0, o['id'], False, False, 0); time.sleep(3); s = a.st(); ok('ukazka pres Windows', e == '' and s['on'] and s['out'] > .01, f"{e} out {s['out']:.3f} vypadky {s['drops']}")
else: ok('virtualni kabel je k dispozici', False)
a('stop'); a('save', 'zkouska', 'ěšč'); time.sleep(1); ok('nastaveni na disku', 'ěšč' in open(os.path.join(a.dir, 'nastaveni.json'), encoding='utf-8').read())
r = subprocess.run([sys.executable, 'test/ui_pc.py', a.url, OUT], capture_output=True, text=True, encoding='utf-8', env=dict(os.environ, PYTHONIOENCODING='utf-8')); print(r.stdout, r.stderr[-1500:]); ok('obrazovky', r.returncode == 0)
# výměna programu za chodu
shutil.copy(EXE, os.path.join(a.dir, 'aktualizace.exe')); ok('aktualizace pripravena', a('updReady') is True); old = a.url; a('updInstall'); a.wait(old); ok('program se vymenil a znovu bezi', a.url != old and a('midiList') == '' and not os.path.exists(os.path.join(a.dir, 'aktualizace.exe'))); [time.sleep(1) for _ in range(20) if os.path.exists(a.exe + '.stary')]; ok('stary soubor uklizeny', not os.path.exists(a.exe + '.stary'), str(os.listdir(a.dir))); a.end()
b = App('porucha', '--bez-okna', ASIO_CHYBA='start'); D = json.loads(b('devices')); print('   ', b('start', f(True, True)['id'], f(False, True)['id'], True, True, 0)); ok('po poruse ovladace program bezi', b.st()['on'] == 0); b.end()
# okno
c = App('okno', '--zkouska', STUDIO_PROHLIZEC='--remote-debugging-port=9222'); time.sleep(6); cl = subprocess.run(['powershell', '-c', "(Get-CimInstance Win32_Process -Filter \"name='msedgewebview2.exe'\" | ? {$_.CommandLine -notmatch '--type='}).CommandLine"], capture_output=True, text=True, errors='replace').stdout or ''; ok('prohlizec dostal nastaveni', 'autoplay-policy=no-user' in cl and 'remote-debugging-port' in cl, cl.strip()[:900]); from playwright.sync_api import sync_playwright
with sync_playwright() as p:
    for _ in range(40):
        try: br = p.chromium.connect_over_cdp('http://127.0.0.1:9222', timeout=3000); break
        except Exception: time.sleep(1)
    else: br = None
    ok('okno WebView2 se otevrelo', br is not None, open(os.path.join(c.dir, 'okno.txt')).read().replace('\n', ', ') if os.path.exists(os.path.join(c.dir, 'okno.txt')) else 'bez zaznamu')
    if not br:
        from PIL import ImageGrab; ImageGrab.grab().save(os.path.join(OUT, 'pc_plocha.png')); print(subprocess.run(['powershell', '-c', "Get-Process | ? {$_.Name -match 'Studio|webview|edge'} | select Name,Id,MainWindowTitle | ft; Get-ItemProperty 'HKLM:\\SOFTWARE\\WOW6432Node\\Microsoft\\EdgeUpdate\\Clients\\*' | select name,pv | ft"], capture_output=True, text=True, errors='replace').stdout)
    if br:
        time.sleep(3); g = br.contexts[0].pages[0]; g.set_default_timeout(8000); ok('stranka v okne', g.evaluate("PC&&!!cur&&document.title==='Aparátové studio'"), g.evaluate("innerWidth+'x'+innerHeight+' '+navigator.userAgent.split(' ').pop()")); g.evaluate("document.querySelector('#wel').classList.remove('on');page('rig');setSrc('auto');start()"); time.sleep(3); ok('okno hraje', c.st()['on'] == 1, str({k: c.st()[k] for k in ('out', 'drops', 'cpu', 'api')}))
        import ctypes; from PIL import ImageGrab; ImageGrab.grab().save(os.path.join(OUT, 'pc_plocha.png')); u = ctypes.windll.user32; h = u.FindWindowW('AparatoveStudioOkno', None); ok('okno ma jmeno a tridu', h != 0)
        g.evaluate("window.__n=0;setInterval(()=>__n++,80)"); u.ShowWindow(h, 6); time.sleep(4); n = g.evaluate('__n'); ok('zmensene okno neusne', n > 35, str(n)); u.ShowWindow(h, 9); time.sleep(1)
        g.evaluate("window.open('https://github.com/sperlichp2-png/Guitar-effect')"); time.sleep(1); ok('cizi stranka se v okne neotevre', len(br.contexts[0].pages) == 1); g.evaluate("location.href='https://example.com/'"); time.sleep(2); ok('okno zustava na appce', g.url.startswith('http://127.0.0.1'))
        ok('zastupce na plose', g.evaluate("A.shortcut()") is True and any('studio' in x.lower() for x in os.listdir(os.path.join(os.environ['USERPROFILE'], 'Desktop'))))
        g.evaluate("A.auth('https://www.tone3000.com/')"); time.sleep(6); ImageGrab.grab().save(os.path.join(OUT, 'pc_prihlaseni.png')); q = u.FindWindowW('AparatoveStudioOkno', 'Přihlášení'); ok('okno prihlaseni', q != 0); u.PostMessageW(q, 16, 0, 0); time.sleep(1); ok('prihlaseni zavrene, appka bezi', u.FindWindowW('AparatoveStudioOkno', 'Přihlášení') == 0 and c.st()['on'] == 1)
        s2 = subprocess.Popen([c.exe, '--zkouska'], env=dict(os.environ, STUDIO_DATA=c.dir)); time.sleep(3); ok('druhe spusteni jen ukaze okno', s2.poll() == 0); u.PostMessageW(h, 16, 0, 0)
        try: c.p.wait(10); ok('zavreni okna ukonci program', c.p.returncode == 0, str(c.p.returncode))
        except subprocess.TimeoutExpired: ok('zavreni okna ukonci program', False)
        ok('poloha okna ulozena', '"okno"' in open(os.path.join(c.dir, 'nastaveni.json'), encoding='utf-8').read())
c.end(); print('chyb', len(bad), bad); sys.exit(1 if bad else 0)
