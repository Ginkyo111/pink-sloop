# After "npx cap add android": the app's own activity, permissions, icon and version.
import glob, os, re, shutil, sys
A = 'android/app/src/main/'
shutil.copy('MainActivity.java', A + 'java/io/github/ginkyo111/pinksloop/MainActivity.java')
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
open(c, 'w').write('<?xml version="1.0" encoding="utf-8"?>\n<resources>\n    <color name="ic_launcher_background">#FF3FA0</color>\n</resources>\n')
g = open('android/app/build.gradle').read()
g, n = re.subn(r'versionCode \d+', 'versionCode ' + sys.argv[1], g); assert n == 1
g, n = re.subn(r'versionName "[^"]*"', 'versionName "1.%s"' % sys.argv[1], g); assert n == 1
open('android/app/build.gradle', 'w').write(g)
