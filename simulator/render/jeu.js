/* ------ games and visualisers (the repository's jeux/) for the FM-1's visualiser, in ROUTE's place: tried here on the whole screen, music playing, then sent. A game goes in ROUTE's place (object 12), a visualiser in PANTHERE's (13) ------ */
const JEUX=@JEUX@;
{const box=$('jx'),wide1=$('jx-in'),cv=$('jx-c'),g2=cv.getContext('2d'),pic=g2.createImageData(240,240),D=j=>j.bin||(j.bin=unb64(j.b)),none=new Uint8Array(0);
let at=-1,was=null,there=false,onIt={},jxBusy=false,song9=null,turnBy=0;
const m0=made1;made1=n=>n===999?song9:m0(n);
/* its object: its name is in it at 10 */
const objOf=j=>j.g===1?12:13;
const nameOf=d=>{let s='';for(let i=10;i<24&&d[i];i++)s+=String.fromCharCode(d[i]);return s};
const put12=async(id,d,bar)=>{const q=async(a,o={})=>{const r=await talk(36,a,{same:r=>r[0]===a[0]&&r[1]===id,ms:1500,tries:2,...o});return r[2]},bad=r=>{if(r)throw new Error(r===3?'arrête la musique sur la FM-1, puis recommence':r===1||r===5?'mets d\'abord la FM-1 à jour':'écriture refusée (code '+r+')')};
  bad(await q([0,id,...v35(d.length),...v35(sum32(d))]));for(let o=0;o<d.length;o+=256){bad(await q([1,id,...v35(o),...pack(d.subarray(o,o+256))]));if(bar)bar(Math.min(1,(o+256)/d.length))}bad(await q([2,id],{ms:5000,tries:1}))};
const has=async()=>{const L=await talk(34,[],{ms:5000,tries:1}),o={};if(L[0])return o;for(let i=0,k=2;i<L[1];i++,k+=11){const id=L[k],n=n35(L,k+1);if(id!==12&&id!==13||!n)continue;const m=Math.min(n,64);o[id]=nameOf(unpack((await talk(35,[id,...v35(0),m&127,m>>7],{same:r=>r[0]===id})).slice(9)))}return o};
/* the page */
const out=$('jx-t'),bar1=$('jx-l'),bi=$('jx-p');
const card=(j,i)=>{const b=el('button','jc'),im=el('img'),t=el('b','',j.n);im.src='data:image/webp;base64,'+j.v;im.alt='';im.loading='lazy';t.translate=false;b.append(im,t,el('small','',j.d));b.onclick=()=>tryIt(i);j.card=b;return b};
for(const [g,t] of[[1,'Mini-jeux'],[2,'Visualiseurs']]){const z=el('div','jg');z.append(...JEUX.map((j,i)=>(j.g||2)===g?card(j,i):'').filter(Boolean));box.append(el('h3','',t),z)}
const back2=(id,name)=>{const r=el('div','row'),b=el('button','alt','Remettre '+name);r.append(el('span','',(id===12?'Jeu : ':'Visualiseur : ')+onIt[id]),b);b.onclick=()=>send(id,none,name+' est de retour.');return r};
const mark=()=>{for(const j of JEUX)j.card.classList.toggle('on',onIt[objOf(j)]===j.n);const z=$('jx-o');z.hidden=!onIt[12]&&!onIt[13];z.replaceChildren(...(z.hidden?[]:[el('h3','',real()?'Sur la FM-1':'Dans le simulateur')]),...(onIt[12]?[back2(12,'ROUTE')]:[]),...(onIt[13]?[back2(13,'PANTHERE')]:[]))};
const look3=async()=>{if(jxBusy||at>=0)return;try{onIt=await has()}catch(e){onIt={}}mark()};
seen.jx=()=>{out.textContent='';onIt={};mark();setTimeout(look3,250)};
const send=async(id,d,said)=>{if(jxBusy)return;jxBusy=true;bar1.hidden=false;bi.style.transform='scaleX(0)';out.textContent='Envoi, ne débranche rien…';$('s-jx').scrollTop=0;
  const f=async()=>{await talk(77,[1,0],{tries:1}).catch(()=>{});await nap(400);await put12(id,d,v=>bi.style.transform='scaleX('+v+')')};
  try{await(real()&&wire.hush?wire.hush(f):f());out.textContent=said;norOut(true);if(real()&&id===13)mem2('fm1-visu',d.length?nameOf(d):'')}catch(e){out.textContent="Ça n'a pas marché : "+(e.message||e)+'.'}
  bar1.hidden=true;jxBusy=false;await look3()};
/* an update of the firmware takes the visualiser's place in the memory: put back once, by itself, when nothing plays */
let again=0;const keepVisu=async()=>{const n=mem2('fm1-visu'),j=n&&JEUX.find(q=>q.n===n);if(!j||again||!real()||jxBusy||at>=0||page||!st.hidden||document.hidden||intro)return;again=1;try{if(liveOf(await L77(0)).on){again=0;return}const o=await has();if(!o[13]&&real())await put12(13,D(j))}catch(e){log1('visualiseur : '+(e.message||e))}};
setInterval(keepVisu,15000);{const f=bid;bid=on=>{if(!on)again=0;f(on)}}
/* tried: the whole screen; the simulator plays a song made for it, what was in it comes back after */
const newSong=async()=>{const S=GEN.ALL.filter(s=>s.bpm!==undefined||s.n),st1=S[Math.floor(Math.random()*S.length)].n;const m=await shop1(),s=GEN.write({style:st1,mood:0,force:2,whole:true,bpm:0,key:-1,kit:-1,snd:['','',''],tune:2,seeds:{h:rnd1(),d:rnd1(),b:rnd1(),c:rnd1(),l:rnd1()}});
  return{name:st1,parts:GEN.bake(m,s).map(d=>{let q='';for(let i=0;i<d.length;i+=8192)q+=String.fromCharCode(...d.subarray(i,i+8192));return btoa(q)})}},rnd1=()=>1+Math.floor(Math.random()*1e6);
let shop2=null;const shop1=async()=>{if(!shop2){const m=(await WebAssembly.instantiate(bytes,{})).instance.exports;new Uint8Array(m.memory.buffer).fill(255,m.sim_nor(),m.sim_nor()+0x100000);m.sim_init();for(let i=0;i<130;i++)m.sim_frame();shop2=m}return shop2};
const say9=t=>{$('jx-w').textContent=t;$('jx-w').hidden=!t};
const load=async()=>{const j=JEUX[at];$('jx-n').textContent=j.n;controls(j);await transport(false);if(!simPut(D(j),objOf(j)))throw new Error('refusé');await transport(true);if(song9.parts.length>1)simAsk(77,[9,8,0,0,1,1,2,2,3,3])};
async function tryIt(i){if(jxBusy||!x)return;if(typeof songBusy!=='undefined'&&songBusy)return;jxBusy=true;there=real();at=i;$('jx-n').textContent=JEUX[i].n;$('jx-s').textContent=there?'Mettre sur la FM-1':'Mettre dans le simulateur';g2.clearRect(0,0,240,240);wide1.hidden=false;say9('Je prépare la musique…');sound();
  try{await nap(30);if(!song9)song9=await newSong();if(song1!==999){if(song1>=0)await songEnd();past();was=new Map([12,13].map(id=>{try{return[id,simTake(id)]}catch(e){return[id,none]}}));await songPlay(999)}if(song1!==999)throw new Error('refusé');await load();say9('');requestAnimationFrame(pict)}
  catch(e){say9('');jxBusy=false;await shut1();return say("Ça n'a pas marché : "+(e.message||e))}jxBusy=false}
window.tryJeu=tryIt;
const step=async d=>{if(jxBusy)return;jxBusy=true;const g=JEUX[at].g===1,n=JEUX.length;do at=(at+d+n)%n;while((JEUX[at].g===1)!==g);try{await load()}catch(e){say(String(e.message||e))}jxBusy=false};
async function shut1(){if(at<0)return;for(const f of [...down9])f();recHold(false);at=-1;clearInterval(turnBy);wide1.hidden=true;await transport(false);if(was)for(const [id,d] of was)simPut(d,id);was=null;x.sim_button(6,1);await nap(60);x.sim_button(6,0);await nap(60);await songEnd()}
game9=()=>at>=0;let shown9=0;const pict=t=>{if(at<0)return;requestAnimationFrame(pict);if(t-shown9<30||!x)return;shown9=t;woke=performance.now();pic.data.set(new Uint8Array(x.memory.buffer,x.sim_rgba(),230400));g2.putImageData(pic,0,0)};
$('jx-x').onclick=async()=>{if(jxBusy)return;jxBusy=true;await shut1();jxBusy=false;look3()};
$('jx-a').onclick=()=>step(-1);$('jx-z').onclick=()=>step(1);
$('jx-m').onclick=async()=>{if(jxBusy)return;jxBusy=true;say9('Je prépare la musique…');try{await nap(30);song9=await newSong();const h=song1;await transport(false);const P=song9.parts.map(unb64);await fill1([[0,P[0]],...(P.length>1?P.map((d,k)=>[2+k,d]):[])]);await nap(250);await load()}catch(e){say(String(e.message||e))}say9('');jxBusy=false};
$('jx-s').onclick=async()=>{if(jxBusy)return;const j=JEUX[at],to=there;jxBusy=true;await shut1();for(let k=0;k<25&&to&&!real();k++)await nap(200);jxBusy=false;if(page!=='jx')show('jx');if(to&&!real())return out.textContent='La FM-1 est débranchée.';await send(objOf(j),D(j),(j.g?'C\'est prêt : à toi de jouer.':'C\'est prêt, il est à l\'écran.')+' Pour le retrouver : deux appuis sur HOME, puis SELECT.')};
/* its controls, as on the FM-1: a finger slides on a knob's strip; the left and the right keys, or any */
const KN=[3,4,5,6],buzz=()=>{if(navigator.vibrate&&!eco)try{navigator.vibrate(4)}catch(e){}};let down9=new Set();
const keyAt=(b,n)=>{let on=false;const off=()=>{if(!on)return;on=false;x.sim_key(n,0);down9.delete(off);b.classList.remove('on')};b.onpointerdown=e=>{e.preventDefault();if(on)return;b.setPointerCapture(e.pointerId);on=true;x.sim_key(n,1);down9.add(off);b.classList.add('on');buzz()};b.onpointerup=b.onpointercancel=off;b.oncontextmenu=e=>e.preventDefault()};
/* a finger on the record: it is held there (KNOB 2, to and fro: the hand is on it), and followed finely (KNOB 3) */
let onRec=0;const recHold=on=>{const was=onRec;clearInterval(onRec);onRec=0;if(!on&&was&&at>=0)x.sim_knob(4,20);if(on){let f=1;const g=()=>{if(at>=0)x.sim_knob(4,f=-f)};g();onRec=setInterval(g,60)}};
function controls(j){recHold(false);cv.scr=j.c.some(([k])=>k==='X');for(const f of [...down9])f();const kz=$('jx-k'),bz=$('jx-b'),K=j.c.filter(([k])=>k>'0'&&k<'5');kz.className='k'+K.length;kz.replaceChildren(...K.map(([k,t])=>{const d=el('div','jk'),n=+k-1;let x0=null,acc=0,pos=0;const b=el('b','','KNOB '+k);b.translate=false;d.append(el('i'),b,el('span','',t));d.setAttribute('role','slider');d.setAttribute('aria-label','KNOB '+k+' '+tr(t));
    const mv=v=>{acc+=v;pos+=v;d.style.setProperty('--x',pos+'px');const st1=cv.scr?3:11;while(Math.abs(acc)>=st1){const s=Math.sign(acc);acc-=s*st1;x.sim_knob(cv.scr?5:KN[n],s);if(!cv.scr)buzz()}};
    d.onpointerdown=e=>{e.preventDefault();x0=e.clientX;acc=0;d.setPointerCapture(e.pointerId);d.classList.add('on');if(cv.scr)recHold(true)};d.onpointermove=e=>{if(x0===null)return;mv(e.clientX-x0);x0=e.clientX};d.onpointerup=d.onpointercancel=()=>{x0=null;d.classList.remove('on');recHold(false)};return d}));
  bz.replaceChildren(...j.c.filter(([k])=>'GDT'.includes(k)).map(([k,t])=>{const b=el('button','',t);b.append(el('small','',k==='G'?'Touches de gauche':k==='D'?'Touches de droite':'Une touche'));keyAt(b,k==='G'?5:k==='D'?19:12);return b}));
  cv.keys=!j.c.length||j.c.some(([k])=>k==='T')}
/* the picture touched: the key there; or the record turned by the finger */
{let k0=-1,a0=null,acc=0;const ang=e=>Math.atan2(e.offsetY/cv.clientHeight-128/240,e.offsetX/cv.clientWidth-108/240);
  cv.onpointerdown=e=>{e.preventDefault();cv.setPointerCapture(e.pointerId);if(cv.scr){a0=ang(e);acc=0;recHold(true);return}if(k0>=0||!cv.keys)return;k0=Math.max(0,Math.min(26,Math.floor(e.offsetX/cv.clientWidth*27)));x.sim_key(k0,1)};
  cv.onpointermove=e=>{if(a0===null)return;const a=ang(e);let d=a-a0;if(d>Math.PI)d-=2*Math.PI;if(d<-Math.PI)d+=2*Math.PI;a0=a;acc+=d*96/(2*Math.PI);while(Math.abs(acc)>=1){const s=Math.sign(acc);acc-=s;x.sim_knob(5,s)}};
  cv.onpointerup=cv.onpointercancel=()=>{a0=null;recHold(false);if(k0>=0)x.sim_key(k0,0);k0=-1}}
{const b=window.back;window.back=()=>{if(at>=0){$('jx-x').onclick();return true}return b()}}
addEventListener('keydown',e=>{if(at<0)return;const d=e.key==='ArrowLeft'?-1:e.key==='ArrowRight'?1:0;if(d)x.sim_knob(3,d)});
{const f=leave;leave=async g=>{if(at>=0||!wide1.hidden){while(jxBusy)await nap(40);if(at>=0){jxBusy=true;await shut1();jxBusy=false;look3()}if(g==='jx')return''}return f(g)}}
document.addEventListener('visibilitychange',()=>{if(document.hidden&&at>=0&&!jxBusy)$('jx-x').onclick()})}
