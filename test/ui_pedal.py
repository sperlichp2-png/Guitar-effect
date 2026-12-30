#!/usr/bin/env python3
"""Dílna na vlastní pedál a nástroje proti skutečnému jádru: ui_pedal.py /tmp/pc/studio [složka na snímky]"""
import atexit, glob, json, os, subprocess, sys, tempfile, time
from playwright.sync_api import sync_playwright
PRG = sys.argv[1]; OUT = sys.argv[2] if len(sys.argv) > 2 else '/tmp/snimky'; os.makedirs(OUT, exist_ok=True); bad = []
def ok(n, c, d=''):
    if not c: bad.append(n)
    print(('v poradku  ' if c else 'CHYBA      ') + n, d if not c or d else '', flush=True)
pr = subprocess.Popen([PRG], env=dict(os.environ, STUDIO_DATA=tempfile.mkdtemp(), STUDIO_ZDROJE=os.path.join(os.path.dirname(PRG), 'zdroje.bin')), stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True); atexit.register(pr.kill); url = pr.stdout.readline().strip()
exe = next(iter(sorted(glob.glob('/opt/pw-browsers/chromium-*/chrome-linux*/chrome') + glob.glob(os.path.expanduser('~/.cache/ms-playwright/chromium-*/chrome-linux*/chrome')))), None)
with sync_playwright() as p:
    b = p.chromium.launch(executable_path=exe, args=['--no-sandbox']); g = b.new_page(viewport={'width': 412, 'height': 915}, locale='cs-CZ'); g.set_default_timeout(6000); errs = []; g.on('pageerror', lambda e: errs.append(str(e))); J = g.evaluate; st = lambda: json.loads(J('A.status()'))
    snap = lambda n: g.screenshot(path=f'{OUT}/ped_{n}.png'); W = lambda t=.3: time.sleep(t); tx = lambda s: g.get_by_text(s, exact=True).first
    g.goto(url); W(1); J("document.querySelector('#wel').classList.remove('on');save('seen',1);page('rig');pick('edge');view('board');setSrc('auto');start()"); W(1.5)
    n0 = J('cur.r.length'); J('palette()'); W(); snap('nabidka'); tx('Postavit vlastní pedál').click(); W(); snap('sablony'); ok('sablony', J("document.querySelectorAll('#bs .op').length") == 6)
    g.get_by_text('Nebeské echo').click(); W(.5); snap('dilna'); ok('dilna otevrena a pedal v retezci', J("document.querySelector('#stv').classList.contains('on')&&cur.r.length") == n0 + 1)
    t = J("cur.r[sel].t"); ok('jadro dostalo jednotlive efekty', J("rigText(cur.r,0).split('\\n').length-1") == n0 + 3 and 'my:' not in J("rigText(cur.r,0)"))
    J("document.querySelectorAll('#stv .stf .stt')[1].click()"); W(); snap('efekt'); k0 = J("wks.d.kn.length"); J("document.querySelectorAll('#stv .stf.on .sta')[5].click()"); W(); ok('hvezdicka prida knoflik', J("wks.d.kn.length") == k0 + 1, J("wks.d.kn.map(k=>k.n).join(', ')")); J("document.querySelectorAll('#stv .stf.on .sta')[5].click()"); ok('hvezdicka ho zase odebere', J("wks.d.kn.length") == k0)
    J("shopSet(d=>{d.kn[1].m.push(...d.kn[2].m);d.kn.splice(2,1)})"); ok('spojeny knoflik ovlada dve veci', J("(()=>{const b=wks.b,i=1;b.v[i]=1;const x=inner(b);return x[1].v[1]===1&&x[1].v[2]===1})()"))
    g.locator('#stv').get_by_text('Přidat efekt', exact=True).click(); W(); g.locator('#pal .pr', has_text='Phaser').first.click(); W(); ok('pridany efekt', J("wks.d.fx.at(-1).t") == 'pha'); J("shopSet(d=>{const[x]=d.fx.splice(3,1);d.fx.splice(0,0,x);for(const k of d.kn)for(const m of k.m)m[0]=(m[0]+1)%4})"); ok('presun drzi knofliky', J("wks.d.kn.every(k=>FX[wks.d.fx[k.m[0][0]].t].p[k.m[0][1]])&&wks.d.fx[wks.d.kn[0].m[0][0]].t") == 'dly')
    J("document.querySelector('#stv .stp .as').click()"); g.fill('#dlg input', 'Hvězdný prach'); g.click('#dy'); W(); J("document.querySelectorAll('#stv .sws button')[5].click()"); W(); J("document.querySelector('#stv .bd').scrollTop=9e9"); W(); snap('knofliky'); g.locator('#stv').get_by_text('Uložit pedál', exact=True).click(); W(.6); snap('retezec'); ok('ulozeno', J("ped.length===1&&ped[0].n==='Hvězdný prach'&&FX[cur.r.find(b=>FX[b.t].box).t].n") == 'Hvězdný prach'); ok('hraje', st()['on'] == 1 and st()['out'] > .005, st()['out'])
    J("write(null,'S pedálem')"); W(); u = J("JSON.stringify(user.at(-1).r)"); J("pick('may')"); W(.2); J("pick(user.at(-1).id)"); W(.3); ok('zvuk s pedalem se nacte', J("cur.r.some(b=>FX[b.t].box)"))
    v = J("(()=>{const i=cur.r.findIndex(b=>FX[b.t].box),b=cur.r[i];sel=i;b.v[0]=600;param(b,0);commit();write(user.at(-1),'S pedálem');pedOpen(FX[b.t].box,i,0);return b.v[0]})()"); W(); J("shopSet(d=>d.kn.push({id:'novy',n:'Nový',m:[[0,0,0]]}))"); J("shopSave()"); W(); ok('uprava pedalu nechala polohu knofliku i ve zvuku', J("cur.r.find(b=>FX[b.t].box).v[0]") == 600 and J("user.at(-1).r.find(b=>FX[b.t].box).v[0]") == 600 and J("user.at(-1).r.find(b=>FX[b.t].box).v.length===ped[0].kn.length&&user.at(-1).sc.filter(Boolean).every(s=>s.r.find(q=>q.id===user.at(-1).r.find(b=>FX[b.t].box).id).v.length===ped[0].kn.length)"))
    J("undo(-1)"); W(.2); ok('krok zpet po uprave pedalu sedi', J("cur.r.every(b=>b.v.length===FX[b.t].p.length&&b.v.every(Number.isFinite))")); J("undo(1)"); W(.2)
    J("sceneTest=0;pedOpen(ped[0],cur.r.findIndex(b=>FX[b.t].box),0);shopSet(d=>{d.fx=[d.fx[0]];d.kn=[]});shopQuit()"); W(); ok('zrusit vrati puvodni podobu', J("ped[0].fx.length===4&&FX['my:'+ped[0].id].p.length===ped[0].kn.length&&cur.r.find(b=>FX[b.t].box).v.length===ped[0].kn.length"))
    z = J("JSON.stringify(packUser(user,1))"); g.reload(); W(1.2); ok('po novem spusteni pedal zustal', J("ped.length===1&&Object.keys(FX).filter(t=>FX[t].box).length") == 1 and J("cur.r.some(b=>FX[b.t].box)"))
    J("(z)=>{ped=[];user=[];save('ped',ped);save('user',user);for(const t in FX)if(FX[t].box)delete FX[t];importJson(z)}", z); W(); ok('zaloha obnovi pedal i zvuk', J("ped.length===1&&user.length===1&&user[0].r.some(b=>FX[b.t].box)")); J("(z)=>{const o=JSON.parse(z);o.pedaly[0].c='#112233';importJson(JSON.stringify(o))}", z); ok('jiny pedal stejneho cisla se neprepise', J("ped.length===2&&ped[0].id!==ped[1].id&&user[1].r.some(b=>b.t==='my:'+ped[1].id)"))
    for x in ('{"studio":1,"zvuky":[],"pedaly":[{"id":"<img>","fx":[{"t":"constructor","v":[]}],"kn":[]},{"fx":[{"t":"dly","v":["x",null,9e9]}],"kn":[{"n":"<b>x","m":[[0,0],[9,9]]}]}]}',): J("(z)=>importJson(z)", x)
    ok('nesmysly ze souboru se osekaji', J("ped.length===3&&ped[2].fx[0].v.every(Number.isFinite)&&ped[2].kn[0].m.length===1"))
    J("pick(user[0].id)"); W(); r0 = J("rigText(cur.r,0).split('\\n').map(l=>l.split('|').slice(1).join('|')).join('\\n')"); J("pedDel(ped[0].id)"); W(); snap('smazat'); J("[...document.querySelectorAll('#bs .op')][0].click()"); W(); ok('smazany pedal se ve zvuku rozlozi a zni stejne', J("!cur.r.some(b=>FX[b.t].box)&&!user[0].r.some(b=>FX[b.t].box)") and J("rigText(cur.r,0).split('\\n').map(l=>l.split('|').slice(1).join('|')).join('\\n')") == r0)
    # nástroje
    for i in ('n-hammond', 'n-housle', 'n-klavir', 'n-kytara-smycce', 'hetfield-cisty', 'edge-ulice'):
        J(f"pick('{i}')"); W(2); s = st(); ok(f'zvuk {i}', s['out'] > .01, f"{s['out']:.3f} zatez {s['cpu']:.2f}")
        if i == 'n-hammond': J("view('board');sel=0;draw()"); W(); snap('nastroj')
    J("scene&&0") if J("typeof scene!=='undefined'") else None
    J("palette();document.querySelector('[data-g=\"Hudební nástroje\"]').scrollIntoView()"); W(); snap('nastroje'); ok('18 nastroju v nabidce', J("document.querySelectorAll('#pal .pr').length>40&&INS.every(n=>document.querySelector('#pal .bd').textContent.includes(n))")); J("document.querySelector('#pal').classList.remove('on')")
    ok('nic nepreteka', J("document.documentElement.scrollWidth<=innerWidth+1")); ok('bez chyb stranky', not errs, str(errs[:3])); b.close()
pr.kill(); print('chyb', len(bad), bad); sys.exit(1 if bad else 0)
