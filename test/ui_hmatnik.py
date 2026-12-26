# Kurz Tóny na krku: správnost všech souvislostí, průchod všemi kroky, paměť, chyby, odpověď kytarou. Spouští se z ui_skola.py.
E_=[64,59,55,50,45,40]
LK=J("(()=>{const o=[];for(let s=1;s<=6;s++)for(let f=0;f<=21;f++)o.push([s,f,krLinks(s,f),krBest(s,f,2,99),krBest(s,f,1,2)]);return o})()")
for s_,f_,L_,B_,B1 in LK:
    m_=E_[s_-1]+f_;assert B_ and B1,(s_,f_)
    for l in L_:
        n_=E_[l['s']-1]+l['f'];k_=l['k'];d_=m_-n_
        assert 0<=l['f']<=21 and l['t'] and 'undefined' not in l['t'],l
        assert {'okt':d_==12,'okt3':d_==12,'uni':d_==0,'kraj':d_==24,'dva':d_==12,'nic':d_==0,'ved':abs(d_)==1,'ved2':abs(d_)==2}[k_],(s_,f_,l)
        if k_ in('okt','okt3','uni'): # věta musí sedět s mířením po strunách a pražcích
            sl={'dvě':2,'tři':3,'dva':2,'pět':5,'čtyři':4};t_=l['t'];w_=t_.split('Odtud o ')[-1].split() if 'Odtud' in t_ else None
            if k_=='okt': assert sl[w_[0]]==l['s']-s_ and sl[t_.split(' a o ')[1].split()[0]]==f_-l['f'],l
            elif k_=='okt3': assert l['s']-s_==3 and l['f']-f_==2
            else: assert l['s']-s_==1 and sl[t_.split('je to ')[1].split()[0]]==l['f']-f_,l
# obrázky výkladu: šipky spojují stejné jméno, nebo pojmenované tóny na jedné struně
for i_,sl_ in enumerate(J("KRK.map(k=>k.sl.map(([t,f])=>({t,...f()})))")):
    for q_ in sl_:
        for a_ in q_.get('arr',[]): assert a_['s']==a_['S'] or (E_[a_['s']-1]+a_['f']-E_[a_['S']-1]-a_['F'])%12==0,(i_,a_)
assert J("[1,2,3,4,5,6,7,8,9,10].every(i=>krQs(i,12).length===12)")
J("skV=[];KM={ok:{},b:{},e:{},snd:1,ses:0};krHome()");sh('t4');assert 'Začít: Sedm jmen' in g.inner_text('#les .btn.pri')
# odpověď na otázku podle toho, co je na obrazovce
TAP="""([s,f])=>{const v=document.querySelector('#les .krk svg'),r=v.getBoundingClientRect(),W=skW(),a=[...document.querySelectorAll('#les .krk .ct')].some(x=>x.textContent==='15')?11:0,n=a?10:12,op=a?0:1,cw=(W-20)/(n+op),x=20+(f-a-(op?-.5:.5))*cw,y=33/2+3+(s-1)*33,k=r.width/W,p=(t)=>v.dispatchEvent(new PointerEvent(t,{clientX:r.left+x*k,clientY:r.top+y*k,pointerId:1,bubbles:true}));p('pointerdown');p('pointerup')}"""
NM_=['C','C♯/D♭','D','D♯/E♭','E','F','F♯/G♭','G','G♯/A♭','A','A♯/B','H'];SX={'e':1,'H':2,'G':3,'D':4,'A':5,'E':6};import re as _re
def odpoved(dobre=True):
    t=g.inner_text('#les .goal2');P_=lambda x:NM_.index(x)
    def klik(x): g.locator('#les .kx button',has_text=_re.compile('^'+_re.escape(x)+'$')).click()
    def misto(st,p,fmin=0): return next(f for f in range(fmin,22) if (E_[st-1]+f)%12==p)
    if t.startswith('O kolik'): a,b_=_re.search(r'je (\S+) než (\S+)\?',t).groups();d=(P_(a)-P_(b_))%12;klik('O jeden' if (d==1)==dobre else 'O dva')
    elif t.startswith('Co '): x=_re.search(r'(\S+)\?$',t).group(1);d=1 if 'hned' in t else 2;klik(NM_[(P_(x)+d+(0 if dobre else 2 if (P_(x)+d+2)%12 in(0,2,4,5,7,9,11) else 1))%12])
    elif t.startswith('Jak se'):
        s_,f_=J("(()=>{const q=document.querySelector('#les .kd.q circle'),W=skW(),a=[...document.querySelectorAll('#les .krk .ct')].some(x=>x.textContent==='15')?11:0,n=a?10:12,op=a?0:1,cw=(W-20)/(n+op);return[Math.round((q.getAttribute('cy')-25/2-3)/25)+1,Math.floor((q.getAttribute('cx')-20)/cw)+a+1-op]})()");p=(E_[s_-1]+f_)%12;klik(NM_[p] if dobre else ('C' if p!=0 else 'D'))
    elif t.startswith('Najdi všechna'):
        p=P_(_re.search(r'všechna (\S+),',t).group(1))
        for st in range(1,7): J(TAP,[st,misto(st,p)])
    else:
        st=SX[_re.search(r'na struně (\S+?)(\.|\?| zní)',t).group(1)]
        if t.startswith('Kde na'):
            s_,f_=J("(()=>{const q=document.querySelector('#les .kd circle'),W=skW(),cw=(W-20)/13;return[Math.round((q.getAttribute('cy')-33/2-3)/33)+1,Math.floor((q.getAttribute('cx')-20)/cw)]})()");f=E_[s_-1]+f_-E_[st-1]
        else: f=misto(st,P_(_re.search(r'(?:Kde je|Najdi) (\S+) na',t).group(1)),12 if J("[...document.querySelectorAll('#les .krk .ct')].some(x=>x.textContent==='15')") else 0)
        J(TAP,[st,f if dobre else f+1 if f<12 or f in range(12,21) and f!=12 else f-1])
def kolo(spatne=()):
    n_=0
    for _ in range(80):
        if g.locator('#les .kr .big').count(): return n_
        t0=g.inner_text('#les .goal2');b0=J("document.querySelector('#les .kpb i').style.width");odpoved(n_ not in spatne);ok_=g.locator('#les .okk').count()>0
        assert ok_==(n_ not in spatne),(n_,t0,g.inner_text('#les .pm0'))
        n_+=1
        if ok_: g.wait_for_function("w=>document.querySelector('#les .kr .big')||document.querySelector('#les .kpb i').style.width!==w",arg=b0,timeout=4000)
        else: assert g.locator('#les .pm0 p').count()>=1;sh('t4b') if n_==1 else 0;g.locator('#les .pm0 .btn').click()
    raise AssertionError('kolo neskončilo')
for i_ in range(1,11):
    J(f"skV=[];krStep({i_})");k_=J(f"KRK[{i_-1}].sl.length")
    for _ in range(k_-1): g.locator('#les .btn.pri').click()
    assert g.inner_text('#les .btn.pri')=='Vyzkoušet';g.locator('#les .btn.pri').click();kolo((0,) if i_ in(2,6) else ());assert J(f"KM.ok[{i_}]")==1,(i_,g.inner_text('#les .bd'))
    if i_==6: sh('t5')
# neúspěšná zkouška krok nesplní, trénink se vrací k chybám, paměť posouvá termíny
J("skV=[];delete KM.ok[10];krRun(10,12)");kolo((0,1,3,4));assert J("KM.ok[10]")is None and 'Projdi si znovu výklad' in g.inner_text('#les .bd')
J("skV=[];KM.ok[10]=1;krRun(0,20)");assert kolo((0,2))==22
J("KM.b['3.5']=[0,0,0,0];for(let i=0;i<3;i++)krMark(3,5,true,1000)");assert J("KM.b['3.5'].slice(0,2)")==[2,J('day()')+3]
J("KM.b['3.5'][1]=day();krMark(3,5,true,1000)");assert J("KM.b['3.5'][0]")==3;J("krMark(3,5,true,1000,1)");assert J("KM.b['3.5']")[0:2]==[3,J('day()')+1];J("krMark(3,5,false,1000)");assert J("KM.b['3.5']")[0:2]==[1,J('day()')]
# druh chyby: struna H o pražec vedle po oktávě
J("KM.e={};for(let i=0;i<4;i++)krWhy({k:'oct',s:2,f:8,p:7},[2,7])");assert J('krTop()')=='strh';J("skV=[];krHome()");assert 'Struna H tě mate' in g.inner_text('#les .ktp');sh('t6')
# kytara: správný tón projde, jiný poradí směr, tón z minula se nepočítá
J("skV=[];src='live';KM.e={}");assert J('guitar()');J("window.HZ=0;const q0=krQs;krRun(2,12)");g.wait_for_timeout(100)
t_=g.inner_text('#les .goal2')
for _ in range(11):
    if _re.match(r'Kde je (?!E)',g.inner_text('#les .goal2')): break
    odpoved();g.wait_for_timeout(1200)
m_=_re.search(r'Kde je (\S+) na struně (\S+)\?',g.inner_text('#les .goal2'));st=SX[m_.group(2)];f_=next(f for f in range(13) if (E_[st-1]+f)%12==NM_.index(m_.group(1)));hz=lambda m:440*2**((m-69)/12);b0=J("document.querySelector('#les .kpb i').style.width")
J(f"window.HZ={hz(E_[st-1]+f_+3)}");g.wait_for_timeout(700);assert 'Zkus níž' in g.inner_text('#les .ksb'),g.inner_text('#les .bd');J(f"window.HZ={hz(E_[st-1]+f_)}");g.wait_for_timeout(500);assert g.locator('#les .okk').count()==1;J("window.HZ=0")
J("skV=[];krFree()");J(TAP,[2,1]);assert 'C, struna H, pražec 1' in g.inner_text('#les .goal2') and 'akordu C' in g.inner_text('#les .bd');sh('t7');J("src='auto';skT&&skT.off&&skT.off()")
