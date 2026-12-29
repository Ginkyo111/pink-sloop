/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* Small-canvas renderer (no full framebuffer). Draw text/lines into
 * an off-screen strip, then blit it in one DMA transfer. Pixels are stored
 * byte-swapped (the panel takes RGB565 big-endian). */
/* UI_SMALL: the screens' and the buttons' functions (panel.c, ui*.c, icons.c; never in the audio
 * path) are compiled for size (clang minsize, as -Oz). 2.7: the drums' SOUND page and the favourites
 * made the image overflow the flash (XIP); this gives it back with nothing taken out. */
#ifndef UI_SMALL
#if defined(__clang__)
#define UI_SMALL __attribute__((minsize))
#else
#define UI_SMALL
#endif
#endif
typedef struct {               /* a size of the one screen font (font_pink.h) */
    uint8_t h;
    uint8_t pad;               /* bitmap starts this many pixels left of the pen */
    uint8_t sh;                /* 1: drawn at 2x (L) */
} felucca_font_t;
#include "font_pink.h"

#define CV_MAX (240u * 124u)      /* the graph strip is 240 x 124 */
static uint8_t pan_ok;                                   /* ui_vis.c: its pictures lie unpacked in the canvas (1 the head up, 2 down too, 3 its eyes open) */
static uint16_t cv_px[CV_MAX] __attribute__((section(".pool"), aligned(4)));
static uint8_t cv_free;            /* the visualiser sends a copy: nothing reads cv_px meanwhile (ui_vis.c vis_send) */
static uint32_t cv_w, cv_h;
static int32_t cv_oy;            /* y offset for graph drawing */

#define RGB(r, g, b) ((uint16_t)((((r) >> 3) << 11) | (((g) >> 2) << 5) | ((b) >> 3)))
static uint16_t pal_bg;                  /* SLOOP 2.7: the background, black unless a theme says (palette_set) */
#define C_BLACK pal_bg                   /* the background (and dark text on a light tile) */
static uint16_t pal_hi = 0xFFFFu;        /* the accent: white unless a theme says (palette_set) */
#define C_WHITE pal_hi               /* accent only: what is being touched / where we are */
/* The screen is five steps of one colour, darkest to brightest, plus white.
 * Palettes are picked in the HOME-hold menu (COLOR). */
typedef struct {
    const char *name;
    uint16_t c[5];
    uint16_t trk[4], bg, hi;     /* Pink Sloop: each theme has its tracks' colours, ground and accent, */
    uint16_t mix[4];             /* .. what is about all the tracks (the mix, its sections A..D), */
    uint16_t top, low;           /* .. the large type, from top through white to low, */
    uint16_t vj[5];              /* .. ROUTE: its night, its four colours */
} palette_t;
/* the owner's look, made in the app: object 14 (storage.c OBJ_LOOK), read where it is in the flash, its length the same whatever is chosen:
 * nothing in it grows the firmware or its RAM. 0: none. With the theme (object 11) shown, its other colours; the letters, always */
typedef struct {
    palette_t p;                 /* (its name's place: "PKV1", as a program: vm_ok) */
    uint8_t neg, r;              /* the panel in negative; the corners: 0 ours, 1 square, 2 round */
    uint8_t dial, card, tile;    /* the drawing of the knobs (te_dial), of the grounds, of the keys (cv_card) */
    uint8_t calm;                /* what does not move: 1 the cards on the beat, 2 the tracks' pictures, 4 the meters; 8: fewer pictures a second */
    uint8_t arts;                /* the pictures of one's own, after the boot screen (art: from the start): 1 << a track; 16 the battery, 32 without figures, 64 nor its bolt */
    uint8_t move;                /* how those jump on a note, 0..6 (trk_tile); << 4: the cards' light, 1 every beat alike, 2 slowly (beat_glow) */
    uint16_t art;                /* 98 bytes a track (24 x 24 points, a bit each; 15 x 13 for the bar at the top), then the battery's 136 (32 x 17: its edge, its inside) */
    uint16_t bg;                 /* the picture behind the pages, from the start too (bg_over); 0: none */
    uint8_t steps;               /* the notes on TRACKS: 0 bars, 1 blocks, 2 points */
    uint8_t rsv2[3];
    uint8_t font[897 + 3];       /* FONT_S_DATA's points */
    uint8_t boot[];              /* the boot screen, a program (vis_vm.c); its first byte 0: the panther */
} look_t;
static const look_t *look;
UI_SMALL __attribute__((noinline)) static uint32_t look_calm(uint32_t b) { return look ? look->calm & b : 0; }
static const uint8_t *look_font = FONT_S_DATA, *look_bg;
/* the owner's picture of track i, of the battery (4); 0: ours */
UI_SMALL __attribute__((noinline)) static const uint8_t *look_art(uint32_t i)
{
    return look && (look->arts >> i & 1u) ? (const uint8_t *)look + look->art + i * 98u : 0;
}
/* point k of a picture of a bit a point */
UI_SMALL static uint32_t art_bit(const uint8_t *g, uint32_t k) { return (uint32_t)g[k >> 3] << (k & 7u) & 128u; }
static const palette_t PALETTES[] = {
    {"ROSE", {RGB(40,34,42), RGB(116,106,120), RGB(178,174,184), RGB(206,203,212), RGB(255,255,255)},
     {RGB(255,0,120), RGB(0,224,104), RGB(255,170,0), RGB(255,56,0)}, RGB(28,6,22), RGB(255,255,255),
     {RGB(255,60,170), RGB(176,90,255), RGB(70,130,255), RGB(0,205,255)}, RGB(255,60,170), RGB(0,200,255),
     {RGB(24,6,48), RGB(255,50,160), RGB(0,220,255), RGB(255,180,70), RGB(120,70,255)}},
    /* cold: electric blue, turquoise, violet, lime; a moon on the bay */
    {"OCEAN", {RGB(32,38,46), RGB(100,112,124), RGB(168,178,188), RGB(200,208,216), RGB(255,255,255)},
     {RGB(0,104,255), RGB(0,240,216), RGB(168,64,255), RGB(168,255,0)}, RGB(0,10,30), RGB(255,255,255),
     {RGB(40,110,255), RGB(0,190,255), RGB(0,240,190), RGB(160,255,60)}, RGB(0,120,255), RGB(0,255,176),
     {RGB(0,8,36), RGB(0,110,255), RGB(0,255,210), RGB(190,250,255), RGB(0,70,170)}},
    /* hot: molten red, orange, yellow, the drums in magenta; a burning evening */
    {"LAVA", {RGB(46,36,30), RGB(126,108,98), RGB(188,176,166), RGB(216,206,196), RGB(255,255,255)},
     {RGB(255,48,0), RGB(255,148,0), RGB(255,236,0), RGB(224,0,150)}, RGB(30,6,0), RGB(255,255,255),
     {RGB(255,64,0), RGB(255,124,0), RGB(255,180,0), RGB(255,236,80)}, RGB(255,56,0), RGB(255,208,0),
     {RGB(34,4,0), RGB(255,48,0), RGB(255,190,0), RGB(255,226,110), RGB(170,24,0)}},
};
#define NPALETTES (sizeof(PALETTES) / sizeof(PALETTES[0]))
static uint16_t pal[5], pal_top, pal_low, pal_vj[5];
static uint16_t MIX_COL[4];                      /* what is about all the tracks: the mix, its sections A..D */
#define C_LINE pal[0]                /* 1 rules, separators */
#define C_DIM pal[1]                 /* 2 inactive, empty steps, units */
#define C_GRAY pal[2]                /* 3 labels */
#define C_AMB pal[3]                 /* 4 secondary text */
#define C_HI pal[4]                  /* 5 values, curves */

/* SLOOP 2.7: your own theme, made in the web editor (its Theme page): the five steps of the screen and the four
 * tracks' colours, with a name. MENU > COLOR shows it after MONO (theme_on: panel.c lights_word bit 30; the
 * palette number stays a built-in one, the one an older SLOOP shows). Kept in the settings object's side record
 * (project.c, storage.c st_side): an older SLOOP never reads it, and forgets it when it saves its settings. */
#define THEME_MAGIC 0x324D4854u                  /* "THM2" (2.7 beta 2: with the accent) */
typedef struct {
    uint32_t magic;
    char name[8];                                /* ASCII, 0-padded (not terminated when 8 long) */
    uint16_t c[5];                               /* the screen, faintest .. strongest (as a palette), RGB565 */
    uint16_t trk[4];                             /* the tracks' colours (knobs, tiles, meters), RGB565 */
    uint16_t bg;                                 /* the background, RGB565 (0 black: as before) */
    uint16_t hi;                                 /* the accent (what is touched, the cursor, the play head) */
    uint16_t rsv;                                /* 0 */
    uint32_t crc;                                /* CRC-32 (storage.c st_crc32) of the 36 bytes before it */
} theme_t;
_Static_assert(sizeof(theme_t) == 40u, "theme layout (the editor's Theme page writes these bytes)");
static theme_t theme;                            /* the theme there is (theme_valid: project.c theme_check passed) */
static uint8_t theme_valid, theme_on;
/* the tracks' colours: full, two thirds, one third (the built-in ones as they always were) */
static const uint16_t TE_COL_DEF[4] = {RGB(40, 124, 255), RGB(30, 204, 112), RGB(255, 198, 24), RGB(255, 98, 26)};
static const uint16_t TE_MID_DEF[4] = {RGB(26, 82, 170), RGB(20, 136, 76), RGB(170, 132, 16), RGB(170, 66, 18)};
static const uint16_t TE_DIM_DEF[4] = {RGB(14, 40, 86), RGB(10, 66, 38), RGB(86, 66, 8), RGB(86, 32, 8)};
static uint16_t TE_COL[4] = {RGB(40, 124, 255), RGB(30, 204, 112), RGB(255, 198, 24), RGB(255, 98, 26)};
static uint16_t TE_MID[4] = {RGB(26, 82, 170), RGB(20, 136, 76), RGB(170, 132, 16), RGB(170, 66, 18)};
static uint16_t TE_DIM[4] = {RGB(14, 40, 86), RGB(10, 66, 38), RGB(86, 66, 8), RGB(86, 32, 8)};
UI_SMALL static uint16_t rgb565_scale(uint32_t c, uint32_t num, uint32_t den)
{
    uint32_t r = ((c >> 11) & 31u) * num / den, g = ((c >> 5) & 63u) * num / den, b = (c & 31u) * num / den;
    return (uint16_t)(r << 11 | g << 5 | b);
}
static uint32_t st_crc32(const void *p, uint32_t n);   /* storage.c (zlib CRC-32, as the editor's) */
/* a channel of an RGB565 colour on 0..255 (as the editor reads it: x * 8, x * 4, x * 8) */
UI_SMALL static int32_t rgb565_ch(uint32_t c, uint32_t k)
{
    return k == 0u ? (int32_t)((c >> 11) & 31u) * 8 : k == 1u ? (int32_t)((c >> 5) & 63u) * 4 : (int32_t)(c & 31u) * 8;
}
/* one colour stands out from the background: one channel 96 or more apart */
UI_SMALL static int theme_apart(uint32_t c, uint32_t bg)
{
    uint32_t k;
    for (k = 0; k < 3u; k++) {
        int32_t d = rgb565_ch(c, k) - rgb565_ch(bg, k);
        if (d >= 96 || d <= -96)
            return 1;
    }
    return 0;
}
/* a theme as the editor sends it and flash keeps it: its magic, its CRC, a name of printable ASCII, and the strongest
 * step and the accent standing out from the background (a screen whose values or menu cursor cannot be seen would hide
 * the way back to COLOR) */
UI_SMALL static int theme_check(theme_t *t)
{
    uint32_t k;
    if (t->magic != THEME_MAGIC || t->crc != st_crc32(t, __builtin_offsetof(theme_t, crc)))
        return 0;
    for (k = 0; k < sizeof t->name; k++)
        if (t->name[k] && (t->name[k] < 0x20 || t->name[k] > 0x7E))
            return 0;
    return theme_apart(t->c[4], t->bg) && theme_apart(t->hi, t->bg);
}
/* colour c at a / n over the background (antialiased text and icons) */
static uint16_t rgb565_over(uint32_t c, uint32_t a, uint32_t n)
{
    uint32_t b = pal_bg, r, g, bl;
    r = (((b >> 11) & 31u) * (n - a) + ((c >> 11) & 31u) * a) / n;
    g = (((b >> 5) & 63u) * (n - a) + ((c >> 5) & 63u) * a) / n;
    bl = ((b & 31u) * (n - a) + (c & 31u) * a) / n;
    return (uint16_t)(r << 11 | g << 5 | bl);
}
static int theme_shown(void) { return theme_on && theme_valid; }
/* (2.7) the greys of the TE-style pages (tiles, empty steps, labels, secondary text) are drawn for black: on a theme's
 * background, each the same share of the way from it toward white (a dark one) or black (a light one). On black: as
 * ever. te_gray() does it for any grey */
static const uint16_t TE_G_DEF[4] = {RGB(26, 26, 30), RGB(54, 54, 60), RGB(118, 118, 126), RGB(196, 196, 204)};
static uint16_t te_g[4] = {RGB(26, 26, 30), RGB(54, 54, 60), RGB(118, 118, 126), RGB(196, 196, 204)};
#define TE_G1 te_g[0]                    /* tiles */
#define TE_G2 te_g[1]                    /* empty steps, dial tracks */
#define TE_G3 te_g[2]                    /* labels */
#define TE_G4 te_g[3]                    /* secondary text */
UI_SMALL static uint16_t te_gray(uint32_t c)
{
    uint32_t bg = pal_bg, k, out = 0;
    static const uint8_t SH[3] = {11, 5, 0}, MX[3] = {31, 63, 31};
    int light;
    if (!bg)
        return (uint16_t)c;
    light = ((bg >> 11) & 31u) * 2u * 299u + ((bg >> 5) & 63u) * 587u + (bg & 31u) * 2u * 114u > 31500u;
    for (k = 0; k < 3u; k++) {
        int32_t m = MX[k], b = (int32_t)((bg >> SH[k]) & (uint32_t)m), x = (int32_t)((c >> SH[k]) & (uint32_t)m);
        out |= (uint32_t)(b + ((light ? 0 : m) - b) * x / m) << SH[k];
    }
    return (uint16_t)out;
}

static uint16_t pal_night;                       /* the theme's night: the visualisers' background */
static uint16_t jg_mix(uint16_t a, uint16_t b, int32_t k);
UI_SMALL static void palette_set(uint32_t i)              /* built-in palette i, or the theme when it is chosen (2.7) */
{
    uint32_t k;
    int cu = theme_shown();
    for (k = 0; k < 5u; k++)
        pal[k] = cu ? theme.c[k] : PALETTES[i % NPALETTES].c[k];
    const palette_t *p = cu && look ? &look->p : &PALETTES[i % NPALETTES];
    pal_bg = cu ? theme.bg : 0;                     /* the pages: on black */
    pal_night = cu ? theme.bg : p->bg;
    look_bg = (cu || !theme_valid) && look && look->bg && *((const uint8_t *)look + look->bg + 18) == 0x42u ? (const uint8_t *)look + look->bg : 0;
    pal_hi = cu ? theme.hi : p->hi;
    for (k = 0; k < 4u; k++)
        te_g[k] = cu ? te_gray(TE_G_DEF[k]) : k == 0u ? RGB(26,26,26) : k == 1u ? jg_mix(pal[0], pal[1], 128)
                       : pal[k];   /* (pink grounds, white and grey writing) */
    pal_top = p->top, pal_low = p->low;
    for (k = 0; k < 5u; k++)
        pal_vj[k] = p->vj[k];
    for (k = 0; k < 4u; k++) {
        MIX_COL[k] = p->mix[k];
        TE_COL[k] = cu ? theme.trk[k] : p->trk[k];
        TE_MID[k] = rgb565_scale(TE_COL[k], 2u, 3u);
        TE_DIM[k] = rgb565_scale(TE_COL[k], 1u, 3u);
    }
}

static inline uint16_t swap16(uint32_t c) { return (uint16_t)(((c >> 8) & 0xFFu) | ((c & 0xFFu) << 8)); }

static void cv_begin(uint32_t w, uint32_t h, uint16_t bg)
{
    uint32_t i, n;
    if (w * h > CV_MAX)
        h = CV_MAX / w;
    if (!cv_free)
        lcd_sync(), pan_ok = 0;     /* the last blit may still read cv_px; the panther behind the bands is gone */
    cv_w = w;
    cv_h = h;
    n = (w * h + 1u) / 2u;          /* (two points at a time) */
    bg = swap16(bg);
    for (i = 0; i < n; i++)
        ((uint32_t *)(void *)cv_px)[i] = bg | (uint32_t)bg << 16;
}

/* the picture behind the pages: where these points, w a row from x, y on the screen, have the ground's colour. Eight colours (four at the top of the
 * screen, four at its foot, between them from row to row), the points across (a multiple of 4) and down, 0x42, 0, then two bits a point; it fills the screen */
UI_SMALL __attribute__((noinline)) static void bg_over(uint16_t *px, uint32_t x, uint32_t y, uint32_t w, uint32_t h)
{
    const uint8_t *g = look_bg, *r;
    const uint16_t *t = (const uint16_t *)(const void *)g;
    uint32_t i, q, k;
    uint16_t key = swap16(pal_bg), c[4];
    if (!g)
        return;
    k = (g[16] * 65536u + 239u) / 240u;
    for (; h; h--, y++) {
        r = g + 20 + y * g[17] / 240u * (g[16] / 4u);
        for (i = 0; i < 4u; i++)
            c[i] = swap16(jg_mix(t[i], t[i + 4u], (int32_t)y));
        for (i = 0, q = x * k; i < w; i++, q += k, px++)
            if (*px == key)
                *px = c[r[q >> 18] >> (q >> 16 & 3u) * 2u & 3u];
    }
}
static void cv_blit_from(uint32_t x, uint32_t y, uint32_t r0);
UI_SMALL static void cv_blit(uint32_t x, uint32_t y) { cv_blit_from(x, y, 0); }

/* canvas rows r0 .. cv_h-1 only, to screen row y + r0 */
static void cv_blit_from(uint32_t x, uint32_t y, uint32_t r0)
{
    if (r0 < cv_h) {
        bg_over(cv_px + r0 * cv_w, x, y + r0, cv_w, cv_h - r0);
        lcd_blit(x, y + r0, cv_w, cv_h - r0, cv_px + r0 * cv_w);
    }
}

static inline void cv_pset(int32_t x, int32_t y, uint16_t c)
{
    y += cv_oy;
    if ((uint32_t)x < cv_w && (uint32_t)y < cv_h)
        cv_px[(uint32_t)y * cv_w + (uint32_t)x] = swap16(c);
}

static uint8_t cv_8;                /* the canvas holds a byte a point (vis_vm.c), c that byte */
static void cv_rect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)
{
    int32_t x1 = x + w, y1 = y + h + cv_oy, i;
    uint16_t sc = swap16(c);
    y += cv_oy;                             /* clipped once, then filled row by row */
    if (x < 0)
        x = 0;
    if (y < 0)
        y = 0;
    if (x1 > (int32_t)cv_w)
        x1 = (int32_t)cv_w;
    if (y1 > (int32_t)cv_h)
        y1 = (int32_t)cv_h;
    if (cv_8) {
        for (; y < y1 && x < x1; y++)
            memset((uint8_t *)cv_px + (uint32_t)y * cv_w + (uint32_t)x, (uint8_t)c, (uint32_t)(x1 - x));
        return;
    }
    for (; y < y1; y++) {                   /* (two points at a time) */
        uint16_t *p = cv_px + (uint32_t)y * cv_w + (uint32_t)x;
        i = x1 - x;
        if (i > 0 && ((uint32_t)(p - cv_px) & 1u))
            *p++ = sc, i--;
        for (; i > 1; i -= 2, p += 2)
            *(uint32_t *)(void *)p = sc | (uint32_t)sc << 16;
        if (i > 0)
            *p = sc;
    }
}

UI_SMALL static void cv_line(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t c)
{
    int32_t dx = x1 > x0 ? x1 - x0 : x0 - x1, sx = x0 < x1 ? 1 : -1;
    int32_t dy = y1 > y0 ? y0 - y1 : y1 - y0, sy = y0 < y1 ? 1 : -1;
    int32_t err = dx + dy, guard = 2000;
    while (guard--) {                       /* bounded: a line is never longer than 480 px */
        int32_t e2 = 2 * err;               /* both tests use the same error value */
        if (cv_8) {
            if ((uint32_t)x0 < 240u && (uint32_t)y0 < 240u)
                ((uint8_t *)cv_px)[y0 * 240 + x0] = (uint8_t)c;
        } else
            cv_pset(x0, y0, c);
        if (x0 == x1 && y0 == y1)
            break;
        if (e2 >= dy) {
            err += dy;
            x0 += sx;
        }
        if (e2 <= dx) {
            err += dx;
            y0 += sy;
        }
    }
}

/* glyph of a character: the screen shows capitals only (SLOOP 2.6: bold capitals read better on the small screen), so
 * lower case folds to upper case; anything missing draws as '?' */
UI_SMALL static uint32_t glyph(uint32_t ch)
{
    if (ch >= 'a' && ch <= 'z')
        ch -= 32u;
    if (ch == 0xDCu || ch == 0xFCu)
        return 68u;
    if (ch >= '{' && ch <= '~')
        return ch - '{' + 64u;
    return ch >= 32u && ch < 96u ? ch - 32u : '?' - 32u;
}

/* text over whatever the canvas holds (the ground, a tile), with colour c; returns the end x. The large type is the small
 * one's points at twice the size: no second copy in flash; in white it goes from pink to white to blue (the theme's top and low), as on an arcade's
 * title screen; on a card of a track (cv_ink: its colour) from that colour, dark, to white to that colour */
static uint16_t cv_ink;
static uint8_t cv_z;                                    /* a dot's size in half points, in place of the font's (the boot title); 0: the font's */
static int32_t cv_text(int32_t x, int32_t y, const felucca_font_t *f, const char *s, uint16_t c)
{
    if (c == pal_bg)
        c ^= 1u;                                       /* (dark text on a tile: not the ground's colour) */
    const char *s0 = s;
    int32_t x0 = x;
    int grad = f->sh && (c == C_WHITE || c == TE_G4 || c == C_HI), o = grad;  /* o: first its outline, black, then itself */
again:
    for (; *s; s++) {
        const uint8_t *gd = look_font + glyph((uint8_t)*s) * 13u;
        int32_t gx, gy, sh = f->sh, z = cv_z ? cv_z : 2 << sh;
        for (gy = 0; gy < 13; gy++) {
            int32_t d = gy - 5;                        /* (the capitals: rows 1 to 9) */
            uint16_t col = c;
            if (grad)
                col = !cv_ink ? jg_mix(c, d < 0 ? pal_top : pal_low, (d < 0 ? -d : d) * 56) : jg_mix(C_WHITE, d < 0 ? jg_mix(0, cv_ink, 130) : cv_ink, d < -1 ? (-1 - d) * 42 : d > 1 ? (d - 1) * 50 : 0);
            for (gx = 0; gx < 8; gx++)
                if (gd[gy] << gx & 128)
                    cv_rect(x + gx * z / 2 - o, y + (gy + 2) * z / 2 - o, (gx + 1) * z / 2 - gx * z / 2 + 2 * o, (gy + 3) * z / 2 - (gy + 2) * z / 2 + 2 * o, o ? 0 : col);
        }
        x += cv_z ? cv_z * 4 : 8 << f->sh;
    }
    if (o) {
        o = 0, s = s0, x = x0;
        goto again;
    }
    return x;
}

UI_SMALL static int32_t text_w(const felucca_font_t *f, const char *s)
{
    int32_t w = 0;
    for (; *s; s++)
        w += 8 << f->sh;
    return w;
}

/* one-shot: text in a box, cleared to black, blitted */
UI_SMALL static void draw_text_box(uint32_t x, uint32_t y, uint32_t w, const felucca_font_t *f, const char *s,
                          uint16_t c, int align)
{
    int32_t tw = text_w(f, s), tx = 0;
    cv_begin(w, f->h, C_BLACK);
    if (align == 1)
        tx = ((int32_t)w - tw) / 2;
    else if (align == 2)
        tx = (int32_t)w - tw;
    cv_text(tx, 0, f, s, c);
    cv_blit(x, y);
    lcd_sync();                     /* one-shots (boot, crash, UBOOT, update) finish here */
}
#include "look.c"

