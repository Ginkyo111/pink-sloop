# firmware/host/_sim.c: the firmware's sources for the browser, their flash (as tests/editor_host.c has it) and the harness
s=open('firmware/host/preview.c',encoding='latin-1').read()
i=s.index('static uint8_t transfer['); s=s[:i]
s=s.replace('static uint8_t user_flash[4][0x14000];\n#define SMP_USER_XIP(k) (user_flash[(k) & 3u])\n','''static uint8_t nor[0x100000] __attribute__((aligned(4096)));
#define FL_JEDEC_OK(id) 1\n#define SMP_USER_XIP(k) ((const uint8_t *)nor + SMP_USER_OFF((uint32_t)(k)))
#define FM6_BANK_XIP(copy) ((const uint8_t *)nor + st_sector(OBJ_FM6BANK, copy) + ST_PAYLOAD_OFF)
#define ST_XIP_PTR(off) ((const uint8_t *)nor + (off))
''')
s=s.replace('#include "../src/seq.c"','#include "../src/arranger.c"\n#include "../src/seq.c"')
h=open('simulator/src/sim_harness.h').read()
a=h.index('static uint32_t saves, loads, erases;'); b=h.index('#include "../src/ui_song.c"'); c=h.index('#include "../src/splash.c"')
h=h[:a]+h[b:c]
e=open('tests/editor_host.c').read(); f=e[e.index("/* ---- felucca.c's flash part"):e.index('/* ---- the harness: frames, replies */')].replace('../firmware/src/','../src/')
open('firmware/host/_sim.c','w',encoding='latin-1').write('/* the whole FM-1 of the browser: the firmware with its flash (a RAM image, kept by the page) and the editor\'s protocol */\n#define FELUCCA_ARRANGER 1\n#define FELUCCA_PACK 1\n#define FELUCCA_FLASH 1\n#define FELUCCA_OTA 1\n#define assert(x) ((void)0)\nstatic volatile unsigned int fm1_remote_btn;\n'+s+h+f+'#include "songs.h"\n#include "sim_api.h"\n')
