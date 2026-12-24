# Spustí appku ve virtuálním telefonu, zapne zvuk, projde obrazovky a uloží snímky a chyby
O=/tmp/vysl; mkdir -p $O; P=cz.sperlich.kytara
adb install -r app/build/outputs/apk/debug/app-debug.apk; adb shell pm grant $P android.permission.RECORD_AUDIO; adb logcat -c
s() { sleep "$2"; adb exec-out screencap -p > $O/$1.png; }
adb shell am start -W -n $P/.MainActivity; s 1-start 12
W=$(adb shell wm size | grep -o '[0-9]*x[0-9]*' | tail -1); X=${W%x*}; H=${W#*x}; t() { adb shell input tap $((X * $1 / 100)) $((H * $2 / 1000)); }
echo "$W" > $O/info.txt
t 14 62; s 2-zapnuto 6; t 90 200; s 3-dalsi 4; t 30 955; s 4-zvuky 3; t 50 955; s 5-vybava 3; t 70 955; s 6-nastroje 3; t 90 955; s 7-nastaveni 3
pip install -q websocket-client; python3 test/telefon.py > $O/skript.txt 2>&1; s 8-konec 1
adb logcat -d -b crash > $O/crash.txt; adb logcat -d | grep -iE "sperlich|chromium|aaudio|AndroidRuntime|libc  |DEBUG" | tail -300 > $O/log.txt; adb shell pidof $P >> $O/info.txt; adb shell dumpsys meminfo $P | grep -E "TOTAL" >> $O/info.txt
