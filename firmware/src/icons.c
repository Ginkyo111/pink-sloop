/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* Parameter icons: a 12 x 12 px, 2-bit glyph left of each column label.
 * Art: assets/icons.png + icons.json -> build/gen/felucca_icons.h
 * (tools/gen_icons.py). Which icon a parameter gets is decided here, by its label.
 * FELUCCA_ICONS=0 turns them off (labels get their full width back). */
#include "felucca_icons.h"
#if FELUCCA_PACK
#define ICON_DATA ((const uint8_t (*)[36])(const void *)(pack_ram + PACK_ICON))
_Static_assert(PACK_SIZE - PACK_ICON == FELUCCA_ICONS_N * 36u, "the packed icons");
#endif
#ifndef FELUCCA_ICONS
#define FELUCCA_ICONS (FELUCCA_ICONS_N > 0)   /* on when the atlas has icons */
#endif
#if FELUCCA_ICONS && FELUCCA_ICONS_N == 0
#error "FELUCCA_ICONS=1 but felucca_icons.h has no icons (assets/icons.png missing?)"
#endif
#define ICON_NONE 0xFFu                   /* no icon (empty column) */
#define ICON_AUTO 0xFEu                   /* draw_column: look the label up */
#define ICON_GAP 2                        /* px between the icon and the label */

#if FELUCCA_ICONS
typedef struct {
    const char *label;
    uint8_t icon;
} icon_map_t;

/* label -> icon. Labels shared by several parameters (RATE, WAVE, SET) are
 * told apart by descriptor in param_icon(). Unknown labels get ICON_GENERIC. */
/* the labels: short, then the name in full where the short one hides it (the big cards: ui_draw.c graph_big); their icons */
static const char LAB_T[] =
    "LVL LEVEL|ATK ATTACK|DEC DECAY|SUS SUSTAIN|REL RELEASE|FLT TO FILTER|PIT TO PITCH|SHP TO SHAPE|FX|RATE|WAVE|PHS PHASE|FA"
    "DE|AMP TO VOLUME|MODE|OCT OCTAVES|GATE|SWG SWING|PROB CHANCE|HOLD|ORD ORDER|ROOT|SCL SCALE|QNT QUANT|TRN TRANSP|LE"
    "N LENGTH|DIV STEP|DST DISTORT|CHO CHORUS|DLY DELAY|REV REVERB|VCE VOICE MODE|GLD GLIDE|GLMOD GLIDE MODE|PRIO PRIORITY"
    "|ALLOC VOICE ORDER|DTUNE DETUNE|PAN|MUTE|BPM|CLK|TUNE|TIME|FDBK FEEDBACK|COLR COLOR|MIX|SIZE|DAMP|CRT CHO RATE|CDP CHO D"
    "EPTH|MIDI|SYNC CLOCK SYNC|ROUT|CPU|SLOT|SECT|LOAD|SAVE|ENG ENGINE|CLRSQ CLEAR NOTES|INIT RESET SOUND|ERASE|CH|LEVEL|OUT "
    "MIDI OUT|IN MIDI IN|CH1|CH2|CH3|CH4|OTHER|BEND PITCH BEND|DTN DETUNE|NOIS NOISE|CUT CUTOFF|RES RESONANCE|DRV DRIVE|KTR K"
    "EY FOLLOW|ALG ALGORITHM|R2 RATIO 2|R3 RATIO 3|R4 RATIO 4|IDX FM AMOUNT|MDEC FM DECAY|FB FEEDBACK|CHIP|DUTY|CRSH CRUSH|SW"
    "P SWEEP|VIB VIBRATO|ARP|TONE|SET|BITS|LOOP|WAVE2|DCW BEND|ENV|LINE|SUB|FOLD|WAV#|DCY|INT2 INTERVAL 2|INT3 INTERVAL 3|PW "
    "PULSE WIDTH|REG REGISTER|BODY|TOP|PERC PERCUSSION|CLICK|ROTR ROTARY|SRC SOURCE|START|PTCH PITCH|DCAY DECAY|POS POSITION|"
    "DENS DENSITY|SPRD SPREAD|VOWL VOWEL|VOWL2 VOWEL 2|TALK|SHIFT|BUZZ|BRTH BREATH|Q|RAND RANDOM|NOTE|PITCH|FORCE|STEP|FLAG|A"
    "CC ACCENT|SLD|USB|TRACK|SLCR SLICER|PAT PATTERN|DEPTH|ESYNC TEMPO SYNC|FILT FILTER|INSRT INSERT|DTUN DETUNE|TRK KEY FOLL"
    "OW|MLVL MOD LEVEL|MRAT MOD RATIO|MEG MOD ENV|VMOD VELOCITY|DRFT DRIFT|FREQ FREQUENCY|STRC STRUCTURE|BRIT BRIGHT|EXC EXCI"
    "TER|NEW NEW PROJECT|DUCK KICK DUCK|";
#if FELUCCA_PACK
#define LAB_T ((const char *)pack_ram2 + PACK2_LAB)
#endif
static const uint8_t LAB_ICON[] = {
    ICON_LEVEL, ICON_ATTACK, ICON_DECAY, ICON_SUSTAIN, ICON_RELEASE, ICON_CUTOFF, ICON_PITCH, ICON_SHAPE, ICON_MOD, ICON_RATE,
    ICON_WAVE, ICON_PHASE, ICON_FADE, ICON_LEVEL, ICON_ARP, ICON_OCTAVE, ICON_GATE, ICON_SWING, ICON_PROB, ICON_HOLD, ICON_ORDER,
    ICON_PITCH, ICON_SCALE, ICON_QUANTIZE, ICON_TRANSPOSE, ICON_LENGTH, ICON_DIVISION, ICON_DIST, ICON_CHORUS, ICON_DELAY,
    ICON_REVERB, ICON_VOICE, ICON_GLIDE, ICON_GLIDE, ICON_ORDER, ICON_VOICE, ICON_DETUNE, ICON_PAN, ICON_MUTE, ICON_TEMPO, ICON_TEMPO,
    ICON_TUNE, ICON_TIME, ICON_FEEDBACK, ICON_TONE, ICON_MIX, ICON_SIZE, ICON_DAMP, ICON_RATE, ICON_MOD, ICON_MIDI, ICON_TEMPO,
    ICON_MIX, ICON_CHIP, ICON_SAVE, ICON_SAVE, ICON_LOAD, ICON_SAVE, ICON_WAVE, ICON_CLEAR, ICON_CLEAR, ICON_CLEAR, ICON_MIDI,
    ICON_LEVEL, ICON_MIDI, ICON_MIDI, ICON_MIDI, ICON_MIDI, ICON_MIDI, ICON_MIDI, ICON_MIDI, ICON_TUNE, ICON_DETUNE, ICON_NOISE,
    ICON_CUTOFF, ICON_RESO, ICON_DRIVE, ICON_KEYTRACK, ICON_ALGORITHM, ICON_RATIO, ICON_RATIO, ICON_RATIO, ICON_MOD, ICON_DECAY,
    ICON_FEEDBACK, ICON_CHIP, ICON_PULSE, ICON_BITS, ICON_SWEEP, ICON_VIBRATO, ICON_ARP, ICON_TONE, ICON_SAMPLE, ICON_BITS, ICON_LOOP,
    ICON_WAVE, ICON_SHAPE, ICON_ENV, ICON_MIX, ICON_SUB, ICON_FOLD, ICON_WAVE, ICON_DECAY, ICON_TRANSPOSE, ICON_TRANSPOSE, ICON_PULSE,
    ICON_DRAWBAR, ICON_LEVEL, ICON_TONE, ICON_DECAY, ICON_ATTACK, ICON_VIBRATO, ICON_SAMPLE, ICON_STEPS, ICON_PITCH, ICON_DECAY,
    ICON_PHASE, ICON_GRAIN, ICON_NOISE, ICON_VOICE, ICON_VOICE, ICON_SWEEP, ICON_TRANSPOSE, ICON_PULSE, ICON_NOISE, ICON_RESO,
    ICON_PROB, ICON_PITCH, ICON_PITCH, ICON_ACCENT, ICON_STEPS, ICON_ACCENT, ICON_ACCENT, ICON_SLIDE, ICON_MIDI, ICON_MIX, ICON_SLICE,
    ICON_STEPS, ICON_MIX, ICON_TEMPO, ICON_CUTOFF, ICON_DRIVE, ICON_DETUNE, ICON_KEYTRACK, ICON_LEVEL, ICON_RATIO, ICON_ENV,
    ICON_ACCENT, ICON_VIBRATO, ICON_CUTOFF, ICON_SHAPE, ICON_TONE, ICON_NOISE, ICON_CLEAR, ICON_LEVEL};

/* the values: short, then in full (ui_draw.c draw_column) */
static const char VAL_T[] =
    "LP LOW PASS|BP BANDPASS|HP HIGHPASS|SQR SQUARE|TRI TRIANGLE|SIN SINE|PLS PULSE|NOIS NOISE|RND RANDOM|"
    "DN DOWN|UPDN UP-DOWN|DNUP DOWN-UP|ORD PLAYED|CONV CONVERGE|DIVG DIVERGE|LEG LEGATO|UNI UNISON|PHASR PHASER|"
    "FLANG FLANGER|CHOR CHORUS|STUT STUTTER|MELLO MELLOW|HOLLW HOLLOW|SMOOT SMOOTH|GOSPL GOSPEL|ANLG ANALOG|STRNG STRING|"
    "MEMB MEMBRANE|ROT ROTATE|INT INTERNAL|MIN MINOR|MAJ MAJOR|DOR DORIAN|PEN PENTA|LYD LYDIAN|CHR ALL|";
/* l's place in a list like these (none: past its end), *name: its name in full, up to the bar (0: as it is) */
UI_SMALL static uint32_t label_find(const char *p, const char *l, const char **name)
{
    const char *q;
    uint32_t i;
    for (i = 0, *name = 0; *p; i++) {
        for (q = l; *q && *q == *p; q++)
            p++;
        if (!*q && (*p == ' ' || *p == '|')) {
            *name = *p == ' ' ? p + 1 : 0;
            break;
        }
        while (*p++ != '|')
            ;
    }
    return i;
}
UI_SMALL static uint32_t icon_for_label(const char *l)
{
    const char *n;
    uint32_t i;
    if (!l || !l[0] || l[0] == '-')
        return ICON_NONE;
    i = label_find(LAB_T, l, &n);
    return i < sizeof LAB_ICON ? LAB_ICON[i] : ICON_GENERIC;
}

/* WAVE / WAVE2 set to a shape: that shape's icon (value names of the engines and the LFO) */
static const icon_map_t WAVE_ICON[] = {
    {"SIN", ICON_W_SIN}, {"TRI", ICON_W_TRI}, {"SAW", ICON_W_SAW}, {"SQR", ICON_W_SQR},
    {"PLS", ICON_W_PLS}, {"PWM", ICON_W_PWM}, {"S&H", ICON_W_SH}, {"NOIS", ICON_NOISE},
    {"DSIN", ICON_W_DSIN}, {"SPLS", ICON_W_SPLS}, {"RSAW", ICON_W_RSAW}, {"RTRI", ICON_W_RTRI},
    {"RTRP", ICON_W_RTRP},
};

UI_SMALL static uint32_t param_icon(const param_desc_t *d, int32_t v)
{
    uint32_t i;
    if (!d)
        return ICON_NONE;
    if (d->fmt == F_ENUM && d->names && v >= d->min && v <= d->max &&
        (str_eq(d->label, "WAVE") || str_eq(d->label, "WAVE2")))
        for (i = 0; i < sizeof(WAVE_ICON) / sizeof(WAVE_ICON[0]); i++)
            if (str_eq(d->names[v], WAVE_ICON[i].label))
                return WAVE_ICON[i].icon;
    if (d == &TP[P_LWAVE])
        return ICON_LFO_WAVE;                 /* "WAVE" is also the oscillator wave */
    if (d == &TP[P_ARATE] || d == &TP[P_SLRATE])
        return ICON_DIVISION;                 /* arp / SLICER RATE is a note division, not Hz */
    if (d->names == N_TRIO_MODE)
        return ICON_CUTOFF;                   /* TRIO's MODE is the filter type, not the arp mode */
#if FELUCCA_SLICE
    if (d->names == N_SLC_DIV)
        return ICON_SLICE;                    /* SLICE: DIV is the slicing, MODE the gate, REV the direction */
    if (d->names == N_SLC_MODE)
        return ICON_GATE;
    if (d->names == N_SLC_REV)
        return ICON_ORDER;
#endif
    return icon_for_label(d->label);
}

/* engine name (ENGINES[]->name, or "DRUM") -> icon */
UI_SMALL static uint32_t engine_icon(const char *name)
{
    static const icon_map_t M[] = {
        {"ANALOG", ICON_WAVE}, {"DIGITAL", ICON_ALGORITHM}, {"PHASE", ICON_PHASE}, {"LOFI", ICON_BITS},
        {"SAMPLE", ICON_SAMPLE}, {"VOICE", ICON_MOUTH}, {"TRIO", ICON_TRIO}, {"WHEEL", ICON_DRAWBAR},
        {"SLICE", ICON_SLICE},
        {"GRAIN", ICON_GRAIN},
        {"DRUM", ICON_DRUM},
    };
    uint32_t i;
    for (i = 0; i < sizeof M / sizeof M[0]; i++)
        if (str_eq(name, M[i].label))
            return M[i].icon;
    return ICON_GENERIC;
}

/* 2-bit icon, ink levels 1..3 = a third .. all of colour c (blended onto black, like cv_text) */
UI_SMALL static void cv_icon(int32_t x, int32_t y, uint32_t id, uint16_t c)
{
    uint16_t ramp[4];
    uint32_t a, i, j;
    const uint8_t *p;
    if (id >= FELUCCA_ICONS_N)
        return;
    for (a = 0; a < 4u; a++)
        ramp[a] = rgb565_over(c, a, 3u);               /* (2.7: onto the background; on black as before) */
    p = ICON_DATA[id];
    for (j = 0; j < ICON_CELL; j++)
        for (i = 0; i < ICON_CELL; i++) {
            uint32_t k = j * ICON_CELL + i, v = (p[k >> 2] >> (6u - 2u * (k & 3u))) & 3u;
            if (v)
                cv_pset(x + (int32_t)i, y + (int32_t)j, ramp[v]);
        }
}
#else
UI_SMALL static uint32_t icon_for_label(const char *l) { (void)l; return ICON_NONE; }
UI_SMALL static uint32_t param_icon(const param_desc_t *d, int32_t v) { (void)d; (void)v; return ICON_NONE; }
UI_SMALL static uint32_t engine_icon(const char *name) { (void)name; return ICON_NONE; }
UI_SMALL static void cv_icon(int32_t x, int32_t y, uint32_t id, uint16_t c) { (void)x; (void)y; (void)id; (void)c; }
#endif
