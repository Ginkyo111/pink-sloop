#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The letters one can choose for the FM-1 (the app's Personnaliser page): each a table of 897 bytes, as font_pink.h's, made from Pink Sloop's own
letters (gen_pixel_font.py). Every choice has the same size: it goes in the look's place in the flash (firmware/src/gfx.c look_t)."""
import re
from pathlib import Path
SRC = (Path(__file__).parent / 'gen_pixel_font.py').read_text()
BASE = {int(m[1], 16): frozenset((x, y) for y, r in enumerate(m[2].split('/')) for x, c in enumerate(r) if c == '#')
        for m in re.finditer(r'0x([0-9a-f]{2}) ((?:[.#]{8}/){12}[.#]{8})', SRC)}
ORDER = list(range(32, 96)) + [0x7B, 0x7C, 0x7D, 0x7E, 0xDC]
KEEP = {0x7B, 0x7C, 0x7D, 0x7E}                                        # parts of drawings, not letters
LET = [c for c in ORDER if c not in KEEP]
R = lambda f: (lambda G, c: frozenset(p for p in f(G, c) if 0 <= p[0] < 8 and 0 <= p[1] < 13))


def thin(G, c):
    q = {(x, y) for x, y in G if (x + 1, y) in G or ((x - 1, y) not in G)}
    return {(x, y) for x, y in q if not ((x - 1, y) in G and (x + 1, y) not in G)} if len(q) else G
def heavy(G, c):
    return G | {(x + 1, y) for x, y in G if (x + 2, y) not in G and x < 6 and not ((x + 3, y) in G and (x + 2, y) not in G and False)}
def italic(G, c): return {(x + (1 if y < 4 else 0 if y < 7 else -1), y) for x, y in G} if min([x for x, y in G if y >= 7] or [1]) > 0 and max([x for x, y in G if y < 4] or [0]) < 7 else {(x + (1 if y < 4 and max(a for a, b in G) < 7 else 0), y) for x, y in G}
def square(G, c):
    if chr(c) not in 'BCDGJOPQRSU02356890Ü&?': return G
    o = set(G)
    for y in (1, 5, 9):
        xs = [x for x, yy in G if yy == y]
        if xs and y != 5 and max(xs) - min(xs) == 3: o |= {(x, y) for x in range(1, 7)}
    return o
def stretch(rows): return lambda G, c: G if not chr(c).isalnum() else {(x, i) for i, r in enumerate(rows) for x, y in G if y == r}
def western(G, c):
    if not chr(c).isalpha() and not chr(c).isdigit(): return G
    o = set(G)
    for y in (1, 9):
        xs = sorted(x for x, yy in G if yy == y); runs = []
        for x in xs:
            if runs and runs[-1][-1] == x - 1: runs[-1].append(x)
            else: runs.append([x])
        for r in runs:
            if len(r) == 2:
                for x in (r[0] - 1, r[1] + 1):
                    if not {(x - 1, y), (x + 1, y)} & (G - set((q, y) for q in r)) and not (x == 4 or x == 3) or len(runs) == 1: o.add((x, y))
    return o
def runs(G, y):
    r = []
    for x in sorted(x for x, yy in G if yy == y):
        if r and r[-1][1] == x - 1: r[-1][1] = x
        else: r.append([x, x])
    return r
def wide(G, c):
    if chr(c) in 'MWNKXYV' or not chr(c).isalnum(): return G if chr(c) in 'MW' else thin(G, c)
    m = [-1, 0, 1, 3, 5, 6, 7, 7]; return {(x, y) for y in range(13) for a, b in runs(thin(G, c), y) for x in range(max(m[a], 0), m[b] + 1)}
def typed(G, c):
    t = thin(G, c); o = set(t)
    if chr(c).isalnum():
        for y in (1, 9):
            r = runs(t, y)
            for a, b in r:
                if a == b and (a, y + (1 if y == 1 else -1)) in t: o |= {(x, y) for x in (a - 1, a + 1) if len(r) < 3 and (x + (1 if x > a else -1), y) not in t}
    return o
def lcd(G, c):
    t = thin(G, c)
    if not chr(c).isalnum() or chr(c) in 'BDPR': return t
    a, b = min(x for x, y in t), max(x for x, y in t); return {(x, y) for x, y in t if not (y in (1, 5, 9) and x in (a, b)) or chr(c) in '1I4JTVXYZKNMW7' and not (y == 5)}
def glitch(G, c): return {(x + (1 if 3 < y < 6 else 0), y) for x, y in G} if chr(c).isalnum() else G
def micro(G, c): t = thin(G, c); return {(x, y) for x, y in t if y < 5} | {(x, y) for x, y in G if y >= 5}
def stripes(G, c): return {(x, y) for x, y in G if y not in (3, 7)} if chr(c).isalnum() else G


FONTS = [('PINK', lambda G, c: G), ('SLIM', thin), ('HEAVY', heavy), ('ITALIC', italic), ('TECHNO', square), ('TALL', stretch([1, 2, 3, 3, 4, 5, 6, 7, 7, 8, 9, 10, 11])),
         ('PETITE', stretch([0, 0, 1, 2, 4, 5, 6, 8, 9, 10, 11, 12])), ('WESTERN', western), ('WIDE', wide), ('MICRO', micro), ('TYPE', typed), ('STRIPES', stripes), ('LCD', lcd), ('GLITCH', glitch)]


def glyphs(f):
    g = R(f); return {c: BASE[c] if c in KEEP or c not in BASE else g(BASE[c], c) for c in ORDER}
def table(G): return bytes(sum(128 >> x for x in range(8) if (x, y) in G[c]) for c in ORDER for y in range(13))


if __name__ == '__main__':
    import json, sys, base64
    out = {n: base64.b64encode(table(glyphs(f))).decode() for n, f in FONTS}
    if len(sys.argv) > 1: json.dump(out, open(sys.argv[1], 'w'))
    from PIL import Image
    T = ['PINK SLOOP BY GINKYO 124 BPM', 'ABCDEFGHIJKLMNOPQRSTUVWXYZ', '0123456789 +-%/:!?&#*()<>=.,']
    S = Image.new('RGB', (len(T[0]) * 24 + 130, len(FONTS) * 128), (0, 0, 0)); px = S.load()
    for k, (n, f) in enumerate(FONTS):
        G = glyphs(f)
        for j, t in enumerate(T):
            for i, ch in enumerate(t):
                for x, y in G[ord(ch)]:
                    for a in range(3):
                        for b in range(3): px[i * 24 + x * 3 + a + 8, k * 128 + j * 41 + y * 3 + b + 2] = (255, 60, 170) if j == 0 else (230, 230, 235)
    S.save('/tmp/sim/look/fonts.png'); assert all(len(table(glyphs(f))) == 897 for _, f in FONTS)
