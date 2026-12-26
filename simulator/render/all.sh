# the pictures of the case: eight finishes, day and night (needs gcc, Pillow, numpy, OpenCV)
set -e
mkdir -p f
gcc -O3 -march=native -ffast-math -fopenmp -w r.c -o r -lm
python3 geo.py
./r d 2.5 80 0; ./r p 2.5 80 1; for k in $(seq 0 19); do ./r k 2.5 128 0 $k; done
python3 - <<'P'
from PIL import Image
for f in range(8):
    for a,b,q in(('d','b',82),('p','p',80),('nd','nb',84),('np','np',82)): Image.open(f'{a}{f}.ppm').save(f'f/{b}{f}.webp',quality=q,method=6)
for a,o in(('k','knob'),('nk','nknob')):
    K=Image.new('RGB',(2400,120))
    for k in range(20): K.paste(Image.open(f'{a}{k}.ppm'),(k*120,0))
    K.save(o+'.webp',quality=88,method=6)
o=Image.new('RGB',(1640,2160))
for f in range(8): o.paste(Image.open(f'd{f}.ppm').resize((820,538),Image.LANCZOS),(f%2*820,f//2*540))
o.save('all.png')
P
python3 lights.py
python3 page.py
