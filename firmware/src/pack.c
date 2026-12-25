/* SPDX-License-Identifier: GPL-3.0-only */
/* Pink Sloop: data kept packed in flash and unpacked into RAM at power-on (tools/pack_data.py, build/gen/felucca_packed.h):
 * the synthesised drum kits, the palm, the menus' pictures. 0 (the host tests): everything as it is, from flash.
 * The format: a byte c < 128: c + 1 bytes as they are; else c - 125 bytes again, from o + 1 back (o: the next two bytes) */
#pragma once
#ifndef FELUCCA_PACK
#define FELUCCA_PACK 0
#endif
#if FELUCCA_PACK
#include "felucca_packed.h"
static uint8_t pack_ram[PACK_SIZE];
static void pack_open(void)
{
    const uint8_t *s = PACKED;
    uint32_t n = 0, c, o;
    while (n < PACK_SIZE) {
        c = *s++;
        if (c < 128u) {
            for (c++; c && n < PACK_SIZE; c--)
                pack_ram[n++] = *s++;
        } else {
            o = s[0] + s[1] * 256u + 1u, s += 2;
            for (c -= 125u; c && n < PACK_SIZE && o <= n; c--, n++)
                pack_ram[n] = pack_ram[n - o];
        }
    }
}
#endif
