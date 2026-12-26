/* SPDX-License-Identifier: GPL-3.0-only */
/* Pink Sloop: data kept packed in flash and unpacked into RAM at power-on (tools/pack_data.py, build/gen/felucca_packed.h):
 * the synthesised drum kits, the palm, the menus' pictures, the panther, the labels' names. 0 (the host tests): everything as it is, from flash.
 * The format: raw LZMA (lc, lp and pb 0), about a third smaller than plain runs and copies; its 3.6 KB of odds lie in the canvas,
 * which nothing uses yet at power-on */
#pragma once
#ifndef FELUCCA_PACK
#define FELUCCA_PACK 0
#endif
#if FELUCCA_PACK
#include "felucca_packed.h"
static uint8_t pack_ram[PACK_SIZE], pack_ram2[PACK2_SIZE];      /* (the second: the panther, the labels) */
#ifndef UI_SMALL                 /* (compiled for size: gfx.c; the host builds: nothing) */
#define UI_SMALL
#endif
typedef struct { const uint8_t *s; uint32_t range, code; } lz_t;
UI_SMALL static uint32_t lz_bit(lz_t *z, uint16_t *p)
{
    uint32_t v = *p, b = (z->range >> 11) * v, y = z->code >= b;
    if (y)
        z->range -= b, z->code -= b, *p = (uint16_t)(v - (v >> 5));
    else
        z->range = b, *p = (uint16_t)(v + ((2048u - v) >> 5));
    if (z->range < 1u << 24)
        z->range <<= 8, z->code = z->code << 8 | *z->s++;
    return y;
}
UI_SMALL static uint32_t lz_tree(lz_t *z, uint16_t *p, uint32_t n, uint32_t low)       /* n bits, the high one first (low: last) */
{
    uint32_t m = 1, k, r = 0, b;
    for (k = 0; k < n; k++)
        b = lz_bit(z, p + m), m = m * 2u + b, r |= b << (low ? k : n - 1u - k);
    return r;
}
UI_SMALL static uint32_t lz_len(lz_t *z, uint16_t *p)
{
    return !lz_bit(z, p) ? 2u + lz_tree(z, p + 2, 3, 0) : !lz_bit(z, p + 1) ? 10u + lz_tree(z, p + 10, 3, 0) : 18u + lz_tree(z, p + 18, 8, 0);
}
enum { LZ_MATCH = 0, LZ_REP = 12, LZ_G0 = 24, LZ_G1 = 36, LZ_G2 = 48, LZ_LONG = 60, LZ_LEN = 72, LZ_RLEN = 346, LZ_SLOT = 620,
       LZ_ALIGN = 876, LZ_SPEC = 892, LZ_LIT = 1020, LZ_N = 1788 };
UI_SMALL static void pack_get(const uint8_t *s, uint8_t *d, uint32_t size, uint16_t *p)
{
    lz_t z = {s + 5, 0xFFFFFFFFu, (uint32_t)s[1] << 24 | (uint32_t)s[2] << 16 | (uint32_t)s[3] << 8 | s[4]};
    uint32_t n = 0, st = 0, r[4] = {0, 0, 0, 0}, k, l;
    for (k = 0; k < LZ_N; k++)
        p[k] = 1024;
    while (n < size) {
        if (!lz_bit(&z, p + LZ_MATCH + st)) {           /* a byte; after a copy, guided by the one the copy would have given */
            uint32_t m = 1, b = st >= 7u && r[0] < n ? d[n - r[0] - 1u] : 0u, on = st >= 7u;
            while (m < 256u) {
                uint32_t g = (b >> 7) & 1u, y;
                y = lz_bit(&z, p + LZ_LIT + (on ? (1u + g) * 256u : 0u) + m);
                m = m * 2u + y, b <<= 1, on = on && g == y;
            }
            d[n++] = (uint8_t)m;
            st = st < 4u ? 0u : st < 10u ? st - 3u : st - 6u;
            continue;
        }
        if (!lz_bit(&z, p + LZ_REP + st)) {             /* a copy from a new place */
            uint32_t q, w;
            r[3] = r[2], r[2] = r[1], r[1] = r[0];
            l = lz_len(&z, p + LZ_LEN);
            q = lz_tree(&z, p + LZ_SLOT + (l < 6u ? l - 2u : 3u) * 64u, 6, 0);
            r[0] = q;
            if (q >= 4u) {
                w = (q >> 1) - 1u;
                r[0] = (2u | (q & 1u)) << w;
                if (q < 14u) {
                    r[0] += lz_tree(&z, p + LZ_SPEC + r[0] - q, w, 1);
                } else {
                    uint32_t v = 0;
                    for (w -= 4u; w--;) {
                        uint32_t y;
                        z.range >>= 1, y = z.code >= z.range, v = v * 2u + y;
                        if (y)
                            z.code -= z.range;
                        if (z.range < 1u << 24)
                            z.range <<= 8, z.code = z.code << 8 | *z.s++;
                    }
                    r[0] += v * 16u + lz_tree(&z, p + LZ_ALIGN, 4, 1);
                }
            }
            st = st < 7u ? 7u : 10u;
        } else {                                        /* from one of the last four */
            if (!lz_bit(&z, p + LZ_G0 + st)) {
                k = 0;
                if (!lz_bit(&z, p + LZ_LONG + st)) {
                    if (r[0] >= n)
                        return;
                    d[n] = d[n - r[0] - 1u], n++;
                    st = st < 7u ? 9u : 11u;
                    continue;
                }
            } else {
                k = !lz_bit(&z, p + LZ_G1 + st) ? 1u : 2u + lz_bit(&z, p + LZ_G2 + st);
            }
            for (l = r[k]; k; k--)
                r[k] = r[k - 1u];
            r[0] = l;
            l = lz_len(&z, p + LZ_RLEN);
            st = st < 7u ? 8u : 11u;
        }
        if (r[0] >= n)
            return;
        for (; l && n < size; l--, n++)
            d[n] = d[n - r[0] - 1u];
    }
}
static void pack_open(uint16_t *odds) { pack_get(PACKED, pack_ram, PACK_SIZE, odds), pack_get(PACKED2, pack_ram2, PACK2_SIZE, odds); }
#endif
