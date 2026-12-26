P=io.github.ginkyo111.pinksloop
adb shell settings put secure immersive_mode_confirmations confirmed
adb install -g pink-sloop-simulateur.apk
adb logcat -c
adb shell am start -W -n $P/.MainActivity
sleep 25
adb shell dumpsys audio | grep -E "state:started" | head -3
sleep 1
adb shell input tap 1757 474                      # PLAY
sleep 3
adb exec-out screencap -p > try-1.png
adb shell input swipe 1200 1060 1200 300 400      # must not stretch or move
adb shell input tap 1000 470; adb shell input tap 1000 470          # two taps on the screen: in
sleep 1
adb exec-out screencap -p > try-4.png
adb shell input tap 1000 470; adb shell input tap 1000 470
sleep 1
adb shell input tap 206 745                       # the relay
sleep 1
adb shell input tap 722 703                       # start it
sleep 5
adb exec-out screencap -p > try-2.png
adb shell dumpsys audio | grep -E "piid.*state:started" | tail -3
echo "pid: $(adb shell pidof $P)"
adb logcat -d | grep -E "Capacitor|AndroidRuntime|FATAL|CONSOLE" | tail -40
adb shell input keyevent KEYCODE_HOME             # the icon, as the phone shows it
sleep 3

sleep 4
adb exec-out screencap -p > try-3.png
