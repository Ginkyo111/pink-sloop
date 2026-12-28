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
#if FELUCCA_PACK
#define PAN_RLE (pack_ram2)
#endif
/* the panther's picture f, drawn over the one before, a colour a point */
UI_SMALL static void pan_step(uint8_t *fb, uint32_t f)
{
    uint32_t i, p = 0, n, c;
    for (i = PAN_AT[f]; i < PAN_AT[f + 1u]; i++)
        for (n = (PAN_RLE[i] >> 4) + 1u, c = PAN_RLE[i] & 15u; n && p < PAN_W * PAN_H; n--, p++)
            if (c != 15u)
                fb[p] = (uint8_t)c;
}
/* the canvas while a scene is drawn: a band, its copy on its way to the panel (the next band is drawn meanwhile), and the
 * panther's two pictures (its head up, its head down) behind them */
#define PAN_ROWS 30u
#define RT_ROWS 60u
#define vis_pan ((uint8_t *)(cv_px + 2u * 240u * PAN_ROWS))
_Static_assert(2u * PAN_W * PAN_H <= (CV_MAX - 2u * 240u * PAN_ROWS) * 2u, "the pictures fit behind the bands");
_Static_assert(2u * 240u * RT_ROWS <= CV_MAX, "a band of the road and its copy fit");
/* the band drawn: copied (once the one before has gone) and sent, y its first row */
static void vis_send(uint32_t y)
{
    uint32_t i, n = 120u * cv_h, *s = (uint32_t *)(void *)cv_px, *d = s + n;
    lcd_sync();
    for (i = 0; i < n; i++)
        d[i] = s[i];
    lcd_blit(0, y, 240, cv_h, (const uint16_t *)d);
}
#define VIS_N 2u
static uint8_t vis_used;                            /* ms the last picture took (vis_pace) */
static const char *const VIS_NAME[VIS_N] = {"NOD TILT LIGHT BARS", "ROUTE: KNOB 1"};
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
    uint8_t snare, cap[20];                         /* a snare or a clap, fading; the equaliser's peaks, 1/16 block */
    uint8_t flash[4], kick;                         /* frames since a note started (0 = none) / a kick, fading */
    uint32_t free_q8, last_ms;                      /* beats (1/256) when stopped */
} vs;
/* the spectrum's 32 bands: bins of the 512-point FFT at 22 050 Hz (43 Hz each), 40 Hz .. 10 kHz */
static const uint8_t VIS_EDGE[33] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 21, 25, 29, 35,
                                     41, 49, 58, 69, 82, 98, 116, 138, 164, 195, 232};

UI_SMALL static int vis_shown(void) { return vis_on && !ui.menu && cur_page()->scope == SC_TRK; }
UI_SMALL static void vis_open(void)
{
    vis_on = 1;
    vis_name_t = 120;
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
static void vis_poly(const int32_t *px, const int32_t *py, uint32_t n, uint16_t c)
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
        if (vis_kick_hit & 1u)
            vs.kick = 255;
        if (vis_kick_hit & 2u)
            vs.snare = 255;
        vis_kick_hit = 0;
    }
    fm1_irq_on();
    for (i = 0; i < 4u; i++) {
        int32_t v = trk_level(i) && !trk[i].p[P_MUTE] ? vis_lvl(pk[i]) : 0;   /* (as the TRACKS meters) */
        vs.lvl[i] = (int16_t)(v > vs.lvl[i] * 3 / 4 ? v : vs.lvl[i] * 3 / 4);   /* (up at once, down softly) */
        if ((hit >> i) & 1u) {
            vs.flash[i] = 8;
        } else if (vs.flash[i]) {
            vs.flash[i]--;
        }
    }
    vs.lvl[4] = (int16_t)vis_lvl(mpk);
    vs.kick = (uint8_t)(vs.kick > 20 ? vs.kick - 20 : 0);
    vs.snare = (uint8_t)(vs.snare > 24 ? vs.snare - 24 : 0);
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
    {                                               /* the spectrum: the blocks along the road, the panther's equaliser */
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

/* where the beat will be when the picture is seen: drawing a scene and sending it takes most of a tenth of a second, and
 * it then stays as long, so the head aims that much ahead (the time between two scenes, measured, and the panel's own) */
#define VIS_PANEL_MS 20u
static uint32_t vis_ahead;                              /* the beat aimed at, 1/256 */
UI_SMALL static void vis_aim(void)
{
    static uint32_t last, every = 90u;
    uint32_t dt = fm1_ms - last;
    last = fm1_ms;
    if (dt && dt < 250u)
        every = (every * 3u + dt + 2u) / 4u;
    vis_ahead = vis_beat_q8() + (every + VIS_PANEL_MS) * (uint32_t)song.g[G_BPM] * 256u / 60000u;
}
/* KNOB 1..4 with the panther, 0 .. 8: its nod, the lights' lean, their strength, the bars */
static uint8_t pan_kn[4] = {8, 4, 4, 4};
/* the nod: down on the beat, then up, a wait, and down again to land on the next one: 0 (looking at you) .. 32 (down) */
UI_SMALL static uint32_t vis_nod(void)
{
    static const uint8_t at[32] = {32, 32, 32, 32, 32, 32, 31, 30, 27, 24, 21, 17, 14, 11, 8, 6,
                                   4, 2, 1, 0, 0, 0, 0, 0, 0, 0, 1, 3, 7, 13, 20, 27};
    uint32_t q = vis_ahead & 255u, a = at[q >> 3], b = at[((q >> 3) + 1u) & 31u];
    return song.playing ? (a * (8u - (q & 7u)) + b * (q & 7u) + 4u) * pan_kn[0] >> 6 : 0u;
}
/* two colours mixed, k of 32; spread over 32 bits (g----r-b) one product does the three parts */
#define PAN_MIX(a, b, k) ((((a) * (32u - (k)) + (b) * (k)) >> 5) & 0x07E0F81Fu)
/* a row of a picture at v (1/256 rows), smoothed, into row[]; how much of it is there (0..32: colour 13 is nothing), into al[] */
static void pan_row(uint32_t *row, uint8_t *al, const uint8_t *pic, int32_t v, const uint32_t *pal32)
{
    const uint8_t *a, *b;
    uint32_t i, k = (uint32_t)(v & 255) >> 3;
    v >>= 8;
    a = pic + (uint32_t)clamp(v, 0, (int32_t)PAN_H - 1) * PAN_W, b = pic + (uint32_t)clamp(v + 1, 0, (int32_t)PAN_H - 1) * PAN_W;
    for (i = 0; i < PAN_W; i++) {
        uint32_t p = a[i], q = b[i];
        if (p == q) {
            row[i] = pal32[p & 15u], al[i] = p == 13u ? 0u : 32u;
            continue;
        }
        row[i] = p == q ? pal32[p & 15u] : PAN_MIX(pal32[p & 15u], pal32[q & 15u], k);
        al[i] = (uint8_t)((p == 13u ? 0u : 32u - k) + (q == 13u ? 0u : k));
    }
}
/* the four tracks as four stage lights hung from a bar above the panther, evenly spaced (1 2 3 4): each beam falls behind it,
 * the outer ones leaning in, as strong and as long as its track is loud; they turn with the beat, a note starting whitens them.
 * Here the bar, the lamps, and what each beam is for this band */
static struct { int32_t l, reach, lean, x0; uint32_t B; uint16_t dark[33]; } beam[4];
UI_SMALL static void vis_spots(void)
{
    int32_t t, y;
    cv_rect(0, 1, 240, 2, RGB(62, 58, 70));
    for (t = 0; t < 4; t++) {
        int32_t l = clamp(vs.lvl[t] * pan_kn[2] >> 2, 0, 1000), x0 = 30 + t * 60;
        int32_t lean = pan_kn[1] * 18 - 36 - t * 24 + (jg_sin(vis_beat_q8() + (uint32_t)t * 256u) * 16 >> 15);     /* (a sweep in four beats) */
        uint16_t c = jg_mix(TE_COL[t], VJ_WHITE, 16 + vs.flash[t] * 5);
        beam[t].l = l, beam[t].reach = 80 + l * 150 / 1000, beam[t].lean = lean, beam[t].x0 = x0;
        beam[t].B = (c | (uint32_t)c << 16) & 0x07E0F81Fu;
        for (y = 0; y < 33; y++)                    /* the beam on black, by its strength: most of it */
            beam[t].dark[y] = y > 31 ? swap16(c) : swap16(jg_fast(0, c, (uint32_t)y));
        for (y = 3 + cv_oy < 0 ? -cv_oy : 3; y < 19 && y + cv_oy < (int32_t)cv_h; y++) {      /* the lamp: its hook, its body lit from the left, its rim, the glass */
            int32_t h = y < 6 ? 1 : y < 17 ? 5 : 7, a = (x0 * 16 + 8 + lean * (y - 3) / 8) >> 4;     /* (it hangs from row 3) */
            cv_rect(a - h, y, 2 * h + 1, 1, y < 17 ? RGB(74, 70, 84) : jg_mix(TE_COL[t], VJ_WHITE, l * 170 / 1000));
            if (y >= 6 && y < 17)
                cv_rect(a - h, y, 2, 1, RGB(150, 146, 160));
        }
    }
}
/* the beams on row Y of the screen, but for its points h0 .. h1 - 1: the panther hides them */
static void vis_beams(int32_t Y, int32_t h0, int32_t h1)
{
    int32_t t, x, d = Y - 19;                       /* rows under the glass */
    for (t = 0; t < 4 && d >= 0; t++) {
        int32_t reach = beam[t].reach, l = beam[t].l, m = beam[t].x0 * 16 + 8 + beam[t].lean * (Y - 3) / 8, w = 112 + d * 10, k, fall, half, x1, q, a;     /* m: the middle, 1/16 points; w: half its width */
        uint32_t B = beam[t].B;
        uint16_t *p;
        if (d >= reach || l < 20)
            continue;
        k = 131072 / w, fall = (reach - d) * (136 + l * 120 / 1000) / reach;
        fall = fall * (fall + 50) >> 8;
        half = 65535 / k + 1;                       /* (from there to the middle it is full) */
        x = clamp((m - w) >> 4, 0, 239), x1 = clamp((m + w) >> 4, 0, 239);
        p = cv_px + (Y + cv_oy) * 240;
        for (; x <= x1; x++) {
            if (x == h0) {
                x = h1;
                if (x > x1)
                    break;
            }
            q = x * 16 + 8 - m, a = w - (q < 0 ? -q : q);
            a = (a >= half ? fall : (a * k >> 8) * fall >> 8) + ((x * 3 + Y * 5) & 7) - 4;      /* (soft sides; no steps in the fading) */
            if (a <= 3)
                continue;
            a = a < 252 ? (a + 4) >> 3 : 32;
            if (!p[x] || a > 31) {
                p[x] = beam[t].dark[a];
            } else {
                uint32_t A = swap16(p[x]);
                A = (A | A << 16) & 0x07E0F81Fu;
                A = (A + (((B - A) * (uint32_t)a) >> 5)) & 0x07E0F81Fu;
                p[x] = swap16((uint16_t)(A | A >> 16));
            }
        }
    }
}
/* the panther in sunglasses standing on the foot of the screen (the owner's animation): its body stays, its head slides over it
 * by nod / 32 of its 8 rows and turns, on the way, into the picture of the head down */
#define PAN_Q 147                                   /* its 1/256 points a point of the screen */
static void vis_panther(uint32_t nod, int lights)       /* lights: the beams behind it */
{
    static uint32_t body[PAN_W], up[PAN_W], down[PAN_W];
    static uint8_t ba[PAN_W], ua[PAN_W], da[PAN_W];     /* (their edges melt into the lights behind) */
    uint32_t pal32[16], i, y, k = nod > 12u ? (nod - 12u) * 32u / 20u : 0u;
    for (i = 0; i < 16u; i++)
        pal32[i] = i < 15u ? (PAN_PAL[i] | (uint32_t)PAN_PAL[i] << 16) & 0x07E0F81Fu : 0u;
    for (y = 0; y < cv_h; y++) {
        int32_t v = ((int32_t)y - cv_oy - 42) * PAN_Q, h = v - (int32_t)nod * 64, r = v >> 8, q = h >> 8, jaw, l, e, x;
        uint16_t *o = cv_px + y * 240u;
        int32_t full0 = 240, full1 = 240;           /* where it hides all behind it: full0 .. full1 - 1 */
        if (h < 0 || r >= (int32_t)PAN_H) {
            if (lights)
                vis_beams((int32_t)y - cv_oy, 240, 240);
            continue;
        }
        jaw = q < 62 ? 200 : q <= 92 ? PAN_JAW[q - 62] : -1;
        l = q < 82 && r >= 62 ? PAN_L[r - 62] : 0, e = q < 82 && r >= 62 ? PAN_R[r - 62] : 200;
        if (jaw < 200)
            pan_row(body, ba, vis_pan, v, pal32);
        if (jaw == 200 && !k) {                     /* (the head alone, as it is) */
            pan_row(body, ba, vis_pan, h, pal32);
        } else if (jaw >= 0) {
            pan_row(up, ua, vis_pan, h, pal32);
            if (k)
                pan_row(down, da, vis_pan + PAN_W * PAN_H, h + 8 * 256, pal32);
            for (x = 0; x < (int32_t)PAN_W; x++) {
                if (x >= l && x <= e && (x < 65 - jaw || x > 66 + jaw))
                    continue;
                {
                    body[x] = !k || up[x] == down[x] ? up[x] : PAN_MIX(up[x], down[x], k),
                    ba[x] = (uint8_t)(!k ? ua[x] : (ua[x] * (32u - k) + da[x] * k + 16u) >> 5);
                }
            }
        }
        if (vs.snare && q >= 35 && q < 52)          /* a snare lights the reflection the picture has on the glasses: its two
                                                     * stripes, from the top of each glass to its foot, over the eyes */
            for (i = 0; i < 2u; i++)
                for (x = 0; x < 20; x++) {          /* (x in the glass; it fades towards the frame, whose corners are round) */
                    int32_t d = x + q - 48, w = 19 - x + q - 38, e = x + 48 - q;
                    e = e < w ? e : w, e = e < x ? e : x, e = e < 19 - x ? e : 19 - x, e = e < 51 - q ? e : 51 - q, e = e < q - 35 ? e : q - 35;
                    if (d >= 0 && d < 11 && d != 7 && e > 0) {
                        uint32_t *o = body + x + (i ? 74 : 37);
                        *o = PAN_MIX(*o, 0x07E0F81Fu, vs.snare * (uint32_t)(e > 3 ? 25 : e * 6) / (d == 0 || d == 6 || d > 9 ? 512u : 256u));
                    }
                }
        if (ba[65] == 32u) {
            int32_t a = 65, b = 65;
            while (a > 0 && ba[a - 1] == 32u)
                a--;
            while (b < (int32_t)PAN_W - 1 && ba[b + 1] == 32u)
                b++;
            full0 = 9 + a * 256 / PAN_Q, full1 = 7 + b * 256 / PAN_Q;       /* (within a point of it) */
            if (full1 <= full0)
                full0 = full1 = 240;
        }
        if (lights)
            vis_beams((int32_t)y - cv_oy, full0, full1);
        for (i = 8; i < 232u; i++) {
            if ((int32_t)i == full0)
                for (; (int32_t)i < full1; i++) {   /* (nothing to see behind it) */
                    uint32_t u = (i - 8u) * PAN_Q + 32u, m = u >> 8, c = body[m] == body[m + 1u] ? body[m] : PAN_MIX(body[m], body[m + 1u], (u & 255u) >> 3);
                    o[i] = swap16((uint16_t)(c | c >> 16));
                }
            uint32_t u = (i - 8u) * PAN_Q + 32u, m = u >> 8, f = (u & 255u) >> 3, c, a = ba[m];
            if (a != ba[m + 1u])
                a = (a * (32u - f) + ba[m + 1u] * f) >> 5;
            if (!a)
                continue;                       /* (nothing here: the light behind it) */
            c = body[m] == body[m + 1u] ? body[m] : PAN_MIX(body[m], body[m + 1u], f);
            if (a < 32u) {
                uint32_t g = swap16(o[i]);
                g = (g | g << 16) & 0x07E0F81Fu;
                c += (g * (32u - a) >> 5) & 0x07E0F81Fu;
            }
            o[i] = swap16((uint16_t)(c | c >> 16));
        }
    }
}
/* the equaliser along the foot of the screen, in front of the panther, which melts into the dark behind it: 20 bars, low
 * notes at the left */
UI_SMALL static void vis_eq(void)
{
    int32_t i, y;
    for (y = 0; y < (int32_t)cv_h; y++)
        for (i = 0; i < 240 && y - cv_oy > 180; i++) {
            uint16_t *p = cv_px + y * 240 + i;
            if (swap16(*p) & 0xC618u)               /* (not the last of the lights: they would stop at a line) */
            {
                uint32_t c = swap16(*p), k = 256u - ((uint32_t)(y - cv_oy - 180) * 5u / 2u + ((uint32_t)(i * 3 + y * 5) & 7u));
                *p = swap16(jg_fast(0, (uint16_t)c, k >> 3));
            }
        }
    for (i = 0; i < 20; i++) {                      /* (what is under 40 dB down only leaves its foot) */
        int32_t h = clamp((vs.bar[i * 8 / 5] - 380) * pan_kn[3] / 248, 0, 10);
        if (!cv_oy)                                 /* (once a picture) its peak: up with it, then it falls slowly */
            vs.cap[i] = (uint8_t)(vs.cap[i] <= h * 16 + 19 ? h * 16 + 15 : vs.cap[i] - 4);
        for (y = 0; y <= 11; y++)
            if (y <= h || y == vs.cap[i] >> 4) {    /* its blocks and its peak, in negative: what is behind them, inverted */
                int32_t x, top = (y <= h ? 234 : 235) - y * 5 + cv_oy, n = y <= h ? 24 : 16;
                for (x = 0; x < n; x++)
                    if ((uint32_t)(top + x / 8) < cv_h)
                        cv_px[(top + x / 8) * 240 + 2 + i * 12 + x % 8] ^= 0xFFFFu;
            }
    }
}
/* the scene's name a second, or a message */
UI_SMALL static void vis_message(void)
{
    const char *m = ui.msg_t ? ui.msg : VIS_NAME[vis_style & 1u];
    char b[24];
    int game = (vis_style & 1u) && gm.on;
    if ((!ui.msg_t && !vis_name_t && !game) || cv_oy)
        return;
    if (game && !ui.msg_t) {                        /* the points, the best */
        fmt_int(b, gm.score);
        str_cpy(b + str_len(b), "  BEST ", 8);
        fmt_int(b + str_len(b), gm.best);
        m = gm.hit ? "CRASH!" : b;
    }
    cv_card(112 - text_w(&FONT_S, m) / 2, 6, text_w(&FONT_S, m) + 16, 18, 4, 0);
    cv_text(120 - text_w(&FONT_S, m) / 2, 7, &FONT_S, m, C_WHITE);
}
#include "vis_vm.c"
/* the scene, a band at a time */
UI_SMALL static void vis_scene(void)
{
    uint16_t ground = pal_bg;
    uint32_t road = vis_style & 1u, pass, h = road ? RT_ROWS : PAN_ROWS, n = 240u / h, nod = 0, i;
    int32_t lit = 0;
    if (vm_on()) {
        vm_scene();
        return;
    }
    if (pan_ok == 4u)
        pan_ok = 0;
    if (road) {
        pal_bg = pal_night;                         /* (the pages are on black, the road in the theme's night) */
        vj_colours(1);
        gm_step(vis_beat_q8());
        pan_ok = 0;                                 /* (its bands take the whole canvas) */
    } else {                                        /* the panther on plain black, as its picture; its nod on the beat */
        pal_bg = 0, vis_aim(), nod = vis_nod();
        if (!pan_ok)                                /* (unpacked once: they stay behind the bands until another screen is drawn) */
            pan_step(vis_pan, 0), pan_ok = 1;
        if (nod > 12u) {                            /* the head down, too; its eyes close one nod in four, on the bar's first beat */
            uint8_t *dn = vis_pan + PAN_W * PAN_H, want = (vis_ahead + 64u) >> 8 & 3u ? 3u : 2u;
            if (pan_ok != want) {
                pan_step(dn, 0), pan_step(dn, 1);
                if (want == 3u)
                    pan_step(dn, 2);
                pan_ok = want;
            }
        }
    }
    if (!road && song.playing)
        lit = 3 - (int32_t)(vis_ahead & 1023u) / 37;
    lcd_sync();
    cv_free = 1;
    for (pass = 0; pass < n; pass++) {
        cv_begin(240, h, C_BLACK);
        cv_oy = -(int32_t)(pass * h);
        if (road)
            vj_route();
        else
            vis_spots(), vis_panther(nod, 1), vis_eq();
        if (lit > 0)                                /* the bar's first beat: a light white flash */
            for (i = 0; i < 240u * h; i++)
                cv_px[i] = swap16(jg_fast(swap16(cv_px[i]), VJ_WHITE, (uint32_t)lit));
        vis_message();
        cv_oy = 0;
        vis_send(pass * h);
    }
    cv_free = 0;
    if (road)
        vj_colours(0);
    pal_bg = ground;
    if (vis_name_t)
        vis_name_t--;
}
/* ms from a picture to the next: what the eye sees as smooth is an even step, not the most pictures. used: how long this one
 * took. Two in a row too long: the next slower step; well under the faster one for ~1.5 s: back to it */
UI_SMALL static uint32_t vis_pace(uint32_t used)
{
    static const uint8_t MS[8] = {15, 20, 25, 33, 40, 50, 66, 100};
    static uint8_t at, late, calm;
    vis_used = (uint8_t)(used > 255u ? 255u : used);
    if (!vis_shown_last) {
        at = late = calm = 0;
        return look_calm(8) ? 40u : 15u;
    }
    late = used > MS[at] ? (uint8_t)(late + 1u) : 0u;
    calm = at > 1u && used + 2u <= MS[at - 1u] ? (uint8_t)(calm + 1u) : 0u;
    if (!at || (late > 1u && at < 7u))
        at++, late = calm = 0;
    else if (calm > 45u)
        at--, calm = 0;
    return look_calm(8) && !(vis_style & 1u) && at < 6u ? 66u : vm_on() && at < 3u ? 33u : MS[at];       /* (vis_vm.c: 30 pictures a second) */
}
/* three minutes without a touch nor a sound: the panther sleeps, its head down, its eyes shut, breathing; any key, button or
 * knob wakes the screen, a button or a knob no more than that (ui_input.c: its page was not to be seen) */
static uint8_t asleep;
UI_SMALL static int sleep_draw(void)
{
    static uint32_t was;                            /* 0: awake; else the nod drawn + 1 */
    uint32_t y, i, nod;
    if (song.playing || rec_wait || ft_on || ui.menu || ui.hold_kind || fm1_ms - ui_input_ms < 180000u || voices_busy()) {
        if (was) {
            was = 0, asleep = 0;
            ui_clear(0, 0, 240, 240);
            ui.force = 1;
        }
        return 0;
    }
    if (!was)
        pan_step(vis_pan, 0), pan_step(vis_pan + PAN_W * PAN_H, 0), pan_step(vis_pan + PAN_W * PAN_H, 1);
    nod = (uint32_t)(29 + (jg_sin(fm1_ms / 5u) * 3 >> 15));
    if (was == nod + 1u)
        return 1;
    was = nod + 1u, asleep = 1;
    lcd_sync();
    cv_free = 1;
    for (y = 0; y < 240u; y += PAN_ROWS) {
        cv_begin(240, PAN_ROWS, 0);
        cv_oy = -(int32_t)y;
        vis_panther(nod, 0);
        cv_oy = 0;
        for (i = 0; i < 240u * PAN_ROWS; i++)
            if (cv_px[i])
                cv_px[i] = swap16(jg_fast(0, swap16(cv_px[i]), 13));
        vis_send(y);
    }
    cv_free = 0;
    pan_ok = 0;
    return 1;
}
/* SELECT on the visualiser: the other scene */
UI_SMALL static void vis_select(void)
{
    vis_style ^= 1u;
    vm_state = 0;
    gm.on = 0, gm_fill();
    vis_name_t = 120;
    ui.force = 1;
    settings_later = 1;                             /* (kept with the settings, once stopped) */
}
/* the visualiser, as often as it can */
UI_SMALL static void vis_draw(void)
{
    if (vm_on() && vis_shown_last && fm1_ms - vm_ms < 30u)
        return;
    if (!vis_shown_last || ui.force) {
        vis_shown_last = 1;
        lcd_fill(0, 0, 240, 240, C_BLACK);
    }
    vis_update();
    vis_scene();
}
