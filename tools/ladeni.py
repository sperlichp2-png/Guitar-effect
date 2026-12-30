# Vyladí presety: každý zkreslený zvuk dostane vlastní barvu podle toho, čím je dotyčný kytarista známý, a všechny stejnou hlasitost.
# CIL jsou odchylky v dB proti průměrné miked kytaře (REF) v osmi pásmech. Společný cíl pro všechny zvuky slévá, proto ho nepoužíváme.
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
CIL={ #        60  120  250  500   1k   2k   4k   6k-10k Hz
 'may':       [-6, -4,  0,  3,  4, -1, -5, -8],'may-echa':[-6,-4, 0, 3, 4, 0, -4, -7],'may-sbor':[-14,-9,0,6,5,-1,-8,-16],
 'may-solo':  [-11,-9, -4,  2,  6,  4, -2, -6],'may-jemne':[-5,-1, 3, 5, 3, -2, -7,-10],'may-riff':[-7,-5,-1, 1, 2, 3, 0,-4],
 'zakk':      [ 2,  2, -1, -3,  1,  4,  2,  0],'zakk-solo':[-2, 0, 1, 2, 3, 1, -2, -3],
 'slash':     [ 0,  2,  4,  1,  0,  0, -2, -4],'slash-solo':[0, 3, 5, 3, 0, -4, -7, -9],
 'nofx':      [-4, -2, -1,  1,  2,  3,  1, -1],'nofx-2':[-2,-1, 0, 2, 2, 1, 0, -1],
 'blink':     [ 5,  4, -1, -5, -2,  1,  3,  1],
 'hendrix':   [-2,  0,  1,  1,  2,  3,  0, -3],'hendrix-vibe':[0, 2, 4, 2, 0, -3, -4, -5],
 'gilmour':   [-1,  2,  4,  2,  1,  0, -4, -8],
 'evh':       [-3, -1,  2,  3,  3,  2, -1, -3],
 'angus':     [-5, -2,  0,  3,  5,  3, -2, -5],
 'page':      [-4, -1,  4,  5,  2, -2, -5, -8],
 'iommi':     [ 1,  4,  5,  2, -2, -4, -7,-10],
 'hetfield':  [ 4,  4, -3, -8, -3,  4,  5,  1],'hammett':[-2, 0, 2, 2, 2, 2, 0, -2],
 'mustaine':  [ 0,  0, -3, -4,  1,  5,  4,  1],
 'dimebag':   [ 3,  2, -5,-10, -4,  4,  7,  6],
 'petrucci':  [-1,  1,  2,  2,  1,  0, -2, -4],
 'satriani':  [-2,  1,  4,  3,  1, -2, -5, -7],
 'vai':       [-3,  0,  1,  3,  3,  2, -1, -3],
 'page-santana':[-3, 1,  5,  6,  2, -4, -8,-11],
 'srv':       [ 2,  3,  1, -1,  0,  2,  0, -3],
 'clapton':   [ 0,  3,  6,  3, -2, -6, -9,-11],
 'king':      [-2,  1,  4,  4,  1, -1, -4, -7],
 'cobain':    [ 3,  4, -1, -4, -1,  3,  3, -1],
 'morello':   [-4,  0,  4,  5,  3, -1, -4, -6],
 'billie':    [-1,  1,  3,  4,  1,  0, -2, -4],
 'ramones':   [-6, -4, -2,  2,  4,  5,  2, -1],
 'offspring': [ 2,  2,  0, -2,  1,  4,  2, -1],
 'rammstein': [ 6,  5, -2, -6, -1,  3,  2, -2],
 'korn':      [ 7,  5, -4, -8, -4,  2,  5,  4],
 'gibbons':   [-2,  1,  5,  4,  1, -2, -5, -7],
 'johnson':   [-4,  1,  5,  5,  1, -4, -8,-11],
 'bellamy':   [ 1,  2, -1,  0,  4,  3,  0, -2],
 'white':     [ 0,  3,  4,  3,  1, -2, -4, -6],
 'buckethead':[-1,  1,  2,  2,  2,  1, -1, -3],
 'scholz':    [-5, -2,  2,  5,  5,  0, -5, -9],
 'malmsteen': [-4, -1,  3,  4,  2, -1, -4, -7],
 's-rock':    [ 0,  1,  1,  0,  1,  1, -1, -3],'s-hardrock':[2, 2, -2, -4, 0, 4, 4, 2],
 's-punk':    [-3, -1,  0,  2,  3,  3,  0, -2],'s-skate':[-1, 1, 0, -1, 2, 3, 2, 0],
 's-metal':   [ 4,  3, -2, -5,  0,  4,  2, -1],'s-djent':[-3, 2, 0, 1, 4, 5, 1, -4],
 's-thrash':  [ 2,  2, -5, -8, -2,  6,  6,  3],'s-death':[4, 5, 1, -3, 4, 6, -1, -7],
 's-doom':    [ 6,  7,  4, -2, -4, -7,-10,-12],'s-grunge':[2, 4, 3, 0, -1, 0, -2, -5],
 's-lead':    [-2,  0,  3,  3,  2,  0, -3, -5],'s-fusion':[-2, 2, 5, 4, 0, -4, -7,-10],
 's-garage':  [-3, -2,  1,  4,  4,  1, -3, -6],'s-rocknroll':[-2, 0, 1, 1, 2, 2, 0, -3],
}
# další zvuky téhož hráče dědí barvu nejbližšího příbuzného
JAKO={'may': 'may-tie',
 'zakk': 'zakk-label hetfield-black vai-horsie',
 'zakk-solo': 'zakk-vibe',
 'slash-solo': 'slash-sweet hammett-one',
 'slash': 'slash-wah',
 'nofx': 'nofx-melodie blink-riff',
 'hendrix': 'hendrix-purple hendrix-voodoo',
 'hendrix-vibe': 'hendrix-watchtower',
 'gilmour': 'gilmour-time frusciante-dani',
 'evh': 'evh-erupce evh-unchained evh-5150 satriani-surf',
 'angus': 'angus-solo angus-highway angus-thunder clapton-layla offspring-come malmsteen-rytmus',
 'page': 'page-schody page-lasky page-smycec clapton-white',
 'iommi': 'iommi-paranoid iommi-kvakadlo iommi-heaven',
 'hetfield': 'hetfield-justice petrucci-rytmus',
 'mustaine': 'hetfield-kill mustaine-symfonie',
 'hammett': 'hammett-fade mustaine-solo dimebag-solo',
 'dimebag': 'dimebag-walk dimebag-whammy',
 'petrucci': 'petrucci-balada vai-bozi buckethead-soothsayer',
 'satriani': 'satriani-sen',
 'page-santana': 'santana-magie santana-evropa santana-smooth',
 'srv': 'srv-coldshot srv-flood srv-voodoo',
 'clapton': 'clapton-woman knopfler-brothers',
 'king': 'king-ziva',
 'gibbons': 'knopfler-money gibbons-grange',
 'cobain': 'cobain-lithium',
 'morello': 'morello-killing morello-bulls morello-stone',
 'billie': 'billie-idiot',
 'ramones': 'ramones-koncert',
 'offspring': 'offspring-self',
 'rammstein': 'rammstein-sonne',
 'bellamy': 'korn-solo bellamy-plugin',
 'scholz': 'gibbons-dressed scholz-harmonie',
 'white': 'white-ball white-girl'}
for k,v in JAKO.items():
    for i in v.split(): CIL.setdefault(i,CIL[k])
# sóla po jednom tónu: cíl je přímo rozložení energie v dB na ukázce „solo“, protože akordy mají jiné
CILS={'may-solo':[-32,-21,-8,-4.3,-4.2,-8,-16,-26],'may-jemne':[-31,-20,-3.4,-4.3,-9,-13,-20,-32],'may-echa':[-30,-19,-7.5,-4.5,-4.5,-7.5,-15,-25],'may-sbor':[-36,-22,-6.5,-3.5,-5,-9,-20,-32]}
LEAD=('echo','arpeggio','akordy','melodie','solo','behy','hammer','slide','lunar','celestial','john','mayer','cream','brit','stroke','honky','pluck','smooth','jazz')
node=lambda c:subprocess.check_output(['node','-e',c],text=True)
if __name__=='__main__':
    cat={x['id']:x for x in json.load(open('app/src/main/assets/katalog.json'))}; only=sys.argv[2:]; old=json.load(open(J)) if only else {}   # se jmény zvuků za cestou se ladí jen ony
    json.dump({k:v for k,v in old.items() if k not in only},open(J,'w'))
    F=json.loads(node("console.log(JSON.stringify(require('./app/src/main/assets/presets.js').F))")); lad={k:v for k,v in old.items() if k not in only}
    # 1. barva: zvuk bez prostorových efektů, dorovnaný na svůj cíl
    todo=[];txt='';base={}
    for p in F:
        a=[b for b in p['r'] if b['t'] in('amp','dual')]
        if not a or p['id'] not in CIL or only and p['id'] not in only: continue
        r=[json.loads(json.dumps(b)) for b in p['r'] if b['t'] in('rsp','drv','cap','amp','dual','cab','eq','gate')]
        for b in r:
            if b['t'] in('amp','dual'): base[p['id']]=np.array(b['v'][1:5])-.5
            if b['t']=='dual': b['v'][9]=0
        todo.append(p['id']); txt+=node(f"const f=require('./app/src/main/assets/fx.js');console.log('#{p['id']} {'solo' if p['id'] in CILS else 'power' if p['di'] in LEAD else p['di']}\\n'+f.rigText({json.dumps(r)},0)+'\\n')")
    render(txt,'/tmp/lad')
    for id in todo:
        m=spec(id,'/tmp/lad'); REF_=np.array(CILS[id],float) if id in CILS else REF+np.array(CIL[id]); REF_=REF_-10*np.log10((10**(REF_/10)).sum())
        b0=base[id];d0=dbs(b0)
        def cost(k): y=m+dbs(b0+k)-d0;y=y-10*np.log10((10**(y/10)).sum());return (W*(y-REF_)**2).sum()+120*((b0+np.array(k))**2).sum()
        k=minimize(cost,[0]*4,bounds=[(-.44-v,.44-v) for v in b0]).x; e=lambda q:np.sqrt((W*(q-REF_)**2).sum()/W.sum()); y=m+dbs(b0+k)-d0;y-=10*np.log10((10**(y/10)).sum()); lad[id]={'e':[round(float(v),3) for v in k]}; print(f'{id:16} {e(m):.1f} -> {e(y):.1f} dB',lad[id]['e'])
    json.dump(lad,open(J,'w'))
    # 2. hlasitost
    r=render(subprocess.check_output(['node','tools/presety.js','bez']+only,text=True),None)
    for id,v in r.items(): lad.setdefault(id,{})['l']=round(T-v[0],1)
    json.dump(lad,open(J,'w'),separators=(',',':')); r=render(subprocess.check_output(['node','tools/presety.js','vse']+only,text=True),'/tmp/out')
    print('hlasitost',min(v[0] for v in r.values()),max(v[0] for v in r.values()),'| zatez max %.1f %%'%max(v[2] for v in r.values()),'| sum po dohrani max %.0e'%max(v[3] for v in r.values()),'| chyby',sum(v[4] for v in r.values())); print('nejvyssi spicky',sorted([(v[1],k) for k,v in r.items()])[-6:])
