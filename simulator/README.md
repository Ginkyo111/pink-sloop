# The simulator

The firmware's own code (`firmware/src`) built as WebAssembly, in a page that looks like the machine, and the same page as an Android app.

- `www/` the page, ready to serve (`index.html` holds the program and the first finish; `f/` the other finishes).
- `src/` the harness that stands for the hardware, flash and editor's protocol included (`full.py` assembles it with the firmware's sources), and `build.sh` (clang, wasm-ld) that makes `sim.wasm`. `songs.h` holds the songs the app offers (`build.sh songs` makes them into `render/songs.json`).
- `render/link.js` one way to talk to the simulator or the real FM-1 (SLOOP's editor protocol), the simulator's flash kept by the browser, its rest when idle; `render/studio.js` the studio (patterns, sounds, mix, samples), `render/smp.js` the sample format (from `web/editor.html`), `render/bank.js` the sound banks (`banques/`, made by `tools/gen_banques.py`).
- `render/play.js` the page to play (stage, scales, lesson, help, MIDI keyboard, songs), `render/lib.js` the backups' library, the recordings and the report, `render/lang.txt` every text in ten languages.
- `render/` the pictures of the case: a small light simulation in C (`r.c`), and `page.py` that puts the page together. `sh all.sh` does all of it.
- `android/` the app: [Capacitor](https://github.com/ionic-team/capacitor) (MIT) wraps `www/`. `.github/workflows/apk.yml` builds the APK on every change here and puts it in the releases (`apk-N`).

- The app looks at the releases each time it opens: newer pages (`www-1.zip` of `apk-N`) replace its own, and its firmware panel writes a `build-N` to an FM-1 over USB MIDI, with the web installer's code (`web/fm1ota.js`). `android/fake/` is a make-believe FM-1 for the trial, never released.

GPL-3.0, as the firmware. Not affiliated with M-VAVE; FM-1 and M-VAVE are their owner's marks.

In the app, `SonPlugin.java` plays the real FM-1 (its USB audio input) on the phone's speaker, or on what is connected to the phone, while the FM-1 goes on playing on its own; `Glide.java` keeps the two clocks together.

With a firmware from build 107 on, the app shows the real FM-1 live (`render/mirdec.js` unpacks what `firmware/src/mirror.c` sends): its screen, lights, keys and knobs. The sound goes on with the app in the background (`SonService.java`), is brought to a steady loudness (`Ampli.java`), and the FM-1's own output is silent while it plays on a Bluetooth speaker or headphones.

Day and night follow the sun (`render/sun.js`: its height, worked out from the time zone's own town; no position is asked for), and the keys' light the menu's LIGHTS.
