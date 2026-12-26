P=io.github.ginkyo111.pinksloop
adb install -g pink-sloop-simulateur.apk
adb logcat -c
adb shell am start -W -n $P/.MainActivity
sleep 25
adb exec-out screencap -p > try-1.png
adb shell wm size
adb shell input tap 80 390
sleep 1
adb shell input tap 1200 990
sleep 4
adb exec-out screencap -p > try-2.png
echo "pid: $(adb shell pidof $P)"
adb logcat -d | grep -iE "Capacitor|chromium|AndroidRuntime|FATAL" | tail -40
