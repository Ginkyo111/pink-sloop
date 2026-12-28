/* SPDX-License-Identifier: GPL-3.0-only
 * Pink Sloop: soft-edged shapes for the panther's visualisers. */
#ifndef JUNGLE_C
#define JUNGLE_C
static int32_t jg_sin(uint32_t a) { return SINE[a & 1023u]; }
static int32_t jg_cos(uint32_t a) { return SINE[(a + 256u) & 1023u]; }
static uint16_t jg_mix(uint16_t a, uint16_t b, int32_t k)       /* a -> b, k 0..256 */
{
    int32_t r = (a >> 11) + ((((b >> 11) - (a >> 11)) * k) >> 8);
    int32_t g = ((a >> 5) & 63) + (((((b >> 5) & 63) - ((a >> 5) & 63)) * k) >> 8);
    int32_t l = (a & 31) + ((((b & 31) - (a & 31)) * k) >> 8);
    return (uint16_t)(r << 11 | g << 5 | l);
}
/* the same, one multiplication, k 0..32: for what is mixed point by point */
UI_SMALL static inline uint16_t jg_fast(uint16_t a, uint16_t b, uint32_t k)
{
    uint32_t A = (a | (uint32_t)a << 16) & 0x07E0F81Fu, B = (b | (uint32_t)b << 16) & 0x07E0F81Fu;
    A = (A + (((B - A) * k) >> 5)) & 0x07E0F81Fu;
    return (uint16_t)(A | A >> 16);
}
UI_SMALL static void jg_blend(int32_t x, int32_t y, uint16_t c, int32_t k)
{
    y += cv_oy;
    if (k <= 0 || (uint32_t)x >= cv_w || (uint32_t)y >= cv_h)
        return;
    if (k < 252)
        c = jg_fast(swap16(cv_px[(uint32_t)y * cv_w + (uint32_t)x]), c, (uint32_t)(k + 4) >> 3);
    cv_px[(uint32_t)y * cv_w + (uint32_t)x] = swap16(c);
}
UI_SMALL static uint32_t jg_isqrt(uint32_t v)
{
    uint32_t r = 0, b = 1u << 30;
    while (b > v) b >>= 2;
    for (; b; b >>= 2)
        if (v >= r + b) v -= r + b, r = (r >> 1) + b;
        else r >>= 1;
    return r;
}
/* an ellipse, centre and radii in 1/16 px, turned by ang (1024 a turn); edges blended */
UI_SMALL static void jg_oval(int32_t cx, int32_t cy, int32_t rx, int32_t ry, uint32_t ang, uint16_t c)
{
    int32_t R = (rx > ry ? rx : ry) / 16 + 1, x, y, cs = jg_cos(ang) >> 7, sn = jg_sin(ang) >> 7;
    int32_t m = rx < ry ? rx : ry;
    if (rx < 8 || ry < 8 || cy / 16 + R + cv_oy < 0 || cy / 16 - R + cv_oy >= (int32_t)cv_h)
        return;
    {
        /* (the main chip: divisions once a shape, the root only on the edge) */
        int32_t ix = (256 << 14) / rx, iy = (256 << 14) / ry;
        int32_t in = 256 - 2048 / m, out = 256 + 2048 / m + 1;
        uint32_t qin = in > 0 ? (uint32_t)(in * in) : 0u, qout = (uint32_t)(out * out);
        uint16_t sc = swap16(c);
        for (y = cy / 16 - R; y <= cy / 16 + R; y++) {
            int32_t yy = y + cv_oy, dy = y * 16 + 8 - cy, x0 = cx / 16 - R, x1 = cx / 16 + R;
            if ((uint32_t)yy >= cv_h)
                continue;
            if (x0 < 0)
                x0 = 0;
            if (x1 >= (int32_t)cv_w)
                x1 = (int32_t)cv_w - 1;
            int32_t U = (x0 * 16 + 8 - cx) * cs + dy * sn, V = dy * cs - (x0 * 16 + 8 - cx) * sn, seen = 0;
            for (x = x0; x <= x1; x++, U += 16 * cs, V -= 16 * sn) {
                int32_t u = U >> 8, v = V >> 8, nu, nv;
                uint32_t q;
                if (u > rx + 16 || u < -rx - 16 || v > ry + 16 || v < -ry - 16) {
                    if (seen)
                        break;
                    continue;
                }
                nu = u * ix >> 14, nv = v * iy >> 14;
                q = (uint32_t)(nu * nu) + (uint32_t)(nv * nv);
                if (q >= qout) {
                    if (seen)
                        break;
                    continue;
                }
                seen = 1;
                if (q <= qin)
                    cv_px[(uint32_t)yy * cv_w + (uint32_t)x] = sc;
                else
                    jg_blend(x, y, c, 128 + (256 - (int32_t)jg_isqrt(q)) * m / 16);     /* 256 on the edge */
            }
        }
    }
}
UI_SMALL static void jg_dot(int32_t x, int32_t y, int32_t r16, uint16_t c) { jg_oval(x * 16, y * 16, r16, r16, 0, c); }
/* a thick soft line with round ends (1/16 px), in one pass: each point's distance to the segment */
UI_SMALL static void jg_line(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t r, uint16_t c)
{
    int32_t dx = x1 - x0, dy = y1 - y0, n = (int32_t)jg_isqrt((uint32_t)(dx * dx + dy * dy)), ux = 4096, uy = 0, x, y;
    int32_t m = r + 8, bx0 = ((x0 < x1 ? x0 : x1) - m) >> 4, bx1 = ((x0 > x1 ? x0 : x1) + m) >> 4;
    int32_t by0 = ((y0 < y1 ? y0 : y1) - m) >> 4, by1 = ((y0 > y1 ? y0 : y1) + m) >> 4;
    if (r < 1)
        return;
    if (n)
        ux = dx * 4096 / n, uy = dy * 4096 / n;
    if (bx0 < 0) bx0 = 0;
    if (bx1 >= (int32_t)cv_w) bx1 = (int32_t)cv_w - 1;
    if (by0 < -cv_oy) by0 = -cv_oy;
    if (by1 >= (int32_t)cv_h - cv_oy) by1 = (int32_t)cv_h - 1 - cv_oy;
    for (y = by0; y <= by1; y++) {
        int32_t py = y * 16 + 8 - y0, px = bx0 * 16 + 8 - x0;
        int32_t U = px * ux + py * uy, V = py * ux - px * uy;
        for (x = bx0; x <= bx1; x++, U += 16 * ux, V -= 16 * uy) {
            int32_t v = V >> 12, u, e, d;
            if (v > m || v < -m)
                continue;
            u = U >> 12;
            e = u < 0 ? -u : u > n ? u - n : 0;
            if (e > m)
                continue;
            d = m - (e ? (int32_t)jg_isqrt((uint32_t)(e * e + v * v)) : v < 0 ? -v : v);
            if (d >= 16)
                cv_px[(uint32_t)(y + cv_oy) * cv_w + (uint32_t)x] = swap16(c);
            else if (d > 0)
                jg_blend(x, y, c, d * 16);
        }
    }
}
#endif
