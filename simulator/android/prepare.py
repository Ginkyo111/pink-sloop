# After "npx cap add android": the app's own activity, permissions, icon and version.
import glob, os, re, shutil, sys
A = 'android/app/src/main/'
for f in ('MainActivity.java', 'MajPlugin.java', 'SonPlugin.java', 'Glide.java'): shutil.copy(f, A + 'java/io/github/ginkyo111/pinksloop/' + f)
m = open(A + 'AndroidManifest.xml').read()
m, n = re.subn(r'<activity\b', '<activity android:screenOrientation="sensorLandscape"', m, count=1); assert n == 1
perm = ''.join('    <uses-permission android:name="android.permission.%s" />\n' % p for p in ('RECORD_AUDIO', 'MODIFY_AUDIO_SETTINGS'))
perm += '    <uses-feature android:name="android.hardware.microphone" android:required="false" />\n'
m = m.replace('</manifest>', perm + '</manifest>'); open(A + 'AndroidManifest.xml', 'w').write(m)
R = A + 'res/'
for f in glob.glob(R + 'mipmap-*dpi/*.png'): os.remove(f)
for f in glob.glob(R + 'drawable*/splash.png'): shutil.copy('res/splash.png', f)
os.makedirs(R + 'mipmap-xxxhdpi', exist_ok=True)
for a, b in (('icon', 'ic_launcher'), ('icon_round', 'ic_launcher_round'), ('icon_fg', 'ic_launcher_foreground')):
    shutil.copy('res/%s.png' % a, R + 'mipmap-xxxhdpi/%s.png' % b)
c = R + 'values/ic_launcher_background.xml'
open(c, 'w').write('<?xml version="1.0" encoding="utf-8"?>\n<resources>\n    <color name="ic_launcher_background">#000000</color>\n</resources>\n')
g = open('android/app/build.gradle').read()
g, n = re.subn(r'versionCode \d+', 'versionCode ' + sys.argv[1], g); assert n == 1
g, n = re.subn(r'versionName "[^"]*"', 'versionName "1.%s"' % sys.argv[1], g); assert n == 1
open('android/app/build.gradle', 'w').write(g)
m = open(A + 'AndroidManifest.xml').read(); assert 'android.permission.INTERNET' in m
m = m.replace('</manifest>', '    <uses-feature android:name="android.software.midi" android:required="false" />\n</manifest>'); open(A + 'AndroidManifest.xml', 'w').write(m)
# the make-believe FM-1 of the trial (never released): its own little app, with the firmware to compare with
if len(sys.argv) > 2:
    shutil.copytree('fake', 'android/fake', dirs_exist_ok=True)
    os.makedirs('android/fake/src/main/assets', exist_ok=True); shutil.copy(sys.argv[2], 'android/fake/src/main/assets/pink-sloop.fwsc')
    open('android/settings.gradle', 'a').write("\ninclude ':fake'\n")
