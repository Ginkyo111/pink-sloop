/* SPDX-License-Identifier: GPL-3.0-only */
/* The screen, sent as it is drawn (the app's live picture of this FM-1; web/EDITOR_PROTOCOL.md "Mirror"). lcd.c gives
 * every rectangle it draws; what is there already is not sent again (a hash a 30-pixel piece), the rest goes packed into
 * a ring of whole SysEx messages, which ep1_tx (usb.c) empties when nothing else is to go. Off until the app asks.
 *   F0 7D 46 4C 4F seq runs.. F7   a run: y, x, n (7 bits each), their 8th bits | 16 "x and n in points of 2 x 2", then its pixels:
 *   0..63 a colour of the table; 64..71 the last colour, 1..8 times; 112..115 + 2 bytes a new colour (into the table
 *   at mr_at); 116, 117 + 1 byte the last colour, up to 255 times; 120..127 as in the row above, 1..8 times;
 *   118, 119 + 1 byte the same, up to 255 times. Colours as the panel gets them (bytes swapped) */
#ifndef MRQ
#define MRQ 4096u
#endif
#ifndef MR_HOLD
#define MR_HOLD 600u
#endif
#define MR_ROOM 800u                                    /* a row at its worst: 8 runs, 240 new colours */
static uint8_t mr_q[MRQ] __attribute__((section(".pool")));
static uint16_t mr_h[240][8] __attribute__((section(".lowram")));
static uint8_t mr_t[240] __attribute__((section(".pool")));    /* when a row went last (8 ms) */
static uint8_t mr_d[240] __attribute__((section(".pool")));    /* its pieces not sent as they are now, a bit each */
static uint8_t mr_e[240] __attribute__((section(".pool")));    /* those not even drawn since mr_tick looked: they go first */
static uint16_t mr_tab[64], mr_prev;
static volatile uint32_t mr_w, mr_r;                    /* published by the main loop; read by the USB poll */
static uint32_t mr_p, mr_ms, mr_n;                      /* written so far; ..; the open message's start (mr_p: none is) */
static uint8_t mr_enc[8];                               /* the knobs' steps so far (panel.c panel_enc) */
static uint8_t mr_on, mr_in, mr_seq, mr_from, mr_wait, mr_again, mr_hold;
#ifndef MR_WAIT
#define MR_WAIT() fm1_wdt_feed()
#endif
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
/* up: the row above as it was given (the app has it), or 0 */
UI_SMALL static void mr_run(uint32_t y, uint32_t x, const uint16_t *p, uint32_t n, const uint16_t *up)
{
    uint32_t i = 0, c, r, u;
    if (mr_n == mr_p)
        mr_open(79), mr_b(mr_seq++ & 127u);
    mr_b(y & 127u), mr_b(x & 127u), mr_b(n & 127u), mr_b(y >> 7 | x >> 7 << 1 | n >> 7 << 2 | (uint32_t)cv_free << 4);
    while (i < n) {
        for (r = 0; i + r < n && p[i + r] == mr_prev; r++)
            ;
        for (u = 0; up && i + u < n && p[i + u] == up[i + u]; u++)
            ;
        c = 116u;
        if (u > r)
            r = u, c = 118u;
        if (r) {
            i += r;
            if (r > 8u)
                mr_b(c + (r >> 7)), mr_b(r & 127u);
            else
                mr_b((c == 116u ? 63u : 119u) + r);
            mr_prev = p[i - 1u];
            continue;
        }
        c = p[i++];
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
/* a rectangle as lcd_blit draws it, its rows step points apart. While much waits to go (mr_tick), a row that went less than 64 ms ago is
 * held back (its pieces marked in mr_d): it is one that moves all the time, and the others go first. A new page finds the ring too
 * small: the drawing waits for it, 40 ms at most and an eighth of the time (mr_tick). What did not go all the same is drawn again
 * (mr_tick). The visualiser (cv_free) never waits: it is drawn anew every time, and goes on from the row where this one stopped */
static void mr_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *px, uint32_t step)
{
    static uint16_t half[2][120];                       /* the visualiser's row and the one above */
    uint32_t i, c, e, k, q, b, a, above, now = fm1_ms >> 3;
    if (mr_on != 1u)                                    /* (2: the lights and knobs alone) */
        return;
    if (!cv_free)
        mr_from = 0;
    for (above = 0; h--; px += step, y++) {
        const uint16_t *p = px;
        uint32_t late, held;
        if ((mr_from && mr_from != y + 1u) || (cv_free && (y & 1u)))
            continue;
        mr_from = 0;
        if (cv_free) {                                  /* every other point of every other row, in fewer colours */
            if (MRQ - (mr_p - mr_r) < MR_ROOM) {
                mr_from = (uint8_t)(y + 1u);
                break;
            }
            for (i = 0; i < 120u; i++)
                half[y >> 1 & 1u][i] = px[2u * i] & 0x9EF7u;
            p = half[y >> 1 & 1u], w = 120;
            memset(&mr_h[y][4], 0, 12u * sizeof mr_h[0][0]);    /* (what whole points had left here is gone) */
        }
        held = mr_hold && (uint8_t)(now - mr_t[y]) < 8u;
        for (c = b = 0, a = w; c < w; c = e) {          /* its pieces: from c to e */
            q = (x + c) / 30u;
            e = (q + 1u) * 30u - x;
            if (e > w)
                e = w;
            for (k = 0x811C9DC5u ^ c << 8 ^ e ^ (uint32_t)cv_free << 16, i = c; i < e; i++)
                k = (k ^ (p[i] & 0x9EF7u)) * 16777619u;     /* (the last bit of a colour alone is no change: a slow glow) */
            k = k >> 16 | 1u;                           /* (never 0: nothing known) */
            i = 1u << q;
            late = mr_e[y] & i;
            mr_d[y] &= (uint8_t)~i, mr_e[y] &= (uint8_t)~i;
            if (mr_h[y][q] == k)
                continue;
            for (late = held && !late; !late && MRQ - (mr_p - mr_r) < MR_ROOM;) {
                if (mr_n != mr_p)
                    mr_close();
                if (!mr_wait) {
                    late = 1;
                    break;
                }
                mr_wait--;
                for (i = fm1_ms; fm1_ms == i;)
                    MR_WAIT();
            }
            if (late) {
                mr_d[y] |= (uint8_t)(1u << q);
                continue;
            }
            mr_h[y][q] = (uint16_t)k;
            if (a == w)
                a = c;
            b = e;
        }
        if (b) {
            mr_run(y, x + a, p + a, b - a, !above ? 0 : cv_free ? half[~y >> 1 & 1u] + a : mr_d[y - 1u] ? 0 : p + a - step);
            mr_t[y] = (uint8_t)now;
        }
        above = 1;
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
