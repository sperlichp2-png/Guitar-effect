#!/usr/bin/env python3
"""Zkouška verze pro počítač proti skutečnému programu: ui_pc.py program|http://adresa [složka na snímky]
Program se spustí s předstíranou kartou, stránku otevře prohlížeč. Na Windows dostane adresu běžícího programu."""
import json, os, re, shutil, struct, subprocess, sys, tempfile, time, zipfile, io, math, wave
from playwright.sync_api import sync_playwright
PRG, OUT = sys.argv[1], (sys.argv[2] if len(sys.argv) > 2 else '/tmp/snimky'); os.makedirs(OUT, exist_ok=True); bad = []; data = tempfile.mkdtemp(); proc = None
def ok(n, c, d=''):
    if not c: bad.append(n)
    print(('v poradku  ' if c else 'CHYBA      ') + n, d if not c or d else '', flush=True)
if PRG.startswith('http'): url = PRG
else:
    env = dict(os.environ, STUDIO_DATA=data, STUDIO_KARTA='1', STUDIO_ZDROJE=os.path.join(os.path.dirname(os.path.abspath(PRG)), 'zdroje.bin')); proc = subprocess.Popen([PRG], env=env, stdout=subprocess.PIPE, text=True); url = proc.stdout.readline().strip()
def tone(sec=3, sr=44100):
    b = io.BytesIO(); w = wave.open(b, 'wb'); w.setnchannels(2); w.setsampwidth(2); w.setframerate(sr); w.writeframes(b''.join(struct.pack('<hh', *(2 * [int(9000 * math.sin(i * 440 * 6.2832 / sr))])) for i in range(sec * sr))); return b.getvalue()
with sync_playwright() as p:
    exe = os.environ.get('CHROME') or next(iter(sorted(__import__('glob').glob('/opt/pw-browsers/chromium-*/chrome-linux*/chrome') + __import__('glob').glob(os.path.expanduser('~/.cache/ms-playwright/chromium-*/chrome-linux*/chrome')))), None)
    b = p.chromium.launch(**({'executable_path': exe} if exe else {}), args=['--no-sandbox', '--autoplay-policy=no-user-gesture-required']); cx = b.new_context(viewport={'width': 1280, 'height': 820}, locale='cs-CZ', accept_downloads=True); g = cx.new_page(); errs = []
    g.set_default_timeout(8000); g.on('pageerror', lambda e: errs.append(str(e))); g.on('console', lambda m: errs.append(m.text) if m.type == 'error' and 'youtube' not in m.text and 'ERR_' not in m.text else None)
    g.on('response', lambda r: errs.append(f'{r.status} {r.url}') if r.status >= 400 and '127.0.0.1' in r.url else None); snap = lambda n: g.screenshot(path=f'{OUT}/pc_{n}.png'); J = g.evaluate; st = lambda: json.loads(J("A.status()"))
    def wait(js, t=8000):
        try: g.wait_for_function(js, timeout=t); return True
        except Exception: return False
    g.goto(url); time.sleep(1.2); snap('uvitani'); ok('uvitani', J("!!document.querySelector('#wel.on')")); ok('verze', J("PC&&/^\\d+\\|1\\.0\\.\\d+$/.test(A.version())"), J("A.version()"))
    tel = lambda: J("[...document.querySelectorAll('main,.sh.on,#bs.on')].flatMap(e=>[...e.querySelectorAll('*')].filter(x=>!x.children.length&&x.offsetParent&&/telefon|Android|mobil/i.test(x.textContent)).map(x=>x.textContent.trim().slice(0,90)))")
    phone = []; phone += tel(); J("document.querySelector('#wel').classList.remove('on');save('seen',1)")
    J("page('rig');setSrc('auto')"); J("start()"); time.sleep(2.5); s = st(); ok('ukazka hraje', s['on'] == 1 and s['out'] > .01, f"out {s['out']:.3f} cpu {s['cpu']:.3f} vypadky {s['drops']}"); snap('aparat')
    lv = {}
    for z in ('slash', 'blink', 'may'): J(f"pick([...FACT??[]].find?.(x=>x.id&&x.id.includes('{z}'))?.id||cur.id)") if J("typeof FACT!=='undefined'") else None
    n0 = J("cur.n"); g.keyboard.press('PageDown'); time.sleep(.4); ok('klavesa PageDown = dalsi zvuk', J("cur.n") != n0, J("cur.n")); g.keyboard.press('PageUp'); time.sleep(.3); ok('klavesa PageUp = zpet', J("cur.n") == n0)
    k = g.locator('#hk [role=slider]').first; v0 = k.inner_text(); bx = k.bounding_box(); g.mouse.move(bx['x'] + bx['width'] / 2, bx['y'] + 20); [g.mouse.wheel(0, -100) for _ in range(6)]; time.sleep(.3); ok('kolecko otaci knoflikem', J("dirty") in (True, 1), v0.replace('\n', ' ') + ' > ' + k.inner_text().replace('\n', ' '))
    J("page('set');['dev','lat','ped','upd','ico','bak'].forEach(x=>{const e=document.querySelector(`[data-s=${x}]`);if(e)e.open=true})"); time.sleep(.4); snap('nastaveni'); phone += tel(); g.screenshot(path=f'{OUT}/pc_nastaveni_cele.png', full_page=True); ok('sekce displeje na PC neni', J("!document.querySelector('[data-s=bg]')&&!!document.querySelector('[data-s=ico]')"))
    if J("devs().some(d=>d.in&&d.kind==='usb')"):
        J("setSrc('live')"); time.sleep(.2); J("on||start()"); time.sleep(1.5); s = st(); ok('kytara pres kartu', s['on'] == 1 and s['live'] == 1, f"{s.get('api')} blok {s['burst']} zpozdeni {s['lat']:.1f} ms vypadky {s['drops']}"); snap('kytara'); J("guide()"); time.sleep(.4); snap('pruvodce'); phone += tel(); J("document.querySelector('#gui').classList.remove('on');leave();setSrc('auto')")
    # nahrávání, skladba, vlastní aparát
    J("stop()"); time.sleep(.2); J("setSrc('auto');start();page('too');tl='rec';tools()"); time.sleep(.6); ok('nahravani se spusti', J("A.recStart(true)")); time.sleep(1.5); J("A.recStop('Zkouška háčků: 1/2',true)"); ok('nahravka ulozena', wait("recs.length&&recs[0].u.startsWith('rec:')"), J("JSON.stringify(recs[0]||0)")); J("tools()"); snap('nahravky'); phone += tel()
    J("A.recToTrack(recs[0].u)"); ok('nahravka do skladby', wait("tr.n&&S.tt>40000"), J("tr.n+' '+S.tt")); J("tr.n='';")
    J("tl='trk';tools()"); 
    with g.expect_file_chooser() as fc: J("A.pickTrack()")
    fc.value.set_files([{'name': 'pisnicka.wav', 'mimeType': 'audio/wav', 'buffer': tone()}]); ok('skladba ze souboru a prevod na 48 kHz', wait("tr.n==='pisnicka.wav'&&Math.abs(S.tt-144000)<100"), J("tr.n+' '+S.tt")); snap('skladba'); phone += tel()
    ir = b'RIFF' + open('app/src/main/assets/cab/v30-i5.wav', 'rb').read()[4:] if os.path.exists('app/src/main/assets/cab/v30-i5.wav') else tone(1, 48000); z = io.BytesIO(); zz = zipfile.ZipFile(z, 'w', zipfile.ZIP_DEFLATED); zz.writestr('slozka/Moje bedna ščř.wav', ir); zz.writestr('cti.txt', 'nic'); zz.close()
    with g.expect_file_chooser() as fc: J("A.pickGear()")
    fc.value.set_files([{'name': 'bedny.zip', 'mimeType': 'application/zip', 'buffer': z.getvalue()}]); ok('reprobox ze zipu', wait("lib.some(x=>x.n==='Moje bedna ščř'&&x.k==='ir')"), J("JSON.stringify(lib.slice(-1))"))
    J("{const b=cur.r.find(b=>b.t==='cab');b.a=lib.find(x=>x.n.startsWith('Moje bedna')).id;send()}"); time.sleep(.6); ok('vlastni reprobox hraje', st()['out'] > .005 and not J("document.querySelector('#toast').textContent.includes('chybí stažený')"))
    with g.expect_file_chooser() as fc: J("A.pickGear()")
    fc.value.set_files([{'name': 'nesmysl.nam', 'mimeType': 'text/plain', 'buffer': b'ahoj'}]); ok('nesmyslny soubor odmitne', wait("document.querySelector('#toast').textContent.includes('nesmysl.nam')"))
    J("page('rig');store()"); time.sleep(.2); g.fill('#dlg input', 'Můj zvuk'); g.keyboard.press('Enter'); time.sleep(.2); g.keyboard.press('Enter') if J("!!document.querySelector('#dlg.on')") else None; ok('ulozeni zvuku klavesnici', J("user.some(u=>u.n==='Můj zvuk')"))
    with g.expect_download() as dl: J("backup()")
    t = open(dl.value.path(), encoding='utf-8').read(); ok('zaloha', len(t) > 100 and json.loads(t) is not None, dl.value.suggested_filename)
    # škola, podkresy, video
    J("page('sko')"); time.sleep(.5); snap('skola'); phone += tel(); J("page('too');tl='trk';tools()"); J("A.lesson&&0"); 
    J("ytOpen({t:'yt',id:'dQw4w9WgXcQ'}) ") if False else None; J("A.ytOpen('M7lc1UVf-VE',200,120,640,360,1280)"); time.sleep(1); ok('ramecek videa', J("(()=>{const f=document.querySelector('#pcyt');return !!f&&typeof f.contentWindow.go==='function'&&f.getBoundingClientRect().width===640})()")); J("A.ytDo('pause',0,0);A.ytClose()"); ok('video zavrene', J("!document.querySelector('#pcyt')"))
    J("manual()"); time.sleep(.3); J("document.querySelectorAll('#man details').forEach(d=>d.open=true)"); time.sleep(.3); phone += tel(); snap('navod'); J("document.querySelector('#man').classList.remove('on')"); J("manual('hw')"); time.sleep(.3); snap('vybaveni'); J("document.querySelector('#man').classList.remove('on')")
    # ovládání z tabletu
    J("dalSheet()"); time.sleep(.6); i = json.loads(J("A.dalInfo()")); ok('dalkove ovladani bezi', i['on'] == 1 and len(i['code']) == 6, f"port {i['port']} adresy {i['a']}"); snap('dalka'); phone += tel()
    q = b.new_context(viewport={'width': 820, 'height': 1180}, locale='cs-CZ').new_page(); q.on('pageerror', lambda e: errs.append('tablet: ' + str(e))); q.goto(f"http://127.0.0.1:{i['port']}/?k=000000" if i['code'] != '000000' else url); ok('spatny kod nepusti', 'const DST' not in q.content()); q.goto(f"http://127.0.0.1:{i['port']}/?k={i['code']}"); time.sleep(1.5); ok('tablet pripojeny', json.loads(J("A.dalInfo()"))['n'] == 1); n0 = J("cur.n"); q.evaluate("step(1)"); time.sleep(.8); ok('tablet meni zvuk', J("cur.n") != n0 and J("cur.n") == q.evaluate("cur.n"), J("cur.n")); q.screenshot(path=f'{OUT}/pc_tablet.png'); ok('tajne prihlaseni na tablet nejde', '"t3"' not in q.content()); q.close(); time.sleep(.5); J("A.dalStop();document.querySelector('#bs').classList.remove('on')")
    # zavřený server cizím stránkám
    from urllib.request import Request, urlopen; from urllib.error import HTTPError
    base = url.split('/?')[0]; tok = url.split('t=')[1]
    def code(path, h={}, d=None):
        try: return urlopen(Request(base + path, headers=h, data=d), timeout=5).status
        except HTTPError as e: return e.code
    ok('bez klice nic', [code('/'), code('/?t=x'), code('/a/status', {}, b'[]'), code('/ev?t=x'), code('/rec?t=x&u=rec:a.wav')] == [403] * 5); ok('cizi puvod a cizi jmeno', [code('/?t=' + tok, {'Origin': 'https://zlo.cz'}), code('/?t=' + tok, {'Host': 'zlo.cz'}), code('/a/status', {'X-T': tok, 'Origin': 'https://zlo.cz'}, b'[]')] == [403] * 3); ok('soubory mimo appku', [code('/..%2f..%2fetc/passwd'), code('/rec?t=' + tok + '&u=rec:..%2f..%2fx.wav'), code('/nastaveni.json')] == [404] * 3)
    # nastavení přežije nové načtení
    J("save('fav',['zkouska'])"); time.sleep(.7); g.reload(); time.sleep(1); ok('nastaveni zustava', J("fav.has('zkouska')")); ok('po nacteni se zvuk nezastavil', st()['on'] == 1)
    for w, h in ((1920, 1000), (900, 640), (480, 720)): g.set_viewport_size({'width': w, 'height': h}); J("page('rig')"); time.sleep(.4); snap(f'sirka_{w}'); ok(f'nic nepreteka {w}', J("document.documentElement.scrollWidth<=innerWidth+1"))
    J("stop()"); ok('zastaveni', wait("!on")); ok('zadne chyby stranky', not errs, str(errs[:4])); OKT = ('Držák telefonu', 'Kup, až když', 'Napájí kartu', 'Připojí hub', 'Seznam je pro', 'Telefon Poco', 'Telefon nebo tablet', 'Tablet nebo telefon', 'USB-C hub', 'Z telefonu do karty', 'Zvuková karta mezi', 'Zálohu ulož třeba', 'Čtyři tlačítka', 'Ovládat z tabletu', 'Vom Tablet'); phone = sorted(x for x in set(phone) if not x.startswith(OKT)); ok('texty nemluvi o telefonu', not phone, f'{len(phone)}: ' + ' | '.join(phone[:40])); b.close()
if proc: ok('program porad bezi', proc.poll() is None); proc.kill()
print('chyb', len(bad), bad); sys.exit(1 if bad else 0)
