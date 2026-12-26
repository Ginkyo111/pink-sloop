P=io.github.ginkyo111.pinksloop
adb shell settings put secure immersive_mode_confirmations confirmed
N=$(( 10#$(date -u +%H) - 12 ))                    # day in the app for the trial (it is lit as outside): the zone where it is noon
[ $N -ge 0 ] && Z=Etc/GMT+$N || Z=Etc/GMT$N
adb shell cmd alarm set-timezone $Z; echo "TRY zone $(adb shell getprop persist.sys.timezone)"
adb install -g pink-sloop-simulateur.apk
adb install -g fake-debug.apk
adb shell am start -n io.github.ginkyo111.fakefm1/.Wake
adb logcat -c
adb shell am start -W -n $P/.MainActivity
sleep 25
adb shell input tap 1757 474                      # PLAY
sleep 3
adb exec-out screencap -p > try-1.png
adb forward tcp:9222 localabstract:webview_devtools_remote_$(adb shell pidof $P | tr -d '\r')
node simulator/android/try.mjs $1 $2
echo "pid: $(timeout 20 adb shell pidof $P)"
timeout 30 adb logcat -d | grep -E "FAKEFM1|PinkSloop|AndroidRuntime|FATAL|CONSOLE" | grep -v handshake | tail -40
