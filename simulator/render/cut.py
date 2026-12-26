# the pictures of the case: black outside it
from PIL import Image,ImageDraw
import os
O=os.environ.get('OUT','f'); os.makedirs(O,exist_ok=True)
m=Image.new('L',(2460*2,1615*2),0); ImageDraw.Draw(m).rounded_rectangle([61*5,61*5,923*5,585*5],39*5,fill=255); m=m.resize((2460,1615),Image.LANCZOS)
for f in range(8):
    for a,b,q in(('d','b',82),('p','p',80),('nd','nb',84),('np','np',82)):
        i=Image.open(f'{a}{f}.ppm')
        if 'd' in a: i=Image.composite(i,Image.new('RGB',i.size),m)
        i.save(f'{O}/{b}{f}.webp',quality=q,method=6)
