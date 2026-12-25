/* SPDX-License-Identifier: GPL-3.0-only */
/* SLOOP boot splash: the logo (tools/gen_logo.py -> sloop_logo.h: 16 colours, RLE runs of
 * (run - 1) << 4 | colour), drawn into the canvas in bands of at most 120 rows. */
#ifndef UI_SMALL                 /* (2.7) compiled for size: not the audio path (gfx.c UI_SMALL); the host tests: nothing */
#define UI_SMALL
#endif
#ifndef FELUCCA_LOGO_TEXT       /* (2.7) 1: the boot logo as text, "S" and "LOOP" in the four track colours (4.6 KB of flash
                                 * less: tools/build.py builds so by itself when the flash is full) */
#define FELUCCA_LOGO_TEXT 0
#endif
#if FELUCCA_LOGO_TEXT
UI_SMALL static void sloop_logo_draw(uint32_t y0)
{
    static const char L[5] = {'S', 'L', 'O', 'O', 'P'};
    uint32_t i, w = text_w(&FONT_L, "SLOOP"), k = w * 3u <= 232u ? 3u : 2u, h = 32u, off, y, x;
    int32_t px = 0;
    char c[2] = {0, 0};
    cv_begin(240, h * k, C_BLACK);
    for (i = 0; i < 5u; i++) {                          /* small, at the top left: S white, L O O P the tracks' colours */
        c[0] = L[i];
        px = cv_text(px, 0, &FONT_L, c, i ? TE_COL_DEF[i - 1u] : C_WHITE);
    }
    off = (240u - w * k) / 2u;
    for (y = h * k; y-- > 0;)                           /* then k times as big, in place (from the end: nothing read is
                                                         * overwritten before) */
        for (x = w * k; x-- > 0;)
            cv_px[y * 240u + off + x] = cv_px[(y / k) * 240u + x / k];
    for (y = 0; y < h * k; y++)                         /* (the small one's left-over columns) */
        for (x = 0; x < off; x++)
            cv_px[y * 240u + x] = swap16(C_BLACK);
    cv_blit(0, y0 + 60u);
}
#else
#include "sloop_logo.h"
UI_SMALL static void sloop_logo_draw(uint32_t y0)
{
    uint32_t r0;
    for (r0 = 0; r0 < SLOOP_SPLASH_H; r0 += 120u) {
        uint32_t rows = SLOOP_SPLASH_H - r0 > 120u ? 120u : SLOOP_SPLASH_H - r0;
        uint32_t lo = r0 * SLOOP_SPLASH_W, hi = (r0 + rows) * SLOOP_SPLASH_W, pos = 0, i;
        cv_begin(SLOOP_SPLASH_W, rows, C_BLACK);
        for (i = 0; i < sizeof SLOOP_SPLASH_RLE && pos < hi; i++) {
            uint32_t run = (SLOOP_SPLASH_RLE[i] >> 4) + 1u, c = SLOOP_SPLASH_RLE[i] & 15u, p;
            if (c && pos + run > lo)
                for (p = pos < lo ? lo : pos; p < pos + run && p < hi; p++)
                    cv_px[p - lo] = swap16(SLOOP_SPLASH_PAL[c]);
            pos += run;
        }
        cv_blit((240u - SLOOP_SPLASH_W) / 2u, y0 + r0);
    }
}
#endif

/* the boot screen: the panther in sunglasses comes up out of the black, "PINK SLOOP" and "by Ginkyo" under it, a bar fills.
 * t = 24 ms steps */
#define PAN_FADE 40u                                    /* the fade: about a second */
#define pan_fb ((uint8_t *)(cv_px + 240u * 60u))        /* the picture, a colour a point, behind the bands in the canvas */
_Static_assert(PAN_W * PAN_H <= (CV_MAX - 240u * 60u) * 2u, "the picture fits behind the bands");
static uint32_t pan_k;                                  /* the brightness on the screen, 0..256; 999: none yet */
UI_SMALL static void splash_frame(uint32_t t)
{
    uint32_t k = t < PAN_FADE ? t * 256u / PAN_FADE : 256u, x, y, y0;
    if (k != pan_k) {
        pan_k = k;
        pan_step(pan_fb, 0);
        for (y0 = 0; y0 < 171u; y0 += 57u) {            /* one and a half times as large; its foot melts into the black */
            cv_begin(195, 57, 0);
            for (y = 0; y < 57u; y++)
                for (x = 0; x < 195u; x++) {
                    uint32_t f = 171u - y0 - y, c = pan_fb[(y0 + y) * 2u / 3u * PAN_W + x * 2u / 3u];
                    if (c < 15u && PAN_PAL[c])
                        cv_px[y * 195u + x] = swap16(jg_mix(0, PAN_PAL[c], (int32_t)(f < 28u ? k * f / 28u : k)));
                }
            cv_blit(22, 2u + y0);
        }
        cv_begin(240, 48, 0);
        cv_text(120 - text_w(&FONT_L, "PINK SLOOP") / 2, 0, &FONT_L, "PINK SLOOP", jg_mix(0, RGB(255, 255, 255), (int32_t)k));
        cv_text(120 - text_w(&FONT_S, "by Ginkyo") / 2, 29, &FONT_S, "by Ginkyo", jg_mix(0, RGB(255, 120, 180), (int32_t)k));
        cv_blit(0, 176);
    }
    cv_begin(120, 2, RGB(56, 56, 56));
    cv_rect(0, 0, (int32_t)(t >= 144u ? 120u : t * 5u / 6u), 2, RGB(255, 80, 160));
    cv_blit(60, 234);
}
UI_SMALL static void sloop_splash(void)
{
    pan_k = 999u;
    lcd_fill(0, 0, 240, 240, 0);
}
