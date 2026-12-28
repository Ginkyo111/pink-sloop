/* browser simulator: the screen, the panel, the sound, the flash and the editor's protocol of the firmware above */
#define API(n) __attribute__((export_name(#n)))
static uint8_t rgba[240 * 240 * 4];
static float snd[CTL * 2];
static uint32_t boot_frames;
API(sim_nor) uint8_t *sim_nor(void) { return nor; }
API(sim_nor_n) int sim_nor_n(void) { return (int)(fl_erases + fl_progs); }      /* it was written since */
/* power-on, as main.c: fm1_main and felucca_init. nor: 1 MiB as it was left, or all 0xFF */
API(sim_init) void sim_init(void)
{
    uint32_t i;
    pack_open(cv_px);
    for (i = 0; i < G_COUNT; i++) song.g[i] = GP[i].def;
    persist_boot();
    settings_init();
    if (settings.magic != SETTINGS_MAGIC) settings.palette = 0;
    palette_set(settings.palette);
    panel_init();
    for (i = 0; i < G_COUNT; i++) song.g[i] = GP[i].def;
    fm6_init();
    for (i = 0; i < NTRK; i++) {
        track_t *t = &trk[i];
        track_defaults(t);
        if (i < NPART) { set_engine_of(t, TRK_DEF[i][0]); apply_preset_to(t, TRK_DEF[i][1]); t->engine = t->eng_req; }
        track_defaults_steps(t);
    }
    TDRUM->p[P_E0] = DRUM_DEFAULT_KIT;
    song.sel = 0; song.master_q12 = 4096; song.batt_raw = 606;
    groove_sections(0);
    groove_start(GV_FIRST);
    for (i = 0; i < NPART; i++) trk[i].engine = trk[i].eng_req;
    autosave_resume();
    song.g[G_SYNC] = 0; song.g[G_MIDI] = (int16_t)lights_mout; song.g[G_ROUTE] = (int16_t)lights_min;
    song.g[G_CH1] = midi_set[0], song.g[G_CH2] = midi_set[1], song.g[G_CH3] = midi_set[2];
    song.g[G_DRCH] = midi_set[3], song.g[G_CHOTH] = midi_set[4], song.g[G_BEND] = midi_set[5];
    song.g[G_FXCH] = midi_set[6]; song.g[G_DRMAP] = midi_set[7]; song.g[G_CLKOUT] = midi_set[9]; song.g[G_RMCH] = midi_set[8]; song.g[G_FXFADE] = fxfade;
    layers_init();
    go_home();
    ui.force = 1;
    if (wiped) settings_save();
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
/* the screen's meters take the peaks away as they read them: kept a moment for the editor's */
static int32_t pk_held[NTRK];
static void pk_hold(void) { uint32_t i; for (i = 0; i < NTRK; i++) { int32_t p = i == TRK_DRUM ? drums.peak : trk[i].peak, h = pk_held[i] * 3 / 4; pk_held[i] = p > h ? p : h; } }
/* one screen frame; returns 0 while the boot screen shows */
API(sim_frame) int sim_frame(void)
{
    if (boot_frames < 115u) {                           /* 3 s at 30 frames a second */
        splash_frame(boot_frames++ * 11u / 2u);
        if (boot_frames == 115u) { lcd_fill(0, 0, 240, 240, C_BLACK); go_home(); ui.force = 1; }
        to_rgba();
        return 0;
    }
    pk_hold(); ed_service(); ui_input(); ui_leds(); ui_draw(); autosave_tick(); sections_flush(); fm1_ms += 33;
    so_r = so_w; mo_r = mo_w;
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
    for (i = 0; i < CTL * 2u; i++) snd[i] = (float)clamp(o[i], -32768, 32767) / 32768.0f;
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
API(sim_vm) int sim_vm(int k) { return k == 1 ? vm_state : k == 2 ? !!vm_mods[1] | !!vm_mods[0] << 1 : (int)vm_used; }      /* the game or visualiser: its work a picture */
API(sim_playing) int sim_playing(void) { return song.playing; }
API(sim_lights) int sim_lights(void) { return lights_lvl; }
API(sim_midi) void sim_midi(int st, int d1, int d2) { if (mi_w - mi_r < MQ) midi_in_q[mi_w++ % MQ] = (uint32_t)st >> 4 | (uint32_t)st << 8 | (uint32_t)d1 << 16 | (uint32_t)d2 << 24; }
/* the page is about to close, or once in a while: the song in progress into the flash, playing or not */
API(sim_keep) void sim_keep(void) { proj_capture(&autosave_buf); if (autosave_buf.sum != autosave_hash && !st_save(OBJ_AUTOSAVE, &autosave_buf, sizeof autosave_buf)) autosave_hash = autosave_buf.sum; persist_flush_now(); }
/* the editor's protocol: a request (between F0 and F7) in sim_req; its reply, F0 to F7, in sim_rep: its length, or 0 */
static uint8_t rx_last[1024];
static uint32_t rx_n;
static void rx_take(void)
{
    while (so_r != so_w) {
        uint32_t pkt = sx_out_q[so_r % SXQ], cin = pkt & 15u, k, nb = cin == 4u || cin == 7u ? 3u : cin == 6u ? 2u : 1u;
        so_r++;
        for (k = 0; k < nb; k++) {
            uint8_t b = (uint8_t)(pkt >> (8u * (k + 1u)));
            if (b == 0xF0u) rx_n = 0;
            if (rx_n < sizeof rx_last) rx_last[rx_n++] = b;
        }
    }
}
API(sim_req) uint8_t *sim_req(void) { return sx_frame; }
API(sim_rep) uint8_t *sim_rep(void) { return rx_last; }
API(sim_ask) int sim_ask(int n) { uint32_t i; for (i = 0; i < NTRK; i++) { int32_t *p = i == TRK_DRUM ? &drums.peak : &trk[i].peak; if (*p < pk_held[i]) *p = pk_held[i]; } usb.config = 1; sx_frame_len = (uint32_t)n; sx_ready = 1; rx_n = 0; ed_service(); rx_take(); sx_ready = 0; usb.config = 0; return (int)rx_n; }
/* what the lessons follow */
API(sim_new) void sim_new(void) { transport_req = 2; panic_req = (1u << NTRK) - 1u; project_new(); song.sel = 0; drum_lane = 0; vis_on = 0; go_home(); ui.force = 1; }
API(sim_info) int sim_info(int k)
{
    uint32_t i, n = 0;
    if (k >= 8 && k < 11) { for (i = 0; i < NSTEP; i++) n += trk[k - 8].step[i].n != 0; return (int)n; }     /* a track's steps with notes */
    return k == 0 ? (int)(song.sel % NTRK) : k == 1 ? (int)drum_lane : k == 2 ? (kb_grid ? 1 : 0) : k == 3 ? song.g[G_BPM]
         : k == 4 ? (int)song.rec : k == 5 ? trk[1].p[P_CHORD] : k == 6 ? live_sec : 0;
}
API(sim_step) int sim_step(int lane, int st) { return dstep_has(&TDRUM->dstep[st & 63], (uint32_t)lane) ? 1 : 0; }
/* the visualiser alone, over a sound given: n stereo samples in sim_wave (for a film) */
static float wave_in[2048 * 2];
API(sim_wave) float *sim_wave(void) { return wave_in; }
API(sim_film) void sim_film(int style, int theme) { boot_frames = 115; settings.palette = (uint8_t)theme; palette_set((uint32_t)theme); go_home(); vis_open(); vis_style = (uint8_t)(style & 1); ui.force = 1; }
/* one picture of the film: its 512 newest stereo frames are in sim_wave; ms since the last; the beat (1/256); how loud each of
 * the four beams is; which start now (bits), a kick (1), a snare (2) */
API(sim_film_step) void sim_film_step(int ms, int beat, int l0, int l1, int l2, int l3, int hits, int kick)
{
    int l[4] = {l0, l1, l2, l3}; uint32_t i;
    for (i = 0; i < SCOPE_N; i++) scope_buf[(scope_w + i) & (SCOPE_N - 1u)] = (int16_t)(wave_in[2 * i] * 32000.0f), scope_bufr[(scope_w + i) & (SCOPE_N - 1u)] = (int16_t)(wave_in[2 * i + 1] * 32000.0f);
    for (i = 0; i < NPART; i++) trk[i].peak = l[i], trk[i].p[P_MUTE] = 0, trk[i].p[P_LEVEL] = 100;
    drums.peak = l[3]; song.g[G_DRLVL] = 100; vis_hit = (uint8_t)hits; vis_kick_hit = (uint8_t)kick;
    song.playing = 1; clk_beat = (uint32_t)beat / 256u; clk_pos = (uint32_t)beat % 256u * (BEAT_U / 256u);
    fm1_ms += (uint32_t)ms; vis_name_t = 0; ui_draw(); to_rgba();
}
#ifdef SONGS_BUILD
static project_t sim_prj;
API(sim_buf) uint8_t *sim_buf(void) { return (uint8_t *)&sim_prj; }
API(sim_song) int sim_song(int n) { uint32_t i; if ((uint32_t)n >= sizeof SONGS / sizeof SONGS[0]) return 0; project_new(); song_start((uint32_t)n); for (i = 0; i < NPART; i++) trk[i].engine = trk[i].eng_req; proj_capture(&sim_prj); return sizeof sim_prj; }
#endif
