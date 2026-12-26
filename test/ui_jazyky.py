# Projde appku anglicky a německy: hledá nepřeložené texty, přetečení a chyby. python3 test/ui_jazyky.py [en|de] [kroky náhodného klikání] [šířka]
import os,sys,json,random
D=os.path.dirname(os.path.abspath(__file__));src=open(D+'/ui.py').read();i=src.index("with SP()");exec(src[:i].replace('__file__',repr(D+'/ui.py')))
LG=sys.argv[1] if len(sys.argv)>1 else 'en';N_=int(sys.argv[2]) if len(sys.argv)>2 else 600;W=int(sys.argv[3]) if len(sys.argv)>3 else 360;SN=os.environ.get('FOTKY')
# texty, které v tabulce nejsou schválně: názvy aparátů, zařízení, vlastní vstupy testu
KAT=A['katalog.json']+A['irs.json']
with SP() as p:
    b=p.chromium.launch(executable_path=CH,args=['--no-sandbox']);g=b.new_page(viewport={'width':W,'height':760},device_scale_factor=1.5,has_touch=True);er=[]
    g.on('pageerror',lambda e:er.append(str(e)));g.add_init_script(f"window.LG='\"{LG}\"';window.MISS={{}};window.TMISS=s=>{{MISS[s]=(MISS[s]||0)+1}};"+STUB);g.goto('file://'+R+'index.html');J=g.evaluate;w=lambda n=60:g.wait_for_timeout(n)
    if er: print('NAČTENÍ',er)
    assert J('LNG')==LG and J('document.documentElement.lang')==LG
    PR="""()=>{const r=[],W=innerWidth;if(document.documentElement.scrollWidth>W+1)r.push('stránka je širší');for(const e of document.querySelectorAll('button,p,b,small,h2,h3,span,label,summary,td,th')){const q=e.getBoundingClientRect();if(q.width<2||q.height<2||q.bottom<0||q.top>innerHeight)continue;const c=getComputedStyle(e);if(c.visibility==='hidden'||e.closest('.chips,.tabs,svg,#stage .bg'))continue;if(e.scrollWidth>e.clientWidth+2&&e.clientWidth>0&&c.overflowX==='hidden'&&e.children.length===0)r.push('uříznuto: '+e.textContent.slice(0,60)+' ['+(e.className||e.tagName)+']');if(e.children.length===0&&q.right>W+2&&!e.closest('[style*=overflow],.row,.sc,.hs'))r.push('mimo: '+e.textContent.slice(0,60)+' ['+(e.className||e.tagName)+' '+(e.parentElement.className||e.parentElement.id)+']')}return r}"""
    pre={}
    def chk(n):
        w()
        for x in J(PR): pre.setdefault(x,n)
        if SN: g.screenshot(path=f'{O}/uj{LG}-{n}.png')
    chk('uvitani');g.click('#w-demo');w(300);chk('seznam')
    for q in J("QF.map(x=>x[1])"): J("q=>{qf=q;quick()}",q);w(20)
    J("qf='all';quick();view('board')");chk('pedaly')
    for i in J('F.map(p=>p.id)'):
        J("i=>{dirty=false;pick(i)}",i)
        for k in range(J('cur.r.length')): J('k=>{sel=k;draw()}',k)
        w(5)
    J("dirty=false;pick('may')")
    for t in J('Object.keys(FX)'): J("t=>{cur.r=cur.r.filter(b=>b.t==='amp'||b.t==='cab');putIn(blk(t),1);sel=cur.r.findIndex(b=>b.t===t);draw()}",t);w(15);chk('fx-'+t)
    J("dirty=false;pick('zakk');view('board');palette()");chk('paleta');J("onNative('back','')")
    J("fxSet('dly',.3);commit();view('list')");w();chk('uprava')
    J("page('lib')")
    for t in ('amp','pedal','ir','get'): J("t=>{lt=t;lg='rec';library()}",t);chk('vybava-'+t)
    for t in ('amp','pedal','ir'):
        n=J("t=>{lt=t;lg='rec';library();return document.querySelectorAll('#p-lib .chips button').length}",t)
        for k in range(n):
            J("([t,k])=>{const c=document.querySelectorAll('#p-lib .chips button')[k];c&&c.click()}",[t,k]);w(15)
    J("page('too')")
    for t in ('tun','bck','drum','trk','loop','rec','match'): J("t=>{tl=t;tools()}",t);chk('nastroje-'+t)
    J("tl='bck';tools()")
    for v in ('sola','jam','kapela','moje'):
        J("v=>{const c=[...document.querySelectorAll('#p-too .seg2 button,#p-too .seg button')][['sola','jam','kapela','moje'].indexOf(v)];if(c)c.click()}",v);w(60);chk('podkresy-'+v);J("document.querySelectorAll('#p-too details').forEach(d=>d.open=true)")
        for y in range(0,10): J("y=>document.querySelector('main').scrollTop=y*600",y);chk(f'podkresy-{v}{y}')
    J("page('set')");chk('nastaveni');J("document.querySelectorAll('#p-set details').forEach(d=>d.open=true)");chk('nastaveni-vse')
    for y in range(0,9): J("y=>document.querySelector('main').scrollTop=y*600",y);chk(f'nast{y}')
    J("manual()");w(100);n=J("(()=>{const d=[...document.querySelectorAll('#man details')];d.forEach(x=>{x.open=true;x.dispatchEvent(new Event('toggle'))});return d.length})()");w(300)
    for y in range(0,60): 
        if J("y=>{const e=document.querySelector('#man .bd');e.scrollTop=y*650;return e.scrollTop<y*650-650}",y): break
        chk(f'navod{y}')
    J("shut()");J("page('sko')");w(100);chk('skola');J("SK.from='zac';schoolPage();document.querySelectorAll('#p-sko details').forEach(d=>d.open=true)")
    for y in range(0,20): J("y=>document.querySelector('main').scrollTop=y*600",y);chk(f'skola{y}')
    for f in ('chordTool()','minTool()','bendTool()','krHome()','krFree()','tuneTool()','planSheet()'): J(f);w(60);chk('sk-'+f[:-2]);J("shut()")
    J("for(let i=1;i<=10;i++)KM.ok[i]=1;KM.e={strh:9}");J('krHome()');chk('kr-home');J('skBack()')
    for i in range(1,11):
        for k in range(J(f'KRK[{i-1}].sl.length')): J("([i,k])=>{krStep(i);for(let j=0;j<k;j++)document.querySelector('#les .btn.pri').click()}",[i,k]);w(30);chk(f'kr{i}-{k}');J('skBack()')
        for r in range(3): J(f'krRun({i},12)');w(30);chk(f'krz{i}-{r}');J("[...document.querySelectorAll('#les .btn')].filter(b=>b.textContent&&b.parentElement.className==='row').pop()?.click()");w(30);chk(f'kre{i}-{r}');J('skBack()')
    J('for(let s=1;s<=6;s++)for(let f=0;f<22;f++)for(const l of krLinks(s,f))T(l.t);for(const k in KRE)T(KRE[k][0])')
    J("CHX=Object.keys(CH)");[(J("c=>chordTool([c])",c),w(15)) for c in J('CHX')];J("shut()")
    for l in J("LEK.map(l=>l.id)"):
        J("l=>lesson(l)",l);w(40);J("document.querySelectorAll('#les details').forEach(d=>d.open=true)")
        for y in range(0,12):
            if J("y=>{const e=document.querySelector('#les .bd');e.scrollTop=y*600;return e.scrollTop<y*600-600}",y): break
            chk(f'l-{l}{y}')
        J("shut()")
    J("guide()");chk('pruvodce');J("shut()");J("dalSheet()");chk('dalka');J("shut()");J("page('pod')");chk('podium');J("page('rig')")
    # náhodné klikání
    rnd=random.Random(7);J("window.confirm=()=>true")
    PICK="""()=>{const vis=e=>{const r=e.getBoundingClientRect();if(r.width<4||r.height<4||r.bottom<0||r.top>innerHeight)return false;const x=Math.min(innerWidth-2,Math.max(1,r.left+r.width/2)),y=Math.min(innerHeight-2,Math.max(1,r.top+r.height/2)),t=document.elementFromPoint(x,y);return t&&(e===t||e.contains(t)||t.contains(e))};window.__b=[...document.querySelectorAll('button,summary')].filter(vis);return __b.length}"""
    EV=["onNative('devices','')","ST.sm=0;onNative('band','ok')","onNative('band','')","onNative('track','Pisnicka.mp3')","onNative('noTrack','')","onNative('yt',JSON.stringify({ok:1,n:'x'}))","onNative('yt',JSON.stringify({e:150}))","onNative('yt',JSON.stringify({e:'net'}))","onNative('share','https://youtu.be/btAvJJT9kys')","onNative('nomic','')","onNative('upd',{st:'info',code:99,name:'1.0.99',notes:'- a',size:3e7})","onNative('upd',{st:'get',p:40})","onNative('upd',{st:'ok'})","onNative('upd',{st:'err',m:'GitHub neodpověděl (500). Zkus to za chvíli.'})","onNative('midi',[176,23,127])","onNative('midi',[176,11,90])","HZ=110","HZ=113","HZ=107","HZ=82.4","HZ=0","DV=DV.filter(d=>d.kind!=='usb');onNative('devices','')","ST.live=0","ST.live=1"]
    for n in range(N_):
        r=rnd.random()
        if r<.08: J("onNative('back','')")
        elif r<.14: J("y=>{for(const e of document.querySelectorAll('main,.sh.on .bd,#bs .pn'))e.scrollTop=y*e.scrollHeight}",rnd.random())
        elif r<.22: J(rnd.choice(EV))
        else:
            c=J(PICK)
            if not c: J("onNative('back','')");continue
            J("k=>{const e=__b[k];if(!/lng|Čeština|English|Deutsch/.test(e.textContent))e.click()}",rnd.randrange(c))
        if n%4==0: chk(f'nahodne{n}') if not SN else w(20)
    M=J('MISS');TB={l.split('\t')[0] for l in open(D+'/../tools/jazyky.tsv').read().split('\n') if '\t' not in l};import re;vl=lambda s:s in TB or re.search(r'\(\d+\)$|^[-+−]?[\d.,: ]+(k?Hz|dB|ms|s|BPM|%)$|^https?:|^\(\d+ MB\)$|^MIDI|^Video [\w-]{11}$|^(Čeština|Deutsch|English)$',s) or s in KAT or json.dumps(s,ensure_ascii=False)[1:-1] in KAT
    M=[s for s in M if not vl(s)]
    print(LG,W,'chyby',er[:10]);print('nepřeloženo',len(M));[print('  ',s[:200].replace('\n','⏎')) for s in M];print('přetečení',len(pre));[print('  ',n,'|',x.replace('\n',' ')) for x,n in pre.items()]
