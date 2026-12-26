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
