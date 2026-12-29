import re,base64
b=lambda f:base64.b64encode(open(f,'rb').read()).decode()
s=open('base.html').read()
s=s.replace('@WASM@',b('../src/sim.wasm'))
D='./'
i=s.index('<style>'); j=s.index('</style>')
UI=open(D+'ui.css').read().replace('@FONT@','data:font/woff;base64,'+b(D+'font.woff'))
for k,v in enumerate(open(D+'icons4.txt').read().split()): UI=UI.replace('@I%d@'%k,'data:image/png;base64,'+v)
css='''<style>
:root{--b:url(@BASE@);--p:url(@PRESS@);--nb:url(@BASEN@);--np:url(@PRESSN@)}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent;-webkit-user-select:none;user-select:none;-webkit-touch-callout:none}
html,body{margin:0;height:100%;background:#000;color:#eee;font:13px system-ui,sans-serif;overflow:hidden;overscroll-behavior:none;touch-action:none}
body{position:fixed;inset:0}
@UI@
#dev{position:absolute;left:50%;top:50%;width:904px;height:566px}
#dev>*{position:absolute}
#base{left:-40px;top:-40px;width:984px;height:646px;background:var(--b) 0 0/100% 100%;clip-path:inset(62.4px round 37.6px)}
#c{left:272px;top:84px;width:150px;height:150px;pointer-events:none;}
#blk{left:247px;top:59px;width:201px;height:201px;border-radius:17px;background:#000}
#glass{left:247px;top:59px;width:201px;height:201px;border-radius:17px;pointer-events:none;overflow:hidden;box-shadow:inset 1px 1px 1px rgba(255,255,255,.22),inset -1px -1px 1px rgba(255,255,255,.06)}
.cap{background:var(--p);background-size:984px 646px;opacity:0;pointer-events:none}
.lit{background:url(@LIGHT@);background-size:448px 188px;opacity:0;pointer-events:none}
.dial{width:48px;height:48px;border-radius:50%;clip-path:circle(22px);background:url(@KNOB@);background-size:960px 48px;pointer-events:none}
#night{position:absolute;inset:0;background:var(--nb) 0 0/100% 100%;opacity:0;transition:opacity .5s;pointer-events:none}
#halo{clip-path:inset(43px 0 0);left:167px;top:-21px;width:361px;height:361px;opacity:0;pointer-events:none}
.lit i{display:none;position:absolute;inset:-26px -34px;background:radial-gradient(closest-side,rgba(255,255,255,.08),rgba(255,255,255,.025) 45%,transparent)}
.lit.red i{background:radial-gradient(closest-side,rgba(255,60,40,.13),rgba(255,40,30,.04) 45%,transparent)}
#night{opacity:var(--d,0)}
:root{--d:0}
#halo{opacity:calc(var(--d)*.13)}
#glass{opacity:calc(1 - var(--d)*.84)}
.cap::after,.dial::after{content:'';position:absolute;inset:0;background-size:inherit;background-position:inherit;opacity:var(--d)}
.cap::after{background-image:var(--np)}
.dial::after{background-image:url(@KNOBN@)}
.dark .lit i{display:block;opacity:var(--d)}
.hit{cursor:pointer;touch-action:none}
'''
for k,f in [('BASE','f/b0'),('PRESS','f/p0'),('LIGHT','light'),('KNOB','knob'),('BASEN','f/nb0'),('PRESSN','f/np0'),('KNOBN','nknob')]: css=css.replace('@UI@',UI).replace('@%s@'%k,'data:image/webp;base64,'+b(D+f+'.webp'))
s=s[:i]+css+s[j:]
s=s.replace('lock=false,','').replace('held.forEach(f=>f());held=[];boot()','held.forEach(f=>f());boot()');assert 'held=[];' in s
s=s.replace('<html lang="fr">','<html lang="fr" class="intro">',1);assert 'class="intro"' in s
s=s.replace('user-scalable=no">','user-scalable=no,viewport-fit=cover">',1)
s=s.replace('</title>','</title>\n<meta name="claude:search" content="A photorealistic FM-1 synthesizer simulator that runs in the browser: cream plastic body, black rubber keys and buttons, knurled knobs and a glass screen on pure black. Pinch to zoom. Eight case colours, and day and night as outside, the backlight glowing in the dark. It can also relay a real FM-1 plugged in over USB to a Bluetooth speaker. Press keys, turn knobs, play and record loops with sound. Also known as Pink Sloop, SLOOP firmware emulator, pocket groovebox.">',1)
s=s.replace('<svg id="p" width="904" height="566" viewBox="0 0 904 566"></svg><canvas id="c" width="240" height="240"></canvas>','''<div id="base"><div id="night"></div></div><div id="halo"></div><div id="blk"></div><canvas id="c" width="480" height="480"></canvas><div id="glass"><svg width="201" height="201" viewBox="0 0 201 201"><defs><linearGradient id="g1" x1="0" y1="0" x2=".75" y2="1"><stop offset="0" stop-color="#fff" stop-opacity=".22"/><stop offset=".55" stop-color="#e8f0ff" stop-opacity=".06"/><stop offset="1" stop-color="#fff" stop-opacity="0"/></linearGradient><linearGradient id="g2" x1="0" y1="0" x2="1" y2="1"><stop offset="0" stop-color="#fff" stop-opacity="0"/><stop offset="1" stop-color="#cfe0ff" stop-opacity=".10"/></linearGradient></defs><path d="M0 0H128Q84 70 0 118Z" fill="url(#g1)"/><path d="M146 0H164Q104 104 0 164V143Q88 92 146 0Z" fill="url(#g1)" opacity=".55"/><path d="M201 120V201H110Q172 176 201 120Z" fill="url(#g2)"/></svg></div>''',1)
i=s.index("const NS='http"); j=s.index('function fit()')
js='''const dev=$('dev');let vol=.8,rot=false;
const box=(c,x,y,w,h)=>{const e=document.createElement('div');if(c)e.className=c;e.style.cssText='left:'+x+'px;top:'+y+'px;width:'+w+'px;height:'+h+'px';dev.appendChild(e);return e};
const leds=[],hits=[];
function hold(el,cap,set){
  const off=()=>{delete el.dataset.d;cap.style.opacity=0;set(0)};
  el.addEventListener('pointerdown',e=>{e.preventDefault();
    el.setPointerCapture(e.pointerId);el.dataset.d=1;cap.style.opacity=1;set(1)});held.push(off);
  for(const ev of['pointerup','pointercancel'])el.addEventListener(ev,()=>{if(el.dataset.d)off()});
  el.addEventListener('contextmenu',e=>e.preventDefault());
}
/* a control: its pressed look (cut out of the picture where all are down), its light, the place to touch */
function part(i,x,y,w,h,r,lw,lh,lx,ly,key,set){
  const m=2.5,cap=box('cap',x-m,y-m,w+2*m,h+2*m);
  cap.style.backgroundPosition=-(x-m+40)+'px '+-(y-m+40)+'px';cap.style.borderRadius=r+m+'px';
  const lit=box('lit',x+w/2-lw/2,y+h/2-lh/2,lw,lh);lit.style.backgroundPosition=-lx+'px '+-ly+'px';
  lit.appendChild(document.createElement('i'));if(i===10||i===11)lit.classList.add('red');
  leds[i]={lit,key,v:-1};hits.push([x-3,y-3,w+6,h+6,cap,set]);
}
for(let i=0;i<14;i++){const o=i>11,x=o?[87,153][i-12]:[500,554,608,661,715,768][i%6],y=o?250:i<6?177:231;
  part(i,x,y,o?42:36,o?22:36,5.5,64,44,i%7*64,(i/7|0)*44,0,d=>x_().sim_button(i,d))}
const x_=()=>x;
const WX=[71,119,167,215,264,312,360,408,456,504,553,601,649,697,745,794],BX=[95,143,191,288,336,432,480,529,625,673,769];
let w=0,b=0;
for(let k=0;k<27;k++){const black=(0x54A>>((k+5)%12))&1,px=black?BX[b++]:WX[w++];
  part(14+k,px,black?326:408,42,76,21,64,100,black?0:64,88,1,d=>x.sim_key(k,d))}
function knob(enc,cx,cy){
  const el=box('dial',cx-24,cy-24,48,48),hit=box('hit',cx-34,cy-34,68,68);hit.style.borderRadius='50%';
  let f=enc<0?4:0,acc=0,last=null;                      /* 20 pictures, 18 degrees each */
  const show=()=>el.style.backgroundPosition=-48*((f%20+20)%20)+'px 0';show();
  const turn=d=>{if(enc<0){const n=Math.min(7,Math.max(-8,f+d));f=n;vol=(n+8)/15}else{f+=d;x.sim_knob(enc,d)}show()};
  hit.addEventListener('pointerdown',e=>{e.preventDefault();hit.setPointerCapture(e.pointerId);last=[e.clientX,e.clientY];acc=0});
  hit.addEventListener('pointermove',e=>{if(!last)return;let dx=e.clientX-last[0],dy=e.clientY-last[1];last=[e.clientX,e.clientY];
    if(rot){const t=dx;dx=dy;dy=-t}
    acc+=dx-dy;while(acc>=12){turn(1);acc-=12}while(acc<=-12){turn(-1);acc+=12}});
  for(const ev of['pointerup','pointercancel'])hit.addEventListener(ev,()=>last=null);
  hit.addEventListener('wheel',e=>{e.preventDefault();turn(e.deltaY<0?1:-1)});
}
hits.forEach(([x,y,w,h,cap,set])=>hold(box('hit',x,y,w,h),cap,set));
knob(-1,95,101);knob(0,186.5,101);knob(2,95,191);knob(1,186.5,191);
[508,604,701,797].forEach((cx,i)=>knob(3+i,cx,101));
let nm=false,ht=0;
/* at night the screen lights the case round it: its average colour, a few times a second */
function glow(){if(!nm||++ht%6)return;const p=new Uint8Array(x.memory.buffer,x.sim_rgba(),230400);let r=0,g=0,b=0,n=0;
  for(let i=0;i<230400;i+=764){r+=p[i];g+=p[i+1];b+=p[i+2];n++}
  const k=2.6/n,c=v=>Math.min(255,v*k|0);const q=c(r)+','+c(g)+','+c(b);if(q!==glow.q){glow.q=q;$('halo').style.background='radial-gradient(closest-side,rgb('+q+') 40%,rgba('+q+',.35) 62%,rgba('+q+',0))'}}
function lights(){glow();leds.forEach((l,i)=>{const v=x.sim_led(i);if(v===l.v)return;l.v=v;lamp(l,i)})}
/* a light's strength, between its day's and its night's; the backlight as the menu's LIGHTS has it (lv: 1 LOW, 2 MID, 3 HIGH) */
let lv=2;
function lamp(l,i){const v=l.v,c=fin>1,red=i===10||i===11,D=[0,.3,.58,.86][lv]||0,N=[0,.24,.46,.74][lv]||0,k=v===3?.68:l.key?.88:1;
  const n=v===2?1:v===4?.4+.12*lv:v?N*k:0,d=v===2?1:v===4?.6+.1*lv:v?D*k*(c?red?.32:.84:1):0;l.lit.style.opacity=d+(n-d)*dk}
'''
s=s[:i]+js+s[j:]
i0=s.index("function draw(){"); j0=s.index("\n",i0)
s=s[:i0]+'''/* the picture as the machine's small panel gives it, not as a phone's: narrower colours (its green a little yellow, its blue a little light),
   lighter middle tones, a cooler, slightly dim white. Black stays black: no square in the dark. One table, a word a colour (RGB565) */
const LCD=new Uint32Array(65536);{
  const L=v=>v<=.04045?v/12.92:((v+.055)/1.055)**2.4,G=v=>Math.round(255*(v<=.0031308?12.92*v:1.055*v**(1/2.4)-.055)),cl=v=>Math.min(1,Math.max(0,v));
  const M=[[.925,.065,.010],[.027,.948,.025],[.018,.048,.934]],W=[.90,.955,.965],T=[];
  for(let i=0;i<64;i++)T[i]=L(i/63)*.72+(i/63)**1.75*.28;
  for(let c=0;c<65536;c++){const r=c>>11,g=c>>5&63,b=c&31,v=[T[Math.round(r*63/31)],T[g],T[Math.round(b*63/31)]];
    const o=M.map((m,k)=>G(cl((m[0]*v[0]+m[1]*v[1]+m[2]*v[2])*W[k])));LCD[c]=(255<<24|o[2]<<16|o[1]<<8|o[0])>>>0}}
const Z={k:1,x:0,y:0};
/* the start: the FM-1's own boot screen fills the room, then the whole machine comes in sight; a touch: at once */
let intro=true,near=true,bootF=0;const afterI=[],introDone=f=>{if(intro)afterI.push(f);else f()};
/* a while before the boot is over the picture begins to draw back, slowly; the machine comes up around it. The picture alone is large, on a sheet of its own
   (#iv), and lands on the machine's screen: the whole machine enlarged was more than a phone's graphics hold, and parts of it were missing on the way */
const iv=document.createElement('div'),ic=document.createElement('canvas'),icx=ic.getContext('2d'),NEAR=1.8;iv.id='iv';ic.width=ic.height=960;icx.imageSmoothingEnabled=false;iv.append(ic);document.body.append(iv);
function introAt(){const d=$('dev'),b=$('stage').getBoundingClientRect(),K=Math.min(b.width,innerHeight-(innerWidth>innerHeight?0:62))*.74/152,tr=d.style.transition,q=e=>{const r=e.getBoundingClientRect();return[r.left+r.width/2,r.top+r.height/2,r.width]};
  d.style.transition='none';const T=d.style.transform,F=q($('c')),O=q(d),B=[b.left+b.width/2,b.top+b.height/2],L=[B[0]+452,B[1]+283],w=F[2]*201/150;
  iv.style.cssText='width:'+w+'px;height:'+w+'px;left:'+(F[0]-w/2)+'px;top:'+(F[1]-w/2)+'px;border-radius:'+w*17/201+'px;transform:translate('+(B[0]-F[0])+'px,'+(B[1]-F[1])+'px) scale('+150*K/F[2]+')'+(rot?' rotate(90deg)':'');
  const o=[0,1].map(k=>B[k]-F[k]-(NEAR-1)*(F[k]-O[k])-(NEAR-1)*(O[k]-L[k]));d.style.transform='translate('+o[0]+'px,'+o[1]+'px) scale('+NEAR+') '+T;d.offsetWidth;d.style.transition=tr;document.documentElement.classList.add('zoomed','intro')}
function introGo(T){if(!near)return;const h=document.documentElement,d=$('dev'),e=' '+T+'ms cubic-bezier(.5,0,.25,1)';iv.offsetWidth;near=false;h.classList.add('back');h.classList.remove('intro');d.style.transition='transform'+e+',opacity '+T*.45+'ms ease-in-out '+T*.42+'ms';iv.style.transition='transform'+e;iv.style.transform='translate(0px,0px) scale(1)'+(rot?' rotate(90deg)':'');look();d.style.transform='translate(0px,0px) scale(1) '+d.style.transform;setTimeout(()=>{d.style.transition='';h.classList.remove('back');iv.remove();look();introEnd();for(const f of afterI.splice(0))f()},T+50)}
function introEnd(){if(!intro)return;intro=false;introGo(1100)}
setTimeout(introEnd,11000);addEventListener('pointerdown',()=>introEnd(),{capture:true,once:true});
                                 /* the zoom, and where it looks */
const small=document.createElement('canvas');small.width=small.height=240;const sc=small.getContext('2d'),sim=sc.createImageData(240,240),spx=new Uint32Array(sim.data.buffer);
ctx.imageSmoothingEnabled=false;
function draw(){const q=new Uint32Array(x.memory.buffer,x.sim_rgba(),57600);
  for(let i=0;i<57600;i++){const c=q[i];spx[i]=LCD[(c&0xF8)<<8|(c>>5&0x7E0)|(c>>19&31)]}
  sc.putImageData(sim,0,0);const w=Z.k>1.4?960:480,c=ctx.canvas;if(c.width!==w){c.width=c.height=w;ctx.imageSmoothingEnabled=false}ctx.drawImage(small,0,0,w,w);if(iv.isConnected)icx.drawImage(small,0,0,960,960)}'''+s[j0:]
o="$('dev').style.transform='translate(-50%,-50%) '+(rot?'rotate(90deg) ':'')+'scale('+s+')'}";assert o in s
s=s.replace(o,'''Z.s=s;look()}
function look(){if(near&&!look.in){look.in=1;look();look.in=0;introAt();return}\n  document.documentElement.classList.toggle('zoomed',Z.k>1.02);const k=Z.k,w=(rot?546:884)*Z.s*k,h=(rot?884:546)*Z.s*k,lim=(v,m,W,b)=>{const q=Math.max(0,(m-W)/2+(k>1?b/3:0));return Math.min(q,Math.max(-q,v))};
  Z.x=lim(Z.x,w,innerWidth,60);Z.y=lim(Z.y,h,innerHeight,60);
  $('dev').style.transform='translate(calc(-50% + '+Z.x+'px),calc(-50% + '+Z.y+'px)) '+(rot?'rotate(90deg) ':'')+'scale('+Z.s*k+')'}
function zoom(k,px,py){k=Math.min(3,Math.max(1,k));const r=$('stage').getBoundingClientRect(),x=px-r.left-r.width/2,y=py-r.top-r.height/2,q=k/Z.k;
  Z.x=x-(x-Z.x)*q;Z.y=y-(y-Z.y)*q;Z.k=k;look()}
{ /* two fingers, one of them at least on the case or the screen: zoom; one there: move; two quick taps there: in, out */
  const st=$('stage'),pt=new Map();let tap=0,tx=0,ty=0,moved=0;
  st.addEventListener('pointerdown',e=>{if(pt.size>1||!pt.size&&e.target.closest('.hit'))return;
    e.preventDefault();e.stopPropagation();st.setPointerCapture(e.pointerId);pt.set(e.pointerId,[e.clientX,e.clientY]);if(pt.size===1)moved=0;else moved=99},true);
  st.addEventListener('pointermove',e=>{const o=pt.get(e.pointerId);if(!o)return;const n=[e.clientX,e.clientY];
    if(pt.size===2){const b=[...pt].find(q=>q[0]!==e.pointerId)[1],d=(u,v)=>Math.hypot(u[0]-v[0],u[1]-v[1]);
      Z.x+=(n[0]-o[0])/2;Z.y+=(n[1]-o[1])/2;zoom(Z.k*d(n,b)/Math.max(20,d(o,b)),(n[0]+b[0])/2,(n[1]+b[1])/2)}
    else{moved+=Math.abs(n[0]-o[0])+Math.abs(n[1]-o[1]);if(Z.k>1&&moved>6){Z.x+=n[0]-o[0];Z.y+=n[1]-o[1];look()}}
    pt.set(e.pointerId,n)});
  for(const ev of['pointerup','pointercancel'])st.addEventListener(ev,e=>{if(!pt.delete(e.pointerId)||ev!=='pointerup'||pt.size||moved>10)return;
    const t=performance.now();if(t-tap<320&&Math.hypot(e.clientX-tx,e.clientY-ty)<40){zoom(Z.k>1?1:2,e.clientX,e.clientY);tap=0}else tap=t,tx=e.clientX,ty=e.clientY});
  st.addEventListener('wheel',e=>{if(e.ctrlKey||!e.target.closest('.hit')){e.preventDefault();e.stopPropagation();zoom(Z.k*Math.exp(-e.deltaY*.0022),e.clientX,e.clientY)}},{capture:true,passive:false});
}
''')
s=s.replace("const s=Math.min((rot?H:W)/866,(rot?W:H)/528);","const s=Math.min((rot?H:W)/884,(rot?W:H)/546);")

X='<svg class="i" viewBox="0 0 24 24"><path d="M6 6l12 12M18 6 6 18"/></svg>'
bar=re.sub(r'@TAB:(\w+):([^:]+):(.*?)@(?=@|<)',lambda m:'<button id="t-%s"%s aria-expanded="false"><svg class="i" viewBox="0 0 24 24">%s</svg><span>%s</span><u hidden></u></button>'%(m[1],'' if m[1] in('mac','stu','jeu','look','lib','fm1','reg') else ' class="app"',m[3],m[2]),open(D+'ui.html').read())
GO='<button id="go" class="go app hit" hidden><svg class="i" viewBox="0 0 24 24"><path d="M2 12c2.4-4.4 5.8-6.600 10-6.600s7.600 2.200 10 6.600c-2.400 4.400-5.800 6.600-10 6.600S4.400 16.400 2 12z"/><circle cx="12" cy="12" r="3.200"/></svg>Voir et jouer en direct</button>'
bar=bar.replace('@CLOSE@','<button class="x" aria-label="Fermer">'+X+'</button>').replace('@X@',X); assert '@' not in bar,bar[bar.index('@'):][:80]
s,n=re.subn(r'<div id="bar">.*?</div>',lambda m:bar,s,count=1,flags=re.S); assert n==1
s=s.replace("ac.resume();$('snd').textContent='Son activé';","ac.resume();")
s=s.replace("if(ac){ac.resume();return}","if(ac){if(!rst&&!document.hidden)ac.resume();return}")
i=s.index("$('lock').onclick"); j=s.index("$('reboot').onclick")
s=s[:i]+'''const say=t=>{const m=$('msg');m.textContent=t;m.style.opacity=1;clearTimeout(say.t);say.t=setTimeout(()=>m.style.opacity=0,2600+30*t.length)};
const APP=!!(window.Capacitor&&window.Capacitor.isNativePlatform&&window.Capacitor.isNativePlatform());   /* the Android app: always full screen */
if(!APP)document.querySelectorAll('.app').forEach(e=>e.remove());
@PAGES@
@SUN@
/* the finishes: the first is in the page, the others are fetched when chosen */
const FIN=[['Crème et noir','#dbcfb2','#262628'],['Noir','#4a4a4c','#222224'],['Rose et violet','#d688cd','#9263bc'],['Orange','#e85c26','#a24836'],['Noir et vert','#3b3b3c','#5cc7ae'],['Blanc et bleu','#f3eee3','#4a729d'],['Blanc et violet','#f1ede4','#7a38b4'],['Blanc et vert','#f1ede4','#5cc7ae']];
let fin=0;const keep=[];
async function finish(i,quiet){
  const V=['b','p','nb','np'],st=document.documentElement.style;
  if(i){try{keep[i]=keep[i]||await Promise.all(V.map(async v=>{const m=new Image();m.src='f/'+v+i+'.webp';await m.decode();return m}))}
    catch(e){if(!quiet)say("Cette couleur n'a pas pu se charger");return}}
  V.forEach(v=>i?st.setProperty('--'+v,'url("'+new URL('f/'+v+i+'.webp',document.baseURI)+'")'):st.removeProperty('--'+v));
  document.documentElement.classList.toggle('tint',i>1);fin=i;mark();leds.forEach(l=>l.v=-1);
  try{localStorage.setItem('fm1-couleur',i)}catch(e){}
}
FIN.forEach(([n,a,b],i)=>{const e=document.createElement('button');e.setAttribute('aria-label',n);e.style.setProperty('--g','linear-gradient(135deg,'+a+' 50%,'+b+' 50%)');e.onclick=()=>finish(i);$('cols').insertBefore(e,$('cn'))});
function mark(){[...$('cols').querySelectorAll('button')].forEach((e,i)=>e.classList.toggle('on',i===fin));$('cn').textContent=FIN[fin][0]}
mark();
/* the relay: the real FM-1's USB audio input, played on whatever the phone plays on */
const HOW="Branche la FM-1 en USB et connecte l'enceinte au téléphone en Bluetooth, puis démarre.";
const RAW={echoCancellation:false,noiseSuppression:false,autoGainControl:false,channelCount:{ideal:2}};
const LOOK='Je cherche la FM-1…';
const isUsb=l=>/usb|felucca|fm-?1|sloop/i.test(l);
let rst=null,rac=null,rwk=null,rbusy=false,rgen=0;$('rt').textContent=HOW;
function rstop(t){rgen++;if(rst)rst.getTracks().forEach(q=>{q.onended=null;q.stop()});if(rac)rac.close();if(rwk)rwk.release().catch(()=>{});rst=rac=rwk=null;if(t!==LOOK)sound();
  $('t-fm1').classList.remove('on');$('rb').textContent='Démarrer';$('lvi').style.transform='scaleX(0)';$('rt').textContent=t||HOW}
async function rstart(id){
  if(rbusy)return;rbusy=true;rstop(LOOK);let ctx=null,st=null;
  try{
    if(!navigator.mediaDevices)throw{name:'NotAllowedError'};
    ctx=new(window.AudioContext||window.webkitAudioContext)({latencyHint:'interactive'});ctx.resume();
    const get=d=>navigator.mediaDevices.getUserMedia({audio:d?{...RAW,deviceId:{exact:d}}:RAW});
    st=await get(id);
    const ins=(await navigator.mediaDevices.enumerateDevices()).filter(d=>d.kind==='audioinput'),s=$('rs');
    s.replaceChildren(...ins.map((d,i)=>new Option(d.label||'Entrée '+(i+1),d.deviceId)));$('rl').hidden=ins.length<1;
    let cur=st.getAudioTracks()[0].getSettings().deviceId;
    if(!id){const u=ins.find(d=>isUsb(d.label));
      if(!u){s.insertBefore(new Option('Choisir…',''),s.firstChild);s.value='';st.getTracks().forEach(t=>t.stop());ctx.close();sound();
        $('rt').textContent="Je ne trouve pas la FM-1 en USB. Vérifie le câble, ou choisis l'entrée toi-même (pas le micro du téléphone : ça sifflerait).";rbusy=false;return}
      if(u.deviceId!==cur){st.getTracks().forEach(t=>t.stop());st=await get(u.deviceId);cur=u.deviceId}}
    s.value=cur;rst=st;rac=ctx;const g=++rgen;
    const src=ctx.createMediaStreamSource(st),an=ctx.createAnalyser();an.fftSize=1024;src.connect(ctx.destination);src.connect(an);
    st.getAudioTracks()[0].onended=()=>rstop('La FM-1 a été débranchée.');
    if(ac&&ac.state==='running'){await ac.suspend()}
    $('t-fm1').classList.add('on');$('rb').textContent='Arrêter';
    $('rt').textContent="Tu entends la vraie FM-1. Règle USB AUDIO sur FULL dans son menu, et garde cette page ouverte.";
    const b=new Float32Array(1024);let pk=0;(function m(){if(g!==rgen)return;an.getFloatTimeDomainData(b);let v=0;for(const q of b)v=Math.max(v,Math.abs(q));
      pk=Math.max(v,pk*.92);$('lvi').style.transform='scaleX('+Math.max(0,Math.min(1,1+20*Math.log10(pk+1e-6)/48))+')';requestAnimationFrame(m)})();
    try{rwk=await navigator.wakeLock.request('screen')}catch(e){}
  }catch(e){if(st)st.getTracks().forEach(t=>t.stop());if(ctx&&ctx.state!=='closed')ctx.close();rst=rac=null;
    sound();$('rt').textContent=e.name==='NotAllowedError'?APP?"Accès à l'entrée audio refusé. Autorise le micro pour Pink Sloop dans les réglages d'Android, puis redémarre.":"Accès à l'entrée audio refusé. Dans l'application Claude ce n'est pas possible : ouvre le lien dans Chrome et autorise le micro, puis redémarre.":e.name==='NotFoundError'||e.name==='OverconstrainedError'?"Aucune entrée audio trouvée. Vérifie que la FM-1 est branchée et allumée.":"Ça n'a pas marché : "+(e.message||e.name)}
  rbusy=false}
$('rb').onclick=()=>rst?rstop():rstart();
$('rs').onchange=e=>{if(e.target.value)rstart(e.target.value)};
/* sound and full screen by themselves: at once in the app; a browser wants a first touch */
async function whole(){const d=document.documentElement,q=d.requestFullscreen||d.webkitRequestFullscreen;if(!q||document.fullscreenElement)return;
  try{await q.call(d,{navigationUI:'hide'});}catch(e){}}
let first=!APP;
for(const e of['pointerup','keyup'])addEventListener(e,()=>{if(x)sound();if(first){first=false;whole()}},true);
document.addEventListener('visibilitychange',()=>{if(ac&&!rst)document.hidden?ac.suspend():ac.resume()});
for(const e of['fullscreenchange','webkitfullscreenchange'])document.addEventListener(e,fit);
try{const c=+localStorage.getItem('fm1-couleur');if(c>0&&c<8)finish(c,true)}catch(e){}
'''+s[j:]
s=s.replace("function fit(){const W=","function fit(){{const c=document.documentElement.classList;c.toggle('wide',innerWidth>innerHeight);c.toggle('slim',innerWidth>innerHeight&&innerWidth<innerHeight*1.95)}const W=",1)
s=s.replace("$('snd').onclick=sound;\n",'');assert "'snd'" not in s
O='../../web/'
js=lambda n:re.sub(r'^export ','',open(O+n).read(),flags=re.M)
def ota():
    """the installer's own code without its waits: the FM-1 asks for one block, takes it, asks for the next, and asks again for one that was lost
    (firmware/src/ota.c ota_read); a block asked twice brings the 10 ms back"""
    o=js('fm1ota.js')
    for a,b,n in (("let served = 0, last = Date.now();","let served = 0, last = Date.now(), before = -1, pause = 0;",1),
                  ("await sleep(10);","if (r.addr === before) pause = 10;\n      before = r.addr;\n      if (pause) await sleep(pause);",1),
                  ("await sleep(2000);","await sleep(50);",2),("await sleep(3000);","await sleep(700);",3),("await sleep(1000);","await sleep(250);",1)):
        assert o.count(a)==n,(o.count(a),a); o=o.replace(a,b)
    return o
assert s.count('<div id="stage">')==1; s=s.replace('<div id="stage">','<div id="stage">'+GO)
app=open(D+'app.js').read().replace('@LIB@',open(D+'lib.js').read()).replace('@OTA@',ota()).replace('@PKG@',js('fm1pkg.js')).replace('@MIR@',open(D+'mirdec.js').read());assert '</script' not in app
s=s.replace('boot().catch(','const booted=boot();booted.then(sound).catch(')
s=s.replace("$('bar').textContent='Le simulateur ne démarre pas : '+e.message","say('Le simulateur ne démarre pas : '+e.message)")
k=s.rindex('</script>');s=s[:k]+app+s[k:]
# the app's live picture of the real FM-1 (app.js) in place of the simulator: its screen, lights, keys and knobs
def one(a,b,n=1):
    global s
    assert s.count(a)==n,(s.count(a),a[:80]); s=s.replace(a,b)
one("let last=0,silent=0;","let far=null,farKnob=null;                             /* (app.js: the keys and knobs here, on the real FM-1) */\nlet last=0,silent=0,grey=false;                         /* grey: the real FM-1 is there and not shown live (app.js) */")
one("function draw(){const q=new Uint32Array(x.memory.buffer,x.sim_rgba(),57600);\n","let live=null;                                         /* the real FM-1's picture (app.js): its points as the panel gets them */\nfunction draw(){const q=!intro&&live||new Uint32Array(x.memory.buffer,x.sim_rgba(),57600);\n  if(live&&!intro)for(let i=0;i<57600;i++){const c=q[i];spx[i]=LCD[c>>8|(c&255)<<8]}else\n")
one("function loop(t){\n  requestAnimationFrame(loop);\n","let soonT=0,owed=0,game9=()=>false;const soon1=ms=>{clearTimeout(soonT);soonT=setTimeout(()=>requestAnimationFrame(loop),ms)};\nfunction loop(t){\n  soon1(intro?18:live||grey?400:idle===2?900:idle?100:game9()?12:eco||S?48:18);\n")
one("  if(!x||t-last<32)return;\n","  if(!x||t-last<(!game9()&&(eco||S)?ultra9?100:60:31)||!intro&&!live&&!grey&&rest(t))return;\n")
one("  x.sim_frame();draw();lights();\n","  /* the machine draws 30 pictures a second, and its games go by them: those a busy phone missed are made up, not shown */\n  let n=1;if(!intro){owed=Math.min(140,owed+dt);n=Math.floor((owed+3)/33.4);owed-=n*33.4}\n  for(;n>0;n--)if(x.sim_frame()&&intro)introEnd();if(intro&&++bootF===52)introGo(3600);if(!S&&!game9()){draw();lights()}\n")
one("  const dt=Math.min(100,t-last);last=t;\n","  const dt=Math.min(130,t-last);last=t;if((live||grey)&&!intro)return;\n")
one("const m=await WebAssembly.instantiate(bytes,{});\n  x=m.instance.exports; x.sim_init();","const m=(await WebAssembly.instantiate(bytes,{})).instance.exports;if(!fresh)await norIn(m);else new Uint8Array(m.memory.buffer).fill(255,m.sim_nor(),m.sim_nor()+0x100000);m.sim_init();norAt=fresh?-1:m.sim_nor_n();x=m;")
one("async function boot(){","async function boot(fresh){")
one("held.forEach(f=>f());boot()}","held.forEach(f=>f());norOut(true).then(()=>boot())}")
one("if(ac){if(!rst&&!document.hidden)ac.resume();return}","if(ac){if(!rst&&!live&&!grey&&!document.hidden)ac.resume();return}")
one("  el.addEventListener('pointerdown',e=>{e.preventDefault();\n    el.setPointerCapture","  el.addEventListener('pointerdown',e=>{e.preventDefault();if(grey||live&&!far)return;\n    el.setPointerCapture")
one("const leds=[],hits=[];","const leds=[],hits=[],dials={};")
one("cap.style.opacity=1;set(1)})","cap.style.opacity=1;live?far(set.i,1):set(1)})")
one("delete el.dataset.d;cap.style.opacity=0;set(0)}","delete el.dataset.d;if(live)far(set.i,0);else{cap.style.opacity=0;set(0)}}")
one("cap,set]);","cap,set]);set.i=i;")
one("  const turn=d=>{if(enc<0)","  dials[enc]=(d,to)=>{f=to===undefined?f+d:to;show()};\n  const turn=d=>{if(grey)return;if(live){if(far)farKnob(enc,d);return}if(enc<0)")
one("function lights(){glow();leds.forEach((l,i)=>{const v=x.sim_led(i);","function lights(of=x.sim_led,to=x.sim_lights()){glow();if(to!==lv){lv=to;leds.forEach(l=>l.v=-1)}leds.forEach((l,i)=>{const v=of(i);")
one("new Uint8Array(x.memory.buffer,x.sim_rgba(),230400)","new Uint8Array(live?sim.data.buffer:x.memory.buffer,live?0:x.sim_rgba(),230400)")
one("addEventListener('visibilitychange',()=>{if(ac&&!rst)document.hidden?ac.suspend():ac.resume()})","addEventListener('visibilitychange',()=>{if(ac&&!rst&&!live&&!grey&&!away(document.hidden))document.hidden?ac.suspend():ac.resume()})")
one("node.connect(ac.destination);ac.resume();","node.connect(ac.destination);live||grey?ac.suspend():ac.resume();")
one("let first=!APP;","let away=()=>false,first=!APP;                          /* (away: the app keeps the music going in the background) */")
one("if(grey||live&&!far)return;","if(hook&&hook(set.i))return;if(grey||live&&!far)return;")
one("let far=null,farKnob=null;","let hook=null;const turns={};                          /* (play.js: what a touch does instead) */\nlet far=null,farKnob=null;")
one("  hit.addEventListener('pointerdown',e=>{e.preventDefault();hit.setPointer","  turns[enc]=turn;\n  hit.addEventListener('pointerdown',e=>{e.preventDefault();if(helping){hook('k'+enc);return}hit.setPointer")
one("l.lit.style.opacity=d+(n-d)*dk}","const o=tint(i,v,d+(n-d)*dk);l.lit.style.opacity=o;}")
one("if(ac){if(!rst&&!live","if(ac){if((!rst||solo)&&!live")
one("say=t=>{const m=$('msg');","say=t=>{log1(t);const m=$('msg');")
one('rot=H>W;','rot=false;')
one('@PAGES@','@PAGES@\n@LINK@\n@PLAY@\n@STUDIO@')
TXT=[[c.strip() for c in l.rstrip('\n').split(' | ')] for l in open(D+'lang.txt') if l.strip()]; assert all(len(t)==10 for t in TXT)
import json
one('@PAGES@',open(D+'ui.js').read().replace('@LANG@',json.dumps(TXT,ensure_ascii=False,separators=(',',':')).replace('</','<\\/')))
one('@PLAY@',open(D+'play.js').read())
one('@LINK@',open(D+'link.js').read())
one('@STUDIO@',open(D+'smp.js').read()+open(D+'studio.js').read()+open(D+'bank.js').read()+open(D+'song.js').read()+open(D+'gen.js').read()+open(D+'make.js').read()+open(D+'jeu.js').read().replace('@JEUX@',open(D+'jeux.json').read())+open(D+'home.js').read()+open(D+'fond.js').read()+open(D+'look.js').read().replace('@ICONS@',open(D+'icons.json').read()).replace('@LOOKS@',open(D+'look.json').read()).replace('PAN9',repr('data:image/webp;base64,'+b(D+'pan9.webp'))))
one('@SUN@',open(D+'sun.js').read().replace('@TOWNS@',open(D+'towns.txt').read())+'dusk();')
# every element the script reaches for is there (one that was gone once kept the sound off the Bluetooth speaker, silently)
_i=s.rindex('<script>'); _ids=set(re.findall(r'\bid="([\w-]+)"',s))|set(re.findall(r"\.id='([\w-]+)'",s))|set(re.findall(r"id:'([\w-]+)'",s))
_no=set(re.findall(r"\$\('([\w-]+)'\)",s[_i:]))-_ids-{'st-u'}; assert not _no,('missing in the page',_no)
for f in ['../www/index.html']: open(f,'w').write(s)
print(len(s))
