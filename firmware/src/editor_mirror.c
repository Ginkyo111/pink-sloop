/* SPDX-License-Identifier: GPL-3.0-only */
/* Pink Sloop: the app's live picture of this FM-1 (mirror.c: the screen; here: its lights, keys and knobs) and the
 * sound that goes to the phone alone. Included by editor.c. Command 78, MIRROR: 0 stop, 1 on (again within 3 s: it
 * stays on), 2 on from the start (everything is sent again), 5 and 6: keys and knobs from afar, 4 on without the screen (what the phone's volume
 * needs), 3 + 1 / 0 the FM-1's own output silent while its USB audio is taken. */
#define ED_MIRROR 78u
#ifndef FELUCCA_BUILD
#define FELUCCA_BUILD 0u                                    /* the build's number (tools/build.py) */
#endif
static uint32_t mr_sig;
UI_SMALL static void ed_mirror(const uint8_t *a)
{
    uint32_t op = a[0], v = a[1], i;
    if (op == 6u) {                                         /* a knob turned from afar: its role, 64 + the steps */
        if (v < 7u)
            fm1_enc_add(panel.enc[v], ((int32_t)a[2] - 64) * panel.dir[v]);
        return;
    }
    if (op == 5u) {                                         /* the keys held from afar, a column each; let go with the picture */
        for (i = 0; i < FM1_NCOL && mr_on == 1u; i++)
            fm1_far[i] = a[1u + i];
        return;
    }
    if (op == 3u) {
        usb_quiet = (uint8_t)v;
        return;
    }
    if (op == 4u ? !mr_on : op == 2u || (op && mr_on != 1u)) {   /* from the start: 2 always, the others if it was not so */
        memset(mr_h, 0, sizeof mr_h);
        memset(mr_tab, 0, sizeof mr_tab);
        mr_prev = 0, mr_seq = 0, mr_sig = 0;
        ui.force = op != 4u;
    }
    mr_on = op == 4u ? 2u : op != 0u;
    mr_ms = fm1_ms;
}
UI_SMALL static __attribute__((noinline)) void mr_put(const void *p, uint32_t n)
{
    const uint8_t *b = p;
    while (n--)
        mr_b(*b++ & 127u);
}
/* once a screen drawn. Message 80: the lights as the scan has them (fm1_input.h: lit, glow, backlight, soft: 11 columns
 * each), the panel's 14 button numbers, the seven knobs' steps so far, MASTER, buttons and keys down (4 x 7 bits each),
 * menu LIGHTS, the battery (127: not known) */
UI_SMALL static void mr_tick(uint32_t master)
{
    uint32_t i, k = 0, d[2];
    if (fm1_ms - mr_ms > 3000u || !usb.config)
        mr_on = 0;
    if (mr_on != 1u)
        for (i = 0; i < FM1_NCOL; i++)
            fm1_far[i] = 0;
    mr_hold = mr_p - mr_r > MR_HOLD;
    if (!mr_on || MRQ - (mr_p - mr_r) < 128u)
        return;
    if (mr_on == 1u && !(++mr_again & 7u)) {
        if (mr_wait < 40u)
            mr_wait += 16u;
        for (i = 0; i < 240u; i++) {
            if (mr_e[i] && !vis_shown_last)             /* a piece not sent, and not drawn since: all once more */
                ui.force = 1;
            mr_e[i] = mr_d[i];
        }
    }
    mr_open(80);
    mr_put(fm1_led, FM1_NCOL), mr_put(fm1_led_dim, FM1_NCOL), mr_put(fm1_led_bg, FM1_NCOL), mr_put(fm1_led_soft, FM1_NCOL);
    mr_put(panel.btn, 14), mr_put(mr_enc, 7), mr_b(master);
    d[0] = fm1_in.buttons, d[1] = fm1_in.notes;
    for (i = 0; i < 8u; i++)
        mr_b(d[i >> 2] >> 7u * (i & 3u) & 127u);
    mr_b(lights_lvl);
    mr_b((uint32_t)batt_pct() & 127u);
    for (i = mr_n; i != mr_p; i++)
        k = (k ^ mr_q[i % MRQ]) * 16777619u;
    if (k == mr_sig)
        mr_p = mr_n;                          /* nothing new: not sent */
    else
        mr_sig = k, mr_close();
}
