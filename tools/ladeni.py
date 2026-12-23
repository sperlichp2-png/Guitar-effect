# Dorovná presety: barva zkreslených zvuků podle skutečných aparátů snímaných mikrofonem, hlasitost všech na stejnou úroveň.
#   python3 tools/ladeni.py /tmp/render
import json,subprocess,sys,numpy as np,os
from scipy.optimize import minimize
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)),'..')); R=sys.argv[1]; J='app/src/main/assets/urovne.json'; T=-20.
B=[60,120,250,500,1000,2000,4000,6000,10000]; REF=np.array([-13,-6,-7.5,-9,-10,-7.5,-13.5,-28]); fc=np.sqrt(np.array(B[:-1])*np.array(B[1:])); W=np.array([.7,1,1,1,1,1,.9,.2])
H=lambda f,b:np.abs(sum(c*np.exp(-2j*np.pi*f/48000*i) for i,c in enumerate(b[0]))/sum(c*np.exp(-2j*np.pi*f/48000*i) for i,c in enumerate(b[1])))
def pk(f0,q,g): A=10**(g/40);w=2*np.pi*f0/48000;a=np.sin(w)/2/q;c=np.cos(w);return [1+a*A,-2*c,1-a*A],[1+a/A,-2*c,1-a/A]
def sh(f0,g): A=10**(g/40);w=2*np.pi*f0/48000;c=np.cos(w);s=2*A**.5*np.sin(w)/2*2**.5;return [A*((A+1)+(A-1)*c+s),-2*A*((A-1)+(A+1)*c),A*((A+1)+(A-1)*c-s)],[(A+1)-(A-1)*c+s,2*((A-1)-(A+1)*c),(A+1)-(A-1)*c-s]
dbs=lambda k:sum(20*np.log10(H(fc,b)) for b in (pk(110,.7,k[0]*24),pk(650,.7,k[1]*24),pk(2600,.8,k[2]*24),sh(4500,k[3]*24)))
def spec(id,d):
    x=np.fromfile(f'{d}/{id}.f32',np.float32).reshape(-1,2).mean(1)[:-48000];S=np.abs(np.fft.rfft(x*np.hanning(len(x))))**2;fr=np.fft.rfftfreq(len(x),1/48000);e=np.array([S[(fr>=l)&(fr<h)].sum() for l,h in zip(B,B[1:])]);return 10*np.log10(e/e.sum()+1e-9)
def render(txt,out): open('/tmp/p.txt','w').write(txt);return {l.split()[0]:list(map(float,l.split()[1:])) for l in subprocess.check_output([R,'/tmp/p.txt']+([out] if out else []),text=True).splitlines()}
LEAD=('solo','behy','hammer','slide','lunar','celestial','john','mayer','cream','brit','stroke','honky','pluck','smooth','jazz')
node=lambda c:subprocess.check_output(['node','-e',c],text=True)
if __name__=='__main__':
    cat={x['id']:x for x in json.load(open('app/src/main/assets/katalog.json'))}; json.dump({},open(J,'w'))
    F=json.loads(node("console.log(JSON.stringify(require('./app/src/main/assets/presets.js').F))")); lad={}
    # 1. barva: zvuk bez korektoru, bez efektů, ve srovnání s měřením. Koriguje se na 70 %, aby zůstal charakter.
    todo=[];txt=''
    for p in F:
        a=[b for b in p['r'] if b['t'] in('amp','dual')]
        if not a or cat[a[0]['a']]['d']<5 and not any(b['t'] in('drv','cap') for b in p['r']): continue
        if p['id'].startswith('e-'): continue
        r=[json.loads(json.dumps(b)) for b in p['r'] if b['t'] in('drv','cap','amp','dual','cab','eq','gate')]
        for b in r:
            if b['t'] in('amp','dual'): b['v'][1:5]=[.5]*4
            if b['t']=='dual': b['v'][9]=0
        todo.append(p['id']); txt+=node(f"const f=require('./app/src/main/assets/fx.js');console.log('#{p['id']} {'power' if p['di'] in LEAD else p['di']}\\n'+f.rigText({json.dumps(r)},0)+'\\n')")
    render(txt,'/tmp/lad')
    for id in todo:
        m=spec(id,'/tmp/lad')
        def cost(k): y=m+dbs(k);y=y-10*np.log10((10**(y/10)).sum());return (W*(y-REF)**2).sum()+500*(np.array(k)**2).sum()
        k=minimize(cost,[0]*4,bounds=[(-.34,.34)]*4).x; e=lambda q:np.sqrt((W*(q-REF)**2).sum()/W.sum()); y=m+dbs(k*.7);y-=10*np.log10((10**(y/10)).sum()); lad[id]={'e':[round(float(v*.7),3) for v in k]}; print(f'{id:16} {e(m):.1f} -> {e(y):.1f} dB',lad[id]['e'])
    json.dump(lad,open(J,'w'))
    # 2. hlasitost
    r=render(subprocess.check_output(['node','tools/presety.js','bez'],text=True),None)
    for id,v in r.items(): lad.setdefault(id,{})['l']=round(T-v[0],1)
    json.dump(lad,open(J,'w'),separators=(',',':')); r=render(subprocess.check_output(['node','tools/presety.js','vse'],text=True),'/tmp/out')
    print('hlasitost',min(v[0] for v in r.values()),max(v[0] for v in r.values()),'| zatez max %.1f %%'%max(v[2] for v in r.values()),'| sum po dohrani max %.0e'%max(v[3] for v in r.values()),'| chyby',sum(v[4] for v in r.values())); print('nejvyssi spicky',sorted([(v[1],k) for k,v in r.items()])[-6:])
