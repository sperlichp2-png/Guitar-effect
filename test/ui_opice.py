#!/usr/bin/env python3
"""Náhodné klikání po celé appce: ui_opice.py [kroků] [semínko] [šířka výška]. Hlídá chyby stránky, nesmyslná čísla, přetečení a prázdné popisky."""
import sys, json, random
A0 = sys.argv[:]; sys.argv = sys.argv[:1]
s = open(__file__.replace('ui_opice', 'ui')).read(); ns = {'__file__': __file__.replace('ui_opice', 'ui')}; exec(s[:s.index('with SP() as p:')], ns); SP, STUB, CH, R = (ns[k] for k in ('SP', 'STUB', 'CH', 'R'))
N = int(A0[1]) if len(A0) > 1 else 1500; seed = int(A0[2]) if len(A0) > 2 else 1; W = int(A0[3]) if len(A0) > 4 else 393; H = int(A0[4]) if len(A0) > 4 else 800; rnd = random.Random(seed); bad = {}; hist = []
KROK = """([a,b,c])=>{const vis=e=>{const r=e.getBoundingClientRect();if(r.width<2||r.height<2||r.bottom<0||r.top>innerHeight||r.right<0||r.left>innerWidth)return 0;const x=Math.min(innerWidth-1,Math.max(0,r.left+r.width/2)),y=Math.min(innerHeight-1,Math.max(0,r.top+r.height/2)),t=document.elementFromPoint(x,y);return t&&(e===t||e.contains(t)||t.contains(e))};
 const l=[...document.querySelectorAll('button,summary,input,select,.kb,.op')].filter(e=>!e.disabled&&vis(e));if(!l.length){onNative('back','');return'zpet'}const e=l[Math.floor(a*l.length)],n=(e.getAttribute('aria-label')||e.textContent||e.placeholder||e.className||e.tagName).trim().slice(0,40);
 if(e.tagName==='SELECT'){e.selectedIndex=Math.floor(b*e.options.length);e.dispatchEvent(new Event('change',{bubbles:true}));return'vyber '+n}if(e.tagName==='INPUT'){if(e.type==='range'){e.value=+e.min+b*(e.max-e.min);e.dispatchEvent(new Event('input',{bubbles:true}))}else{e.value=['','a','metal','<b>x','99999','ěšč ’'][Math.floor(b*6)];e.dispatchEvent(new Event('input',{bubbles:true}));if(c>.5)e.dispatchEvent(new KeyboardEvent('keydown',{key:'Enter',bubbles:true}))}return'text '+n}
 e.click();return n}"""
KONTROLA = """()=>{const o=[];if(document.documentElement.scrollWidth>innerWidth+1)o.push('preteceni '+document.documentElement.scrollWidth);const t=document.body.innerText;for(const w of ['undefined','NaN','[object','null'])if(t.includes(w))o.push('text '+w+': '+(t.split('\\n').find(x=>x.includes(w))||'').slice(0,80));for(const b of cur.r){if(!FX[b.t])o.push('typ '+b.t);else if(b.v.length!==FX[b.t].p.length||!b.v.every(Number.isFinite))o.push('hodnoty '+b.t)}
 for(const e of document.querySelectorAll('button')){if(!e.textContent.trim()&&!e.getAttribute('aria-label')&&!e.title&&e.offsetParent&&!e.disabled)o.push('bez popisku '+e.className+'/'+e.parentNode.className)}if($$('.sh.on').length>3)o.push('listu '+$$('.sh.on').length);return o}"""
with SP() as p:
    b = p.chromium.launch(executable_path=CH, args=['--no-sandbox']); g = b.new_page(viewport={'width': W, 'height': H}, has_touch=True); er = []
    g.on('pageerror', lambda e: er.append(str(e) + ' | ' + (e.stack or '')[:200])); g.on('dialog', lambda d: d.dismiss()); URL = __import__('os').environ.get('ADRESA')   # skutečné jádro pro PC místo napodobeniny
    if not URL: g.add_init_script(STUB)
    g.goto(URL or 'file://' + R + 'index.html')
    for k in range(N):
        try: n = g.evaluate(KROK, [rnd.random(), rnd.random(), rnd.random()])
        except Exception as e: n = 'vyjimka ' + str(e)[:160]
        hist.append(n)
        if k % 7 == 3: g.evaluate("([a])=>{if(typeof ST==='undefined')return;ST.in=a;ST.out=a*.8;ST.c1=a;typeof tick==='function'&&tick()}", [rnd.random()])
        if k % 60 == 59: g.evaluate("()=>{const e=[...document.querySelectorAll('nav button')];e.length&&e[Math.floor(Math.random()*e.length)].click();const m=document.querySelector('main');m&&(m.scrollTop=Math.random()*m.scrollHeight);for(const s of document.querySelectorAll('.sh.on .bd,.bb'))s.scrollTop=Math.random()*s.scrollHeight}")
        if k % 2 == 0: g.evaluate("()=>{typeof tick==='function'&&tick()}")
        for x in g.evaluate(KONTROLA) if k % 2 == 0 else []: bad.setdefault(x, (k, hist[-4:]))
        for x in er: bad.setdefault('CHYBA ' + x, (k, hist[-5:]))
        er.clear()
        if k % 400 == 399: g.reload()
print('kroku', N, 'ruznych tlacitek', len(set(hist)), 'nalezu', len(bad))
for x, v in list(bad.items())[:25]: print('-', x[:330], v)
sys.exit(1 if bad else 0)
