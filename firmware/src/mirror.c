/* SPDX-License-Identifier: GPL-3.0-only */
/* The screen, sent as it is drawn (the app's live picture of this FM-1; web/EDITOR_PROTOCOL.md "Mirror"). lcd.c gives
 * every rectangle it draws; what is there already is not sent again (a hash a 30-pixel piece), the rest goes packed into
 * a ring of whole SysEx messages, which ep1_tx (usb.c) empties when nothing else is to go. Off until the app asks.
 *   F0 7D 46 4C 4F seq runs.. F7   a run: y, x, n (7 bits each), their 8th bits | 8 "as the row above" | 16 "x and n in points of 2 x 2", then its pixels:
 *   0..63 a colour of the table; 64..111 the last colour, 1..48 times; 112..115 + 2 bytes a new colour (into the table
 *   at mr_at); 116, 117 + 1 byte the last colour, up to 255 times. Colours as the panel gets them (bytes swapped) */
#ifndef MRQ
#define MRQ 4096u
#endif
#define MR_ROOM 800u                                    /* a row at its worst: 8 runs, 240 new colours */
static uint8_t mr_q[MRQ] __attribute__((section(".pool")));
static uint16_t mr_h[240][8] __attribute__((section(".lowram")));
static uint8_t mr_t[240] __attribute__((section(".pool")));    /* when a row went last (8 ms) */
static uint16_t mr_tab[64], mr_prev;
static volatile uint32_t mr_w, mr_r;                    /* published by the main loop; read by the USB poll */
static uint32_t mr_p, mr_ms, mr_n;                      /* written so far; ..; the open message's start (mr_p: none is) */
static uint8_t mr_enc[8];                               /* the knobs' steps so far (panel.c panel_enc) */
static uint8_t mr_on, mr_in, mr_seq, mr_miss, mr_from, mr_held;
#define mr_at(c) (((c) ^ (c) >> 5 ^ (c) >> 10) & 63u)

static __attribute__((noinline)) void mr_b(uint32_t v) { mr_q[mr_p++ % MRQ] = (uint8_t)v; }
UI_SMALL static void mr_open(uint32_t cmd)
{
    mr_b(0xF0), mr_b(0x7D), mr_b(0x46), mr_b(0x4C), mr_b(cmd);
}
UI_SMALL static void mr_close(void)
{
    mr_b(0xF7);
    __asm__ volatile("" ::: "memory");
    mr_w = mr_n = mr_p;
}
UI_SMALL static void mr_run(uint32_t y, uint32_t x, const uint16_t *p, uint32_t n, uint32_t same)
{
    uint32_t i = 0, c, r;
    if (mr_n == mr_p)
        mr_open(79), mr_b(mr_seq++ & 127u);
    mr_b(y & 127u), mr_b(x & 127u), mr_b(n & 127u), mr_b(y >> 7 | x >> 7 << 1 | n >> 7 << 2 | same << 3);
    while (!(same & 1u) && i < n) {
        c = p[i];
        if (c == mr_prev) {
            for (r = 1; i + r < n && p[i + r] == c; r++)
                ;
            i += r;
            if (r > 48u)
                mr_b(116u + (r >> 7)), mr_b(r & 127u);
            else
                mr_b(63u + r);
            continue;
        }
        i++;
        mr_prev = (uint16_t)c;
        r = mr_at(c);
        if (mr_tab[r] == c)
            mr_b(r);
        else
            mr_tab[r] = (uint16_t)c, mr_b(112u | c >> 14), mr_b(c >> 7 & 127u), mr_b(c & 127u);
    }
    if (mr_p - mr_n > 400u)
        mr_close();
}
/* a rectangle as lcd_blit draws it, its rows step points apart. The instrument never waits for the picture: a row that moves
 * all the time goes about 15 times a second, which leaves room for the others; what found none goes with a later drawing
 * (mr_tick asks for one). The visualiser (cv_free) is drawn anew every time: it goes on from the row where this one stopped */
static void mr_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *px, uint32_t step)
{
    static uint16_t half[120];
    uint32_t j, i, e, k, q, b, a, la = 0, lb = 0, ly = 0, now = fm1_ms >> 3;
    if (!mr_on)
        return;
    if (!cv_free)
        mr_from = 0;
    for (j = 0; j < h; j++, px += step, y++) {
        uint32_t sent = 0, held = !cv_free && (uint8_t)(now - mr_t[y]) < 8u;
        const uint16_t *p = px;
        if ((mr_from && mr_from != y + 1u) || (cv_free && (y & 1u)))
            continue;
        mr_from = 0;
        if (MRQ - (mr_p - mr_r) < MR_ROOM) {
            mr_miss = 2;
            if (cv_free) {
                mr_from = (uint8_t)(y + 1u);
                break;
            }
            held = 1;
        }
        if (cv_free) {                                  /* every other point of every other row, in fewer colours */
            for (i = 0; i < 120u; i++)
                half[i] = px[2u * i] & 0x9EF7u;
            p = half, w = 120;
            memset(&mr_h[y][4], 0, 12u * sizeof mr_h[0][0]);    /* (what whole points had left here is gone) */
        }
        for (i = b = 0, a = w; i < w; i = e) {
            uint32_t fresh;
            q = (x + i) / 30u;
            e = (q + 1u) * 30u - x;
            if (e > w)
                e = w;
            for (k = 0x811C9DC5u ^ i << 8 ^ e; i < e; i++)
                k = (k ^ p[i]) * 16777619u;
            k = k >> 16 | 1u;                           /* (never 0: nothing known) */
            fresh = mr_h[y][q] != k;
            if (fresh && held) {
                mr_miss |= 1u, mr_held = (uint8_t)now;
                break;
            }
            mr_h[y][q] = (uint16_t)k;
            if (fresh) {
                if (a == w)
                    a = q * 30u > x ? q * 30u - x : 0u;
                b = e;
            }
            if (a < w && (!fresh || e == w)) {
                k = a;
                if (j && !cv_free && ly == y && la == a && lb == b)
                    while (k < b && px[k] == (px - step)[k])
                        k++;
                mr_run(y, x + a, p + a, b - a, (k == b) | (cv_free ? 2u : 0u));
                la = a, lb = b, ly = y + 1u;
                a = w, sent = 1;
            }
        }
        if (sent)
            mr_t[y] = (uint8_t)now;
    }
    if (mr_n != mr_p)
        mr_close();
}
UI_SMALL static __attribute__((noinline)) uint32_t mr_fill(uint8_t *t, uint32_t n)         /* USB-MIDI packets from the ring, up to a message's end */
{
    while (mr_r != mr_w && n < 64u) {
        uint32_t k = 0, r = mr_r;
        t[n + 2u] = t[n + 3u] = 0;
        mr_in = 1;
        while (k < 3u && mr_in) {
            uint8_t v = mr_q[r++ % MRQ];
            t[n + ++k] = v;
            mr_in = v != 0xF7u;
        }
        t[n] = (uint8_t)(mr_in ? 4u : 4u + k);
        n += 4u;
        mr_r = r;
        if (!mr_in)
            break;
    }
    return n;
}
