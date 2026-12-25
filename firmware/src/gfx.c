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
    uint16_t trk[4], bg, hi;     /* Jungle rose: each theme has its tracks' colours, ground and accent */
} palette_t;
static const palette_t PALETTES[] = {
    /* Pink Sloop: the same four colours at three strengths */
    {"VIVID", {RGB(48,42,50), RGB(98,90,102), RGB(156,152,162), RGB(206,203,212), RGB(255,255,255)},
     {RGB(255,40,146), RGB(0,216,136), RGB(255,186,0), RGB(255,84,30)}, RGB(28,6,22), RGB(255,255,255)},
    {"MAX", {RGB(40,34,42), RGB(90,80,94), RGB(156,152,162), RGB(206,203,212), RGB(255,255,255)},
     {RGB(255,0,120), RGB(0,224,104), RGB(255,170,0), RGB(255,56,0)}, RGB(28,6,22), RGB(255,255,255)},
    {"SOFT", {RGB(58,50,60), RGB(114,106,118), RGB(160,156,166), RGB(206,203,212), RGB(255,255,255)},
     {RGB(255,95,174), RGB(53,214,164), RGB(255,201,74), RGB(255,122,89)}, RGB(28,6,22), RGB(255,255,255)},
};
#define NPALETTES (sizeof(PALETTES) / sizeof(PALETTES[0]))
static uint16_t pal[5];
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
#define THEME_MAGIC1 0x314D4854u                 /* "THM1": the first beta's, 36 bytes (its CRC where hi is now),
                                                  * taken with a white accent (black on a light background) */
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
 * the way back to COLOR). A first-beta THM1 (36 bytes) is turned into a THM2 in *t */
UI_SMALL static int theme_check(theme_t *t)
{
    uint32_t k;
    if (t->magic == THEME_MAGIC1) {
        if (((uint32_t)t->hi | (uint32_t)t->rsv << 16) != st_crc32(t, 32u))
            return 0;
        t->hi = theme_apart(0xFFFFu, t->bg) ? 0xFFFFu : 0u;
        t->rsv = 0;
        t->magic = THEME_MAGIC;
        t->crc = st_crc32(t, __builtin_offsetof(theme_t, crc));
    }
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
static void palette_set(uint32_t i)              /* built-in palette i, or the theme when it is chosen (2.7) */
{
    uint32_t k;
    int cu = theme_shown();
    for (k = 0; k < 5u; k++)
        pal[k] = cu ? theme.c[k] : PALETTES[i % NPALETTES].c[k];
    const palette_t *p = &PALETTES[i % NPALETTES];
    pal_bg = cu ? theme.bg : 0;                     /* the pages: on black */
    pal_night = cu ? theme.bg : p->bg;
    pal_hi = cu ? theme.hi : p->hi;
    for (k = 0; k < 4u; k++)
        te_g[k] = cu ? te_gray(TE_G_DEF[k]) : k == 0u ? RGB(26,26,26) : k == 1u ? jg_mix(pal[0], pal[1], 128)
                       : pal[k];   /* (pink grounds, white and grey writing) */
    for (k = 0; k < 4u; k++) {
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
        lcd_sync();                 /* the last blit may still read cv_px */
    cv_w = w;
    cv_h = h;
    n = (w * h + 1u) / 2u;          /* (two points at a time) */
    bg = swap16(bg);
    for (i = 0; i < n; i++)
        ((uint32_t *)(void *)cv_px)[i] = bg | (uint32_t)bg << 16;
}

static void cv_blit(uint32_t x, uint32_t y) { lcd_blit(x, y, cv_w, cv_h, cv_px); }

/* canvas rows r0 .. cv_h-1 only, to screen row y + r0 */
static void cv_blit_from(uint32_t x, uint32_t y, uint32_t r0)
{
    if (r0 < cv_h)
        lcd_blit(x, y + r0, cv_w, cv_h - r0, cv_px + r0 * cv_w);
}

static inline void cv_pset(int32_t x, int32_t y, uint16_t c)
{
    y += cv_oy;
    if ((uint32_t)x < cv_w && (uint32_t)y < cv_h)
        cv_px[(uint32_t)y * cv_w + (uint32_t)x] = swap16(c);
}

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

static uint16_t jg_fast_(uint16_t a, uint16_t b, uint32_t k);
/* a glyph's alpha (0..15) at column x, row y of its 8 x 16 cell */
static uint32_t glyph_a(const uint8_t *gd, int32_t x, int32_t y)
{
    uint32_t i;
    x -= FONT_PAD, y -= 2;
    if ((uint32_t)x >= 8u || (uint32_t)y >= 13u)
        return 0;
    i = gd[y * 4 + x / 2];
    return x & 1 ? i & 15u : i >> 4;
}
/* text blended onto whatever the canvas holds (the ground, a tile), with colour c; returns the end x. The large type is
 * the small one's bitmaps smoothed at twice the size: no second copy in flash, no blocks; it is shaded top to bottom */
static int32_t cv_text(int32_t x, int32_t y, const felucca_font_t *f, const char *s, uint16_t c)
{
    if (c == pal_bg)
        c ^= 1u;                                       /* (dark text on a tile: not the ground's colour) */
    for (; *s; s++) {
        int32_t w = 12 << f->sh, gx, gy;
        const uint8_t *gd = FONT_S_DATA + glyph((uint8_t)*s) * 52u;
        for (gy = 0; gy < f->h; gy++) {
            int32_t yy = y + gy + cv_oy;
            uint16_t col = f->sh && gy > 13 ? jg_mix(c, pal[3], (gy - 13) * 9) : c;
            if ((uint32_t)yy >= cv_h)
                continue;
            for (gx = 0; gx < w; gx++) {
                int32_t xx = x - f->pad + gx, a;
                if ((uint32_t)xx >= cv_w)
                    continue;
                if (f->sh) {
                    int32_t u = 2 * gx - 1, v = 2 * gy - 1, ix = u >> 2, iy = v >> 2, p = u & 3, q = v & 3;
                    a = (int32_t)((glyph_a(gd, ix, iy) * (uint32_t)(4 - p) + glyph_a(gd, ix + 1, iy) * (uint32_t)p) * (uint32_t)(4 - q) +
                                  (glyph_a(gd, ix, iy + 1) * (uint32_t)(4 - p) + glyph_a(gd, ix + 1, iy + 1) * (uint32_t)p) * (uint32_t)q);
                    a = (a - 78) * 32 / 80;            /* (240 full: a steeper edge) */
                    a = a < 0 ? 0 : a > 32 ? 32 : a;
                } else {
                    a = (int32_t)(glyph_a(gd, gx, gy) * 32u + 7u) / 15;
                }
                if (a)
                    cv_px[(uint32_t)yy * cv_w + (uint32_t)xx] =
                        a >= 32 ? swap16(col) : swap16(jg_fast_(swap16(cv_px[(uint32_t)yy * cv_w + (uint32_t)xx]), col, (uint32_t)a));
            }
        }
        x += 8 << f->sh;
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
static void draw_text_box(uint32_t x, uint32_t y, uint32_t w, const felucca_font_t *f, const char *s,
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
static uint16_t jg_fast_(uint16_t a, uint16_t b, uint32_t k) { return jg_fast(a, b, k); }
