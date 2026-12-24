# Pustí každé video z katalogu v oficiálním přehrávači pod adresou appky a zapíše, jestli hraje. Spouští se na GitHubu (větev videa).
import json,subprocess,sys,time
from playwright.sync_api import sync_playwright
R='app/src/main/assets/'
ids=json.loads(subprocess.run(['node','-e',"const {SOLA,JAMY}=require('./"+R+"podklady.js');console.log(JSON.stringify([...SOLA.flatMap(s=>s[8].map(v=>[v[1],s[0]+' – '+s[1]+' – '+v[0]])),...JAMY.map(j=>[j[4],j[6]+' – '+j[0]])]))"],capture_output=True,text=True).stdout)
ids=[['M7lc1UVf-VE','KONTROLA: ukázkové video z dokumentace YouTube']]+ids
html=open(R+'yt.html').read();ok=0
with sync_playwright() as p:
    b=p.chromium.launch(channel='chrome',headless=False,args=['--autoplay-policy=no-user-gesture-required','--mute-audio']);c=b.new_context(viewport={'width':400,'height':225})
    for i,n in ids:
        g=c.new_page();ev=[];g.expose_function('Yev',lambda j:ev.append(json.loads(j)));g.add_init_script("window.Y={ev:j=>window.Yev&&Yev(j)}");g.route('https://cz.sperlich.kytara/',lambda r,q,i=i:r.fulfill(status=200,content_type='text/html',body=html.replace('@ID@',i)))
        g.goto('https://cz.sperlich.kytara/');t=time.time();s=''
        while time.time()-t<18:
            g.wait_for_timeout(300);e=[x['e'] for x in ev if x.get('e')];pl=[x for x in ev if x.get('s')==1 and x.get('t',0)>.6]
            if e:
                s=f'CHYBA {e[0]}';g.wait_for_timeout(700)
                try: s+=' „'+' '.join(f.inner_text('body')[:200].replace('\n',' ') for f in g.frames[1:2])+'“'
                except Exception: pass
                break
            if pl: s=f"HRAJE {round(pl[-1]['d'])} s";ok+=1;break
        if not s:
            s='NEHRAJE stav '+str(ev[-1].get('s') if ev else 'nic')
            try: s+=' '+' '.join(f.inner_text('body')[:160].replace('\n',' ') for f in g.frames[1:2])
            except Exception as x: s+=' ?'
        print(i,s,n,sep='|',flush=True);g.close()
        if i=='M7lc1UVf-VE' and s.startswith('CHYBA'): print('Ani kontrolní video nehraje, YouTube tenhle počítač blokuje. O videích to nic neříká.');break
print('hraje',ok,'z',len(ids))
