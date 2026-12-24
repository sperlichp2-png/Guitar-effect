# Předkreslí všechny textury a součástky do app/src/main/assets/g. Appka je pak jen skládá, za běhu nic nepočítá.
# Textury jsou černobílé s průhledností, barvu jim dává styl. Vše je vlastní kresba. pip install cairocffi opencv-python-headless numpy pillow
import cairocffi as C,cv2,numpy as np,math,os
from PIL import Image
O=os.path.join(os.path.dirname(__file__),'../app/src/main/assets/g/');os.makedirs(O,exist_ok=True);R=np.random.default_rng(7)
def out(n,a,q=82): Image.fromarray(a).save(O+n+'.webp',quality=q,method=6,alpha_quality=80);print(n,a.shape[1],a.shape[0],os.path.getsize(O+n+'.webp'))
def blur(a,s): # dlaždicové rozostření
    p=int(s*4)+2;h,w=a.shape[:2];b=np.pad(a,((p,p),(p,p)),mode='wrap').astype(np.float32);return cv2.GaussianBlur(b,(0,0),s)[p:p+h,p:p+w]
def shade(v,k=1.): # -1..1 -> černá nebo bílá s průhledností
    v=np.clip(v*k,-1,1);a=np.zeros(v.shape+(4,),np.uint8);a[...,:3]=np.where(v>0,255,0)[...,None];a[...,3]=(np.abs(v)*255).astype(np.uint8);return a
norm=lambda a:(a-a.mean())/a.std()
relief=lambda h:np.roll(h,1,0)-np.roll(h,-1,0)+.6*(np.roll(h,1,1)-np.roll(h,-1,1))
# koženka: buňky podle vzdálenosti k náhodným bodům, mezi nimi rýhy
S=256;pt=R.random((420,2))*S;yy,xx=np.mgrid[0:S,0:S].astype(np.float32);d1=np.full((S,S),1e9,np.float32);d2=d1.copy()
for y,x in pt:
    dy=np.abs(yy-y);dx=np.abs(xx-x);dy=np.minimum(dy,S-dy);dx=np.minimum(dx,S-dx);d=np.sqrt(dx*dx+dy*dy);m=d<d1;d2=np.where(m,d1,np.minimum(d2,d));d1=np.where(m,d,d1)
h=blur(np.clip((d2-d1)/5,0,1),1.);out('kozenka',shade(np.clip(-norm(relief(h))*.085,-.24,.24)-(1-np.clip(h*1.4,0,1))*.22))
# látky na mřížce
S=96;yy,xx=np.mgrid[0:S,0:S]
def weave(p,k): # osnova a útek, každé druhé vlákno přes a pod
    a=((xx//p+yy//p)%2).astype(np.float32);u=np.sin(math.pi*((xx%p)+.5)/p);v=np.sin(math.pi*((yy%p)+.5)/p);t=np.where(a>0,u*(.7+.3*np.sin(math.pi*((yy%p)+.5)/p)),v*(.7+.3*np.sin(math.pi*((xx%p)+.5)/p)));return t*k-(k*.62)+np.where(a>0,.07,-.07)+R.normal(0,.03,(S,S))
out('platno',shade(weave(6,.5)))
g=weave(4,.45);sp=(R.random((S//4,S//4))>.72).repeat(4,0).repeat(4,1);out('zrno',shade(g+sp*.26))
g=weave(4,.4)+np.where((xx//2%24)<3,.30,0)-np.where((xx//2%24)==3,.2,0);out('prouzky',shade(g))
S=96;yy,xx=np.mgrid[0:S,0:S].astype(np.float32);d=np.full((S,S),99.,np.float32);r=12.
for oy in range(-1,S//12+2):
    for ox in range(-1,S//12+2): d=np.minimum(d,np.hypot(xx-(ox*12+(6 if oy%2 else 0)),yy-oy*12))
hole=np.clip((5-d)*1.1,0,1);sh=np.roll(hole,-2,0);out('dirky',shade(-hole*.8+np.clip(sh-hole,0,1)*.22+.05))
# kartáčovaný kov
S=256;n=R.normal(0,1,(128,S)).astype(np.float32);n=np.pad(n,((0,0),(S,S)),mode='wrap');n=cv2.blur(n,(91,1))[:,S:2*S];out('kov',shade(norm(n)*.055))
# prkna pódia
W,H=512,384;a=np.zeros((H,W,3),np.float32);ph=96
for i in range(H//ph):
    y,x=np.mgrid[0:ph,0:W].astype(np.float32);base=R.normal(0,1,(ph,W)).astype(np.float32);b=cv2.blur(np.pad(base,((0,0),(W,W)),mode='wrap'),(121,1))[:,W:2*W];lo=cv2.GaussianBlur(np.pad(R.normal(0,1,(ph,W)).astype(np.float32),((0,0),(W,W)),mode='wrap'),(0,0),18,sigmaY=6)[:,W:2*W]
    v=norm(b)*.09+norm(lo)*.10+R.uniform(-.12,.12);e=np.minimum(y,ph-1-y);v+=np.where(e<2,-.62,np.where(e<4,.10,0));jx=int(R.uniform(60,W-60));v[:,jx:jx+2]-=.5
    for q in (jx-9,jx+11): cv2.circle(v,(q,18),3,-.55,-1,cv2.LINE_AA);cv2.circle(v,(q,ph-18),3,-.55,-1,cv2.LINE_AA)
    a[i*ph:(i+1)*ph]=np.array([62,43,31],np.float32)*(1+v[...,None])*.78
out('prkna',np.clip(a,0,255).astype(np.uint8),60)
# ---- součástky (cairo) ----
def sheet(w,h): s=C.ImageSurface(C.FORMAT_ARGB32,w,h);return s,C.Context(s)
def arr(s):
    s.flush();a=np.frombuffer(s.get_data(),np.uint8).reshape(s.get_height(),s.get_width(),4).astype(np.float32);al=a[...,3:];c=np.where(al>0,a[...,:3]*255/np.maximum(al,1),0);return np.concatenate([c[...,::-1],al],2).clip(0,255).astype(np.uint8)
def rad(x,y,r0,x1,y1,r1,st):
    g=C.RadialGradient(x,y,r0,x1,y1,r1)
    for o,*c in st: g.add_color_stop_rgba(o,*c)
    return g
def lin(x,y,x1,y1,st):
    g=C.LinearGradient(x,y,x1,y1)
    for o,*c in st: g.add_color_stop_rgba(o,*c)
    return g
w=lambda v,a=1:(v,v,v,a)
def knob(name,metal):
    N=192;s,c=sheet(N,N);m=N/2
    c.set_source(rad(m,m+9,40,m,m+9,88,[(0,*w(0,.75)),(.72,*w(0,.6)),(1,*w(0,0))]));c.paint()
    c.arc(m,m,76,0,7);c.set_source(lin(0,20,0,172,[(0,*w(.36)),(.5,*w(.12)),(1,*w(.04))]));c.fill() # sukně
    for i in range(48):
        t=i*math.tau/48;l=.5+.5*math.cos(t+math.pi/2+.5);c.set_line_width(4);c.set_source_rgba(*w(1,.03+.17*l*l));c.move_to(m+66*math.cos(t),m+66*math.sin(t));c.line_to(m+75*math.cos(t),m+75*math.sin(t));c.stroke()
    c.arc(m,m,64,0,7);c.set_source(lin(0,30,0,165,[(0,*w(.05)),(1,*w(.30))]));c.fill()
    c.arc(m,m,60,0,7)
    if metal:
        c.save();c.clip()
        for i in range(720):
            t=i*math.tau/720;l=.60+.23*math.cos(2*(t+.9))+R.normal(0,.028);c.set_source_rgba(l*1.0,l*.985,l*.95,1);c.move_to(m,m);c.line_to(m+62*math.cos(t),m+62*math.sin(t));c.line_to(m+62*math.cos(t+.012),m+62*math.sin(t+.012));c.fill()
        c.restore();c.arc(m,m,59,0,7);c.set_line_width(2.5);c.set_source(lin(0,36,0,156,[(0,*w(1,.75)),(1,*w(0,.5))]));c.stroke()
    else:
        c.set_source(rad(m-20,m-34,4,m,m,64,[(0,*w(.34)),(.45,*w(.17)),(1,*w(.075))]));c.fill();c.arc(m,m,59,0,7);c.set_line_width(2);c.set_source(lin(0,36,0,156,[(0,*w(1,.35)),(.6,*w(1,0)),(1,*w(0,.4))]));c.stroke()
    out(name,arr(s),86)
knob('knof-c',False);knob('knof-k',True)
# nášlapný spínač
N=144;s,c=sheet(N,N);m=N/2;c.set_source(rad(m,m+8,20,m,m+8,68,[(0,*w(0,.8)),(.7,*w(0,.55)),(1,*w(0,0))]));c.paint()
c.move_to(m+58,m)
for i in range(1,7): c.line_to(m+58*math.cos(i*math.tau/6),m+58*math.sin(i*math.tau/6))
c.close_path();c.set_source(lin(20,10,120,134,[(0,*w(.93)),(.4,*w(.62)),(.6,*w(.75)),(1,*w(.36))]));c.fill_preserve();c.set_line_width(2);c.set_source_rgba(*w(0,.45));c.stroke()
c.arc(m,m,45,0,7);c.set_source(lin(0,28,0,118,[(0,*w(.35)),(1,*w(.85))]));c.fill()
c.arc(m,m,40,0,7);c.set_source(rad(m-13,m-17,2,m,m,42,[(0,1,1,1,1),(.35,.87,.88,.88,1),(.8,.60,.62,.63,1),(1,.42,.44,.45,1)]));c.fill();out('spinac',arr(s),86)
# krabička pedálu: světlo, hrany a šroubky přes barvu
W,H=240,320;s,c=sheet(W,H)
def rr(x,y,w_,h_,r): c.new_path();c.arc(x+w_-r,y+r,r,-math.pi/2,0);c.arc(x+w_-r,y+h_-r,r,0,math.pi/2);c.arc(x+r,y+h_-r,r,math.pi/2,math.pi);c.arc(x+r,y+r,r,math.pi,1.5*math.pi);c.close_path()
c.set_source(lin(0,0,0,H,[(0,*w(1,.30)),(.12,*w(1,.12)),(.5,*w(1,.02)),(.62,*w(0,.03)),(1,*w(0,.34))]));c.paint()
c.set_source(lin(0,0,W,0,[(0,*w(1,.20)),(.05,*w(1,0)),(.95,*w(0,0)),(1,*w(0,.30))]));c.paint()
rr(7,7,W-14,H-14,14);c.set_line_width(3);c.set_source(lin(0,0,0,H,[(0,*w(1,.45)),(.3,*w(1,.10)),(1,*w(0,.30))]));c.stroke()
c.set_source(rad(70,10,5,70,10,210,[(0,*w(1,.26)),(1,*w(1,0))]));c.paint()
a=arr(s);n=R.normal(0,1,(H,W));spark=shade(np.where(n>2.6,.30,np.where(n<-2.8,-.18,0)));m_=spark[...,3]>a[...,3];a[m_]=spark[m_];out('krabicka',a,80)
# kontrolka: vypnutá a zapnutá vedle sebe
s,c=sheet(192,96)
for k in (0,1):
    x,y=48+96*k,48
    if k: c.set_source(rad(x,y,10,x,y,48,[(0,1,.22,.12,.85),(.5,1,.22,.12,.28),(1,1,.2,.1,0)]));c.rectangle(96,0,96,96);c.fill()
    c.arc(x,y,27,0,7);c.set_source(lin(0,20,0,78,[(0,*w(.95)),(.5,*w(.5)),(1,*w(.25))]));c.fill();c.arc(x,y,22,0,7);c.set_source(rad(x-5,y-7,1,x,y,22,[(0,1,.86,.70,1),(.35,1,.36,.22,1),(1,.72,.07,.04,1)] if k else [(0,.55,.22,.18,1),(.4,.30,.07,.06,1),(1,.15,.03,.03,1)]));c.fill()
    c.save();c.arc(x,y,22,0,7);c.clip();c.set_line_width(1.5)
    for i in range(8): t=i*math.tau/8+.3;c.set_source_rgba(*w(1,.16 if i<5 else .05));c.move_to(x,y);c.line_to(x+22*math.cos(t),y+22*math.sin(t));c.stroke()
    c.restore();c.save();c.translate(x-7,y-10);c.scale(1,.55);c.arc(0,0,7,0,7);c.set_source_rgba(*w(1,.75 if k else .35));c.fill();c.restore()
out('kontrolka',arr(s),88)
# reproduktor pro bednu
N=192;s,c=sheet(N,N);m=N/2;c.arc(m,m,92,0,7);c.set_source(rad(m,m,30,m,m,92,[(0,*w(.10)),(.72,*w(.20)),(.80,*w(.07)),(.88,*w(.26)),(1,*w(.10))]));c.fill()
for r_ in range(36,72,7): c.arc(m,m,r_,0,7);c.set_line_width(1.6);c.set_source(lin(0,m-r_,0,m+r_,[(0,*w(0,.5)),(1,*w(1,.10))]));c.stroke()
c.arc(m,m,27,0,7);c.set_source(rad(m-8,m-12,2,m,m,28,[(0,*w(.50)),(.5,*w(.24)),(1,*w(.12))]));c.fill();out('repro',arr(s),82)
