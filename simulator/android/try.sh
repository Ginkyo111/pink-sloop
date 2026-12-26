P=io.github.ginkyo111.pinksloop
adb shell settings put secure immersive_mode_confirmations confirmed
adb install -g pink-sloop-simulateur.apk
adb logcat -c
adb shell am start -W -n $P/.MainActivity
sleep 25
adb shell input tap 206 267                       # sound
sleep 1
adb shell input tap 1757 474                      # PLAY
sleep 3
adb exec-out screencap -p > try-1.png
adb shell input tap 206 813                       # the relay
sleep 1
adb shell input tap 722 703                       # start it
sleep 5
adb exec-out screencap -p > try-2.png
echo "pid: $(adb shell pidof $P)"
adb logcat -d | grep -E "Capacitor|AndroidRuntime|FATAL|CONSOLE" | tail -40
adb shell input keyevent KEYCODE_HOME             # the icon, as the phone shows it
sleep 3
adb shell input swipe 540 2000 540 600 300
sleep 4
adb exec-out screencap -p > try-3.png
