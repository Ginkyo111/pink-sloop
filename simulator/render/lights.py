from geo import *
import cv2
s=2.5
def emi(w,h,draw,col,halo,cap):
    a=Image.new('L',(int(w*s*2),int(h*s*2)),0); draw(a,s*2); m=np.asarray(a.resize((int(w*s),int(h*s)),Image.LANCZOS),np.float32)/255
    g=lambda r:cv2.GaussianBlur(m,(0,0),r*s)
    e=m[...,None]*np.array(col[0])*1.0; gl=(g(1.1)*.32+g(3.2)*halo[0]+g(8)*halo[1])
    # the rubber takes the light softly; the gap round the cap a little more
    yy,xx=np.mgrid[0:m.shape[0],0:m.shape[1]]/s; q=cap(xx,yy); gl*=np.where(q<-.5,1,np.where(q<1.5,.35,.75))
    fade=np.clip(np.minimum(np.minimum(xx,w-xx),np.minimum(yy,h-yy))/5,0,1); gl*=fade
    al=np.clip(m+gl*(1-m),0,1); c=(m[...,None]*np.array(col[0])+(gl*(1-m))[...,None]*np.array(col[1]))/np.maximum(al,1e-4)[...,None]
    return Image.fromarray(np.dstack([np.clip(c,0,1)*255,al*255]).astype(np.uint8),'RGBA')
def rr(x,y,cx,cy,hw,hh,r):
    a=np.abs(x-cx)-hw+r;b=np.abs(y-cy)-hh+r;return np.hypot(np.maximum(a,0),np.maximum(b,0))+np.minimum(np.maximum(a,b),0)-r
WH=([1,1,1],[1,1,1]); RD=([1,.36,.30],[1,.07,.05])
A=Image.new('RGBA',(int(64*s)*7,int(44*s)*2+int(100*s)),(0,0,0,0))
for i,n in enumerate(B):
    d=lambda im,z,n=n:legend(im,32*z,22*z,n,z)
    hw,hh=(18,18) if i<12 else (21,11)
    A.paste(emi(64,44,d,RD if n in('PLAY','REC') else WH,(.28,.14),lambda x,y:rr(x,y,32,22,hw,hh,5.5)),(i%7*int(64*s),i//7*int(44*s)))
for k,(cy,hl) in enumerate([(50-12,13),(50-2,20)]):
    d=lambda im,z:ImageDraw.Draw(im).rounded_rectangle([(32-2.1)*z,(cy-hl)*z,(32+2.1)*z,(cy+hl)*z],2.1*z,fill=255)
    A.paste(emi(64,100,d,([1,1,1],[1,1,1]),(.22,.11),lambda x,y:rr(x,y,32,50,21,38,21)),(k*int(64*s),2*int(44*s)))
A.save('light.webp',quality=88,method=6)
b=Image.open('base.ppm')
