/* SPDX-License-Identifier: GPL-3.0-only */
/* Compact 240 x 240 song-order editor. All changes and flash saves require
 * stopped transport. The four existing project slots are sections A..D. */
static uint8_t song_cursor, song_store_armed, song_load_armed;
static uint32_t song_store_t;   /* when REC or OCT+ asked for its confirmation (ms) */
UI_SMALL static int on_song_page(void) { return cur_page()->scope == SC_SONG; }
UI_SMALL static void song_sane(void)                         /* a bad chain (blank / damaged settings): defaults */
{
    uint32_t i, ok = arrangement.count >= 1u && arrangement.count <= ARR_STEPS;
    for (i = 0; ok && i < arrangement.count; i++)
        ok = arrangement.entry[i].scene < ARR_SCENES && arrangement.entry[i].bars >= 1u && arrangement.entry[i].bars <= 64u;
    if (!ok)
        arr_defaults(&arrangement);
    if (song_cursor >= arrangement.count)
        song_cursor = (uint8_t)(arrangement.count - 1u);
}

/* SONG: the chain of sections (A..D in the colours of the mix), bars of each, where the song is */
static uint32_t head_sig(void);                     /* ui_studio.c */
static void head_bar(char tile, uint16_t tc);
static void head_line(int32_t y);
static void head_vu(void);
static uint8_t vu;
UI_SMALL static void song_screen_draw(void)
{
    song_sane();
    uint32_t i, start = song_cursor > 3u ? song_cursor - 3u : 0u;
    static uint32_t previous;
    const uint16_t *SC = MIX_COL;                   /* (a section is all the tracks: not an instrument's colour) */
    uint32_t sig = song_cursor + 17u * arrangement_enabled + 37u * song.playing +
                   71u * arrangement_clock.index + 127u * arrangement_clock.bar +
                   257u * arrangement.count + 509u * song.g[G_BPM] + head_sig() * 31u + (saved_t ? 40503u + saved_slot : 0u);
    static uint8_t vu_was;
    char b[30];
    for (i = 0; i < arrangement.count; i++)
        sig = sig * 31u + arrangement.entry[i].scene + 7u * arrangement.entry[i].bars;
    head_line(38);
    for (i = 0; i < ARR_SCENES; i++) sig = sig * 3u + (uint32_t)project_used(i);
    int only = !ui.force && !ui.msg_t && sig == previous;      /* only the level moved: the top rows */
    if (only && vu == vu_was) return;
    vu_was = vu;
    previous = ui.msg_t ? ~sig : sig;               /* redraw after a message expires */
    /* Draw one small band at a time: never exceed the 124-row canvas. */
    cv_begin(240, 38, C_BLACK);
    head_vu();
    head_bar(0, 0);                              /* (the same bar as on the other screens) */
    fmt_int(b, song.g[G_BPM]);
    cv_text(4, 4, &FONT_L, b, C_WHITE);
    cv_text(236 - 72, 20, &FONT_S, arrangement_enabled ? "song mode" : "loop mode", arrangement_enabled ? SC[3] : TE_G3);
    if (only)
        cv_h = 18;
    cv_blit(0, 0);
    if (only)
        return;
    {   /* the whole song in a strip: each entry as long as its bars, the chosen one (playing: the one heard) full, the place in white */
        uint32_t total = 0, at = 0, on = arrangement_clock.running;
        for (i = 0; i < arrangement.count; i++) total += arrangement.entry[i].bars;
        cv_begin(240, 12, C_BLACK);
        for (i = 0; i < arrangement.count; i++) {
            uint32_t n = arrangement.entry[i].bars, x = at * 238u / total, hot = i == (on ? arrangement_clock.index : song_cursor);
            cv_rect((int32_t)x + 1, 3, (int32_t)((at + n) * 238u / total - x) - 1, 6, jg_mix(pal_bg, SC[arrangement.entry[i].scene & 3u], hot ? 256 : 110));
            if (on && hot)
                cv_rect((int32_t)((at + arrangement_clock.bar) * 238u / total) + 1, 1, 3, 10, C_WHITE);
            at += n;
        }
        cv_blit(0, 40);
    }
    for (i = 0; i < 5u; i++) {
        uint32_t pos = start + i;
        cv_begin(240, 24, C_BLACK);
        if (pos < arrangement.count) {
            const arr_entry_t *e = &arrangement.entry[pos];
            int selected = pos == song_cursor, used = project_used(e->scene);
            uint16_t sc = SC[e->scene & 3u];
            int32_t w;
            uint16_t c = jg_mix(sc, pal[1], used ? 0 : 60), lo = jg_mix(pal_bg, sc, used ? 110 : 60);
            cv_card(1, 0, 238, 23, 6, jg_mix(pal_bg, c, selected ? 104 : used ? 44 : 30));
            fmt_int(b, (int32_t)pos + 1);
            cv_text(8, 4, &FONT_S, b, selected ? C_WHITE : jg_mix(sc, pal_bg, used ? 30 : 64));
            if (used) cv_tile(30, 2, 22, 19, sc); else cv_card(30, 2, 22, 19, 4, lo);   /* the section tile */
            b[0] = (char)('A' + e->scene); b[1] = 0;
            cv_text(37, 4, &FONT_S, b, used ? C_BLACK : sc);
            w = e->bars * 120 / 64 + 4;                 /* its length as a bar */
            cv_card(60, 7, w, 9, 3, used ? sc : jg_mix(pal_bg, sc, 36));
            fmt_int(b, e->bars);
            str_cpy(b + str_len(b), e->bars == 1 ? " bar" : " bars", 8);
            cv_text(60 + w + 6, 4, &FONT_S, used ? b : "empty", selected ? C_WHITE : jg_mix(sc, pal_bg, used ? 0 : 64));
            if (saved_t && saved_slot == e->scene)      /* just stored */
                cv_tick(214, 5, C_WHITE);
            if (arrangement_clock.running && arrangement_clock.index == pos) {
                cv_rect(60, 18, (int32_t)(arrangement_clock.bar + 1u) * w / (e->bars ? e->bars : 1), 2, C_WHITE);
                jg_dot(226, 11, 64, SC[1]);
            }
        }
        cv_blit(0, 52 + 24u * i);
    }
    cv_begin(240, 68, C_BLACK);
    if (ui.msg_t) {
        cv_tile(4, 4, 232, 28, C_HI);
        cv_text((240 - text_w(&FONT_S, ui.msg)) / 2, 10, &FONT_S, ui.msg, C_BLACK);
    } else {
        static const char *const L[4] = {"entry", "section", "bars", "length"};
        for (i = 0; i < 4u; i++) {
            cv_panel((int32_t)i * 60 + 1, 1, 58, 31, SC[i], 26);
            cv_knob((int32_t)i * 60 + 1, 1, i, SC[i]);
            cv_text((int32_t)i * 60 + 30 - text_w(&FONT_S, L[i]) / 2, 14, &FONT_S, L[i], TE_G4);
        }
    }
    /* what can be done now, no more */
    cv_text(4, 34, &FONT_S, song.playing ? "play: stop to edit" : project_used(arrangement.entry[song_cursor].scene) ? "rec: replace  oct+ x2: load" : "rec: store here", TE_G4);
    if (!song.playing)
        cv_text(4, 50, &FONT_S, arrangement_enabled ? "oct-: loop mode  save: keep" : "oct-: song mode  save: keep", TE_G3);
    cv_blit(0, 172);
}

UI_SMALL static void song_screen_input(uint32_t pressed, uint32_t home)
{
    uint32_t k, b;
    int32_t steps;
    song_sane();
    if (home == 1u) { go_home(); return; }       /* BT_TAP */
    for (k = 0; k < NB; k++) {
        if (!((pressed >> panel.btn[k]) & 1u)) continue;
        b = k;
        if ((b == B_PLAY || b == B_REC) && ft_owns_press())
            continue;                            /* (they close a free take: seq.c) */
        if (b == B_PLAY) {
            if (!song.playing && arrangement_enabled && !arr_valid(&arrangement, arrangement_ready())) {
                ui_message("EMPTY SECTION: REC");
            } else transport_req = song.playing ? 2 : 1;
        } else if (b == B_SEQ) {
            open_family(FAM_SEQ);
        } else if (b == B_SAVE || b == B_REC || b == B_OCTDN || b == B_OCTUP) {
            uint32_t scene = arrangement.entry[song_cursor].scene;
            if (song.playing || transport_req) { ui_message("STOP FIRST"); continue; }
            if (b == B_SAVE) {
                arrangement_save();
                song_store_armed = 0;
            } else if (b == B_OCTDN) {
                arrangement_enabled ^= 1u;
                ui_message(arrangement_enabled ? "SONG MODE" : "LOOP MODE");
            } else if (b == B_OCTUP) {                   /* load: a second press within 3 s (unsaved work goes) */
                if (song_load_armed && fm1_ms - song_store_t <= 3000u) {
                    song_load_armed = 0;
                    project_load(scene);
                } else {
                    song_load_armed = 1;
                    song_store_armed = 0;
                    song_store_t = fm1_ms;
                    ui_message("OCT+ AGAIN: LOAD");
                }
            } else if (project_used(scene) &&
                       (!song_store_armed || fm1_ms - song_store_t > 3000u)) {
                song_store_armed = 1;
                song_store_t = fm1_ms;
                ui_message("REC AGAIN: REPLACE");
            } else {
                project_save(scene);
                settings_save();
                song_store_armed = 0;
            }
        }
    }
    for (k = 0; k < 4u; k++) {
        steps = panel_enc(EN_K1 + k);
        if (!steps) continue;
        song_store_armed = 0;
        song_load_armed = 0;
        if (k == 0) {
            song_cursor = (uint8_t)clamp(song_cursor + steps, 0, arrangement.count - 1);
            continue;
        }
        if (song.playing || transport_req) { ui_message("STOP FIRST"); continue; }
        if (k == 1) arrangement.entry[song_cursor].scene = (uint8_t)clamp(arrangement.entry[song_cursor].scene + steps, 0, 3);
        if (k == 2) arrangement.entry[song_cursor].bars = (uint8_t)clamp(arrangement.entry[song_cursor].bars + steps, 1, 64);
        if (k == 3) {
            arrangement.count = (uint8_t)clamp(arrangement.count + steps, 1, ARR_STEPS);
            if (song_cursor >= arrangement.count) song_cursor = arrangement.count - 1;
        }
    }
    /* Unused encoders have no hidden action on this screen. */
    panel_enc(EN_SELECT); panel_enc(EN_ALGO); panel_enc(EN_PRESET);
}
