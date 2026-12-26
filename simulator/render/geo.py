# print masks at 5 px a unit: 1 ink on cream, legends on rubber, slits
from PIL import Image,ImageDraw,ImageFont
import numpy as np
S=5; OX=OY=40; W,H=984,646
I='/usr/share/fonts/opentype/inter/Inter-ExtraBold.otf'; M='/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf'
def text(im,cx,cy,s,size,font,sx=1.0,v=255,s0=S,track=0):
    f=ImageFont.truetype(font,int(size*s0)); w=sum(f.getlength(c)+track*s0 for c in s)
    t=Image.new('L',(int(w)+20,int(size*s0*2)),0); d=ImageDraw.Draw(t); x=10
    for c in s: d.text((x,size*s0*1.5),c,font=f,fill=v,anchor='ls'); x+=f.getlength(c)+track*s0
    t=t.resize((int(t.width*sx),t.height),Image.LANCZOS); cap=size*s0*.72
    im.paste(255 if v==255 else v,(int(cx-t.width/2),int(cy-size*s0*1.5+cap/2)),t)
B=['FX','SEL','ENV','LFO','EDIT','GLO','HOME','SAVE','ARP','SEQ','PLAY','REC']
BXY=[([500,554,608,661,715,768][i%6]+18,(177 if i<6 else 231)+18) for i in range(12)]+[(108,261),(174,261)]
B+=['OCT-','OCT+']
def legend(im,cx,cy,n,s0):
    if n=='PLAY':
        text(im,cx,cy-6*s0,'PLAY',8.6,I,1.2,s0=s0); text(im,cx,cy+6*s0,'STOP',8.6,I,1.2,s0=s0)
        ImageDraw.Draw(im).rectangle([cx-12*s0,cy-.5*s0,cx+12*s0,cy+.4*s0],fill=170)
    else: text(im,cx,cy,n,(9.6 if len(n)<4 else 8.5) if n[:3]!='OCT' else 9.2,I,1.15,s0=s0)
WX=[71,119,167,215,264,312,360,408,456,504,553,601,649,697,745,794];BX=[95,143,191,288,336,432,480,529,625,673,769]
STOCK=['OP1','OP2','OP3','OP4','OP5','OP6','PIT','GLO','MONO','POLY','']
if __name__=='__main__':
    ink=Image.new('L',(W*S,H*S),0); leg=ink.copy()
    P=lambda x,y:((x+OX)*S,(y+OY)*S)
    for x,y,n in [(95,66,'MASTER'),(186.5,66,'SELECT'),(95,156,'PRESETS'),(186.5,156,'ALGORITHM')]+[(c,66,'KNOB%d'%(i+1)) for i,c in enumerate([508,604,701,797])]:
        text(ink,*P(x,y-3),n,11,M.replace('Mono.','Mono-Bold.'),.94,track=.4)
    text(ink,*P(347.5,281),'PINK SLOOP',15,I,1.3,track=1.2)
    for (x,y),n in zip(BXY,B): legend(leg,*P(x,y),n,S)
    for x,n in zip(BX,STOCK):
        if n: text(leg,*P(x+21,326+59),n,9.5,I,1.12)
    ink.tobytes(); open('ink.raw','wb').write(ink.tobytes()); open('leg.raw','wb').write(leg.tobytes())
