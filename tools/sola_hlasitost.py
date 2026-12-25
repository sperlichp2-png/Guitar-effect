import subprocess,json,re
import os,sys
# Varianta Sólo má být o 3 dB hlasitější než základ na stejné sólové ukázce, nejvýš ale -14 dB: python3 tools/sola_hlasitost.py /tmp/render
W=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..')+'/';REN=sys.argv[1];J=W+'app/src/main/assets/urovne.json'
def ren(a,out=[]):
    open('/tmp/r.txt','w').write(subprocess.check_output(['node','tools/sola.js']+a,text=True,cwd=W)); return {l.split()[0]:[float(x) for x in l.split()[1:]] for l in subprocess.check_output([REN,'/tmp/r.txt']+out,text=True,cwd=W).splitlines()}
d=json.load(open(J)); 
# hlasitost základu u zvuků s novou ukázkou
def base():
    open('/tmp/b.txt','w').write(subprocess.check_output(['node','tools/presety.js','vse'],text=True,cwd=W)); return {l.split()[0]:float(l.split()[1]) for l in subprocess.check_output([REN,'/tmp/b.txt'],text=True,cwd=W).splitlines()}
for k,v in base().items():
    if abs(v+20)>.3: print('zaklad',k,v); d[k]['l']=round(d[k]['l']-20-v,1)
json.dump(d,open(J,'w'),separators=(',',':'))
r=ren([])
for k in d:
    if 's-'+k in r: d[k]['s']=round(max(-.49,min(.4,min(3-(r['s-'+k][0]-r['b-'+k][0]),-14-r['s-'+k][0])/30)),3)
json.dump(d,open(J,'w'),separators=(',',':'))
r=ren(['s'],['/tmp/sola']); 
print('%-13s %6s %6s %6s %5s'%('','b','s','rozdil','kor'))
for k in d:
    if 's-'+k in r: print('%-13s %6.1f %6.1f %6.1f %5.2f spicka %.2f zatez %.1f'%(k,r['b-'+k][0],r['s-'+k][0],r['s-'+k][0]-r['b-'+k][0],d[k]['s'],r['s-'+k][1],r['s-'+k][2]))
