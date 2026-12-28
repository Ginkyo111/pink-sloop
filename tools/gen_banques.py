#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The sound packs of the app's BANKS page -> banques/ (index.json, *.bin).

  tools/gen_banques.py SOURCES OUT

SOURCES holds clones of the libraries used, every one free to share:
  VCSL       https://github.com/sgossner/VCSL           CC0 1.0 (Versilian Studios)
  sample-pi  https://github.com/alex-esc/sample-pi      CC0 1.0 (the samples of Sonic Pi)
  sampled    https://github.com/oramics/sampled         DM/CR-78, DM/MRK-2: "Public Domain" there
The kits TRAP 808 and CLUB 9 are synthesised here, the FM6 voices are written here (gen_banques_fm.py): CC0 too.
A sample pack is a user slot as in flash (header at 0, ADPCM at 512: web/EDITOR_PROTOCOL.md), an FM6 pack n x 128 bytes.
"""
import hashlib
import json
import re
import struct
import subprocess
import sys
import zlib
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).parent))
from sampleio import SLOT_HDR_LEN, SLOT_MAX_DATA, detect_hz, hz_to_midi, ima_encode, key_split  # noqa: E402
import gen_banques_fm  # noqa: E402

SR = 22050
SRC, OUT = Path(sys.argv[1]), Path(sys.argv[2])
ROOM = 2 * SLOT_MAX_DATA - 64
LANES = ["KICK", "KICK 2", "SNARE", "CLAP", "HAT", "OPEN HAT", "PEDAL", "RIM", "SNARE 2", "LOW TOM", "HI TOM", "CRASH",
         "RIDE", "SHAKER", "CONGA", "COWBELL"]
GM = [36, 35, 38, 39, 42, 46, 44, 37, 40, 43, 48, 49, 51, 70, 63, 56]
rng = np.random.default_rng(808)


# ---- sound
def tree(repo, pat):
    """one file of a clone, by regex on its path (fetched when it is not there)"""
    fs = TREES.setdefault(repo, subprocess.run(["git", "-c", "core.quotepath=off", "-C", SRC / repo, "ls-tree", "-r",
                                                "--name-only", "HEAD"], capture_output=True, text=True).stdout.split("\n"))
    m = [f for f in fs if re.search(pat, f)]
    if not m:
        raise SystemExit(f"{repo}: no {pat}")
    p = SRC / repo / m[0]
    if not p.exists():
        subprocess.run(["git", "-c", "gc.auto=0", "-C", SRC / repo, "checkout", "-q", "HEAD", "--", m[0]], check=True)
    return p


TREES = {}


def load(repo, pat, secs=8.0):
    b = subprocess.run(["ffmpeg", "-v", "error", "-i", tree(repo, pat), "-t", str(secs + 1), "-ac", "1", "-ar", str(SR), "-f", "f32le", "-"],
                       capture_output=True, check=True).stdout
    x = np.frombuffer(b, "<f4").astype(float)
    pk = np.abs(x).max()
    a = int(np.argmax(np.abs(x) > .03 * pk))
    x = x[max(0, a - 30):][:int(secs * SR)]
    return x / max(1e-9, np.abs(x).max())


def tail(x, secs, fade=.25):
    """at most secs, and no longer than it sounds; the end faded"""
    x = x[:int(secs * SR)].copy()
    env = np.convolve(np.abs(x), np.ones(256) / 256, "same")
    on = np.nonzero(env > .004 * np.abs(x).max())[0]
    x = x[:min(len(x), (on[-1] if len(on) else 0) + 400)]
    n = max(40, int(len(x) * fade))
    x[-n:] *= np.cos(np.linspace(0, np.pi / 2, n)) ** 2
    return x


def pitch(x, semi):
    n = int(len(x) / 2 ** (semi / 12))
    return np.interp(np.arange(n) * 2 ** (semi / 12), np.arange(len(x)), x)


def lp(x, hz, q=.707, kind="lp"):
    """a biquad (RBJ)"""
    w = 2 * np.pi * min(hz, SR * .49) / SR
    al, c = np.sin(w) / (2 * q), np.cos(w)
    b = {"lp": [(1 - c) / 2, 1 - c, (1 - c) / 2], "hp": [(1 + c) / 2, -(1 + c), (1 + c) / 2], "bp": [al, 0, -al]}[kind]
    a = [1 + al, -2 * c, 1 - al]
    from scipy.signal import lfilter
    return lfilter(np.array(b) / a[0], np.array(a) / a[0], x)


def dirt(x):
    """through an old sampler: dull, 11 kHz, 10 bits, pushed"""
    x = lp(x, 5200)
    y = np.repeat(x[::2], 2)[:len(x)]
    y = np.round(np.tanh(1.7 * y / np.abs(y).max()) * 511) / 511
    return lp(y, 6800)


def t_(s):
    return np.arange(int(s * SR)) / SR


def noise(s):
    return rng.uniform(-1, 1, int(s * SR))


def body(s, f0, f1, bend, dec, h=0.):
    """a sine that falls from f0 to f1"""
    t = t_(s)
    f = f1 + (f0 - f1) * np.exp(-t / bend)
    p = 2 * np.pi * np.cumsum(f) / SR
    return (np.sin(p) + h * np.sin(2 * p)) * np.exp(-t / dec)


def metal(s, base, dec, hp):
    """six squares, as in the old machines"""
    t = t_(s)
    x = sum(np.sign(np.sin(2 * np.pi * base * r * t + r)) for r in (1, 1.342, 1.2312, 1.6532, 1.9523, 2.1523))
    return lp(lp(x, hp, .9, "hp"), hp, .7, "hp") * np.exp(-t / dec)


def norm(x, g=1.):
    return x / np.abs(x).max() * g


def clap(s, dec, hz):
    n, t = lp(noise(s), hz, 1.4, "bp"), t_(s)
    e = sum(np.where(t >= d, np.exp(-(t - d) / .006), 0) for d in (0, .011, .022)) + np.where(t >= .031, np.exp(-(t - .031) / dec), 0)
    return n * e


def trap808():
    sn = lambda f, d, z: norm(norm(body(.35, f * 1.6, f, .012, .09)) * .7 + norm(lp(noise(.35), 1800, .7, "hp") * np.exp(-t_(.35) / d)) * z)
    return [norm(np.tanh(1.9 * body(1.25, 190, 46, .028, .5))), norm(np.tanh(3.2 * body(.62, 240, 58, .02, .2))), sn(180, .075, .8),
            norm(clap(.42, .085, 1150)), norm(metal(.09, 540, .022, 7000)), norm(metal(.5, 540, .16, 6500)), norm(metal(.16, 540, .045, 7000)),
            norm(body(.05, 1700, 1667, .01, .012) + .6 * body(.05, 460, 455, .01, .012)), sn(235, .13, 1.1),
            norm(body(.42, 120, 84, .05, .16)), norm(body(.32, 215, 160, .05, .12)), norm(metal(.95, 420, .33, 4300)),
            norm(metal(.5, 610, .2, 5200)), norm(lp(noise(.07), 6000, .8, "hp") * np.hanning(int(.07 * SR))),
            norm(body(.24, 380, 330, .03, .08)), norm(sum(np.sign(np.sin(2 * np.pi * f * t_(.34))) for f in (540, 800)) * np.exp(-t_(.34) / .09))]


def club9():
    k = lambda f, d: norm(np.tanh(2.4 * body(.45, f, 52, .032, d)) + .25 * np.r_[lp(noise(.012), 2500, .7, "lp"), np.zeros(int(.45 * SR) - int(.012 * SR))])
    sn = lambda f, d: norm(norm(body(.3, f * 1.9, f, .02, .07)) * .6 + norm(lp(lp(noise(.3), 7500), 900, .7, "hp") * np.exp(-t_(.3) / d)) * .9)
    hat = lambda s, d: norm(lp(.6 * metal(s, 690, d, 6200) + 1.1 * noise(s) * np.exp(-t_(s) / d), 6500, .8, "hp"))
    tom = lambda f: norm(np.tanh(1.6 * body(.4, f * 1.7, f, .04, .16)) + .06 * noise(.4) * np.exp(-t_(.4) / .05))
    return [k(280, .15), k(210, .24), sn(185, .1), norm(clap(.36, .07, 1500)), hat(.08, .02), hat(.42, .16), hat(.15, .045),
            norm(np.tanh(3 * (body(.06, 1000, 980, .01, .014) + .7 * body(.06, 520, 500, .01, .014)))), sn(225, .16), tom(78), tom(135),
            norm(lp(.5 * metal(.9, 390, .32, 3500) + noise(.9) * np.exp(-t_(.9) / .3), 3200, .7, "hp")), norm(metal(.6, 830, .24, 4600)),
            norm(lp(noise(.08), 5200, .9, "hp") * np.hanning(int(.08 * SR))), norm(body(.24, 420, 300, .03, .08, .2)),
            norm(sum(np.sin(2 * np.pi * f * t_(.3)) for f in (587, 845, 1240)) * np.exp(-t_(.3) / .07))]


# ---- a slot
def slot(name, zones):
    """zones: (float samples, root, lo, hi, loop or None = (start, end))"""
    zs, data = [], bytearray()
    for x, root, lo, hi, loop in zones:
        s = [int(v) for v in np.clip(x / np.abs(x).max() * 30000, -32768, 32767)]
        ls, le = loop or (0, len(s) - 1)
        adp, st = ima_encode(s, ls)
        zs.append([len(data), len(s), ls, le, root, st, lo, hi, 2 if loop else 0])
        data += adp
    assert len(data) <= SLOT_MAX_DATA and 1 <= len(zs) <= 16, (name, len(data), len(zs))
    zs.sort(key=lambda z: z[4])
    for z, (lo, hi) in zip(zs, key_split([z[4] for z in zs])):
        if z[6] is None:
            z[6], z[7] = lo, hi
    zb = b"".join(struct.pack("<5I2h4B", o, n, ls, le, 32768, r * 16, st[0], st[1], lo, hi, lp_) for o, n, ls, le, r, st, lo, hi, lp_ in zs)
    hdr = struct.pack("<IHBB8sII8x", 0x504D5346, 1, len(zs), 0, name[:8].encode().ljust(8, b"\0"), len(data), zlib.crc32(data)) + zb
    return hdr.ljust(SLOT_HDR_LEN, b"\0").ljust(512, b"\xff") + bytes(data)


def kit(name, sounds):
    """16 sounds in LANES' order; too long together: the longest are cut first"""
    lim = 2.
    while sum(min(len(s), int(lim * SR)) + 2 for s in sounds) > ROOM:
        lim *= .97
    return slot(name, [(tail(s, lim), n, n, n, None) for s, n in zip(sounds, GM)])


def looped(x, a, z, fade):
    """[a, z) goes round: its end crossfaded into what comes before its start"""
    a, z, f = int(a * SR), int(z * SR), int(fade * SR)
    x = x[:z].copy()
    w = np.linspace(0, 1, f)
    x[z - f:z] = x[z - f:z] * np.sqrt(1 - w) + x[a - f:a] * np.sqrt(w)
    return x, (a, z - 1)


NOTE = {n: i for i, n in enumerate("C C# D D# E F F# G G# A A# B".split())}


def tune(x, root, tag):
    """its fine pitch put right, where it is heard clearly"""
    m = hz_to_midi(detect_hz(list(x), SR))
    off = (m - root + 6) % 12 - 6
    print(f"    {tag[-46:]:46s} {m:6.2f} -> {root}  {off:+.2f}{'' if abs(off) < .85 else '  (left as it is)'}")
    return pitch(x, -off) if .04 < abs(off) < .85 else x


def tuned(repo, pats, secs, loop=None, octave=2, skip=0.):
    """one zone a file: its note from the name (VCSL's middle C is mostly C3: octave 2)"""
    zs = []
    for p in pats:
        x = load(repo, p, max(secs, 2.) + (1 if loop else 0))
        nm = re.search(r"(?<![A-Za-z])([A-G]#?)(-?\d)", tree(repo, p).name)
        root = (int(nm[2]) + octave) * 12 + NOTE[nm[1]]
        x = tune(x, root, tree(repo, p).name)
        if skip:                                          # a slow swell: from where it is loud
            x = x[int(skip * SR):].copy()
            x[:1500] *= np.linspace(0, 1, 1500)
        if loop:
            x, lo = looped(x, *loop)
            zs.append((x, root, None, None, lo))
        else:
            zs.append((tail(x, secs, .4), root, None, None, None))
    return zs


def single(n, secs):
    x = load(SP, f"/{n}\\.flac$", 8)
    root = round(hz_to_midi(detect_hz(list(x), SR)))
    return tune(x, root, n)[:int(secs * SR)], root


V, SP, OR = "VCSL", "sample-pi", "sampled"
sp = lambda *a: [load(SP, f"/{n}\\.flac$") for n in a]
C_V, C_S = "VCSL, Versilian Studios", "Sonic Pi, freesound.org"


def packs():
    yield "drums", "TRAP 808", "TRAP808", "kit", "Pink Sloop", "CC0", kit("TRAP808", trap808())
    yield "drums", "CLUB 9", "CLUB9", "kit", "Pink Sloop", "CC0", kit("CLUB9", club9())
    o = lambda n, *a: load(OR, f"DM/{n}/samples/{a[0]}\\.wav$")
    c = lambda n: o("CR-78", n)
    yield "drums", "RHYTHM 78", "RHYTHM78", "kit", "oramics/sampled", "Public Domain", kit("RHYTHM78", [
        c("kick-accent"), c("kick"), c("snare-accent"), c("tamb-short"), c("hihat"), c("hihat-metal"), c("hihat-accent"), c("rim"), c("snare"),
        c("bongo-l"), c("bongo-h"), c("cymbal"), c("tamb-long"), c("guiro-short"), c("conga-l"), c("cowbell")])
    m = lambda n: o("MRK-2", n)
    yield "drums", "RHYTHM KING", "RHYKING", "kit", "oramics/sampled", "Public Domain", kit("RHYKING", [
        m("kick"), pitch(m("kick"), -4), m("snare"), pitch(m("snare"), 5), m("hihat-closed"), m("hihat-open"), pitch(m("hihat-closed"), -3), m("clave"),
        pitch(m("snare"), -4), m("tom"), pitch(m("tom"), 5), m("cymball-long"), m("cymball-short"), pitch(m("hihat-closed"), 4), m("bongo"), m("block")])
    yield "drums", "DUSTY LOFI", "DUSTY", "kit", C_S, "CC0", kit("DUSTY", [dirt(x) for x in sp(
        "drum_bass_hard", "bd_boom", "drum_snare_hard", "perc_snap", "drum_cymbal_closed", "drum_cymbal_open", "drum_cymbal_pedal", "elec_wood",
        "sn_dolf", "drum_tom_lo_hard", "drum_tom_mid_hard", "drum_splash_hard", "drum_cymbal_soft", "vinyl_scratch", "drum_tom_hi_soft", "drum_cowbell")])
    yield "drums", "STUDIO", "STUDIO", "kit", C_S, "CC0", kit("STUDIO", sp(
        "drum_heavy_kick", "drum_bass_soft", "drum_snare_hard", "perc_snap2", "drum_cymbal_closed", "drum_cymbal_open", "drum_cymbal_pedal", "elec_tick",
        "drum_snare_soft", "drum_tom_lo_hard", "drum_tom_hi_hard", "drum_splash_hard", "drum_cymbal_soft", "elec_flip", "drum_tom_mid_soft", "drum_cowbell"))
    yield "drums", "TECHNO", "TECHNO", "kit", C_S, "CC0", kit("TECHNO", sp(
        "bd_tek", "bd_klub", "sn_dub", "elec_snare", "elec_tick", "elec_cymbal", "elec_blip", "elec_plip", "elec_filt_snare", "elec_fuzz_tom",
        "elec_blup", "perc_impact1", "elec_triangle", "elec_flip", "elec_pop", "elec_ping"))
    yield "drums", "HOUSE", "HOUSE", "kit", C_S, "CC0", kit("HOUSE", sp(
        "bd_haus", "bd_fat", "sn_generic", "sn_zome", "drum_cymbal_closed", "drum_cymbal_open", "drum_cymbal_pedal", "elec_wood", "elec_hi_snare",
        "bd_zum", "elec_bong", "drum_splash_soft", "elec_cymbal", "elec_twip", "perc_till", "perc_bell"))
    yield "drums", "GLITCH", "GLITCH", "kit", C_S, "CC0", kit("GLITCH", sp(
        "elec_hollow_kick", "glitch_bass_g", "glitch_perc3", "glitch_perc2", "mehackit_robot1", "mehackit_robot3", "mehackit_robot6", "elec_plip",
        "elec_lo_snare", "glitch_perc1", "glitch_perc4", "glitch_robot2", "glitch_robot1", "mehackit_phone1", "glitch_perc5", "elec_twang"))
    yield "perc", "TABLA", "TABLA", "kit", C_S, "CC0", kit("TABLA", sp(
        "tabla_ghe1", "tabla_ghe5", "tabla_na", "tabla_na_s", "tabla_ke1", "tabla_na_o", "tabla_ke3", "tabla_te1", "tabla_te2", "tabla_ghe3",
        "tabla_ghe8", "tabla_dhec", "tabla_tun1", "tabla_tas1", "tabla_tun3", "tabla_re"))
    v = lambda p: load(V, p)
    yield "perc", "LATIN HANDS", "LATIN", "kit", C_V, "CC0", kit("LATIN", [
        v("Tumba_HitN_v4_rr1"), v("Tumba_HitFM_v4_rr1"), v("Conga_HitN_v3_rr1"), v("Quinto_HitFM1_v2_rr1"), v("ShakerHighFaster_Down_rr1"), v("guiro_long\\."),
        v("Cabasa1_Hit_rr1"), v("Claves1_Hit_v3"), v("Quinto_HitN_v3_rr1"), v("BongoL_Hit1_v3_rr1"), v("BongoH_Hit1_v3_rr1"), v("Agogo_High_v3"),
        v("Agogo_Low_v2"), v("ShakerLowFaster_Up_rr1"), v("Conga_HitFM_v2_rr1"), v("Cowbell1_Normal_v3")])
    yield "perc", "DESERT", "DESERT", "kit", C_V, "CC0", kit("DESERT", [
        v("HDrumL_Hit_v3_rr1"), v("HDrumL_HitMuted_v3_rr1"), v("Darbuka_1_hit_vl2_rr1"), v("Darbuka_2_hit_vl2_rr1"), v("Tamb1_Hit_v2"), v("Tamb1_Shake_rr1"),
        v("Shaker_Slap_rr1"), v("Darbuka_4_hit_vl2_rr1"), v("Darbuka_3_hit_vl2_rr1"), v("HDrumS_Hit_v3_rr1"), v("HDrumS_HitMuted_v3_rr1"), v("vibraslap_rr1"),
        v("Tamb1_Roll_v2"), v("ShakerDouble_Down_rr1"), v("Darbuka_5_hit_vl2_rr1"), v("wood_click_ff")])
    yield "perc", "CAJON", "CAJON", "kit", C_V, "CC0", kit("CAJON", [
        v("Cajon_hit1_fff_rr1"), v("Cajon_hit1_f_rr1"), v("Cajon_hit3_f_rr1"), v("Cajon_hit2_f_rr1"), v("Cajon_hit2_pp_rr1"), v("Tamb1_Hit_v1"), v("Cajon_hit3_p_rr1"),
        v("wood_click_f_rr1"), v("Cajon_hit3_mp_rr1"), v("BongoL_Hit1_v2_rr1"), v("BongoH_Hit1_v2_rr1"), v("Tamb1_Roll_v1"), v("Tamb1_Shake_rr2"),
        v("ShakerDouble_Up_rr1"), v("Conga_HitN_v2_rr1"), v("Cowbell2_Normal_v2")])

    def inst(cat, title, n8, zones, by=C_V):
        print("  ", title)
        return cat, title, n8, "inst", by, "CC0", slot(n8, zones)
    one = lambda n, secs: [(lambda x, r: (tail(x, secs, .3), r, 0, 127, None))(*single(n, secs))]
    yield inst("bass", "WOODSY BASS", "WOODSY", one("bass_woodsy_c", 3), C_S)
    yield inst("bass", "THICK BASS", "THICKBAS", one("bass_thick_c", 3), C_S)
    yield inst("bass", "TRANCE BASS", "TRANCEBS", one("bass_trance_c", 3), C_S)
    yield inst("bass", "VOXY BASS", "VOXYBASS", one("bass_voxy_c", 3), C_S)
    H = lambda pre, notes, suf: [pre + n + suf for n in notes.split()]
    yield inst("keys", "FM PIANO", "FM PIANO", tuned(V, H("FM Piano/FMPiano_", "C1 C2 C3 C4 C5", "_vl3"), 1.45, octave=1))
    yield inst("keys", "CLAVISYNTH", "CLAVISYN", tuned(V, H("Clavisynth_", "C0 C1 C2 C3 C4", "_vl3"), 1.45, octave=3))
    yield inst("keys", "HARPSICHORD", "HARPSICH", tuned(V, H("Harpsi2_Normal_", "C1 C2 C3 C4 C5", "_rr1"), 1.45))
    yield inst("keys", "PIPE ORGAN", "ORGAN", tuned(V, H("Rode_Man3Open_", "C2 C3 C4 C5", "\\.wav"), 1.8, (.7, 1.75, .3)))
    yield inst("mallets", "KALIMBA", "KALIMBA", tuned(V, H("Mbira6_Normal_MainSpirit_", "B2 F#3 B3 D#4 F#4 B4", "_"), 1.2))
    yield inst("mallets", "MARIMBA", "MARIMBA", tuned(V, H("Marimba_hit_Outrigger_", "C2 F3 C4 F5 C6", "_loud"), 1.4))
    yield inst("mallets", "BALAFON", "BALAFON", tuned(V, H("EthnicXylo_hardM_", "C#3 F3 C4 F4 C5 F5", "_vl3"), 1.1))
    yield inst("mallets", "CHIMES", "CHIMES", tuned(V, H("Hand Chimes/.*sus_", "C3 C4 C5 C6", "_r01"), 1.8))
    yield inst("mallets", "TUBULAR BELLS", "TUBULAR", tuned(V, H("Tubular Bells 1/chimes_", "C3 F#3 C4", "_f"), 2.4))
    yield inst("strings", "HARP", "HARP", tuned(V, H("KSHarp_", "D2 E3 D4 C5 B5", "_f"), 1.45, octave=1))
    yield inst("strings", "DAN TRANH", "DANTRANH", tuned(V, H("Dan Tranh/.*", "B1 B2 B3 B4", "_ff_1"), 1.8))
    yield inst("strings", "STRUMSTICK", "STRUMSTK", tuned(V, H("Strumstick_Finger_Str\\d_Main_", "D2 A2 D3 A3", "_vl3"), 1.8))
    yield inst("winds", "TENOR SAX", "TENORSAX", tuned(V, H("BrettTenor_NV_Main_", "C2 A#2 A#3 C5", "_vl3"), 1.8, (.75, 1.75, .3)))
    yield inst("winds", "HARMONICA", "HARMONIC", tuned(V, H("Special20-C/.*Special20_Normal_", "C3 C4 C5 C6", "\\.wav"), 1.8, (.6, 1.7, .3)))
    yield inst("winds", "OCARINA", "OCARINA", tuned(V, H("StdOcarina_SusVib_", "A3 E4 C5", "\\.wav"), 2.3, (.9, 2.3, .4)))
    yield inst("pads", "WINE GLASS", "WINEGLAS", tuned(V, ["glass1_D#4_Slow_1_Main", "glass3_A#4_Slow_1_Main"], 4.8, (1., 2.9, .8), skip=1.6))
    for title, n, a, z, fade in (("CHOIR", "ambi_choir", .55, 1.45, .3), ("DEEP DRONE", "ambi_drone", 1.6, 4., 1.)):
        x, root = single(n, 8)
        print("  ", title, round(len(x) / SR, 2), "s")
        x, lo = looped(x, a, min(z, len(x) / SR), fade)
        yield "pads", title, title.split()[-1], "inst", C_S, "CC0", slot(title.split()[-1], [(x, root, 0, 127, lo)])


def main():
    OUT.mkdir(exist_ok=True)
    for f in OUT.glob("*.bin"):
        f.unlink()
    L = []
    for cat, title, n8, kind, by, lic, b in list(packs()) + gen_banques_fm.packs():
        f = re.sub(r"[^a-z0-9]+", "-", title.lower()).strip("-") + ".bin"
        (OUT / f).write_bytes(b)
        L.append(dict(cat=cat, name=title, short=n8, kind=kind, file=f, size=len(b), sha=hashlib.sha256(b).hexdigest(), by=by, licence=lic))
        print(f"{cat:8s}{title:16s}{kind:5s}{len(b):6d}")
    (OUT / "index.json").write_text(json.dumps(dict(v=1, packs=L), ensure_ascii=False, indent=1) + "\n")


if __name__ == "__main__":
    main()
    import gen_banques_plus
    gen_banques_plus.main()
