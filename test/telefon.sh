# Spustí appku ve virtuálním telefonu, projde ji a uloží snímky a chyby
O=/tmp/vysl; mkdir -p $O; P=cz.sperlich.kytara
adb install -r app/build/outputs/apk/debug/app-debug.apk; adb shell pm grant $P android.permission.RECORD_AUDIO; adb logcat -c
adb shell am start -W -n $P/.MainActivity; sleep 12
adb shell wm size > $O/info.txt
pip install -q websocket-client; timeout 600 python3 -u test/telefon.py > $O/skript.txt 2>&1
adb logcat -d -b crash > $O/crash.txt; adb logcat -d | grep -iE "sperlich|chromium|aaudio|AndroidRuntime|libc  |DEBUG" | tail -300 > $O/log.txt; adb shell pidof $P >> $O/info.txt; adb shell dumpsys meminfo $P | grep -E "TOTAL" >> $O/info.txt
