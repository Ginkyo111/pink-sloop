#!/usr/bin/env python3
"""jeux.py out.json: every game and visualiser of jeux/liste.txt, compiled (pkv.py), with its thumbnail, for the app's page"""
import base64, json, pathlib, re, sys
from pkv import Pkv
J = pathlib.Path(__file__).resolve().parent.parent / 'jeux'; out = []
for l in (J / 'liste.txt').read_text(encoding='utf-8').splitlines():
    if not l or l[0] == '#': continue
    f, name, game, _, d, *c = [c.strip() for c in l.split('|')]
    c = [[q[0], q[2:]] for q in c[0].split('; ')] if c else []
    B = Pkv((J / 'src' / f'{f}.pk').read_text(encoding='utf-8'), J / 'src').build(); assert len(B) <= 3840 and B[10:24].rstrip(b'\0').decode() == name, (f, name)
    assert game == '1' or len(B) <= 0xE00, f'{f}: a visualiser has 3584 bytes at most'
    e = lambda b: base64.b64encode(b).decode()
    src = (J / 'src' / f'{f}.pk').read_text(encoding='utf-8'); goal = re.search(r'const GOAL = (\d+)', src)
    out.append(dict(n=name, g=int(game), d=d, **({'o': int(goal[1])} if goal else {}), c=c, b=e(B), v=e((J / 'vues' / f'{f}.webp').read_bytes())))
# the machine's own, first in their kind: nothing to send, their place is emptied
v = lambda f: base64.b64encode((J / 'vues' / f'{f}.webp').read_bytes()).decode()
out = [dict(n='ROUTE', g=1, d="Le jeu d'origine : la route au bord de la mer, évite les voitures.", o=20, c=[['1', 'Diriger']], b='', v=v('route')),
       dict(n='PANTHERE', g=0, d="Le visuel d'origine : la panthère hoche la tête sous les projecteurs.", c=[['1', 'Hochement'], ['2', 'Inclinaison'], ['3', 'Lumières'], ['4', 'Égaliseur'], ['T', 'Jouer']], b='', v=v('panthere'))] + out
pathlib.Path(sys.argv[1]).write_text(json.dumps(out, ensure_ascii=False, separators=(',', ':')), encoding='utf-8'); print(len(out), 'jeux', pathlib.Path(sys.argv[1]).stat().st_size, 'B')
