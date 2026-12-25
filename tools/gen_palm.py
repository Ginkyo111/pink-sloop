#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The visualisers' palm crown -> firmware/src/palm.h: a coconut palm modelled in 3D (fronds round the heart, each a rib
bending under its weight with two rows of hanging leaflets), lit by a low sun on the left, drawn 8 times larger and
reduced. 4 bits a pixel: 0 nothing, 1..11 the greens dark to lit, 12..15 the dry browns. usage: gen_palm.py [preview.png]"""
import math
import random
import sys
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw
W, H, AX, AY = 124, 100, 62, 44                     # its size, where the heart is
SS, UNIT = 8, 57.0                                  # a frond's length in pixels
random.seed(11)
polys = []                                          # (depth, points, shade 0..1, brown)


def frond(az, el, length, bend, brown=False):
    ca, sa = math.cos(az), math.sin(az)
    n = 30
    r, y, pts = 0.0, 0.0, []
    for i in range(n + 1):
        t = i / n
        e = el - bend * t ** 1.25
        pts.append((r, y, e, t))
        r += math.cos(e) * length / n
        y += math.sin(e) * length / n
    twist = random.uniform(-0.25, 0.25)
    for i in range(3, n + 1):
        r, y, e, t = pts[i]
        for side in (-1, 1):
            if random.random() < (0.10 if not brown else 0.2):
                continue
            ll = length * 0.27 * min(1, 0.35 + t * 2.6) * (1 - max(0, t - 0.45) ** 1.5 * 1.75) * random.uniform(0.85, 1.1)
            if ll <= 0.02:
                continue
            tr, ty = math.cos(e), math.sin(e)
            hang = 0.38 + 0.5 * t + (0.5 if brown else 0) + side * twist * 0.5
            d = np.array([tr * ca * 0.72 - side * sa * 0.72, ty * 0.72 - hang, tr * sa * 0.72 + side * ca * 0.72])
            d /= np.linalg.norm(d)
            a = np.array([r * ca, y, r * sa])
            m = a + d * ll * 0.55 + np.array([0, 0.015, 0])
            b = a + d * ll + np.array([0, -0.10 * ll, 0])
            up = 0.5 + 0.5 * (math.sin(e) * 0.5 + 0.55 - hang * 0.35)
            sun = 0.5 - 0.5 * (a[0] * 0.75 + d[0] * 0.5)                        # the low sun on the left
            near = 0.5 - a[2] * 0.35
            deep = min(1.0, 0.42 + math.hypot(a[0], a[1], a[2]) * 0.9)         # dark near the heart
            s = (0.16 + 0.36 * up + 0.38 * sun + 0.18 * near) * deep * random.uniform(0.82, 1.16)
            polys.append((a[2] + d[2] * ll * 0.4, (a, m, b), 0.0105 if not brown else 0.011, s, brown))
    for i in range(n):
        r, y, e, t = pts[i]
        r2, y2 = pts[i + 1][:2]
        a, b = np.array([r * ca, y, r * sa]), np.array([r2 * ca, y2, r2 * sa])
        polys.append((a[2] - 0.02, (a, (a + b) / 2, b), 0.016 * (1.25 - t), 0.62 + 0.25 * (0.5 - a[0] * 0.6), brown))


# (leaving angle, turn round the trunk: 0 right, 180 left, 270 towards you; length)
CROWN = [(84, 60, .72), (74, 200, .82), (70, 330, .85), (62, 100, .85), (58, 165, .98), (56, 20, 1.0), (48, 250, .8), (44, 130, .95), (42, 50, .95),
         (36, 185, 1.08), (34, 355, 1.08), (24, 222, 1.0), (22, 318, 1.0), (14, 172, 1.06), (12, 8, 1.06), (0, 205, .98), (-2, 335, .98), (-14, 190, .9), (-16, 350, .9)]
for el, az, ln in CROWN:
    frond(math.radians(az + random.uniform(-6, 6)), math.radians(el + random.uniform(-3, 3)), ln, math.radians(74 + (84 - el) * 0.22 + random.uniform(-7, 7)))
for i, a in enumerate((0.5, 2.3, 3.6, 5.3)):        # dry ones against the trunk
    frond(a, math.radians(-48 - 6 * i), 0.52, math.radians(34), True)
polys.sort(key=lambda p: -p[0])                     # the far ones first (z away)
img = Image.new("RGBA", (W * SS, H * SS), (0, 0, 0, 0))
dr = ImageDraw.Draw(img)


def sc(p):
    return (AX + p[0] * UNIT) * SS, (AY - p[1] * UNIT * 0.98 - p[2] * UNIT * 0.10) * SS


nuts = False
for z, (a, m, b), wid, s, brown in polys:
    if z < -0.03 and not nuts:                      # the coconuts, in the middle of it all
        nuts = True
        for x, y, r in ((-5, 7, 3.4), (4.5, 7.5, 3.5), (0, 9.5, 3.6), (-1, 5, 3)):
            for k in range(12):
                rr = r * (1 - k / 14)
                v = 40 + k * 11
                dr.ellipse([(AX + x - k * 0.09 - rr) * SS, (AY + y - k * 0.09 - rr) * SS, (AX + x - k * 0.09 + rr) * SS, (AY + y - k * 0.09 + rr) * SS], fill=(v, 255, 0, 255))
    A, M, B = map(np.array, map(sc, (a, m, b)))
    d = B - A
    ln = math.hypot(*d) + 1e-6
    nrm = np.array([-d[1], d[0]]) / ln * wid * UNIT * SS
    v = int(max(0.0, min(1.0, s)) * 255)
    dr.polygon([tuple(A - nrm * 0.6), tuple(M - nrm), tuple(B), tuple(M + nrm), tuple(A + nrm * 0.6)], fill=(v, 255 if brown else 0, 0, 255))
a = np.array(img).astype(float).reshape(H, SS, W, SS, 4)
cov = a[..., 3].sum((1, 3)) / 255 / SS / SS
val = (a[..., 0] * a[..., 3]).sum((1, 3)) / np.maximum(a[..., 3].sum((1, 3)), 1) / 255
bro = (a[..., 1] * a[..., 3]).sum((1, 3)) / np.maximum(a[..., 3].sum((1, 3)), 1) / 255
inside = cov > 0.36
lo, hi = np.percentile(val[inside & (bro < 0.5)], (2, 98.5))
g = np.clip(np.round(1 + (val - lo) / (hi - lo) * 10), 1, 11)
w = np.clip(np.round(12 + val * 4.4), 12, 15)
out = np.where(inside, np.where(bro > 0.5, w, g), 0).astype(int)
flat = out.reshape(-1)
data = [int(flat[i]) << 4 | int(flat[i + 1]) for i in range(0, len(flat), 2)]
Path(__file__).resolve().parent.parent.joinpath("firmware/src/palm.h").write_text(
    "/* generated by tools/gen_palm.py */\n#pragma once\n#define PALM_W %d\n#define PALM_H %d\n#define PALM_X %d\n#define PALM_Y %d\n"
    "static const uint8_t PALM[%d] = {%s};\n" % (W, H, AX, AY, len(data), ",".join(map(str, data))))
print(len(data), "bytes")
if len(sys.argv) > 1:
    R = [(0, 0, 0)] + [(int(8 + 150 * (k / 10) ** 1.5), int(34 + 160 * k / 10), int(38 + 40 * k / 10)) for k in range(11)] + [(52, 32, 30), (92, 58, 42), (140, 92, 58), (190, 134, 82)]
    p = np.array([R[i] if i else (246, 160, 110) for i in flat], np.uint8).reshape(H, W, 3)
    Image.fromarray(p).resize((W * 7, H * 7), 0).save(sys.argv[1])
