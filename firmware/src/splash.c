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

/* the boot screen: the panther in sunglasses (ui_vis.c) comes up out of the black, "PINK SLOOP" and "by Ginkyo" under it, a
 * bar fills. It comes up asleep, its head down; its eyes open, then it lifts its head. t = 6 ms steps */
#define PAN_WAKE 240u                                   /* its eyes open */
#define PAN_SHINE 500                                   /* the glasses shine */
#define PAN_NOD 312u                                    /* its head comes up: from here, for 192 steps */
static uint32_t pan_k;                                  /* what is on the screen: the brightness 0..256, the nod; 999: nothing yet */
/* the title, over the two bands it lies across: capitals from row 172 (23 high) and 200 (14 high) */
UI_SMALL static void splash_title(uint32_t y0)
{
    cv_oy = -(int32_t)y0;
    cv_z = 5;
    cv_text(26, 165, &FONT_L, "PINK", C_WHITE);
    cv_text(115, 165, &FONT_L, "SLOOP", C_WHITE);
    cv_z = 3;
    cv_text(67, 196, &FONT_L, "by Ginkyo", RGB(255, 40, 146));
    cv_z = 0;
    cv_oy = 0;
}
UI_SMALL static void splash_frame(uint32_t t)
{
    uint32_t x, y0;
    int text;
    int32_t k = clamp((int32_t)t * 3 / 2, 0, 256);          /* the fade: about a second */
    uint32_t nod = (uint32_t)(32768 + icos((uint32_t)clamp((int32_t)t - (int32_t)PAN_NOD, 0, 192) * 8u / 3u)) >> 11, up = t >= PAN_WAKE, now;
    int32_t g = (int32_t)t - PAN_SHINE;
    vs.snare = (uint8_t)clamp(255 - (g < 0 ? -g * 9 : g * 5), 0, 255);       /* its glasses shine once its head is up */
    now = (uint32_t)k | nod << 9 | up << 16 | (uint32_t)(vs.snare >> 4) << 17;
    if (now != pan_k) {
        uint8_t *dn = vis_pan + PAN_W * PAN_H;
        if (pan_k == 999u)                              /* (the pictures stay behind the bands: unpacked once) */
            pan_step(vis_pan, 0), pan_step(dn, 0), pan_step(dn, 1);
        if (up && !(pan_k >> 16 & 1u))
            pan_step(dn, 2);
        x = pan_k & 511u, pan_k = now;
        text = x != (uint32_t)k;
        lcd_sync();
        cv_free = 1;                                    /* (a band is drawn while the one before is sent) */
        for (y0 = 0; y0 < 6u * PAN_ROWS; y0 += PAN_ROWS) {
            cv_begin(240, PAN_ROWS, 0);
            cv_oy = -(int32_t)(y0 + 43u);               /* (43 rows higher than in the visualiser) */
            vis_panther(nod);
            cv_oy = 0;
            if (y0 == 150u) {
                cv_rect(0, 19, 240, 11, 0);
                splash_title(y0);
            }
            for (x = k < 256 || y0 >= 120u ? 0 : 240u * PAN_ROWS; x < 240u * PAN_ROWS; x++)     /* its foot melts into the black */
                if (cv_px[x])
                    cv_px[x] = swap16(jg_mix(0, swap16(cv_px[x]), y0 + x / 240u >= 169u ? k : clamp(k * (169 - (int32_t)(y0 + x / 240u)) / 28, 0, k)));
            vis_send(y0);
        }
        cv_free = 0;
        if (text) {                                     /* (as bright as it was: there already) */
        cv_begin(240, 42, 0);
        splash_title(180);
        for (x = 0; x < 240u * 42u; x++)
            cv_px[x] = swap16(jg_mix(0, swap16(cv_px[x]), k));
        cv_blit(0, 180);
        }
    }
    cv_begin(160, 6, 0);
    cv_card(0, 0, 160, 6, 3, RGB(56, 56, 56));
    cv_card(0, 0, clamp((int32_t)(t * 5u / 18u), 6, 160), 6, 3, RGB(255, 40, 146));
    cv_blit(40, 225);
}
UI_SMALL static void sloop_splash(void)
{
    pan_k = 999u;
    lcd_fill(0, 0, 240, 240, 0);
}
