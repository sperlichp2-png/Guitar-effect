# Náhodné klikání ve virtuálním telefonu. Hlídá pády Javy i zvukového jádra a zamrznutí.
O=/tmp/vysl; mkdir -p $O; P=cz.sperlich.kytara; X=$O/opice.txt
adb install -r app/build/outputs/apk/debug/app-debug.apk; adb logcat -c
# běh na pozadí bez povolení mikrofonu: dřív Android appku ukončil
adb shell am start -W -n $P/.MainActivity; sleep 12; adb shell pidof $P > $O/pid0
adb forward tcp:9222 localabstract:webview_devtools_remote_$(adb shell pidof $P); pip install -q websocket-client
python3 - > $X 2>&1 <<'P'
import json,time,urllib.request,websocket
w=websocket.create_connection(json.load(urllib.request.urlopen('http://localhost:9222/json'))[0]['webSocketDebuggerUrl'],suppress_origin=True,timeout=60);n=0
def J(e):
    global n;n+=1;w.send(json.dumps({'id':n,'method':'Runtime.evaluate','params':{'expression':e,'returnByValue':True}}))
    while True:
        m=json.loads(w.recv())
        if m.get('id')==n:return m['result']['result'].get('value')
J("document.querySelectorAll('.sh.on').forEach(e=>e.classList.remove('on'));opt.bg=true;N.background(true);setSrc('auto');start()");time.sleep(12);print('zvuk na pozadi bez mikrofonu',J("JSON.parse(A.status()).on"))
P
sleep 3; echo "po behu na pozadi: pred $(cat $O/pid0) ted $(adb shell pidof $P)" >> $X
adb shell pm grant $P android.permission.RECORD_AUDIO
for S in 1 2 3 4; do adb shell am start -n $P/.MainActivity > /dev/null; sleep 5; A=$(adb shell pidof $P); timeout 260 adb shell monkey -p $P -s $S --throttle 45 --pct-syskeys 0 --pct-appswitch 2 --pct-anyevent 0 --ignore-security-exceptions -v 4000 > /tmp/m$S.txt 2>&1; echo "kolo $S: pid $A -> $(adb shell pidof $P) $(grep -E 'CRASH|ANR|aborted|finished' /tmp/m$S.txt | head -3 | tr '\n' ' ')" >> $X; adb exec-out screencap -p > $O/o$S.png; done
adb logcat -d -b crash > $O/crash.txt; adb logcat -d | grep -E "FATAL|ANR in|signal |sperlich.*Exception|chromium.*(Error|Uncaught)" | tail -60 > $O/log.txt
