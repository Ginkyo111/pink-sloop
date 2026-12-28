/* ------ Style: the firmware's look, chosen here and seen at once on the simulator's screen, then put on the FM-1: its colours (the theme, object 11), its letters, its corners and its boot screen (the look, object 14: firmware gfx.c look_t). Whatever is chosen has the same place in the memory. The application takes the same colours and letters ------ */
const LOOKS=@LOOKS@;
{const cv=$('lk-c'),g2=cv.getContext('2d'),pic=g2.createImageData(240,240),none=new Uint8Array(0),hx=c=>[1,3,5].map(i=>parseInt(c.slice(i,i+2),16)),w565=([r,g,b])=>(r>>3)<<11|(g>>2)<<5|b>>3,neg1=c=>c.map(v=>255-v),mix=(a,b,k)=>a.map((v,i)=>Math.round(v+(b[i]-v)*k)),css=c=>'#'+c.map(v=>v.toString(16).padStart(2,'0')).join('');
/* the colours: the four tracks, what is about all of them, the large type's top and foot, the ground (a light one: the panel in negative, dark writing) */
const lum=c=>{const l=c.map(v=>(v/=255)<=.04?v/12.9:((v+.055)/1.055)**2.4);return .2126*l[0]+.7152*l[1]+.0722*l[2]},con=(a,b)=>{const x=lum(a),y=lum(b);return(Math.max(x,y)+.05)/(Math.min(x,y)+.05)},K0=[0,0,0],W0=[255,255,255];
const BASE=[['ROSE','#ff0078 #00e068 #ffaa00 #ff3800','#ff3caa #b05aff #4682ff #00cdff','#ff3caa','#00c8ff','#000000'],
['BLACK','#ffffff #c4c4c4 #949494 #707070','#ffffff #d0d0d0 #a8a8a8 #808080','#ffffff','#8a8a8a','#000000'],
['BLANC','#e6006c #009a4e #d97a00 #e03000','#e0208c #7a3ce0 #2060e0 #0090c0','#e0208c','#0090d0','#ffffff'],
['GRIS','#ff4a9a #3ae08a #ffc040 #ff7a50','#ff6ab8 #b88aff #6aa8ff #4ad8f0','#ffffff','#a8d8ff','#3a3c42'],
['GRIS CLAIR','#d00060 #007a48 #a85c00 #c42c00','#c01878 #6030c8 #1c50c8 #00789c','#c01878','#1c50c8','#c6c7cc'],
['BETON','#b8004e #00583a #6e3a00 #a01c00','#a00c60 #4a1ca8 #0c3aa0 #00566e','#a00c60','#0c3aa0','#93959b'],
['NEGATIF','#00a45c #e0187f #0050ff #0090c8','#00c355 #4fa500 #b97d00 #ff3200','#00c355','#ff3700','#f4f4f6'],
['PAPIER','#c03a2a #4a7a4a #a8701a #3a5a8a','#a04a5a #6a5a9a #3a6a9a #3a8a8a','#c03a2a','#3a5a8a','#f3e8d4'],
['SABLE','#b03060 #2a7a5a #b05a10 #5a4ab0','#b04a30 #8a4a90 #3a6a9a #2a8080','#b04a30','#2a6a80','#d9c29c'],
['POCHE','#1f4a1c #3a6a20 #4a5a10 #7a3a18','#1f4a1c #2f6a3a #4a6a18 #5a5a10','#1f4a1c','#3a6a20','#bccb8c'],
['MENTHE','#d02070 #007a60 #b06000 #5040c0','#c02880 #6a40c0 #1a60b0 #00807a','#00705a','#d02070','#bdf0de'],
['GLACE','#e0206a #007890 #a06000 #5a40d0','#c03090 #6a4ad0 #1a60d0 #0080a0','#1a60d0','#0080a0','#d8eefa'],
['PASTEL','#e0407a #2a9a6a #c07a20 #6a5ad8','#e0509a #9a60d8 #4a80e0 #20a0a8','#e0407a','#6a5ad8','#ffe6ee'],
['BONBON','#d8007a #008a7a #c05000 #7020d0','#d8007a #9020d0 #3050e0 #0088a8','#d8007a','#7020d0','#ffc4e6'],
['CITRON','#d8004a #006a48 #a03a00 #3a28c8','#c8005a #7018b0 #1c40c0 #00668a','#d8004a','#3a28c8','#ffe440'],
['MANDARINE','#8a0040 #004a3a #5a1c00 #2a1888','#8a0048 #4a1090 #10308a #004a5a','#5a0028','#2a1888','#ff8a26'],
['CERISE','#ffffff #ffd04a #ff9ab0 #7ae8ff','#ffb0c8 #ffd04a #ffffff #7ae8ff','#ffffff','#ffb0c0','#8c1030'],
['BLUEPRINT','#ffffff #7ae8ff #ffe060 #ff9ad0','#a8d0ff #7ae8ff #ffffff #ffe060','#ffffff','#7ac8ff','#123f8c'],
['JEAN','#ffb84a #ff8a6a #9ae0ff #f4f0e0','#ffb84a #ff9a7a #a8c8ff #9ae0ff','#ffe0a8','#ffb84a','#22385e'],
['VIOLET','#ffd84a #5affc8 #ff8ad8 #ff9a4a','#ff8ad8 #ffd84a #8ad0ff #5affc8','#ffd84a','#ff8ad8','#4a2394'],
['EMERAUDE','#ffd060 #a8ff8a #ff9a8a #8ae8ff','#ffd060 #a8ff8a #8ae8ff #ffb0e0','#ffe8a0','#8affb8','#0a5a46'],
['CHOCOLAT','#ffb86a #ff8a7a #ffe0a8 #c8e07a','#ffb86a #ff9a8a #ffd89a #c8e07a','#ffe0b8','#e08a4a','#3c241a'],
['OCEAN','#2a86ff #00f0d8 #b45aff #a8ff00','#3a80ff #00beff #00f0be #a0ff3c','#4aa0ff','#00ffb0','#04182e'],
['LAVE','#ff4a18 #ff9400 #ffec00 #ff2aa8','#ff5a1a #ff7c00 #ffb400 #ffec50','#ff5a20','#ffd000','#200702'],
['NEON','#ff00d4 #00ffe0 #f4ff00 #a04aff','#ff00d4 #c04aff #6a78ff #00ffe0','#ff00d4','#00ffe0','#100226'],
['VAPEUR','#ff71ce #01cdfe #c88aff #05ffa1','#ff71ce #c88aff #8a9aff #01cdfe','#ff71ce','#01cdfe','#2c1452'],
['AMBRE','#ffb000 #ff8a00 #ffd060 #ff6a10','#ffb000 #ff9a20 #ffc840 #e08000','#ffd060','#ff7a00','#150b00'],
['TERMINAL','#20ff60 #90ff40 #20d0a0 #d0ff80','#20ff60 #60e080 #20c0a0 #a0ff60','#a0ffb0','#00c850','#001607'],
['FORET','#6ad04a #d8a038 #3ac090 #f07a40','#6ad04a #3ac090 #88b838 #d8a038','#b8e060','#3aa870','#0e2116'],
['OR','#ffd24a #f0a020 #fff0b0 #d88830','#ffd24a #f0b840 #e09030 #fff0b0','#fff0b0','#d08a18','#1c1306'],
['SANG','#ff3048 #ff7a5a #ff8a98 #ffffff','#ff3048 #f0406a #d0407a #ff8090','#ff7080','#d01838','#1e0208'],
['CREPUSCULE','#ff7a5a #e868b8 #ffb45a #8a78ff','#ff7a5a #f0609a #b868d8 #8a78ff','#ffb45a','#c060ff','#2b1038']];
const GROUND='#000000 #26262b #4a4c54 #8f9198 #c6c7cc #ffffff #f3e8d4 #ffd9e6 #ffe440 #ff8a26 #c01c34 #6a1030 #4a2394 #123f8c #0a6a8a #0a5a46 #2f6a28 #3c241a'.split(' ');
/* a colour that is read on the ground: darker, or lighter, until it is */
const read1=(c,g,k)=>{const to=lum(g)>.2?K0:W0;for(let i=0;i<12&&con(c,g)<k;i++)c=mix(c,to,.12);return c};
const rawOf=n=>{const q=[...(BASE.find(q=>q[0]===n)||BASE[0])];if(K.c&&n===K.pal){[1,2].forEach(k=>{const L=q[k].split(' ');(k===1?K.c.t:K.c.m).forEach((c,i)=>{if(c)L[i]=c});q[k]=L.join(' ')});q[3]=K.c.a||q[3];q[4]=K.c.b||q[4]}return q};
const made9=new Map,P=BASE.map(q=>q[0]),palOf=(...A)=>{const p=palO(...A);if(A.length>1||!K.c)return p;const f=c=>read1(hx(c),p.bg,p.w?2.6:2.9),q=rawOf(K.pal);return{...p,t:q[1].split(' ').map(f),m:q[2].split(' ').map(f),a:K.c.a?read1(hx(q[3]),p.bg,3):p.a,b:K.c.b?read1(hx(q[4]),p.bg,3):p.b,A:read1(hx(q[3]),p.bg,p.w?3:2.5),own:true}},palO=(n,bg=K.bg)=>{const q=BASE.find(q=>q[0]===n)||BASE[0],key=q[0]+bg;if(made9.has(key))return made9.get(key);const g=hx(bg||q[5]),w=lum(g)>.2?1:0,ink=w?mix(g,K0,.9):W0,f=c=>read1(hx(c),g,w?2.6:2.9),o={n:q[0],bg:g,w,ink,t:q[1].split(' ').map(f),m:q[2].split(' ').map(f),a:w?ink:read1(hx(q[3]),g,3),b:w?ink:read1(hx(q[4]),g,3),A:read1(hx(q[3]),g,w?3:2.5),own:!!bg&&hx(bg).join()!==hx(q[5]).join()};made9.set(key,o);return o};
const fontOf=n=>LOOKS.fonts.find(f=>f.n===n)||LOOKS.fonts[0],bootOf=n=>LOOKS.boots.find(b=>b.id===n);
const DEF={pal:'ROSE',bg:'',font:'PINK',boot:'',r:0,txt:'',img:'',ic:0,c:null,dial:0,card:0,tile:0,still:0,ultra:0};let K={...DEF};try{K={...DEF,...JSON.parse(mem2('fm1-style')||'{}')}}catch(e){}if(K.boot==='disque')K.boot='vinyl';if(K.boot&&!bootOf(K.boot))K.boot='';
/* the FM-1 has the keys' drawings but the bare one; what does not move there: 1 the cards on the beat, 2 the tracks' pictures, 4 the meters, 8 fewer pictures */
const tile9=()=>K.tile<6?K.tile:0,calm9=()=>K.ultra?15:K.still&7;
const gray9=p=>[...p.t,...p.m,p.a,p.b,p.bg].every(c=>Math.max(...c)-Math.min(...c)<9);
const own=()=>K.pal!=='ROSE'||palOf(K.pal).own||K.font!=='PINK'||K.boot||K.r||K.dial||K.card||tile9()||calm9();
/* letters drawn here from the FM-1's own points */
const bits=f=>f.d||(f.d=unb64(f.b)),pix=(c,f,x,y,s,z,col)=>{const d=bits(f);for(const ch of s.toUpperCase()){let k=ch.charCodeAt(0)-32;if(k<0||k>63)k=31;for(let j=0;j<13;j++){c.fillStyle=typeof col==='function'?col(j):col;for(let i=0;i<8;i++)if(d[k*13+j]>>7-i&1)c.fillRect(x+i*z,y+j*z,z,z)}x+=8*z}},grad1=p=>j=>css(p.w?p.ink:mix(W0,j<5?p.a:p.b,Math.min(1,Math.abs(j-5)*.24)));
/* what goes on the FM-1 */
const shades=p=>[.2,.5,.78,.9,1].map(k=>mix(p.bg,p.ink,k));
const theme1=()=>{const p=palOf(K.pal);if(p.n==='ROSE'&&!p.own)return none;const f=p.w?neg1:c=>c,d=new Uint8Array(40),v=new DataView(d.buffer);v.setUint32(0,0x324D4854,true);[...p.n].slice(0,8).forEach((c,i)=>d[4+i]=c.charCodeAt(0));
  [...shades(p),...p.t,p.bg,p.ink].forEach((c,i)=>v.setUint16(12+2*i,w565(f(c)),true));v.setUint32(36,sum32(d.subarray(0,36)),true);return d};
/* a boot screen with the chosen colours, the owner's words, his picture */
const program=()=>{const b=bootOf(K.boot);if(!b)return new Uint8Array(4);const d=unb64(b.b).slice(),v=new DataView(d.buffer),p=palOf(K.pal);
  if(b.v===3){const raw=rawOf(p.n);[hx(raw[3]),W0,hx(raw[4])].forEach((c,i)=>v.setUint16(26+2*i,w565(read1(c,K0,3)),true))}else if(b.v!==1){const raw=rawOf(p.n);[hx(raw[3]),W0,hx(raw[4]),...raw[1].split(' ').map(hx),...raw[2].split(' ').map(hx)].map(c=>read1(c,K0,3)).forEach((c,i)=>v.setUint16(26+2*i,w565(c),true));v.setUint16(52,w565(K.ic===1?read1(p.A,K0,3):K.ic===2?read1(p.m[3],K0,3):K.ic===3?read1(p.t[1],K0,3):W0),true)}
  const at=q=>{for(let i=56;i<d.length-q.length;i++)if(q.every((c,k)=>d[i+k]===c))return i;return-1};let i=at(Array(20).fill(32));if(i>0)[...K.txt.padEnd(20)].slice(0,20).forEach((c,k)=>d[i+k]=c.charCodeAt(0)>31&&c.charCodeAt(0)<127?c.charCodeAt(0):32);if(i>0){let n=K.txt.trim().length;d[i+n]=0}
  if(b.v===2&&K.img){i=at([72,56,0,0,0,0,0,0]);if(i>0)d.set(unb64(K.img).subarray(0,1008),i+2)}return d};
/* its picture, in the two places after */
const pics=()=>{const b=own()&&bootOf(K.boot);return[0,1].map(i=>b&&b.s&&b.s[i]?unb64(b.s[i]):none)};
const look1=()=>{if(!own())return none;const p=palOf(K.pal),f=p.w?neg1:c=>c,q=program(),d=new Uint8Array(964+q.length),v=new DataView(d.buffer),lit=c=>read1(c,K0,4);d.set([80,75,86,49]);
  [...shades(p).map(f),...p.t.map(f),p.w?mix(K0,p.A,.1):mix(K0,p.bg,.5),f(p.ink),...p.m.map(f),f(p.a),f(p.b),mix(K0,p.m[1],.16),lit(p.A),lit(p.m[3]),lit(p.t[2]),lit(p.m[1])].forEach((c,i)=>v.setUint16(4+2*i,w565(c),true));d[4]=1;d[48]=p.w;d[49]=K.r;d[50]=K.dial;d[51]=K.card;d[52]=tile9();d[53]=calm9()|(gray9(p)?128:0);d.set(bits(fontOf(K.font)),64);d.set(q,964);return d};
/* the application, in the same colours and letters */
let fam=null;const dress=()=>{const p=palOf(K.pal),r=document.documentElement,f=p.w?neg1:c=>c,set=(k,c)=>r.style.setProperty(k,css(f(c))),plain=p.n==='ROSE'&&!p.own;p.t.forEach((c,i)=>{TC[i]=css(f(c));DK[i]=css(mix(f(p.bg),f(c),.17));DM[i]=css(mix(f(p.bg),f(c),.11))});p.m.forEach((c,i)=>MC[i]=css(f(c)));
  set('--g1',p.a);set('--g2',p.b);set('--gm',p.ink);r.style.setProperty('--pink',css(f(plain?hx('#ff86bd'):p.w?p.A:mix(p.A,W0,.2))));r.style.setProperty('--page',css(p.bg));set('--bg',p.bg);set('--sheet',plain?hx('#131214'):mix(p.bg,p.ink,.06));set('--card',plain?hx('#1f1d20'):mix(p.bg,p.ink,.13));set('--line',plain?hx('#343136'):mix(p.bg,p.ink,.24));r.classList.toggle('neg',!!p.w);if(plain)r.style.removeProperty('--bk');else set('--bk',p.bg);$('studio').style.setProperty('--tc',TC[S?S.tr:0]);r.classList.toggle('tint',!plain);try{if(window.Capacitor&&Capacitor.nativePromise)Capacitor.nativePromise('Tel','power',{ground:css(p.bg)}).catch(()=>{})}catch(e){}r.style.setProperty('--cr',['4px','0px','10px'][K.r]);r.dataset.but=K.tile;r.dataset.card=K.card;r.dataset.dial=K.dial;r.classList.toggle('still',!!(K.ultra||K.still&8));r.classList.toggle('ultra',!!K.ultra);ultra9=!!K.ultra;ecoSet();
  if(!fam){fam=el('style');document.head.append(fam)}fam.textContent=K.font==='PINK'?'':"@font-face{font-family:'Pink Sloop';src:url(data:font/woff;base64,"+fontOf(K.font).w+") format('woff')}"};
/* on the simulator, at once */
let busy9=false,again9=0;const put9=async boot=>{if(!x)return;if(busy9){again9=boot?2:Math.max(again9,1);return}busy9=true;try{if(x.sim_playing())await transport(false);for(let i=0;i<4;i++)x.sim_audio();
    for(let k=0;k<20;k++){const q=pics();if(simPut(q[0],15)&&simPut(q[1],16)&&simPut(look1(),14)&&simPut(theme1(),11))break;await nap(60);if(!ticking())step9()}if(boot)x.sim_boot();draw9();norOut(true)}catch(e){say(String(e.message||e))}busy9=false;if(again9){const b=again9>1;again9=0;put9(b)}};
const set=(o,boot)=>{Object.assign(K,o);mem2('fm1-style',JSON.stringify(K));dress();rows();return put9(boot)};
/* its picture here: the simulator's screen, stepped when nothing else does */
const ticking=()=>!grey&&!live,step9=()=>{x.sim_frame();for(let i=0;i<8;i++)x.sim_audio()};let seen9=0;const draw9=()=>{pic.data.set(new Uint8Array(x.memory.buffer,x.sim_rgba(),230400));g2.putImageData(pic,0,0)};
const run=t=>{if(page!=='look')return;requestAnimationFrame(run);if(t-seen9<33||!x||document.hidden)return;seen9=t;woke=performance.now();if(!ticking())step9();draw9()};
const press=async L=>{for(const b of L){x.sim_button(b,1);for(let i=0;i<3;i++){if(!ticking())step9();await nap(34)}x.sim_button(b,0);for(let i=0;i<3;i++){if(!ticking())step9();await nap(34)}}};
/* a key or a card in one of its drawings, a knob in one of its own: as firmware look.c cv_card and ui_studio.c te_dial do them */
const plate9=(g,x,y,w,h,c,st,p)=>{const r=[3,0,7][K.r];for(let i=0;i<h;i++){const q=Math.min(i,h-1-i),n=r&&q<r?Math.round(r-Math.sqrt(r*r-(r-q)*(r-q))):0,k=st===2?.27-i*.58/h:st===3?(i*2<h?.18:0):st===4?(i>h-5?-.47:0):st===5?(i&1?-.23:0):0;if(st===7||st===6&&i<h-3)continue;g.fillStyle=css(st===1?mix(c,W0,.35):k<0?mix(c,K0,-k):mix(c,W0,k));g.fillRect(x+n,y+i,w-2*n,1);if(st===1&&q){g.fillStyle=css(st===1&&w<110?c:mix(c,p.bg,.15));g.fillRect(x+n+1,y+i,w-2*n-2,1)}}};
const dial9=(g,x,y,r,v,c,st,p)=>{const A=.75*Math.PI,arc=(a,b,col,w)=>{g.strokeStyle=css(col);g.lineWidth=w;g.lineCap='round';g.beginPath();g.arc(x,y,r,a,b);g.stroke()},end=A+v*1.5*Math.PI,at=q=>[x+Math.cos(end)*q,y+Math.sin(end)*q],dim=mix(p.bg,c,.25);
  if(st===5){g.fillStyle=css(dim);g.fillRect(x-24,y-2,48,4);g.fillStyle=css(c);g.fillRect(x-24,y-2,48*v,4);g.fillStyle=css(p.ink);g.fillRect(x-26+48*v,y-5,5,10);return}
  if(!st||st===2){const q=st?r+1:r-7,z=g.createLinearGradient(0,y-q,0,y+q),b=mix(p.bg,c,.3);z.addColorStop(0,css(mix(b,W0,.25)));z.addColorStop(1,css(mix(b,K0,.5)));g.fillStyle=z;g.beginPath();g.arc(x,y,q,0,7);g.fill()}
  if(st===3){for(let i=0;i<9;i++){const a=A+i*1.5*Math.PI/8;g.fillStyle=css(a<=end+.01?c:dim);g.beginPath();g.arc(x+Math.cos(a)*r,y+Math.sin(a)*r,3.2,0,7);g.fill()}}else if(st!==2){const w=st===4?2.5:5;arc(A,A+1.5*Math.PI,dim,w);arc(A,end,c,w)}
  const s=st===4?0:r-13;g.strokeStyle=css(p.ink);g.lineWidth=3;g.lineCap='round';g.beginPath();g.moveTo(...at(s));g.lineTo(...at(r-6));g.stroke();if(st<3){g.fillStyle=css(p.ink);g.beginPath();g.arc(...at(r),4,0,7);g.fill()}};
/* each colour on its own, over the theme's */
const paint=()=>{const p=palOf(K.pal),mk=(cur,n,put)=>{const l=el('label','lk-c'),i=el('input'),s=el('span','',n);i.type='color';i.value=css(cur);i.onchange=()=>{const c=K.c?{t:[...K.c.t],m:[...K.c.m],a:K.c.a,b:K.c.b}:{t:['','','',''],m:['','','',''],a:'',b:''};put(c,i.value);set({c})};s.translate=false;l.append(i,s);return l},row=(...L)=>{const z=el('div','lk-p');z.append(...L);return z};
  const L=[H1('Pistes'),row(...p.t.map((c,i)=>mk(c,['1','2','3','DRUMS'][i],(o,v)=>o.t[i]=v))),H1('Couleurs secondaires'),row(...p.m.map((c,i)=>mk(c,['A','B','C','D'][i],(o,v)=>o.m[i]=v))),el('p','s lk-n','Les sections A à D, le mixage et les réglages du morceau.'),H1('Titres'),row(mk(p.a,tr('Haut'),(o,v)=>o.a=v),mk(p.b,tr('Bas'),(o,v)=>o.b=v))];
  if(K.c){const b=el('button','alt lk-n','Reprendre les couleurs du thème');b.onclick=()=>set({c:null});L.push(b)}return L};
/* the page */
let tab9='col';const box=$('lk-b');
const cards={
 col:()=>[H1('Fond'),(()=>{const z=el('div','lk-g'),one=(c,n)=>{const b=el('button',(K.bg===c?'on':'')+(c?'':' auto'),n||'');if(c)b.style.background=c;b.setAttribute('aria-label',c||'Auto');b.onclick=()=>set({bg:c});return b};z.append(one('','Auto'),...GROUND.map(c=>one(c)));const i=el('input');i.type='color';i.value=css(palOf(K.pal).bg);i.setAttribute('aria-label','Autre couleur');i.onchange=()=>set({bg:i.value});z.append(i);return z})(),...paint(),H1('Thèmes'),...P.map(n=>{const p=palOf(n,''),b=el('button','lk'+(K.pal===n?' on':'')),c=el('canvas');c.width=132;c.height=84;const g=c.getContext('2d');g.fillStyle=css(p.bg);g.fillRect(0,0,132,84);pix(g,fontOf(K.font),6,2,n.slice(0,7),2,grad1(p));
   p.t.forEach((q,i)=>{g.fillStyle=css(mix(p.bg,q,.3));g.fillRect(6,32+i*9,86,7);g.fillStyle=css(q);g.fillRect(6,32+i*9,[70,48,60,34][i],7)});p.m.forEach((q,i)=>{g.fillStyle=css(q);g.fillRect(100+(i&1)*14,32+(i>>1)*18,12,16)});b.append(c,el('small','',n));b.lastChild.translate=false;b.onclick=()=>set({pal:n,bg:'',c:null});b.setAttribute('aria-pressed',K.pal===n);return b})],
 fnt:()=>LOOKS.fonts.map(f=>{const b=el('button','lk wd'+(K.font===f.n?' on':'')),c=el('canvas'),p=palOf(K.pal);c.width=208;c.height=66;const g=c.getContext('2d');g.fillStyle=css(p.bg);g.fillRect(0,0,208,66);pix(g,f,6,0,f.n,3,grad1(p));pix(g,f,8,42,'ABC DEF 0123 124 BPM',1,css(mix(p.bg,p.ink,.8)));b.append(c);b.onclick=()=>set({font:f.n});b.setAttribute('aria-label',f.n);b.setAttribute('aria-pressed',K.font===f.n);return b}),
 frm:()=>{const p=palOf(K.pal),pic1=(k,n,cur,draw,o)=>{const b=el('button','lk'+(cur===k?' on':'')),c=el('canvas');c.width=132;c.height=66;const g=c.getContext('2d');g.fillStyle=css(p.bg);g.fillRect(0,0,132,66);draw(g,k);b.append(c,el('small','',n));b.onclick=()=>set(o(k));b.setAttribute('aria-pressed',cur===k);return b};
   return[H1('Boutons'),...['Plats','Contour','Relief','Verre','Touches','Lignes','Soulignés','Sans'].map((n,k)=>pic1(k,n,K.tile,(g,k)=>{plate9(g,14,16,104,34,p.t[0],k,p);pix(g,fontOf(K.font),42,20,'PLAY',1.5,css(k>5?p.t[0]:p.bg))},k=>({tile:k}))),el('p','s lk-n','Soulignés et Sans : dans l\'application. La machine garde des touches pleines, pour que tout reste lisible.'),
    H1('Potards'),...['Classique','Anneau','Bouton plein','Points','Aiguille','Jauge'].map((n,k)=>pic1(k,n,K.dial,(g,k)=>{dial9(g,38,32,22,.7,p.t[1],k,p);dial9(g,95,32,22,.35,p.t[2],k,p)},k=>({dial:k}))),
    H1('Cartes'),...['Plates','Contour','Relief','Verre','Épaisses','Lignes','Soulignées'].map((n,k)=>pic1(k,n,K.card,(g,k)=>{[0,1].forEach(i=>{const c=mix(p.bg,p.t[i],i?.2:.36);plate9(g,6,6+i*29,120,25,c,k,p);g.fillStyle=css(p.t[i]);g.fillRect(12,11+i*29,13,15);g.fillRect(32,15+i*29,[60,42][i],6)})},k=>({card:k}))),
    H1('Coins'),(()=>{const z=el('div','lk-w');z.append(seg(['Doux','Carrés','Ronds'],K.r,k=>set0({r:k})));return z})()]},
 anm:()=>{const w=el('div','lk-d'),sw1=(n,s,on,f,dis)=>{const b=el('button','sw'),t=el('span','',n);t.append(el('small','',s));b.append(t,el('i'));b.setAttribute('role','switch');b.setAttribute('aria-checked',!!on);b.disabled=!!dis;b.onclick=()=>{f();rows()};return b},bit=(n,s,k)=>sw1(n,s,!K.ultra&&!(K.still&k),()=>set0({still:K.still^k}),K.ultra);
   w.append(sw1('Économie ultra','Coupe tout ce qui bouge et demande moins d\'images à la FM-1 et au téléphone. Le son et les jeux ne changent pas.',K.ultra,()=>set0({ultra:K.ultra?0:1})),H1('Animations'),bit('Cartes sur le temps','Le fond des cartes s\'éclaire à chaque mesure',1),bit('Images des pistes','Disque, barres et baguettes bougent à chaque note',2),bit('Niveaux','Les vumètres des pistes et du titre',4),bit('Application','Transitions et effets sur le téléphone',8));return[w]},
 bot:()=>{const one=(id,src,name)=>{const b=el('button','lk bt'+(K.boot===id?' on':'')),i=el('img');i.src=src;i.alt='';i.loading='lazy';b.append(i);if(name){b.append(el('small','',name));b.lastChild.translate=false}else b.setAttribute('aria-label',id);b.onclick=()=>id==='image'&&!K.img?$('lk-f').click():set({boot:id},true);return b},im=b=>'data:image/webp;base64,'+b.p;
   return[H1('Logos'),one('',PAN9,'PANTHERE'),...LOOKS.boots.filter(b=>b.v===0||b.v===3).map(b=>one(b.id,im(b))),H1('Visualiseurs'),...LOOKS.boots.filter(b=>b.v===1).map(b=>one(b.id,im(b),b.n))]},
 det:()=>{const w=el('div','lk-d'),t=el('input');t.type='text';t.maxLength=20;t.value=K.txt;t.placeholder=tr('Ton nom, une phrase');t.oninput=()=>{K.txt=t.value.normalize('NFD').replace(/[^\x20-\x7E]/g,'');clearTimeout(t.w);t.w=setTimeout(()=>{if(!K.boot&&K.txt){K.boot='note';say('Il s\'affiche avec un logo : choisis-le dans Démarrage')}set0({txt:K.txt},true)},700)};
   const ph=el('button','alt',K.img?'Changer l\'image':'Choisir une image');ph.onclick=()=>$('lk-f').click();w.append(H1('Un mot en haut du démarrage'),t,H1('Ta propre image au démarrage'),ph);
   if(K.img){const u=el('button','alt','Utiliser cette image');u.onclick=()=>set({boot:'image'},true);w.append(u,H1('Couleur de l\'image'),seg(['Blanc','Haut du titre','Bas du titre','Piste 2'],K.ic,k=>set0({ic:k,boot:'image'},true)))}w.append(H1('Couleur de la machine'),$('cols'));return[w]}};
const H1=t=>el('h3','',t),set0=(o,boot)=>{Object.assign(K,o);mem2('fm1-style',JSON.stringify(K));dress();gauge();return put9(boot)};
const gauge=()=>{const n=own()?look1().length+pics().reduce((a,q)=>a+q.length,0):0;$('lk-m').textContent=tr('Mémoire')+' : '+(n/1024).toFixed(1).replace('.',',')+' / 10,5 Ko';$('lk-g').style.transform='scaleX('+Math.min(1,n/10752)+')'};
const rows=()=>{const s=$('s-look').scrollTop;if(tab9!=='det'&&box.contains($('cols')))$('lk-k').append($('cols'));box.className='lk-'+tab9;box.replaceChildren(...cards[tab9]());for(const b of $('lk-t').children)b.classList.toggle('on',b.dataset.k===tab9);$('s-look').scrollTop=s;gauge()};
for(const b of $('lk-t').children)b.onclick=()=>{tab9=b.dataset.k;rows();$('s-look').scrollTop=0;if(tab9==='bot')put9(true)};
$('lk-v').replaceChildren(...[['HOME',[9,6]],['SEQ',[6,9]],['FX',[6,0]],['START',null]].map(([n,L])=>{const b=el('button','alt',n);b.translate=false;b.onclick=()=>L?press(L):put9(true);return b}));
$('lk-r').onclick=()=>{const N=n=>Math.floor(Math.random()*n),R=L=>L[Math.floor(Math.random()*L.length)],b=R(LOOKS.boots.filter(q=>q.v!==2));set({pal:R(P),bg:'',font:R(LOOKS.fonts).n,boot:b.id,r:N(3),c:null,dial:N(6),card:N(7),tile:N(6)},true)};
twice2($('lk-o'),'Sûr ?',()=>set({...DEF,img:K.img}));
/* the owner's picture: 72 x 56 points of three lights */
$('lk-f').onchange=async e=>{const f=e.target.files[0];e.target.value='';if(!f)return;try{const u=URL.createObjectURL(f),i=new Image;i.src=u;await i.decode();const c=el('canvas');c.width=72;c.height=56;const g=c.getContext('2d',{willReadFrequently:true});g.imageSmoothingQuality='high';const k=Math.min(72/i.width,56/i.height),w=i.width*k,h=i.height*k;g.drawImage(i,(72-w)/2,(56-h)/2,w,h);URL.revokeObjectURL(u);
  const d=g.getImageData(0,0,72,56).data,L=new Float32Array(4032);let lo=255,hi=0;for(let q=0;q<4032;q++){const a=d[4*q+3]/255;L[q]=(d[4*q]*.3+d[4*q+1]*.59+d[4*q+2]*.11)*a;if(a>.5)lo=Math.min(lo,L[q]),hi=Math.max(hi,L[q])}const o=new Uint8Array(1008);
  for(let y=0;y<56;y++)for(let z=0;z<72;z++){const q=y*72+z,v=Math.max(0,Math.min(3,Math.round((L[q]-lo)*3/Math.max(1,hi-lo)))),r=(L[q]-lo)*3/Math.max(1,hi-lo)-v;if(z<71)L[q+1]+=r*(hi-lo)/3*.4;if(y<55)L[q+72]+=r*(hi-lo)/3*.4;o[y*18+(z>>2)]|=v<<2*(z&3)}
  await set({img:b64(o),boot:'image'},true)}catch(q){say('Cette image ne s\'ouvre pas')}};
/* on the FM-1 */
$('lk-s').onclick=async()=>{const b=$('lk-s');if(b.busy)return;if(!real())return say('Branche ta FM-1 : le style y sera mis d\'un geste');b.busy=true;const t=b.textContent;b.textContent=tr('Envoi, ne débranche rien…');try{const f=async()=>{await talk(77,[1,0],{tries:1}).catch(()=>{});await nap(300);const q=pics();await putLook(15,q[0]);await putLook(16,q[1]);await putLook(14,look1());await putLook(11,theme1())};await(wire.hush?wire.hush(f):f());mem2('fm1-look-fm',own()?JSON.stringify(K):'');say('C\'est fait : ta FM-1 a ce style. L\'écran de démarrage se voit quand tu la rallumes.')}catch(e){say("Ça n'a pas marché : "+(e.message||e))}b.busy=false;b.textContent=t};
const putLook=async(id,d)=>{try{await objPut(id,d)}catch(e){throw/code [12]\b/.test(e.message)?new Error('mets d\'abord la FM-1 à jour'):e}};
/* an update takes the look's place in the memory (the theme stays): put back once, by itself */
let back9=0;setInterval(async()=>{const q=mem2('fm1-look-fm');if(!q||back9||!real()||page||!st.hidden||document.hidden||intro||$('lk-s').busy)return;back9=1;try{if(liveOf(await L77(0)).on){back9=0;return}const L=await talk(34,[],{ms:5000,tries:1});for(let i=0,k=2;i<L[1];i++,k+=11)if(L[k]===14&&n35(L,k+1))return;const was=K;K={...DEF,...JSON.parse(q)};const d=look1(),e=pics();K=was;for(const i of[0,1])if(e[i].length)await putLook(15+i,e[i]);await putLook(14,d)}catch(e){log1('style : '+(e.message||e))}},17000);{const f=bid;bid=on=>{if(!on)back9=0;f(on)}}
seen.look=()=>{rows();requestAnimationFrame(run);if(own())put9()};{const h=show;show=id=>{const was=page;h(id);if(was==='look'&&page!=='look'&&x&&!live)press([9,6]).catch(()=>{})}}
dress();
/* the application starts in its own colours: only a style chosen here changes them. What an earlier version had left in the simulator goes, once */
{const id=setInterval(()=>{if(!x||!ticking()||intro||busy9||x.sim_playing())return;clearInterval(id);if(mem2('fm1-style'))return;try{if(simTake(14).length||simTake(11).length)put9()}catch(e){}},1500)}
/* the live picture of an FM-1 in negative: its panel turns the colours after the picture is sent */
setInterval(()=>{let q=null;try{q=JSON.parse(mem2('fm1-look-fm')||'null')}catch(e){}document.documentElement.classList.toggle('lneg',!!(live&&q&&palOf(q.pal,q.bg||'').w))},900)}
