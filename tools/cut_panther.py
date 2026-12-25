#!/usr/bin/env python3
"""The panther's outline (firmware/src/panther.h): its pictures had one black for the night around it and for the glasses.
Colour 13 becomes "nothing here": flooded in from the sides, stopped at the glasses' frame, the dark rim of the outline
taken off. usage: cut_panther.py old.h new.h (the old one: colours 3 and 13, two near oranges, become one)"""
import re, sys
W, H = 130, 114
s = open(sys.argv[1]).read()
at = list(map(int, re.search(r'PAN_AT\[4\] = \{([^}]*)', s)[1].split(',')))
rle = list(map(int, re.search(r'PAN_RLE\[\d+\] = \{([^}]*)', s)[1].split(',')))
fb, pics = [0] * (W * H), []
for f in range(3):
    p = 0
    for v in rle[at[f]:at[f + 1]]:
        for _ in range((v >> 4) + 1):
            if v & 15 != 15:
                fb[p] = 3 if v & 15 == 13 else v & 15
            p += 1
    pics.append(fb[:])
def near(i):
    x, y = i % W, i // W
    return [j for j, ok in ((i - 1, x > 0), (i + 1, x < W - 1), (i - W, y > 0), (i + W, y < H - 1)) if ok]
def cut(pic, top):
    left, right = [30, 29, 28, 28, 28, 28, 29], [100, 101, 102, 102, 102, 102, 100]      # the hinges, rounded; the frame under them
    def glass(i):
        y, x = i // W - top, i % W
        return 0 <= y < 24 and (left[y] <= x <= right[y] if y < 7 else 30 <= x <= 97)
    todo = [i for i in range(W * H) if (i % W in (0, W - 1) or i < W) and pic[i] == 1]
    out = set(todo)
    while todo:
        for j in near(todo.pop()):
            if j not in out and pic[j] == 1 and not glass(j):
                out.add(j), todo.append(j)
    for _ in range(2):                                  # the dark rim, two points deep
        out |= {i for i in range(W * H) if i not in out and pic[i] in (1, 4, 9) and not glass(i) and any(j in out for j in near(i))}
    rim = lambda i, c: any(j in out for j in near(i)) and not glass(i) and (c == 12 or c == 8 and not top + 22 < i // W < top + 50)
    return [13 if i in out else 10 if rim(i, c) else c for i, c in enumerate(pic)]
pics = [cut(pics[0], 33), cut(pics[1], 41), cut(pics[2], 41)]
def pack(new, old):                                     # the fewest bytes: runs of a colour, or (15) of what is there already
    n = len(new); best = [0] * (n + 1); how = [None] * n
    for i in range(n - 1, -1, -1):
        best[i] = 1 << 30
        for c in ([new[i]] + ([15] if old and old[i] == new[i] else [])):
            k = 0
            while k < 16 and i + k < n and (new[i + k] == c if c != 15 else old[i + k] == new[i + k]):
                k += 1
                if best[i + k] + 1 < best[i]:
                    best[i], how[i] = best[i + k] + 1, (k, c)
    o, i = [], 0
    while i < n:
        k, c = how[i]; o.append((k - 1) << 4 | c); i += k
    return o
parts = [pack(pics[0], None), pack(pics[1], pics[0]), pack(pics[2], pics[1])]
data, at = [], [0]
for p in parts:
    data += p; at.append(len(data))
pal = re.search(r'PAN_PAL\[15\] = \{(.*?)\};', s)[1]
cols = re.findall(r'RGB\([^)]*\)', pal); cols[13] = 'RGB(0,0,0)'
s = s.replace(pal, ','.join(cols))
s = re.sub(r'PAN_AT\[4\] = \{[^}]*', 'PAN_AT[4] = {' + ','.join(map(str, at)), s)
s = re.sub(r'PAN_RLE\[\d+\] = \{[^}]*', 'PAN_RLE[%d] = {' % len(data) + ','.join(map(str, data)), s)
s = s.replace('(low half; 15: as it was) */', '(low half; 13: nothing, what is behind it shows;\n * 15: as it was) (cut out by tools/cut_panther.py) */')
open(sys.argv[2], 'w').write(s)
print(len(rle), '->', len(data), 'bytes')
