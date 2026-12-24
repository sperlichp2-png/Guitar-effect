# Připraví nahrávky pro Kytarovou školu a Podkresy: python3 tools/skola_kytara.py <karoryfer.emilyguitar> [složka s vybranými tóny basy a bicích]
# Zdroj: Emilyguitar, Karoryfer Samples (D. Smolken), CC0 1.0. Skutečná elektrická kytara nahraná přímo do karty.
# Basa: Growlybass, bicí: Big Rusty Drums, obojí Karoryfer Samples, CC0 1.0. Soubory: b_<tón>.wav = sustain/<tón>_f_rr1, *_c = blízký mikrofon, *_o = nad bicími.
import sys,re,glob,struct,os
import numpy as np,soundfile as sf
from scipy.signal import resample_poly,firwin2,fftconvolve
N={'c':0,'db':1,'d':2,'eb':3,'e':4,'f':5,'gb':6,'g':7,'ab':8,'a':9,'bb':10,'b':11};SRC=sys.argv[1];R=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..');SR=24000
def rd(f): x,sr=sf.read(f);x=x if x.ndim==1 else x.mean(1);assert sr==44100;return resample_poly(x,80,147)
def psd(x,n=4096):
    w=np.hanning(n);return sum(abs(np.fft.rfft(x[i:i+n]*w))**2 for i in range(0,len(x)-n,n//2))
def cents(x,m):
    s=x[int(.2*SR):int(.8*SR)];a=np.fft.irfft(abs(np.fft.rfft(s,1<<17))**2)[:len(s)];p=SR/(440*2**((m-69)/12));lo=int(p/1.05);hi=int(p*1.05)+2;k=lo+a[lo:hi].argmax();q=a[k-1:k+2];return 1200*np.log2(SR/(k+.5*(q[0]-q[2])/(q[0]-2*q[1]+q[2]))/(440*2**((m-69)/12)))
notes=[]
for f in sorted(glob.glob(SRC+'/notes/*_f_rr[12].wav')):
    n=re.search(r'/([a-g]b?)(\d)_f_rr(\d)',f);notes.append((N[n[1]]+12*(int(n[2])+1),int(n[3]),rd(f)))
mut=[rd(f) for f in sorted(glob.glob(SRC+'/noises/muted[1-5]_rr1.wav'))]
# hladké struny z nahrávky jsou temnější: srovnat celkovou barvu na průměr ukázkových kytar v appce
dem=np.zeros(2049)
for f in glob.glob(R+'/app/src/main/assets/demo/*.wav'): x,sr=sf.read(f);x=resample_poly(x if x.ndim==1 else x.mean(1),1,2);p=psd(x);dem+=p/p.sum()
own=np.zeros(2049)
for m,r,x in notes:
    if 40<=m<=72: p=psd(x[:int(1.2*SR)]);own+=p/p.sum()
fr=np.linspace(0,SR/2,2049);c=np.geomspace(70,10500,22);sm=lambda p:np.array([10*np.log10(p[(fr>a/1.3)&(fr<a*1.3)].mean()) for a in c]);d=sm(dem)-sm(own);d-=d[(c>150)&(c<800)].mean();d=np.convolve(np.pad(d,2,'edge'),[.15,.2,.3,.2,.15],'valid');d=np.clip(d,-6,9);print('srovnani barvy',[f'{int(a)}:{b:+.1f}' for a,b in zip(c,d)])
h=firwin2(511,[0,*c/(SR/2),1],10**(np.r_[d[0],d,d[-1]]/20));eq=lambda x:fftconvolve(x,h)[255:255+len(x)]
out=[];data=b''
def rice(v):                       # rozdíl 2. řádu + Riceův kód po 256 vzorcích, beze ztráty
    e=v.copy();e[1:]=v[1:]-v[:-1];e2=e.copy();e2[1:]=e[1:]-e[:-1];u=np.where(e2>=0,2*e2,-2*e2-1);bits=[]
    for i in range(0,len(u),256):
        b=u[i:i+256];k=min(range(15),key=lambda k:int((b>>k).sum())+len(b)*(k+1));bits.append(format(k,'04b'))
        for q in b.tolist(): bits.append('1'*(q>>k)+'0'+(format(q&((1<<k)-1),f'0{k}b') if k else ''))
    s=''.join(bits);s+='0'*(-len(s)%8);return int(s,2).to_bytes(len(s)//8,'big')
def add(kind,m,ct,x,sec):
    global data
    x=eq(x);x=x[:int(sec*SR)].copy();q=int(.25*SR) if sec>1 else int(.03*SR);x[-q:]*=np.linspace(1,0,q)**1.5;v=np.round(np.clip(x,-1,1)*4095).astype(np.int64);b=rice(v);out.append((kind,m,ct,len(v),len(b)));data+=b
for m,r,x in notes:
    on=int((abs(x)>.06*abs(x).max()).argmax());x=x[max(0,on-12):];L=np.sqrt((x[int(.03*SR):int(.4*SR)]**2).mean());x=x*(.13/L)*(10**((55-m)*.06/20));p=abs(x).max();x=x*min(1,.95/p)
    add(0,m,cents(x,m),x,4.15 if m<70 else 2.4)
for x in mut: on=int((abs(x)>.1*abs(x).max()).argmax());x=x[max(0,on-12):];add(1,0,0,x*(.5/abs(x).max()),.16)
def save(name):
    global out,data
    os.makedirs(R+'/app/src/main/assets/skola',exist_ok=True)
    with open(R+'/app/src/main/assets/skola/'+name,'wb') as f:
        f.write(b'KYT1'+struct.pack('<I',len(out)))
        for k,m,c,n,b in out: f.write(struct.pack('<iifII',k,m,c,n,b))
        f.write(data)
    print(name,len(out),'nahravek',os.path.getsize(R+'/app/src/main/assets/skola/'+name)//1024,'kB');out=[];data=b''
save('kytara.bin')
if len(sys.argv)>2:
    K=sys.argv[2]
    def put(kind,m,ct,x,fade):
        global data
        x=x.copy();q=min(len(x),fade);x[-q:]*=np.linspace(1,0,q)**1.5;v=np.round(np.clip(x,-1,1)*4095).astype(np.int64);b=rice(v);out.append((kind,m,ct,len(v),len(b)));data+=b
    for n,m in (('db2',25),('e2',28),('gb2',30),('a2',33),('c3',36),('eb3',39),('gb3',42)):
        x=rd(f'{K}/b_{n}.wav');on=int((abs(x)>.05*abs(x).max()).argmax());x=x[max(0,on-10):][:int(3.2*SR)];x=x*(.16/np.sqrt((x[int(.03*SR):int(.5*SR)]**2).mean()));put(2,m,cents(x,m),x*min(1,.95/abs(x).max()),int(.4*SR))
    def dr(c,o,k,g,sec,pk):
        x=sf.read(f'{K}/{c}.flac')[0];x=x if x.ndim==1 else x.mean(1);y=x*1.
        if o: z=sf.read(f'{K}/{o}.flac')[0].mean(1);y=x/abs(x).max()+g*z/abs(z).max()
        y=resample_poly(y,160,147);on=int((abs(y)>.04*abs(y).max()).argmax());y=y[max(0,on-24):][:int(sec*48000)];put(3,k,0,y*pk/abs(y).max(),int(.35*len(y)))
    dr('kick_c12','kick_o12',0,.35,.55,.95);dr('sn_c10','sn_o10',1,.55,.6,.95);dr('hh_c','hh_o',2,.6,.3,.5);dr('ho_c','ho_o',3,.6,1.1,.5);dr('cr_c','cr_o',4,.7,3.2,.75);dr('rd_c','rd_o',6,.7,1.8,.45);dr('ss_c','',7,0,.3,.7);dr('sn_c8','sn_o8',8,.55,.5,.7)
    for i,n in enumerate(('us-vintage','uk-vintage')):
        x,sr=sf.read(R+f'/app/src/main/assets/cab/{n}.wav');x=x if x.ndim==1 else x.mean(1);assert sr==48000;x=resample_poly(x,1,2)[:448];put(4,i,0,x*.95/abs(x).max(),120)  # 24 kHz
    save('kapela.bin')
