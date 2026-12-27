/* browser simulator: the screen, the panel and the sound of the harness above */
#define API(n) __attribute__((export_name(#n)))
static uint8_t rgba[240 * 240 * 4];
static float snd[CTL * 2];
static uint32_t boot_frames;
API(sim_init) void sim_init(void)
{
    uint32_t i, j;
#if FELUCCA_PACK
    pack_open(cv_px);
#endif
    panel = PANEL_DEFAULT;
    layers_init();
    settings.palette = 0;
    palette_set(0);
    preview_init(); song.batt_raw = 606;
    for (i = 0; i < NPART; i++) {
        set_engine_of(&trk[i], TRK_DEF[i][0]);
        apply_preset_to(&trk[i], TRK_DEF[i][1]);
        trk[i].engine = trk[i].eng_req;
    }
    TDRUM->p[P_E0] = DRUM_DEFAULT_KIT;
    groove_start(GV_FIRST);
    for (i = 0; i < NPART; i++) trk[i].engine = trk[i].eng_req;
    sloop_splash();
}
static void to_rgba(void)
{
    uint32_t i;
    for (i = 0; i < 240u * 240u; i++) {
        uint16_t p = swap16(screen[i]);
        rgba[4 * i] = (uint8_t)((p >> 11) * 255 / 31);
        rgba[4 * i + 1] = (uint8_t)(((p >> 5) & 63) * 255 / 63);
        rgba[4 * i + 2] = (uint8_t)((p & 31) * 255 / 31);
        rgba[4 * i + 3] = 255;
    }
}
API(sim_rgba) uint8_t *sim_rgba(void) { return rgba; }
/* one screen frame; returns 0 while the boot screen shows */
API(sim_frame) int sim_frame(void)
{
    if (boot_frames < 115u) {                           /* 3 s at 30 frames a second */
        splash_frame(boot_frames++ * 11u / 2u);
        if (boot_frames == 115u) {
            lcd_fill(0, 0, 240, 240, C_BLACK);
            go_home();
            ui.force = 1;
        }
        to_rgba();
        return 0;
    }
    ui_input(); ui_leds(); ui_draw(); fm1_ms += 33;
    to_rgba();
    return 1;
}
API(sim_audio) float *sim_audio(void)                  /* CTL stereo samples; the sequencer runs with it */
{
    static int32_t o[CTL * 2];
    uint32_t i;
    mix_block(o, CTL);
    for (i = 1; i < CTL; i += 2u) {
        scope_bufr[scope_w & (SCOPE_N - 1u)] = vis_tap[2u * i + 1u];
        scope_buf[scope_w++ & (SCOPE_N - 1u)] = vis_tap[2u * i];
    }
    for (i = 0; i < CTL * 2u; i++)
        snd[i] = (float)clamp(o[i], -32768, 32767) / 32768.0f;
    return snd;
}
API(sim_ctl) int sim_ctl(void) { return CTL; }
API(sim_rate) int sim_rate(void) { return FS; }
API(sim_button) void sim_button(int b, int down)
{
    uint32_t m = 1u << panel.btn[b];
    if (down) { edges_btn |= m; fm1_in.buttons |= m; }
    else fm1_in.buttons &= ~m;
}
API(sim_key) void sim_key(int k, int down) { if (down) fm1_in.notes |= 1u << k; else fm1_in.notes &= ~(1u << k); }
API(sim_knob) void sim_knob(int e, int d) { encs[panel.enc[e]] += d; }
/* 0 off, 1 backlight, 2 lit, 4 the glow, 3 the black keys' weaker backlight: buttons by B_ index, then the 27 keys from 14 */
API(sim_led) int sim_led(int i)
{
    int id = i < 14 ? panel.btn[i] : i, p, r;
    for (p = 0; p < 11; p++)
        for (r = 1; r < 5; r++)
            if (FM1_KEYMAP[r][p] == id) {
                if (fm1_led[p] >> r & 1) return 2;
                if (fm1_led_dim[p] >> r & 1) return 4;
                if (fm1_led_bg[p] >> r & 1) return fm1_led_soft[p] >> r & 1 ? 3 : 1;
                return 0;
            }
    return 0;
}
API(sim_style) void sim_style(int th, int v) { settings.palette = th; palette_set(th); if (v >= 0) { if (!vis_shown()) vis_open(); vis_style = v & 1; } ui.force = 1; }
API(sim_playing) int sim_playing(void) { return song.playing; }
API(sim_lights) int sim_lights(void) { return lights_lvl; }
/* for the app: notes from a MIDI keyboard; the songs it offers; a project in and out; what the lesson follows */
API(sim_midi) void sim_midi(int st, int d1, int d2) { if (mi_w - mi_r < MQ) midi_in_q[mi_w++ % MQ] = (uint32_t)st >> 4 | (uint32_t)st << 8 | (uint32_t)d1 << 16 | (uint32_t)d2 << 24; }
#define PROJ_HOST
#include "../src/project.c"
static project_t sim_prj;
static void sim_stop(void) { transport_req = 2; panic_req = (1u << NTRK) - 1u; }
static void sim_ready(void) { uint32_t i; for (i = 0; i < NPART; i++) trk[i].engine = trk[i].eng_req; sync_reload = 1; vis_on = 0; go_home(); ui.force = 1; }
API(sim_buf) uint8_t *sim_buf(void) { return (uint8_t *)&sim_prj; }
API(sim_size) int sim_size(void) { return sizeof sim_prj; }
API(sim_take) void sim_take(void) { proj_capture(&sim_prj); }
API(sim_load) int sim_load(int n)
{
    static project_t q;
    if (!proj_import(&q, &sim_prj, n)) return 0;
    sim_stop(); proj_apply(&q, 1); song.sel = q.sel < NTRK ? q.sel : 0u; sim_ready();
    return 1;
}
API(sim_new) void sim_new(void) { uint32_t i; sim_stop(); for (i = 0; i < NTRK; i++) track_defaults_steps(&trk[i]); song.sel = 0; drum_lane = 0; sim_ready(); }
API(sim_info) int sim_info(int k) { return k == 0 ? (int)(song.sel % NTRK) : k == 1 ? (int)drum_lane : k == 2 ? (kb_grid ? 1 : 0) : song.g[G_BPM]; }
API(sim_step) int sim_step(int lane, int st) { return dstep_has(&TDRUM->dstep[st & 63], (uint32_t)lane) ? 1 : 0; }
#ifdef SONGS_BUILD
API(sim_song) int sim_song(int n) { uint32_t i; if ((uint32_t)n >= sizeof SONGS / sizeof SONGS[0]) return 0; sim_new(); song_start((uint32_t)n); for (i = 0; i < NPART; i++) trk[i].engine = trk[i].eng_req; proj_capture(&sim_prj); return sizeof sim_prj; }
#endif
