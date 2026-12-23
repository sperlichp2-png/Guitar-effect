# Reproboxy s volnou licencí: odvozené z dvojic modelů "hlava" / "hlava + bedna" (GPL v3) a dva IR od TONE3000 (MIT)
import sys,os,subprocess,numpy as np
from scipy.io import wavfile
from scipy import signal
S,T,V=sys.argv[1:4]; D=os.path.join(os.path.dirname(os.path.abspath(__file__)),'../app/src/main/assets/')
rng=np.random.default_rng(1); r,x=wavfile.read(D+'demo/riff.wav'); x=x/32768; n=len(x)
x=(x+signal.lfilter([1],[1,-.8],rng.normal(size=n))*.012).astype(np.float32); x.tofile('/tmp/x.f32')
def run(f): return np.frombuffer(subprocess.check_output([V,f,'/tmp/x.f32']),np.float32).astype(float)
P=[('v30-jasny','JVM-OD2-RD-NoDrive-ESR0,003','JVM-OD2-RD-NoDrive-Cab-ESR0,006')]
for name,a,b in P:
    A=run(f'{S}/NAM_models/Phillipe P {a}.nam'); B=run(f'{S}/NAM_models/Phillipe P {b}.nam'); N=8192
    f,Sab=signal.csd(A,B,48000,nperseg=N); _,Saa=signal.welch(A,48000,nperseg=N); _,Coh=signal.coherence(A,B,48000,nperseg=N); H=Sab/(Saa+Saa.max()*1e-9)
    m=np.abs(H); band=(f>80)&(f<6000); co=np.average(Coh[band]); mm=np.exp(np.convolve(np.log(m+1e-9),np.ones(5)/5,'same')); hi=np.argmin(abs(f-10000)); mm[hi:]*=np.linspace(1,1e-2,len(mm)-hi); lo=np.argmin(abs(f-50)); mm[:lo]=mm[lo]*(np.arange(lo)/lo)**2+1e-6
    L=np.log(np.maximum(np.r_[mm,mm[-2:0:-1]],1e-6)); c=np.fft.ifft(L).real; w=np.zeros(N); w[0]=w[N//2]=1; w[1:N//2]=2; h=np.fft.ifft(np.exp(np.fft.fft(c*w))).real[:1536]; h[-256:]*=np.linspace(1,0,256)
    e=lambda q:(q/abs(q).max()); wavfile.write(f'{D}cab/{name}.wav',48000,e(h).astype(np.float32))
    db=lambda fr:20*np.log10(mm[np.argmin(abs(f-fr))]/mm[np.argmin(abs(f-1000))]); print(f'{name:14} koherence {co:.3f} ',' '.join(f'{fr}:{db(fr):.0f}' for fr in (80,120,250,500,1000,2000,3000,4000,5000,7000)))
AK='k_rerdavies_ToobAmp/impulseFiles/CabIR/'; DI='k_AidaDSP_aidadsp-lv2/irs/deer ink studios/V30-'; L='k_tone-3000_nam-wasm/library/irs/'
X=[('mesa',L+'mesa.wav'),('celestion',L+'celestion.wav'),('eminence',L+'eminence.wav'),('ampeg',L+'ampeg.wav'),('univerzal-b','t3kp/test/files/cab-ir-test.wav'),('univerzal-c','t3kp/test/files/cab-ir-test-2.wav'),
 ('v30-i5',DI+'P2-audix-i5-deerinkstudios.wav'),('v30-e935',DI+'P1-sene935-deerinkstudios.wav'),('v30-opus',DI+'P1-opus87-deerinkstudios.wav'),
 ('uk80',AK+'80s UK 002.wav'),('uk-moderni',AK+'Modern UK 002.wav'),('uk-vintage',AK+'Vintage UK 002.wav'),('us80',AK+'80s US 002.wav'),('us-moderni',AK+'Modern US 002.wav'),('us-moderni-2',AK+'Modern US 003.wav'),('us-vintage',AK+'Vintage US 002.wav'),('radio',AK+'Radio 001.wav'),('uk-mistnost',AK+'Vintage UK 001.wav'),('us-mistnost',AK+'80s US 001.wav')]
for name,p in X:
    h=np.frombuffer(subprocess.check_output(['ffmpeg','-v','quiet','-i',f'{T}/{p}','-ar','48000','-ac','1','-f','f32le','-']),np.float32); i=np.argmax(abs(h)); on=np.argmax(abs(h)>.04*abs(h[i])); h=h[max(0,on-4):][:2048].copy(); h[-256:]*=np.linspace(1,0,256); wavfile.write(f'{D}cab/{name}.wav',48000,(h/abs(h).max()).astype(np.float32))
