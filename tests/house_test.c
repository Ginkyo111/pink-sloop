/* SPDX-License-Identifier: GPL-3.0-only */
/* PINK SLOOP: the grooves as sections A to D (project.c groove_sections), on the flash image of editor_host.c:
 * put there once, never over a section saved by the player, not again after an ERASE */
#define PINK_KEEP 1                                 /* (project.c persist_boot: no fresh start here, simulator/render/fresh.js has it) */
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
    groove_sections(0);
    groove_start(GV_FIRST);
    for (i = 0; i < NPART; i++) trk[i].engine = trk[i].eng_req;
    autosave_resume();
}
int main(void)
{
    static project_t house, mine, now, slot_a;
    harness_init();
    memset(nor, 0xFF, sizeof nor);
    power_on();
    proj_capture(&house);
    {
        static const char *const SND[4][3] = {{"808 BOOM", "TRAP BELL", "DARK STR"}, {"FUNK BASS", "M1 PIANO", "HOUSE ORGN"},
                                              {"UP BASS", "LOFI KEYS", "LOFI FLUTE"}, {"REESE", "ATMOS PAD", "FM PLUCK"}};
        static const char *const KIT[4] = {"TRAP", "909", "BOOMBAP", "JUNGLE"};
        static const int BPM[4] = {140, 124, 90, 174};
        uint32_t i, k;
        int ok = 1;
        for (i = 0; i < 4; i++) {
            ok &= project_used(i) && proj_slot[i].g[G_BPM] == BPM[i] && str_eq(DRUM_KIT_NAMES[pt_get(&proj_slot[i].t[3], P_E0)], KIT[i]);
            for (k = 0; k < 3; k++)
                ok &= str_eq(ENGINES[proj_slot[i].t[k].engine]->presets[proj_slot[i].t[k].preset].name, SND[i][k]);
        }
        ck(ok, "a new FM-1: trap, house, boom bap, drum and bass in A to D, each with its sounds, kit and tempo");
        ck(song.g[G_BPM] == 124, "house plays first");
    }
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
    ck(project_used(1) && project_used(2) && project_used(3), "the grooves added as B, C, D");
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
    ck(project_used(0) && project_used(3), "(before STYLE)");
    ck(!memcmp(&proj_slot[0], &slot_a, sizeof slot_a) && !fl_bad, "A kept, no flash access out of range");
    {   /* SAVE > TOOLS > STYLE: KNOB 3, one detent asks, the next one does it; not while playing */
        uint32_t i;
        for (i = 0; i < NPAGES && !(PAGES[i].id[3] == G_NEWPRJ && PAGES[i].scope == SC_GLOBAL); i++)
            ;
        ui.home = 0, ui.page = (uint8_t)i, ui.arm = 0;
        song.playing = 1;
        edit_param(2, 1), edit_param(2, 1);
        ck(!memcmp(&proj_slot[0], &slot_a, sizeof slot_a), "STYLE while playing: nothing");
        song.playing = 0, transport_req = 0, ui.arm = 0;
        edit_param(2, 1);
        ck(!memcmp(&proj_slot[0], &slot_a, sizeof slot_a) && !project_used(1), "one detent: asks only");
        edit_param(2, 1);
        ck(proj_slot[0].g[G_BPM] == 140 && proj_slot[1].g[G_BPM] == 124 && proj_slot[2].g[G_BPM] == 90 && proj_slot[3].g[G_BPM] == 174 &&
           project_used(0) && project_used(1) && project_used(2) && project_used(3) && song.g[G_BPM] == 140, "the second: the four styles over A to D, trap plays");
        ck(!memcmp(house.t, proj_slot[1].t, sizeof house.t), "house as at the first power-on");
        sections_write();
        power_on();
        ck(proj_slot[0].g[G_BPM] == 140 && !sec_dirty && !fl_bad, "still there after a power-off");
    }
    printf("house section %s\n", fails ? "FAILED" : "PASS");
    return fails != 0;
}
