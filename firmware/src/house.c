/* SPDX-License-Identifier: GPL-3.0-only */
/* PINK SLOOP: the groove it starts with (nothing saved yet, or SAVE > TOOLS > NEW on an empty project): house, 124 BPM,
 * swing 56 %, A minor, four bars: Am7 Fmaj7 Dm7 Em7. Kick on the four beats, clap on 2 and 4, open hat between the
 * beats; the bass keeps off the kick (and DUCK makes the rest breathe with it); piano off the beat, an organ answering */
#define HOUSE_BPM 124
/* the drums: a sound, its hits in the bar (step 1: bit 0), its dynamics, the bars (bit 0: the first) */
static const struct { uint8_t lane, lvl, bars; uint16_t at; } HOUSE_DR[] = {
    {0, LV_NORM, 15, 0x1111},                   /* kick: 1 2 3 4 */
    {3, LV_NORM, 15, 0x1010},                   /* clap: 2 and 4 */
    {5, LV_HARD, 15, 0x4444},                   /* open hat: the "and" of each beat */
    {4, LV_NORM, 15, 0x9999},                   /* closed hat: around it */
    {13, LV_SOFT, 15, 0xEEEE},                 /* shaker: the sixteenths */
    {7, LV_SOFT, 5, 0x0488}, {7, LV_SOFT, 10, 0x2408},   /* rim: 3 against 4 */
    {14, LV_SOFT, 10, 0xC480},                  /* conga, every other bar */
    {2, LV_GHOST, 8, 0xA000}, {0, LV_NORM, 8, 0x8000},   /* the turn round, at the end */
};
/* the bass, per bar: the root; hits: the root, its octave, its fifth */
static const uint8_t HOUSE_ROOT[4] = {33, 29, 38, 40};
static const uint16_t HOUSE_BS[3] = {0x0444, 0x0808, 0x4000};
/* the chords (they sound an octave up), each moving as little as it can to the next, and their rhythm (odd bars, even bars) */
static const uint8_t HOUSE_CH[4][4] = {{55, 57, 60, 64}, {53, 57, 60, 64}, {53, 57, 60, 62}, {52, 55, 59, 62}};
static const uint16_t HOUSE_CR[2] = {0x2449, 0x4848};
/* the organ (it sounds an octave up): step, note */
static const uint8_t HOUSE_LD[][2] = {{2, 64}, {5, 60}, {8, 62}, {11, 57}, {23, 57}, {26, 60}, {34, 65}, {37, 62},
                                      {40, 60}, {43, 57}, {55, 59}, {58, 62}, {61, 64}};
/* a sound by its name */
UI_SMALL static void house_sound(track_t *t, uint32_t e, const char *name)
{
    uint32_t i, k;
    set_engine_of(t, e);
    for (i = 0; i < ENGINES[e]->npresets; i++) {
        const char *n = ENGINES[e]->presets[i].name;
        for (k = 0; n[k] && n[k] == name[k]; k++)
            ;
        if (n[k] == name[k])
            apply_preset_to(t, i);
    }
}
UI_SMALL static void house_note(track_t *t, uint32_t at, const uint8_t *note, uint32_t n, uint32_t lvl)
{
    step_t *s = &t->step[at % NSTEP];
    uint32_t k;
    for (k = 0; k < n; k++)
        s->note[k] = note[k], s->lvl |= (uint8_t)(lvl << 2u * k);
    s->n = (uint8_t)n, s->time = ST_NOTE;
}
UI_SMALL static void house_start(void)
{
    /* bass, piano, organ, drums: LEVEL, GATE, PAN, REVERB, DELAY */
    static const int8_t MIX[NTRK][5] = {{104, 62, 0, 0, 0}, {92, 50, -8, 30, 14}, {118, 46, 14, 34, 40}, {104, 64, 0, 0, 0}};
    uint32_t i, b, k;
    house_sound(&trk[0], 0, "FUNK BASS");
    house_sound(&trk[1], 1, "M1 PIANO");
    house_sound(&trk[2], 7, "HOUSE ORGN");
    fm1_irq_off();
    for (i = 0; i < NTRK; i++) {
        track_t *t = &trk[i];
        steps_clear(t);
        t->p[P_SLEN] = 64;
        t->p[P_LEVEL] = MIX[i][0], t->p[P_SGATE] = MIX[i][1], t->p[P_PAN] = MIX[i][2];
        if (i < NPART)
            t->p[P_REV] = MIX[i][3], t->p[P_DLY] = MIX[i][4], t->p[P_ROOT] = 9, t->p[P_SCALE] = 2;   /* A, MIN */
    }
    TDRUM->p[P_E0] = DRUM_SAMPLED + 1;                   /* the 909 */
    song.g[G_BPM] = HOUSE_BPM, song.g[G_SWING] = 24;     /* (50 % + 24 / 4) */
    song.g[G_DUCK] = 60, song.g[G_DTIME] = 6, song.g[G_DFDBK] = 44;   /* the delay: 1/8 dotted */
    for (i = 0; i < NSTEP; i++) {
        uint32_t bar = i / 16u, bit = 1u << (i & 15u);
        for (k = 0; k < sizeof HOUSE_DR / sizeof HOUSE_DR[0]; k++)
            if ((HOUSE_DR[k].at & bit) && (HOUSE_DR[k].bars >> bar & 1u)) {
                b = HOUSE_DR[k].lane;
                TDRUM->dstep[i].on[b / 8u] |= (uint8_t)(1u << (b & 7u));
                TDRUM->dstep[i].lvl[b / 4u] |= (uint8_t)(HOUSE_DR[k].lvl << 2u * (b & 3u));
            }
        for (k = 0; k < 3u; k++)
            if (HOUSE_BS[k] & bit) {
                uint8_t n = (uint8_t)(HOUSE_ROOT[bar] + (k == 1u ? 12 : k == 2u ? 7 : 0));
                house_note(&trk[0], i, &n, 1, k ? LV_SOFT : LV_NORM);
            }
        if (HOUSE_CR[bar & 1u] & bit)
            house_note(&trk[1], i, HOUSE_CH[bar], 4, i & 3u ? LV_NORM : LV_SOFT);
    }
    for (k = 0; k < sizeof HOUSE_LD / sizeof HOUSE_LD[0]; k++)
        house_note(&trk[2], HOUSE_LD[k][0], &HOUSE_LD[k][1], 1, k & 1u ? LV_NORM : LV_HARD);
    fm1_irq_on();
}
