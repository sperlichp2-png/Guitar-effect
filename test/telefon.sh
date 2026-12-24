# Spustí appku ve virtuálním telefonu, projde ji a uloží snímky a chyby
O=/tmp/vysl; mkdir -p $O; P=cz.sperlich.kytara
adb install -r app/build/outputs/apk/debug/app-debug.apk; adb shell pm grant $P android.permission.RECORD_AUDIO; adb shell pm grant $P android.permission.BLUETOOTH_SCAN; adb shell pm grant $P android.permission.BLUETOOTH_CONNECT; adb logcat -c
adb shell am start -W -n $P/.MainActivity; sleep 12
adb shell wm size > $O/info.txt
pip install -q websocket-client; timeout 840 python3 -u test/telefon.py > $O/skript.txt 2>&1
timeout 420 python3 -u test/aktualizace.py > $O/skript2.txt 2>&1
timeout 30 adb logcat -d -b crash > $O/crash.txt; timeout 30 adb logcat -d | grep -iE "sperlich|chromium|aaudio|AndroidRuntime|libc  |DEBUG|ANR|SurfaceFlinger|hwcomposer|watchdog" | tail -300 > $O/log.txt; timeout 20 adb shell pidof $P >> $O/info.txt; timeout 30 adb shell dumpsys meminfo $P | grep -E "TOTAL" >> $O/info.txt
