/* SPDX-License-Identifier: GPL-3.0-only */
/* Pink Sloop: how the pages look. Cards and tiles on black curves, glows. Included at the
 * end of gfx.c. A theme made in the web editor keeps the background it was drawn for. */
#include "jungle.c"
#define VJ_WHITE RGB(255, 255, 255)
/* a -> b (k 0..256) with a 4 x 4 ordered dither: no steps in the gradients on a 16-bit screen */
static const uint8_t VJ_B4[16] = {8, 136, 40, 168, 200, 72, 232, 104, 56, 184, 24, 152, 248, 120, 216, 88};
static const uint8_t VJ_B8[16] = {0, 4, 1, 5, 6, 2, 7, 3, 1, 5, 0, 4, 7, 3, 6, 2};     /* (the same in 0..7) */
static uint16_t vj_dmix(uint16_t a, uint16_t b, int32_t k, int32_t x, int32_t y)
{
    int32_t th = VJ_B4[(y & 3) * 4 + (x & 3)];
    int32_t r = ((a >> 11) * 256 + ((b >> 11) - (a >> 11)) * k + th) >> 8;
    int32_t g = (((a >> 5) & 63) * 256 + (((b >> 5) & 63) - ((a >> 5) & 63)) * k + th) >> 8;
    int32_t l = ((a & 31) * 256 + ((b & 31) - (a & 31)) * k + th) >> 8;
    return (uint16_t)(r << 11 | g << 5 | l);
}
static void vj_row(int32_t x, int32_t y, int32_t w, uint16_t a, uint16_t b, int32_t k)
{
    uint16_t c[4], *p;
    int32_t i, x1 = x + w, yy = y + cv_oy;
    if ((uint32_t)yy >= cv_h)
        return;
    if (x < 0) x = 0;
    if (x1 > (int32_t)cv_w) x1 = (int32_t)cv_w;
    for (i = 0; i < 4; i++)
        c[i] = swap16(vj_dmix(a, b, k, i, y));
    p = cv_px + (uint32_t)yy * cv_w;
    if ((x & 1) && x < x1)
        p[x] = c[x & 3], x++;
    for (p += x; x + 1 < x1; x += 2, p += 2)        /* (two points at a time) */
        *(uint32_t *)(void *)p = c[x & 3] | (uint32_t)c[(x & 3) + 1] << 16;
    if (x < x1)
        *p = c[x & 3];
}
/* a soft round glow: full in the middle (k, 0..256), nothing at its edge */
static void vis_glow(int32_t cx, int32_t cy, int32_t r, uint16_t c, int32_t k)
{
    int32_t x, y, rr = r * r + 1, ik;
    uint32_t B = (c | (uint32_t)c << 16) & 0x07E0F81Fu;
    if (k <= 0 || cy + r + cv_oy < 0 || cy - r + cv_oy >= (int32_t)cv_h)
        return;
    ik = (k << 14) / rr;
    for (y = -r; y <= r; y++) {
        int32_t yy = cy + y + cv_oy, x1 = r;
        const uint8_t *b4 = VJ_B8 + ((cy + y) & 3) * 4;
        uint16_t *p;
        if ((uint32_t)yy >= cv_h)
            continue;
        p = cv_px + (uint32_t)yy * cv_w;
        if (cx + x1 >= (int32_t)cv_w) x1 = (int32_t)cv_w - 1 - cx;
        x = cx - r < 0 ? -cx : -r;
        for (; x <= x1 && x < 0 && x * x + y * y >= rr;)      /* (from edge to edge) */
            x++;
        int32_t e = rr - x * x - y * y, g = ik * e;             /* how far inside, and that times ik: by differences */
        for (p += cx + x; x <= x1 && e > 0; e -= 2 * x + 1, g -= ik * (2 * x + 1), x++, p++) {
            int32_t a = ((g >> 14) + b4[(cx + x) & 3]) >> 3;
            if (a > 0) {
                uint32_t A = swap16(*p);
                A = (A | A << 16) & 0x07E0F81Fu;
                A = (A + (((B - A) * (a > 32 ? 32u : (uint32_t)a)) >> 5)) & 0x07E0F81Fu;
                *p = swap16((uint16_t)(A | A >> 16));
            }
        }
    }
}
/* a disc shaded from a (top) to b (bottom), its edge soft */
UI_SMALL static void vj_disc(int32_t cx, int32_t cy, int32_t r, uint16_t a, uint16_t b)
{
    int32_t y;
    for (y = -r; y <= r; y++) {
        int32_t w16, w, f;
        if ((uint32_t)(cy + y + cv_oy) >= cv_h)
            continue;
        w16 = (int32_t)jg_isqrt((uint32_t)((r * r - y * y) * 256 + r * 128));
        w = w16 >> 4, f = (w16 & 15) * 16;
        vj_row(cx - w, cy + y, 2 * w + 1, a, b, (y + r) * 128 / r);
        jg_blend(cx - w - 1, cy + y, jg_mix(a, b, (y + r) * 128 / r), f);
        jg_blend(cx + w + 1, cy + y, jg_mix(a, b, (y + r) * 128 / r), f);
    }
}

UI_SMALL __attribute__((noinline)) static void ui_clear(uint32_t x, uint32_t y, uint32_t w, uint32_t h)
{
    for (; h; y += cv_h, h -= cv_h) {                   /* (with the picture behind the pages) */
        cv_begin(w, h > 120u ? 120u : h, C_BLACK);
        cv_blit(x, y);
    }
}

/* ---- cards ---- */
#define C_INK ((uint16_t)(pal_bg ^ 1u))              /* the background's colour as ink on a tile (never the ground) */
/* a flat panel, its corners just rounded (r: more than 3, by three points) */
static uint8_t cv_key;                               /* a key is drawn (cv_tile), not a ground */
UI_SMALL static void cv_card(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint16_t c)
{
    static const uint8_t IN[2][5] = {{3, 1, 1}, {6, 4, 2, 1, 1}};
    uint32_t lr = look ? look->r : 0, st = look && h > 12 && w > 9 ? cv_key ? look->tile : look->card : 0;
    int32_t i, k;
    for (i = 0; i < h; i++) {
        int32_t q = i < h - 1 - i ? i : h - 1 - i, in = lr == 1u ? 0 : r > 3 ? (q < 5 ? IN[lr >> 1][q] : 0) : r > 1 && !q;
        /* 1 an edge, 2 lit from above, 3 as glass, 4 a thick key, 5 lines, 6 only its foot */
        k = st == 2u ? 70 - i * 150 / h : st == 3u ? (i * 2 < h) * 45 : st == 4u ? (i > h - 4) * -120 : st == 5u ? (i & 1) * -60 : st == 1u ? 90 : 0;
        if (st == 6u && w > 99 && i < h - 2)
            cv_rect(x, y + i, w, 1, pal_bg);
        else
            cv_rect(x + in, y + i, w - 2 * in, 1, jg_mix(c, k < 0 ? 0 : VJ_WHITE, k < 0 ? -k : k));
        if (st == 1u && q)
            cv_rect(x + in + 1, y + i, w - 2 * in - 2, 1, c);
    }
}
/* a lit key in colour c; a quiet panel (tinted by c, t of 256) */
UI_SMALL static void cv_tile(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)
{
    cv_key = 1;
    cv_card(x, y, w, h, h < 12 ? 2 : 4, c);
    cv_key = 0;
}
static uint8_t cv_glow;                              /* the cards' ground on the bar's first beat: 2 lit, 1 a little, 0 (ui_draw) */
UI_SMALL static uint16_t cv_ground(uint16_t c)          /* (its colour alone rises, not the grey in it: more vivid, never paler) */
{
    int32_t v[3] = {(c >> 11) * 2, (c >> 5) & 63, (c & 31) * 2}, m = 63, t = 0, a, i;
    if (look && look->card == 7u)                       /* no cards */
        return pal_bg;
    for (i = 0; i < 3; i++)
        m = v[i] < m ? v[i] : m, t = v[i] > t ? v[i] : t;
    t -= m;                                             /* how much colour it has; what it gains (as much on a dark card as on a vivid one) */
    a = (t * 5 / 8 < 3 ? t * 5 / 8 : 3) * cv_glow;
    for (i = 0; t && i < 3; i++)
        v[i] += (v[i] - m) * a / t;                     /* (these grounds are dark: nothing overflows) */
    return (uint16_t)((v[0] >> 1) << 11 | v[1] << 5 | v[2] >> 1);
}
UI_SMALL static void cv_panel(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c, int32_t t)
{
    cv_card(x, y, w, h, h < 12 ? 2 : 4, cv_ground(jg_mix(pal_bg ? TE_G1 : RGB(20,16,20), c, c == C_HI ? t / 4 : t * 3 / 4)));
}
/* the knob a card belongs to: 1..4 on a small key at its top left */
UI_SMALL static void cv_knob(int32_t x, int32_t y, uint32_t k, uint16_t c)
{
    char b[2] = {(char)('1' + k), 0};
    cv_card(x, y, 12, 13, 2, c);
    cv_text(x + 2, y - 1, &FONT_S, b, C_BLACK);
}
/* a tick: done */
UI_SMALL static void cv_tick(int32_t x, int32_t y, uint16_t c)
{
    int32_t i;
    for (i = 0; i < 12; i++)
        cv_rect(x + i, y + (i < 4 ? 5 + i : 11 - i), 2, 3, c);
}
/* a gauge: a thin groove, the fill, a bead; ratio 0..1000 */
UI_SMALL static void cv_gauge(int32_t x, int32_t y, int32_t w, int32_t ratio, uint16_t c, int live)
{
    int32_t f = ratio * (w - 3) / 1000;
    cv_rect(x, y + 1, w, 2, pal[0]);
    cv_rect(x, y + 1, f, 2, c);
    cv_rect(x + f, y, 3, 4, live ? C_WHITE : c);
}
/* a rule across the page */
UI_SMALL static void cv_rule(int32_t y) { cv_rect(0, y, 240, 1, pal[0]); }
/* a curve, y[] in 1/16 px a column: a flat light under it down (or up) to base, a soft line */
UI_SMALL static void cv_curve(const int16_t *y, int32_t base, uint16_t c)
{
    int32_t x, q;
    for (x = 0; x < 240; x++) {
        int32_t p = x ? y[x - 1] : y[x], lo = (p < y[x] ? p : y[x]) - 14, hi = (p > y[x] ? p : y[x]) + 14, m = y[x] >> 4;
        int32_t top = m < base ? m : base, n = m < base ? base - m : m - base;
        cv_rect(x, top, 1, n, jg_mix(pal_bg, c, 56));
        for (q = lo >> 4; q <= hi >> 4; q++) {
            int32_t t = q * 16 > lo ? q * 16 : lo, e = q * 16 + 16 < hi ? q * 16 + 16 : hi;
            if (e > t)
                jg_blend(x, q, c, (e - t) * 16);
        }
    }
}
UI_SMALL static void cv_node(int32_t x, int32_t y, uint16_t c)     /* a point on a curve */
{
    jg_oval(x * 16 + 8, y * 16 + 8, 72, 72, 0, C_INK);
    jg_oval(x * 16 + 8, y * 16 + 8, 48, 48, 0, c);
}
