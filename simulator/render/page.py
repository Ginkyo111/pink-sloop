import re,base64
b=lambda f:base64.b64encode(open(f,'rb').read()).decode()
s=open('base.html').read()
s=s.replace('@WASM@',b('../src/sim.wasm'))
D='./'
i=s.index('<style>'); j=s.index('</style>')
css='''<style>
:root{--b:url(@BASE@);--p:url(@PRESS@);--nb:url(@BASEN@);--np:url(@PRESSN@)}
*{box-sizing:border-box;-webkit-user-select:none;user-select:none;-webkit-touch-callout:none}
html,body{margin:0;height:100%;background:#1d1511;color:#eee;font:13px system-ui,sans-serif;overflow:hidden;overscroll-behavior:none}
#bar{position:absolute;z-index:3;left:0;right:0;top:0;height:60px;display:flex;justify-content:center;align-items:center;gap:clamp(4px,calc((100vw - 320px)/7),12px)}
#bar button,#cols button{flex:none;width:44px;height:44px;border-radius:50%;border:0;padding:0;color:#efe6d6;cursor:pointer;background:radial-gradient(circle at 36% 28%,#4b4541,#292523 55%,#191614);box-shadow:inset 0 1px 1px rgba(255,255,255,.28),inset 0 -2px 4px rgba(0,0,0,.5),0 3px 7px rgba(0,0,0,.65)}
#bar svg{width:21px;height:21px;display:block;margin:auto;fill:none;stroke:currentColor;stroke-width:1.9;stroke-linecap:round;stroke-linejoin:round}
#bar button:active{transform:scale(.94)}
#bar button.on{color:#1c1713;background:radial-gradient(circle at 36% 28%,#fffaf0,#ead9b4 60%,#c7b48a)}
#bar button:focus-visible,#cols button:focus-visible{outline:2px solid #fff;outline-offset:2px}
#cols{position:absolute;z-index:4;left:50%;top:62px;transform:translateX(-50%);width:max-content;max-width:calc(100% - 16px);padding:12px;border-radius:18px;background:rgba(24,19,17,.94);box-shadow:0 8px 26px rgba(0,0,0,.7),inset 0 1px 0 rgba(255,255,255,.12);display:grid;grid-template-columns:repeat(4,44px);gap:12px;justify-content:center}
#cols[hidden]{display:none}
#cols button.on{outline:3px solid #fff;outline-offset:2px}
#cols p,#msg{margin:0;grid-column:1/-1;text-align:center;font:600 14px system-ui}
#msg{position:absolute;z-index:5;left:50%;bottom:18px;transform:translateX(-50%);width:max-content;max-width:calc(100% - 32px);padding:10px 16px;border-radius:14px;background:rgba(10,8,7,.92);color:#fff;opacity:0;transition:opacity .3s;pointer-events:none}
.wide #bar{right:auto;left:env(safe-area-inset-left,0px);bottom:0;width:60px;height:auto;flex-direction:column;gap:8px}
.wide #cols,.wide #rel{left:calc(66px + env(safe-area-inset-left,0px));top:50%;transform:translateY(-50%)}
#rel{position:absolute;z-index:4;left:50%;top:62px;transform:translateX(-50%);width:min(320px,calc(100% - 16px));padding:14px 16px 16px;border-radius:18px;background:rgba(24,19,17,.96);box-shadow:0 8px 26px rgba(0,0,0,.7),inset 0 1px 0 rgba(255,255,255,.12);font:15px/1.4 system-ui}
#rel[hidden],#rel label[hidden]{display:none!important}
#rel b{font-size:16px}#rel p{margin:6px 0 10px}#rel label{display:block;margin-bottom:10px}
#rel select{display:block;width:100%;height:44px;margin-top:4px;border-radius:10px;border:1px solid #6b5f55;background:#120e0c;color:#fff;font:16px system-ui;padding:0 8px}
#rel button{width:100%;height:44px;border:0;border-radius:22px;font:600 15px system-ui;color:#1c1713;background:linear-gradient(#fffaf0,#d3c29a)}
#rel button:focus-visible,#rel select:focus-visible{outline:2px solid #fff;outline-offset:2px}
#lv{height:8px;border-radius:4px;background:#000;overflow:hidden;margin:0 0 12px}#lv i{display:block;height:100%;width:100%;background:#8fd0ff;transform:scaleX(0);transform-origin:0 0}
@media(max-height:385px){.wide #bar button{width:38px;height:38px}.wide #bar{gap:6px}}
#stage{position:absolute;inset:60px 0 0}
.wide #stage{inset:0 env(safe-area-inset-right,0px) 0 calc(60px + env(safe-area-inset-left,0px))}
#dev{position:absolute;left:50%;top:50%;width:904px;height:566px}
#dev>*{position:absolute}
#base{left:-40px;top:-40px;width:984px;height:646px;background:var(--b) 0 0/100% 100%;-webkit-mask-image:linear-gradient(90deg,transparent,#000 3.6%,#000 96.4%,transparent);mask-image:linear-gradient(90deg,transparent,#000 3.6%,#000 96.4%,transparent)}
#base::before,#base::after{content:"";position:absolute;left:0;right:0;height:34px}
#base::before{top:0;background:linear-gradient(#1d1511,rgba(29,21,17,0))}
.dark #base::before{background:linear-gradient(#05060a,rgba(5,6,10,0))}
#base::after{bottom:0;background:linear-gradient(rgba(29,21,17,0),#1d1511)}
.dark #base::after{background:linear-gradient(rgba(5,6,10,0),#05060a)}
#c{left:272px;top:84px;width:150px;height:150px;image-rendering:pixelated;pointer-events:none;border-radius:2px;box-shadow:0 0 14px rgba(150,170,255,.10)}
#glass{left:247px;top:59px;width:201px;height:201px;border-radius:17px;pointer-events:none;overflow:hidden;box-shadow:inset 1px 1px 1px rgba(255,255,255,.22),inset -1px -1px 1px rgba(255,255,255,.06)}
.cap{background:var(--p);background-size:984px 646px;opacity:0;pointer-events:none}
.lit{background:url(@LIGHT@);background-size:448px 188px;opacity:0;pointer-events:none}
.dial{width:48px;height:48px;border-radius:50%;clip-path:circle(22px);background:url(@KNOB@);background-size:960px 48px;pointer-events:none}
#night{position:absolute;inset:0;background:var(--nb) 0 0/100% 100%;opacity:0;transition:opacity .5s;pointer-events:none}
#halo{left:167px;top:-21px;width:361px;height:361px;opacity:0;pointer-events:none;-webkit-mask-image:radial-gradient(closest-side,#000 40%,rgba(0,0,0,.35) 62%,transparent);mask-image:radial-gradient(closest-side,#000 40%,rgba(0,0,0,.35) 62%,transparent)}
.lit i{display:none;position:absolute;inset:-26px -34px;background:radial-gradient(closest-side,rgba(120,180,255,.30),rgba(100,165,255,.10) 45%,transparent)}
.lit.red i{background:radial-gradient(closest-side,rgba(255,60,40,.34),rgba(255,40,30,.10) 45%,transparent)}
.dark,.dark body{background:#05060a}
.dark #night{opacity:1}
.dark #halo{opacity:.17}
.dark #glass{opacity:.28}
.dark #c{box-shadow:0 0 26px 3px rgba(140,160,255,.16)}
.dark .cap{background-image:var(--np)}
.dark .dial{background-image:url(@KNOBN@)}
.dark .lit i{display:block}
.dark #bar button{color:#a9b6d0;background:radial-gradient(circle at 36% 28%,#20242e,#0e1016 60%,#08090d);box-shadow:inset 0 1px 1px rgba(255,255,255,.10),0 3px 7px #000}
.dark #bar button.on{color:#e9f3ff;box-shadow:inset 0 0 0 1.5px #8fbaff,0 0 14px rgba(110,170,255,.55)}
.hit{cursor:pointer;touch-action:none}
'''
for k,f in [('BASE','f/b0'),('PRESS','f/p0'),('LIGHT','light'),('KNOB','knob'),('BASEN','f/nb0'),('PRESSN','f/np0'),('KNOBN','nknob')]: css=css.replace('@%s@'%k,'data:image/webp;base64,'+b(D+f+'.webp'))
s=s[:i]+css+s[j:]
s=s.replace('user-scalable=no">','user-scalable=no,viewport-fit=cover">',1)
s=s.replace('</title>','</title>\n<meta name="claude:search" content="A photorealistic FM-1 synthesizer simulator that runs in the browser: cream plastic body, black rubber keys and buttons, knurled knobs and a glass screen on a wooden desk. Eight case colours, full screen, and a night mode where the backlight glows in the dark. It can also relay a real FM-1 plugged in over USB to a Bluetooth speaker. Press keys, turn knobs, play and record loops with sound. Also known as Pink Sloop, SLOOP firmware emulator, pocket groovebox.">',1)
s=s.replace('<svg id="p" width="904" height="566" viewBox="0 0 904 566"></svg><canvas id="c" width="240" height="240"></canvas>','''<div id="base"><div id="night"></div></div><div id="halo"></div><canvas id="c" width="240" height="240"></canvas><div id="glass"><svg width="201" height="201" viewBox="0 0 201 201"><defs><linearGradient id="g1" x1="0" y1="0" x2=".75" y2="1"><stop offset="0" stop-color="#fff" stop-opacity=".22"/><stop offset=".55" stop-color="#e8f0ff" stop-opacity=".06"/><stop offset="1" stop-color="#fff" stop-opacity="0"/></linearGradient><linearGradient id="g2" x1="0" y1="0" x2="1" y2="1"><stop offset="0" stop-color="#fff" stop-opacity="0"/><stop offset="1" stop-color="#cfe0ff" stop-opacity=".10"/></linearGradient></defs><path d="M0 0H128Q84 70 0 118Z" fill="url(#g1)"/><path d="M146 0H164Q104 104 0 164V143Q88 92 146 0Z" fill="url(#g1)" opacity=".55"/><path d="M201 120V201H110Q172 176 201 120Z" fill="url(#g2)"/></svg></div>''',1)
i=s.index("const NS='http"); j=s.index('function fit()')
js='''const dev=$('dev');let vol=.8,rot=false;
const box=(c,x,y,w,h)=>{const e=document.createElement('div');if(c)e.className=c;e.style.cssText='left:'+x+'px;top:'+y+'px;width:'+w+'px;height:'+h+'px';dev.appendChild(e);return e};
const leds=[],hits=[];
function hold(el,cap,set){
  const off=()=>{delete el.dataset.d;cap.style.opacity=0;set(0)};
  el.addEventListener('pointerdown',e=>{e.preventDefault();
    if(el.dataset.d){off();return}
    el.setPointerCapture(e.pointerId);el.dataset.d=1;cap.style.opacity=1;set(1);
    if(lock)held.push(off)});
  for(const ev of['pointerup','pointercancel'])el.addEventListener(ev,()=>{if(el.dataset.d&&!lock)off()});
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
function night(n){nm=n;document.documentElement.classList.toggle('dark',n);$('night-b').classList.toggle('on',n);
  leds.forEach(l=>l.v=-1);try{localStorage.setItem('fm1-nuit',n?1:0)}catch(e){}}
/* at night the screen lights the case round it: its average colour, a few times a second */
function glow(){if(!nm||++ht%6)return;const p=new Uint8Array(x.memory.buffer,x.sim_rgba(),230400);let r=0,g=0,b=0,n=0;
  for(let i=0;i<230400;i+=764){r+=p[i];g+=p[i+1];b+=p[i+2];n++}
  const k=2.6/n,c=v=>Math.min(255,v*k|0);$('halo').style.backgroundColor='rgb('+c(r)+','+c(g)+','+c(b)+')'}
function lights(){glow();leds.forEach((l,i)=>{const v=x.sim_led(i);if(v===l.v)return;l.v=v;
  const t=!nm&&fin>1;l.lit.style.opacity=v===2?1:v===1?(t?.22:l.key?(nm?.42:.34):.5):v===3?(t?.12:.24):v===4?.6:0})}
'''
s=s[:i]+js+s[j:]
s=s.replace("const s=Math.min((rot?H:W)/866,(rot?W:H)/528);","const s=Math.min((rot?H:W)/884,(rot?W:H)/546);")

ic=lambda id,label,d:'<button id="%s" aria-label="%s" title="%s"><svg viewBox="0 0 24 24">%s</svg></button>'%(id,label,label,d)
bar='<div id="bar">'+ic('snd','Son','<path d="M4 9.5v5h3.5L12 18.5v-13L7.5 9.5Z"/><path class="w" d="M15.5 9a4.2 4.2 0 0 1 0 6M18 6.5a7.8 7.8 0 0 1 0 11"/>')+ic('lock','Garder les touches enfoncées','<rect x="5.5" y="11" width="13" height="8.5" rx="2"/><path d="M8.5 11V8a3.5 3.5 0 0 1 7 0v3"/>')+ic('night-b','Mode nuit','<path d="M19.5 14.2A8 8 0 0 1 9.8 4.5a8 8 0 1 0 9.7 9.7Z"/>')+ic('col','Couleur de la machine','<path d="M12 3.5s6 6.4 6 10.6a6 6 0 0 1-12 0C6 9.900 12 3.5 12 3.5Z"/><path d="M9.3 14.500a2.800 2.800 0 0 0 2.700 2.700"/>')+ic('reboot','Redémarrer','<path d="M12 4v7.500"/><path d="M7.200 6.800a7.200 7.200 0 1 0 9.600 0"/>')+ic('full','Plein écran','<path d="M4.500 9V4.500H9M15 4.500h4.500V9M19.500 15v4.500H15M9 19.500H4.500V15"/>')+ic('relay','Écouter la vraie FM-1 (USB) sur une enceinte','<rect x="3" y="8" width="6.500" height="8" rx="1.500"/><path d="M12 12h1.500"/><rect x="15.500" y="4" width="6" height="16" rx="1.800"/><circle cx="18.500" cy="14.300" r="1.700"/><path d="M18.500 8h.010"/>')+'</div><div id="rel" hidden><b>Vraie FM-1 vers enceinte</b><p id="rt"></p><label id="rl" hidden>Entrée audio<select id="rs"></select></label><div id="lv"><i id="lvi"></i></div><button id="rb">Démarrer</button></div><div id="cols" hidden><p id="cn"></p></div><div id="msg" role="status"></div>'
s,n=re.subn(r'<div id="bar">.*?</div>',lambda m:bar,s,count=1,flags=re.S); assert n==1
s=s.replace("ac.resume();$('snd').textContent='Son activé';","ac.resume();sbtn();")
s=s.replace("if(ac){ac.resume();return}","if(ac){(ac.state==='running'?ac.suspend():ac.resume()).then(sbtn);return}")
i=s.index("$('lock').onclick"); j=s.index("$('reboot').onclick")
s=s[:i]+'''function sbtn(){$('snd').classList.toggle('on',!!ac&&ac.state==='running')}
const say=t=>{const m=$('msg');m.textContent=t;m.style.opacity=1;clearTimeout(say.t);say.t=setTimeout(()=>m.style.opacity=0,2600)};
$('lock').onclick=()=>{lock=!lock;$('lock').classList.toggle('on',lock);if(!lock){held.forEach(f=>f());held=[]}say(lock?'Les touches restent enfoncées':'Les touches se relâchent')};
$('night-b').onclick=()=>night(!nm);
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
FIN.forEach(([n,a,b],i)=>{const e=document.createElement('button');e.setAttribute('aria-label',n);e.style.background='linear-gradient(135deg,'+a+' 50%,'+b+' 50%)';e.onclick=()=>finish(i);$('cols').insertBefore(e,$('cn'))});
function mark(){[...$('cols').querySelectorAll('button')].forEach((e,i)=>e.classList.toggle('on',i===fin));$('cn').textContent=FIN[fin][0]}
mark();$('col').onclick=()=>{$('rel').hidden=true;const c=$('cols');c.hidden=!c.hidden};
$('stage').addEventListener('pointerdown',()=>{$('cols').hidden=true;$('rel').hidden=true},true);
/* the relay: the real FM-1's USB audio input, played on whatever the phone plays on */
const APP=!!(window.Capacitor&&window.Capacitor.isNativePlatform&&window.Capacitor.isNativePlatform());   /* the Android app: always full screen */
if(APP)$('full').hidden=true;
const HOW="Branche la FM-1 en USB et connecte l'enceinte au téléphone en Bluetooth, puis démarre.";
const RAW={echoCancellation:false,noiseSuppression:false,autoGainControl:false,channelCount:{ideal:2}};
const isUsb=l=>/usb|felucca|fm-?1|sloop/i.test(l);
let rst=null,rac=null,rwk=null,rbusy=false,rgen=0;$('rt').textContent=HOW;
$('relay').onclick=()=>{$('cols').hidden=true;$('rel').hidden=!$('rel').hidden};
function rstop(t){rgen++;if(rst)rst.getTracks().forEach(q=>{q.onended=null;q.stop()});if(rac)rac.close();if(rwk)rwk.release().catch(()=>{});rst=rac=rwk=null;
  $('relay').classList.remove('on');$('rb').textContent='Démarrer';$('lvi').style.transform='scaleX(0)';$('rt').textContent=t||HOW}
async function rstart(id){
  if(rbusy)return;rbusy=true;rstop('Je cherche la FM-1…');let ctx=null,st=null;
  try{
    if(!navigator.mediaDevices)throw{name:'NotAllowedError'};
    ctx=new(window.AudioContext||window.webkitAudioContext)({latencyHint:'interactive'});ctx.resume();
    const get=d=>navigator.mediaDevices.getUserMedia({audio:d?{...RAW,deviceId:{exact:d}}:RAW});
    st=await get(id);
    const ins=(await navigator.mediaDevices.enumerateDevices()).filter(d=>d.kind==='audioinput'),s=$('rs');
    s.replaceChildren(...ins.map((d,i)=>new Option(d.label||'Entrée '+(i+1),d.deviceId)));$('rl').hidden=ins.length<1;
    let cur=st.getAudioTracks()[0].getSettings().deviceId;
    if(!id){const u=ins.find(d=>isUsb(d.label));
      if(!u){s.insertBefore(new Option('Choisir…',''),s.firstChild);s.value='';st.getTracks().forEach(t=>t.stop());ctx.close();
        $('rt').textContent="Je ne trouve pas la FM-1 en USB. Vérifie le câble, ou choisis l'entrée toi-même (pas le micro du téléphone : ça sifflerait).";rbusy=false;return}
      if(u.deviceId!==cur){st.getTracks().forEach(t=>t.stop());st=await get(u.deviceId);cur=u.deviceId}}
    s.value=cur;rst=st;rac=ctx;const g=++rgen;
    const src=ctx.createMediaStreamSource(st),an=ctx.createAnalyser();an.fftSize=1024;src.connect(ctx.destination);src.connect(an);
    st.getAudioTracks()[0].onended=()=>rstop('La FM-1 a été débranchée.');
    if(ac&&ac.state==='running'){await ac.suspend();sbtn()}
    $('relay').classList.add('on');$('rb').textContent='Arrêter';
    $('rt').textContent="Tu entends la vraie FM-1. Règle USB AUDIO sur FULL dans son menu, et garde cette page ouverte.";
    const b=new Float32Array(1024);let pk=0;(function m(){if(g!==rgen)return;an.getFloatTimeDomainData(b);let v=0;for(const q of b)v=Math.max(v,Math.abs(q));
      pk=Math.max(v,pk*.92);$('lvi').style.transform='scaleX('+Math.max(0,Math.min(1,1+20*Math.log10(pk+1e-6)/48))+')';requestAnimationFrame(m)})();
    try{rwk=await navigator.wakeLock.request('screen')}catch(e){}
  }catch(e){if(st)st.getTracks().forEach(t=>t.stop());if(ctx&&ctx.state!=='closed')ctx.close();rst=rac=null;
    $('rt').textContent=e.name==='NotAllowedError'?APP?"Accès à l'entrée audio refusé. Autorise le micro pour Pink Sloop dans les réglages d'Android, puis redémarre.":"Accès à l'entrée audio refusé. Dans l'application Claude ce n'est pas possible : ouvre le lien dans Chrome et autorise le micro, puis redémarre.":e.name==='NotFoundError'||e.name==='OverconstrainedError'?"Aucune entrée audio trouvée. Vérifie que la FM-1 est branchée et allumée.":"Ça n'a pas marché : "+(e.message||e.name)}
  rbusy=false}
$('rb').onclick=()=>rst?rstop():rstart();
$('rs').onchange=e=>{if(e.target.value)rstart(e.target.value)};
const fsel=()=>document.fullscreenElement||document.webkitFullscreenElement;
$('full').onclick=async()=>{const d=document.documentElement;
  try{if(fsel()){await(document.exitFullscreen||document.webkitExitFullscreen).call(document);return}
    const q=d.requestFullscreen||d.webkitRequestFullscreen;if(!q)throw 0;await q.call(d,{navigationUI:'hide'})}
  catch(e){say("Plein écran bloqué ici : ouvre le lien dans ton navigateur");return}
  try{await screen.orientation.lock('landscape')}catch(e){}};
for(const e of['fullscreenchange','webkitfullscreenchange'])document.addEventListener(e,()=>{$('full').classList.toggle('on',!!fsel());fit()});
try{if(localStorage.getItem('fm1-nuit')==='1')night(true);const c=+localStorage.getItem('fm1-couleur');if(c>0&&c<8)finish(c,true)}catch(e){}
'''+s[j:]
s=s.replace("function fit(){const W=","function fit(){document.documentElement.classList.toggle('wide',innerWidth>innerHeight);const W=",1)
s=s.replace("$('bar').textContent='Le simulateur ne démarre pas : '+e.message","say('Le simulateur ne démarre pas : '+e.message)")
for f in ['../www/index.html']: open(f,'w').write(s)
print(len(s))
