/* SPDX-License-Identifier: GPL-3.0-only */
/* LIVE screens, 240 x 240, in a teenage-engineering-like style: black, four colours (one per
 * track and per knob: blue, green, yellow, orange), white for what you touch, red for recording,
 * big numbers, lowercase labels, four dials at the bottom that show what KNOB 1..4 do.
 * Screens: TRACKS (the performance view), DRUMS (GRID / KIT, pads that flash on each hit), the
 * LAYERS (a function button held: what the 16 white keys and the knobs do now), HOLD (a hold to
 * confirm: clear, save), REC (armed / free take). Every band is drawn into the canvas only when its
 * signature changed. */
static uint8_t drum_page, drum_cursor;   /* drum_page: 0 GRID, 1 KIT, 2 SOUND (2.7: a sound's TUNE, DECAY) */
#define drum_lane pen_lane                 /* (2.7.1) one drum sound picked everywhere: the GRID, SOUND, the SEQ layer, a pad
                                            * played (seq.c pen_lane) */
/* (2.7.1) the black keys pick the drum sound on the GRID page and in the SEQ layer (the pages: OCT- / OCT+), never heard;
 * the same key again: the other sound of its pair. F#3 .. F#5: KICK / KICK 2, SNARE / SNARE 2, RIM, CLAP, HAT / PEDAL,
 * OPEN HAT, LOW TOM / HI TOM, CRASH, RIDE, SHAKER / CONGA, COWBELL */
static const uint8_t DRUM_BLACK[11][2] = {{0, 1}, {2, 8}, {7, 7}, {3, 3}, {4, 6}, {5, 5}, {9, 10}, {11, 11}, {12, 12},
                                          {13, 14}, {15, 15}};
UI_SMALL static int32_t drum_black_of(uint32_t k)       /* key k: its black key 0..10, -1 a white key */
{
    uint32_t i;
    for (i = 0; i < 11u; i++)
        if (PUNCH_BLACK[i] == k)
            return (int32_t)i;
    return -1;
}
UI_SMALL static uint32_t drum_black_key(uint32_t lane)    /* the key of the black key a sound is on */
{
    uint32_t i;
    for (i = 0; i < 11u; i++)
        if (DRUM_BLACK[i][0] == lane || DRUM_BLACK[i][1] == lane)
            return PUNCH_BLACK[i];
    return PUNCH_BLACK[0];
}
UI_SMALL static void drum_black_pick(uint32_t b)          /* black key b: its sound, or the other of its pair */
{
    const uint8_t *g = DRUM_BLACK[b % 11u];
    pen_lane = pen_lane == g[0] && g[1] != g[0] ? g[1] : g[0];
    ui_say("SOUND ", LANE_NAME[pen_lane]);
    ui.force = 1;
}
UI_SMALL static void drum_hear(uint32_t lane) { if (drum_preview) audition_lane(lane); }   /* (2.7.1) menu DRUM PREVIEW */
static void trk_short_name(uint32_t c, char *b);
UI_SMALL static int on_drum_page(void) { return cur_page()->scope == SC_DRUM; }

/* ---------------------------------------------------------------- style --- */
/* TE_G1 .. TE_G4: the greys (tiles, empty steps, labels, secondary text), gfx.c (2.7: on a theme's background) */
/* recording, erasing; grey too in a look all in greys */
UI_SMALL __attribute__((noinline)) static uint16_t te_red(void) { return look_calm(128) ? RGB(150, 150, 150) : RGB(255, 44, 52); }
#define TE_RED te_red()
/* TE_COL, TE_MID, TE_DIM: the tracks' colours, gfx.c (2.7: a theme may set them) */
#define TE_DRUM TE_COL[3]

UI_SMALL static void te_disc(int32_t cx, int32_t cy, int32_t r, uint16_t c)     /* filled circle */
{
    jg_oval(cx * 16 + 8, cy * 16 + 8, r * 16 + 8, r * 16 + 8, 0, c == pal_bg ? C_INK : c);
}
/* a dial: a 270-degree ring (lit up to the value), a pointer; ratio 0..1000, -1 = a plain ring */
UI_SMALL static void te_dial(int32_t cx, int32_t cy, int32_t r, int32_t ratio, uint16_t c, uint16_t dim)
{
    /* 0 a cap and its ring, 1 the ring alone, 2 a large cap, 3 points, 4 a needle, 5 a gauge */
    int32_t i, end = ratio < 0 ? 768 : ratio * 768 / 1000, p, st = look ? look->dial : 0, dot = st == 3 ? 30 : st == 4 ? 14 : 21;
    uint16_t body = jg_mix(pal[0], c, 40);
    if (st == 5) {
        cv_gauge(cx - 22, cy, 44, ratio, c, 1);
        return;
    }
    if (!st || st == 2)
        vj_disc(cx, cy, r - 4 + st * 2, jg_mix(body, VJ_WHITE, 50), jg_mix(body, 0, 150));     /* the cap, lit from above */
    for (p = 0; p < 2 && st != 2; p++)
        for (i = p ? 0 : st == 3 ? 0 : end; i <= (p ? end : 768); i += st == 3 ? 96 : 14) {      /* the groove, then the lit part */
            uint32_t a = (uint32_t)(384 + i) & 1023u;
            jg_oval(cx * 16 + 8 + (jg_cos(a) * r >> 11), cy * 16 + 8 + (jg_sin(a) * r >> 11), dot, dot, 0,
                    p ? jg_mix(jg_mix(c, pal_bg, 110), jg_mix(c, VJ_WHITE, 50), end ? i * 256 / end : 0) : jg_mix(dim, pal_bg, 90));
        }
    if (ratio >= 0) {
        uint32_t a = (uint32_t)(384 + end) & 1023u;
        int32_t co = jg_cos(a), si = jg_sin(a), ex = cx * 16 + 8 + (co * r >> 11), ey = cy * 16 + 8 + (si * r >> 11);
        p = st == 4 ? 0 : r - 9;
        jg_line(cx * 16 + 8 + (co * p >> 11), cy * 16 + 8 + (si * p >> 11), cx * 16 + 8 + (co * (r - 5) >> 11), cy * 16 + 8 + (si * (r - 5) >> 11), 14, C_WHITE);
        if (st < 3)
            jg_oval(ex, ey, 26, 26, 0, C_WHITE);
    }
}
UI_SMALL static void te_play_icon(int32_t x, int32_t y, int playing, uint16_t c)
{
    int32_t i;
    if (playing)
        for (i = 0; i < 12; i++)
            cv_rect(x + i, y + i / 2, 1, 14 - i / 2 * 2, c ? c : C_WHITE);   /* a triangle */
    else
        cv_card(x, y + 1, 12, 12, 3, c ? c : TE_G4);
}
UI_SMALL static uint32_t studio_hash(uint32_t h, const char *p)
{ while (*p) h = h * 31u + (uint8_t)*p++; return h; }
UI_SMALL static void te_lower(char *d, const char *s, uint32_t n)
{
    uint32_t i;
    for (i = 0; i + 1u < n && s[i]; i++)
        d[i] = s[i] >= 'A' && s[i] <= 'Z' ? (char)(s[i] + 32) : s[i];
    d[i] = 0;
}
UI_SMALL static void te_text_c(int32_t cx, int32_t y, const char *s, uint16_t c)   /* centred on cx */
{
    cv_text(cx - text_w(&FONT_S, s) / 2, y, &FONT_S, s, c);
}

/* the dial strip: KNOB 1..4, label + value under each (a dial with no label: an empty column); a
 * message replaces it */
static uint8_t te_dial_of;               /* the four knobs are about: 0 the selected track, 1 a track each, 2 the whole mix */
UI_SMALL __attribute__((noinline)) static void te_dials(int32_t y0, const char *const lab[4], const char *const val[4], const int32_t ratio[4],
                     uint32_t sig, uint32_t *cache)
{
    uint32_t k;
    sig = studio_hash(sig, ui.msg_t ? ui.msg : "");
    for (k = 0; k < 4u; k++) {
        sig = studio_hash(sig * 7u + (uint32_t)ratio[k] + (ui.hot_t && ui.hot_col == k) * 5003u, lab[k]);
        sig = studio_hash(sig, val[k]);
    }
    if (!ui.force && sig == *cache)
        return;
    *cache = sig;
    cv_begin(240, ui.msg_t ? 240u - (uint32_t)y0 : 40u, C_BLACK);
    if (ui.msg_t) {                                     /* a message: a white bar */
        cv_tile(4, 12, 232, 30, C_HI);
        cv_text((240 - text_w(&FONT_S, ui.msg)) / 2, 19, &FONT_S, ui.msg, C_BLACK);
        cv_blit(0, (uint32_t)y0);
        return;
    }
    for (k = 0; k < 4u; k++) {
        int32_t cx = 30 + 60 * (int32_t)k;
        if (!lab[k][0])
            continue;
        uint16_t c = te_dial_of == 2u ? MIX_COL[k] : TE_COL[te_dial_of ? k : song.sel & 3u];
        te_dial(cx, 14, 11, ratio[k], c, jg_mix(pal_bg, c, 85));
        te_text_c(cx, 26, lab[k], ui.hot_t && ui.hot_col == k ? c : TE_G3);
    }
    cv_blit(0, (uint32_t)y0);
    cv_begin(240, 16, C_BLACK);                         /* the values: white while turned */
    cv_oy = -40;
    for (k = 0; k < 4u; k++) {
        te_text_c(30 + 60 * (int32_t)k, 39, val[k], ui.hot_t && ui.hot_col == k ? C_WHITE : TE_G4);
    }
    cv_oy = 0;
    cv_blit(0, (uint32_t)y0 + 40u);
}

UI_SMALL static void studio_open(uint32_t scope)
{
    uint32_t i;
    if (scope == SC_SONG && rec_wait)
        rec_wait = 0;                                   /* (an arm does not follow into the song page) */
    for (i = 0; i < NPAGES; i++) if (PAGES[i].scope == scope) {
        ui.page = (uint8_t)i; song.seq_mode = 0; ui.force = 1;
        ui.msg_t = 0; ui.entry_open = 0; return;
    }
}
/* LIVE: REC, on any page. One record arm, on the selected track (it follows ALGORITHM). No
 * click (seq.c): playing, recording starts at once; stopped, REC arms and the first note
 * starts the loop (or, in an empty project, a free take that REC closes: seq.c ft_close).
 * REC again stops recording / cancels the arm (playback continues). */
UI_SMALL static void rec_toggle(void)
{
    if (ft_owns_press())
        return;
    if (song.playing && arrangement_enabled) {
        ui_message("STOP THE SONG FIRST");
        return;
    }
    if (song.rec || rec_wait) {
        song.rec = 0;
        rec_wait = 0;
        ui_message("REC OFF");
        return;
    }
    arrangement_enabled = 0;
    if (song.playing)
        rec_begin();                    /* playing: record now */
    else
        rec_wait = 1;                   /* stopped: the first note starts it */
}

/* the rule under the top bar, rows y and y + 1: how far the loop of the selected track is (a song: its section), a gap at each bar */
UI_SMALL static void head_line(int32_t y)
{
    static uint32_t cache;
    const arr_entry_t *e = &arrangement.entry[arrangement_clock.index % ARR_STEPS];
    uint32_t song_on = arrangement_clock.running, len = song_on ? e->bars * 16u : (uint32_t)clamp(TSEL->p[P_SLEN], 1, NSTEP), k;
    uint32_t pos = song_on ? arrangement_clock.bar * 16u + arrangement_clock.phase / (FS * 15u) : TSEL->seq_idx % len;
    int32_t w = song.playing ? (int32_t)((pos + 1u) * 240u / len) : 0;
    uint32_t sig = ((uint32_t)w * 1031u + len) * 1031u + (uint32_t)y;
    if (!ui.force && sig == cache)
        return;
    cache = sig;
    cv_begin(240, 2, C_BLACK);
    cv_rect(0, 0, 240, 2, pal[0]);
    cv_rect(0, 0, w, 2, RGB(160, 160, 160));           /* (grey on every page and in every theme) */
    for (k = 16; k < len && len <= 256u; k += 16u)
        cv_rect((int32_t)(k * 240u / len) - 1, 0, 2, 2, C_BLACK);
    if (w)
        cv_rect(w - 3, 0, 3, 2, C_WHITE);
    cv_blit(0, y);
}
/* the place: "bar.beat/bars" in the loop of track t (1.1 .. ), in a song "bar/bars" of its section */
UI_SMALL static void loop_pos(const track_t *t, char *b)
{
    if (arrangement_clock.running) {
        fmt_int(b, arrangement_clock.bar + 1);
        str_cpy(b + str_len(b), "/", 2);
        fmt_int(b + str_len(b), arrangement.entry[arrangement_clock.index % ARR_STEPS].bars);
        return;
    }
    uint32_t len = (uint32_t)clamp(t->p[P_SLEN], 1, NSTEP), s = t->seq_idx % len, k;
    fmt_int(b, (int32_t)(s / 16u + 1u));
    k = str_len(b);
    b[k] = '.';
    b[k + 1] = (char)('1' + (s % 16u) / 4u);
    b[k + 2] = 0;
    if (len > 16u)
        b[k + 2] = '/', b[k + 3] = (char)('0' + (len + 15u) / 16u), b[k + 4] = 0;
}

/* the top bar, one and the same grid on every screen: the BPM (its own type), the selected track's
 * picture, play / stop (red while recording), the place in the loop, the section's letter (TRACKS), the battery at the right. Its rows
 * never change: nothing in it moves from a screen to the next */
static int32_t batt_shown(void);   /* ui_draw.c */
UI_SMALL static uint32_t head_sig(void)
{
    return song.playing * 3u + (song.playing ? (TSEL->seq_idx / 4u) * 7919u : 0u) + arrangement_enabled * 5u + song.rec * 1999u +
           (arrangement_clock.running ? arrangement_clock.index * 641u + arrangement_clock.bar * 10007u + arrangement_clock.phase / (FS * 60u) * 52361u + 1u : 0u) +
           (song.rec ? cv_glow * 88883u : 0u) +
           song.sel * 13131u + (uint32_t)batt_shown() * 7777u + (usb.config && !usb.suspended) * 99991u;
}
/* the tracks' pictures (TRK_ART), small, a bit a point, 15 x 13: bars, a wave, a record, the drum */
static const uint16_t HEAD_ART[4][13] = {
    {0x0700, 0x0700, 0x0700, 0x0770, 0x0770, 0x0770, 0x7770, 0x7770, 0x7777, 0x7777, 0x7777, 0x7777, 0x7777},
    {0x0000, 0x1C00, 0x3E00, 0x3600, 0x6300, 0x6303, 0x6303, 0x0303, 0x0186, 0x0186, 0x00DC, 0x00F8, 0x0070},
    {0x03E0, 0x0FF8, 0x1E34, 0x19CC, 0x3BEE, 0x3776, 0x3636, 0x3776, 0x3BEE, 0x19CC, 0x163C, 0x0FF8, 0x03E0},
    {0x6003, 0x3006, 0x180C, 0x0C18, 0x0FF8, 0x3FFE, 0x0FF8, 0x6003, 0x780F, 0x7FFF, 0x7FFF, 0x3FFE, 0x0FF8}};
/* the level of the mix in decibels: a column 3 points wide in the left margin, before the BPM, its last 30 dB (before the
 * volume knob, as the scope). vu: 0..48 (48: 0 dB) */
static uint8_t vu;
static int32_t vis_lvl(int32_t a);                      /* ui_vis.c */
UI_SMALL static void vu_tick(void)                      /* once a frame: up at once, down 33 dB a second */
{
    static uint32_t t0;
    uint32_t i, w = scope_w;
    int32_t pk = 0, v;
    for (i = 0; i < 512u; i += 2u) {
        int32_t a = scope_buf[(w + i) & (SCOPE_N - 1u)], b = scope_bufr[(w + i) & (SCOPE_N - 1u)];
        a = a < 0 ? -a : a, b = b < 0 ? -b : b;
        pk = a > pk ? a : pk, pk = b > pk ? b : pk;
    }
    v = look_calm(4) ? 0 : vis_lvl(pk) * 48 / 1000;
    if (v >= (int32_t)vu)
        vu = (uint8_t)v, t0 = fm1_ms;
    else if (fm1_ms - t0 >= 30u)
        vu--, t0 = fm1_ms;
}
UI_SMALL __attribute__((noinline)) static void head_bar(char tile, uint16_t tc)
{
    enum { y = 1 };
    char b[12];
    int32_t lvl = batt_shown(), k, usb_on = usb.config && !usb.suspended;
    const uint8_t *g = look_art(song.sel & 3u);
    for (k = 0; k < 13 * 15; k++) {                     /* the selected track's picture */
        if (g ? art_bit(g + 72 + k / 15 * 2, (uint32_t)k % 15u) : HEAD_ART[song.sel & 3u][k / 15] >> (14 - k % 15) & 1u)
            cv_rect(84 + k % 15, y + 2 + k / 15, 1, 1, TE_COL[song.sel & 3u]);
    }
    te_play_icon(104, y + 1, song.playing, !song.rec ? 0u : (song.rec >> song.sel) & 1u ? jg_mix(TE_RED, C_WHITE, cv_glow * 80) : jg_mix(TE_RED, 0, 110));    /* (red: it records, lighter on the beats; dark: another track does) */
    if (song.playing)                                   /* bar.beat in the selected track's loop */
        loop_pos(TSEL, b);
    cv_text(122, y + 1, &FONT_S, song.playing ? b : arrangement_enabled ? "song" : "loop", song.playing ? C_WHITE : TE_G3);
    if (arrangement_clock.running) {                    /* a song: its section > the next (a square: the end), winking in the last bar */
        uint32_t i = arrangement_clock.index % ARR_STEPS, n = i + 1u < arrangement.count ? i + 1u : arrangement.loop ? 0u : ARR_STEPS;
        int wink = arrangement_clock.bar + 1u >= arrangement.entry[i].bars && (arrangement_clock.phase / (FS * 60u) & 1u);
        tile = (char)('A' + arrangement.entry[i].scene), tc = MIX_COL[arrangement.entry[i].scene & 3u];
        cv_text(185, y + 1, &FONT_S, ">", TE_G3);
        if (n == ARR_STEPS) {
            cv_rect(194, y + 5, 7, 7, wink ? TE_G2 : C_WHITE);
        } else {
            b[0] = (char)('A' + arrangement.entry[n].scene), b[1] = 0;
            cv_text(193, y + 1, &FONT_S, b, wink ? TE_G2 : MIX_COL[arrangement.entry[n].scene & 3u]);
        }
    }
    if (tile) {
        b[0] = tile, b[1] = 0;
        cv_tile(168, y, 16, 17, tc);
        cv_text(172, y + 1, &FONT_S, b, C_BLACK);
    }
    /* the battery, as high as the track's tile: how full it is, a point about 4 %, behind its percentage (a bolt while the
     * USB feeds it), in the theme's colours */
    g = look_art(4);
    if (g) {
        for (k = 0; k < 32 * 17; k++)
            if (art_bit(g, (uint32_t)k))
                cv_rect(204 + k % 32, 1 + k / 32, 1, 1, C_AMB);
    } else {
        cv_card(204, 1, 30, 17, 4, C_AMB);
        cv_card(205, 2, 28, 15, 4, C_INK);
        cv_rect(234, 6, 2, 7, C_AMB);
    }
    k = g ? look->arts : 0;
    if (k & 64)
        lvl = -1;
    else if (usb_on) {
        for (k = 0; k < 5; k++)
            cv_rect(220 - k / 2, 4 + k, 3, 1, C_WHITE), cv_rect(220 - k / 2, 10 + k, 3, 1, C_WHITE);
        cv_rect(217, 8, 6, 2, C_WHITE);
    } else if (lvl >= 0 && !(k & 32)) {
        fmt_int(b, lvl);
        if (lvl < 100)
            str_cpy(b + str_len(b), "%", 2);
        cv_text(219 - text_w(&FONT_S, b) / 2, y + 1, &FONT_S, b, C_WHITE);
    }
    for (k = 0; k < 32 * 17; k++) {                     /* (the figures stay white, on a deeper fill) */
        int32_t x = k % 32 - 3;
        uint16_t *q = cv_px + (1 + k / 32) * 240 + 207 + x;
        if (*q != swap16(C_WHITE) && (g ? (int)art_bit(g + 68, (uint32_t)k) : (uint32_t)x < 24u && k / 32 - 3u < 11u)) {
            if (x * 100 < lvl * 24)
                *q = swap16(jg_mix(0, lvl < 15 && !usb_on ? TE_RED : jg_mix(pal_low, pal_top, x < 0 ? 0 : x * 9), 170));
            else if (g)
                *q = swap16(TE_G1);
        }
    }
}
UI_SMALL static void head_vu(int32_t h, int alone)      /* h: the header's rows; alone: the column by itself, when it moved */
{
    static uint8_t was;
    int32_t n = clamp(((int32_t)vu - 18) * (h - 2) / 30, 0, h - 2);
    if (alone && vu == was)
        return;
    was = vu;
    if (alone)
        cv_begin(3, (uint32_t)h, C_BLACK);
    cv_rect(0, 1, 3, h - 2, RGB(40, 40, 40));
    cv_rect(0, h - 1 - n, 3, n, RGB(185, 185, 185));
    if (alone)
        cv_blit(0, 0);
}
/* the header of the live screens: the bar, the BPM large, the beat lights, the screen's name */
UI_SMALL __attribute__((noinline)) static void te_header(const char *title, uint16_t tc, uint32_t *cache, int32_t sect)
{
    char b[12];
    uint32_t len = (uint32_t)clamp(TSEL->p[P_SLEN], 1, NSTEP), last = song.playing && len > 16u && TSEL->seq_idx / 16u == (len - 1u) / 16u;
    uint32_t beat = clk_beat, k, playing = song.playing, click = song.rec && song.g[G_CLOCK] != 0;
    uint32_t sig = studio_hash((uint32_t)song.g[G_BPM] * 7u + (playing ? beat * 131u : 0u) + (uint32_t)song.g[G_CLOCK] * 77u +
                               (ui.bpm_t != 0) * 104729u + song.solo * 37u, title);
    head_line(38);
    sig = sig * 31u + tc + head_sig();
    sig = sig * 31u + (uint32_t)(sect + 1) * 211u;    /* (2.7.2) the section A..D badge */
    if (!ui.force && sig == *cache) {
        head_vu(38, 1);
        return;
    }
    *cache = sig;
    cv_begin(240, 38, C_BLACK);
    head_vu(38, 0);
    fmt_int(b, song.g[G_BPM]);
    cv_text(8, 4, &FONT_L, b, ui.bpm_t ? C_WHITE : TE_G4);
    head_bar(sect >= 0 ? (char)('A' + (sect & 3)) : 0, jg_mix(pal_bg, MIX_COL[sect & 3], playing ? 256 : 170));
    for (k = 0; k < 4u; k++)                           /* the four beats of the bar */
        if (playing && beat % 4u == k) {
            jg_oval((108 + (int32_t)k * 11) * 16, 28 * 16, 60, 60, 0, k ? C_WHITE : TE_RED);      /* (pink: the loop's last bar) */
        } else {
            jg_oval((108 + (int32_t)k * 11) * 16, 28 * 16, 52, 52, 0, last ? TE_COL[0] : TE_G2);
        }
    if (click || song.solo)                             /* (the click is on; a track is alone) */
        title = click ? "click" : "solo", tc = C_WHITE;
    cv_text(236 - text_w(&FONT_S, title), 20, &FONT_S, title, tc);
    cv_blit(0, 0);
}

/* --------------------------------------------------------------- TRACKS --- */
/* swing, MPC style: "62%" */
UI_SMALL static void swing_str(char *b, int32_t v)            /* 0 straight .. 100 the most (params.c F_SWING) */
{
    fmt_int(b, clamp(v, 0, 100));
}

#include "art.h"
/* one plain picture a track, whatever its sound: level bars, a wave, a record, and the drum on the drum track */
static const uint8_t TRK_ART[4] = {ART_PIANO, ART_WAVE, 0, ART_DRUM};   /* (track 1: bars, track 3: the record, below) */

#define ART_FRAMES 12u                     /* a note's animation, in UI frames */
static uint8_t art_left[4], disc_ang;
static uint8_t stick_left[2], stick_hand;  /* the drum's two sticks: each one's strike, in UI frames; which one strikes next */

/* the drum: the sticks strike its head in turn, one a hit, bounce up and come back to rest; the head rings */
UI_SMALL static void trk_drum(int32_t x, int32_t y, uint16_t fg, uint16_t bg)
{
    /* a stick's angle (1024 a turn, down is +) by the frames left: on the head as the sound starts, then the bounce */
    static const int16_t ANG[ART_FRAMES + 1u] = {-148, -146, -142, -142, -148, -160, -172, -174, -156, -104, -20, 66, 78};
    int32_t k, d, hit = stick_left[0] > ART_FRAMES - 3u || stick_left[1] > ART_FRAMES - 3u;
    art_draw(ART_TOM, x + 1, y + 4 + hit, fg, bg);
    for (k = 0; k < 2; k++) {
        uint32_t a = stick_left[k], ang = (uint32_t)(ANG[a > ART_FRAMES ? ART_FRAMES : a]);
        int32_t hx = (x + 13) * 16 + (k ? 172 : -172), hy = (y + 11) * 16, tx, ty;      /* the hand, off the drum's side */
        d = k ? -1 : 1;
        tx = hx + d * (jg_cos(ang) * 178 >> 15), ty = hy + (jg_sin(ang) * 178 >> 15);
        if (a > ART_FRAMES - 4u) {                      /* struck: the head flashes, three sparks */
            int32_t g = (int32_t)(a - (ART_FRAMES - 4u)), q, sx = (x + 13) * 16 - d * 14, sy = (y + 13) * 16;     /* (where it struck) */
            jg_oval((x + 13) * 16, (y + 16 + hit) * 16, 100, 22, 0, jg_mix(bg, fg, 90 + g * 40));
            for (q = -1; q <= 1; q++)
                jg_line(sx + q * (44 + (4 - g) * 10), sy - (4 - g) * 9, sx + q * (72 + (4 - g) * 12), sy - 26 - (4 - g) * 10 + (q ? 12 : 0), 9, fg);
        }
        jg_line(hx, hy, tx, ty, 25, bg);                /* apart from the drum by its ground */
        jg_line(hx, hy, tx, ty, 14, fg);
        jg_oval(tx, ty, 27, 27, 0, fg);
    }
}
/* track i's tile at x, y, moving while a note of it is fresh: the bars rise, the wave runs (more
 * periods for higher notes), the record turns, the drum is struck */
UI_SMALL __attribute__((noinline)) static void trk_tile(uint32_t i, int32_t x, int32_t y, int selected)
{
    static const int8_t SIN[16] = {0, 3, 6, 7, 8, 7, 6, 3, 0, -3, -6, -7, -8, -7, -6, -3};
    uint32_t a = art_left[i], note = art_note[i], k, kind = TRK_ART[i];
    uint16_t bg = selected ? TE_COL[i] : TE_DIM[i], fg = selected ? C_INK : jg_mix(TE_COL[i], VJ_WHITE, 40);
    cv_tile(x, y, 26, 30, bg);
    const uint8_t *g = look_art(i);
    if (g) {                                           /* the owner's: a note makes it 0 jump, 1 shake, 2 flash, 3 lean, 4 wave, 5 squat; 6 nothing */
        uint32_t m = look->move & 15u;
        for (k = 0; k < 576u; k++) {
            int32_t r = (int32_t)(k / 24u), q = (int32_t)a, dx = m == 1u ? (q & 2 ? q : -q) / 5 : m == 3u ? (12 - r) * q / 40 : m == 4u ? SIN[(r + q * 2) & 15] * q / 36 : 0;
            if (art_bit(g, k))
                cv_rect(x + 1 + (int32_t)(k % 24u) + dx, y + 3 + r + (m ? m == 5u ? (23 - r) * q / 36 : 0 : -q / 4), 1, 1, m == 2u ? jg_mix(fg, VJ_WHITE, q * 20) : fg);
        }
        return;
    }
    if (i == 0u) {                                     /* level bars: a note sends them up, higher ones more to the right */
        static const uint8_t REST[4] = {10, 18, 14, 7};
        for (k = 0; k < 4u; k++) {
            int32_t top = 8 + (int32_t)((note + k * 5u) % 12u);
            int32_t h = REST[k] + (top - REST[k]) * (int32_t)a / (int32_t)ART_FRAMES;
            cv_card(x + 3 + (int32_t)k * 5 + (int32_t)k / 2, y + 26 - h, 4, h, 2, fg);
        }
        return;
    }
    if (i == 2u) {                                     /* a record: a note turns it, faster for higher ones, then it slows down */
        int32_t cx = (x + 13) * 16, cy = (y + 15) * 16, q;
        uint16_t shine = jg_mix(fg, bg, selected ? 110 : 150);
        disc_ang = (uint8_t)(disc_ang + a * (3u + note % 12u / 3u) / 3u);
        jg_oval(cx, cy, 184, 184, 0, fg);
        for (q = 0; q < 6; q++) {                       /* its shine, two wedges */
            uint32_t n = (uint32_t)disc_ang * 4u + (uint32_t)(q >> 1) * 40u + (q & 1 ? 512u : 0u);
            jg_line(cx + (jg_cos(n) * 78 >> 15), cy + (jg_sin(n) * 78 >> 15), cx + (jg_cos(n) * 160 >> 15), cy + (jg_sin(n) * 160 >> 15), 13, shine);
        }
        jg_oval(cx, cy, 74 + (int32_t)a, 74 + (int32_t)a, 0, bg), jg_oval(cx, cy, 50 + (int32_t)a, 50 + (int32_t)a, 0, fg), jg_oval(cx, cy, 18, 18, 0, bg);     /* the label swells */
        return;
    }
    if (a && kind == ART_WAVE) {
        uint32_t per = 1u + (note / 12u) % 4u;
        int32_t prev = 0;
        for (k = 0; k < 24u; k++) {                    /* in 1/16 pixel: the ends of each column are blended */
            uint32_t ph = k * per * 256u / 24u + a * 32u, n = (ph >> 4) & 15u, f = ph & 15u;
            int32_t v = (SIN[n] * (16 - (int32_t)f) + SIN[(n + 1u) & 15u] * (int32_t)f) * (int32_t)a / (int32_t)ART_FRAMES;
            int32_t py = 224 - v, lo = (k && prev < py ? prev : py) - 20, hi = (k && prev > py ? prev : py) + 20, q;
            for (q = lo >> 4; q <= (hi - 1) >> 4; q++) {
                int32_t top = q * 16 > lo ? q * 16 : lo, end = q * 16 + 16 < hi ? q * 16 + 16 : hi;
                cv_pset(x + 1 + (int32_t)k, y + q, art_mix(fg, bg, (uint32_t)(end - top) * 15u / 16u));
            }
            prev = py;
        }
        return;
    }
    {
        if (kind == ART_DRUM) {
            trk_drum(x, y, fg, bg);
            return;
        }
        art_draw(kind, x + 1, y + 3, fg, bg);
    }
}

/* a track's row: its card (and the ground its picture is drawn on again over it) */
UI_SMALL static void trk_card(uint32_t i, int32_t x, int32_t y, uint32_t sel)     /* (dark: the pattern stands out on it) */
{
    cv_card(x, y, 238, 34, 6, cv_ground(jg_mix(pal_bg, TE_COL[i], sel ? 62 : 20)));
}

UI_SMALL static uint32_t lvl_rank(uint32_t lvl);                 /* (below) ghost 0, soft 1, norm 2, hard 3 */
/* how hard step p of track t plays: 0 empty, 1 ghost, 2 soft, 3 normal, 4 hard or accented (the hardest of its notes) */
UI_SMALL static uint32_t step_force(const track_t *t, uint32_t p)
{
    uint32_t k, f = 0;
    const dstep_t *d = &t->dstep[p % NSTEP];
    const step_t *s = &t->step[p % NSTEP];
    if (!trk_step_on(t, p))
        return 0;
    for (k = 0; k < (is_drum(t) ? DRUM_LANES : s->n); k++) {
        uint32_t l = is_drum(t) ? dstep_lvl(d, k) : (s->lvl >> 2u * k) & 3u;
        l = is_drum(t) && !dstep_has(d, k) ? 0u : 1u + lvl_rank(l);
        f = l > f ? l : f;
    }
    return !is_drum(t) && s->flags & SF_ACCENT ? 4u : f;
}
/* the four tracks' sound in the middle of their LEVEL bars: up at once, down softly; drawn alone, when it moves */
static int32_t vis_lvl(int32_t a);                      /* ui_vis.c */
UI_SMALL __attribute__((noinline)) static void tracks_meters(uint32_t fresh)      /* fresh: a bit a track, its row was just drawn */
{
    static int16_t lvl[NTRK];
    static uint8_t shown[NTRK];
    uint32_t i;
    for (i = 0; i < NTRK; i++) {
        int32_t pk, v, set = (int32_t)(i == TRK_DRUM ? song.g[G_DRLVL] : trk[i].p[P_LEVEL]), fill = 2 + set * 28 / 127, x;
        int off = trk_silent(&trk[i]) || !set;
        uint16_t c = TE_COL[i];
        fm1_irq_off();
        pk = i == TRK_DRUM ? drums.peak : trk[i].peak;
        if (i == TRK_DRUM)
            drums.peak = 0;
        else
            trk[i].peak = 0;
        fm1_irq_on();
        v = off || look_calm(4) ? 0 : vis_lvl(pk);
        v = lvl[i] = (int16_t)(v > lvl[i] * 7 / 8 ? v : lvl[i] * 7 / 8);
        x = v * fill / 1000;
        if (x == shown[i] && !((fresh >> i) & 1u && x))
            continue;
        shown[i] = (uint8_t)x;
        cv_begin(28, 4, TE_G1);
        if (!off)
            cv_rect(0, 0, fill, 4, song.sel == i ? c : TE_G3);
        cv_rect(0, 0, x, 4, song.sel == i ? C_WHITE : c);
        cv_blit(203, 40 + i * 36 + 23);
    }
}
/* what the keys held play, for the screen's title: a drum's name, a note, a chord ("A MIN7", "C/E": over its bass); 0: none */
UI_SMALL __attribute__((noinline)) static int held_name(char *b)
{
    static const struct { uint16_t m; char n[8]; } CH[] = {          /* the notes above the root, a bit a semitone */
        {0x091, ""}, {0x089, "MIN"}, {0x491, "7"}, {0x891, "MAJ7"}, {0x489, "MIN7"}, {0x0A1, "SUS4"}, {0x085, "SUS2"}, {0x049, "DIM"}, {0x111, "AUG"}, {0x081, "5"},
        {0x249, "DIM7"}, {0x449, "MIN7B5"}, {0x495, "9"}, {0x415, "9"}, {0x895, "MAJ9"}, {0x815, "MAJ9"}, {0x48D, "MIN9"}, {0x40D, "MIN9"}, {0x291, "6"}, {0x289, "MIN6"}};
    uint32_t k, j, m = 0, low = 128, keys = fm1_in.notes;
    for (k = 0; k < 27u; k++)
        if ((keys >> k & 1u) && kb_kind[k] == KS_DRUM && is_drum(TSEL)) {
            str_cpy(b, LANE_NAME[lane_of_key(k)], 12);
            return 1;
        } else if ((keys >> k & 1u) && kb_kind[k] == KS_NOTE && kb_trk[k] == song.sel) {
            for (j = 0; j < kb_n[k]; j++) {
                uint32_t n = kb_nt[k][j];
                m |= 1u << n % 12u, low = n < low ? n : low;
            }
        }
    if (low > 127u)
        return 0;
    for (k = 0; k < 12u && (m & (m - 1u)); k++) {        /* each of its notes as the root, the bass first */
        uint32_t root = (low + k) % 12u, r = (m >> root | m << (12u - root)) & 0xFFFu;
        for (j = 0; (r & 1u) && j < sizeof CH / sizeof CH[0]; j++)
            if (CH[j].m == r) {
                note_name(b, root);
                b[1 + (b[1] == '#')] = 0;
                if (CH[j].n[0])
                    str_cpy(b + str_len(b), " ", 2), str_cpy(b + str_len(b), CH[j].n, 8);
                if (k && str_len(b) < 8u) {          /* (as long as it fits beside the beats) */
                    str_cpy(b + str_len(b), "/", 2);
                    note_name(b + (j = str_len(b)), low);
                    b[j + 1u + (b[j + 1u] == '#')] = 0;
                }
                return 1;
            }
    }
    note_name(b, low);
    return 1;
}
UI_SMALL __attribute__((noinline)) static void studio_tracks_draw(void)
{
    static uint32_t head, rows[NTRK], tops[NTRK], footer;
    uint32_t i, j, fresh = 0;
    int32_t sect = song.playing && live_sec >= 0 ? live_sec : (int32_t)song.g[G_SLOT] - 1;   /* (2.7.2) the section playing */
    char held[20];
    int name = held_name(held);
    te_header(name ? held : "tracks", name ? C_WHITE : TE_G3, &head, sect);
    for (i = 0; i < NTRK; i++) {
        track_t *t = &trk[i];
        char b[24], e[16];
        uint32_t selected = song.sel == i, len = (uint32_t)clamp(t->p[P_SLEN], 1, 64);
        uint32_t level = i == TRK_DRUM ? song.g[G_DRLVL] : t->p[P_LEVEL];
        uint32_t silent = trk_silent(t) || !level, pos = t->seq_idx % len, rec = (song.rec >> i) & 1u;
        uint32_t solo = (song.solo >> i) & 1u, bank = song.playing ? pos / 16u : 0u, h;
        uint16_t col = TE_COL[i], dim = TE_DIM[i];
        if (i == TRK_DRUM) {
            str_cpy(b, kit_name(drum_kit()), sizeof b);
            te_lower(e, "drums", sizeof e);
        } else {
            trk_short_name(i, b);
            te_lower(e, ENGINES[t->eng_req % NENGINES]->name, sizeof e);
        }
        b[13] = 0;
        h = studio_hash(selected + level * 7u + silent * 997u + rec * 1999u + solo * 4999u + len * 37u +
                        song.playing * 7u + pos * 71u + bank * 13u + cv_glow * 9001u, b);
        for (j = 0; j < len; j++) h = h * 31u + step_force(t, j);
        if (!ui.force && h == rows[i]) continue;
        rows[i] = h;
        /* its name's rows: drawn and sent only if they change (a step going by leaves them) */
        h = studio_hash(selected + silent * 997u + rec * 1999u + solo * 4999u + cv_glow * 9001u, b);
        h = studio_hash(h, e);
        uint32_t low = !ui.force && i != TRK_DRUM && h == tops[i] ? 20u : 0u;      /* (the drum sticks reach above their tile) */
        tops[i] = h;
        cv_begin(240, 36, C_BLACK);
        trk_card(i, 1, 1, selected);
        trk_tile(i, 4, 3, selected);                   /* the track tile */
        if (!low)
            cv_text(36, 3, &FONT_S, b, selected ? C_WHITE : TE_G4);
        if (low) {
        } else if ((selected || i == TRK_DRUM) && 36 + text_w(&FONT_S, b) + 6 + text_w(&FONT_S, e) < 198)      /* (its engine: the selected one's; the drums say so) */
            cv_text(36 + text_w(&FONT_S, b) + 6, 3, &FONT_S, e, selected ? col : TE_G3);
        if (rec) {
            cv_tile(200, 3, 35, 16, TE_RED);
            cv_text(206, 3, &FONT_S, "rec", C_WHITE);
        } else if (solo) {
            cv_tile(199, 3, 37, 16, C_WHITE);
            cv_text(202, 3, &FONT_S, "solo", C_BLACK);
        } else if (silent) {
            cv_text(202, 3, &FONT_S, "mute", TE_G3);
        }
        for (j = 0; j < 16u; j++) {                    /* the 16 steps in view */
            uint32_t p = bank * 16u + j, on = 0, f = step_force(t, p);
            if (p < len) on = f ? 2u : 1u;   /* (longer than 16 and stopped: its first bar) */
            {
                int32_t sx = 36 + (int32_t)j * 10, at = song.playing && p == pos;
                if (on)                                 /* an empty step: a line (the beats stand out) */
                    cv_rect(sx, 29, 8, 1, jg_mix(pal_bg, col, j & 3u ? 80 : 150));
                if (on == 2u) {                         /* a note: the harder, the taller, a ghost narrow, hard ones under a white cap; all lighter as the loop starts */
                    static const uint8_t TALL[4] = {4, 5, 8, 10};
                    uint32_t st = look ? look->steps : 0;
                    int32_t tall = st == 1u ? 10 : st ? 5 : TALL[f - 1u], wide = st > 1u ? 2 + (int32_t)f * 3 / 2 : f < 2u ? 4 : 8;
                    cv_card(sx + 4 - wide / 2, 30 - tall - (st > 1u) * 3, wide, tall, f > 2u ? 2 : 0, jg_mix(silent ? TE_G3 : at ? C_WHITE : f < 2u ? jg_mix(pal_bg, col, 210)
                                                                              : selected || i == TRK_DRUM ? col : jg_mix(dim, col, 220),
                                                                              C_WHITE, song.playing && pos < 3u ? 75 - (int32_t)pos * 25 : 0));
                    if (f > 3u && !silent && !st)
                        cv_rect(sx + 1, 20, 6, 3, C_WHITE);
                }
                if (at)
                    cv_rect(sx, 32, 8, 2, C_WHITE);
            }
        }
        for (j = 0; len > 16u && j < 4u && j * 16u < len; j++)      /* longer than a bar: its bars, the one playing lit */
            cv_rect(200 + (int32_t)j * 9, 31, 7, 3, song.playing && j == bank ? C_WHITE : jg_mix(pal_bg, col, 170));
        cv_card(200, 22, 34, 6, 3, TE_G1);     /* the level */
        if (!silent)
            cv_card(200, 22, 6 + (int32_t)level * 28 / 127, 6, 3, selected ? col : TE_G3);
        cv_blit_from(0, 40 + i * 36, low);
        fresh |= 1u << i;
    }
    tracks_meters(fresh);
    if (look_calm(2))
        art_hit = 0;
    for (i = 0; i < NTRK; i++) {                       /* the pictures: only their tile is drawn again */
        uint32_t hit = (art_hit >> i) & 1u;
        if (hit) {
            art_hit &= (uint8_t)~(1u << i);
            art_left[i] = ART_FRAMES;
            if (i == TRK_DRUM)
                stick_left[stick_hand] = ART_FRAMES + 1u, stick_hand ^= 1u;
        } else if (art_left[i]) {
            art_left[i]--;
        } else {
            continue;
        }
        if (i == TRK_DRUM)
            for (j = 0; j < 2u; j++)
                stick_left[j] -= stick_left[j] != 0;
        cv_begin(26, 30, C_BLACK);
        trk_card(i, -3, -2, song.sel == i);
        trk_tile(i, 0, 0, song.sel == i);
        cv_blit(4, 40 + i * 36 + 3);
    }
    {   /* KNOB 1 swing (the global groove), 2 level, 3 steps, 4 pan of the selected track */
        track_t *t = TSEL;
        static char v[4][8];
        static const char *const lab[4] = {"swing", "level", "steps", "pan"};
        const char *val[4] = {v[0], v[1], v[2], v[3]};
        int32_t ratio[4];
        uint32_t lvl = is_drum(t) ? song.g[G_DRLVL] : t->p[P_LEVEL];
        swing_str(v[0], song.g[G_SWING]);
        fmt_int(v[1], t->p[P_MUTE] ? 0 : (int32_t)lvl * 100 / 127);
        fmt_int(v[2], t->p[P_SLEN]);
        fmt_int(v[3], t->p[P_PAN]);
        ratio[0] = song.g[G_SWING] * 10;
        ratio[1] = t->p[P_MUTE] ? 0 : (int32_t)lvl * 1000 / 127;
        ratio[2] = (t->p[P_SLEN] - 1) * 1000 / 63;
        ratio[3] = (t->p[P_PAN] + 64) * 1000 / 127;
        te_dials(184, lab, val, ratio, song.sel, &footer);
    }
}

/* ---------------------------------------------------------------- DRUMS --- */
static const char *const LV_NAME[4] = {"norm", "ghost", "soft", "hard"};
static uint16_t pad_lit[DRUM_LANES];                   /* pads and key LEDs: frames left lit */
static uint8_t key_lit[27];                             /* HOME, menu NOTES; a synth track: frames its key stays lit */
static uint8_t key_lit_trk = 0xFF;                      /* (the track key_lit is for) */
/* the keys that play a note; one out of the keyboard's reach (a deep bass): the same note on the nearest octave */
UI_SMALL static uint32_t keys_of_note(const track_t *t, uint32_t note)
{
    uint32_t k, m = 0, near = 0, best = 128;
    for (k = 0; k < 27u; k++) {
        uint32_t n = kb_map(t, k), d = n > note ? n - note : note - n;
        if (n > 127u || d % 12u)
            continue;
        if (!d)
            m |= 1u << k;
        else if (d < best)
            best = d, near = 1u << k;
    }
    return m ? m : near;
}
UI_SMALL __attribute__((noinline)) static void pads_tick(void)                             /* once a frame: the hits since the last one */
{
    uint32_t i, hits, n[NPART][4], k, w;
    fm1_irq_off();
    hits = drums.hits;
    drums.hits = 0;
    for (i = 0; i < NPART; i++)
        for (w = 0; w < 4u; w++) {
            n[i][w] = note_hits[i][w];
            note_hits[i][w] = 0;
        }
    fm1_irq_on();
    for (i = 0; i < DRUM_LANES; i++) {
        if ((hits >> i) & 1u) pad_lit[i] = 6;
        else if (pad_lit[i]) pad_lit[i]--;
    }
    /* a synth track: each note it started lights its key 6 frames (~0.1 s), so a short sequencer note
     * (a 1/16 at GATE 50 %: 60..80 ms) is seen even when it ends between two frames */
    if (song.sel != key_lit_trk) {
        memset(key_lit, 0, sizeof key_lit);
        key_lit_trk = song.sel;
    }
    for (k = 0; k < 27u; k++)
        if (key_lit[k])
            key_lit[k]--;
    if (song.sel < NPART && (n[song.sel][0] | n[song.sel][1] | n[song.sel][2] | n[song.sel][3]))
        for (i = 0; i < 128u; i++)
            if ((n[song.sel][i >> 5] >> (i & 31u)) & 1u) {
                uint32_t m = keys_of_note(TSEL, i);
                for (k = 0; k < 27u; k++)
                    if ((m >> k) & 1u)
                        key_lit[k] = 6;
            }
}

/* the sequencer: the bars of the selected track, numbered; the one under edit lit in its colour */
UI_SMALL static void bar_tiles(int32_t x, int32_t y, uint32_t at)
{
    char b[2] = {'1', 0};
    uint32_t k, len = trk_len(TSEL);
    cv_text(x, y - 1, &FONT_S, "bar", TE_G3);
    x += 27;
    for (k = 0; k < len; k += 16u) {
        cv_tile(x, y, 12, 13, k == at ? TE_COL[song.sel & 3u] : TE_G1);
        cv_text(x + 2, y - 1, &FONT_S, b, k == at ? C_BLACK : TE_G3);
        x += 14, b[0]++;
    }
}
UI_SMALL __attribute__((noinline)) static void drum_screen_draw(void)
{
    static uint32_t head, title_sig, body_sig, footer;
    uint32_t i, j, len = (uint32_t)clamp(TDRUM->p[P_SLEN], 1, 64), kit = drum_kit(), sig, bank;
    if (drum_cursor >= len) drum_cursor = (uint8_t)(len - 1u);
    bank = drum_cursor / 16u;
    {
        char st[16], nm[9];
        const char *style = DRUM_KIT_STYLES[kit];
        if (kit >= DRUM_SYN) {                          /* SYN1..4: the name you gave it (editor DRUM SYNTH) */
            memcpy(nm, dsu_kit(kit - DRUM_SYN)->name, 8);
            nm[8] = 0;
            if (nm[0])
                style = nm;
        }
        te_lower(st, style, sizeof st);
        st[11] = 0;
        te_header(st, TE_DRUM, &head, -1);
    }
    sig = kit * 131u + drum_page * 7u + drum_lane * 977u + bank * 31u + len + (uint32_t)drum_tweaked() * 7919u;   /* title band */
    if (ui.force || sig != title_sig) {
        char b[8];
        title_sig = sig;
        cv_begin(240, 44, C_BLACK);
        cv_tile(2, 4, 34, 34, TE_DRUM);
        fmt_int(b, (int32_t)kit + 1);
        cv_text(19 - text_w(&FONT_S, b) / 2, 13, &FONT_S, b, C_BLACK);
        cv_ink = TE_DRUM;
        cv_text(44, 0, &FONT_L, kit_name(kit), C_WHITE);
        cv_ink = 0;
        if (!drum_page)
            bar_tiles(44, 30, drum_cursor & 48u);
        cv_text(194, 1, &FONT_S, "grid", drum_page == 0 ? C_WHITE : TE_G3);
        cv_text(194, 15, &FONT_S, "kit", drum_page == 1 ? C_WHITE : TE_G3);
        cv_text(194, 29, &FONT_S, "sound", drum_page == 2 ? C_WHITE : TE_G3);
        jg_oval(186 * 16, (8 + (int32_t)drum_page * 14) * 16, 50, 50, 0, TE_DRUM);
        cv_blit(0, 40);
    }
    sig = drum_page + drum_lane * 7u + drum_cursor * 101u + song.playing * 71u + len * 3u + ui.sheet * 7919u +
          (uint32_t)(TDRUM->micro[drum_cursor] + 64) * 104729u + step_fill(TDRUM, drum_cursor) * 13u;
    for (i = 0; i < DRUM_LANES; i++) sig = sig * 5u + (uint32_t)(drum_tune[i] + 8) * 9u + (uint32_t)(drum_dec[i] + 4);
    if (song.playing) sig = sig * 31u + TDRUM->seq_idx + (drum_page ? cv_glow * 9001u : 0u);
    for (i = 0; i < DRUM_LANES; i++) sig = sig * 3u + (pad_lit[i] != 0);
    for (i = 0; i < len; i++) {
        const dstep_t *s = &TDRUM->dstep[i];
        sig = sig * 31u + dstep_mask(s);
        sig = sig * 31u + s->lvl[0] + s->lvl[1] * 7u + s->lvl[2] * 49u + s->lvl[3] * 343u;
        sig = sig * 31u + s->rat[0] + s->rat[1] * 7u + s->rat[2] * 49u + s->rat[3] * 343u;
    }
    if (ui.force || sig != body_sig) {
        body_sig = sig;
        cv_begin(240, 100, C_BLACK);
        if (!drum_page) {                              /* GRID: the 16 lanes x 16 steps of this bank */
            int32_t lp = ui.sheet ? 5 : 6, ch = lp - 1;   /* (2.8.1) the lanes squeeze up to free the bottom for the sheet bar */
            for (i = 0; i < DRUM_LANES; i++) {
                int32_t y = (int32_t)i * lp + 2;
                cv_rect(2, y, 6, ch, pad_lit[i] ? C_WHITE : i == drum_lane ? TE_DRUM : TE_G2);
                for (j = 0; j < 16u; j++) {
                    uint32_t p = bank * 16u + j;
                    const dstep_t *s = &TDRUM->dstep[p < NSTEP ? p : 0];
                    uint16_t c;
                    if (p >= len) continue;
                    c = i == drum_lane || (song.playing && p == TDRUM->seq_idx) ? TE_G2 : TE_G1;
                    cv_rect(12 + (int32_t)j * 14, y, 12, ch, c);
                    if (dstep_has(s, i)) {              /* a hit: the harder, the wider; hard: all white */
                        uint32_t r = lvl_rank(dstep_lvl(s, i));
                        cv_rect(12 + (int32_t)j * 14, y, r > 1u ? 12 : r ? 8 : 4, ch, r > 2u ? C_WHITE : TE_DRUM);
                    }
                    if (dstep_has(s, i) && dstep_rat(s, i)) {   /* a ratchet: a notch per extra hit */
                        uint32_t r;
                        for (r = 0; r < dstep_rat(s, i); r++)
                            cv_rect(13 + (int32_t)j * 14 + (int32_t)r * 3, y + 1, 2, 1, C_BLACK);
                    }
                    if (p == drum_cursor && i == drum_lane) {
                        cv_rect(11 + (int32_t)j * 14, y - 1, 14, 1, C_WHITE);
                        cv_rect(11 + (int32_t)j * 14, y + ch, 14, 1, C_WHITE);
                    }
                }
            }
            if (ui.sheet) {                            /* (2.7.2) OCT+ held: the hit's sheet (2.8.1: a strip at the bottom) */
                const dstep_t *s = &TDRUM->dstep[drum_cursor];
                char r[4], nu[8];
                const char *val[6] = {r, nu, FILL_N[step_fill(TDRUM, drum_cursor) % 3u], "", "", ""};
                int8_t m = TDRUM->micro[drum_cursor];
                str_cpy(r, dstep_has(s, drum_lane) ? "x1" : "--", 4);
                if (dstep_has(s, drum_lane))
                    r[1] = (char)('1' + dstep_rat(s, drum_lane));
                fmt_int(nu, m);
                if (m > 0) { nu[0] = '+'; fmt_int(nu + 1, m); }
                sheet_bar(84, DSHEET_N, val, ui.sheet - 1u, 6, TE_DIM[3]);
            }
        } else {                                       /* KIT: 16 pads, lit on each hit; SOUND (2.7): the one KNOB 1 picks
                                                        * framed, a tuned or shortened / lengthened one marked */
            for (i = 0; i < DRUM_LANES; i++) {
                int32_t x = 2 + (int32_t)(i % 4u) * 60, y = (int32_t)(i / 4u) * 25;
                if (drum_page == 2u && i == drum_lane)
                    cv_tile(x - 1, y, 58, 24, C_WHITE);
                if (pad_lit[i])
                    cv_tile(x, y + 1, 56, 22, TE_DRUM);
                else
                    cv_panel(x, y + 1, 56, 22, TE_DRUM, i == drum_lane ? 60 : 14);
                if (drum_page == 2u && (drum_tune[i] || drum_dec[i]))
                    cv_rect(x + 3, y + 3, 4, 4, TE_DRUM);
                te_text_c(x + 28, y + 4, LANE_SHORT[i], pad_lit[i] ? C_BLACK : i == drum_lane ? C_WHITE : TE_G4);
            }
        }
        cv_blit(0, 84);
    }
    {
        static char v[4][12];
        const char *val[4] = {v[0], v[1], v[2], v[3]};
        static const char *const LG[4] = {"step", "sound", "hit", "level"}, *const LK[4] = {"kit", "level", "reverb", "pan"},
                                 *const LS[4] = {"sound", "tune", "decay", "level"};
        int32_t ratio[4];
        if (!drum_page) {
            const dstep_t *s = &TDRUM->dstep[drum_cursor];
            str_cpy(v[1], LANE_SHORT[drum_lane], 8);
            fmt_int(v[0], drum_cursor + 1);
            str_cpy(v[2], dstep_has(s, drum_lane) ? "on" : "--", 4);
            str_cpy(v[3], dstep_has(s, drum_lane) ? LV_NAME[dstep_lvl(s, drum_lane)] : "--", 8);
            ratio[1] = (int32_t)drum_lane * 1000 / (DRUM_LANES - 1);
            ratio[0] = (int32_t)drum_cursor * 1000 / (int32_t)(len > 1u ? len - 1u : 1u);
            ratio[2] = v[2][0] == 'o' ? 1000 : 0;
            ratio[3] = dstep_has(s, drum_lane) ? (int32_t)lvl_rank(dstep_lvl(s, drum_lane)) * 333 : 0;   /* ghost left ..
                                                                     * hard right (2.5: it followed the stored order) */
            te_dials(184, LG, val, ratio, 1u, &footer);
        } else if (drum_page == 2u) {                  /* SOUND (2.7): the sound, its TUNE and DECAY, the drums' level */
            str_cpy(v[0], LANE_SHORT[drum_lane], 8);
            fmt_int(v[1], drum_tune[drum_lane]);
            if (drum_tune[drum_lane] > 0) { v[1][0] = '+'; fmt_int(v[1] + 1, drum_tune[drum_lane]); }
            fmt_int(v[2], drum_dec[drum_lane]);
            if (drum_dec[drum_lane] > 0) { v[2][0] = '+'; fmt_int(v[2] + 1, drum_dec[drum_lane]); }
            fmt_int(v[3], song.g[G_DRLVL] * 100 / 127);
            ratio[0] = (int32_t)drum_lane * 1000 / (DRUM_LANES - 1);
            ratio[1] = (drum_tune[drum_lane] - DRUM_TUNE_MIN) * 1000 / (DRUM_TUNE_MAX - DRUM_TUNE_MIN);
            ratio[2] = (drum_dec[drum_lane] - DRUM_DEC_MIN) * 1000 / (DRUM_DEC_MAX - DRUM_DEC_MIN);
            ratio[3] = song.g[G_DRLVL] * 1000 / 127;
            te_dials(184, LS, val, ratio, 3u, &footer);
        } else {
            fmt_int(v[0], (int32_t)kit + 1);
            fmt_int(v[1], song.g[G_DRLVL] * 100 / 127);
            fmt_int(v[2], song.g[G_DRREV] * 100 / 127);
            fmt_int(v[3], TDRUM->p[P_PAN]);
            ratio[0] = (int32_t)kit * 1000 / (int32_t)(DRUM_KITS - 1u);
            ratio[1] = song.g[G_DRLVL] * 1000 / 127;
            ratio[2] = song.g[G_DRREV] * 1000 / 127;
            ratio[3] = (TDRUM->p[P_PAN] + 64) * 1000 / 127;
            te_dials(184, LK, val, ratio, 2u, &footer);
        }
    }
}

/* the level order of the knobs: ghost < soft < norm < hard */
static const uint8_t LV_UP[4] = {LV_GHOST, LV_SOFT, LV_NORM, LV_HARD};
UI_SMALL static uint32_t lvl_rank(uint32_t lvl) { return lvl == LV_GHOST ? 0u : lvl == LV_SOFT ? 1u : lvl == LV_NORM ? 2u : 3u; }

/* the GRID page shown, no layer held: its keys are steps (seq.c kb_grid) */
UI_SMALL static int grid_keys_on(void) { return on_drum_page() && !drum_page && song.sel == TRK_DRUM && !ui.menu && !ui.sheet; }
/* a key down on the GRID page: the white keys are the 16 steps of this page of steps for the sound of
 * KNOB 2 — an empty one is set (NORM; 2.7.1: silent, for live), a set one cleared. 2.7.1: the black keys pick the sound
 * (drum_black_pick), OCT- / OCT+ the page (steps 1-16, 17-32, 33-48, 49-64), as in the SEQ layer. The cursor follows */
UI_SMALL static void grid_toggle(void)                   /* the hit under the cursor, set or cleared (EDIT tapped, a white key) */
{
    uint32_t idx = drum_cursor;
    dstep_t *st = &TDRUM->dstep[idx];
    if (song.playing && arrangement_enabled) {
        ui_message("STOP THE SONG FIRST");
        return;
    }
    undo_mark(TDRUM, ui.step_sess ? ui.step_sess : (ui.step_sess = (undo_sess += 4u) | 3u));
    fm1_irq_off();
    if (dstep_has(st, drum_lane)) {
        dstep_clr(st, drum_lane);
        if (!dstep_mask(st)) {                          /* an empty step keeps no lock, no nudge, no condition */
            lock_del(TDRUM, idx, P_COUNT);
            TDRUM->micro[idx] = 0;
            step_fill_set(TDRUM, idx, FC_NORM);
        }
    } else {
        dstep_set(st, drum_lane, LV_NORM, 0);
        TDRUM->seq_active = 1;
    }
    fm1_irq_on();
    sync_reload = 1;                                    /* (2.7.1: not heard: the pattern plays it) */
}
UI_SMALL static void grid_key(uint32_t k)
{
    uint32_t idx;
    int32_t w = punch_key(k), b = drum_black_of(k);
    if (w < 0) {
        if (b >= 0)
            drum_black_pick((uint32_t)b);
        return;
    }
    idx = drum_cursor / 16u * 16u + (uint32_t)w;
    if (idx >= trk_len(TDRUM))
        return;
    drum_cursor = (uint8_t)idx;
    grid_toggle();
}

/* (2.7.2) the GRID's sheet (OCT+ held), as the NOTES page's: the hit of KNOB 2's sound on KNOB 1's step. RATCHET (its
 * hits in the step), NUDGE and FILL (the step's, every sound in it), MOVE (KNOB 2: a step a detent), COPY (OCT+: to the
 * next step, then MOVE moves the copy), DELETE (OCT+) */
UI_SMALL static int drum_hit_shift(int32_t dir, int copy)   /* the hit a step on / back (copy: the next step); 0: no room */
{
    uint32_t len = trk_len(TDRUM), to = (uint32_t)((int32_t)drum_cursor + (copy ? 1 : dir));
    dstep_t *st = &TDRUM->dstep[drum_cursor];
    if (!dstep_has(st, drum_lane) || (!copy && dir < 0 && !drum_cursor) || to >= len ||
        dstep_has(&TDRUM->dstep[to], drum_lane))
        return 0;
    fm1_irq_off();
    dstep_set(&TDRUM->dstep[to], drum_lane, dstep_lvl(st, drum_lane), dstep_rat(st, drum_lane));
    if (!copy)
        dstep_clr(st, drum_lane);
    fm1_irq_on();
    drum_cursor = (uint8_t)to;
    return 1;
}
UI_SMALL __attribute__((noinline)) static void drum_sheet_knob(uint32_t k, int32_t s)
{
    dstep_t *st = &TDRUM->dstep[drum_cursor];
    uint32_t row = ui.sheet - 1u;
    if (k == 0u) {
        ui.sheet = (uint8_t)(1 + clamp((int32_t)row + s, 0, 5));
        ui.sheet_last = (uint8_t)(ui.sheet - 1u);          /* (2.8.1) reopen on this row next time */
        return;
    }
    if (k != 1u)
        return;
    undo_mark(TDRUM, (undo_sess += 4u) | 3u);
    fm1_irq_off();
    if (row == 0u && dstep_has(st, drum_lane))
        dstep_set(st, drum_lane, dstep_lvl(st, drum_lane), (uint32_t)clamp((int32_t)dstep_rat(st, drum_lane) + s, 0, 3));
    else if (row == 1u)
        TDRUM->micro[drum_cursor] = (int8_t)clamp(TDRUM->micro[drum_cursor] + s, MICRO_MIN, MICRO_MAX);
    else if (row == 2u)
        step_fill_set(TDRUM, drum_cursor, (uint32_t)clamp((int32_t)step_fill(TDRUM, drum_cursor) % 3 + (s > 0 ? 1 : -1), 0, 2));
    fm1_irq_on();
    if (row == 3u)
        for (; s; s += s > 0 ? -1 : 1)
            if (!drum_hit_shift(s > 0 ? 1 : -1, 0)) {
                ui_message(dstep_has(&TDRUM->dstep[drum_cursor], drum_lane) ? "NO ROOM" : "NO HIT");
                break;
            }
    sync_reload = 1;
}
UI_SMALL static void drum_sheet_do(void)                 /* OCT+ tapped in the sheet */
{
    undo_mark(TDRUM, (undo_sess += 4u) | 3u);
    if (ui.sheet == 5u) {
        if (drum_hit_shift(1, 1)) {
            ui.sheet = 4;                                 /* (MOVE: KNOB 2 moves the copy) */
            ui_message("COPIED");
        } else {
            ui_message(dstep_has(&TDRUM->dstep[drum_cursor], drum_lane) ? "NO ROOM" : "NO HIT");
        }
    } else if (ui.sheet == 6u) {
        fm1_irq_off();
        dstep_clr(&TDRUM->dstep[drum_cursor], drum_lane);
        fm1_irq_on();
        ui.sheet = 0;
        ui_message("HIT DELETED");
    }
    sync_reload = 1;
}

UI_SMALL __attribute__((noinline)) static void drum_screen_input(uint32_t pressed, uint32_t home, uint32_t notes)
{
    uint32_t k, b;
    int32_t s;
    if (song.sel != TRK_DRUM || home == 1u) {
        go_home();
        return;
    }
    if (!drum_page) {                                  /* (2.7.2) OCT+ held: the hit's sheet; tapped: the page */
        uint32_t ev, ob = 1u << panel.btn[B_OCTDN];
        pressed = octp_filter(pressed, &ev);
        if (ev == 2u && !ui.sheet)
            ui.sheet = (uint8_t)(1u + ui.sheet_last % 6u);      /* (2.8.1) reopen on the row last used */
        else if (ev == 1u && ui.sheet)
            drum_sheet_do();
        else if (ev == 1u)
            pressed |= 1u << panel.btn[B_OCTUP];
        if (ui.sheet && (pressed & ob)) {
            ui.sheet = 0;
            pressed &= ~ob;
        }
        if (ev)
            ui.force = 1;
    } else {
        ui.sheet = 0;
    }
    for (k = 0; k < NB; k++) if ((pressed >> panel.btn[k]) & 1u) {
        b = k;
        if ((b == B_OCTDN || b == B_OCTUP) && !drum_page) {   /* (2.7.1) GRID: OCT- / OCT+ the page of steps */
            uint32_t len = trk_len(TDRUM), pages = (len + 15u) / 16u, pg = drum_cursor / 16u, idx;
            pg = (pg + (b == B_OCTUP ? 1u : pages - 1u)) % pages;
            idx = pg * 16u + drum_cursor % 16u;
            drum_cursor = (uint8_t)(idx < len ? idx : len - 1u);
            ui.force = 1;
            continue;
        }
        if (b == B_PLAY) {
            if (ft_owns_press()) ;
            else if (!song.playing && arrangement_enabled && !arr_valid(&arrangement, arrangement_ready())) ui_message("EMPTY SECTION: REC");
            else transport_req = song.playing ? 2 : 1;
        } else if (b == B_SAVE) {
            studio_open(SC_SONG);
            return;
        }
    }
    if ((s = panel_enc(EN_SELECT)) && (uint32_t)clamp((int32_t)drum_page + s, 0, 2) != drum_page) {   /* SELECT: grid <-
                                                                     * kit -> sound (2.7), its pages */
        drum_page = (uint8_t)clamp((int32_t)drum_page + s, 0, 2);
        ui.msg_t = 0;
        ui.force = 1;
    }
    if (drum_page == 2u && notes) {                    /* SOUND (2.7): the key played picks its sound (it is heard
                                                        * as the keys always play it) */
        for (k = 0; k < 32u; k++)
            if ((notes >> k) & 1u) {
                drum_lane = (uint8_t)lane_of_key(k);
                ui.force = 1;
            }
    }
    if ((s = panel_enc(EN_ALGO)) && !ft_on) {
        track_select((uint32_t)clamp((int32_t)song.sel + s, 0, 3));
        if (song.sel != TRK_DRUM) {
            go_home();
            return;
        }
    }
    if ((s = panel_enc(EN_PRESET))) TDRUM->p[P_E0] = (int16_t)clamp(TDRUM->p[P_E0] + s, 0, DRUM_KITS - 1);
    for (k = 0; k < 4u; k++) if ((s = panel_enc(EN_K1 + k))) {
        ui.hot_col = (uint8_t)k;
        ui.hot_t = 40;
        if (!drum_page && ui.sheet) {
            drum_sheet_knob(k, s);
        } else if (!drum_page) {
            dstep_t *st = &TDRUM->dstep[drum_cursor];
            if (k == 1) {                              /* the sound (heard: DRUM PREVIEW ON, 2.7.1) */
                uint8_t l = (uint8_t)clamp(drum_lane + s, 0, DRUM_LANES - 1);
                if (l != drum_lane) drum_hear(l);
                drum_lane = l;
            }
            if (k == 0) {                              /* the step, as in NOTES: what it holds, heard (2.7.1: DRUM PREVIEW ON) */
                uint8_t c = (uint8_t)clamp(drum_cursor + s, 0, TDRUM->p[P_SLEN] - 1);
                if (c != drum_cursor && drum_preview) audition_step(&TDRUM->dstep[c]);
                drum_cursor = c;
            }
            if (k >= 2) {
                if (song.playing && arrangement_enabled) { ui_message("STOP THE SONG FIRST"); continue; }
                undo_mark(TDRUM, ui.step_sess ? ui.step_sess : (ui.step_sess = (undo_sess += 4u) | 3u));
                fm1_irq_off();
                if (k == 2) {
                    if (s > 0) dstep_set(st, drum_lane, LV_NORM, 0);
                    else dstep_clr(st, drum_lane);
                } else if (dstep_has(st, drum_lane)) {
                    uint32_t r = (uint32_t)clamp((int32_t)lvl_rank(dstep_lvl(st, drum_lane)) + (s > 0 ? 1 : -1), 0, 3);
                    dstep_set(st, drum_lane, LV_UP[r], dstep_rat(st, drum_lane));
                }
                fm1_irq_on();
                sync_reload = 1;
            }
        } else if (drum_page == 2u) {                  /* SOUND (2.7) */
            if (k == 0) {
                uint8_t l = (uint8_t)clamp(drum_lane + s, 0, DRUM_LANES - 1);
                if (l != drum_lane) drum_hear(l);
                drum_lane = l;
            }
            if (k == 1 || k == 2) {                    /* TUNE, DECAY: the next hit has them (heard at once) */
                int8_t *p = k == 1 ? &drum_tune[drum_lane] : &drum_dec[drum_lane];
                int32_t lo = k == 1 ? DRUM_TUNE_MIN : DRUM_DEC_MIN, hi = k == 1 ? DRUM_TUNE_MAX : DRUM_DEC_MAX;
                int8_t nv = (int8_t)clamp(*p + s, lo, hi);
                if (nv != *p) {
                    *p = nv;
                    if (!song.playing)
                        audition_lane(drum_lane);
                }
            }
            if (k == 3) song.g[G_DRLVL] = (int16_t)clamp(song.g[G_DRLVL] + s, 0, 127);
        } else {
            if (k == 0) TDRUM->p[P_E0] = (int16_t)clamp(TDRUM->p[P_E0] + s, 0, DRUM_KITS - 1);
            if (k == 1) song.g[G_DRLVL] = (int16_t)clamp(song.g[G_DRLVL] + s, 0, 127);
            if (k == 2) song.g[G_DRREV] = (int16_t)clamp(song.g[G_DRREV] + s, 0, 127);
            if (k == 3) TDRUM->p[P_PAN] = (int16_t)clamp(TDRUM->p[P_PAN] + s, -64, 63);
        }
    }
}

/* ---------------------------------------------------------------- REC --- */
/* a big seven-segment digit, TE style: w x h, segments t thick */
UI_SMALL static void te_digit(int32_t x, int32_t y, int32_t w, int32_t h, int32_t t, uint32_t d, uint16_t c)
{
    static const uint8_t SEG[10] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F};   /* gfedcba */
    uint32_t m = SEG[d % 10u];
    int32_t hh = h / 2;
    int32_t l = (x + t / 2) * 16, r = (x + w - t / 2) * 16, tp = (y + t / 2) * 16, md = (y + hh) * 16, bt = (y + h - t / 2) * 16, g = t * 14, q = t * 7;
    if (m & 0x01) jg_line(l + g, tp, r - g, tp, q, c);                      /* a */
    if (m & 0x02) jg_line(r, tp + g, r, md - g, q, c);                      /* b */
    if (m & 0x04) jg_line(r, md + g, r, bt - g, q, c);                      /* c */
    if (m & 0x08) jg_line(l + g, bt, r - g, bt, q, c);                      /* d */
    if (m & 0x10) jg_line(l, md + g, l, bt - g, q, c);                      /* e */
    if (m & 0x20) jg_line(l, tp + g, l, md - g, q, c);                      /* f */
    if (m & 0x40) jg_line(l + g, md, r - g, md, q, c);                      /* g */
}

static uint8_t rec_shown;
/* the four tracks, compact, from y0: the one that records is framed in red */
UI_SMALL __attribute__((noinline)) static void rec_rows(uint32_t rt, uint32_t take, uint32_t y0, uint32_t *cache)
{
    uint32_t sig = rt * 3u + rec_wait + take * 5u + drum_kit() * 977u + y0, i, j;
    for (i = 0; i < NTRK; i++) {
        char b[16];
        if (i == TRK_DRUM) str_cpy(b, kit_name(drum_kit()), sizeof b);
        else trk_short_name(i, b);
        sig = studio_hash(sig, b) + (uint32_t)trk[i].p[P_SLEN] * 31u;
        for (j = 0; j < NSTEP; j++) sig = sig * 3u + (uint32_t)trk_step_on(&trk[i], j);
    }
    if (!ui.force && sig == *cache)
        return;
    *cache = sig;
    cv_begin(240, 76, C_BLACK);
    for (i = 0; i < NTRK; i++) {
        const track_t *t = &trk[i];
        uint32_t len = (uint32_t)clamp(t->p[P_SLEN], 1, 64), armed = i == rt;
        int32_t y = (int32_t)i * 19;
        char b[16];
        if (armed) cv_card(0, y, 240, 18, 5, TE_RED);
        cv_panel(1, y + 1, 238, 16, TE_COL[i], armed ? 50 : 6);
        cv_tile(4, y + 3, 12, 12, armed ? TE_COL[i] : TE_DIM[i]);
        if (i == TRK_DRUM) str_cpy(b, kit_name(drum_kit()), sizeof b);
        else trk_short_name(i, b);
        b[10] = 0;
        cv_text(22, y + 1, &FONT_S, b, armed ? C_WHITE : TE_G3);
        for (j = 0; j < 16u; j++) {
            uint32_t a = j * len / 16u, z = (j + 1u) * len / 16u, k, on = 0;
            if (z == a) z = a + 1u;
            for (k = a; k < z && k < NSTEP; k++) if (trk_step_on(t, k)) on = 1;
            cv_rect(106 + (int32_t)j * 8, y + 5, 6, 8, on ? (armed ? TE_COL[i] : TE_DIM[i]) : jg_mix(pal_bg, TE_COL[i], 36));
        }
    }
    cv_blit(0, y0);
}

/* REC armed (stopped: waiting for the first note, or PLAY), its count-in, or a free take running
 * (seq.c). Armed, the dials say how it records: KNOB 1 MODE free / tempo (an empty project),
 * KNOB 2 LENGTH (1, 2 or 4 bars), KNOB 3 START note / count, KNOB 4 QUANT on / off (2.7) (ui_input.c rec_knobs). The four tracks
 * stay in view; the REC LED blinks while armed, is lit during the take. */
UI_SMALL __attribute__((noinline)) static void rec_screen_draw(void)
{
    static uint32_t head, body, rows, foot, dials;
    static uint8_t layout;
    uint32_t sig, take = ft_on, empty = take || project_empty(), rt = take ? ft_trk % NTRK : song.sel;
    uint32_t blink = (fm1_ms / 250u) & 1u, secs = take ? ft_t * CTL / FS : 0u, bars = 0, bpm = 0;
    uint32_t lay = take ? 1u : 2u, free = empty && !rec_tempo && !take, count = ci_on;
    if (take)
        bars = ft_fit(ft_t, &bpm);
    if (!rec_shown || lay != layout) {
        ui_clear(0, 0, 240, 240);
        ui.force = 1;
    }
    rec_shown = 1;
    layout = (uint8_t)lay;
    te_header(take ? "free take" : count ? "count-in" : "rec ready", TE_RED, &head, -1);
    if (take) {                                         /* free take: the time, the loop it makes */
        sig = 1000003u + rt * 7919u + blink * 31u + secs * 131u + bars * 17u + bpm * 3u;
        if (ui.force || sig != body) {
            char b[24];
            uint32_t n = secs > 99u ? 99u : secs;
            body = sig;
            cv_begin(240, 106, C_BLACK);
            te_disc(18, 30, 9, blink ? TE_RED : jg_mix(TE_RED, 0, 170));
            if (n >= 10u)
                te_digit(36, 4, 32, 56, 7, n / 10u, C_WHITE);
            te_digit(76, 4, 32, 56, 7, n % 10u, C_WHITE);
            cv_text(112, 44, &FONT_S, "s", TE_G3);
            cv_rect(132, 6, 1, 54, TE_G1);
            if (bars) {
                fmt_int(b, (int32_t)bars);
                cv_text(146, 4, &FONT_L, b, TE_COL[rt & 3u]);
                cv_text(146 + text_w(&FONT_L, b) + 6, 18, &FONT_S, bars == 1u ? "bar" : "bars", TE_G3);
                fmt_int(b, (int32_t)bpm);
                cv_text(146, 42, &FONT_S, b, C_WHITE);
                cv_text(146 + text_w(&FONT_S, b) + 4, 42, &FONT_S, "bpm", TE_G3);
            } else {
                cv_text(146, 4, &FONT_L, "-", TE_G3);
            }
            te_text_c(120, 80, "press rec on the 1", TE_RED);
            cv_blit(0, 42);
        }
        rec_rows(rt, take, 148u, &rows);
        if (ui.force || foot != 1u) {
            foot = 1u;
            cv_begin(240, 16, C_BLACK);
            cv_text(4, 0, &FONT_S, "rec: close", TE_G3);
            cv_text(236 - text_w(&FONT_S, "play: drop"), 0, &FONT_S, "play: drop", TE_G3);
            cv_blit(0, 224);
        }
        return;
    }
    foot = 0;
    /* armed / counting in: what happens next */
    sig = 2000003u + empty * 7u + free * 11u + rec_count * 13u + count * 17u + ci_beat * 19u + blink * 31u +
          rec_quant_off * 37u;
    if (ui.force || sig != body) {
        static const char *const L1[3] = {"play freely", "play a note", "press play"};
        static const char *const L2[3] = {"then rec on the 1", "it starts the loop", "4 clicks, then rec"};
        static const char *const L3[3] = {"the tempo follows you", "play: go  rec: cancel", "rec: cancel"};
        uint32_t m = free ? 0u : rec_count ? 2u : 1u;
        body = sig;
        cv_begin(240, 64, C_BLACK);
        if (count) {                                    /* the count-in: 4, 3, 2, 1 */
            te_digit(96, 4, 30, 54, 6, 4u - (ci_beat > 3u ? 3u : ci_beat), C_WHITE);
            te_disc(60, 31, 12, TE_RED);
            cv_text(144, 14, &FONT_S, "count-in", TE_G4);
            cv_text(144, 34, &FONT_S, "rec: cancel", TE_G3);
        } else {
            te_disc(28, 30, 18, blink ? TE_RED : jg_mix(TE_RED, 0, 170));
            te_disc(28, 30, 7, C_BLACK);
            cv_text(60, 6, &FONT_S, L1[m], C_WHITE);
            cv_text(60, 24, &FONT_S, L2[m], TE_G4);
            cv_text(60, 42, &FONT_S, L3[m], TE_G3);
        }
        cv_blit(0, 42);
    }
    rec_rows(rt, 0u, 106u, &rows);
    {   /* the dials: how it records */
        static char v[3][10];
        static const char *const LAB_E[4] = {"mode", "length", "start", "quant"};
        static const char *const LAB_F[4] = {"mode", "", "", "quant"};
        static const char *const LAB_N[4] = {"", "length", "start", "quant"};
        static const char *const LAB_0[4] = {"", "", "", ""};
        const char *val[4] = {v[0], v[1], v[2], rec_quant_off ? "off" : "on"};   /* (2.7) QUANT */
        int32_t ratio[4] = {0, 0, 0, 0};
        uint32_t len = (uint32_t)clamp(TSEL->p[P_SLEN], 1, 64);
        str_cpy(v[0], rec_tempo ? "tempo" : "free", sizeof v[0]);
        if (len % 16u == 0u) {
            fmt_int(v[1], (int32_t)(len / 16u));
            str_cpy(v[1] + str_len(v[1]), len == 16u ? " bar" : " bars", 6);
        } else {
            fmt_int(v[1], (int32_t)len);
            str_cpy(v[1] + str_len(v[1]), " st", 4);
        }
        str_cpy(v[2], rec_count ? "count" : "note", sizeof v[2]);
        ratio[0] = rec_tempo ? 1000 : 0;
        ratio[1] = (int32_t)(len - 1u) * 1000 / 63;
        ratio[2] = rec_count ? 1000 : 0;
        ratio[3] = rec_quant_off ? 0 : 1000;
        {
            const char *const *lab = count ? LAB_0 : !empty ? LAB_N : free ? LAB_F : LAB_E;
            uint32_t k;
            for (k = 0; k < 4u; k++)
                if (!lab[k][0])
                    val[k] = "";                        /* (a dial not shown: no value either) */
            te_dials(184, lab, val, ratio, rt * 7u + count * 3u, &dials);
        }
    }
}
