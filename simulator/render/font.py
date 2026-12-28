"""The app's font: Pink Sloop's own 8-bit letters (tools/gen_pixel_font.py), each lit point a square, with the accents and the
Cyrillic capitals drawn here; small letters are the capitals, as on the FM-1 -> font.woff"""
import re, sys
from fontTools.fontBuilder import FontBuilder
from fontTools.pens.ttGlyphPen import TTGlyphPen
SRC = sys.argv[1] if len(sys.argv) > 1 else '../../tools/gen_pixel_font.py'
G = {}
for l in open(SRC):
    m = re.match(r'0x([0-9a-f]{2}) ((?:[.#]{8}/){12}[.#]{8})', l)
    if m: G[int(m[1], 16)] = {(x, y) for y, r in enumerate(m[2].split('/')) for x, c in enumerate(r) if c == '#'}
if len(sys.argv) > 3:                                              # another of the letters one can choose (tools/gen_look.py)
    sys.path.insert(0, SRC.rsplit('/', 1)[0]); import gen_look; G = {c: set(g) for c, g in gen_look.glyphs(dict(gen_look.FONTS)[sys.argv[2]]).items()}
OUT = sys.argv[3] if len(sys.argv) > 3 else 'font.woff'
def D(s, y0=1): return {(x, y + y0) for y, r in enumerate(s.split('/')) for x, c in enumerate(r) if c == '#'}
# the marks over a letter stand on rows -2 and -1
M = {'acute': D('....##/...##', -2), 'grave': D('..##/...##', -2), 'circ': D('...##/..#..#', -2), 'uml': D('..#..#/..#..#', -2), 'tilde': D('..##.#/..#.##', -2), 'ring': D('...##/...##', -2), 'breve': D('..#..#/...##', -2), 'ced': D('...##/....#/..##', 10)}
A = lambda c, m: G[ord(c)] | M[m]
for cs, b, m in (('Á', 'A', 'acute'), ('À', 'A', 'grave'), ('Â', 'A', 'circ'), ('Ä', 'A', 'uml'), ('Ã', 'A', 'tilde'), ('Å', 'A', 'ring'), ('Ç', 'C', 'ced'), ('É', 'E', 'acute'), ('È', 'E', 'grave'), ('Ê', 'E', 'circ'), ('Ë', 'E', 'uml'), ('Í', 'I', 'acute'), ('Ì', 'I', 'grave'), ('Î', 'I', 'circ'), ('Ï', 'I', 'uml'),
                ('Ñ', 'N', 'tilde'), ('Ó', 'O', 'acute'), ('Ò', 'O', 'grave'), ('Ô', 'O', 'circ'), ('Ö', 'O', 'uml'), ('Õ', 'O', 'tilde'), ('Ú', 'U', 'acute'), ('Ù', 'U', 'grave'), ('Û', 'U', 'circ'), ('Ü', 'U', 'uml')): G[ord(cs)] = A(b, m)
for c, l in zip('АВЕКМНОРСТХ', 'ABEKMHOPCTX'): G[ord(c)] = G[ord(l)]
G[ord('Ё')] = A('E', 'uml')
for c, s in {'Б': '.######/.##/.##/.#####/.##..##/.##..##/.##..##/.##..##/.#####', 'Г': '.######/.##/.##/.##/.##/.##/.##/.##/.##', 'Д': '..####/..#.##/..#.##/..#.##/..#.##/..#.##/..#.##/.######/.#....#',
  'Ж': '##.##.##/##.##.##/.#.##.#/..####/...##/..####/.#.##.#/##.##.##/##.##.##', 'З': '..####/.##..##/.....##/.....##/...###/.....##/.....##/.##..##/..####', 'И': '.##..##/.##..##/.##.###/.##.###/.######/.###.##/.###.##/.##..##/.##..##',
  'Л': '...####/..##.##/..##.##/..##.##/..##.##/..##.##/..##.##/.##..##/.##..##', 'П': '.######/.##..##/.##..##/.##..##/.##..##/.##..##/.##..##/.##..##/.##..##', 'У': '.##..##/.##..##/.##..##/.##..##/..#####/.....##/.....##/.##..##/..####',
  'Ф': '...##/.######/##.##.##/##.##.##/##.##.##/##.##.##/.######/...##/...##', 'Ц': '.##.##/.##.##/.##.##/.##.##/.##.##/.##.##/.##.##/.##.##/.######/......#', 'Ч': '.##..##/.##..##/.##..##/.##..##/..#####/.....##/.....##/.....##/.....##',
  'Ш': '##.##.##/##.##.##/##.##.##/##.##.##/##.##.##/##.##.##/##.##.##/##.##.##/########', 'Щ': '#.##.##/#.##.##/#.##.##/#.##.##/#.##.##/#.##.##/#.##.##/#.##.##/########/.......#', 'Ъ': '###/.##/.##/.#####/.##..##/.##..##/.##..##/.##..##/.#####',
  'Ы': '##...##/##...##/##...##/####.##/##.#.##/##.#.##/##.#.##/##.#.##/####.##', 'Ь': '.##/.##/.##/.#####/.##..##/.##..##/.##..##/.##..##/.#####', 'Э': '..####/.##..##/.....##/.....##/..#####/.....##/.....##/.##..##/..####',
  'Ю': '##..###/##.##.##/##.##.##/##.##.##/#####.##/##.##.##/##.##.##/##.##.##/##..###', 'Я': '..#####/.##..##/.##..##/.##..##/..#####/...####/..##.##/.##..##/.##..##',
  'Œ': '.#######/##.##/##.##/##.##/##.####/##.##/##.##/##.##/.#######', '×': '///.##..##/..####/...##/..####/.##..##', '−': '////.######', '…': '////////##.##.##', '–': '////.######', '♯': '..#..#/..#..#/.######/..#..#/..#..#/.######/..#..#/..#..#',
  '«': '///..##.##/.##.##/##.##/.##.##/..##.##', '»': '///##.##/.##.##/..##.##/.##.##/##.##', '’': '...##/...##/...#', '¿': '...##/...##//...##/...##/..##/.##/.##..##/..####', '¡': '...##/...##//...##/...##/...##/...##/...##/...##', '·': '///...##/...##', '✓': '//......##/.....##/#...##/##.##/.###/..#', 'º': '..##/.#..#/..##', 'ª': '..##/.#..#/..##.#'}.items(): G[ord(c)] = D(s)
G[ord('Й')] = G[ord('И')] | M['breve']; G[ord('ß')] = G[ord('B')]; G[0xA0] = set(); G[0x202F] = set()
P = 64; order = ['.notdef'] + ['u%04X' % c for c in sorted(G)]
def glyph(px):
    p = TTGlyphPen(None); rows = {}
    for x, y in px: rows.setdefault(y, []).append(x)
    for y, xs in rows.items():
        xs = sorted(xs); a = xs[0]; q = a
        for x in xs[1:] + [99]:
            if x != q + 1:
                X0, X1, Y0, Y1 = a * P, (q + 1) * P, (10 - y) * P, (11 - y) * P
                p.moveTo((X0, Y0)); p.lineTo((X0, Y1)); p.lineTo((X1, Y1)); p.lineTo((X1, Y0)); p.closePath(); a = x
            q = x
    return p.glyph()
for c in ".,:;'!": x0 = min((x for x, y in G[ord(c)]), default=1); G[ord(c)] = {(x - x0 + 1, y) for x, y in G[ord(c)]}
fb = FontBuilder(1024, isTTF=True); fb.setupGlyphOrder(order)
cm = {}
for c in G:
    cm[c] = 'u%04X' % c; l = chr(c).lower()
    if len(l) == 1: cm.setdefault(ord(l), 'u%04X' % c)
for c in range(97, 123): cm[c] = 'u%04X' % (c - 32)
cm[ord('œ')] = 'u%04X' % ord('Œ'); cm[0x2019] = cm[ord('’')]
fb.setupCharacterMap(cm); fb.setupGlyf({'.notdef': glyph(set()), **{'u%04X' % c: glyph(G[c]) for c in G}})
NAR = {'u%04X' % ord(c) for c in ".,:;'!"}                    # narrow ones: five points
fb.setupHorizontalMetrics({n: (320 if n in NAR else 512, 0) for n in order}); fb.setupHorizontalHeader(ascent=832, descent=-192)
fb.setupNameTable({'familyName': 'Pink Sloop', 'styleName': 'Regular'}); fb.setupOS2(sTypoAscender=832, sTypoDescender=-192, usWinAscent=832, usWinDescent=192, sCapHeight=576, sxHeight=576); fb.setupPost()
f = fb.font
try: f.flavor = 'woff'; f.save(OUT)
except Exception as e: f.flavor = 'woff'; f.save(OUT); print('woff', e)
print(len(G), 'letters')
