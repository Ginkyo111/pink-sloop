/* SPDX-License-Identifier: GPL-3.0-only */
/* PINK SLOOP: the grooves it comes with, four bars each: trap, house, boom bap, drum and bass (sections A to D, those
 * never used: project.c groove_sections) and techno; the house one plays at the first power-on. SAVE > TOOLS > NEW on an
 * empty project gives them one after the other */
/* what a track plays, 5 bytes a row: R(track, level, ratchet, bars (bit 0: the first), length, note, steps (bit 0: the
 * first of the bar)). Drums: the note is the sound; below 24, on the others: a chord of GV_CH */
#define R(t, l, r, bars, len, note, at) \
    (uint8_t)((t) | (l) << 2 | ((r) - 1) << 4), (uint8_t)((bars) | ((len) - 1) << 4), note, (uint8_t)((at) & 255), (uint8_t)((at) >> 8)
enum { GB, GK, GL, GD };                         /* bass, keys, lead, drums */
#define N LV_NORM
#define G LV_GHOST
#define S LV_SOFT
#define H LV_HARD
/* the chords, each moving as little as it can to the next (0 ends one of three notes) */
static const uint8_t GV_CH[][4] = {
    {55, 57, 60, 64}, {53, 57, 60, 64}, {53, 57, 60, 62}, {52, 55, 59, 62},   /* house: Am7 Fmaj7 Dm7 Em7 */
    {55, 60, 63, 0}, {56, 60, 63, 0}, {55, 59, 62, 0},                        /* trap: Cm Ab G */
    {53, 57, 60, 64}, {53, 57, 58, 62}, {55, 58, 61, 64},                     /* boom bap: Dm9 Gm9 A7b9 */
    {58, 62, 65, 69}, {58, 62, 63, 67}, {57, 60, 65, 67},                     /* drum and bass: Gm9 Ebmaj7 Fadd9 */
};
static const uint8_t GV_TRAP[] = {
    /* half time: the clap on 3; the hats roll */
    R(GD, H, 1, 5, 1, 0, 0x0401), R(GD, H, 1, 10, 1, 0, 0x0481), R(GD, N, 1, 8, 1, 0, 0x2000),
    R(GD, N, 1, 15, 1, 3, 0x0100), R(GD, S, 1, 15, 1, 2, 0x0100), R(GD, G, 1, 10, 1, 7, 0x4008),
    R(GD, N, 1, 15, 1, 4, 0x1555), R(GD, S, 2, 5, 1, 4, 0x4000), R(GD, S, 3, 2, 1, 4, 0x4000), R(GD, S, 4, 8, 1, 4, 0x4000),
    R(GD, S, 1, 10, 1, 4, 0x0808), R(GD, S, 3, 4, 1, 4, 0x0040), R(GD, S, 1, 2, 1, 5, 0x8000),
    /* the 808 with the kick */
    R(GB, N, 1, 3, 6, 36, 0x0001), R(GB, N, 1, 1, 4, 36, 0x0400), R(GB, S, 1, 1, 2, 39, 0x4000),
    R(GB, N, 1, 2, 3, 36, 0x0080), R(GB, N, 1, 2, 5, 34, 0x0400),
    R(GB, N, 1, 4, 8, 32, 0x0001), R(GB, N, 1, 4, 6, 32, 0x0400),
    R(GB, N, 1, 8, 6, 31, 0x0001), R(GB, N, 1, 8, 3, 31, 0x0480), R(GB, N, 1, 8, 3, 35, 0x2000),
    /* the bell, C minor with its B natural */
    R(GK, N, 1, 3, 1, 79, 0x0001), R(GK, S, 1, 3, 1, 75, 0x4008), R(GK, N, 1, 3, 1, 74, 0x0040), R(GK, N, 1, 3, 1, 72, 0x0100),
    R(GK, S, 1, 1, 1, 74, 0x0800), R(GK, S, 1, 2, 1, 67, 0x0800),
    R(GK, N, 1, 4, 1, 80, 0x0001), R(GK, S, 1, 4, 1, 75, 0x0808), R(GK, N, 1, 4, 1, 72, 0x0140), R(GK, S, 1, 4, 1, 74, 0x4000),
    R(GK, N, 1, 8, 1, 74, 0x0101), R(GK, S, 1, 8, 1, 71, 0x0808), R(GK, N, 1, 8, 1, 67, 0x4040),
    /* the strings, far behind */
    R(GL, S, 1, 3, 16, 4, 1), R(GL, S, 1, 4, 16, 5, 1), R(GL, S, 1, 8, 16, 6, 1),
};
static const uint8_t GV_HOUSE[] = {
    /* kick on the four beats, clap on 2 and 4, open hat between the beats, 3 against 4 on the rim, a turn round */
    R(GD, N, 1, 15, 1, 0, 0x1111), R(GD, N, 1, 15, 1, 3, 0x1010), R(GD, H, 1, 15, 1, 5, 0x4444), R(GD, N, 1, 15, 1, 4, 0x9999),
    R(GD, S, 1, 15, 1, 13, 0xEEEE), R(GD, S, 1, 5, 1, 7, 0x0488), R(GD, S, 1, 10, 1, 7, 0x2408), R(GD, S, 1, 10, 1, 14, 0xC480),
    R(GD, G, 1, 8, 1, 2, 0xA000), R(GD, N, 1, 8, 1, 0, 0x8000),
    /* the bass keeps off the kick: the root, its octave, its fifth */
    R(GB, N, 1, 1, 1, 33, 0x0444), R(GB, S, 1, 1, 1, 45, 0x0808), R(GB, S, 1, 1, 1, 40, 0x4000),
    R(GB, N, 1, 2, 1, 29, 0x0444), R(GB, S, 1, 2, 1, 41, 0x0808), R(GB, S, 1, 2, 1, 36, 0x4000),
    R(GB, N, 1, 4, 1, 38, 0x0444), R(GB, S, 1, 4, 1, 50, 0x0808), R(GB, S, 1, 4, 1, 45, 0x4000),
    R(GB, N, 1, 8, 1, 40, 0x0444), R(GB, S, 1, 8, 1, 52, 0x0808), R(GB, S, 1, 8, 1, 47, 0x4000),
    /* the piano off the beat (soft on it) */
    R(GK, N, 1, 1, 1, 0, 0x2448), R(GK, S, 1, 1, 1, 0, 0x0001), R(GK, N, 1, 2, 1, 1, 0x4848),
    R(GK, N, 1, 4, 1, 2, 0x2448), R(GK, S, 1, 4, 1, 2, 0x0001), R(GK, N, 1, 8, 1, 3, 0x4848),
    /* the organ answers */
    R(GL, H, 1, 1, 1, 64, 0x0004), R(GL, N, 1, 1, 1, 60, 0x0020), R(GL, H, 1, 1, 1, 62, 0x0100), R(GL, N, 1, 5, 1, 57, 0x0800),
    R(GL, H, 1, 2, 1, 57, 0x0080), R(GL, N, 1, 2, 1, 60, 0x0400), R(GL, H, 1, 4, 1, 65, 0x0004), R(GL, N, 1, 4, 1, 62, 0x0020),
    R(GL, H, 1, 4, 1, 60, 0x0100), R(GL, H, 1, 8, 1, 59, 0x0080), R(GL, N, 1, 8, 1, 62, 0x0400),
    R(GL, H, 1, 8, 1, 64, 0x2000),
};
static const uint8_t GV_BAP[] = {
    /* snare on 2 and 4, ghosts around it, the kick late in the bar */
    R(GD, H, 1, 15, 1, 0, 0x0401), R(GD, N, 1, 5, 1, 0, 0x0080), R(GD, N, 1, 10, 1, 0, 0x0208), R(GD, H, 1, 15, 1, 2, 0x1010),
    R(GD, G, 1, 5, 1, 2, 0x0200), R(GD, G, 1, 10, 1, 2, 0x8080), R(GD, N, 1, 15, 1, 4, 0x1111), R(GD, S, 1, 15, 1, 4, 0x0444),
    R(GD, S, 1, 5, 1, 4, 0x4000), R(GD, S, 1, 10, 1, 5, 0x4000), R(GD, G, 1, 8, 1, 7, 0x0820),
    /* the double bass walks with the kick (the sample sounds two octaves down) */
    R(GB, N, 1, 3, 3, 62, 0x0001), R(GB, S, 1, 3, 2, 62, 0x0080), R(GB, N, 1, 1, 3, 65, 0x0400), R(GB, S, 1, 1, 2, 60, 0x4000),
    R(GB, N, 1, 2, 3, 69, 0x0400), R(GB, S, 1, 2, 2, 65, 0x4000), R(GB, N, 1, 4, 3, 67, 0x0001), R(GB, S, 1, 4, 2, 67, 0x0080),
    R(GB, N, 1, 4, 3, 62, 0x0400), R(GB, S, 1, 4, 2, 58, 0x4000), R(GB, N, 1, 8, 3, 57, 0x0001), R(GB, S, 1, 8, 2, 64, 0x0080),
    R(GB, N, 1, 8, 3, 69, 0x0400), R(GB, S, 1, 8, 2, 61, 0x4000),
    /* dusty keys */
    R(GK, N, 1, 3, 5, 7, 0x0001), R(GK, S, 1, 3, 3, 7, 0x0400), R(GK, N, 1, 4, 5, 8, 0x0001), R(GK, S, 1, 4, 3, 8, 0x0400),
    R(GK, N, 1, 8, 5, 9, 0x0001), R(GK, S, 1, 8, 3, 9, 0x0400),
    /* a flute, a line and its answer */
    R(GL, N, 1, 1, 2, 74, 0x0004), R(GL, S, 1, 1, 2, 72, 0x0010), R(GL, N, 1, 1, 4, 69, 0x0040), R(GL, S, 1, 2, 2, 65, 0x0100),
    R(GL, S, 1, 2, 2, 67, 0x0400), R(GL, N, 1, 2, 4, 69, 0x1000), R(GL, N, 1, 4, 2, 70, 0x0004), R(GL, S, 1, 4, 2, 69, 0x0010),
    R(GL, N, 1, 4, 4, 67, 0x0040), R(GL, N, 1, 4, 4, 74, 0x0400), R(GL, N, 1, 8, 4, 73, 0x0010), R(GL, S, 1, 8, 4, 69, 0x0100),
    R(GL, S, 1, 8, 4, 64, 0x1000),
};
static const uint8_t GV_DNB[] = {
    /* the two step: kick 1 and the "and" of 3, snare 2 and 4, ghosts running between them, a fill */
    R(GD, H, 1, 15, 1, 0, 0x0401), R(GD, H, 1, 15, 1, 2, 0x1010), R(GD, G, 1, 15, 1, 2, 0x0280), R(GD, G, 1, 10, 1, 2, 0x8008),
    R(GD, N, 1, 15, 1, 4, 0x5555), R(GD, G, 1, 15, 1, 4, 0xAAAA), R(GD, S, 1, 10, 1, 5, 0x0040), R(GD, S, 1, 15, 1, 12, 0x1111),
    R(GD, N, 1, 4, 1, 0, 0x0004), R(GD, S, 2, 8, 1, 2, 0x4000), R(GD, S, 1, 1, 1, 11, 0x0001),
    /* the reese */
    R(GB, N, 1, 3, 6, 31, 0x0001), R(GB, N, 1, 3, 3, 31, 0x0400), R(GB, S, 1, 1, 2, 34, 0x4000), R(GB, S, 1, 2, 2, 29, 0x4000),
    R(GB, N, 1, 4, 6, 39, 0x0001), R(GB, N, 1, 4, 3, 39, 0x0400), R(GB, S, 1, 4, 2, 38, 0x4000),
    R(GB, N, 1, 8, 6, 29, 0x0001), R(GB, N, 1, 8, 3, 41, 0x0400), R(GB, S, 1, 8, 2, 30, 0x4000),
    /* a wide pad */
    R(GK, N, 1, 3, 16, 10, 1), R(GK, N, 1, 4, 16, 11, 1), R(GK, N, 1, 8, 16, 12, 1),
    /* the pluck, 3 3 4 3 3 */
    R(GL, N, 1, 3, 1, 74, 0x0001), R(GL, S, 1, 3, 1, 70, 0x0008), R(GL, N, 1, 3, 1, 69, 0x0040), R(GL, S, 1, 3, 1, 65, 0x0400),
    R(GL, S, 1, 1, 1, 67, 0x2000), R(GL, S, 1, 2, 1, 72, 0x2000), R(GL, N, 1, 4, 1, 75, 0x0001), R(GL, S, 1, 4, 1, 74, 0x0008),
    R(GL, N, 1, 4, 1, 70, 0x0040), R(GL, S, 1, 4, 1, 67, 0x2400), R(GL, N, 1, 8, 1, 72, 0x0001), R(GL, S, 1, 8, 1, 69, 0x2008),
    R(GL, N, 1, 8, 1, 67, 0x0040), R(GL, S, 1, 8, 1, 65, 0x0400),
};
static const uint8_t GV_TECHNO[] = {
    /* four on the floor, the hat between the beats, a clap, the rim 3 against 4 */
    R(GD, H, 1, 15, 1, 0, 0x1111), R(GD, N, 1, 15, 1, 5, 0x4444), R(GD, S, 1, 15, 1, 4, 0xBBBB), R(GD, N, 1, 15, 1, 3, 0x1010),
    R(GD, S, 1, 5, 1, 7, 0x9248), R(GD, S, 1, 10, 1, 7, 0x4924), R(GD, S, 1, 15, 1, 12, 0x4444), R(GD, S, 2, 8, 1, 3, 0x8000),
    /* the bass rolls under the kick */
    R(GB, N, 1, 15, 1, 33, 0x4444), R(GB, S, 1, 15, 1, 33, 0xAAAA), R(GB, S, 1, 8, 1, 36, 0x8000),
    /* the stab, deep in the delay (it plays its own minor chord) */
    R(GK, N, 1, 7, 1, 57, 0x0048), R(GK, S, 1, 7, 1, 57, 0x0800), R(GK, N, 1, 8, 1, 55, 0x0048), R(GK, S, 1, 8, 1, 55, 0x0800),
    /* the acid line */
    R(GL, N, 1, 15, 1, 45, 0x0489), R(GL, H, 1, 15, 1, 57, 0x2040), R(GL, S, 1, 15, 1, 48, 0x0820), R(GL, S, 1, 5, 1, 52, 0x8200),
    R(GL, S, 1, 10, 1, 43, 0x8200),
};
#undef N
#undef G
#undef S
#undef H
#undef R
typedef struct {
    const char *name;
    const uint8_t *row;
    uint16_t n;                                  /* bytes of rows */
    uint8_t bpm, swing, root, scale, kit;        /* swing: 50 % + a quarter of it */
    uint8_t duck, dtime, dfdbk;
    uint8_t snd[NPART][2];                       /* engine, sound */
    int8_t mix[NTRK][5];                         /* LEVEL, GATE, PAN, REVERB, DELAY */
} groove_t;
#define GV(a) a, sizeof a
enum { GV_N = 5, GV_FIRST = 1 };                 /* GV_FIRST: the one playing at the first power-on */
static const groove_t GROOVES[GV_N] = {
    {"TRAP", GV(GV_TRAP), 140, 0, 0, 2, DRUM_SAMPLED + 5, 40, 6, 40, {{0, 0}, {1, 6}, {0, 14}},
     {{97, 100, 0, 0, 0}, {101, 70, 10, 44, 40}, {82, 110, -10, 60, 0}, {104, 64, 0, 0, 0}}},
    {"HOUSE", GV(GV_HOUSE), 124, 24, 9, 2, DRUM_SAMPLED + 1, 60, 6, 44, {{0, 8}, {1, 4}, {7, 4}},
     {{104, 62, 0, 0, 0}, {92, 50, -8, 30, 14}, {118, 46, 14, 34, 40}, {104, 64, 0, 0, 0}}},
    {"BOOM BAP", GV(GV_BAP), 90, 36, 2, 2, DRUM_SAMPLED + 7, 20, 1, 36, {{4, 1}, {4, 9}, {4, 5}},
     {{92, 100, 0, 0, 0}, {86, 90, -8, 24, 8}, {98, 90, 12, 40, 30}, {104, 64, 0, 0, 0}}},
    {"DRUM+BASS", GV(GV_DNB), 174, 0, 7, 2, DRUM_SAMPLED + 17, 36, 6, 44, {{0, 6}, {0, 15}, {1, 20}},
     {{95, 100, 0, 0, 0}, {80, 110, -6, 60, 10}, {90, 60, 10, 40, 44}, {104, 64, 0, 0, 0}}},
    {"TECHNO", GV(GV_TECHNO), 132, 0, 9, 2, DRUM_SAMPLED + 12, 70, 6, 60, {{0, 18}, {6, 1}, {0, 4}},
     {{104, 56, 0, 0, 0}, {106, 50, -8, 40, 60}, {84, 64, 10, 14, 24}, {104, 64, 0, 0, 0}}},
};
/* groove g, over an empty project */
UI_SMALL static void groove_start(uint32_t g)
{
    const groove_t *v = &GROOVES[g % GV_N];
    const uint8_t *r;
    uint32_t i, b, k;
    for (i = 0; i < NPART; i++) {
        track_defaults(&trk[i]);
        set_engine_of(&trk[i], v->snd[i][0]);
        apply_preset_to(&trk[i], v->snd[i][1]);
    }
    fm1_irq_off();
    for (i = 0; i < NTRK; i++) {
        track_t *t = &trk[i];
        steps_clear(t);
        t->p[P_SLEN] = 64;
        t->p[P_LEVEL] = v->mix[i][0], t->p[P_SGATE] = v->mix[i][1], t->p[P_PAN] = v->mix[i][2];
        if (i < NPART)
            t->p[P_REV] = v->mix[i][3], t->p[P_DLY] = v->mix[i][4], t->p[P_ROOT] = v->root, t->p[P_SCALE] = v->scale;
    }
    TDRUM->p[P_E0] = v->kit;
    song.g[G_BPM] = v->bpm, song.g[G_SWING] = v->swing;
    song.g[G_DUCK] = v->duck, song.g[G_DTIME] = v->dtime, song.g[G_DFDBK] = v->dfdbk;
    for (r = v->row; r < v->row + v->n; r += 5)
        for (i = 0; i < NSTEP; i++) {
            uint32_t tr = r[0] & 3u, lvl = r[0] >> 2 & 3u, rat = r[0] >> 4 & 3u;
            if (!(r[1] >> (i / 16u) & 1u) || !((r[3] | (uint32_t)r[4] << 8) >> (i & 15u) & 1u))
                continue;
            if (tr == TRK_DRUM) {
                dstep_t *d = &TDRUM->dstep[i];
                b = r[2];
                d->on[b / 8u] |= (uint8_t)(1u << (b & 7u));
                d->lvl[b / 4u] |= (uint8_t)(lvl << 2u * (b & 3u));
                d->rat[b / 4u] |= (uint8_t)(rat << 2u * (b & 3u));
            } else {
                const uint8_t *c = r[2] < 24u ? GV_CH[r[2]] : &r[2];
                step_t *s = &trk[tr].step[i];
                for (k = 0; k < (r[2] < 24u ? 4u : 1u) && c[k]; k++)
                    s->note[k] = c[k], s->lvl |= (uint8_t)(lvl << 2u * k);
                s->n = (uint8_t)k, s->time = ST_NOTE;
                for (k = 1; k <= r[1] >> 4 && i + k < NSTEP; k++)   /* held: until its length, or the next note */
                    if (!trk[tr].step[i + k].n)
                        trk[tr].step[i + k].time = ST_TIE;
            }
        }
    fm1_irq_on();
}
