#!/bin/sh
# The firmware's own sources as WebAssembly (clang and wasm-ld). Run the firmware's build.sh once before: it makes build/gen.
set -e
cd "$(dirname "$0")/../.."
S=simulator/src
python3 - <<'P'
s=open('firmware/host/preview.c',encoding='latin-1').read(); s='static volatile unsigned int fm1_remote_btn;\n'+s
s=s.replace('#include "../src/seq.c"','#define assert(x) ((void)0)\n#include "../src/arranger.c"\nstatic void arrangement_apply(uint32_t s);\n#include "../src/seq.c"')
open('firmware/host/_sim.c','w',encoding='latin-1').write('#define FELUCCA_ARRANGER 1\n#define FELUCCA_PACK 1\n'+s+'\n#include "sim_harness.h"\n#include "sim_api.h"\n')
P
F="--target=wasm32 -O2 -fwrapv -fno-strict-aliasing -ffreestanding -nostdlib -w"
clang $F -I$S/shim -I$S -Ibuild/gen -Ifirmware/src -Ifirmware/hal -c firmware/host/_sim.c -o build/sim.o
clang $F -fno-builtin -c $S/mem.c -o build/mem.o
rm firmware/host/_sim.c
wasm-ld --no-entry --export-memory --export-dynamic --initial-memory=16777216 -z stack-size=131072 build/sim.o build/mem.o -o $S/sim.wasm
