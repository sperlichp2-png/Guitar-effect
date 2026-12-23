# Vyřízne ukázky čisté kytary (TONE3000 nam-wasm, MIT; GuitarLSTM, GPL v3)
import sys,os,subprocess,numpy as np
from scipy.io import wavfile
L,G=sys.argv[1:3]; D=os.path.join(os.path.dirname(os.path.abspath(__file__)),'../app/src/main/assets/demo/')
rd=lambda f:np.frombuffer(subprocess.check_output(['ffmpeg','-v','quiet','-i',f,'-ar','48000','-ac','1','-f','f32le','-']),np.float32)
def sv(n,x): x=x.copy();f=480;x[:f]*=np.linspace(0,1,f);x[-2400:]*=np.linspace(1,0,2400);wavfile.write(D+n+'.wav',48000,(np.clip(x,-1,1)*32767).astype(np.int16));print(n,round(len(x)/48000,1),end='  ')
# název: (soubor, délka přibližně)
S={'brit':('Brit - Guitar',11),'cream':('Cream - Guitar',11),'power':('Power - Guitar',10),'pop-punk':('Pop Punk - Guitar',11),'metalcore':('Metalcore - Guitar',10),'groove':('Groove Thrash - Guitar',9),'thrash':('Fast Thrash - Guitar',9),'hammer':('Hammer Lead - Guitar',9),'slide':('Slide Lead - Guitar',10),'john':('John - Guitar',11),'mayer':('Mayer - Guitar',11),'celestial':('Celestial - Guitar',11),'pluck':('Pluck - Guitar',10),'smooth':('Smooth - Guitar',11),'jazz':('Jazz Hop - Guitar',11),'honky':('Honky - Guitar',10),'hotrod':('Hotrod - Guitar',10),'tomb':('Tomb - Guitar',10),'stroke':('Stroke - Guitar',10),'lunar':('Lunar - Guitar',11)}
for n,(f,d) in S.items():
    x=rd(f'{L}/library/inputs/{f}.wav'); e=np.convolve(x**2,np.ones(2400)/2400,'same'); st=max(0,np.argmax(e>e.max()*.02)-1200); a=int(st+(d-1.5)*48000); b=min(len(x)-1,int(st+(d+1.5)*48000)); en=a+np.argmin(e[a:b]) if b>a else len(x); sv(n,x[st:en])
r=rd(G); s=lambda a,b:r[int(a*48000):int(b*48000)]; sv('riff',s(2,10.5)); sv('solo',s(101.6,106.65)); sv('behy',s(74.0,86.6))
