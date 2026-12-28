# SPDX-License-Identifier: GPL-3.0-only
"""48 more six-operator voices of Pink Sloop's own (no factory data of any instrument), CC0."""
from gen_banques_fm import E, N, P5
from gen_fm6_patches import pack


def C(d=44, ol=96, a=99, s=0, r=60, **k):
    """a carrier: its attack, its fall, what is left"""
    return E((a, d, max(1, d - 12), r), (99, 70 if s < 70 else 96, s, 0), ol, kvs=k.pop("kvs", 2), **k)


def M(d=50, ol=74, a=99, s=0, r=60, **k):
    return E((a, d, max(1, d - 8), r), (99, 60 if s < 60 else 90, s, 0), ol, kvs=k.pop("kvs", 4), **k)


V = dict(lfs=34, lfd=45, lpmd=7, lfw=4, lpms=2)
Z = dict(lpms=0)
plucks = lambda: [
    P5("SUN PLUCK", C(50), M(58, 80), C(54, 84, fc=2, det=10), M(62, 70, fc=3), fb=3, **Z), P5("NEEDLE", C(56), M(70, 86, fc=5), C(58, 78, fc=3, det=9), M(72, 70, fc=9), fb=4, **Z),
    P5("GLASS DROP", C(48, fc=2), M(66, 66, fc=7), C(46, 82, fc=4, det=10), M(60, 54, fc=5), fb=0, **Z), P5("BUBBLE", C(60), M(74, 84, fc=0, ff=50), C(62, 80), M(70, 70, fc=1), fb=2, pr=(94, 80, 99, 99), pl=(62, 50, 50, 50), **Z),
    P5("LOFI HARP", C(46), M(54, 66, fc=2), C(48, 82, det=9), M(58, 60, fc=4), fb=1, **Z), P5("CLOCKWORK", C(62, fc=3), M(74, 74, fc=11), C(66, 82, fc=1), M(78, 80, fc=7), fb=5, **Z),
    P5("BANJO BOX", C(52), M(48, 80, fc=3), C(54, 88, fc=2, det=9), M(56, 78, fc=5), fb=5, **Z), P5("ZEN STRING", C(44), M(50, 72, fc=1, ff=1), C(46, 80, fc=1, det=10), M(60, 70, fc=6), fb=2, pr=(88, 80, 99, 99), pl=(53, 50, 50, 50), **Z)]
brass = lambda: [
    P5("GOLD BRASS", C(60, 97, 70, 96), M(48, 81, 58, 88), C(60, 92, 66, 96, det=10), M(46, 79, 54, 86), fb=5, **V), P5("TINY HORNS", C(60, 96, 74, 95), M(50, 76, 62, 84), C(60, 84, 70, 95, fc=1, ff=50), M(50, 70, 60, 80), fb=4, **V),
    P5("STAB BRASS", C(52, 97, 80, 0), M(54, 84, 70, 0), C(52, 92, 78, 0, det=11), M(56, 82, 68, 0), fb=6, **Z), P5("TUBA LOW", C(60, 98, 66, 95), M(46, 70, 52, 80), C(60, 80, 64, 95, fc=0), M(46, 66, 50, 76), fb=3, **Z),
    P5("MUTE HORN", C(60, 96, 76, 95), M(60, 78, 74, 90, fc=3), C(60, 74, 72, 95), M(60, 72, 70, 88, fc=5), fb=2, **V), P5("SYNTH SECT", C(60, 96, 78, 96), M(54, 80, 66, 88), C(60, 94, 76, 96, det=12), M(52, 80, 64, 88, det=4), C(60, 82, 74, 96, fc=2), M(52, 72, 62, 86), fb=6, **V),
    P5("SLOW BRASS", C(60, 96, 48, 97), M(40, 78, 38, 90), C(60, 90, 46, 97, det=10), M(40, 76, 36, 90), fb=5, **V), P5("FANFARE", C(60, 97, 82, 94), M(50, 84, 74, 84), C(60, 90, 80, 94, fc=1, ff=50), M(50, 80, 72, 82, fc=1, ff=50), fb=6, **V)]
strings = lambda: [
    P5("BOW STRING", C(60, 95, 58, 96), M(60, 74, 56, 92), C(60, 90, 56, 96, det=11), M(60, 72, 54, 92, fc=2), fb=5, **V), P5("SILK SECT", C(60, 94, 46, 97), M(60, 66, 44, 93, fc=2), C(60, 92, 44, 97, det=12), M(60, 66, 42, 93), C(60, 80, 44, 97, fc=2, det=4), M(60, 60, 42, 92), fb=4, **V),
    P5("CELLO FM", C(60, 97, 62, 95), M(60, 76, 58, 90), C(60, 78, 60, 95, fc=2), M(60, 68, 56, 88, fc=3), fb=4, **V), P5("SPICCA FM", C(58, 97, 88, 0), M(62, 80, 84, 0), C(60, 86, 86, 0, det=10), M(64, 76, 84, 0, fc=2), fb=5, **Z),
    P5("AIR STRING", C(60, 93, 40, 97, fc=2), M(60, 58, 38, 92), C(60, 90, 38, 97, det=11), M(60, 60, 36, 92, fc=3), fb=3, **V), P5("DARK SECT", C(60, 96, 44, 97, fc=0), M(60, 72, 40, 90), C(60, 92, 42, 97, det=10), M(60, 66, 38, 90), fb=4, **V),
    P5("TREMBLE", C(60, 95, 60, 96, ams=2), M(60, 72, 56, 90), C(60, 90, 58, 96, det=11, ams=2), M(60, 70, 54, 90, fc=2), fb=5, lfs=44, lamd=50, lfw=4, lpms=0), P5("PHASE STR", C(60, 95, 50, 97, det=1), M(60, 74, 46, 93, det=13), C(60, 95, 48, 97, det=13), M(60, 74, 44, 93, det=2), fb=6, **V)]
organs = lambda: [
    P5("CHAPEL", *[C(60, o, 84, 99, 82, fc=f, det=d) if i % 2 == 0 else M(60, 40, 90, 95, fc=2) for i, (o, f, d) in enumerate(((94, 1, 7), (0, 0, 0), (88, 2, 9), (0, 0, 0), (78, 4, 5), (0, 0, 0)))], fb=1, **Z),
    P5("CLUB ORGAN", C(60, 96, 99, 95, 82), M(70, 74, 99, 60, fc=3), C(70, 84, 99, 40, 82, fc=2), M(74, 70, 99, 0, fc=4), fb=2, **Z), P5("ROCK ORGAN", C(60, 97, 99, 97, 82), M(60, 82, 99, 92), C(60, 88, 99, 97, 82, fc=2, det=9), M(60, 76, 99, 90, fc=3), fb=6, lfs=62, lfd=5, lpmd=5, lfw=4, lpms=2),
    P5("REED ORGAN", C(60, 95, 72, 97, 74), M(60, 76, 80, 95, fc=2), C(60, 86, 70, 97, 74, det=10), M(60, 74, 78, 95, fc=4), fb=3, **Z), P5("ACCORDEON", C(60, 95, 74, 97, 74, det=2), M(60, 78, 82, 95, fc=2), C(60, 95, 72, 97, 74, det=13), M(60, 78, 80, 95, fc=2), C(60, 78, 72, 97, 74, fc=2), M(60, 66, 80, 94, fc=3), fb=3, **Z),
    P5("FLUTE STOP", C(60, 97, 70, 97, 74), M(74, 60, 90, 40, fc=3), C(60, 70, 72, 97, 74, fc=2), M(60, 40, 80, 90), fb=0, **V), P5("CHIP ORGAN", C(60, 97, 99, 99, 85), M(60, 79, 99, 99, 85, fc=2), fb=0, **Z), P5("DOOM ORGAN", C(60, 97, 90, 98, 74, fc=0), M(60, 84, 90, 95, fc=1), C(60, 90, 88, 98, 74, det=11), M(60, 80, 90, 95), fb=7, **Z)]
world = lambda: [
    P5("CLAY DRUM", C(66, fc=0), M(78, 80, fc=0, ff=70), fb=2, pr=(92, 90, 99, 99), pl=(66, 50, 50, 50), **Z), P5("TALK DRUM", C(58, fc=0), M(70, 72), fb=1, pr=(80, 60, 99, 99), pl=(72, 44, 50, 50), **Z),
    P5("MALLET FM", C(58), M(74, 74, fc=4), C(66, 72, fc=4), M(80, 60, fc=9), fb=0, **Z), P5("THUMB PNO", C(52), M(72, 72, fc=5, ff=40), C(60, 66, fc=6, ff=20), M(80, 50, fc=3), fb=1, **Z),
    P5("PAN DRUM", C(46), M(52, 62, fc=2), C(50, 84, fc=2, det=9), M(60, 56, fc=3), fb=0, **Z), P5("REED FLUTE", C(60, 97, 70, 96), M(60, 64, 68, 80), C(74, 60, 90, 0, fc=5, ff=30), M(74, 90, 99, 0, fc=11), fb=5, **V),
    P5("BAG PIPE", C(60, 96, 84, 98, 74), M(60, 84, 88, 95, fc=2), C(60, 80, 82, 98, 74, fc=0, ff=50), M(60, 80, 86, 95, fc=3), fb=5, **Z), P5("GONG TOWN", C(28, 97, fc=0), M(24, 82, fc=0, ff=43), C(32, 88, det=11), M(28, 78, fc=1, ff=73), C(38, 74, fc=2, ff=31), M(36, 72, fc=3, ff=17), fb=3, **Z)]
fx = lambda: [
    P5("ZAP GUN", C(62, 98), M(66, 84, fc=2), fb=6, pr=(70, 60, 99, 99), pl=(96, 34, 50, 50), **Z), P5("ALARM FM", C(60, 97, 99, 97, 80), M(60, 80, 99, 95, fc=3), fb=4, lfs=48, lpmd=80, lfw=3, lpms=5),
    P5("METAL HIT", C(50, 98, fc=1), M(56, 92, fc=3, ff=57), C(54, 88, fc=2, ff=71), M(60, 90, fc=7, ff=13), fb=7, **Z), P5("STATIC", C(60, 96, 90, 96), M(60, 99, 99, 96, fc=13, ff=67), C(60, 80, 90, 96, fc=5), M(60, 99, 99, 96, fc=11, ff=37), fb=7, **Z),
    P5("SPACE CALL", C(40, 96, 60, 80, 44), M(34, 78, 40, 80, fc=1, ff=41), C(40, 86, 50, 80, 44, det=12), M(30, 74, 36, 80, fc=2, ff=9), fb=3, lfs=22, lpmd=60, lfw=4, lpms=4), P5("UNDERWATER", C(44, 97, 66, 88, 50), M(40, 74, 50, 84, fc=0), C(44, 84, 60, 88, 50, det=11), M(38, 70, 44, 84), fb=2, lfs=30, lpmd=40, lfw=4, lpms=3),
    P5("FALLING", C(40, 97, 90, 70, 50), M(44, 76, 90, 60, fc=2), fb=5, pr=(24, 20, 99, 99), pl=(86, 20, 50, 50), **Z), P5("SWARM FM", C(60, 94, 70, 96, det=1), M(60, 86, 70, 94, fc=1, ff=3), C(60, 94, 68, 96, det=13), M(60, 86, 66, 94, fc=1, ff=5), fb=7, lfs=60, lpmd=20, lfw=5, lpms=3)]


def packs():
    fix = lambda g: b"".join(bytes(pack(v)) for v in g())
    return [("fm", t, "FM6", "fm6", "Pink Sloop", "CC0", fix(g)) for t, g in (("FM PLUCKS", plucks), ("FM BRASS", brass), ("FM STRINGS", strings), ("FM ORGANS", organs), ("FM WORLD", world), ("FM EFFECTS", fx))]
