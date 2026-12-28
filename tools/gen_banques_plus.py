#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""More packs for the app's BANKS page, added to those of gen_banques.py:  tools/gen_banques_plus.py SOURCES OUT
VCSL and the samples of Sonic Pi, both CC0 1.0, and sounds made here from nothing but arithmetic (CC0 too): no file of a machine."""
import hashlib
import json
import re

import numpy as np

import gen_banques as G
from gen_banques import C_S, C_V, GM, NOTE, OUT, ROOM, SR, body, clap, dirt, kit, load, looped, lp, metal, noise, norm, pitch, slot, sp, t_, tail, tree, tune
from sampleio import detect_hz, hz_to_midi

ME = "Pink Sloop"


# ---- recorded: the notes of a folder, spread, one zone each
def folder(repo, pat, n, secs, loop=None, skip=0., lo=0, hi=127, want=None):
    tree(repo, pat)
    fs = [f for f in G.TREES[repo] if re.search(pat, f) and f.endswith(".wav")]
    best = {}
    for f in fs:
        m = re.search(r"(?<![A-Za-z])([A-G]#?)(-?\d)(?!\d)", f.rsplit("/", 1)[1])
        if not m:
            continue
        k = int(m[2]) * 12 + NOTE[m[1]]
        b = f.rsplit("/", 1)[1].lower()
        q = 3 * bool(want and re.search(want, b)) + 2 * bool(re.search(r"vl?3|_ff?_|_ff?\.|loud|_f_", b)) + bool(re.search(r"rr?0?1", b)) - .01 * len(b)
        if k not in best or q > best[k][0]:
            best[k] = (q, f)
    if not best:                                          # no note in the names: heard
        zs = []
        for d in sorted({re.sub(r"_v\d.*", "", f) for f in fs}):
            x = load(repo, re.escape(d) + "_v[2-5].*wav$", secs + 1)
            zs.append((tail(x, secs, .4), round(hz_to_midi(detect_hz(list(x), SR))), None, None, None))
        return list({z[1]: z for z in zs}.values())
    ks = sorted(best)
    if len(ks) > 20:                                      # (the ends of a keyboard: seldom played, hard to tune)
        ks = ks[len(ks) // 8:-(len(ks) // 8)]
    pick = sorted({ks[round(i * (len(ks) - 1) / max(1, n - 1))] for i in range(n)}) if len(ks) > 1 else ks
    raw = [(k, load(repo, re.escape(best[k][1]) + "$", secs + skip + 1)) for k in pick]
    off = [round((hz_to_midi(detect_hz(list(x), SR)) - k) / 12) for k, x in raw]
    oc = sorted(off)[len(off) // 2]
    zs = []
    for k, x in raw:
        root = k + 12 * oc
        if not lo <= root <= hi:
            continue
        x = tune(x, root, best[k][1])
        if skip:
            x = x[int(skip * SR):].copy()
            x[:1200] *= np.linspace(0, 1, 1200)
        if loop and len(x) / SR > loop[1] + .02:
            y, l2 = looped(x, *loop)
            zs.append((y, root, None, None, l2))
        else:
            zs.append((tail(x, secs, .4), root, None, None, None))
    while sum(len(z[0]) + 2 for z in zs) > ROOM:
        i = max(range(len(zs)), key=lambda j: len(zs[j][0]) if zs[j][4] is None else 0)
        zs[i] = (tail(zs[i][0], len(zs[i][0]) / SR * .94, .3), *zs[i][1:])
    return zs


REC = [  # category, name, folder, zones, seconds, loop, where it begins, what file is best
    ("keys", "GRAND PIANO", r"Steinway B/Sus/", 6, 1.2, None, 0, None), ("keys", "CONCERT GRAND", r"Grand Piano, Kawai/Sustains/", 6, 1.2, None, 0, None),
    ("keys", "OLD GRAND", r"Kawai - Legacy/Sustains/", 6, 1.2, None, 0, None), ("keys", "UPRIGHT", r"Upright Piano, Knight/Sustains/", 6, 1.2, None, 0, None),
    ("keys", "SALOON", r"Upright Piano, Yamaha/Sustains/", 6, 1.2, None, 0, None), ("keys", "SOFT GRAND", r"Steinway B/Sus/", 5, 1.45, None, 0, r"vl1|_v1|_p"),
    ("keys", "DIGITAL PIANO", r"TX81Z/Piano 1/", 5, 1.45, None, 0, None), ("keys", "ENGLISH HARPSI", r"Harpsichord, English/Sustains/Normal/", 5, 1.45, None, 0, None),
    ("keys", "LUTE HARPSI", r"Harpsichord, English/Sustains/Lute/", 5, 1.4, None, 0, None), ("keys", "FLEMISH HARPSI", r"Harpsichord, Flemish/Sustains/Low/", 5, 1.45, None, 0, None),
    ("keys", "ITALIAN HARPSI", r"Harpsichord, Italian/Sustains/", 5, 1.45, None, 0, None),
    ("keys", "SOFT ORGAN", r"Pipe Organ/Quiet/", 4, 1.8, (.7, 1.75, .3), 0, None), ("keys", "RENAISSANCE ORGAN", r"Renaissance Organ/Full/", 4, 1.8, (.7, 1.7, .3), 0, None),
    ("keys", "FLUTE ORGAN", r"Renaissance Organ/4'/", 4, 1.8, (.7, 1.7, .3), 0, None), ("bass", "ORGAN PEDAL", r"Pipe Organ/Loud Pedal/", 3, 2.3, (.9, 2.2, .4), 0, None),
    ("mallets", "VIBRAPHONE", r"Vibraphone/Hard Mallets/", 4, 1.8, None, 0, None), ("mallets", "SOFT VIBES", r"Vibraphone/Soft Mallets/", 4, 1.8, None, 0, None),
    ("pads", "BOWED VIBES", r"Vibraphone/Bowed/", 3, 2.4, None, 0, None), ("mallets", "XYLOPHONE", r"Xylophone/Hard Mallets/", 6, .9, None, 0, None),
    ("mallets", "SOFT XYLO", r"Xylophone/Soft Mallets/", 6, .9, None, 0, None), ("mallets", "GLOCKENSPIEL", r"Idiophones/Glockenspiel/", 5, 1.4, None, 0, None),
    ("mallets", "TUBE GLOCK", r"Tubular Glockenspiel/", 5, 1.4, None, 0, None), ("mallets", "CHURCH BELLS", r"Tubular Bells 2/", 3, 2.4, None, 0, None),
    ("mallets", "SOFT BALAFON", r"Balafon/Soft Mallet/", 6, 1.1, None, 0, None), ("mallets", "OLD BALAFON", r"Balafon/Traditional Mallet/", 6, 1.1, None, 0, None),
    ("mallets", "TANZANIA KALIMBA", r"Kalimba, Tanzania/", 6, 1.2, None, 0, None), ("mallets", "MBIRA", r"Mbira dzaVadzimu", 6, 1.2, None, 0, None),
    ("mallets", "MBIRA LOW", r"Mbira Mavembe", 6, 1.2, None, 0, None), ("mallets", "NYUNGA", r"Nyunga Nyunga", 6, 1.2, None, 0, None),
    ("strings", "FOLK HARP", r"Folk Harp/", 5, 1.45, None, 0, None), ("strings", "PSALTERY", r"Psaltery, Bowed and Plucked/Pluck/", 5, 1.45, None, 0, None),
    ("strings", "BOWED PSALTERY", r"Psaltery, Bowed and Plucked/LongBow/", 4, 1.8, (.7, 1.7, .3), 0, None), ("strings", "SPICCATO", r"Psaltery, Bowed and Plucked/Spiccato/", 6, .7, None, 0, None),
    ("strings", "TREMOLO ZITHER", r"Dan Tranh/Tremolo/", 4, 1.8, None, 0, None), ("strings", "BENDING ZITHER", r"Dan Tranh/Vibrato/", 4, 1.8, None, 0, None),
    ("winds", "SOPRANO RECORDER", r"Baroque Soprano Recorder/Sustain/", 4, 1.7, (.6, 1.6, .3), 0, None), ("winds", "ALTO RECORDER", r"Baroque Alto Recorder/SusVib/", 4, 1.8, (.7, 1.7, .3), 0, None),
    ("winds", "TENOR RECORDER", r"Baroque Tenor Recorder/SusVib/", 4, 1.8, (.7, 1.7, .3), 0, None), ("winds", "BASS RECORDER", r"Baroque Bass Recorder/Sustain/", 4, 1.8, (.7, 1.7, .3), 0, None),
    ("winds", "SHORT FLUTES", r"Baroque Alto Recorder/Staccato/", 7, .5, None, 0, None), ("winds", "SMALL OCARINA", r"Ocarina, Small/Sustain/", 4, 1.7, (.6, 1.6, .3), 0, None),
    ("winds", "SAXELLO", r"Saxello/Non-Vibrato/", 4, 1.8, (.7, 1.7, .3), 0, None), ("winds", "SMOOTH SAX", r"Tenor Saxophone/Vibrato/", 4, 1.8, (.7, 1.75, .3), 0, None),
    ("winds", "SAX STABS", r"Tenor Saxophone/Staccato/", 7, .5, None, 0, None), ("winds", "BLUES HARP", r"Special20-F/Sustains/HandVib/", 4, 1.8, (.6, 1.7, .3), 0, None),
    ("winds", "SOFT HARMONICA", r"Special20-C/Sustains/Soft/", 4, 1.8, (.6, 1.7, .3), 0, None), ("winds", "CHROMATIC HARP", r"Super64/Sustains/Vib/", 4, 1.8, (.6, 1.7, .3), 0, None),
    ("perc", "TIMPANI", r"Timpani 1/Hit/", 4, 1.8, None, 0, None)]


# ---- made here
def osc(f, s, wave="saw", ph=0., pw=.5):
    """a wave of n harmonics under 10 kHz, so that nothing folds back"""
    t = t_(s)
    f = np.broadcast_to(np.asarray(f, float), t.shape)
    p = 2 * np.pi * np.cumsum(f) / SR + ph
    if wave == "sin":
        return np.sin(p)
    n = int(min(60, 10000 / f.max()))
    k = np.arange(1, n + 1)
    a = {"saw": 1 / k, "sq": np.where(k % 2, 1 / k, 0), "tri": np.where(k % 2, 1 / k ** 2, 0), "pw": np.sin(np.pi * k * pw) / k}[wave]
    return sum(q * np.sin(j * p) for j, q in zip(k, a) if abs(q) > 1e-4)


def swp(x, f0, f1, dec, q=1., hold=0.):
    """a low-pass that closes from f0 to f1"""
    n, o, z = 256, np.zeros(len(x)), None
    from scipy.signal import lfilter
    for i in range(0, len(x), n):
        s = i / SR
        hz = f1 + (f0 - f1) * np.exp(-max(0, s - hold) / dec)
        w = 2 * np.pi * min(max(hz, 30), SR * .45) / SR
        al, c = np.sin(w) / (2 * q), np.cos(w)
        b, a = np.array([(1 - c) / 2, 1 - c, (1 - c) / 2]) / (1 + al), np.array([1, -2 * c / (1 + al), (1 - al) / (1 + al)])
        o[i:i + n], z = lfilter(b, a, x[i:i + n], zi=np.zeros(2) if z is None else z)
    return o


def uni(f, s, n=7, det=.12, wave="saw"):
    """several of them a little apart"""
    r = np.random.default_rng(int(f * 100) + n)
    return sum(osc(f * 2 ** (d / 12), s, wave, r.uniform(0, 6.28)) for d in np.linspace(-det, det, n)) / n ** .5


def string(f, s, bright=.5, dec=.996, pick=.2, seed=1):
    """a plucked string (Karplus and Strong)"""
    up = 2
    n = SR * up / f - .5
    N = int(n)
    r = np.random.default_rng(seed)
    b = lp(r.uniform(-1, 1, N + 64), 800 + 9000 * bright)[64:]
    b = b - np.roll(b, max(1, int(N * pick)))
    fr = n - N
    o = np.zeros(int(s * SR) * up)
    o[:N] = b[:N]
    g = dec ** (220 / f)
    for i in range(N + 1, len(o)):
        o[i] = g * .5 * ((1 - fr) * o[i - N] + fr * o[i - N - 1] + (1 - fr) * o[i - N + 1 if N > 1 else i - 1] + fr * o[i - N])
    return o[::up]


def ar(x, a=.004, r=.05):
    x = x.copy()
    n, m = max(2, int(a * SR)), int(r * SR)
    x[:n] *= np.linspace(0, 1, n)
    if m:
        x[-m:] *= np.linspace(1, 0, m)
    return x


dec = lambda s, d: np.exp(-t_(s) / d)
hz = lambda m: 440 * 2 ** ((m - 69) / 12)
vib = lambda f, s, r=5.2, d=.25, wait=.35: f * 2 ** (d / 12 * np.sin(2 * np.pi * r * t_(s)) * np.clip((t_(s) - wait) / .4, 0, 1))


def vowel(x, F):
    return sum(g * lp(x, f, q, "bp") for f, q, g in F)


AH, OO, EE = [(750, 7, 1), (1150, 9, .6), (2700, 12, .3)], [(330, 6, 1), (800, 9, .35), (2300, 12, .1)], [(300, 6, 1), (2250, 13, .5), (3000, 14, .35)]


def chord(ns, f, s, w=lambda f, s: uni(f, s, 3, .08)):
    return sum(w(f * 2 ** (n / 12), s) for n in ns)


# category, name, notes (one zone each), seconds, the sound (f, s), loop
SYN = [
    ("bass", "SUB SINE", (36, 48), 2., lambda f, s: osc(f, s, "sin") + .12 * osc(2 * f, s, "sin"), (.5, 1.9, .2)),
    ("bass", "LONG 808", (31, 43), 2.6, lambda f, s: np.tanh(1.7 * osc(f * (1 + 3 * np.exp(-t_(s) / .018)), s, "sin") * dec(s, 1.1)), None),
    ("bass", "DIRTY 808", (31, 43), 2.4, lambda f, s: lp(np.tanh(6 * osc(f * (1 + 4 * np.exp(-t_(s) / .02)), s, "sin") * dec(s, .9)), 2600), None),
    ("bass", "REESE", (36, 48), 2.6, lambda f, s: lp(uni(f, s, 2, .22) + uni(f, s, 2, .1), 900, 1.1), (.6, 2.5, .5)),
    ("bass", "NEURO", (36, 48), 2.4, lambda f, s: vowel(np.tanh(3 * uni(f, s, 3, .3)), [(260 + 0 * f, 2, 1), (900, 5, .8), (1700, 7, .5)]) + .6 * osc(f, s, "sin"), (.6, 2.3, .4)),
    ("bass", "ACID LINE", (36, 48, 60), 1.2, lambda f, s: np.tanh(2 * swp(osc(f, s), 3600, 240, .16, 7)) * dec(s, .9), None),
    ("bass", "SQUELCH", (36, 48, 60), 1.2, lambda f, s: np.tanh(2 * swp(osc(f, s, "sq"), 2600, 180, .1, 9)) * dec(s, .8), None),
    ("bass", "MOOD BASS", (36, 48), 1.8, lambda f, s: swp(osc(f, s) + osc(f * 1.004, s) + .8 * osc(f / 2, s, "sq"), 1800, 260, .2, 1.8) * dec(s, 1.4), None),
    ("bass", "SYNTHWAVE BASS", (36, 48), 1.2, lambda f, s: swp(uni(f, s, 3, .1), 3200, 420, .12, 2.2) * dec(s, .8), None),
    ("bass", "RUBBER BASS", (36, 48), 1.4, lambda f, s: swp(osc(f, s, "pw", pw=.3), 1500, 200, .09, 4) * dec(s, .7), None),
    ("bass", "PICK BASS", (28, 40, 52), 2., lambda f, s: lp(string(f, s, .5, .9975, .12), 3200), None),
    ("bass", "FINGER BASS", (28, 40, 52), 2., lambda f, s: lp(string(f, s, .12, .997, .28), 1300), None),
    ("bass", "FRETLESS", (33, 45), 2., lambda f, s: vowel(osc(vib(f, s), s), [(f * 1.5, 1.2, 1), (650, 3, .5)]) * dec(s, 1.6), None),
    ("bass", "ORGAN BASS", (36, 48), 1.2, lambda f, s: (osc(f, s, "sin") + .7 * osc(2 * f, s, "sin") * dec(s, .25) + .4 * osc(3 * f, s, "sin") * dec(s, .1)) * dec(s, .8), None),
    ("leads", "SUPERSAW", (48, 60, 72, 84), 1.7, lambda f, s: lp(uni(f, s, 7, .17), 220, .7, "hp"), (.5, 1.6, .4)),
    ("leads", "TRANCE LEAD", (48, 60, 72, 84), 1.7, lambda f, s: uni(f, s, 5, .12) + .5 * uni(2 * f, s, 3, .1), (.5, 1.6, .4)),
    ("leads", "SAW SOLO", (48, 60, 72, 84), 1.7, lambda f, s: swp(osc(vib(f, s), s) + osc(f * 1.006, s), 5200, 2400, .4, 1.6), None),
    ("leads", "SQUARE SOLO", (48, 60, 72, 84), 1.7, lambda f, s: osc(vib(f, s), s, "sq"), None),
    ("leads", "CHIP 25", (48, 60, 72, 84), 1., lambda f, s: osc(f, s, "pw", pw=.25), (.2, .9, .1)),
    ("leads", "CHIP TRIANGLE", (48, 60, 72, 84), 1., lambda f, s: np.round(osc(f, s, "tri") * 7) / 7, (.2, .9, .1)),
    ("leads", "WHISTLE", (60, 72, 84), 1.8, lambda f, s: osc(vib(f, s, 5.6, .3, .2), s, "sin") + .05 * lp(noise(s), f, 8, "bp"), None),
    ("leads", "THEREMIN", (55, 67, 79), 2.2, lambda f, s: lp(osc(vib(f, s, 6, .5, .1), s, "tri"), 3000), None),
    ("leads", "HOOVER", (48, 60, 72), 1.8, lambda f, s: uni(f, s, 5, .3) + .7 * uni(f / 2, s, 3, .3, "pw"), (.6, 1.7, .4)),
    ("leads", "SYNC LEAD", (48, 60, 72), 1.6, lambda f, s: np.tanh(2 * vowel(osc(f, s), [(f * 3.5, 4, 1), (f * 6.2, 5, .7), (f * 1.5, 2, .8)])), None),
    ("leads", "TALK BOX", (48, 60, 72), 1.7, lambda f, s: vowel(uni(f, s, 2, .05), AH) * np.linspace(1, .2, int(s * SR)) + vowel(uni(f, s, 2, .05), OO) * np.linspace(0, 1, int(s * SR)), None),
    ("leads", "PLUCK SAW", (48, 60, 72, 84), 1.2, lambda f, s: swp(uni(f, s, 3, .1), 6500, 350, .09, 1.6) * dec(s, .5), None),
    ("leads", "SOFT PLUCK", (48, 60, 72, 84), 1.2, lambda f, s: swp(osc(f, s, "sq"), 2600, 300, .1, 1.2) * dec(s, .5), None),
    ("leads", "FUTURE PLUCK", (48, 60, 72, 84), 1.2, lambda f, s: (osc(f, s, "sin") + .5 * osc(2 * f, s, "tri") + .3 * swp(uni(4 * f, s, 3, .1), 7000, 900, .05)) * dec(s, .35), None),
    ("pads", "WARM STRINGS", (48, 60, 72), 2.3, lambda f, s: lp(uni(f, s, 6, .14) + .5 * uni(2 * f, s, 3, .1), 2600), (.8, 2.2, .6)),
    ("pads", "SYNTH STRINGS", (48, 60, 72), 2.3, lambda f, s: lp(lp(uni(f, s, 7, .18), 5200), 180, .7, "hp"), (.8, 2.2, .6)),
    ("pads", "PWM PAD", (48, 60, 72), 2.3, lambda f, s: lp(uni(f, s, 4, .12, "pw") + uni(f / 2, s, 2, .1, "sq") * .5, 1900), (.8, 2.2, .6)),
    ("pads", "GLASS AIR", (48, 60, 72), 2.3, lambda f, s: sum(osc(f * k * (1 + .001 * k), s, "sin", k) * a for k, a in ((1, 1), (2, .5), (4, .35), (7, .18), (9, .1))), (.8, 2.2, .6)),
    ("pads", "CHOIR AAH", (48, 60, 72), 2.3, lambda f, s: vowel(uni(vib(f, s, 5, .12, 0).mean(), s, 6, .16) + .1 * noise(s), AH), (.8, 2.2, .6)),
    ("pads", "CHOIR OOH", (48, 60, 72), 2.3, lambda f, s: vowel(uni(f, s, 6, .14) + .08 * noise(s), OO), (.8, 2.2, .6)),
    ("pads", "DARK MATTER", (36, 48), 3., lambda f, s: lp(uni(f, s, 5, .2) + .7 * uni(f * 1.5, s, 3, .15) + .3 * noise(s), 620, 1.4), (1., 2.9, .8)),
    ("pads", "SHIMMER", (60, 72), 3., lambda f, s: sum(uni(f * k, s, 3, .1, "sin") / k ** .6 for k in (1, 2, 3, 4, 6)), (1., 2.9, .8)),
    ("pads", "FIFTHS PAD", (48, 60), 3., lambda f, s: lp(chord((0, 7, 12), f, s), 2200), (1., 2.9, .8)),
    ("pads", "TAPE STRINGS", (48, 60, 72), 2.3, lambda f, s: dirt(lp(uni(f * 1.0, s, 5, .2), 3000)), (.8, 2.2, .6)),
    ("chords", "MINOR STAB", (48, 54, 60, 66), .9, lambda f, s: swp(chord((0, 3, 7), f, s), 5200, 500, .14, 1.4) * dec(s, .4), None),
    ("chords", "MINOR 7 STAB", (48, 54, 60, 66), 1., lambda f, s: swp(chord((0, 3, 7, 10), f, s), 4200, 420, .18, 1.6) * dec(s, .45), None),
    ("chords", "MINOR 9 KEYS", (48, 54, 60, 66), 1.4, lambda f, s: sum((osc(f * 2 ** (n / 12), s, "sin") + .3 * osc(f * 2 ** (n / 12), s, "tri") * dec(s, .15)) for n in (0, 3, 7, 10, 14)) * dec(s, .8), None),
    ("chords", "MAJOR 7 KEYS", (48, 54, 60, 66), 1.4, lambda f, s: sum((osc(f * 2 ** (n / 12), s, "sin") + .3 * osc(f * 2 ** (n / 12), s, "tri") * dec(s, .15)) for n in (0, 4, 7, 11)) * dec(s, .8), None),
    ("chords", "RAVE STAB", (48, 54, 60, 66), .9, lambda f, s: np.tanh(1.4 * chord((0, 3, 7, 12), f, s, lambda f, s: uni(f, s, 4, .22))) * dec(s, .5), None),
    ("chords", "HOUSE ORGAN", (48, 54, 60, 66), .8, lambda f, s: chord((0, 3, 7, 10), f, s, lambda f, s: osc(f, s, "sin") + .6 * osc(2 * f, s, "sin") + .4 * osc(3 * f, s, "sin")) * dec(s, .3), None),
    ("chords", "DUB CHORD", (45, 51, 57, 63), 1.5, lambda f, s: lp(swp(chord((0, 3, 7, 10), f, s), 1900, 260, .2, 3), 200, .7, "hp") * dec(s, .5), None),
    ("chords", "POWER CHORD", (40, 45, 50, 55), 1.6, lambda f, s: lp(lp(np.tanh(9 * (string(f, s, .7, .9985) + string(f * 1.5, s, .7, .9985, seed=2) + string(2 * f, s, .7, .9985, seed=3))), 4200), 90, .7, "hp") * dec(s, 1.6), None),
    ("chords", "SUS CHORD", (48, 54, 60, 66), 1.5, lambda f, s: lp(chord((0, 5, 7, 12), f, s), 3400), (.5, 1.4, .4)),
    ("strings", "NYLON GUITAR", (40, 47, 54, 61, 68), 1.4, lambda f, s: lp(string(f, s, .25, .9965, .3), 4200), None),
    ("strings", "STEEL GUITAR", (40, 47, 54, 61, 68), 1.4, lambda f, s: string(f, s, .75, .998, .16), None),
    ("strings", "CLEAN ELECTRIC", (40, 47, 54, 61, 68), 1.4, lambda f, s: lp(np.tanh(1.3 * string(f, s, .45, .9985, .1)), 3600), None),
    ("strings", "FUZZ GUITAR", (40, 47, 54, 61, 68), 1.4, lambda f, s: lp(np.tanh(14 * string(f, s, .7, .999, .12)), 3800) * dec(s, 1.8), None),
    ("strings", "SITAR SYNTH", (48, 55, 62, 69), 1.7, lambda f, s: lp(np.tanh(3 * string(f, s, .95, .9985, .06)), 700, .7, "hp") + .4 * string(f * 2.002, s, .9, .9985, seed=4), None),
    ("strings", "KOTO SYNTH", (48, 55, 62, 69), 1.5, lambda f, s: string(f * (1 + .012 * np.exp(-0.)) / 1.012, s, .85, .996, .08), None),
    ("strings", "PIZZICATO", (48, 55, 62, 69, 76), .7, lambda f, s: lp(string(f, s, .15, .985, .35), 2600), None),
    ("strings", "SOLO CELLO SYNTH", (36, 45, 54), 2., lambda f, s: vowel(osc(vib(f, s, 5.4, .22), s), [(250, 3, 1), (620, 4, .7), (1500, 4, .5), (2800, 5, .3)]), None),
    ("winds", "SYNTH BRASS", (48, 60, 72), 1.7, lambda f, s: lp(uni(f, s, 4, .1), 900 + 2 * f) + .5 * swp(uni(f, s, 4, .1), 500, 3600, .08), (.6, 1.6, .4)),
    ("winds", "BRASS HIT", (48, 55, 62, 69), .8, lambda f, s: swp(chord((0, 12), f, s, lambda f, s: uni(f, s, 4, .12)), 6000, 700, .2) * dec(s, .4), None),
    ("winds", "PAN PIPE", (60, 67, 74, 81), 1.4, lambda f, s: osc(vib(f, s), s, "sin") + .15 * osc(3 * f, s, "sin") + .5 * lp(noise(s), f, 14, "bp") * (.4 + dec(s, .06)), None),
    ("winds", "SYNTH FLUTE", (60, 67, 74, 81), 1.5, lambda f, s: osc(vib(f, s), s, "tri") + .2 * osc(2 * f, s, "sin") + .06 * lp(noise(s), 3000, 1, "hp"), None),
    ("keys", "TINE EP", (36, 48, 60, 72, 84), 1.4, lambda f, s: np.sin(2 * np.pi * f * t_(s) + 1.3 * dec(s, .25) * np.sin(2 * np.pi * f * t_(s)) + .35 * dec(s, .04) * np.sin(2 * np.pi * 14 * f * t_(s))) * dec(s, 1.), None),
    ("keys", "LOFI EP", (36, 48, 60, 72, 84), 1.4, lambda f, s: dirt(np.sin(2 * np.pi * f * t_(s) * 1.0 + .012 * f / 260 * np.sin(2 * np.pi * 4 * t_(s)) + 1.1 * dec(s, .3) * np.sin(2 * np.pi * f * t_(s)))) * dec(s, 1.), None),
    ("keys", "FUNKY CLAV", (36, 48, 60, 72), 1., lambda f, s: lp(np.tanh(2 * string(f, s, .95, .994, .5)), 350, .7, "hp"), None),
    ("keys", "TOY PIANO SYNTH", (60, 72, 84, 96), 1.1, lambda f, s: (osc(f, s, "sin") + .5 * osc(2.76 * f, s, "sin") * dec(s, .12) + .2 * osc(5.4 * f, s, "sin") * dec(s, .04)) * dec(s, .4), None),
    ("keys", "GOSPEL ORGAN", (48, 60, 72), 1.8, lambda f, s: sum(osc(f * k, s, "sin", k) * a * (1 + .1 * np.sin(2 * np.pi * 6.5 * t_(s))) for k, a in ((.5, .7), (1.5, .6), (1, 1), (2, .6), (3, .4), (4, .35))), (.6, 1.677, .15)),
    ("mallets", "STEEL PAN", (55, 62, 69, 76), 1.1, lambda f, s: (osc(f, s, "sin") + .7 * osc(2.01 * f, s, "sin") * np.minimum(1, t_(s) / .02) * dec(s, .3) + .3 * osc(3.02 * f, s, "sin") * dec(s, .15)) * dec(s, .4), None),
    ("mallets", "CRYSTAL BELL", (60, 72, 84), 2., lambda f, s: sum(osc(f * k, s, "sin", k) * a * dec(s, d) for k, a, d in ((1, 1, 1.), (2.76, .6, .6), (5.4, .4, .35), (8.93, .25, .2))), None),
    ("mallets", "WOOD BLOCKS", (48, 60, 72, 84), .4, lambda f, s: (osc(f, s, "sin") + .5 * osc(2.4 * f, s, "sin") * dec(s, .03)) * dec(s, .06), None),
    ("mallets", "GONG ROOM", (36, 48), 3.2, lambda f, s: sum(osc(f * k, s, "sin", k) * a * dec(s, d) for k, a, d in ((1, 1, 2.4), (1.52, .8, 2.), (2.41, .6, 1.4), (3.33, .5, 1.), (4.7, .35, .7), (6.1, .3, .5))), None),
    ("fx", "RISER", (60,), 3.4, lambda f, s: uni(f, s, 3, .2)[:1].repeat(1).sum() * 0 + lp(noise(s), 900, .7, "hp") * np.linspace(.02, 1, int(s * SR)) ** 2 + .8 * osc(f * 2 ** (2 * t_(s) / s), s) * np.linspace(.05, 1, int(s * SR)), None),
    ("fx", "DOWNLIFTER", (60,), 3., lambda f, s: swp(noise(s), 9000, 200, .9, 1.4) * dec(s, 1.4) + .4 * osc(f * 2 ** (-2.5 * t_(s) / s), s, "tri") * dec(s, 1.2), None),
    ("fx", "IMPACT", (60,), 3., lambda f, s: np.tanh(2 * osc(30 + 90 * np.exp(-t_(s) / .12), s, "sin") * dec(s, .9)) + .5 * lp(noise(s), 1500) * dec(s, .35), None),
    ("fx", "LASER ZAPS", (48, 60, 72), .6, lambda f, s: osc(f * (1 + 14 * np.exp(-t_(s) / .05)), s, "sq") * dec(s, .16), None),
    ("fx", "SIREN", (60,), 3.2, lambda f, s: osc(f * 2 ** (.6 * np.sin(2 * np.pi * 1.25 * t_(s))), s, "tri"), (.8, 2.4, .02)),
    ("fx", "WIND", (60,), 3.4, lambda f, s: sum(lp(noise(s), h, 5, "bp") * (1 + .7 * np.sin(2 * np.pi * r * t_(s) + r)) for h, r in ((420, .6), (760, .35), (1300, .9))), (1., 3.3, .9)),
    ("fx", "OCEAN", (60,), 3.4, lambda f, s: lp(noise(s), 1400) * (.35 + .65 * np.sin(np.pi * t_(s) / s) ** 2), (.6, 3.3, .5)),
    ("fx", "RADIO", (60,), 2.4, lambda f, s: lp(np.sign(osc(f * 2 ** (np.round(3 * np.sin(2 * np.pi * 3 * t_(s))) / 3), s, "sin")) * .4 + noise(s) * .5, 1700, 3, "bp"), (.5, 2.3, .2)),
]


# ---- kits made here: a few numbers each
def drums(kf=(190, 48), kb=.03, kd=.3, kg=2., sf=190, sd=.1, sn=1., hb=560, hd=.025, od=.18, cd=.08, chz=1300, tom=90, cyc=.33, crush=None, soft=None, seed=1):
    G.rng = np.random.default_rng(seed)
    k = lambda f, d: norm(np.tanh(kg * body(min(1.3, d * 2.6 + .1), kf[0] * f, kf[1], kb, d)) + .2 * np.r_[lp(noise(.01), 3000), np.zeros(int(min(1.3, d * 2.6 + .1) * SR) - int(.01 * SR))])
    s = lambda f, d, z: norm(norm(body(.4, f * 1.7, f, .015, .08)) * .65 + z * norm(lp(noise(.4), 1500, .7, "hp") * dec(.4, d)))
    h = lambda t, d: norm(.6 * metal(t, hb, d, 6500) + .7 * lp(noise(t), 7000, .8, "hp") * dec(t, d))
    tm = lambda f: norm(np.tanh(1.5 * body(.45, f * 1.6, f, .04, .17)))
    r = norm(body(.05, 1750, 1700, .01, .012) + .6 * body(.05, 480, 470, .01, .012))
    o = [k(1, kd), k(1.25, kd * .6), s(sf, sd, sn), norm(clap(.4, cd, chz)), h(.1, hd), h(.5, od), h(.18, hd * 2.2), r, s(sf * 1.3, sd * 1.4, sn * 1.2), tm(tom), tm(tom * 1.7),
         norm(metal(.95, hb * .75, cyc, 4200) + .6 * lp(noise(.95), 5000, .7, "hp") * dec(.95, cyc)), norm(metal(.6, hb * 1.15, .22, 5000)), norm(lp(noise(.08), 5500, .8, "hp") * np.hanning(int(.08 * SR))),
         norm(body(.25, 400, 320, .03, .08)), norm(sum(np.sign(np.sin(2 * np.pi * f * t_(.3))) for f in (562, 845)) * dec(.3, .08))]
    if soft:
        o = [norm(lp(x, soft)) for x in o]
    if crush:
        o = [norm(np.round(np.repeat(x[::crush], crush)[:len(x)] * 24) / 24) for x in o]
    return o


KITS = {
    "DRILL": dict(kf=(210, 42), kb=.024, kd=.5, kg=2.8, sf=205, sd=.09, hb=600, hd=.016, od=.13, cd=.07, chz=1500, tom=76, seed=2),
    "BOOM BAP": dict(kf=(150, 56), kb=.035, kd=.2, kg=2.4, sf=170, sd=.13, sn=1.2, hb=500, hd=.03, soft=5200, seed=3),
    "SYNTHWAVE": dict(kf=(170, 52), kd=.24, sf=165, sd=.24, sn=1.4, hb=520, hd=.03, od=.25, tom=105, cyc=.4, seed=4),
    "DEEP HOUSE": dict(kf=(230, 50), kb=.028, kd=.26, kg=1.8, sf=200, sd=.08, hb=620, hd=.022, od=.2, cd=.1, chz=1200, seed=5),
    "TECH HOUSE": dict(kf=(280, 52), kb=.022, kd=.22, kg=2.6, sf=230, sd=.06, hb=700, hd=.016, od=.14, cd=.06, chz=1700, seed=6),
    "HARD TECHNO": dict(kf=(320, 46), kb=.045, kd=.38, kg=7., sf=210, sd=.1, hb=760, hd=.02, od=.16, cd=.09, tom=70, seed=7),
    "MINIMAL": dict(kf=(200, 50), kd=.16, kg=1.5, sf=320, sd=.03, sn=.7, hb=820, hd=.009, od=.07, cd=.03, chz=2200, tom=130, cyc=.14, seed=8),
    "DRUM AND BASS": dict(kf=(240, 60), kb=.018, kd=.14, kg=3., sf=215, sd=.12, sn=1.3, hb=640, hd=.02, od=.13, seed=9),
    "REGGAETON": dict(kf=(180, 54), kd=.22, kg=2.2, sf=260, sd=.07, hb=560, hd=.02, od=.12, cd=.06, chz=1400, tom=120, seed=10),
    "AFRO BEATS": dict(kf=(160, 58), kd=.2, kg=1.6, sf=290, sd=.05, sn=.8, hb=580, hd=.018, od=.15, cd=.07, tom=140, seed=11),
    "AMAPIANO": dict(kf=(150, 50), kd=.18, kg=1.5, sf=310, sd=.05, sn=.7, hb=660, hd=.016, od=.12, tom=62, seed=12),
    "ELECTRO": dict(kf=(200, 48), kb=.035, kd=.42, kg=1.6, sf=185, sd=.14, hb=540, hd=.022, od=.24, cd=.09, chz=1100, seed=13),
    "LOFI TAPE": dict(kf=(140, 58), kd=.18, kg=2., sf=180, sd=.11, hb=480, hd=.026, od=.15, soft=3400, crush=2, seed=14),
    "EIGHT BITS": dict(kf=(420, 60), kb=.05, kd=.13, kg=8., sf=330, sd=.06, hb=900, hd=.014, od=.08, cd=.05, cyc=.2, crush=4, seed=15),
    "INDUSTRIAL": dict(kf=(300, 40), kb=.05, kd=.34, kg=11., sf=140, sd=.2, sn=1.6, hb=330, hd=.05, od=.35, cd=.14, chz=800, tom=55, cyc=.5, crush=2, seed=16),
    "DISCO": dict(kf=(170, 62), kd=.17, kg=1.7, sf=200, sd=.15, sn=1.2, hb=530, hd=.028, od=.28, cd=.1, tom=110, cyc=.45, seed=17),
    "PHONK": dict(kf=(190, 44), kd=.55, kg=5., sf=195, sd=.1, hb=600, hd=.015, od=.12, cd=.08, tom=80, soft=7000, crush=2, seed=18),
    "VAPOR": dict(kf=(140, 50), kb=.04, kd=.34, kg=1.6, sf=150, sd=.3, sn=1.1, hb=470, hd=.04, od=.32, cd=.18, chz=1000, cyc=.5, soft=4600, seed=19),
}


def packs():
    for cat, title, pat, n, secs, loop, skip, want in REC:
        print("  ", title)
        try:
            zs = folder("VCSL", pat, n, secs, loop, skip, want=want)
            yield cat, title, title[:8].strip(), "inst", C_V, "CC0", slot(title[:8].strip(), zs)
        except (SystemExit, AssertionError, ValueError, IndexError) as e:
            print("     left out:", repr(e)[:120])
    for title, a in (("DNB BASS", "bass_dnb_f"), ("DROP BASS", "bass_drop_c"), ("HARD BASS", "bass_hard_c"), ("HIT BASS", "bass_hit_c"), ("VOXY HIT", "bass_voxy_hit_c")):
        x, r = G.single(a, 3)
        yield "bass", title, title[:8].strip(), "inst", C_S, "CC0", slot(title[:8].strip(), [(tail(x, 3, .3), r, 0, 127, None)])
    for cat, title, a, secs in (("strings", "GUITAR FIFTHS", "guit_e_fifths", 5), ("strings", "GUITAR HARMONICS", "guit_harmonics", 4), ("chords", "GUITAR MINOR 9", "guit_em9", 6.5), ("strings", "GUITAR SLIDE", "guit_e_slide", 4),
                                ("pads", "GLASS HUM", "ambi_glass_hum", 6), ("pads", "HAUNTED HUM", "ambi_haunted_hum", 6), ("pads", "SOFT BUZZ", "ambi_soft_buzz", 6), ("pads", "LUNAR LAND", "ambi_lunar_land", 6.5),
                                ("keys", "AMBIENT PIANO", "ambi_piano", 6), ("fx", "DARK WOOSH", "ambi_dark_woosh", 5), ("fx", "SAUNA", "ambi_sauna", 6), ("fx", "CINEMA BOOM", "misc_cineboom", 6)):
        x = load("sample-pi", f"/{a}\\.flac$", secs)
        try:
            r = round(hz_to_midi(detect_hz(list(x), SR)))
        except Exception:
            r = 60
        yield cat, title, title[:8].strip(), "inst", C_S, "CC0", slot(title[:8].strip(), [(tail(x, secs, .3), r if 24 <= r <= 96 else 60, 0, 127, None)])
    for cat, title, ns, secs, f, loop in SYN:
        zs = []
        while sum(int(secs * SR) + 2 for _ in ns) > ROOM:
            secs *= .97
            loop = loop and (loop[0], secs - .02, min(loop[2], loop[0] - .05))
        for m in ns:
            x = np.nan_to_num(ar(f(hz(m), secs), .003 if cat in ("bass", "chords", "mallets", "strings", "keys", "fx") or not loop else .05 if cat == "pads" else .008, 0 if loop else .08))
            if loop:
                x, l2 = looped(x, *loop)
                zs.append((x, m, None, None, l2))
            else:
                zs.append((tail(x, secs, .12), m, None, None, None))
        yield cat, title, title[:8].strip(), "inst", ME, "CC0", slot(title[:8].strip(), zs)
    for title, a in KITS.items():
        yield "drums", title, title[:8].strip(), "kit", ME, "CC0", kit(title[:8].strip(), drums(**a))
    v = lambda p: load("VCSL", p)
    K = {"ORCHESTRA": ("perc", ["Bass Drum 1/", "Bass Drum 2/", "Snare Drum, Modern 1/", "Slapstick/", "Hi-Hat Cymbal/", "Suspended Cymbal 1/", "Triangles/", "Claves/", "Snare Drum, Modern 2/", "Tom 1/Mallet/", "Tom 2/Mallet/", "Clash Cymbals 1/", "Suspended Cymbal 2/", "Sleigh Bells/", "Woodblock/", "Cowbells/"]),
         "MARCHING": ("drums", ["Bass Drum 3 - Legacy/", "Bass Drum 2/", "drum3_marching/", "Claps/", "Hi-Hat Cymbal/", "Clash Cymbals 2/", "Shaker, Small/", "Slapstick/", "Snare Drum, Rope Tension/Low/", "tenor_lower/", "tenor_higher/", "Clash Cymbals 1/", "Suspended Cymbal 1/", "Tambourine 2/", "Snare Drum, Rope Tension/Hi/", "Brake Drum/"]),
         "METAL SHOP": ("perc", ["Anvil/", "Brake Drum/", "Cowbells/", "Ratchet/", "Finger Cymbals/", "Bell Tree/Stroke/", "Triangles/", "Agogo Bells/", "Flexatone/", "Gong 1/", "Hand Bells, Nepalese/", "Clash Cymbals 2/", "Suspended Cymbal 2/", "Sleigh Bells/", "Slit Drum/", "Vibraslap/"]),
         "WOOD AND SKIN": ("perc", ["Slit Drum/", "Frame Drum/", "Bongos/", "Claps/", "Woodblock/", "Guiro/", "Shaker, Large/", "Claves/", "Darbuka/", "Conga/", "Bongos/", "Vibraslap/", "Tambourine 2/", "Cabasa/", "Darbuka/", "Slapstick/"]),
         "LIVE ROOM": ("drums", ["Bass Drum 2/", "Bass Drum 1/", "Snare Drum, Modern 3/", "Claps/", "Hi-Hat Cymbal/", "Suspended Cymbal 2/", "Shaker, Small/", "Claves/", "Snare Drum, Modern 1/", "Tom 1/Stick/", "Tom 2/Stick/", "Clash Cymbals 2/", "Suspended Cymbal 1/", "Tambourine 1/", "Conga/", "Cowbells/"])}
    for title, (cat, L) in K.items():
        tree("VCSL", "Claps/")
        out, seen = [], {}
        for d in L:
            fs = [f for f in G.TREES["VCSL"] if "/" + d in f and f.endswith(".wav")]
            loud = [f for f in fs if re.search(r"(vl?[3-9]|_ff?f?)(_|\.)", f.lower())] or fs
            i = seen[d] = seen.get(d, -1) + 1
            out.append(v(re.escape(loud[(i * max(1, len(loud) // 2)) % len(loud)]) + "$"))
        yield cat, title, title[:8].strip(), "kit", C_V, "CC0", kit(title[:8].strip(), out)
    import gen_banques_fm2
    yield from gen_banques_fm2.packs()


def main():
    idx = json.loads((OUT / "index.json").read_text())
    L = {p["name"]: p for p in idx["packs"]}
    for cat, title, n8, kind, by, lic, b in packs():
        f = re.sub(r"[^a-z0-9]+", "-", title.lower()).strip("-") + ".bin"
        (OUT / f).write_bytes(b)
        L[title] = dict(cat=cat, name=title, short=n8, kind=kind, file=f, size=len(b), sha=hashlib.sha256(b).hexdigest(), by=by, licence=lic)
        print(f"{cat:8s}{title:18s}{kind:5s}{len(b):6d}")
    (OUT / "index.json").write_text(json.dumps(dict(v=1, packs=list(L.values())), ensure_ascii=False, indent=1) + "\n")
    print(len(L), "packs")


if __name__ == "__main__":
    main()
