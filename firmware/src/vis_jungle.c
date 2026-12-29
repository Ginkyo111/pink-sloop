/* SPDX-License-Identifier: GPL-3.0-only */
/* Pink Sloop: the visualiser's scene, ROUTE, in 3D. Drawn by code, in its own colours:
 * TE_COL[0..3] the four tracks, pal_bg the night. It draws the whole screen and is called once a band. */

/* ---- the kit ---- */
UI_SMALL static uint32_t vj_hash(uint32_t n) { n = n * 2654435761u; return n ^ (n >> 15); }
UI_SMALL static int32_t vj_wave(uint32_t a, int32_t amp) { return jg_sin(a) * amp >> 15; }
UI_SMALL static void vj_grad(int32_t y0, int32_t y1, uint16_t a, uint16_t b)
{
    int32_t y, d = y1 - y0;
    for (y = y0 < -cv_oy ? -cv_oy : y0; y < y1 && y < (int32_t)cv_h - cv_oy; y++)
        vj_row(0, y, 240, a, b, (y - y0) * 256 / d);
}
UI_SMALL static void vj_stars(uint32_t n, int32_t h)
{
    uint32_t i, t = fm1_ms / 6u;
    for (i = 0; i < n; i++) {
        uint32_t r = vj_hash(i + 7u);
        int32_t x = (int32_t)(r % 240u), y = (int32_t)((r >> 9) % (uint32_t)h);
        int32_t k = (120 + vj_wave(t + (r >> 3), 130)) * (h - y / 2) / h;
        uint16_t c = r >> 20 & 1u ? VJ_WHITE : jg_mix(TE_COL[r >> 21 & 3u], VJ_WHITE, 150);
        jg_blend(x, y, c, k);
        if (!(i % 6u))
            jg_blend(x - 1, y, c, k / 2), jg_blend(x + 1, y, c, k / 2), jg_blend(x, y - 1, c, k / 2),
                jg_blend(x, y + 1, c, k / 2), jg_blend(x - 2, y, c, k / 5), jg_blend(x + 2, y, c, k / 5),
                jg_blend(x, y - 2, c, k / 5), jg_blend(x, y + 2, c, k / 5);
    }
    {                                               /* a shooting star now and then */
        uint32_t p = fm1_ms % 5200u, s = vj_hash(fm1_ms / 5200u);
        if (p < 600u)
            for (i = 0; i < 26u; i++)
                jg_blend((int32_t)(s % 160u) + (int32_t)(p / 6u) - (int32_t)i, 12 + (int32_t)(s >> 9 & 31u) + (int32_t)(p / 14u) - (int32_t)i * 3 / 7,
                         VJ_WHITE, (250 - (int32_t)i * 9) * (int32_t)(600u - p) / 600);
    }
}
static uint8_t rt_lite;                              /* the sound leaves little time: the scenery simpler (gm_step) */
/* a palm: its crown is a picture (tools/gen_palm.py: a coconut palm modelled in 3D, lit by a low sun on its left),
 * drawn at any size, its fronds stirring; the trunk curved, ringed, shaded round. c: the shade it stands in (haze) */
#include "palm.h"
#if FELUCCA_PACK
#define PALM (pack_ram + PACK_PALM)
#endif
UI_SMALL static void vj_palm(int32_t x, int32_t y, int32_t h, int32_t lean, uint16_t c)
{
    static const uint16_t RAMP[16] = {0, RGB(6, 26, 34), RGB(8, 38, 42), RGB(10, 52, 48), RGB(14, 68, 54), RGB(22, 86, 58), RGB(34, 106, 62), RGB(54, 128, 66),
                                      RGB(82, 150, 70), RGB(122, 172, 76), RGB(172, 194, 86), RGB(228, 216, 116), RGB(50, 30, 34), RGB(92, 56, 46), RGB(146, 94, 62), RGB(204, 146, 92)};
    uint16_t ramp[16];
    int32_t t = (int32_t)(fm1_ms / 5u) + (lean > 0 ? 0 : 400), sway = vj_wave((uint32_t)t, h / 4 + 2), k, i, dy, dx;       /* sway: 1/16 px */
    int32_t q = 124 * 256 / (h < 4 ? 4 : h), cx = x * 16 + lean * 16 + sway, cy = y - h;                      /* q: the picture's points a pixel, Q8 */
    int32_t rx = PALM_X * 256 / q + 2, up = PALM_Y * 256 / q + 1, dn = (PALM_H - PALM_Y) * 256 / q + 1, n = rt_lite ? 1 : q > 640 ? 3 : q > 360 ? 2 : 1;
    int32_t qs = q / n, two = rt_lite && h > 40;                      /* two: the crown two points wide at a time */
    if (h < 5 || y + 4 + cv_oy < 0 || cy - up + cv_oy >= (int32_t)cv_h || cx / 16 + rx < 0 || cx / 16 - rx > 240)
        return;
    for (i = 1; i < 16; i++)
        ramp[i] = jg_mix(RAMP[i], c, i < 12 ? 84 - i * 5 : 60);         /* (the dark parts take the shade, the lit ones less) */
    for (k = -2; k < h; k++) {                      /* the trunk, row by row: slim, swelling at its foot */
        int32_t f = k < 0 ? 0 : k * 256 / h, X = x * 16 + (lean * 16 + sway) * f / 256 * (f + 128) / 384, yy = y - k;
        int32_t w = h * 16 * (100 - f * 40 / 256 + (f < 40 ? (40 - f) * 2 : 0)) / 5200 + 6, ring = h > 45 ? (k * 640 / h) % 24 : 12;
        if ((uint32_t)(yy + cv_oy) >= cv_h)
            continue;
        for (dx = (X - w) >> 4; dx <= (X + w) >> 4; dx++) {
            int32_t d = dx * 16 + 8 - X, cov = w + 8 - (d < 0 ? -d : d), l = 128 - d * 128 / (w + 1);     /* l: 256 at the lit edge */
            if (cov <= 0)
                continue;
            l = l * (232 - f / 5) / 256 + (ring < 5 ? -60 : ring < 9 ? 26 : 0) + (int32_t)(vj_hash((uint32_t)(dx * 7 + k * 131)) & 31u) - 16;
            l = clamp(l - (f > 205 ? (f - 205) * 3 : 0), 0, 255);                /* (in the crown's shade at the top) */
            jg_blend(dx, yy, l < 128 ? jg_mix(ramp[12], ramp[13], l * 2) : jg_mix(ramp[13], ramp[15], (l - 128) * 3 / 2), cov * 16);
        }
    }
    for (dy = -up; dy <= dn; dy++) {
        int32_t yy = cy + dy, v0 = dy * q + PALM_Y * 256 + qs / 2, stir = vj_wave((uint32_t)(t * 2 + dy * 2048 / (h + 1)), 200) * (dy > 0 ? dy : 0) / (dn + 1);
        if ((uint32_t)(yy + cv_oy) >= cv_h)
            continue;
        if (n == 1) {                               /* a point of the picture a point (the large ones): straight to the canvas */
            int32_t v = v0 >> 8, x0 = -rx < -(cx >> 4) ? -(cx >> 4) : -rx, u = x0 * q + PALM_X * 256 + stir + qs / 2, X = (cx >> 4) + x0, X1 = (cx >> 4) + rx;
            const uint8_t *row = PALM + v * PALM_W / 2;
            uint16_t *p = cv_px + (uint32_t)(yy + cv_oy) * 240u;
            if ((uint32_t)v >= PALM_H)
                continue;
            for (X1 = X1 > 239 ? 239 : X1; X <= X1; X += 1 + two, u += q * (1 + two)) {
                uint32_t U = (uint32_t)(u >> 8), g;
                if (U < PALM_W && (g = U & 1u ? row[U >> 1] & 15u : row[U >> 1] >> 4) != 0u) {
                    p[X] = swap16(ramp[g]);
                    if (two && X < 239)
                        p[X + 1] = p[X];
                }
            }
            continue;
        }
        {                                           /* smaller than the picture: the mean of its points */
            const uint8_t *row[3];
            int32_t rows = 0, m, u0;
            for (m = 0; m < n; m++) {
                int32_t v = (v0 + qs * m) >> 8;
                if ((uint32_t)v < PALM_H)
                    row[rows++] = PALM + v * PALM_W / 2;
            }
            dx = -rx < -(cx >> 4) ? -(cx >> 4) : -rx, u0 = dx * q + PALM_X * 256 + stir + qs / 2;
            for (; rows && dx <= rx && (cx >> 4) + dx < 240; dx++, u0 += q) {
                int32_t a = 0, sum = 0, o, u = u0;
                for (o = 0; o < n; o++, u += qs) {
                    uint32_t U = (uint32_t)(u >> 8), sh = U & 1u ? 0u : 4u, g;
                    if (U < PALM_W)
                        for (m = 0; m < rows; m++)
                            if ((g = (uint32_t)row[m][U >> 1] >> sh & 15u) != 0u)
                                a++, sum += (int32_t)g;
                }
                if (a)
                    jg_blend((cx >> 4) + dx, yy, ramp[sum / a], a * 256 / (n * n));
            }
        }
    }
}
UI_SMALL static void vj_quad(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t x2, int32_t y2, int32_t x3, int32_t y3, uint16_t c)
{
    int32_t px[4], py[4];
    px[0] = x0 * 16, py[0] = y0 * 16, px[1] = x1 * 16, py[1] = y1 * 16;
    px[2] = x2 * 16, py[2] = y2 * 16, px[3] = x3 * 16, py[3] = y3 * 16;
    vis_poly(px, py, 4, c);
}

/* ---- the scene's own colours ---- */
/* the theme's pal_vj: night, then the four tracks; a quarter of the pages' colours stays in them */
static uint16_t vj_keep[5];
UI_SMALL static void vj_colours(int on)             /* on: the scene's colours; off: the theme's back */
{
    uint32_t k;
    if (on)
        vj_keep[0] = pal_bg, pal_bg = jg_mix(pal_bg, pal_vj[0], 200);
    else
        pal_bg = vj_keep[0];
    for (k = 0; k < 4u; k++)
        if (on)
            vj_keep[k + 1u] = TE_COL[k], TE_COL[k] = jg_mix(TE_COL[k], pal_vj[k + 1u], 200);
        else
            TE_COL[k] = vj_keep[k + 1u];
}

/* ---- the synthwave and seaside kit ---- */
/* the sun cut in stripes, colour 2 at the top to colour 0 at the bottom */
UI_SMALL static void vj_sun(int32_t cx, int32_t cy, int32_t r, int32_t dim)
{
    int32_t dy;
    uint16_t a = jg_mix(jg_mix(TE_COL[2], VJ_WHITE, 40), pal_bg, dim), b = jg_mix(TE_COL[0], pal_bg, dim);
    for (dy = -r; dy <= r; dy++) {
        int32_t w, y = cy + dy, per = r / 5, ph;
        if ((uint32_t)(y + cv_oy) >= cv_h)
            continue;
        ph = (int32_t)((uint32_t)(dy + 4096 - (int32_t)(fm1_ms / 140u % (uint32_t)per)) % (uint32_t)per);
        if (dy > -r / 5 && ph < 1 + (dy + r / 5) * per / 2 / r)
            continue;
        w = (int32_t)jg_isqrt((uint32_t)(r * r - dy * dy));
        vj_row(cx - w, y, 2 * w, a, b, (dy + r) * 128 / r);
    }
}

/* ---- ROUTE: a drive along the bay in 3D: bends, hills, blocks as high as the spectrum, a palm a bar ---- */
#define RT_N 44                                     /* the road ahead: pieces of 64 units, one a beat */
#define RT_SUN 46                                   /* the sun, over the sea */
#define RT_H 106                                    /* the horizon */
#define RT_W 62                                     /* half the road */
#define RT_LANE 31                                  /* the middle of a lane: yours on the right, theirs on the left */
/* the game: KNOB 1 steers, the other cars come in one lane or the other; each one passed is a point, a crash starts the
 * count again. A car every three beats, every two from 4 points on, every beat from 12, and faster point by point (to 64).
 * Twenty seconds without the knob, or the other scene: the car drives itself again */
#define GM_HOME (26 * 16)
#define GM_CARS 8u
#define GM_TAIL 7
static struct {
    int32_t x, to, mid;                              /* 1/16 units from the middle line: the car, where the knob wants it, and between */
    int32_t d[GM_CARS];                              /* the other cars: how far ahead (256 a piece) */
    uint32_t ms, way, seed, last, every;             /* every: ms of work a picture, 1/16 */
    int16_t tail[GM_TAIL], go;                       /* where the car was, a little later each (its lights' trails); 0..256: it drives */
    uint16_t score, best;
    uint8_t on, hit, own;                            /* own: a bit a car, in your lane */
} gm = {.x = GM_HOME, .to = GM_HOME, .mid = GM_HOME, .d = {1}, .tail = {GM_HOME, GM_HOME, GM_HOME, GM_HOME, GM_HOME, GM_HOME, GM_HOME}};
UI_SMALL static int32_t gm_speed(void) { return gm.on ? 512 + clamp(gm.score, 0, 64) * 7 : 384; }     /* the traffic's, a beat */
UI_SMALL static void gm_new(uint32_t k, int32_t last)  /* car k: behind the one at last */
{
    gm.d[k] = last + gm_speed() * (!gm.on ? 14 : gm.score < 4u ? 3 : gm.score < 12u ? 2 : 1);
    gm.own = (uint8_t)((gm.own & ~(1u << k)) | (gm.on ? vj_hash(++gm.seed + fm1_ms) >> 9 & 1u : 0u) << k);
}
UI_SMALL static void gm_fill(void)                    /* the road empty, then all of them again */
{
    if (!gm.best)
        gm.best = 20;                               /* the score to beat, at least */
    uint32_t k;
    for (k = 0; k < GM_CARS; k++)
        gm_new(k, k ? gm.d[k - 1u] : 1024);
}
UI_SMALL static void gm_turn(int32_t s)
{
    if (!gm.on)
        gm.on = 1, gm.score = 0, gm_fill();
    gm.ms = fm1_ms;
    gm.to = clamp(gm.to + s * 128, -44 * 16, 44 * 16);
}
UI_SMALL static void gm_step(uint32_t way)
{
    int32_t dw = (int32_t)(way - gm.way);
    uint32_t k;
    gm.way = way;
    if (dw < 0 || dw > 1024)                         /* (PLAY, a new song: the beat jumps, not the cars) */
        dw = 0;
    if (gm.on && fm1_ms - gm.ms > 20000u)
        gm.on = 0, gm_fill();
    if (!gm.on)
        gm.to = GM_HOME;
    way = fm1_ms - gm.last, gm.last = fm1_ms;        /* since the last picture */
    if (way < 400u)
        gm.every = (gm.every * 7u + vis_used * 16u) / 8u;
    if (gm.every > 56u * 16u)
        rt_lite = 1;
    else if (gm.every < 26u * 16u)
        rt_lite = 0;
    /* the car follows the wheel softly, slow to start and slow to stop, in the same time however slow the pictures */
    gm.mid += (gm.to - gm.mid) * (int32_t)way / (int32_t)(way + 60u);
    gm.x += (gm.mid - gm.x) * (int32_t)way / (int32_t)(way + 60u);
    for (k = 0; k < GM_TAIL; k++)                    /* each follows the one before */
        gm.tail[k] = (int16_t)(gm.tail[k] + ((k ? gm.tail[k - 1u] : gm.x) - gm.tail[k]) * (int32_t)way / (int32_t)(way + 40u));
    gm.go = (int16_t)(gm.go + ((dw ? 256 : 0) - gm.go) / 4);
    if (gm.hit)
        gm.hit--;
    dw = dw * gm_speed() / 256;
    for (k = 0; k < GM_CARS; k++) {
        int32_t was = gm.d[k], x = gm.x - ((gm.own >> k & 1u) ? RT_LANE : -RT_LANE) * 16;
        gm.d[k] -= dw;
        if (gm.on && was >= 17 && gm.d[k] < 17) {    /* level with yours */
            if (x < 34 * 16 && x > -34 * 16) {
                gm.hit = 24, gm.score = 0, gm_fill();
                return;
            }
            if (++gm.score > gm.best)
                gm.best = gm.score;
        }
        if (gm.d[k] < 0)
            gm_new(k, gm.d[(k + GM_CARS - 1u) % GM_CARS]);
    }
}
static struct { int16_t x[RT_N + 2], y[RT_N + 2]; int32_t s[RT_N + 2]; } rt;     /* each piece's near edge: middle, ground, scale Q12 */
/* 1/16 units: a piece's bend, the ground's height at its near edge */
UI_SMALL static int32_t rt_curve(uint32_t s) { return vj_wave(s * 9u, 144) + vj_wave(s * 4u + 300u, 112); }
UI_SMALL static int32_t rt_hill(uint32_t s) { return vj_wave(s * 8u, 320) + vj_wave(s * 16u / 5u, 256); }
/* the road seen from where you are, way (256 a piece): the middle line is one smooth curve; what is ahead is measured from
 * your place on it and along your heading there, so nothing jumps when a piece goes by */
UI_SMALL static void rt_project(uint32_t way)
{
    uint32_t s0 = way >> 8;
    int32_t f = (int32_t)(way & 255u), i, x = 0, dx = 0, c0 = rt_curve(s0);     /* x, dx: 1/32 units */
    int32_t h0 = rt_hill(s0), cam = h0 + (rt_hill(s0 + 1u) - h0) * f / 256 + 58 * 16;
    for (i = 0; i < RT_N + 2; i++) {
        int32_t z = i * 256 - f + 166, s = 400 * 4096 / (z < 96 ? 96 : z), c = rt_curve(s0 + (uint32_t)i);
        int32_t rel = (x - (c0 * f / 256 * f / 256) - 2 * (c0 * f / 16) * (i * 256 - f) / 4096) / 2;
        rt.s[i] = s;
        rt.x[i] = (int16_t)clamp(120 + (((rel - gm.x * 10 / 13) / 4 * (s / 4)) >> 12), -2000, 2000);
        rt.y[i] = (int16_t)clamp(RT_H + ((cam - rt_hill(s0 + (uint32_t)i)) * (s / 4) >> 14), -400, 800);
        x += 2 * dx + c, dx += c;
    }
}
/* the point of the road d (256 a piece) ahead: its place on the screen, its scale; returns the piece it is on */
UI_SMALL static int32_t rt_at(uint32_t way, int32_t d, int32_t *X, int32_t *Y, int32_t *S)
{
    int32_t i = (d + (int32_t)(way & 255u)) >> 8, k;
    if (i < 0 || i > RT_N)
        return -1;
    *S = 400 * 4096 / (d + 166 < 96 ? 96 : d + 166);
    {
        int32_t z0 = i * 256 - (int32_t)(way & 255u) + 166, z = d + 166;       /* (in perspective: 1/z between the piece's ends) */
        z0 = z0 < 96 ? 96 : z0, z = z < z0 ? z0 : z;
        k = z0 * (i * 256 - (int32_t)(way & 255u) + 422 - z) / z * 256 / (i * 256 - (int32_t)(way & 255u) + 422 - z0);
    }
    *X = rt.x[i + 1] + (rt.x[i] - rt.x[i + 1]) * k / 256, *Y = rt.y[i + 1] + (rt.y[i] - rt.y[i + 1]) * k / 256;
    return i;
}
UI_SMALL static void rt_car(int32_t x, int32_t y, int32_t s, uint16_t c, int front)       /* s: 256 = the player's size; front: 1 coming, 2 going your way, 0 yours */
{
#define CX(v) (x + (v) * s / 256)
#define CY(v) (y + (v) * s / 256)
    uint16_t dark = jg_mix(c, 0, 130), lite = jg_mix(c, VJ_WHITE, 110), lamp = front == 1 ? jg_mix(TE_COL[2], VJ_WHITE, 170) : RGB(255, 40, 74);
    cv_rect(CX(-36), CY(-9), 12 * s / 256 + 1, 9 * s / 256 + 1, 0), cv_rect(CX(24), CY(-9), 12 * s / 256 + 1, 9 * s / 256 + 1, 0);
    vj_quad(CX(-23), CY(-44), CX(23), CY(-44), CX(34), CY(-26), CX(-34), CY(-26), dark);
    vj_quad(CX(-19), CY(-41), CX(19), CY(-41), CX(28), CY(-27), CX(-28), CY(-27), jg_mix(pal_bg, TE_COL[1], 80));
    vj_quad(CX(-5), CY(-41), CX(5), CY(-41), CX(1), CY(-27), CX(-14), CY(-27), jg_mix(pal_bg, TE_COL[1], 170));
    vj_quad(CX(-36), CY(-27), CX(36), CY(-27), CX(41), CY(-19), CX(-41), CY(-19), lite);
    vj_quad(CX(-41), CY(-19), CX(41), CY(-19), CX(38), CY(-4), CX(-38), CY(-4), c);
    cv_rect(CX(-37), CY(-17), 74 * s / 256, 6 * s / 256 + 1, jg_mix(dark, 0, 120));
    if (front) {                                    /* coming: two headlights, a grille, nothing on the roof */
        int32_t g = 2 + s / 14;
        if (s > 40)
            cv_rect(CX(-14), CY(-15), 28 * s / 256, 1 + s / 90, 0), cv_rect(CX(-9), CY(-9), 18 * s / 256, 1 + s / 60, VJ_WHITE);
        vis_glow(CX(-29), CY(-13), g, lamp, 240), vis_glow(CX(29), CY(-13), g, lamp, 240);
        if (front == 1)
            jg_dot(CX(-29), CY(-13), 10 + s / 3, VJ_WHITE), jg_dot(CX(29), CY(-13), 10 + s / 3, VJ_WHITE);
        return;
    }
    cv_rect(CX(-40), CY(-31), 80 * s / 256, 3, c), cv_rect(CX(-40), CY(-32), 80 * s / 256, 1, lite);              /* the wing */
    cv_rect(CX(-29), CY(-29), 3, 4, dark), cv_rect(CX(26), CY(-29), 3, 4, dark);
    cv_rect(CX(-36), CY(-8), 72 * s / 256, 1, dark), cv_rect(CX(-11), CY(-10), 22, 5, VJ_WHITE), cv_rect(CX(-8), CY(-9), 16, 2, dark);
    cv_rect(CX(-25), CY(-4), 7, 3, RGB(150, 150, 164)), cv_rect(CX(18), CY(-4), 7, 3, RGB(150, 150, 164));
#undef CX
#undef CY
}
/* the trail of a tail light at x, y: it stays on the road where the car was, wider and fainter as it comes to you */
UI_SMALL static int32_t rt_tail(int32_t t)              /* t 0..256 along it: how far from the car, sideways */
{
    int32_t q = clamp(t, 0, 255) * GM_TAIL, j = q >> 8, p0 = j ? gm.tail[j - 1] : gm.x;
    return clamp((p0 + (gm.tail[j] - p0) * (q & 255) / 256 - gm.x) * (8970 + t * 12) / 65536, -90, 90);
}
UI_SMALL static void rt_trail(int32_t x, int32_t y, int32_t out)
{
    int32_t Y, n, h = 240 - y;
    for (Y = y; Y < 240; Y++) {
        int32_t t = (Y - y) * 256 / h, w = 3 + t * 5 / 256, v = 24 + t / 8, a = rt_tail(t - v), b = rt_tail(t + v);      /* (v: its height, seen aslant) */
        int32_t lo = x + out * t / 256 + (a < b ? a : b) - w, hi = x + out * t / 256 + (a < b ? b : a) + w, o = x + out * t / 256;
        uint16_t c = RGB(255, 0, 16), c1 = RGB(255, 40, 40);       /* (a plain bright red to the end) */
        for (n = lo; n <= hi; n++) {
            int32_t e = n - lo < hi - n ? n - lo : hi - n, m = clamp(280 - t - (n < o ? o - n : n - o) * 2, 0, 256) * gm.go / 256;     /* (fainter with its length) */
            jg_blend(n, Y, e >= w - 1 ? c1 : c, e >= w ? m : m * (e + 1) / (w + 1));
        }
    }
}
UI_SMALL static void vj_route(void)
{
    uint32_t way = gm.way, s0 = way >> 8, t = fm1_ms, k, full = cv_h;       /* a piece a beat; the same for all the bands */
    int32_t i, x, y, bx, sun;
    uint16_t haze = jg_mix(jg_mix(pal_bg, TE_COL[3], 110), TE_COL[0], 120), sea = jg_mix(pal_bg, TE_COL[3], 120);
    if (!cv_oy)
        rt_project(way);
    bx = clamp((rt.x[RT_N] - 120) / 4, -70, 70), sun = RT_SUN + bx / 2;
    if (RT_H + 8 + cv_oy > 0) {                     /* the sky, no lower than the horizon */
    if (RT_H + 8 + cv_oy < (int32_t)cv_h)
        cv_h = (uint32_t)(RT_H + 8 + cv_oy);
    vj_grad(0, 60, jg_mix(pal_bg, 0, 130), jg_mix(pal_bg, TE_COL[3], 90));
    vj_grad(60, RT_H + 6, jg_mix(pal_bg, TE_COL[3], 90), jg_mix(haze, TE_COL[2], 70));
    vj_stars(50, 70);
    if (!rt_lite)
        vis_glow(sun, 82, 84, TE_COL[0], 130 + vs.kick / 3);
    vj_sun(sun, 80, 37, 0);
    for (k = 0; k < 2u && RT_H - 24 + cv_oy < (int32_t)cv_h; k++)      /* two ranges sliding as the road turns */
        for (x = 0; x < 240; x++) {
            uint32_t u = (uint32_t)(x - bx * (int32_t)(k + 1u) / 2 + 2048);
            int32_t h = (k ? 5 : 13) + vj_wave(u * 7u + k * 300u, k ? 5 : 8) + vj_wave(u * 19u, 4) + vj_wave(u * 53u, 1);
            y = RT_H + 5 - (h < 1 ? 1 : h);
            vj_row(x, y, 1, jg_mix(TE_COL[3], TE_COL[1], (int32_t)k * 160), 0, 0);
            cv_rect(x, y + 1, 1, RT_H + 8 - y, jg_mix(pal_bg, k ? 0 : TE_COL[3], k ? 60 : 80));
        }
    cv_h = full;
    }
    vj_grad(RT_H + 4, rt.y[RT_N] + 1, jg_mix(haze, sea, 120), jg_mix(pal_bg, 0, 60));      /* (the road covers the rest) */
    for (i = RT_N - 1; i >= 0; i--) {               /* the far pieces first; each hides what is behind its hill */
        uint32_t s = s0 + (uint32_t)i;
        int32_t y0 = rt.y[i], y1 = rt.y[i + 1], h = y0 - y1, fog = i * 210 / RT_N, sc = rt.s[i];
        uint16_t tar = jg_mix(s & 2u ? RGB(26, 22, 38) : RGB(18, 15, 28), haze, fog), edge = jg_mix(s & 1u ? TE_COL[0] : jg_mix(TE_COL[0], pal_bg, 120), haze, fog);
        uint16_t walk = jg_mix(jg_mix(pal_bg, TE_COL[0], s & 1u ? 120 : 90), haze, fog);
        for (y = y1 < -cv_oy ? -cv_oy : y1; y < y0 && y < (int32_t)cv_h - cv_oy; y++) {
            int32_t q = (y - y1) * 256 / h, cx = rt.x[i + 1] + (rt.x[i] - rt.x[i + 1]) * q / 256;
            int32_t sq = rt.s[i + 1] + (sc - rt.s[i + 1]) / 256 * q, w = RT_W * sq >> 12, e = w / 16 + 1, m;
            int32_t L = cx - w - w / 2;
            if (L > 0) {                            /* the sea, its lines of light */
                int32_t d = y - RT_H, hw = 21 + d / 2;
                vj_row(0, y, L, jg_mix(sea, haze, fog), jg_mix(TE_COL[1], pal_bg, 120), clamp(y - RT_H, 0, 150));
                for (m = 0; m < 3; m++) {           /* the sun on the water: a path of broken light, wider towards you */
                    uint32_t g = vj_hash((uint32_t)(m * 57 + y / (1 + d / 40) * 29) + t / 170u);
                    int32_t gw = m ? hw * (40 + (int32_t)(g & 63u)) / 100 : hw * (150 + (int32_t)(g & 63u)) / 100;
                    int32_t gx = sun - gw / 2 + (m ? ((int32_t)(g >> 8 & 63u) - 32) * hw / 60 : 0);
                    if (gx < 0)
                        gw += gx, gx = 0;
                    if (gx + gw > L)
                        gw = L - gx;
                    if (gw > 0 && (m || g >> 16 & 3u))
                        cv_rect(gx, y, gw, 1, m ? jg_mix(TE_COL[2], TE_COL[0], clamp(d * 3, 0, 200)) : jg_mix(sea, TE_COL[0], 130));
                }
                for (m = 0; m < 5; m++) {
                    uint32_t g = vj_hash((uint32_t)(m * 91 + y * 7) + t / 260u);
                    int32_t gx = (int32_t)(g % (uint32_t)L), gw = 2 + (y - RT_H) / 14;
                    if (g >> 12 & 1u)
                        cv_rect(gx, y, gx + gw > L ? L - gx : gw, 1, jg_mix(TE_COL[2], sea, 90 + (int32_t)(g >> 16 & 127u)));
                }
            }
            cv_rect(L, y, 240 - L, 1, walk);           /* (the pavement: under the buildings too, up to their foot) */
            cv_rect(L, y, e, 1, jg_mix(TE_COL[0], haze, fog));
            cv_rect(cx - w, y, 2 * w, 1, tar);
            for (m = -w / 3; m < w / 3 && !rt_lite; m += 2)      /* the wet tar holds the sun */
                jg_blend(cx + m + (y & 1), y, TE_COL[2], (w / 3 - (m < 0 ? -m : m)) * 90 / (w / 3 + 1));
            cv_rect(cx - w, y, e, 1, edge), cv_rect(cx + w - e, y, e, 1, edge);
            if (s & 2u)
                cv_rect(cx - e / 2, y, e, 1, jg_mix(VJ_WHITE, haze, fog));
        }
        if ((!(s & 1u) || !i) && i < RT_N - 2) {    /* a block two pieces long: a facade along the road, one facing you */
            uint32_t id = s >> 1, r = vj_hash(id + 77u), b = (id * 5u) & 31u, on = !(s & 1u);
            int32_t j = i + 1 + (int32_t)on, lit = vs.bar[b], hh = 60 + (int32_t)(r & 63u) + lit * 150 / 1000, u;
            int32_t xn = rt.x[i] + (124 * sc >> 12), xf = rt.x[j] + (124 * rt.s[j] >> 12), yn = rt.y[i], yf = rt.y[j];
            int32_t hn = hh * sc >> 12, hf = hh * rt.s[j] >> 12;
            uint16_t c = TE_COL[b >> 3], wall = jg_mix(jg_mix(pal_bg, c, 70), haze, fog), glow = jg_mix(jg_mix(c, VJ_WHITE, 70), haze, fog);
            if (xf < 240) {
                vj_quad(xn, yn - hn, xf, yf - hf, xf, yf, xn, yn, jg_mix(wall, TE_COL[2], 34));
                for (u = 14; u < hh - 6; u += 16) {  /* its windows, floor by floor, up to the band's level */
                    int32_t an = yn - (u * sc >> 12), af = yf - (u * rt.s[j] >> 12), up = u * 1000 < lit * hh, th = (7 * sc >> 12) + 1, tf = (7 * rt.s[j] >> 12) + 1;
                    vj_quad(xn - (xn - xf) / 12, an - th, xf + (xn - xf) / 12, af - tf, xf + (xn - xf) / 12, af, xn - (xn - xf) / 12, an, up ? glow : jg_mix(wall, 0, 90));
                    if (sc > 700 && !rt_lite)
                        for (k = 1; k < 5u; k++) {
                            /* (evenly spaced along the road: on the screen they close up with the distance) */
                            int32_t m = (int32_t)k * rt.s[j] * 64 / ((5 - (int32_t)k) * (sc / 16) + (int32_t)k * (rt.s[j] / 16)) / 4, tt = th + (tf - th) * m / 256;
                            cv_rect(xn + (xf - xn) * m / 256, an + (af - an) * m / 256 - tt, 1 + sc / 2500, tt + 1, wall);
                        }
                }
                cv_line(xn, yn - hn, xf, yf - hf, glow);
                if (on && xn < 240) {
                    cv_rect(xn, yn - hn, 240 - xn, hn, jg_mix(wall, 0, 70));
                    cv_rect(xn, yn - hn, 240 - xn, 1 + sc / 3000, glow), cv_rect(xn, yn - hn, 1 + sc / 3000, hn, glow);
                    if (sc > 500)
                        for (u = 14; u < hh - 6; u += 16)
                            for (k = 0; k < 6u; k++) {
                                int32_t wx = xn + ((8 + (int32_t)k * 14) * sc >> 12);
                                cv_rect(wx, yn - ((u + 8) * sc >> 12), (8 * sc >> 12) + 1, (8 * sc >> 12) + 1,
                                        (vj_hash(id * 31u + (uint32_t)u + k) & 3u) == 0u || u * 1000 < lit * hh ? glow : jg_mix(wall, 0, 140));
                            }
                }
            }
        }
        if (!(s & 15u) && i) {                      /* an arch a track */
            uint32_t tr = s >> 4 & 3u;
            int32_t w = 84 * sc >> 12, hh = 112 * sc >> 12, r = 16 + sc / 90, p;
            for (p = 0; p < 3; p++) {
                uint16_t c = p == 2 ? jg_mix(TE_COL[tr], VJ_WHITE, 200) : jg_mix(jg_mix(TE_COL[tr], haze, fog / 2), pal_bg, p ? 0 : 130);
                int32_t q = (p == 0 ? r * 2 : p == 1 ? r : r / 3) + vs.flash[tr] * 4, xl = (rt.x[i] - w) * 16, xr = (rt.x[i] + w) * 16, yb = y0 * 16, yt = (y0 - hh) * 16, cu = w * 5;
                jg_line(xl, yb, xl, yt + cu, q, c), jg_line(xl, yt + cu, xl + cu, yt, q, c), jg_line(xl + cu, yt, xr - cu, yt, q, c);
                jg_line(xr - cu, yt, xr, yt + cu, q, c), jg_line(xr, yt + cu, xr, yb, q, c);
            }
            if (vs.flash[tr])
                vis_glow(rt.x[i], y0 - hh, 12 + sc / 200, TE_COL[tr], vs.flash[tr] * 30);
        }
        if (!(s & 3u)) {                            /* a palm a bar on both sides, until it is past you */
            int32_t z = i ? 256 : 166 - (int32_t)(way & 255u), S = z >= 96 ? sc : z > 40 ? 400 * 4096 / z : 0;   /* (closer than the road is drawn) */
            int32_t hh = 128 * S >> 12, o = 80 * S >> 12, px = 120 + (rt.x[i] - 120) * (S / 16) / (sc / 16), py = RT_H + (y0 - RT_H) * (S / 16) / (sc / 16);
            uint16_t c = jg_mix(jg_mix(pal_bg, 0, 160), haze, fog * 3 / 4);
            if (hh > 7)
                vj_palm(px - o, py, hh, hh / 9, c), vj_palm(px + o + o / 4, py, hh, -hh / 9, c);
        } else if ((s & 3u) == 2u && i) {           /* lamps between them */
            int32_t hh = 74 * sc >> 12, o = 76 * sc >> 12, g = 3 + sc / 420;
            cv_rect(rt.x[i] - o, y0 - hh, 1 + sc / 2600, hh, jg_mix(jg_mix(pal_bg, VJ_WHITE, 60), haze, fog));
            vis_glow(rt.x[i] - o + (4 * sc >> 12), y0 - hh, g * 2, TE_COL[2], 200), jg_dot(rt.x[i] - o + (4 * sc >> 12), y0 - hh, g * 5, VJ_WHITE);
        }
        for (k = 0; k < GM_CARS; k++) {             /* the other cars: coming the other way (in the game: in your lane too) */
            int32_t X, Y, S, own = gm.own >> k & 1u;
            if (rt_at(way, gm.d[k], &X, &Y, &S) == i)     /* (at yours' scale: 236 where the road is 8970 / 4096 large) */
                rt_car(X + ((own ? RT_LANE : -RT_LANE) * S >> 12), Y, S / 38, k & 1u ? TE_COL[0] : TE_COL[2], 1 + own);
        }
    }
    {   /* yours */
        int32_t cx = 120 + gm.x * 3 / 13 * 8970 / 65536 + (rt_curve(s0 + 3u) * (256 - (int32_t)(way & 255u)) + rt_curve(s0 + 4u) * (int32_t)(way & 255u)) / 24576, cy = 225 - (vs.kick > 200 ? 2 : 0), n;
        for (y = 0; y < 7; y++)
            for (n = -46 + y; n < 46 - y; n++)
                jg_blend(cx + n, 222 + y, 0, 200 - y * 26);
        if (gm.hit)                                 /* a crash: red, and it blinks */
            vis_glow(cx, 197, 90, RGB(255, 30, 40), gm.hit * 9);
        if (gm.hit & 2u)
            return;
        rt_trail(cx - 29, cy - 10, -7), rt_trail(cx + 29, cy - 10, 7);     /* (from under it) */
        rt_car(cx, cy, 236, RGB(0, 196, 190), 0);     /* (turquoise) */
        for (n = 0; n < 9; n++)                     /* its lights: the level, from the middle out */
            if (n * 110 <= vs.lvl[4])
                cv_rect(cx + n * 11 / 3 + 1, cy - 15, 3, 4, RGB(255, 50, 84)), cv_rect(cx - n * 11 / 3 - 4, cy - 15, 3, 4, RGB(255, 50, 84));
        vis_glow(cx - 29, cy - 13, 12 + vs.kick / 24, RGB(255, 30, 70), 110 + vs.kick / 2), vis_glow(cx + 29, cy - 13, 12 + vs.kick / 24, RGB(255, 30, 70), 110 + vs.kick / 2);
    }
}

