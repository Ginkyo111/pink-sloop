# The simulator

The firmware's own code (`firmware/src`) built as WebAssembly, in a page that looks like the machine, and the same page as an Android app.

- `www/` the page, ready to serve (`index.html` holds the program and the first finish; `f/` the other finishes).
- `src/` the harness that stands for the hardware, and `build.sh` (clang, wasm-ld) that makes `sim.wasm`.
- `render/` the pictures of the case: a small light simulation in C (`r.c`), and `page.py` that puts the page together. `sh all.sh` does all of it.
- `android/` the app: [Capacitor](https://github.com/ionic-team/capacitor) (MIT) wraps `www/`. `.github/workflows/apk.yml` builds the APK on every change here and puts it in the releases (`apk-N`).

GPL-3.0, as the firmware. Not affiliated with M-VAVE; FM-1 and M-VAVE are their owner's marks.
