#!/usr/bin/env python3
"""boot.py out.json: the boot screens one can choose (the app's Personnaliser page), each a program of vis_vm.c: jeux/boot/l_*.pk, those with a picture
p_*.pk (their pictures: boot/pics), and the visualisers of jeux/src with "PINK SLOOP by Ginkyo" and the bar over them, their music made up (jeux/boot/titlev.pk; the logos: title.pk). At most BOOT bytes each."""
import base64, colorsys, json, re, struct, subprocess, sys, tempfile
from pathlib import Path
R = Path(__file__).resolve().parent.parent; BOOT = 0xE00 - 964
sys.path.insert(0, str(R / 'tools'))
import pkv


def hues(src):
    """the visualiser's hues nearest to the title's: pink, white, blue; the white ones it does not use take them"""
    P = re.findall(r'#([0-9a-f]{6})', re.search(r'palette ([^;]*);', src)[1]); q = [tuple(int(c[i:i + 2], 16) for i in (0, 2, 4)) for c in P]
    w = [i for i, c in enumerate(P) if c == 'ffffff']; body = src.split('palette', 1)[1].split(';', 1)[1]
    free = [i for i in w[1:] if not re.search(r'0x%x[0-9a-f]\b' % i, body)][-2:] if len(w) > 3 else []
    if len(free) == 2:
        P[free[0]], P[free[1]] = 'ff3caa', '00c8ff'; a, b = free
        src = re.sub(r'palette [^;]*;', 'palette ' + ' '.join('#' + c for c in P) + ';', src, 1)
    else:
        near = lambda t: min((i for i in range(1, len(q)) if max(q[i]) > 120 and max(q[i]) - min(q[i]) > 60), key=lambda i: sum((x - y) ** 2 for x, y in zip(q[i], t)))
        a, b = near((255, 60, 170)), near((0, 200, 255))
    white = w[0] if w else max(range(1, len(q)), key=lambda i: min(q[i])); return src, a, white, b


def made(src):
    """what the music and the hand give, made up"""
    for w in ('kick', 'snare', 'beat', 'hit'): src = re.sub(r'\b%s\b' % w, w + '_()', src)
    for w, v in (('playing', '1'), ('bpm', '120'), ('keys', '0')): src = re.sub(r'\b%s\b' % w, v, src)
    src = re.sub(r'\bknob\[[^\]]*\]', '0', src)
    for w in ('lvl', 'bar', 'flash', 'wave'):
        while True:
            m = re.search(r'\b%s\[' % w, src)
            if not m: break
            i = m.end(); d = 1
            while d: d += (src[i] == '[') - (src[i] == ']'); i += 1
            src = src[:m.start()] + w + '_(' + src[m.end():i - 1] + ')' + src[i:]
    return src


def visual(f):
    s = (R / 'jeux/src' / (f + '.pk')).read_text(); s, a, w, b = hues(s)
    s = re.sub(r'^bytes C = "[^;]*;\n', '', s, flags=re.M); s = re.sub(r'^const WH[^;]*;\n', '', s, flags=re.M); s = re.sub(r'^use "(\w+)[^"]*";', lambda m: '' if m[1] in ('intro', 'card') else 'use "%s";' % m[1], s, flags=re.M)
    s = re.sub(r'if \(intro\(\)\) return;', 'first();', s, 1); s = made(s); i = s.rindex('}'); s = s[:i] + '  last();\n}\n'
    h = re.search(r'palette [^;]*;', s).end(); return s[:h] + f'\nconst TA = {a * 16}, TI = {w * 16}, TB = {b * 16};\nuse "titlev";' + s[h:]


def compile_(src, n):
    with tempfile.TemporaryDirectory() as d:
        for p in (R / 'jeux/boot').glob('*.pk'): (Path(d) / p.name).write_text(p.read_text())
        (Path(d) / 'code.pk').write_text((R / 'jeux/src/code.pk').read_text())
        (Path(d) / (n + '.pk')).write_text(src); r = subprocess.run([sys.executable, str(R / 'tools/pkv.py'), f'{d}/{n}.pk', f'{d}/o'], capture_output=True, text=True)
        if r.returncode: sys.exit(n + ': ' + r.stdout[-300:] + r.stderr[-300:])
        b = (Path(d) / 'o').read_bytes()
    if len(b) > BOOT: sys.exit(f'{n}: {len(b)} bytes, {BOOT} at most')
    return b


if __name__ == '__main__':
    out = []; V = [l.split('|') for l in (R / 'jeux/liste.txt').read_text().split('\n') if l and l[0] != '#']
    for p in sorted((R / 'jeux/boot').glob('l_*.pk')): b = compile_(p.read_text(), p.stem); out.append((p.stem[2:], 0, b))
    for p in sorted((R / 'jeux/boot').glob('p_*.pk')):
        d = json.loads((R / 'jeux/boot/pics' / (p.stem[2:] + '.json')).read_text()); src = p.read_text(); hue = lambda c: [int(c[i:i + 2], 16) for i in (1, 3, 5)]
        g = 4 + max(range(12), key=lambda i: max(hue(d['pal'][i])) - min(hue(d['pal'][i])) + max(hue(d['pal'][i])) / 4)
        out.append((p.stem[2:], 3, compile_(src.replace('use "pic";', 'const Y0 = %d, NY = %d, G1 = %d;\nuse "pic:%s";' % (d['y'], d['n'], g, ' '.join(d['pal']))), p.stem), d['s'])); assert len(d['s']) < 3 and all(len(base64.b64decode(q)) <= 0xE00 for q in d['s'])
    out.append(('image', 2, compile_((R / 'jeux/boot/image.pk').read_text().replace('@ZEROS@', ', '.join(['0'] * 1008)), 'image')))
    for l in V:
        if l[2].strip() != '1' : out.append((l[0].strip(), 1, compile_(visual(l[0].strip()), l[0].strip())))
    print(len(out), 'boot screens, the largest', max(len(q[2]) for q in out), 'B of', BOOT); json.dump([dict(id=q[0], v=q[1], b=base64.b64encode(q[2]).decode(), **(dict(s=q[3]) if len(q) > 3 else {})) for q in out], open(sys.argv[1], 'w'))
