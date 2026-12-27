#!/bin/sh
# The firmware's own sources as WebAssembly (clang and wasm-ld). Run the firmware's build.sh once before: it makes build/gen.
set -e
cd "$(dirname "$0")/../.."
S=simulator/src
python3 $S/full.py
python3 - <<'P'
# the songs' own groove_start: its body, with their tables (songs.h)
s=open('firmware/src/house.c').read(); i=s.index('UI_SMALL static void groove_start')
open('build/songs_fn.h','w').write(s[s.index('{',i)+1:s.rindex('}')].replace('g % GV_N','n % GV_N_'))
P
F="--target=wasm32 -O2 -fwrapv -fno-strict-aliasing -ffreestanding -nostdlib -w"
clang $F -fno-builtin -c $S/mem.c -o build/mem.o
clang $F -I$S/shim -I$S -Ibuild -Ibuild/gen -Ifirmware/src -Ifirmware/hal -c firmware/host/_sim.c -o build/sim.o
[ "$1" = songs ] && clang $F -DSONGS_BUILD -I$S/shim -I$S -Ibuild -Ibuild/gen -Ifirmware/src -Ifirmware/hal -c firmware/host/_sim.c -o build/songs.o &&
  wasm-ld --no-entry --export-memory --export-dynamic --initial-memory=16777216 -z stack-size=131072 build/songs.o build/mem.o -o build/songs.wasm || [ "$1" != songs ]
rm firmware/host/_sim.c
wasm-ld --no-entry --export-memory --export-dynamic --initial-memory=16777216 -z stack-size=131072 build/sim.o build/mem.o -o $S/sim.wasm
# the songs the app offers (songs.h) as projects, in render/songs.json: only when they change (needs node)
if [ "$1" = songs ]; then
  node $S/songs.js build/songs.wasm $S/../render/songs.json
fi
