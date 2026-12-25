/* SPDX-License-Identifier: GPL-3.0-only */
/* PINK SLOOP: the house groove as section B (project.c house_section), on the flash image of editor_host.c:
 * put there once, never over a section saved by the player, not again after an ERASE */
#include "fm1_flash_id.h"
#include "editor_host.c"
static int fails;
static void ck(int ok, const char *what) { printf("  %s %s\n", ok ? "ok  " : "FAIL", what); fails += !ok; }
static void power_on(void)                      /* RAM lost, the flash kept; as main.c felucca_init */
{
    uint32_t i;
    memset(proj_slot, 0xA5, sizeof proj_slot);
    sec_dirty = 0, live_sec = -1, autosave_hash = 0, song.playing = 0, transport_req = 0;
    persist_boot();
    project_new();
    transport_req = 0;
    house_start();
    for (i = 0; i < NPART; i++) trk[i].engine = trk[i].eng_req;
    house_section();
    autosave_resume();
}
int main(void)
{
    static project_t house, mine, now, slot_a;
    harness_init();
    memset(nor, 0xFF, sizeof nor);
    power_on();
    proj_capture(&house);
    ck(project_used(1) && !project_used(0) && !project_used(2) && !project_used(3), "a new FM-1: the groove is section B alone");
    sections_write();
    ck(!sec_dirty && st_load(OBJ_PROJECT0 + 1, &now, sizeof now) == (int)sizeof now, "written to flash");
    /* the player's own work in A and as the working project, B never used (an FM-1 updated) */
    memset(nor, 0xFF, sizeof nor);
    power_on();
    sec_dirty = 0;
    project_new(); transport_req = 0;
    song.g[G_BPM] = 100; trk[0].p[P_LEVEL] = 77;
    proj_capture(&mine);
    project_save(0);
    slot_a = proj_slot[0];
    st_save(OBJ_AUTOSAVE, &mine, sizeof mine);
    power_on();
    proj_capture(&now);
    ck(!memcmp(&now, &mine, sizeof now) && !memcmp(&proj_slot[0], &mine, sizeof mine), "the working project and section A as they were");
    ck(project_used(1), "the groove added as section B");
    sections_write();
    power_on();
    ck(project_used(1) && !sec_dirty, "still there at the next power-on, not written again");
    project_load(1);
    transport_req = 0;
    proj_capture(&now);
    ck(!memcmp(now.t, house.t, sizeof now.t) && song.g[G_BPM] == 124 && song.g[G_SWING] == 24, "loaded: the groove, 124 BPM");
    proj_apply(&mine, 1);
    proj_capture(&mine);
    project_save(1);
    power_on();
    ck(!memcmp(&proj_slot[1], &mine, sizeof mine) && !sec_dirty, "B saved over by the player: never touched");
    project_erase(1);
    power_on();
    ck(!project_used(1) && !sec_dirty, "B erased: stays empty");
    ck(!memcmp(&proj_slot[0], &slot_a, sizeof slot_a) && !fl_bad, "A kept, no flash access out of range");
    printf("house section %s\n", fails ? "FAILED" : "PASS");
    return fails != 0;
}
