#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include <omp.h>
#define F float
#define G 5
enum{W=984,Hh=646,GW=W*G,GH=Hh*G};
static F *hg; static unsigned char *mt,*ink,*leg; static int press; static F knobA=0;
enum{DESK,CREAM,RUB,CAP,GLASS,SLIT,KNOB,PTR,HOLE};
static F cl(F x,F a,F b){return x<a?a:x>b?b:x;} static F sm(F t){t=cl(t,0,1);return t*t*(3-2*t);}
static F rr(F x,F y,F cx,F cy,F hw,F hh,F r){F a=fabsf(x-cx)-hw+r,b=fabsf(y-cy)-hh+r;return hypotf(a>0?a:0,b>0?b:0)+fminf(fmaxf(a,b),0)-r;}
static F ro(F d,F w){F t=cl(1+d/w,0,1);return sqrtf(1-t*t);}   /* rounded edge: 0 at d=0, 1 at depth w */
static int WX[]={71,119,167,215,264,312,360,408,456,504,553,601,649,697,745,794},BX[]={95,143,191,288,336,432,480,529,625,673,769},UX[]={500,554,608,661,715,768};
static F KN[][2]={{95,101},{186.5,101},{95,191},{186.5,191},{508,101},{604,101},{701,101},{797,101}};
static unsigned hsh(int x,int y){unsigned h=x*374761393u+y*668265263u;h=(h^(h>>13))*1274126177u;return h^(h>>16);}
static F ns(F x,F y){int i=floorf(x),j=floorf(y);F u=x-i,v=y-j;
#define R(a,b) ((hsh(a,b)&65535)/65535.f)
 u=sm(u);v=sm(v);return (R(i,j)*(1-u)+R(i+1,j)*u)*(1-v)+(R(i,j+1)*(1-u)+R(i+1,j+1)*u)*v;}
static F knob(F x,F y,F a,int*m){F r=hypotf(x,y),t=atan2f(y,x),h=0;*m=KNOB;
 if(r<22.5f){h=5*ro(r-22.5f,2.2f); if(r>18.5f){F q=cosf(t*36);h-=.45f*sm((q-.2f)*2);} }
 F tt=t-a,te=cosf(tt*18); F R0=18.3f+1.05f*sm(.5f+.9f*te);
 if(r<R0){F k=5+15*cl((R0-r)/1.6f,0,1); if(k>19)k=20; F top=r>14.2f?-1.1f*sm((r-14.2f)/3.f):0; k+=top; if(r<13.6f)k-=.9f*sm((13.6f-r)/1.0f); if(k>h)h=k;}
 F ca=cosf(a),sa=sinf(a),px=x*ca+y*sa,py=-x*sa+y*ca; /* pointer up at a=0: along -y */
 F d=rr(px,py,0,-9.6f,1.25f,4.2f,1.2f); if(d<0){*m=PTR;h+=.25f*ro(d,.6f);} return h;}
static F scene(F x,F y,int*m){ /* x,y in page units */
 F d=rr(x,y,452,283,430,261,38),h=-26;*m=DESK; if(d>=0){return h+.25f*(ns(x*1.7f,y*1.7f)-.5f);}
 *m=CREAM;h=-9+9*ro(d,9);
 if(d>-1.5f&&d<0)h=-26+17*sm(-d/1.5f);
 h+=.045f*(ns(x*2.6f,y*2.6f)-.5f)+.03f*(ns(x*5.1f+7,y*5.1f)-.5f);
 F w=rr(x,y,452,405,400,99,20),w2=rr(x,y,653,224,169,62,10),w3=rr(x,y,140.5f,261,63.5f,18,8),w0=fminf(w,fminf(w2,w3));
 if(w0<1.8f&&w0>=0)h-=1.6f*(1-ro(w0-1.8f,1.8f))*1.f*(w0<1.8f?1:0)*sm((1.8f-w0)/1.8f);
 if(w0<0){*m=RUB; F fl=-3.2f; h=fl+1.6f*0; h=w0>-1.0f?-1.6f+( -1.6f)*sm(-w0):fl;
  if(w0>-1.f)*m=HOLE;
  h+=.05f*(ns(x*3.1f,y*3.1f)-.5f);
  if(w0==w){for(int k=0;k<27;k++){int b=k>=16;F cx=(b?BX[k-16]:WX[k])+21,cy=b?364:446;F q=rr(x,y,cx,cy,21,38,21);if(q<3.0f){
     F up=press?2.2f:6.2f; F k1=q>0?.28f*sm(1-q/3.0f):.28f+.72f*ro(q,5.5f); F dome=q<0?.9f*sm(-q/20):0;
     h=fl+up*k1+dome*(press?.6f:1)+.05f*(ns(x*3.1f,y*3.1f)-.5f); *m=CAP;
     F s=b?rr(x,y,cx,352,2.3f,13,2.3f):rr(x,y,cx,444,2.3f,20,2.3f); if(s<.5f){h-=.45f*sm((.5f-s)/.8f);if(s<0)*m=SLIT;} break;}}
  }else{for(int i=0;i<14;i++){F cx=i<12?UX[i%6]+18:i==12?108:174,cy=i<12?(i<6?195:249):261,hw=i<12?18:21,hh=i<12?18:11;F q=rr(x,y,cx,cy,hw,hh,5.5f);if(q<1.6f){
     F up=press?3.0f:7.0f; if(q>0){h=fl-1.6f*sm(1-q/1.6f)*.6f;*m=RUB;}else{h=fl+up*(.15f+.85f*ro(q,3.2f))+.5f*sm(-q/14)+.05f*(ns(x*3.1f,y*3.1f)-.5f);*m=CAP;} break;}}
  }}
 F g=rr(x,y,347.5f,159.5f,100.5f,100.5f,17); if(g<1.2f){ if(g>=0){h=-1.5f*sm(1-g/1.2f);*m=HOLE;} else {h=.9f*ro(g,2.2f);*m=GLASS;}}
 for(int i=0;i<4;i++){F q=hypotf(x-(F[]){262.5f,406.5f,599.5f,743.5f}[i],y-404);if(q<2.6f){h=-3.2f-3*sm((2.6f-q)/.7f);*m=HOLE;}}{F q=hypotf(x-653.5f,y-222);if(q<2.4f){h=-3.2f-3*sm((2.4f-q)/.7f);*m=HOLE;}}
 for(int i=0;i<8;i++){F dx=x-KN[i][0],dy=y-KN[i][1];if(dx*dx+dy*dy<24.5f*24.5f){int mm;F r=hypotf(dx,dy);if(r>=22.5f){h-=.9f*sm((24.5f-r)/1.2f);}else{h=knob(dx,dy,i==0?1.2f:0,&mm);*m=mm;}}}
 return h;}
static inline F H(F x,F y){int i=x*G,j=y*G;if(i<0||j<0||i>=GW||j>=GH)return -26;return hg[j*(size_t)GW+i];}
static F Hb(F x,F y){F a=x*G-.5f,b=y*G-.5f;int i=floorf(a),j=floorf(b);if(i<0||j<0||i>=GW-1||j>=GH-1)return -26;F u=a-i,v=b-j;F*p=hg+j*(size_t)GW+i;return (p[0]*(1-u)+p[1]*u)*(1-v)+(p[GW]*(1-u)+p[GW+1]*u)*v;}
typedef struct{F x,y,z;}V; static V vn(V a){F l=1/sqrtf(a.x*a.x+a.y*a.y+a.z*a.z);return(V){a.x*l,a.y*l,a.z*l};} static F dt(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static int occ(F x,F y,F z,V d,F*hx,F*hy){ if(d.z<=.01f){if(d.z<-.2f){*hx=x;*hy=y;return 1;}} F l=hypotf(d.x,d.y),t=.35f,mx=21; if(l<1e-4f)return 0; F st=.45f/fmaxf(l,.3f);
 for(int i=0;i<90;i++){F zz=z+d.z*t;if(zz>mx)return 0;F X=x+d.x*t,Y=y+d.y*t;if(H(X,Y)>zz){*hx=X;*hy=Y;return 1;}t+=st;st*=1.06f;}return 0;}
/* lights: u=dx/dz, v=dy/dz */
#define BU -.62f
#define BV -.78f
#define HU .42f
#define HV .30f
#define LB 11.f
static F amb(V d){ if(d.z<0)return .05f; F g=.20f+.24f*d.z-.10f*d.x-.12f*d.y; F u=d.x/fmaxf(d.z,.02f),v=d.y/fmaxf(d.z,.02f); if(u>1.3f&&u<2.6f&&v>-1.2f&&v<1.0f)g+=1.3f; return g;}
static F box(V d,F s){if(d.z<.02f)return 0;F u=fabsf(d.x/d.z-BU)-HU,v=fabsf(d.y/d.z-BV)-HV;return LB*sm(.5f-u/s)*sm(.5f-v/s);}
static F PBx[8][3],PRx[8][3],PIx[8][3],PLx[8][3],PSx[8][3];static int NF=8;static F lin(int v){F x=v/255.f;return x<=.04045f?x/12.92f:powf((x+.055f)/1.055f,2.4f);}
static void hx(unsigned c,F*o,F k){for(int i=0;i<3;i++)o[i]=lin(c>>(16-8*i)&255)*k;}
static const unsigned FIN[8][5]={{0xDBCFB2,0x262628,0x2c2a28,0x7c7c7c,0x74767a},{0x3b3b3c,0x222224,0xd8d8d8,0x7c7c7c,0x74767a},{0xd688cd,0x9263bc,0xf3e6f2,0x2c2338,0x3a3344},{0xe85c26,0xa24836,0xf6e6de,0x2e1d1a,0x3a302e},{0x3b3b3c,0x5cc7ae,0xd8d8d8,0x1d2f2b,0x2c3835},{0xf3eee3,0x4a729d,0x1f4a68,0x17222e,0x2a333c},{0xf1ede4,0x7a38b4,0x2c2838,0x1f132c,0x352b40},{0xf1ede4,0x5cc7ae,0x23423b,0x1d2f2b,0x2c3835}};
static void fin(int i){hx(FIN[i][0],PBx[i],1.02f);hx(FIN[i][1],PRx[i],1);hx(FIN[i][2],PIx[i],1);hx(FIN[i][3],PLx[i],1);hx(FIN[i][4],PSx[i],1);}
static void alb(int fi,int m,int i,int j,F*c,F*r,F*sp){F*PB=PBx[fi],*PR=PRx[fi],*PI=PIx[fi],*PL=PLx[fi],*PS=PSx[fi]; F a=ink[j*(size_t)GW+i]/255.f,b=leg[j*(size_t)GW+i]/255.f; *sp=1;F x=i/(F)G,y=j/(F)G;
 switch(m){case CREAM:{F n=.985f+.03f*ns(x*.05f,y*.05f);for(int k=0;k<3;k++)c[k]=PB[k]*n;*r=.36f;for(int k=0;k<3;k++)c[k]=c[k]*(1-a)+PI[k]*a;if(a>.5f)*r=.5f;}break;
 case DESK:{F yy=y+26*ns(x*.0042f+3,y*.006f)+5*ns(x*.013f,y*.03f),pk=ns(yy*.16f,3.5f+x*.0008f);F n=.42f+.42f*pk+.22f*ns(yy*.55f,x*.003f)+.20f*ns(x*.03f,yy*2.1f)+.14f*ns(x*.11f+5,yy*3.7f);c[0]=.085f*n;c[1]=.058f*n;c[2]=.042f*n;*r=.42f;*sp=.8f;}break;
 case RUB:for(int k=0;k<3;k++)c[k]=PR[k]*.86f;*r=.50f;break; case HOLE:c[0]=c[1]=c[2]=.008f;*r=.6f;*sp=.4f;break;
 case CAP:for(int k=0;k<3;k++)c[k]=PR[k];*r=.46f;for(int k=0;k<3;k++)c[k]=c[k]*(1-b)+PL[k]*b;break;
 case SLIT:for(int k=0;k<3;k++)c[k]=PS[k];*r=.2f;break; case GLASS:c[0]=c[1]=c[2]=.004f;*r=.06f;*sp=.3f;break;
 case KNOB:c[0]=c[1]=c[2]=.020f;*r=.34f;break; case PTR:c[0]=c[1]=.75f;c[2]=.72f;*r=.4f;break;}}
static F r2(int n,F a,F s){F v=s+n*a;return v-floorf(v);}
static F tone(F x){x*=.74f;x=(x*(2.51f*x+.03f))/(x*(2.43f*x+.59f)+.14f);x=cl(x,0,1);return x<.0031308f?12.92f*x:1.055f*powf(x,1/2.4f)-.055f;}
int main(int c,char**v){ /* r out scale spp press [knob frame] */
 F S=atof(v[2]);int N=atoi(v[3]);press=atoi(v[4]);for(int i=0;i<8;i++)fin(i);int kf=c>5?atoi(v[5]):-1;if(kf>=0)NF=1;size_t n=(size_t)GW*GH;hg=malloc(n*4);mt=malloc(n);ink=malloc(n);leg=malloc(n);
 FILE*f=fopen("ink.raw","rb");fread(ink,1,n,f);fclose(f);f=fopen("leg.raw","rb");fread(leg,1,n,f);fclose(f);
 int x0=0,y0=0,ww=W*S,hh=Hh*S; if(kf>=0){x0=(508+40-24)*S;y0=(101+40-24)*S;ww=hh=48*S;}
 #pragma omp parallel for schedule(dynamic,16)
 for(int j=0;j<GH;j++)for(int i=0;i<GW;i++){F x=(i+.5f)/G-40,y=(j+.5f)/G-40;int m; if(kf>=0){if(fabsf(x-508)>60||fabsf(y-101)>60){hg[j*(size_t)GW+i]=0;mt[j*(size_t)GW+i]=CREAM;continue;}}
  F h=scene(x,y,&m); if(kf>=0){F dx=x-508,dy=y-101;if(dx*dx+dy*dy<22.5f*22.5f)h=knob(dx,dy,kf*(F)M_PI/10,&m);} hg[j*(size_t)GW+i]=h;mt[j*(size_t)GW+i]=m;}
 size_t FS=(size_t)ww*hh*3;unsigned char*o=calloc(FS,NF*2);
 #pragma omp parallel for schedule(dynamic,8)
 for(int j=0;j<hh;j++)for(int i=0;i<ww;i++){F C[8][3]={0};unsigned q=hsh(i+x0,j+y0);F s[6];for(int k=0;k<6;k++){q=q*1664525u+1013904223u;s[k]=(q>>8)/16777216.f;}
  int keep=1;if(press){F X=(i+.5f)/S-40,Y=(j+.5f)/S-40;keep=rr(X,Y,452,405,397,96,18)<0||rr(X,Y,653,224,166,59,8)<0||rr(X,Y,140.5f,261,61,16,6)<0;}for(int k=0;k<(keep?N:0);k++){F X=(i+x0+r2(k,.7548777f,s[0]))/S,Y=(j+y0+r2(k,.5698403f,s[1]))/S;int gi=X*G,gj=Y*G;if(gi>=GW)gi=GW-1;if(gj>=GH)gj=GH-1;int m=mt[gj*(size_t)GW+gi];
   F e=m==GLASS||m==DESK?.5f:.25f;V nn=vn((V){(Hb(X-e,Y)-Hb(X+e,Y))/(2*e),(Hb(X,Y-e)-Hb(X,Y+e))/(2*e),1});F z=Hb(X,Y)+.06f;F a[8][3],r,sp;for(int g=0;g<NF;g++)alb(g,m,gi,gj,a[g],&r,&sp);
   F hx,hy,D=0,u1=r2(k,.8191725f,s[2]),u2=r2(k,.6710436f,s[3]);
   {F u=BU+HU*(2*u1-1),w=BV+HV*(2*u2-1);V d=vn((V){u,w,1});F co=dt(nn,d);if(co>0&&!occ(X,Y,z,d,&hx,&hy)){D+=LB*co*4*HU*HV*d.z*d.z*d.z/(F)M_PI;}}
   V t=vn(fabsf(nn.x)>.9f?(V){nn.y,-nn.x,0}:(V){0,nn.z,-nn.y}),b=(V){nn.y*t.z-nn.z*t.y,nn.z*t.x-nn.x*t.z,nn.x*t.y-nn.y*t.x};F B[8][3]={0};
   {F rr2=sqrtf(u1),p=6.2831853f*r2(k,.5497005f,s[4]),zz=sqrtf(1-u1);V d={t.x*rr2*cosf(p)+b.x*rr2*sinf(p)+nn.x*zz,t.y*rr2*cosf(p)+b.y*rr2*sinf(p)+nn.y*zz,t.z*rr2*cosf(p)+b.z*rr2*sinf(p)+nn.z*zz};
    if(occ(X,Y,z,d,&hx,&hy)){int a1=hx*G,a2=hy*G;if(a1>=0&&a2>=0&&a1<GW&&a2<GH){F cc[3],q1,q2;for(int g=0;g<NF;g++){alb(g,mt[a2*(size_t)GW+a1],a1,a2,cc,&q1,&q2);for(int w=0;w<3;w++)B[g][w]=cc[w]*.55f;}}}else{F q=amb(d);for(int g=0;g<NF;g++)B[g][0]=B[g][1]=B[g][2]=q;}}
   V ey=vn((V){492-X,323-Y,1500});F ph=6.2831853f*r2(k,.5497005f,s[5]),aa=r*r,ct=sqrtf((1-u2)/(1+(aa*aa-1)*u2)),st=sqrtf(fmaxf(0,1-ct*ct));
   V hv={t.x*st*cosf(ph)+b.x*st*sinf(ph)+nn.x*ct,t.y*st*cosf(ph)+b.y*st*sinf(ph)+nn.y*ct,t.z*st*cosf(ph)+b.z*st*sinf(ph)+nn.z*ct};F vh=dt(ey,hv);V d={2*vh*hv.x-ey.x,2*vh*hv.y-ey.y,2*vh*hv.z-ey.z};F Sx=0;
   if(dt(d,nn)>0){F fr=.04f+.96f*powf(1-cl(vh,0,1),5);if(!occ(X,Y,z,d,&hx,&hy))Sx=fminf(amb(d)*.8f+box(d,.12f),12)*fr*sp;}
   for(int g=0;g<NF;g++){C[g][0]+=a[g][0]*(D*1.03f+B[g][0]*.97f)+Sx*1.02f;C[g][1]+=a[g][1]*(D+B[g][1])+Sx;C[g][2]+=a[g][2]*(D*.93f+B[g][2]*1.06f)+Sx*.97f;}}
  F di=((hsh(i,j+999)&255)/255.f-.5f);static const F T[3]={.84f*.11f,.93f*.11f,1.16f*.11f};
  for(int g=0;g<NF;g++)for(int t=0;t<2;t++){unsigned char*p=o+FS*(g*2+t)+3*((size_t)j*ww+i);for(int k=0;k<3;k++)p[k]=keep?cl(tone(C[g][k]/N*(t?T[k]:1))*255+.5f+di,0,255):0;}}
 for(int g=0;g<NF*2;g++){char nm[99];sprintf(nm,"%s%s%d.ppm",g&1?"n":"",v[1],kf>=0?kf:g/2);f=fopen(nm,"wb");fprintf(f,"P6\n%d %d\n255\n",ww,hh);fwrite(o+FS*g,FS,1,f);fclose(f);}}
