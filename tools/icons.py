#!/usr/bin/env python3
"""icons.py out.json [sheet.png]: the pictures one may give a track (24 x 24 points, a bit each, and the same small, 15 x 13, for the bar at the top) and the drawings
of the battery (two planes of 32 x 17: its edge, its inside). All drawn here; the letters and figures are the FM-1's own. Needs rsvg-convert."""
import base64, io, json, math, re, subprocess, sys
from pathlib import Path
import numpy as np
from PIL import Image
R = Path(__file__).resolve().parent.parent; sys.path.insert(0, str(R / 'tools')); import gen_look
S = 'fill="none" stroke="#fff" stroke-width="2.6" stroke-linecap="round" stroke-linejoin="round"'; F = 'fill="#fff"'; K = 'fill="#000"'; KS = 'fill="none" stroke="#000" stroke-width="2" stroke-linecap="round"'
p = lambda d, a=F: f'<path d="{d}" {a}/>'; c = lambda x, y, r, a=F: f'<circle cx="{x}" cy="{y}" r="{r}" {a}/>'; q = lambda x, y, w, h, r=0, a=F: f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{r}" {a}/>'
star = lambda n, a, b, t=-math.pi / 2: 'M' + 'L'.join('%.2f %.2f' % (12 + math.cos(t + i * math.pi / n) * (a if i % 2 == 0 else b), 12 + math.sin(t + i * math.pi / n) * (a if i % 2 == 0 else b)) for i in range(2 * n)) + 'Z'
I = [  # name, group, drawing
 ('BARS', 'm', q(2, 13, 4, 9, 1) + q(7.3, 6, 4, 16, 1) + q(12.7, 9, 4, 13, 1) + q(18, 15, 4, 7, 1)),
 ('SINE', 'm', p('M2 12C5 1 9 1 12 12S19 23 22 12', S)), ('SQUARE', 'm', p('M2 18V6H12V18H22V6', S.replace('round"', 'miter"'))), ('SAW', 'm', p('M2 18L12 6V18L22 6V18', S)), ('TRIANGLE', 'm', p('M2 16L7 6L13 18L18 8L22 15', S)),
 ('PULSE', 'm', p('M1.500 13H6L9 5L13 20L16 11L17.500 13H22.500', S)),
 ('RECORD', 'm', c(12, 12, 11) + c(12, 12, 7.6, KS.replace('width="2"', 'width="1.4"')) + c(12, 12, 4.6, K) + c(12, 12, 3) + c(12, 12, 1.1, K)),
 ('TAPE', 'm', q(1, 4, 22, 16, 2.5) + q(4, 7, 16, 7, 3, K) + c(8, 10.500, 2.2) + c(16, 10.500, 2.2) + p('M7 20L8.500 16.500H15.500L17 20Z', K)),
 ('NOTE', 'm', p('M9 18V4L20 2V15', S) + p('M9 4L20 2V7L9 9Z') + '<ellipse cx="6.5" cy="18.5" rx="4" ry="3.2" fill="#fff"/><ellipse cx="17.500" cy="15.500" rx="4" ry="3.200" fill="#fff"/>'),
 ('QUAVER', 'm', p('M10 19V2C11 7 18 7 16 14', S) + '<ellipse cx="7" cy="19" rx="4.500" ry="3.500" fill="#fff"/>'),
 ('CLEF', 'm', p('M7 9.500A4.500 4.500 0 1 1 12.500 13C11 18 8 20.500 4.500 22', S.replace('2.6', '3')) + c(8, 9, 2.6) + c(20, 7, 1.7) + c(20, 13, 1.7)),
 ('PIANO', 'm', q(1.500, 4, 21, 16, 1.5) + p('M7 4H9.500V13H7ZM14.500 4H17V13H14.500Z', K) + p('M8.200 13V20M15.800 13V20', KS.replace('width="2"', 'width="1.1"'))),
 ('DRUM', 'm', p('M3 9V17C3 20 7 22 12 22S21 20 21 17V9Z') + '<ellipse cx="12" cy="9" rx="9.500" ry="4" fill="#fff" stroke="#000" stroke-width="1.500"/>' + p('M2 1.500L9.500 8M22 1.500L14.500 8', S.replace('2.6', '2'))),
 ('SNARE', 'm', q(2, 7, 20, 11, 2) + p('M2 10.500H22M2 14.800H22', KS.replace('width="2"', 'width="1.3"')) + p('M5 18V22M19 18V22', S.replace('2.6', '2')) + p('M3 2.500L10 6', S.replace('2.6', '2'))),
 ('HI-HAT', 'm', p('M1.500 9C6 4.500 18 4.500 22.500 9Z') + p('M1.500 11.500H22.500C18 16 6 16 1.500 11.500Z') + p('M12 1.500V22M7 22H17', S.replace('2.6', '2'))),
 ('CYMBAL', 'm', '<g transform="rotate(-16 12 8)">' + p('M1 9C7 4 17 4 23 9C17 11 7 11 1 9Z') + '</g>' + p('M12 9V21M7 22L12 17L17 22', S.replace('2.6', '2'))),
 ('KICK', 'm', c(12, 11, 9.500) + c(12, 11, 6.300, K) + c(12, 11, 3) + p('M5 19L3 22.500M19 19L21 22.500', S)),
 ('SHAKER', 'm', '<g transform="rotate(40 12 12)"><ellipse cx="12" cy="6.500" rx="6" ry="6.500" fill="#fff"/>' + q(10.200, 12, 3.6, 12, 1.5) + p('M7 7H17', KS.replace('width="2"', 'width="1.500"')) + '</g>'),
 ('GUITAR', 'm', '<g transform="rotate(42 12 12)">' + q(10.600, -4, 2.800, 15) + q(9.300, -5, 5.400, 4.500, 1) + '<ellipse cx="12" cy="12" rx="5" ry="4.500" fill="#fff"/><ellipse cx="12" cy="19" rx="6.800" ry="6" fill="#fff"/>' + c(12, 15.500, 2.300, K) + q(9.500, 20.500, 5, 1.500, 0, K) + '</g>'),
 ('BASS', 'm', '<g transform="rotate(42 12 12)">' + q(10.800, -5, 2.400, 16) + p('M9 -6H15L14 -1H10ZM5.500 9L10 12H14L18.500 8C20 13 17 14 18.500 19S15 26 12 26S4.500 24 5.500 19S4 13 5.500 9Z') + q(9.500, 15, 5, 1.600, 0, K) + q(9.500, 19.500, 5, 1.600, 0, K) + '</g>'),
 ('TRUMPET', 'm', p('M1 11H17M1 9V13', S) + p('M14 11C18 10 20 7 21.500 4.500H23V17.500H21.500C20 15 18 12 14 11Z') + p('M5 11V17A2.500 2.500 0 0 0 7.500 18.500H12A2.500 2.500 0 0 0 14.500 16V11', S.replace('2.6', '2')) + p('M7 6V10M10 6V10M13 6V10', S.replace('2.6', '1.8'))),
 ('VIOLIN', 'm', '<g transform="rotate(38 12 12)">' + p('M12 2C16 2 16.500 7 15 9.500C14 11.500 17.500 12 17 17C16.500 22 14 23 12 23S7.500 22 7 17C6.500 12 10 11.500 9 9.500C7.500 7 8 2 12 2Z') + q(11, -4, 2, 12, 0) + q(11.200, 5, 1.600, 11, 0, K) + q(9.500, 15.500, 5, 1.500, 0, K) + '</g>'),
 ('BELL', 'm', p('M12 2A2 2 0 0 1 14 4C18 5 19 9 19 13C19 16 21 17.500 21.500 19H2.500C3 17.500 5 16 5 13C5 9 6 5 10 4A2 2 0 0 1 12 2Z') + c(12, 21, 2.300)),
 ('MIC', 'm', q(7.500, 1, 9, 13, 4.500) + p('M4 11A8 8 0 0 0 20 11M12 19V22M7.500 22.500H16.500', S.replace('2.6', '2.200'))),
 ('PHONES', 'm', p('M3 15V12A9 9 0 0 1 21 12V15', S) + q(1.500, 13, 6, 9, 2.500) + q(16.500, 13, 6, 9, 2.500)),
 ('SPEAKER', 'm', q(3.500, 1, 17, 22, 2.500) + c(12, 15, 5.500, K) + c(12, 15, 2.800) + c(12, 5.500, 2.300, K)),
 ('KNOB', 'm', p('M4.500 19.500A10.500 10.500 0 1 1 19.500 19.500', S.replace('2.6', '2.200')) + c(12, 12, 6.500) + p('M12 12L15.500 8', KS)),
 ('FADERS', 'm', p('M5 2V22M12 2V22M19 2V22', S.replace('2.6', '1.800')) + q(1.800, 13, 6.400, 4.500, 1) + q(8.800, 5, 6.400, 4.500, 1) + q(15.800, 15, 6.400, 4.500, 1)),
 ('PADS', 'm', ''.join(q(1.500 + 7.500 * i, 1.500 + 7.500 * j, 6, 6, 1.200) for i in range(3) for j in range(3))),
 ('PLUG', 'm', p('M7.500 1V7M16.500 1V7', S) + p('M4 7H20V11C20 16 17 18 14 18.500V23H10V18.500C7 18 4 16 4 11Z')),
 ('BOLT', 's', p('M14 1L3.500 13.500H10.500L8.500 23L20.500 9.500H13Z')), ('STAR', 's', p(star(5, 11.8, 5.2))), ('SPARK', 's', p('M12 1C13 8 16 11 23 12C16 13 13 16 12 23C11 16 8 13 1 12C8 11 11 8 12 1Z')), ('BURST', 's', p(star(8, 11.8, 6.6))),
 ('HEART', 's', p('M12 22C5 16.500 1.500 13 1.500 8.200C1.500 5 4 2.800 6.800 2.800C9 2.800 11 4 12 6C13 4 15 2.800 17.200 2.800C20 2.800 22.500 5 22.500 8.200C22.500 13 19 16.500 12 22Z')),
 ('DIAMOND', 's', p('M6 3H18L23 9.500L12 22.500L1 9.500Z') + p('M1.500 9.500H22.500M8.500 9.500L12 21M15.500 9.500L12 21', KS.replace('width="2"', 'width="1.200"'))),
 ('CROWN', 's', p('M2 6L7 11.500L12 3L17 11.500L22 6L20 18H4Z') + q(4, 19.500, 16, 2.800)), ('MOON', 's', p('M15 1.500A10.800 10.800 0 1 0 22.500 15.500A9 9 0 0 1 15 1.500Z')),
 ('SUN', 's', c(12, 12, 5) + ''.join(p('M%.2f %.2fL%.2f %.2f' % (12 + 8 * math.cos(a), 12 + 8 * math.sin(a), 12 + 10.300 * math.cos(a), 12 + 10.300 * math.sin(a)), S.replace('2.6', '2.200')) for a in [k * math.pi / 4 for k in range(8)])),
 ('FLAME', 's', p('M13 1C14 6 20 9 20 15.500C20 20 16.500 23 12 23S4 20 4 15.500C4 12 6 10 7 7C8 8 9 9.500 9 11C11.500 9 13 5 13 1Z') + p('M12 21C9.500 21 8.500 19.300 8.500 17.500C8.500 15.500 10.500 14.500 12 12C13.500 14.500 15.500 15.500 15.500 17.500C15.500 19.300 14.500 21 12 21Z', K)),
 ('DROP', 's', p('M12 1C15 7 19.500 10.500 19.500 15.500A7.500 7.500 0 0 1 4.500 15.500C4.500 10.500 9 7 12 1Z')), ('LEAF', 's', p('M22 2C10 2 3 7 3 14C3 16 3.500 17.500 4.500 19C15 21 22 14 22 2Z') + p('M2 22C6 15 10 11 16 8', KS.replace('width="2"', 'width="1.600"')) + p('M2 22L4.500 18.500', S.replace('2.6', '2'))),
 ('SNOW', 's', ''.join('<g transform="rotate(%d 12 12)">' % a + p('M12 12V1.500M9 3L12 6L15 3', S.replace('2.6', '1.800')) + '</g>' for a in range(0, 360, 60))), ('CLOUD', 's', p('M6.500 20A5.500 5.500 0 0 1 6 9A7 7 0 0 1 19 9.500A5.300 5.300 0 0 1 18 20Z')),
 ('WAVES', 's', ''.join(p('M1.500 %dC4 %d 6 %d 8.500 %dS13 %d 15.500 %dS20 %d 22.500 %d' % (y, y - 4, y - 4, y, y + 4, y, y - 4, y), S.replace('2.6', '2.200')) for y in (6, 12, 18))),
 ('PLANET', 's', c(12, 12, 6.800) + '<ellipse cx="12" cy="12" rx="11.500" ry="3.600" transform="rotate(-22 12 12)" fill="none" stroke="#000" stroke-width="4"/><ellipse cx="12" cy="12" rx="11.500" ry="3.600" transform="rotate(-22 12 12)" fill="none" stroke="#fff" stroke-width="1.700"/>' + p('M5.500 10.500A6.800 6.800 0 0 1 17 7.300L5.800 11.800Z')),
 ('ROCKET', 's', p('M12 0.500C16 3.500 17.500 8 17 14L20.500 17.500V21L15.500 18.500H8.500L3.500 21V17.500L7 14C6.500 8 8 3.500 12 0.500Z') + c(12, 9, 2.300, K) + p('M10 20H14L12 23.800Z')), ('CUBE', 's', p('M12 1L22 6.500V17.500L12 23L2 17.500V6.500Z') + p('M2.500 7L12 12.200L21.500 7M12 12.200V23', KS.replace('width="2"', 'width="1.600"'))),
 ('EYE', 's', p('M0.500 12C5 4 19 4 23.500 12C19 20 5 20 0.500 12Z') + c(12, 12, 5, K) + c(12, 12, 2.600)), ('GHOST', 's', p('M3.500 22V11A8.500 8.500 0 0 1 20.500 11V22L17.600 19.500L14.800 22L12 19.500L9.200 22L6.400 19.500Z') + c(9, 10.500, 1.900, K) + c(15, 10.500, 1.900, K)),
 ('SKULL', 's', p('M12 1.500C18 1.500 22 5.500 22 11C22 14.500 20.500 16.500 18 17.500V22H6V17.500C3.500 16.500 2 14.500 2 11C2 5.500 6 1.500 12 1.500Z') + c(8, 11.500, 2.600, K) + c(16, 11.500, 2.600, K) + p('M12 14L13.500 17H10.500ZM9.200 19.500H10.300V22H9.200ZM13.700 19.500H14.800V22H13.700Z', K)),
 ('SMILE', 's', c(12, 12, 11) + c(8, 9.500, 1.900, K) + c(16, 9.500, 1.900, K) + p('M6.500 14C8 19 16 19 17.500 14', KS)), ('ROBOT', 's', q(3, 7, 18, 14, 3) + p('M12 2V7', S.replace('2.6', '2')) + c(12, 2.300, 1.800) + c(8.200, 12.500, 2.100, K) + c(15.800, 12.500, 2.100, K) + q(8, 16.800, 8, 1.700, 0, K) + q(0.500, 11, 2, 5) + q(21.500, 11, 2, 5)),
 ('ALIEN', 's', p('M12 1C18.500 1 22 5 22 10C22 16 16 23 12 23S2 16 2 10C2 5 5.500 1 12 1Z') + p('M4.500 10C8 9.500 10.500 12 10.500 15C7 15.500 4.500 13 4.500 10ZM19.500 10C16 9.500 13.500 12 13.500 15C17 15.500 19.500 13 19.500 10Z', K)), ('PAW', 's', '<ellipse cx="12" cy="16.500" rx="6.300" ry="5.500" fill="#fff"/><ellipse cx="4" cy="11" rx="2.500" ry="3.200" fill="#fff"/><ellipse cx="9" cy="5.500" rx="2.600" ry="3.600" fill="#fff"/><ellipse cx="15" cy="5.500" rx="2.600" ry="3.600" fill="#fff"/><ellipse cx="20" cy="11" rx="2.500" ry="3.200" fill="#fff"/>'),
 ('CHERRY', 's', c(6.500, 17, 5) + c(17, 18, 5) + p('M7 13C8 8 11 5 16 2.500C15 7 16 10 17 14', S.replace('2.6', '1.900')) + p('M15.500 2.500C19 1 22 3 22.500 6C19 7.500 16.500 6 15.500 2.500Z')), ('MUSHROOM', 's', p('M1.500 13C1.500 6 6 1.500 12 1.500S22.500 6 22.500 13Z') + p('M8 14.500H16L17 22.500H7Z') + c(8, 8, 2.200, K) + c(15.500, 7, 2.400, K)),
 ('PALM', 's', p('M13 22C14 16 13.500 12 12 8', S) + p('M12 8C8 3 3 4 1.500 8C5 7 9 7 12 8ZM12 8C10 1 16 0 20 3C16 4 14 5.500 12 8ZM12 8C17 5 22 7 22.500 12C19 9 15 8.500 12 8ZM12 8C7 8 4 11 4.500 15.500C7 12 9 10 12 8Z') + p('M5 23H20', S.replace('2.6', '2'))), ('CACTUS', 's', q(9, 1.500, 6, 21, 3) + p('M4 8V12A3 3 0 0 0 7 15H9M20 6V9A3 3 0 0 1 17 12H15', S.replace('2.6', '3.200'))),
 ('CAR', 's', p('M2 17V12L5 10.500L8 5.500H16.500L20 10.500L22.500 12V17Z') + p('M9 7.200H11.700V10.500H7ZM13.300 7.200H15.700L18 10.500H13.300Z', K) + c(7, 17.500, 3.200) + c(17.500, 17.500, 3.200) + c(7, 17.500, 1.200, K) + c(17.500, 17.500, 1.200, K)), ('DICE', 's', q(1.500, 1.500, 21, 21, 4) + ''.join(c(x, y, 2, K) for x, y in ((7, 7), (17, 7), (12, 12), (7, 17), (17, 17)))),
 ('TARGET', 's', c(12, 12, 10, S) + c(12, 12, 5.500, S.replace('2.6', '2')) + c(12, 12, 2)), ('INFINITY', 's', p('M12 12C9.500 8 7.500 7 5.800 7A5 5 0 0 0 5.800 17C7.500 17 9.500 16 12 12S16.500 7 18.200 7A5 5 0 0 1 18.200 17C16.500 17 14.500 16 12 12Z', S.replace('2.6', '2.800'))), ('PEACE', 's', c(12, 12, 10, S.replace('2.6', '2.400')) + p('M12 2V22M12 12L5 19M12 12L19 19', S.replace('2.6', '2.400'))), ('ARROW', 's', p('M12 1L23 12H16V23H8V12H1Z')), ('CROSS', 's', p('M4 4L20 20M20 4L4 20', S.replace('2.6', '4.500'))), ('PLUS', 's', q(9, 2, 6, 20, 1) + q(2, 9, 20, 6, 1)), ('RING', 's', c(12, 12, 9, S.replace('2.6', '4'))), ('DOT', 's', c(12, 12, 9)),
]
def svg(body, w, h, view, z=16):
    s = f'<svg xmlns="http://www.w3.org/2000/svg" width="{w * z}" height="{h * z}" viewBox="{view}"><rect x="-99" y="-99" width="300" height="300" fill="#000"/>{body}</svg>'
    a = np.asarray(Image.open(io.BytesIO(subprocess.run(['rsvg-convert', '-f', 'png'], input=s.encode(), capture_output=True, check=True).stdout)).convert('L'), float)
    return a.reshape(h, z, w, z).mean((1, 3)) / 255
def pack(b, nb):  # rows of nb bytes, the first point the highest bit
    o = bytearray()
    for r in b: v = int(''.join('1' if x else '0' for x in r).ljust(nb * 8, '0'), 2); o += v.to_bytes(nb, 'big')
    return bytes(o)
def make():
    out = []
    for n, g, d in I: out.append((n, g, svg(d, 24, 24, '0 0 24 24') > .5, svg(d, 15, 13, '-1.846 0 27.692 24') > .46))
    t = gen_look.table(gen_look.glyphs(dict(gen_look.FONTS)['PINK']))
    for ch in '0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ#?!&+':
        m = np.array([[t[(ord(ch) - 32) * 13 + y] >> 7 - x & 1 for x in range(8)] for y in range(13)], bool); ys, xs = np.where(m); m = m[ys.min():ys.max() + 1, xs.min():xs.max() + 1]; h, w = m.shape
        s = np.zeros((13, 15), bool); s[(13 - h) // 2:(13 - h) // 2 + h, (15 - w) // 2:(15 - w) // 2 + w] = m; k = 2; M = np.kron(m, np.ones((k, k), bool)); H, W = M.shape; b = np.zeros((24, 24), bool); b[(24 - H) // 2:(24 - H) // 2 + H, (24 - W) // 2:(24 - W) // 2 + W] = M; out.append((ch, 'c', b, s))
    return out
B = [  # the battery: its edge, its inside, whether the figures go over it
 ('CLASSIC', None, None, 1), ('THIN', p('M1 1.500H28V15.500H1ZM28 6H30V11H28Z', 'fill="none" stroke="#fff" stroke-width="1"'), q(2.5, 3, 24, 11), 0), ('PILL', q(.8, 1.300, 29.400, 14.400, 7.200, 'fill="none" stroke="#fff" stroke-width="1.500"'), q(3, 3.500, 25, 10, 5), 1),
 ('SEGMENTS', p('M.700 2.700H28.300V14.300H.700ZM29 6.500H31V10.500H29Z', 'fill="none" stroke="#fff" stroke-width="1.300"'), ''.join(q(3 + i * 6, 5, 5, 7) for i in range(4)), 0),
 ('STAIRS', '', ''.join(q(1 + i * 6, 13 - i * 2.600, 5, 3 + i * 2.600) for i in range(5)), 0), ('BAR', '', q(0, 6, 31, 5, 2.500), 0), ('DOTS', '', ''.join(c(3.500 + i * 6, 8.500, 2.500) for i in range(5)), 0),
 ('HEART', '', '<g transform="translate(6.500 -.800) scale(.780)">' + I[[i[0] for i in I].index('HEART')][2] + '</g>', 0), ('BOLT', '', '<g transform="translate(6 -.500) scale(.740)">' + I[[i[0] for i in I].index('BOLT')][2] + '</g>', 0), ('CELL', q(10.500, 3, 10, 13.500, 1.500, 'fill="none" stroke="#fff" stroke-width="1.200"') + q(13.500, .5, 4, 2), q(12, 4.500, 7, 10.500), 2),
 ('FIGURES', '', '', 1), ('NONE', '', '', 0)]
if __name__ == '__main__':
    L = make(); e = lambda b: base64.b64encode(b).decode(); bat = []
    for n, a, b, f in B:
        if a is None: bat.append(dict(n=n, f=f)); continue
        A = svg(a, 32, 17, '0 0 32 17') > .4; V = svg(b, 32, 17, '0 0 32 17') > .5; bat.append(dict(n=n, f=f, b=e(pack(A, 4) + pack(V & ~A, 4))))
    json.dump(dict(icons=[dict(n=n, g=g, b=e(pack(b, 3)), s=e(pack(s, 2))) for n, g, b, s in L], bat=bat), open(sys.argv[1], 'w'), separators=(',', ':')); print(len(L), 'pictures', len(bat), 'batteries', Path(sys.argv[1]).stat().st_size, 'B')
    if len(sys.argv) > 2:
        W = 18; z = 3; X = Image.new('RGB', (W * 26 * z, (len(L) + W - 1) // W * 40 * z + 60), (40, 30, 40))
        for i, (n, g, b, s) in enumerate(L):
            for a, dx, dy in ((b, 0, 0), (s, 5, 25)): h, w = a.shape; X.paste(Image.fromarray((a * 255).astype('uint8')).resize((w * z, h * z), 0), (i % W * 26 * z + dx * z, i // W * 40 * z + dy * z))
        for i, d in enumerate(bat[1:]):
            r = base64.b64decode(d['b']); a = np.unpackbits(np.frombuffer(r, 'uint8')).reshape(34, 32); im = Image.fromarray((a[:17] * 255 + a[17:] * 130).astype('uint8')).resize((96, 51), 0); X.paste(im, (i * 104, X.height - 56))
        X.save(sys.argv[2])
