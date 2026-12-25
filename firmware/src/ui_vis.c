/* SPDX-License-Identifier: GPL-3.0-only */
/* SLOOP 2.4: the full-screen visualiser. On HOME (the TRACKS screen), HOME tapped opens it; HOME again or
 * any page closes it; SELECT goes from one scene to the other; a layer held shows its screen as ever, then the
 * visualiser comes back. The keys, PLAY and REC work as always. 1 PANTHERE  2 ROUTE (3D)
 * It reads what the audio already leaves for the UI: the scope buffers (audio.c, the mix at 22 kHz, left and
 * right, as if MASTER were all the way up: the picture does not follow the volume knob, even at 0), the tracks' peaks (fx.c / drums.c, as the TRACKS meters read them), the notes that started
 * (voice.c vis_hit) and the transport clock. Everything is drawn in the main loop, every other frame, in two
 * bands of 120 rows (the canvas holds 124): no cost to the audio. */
#include "jungle.c"
#include "panther.h"
/* the panther's picture f, drawn over the one before, a colour a point */
UI_SMALL static void pan_step(uint8_t *fb, uint32_t f)
{
    uint32_t i, p = 0, n, c;
    for (i = PAN_AT[f]; i < PAN_AT[f + 1u]; i++)
        for (n = (PAN_RLE[i] >> 4) + 1u, c = PAN_RLE[i] & 15u; n && p < PAN_W * PAN_H; n--, p++)
            if (c != 15u)
                fb[p] = (uint8_t)c;
}
/* the visualiser's copy: behind three bands of 80 rows in the canvas */
#define vis_pan ((uint8_t *)(cv_px + 240u * 80u))
_Static_assert(PAN_W * PAN_H <= (CV_MAX - 240u * 80u) * 2u, "the picture fits behind the bands");
#define VIS_N 2u
static const char *const VIS_NAME[VIS_N] = {"PANTHERE", "ROUTE"};
/* vis_on, vis_shown_last, vis_name_t: ui_draw.c; vis_style: panel.c (kept with the settings) */
#define VIS_FFT 512u
static int16_t vis_re[VIS_FFT] __attribute__((section(".pool"))), vis_im[VIS_FFT] __attribute__((section(".pool")));
#include "scratch.h"                                /* sloop-lab: this frame's scope snapshot, in the shared scratch */
#define vis_l (main_scratch.vis[0])
#define vis_r (main_scratch.vis[1])
_Static_assert(sizeof main_scratch.vis[0] == VIS_FFT * sizeof(int16_t), "the scratch holds the snapshot");
static struct {
    int32_t scale, peak;                            /* auto-scale (the smoothed peak), this frame's peak */
    int16_t bar[32];                                /* the spectrum (0..1000), falling slowly */
    int16_t lvl[5];                                 /* the tracks' levels (0..1000) this frame, the master */
    uint8_t flash[4], kick;                         /* frames since a note started (0 = none) / a kick, fading */
    uint32_t free_q8, last_ms;                      /* beats (1/256) when stopped */
} vs;
/* the spectrum's 32 bands: bins of the 512-point FFT at 22 050 Hz (43 Hz each), 40 Hz .. 10 kHz */
static const uint8_t VIS_EDGE[33] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 21, 25, 29, 35,
                                     41, 49, 58, 69, 82, 98, 116, 138, 164, 195, 232};

UI_SMALL static int vis_shown(void) { return vis_on && !ui.home && !ui.menu && cur_page()->scope == SC_TRK; }
UI_SMALL static void vis_open(void)
{
    vis_on = 1;
    vis_name_t = 30;
    ui.force = 1;
}
UI_SMALL static int32_t isin(uint32_t a) { return SINE[a & 1023u]; }          /* a: 1024 a turn; Q15 */
UI_SMALL static int32_t icos(uint32_t a) { return SINE[(a + 256u) & 1023u]; }
/* |x| (Q15) -> 0..1000 over 48 dB (8 log2: 6 dB a step of 8) */
UI_SMALL static int32_t vis_lvl(int32_t a)
{
    int32_t lg = 0, v;
    if (a < 0)
        a = -a;
    if (a < 16)
        return 0;
    while ((a >> lg) > 1)
        lg++;
    v = lg * 8 + (((a << 3) >> lg) & 7);           /* 120 = 0 dB */
    return clamp((v - 56) * 1000 / 64, 0, 1000);
}

/* a polygon, points in 1/16 px (n <= 8), filled by scan lines (even-odd) inside the band */
UI_SMALL static void vis_poly(const int32_t *px, const int32_t *py, uint32_t n, uint16_t c)
{
    int32_t y0 = 0x7FFFFFFF, y1 = -0x7FFFFFFF, y;
    uint32_t i;
    for (i = 0; i < n; i++) {
        if (py[i] < y0) y0 = py[i];
        if (py[i] > y1) y1 = py[i];
    }
    y0 = y0 >> 4;
    y1 = (y1 + 15) >> 4;
    if (y0 < -cv_oy) y0 = -cv_oy;
    if (y1 > (int32_t)cv_h - cv_oy) y1 = (int32_t)cv_h - cv_oy;
    for (y = y0; y < y1; y++) {
        int32_t xs[8], m = 0, sy = y * 16 + 8, a, b;
        for (i = 0; i < n && m < 8; i++) {
            uint32_t j = (i + 1u) % n;
            if ((py[i] <= sy && py[j] > sy) || (py[j] <= sy && py[i] > sy))
                xs[m++] = px[i] + (sy - py[i]) * (px[j] - px[i]) / (py[j] - py[i]);
        }
        for (a = 1; a < m; a++)                     /* (a few points: insertion sort) */
            for (b = a; b > 0 && xs[b - 1] > xs[b]; b--) {
                int32_t t = xs[b]; xs[b] = xs[b - 1]; xs[b - 1] = t;
            }
        for (a = 0; a + 1 < m; a += 2)
            cv_rect((xs[a] + 8) >> 4, y, ((xs[a + 1] + 8) >> 4) - ((xs[a] + 8) >> 4), 1, c);
    }
}

/* ---- the frame's data ---- */
/* beats since PLAY in 1/256 (stopped: a free count at the tempo, for what moves anyway) */
UI_SMALL static uint32_t vis_beat_q8(void)
{
    if (song.playing)
        return clk_beat * 256u + clk_pos / (BEAT_U / 256u);
    return vs.free_q8;
}
static void vis_fft(void)
{
    uint32_t i, j = 0, bit, len;
    for (i = 0; i < VIS_FFT; i++) {                 /* Hann window */
        int32_t w = (32768 - icos(i * 2u)) >> 1;
        vis_re[i] = (int16_t)((vis_l[i] * w) >> 15);
        vis_im[i] = 0;
    }
    for (i = 1; i < VIS_FFT; i++) {                 /* bit reversal */
        for (bit = VIS_FFT >> 1; j & bit; bit >>= 1)
            j ^= bit;
        j ^= bit;
        if (i < j) {
            int16_t t = vis_re[i]; vis_re[i] = vis_re[j]; vis_re[j] = t;
        }
    }
    for (len = 2; len <= VIS_FFT; len <<= 1) {      /* radix 2, halved each stage (no overflow) */
        uint32_t half = len >> 1, k;
        for (i = 0; i < VIS_FFT; i += len)
            for (k = 0; k < half; k++) {
                uint32_t a = i + k, b = a + half, ix = k * (1024u / len);
                int32_t wr = icos(ix), wi = -isin(ix);
                int32_t tr = (vis_re[b] * wr - vis_im[b] * wi) >> 15, ti = (vis_re[b] * wi + vis_im[b] * wr) >> 15;
                int32_t ar = vis_re[a], ai = vis_im[a];
                vis_re[b] = (int16_t)((ar - tr) >> 1);
                vis_im[b] = (int16_t)((ai - ti) >> 1);
                vis_re[a] = (int16_t)((ar + tr) >> 1);
                vis_im[a] = (int16_t)((ai + ti) >> 1);
            }
    }
}
/* the 32 bands of the last FFT, 0..1000 (60 dB under a full-scale sine) */
UI_SMALL static void vis_bands(int16_t *out)
{
    uint32_t k, i;
    for (k = 0; k < 32u; k++) {
        int32_t m = 0, lg = 0, v;
        for (i = VIS_EDGE[k]; i < VIS_EDGE[k + 1] && i < VIS_FFT / 2u; i++) {
            int32_t a = vis_re[i] < 0 ? -vis_re[i] : vis_re[i], b = vis_im[i] < 0 ? -vis_im[i] : vis_im[i];
            int32_t mag = a > b ? a + b / 2 : b + a / 2;
            if (mag > m)
                m = mag;
        }
        if (m < 2) {
            out[k] = 0;
            continue;
        }
        while ((m >> lg) > 1)
            lg++;
        v = lg * 8 + (((m << 3) >> lg) & 7);        /* a full-scale sine: ~104 */
        out[k] = (int16_t)clamp((v - 24) * 1000 / 80, 0, 1000);
    }
}

UI_SMALL static void vis_update(void)
{
    uint32_t i, w, hit, now = fm1_ms;
    int32_t pk[4], mpk = 0;
    /* the scope: the last 512 frames (left, right) */
    w = scope_w;
    for (i = 0; i < VIS_FFT; i++) {
        vis_l[i] = scope_buf[(w + i) & (SCOPE_N - 1u)];
        vis_r[i] = scope_bufr[(w + i) & (SCOPE_N - 1u)];
        if (vis_l[i] > mpk) mpk = vis_l[i];
        if (-vis_l[i] > mpk) mpk = -vis_l[i];
    }
    /* the tracks' peaks since the last look (as the TRACKS meters take them) and the notes that started */
    fm1_irq_off();
    for (i = 0; i < NPART; i++) {
        pk[i] = trk[i].peak;
        trk[i].peak = 0;
    }
    pk[3] = drums.peak;
    drums.peak = 0;
    hit = vis_hit;
    vis_hit = 0;
    if (vis_kick_hit) {
        vis_kick_hit = 0;
        vs.kick = 255;
    }
    fm1_irq_on();
    for (i = 0; i < 4u; i++) {
        int32_t v = trk_level(i) && !trk[i].p[P_MUTE] ? vis_lvl(pk[i]) : 0;   /* (as the TRACKS meters) */
        vs.lvl[i] = (int16_t)v;
        if ((hit >> i) & 1u) {
            vs.flash[i] = 8;
        } else if (vs.flash[i]) {
            vs.flash[i]--;
        }
    }
    vs.lvl[4] = (int16_t)vis_lvl(mpk);
    vs.kick = (uint8_t)(vs.kick > 20 ? vs.kick - 20 : 0);
    /* the free beat count (stopped) */
    {
        uint32_t dt = now - vs.last_ms;
        vs.last_ms = now;
        if (dt > 200u) dt = 200u;
        vs.free_q8 += dt * (uint32_t)song.g[G_BPM] * 256u / 60000u;
    }
    vs.peak = mpk;
    {                                               /* the wave's scale follows the peak */
        int32_t target = mpk < 1600 ? 1600 : mpk;
        vs.scale += (target - vs.scale) / 5;
    }
    if (vis_style) {                                /* the spectrum: the blocks along the road */
        int16_t b[32];
        vis_fft();
        vis_bands(b);
        for (i = 0; i < 32u; i++) {
            int32_t bar = vs.bar[i] - vs.bar[i] * 18 / 100;
            vs.bar[i] = (int16_t)(b[i] > bar ? b[i] : bar);
        }
    }
}

#include "vis_jungle.c"

/* the nod: down on the beat, then up, a wait, and down again to land on the next one: how far the picture slides (screen
 * rows), 15: the head-down picture. Stopped, it looks at you */
UI_SMALL static uint32_t vis_nod(void)
{
    static const uint8_t at[16] = {15, 15, 15, 15, 9, 6, 3, 1, 0, 0, 0, 0, 0, 2, 5, 9};
    return song.playing ? at[(vis_beat_q8() >> 4) & 15u] : 0u;
}

/* the panther in sunglasses nodding on the beat (the owner's animation: two of its pictures, the first sliding between them); the four
 * tracks as bars under it */
UI_SMALL static void vis_panther(uint32_t nod)
{
    uint32_t i, x, y;
    int32_t sw = (int32_t)(PAN_W * 3u / 2u), sh = (int32_t)(PAN_H * 3u / 2u);
    for (y = 0; y < (uint32_t)sh; y++) {
        int32_t yy = 38 + (int32_t)(y + (nod == 15u ? 0u : nod));                /* the head in the middle of the screen */
        const uint8_t *line = vis_pan + y * 2u / 3u * PAN_W;
        if ((uint32_t)(yy + cv_oy) >= cv_h)
            continue;
        for (x = 0; x < (uint32_t)sw; x++) {
            uint16_t c = PAN_PAL[line[x * 2u / 3u] % 15u];
            if (c)
                cv_pset((240 - sw) / 2 + (int32_t)x, yy, c);
        }
    }
    for (i = 0; i < 4u; i++) {
        int32_t w = vs.lvl[i] * 100 / 1000, yy = 213 + (int32_t)i * 7;
        cv_rect(20, yy - 1, 201, 6, jg_mix(pal_bg, 0, 150));
        for (x = 0; x <= 24u; x++) {            /* small blocks, brighter outwards; the last one white on a note */
            int32_t on = (int32_t)x * 4 <= w;
            uint16_t c = on ? jg_mix(TE_COL[i], VJ_WHITE, ((int32_t)x * 4 + 4 > w ? vs.flash[i] * 16 : 0)) : jg_mix(pal_bg, TE_COL[i], 40);
            cv_rect(120 + (int32_t)x * 4, yy, 3, 4, c), cv_rect(120 - (int32_t)x * 4, yy, 3, 4, c);
        }
    }
}
/* the scene's name a second, or a message */
UI_SMALL static void vis_message(void)
{
    const char *m = ui.msg_t ? ui.msg : VIS_NAME[vis_style & 1u];
    if ((!ui.msg_t && !vis_name_t) || cv_oy)
        return;
    cv_rect(0, 0, 240, 20, 0);
    cv_text(120 - text_w(&FONT_S, m) / 2, 2, &FONT_S, m, C_WHITE);
}
/* the scene, a band at a time */
UI_SMALL static void vis_scene(void)
{
    uint16_t ground = pal_bg;
    uint32_t road = vis_style & 1u, pass, n = road ? 2u : 3u, h = 240u / n, nod = 0;
    if (road) {
        pal_bg = pal_night;                         /* (the pages are on black, the road in the theme's night) */
        vj_colours(1);
    } else {                                        /* the panther on plain black, as its picture; its nod on the beat */
        pal_bg = 0, nod = vis_nod();
        pan_step(vis_pan, 0);
        if (nod == 15u) {
            pan_step(vis_pan, 1);
            if ((vis_beat_q8() + 64u) >> 8 & 1u)    /* every other nod: the eyes stay open */
                pan_step(vis_pan, 2);
        }
    }
    for (pass = 0; pass < n; pass++) {
        cv_begin(240, h, C_BLACK);
        cv_oy = -(int32_t)(pass * h);
        if (road)
            vj_route();
        else
            vis_panther(nod);
        vis_message();
        cv_oy = 0;
        cv_blit(0, pass * h);
    }
    if (road)
        vj_colours(0);
    pal_bg = ground;
    if (vis_name_t)
        vis_name_t--;
}
/* SELECT on the visualiser: the other scene */
UI_SMALL static void vis_select(void)
{
    vis_style ^= 1u;
    vis_name_t = 30;
    ui.force = 1;
    settings_later = 1;                             /* (kept with the settings, once stopped) */
}
/* the visualiser, every other frame */
UI_SMALL static void vis_draw(void)
{
    if (!vis_shown_last || ui.force) {
        vis_shown_last = 1;
        lcd_fill(0, 0, 240, 240, C_BLACK);
    } else if (ui.frame & 1u) {
        return;
    }
    vis_update();
    vis_scene();
}
