#!/usr/bin/env python3
"""look.py boot.json pictures/ out.json: all that the app's Style page needs: the letters (for the FM-1 and as web fonts), the boot screens and their pictures"""
import base64, json, subprocess, sys, tempfile
from pathlib import Path
R = Path(__file__).resolve().parent.parent; sys.path.insert(0, str(R / 'tools')); import gen_look
e = lambda b: base64.b64encode(b).decode(); F = []
with tempfile.TemporaryDirectory() as d:
    for n, f in gen_look.FONTS:
        w = Path(d) / 'f.woff'; subprocess.run([sys.executable, str(R / 'simulator/render/font.py'), str(R / 'tools/gen_pixel_font.py'), n, str(w)], check=True, capture_output=True)
        F.append(dict(n=n, b=e(gen_look.table(gen_look.glyphs(f))), w=e(w.read_bytes())))
names = {l.split('|')[0].strip(): l.split('|')[1].strip() for l in (R / 'jeux/liste.txt').read_text().split('\n') if l and l[0] != '#'}
B = [dict(q, n=names.get(q['id'], q['id'].upper()), p=e((Path(sys.argv[2]) / (q['id'] + '.webp')).read_bytes())) for q in json.load(open(sys.argv[1]))]
Path(sys.argv[3]).write_text(json.dumps(dict(fonts=F, boots=B), separators=(',', ':'))); print(len(F), 'fonts', len(B), 'boots', Path(sys.argv[3]).stat().st_size, 'B')
