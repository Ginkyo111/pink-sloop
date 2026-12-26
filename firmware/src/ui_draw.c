/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* Felucca UI drawing: status bar (top), columns + gauges, graphs, focus readout,
 * footer (steps + engine / preset / page). */
static void draw_menu(void);
static uint32_t str_hash(uint32_t h, const char *s);

/* --------------------------------------------------------- drawing --- */
UI_SMALL static int is_eng_name(const char *s)                 /* one of the ENGINES[]->name strings */
{
    uint32_t e;
    for (e = 0; e < NENGINES; e++)
        if (s == ENGINES[e]->name)
            return 1;
    return 0;
}

/* at most 5 characters, and no wider than maxw */
UI_SMALL static void fit(char *d, const char *src, const felucca_font_t *f, int32_t maxw)
{
    str_cpy(d, src, is_eng_name(src) ? 8 : 6);           /* engine names are kept whole */
    while (d[0] && text_w(f, d) > maxw)
        d[str_len(d) - 1u] = 0;
}

/* what is left in the battery, 0..100 (-1: not read yet): its voltage (half of it on ADC ch3, 1023 = 3.3 V) on a lithium
 * cell's curve; what is shown moves by 2 at least, so it does not flicker */
UI_SMALL static int32_t batt_pct(void)
{
    static const uint16_t V[9] = {511, 542, 558, 573, 580, 589, 604, 620, 643};     /* 3.3 3.5 3.6 3.7 3.74 3.8 3.9 4.0 4.15 V */
    static const uint8_t P[9] = {0, 5, 12, 28, 40, 55, 72, 86, 100};
    static int32_t shown = -1;
    int32_t v = song.batt_raw, i = 0, p;
    if (!v)
        return -1;
    while (i < 7 && v > V[i + 1])
        i++;
    p = clamp(P[i] + (v - V[i]) * (P[i + 1] - P[i]) / (V[i + 1] - V[i]), 0, 100);
    if (shown < 0 || p > shown + 1 || p < shown - 1)
        shown = p;
    return shown;
}
/* charging (a USB host powers us; there is no charger status line): it fills, step by step, every 0.4 s */
UI_SMALL static int32_t batt_shown(void)
{
    return usb.config && !usb.suspended ? (int32_t)((fm1_ms / 400u) % 5u) * 25 : batt_pct();
}

/* top bar: transport, BPM, octave | USB, battery, CPU; messages replace it */
UI_SMALL static void draw_head(void)
{
    char b[16];
    int32_t x;
    uint32_t sig = head_sig() * 31u + (uint32_t)(song.octave + 8) * 11u + (ui.msg_t ? str_hash(7u, ui.msg) : 0u) +
                   (uint32_t)song.g[G_BPM] * 101u + (ui.bpm_t != 0) * 31u + mlu.on * 7919u;
    if (!ui.force && sig == ui.head_sig)
        return;
    ui.head_sig = sig;
    cv_begin(240, H_HEAD, C_BLACK);
    if (ui.msg_t) {
        cv_tile(2, 1, text_w(&FONT_S, ui.msg) + 14, 18, C_HI);      /* a message: a lit label */
        cv_text(9, 2, &FONT_S, ui.msg, C_BLACK);
        cv_blit(0, Y_HEAD);
        return;
    }
    fmt_int(b, song.g[G_BPM]);
    x = cv_text(4, 2, &FONT_S, b, ui.bpm_t ? C_WHITE : C_HI);   /* white while SELECT turns it */
    if (mlu.on) {                                     /* MIDI LEARN on (2.6, GLO + F#3) */
        cv_text(x + 4, 2, &FONT_S, "LEARN", C_AMB);
    } else if (song.octave) {                         /* (the keys moved) */
        str_cpy(b, song.octave > 0 ? "oct+" : "oct", 5);
        fmt_int(b + str_len(b), song.octave);
        cv_text(x + 4, 2, &FONT_S, b, C_AMB);
    }
    head_bar(0, 0);
    cv_rule(19);
    cv_blit(0, Y_HEAD);
}
/* full redraw: the strips (head, columns, graph, foot) cover the rest, so only
 * the space between them is cleared, then the rules are drawn */
#define COL_Y 22                                     /* the columns: cards, 60 x 48 with their gaps */
static int16_t big_r[4];                            /* (graph_big) each column's gauge and icon */
static uint8_t big_ic[4], big_k[4];                 /* .. and its drawing (graph_big) */
static int big_now(void);
static void full_name(char *b, const char *l, uint32_t icon);
enum { BK_UP, BK_BI, BK_WAVE, BK_LOW, BK_DJ, BK_LIST };     /* BK_LIST + its last place */
UI_SMALL static void draw_frame(void)
{
    ui_clear(0, H_HEAD, 240, COL_Y - H_HEAD);
    ui_clear(0, Y_SEP_END, 240, Y_GRAPH - Y_SEP_END);
    ui_clear(0, Y_GRAPH + H_GRAPH, 240, Y_FOOT - Y_GRAPH - H_GRAPH);
}

/* one column: [icon] LABEL / value unit / gauge, redrawn only when it changed.
 * ratio: 0..1000 for the gauge, -1 = no gauge. icon: ICON_* (icons.c), ICON_AUTO = by label */
#define LABEL_X (FELUCCA_ICONS ? ICON_CELL + ICON_GAP : 0)
UI_SMALL static void draw_column(uint32_t c, const char *label, const char *val, const char *unit, uint16_t vc,
                        int32_t ratio, uint32_t icon)
{
    char l[8], v[8], u[8], key[32];
    int32_t x, gw = 52;
    if (icon == ICON_AUTO)
        icon = icon_for_label(label);
    fit(l, label, &FONT_S, 54 - LABEL_X);
    fit(v, val, &FONT_S, is_eng_name(val) ? 56 : 40);   /* engine names whole */
    fit(u, unit, &FONT_S, 54 - text_w(&FONT_S, v) - 3);
    str_cpy(key, l, 8);                                 /* cache key: texts + colour + gauge */
    str_cpy(key + str_len(key), "|", 2);
    str_cpy(key + str_len(key), v, 8);
    str_cpy(key + str_len(key), "|", 2);
    str_cpy(key + str_len(key), u, 8);
    {
        uint32_t n = str_len(key);
        key[n] = (char)('A' + (vc == C_WHITE) + (vc == C_DIM) * 2 + cv_glow * 4);
        key[n + 1] = (char)(' ' + (ratio < 0 ? 0 : 1 + ratio / 20));
        key[n + 2] = (char)(icon == ICON_NONE ? '~' : '!' + icon % 90u);   /* same label, other icon */
        key[n + 3] = 0;
    }
    if (c < 4u) {                                       /* (the big values: their own fit) */
        str_cpy(ui.big_l[c], l, 8);
        fit(ui.big_v[c], val, &FONT_L, 112 - (unit[0] ? 4 : 0));
        str_cpy(ui.big_u[c], unit, 8);
        big_r[c] = (int16_t)ratio, big_ic[c] = (uint8_t)icon, big_k[c] = 0;
        ui.big_c[c] = vc;
    }
    if (c == ui.hot_col) {
        str_cpy(ui.focus_l, l, 8);
        str_cpy(ui.focus_v, v, 8);
        str_cpy(ui.focus_u, u, 8);
    }
    if (big_now() || (!ui.force && str_eq(key, ui.col[c])))      /* (the big cards say it all) */
        return;
    str_cpy(ui.col[c], key, sizeof ui.col[c]);
    cv_begin(60, Y_SEP_END - COL_Y, C_BLACK);
    if (l[0]) {                                         /* the card: the knob's colour on its left, brighter while turned */
        int hot = vc == C_WHITE;
        cv_panel(1, 0, 58, 47, ui_acc(), hot ? 96 : 16);
        cv_card(8, 0, 44, 2, 1, ui_acc());
    }
    {                                                   /* its name in full, if it fits (the drawing under it says the rest) */
        char name[14];
        full_name(name, l, icon);
        cv_text(3, 4, &FONT_S, text_w(&FONT_S, name) <= 56 ? name : l, ui_acc());
    }
    x = cv_text(4, 21, &FONT_S, v, vc);
    cv_text(x + 3, 21, &FONT_S, u, C_GRAY);
    if (ratio >= 0)
        cv_gauge(5, 39, gw - 2, ratio, vc == C_DIM ? C_DIM : ui_acc(), vc == C_WHITE);
    cv_blit(c * 60u, COL_Y);
}

/* a graph's ground: a card, faint columns, its base line */
UI_SMALL static void graph_ruler(int32_t base)
{
    int32_t x, y;
    cv_panel(1, -22, 238, 120, TE_COL[song.sel & 3u], 6);
    for (x = 30; x < 240; x += 30)
        for (y = -14; y < 92; y += 4)
            cv_pset(x, y, C_DIM);
    cv_rect(6, base, 228, 1, C_DIM);
}
/* Matches voice.c: attack is linear, decay and release are exponential
 * (env += (target - env) * k each tick, ~99 % after the set time). Time
 * axis is the parameter value (the times themselves are exponential). */
UI_SMALL static void graph_adsr(const track_t *t, uint16_t c)
{
    int32_t a = 4 + t->p[P_ATK] * 50 / 127, d = 6 + t->p[P_DEC] * 50 / 127, r = 6 + t->p[P_REL] * 60 / 127;
    int32_t top = 8, bot = 90, sus = t->p[P_SUS] * 1000 / 127;          /* 0..1000 */
    int32_t x0 = 6, x1 = x0 + a, x3 = 232 - r, x, e = 32768;            /* e: exp(-4.6 u), Q15 */
    int16_t y[240];
#define EGY(lvl) ((int16_t)(bot * 16 - (lvl) * (bot - top) * 2 / 125))
    for (x = 0; x < 240; x++) {
        int32_t lvl;
        if (x <= x1) {                                                  /* attack: linear */
            lvl = x < x0 ? 0 : (x - x0) * 1000 / a;
        } else if (x <= x1 + d) {                                       /* decay: exponential to SUS */
            e = (e * (32768 - 150733 / d)) >> 15;                       /* k^d = exp(-4.6) */
            lvl = sus + ((1000 - sus) * e >> 15);
        } else if (x <= x3) {                                           /* sustain */
            lvl = sus;
            e = 32768;
        } else {                                                        /* release: exponential to 0 */
            e = (e * (32768 - 150733 / r)) >> 15;
            lvl = sus * e >> 15;
        }
        y[x] = EGY(lvl);
    }
    graph_ruler(bot);
    cv_curve(y, bot, c);
    cv_node(x1, y[x1] >> 4, C_WHITE), cv_node(x1 + d, y[x1 + d] >> 4, C_WHITE);     /* the knobs' points */
    cv_node(x3, y[x3] >> 4, C_WHITE), cv_node(232, y[232] >> 4, C_WHITE);
#undef EGY
}

UI_SMALL static void graph_lfo(const track_t *t, uint16_t c)
{
    int32_t x;
    int16_t w[240];
    uint32_t ph = (uint32_t)t->p[P_LPHASE] << 25;
    for (x = 0; x < 240; x++) {                      /* (lfo_wave only reads the track) */
        w[x] = (int16_t)(800 - lfo_wave((track_t *)t, ph + (uint32_t)x * (0xFFFFFFFFu / 120u)) * 38 / 2048);
        if (t->p[P_LWAVE] == 4)
            w[x] = (int16_t)(800 - ((int32_t)((x / 20 * 2654435761u) >> 16) - 32768) * 38 / 2048);
    }
    graph_ruler(50);
    cv_curve(w, 50, c);
}

UI_SMALL static void graph_steps(const track_t *t, uint16_t c)
{
    uint32_t i, len = (uint32_t)t->p[P_SLEN];
    for (i = 0; i < NSTEP; i++) {                    /* 4 rows of 16 thin bars */
        int32_t x = 6 + (int32_t)(i % 16u) * 14 + (int32_t)(i % 16u) / 4 * 4, y = 6 + (int32_t)(i / 16u) * 24;
        const step_t *st = &t->step[i];
        if (i >= len)
            continue;
        if (step_on(st))
            cv_rect(x, y, 1, 14, c);
        else if (st->time == ST_TIE)
            cv_rect(x, y + 6, 1, 8, C_DIM);
        else
            cv_rect(x, y + 13, 1, 1, C_DIM);
        if (st->flags & SF_ACCENT)
            cv_rect(x - 1, y - 2, 3, 1, c);
        if ((song.playing && i == t->seq_idx) || i == ui.cursor)
            cv_rect(x - 1, y + 16, 3, 3, C_WHITE);
    }
}
/* STEP page: the cursor's 16-step bank as a little piano roll */
/* (2.7.2) SEQ > NOTES: the pattern as a piano roll (cv_oy 0, the whole strip). Each note a bar as long as its
 * step and TIEs, its FORCE as its fill (GHOST dark, SOFT hollow, NORM / HARD full, ACC a white cap), a SLIDE's line to
 * the next; the note under edit outlined in white, its name over it; the C rows named on the left, the beats ruled;
 * the playhead a line. The rows follow the note under edit when the pattern spans more than 18 semitones */
UI_SMALL static void graph_roll(const track_t *t, uint16_t c)
{
    uint32_t len = trk_len(t), nv = NV_ZOOM[clamp(1 + (int8_t)ui.zoom, 0, 3)], v0, i, j;
    int32_t lo = 127, hi = 0, x0 = 22, w = 240 - 22 - 2, top = 14, bot = H_GRAPH - 4 - (ui.sheet ? 18 : 0), rh, sel_note = last_note, cx;
    const step_t *cs = &t->step[ui.cursor];
    char b[12];
    if (nv > len)
        nv = len;
    v0 = ui.cursor / nv * nv;
    for (i = 0; i < len; i++)
        for (j = 0; j < t->step[i].n; j++) {
            if (t->step[i].note[j] < lo) lo = t->step[i].note[j];
            if (t->step[i].note[j] > hi) hi = t->step[i].note[j];
        }
    if (step_on(cs))
        sel_note = cs->note[ui.note_k % cs->n];
    if (lo > hi)
        lo = hi = sel_note;
    if (hi - lo < 11) {                                 /* (an octave at least: rows of a sane height) */
        lo = clamp((lo + hi) / 2 - 6, 0, 115);
        hi = lo + 11;
    }
    if (hi - lo > 17) {                                 /* (a wide pattern: 18 rows around the note under edit) */
        lo = clamp(sel_note - 8, lo, hi - 17);
        hi = lo + 17;
    }
    lo = clamp(lo - 1, 0, 127), hi = clamp(hi + 1, 0, 127);
    rh = (bot - top) / (hi - lo + 1);
    fmt_int(b, (int32_t)v0 + 1);
    str_cpy(b + str_len(b), "-", 2);
    fmt_int(b + str_len(b), (int32_t)(v0 + nv > len ? len : v0 + nv));
    cv_text(2, 0, &FONT_S, b, C_GRAY);
    str_cpy(b, "ZOOM ", 12);
    fmt_int(b + 5, (int32_t)nv);
    cv_text(238 - text_w(&FONT_S, b), 0, &FONT_S, b, C_DIM);
    for (i = (uint32_t)lo; i <= (uint32_t)hi; i++) {    /* rows: the scale's notes (none: the black keys' bands), the C's ruled and named */
        int32_t y = bot - ((int32_t)i - lo + 1) * rh;
        uint32_t pc = i % 12u;
        if (t->p[P_SCALE]) {                            /* the scale's notes lit, its root in the track's colour */
            uint32_t deg = (i + 120u - (uint32_t)t->p[P_ROOT]) % 12u;
            if ((scale_mask(t) >> deg) & 1u)
                cv_rect(x0, y, w, rh - (rh > 3), deg ? TE_G1 : jg_mix(pal_bg, c, 84));
        } else if ((0x54Au >> pc) & 1u) {
            cv_rect(x0, y, w, rh, TE_G1);
        }
        if (!pc) {
            note_name(b, i);
            cv_text(0, y + rh / 2 - 6, &FONT_S, b, C_DIM);
            cv_rect(x0, y + rh - 1, w, 1, C_GRAY);
        }
    }
    for (i = 0; i <= nv; i++)                           /* the beats (4 steps), a tick on each step */
        if (i % 4u == 0u)
            cv_rect(x0 + (int32_t)i * w / (int32_t)nv, top, 1, bot - top, i % 16u ? C_DIM : C_GRAY);
        else if (nv <= 32u)
            cv_rect(x0 + (int32_t)i * w / (int32_t)nv, bot + 1, 1, 2, C_DIM);
    for (i = 0; i < len; i++) {                         /* the notes (one starting before the view: its part in it) */
        const step_t *st = &t->step[i];
        uint32_t n = note_len(t, i), f;
        int32_t xa, xb, y;
        if (!step_on(st) || i + n <= v0 || i >= v0 + nv)
            continue;
        xa = x0 + ((int32_t)i - (int32_t)v0) * w / (int32_t)nv + 1;
        xb = x0 + ((int32_t)(i + n) - (int32_t)v0) * w / (int32_t)nv - 1;
        xa = xa < x0 ? x0 : xa;
        xb = xb > x0 + w ? x0 + w : xb;
        for (j = 0; j < st->n; j++) {
            if (st->note[j] < lo || st->note[j] > hi)
                continue;
            y = bot - ((int32_t)st->note[j] - lo + 1) * rh + 1;
            f = note_force(st, j);
            if (f)
                cv_card(xa, y, xb - xa, rh - 1, 2, c);
            else
                cv_rect(xa, y, xb - xa, rh - 1, TE_DIM[song.sel & 3u]);
            if (f == 1u && rh > 4)                      /* SOFT: hollow */
                cv_rect(xa + 1, y + 1, xb - xa - 2, rh - 3, C_BLACK);
            if (f == 4u)                                /* ACC: a white cap */
                cv_rect(xa, y, xb - xa, 2, C_WHITE);
            if ((st->flags & SF_SLIDE) && j == 0u)
                cv_rect(xb, y + rh / 2 - 1, 4, 2, c);
            if (i == ui.cursor && j == ui.note_k % st->n) {   /* the note under edit */
                cv_rect(xa - 2, y - 2, xb - xa + 4, 1, C_WHITE), cv_rect(xa - 2, y + rh - 1, xb - xa + 4, 1, C_WHITE);
                cv_rect(xa - 2, y - 2, 1, rh + 2, C_WHITE), cv_rect(xb + 1, y - 2, 1, rh + 2, C_WHITE);
                note_name(b, st->note[j]);
                cv_text(xa, y - 15 < top ? y + rh + 1 : y - 15, &FONT_S, b, C_WHITE);
            }
        }
    }
    cx = x0 + ((int32_t)ui.cursor - (int32_t)v0) * w / (int32_t)nv;
    if (!step_on(cs) && sel_note >= lo && sel_note <= hi) {   /* an empty step: a frame where a note would go */
        int32_t y = bot - (sel_note - lo + 1) * rh + 1, xw = w / (int32_t)nv - 2;
        cv_rect(cx + 1, y - 1, xw, 1, C_WHITE), cv_rect(cx + 1, y + rh - 1, xw, 1, C_WHITE);
        cv_rect(cx + 1, y - 1, 1, rh, C_WHITE), cv_rect(cx + xw, y - 1, 1, rh, C_WHITE);
    }
    if (song.playing && t->seq_idx >= v0 && t->seq_idx < v0 + nv) {   /* the playhead */
        int32_t x = x0 + ((int32_t)t->seq_idx - (int32_t)v0) * w / (int32_t)nv;
        cv_rect(x, top, 1, bot - top, C_HI);
        cv_rect(x - 2, top, 5, 2, C_HI);
    }
    if (ui.sheet) {                                     /* OCT+ held: the note's sheet */
        char nu[8];
        const char *val[6] = {cs->flags & SF_SLIDE ? "ON" : "OFF", nu, FILL_N[step_fill(t, ui.cursor) % 3u], "", "", ""};
        fmt_int(nu, t->micro[ui.cursor]);
        if (t->micro[ui.cursor] > 0) { nu[0] = '+'; fmt_int(nu + 1, t->micro[ui.cursor]); }
        sheet_bar(H_GRAPH - 16, SHEET_N, val, ui.sheet - 1u, TE_DIM[song.sel & 3u]);
    }
}
UI_SMALL static void graph_scale(const track_t *t, uint16_t c)    /* an octave of a keyboard: the scale's keys lit */
{
    static const uint8_t WH[7] = {0, 2, 4, 5, 7, 9, 11}, BL[5] = {1, 3, 6, 8, 10}, BX[5] = {0, 1, 3, 4, 5};
    uint32_t i, mask = scale_mask(t), root = (uint32_t)t->p[P_ROOT];
    cv_panel(1, -22, 238, 120, c, 6);
    for (i = 0; i < 12u; i++) {
        uint32_t k = i < 7u ? WH[i] : BL[i - 7u], deg = (k + 12u - root) % 12u, on = (mask >> deg) & 1u;
        int32_t x = i < 7u ? 9 + (int32_t)i * 32 : 9 + BX[i - 7u] * 32 + 21, w = i < 7u ? 30 : 22, h = i < 7u ? 100 : 60;
        uint16_t f = on ? (deg ? c : C_WHITE) : i < 7u ? jg_mix(pal_bg, C_AMB, 110) : jg_mix(pal_bg, 0, 120);
        if (i >= 7u)
            cv_rect(x - 2, -14, w + 4, h + 2, C_INK);
        if (on && i >= 7u) {                         /* a small key: dark, its end lit when it is in the scale */
            cv_card(x, -14, w, h, 4, jg_mix(c, 0, 160));
            cv_card(x + 4, h - 21, w - 8, 3, 1, c);
        } else if (on)
            cv_tile(x, -14, w, h, f);
        else
            cv_card(x, -14, w, h, 4, f);
        if (!deg) {                                  /* the root */
            jg_dot(x + w / 2, h - 26, 64, c);
        }
    }
}

UI_SMALL static void graph_fx(const track_t *t, uint16_t c)       /* four faders under their knobs */
{
    uint32_t i;
    int32_t y;
    (void)c;
    for (i = 0; i < 4u; i++) {
        int32_t h = t->p[P_DIST + i] * 80 / 127, x = (int32_t)i * 60;
        uint16_t k = ui_acc();
        cv_panel(x + 1, -22, 58, 120, k, 8);
        for (y = 0; y <= 10; y++)
            cv_rect(x + 14, 8 + y * 8, y % 5 ? 4 : 7, 1, C_DIM), cv_rect(x + (y % 5 ? 42 : 39), 8 + y * 8, y % 5 ? 4 : 7, 1, C_DIM);
        cv_card(x + 26, 4, 8, 88, 4, jg_mix(pal_bg, 0, 130));
        if (h) {
            cv_card(x + 27, 88 - h, 6, h + 3, 3, jg_mix(k, pal_bg, 130));
        }
        cv_card(x + 19, 82 - h, 22, 12, 4, k);     /* the cap */
        cv_rect(x + 22, 87 - h, 16, 2, C_INK);
    }
}
/* SLICER page: the pattern's 16 steps, a 'x' step a full bar; a '.' step: GATE a bar as high as
 * it stays open (DEPTH), STUT hatched (it repeats the last 'x'); the step playing underlined.
 * Grey when the SLICER is OFF. */
UI_SMALL static void graph_slicer(const track_t *t, uint16_t c)
{
    uint32_t i, pat = sl_pattern(t), mode = (uint32_t)t->p[P_SLCR], cur = sl[t - trk].idx;
    int32_t open = 70 - t->p[P_SLDEPTH] * 70 / 127;      /* px a closed GATE step keeps */
    uint16_t col = mode == SL_OFF ? C_DIM : c;
    for (i = 0; i < 16u; i++) {
        int32_t x = 4 + (int32_t)i * 14 + (int32_t)(i / 4u) * 2, y;
        if ((pat >> i) & 1u) {
            cv_tile(x, 10, 12, 70, col);
        } else if (mode == SL_STUT) {
            for (y = 10; y < 80; y += 4)
                cv_rect(x, y, 11, 1, col);
        } else {
            cv_rect(x, 79, 11, 1, C_LINE);
            if (open)
                cv_card(x, 80 - open, 12, open, 3, C_DIM);
        }
        if (mode != SL_OFF && i == cur)
            cv_rect(x, 85, 11, 3, C_WHITE);
    }
}
UI_SMALL static uint32_t steps_hash(const track_t *t)
{
    uint32_t h = 2166136261u, i;
    for (i = 0; i < NSTEP; i++) {
        const step_t *st = &t->step[i];
        h = (h ^ (st->note[0] + st->n * 128u + st->time * 1024u + st->flags * 4096u + st->note[1] * 65536u)) *
            16777619u;
    }
    return h;
}

UI_SMALL static uint32_t str_hash(uint32_t h, const char *s)
{
    while (*s)
        h = (h ^ (uint8_t)*s++) * 16777619u;
    return h;
}

/* a page drawn with its values large (graph_big) */
UI_SMALL static int big_page(const page_t *pg)            /* (2.6: the INSERT pages too: their middle stayed empty) */
{
    return (pg->graph == GR_NONE || pg->graph == GR_INS) && pg->scope != SC_SONG && pg->scope != SC_DRUM;
}
UI_SMALL static uint32_t graph_signature(void)
{
    const page_t *pg = cur_page();
    const track_t *t = TSEL;
    uint32_t h = 2166136261u ^ cv_glow, i;
    if (ui.hot_t && settings.zoom)
        h = str_hash(str_hash(str_hash(h ^ 0x5555u, ui.focus_v), ui.focus_l), ui.focus_u);
    if (!ui.home)
        for (i = 0; i < 4u; i++)
            h = h * 31u + (uint32_t)(big_r[i] + 1) + big_ic[i] * 1009u;
    if (!ui.home && big_page(pg))                    /* the big values: as the columns show them */
        for (i = 0; i < 4u; i++)
            h = str_hash(str_hash(str_hash(h ^ ui.big_c[i] * 31u, ui.big_v[i]), ui.big_l[i]), ui.big_u[i]);
    if (ui.home)
        return h ^ (ui.frame / 2u);                  /* scope: redraw every other frame */
    h ^= (uint32_t)pg->graph * 131u + TSEL->eng_req + song.sel * 7777u;
    for (i = 0; i < P_COUNT; i++)
        h = (h ^ (uint32_t)t->p[i]) * 16777619u;
    h ^= (uint32_t)TSEL->preset * 7u + (uint32_t)song.g[G_SLOT] * 13u + TSEL->user * 257u + up_gen * 7919u + ui.uslot * 104729u;
    {   /* (2.7) the favourites: the PRESETS list and its FAV column */
        uint32_t q;
        for (q = 0; q < FAV_N; q++) h = h * 31u + fav[q];
    }
    if (pg->graph == GR_SLCR && t->p[P_SLCR])        /* the SLICER's step playing */
        h ^= (sl[song.sel].idx + 1u) * 2654435761u;
    if (pg->graph == GR_SLOTS)                       /* (a checksum over each slot) */
        for (i = 0; i < 4u; i++)
            h ^= (uint32_t)project_used(i) << (20u + i);
    if (pg->graph == GR_STEPS || pg->graph == GR_ROLL) {
        uint32_t ph = song.playing ? t->seq_idx : 0xFFFFu;
        if (pg->graph == GR_ROLL)                    /* (2.7.2 NOTES: the note under edit, the zoom, the sheet) */
            h ^= ui.note_k * 104729u + ui.zoom * 7u + ui.sheet * 977u + (uint32_t)t->micro[ui.cursor] * 31337u +
                 step_fill(t, ui.cursor) * 3u + last_note * 65537u;
        h ^= steps_hash(t) + ph * 31u + ui.cursor * 7919u;
    }
    return h;
}
/* preset browser: the list by kind (ui.c BANK), the current one in white */
UI_SMALL static void graph_browse(void)
{
    uint32_t total, cur = preset_pos(&total), e, k;
    int32_t row;
    if (!total)
        return;
    for (row = -3; row <= 3; row++) {
        int32_t y = 4 + (row + 3) * 17;
        char tag[5], nm[13];
        int sel = row == 0;
        uint32_t n = (cur + total * 4u + (uint32_t)row) % total;
        e = preset_at(n, &k);
        if (e == NENGINES) {                             /* user preset: "U07" and its name */
            up_slot_label(tag, k);
            up_name(k, nm);
        } else {                                         /* its kind: BASS, KEYS, PAD... */
            str_cpy(tag, preset_kind(n), sizeof tag);
            str_cpy(nm, ENGINES[e]->presets[k].name, sizeof nm);
        }
        {   /* the track's colour; the rows fade away from the one picked */
            uint16_t k = TE_COL[song.sel & 3u];
            int32_t far = (row < 0 ? -row : row) * 46;
            if (sel) {
                cv_tile(2, y - 1, 236, 18, TE_COL[song.sel & 3u]);
                cv_text(14, y, &FONT_S, tag, C_INK);
                cv_text(54, y, &FONT_S, nm, C_INK);
                continue;
            }
            jg_oval(7 * 16, (y + 8) * 16, 40, 40, 0, jg_mix(k, pal_bg, far));
            cv_text(14, y, &FONT_S, tag, jg_mix(k, pal_bg, far + 30));
            cv_text(54, y, &FONT_S, nm, jg_mix(C_HI, pal_bg, far));
        }
    }
}

/* user preset slots around the selected one: "U07  NAME" / EMPTY, the selected one in white */
UI_SMALL static void graph_user(void)
{
    int32_t row, first = clamp((int32_t)ui.uslot - 3, 0, UP_SLOTS - 7);
    for (row = 0; row < 7; row++) {
        uint32_t k = (uint32_t)(first + row);
        int32_t y = 4 + row * 17;
        char tag[4], nm[13];
        int sel = k == ui.uslot, used = up_used(k);
        up_slot_label(tag, k);
        if (used)
            up_name(k, nm);
        else
            str_cpy(nm, "EMPTY", sizeof nm);
        if (sel)
            cv_tile(2, y - 1, 236, 18, used ? TE_COL[song.sel & 3u] : C_DIM);
        else
            jg_oval(7 * 16, (y + 8) * 16, 36, 36, 0, used ? TE_COL[song.sel & 3u] : C_LINE);
        cv_text(14, y, &FONT_S, tag, sel ? C_INK : C_GRAY);
        cv_text(54, y, &FONT_S, nm, sel ? C_INK : used ? C_HI : C_DIM);
    }
}

/* the sections A..D (the four slots): used / empty, the selected one in white */
UI_SMALL static void graph_slots(void)
{
    uint32_t i;
    for (i = 0; i < 4u; i++) {
        int32_t y = 8 + (int32_t)i * 26;
        char b[4];
        int sel = (int32_t)i + 1 == song.g[G_SLOT];
        b[0] = (char)('A' + i);
        b[1] = 0;
        cv_panel(2, y - 4, 236, 24, TE_COL[i], sel ? 90 : 10);
        if (project_used(i))
            cv_tile(7, y - 1, 22, 18, TE_COL[i]);
        cv_text(14, y, &FONT_S, b, project_used(i) ? C_INK : TE_COL[i]);
        cv_text(40, y, &FONT_S, project_used(i) ? "USED" : "EMPTY", project_used(i) ? (sel ? C_WHITE : C_HI) : C_DIM);
    }
}

/* TRACKS page: four channel strips (mixer style), one under each column: number +
 * REC / ARM / MUTE, the sound's short name, then a level fader with the output meter
 * (note activity), the pattern over its LEN (time running down; bar width = notes in
 * the step) and the play head. The selected track is drawn bright. Every part is
 * its own small canvas with its own signature: while the transport runs only the
 * head markers and the meters move. (No ZOOM focus here.) */
#define TS_HEAD_Y (Y_GRAPH + 2)
#define TS_NAME_Y (Y_GRAPH + 20)
#define TS_Y (Y_GRAPH + 38)
#define TS_H 84                                      /* body: rows Y_GRAPH + 38 .. + 121 */
static struct {
    uint32_t head[NTRK], name[NTRK], fader[NTRK], ov[NTRK], mark[NTRK];
    uint8_t meter[NTRK];
} ts;

UI_SMALL static int32_t meter_px(int32_t a)                   /* |sample| (Q15) -> px: 6 dB = TS_H / 10 */
{
    int32_t lg = 0, v;
    if (a < 64)
        return 0;
    while ((a >> lg) > 1)
        lg++;
    v = lg * 8 + (((a << 3) >> lg) & 7);             /* 8 log2(a): 48 (-54 dB) .. 128 (+6 dB) */
    return clamp((v - 48) * (TS_H - 2) / 80, 0, TS_H - 2);
}

UI_SMALL static uint32_t trk_level(uint32_t c)                /* LEVEL 0..127 (the drum track: GLO > DRUMS LEVEL) */
{
    return (uint32_t)(c == TRK_DRUM ? song.g[G_DRLVL] : trk[c].p[P_LEVEL]) & 127u;
}

UI_SMALL static void trk_short_name(uint32_t c, char *b)      /* the track's sound, b holds 13 */
{
    const track_t *t = &trk[c];
    const engine_t *e = ENGINES[t->eng_req % NENGINES];
    if (c == TRK_DRUM)
        str_cpy(b, "DRUM", 13);
    else if (user_of(t) < UP_SLOTS)
        up_name(user_of(t), b);
    else if (e->npresets)
        str_cpy(b, e->presets[t->preset % e->npresets].name, 13);
    else
        str_cpy(b, e->name, 13);
}

UI_SMALL static void draw_tracks(void)
{
    uint32_t c;
    if (ui.force) {
        ui_clear(0, Y_GRAPH, 240, H_GRAPH);
        for (c = 0; c < NTRK; c++)
            ts.meter[c] = 0;
    }
    for (c = 0; c < NTRK; c++) {
        track_t *t = &trk[c];
        uint32_t x0 = c * 60u + 4u, sel = c == song.sel, lvl = trk_level(c), mute = !lvl || t->p[P_MUTE];
        uint32_t arm = (song.rec >> c) & 1u, st = arm ? (song.playing ? 1u : 2u) : mute ? 3u : 0u, sig;
        uint32_t len = t->p[P_SLEN] > 0 ? (uint32_t)t->p[P_SLEN] : 1u, row = 0xFFFFu;
        int32_t pk, m;
        char b[16];
        if (c == TRK_DRUM) {
            pk = drums.peak;
            drums.peak = 0;
        } else {
            pk = t->peak;
            t->peak = 0;
        }
        /* head: number (white = selected), REC / ARM / MUTE */
        sig = 1u + sel + st * 2u;
        if (ui.force || sig != ts.head[c]) {
            ts.head[c] = sig;
            b[0] = (char)('1' + c);
            b[1] = 0;
            cv_begin(54, 16, C_BLACK);
            cv_text(0, 0, &FONT_S, b, sel ? C_WHITE : C_GRAY);
            if (sel)
                cv_rect(0, 15, 8, 1, C_WHITE);
            if (st == 1u || st == 2u) {
                cv_rect(14, 5, 6, 6, st == 1u ? C_WHITE : C_AMB);
                cv_text(24, 0, &FONT_S, st == 1u ? "REC" : "ARM", st == 1u ? C_WHITE : C_AMB);
            } else if (st) {
                cv_text(14, 0, &FONT_S, "MUTE", C_DIM);
            }
            cv_blit(x0, TS_HEAD_Y);
        }
        /* the sound: preset name (user preset, DRUM), cut to the column */
        trk_short_name(c, b);
        while (b[0] && text_w(&FONT_S, b) > 54)
            b[str_len(b) - 1u] = 0;
        sig = str_hash(2u + sel, b);
        if (ui.force || sig != ts.name[c]) {
            ts.name[c] = sig;
            cv_begin(54, 16, C_BLACK);
            cv_text(0, 0, &FONT_S, b, sel ? C_HI : C_DIM);
            cv_blit(x0, TS_NAME_Y);
        }
        /* fader (LEVEL) + meter of the output */
        m = mute ? 0 : meter_px(pk);
        if (m < ts.meter[c] - 3)
            m = ts.meter[c] - 3;                     /* falls ~20 dB/s */
        ts.meter[c] = (uint8_t)(m < 0 ? 0 : m);
        sig = 1u + lvl + ts.meter[c] * 128u + sel * 65536u + (sel && ui.hot_t && ui.hot_col == 1u) * 131072u +
              (t->p[P_MUTE] != 0) * 262144u;
        if (ui.force || sig != ts.fader[c]) {
            int32_t fy = (int32_t)(TS_H - 2u) - (int32_t)lvl * (TS_H - 4) / 127;
            ts.fader[c] = sig;
            cv_begin(12, TS_H, C_BLACK);
            cv_rect(3, 0, 1, TS_H, C_LINE);
            if (lvl) {
                cv_rect(2, fy, 3, TS_H - fy, C_DIM);
                cv_rect(0, fy - 1, 7, 2, (sig & 131072u) ? C_WHITE : sel ? C_HI : C_GRAY);
            } else {
                cv_rect(0, TS_H - 2, 7, 2, C_DIM);
            }
            if (ts.meter[c])
                cv_rect(9, TS_H - ts.meter[c], 3, ts.meter[c], C_AMB);
            cv_blit(x0, TS_Y);
        }
        /* the pattern: one band per step over LEN, a note step as wide as its notes */
        sig = steps_hash(t) * 31u + len * 7u + sel;
        if (ui.force || sig != ts.ov[c]) {
            uint32_t i;
            ts.ov[c] = sig;
            cv_begin(34, TS_H, C_BLACK);
            cv_rect(17, 0, 1, TS_H, C_LINE);
            for (i = 0; i < len; i++) {
                const step_t *s = &t->step[i];
                int32_t r0 = (int32_t)(i * TS_H / len), r1 = (int32_t)((i + 1u) * TS_H / len), h = r1 - r0;
                if (h > 2)
                    h--;                             /* a gap between steps when there is room */
                if (h < 1)
                    h = 1;
                if (step_on(s)) {
                    int32_t w = 2 + 6 * (int32_t)s->n;
                    cv_rect(17 - w / 2, r0, w, h, (s->flags & SF_ACCENT) && sel ? C_WHITE : sel ? C_HI : C_GRAY);
                } else if (s->time == ST_TIE) {
                    cv_rect(16, r0, 3, r1 - r0, C_DIM);
                }
            }
            cv_blit(x0 + 14u, TS_Y);
        }
        /* play head: a small arrow right of the pattern (white while recording) */
        if (song.playing)
            row = ((t->seq_idx % len) * 2u + 1u) * TS_H / (2u * len);
        sig = 1u + row + (st == 1u) * 65536u;
        if (ui.force || sig != ts.mark[c]) {
            int32_t i;
            ts.mark[c] = sig;
            cv_begin(5, TS_H, C_BLACK);
            if (row != 0xFFFFu)
                for (i = -2; i <= 2; i++) {
                    int32_t w = 5 - 2 * (i < 0 ? -i : i);
                    cv_rect(5 - w, (int32_t)row + i, w, 1, st == 1u ? C_WHITE : C_AMB);
                }
            cv_blit(x0 + 49u, TS_Y);
        }
    }
}

/* oscilloscope of the output, triggered on a rising zero crossing */
#include "scratch.h"                                /* sloop-lab: the snapshot in the main loop's shared scratch */
_Static_assert(sizeof main_scratch.snap == SCOPE_N * sizeof(int16_t), "the scratch holds the snapshot");
UI_SMALL static void graph_scope(uint16_t c)
{
    int16_t *snap = main_scratch.snap;
    uint32_t w = scope_w, i, trig = 0;
    int32_t x, peak = 1500;
    for (i = 0; i < SCOPE_N; i++) {
        snap[i] = scope_buf[(w + i) & (SCOPE_N - 1u)];
        if (snap[i] > peak)
            peak = snap[i];
        else if (-snap[i] > peak)
            peak = -snap[i];
    }
    for (i = 1; i < SCOPE_N - 240u; i++)
        if (snap[i - 1] < 0 && snap[i] >= 0) {
            trig = i;
            break;
        }
    {
        int16_t y[240];
        for (x = 0; x < 240; x++)
            y[x] = (int16_t)(800 - snap[trig + (uint32_t)x] * 704 / peak);   /* auto-scaled */
        graph_ruler(50);
        cv_curve(y, 50, c);
    }
}

/* SLOOP 2.4: a page without a graph (EDIT, VOICE, the DEST pages, GLOBAL, MASTER, SYSTEM...): four cards, 2 x 2 as the
 * knobs (KNOB 1 2 / KNOB 3 4), one value alone (FILTER) across the width: its name in full, its value large, a drawing of
 * it. While a knob turns its card is lit, the others step back. The columns (draw_columns, drawn first) fill ui.big_* */
UI_SMALL static int big_now(void)
{
    return !ui.home && big_page(cur_page()) && !(is_drum(TSEL) && !page_for_drum(cur_page()));
}
/* a short label -> its name in full, into b (none: as it is) */
UI_SMALL static void full_name(char *b, const char *l, uint32_t icon)
{
    const char *n = 0;
    str_cpy(b, l, 8);
    if (l[0] == 'R' && l[1] == 'E' && l[2] == 'V' && icon == ICON_ORDER)      /* (SLICE: the way it plays) */
        str_cpy(b, "REVERSE", 8);
    else if (label_find(l, &n) < sizeof LAB_ICON && n) {
        while (*n != '|')
            *b++ = *n++;
        *b = 0;
    }
}
/* the drawing of a value, 104 (or w) x 28: a wave, a filter's curve, a list's places, else bars rising to it (from the
 * middle for what goes both ways) */
UI_SMALL static void big_draw(int32_t x0, int32_t y0, int32_t w, uint32_t c, uint16_t k)
{
    int32_t kind = big_k[c], v = big_r[c], x, h, y;
    uint16_t lo = jg_mix(pal_bg, k, 70);
    if (v < 0)
        return;
    if (kind >= BK_LIST) {
        int32_t n = kind - BK_LIST + 1, at = (v * (n - 1) + 500) / 1000;
        for (x = 0; x < n; x++)
            cv_rect(x0 + x * w / n, y0 + 14, (x + 1) * w / n - x * w / n - 2, x == at ? 12 : 6, x == at ? k : lo);
        return;
    }
    if (kind <= BK_BI) {
        for (x = 0; x < w / 5; x++) {
            int32_t at = x * 1000 / (w / 5 - 1), mid = 500 - at < 0 ? at - 500 : 500 - at;
            h = kind == BK_BI ? 4 + mid * 24 / 500 : 4 + at * 24 / 1000;
            cv_rect(x0 + x * 5, y0 + 28 - h, 3, h, kind == BK_BI ? ((at >= 500) == (v >= 500) && mid <= (v > 500 ? v - 500 : 500 - v) ? k : lo)
                                                                : at <= v && v ? k : lo);
        }
        return;
    }
    for (x = 0, y = 14; x < w; x++) {
        int32_t old = y, e = v * w / 1000, p = (x * 512 / w) & 255;
        if (kind == BK_WAVE) {
            h = big_ic[c] == ICON_W_SIN ? 14 + (jg_sin((uint32_t)p * 4u) * 12 >> 15) : big_ic[c] == ICON_W_TRI ? 2 + (p < 128 ? p : 255 - p) * 24 / 127
                : big_ic[c] == ICON_W_SAW ? 2 + p * 24 / 255 : p < (big_ic[c] == ICON_W_PLS ? 64 : 128) ? 26 : 2;
        } else {                                        /* what passes: the lows up to it; DJ: from the middle, right the highs */
            int32_t q = kind == BK_LOW ? x - e : v < 500 ? x - e * 2 : v > 503 ? e * 2 - w - x : 0;
            h = clamp(q > 0 ? 24 - q * 2 : 24, 1, 24);
        }
        y = 28 - h;
        cv_rect(x0 + x, y0 + y, 1, kind == BK_WAVE ? 1 : 28 - y, lo);
        if (!x)
            old = y;
        cv_rect(x0 + x, y0 + (old < y ? old : y), 1, (old < y ? y - old : old - y) + 2, k);
    }
}
UI_SMALL static void graph_big(uint32_t row)
{
    uint32_t c, n = 0, any = 0;
    for (c = 0; c < 4u; c++)
        n += ui.big_l[c][0] != 0, any |= ui.big_l[c][0] && ui.big_c[c] == C_WHITE;
    for (c = row * 2u; c < row * 2u + 2u; c++) {
        int32_t x0 = c & 1u ? 121 : 1, w = n == 1u ? 238 : 118, x;
        int hot = ui.big_c[c] == C_WHITE;
        uint16_t k = ui_acc(), vc = ui.big_c[c] == C_DIM ? C_DIM : hot ? C_WHITE : C_HI;
        char name[14];
        if (!ui.big_l[c][0])
            continue;
        if (any && !hot)
            k = jg_mix(pal_bg, k, 140), vc = TE_G3;
        cv_panel(x0, 1, w, 86, k, hot ? 90 : 14);
        cv_tile(x0 + 6, 5, 18, 16, k);
        if (FELUCCA_ICONS && big_ic[c] != ICON_NONE)
            cv_icon(x0 + 9, 7, big_ic[c], C_INK);
        full_name(name, ui.big_l[c], big_ic[c]);
        cv_text(x0 + 28, 5, &FONT_S, name, k);
        cv_ink = k;
        x = text_w(&FONT_L, ui.big_v[c]) <= w - 14 ? cv_text(x0 + 6, 21, &FONT_L, ui.big_v[c], vc)
                                                    : cv_text(x0 + 6, 30, &FONT_S, ui.big_v[c], vc);
        cv_ink = 0;
        if (ui.big_u[c][0])
            cv_text(x + 3, 33, &FONT_S, ui.big_u[c], C_AMB);
        big_draw(x0 + 7, 54, w - 14, c, k);
    }
}

UI_SMALL static void draw_graph(void)
{
    static uint8_t dark;                              /* the ground as drawn (cv_glow) */
    const page_t *pg = cur_page();
    const track_t *t = TSEL;
    uint16_t c = TE_COL[song.sel & 3u];               /* LIVE: the curves in the track's colour */
    uint32_t sig, top, drum_note = !ui.home && is_drum(t) && !page_for_drum(pg);
    if (!ui.home && pg->graph == GR_TRK) {
        draw_tracks();
        ui.graph_top = 1;                            /* the next graph draws its top rows again */
        return;
    }
    sig = graph_signature();
    if (!ui.force && sig == ui.graph_sig)
        return;
    ui.graph_sig = sig;
    if (big_now()) {                                 /* from under the bar down to the foot, in two bands */
        for (top = 0; top < 2u; top++) {
            cv_begin(240, 88, C_BLACK);
            graph_big(top);
            cv_blit(0, COL_Y + top * 88u);
        }
        ui.graph_top = 1;
        return;
    }
    cv_begin(240, H_GRAPH, C_BLACK);
    cv_oy = G_OY;
    if (ui.home) {
        graph_scope(c);
    } else if (drum_note) {                          /* a page the drum track has no use for */
        static const char *const L[6] = {"SEQ", "BEATS AND SOUNDS", "HOME", "LEVEL, LENGTH, PAN", "GLO", "REVERB AND DELAY"};
        cv_text(24, 0, &FONT_S, "NOT FOR DRUMS. PRESS:", C_HI);     /* where the drums' own settings are */
        for (top = 0; top < 6u; top += 2u) {
            cv_tile(24, 20 + (int32_t)top * 12, 40, 18, c);
            cv_text(44 - text_w(&FONT_S, L[top]) / 2, 21 + (int32_t)top * 12, &FONT_S, L[top], C_BLACK);
            cv_text(72, 21 + (int32_t)top * 12, &FONT_S, L[top + 1u], TE_G4);
        }
    } else {
        switch (pg->graph) {
        case GR_ADSR:
            graph_adsr(t, c);
            break;
        case GR_LFO:
            graph_lfo(t, c);
            break;
        case GR_STEPS:
            graph_steps(t, c);
            break;
        case GR_ROLL:
            cv_oy = 0;
            graph_roll(t, c);
            break;
        case GR_SCALE:
            graph_scale(t, c);
            break;
        case GR_FX:
            graph_fx(t, c);
            break;
        case GR_SLCR:
            graph_slicer(t, c);
            break;
        case GR_BROWSE:
            cv_oy = 0;
            graph_browse();
            break;
        case GR_SLOTS:
            cv_oy = 0;
            graph_slots();
            break;
        case GR_USER:
            cv_oy = 0;
            graph_user();
            break;
        default:
            break;
        }
    }
    top = !ui.home && !drum_note && (pg->graph == GR_BROWSE || pg->graph == GR_SLOTS || pg->graph == GR_USER ||
                                     pg->graph == GR_ROLL || pg->graph == GR_SCALE);   /* these draw from the top */
    cv_oy = 0;
    if (ui.hot_t && settings.zoom && !(top && pg->graph == GR_ROLL && !drum_note)) {   /* (the big values show it already) */                 /* focus (menu ZOOM): the touched value, large and white */
        int32_t x;
        top = 1;
        cv_panel(4, 0, 146, 50, ui_acc(), 80);
        cv_text(12, 1, &FONT_S, ui.focus_l, ui_acc());
        cv_ink = ui_acc();
        x = cv_text(12, 16, &FONT_L, ui.focus_v, C_WHITE);
        cv_ink = 0;
        cv_text(x + 4, 30, &FONT_S, ui.focus_u, C_DIM);
    }
    /* graphs keep out of the top G_OY rows: skip them unless something is (or was) there */
    cv_blit_from(0, Y_GRAPH, top || ui.graph_top || ui.force || cv_glow != dark ? 0u : G_OY);
    dark = cv_glow;
    ui.graph_top = (uint8_t)top;
}

/* the page shown: its place in its family and how many (*n), as SELECT walks them (2.7: the screens of their own, SONG
 * and DRUMS, are not counted: SEQ is STEP 1/2, PATTERN 2/2; the page shown always counts) */
UI_SMALL static uint32_t page_pos(uint32_t *n)
{
    const page_t *pg = cur_page();
    uint32_t i, k = 0;
    *n = 0;
    for (i = 0; i < NPAGES; i++)
        if (PAGES[i].fam == pg->fam && (i == ui.page || (page_shown(&PAGES[i]) && PAGES[i].scope != SC_SONG &&
                                                         PAGES[i].scope != SC_DRUM))) {
            (*n)++;
            if (i == ui.page)
                k = *n;
        }
    return k;
}

UI_SMALL static void draw_foot(void)
{
    char s[48], pn[16], en[10], ti[20];
    uint32_t pages = 0, page = 0;                      /* (dots after the title: the family's pages, this one lit) */
    int32_t dots;
    const track_t *t = TSEL;
    uint32_t sig;
    const page_t *pg = cur_page();
    const engine_t *e = ENGINES[TSEL->eng_req % NENGINES];
    const char *ename = is_drum(t) ? "DRUM" : e->name;
    int32_t x;
    pn[0] = 0;
    if (is_drum(t))
        str_cpy(pn, DRUM_KIT_NAMES[drum_kit()], sizeof pn);
    else if (user_of(t) < UP_SLOTS)
        up_name(user_of(t), pn);                       /* a user preset */
    else if (e->npresets)
        str_cpy(pn, e->presets[TSEL->preset % e->npresets].name, sizeof pn);
    if (ui.home) {
        str_cpy(ti, "HOME", sizeof ti);
    } else {                                           /* page title + number in its family: "ENV DEST 2/2" */
        uint32_t n, k = page_pos(&n);
        const char *pt = pg->scope == SC_ENGINE ? e->page_title[pg->id[0] != P_E0] : 0;   /* EDIT: the engine's */
        str_cpy(ti, pt ? pt : pg->title, 10);
        if (n > 1) {
            pages = n, page = k;
        }
    }
    str_cpy(s, ename, sizeof s);
    s[str_len(s) + 1u] = 0;
    s[str_len(s)] = (char)('1' + song.sel);
    str_cpy(s + str_len(s), pn, 16);
    str_cpy(s + str_len(s), ti, sizeof ti);
    {   /* step markers: the playhead only when it is in the shown bank, the cursor only in SEQ */
        uint32_t ph = song.playing && t->seq_idx / 16u == ui.bank ? t->seq_idx : 0xFFu;
        sig = str_hash(0x9E3779B9u, s) + ph * 97u + (song.seq_mode ? ui.cursor : 0xFFu) * 3001u + steps_hash(t) +
              ui.bank * 7u + (uint32_t)t->p[P_SLEN] * 13u + page * 7001u + pages * 911u;
    }
    if (!ui.force && sig == ui.foot_sig)
        return;
    ui.foot_sig = sig;
    cv_begin(240, H_FOOT, C_BLACK);
    {
        uint32_t i;
        for (i = 0; i < 16u; i++) {                   /* row 1: the cursor's bank as 16 thin bars */
            uint32_t si = ui.bank * 16u + i;
            int32_t sx = 3 + (int32_t)i * 14 + (int32_t)(i / 4u) * 4;
            const step_t *st = &t->step[si];
            if (si >= (uint32_t)t->p[P_SLEN])
                continue;
            if (step_on(st))
                cv_tile(sx, 2, 12, 9, TE_COL[song.sel & 3u]);
            else
                cv_card(sx, 2, 12, 9, 2, jg_mix(pal_bg, TE_COL[song.sel & 3u], 58));
            if ((song.playing && si == t->seq_idx) || (song.seq_mode && si == ui.cursor)) {
                cv_rect(sx + 1, 13, 10, 2, C_WHITE);
            }
        }
    }
    x = 4, dots = (int32_t)pages * 5 + (pages ? 2 : 0);
    if (FELUCCA_ICONS) {                              /* row 2: engine icon + name, preset, page */
        cv_icon(x, 21, engine_icon(ename), TE_COL[song.sel & 3u]);
        x += 14;
    }
    fit(en, ename, &FONT_S, 90 - (x - 4));
    x = cv_text(x, 20, &FONT_S, en, C_HI);
    {
        char pf[16];
        int32_t room = 236 - dots - text_w(&FONT_S, ti) - 10 - (x + 10);
        str_cpy(pf, pn, sizeof pf);
        while (pf[0] && text_w(&FONT_S, pf) > room)
            pf[str_len(pf) - 1u] = 0;
        cv_text(x + 10, 20, &FONT_S, pf, C_AMB);
    }
    cv_text(236 - dots - text_w(&FONT_S, ti), 20, &FONT_S, ti, C_GRAY);
    for (sig = 1; sig <= pages; sig++)
        cv_rect(237 - dots + (int32_t)sig * 5 - 3, 26, 3, sig == page ? 5 : 3, sig == page ? C_WHITE : C_DIM);
    cv_blit(0, Y_FOOT);
}
UI_SMALL static void draw_columns(void)
{
    uint32_t c;
    char val[12];
    const char *unit;
    if (ui.home) {
        for (c = 0; c < 4u; c++) {
            int16_t *vp;
            const param_desc_t *d = home_param(c, &vp);
            param_format(d, *vp, val, &unit);
            draw_column(c, d->label, val, unit, VAL(c), RATIO(d, *vp), param_icon(d, *vp));
        }
        return;
    }
    if (is_drum(TSEL) && !page_for_drum(cur_page())) {   /* "DRUM TRACK" (the graph says so) */
        for (c = 0; c < 4u; c++)
            draw_column(c, "", "", "", C_HI, -1, ICON_AUTO);
        return;
    }
    if (cur_page()->scope == SC_TRK) {                 /* TRACK LEVEL LEN PAN of the selected track */
        const track_t *t = TSEL;
        uint32_t lvl = trk_level(song.sel);
        fmt_int(val, (int32_t)song.sel + 1);
        draw_column(0, "TRACK", val, "/4", VAL(0u), (int32_t)song.sel * 1000 / (NTRK - 1), ICON_AUTO);
        if (!lvl || t->p[P_MUTE]) {                    /* (MUTE: a turn of KNOB 2 unmutes, tracks_edit) */
            str_cpy(val, "MUTE", 12);
            unit = "";
        } else if (is_drum(t)) {
            fmt_int(val, (int32_t)lvl);
            unit = "";
        } else {
            param_format(&TP[P_LEVEL], (int32_t)lvl, val, &unit);
        }
        draw_column(1, "LEVEL", val, unit, lvl && !t->p[P_MUTE] ? VAL(1u) : C_DIM, (int32_t)lvl * 1000 / 127, ICON_AUTO);
        param_format(&TP[P_SLEN], t->p[P_SLEN], val, &unit);
        draw_column(2, "LEN", val, unit, VAL(2u), RATIO(&TP[P_SLEN], t->p[P_SLEN]), ICON_AUTO);
        param_format(&TP[P_PAN], t->p[P_PAN], val, &unit);
        draw_column(3, "PAN", val, unit, VAL(3u), RATIO(&TP[P_PAN], t->p[P_PAN]), param_icon(&TP[P_PAN], t->p[P_PAN]));
        return;
    }
    if (cur_page()->graph == GR_BROWSE) {
        uint32_t total, cur = preset_pos(&total);
        char u[8];
        fmt_int(val, (int32_t)cur + 1);
        str_cpy(u, "/", 8);
        fmt_int(u + 1, (int32_t)total);
        draw_column(0, "No.", val, u, VAL(0u), -1, ICON_NONE);
        draw_column(1, "ENG", ENGINES[TSEL->eng_req]->name, "", VAL(1u), -1, engine_icon(ENGINES[TSEL->eng_req]->name));
        draw_column(2, "", "", "", C_HI, -1, ICON_AUTO);
        draw_column(3, "FAV", fav_has(fav_key()) ? "ON" : "--", "", VAL(3u), -1, ICON_NONE);   /* (2.7) KNOB 4 */
        return;
    }
    if (cur_page()->graph == GR_USER) {                  /* SLOT, then three GO buttons */
        int used = up_used(ui.uslot);
        up_slot_label(val, ui.uslot);
        draw_column(0, "SLOT", val, "", VAL(0u), (int32_t)ui.uslot * 1000 / (int32_t)(UP_SLOTS - 1u), ICON_AUTO);
        draw_column(1, "LOAD", "--", "", used ? C_HI : C_DIM, -1, ICON_AUTO);
        draw_column(2, "ERASE", "--", "", used ? C_HI : C_DIM, -1, ICON_AUTO);
        draw_column(3, "SAVE", "--", "", C_HI, -1, ICON_AUTO);
        return;
    }
    if (cur_page()->scope == SC_STEP) {                 /* (2.7.2) NOTES: NOTE PITCH LEN FORCE of the note under edit */
        const step_t *st = &TSEL->step[ui.cursor];
        char sn[8], sl[8], u[8], ln[8];
        int on = step_on(st);
        uint32_t k = on ? ui.note_k % st->n : 0u;
        fmt_int(sn, (int32_t)ui.cursor + 1);
        str_cpy(sl, "/", 8);
        fmt_int(sl + 1, TSEL->p[P_SLEN]);
        draw_column(0, "NOTE", sn, sl, VAL(0u), -1, ICON_AUTO);
        u[0] = 0;
        if (on) {
            note_name(val, st->note[k]);
            if (st->n > 1u) {                             /* a chord: which of its notes */
                fmt_int(u, (int32_t)k + 1);
                str_cpy(u + str_len(u), "/", 2);
                fmt_int(u + str_len(u), st->n);
            }
        } else {
            str_cpy(val, "--", 12);
        }
        draw_column(1, "PITCH", val, u, on ? VAL(1u) : C_DIM, -1, ICON_AUTO);
        if (on)
            fmt_int(ln, (int32_t)note_span(TSEL, ui.cursor));
        else
            str_cpy(ln, "--", 8);
        draw_column(2, "LEN", ln, on ? "STEP" : "", on ? VAL(2u) : C_DIM, -1, ICON_AUTO);
        draw_column(3, "FORCE", on ? FORCE_N[note_force(st, k)] : "--", "", on ? VAL(3u) : C_DIM, -1, ICON_AUTO);
        return;
    }
    for (c = 0; c < 4u; c++) {
        int16_t *vp;
        const param_desc_t *d = page_desc(cur_page(), c, &vp);
        if (cur_page()->graph == GR_SLOTS && c == 1u) {   /* 2.6: ERASE, lit while the slot holds a project */
            draw_column(1, "ERASE", "--", "", project_used((uint32_t)song.g[G_SLOT] - 1u) ? C_HI : C_DIM, -1, ICON_AUTO);
            continue;
        }
        if (!d || !d->label || d->label[0] == '-') {
            int st = c == 2u && cur_page()->id[3] == G_NEWPRJ && cur_page()->scope == SC_GLOBAL;   /* (TOOLS) */
            draw_column(c, st ? "STYLE" : "", st ? "--" : "", "", C_HI, -1, ICON_AUTO);
            continue;
        }
        if (cur_page()->id[c] == G_INFO && cur_page()->scope == SC_GLOBAL && !usb.config) {   /* not connected: the
                                                       * USB status instead of the CPU (2.4: MIDI is MIDI OUT, ROUT is IN) */
            str_cpy(val, !usb.up ? "OFF" : usb.config ? "MIDI" : usb.setups ? "ENUM" : usb.sof_seen ? "BUS" : "WAIT", 12);
            unit = "USB";
            draw_column(c, "USB", val, unit, C_HI, -1, ICON_AUTO);
            continue;
        }
        if (cur_page()->id[c] == G_INFO && cur_page()->scope == SC_GLOBAL) {
            fmt_int(val, (int32_t)(song.cpu_q8 * 100u / 256u));
            unit = "%";
        } else {
            param_format(d, *vp, val, &unit);
        }
        draw_column(c, d->label, val, unit, VAL(c), d->fmt == F_ENUM && d->max < 2 ? -1 : RATIO(d, *vp),
                    param_icon(d, *vp));
        big_r[c] = d->names == N_GO || d->names == N_DASH ? -1 : (int16_t)RATIO(d, *vp);
        big_k[c] = big_ic[c] >= ICON_W_SIN && big_ic[c] <= ICON_W_PLS ? BK_WAVE : d->fmt == F_CUTOFF ? BK_LOW : d->fmt == F_FILT ? BK_DJ
                   : d->fmt == F_ENUM && d->max < 24 ? (uint8_t)(BK_LIST + d->max) : d->min < 0 ? BK_BI : BK_UP;
    }
}


/* the UI's timers, once a frame whatever the screen (a message, the BPM highlight, an armed GO, the
 * white value of the knob just turned) */
UI_SMALL static void ui_timers(void)
{
    if (ui.msg_t)
        ui.msg_t--;
    if (ui.bpm_t)
        ui.bpm_t--;
    if (ui.arm_t && !--ui.arm_t)
        ui.arm = 0;
    if (ui.hot_t)
        ui.hot_t--;
}

static void vis_draw(void);                     /* ui_vis.c */
static int vis_shown(void);
static uint8_t vis_on, vis_shown_last, vis_name_t;   /* the visualiser (ui_vis.c): on, drawn last frame, its name's time */
/* while it plays the cards' ground lights up on the bar's first beat and comes back, 95 ms; a little on the
 * beats between, 50 ms */
UI_SMALL static void beat_glow(void)
{
    static uint32_t d0, was;
    uint32_t at = song.playing ? clk_beat : 0xFFFFFFFFu, d;
    if (at != was)
        was = at, d0 = fm1_ms;
    d = fm1_ms - d0;
    cv_glow = !song.playing || ui.menu || ui.hold_kind || rec_wait || ft_on ? 0u : at & 3u ? d < 50u : d < 60u ? 2u : d < 95u;
#if FELUCCA_ARRANGER
    if (on_song_page())
        cv_glow = 0;
#endif
}
UI_SMALL static void ui_draw(void)
{
    ui.frame++;
    beat_glow();
    pads_tick();
    if (rec_go) {                                       /* the take started: say so */
        rec_go = 0;
        ui_message("RECORDING");
    }
    if (ft_bars) {                                      /* a free take closed: the loop it made */
        char m[24];
        uint32_t n = ft_bars;
        ft_bars = 0;
        if (n == 0xFFu) {
            ui_message("TAKE DROPPED");
        } else {
            str_cpy(m, n == 1u ? "LOOP 1 BAR " : n == 2u ? "LOOP 2 BARS " : "LOOP 4 BARS ", sizeof m);
            fmt_int(m + str_len(m), song.g[G_BPM]);
            str_cpy(m + str_len(m), " BPM", sizeof m - str_len(m));
            ui_message(m);
        }
    }
    if (er_flash) {                                     /* EDIT + key took something out */
        er_flash = 0;
        if (!ui.msg_t)
            ui_message("ERASED");
    }
    if (!ui.menu && (ui.layer != LY_PLAY || ui.hold_kind)) {   /* a layer held / a hold to confirm */
        if (ui.hold_kind)
            hold_screen_draw();
        else
            layer_screen_draw();
        ui_timers();
        ui.force = 0;
        return;
    }
    if (layer_shown) {                                  /* back to the page */
        layer_shown = 0;
        ui_clear(0, 0, 240, 240);
        ui.force = 1;
    }
    if ((rec_wait || ft_on) && !ui.menu && !on_song_page()) {   /* armed / free take */
        rec_screen_draw();
        ui_timers();
        ui.force = 0;
        return;
    }
    if (rec_shown) {                                    /* back to the page */
        rec_shown = 0;
        ui_clear(0, 0, 240, 240);
        ui.force = 1;
    }
#if FELUCCA_ARRANGER
    if (!ui.menu && on_song_page()) {
        song_screen_draw();
        ui_timers();
        ui.force = 0;
        return;
    }
#endif
    if (ui.menu) {
        draw_menu();
        ui_timers();
        ui.force = 0;
        return;
    }
    if (vis_shown()) {                                  /* the visualiser over the TRACKS screen */
        vis_draw();
        ui_timers();
        ui.force = 0;
        return;
    }
    if (vis_shown_last) {                               /* back from it */
        vis_shown_last = 0;
        vis_on = 0;
        ui_clear(0, 0, 240, 240);
        ui.force = 1;
    }
    if (!ui.home && cur_page()->scope == SC_TRK) {
        studio_tracks_draw();
        ui_timers();
        ui.force = 0;
        return;
    }
    if (on_drum_page()) {
        drum_screen_draw();
        ui_timers();
        ui.force = 0;
        return;
    }
    cursor_fix();
    {
        static uint8_t was;                             /* the big cards take the columns' place: all drawn again */
        if (was != big_now())
            was ^= 1u, ui.force = 1;
    }
    if (ui.force)
        draw_frame();
    felucca_dbg.stage = 3;
    draw_head();
    felucca_dbg.stage = 4;
    draw_columns();
    felucca_dbg.stage = 5;
    draw_graph();
    ui_timers();
    felucca_dbg.stage = 6;
    draw_foot();
    ui.force = 0;
}
