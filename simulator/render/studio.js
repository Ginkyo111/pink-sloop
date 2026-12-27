/* ------ the studio: patterns, sounds, mix and samples by finger, on the FM-1 if it is there, else on the simulator ------ */
const el=(t,c,s)=>{const e=document.createElement(t);if(c)e.className=c;if(s!==undefined)e.textContent=s;return e};
const seg=(names,now,f)=>{const d=el('div','seg');names.forEach((n,i)=>{const b=el('button',i===now?'on':'',n);b.setAttribute('aria-pressed',i===now);b.onclick=()=>{[...d.children].forEach((q,k)=>{q.classList.toggle('on',k===i);q.setAttribute('aria-pressed',k===i)});f(i)};d.append(b)});return d};
const twice2=(b,ask1,f)=>{const t=b.textContent;let on=0;b.onclick=()=>{if(on){clearTimeout(on);on=0;b.textContent=t;f();return}b.textContent=ask1;on=setTimeout(()=>{on=0;b.textContent=t},4000)};return b};
const TC=['#ff4aa2','#25cf78','#ffb01f','#ff6a2b'],LANES=['Grosse caisse','Grosse caisse 2','Caisse claire','Claquement','Charleston','Charleston ouvert','Charleston pied','Bord de caisse','Caisse claire 2','Tom grave','Tom aigu','Crash','Ride','Shaker','Conga','Cloche'],GM=[36,35,38,39,42,46,44,37,40,43,48,49,51,70,63,56];
const NN=n=>ROOTS[n%12]+(Math.floor(n/12)-1),SL=29,SD=30,SG=32,PAN=39,MUTE=40,E0=63,DIVB=[1,.5,.25,.125,1/3,1/6,2,4,8];      /* a step's beats, by DIV */
const st=$('studio'),box2=$('st-in'),cv=$('st-g'),SX=['motif','son','mix','smp'];
let S=null,ENG=[],pollN=0;
const cmdErr=e=>say("Ça n'a pas marché : "+(e.message||e)+'.');
/* a note heard now, on the track selected */
function ping(n){const m=(a,b,c)=>{if(!toFm([a,b,c])&&x&&!live&&!grey){sound();voiced=performance.now();x.sim_midi(a,b,c)}};m(0x9F,n,96);setTimeout(()=>m(0x8F,n,0),260)}
async function studio(tab){if(helping)help(false);endLesson();if(page)show(page);if(!x)return;if(!real()&&grey)return say(solo?'':'La FM-1 ne répond pas encore');
  if(!real()){past();sound()}st.hidden=false;document.documentElement.classList.add('stu');S={tab:tab||mem('fm1-studio')||'motif',tr:0,pg:0,top:[30,30,30,0],put:[0,0,0,1],lvl:0,rat:0,len:[16,16,16,16],div:[2,2,2,2],steps:[[],[],[],[]],back:[],dirty:new Set(),L:null,real:real(),names:['','','',''],eng:[0,0,0,0],pre:[0,0,0,0]};
  try{await meet();await tabTo(S.tab)}catch(e){if(S){cmdErr(e);if(real())$('st-w').textContent='FM-1'}}
  clearInterval(pollN);pollN=setInterval(poll,90)}
function studioOff(){if(st.hidden)return;stopMic();clearInterval(pollN);S=null;st.hidden=true;document.documentElement.classList.remove('stu');fit();norOut(true)}
/* who is there: its engines, its tracks */
async function meet(){$('st-w').textContent=real()?'Sur la FM-1':'Simulateur';$('st-w').className=real()?'ok':'';
  const I=await talk(1);let i=I.indexOf(0)+1;const n=I[i],e0=I[i+4];i+=5;ENG=[];for(let k=0;k<n;k++){let t;[t,i]=str0(I,i);ENG.push(t)}
  if(e0!==E0||!(I[i+1]>=12))throw new Error('mets la FM-1 à jour, son firmware est trop ancien');
  S.L=liveOf(await L77(0));S.tr=S.L.sel;await tracks()}
const nameCache={};
async function presets(e){if(!nameCache[e]){const r=await talk(10,[e],{same:q=>q[0]===e});let i=2;const o=[];for(let k=0;k<r[1];k++){let t;[t,i]=str0(r,i);o.push(t)}nameCache[e]=o}return nameCache[e]}
async function tracks(){const r=await talk(27);for(let t=0;t<4;t++){const o=2+t*6,e=r[o];S.eng[t]=e;S.pre[t]=r[o+1];S.names[t]=t===3?'':(await presets(e))[r[o+1]]||ENG[e]||''}
  if(S)side()}
function side(){$('st-t').replaceChildren(...[0,1,2,3].map(t=>{const b=el('button',t===S.tr?'on':''),n=el('b','',t+1),s=el('span','',t===3?'Batterie':S.names[t]);if(t<3)s.translate=false;b.style.setProperty('--c',TC[t]);b.append(n,s);b.onclick=()=>choose(t);return b}))}
async function choose(t){if(!S||t===S.tr)return;S.tr=t;side();try{await talk(27,[t],{tries:1});await tabTo(S.tab)}catch(e){cmdErr(e)}}
async function tabTo(k){S.tab=k;mem('fm1-studio',k);stopMic();for(const b of $('st-h').querySelectorAll('[data-k]'))b.classList.toggle('on',b.dataset.k===k);$('st-t').hidden=k==='mix'||k==='smp';cv.hidden=k!=='motif';box2.className=k;box2.replaceChildren();
  if(k==='motif'){tools();await read1()}else await({son:sons,mix:mixer,smp:samples})[k]()}
for(const b of $('st-h').querySelectorAll('[data-k]'))b.onclick=()=>S&&tabTo(b.dataset.k).catch(cmdErr);
$('st-x').onclick=studioOff;$('st-p').onclick=()=>S&&L77(1,S.L&&S.L.on?0:1).then(got).catch(cmdErr);$('st-r').onclick=()=>S&&L77(4).then(got).catch(cmdErr);
/* its state, about eight times a second: what plays where, how loud */
let polling=false;
const got=r=>{if(!S)return;const o=S.L,l=S.L=liveOf(r);$('st-p').classList.toggle('on',!!l.on);$('st-p').setAttribute('aria-label',l.on?'Arrêter':'Jouer');$('st-r').classList.toggle('on',!!(l.rec||l.recs));
  if(o&&o.len.some((v,i)=>v!==l.len[i])||o&&o.sec!==l.sec){S.len=[...l.len];if(S.tab==='motif'){tools();read1().catch(()=>{})}}
  if(o&&l.sel!==o.sel&&l.sel!==S.tr){S.tr=l.sel;side();tabTo(S.tab).catch(()=>{})}
  if(S.tab==='mix'&&S.meter)S.meter(l);if(S.tab==='motif')grid()};
async function poll(){if(!S||polling||S.busy||document.hidden)return;polling=true;
  try{if(real()!==S.real){S.real=real();S.back=[];S.dirty.clear();for(const k in nameCache)delete nameCache[k];await meet();await tabTo(S.tab)}
    got(await L77(0));if(S&&S.L.on&&S.L.recs&&S.tab==='motif'&&Date.now()-(S.reAt||0)>900&&!S.dirty.size&&!S.grab){S.reAt=Date.now();await pageIn(S.tr,S.pg)}}catch(e){}polling=false}

/* ---- the patterns ---- */
const dEmpty=()=>({on:0,l:Array(16).fill(0),r:Array(16).fill(0)}),sEmpty=()=>({n:[],l:[],r:[],t:2,f:0,v:100}),copyOf=s=>JSON.parse(JSON.stringify(s));
async function stepIn(t,i){if(t===3){const r=await talk(33,[i],{same:q=>q[0]===i}),o=dEmpty();o.on=r[1]|r[2]<<7|(r[3]&3)<<14;const a=n35(r,4),b=n35(r,9);for(let l=0;l<16;l++)if(o.on>>l&1){o.l[l]=Math.floor(a/4**l)%4;o.r[l]=Math.floor(b/4**l)%4}return o}
  const r=await talk(30,[t,i],{same:q=>q[0]===t&&q[1]===i}),n=Math.min(4,r[2]),L=r[10]|(r[11]&1)<<7,R=r[12]|(r[11]>>1&1)<<7;return{n:r.slice(3,3+n),l:[0,1,2,3].slice(0,n).map(k=>L>>2*k&3),r:[0,1,2,3].slice(0,n).map(k=>R>>2*k&3),t:r[7],f:r[8],v:r[9]}}
function stepOut(t,i,s){if(t===3){let a=0,b=0;for(let l=0;l<16;l++)if(s.on>>l&1){a+=s.l[l]*4**l;b+=s.r[l]*4**l}return talk(33,[i,s.on&127,s.on>>7&127,s.on>>14&3,...v35(a),...v35(b)],{same:q=>q[0]===i})}
  let a=0,b=0;s.n.forEach((_,k)=>{a|=s.l[k]<<2*k;b|=s.r[k]<<2*k});return talk(30,[t,i,s.n.length,...[0,1,2,3].map(k=>s.n[k]||0),s.t,s.f,s.v,a&127,a>>7|(b>>7)<<1,b&127],{same:q=>q[0]===t&&q[1]===i})}
async function pageIn(t,p,quiet){const me=S;for(let i=p*16;i<Math.min(64,p*16+16);i++){const s=await stepIn(t,i);if(S!==me)return;if(!S.dirty.has(t*64+i))S.steps[t][i]=s}if(!quiet)grid()}
async function read1(){const t=S.tr,me=S;S.len=[...S.L.len];S.div[t]=d14(await talk(31,[t,SD],{same:q=>q[0]===t&&q[1]===SD}),2);if(S!==me)return;if(S.pg*16>=S.len[t])S.pg=0;S.steps[t]=[];tools();grid();await pageIn(t,S.pg,true);if(S!==me||S.tr!==t)return;
  if(!S.put[t]){S.put[t]=1;const n=S.steps[t].flatMap(s=>s&&s.n||[]);if(n.length)S.top[t]=Math.max(0,96-Math.max(...n)-2)}grid()}
/* the steps changed go out one after the other, the newest word of each */
let sending=false;
async function flush1(){if(sending)return;sending=true;try{while(S&&S.dirty.size){const k=S.dirty.values().next().value;S.dirty.delete(k);const t=k>>6,i=k&63,s=S.steps[t][i];if(s)await stepOut(t,i,s)}}catch(e){if(S)S.dirty.clear();cmdErr(e)}sending=false}
function set1(t,i,s,g){if(g&&!g.has(t*64+i))g.set(t*64+i,copyOf(S.steps[t][i]||(t===3?dEmpty():sEmpty())));S.steps[t][i]=s;S.dirty.add(t*64+i);flush1()}
const past1=g=>{if(g&&g.size){S.back.push(g);if(S.back.length>40)S.back.shift();const u=$('st-u');if(u)u.disabled=false}};
function undo1(){const g=S.back.pop();if(!g)return;for(const [k,s] of g){S.steps[k>>6][k&63]=s;S.dirty.add(k)}flush1();grid();if($('st-u'))$('st-u').disabled=!S.back.length}
function tools(){const t=S.tr,b=box2;b.replaceChildren();const n=Math.max(1,Math.ceil(S.len[t]/16)),pg=el('div','seg pg');for(let k=0;k<n;k++){const q=el('button',k===S.pg?'on':'',k+1);q.setAttribute('aria-label','Mesure '+(k+1));q.onclick=()=>{S.pg=k;tools();grid();pageIn(S.tr,k).catch(cmdErr)};pg.append(q)}
  const sel=(label,opts,v,f)=>{const s=el('select');s.setAttribute('aria-label',label);s.append(...opts.map(([a,c])=>new Option(c,a)));s.value=v;s.onchange=()=>f(+s.value);return s};
  const L=[...new Set([4,8,12,16,24,32,48,64,S.len[t]])].sort((p,q)=>p-q);
  const len=sel('Longueur',L.map(v=>[v,v+' pas']),S.len[t],v=>{S.len[t]=v;if(S.pg*16>=v)S.pg=0;talk(31,[t,SL,...v14(v)]).then(()=>{tools();return pageIn(t,S.pg)}).catch(cmdErr)}),
    div=sel('Vitesse',['1/4','1/8','1/16','1/32','1/8 triolet','1/16 triolet','1/2','1 mesure','2 mesures'].map((c,i)=>[i,c]),S.div[t],v=>{S.div[t]=v;talk(31,[t,SD,...v14(v)]).catch(cmdErr)}),
    lvl=sel('Force',[[1,'Très doux'],[2,'Doux'],[0,'Normal'],[3,'Fort']],S.lvl,v=>S.lvl=v),rat=sel('Coups par pas',[[0,'×1'],[1,'×2'],[2,'×3'],[3,'×4']],S.rat,v=>S.rat=v);
  const bt=(txt,f,id)=>{const q=el('button','alt',txt);q.onclick=f;if(id)q.id=id;return q},un=bt('Annuler',undo1,'st-u');un.disabled=!S.back.length;
  const dup=bt('Copier après',()=>{const g=new Map(),a=S.pg*16,to=a+16;if(to>=64)return;const go=()=>{for(let i=0;i<16;i++)set1(t,to+i,copyOf(S.steps[t][a+i]||(t===3?dEmpty():sEmpty())),g);past1(g);S.pg++;tools();grid()};
    if(S.len[t]<to+16){S.len[t]=to+16;talk(31,[t,SL,...v14(to+16)]).then(()=>pageIn(t,S.pg+1,true)).then(go).catch(cmdErr)}else pageIn(t,S.pg+1,true).then(go).catch(cmdErr)});dup.disabled=S.pg>2;
  const clr=bt('Vider',()=>{const g=new Map(),a=S.pg*16;for(let i=a;i<Math.min(64,a+16);i++)set1(t,i,t===3?dEmpty():sEmpty(),g);past1(g);grid()}),mid=bt('Exporter en MIDI',()=>midiFile().catch(cmdErr));mid.setAttribute('aria-label','Exporter en MIDI');
  const mo=bt(S.more?'Retour':'Plus',()=>{S.more=!S.more;tools()});mo.setAttribute('aria-expanded',!!S.more);const lb=(t,q)=>{const l=el('label','tl',t);l.append(q);return l};
  if(S.more)b.append(mo,dup,clr,lb('Longueur',len),lb('Vitesse',div),mid);else b.append(pg,lb('Force',lvl),lb('Coups',rat),un,mo);b.scrollLeft=0}
/* its picture. LB: the names' column; drums: a line a sound; notes: a line a key, 96 at the top */
const LB=96,g2=cv.getContext('2d');let G={w:0,h:0,rh:34,cw:0};
function grid(){if(!S||S.tab!=='motif'||cv.hidden)return;const D=Math.min(2,devicePixelRatio||1),w=cv.clientWidth,h=cv.clientHeight;if(!w||!h)return;if(cv.width!==Math.round(w*D)||cv.height!==Math.round(h*D)){cv.width=Math.round(w*D);cv.height=Math.round(h*D)}
  const t=S.tr,dr=t===3,N=dr?16:73,rh=G.rh=dr?Math.max(30,h/Math.min(16,Math.floor(h/31))):Math.max(24,h/Math.floor(h/25)),vis=h/rh,cw=(w-LB)/16;S.top[t]=Math.min(N-vis,Math.max(0,S.top[t]));G={w,h,rh,cw,N,vis};
  const c=g2,top=S.top[t],p0=S.pg*16,len=S.len[t],now=S.L&&S.L.on?S.L.st[t]:-1,Q=S.steps[t];c.setTransform(D,0,0,D,0,0);c.clearRect(0,0,w,h);c.textBaseline='middle';c.font='500 12px system-ui';
  for(let r=Math.floor(top);r<Math.min(N,top+vis);r++){const y=(r-top)*rh,n=96-r,blk=!dr&&[1,3,6,8,10].includes(n%12),out=!dr&&gam&&!inScale(n);
    c.fillStyle=dr?'#e9e5e7':blk?'#8d888c':'#e9e5e7';c.textAlign='left';const lab=dr?tr(LANES[r]):NN(n);c.save();c.beginPath();c.rect(0,y,LB-6,rh);c.clip();if(!dr){c.fillStyle=blk?'#1b191c':'#d9d4d7';c.fillRect(0,y+1,LB-8,rh-2);c.fillStyle=blk?'#a7a3a6':'#1b1b1b'}c.fillText(lab,dr?2:8,y+rh/2);c.restore();
    for(let k=0;k<16;k++){const i=p0+k,X=LB+k*cw,on=i<len;c.fillStyle=!on?'#0b0a0c':i===now?'#4a464d':out?'#141316':(k>>2&1)?'#1d1b1f':'#29262b';c.fillRect(X+1.5,y+1.5,cw-3,rh-3)}}
  const cell=(k,y,wd,l,rt)=>{const X=LB+k*cw,a=[.86,.4,.62,1][l],n=rt+1,W=cw*wd-4,g=n>1?2:0;c.globalAlpha=a;c.fillStyle=TC[t];for(let q=0;q<n;q++){c.beginPath();c.roundRect(X+2+q*(W+g)/n,y+2,(W+g)/n-g,rh-4,5);c.fill()}c.globalAlpha=1;if(l===3){c.strokeStyle='#fff';c.lineWidth=2;c.beginPath();c.roundRect(X+3,y+3,W-2,rh-6,4);c.stroke()}};
  for(let k=0;k<16;k++){const s=Q[p0+k];if(!s)continue;
    if(dr){for(let l=0;l<16;l++)if(s.on>>l&1){const y=(l-top)*rh;if(y>-rh&&y<h)cell(k,y,1,s.l[l],s.r[l])}}
    else{if(s.t===0){let e=1;while(k+e<16&&p0+k+e<len&&Q[p0+k+e]&&Q[p0+k+e].t===1)e++;s.n.forEach((n,q)=>{const y=(96-n-top)*rh;if(y>-rh&&y<h)cell(k,y,e,s.l[q]||0,e>1?0:s.r[q]||0);else edge(k,y<0)})}
      else if(s.t===1&&k===0&&p0){let b=p0-1;while(b>0&&Q[b]&&Q[b].t===1)b--;const q=Q[b];let e=1;while(e<16&&Q[p0+e]&&Q[p0+e].t===1)e++;if(q&&q.t===0)q.n.forEach(n=>{const y=(96-n-top)*rh;if(y>-rh&&y<h){c.globalAlpha=.5;c.fillStyle=TC[t];c.fillRect(LB,y+2,cw*e-2,rh-4);c.globalAlpha=1}})}}}
  function edge(k,up){c.fillStyle=TC[t];const X=LB+(k+.5)*cw,Y=up?3:h-3,d=up?7:-7;c.beginPath();c.moveTo(X,Y);c.lineTo(X-6,Y+d);c.lineTo(X+6,Y+d);c.fill()}
  c.fillStyle='#57525a';c.fillRect(LB-5,top/N*h,3,vis/N*h)}
/* a touch: on the names it scrolls and lets hear; on the steps it writes */
{const at=e=>{const r=cv.getBoundingClientRect(),X=e.clientX-r.left,Y=e.clientY-r.top;return{X,Y,k:Math.min(15,Math.max(0,Math.floor((X-LB)/G.cw))),r:Math.min(G.N-1,Math.max(0,Math.floor(Y/G.rh+S.top[S.tr])))}};
  cv.addEventListener('pointerdown',e=>{if(!S||S.grab)return;e.preventDefault();cv.setPointerCapture(e.pointerId);const p=at(e),t=S.tr,i=S.pg*16+p.k;if(p.X<LB){S.grab={id:e.pointerId,y:e.clientY,top:S.top[t],r:p.r,moved:0};return}
    if(i>=S.len[t])return;const g=new Map(),n=96-p.r;S.grab={id:e.pointerId,g,i,r:p.r,last:i+','+p.r};
    if(t===3){const s=S.steps[3][i]||dEmpty(),on=s.on>>p.r&1;S.grab.put=!(on&&s.l[p.r]===S.lvl&&s.r[p.r]===S.rat);drum(i,p.r,g);if(S.grab.put&&!(S.L&&S.L.on))ping(GM[p.r])}
    else{const s=S.steps[t][i]||sEmpty();let h=i;if(s.t===1)while(h>0&&S.steps[t][h]&&S.steps[t][h].t===1)h--;const q=S.steps[t][h],has=q&&q.t===0&&q.n.includes(n);
      if(has&&h===i&&(q.l[q.n.indexOf(n)]!==S.lvl||q.r[q.n.indexOf(n)]!==S.rat)){const o=copyOf(q),k=o.n.indexOf(n);o.l[k]=S.lvl;o.r[k]=S.rat;set1(t,i,o,g);S.grab.from=i}
      else if(has){S.grab.from=-1;if(h<i){for(let k=i;k<64&&S.steps[t][k]&&S.steps[t][k].t===1;k++)set1(t,k,sEmpty(),g)}else{const o=copyOf(q),k=o.n.indexOf(n);o.n.splice(k,1);o.l.splice(k,1);o.r.splice(k,1);if(!o.n.length){o.t=2;for(let j=i+1;j<64&&S.steps[t][j]&&S.steps[t][j].t===1;j++)set1(t,j,sEmpty(),g)}set1(t,i,o,g)}}
      else{const o=s.t===0?copyOf(s):sEmpty();if(o.n.length>3){S.grab=null;say('Quatre notes au plus par pas');return}o.t=0;o.n.push(n);o.l.push(S.lvl);o.r.push(S.rat);set1(t,i,o,g);S.grab.from=i;if(!(S.L&&S.L.on))ping(n)}}
    grid()});
  const drum=(i,l,g)=>{const s=copyOf(S.steps[3][i]||dEmpty());if(S.grab.put){s.on|=1<<l;s.l[l]=S.lvl;s.r[l]=S.rat}else{s.on&=~(1<<l);s.l[l]=s.r[l]=0}set1(3,i,s,g)};
  cv.addEventListener('pointermove',e=>{const b=S&&S.grab;if(!b||b.id!==e.pointerId)return;if(b.top!==undefined){const d=b.y-e.clientY;b.moved=Math.max(b.moved,Math.abs(d));S.top[S.tr]=b.top+d/G.rh;grid();return}
    const p=at(e),t=S.tr,i=S.pg*16+p.k;if(t===3){const k=i+','+b.r;if(k===b.last||p.X<LB||i>=S.len[3])return;b.last=k;drum(i,b.r,b.g);grid();return}
    if(b.from>=0&&i>=b.from&&i<S.len[t]&&i!==b.i){let ch=false;for(let k=b.from+1;k<S.pg*16+16&&k<S.len[t];k++){const s=S.steps[t][k]||sEmpty();if(k<=i){if(s.t===0)break;if(s.t!==1){set1(t,k,{...sEmpty(),t:1},b.g);ch=true}}else if(s.t===1){set1(t,k,sEmpty(),b.g);ch=true}else break}b.i=i;if(ch)grid()}});
  for(const v of['pointerup','pointercancel'])cv.addEventListener(v,e=>{const b=S&&S.grab;if(!b||b.id!==e.pointerId)return;S.grab=null;if(b.top!==undefined){if(b.moved<6)ping(S.tr===3?GM[b.r]:96-b.r);return}past1(b.g)});
  cv.addEventListener('wheel',e=>{if(S){e.preventDefault();S.top[S.tr]+=e.deltaY/60;grid()}},{passive:false});addEventListener('resize',()=>S&&grid())}

/* the four patterns in a MIDI file (type 1, 480 a beat), each repeated to the longest */
async function midiFile(){const me=S;say('Je lis les quatre pistes…');const PQ=480,v=[],bpm=S.L.bpm;
  for(let t=0;t<4;t++){S.div[t]=d14(await talk(31,[t,SD]),2);for(let p=0;p*16<S.len[t];p++)await pageIn(t,p,true);if(S!==me)return}
  const beats=[0,1,2,3].map(t=>S.len[t]*DIVB[S.div[t]]),all=Math.max(...beats),VL=[100,45,72,124],chunk=(id,b)=>[...id].map(c=>c.charCodeAt(0)).concat([b.length>>24&255,b.length>>16&255,b.length>>8&255,b.length&255],b),vl=n=>{const o=[n&127];while(n>>=7)o.unshift(n&127|128);return o};
  const track=(name,ev)=>{ev.sort((a,b)=>a[0]-b[0]||a[1]-b[1]);const b=[0,255,3,name.length,...[...name].map(c=>c.charCodeAt(0)&127)];let at=0;for(const [t,,...m] of ev){b.push(...vl(t-at),...m);at=t}b.push(...vl(Math.max(0,Math.round(all*PQ)-at)),255,47,0);return chunk('MTrk',b)};
  const us=Math.round(6e7/bpm);v.push(track('PINK SLOOP',[[0,0,255,81,3,us>>16&255,us>>8&255,us&255],[0,1,255,88,4,4,2,24,8]]));
  for(let t=0;t<4;t++){const E=[],u=DIVB[S.div[t]]*PQ,ch=t===3?9:t,gate=t===3?.5:Math.max(.05,d14(await talk(31,[t,SG]),2)/127),add=(a,d,n,vel)=>{a=Math.round(a);d=Math.max(10,Math.round(d));if(a>=all*PQ)return;E.push([a,1,0x90|ch,n,vel],[Math.min(Math.round(all*PQ),a+d),0,0x80|ch,n,0])};
    for(let r=0;r*beats[t]<all-1e-6;r++)for(let i=0;i<S.len[t];i++){const s=S.steps[t][i],a=(r*S.len[t]+i)*u;if(!s)continue;
      if(t===3){for(let l=0;l<16;l++)if(s.on>>l&1)for(let q=0;q<=s.r[l];q++)add(a+q*u/(s.r[l]+1),u/(s.r[l]+1)*gate,GM[l],VL[s.l[l]])}
      else if(s.t===0){let e=1;while(i+e<S.len[t]&&S.steps[t][i+e]&&S.steps[t][i+e].t===1)e++;s.n.forEach((n,k)=>{const R=e>1?0:s.r[k];for(let q=0;q<=R;q++)add(a+q*u/(R+1),(e-1)*u+u/(R+1)*gate,n,VL[s.l[k]])})}}
    v.push(track(t===3?'DRUMS':S.names[t]||'TRACK '+(t+1),E))}
  const d=Uint8Array.from([...chunk('MThd',[0,1,0,5,PQ>>8,PQ&255]),...v.flat()]);await hand('Pink Sloop '+bpm+' bpm.mid',d,'audio/midi');midiFile.last=d}

/* ---- the sounds ---- */
const PAGES1=[['Moteur',[63,64,65,66,67,68,69,70,58]],['Enveloppe',[1,2,3,4,5,6,7,59]],['Mouvement',[9,10,14,13,15,16,60,12]],['Effets',[50,33,34,35,36,53,54,57]],['Jeu',[37,38,44,49,51,17,18,19,20,45]]];
const PN={0:'Volume',1:'Attaque',2:'Chute',3:'Maintien',4:'Relâchement',5:'Sur le filtre',6:'Sur la hauteur',7:'Sur la forme',9:'Vitesse',10:'Forme du mouvement',12:'Arrivée',13:'Sur la hauteur',14:'Sur le filtre',15:'Sur la forme',16:'Sur le volume',17:'Arpège',18:"Vitesse de l'arpège",19:"Octaves de l'arpège",20:'Durée des notes',33:'Saturation',34:'Chorus',35:'Écho',36:'Réverbération',37:'Voix',38:'Glissé',39:'Panoramique',44:'Désaccord',45:'Découpe',49:'Accord',50:'Filtre',51:'Accord égrené',53:'Effet ajouté',54:"Réglage de l'effet",57:"Dosage de l'effet",58:'Type de filtre',59:'Répéter en rythme',60:'Suivre le tempo'};
const DLAB={CUT:'Coupure',RES:'Résonance',NOIS:'Bruit',DRV:'Saturation',KTR:'Suivi du clavier',WAVE:'Onde',MIX:'Mélange',KIT:'Kit',SET:'Échantillon'};
async function desc(id){const r=await talk(5,[0,id],{same:q=>q[0]===0&&q[1]===id}),o={id,fmt:r[2],min:d14(r,3),max:d14(r,5),def:d14(r,7),names:[]};let i=9;[o.lab,i]=str0(r,i);[o.unit,i]=str0(r,i);while(i<r.length){let t;[t,i]=str0(r,i);o.names.push(t)}return o}
/* a value as the FM-1's screen says it */
function told(d,v){const g=n=>(n>0?'+':'')+n;switch(d.fmt){case 1:return Math.round(v*100/(d.max||1))+' %';case 2:return g(Math.trunc(v*100/64))+' %';case 3:{const m=10000**((v&127)/127);return m<1000?(m<10?m.toFixed(1):Math.round(m))+' ms':(m/1000).toFixed(2)+' s'}case 4:{const h=.05*800**((v&127)/127);return h.toFixed(h<10?2:1)+' Hz'}
  case 5:{const h=30*(16000/30)**((v&127)/127);return h<1000?Math.round(h)+' Hz':(h/1000).toFixed(1)+' kHz'}case 6:return v<=0?'OFF':((v-112)/2).toFixed(1)+' dB';case 7:return g(v);case 15:return!v?'OFF':v<0?'LP '+Math.trunc((-v*100+32)/64)+' %':'HP '+Math.trunc((v*100+31)/63)+' %';default:return d.names[v-d.min]||v+(d.unit?' '+d.unit:'')}}
/* a slider: what it sends waits for the answer of the one before */
function slide(name,d,v,send,show2){const l=el('label','sl'),n=el('span','',name),i=el('input'),o=el('output');i.type='range';i.min=d.min;i.max=d.max;i.value=v;i.step=1;o.translate=false;const put1=()=>{o.textContent=(show2||told)(d,+i.value);i.style.setProperty('--p',(i.value-d.min)/(d.max-d.min||1)*100+'%')};put1();let busy=false,next=null;
  const go=async()=>{if(busy)return;busy=true;while(next!==null){const q=next;next=null;try{await send(q)}catch(e){cmdErr(e)}}busy=false};i.oninput=()=>{put1();next=+i.value;go()};i.ondblclick=()=>{if(d.def!==undefined){i.value=d.def;i.oninput()}};l.append(n,i,o);l.set=q=>{if(!busy&&next===null&&document.activeElement!==i){i.value=q;put1()}};l.put=q=>{i.value=q;put1()};return l}
const optRow=(name,d,v,send)=>{const l=el('label','sl'),n=el('span','',name),s=el('select');s.translate=false;s.append(...d.names.map((t,k)=>new Option(t,d.min+k)));s.value=v;s.onchange=()=>send(+s.value).catch(cmdErr);l.append(n,s);return l};
let sonPg=0;
async function sons(){const t=S.tr,me=S,L=el('div','st-l'),R=el('div','st-r');box2.append(L,R);
  if(t===3){const d=await desc(E0),v=d14(await talk(2,[0,E0]),2);if(S!==me||S.tab!=='son'||S.tr!==t)return;const lst=el('div','lst');d.names.forEach((n,k)=>{const b=el('button',d.min+k===v?'on':'',n);b.translate=false;b.onclick=()=>{[...lst.children].forEach(q=>q.classList.toggle('on',q===b));talk(3,[0,E0,...v14(d.min+k)]).then(()=>{if(!S.L.on)ping(36)}).catch(cmdErr)};lst.append(b)});L.append(el('h3','','Kit de batterie'),lst);
    R.append(el('h3','','Chaque son'));const q=liveOf(await L77(0)).snd,s=el('select');s.setAttribute('aria-label','Son');s.append(...LANES.map((n,k)=>new Option(n,k)));const dT={min:-8,max:7,fmt:0,def:0,names:[]},dD={min:-4,max:3,fmt:0,def:0,names:[]};let l=0,a=(q[0]&15)-8,b=(q[0]>>4)-4;const val=k=>[(q[k]&15)-8,(q[k]>>4)-4];
    const send=async()=>{await L77(12,l,a+8,b+4);q[l]=a+8|b+4<<4},h=()=>{if(!S.L.on)ping(GM[l])},A=slide('Hauteur',dT,a,async v=>{a=v;await send();h()},(_,v)=>(v>0?'+':'')+v),B=slide('Durée',dD,b,async v=>{b=v;await send();h()},(_,v)=>(v>0?'+':'')+v);s.onchange=()=>{l=+s.value;[a,b]=val(l);A.put(a);B.put(b);ping(GM[l])};
    const c=el('label','sl');c.append(el('span','','Son'),s);R.append(c,A,B);R.append(el('h3','','Toute la batterie'));for(const [id,n] of[[25,'Volume'],[26,'Réverbération'],[32,'Écho']]){const w=d14(await talk(2,[1,id],{same:z=>z[0]===1&&z[1]===id}),2);if(S!==me||S.tr!==t)return;R.append(slide(n,{min:0,max:127,fmt:1,names:[]},w,v=>talk(3,[1,id,...v14(v)],{same:z=>z[0]===1&&z[1]===id})))}return}
  const e=S.eng[t],es=el('select');es.setAttribute('aria-label','Famille de sons');es.append(...ENG.map((n,k)=>new Option(n,k)),new Option('Mes sons','u'));es.value=S.mine?'u':e;es.translate=false;es.lastChild.translate=true;const lst=el('div','lst');L.append(es,lst);let shown=e;
  const list=async k=>{lst.className='lst';lst.replaceChildren();shown=k;const N=await presets(k);if(shown!==k)return;lst.append(...N.map((n,i)=>{const b=el('button',k===S.eng[t]&&i===S.pre[t]?'on':'',n);b.translate=false;b.onclick=async()=>{try{[...lst.children].forEach(q=>q.classList.toggle('on',q===b));await talk(8,[k,i],{tries:1});await tracks();await params();if(!S.L.on)ping(k===6||k===0?48:60)}catch(z){cmdErr(z)}};return b}));const o=lst.querySelector('.on');if(o)o.scrollIntoView({block:'nearest'})};
  const mine=()=>own2(lst,async()=>{await tracks();await params();if(!S.L.on)ping(60)});
  es.onchange=()=>{S.mine=es.value==='u';(S.mine?mine():list(+es.value)).catch(cmdErr)};
  const P=el('div','prm'),params=async()=>{const me2=P.n=(P.n||0)+1,[,ids]=PAGES1[sonPg],o=[];for(const id of ids){if(id===58&&S.eng[t]!==0)continue;const d=await desc(id),v=d14(await talk(31,[t,id],{same:z=>z[0]===t&&z[1]===id}),2);if(P.n!==me2||!S)return;if(d.min===d.max||!d.lab)continue;const send=q=>talk(31,[t,id,...v14(q)],{same:z=>z[0]===t&&z[1]===id}),n=id>=E0?DLAB[d.lab]||d.lab:PN[id]||d.lab;o.push(d.names.length>1?optRow(n,d,v,send):slide(n,d,v,send))}P.replaceChildren(...o)};
  R.append(seg(PAGES1.map(p=>p[0]),sonPg,k=>{sonPg=k;params().catch(cmdErr)}),P);await(S.mine?mine():list(e));await params()}
/* one's own sounds, U01 to U32: kept in the machine, shared as small files */
const halt=async()=>{if(S.L&&S.L.on){got(await L77(1,0));for(let k=0;k<12&&S.L.on;k++){await nap(80);got(await L77(0))}}};
async function own2(lst,loaded){lst.className='lst own';lst.replaceChildren();const all=[];for(const a of[0,16]){const r=await talk(16,[a,16],{same:q=>q[0]===a});let i=3;for(let k=0;k<r[1];k++){const u=r[i],g=r[i+1];let n;[n,i]=str0(r,i+2);all.push({k:a+k,u,g,n})}}
  const free=all.find(o=>!o.u),nm=el('input'),kp=el('button','alt','Garder le son actuel'),im=el('button','alt','Importer'),re=()=>own2(lst,loaded).catch(cmdErr);nm.type='text';nm.maxLength=12;nm.placeholder='Nom du son';nm.setAttribute('aria-label','Nom du son');
  const ok=(r,i=1)=>{if(r[i])throw new Error(r[i]===3?'arrête la musique, puis recommence':'refusé (code '+r[i]+')')};
  kp.disabled=!free;kp.onclick=async()=>{try{await halt();const n=nm.value.normalize('NFD').replace(/[^ -~]/g,'').toUpperCase().trim();ok(await talk(19,[free.k,...[...n].map(c=>c.charCodeAt(0)),0],{ms:4000,tries:1}));say('Son gardé');re()}catch(e){cmdErr(e)}};
  im.onclick=()=>choose1('.json,application/json',async f=>{try{const o=JSON.parse(await f.text());if(!o||o.format!=='pink-sloop-son'||!Array.isArray(o.data)||o.data.length<150||o.data.length>400||o.data.some(v=>!(v>=0&&v<128)))throw new Error("ce fichier n'est pas un son de FM-1");if(!free)throw new Error('les 32 places sont prises');await halt();ok(await talk(18,[free.k,...o.data],{ms:4000,tries:1}));say('Son ajouté');re()}catch(e){cmdErr(e instanceof SyntaxError?new Error("ce fichier n'est pas un son de FM-1"):e)}});
  const hd=el('div','two');hd.append(kp,im);lst.append(nm,hd);if(!all.some(o=>o.u))lst.append(el('p','s','Aucun son gardé. Règle un son à ton goût, donne-lui un nom et garde-le.'));
  for(const o of all.filter(o=>o.u)){const r=el('div','row'),b=el('button','nm',o.n||ENG[o.g]),s=el('button','alt','Partager'),d=twice2(el('button','alt','Effacer'),'Sûr ?',async()=>{try{await halt();ok(await talk(21,[o.k],{ms:4000,tries:1}));re()}catch(e){cmdErr(e)}});b.translate=false;
    b.onclick=async()=>{try{ok(await talk(20,[o.k],{tries:1}));await loaded()}catch(e){cmdErr(e)}};s.onclick=async()=>{try{const g=await talk(17,[o.k],{same:q=>q[0]===o.k});await hand((o.n||'SON').replace(/[^\w -]/g,'_')+'.json',new TextEncoder().encode(JSON.stringify({format:'pink-sloop-son',version:1,name:o.n,data:g.slice(2)})),'application/json')}catch(e){cmdErr(e)}};r.append(b,s,d);lst.append(r)}}
function choose1(accept,f){const i=el('input');i.type='file';i.accept=accept;i.onchange=()=>{if(i.files[0])f(i.files[0])};choose1.i=i;i.click()}

/* ---- the mix ---- */
const PFX=[[1,'Boucle'],[3,'Boucle courte'],[4,'Bégaiement'],[5,'À l\'envers'],[6,'Arrêt de bande'],[8,'Filtre grave'],[9,'Filtre aigu'],[14,'Écho']];
async function mixer(){const me=S,L=el('div','st-l'),R=el('div','st-r'),M=[];box2.append(L,R);
  for(let t=0;t<4;t++){const a=await talk(28,[t],{same:z=>z[0]===t}),p=d14(await talk(31,[t,PAN],{same:z=>z[0]===t&&z[1]===PAN}),2);if(S!==me||S.tab!=='mix')return;const r=el('div','strip');r.style.setProperty('--c',TC[t]);const h=el('div','hd'),n=el('b','',t===3?'Batterie':S.names[t]||t+1),m=el('i','mt');if(t<3)n.translate=false;
    const mu=el('button','','Muet'),so=el('button','','Solo');mu.onclick=()=>L77(2,6,t,1).then(()=>L77(2,6,t,0)).then(got).catch(cmdErr);so.onclick=()=>L77(2,6,4+t,1).then(()=>L77(2,6,4+t,0)).then(got).catch(cmdErr);h.append(n,mu,so);
    const lv=slide('Volume',{min:0,max:127,fmt:1,names:[],def:104},d14(a,1),v=>{const q=S.L?S.L.mute>>t&1:0;return talk(28,[t,...v14(v),q],{same:z=>z[0]===t})}),pn=slide('Gauche, droite',{min:-64,max:63,fmt:2,names:[],def:0},p,v=>talk(31,[t,PAN,...v14(v)],{same:z=>z[0]===t&&z[1]===PAN}),(_,v)=>v?(v<0?'L ':'R ')+Math.round(Math.abs(v)/.64):'C');r.append(h,m,lv,pn);L.append(r);M.push([m,mu,so])}
  R.append(el('h3','','Sections'));const sc=el('div','secs');[0,1,2,3].forEach(k=>{const b=el('button','','ABCD'[k]);b.translate=false;b.onclick=()=>{if(S.L&&!(S.L.used>>k&1))return say('Cette section est vide : garde une boucle dedans');L77(2,7,k,1).then(()=>L77(2,7,k,0)).then(got).catch(cmdErr)};sc.append(b)});R.append(sc);
  const kr=el('div','two'),ks=el('select'),kb1=twice2(el('button','alt','Garder la boucle'),'Remplacer ?',async()=>{try{const k=+ks.value,tap=async()=>{await L77(2,7,4+k,1);got(await L77(2,7,4+k,0))};const u=S.L.used>>k&1;await tap();if(u){await nap(120);await tap()}await nap(300);got(await L77(0));say(S.L.used>>k&1?'Boucle gardée dans la section '+'ABCD'[k]:'La section est restée vide')}catch(e){cmdErr(e)}});ks.setAttribute('aria-label','Section');ks.append(...[0,1,2,3].map(k=>new Option('ABCD'[k],k)));kr.append(ks,kb1);R.append(kr);
  const bp=slide('Tempo',{min:40,max:240,fmt:9,names:[]},S.L.bpm,v=>talk(3,[1,0,...v14(v)],{same:z=>z[0]===1&&z[1]===0}),(_,v)=>v+' bpm');R.append(bp,el('h3','','Effets, tant que tu appuies'));const fx=el('div','fxs');for(const [k,n] of PFX){const b=el('button','',n);let on=false;b.onpointerdown=e=>{e.preventDefault();b.setPointerCapture(e.pointerId);on=true;b.classList.add('on');L77(3,k,1).catch(cmdErr)};b.onpointerup=b.onpointercancel=()=>{if(on){on=false;b.classList.remove('on');L77(3,k,0).catch(cmdErr)}};b.oncontextmenu=e=>e.preventDefault();fx.append(b)}R.append(fx);
  S.meter=l=>{M.forEach(([m,mu,so],t)=>{m.v=Math.max((l.lv[t]-56)/72,(m.v||0)*.72,0);m.style.setProperty('--v',Math.min(1,m.v));mu.classList.toggle('on',!!(l.mute>>t&1));so.classList.toggle('on',!!(l.solo>>t&1))});[...sc.children].forEach((b,k)=>{b.className=(k===l.sec?'on ':'')+(k===l.next?'nx ':'')+(l.used>>k&1?'':'no')});bp.set(l.bpm)};S.meter(S.L)}

/* ---- the samples ---- */
let mic=null;const stopMic=()=>{if(mic){mic.stop();mic=null}},SEC=2*SMP.MAX_DATA/SMP.RATE;
/* anything the phone can read -> one channel at 22050 */
async function decode(buf){const c=new OfflineAudioContext(1,1,44100),a=await new Promise((ok,no)=>{const p=c.decodeAudioData(buf,ok,no);if(p&&p.catch)p.catch(no)});return mono(a)}
async function mono(a,max=60){const n=Math.min(a.duration,max),c=new OfflineAudioContext(1,Math.max(1,Math.ceil(n*SMP.RATE)),SMP.RATE),s=c.createBufferSource();s.buffer=a;s.connect(c.destination);s.start();return(await c.startRendering()).getChannelData(0)}
async function micOn(tick){const a=await navigator.mediaDevices.getUserMedia({audio:RAW});let s=a;const ins=(await navigator.mediaDevices.enumerateDevices()).filter(d=>d.kind==='audioinput');const lab=a.getAudioTracks()[0].label;
  if(isUsb(lab)){const o=ins.find(d=>!isUsb(d.label)&&d.deviceId!=='default');if(o){a.getTracks().forEach(t=>t.stop());s=await navigator.mediaDevices.getUserMedia({audio:{...RAW,deviceId:{exact:o.deviceId}}})}}
  const C=new(window.AudioContext||window.webkitAudioContext)(),src=C.createMediaStreamSource(s),nd=C.createScriptProcessor(2048,1,1),B=[];let n=0;C.resume();return new Promise((ok,no)=>{const end=async keep1=>{nd.disconnect();s.getTracks().forEach(t=>t.stop());mic=null;
      try{if(!keep1||!n)return ok(null);const b=new AudioBuffer({length:n,sampleRate:C.sampleRate}),d=b.getChannelData(0);let o=0;for(const q of B){d.set(q,o);o+=q.length}ok(await mono(b))}catch(e){no(e)}finally{C.close()}};
    nd.onaudioprocess=e=>{const d=e.inputBuffer.getChannelData(0);B.push(d.slice());n+=d.length;let p=0;for(const v of d)p=Math.max(p,Math.abs(v));tick(n/C.sampleRate,p);if(n/C.sampleRate>30)end(true)};src.connect(nd);nd.connect(C.destination);mic={stop:()=>end(false),done:()=>end(true)}})}
let raw=null,rawName='';                                /* the sound brought here stays while the studio is closed */
async function samples(){const me=S,L=el('div','st-l'),R=el('div','st-r'),out=el('p','s');out.setAttribute('role','status');box2.append(L,R);
  const fb=el('button','alt','Choisir un fichier'),mb=el('button','alt','Enregistrer au micro'),two=el('div','two'),wv=el('canvas','wave'),tx=el('p','s'),hp=el('button','alt','Écouter');two.append(fb,mb);L.append(two);wv.height=200;
  let a=0,z=0,kind=raw&&raw.hits>5?1:0,hits=[],hear=null;const g=wv.getContext('2d'),T=v=>v.toFixed(1).replace('.',',')+' s';
  const seek1=()=>{hits=raw?chopHits(raw.x,raw.nov||(raw.nov=chopNovelty(raw.x)),5).filter(h=>h>=a-300&&h<z-400).slice(0,16):[]};
  const draw2=()=>{const w=wv.width=Math.max(300,2*wv.clientWidth),h=200;g.clearRect(0,0,w,h);if(!raw){g.fillStyle='#57525a';g.fillRect(0,99,w,2);tx.textContent='Un fichier audio du téléphone, ta voix, un objet que tu tapes : tout peut devenir un son de la FM-1.';hp.disabled=true;return}hp.disabled=false;
    const X=raw.x,n=Math.floor(w/5);for(let i=0;i<n;i++){let p=0;const s=Math.floor(i*X.length/n),e=Math.floor((i+1)*X.length/n);for(let k=s;k<e;k+=4)p=Math.max(p,Math.abs(X[k]));const q=Math.max(3,p/raw.pk*(h-14));g.fillStyle=s>=a&&e<=z+X.length/n?'#ff86bd':'#57525a';g.fillRect(i*5,(h-q)/2,3,q)}
    if(kind===1){g.fillStyle='#ffd479';for(const q of hits)g.fillRect(q/X.length*w-1,0,3,h)}g.fillStyle='#fff';for(const q of[a,z])g.fillRect(Math.min(w-7,Math.max(0,q/X.length*w-3)),0,7,h);
    const s=(z-a)/SMP.RATE;tx.textContent=kind===1?hits.length+' coups trouvés, une touche blanche pour chacun.':s>SEC?'De '+T(a/SMP.RATE)+' à '+T(z/SMP.RATE)+'. Trop long : la fin sera coupée à '+T(SEC)+'.':'De '+T(a/SMP.RATE)+' à '+T(z/SMP.RATE)+'. Fais glisser les deux traits.'};
  const take=(X,name)=>{if(!X||X.length<400){out.textContent='Aucun son dans cet enregistrement.';return}let pk=1e-6;for(const v of X)pk=Math.max(pk,Math.abs(v));if(pk<.003){out.textContent="Ce son est vide ou presque. Vérifie le micro, puis recommence.";return}let s=0,e=X.length-1;while(s<e&&Math.abs(X[s])<pk*.03)s++;while(e>s&&Math.abs(X[e])<pk*.012)e--;raw={x:X,pk};a=raw.a=Math.max(0,s-200);z=raw.z=Math.min(X.length,e+800);rawName=name;nm.value=name.replace(/\.[^.]*$/,'').normalize('NFD').replace(/[^ -~]/g,'').toUpperCase().slice(0,8);seek1();raw.hits=hits.length;draw2();out.textContent='';go.disabled=false};
  let grab=0;wv.onpointerdown=e=>{if(!raw)return;wv.setPointerCapture(e.pointerId);const q=e.offsetX/wv.clientWidth*raw.x.length;grab=Math.abs(q-a)<Math.abs(q-z)?1:2;wv.onpointermove(e)};wv.onpointermove=e=>{if(!grab)return;const q=Math.min(1,Math.max(0,e.offsetX/wv.clientWidth))*raw.x.length|0;if(grab===1)a=raw.a=Math.min(q,z-600);else z=raw.z=Math.max(q,a+600);seek1();draw2()};wv.onpointerup=wv.onpointercancel=()=>grab=0;
  fb.onclick=()=>choose1('audio/*,.wav,.mp3,.m4a,.ogg,.flac',async f=>{out.textContent='Je lis le fichier…';try{if(f.size>6e7)throw new Error('ce fichier est trop gros');take(await decode(await f.arrayBuffer()),f.name)}catch(e){out.textContent=e.message==='ce fichier est trop gros'?'Ce fichier est trop gros.':"Ce fichier ne s'ouvre pas : choisis un son (WAV, MP3, M4A, OGG)."}});
  mb.onclick=async()=>{if(mic){mic.done();return}try{if(S.L&&S.L.on)await halt();mb.classList.add('bad');mb.textContent='Arrêter';const X=await micOn((s,p)=>{out.textContent='Enregistre… '+s.toFixed(0)+' s';wv.style.boxShadow='inset 0 0 0 '+Math.round(p*14)+'px #ff6b61'});if(X)take(X,'MICRO')}catch(e){out.textContent="Accès au micro refusé. Autorise-le dans les réglages d'Android."}mb.classList.remove('bad');mb.textContent='Enregistrer au micro';wv.style.boxShadow=''};
  if(soundsKept){const s=el('select');s.setAttribute('aria-label','Mes enregistrements');s.append(new Option('Prendre dans mes enregistrements…',''));soundsKept.list().then(l=>{if(!l.length)return;s.append(...l.map((o,i)=>new Option(o.name,i)));s.onchange=async()=>{if(s.value==='')return;out.textContent='Je lis le fichier…';try{take(await decode(await soundsKept.bytes(l[+s.value])),l[+s.value].name)}catch(e){out.textContent="Ce fichier ne s'ouvre pas."}};L.insertBefore(s,wv)}).catch(()=>{})}
  hp.onclick=()=>{if(hear){hear.stop();return}sound();const C=ac&&ac.state!=='closed'?ac:new AudioContext();C.resume();const b=C.createBuffer(1,Math.max(1,z-a),SMP.RATE);b.getChannelData(0).set(raw.x.subarray(a,z));const s=hear=C.createBufferSource(),v=C.createGain();v.gain.value=.8/raw.pk;s.buffer=b;s.connect(v).connect(C.destination);s.onended=()=>{hear=null;hp.textContent='Écouter'};hp.textContent='Arrêter';s.start()};
  L.append(wv,tx,hp);
  const kd=seg(['Instrument','Batterie'],kind,k=>{kind=k;op()}),nm=el('input'),nl=el('label','','Nom'),sl=el('select'),ll=el('label','','Place'),ts=el('select'),tl=el('label','','Piste'),hd=el('button','sw'),go=el('button','go','Mettre sur la FM-1'),bar1=el('div','lv'),bi=el('i');bar1.append(bi);bar1.hidden=true;nm.type='text';nm.maxLength=8;nl.append(nm);ll.append(sl);tl.append(ts);ts.append(...[0,1,2].map(t=>new Option('Piste '+(t+1),t)));ts.value=Math.min(2,S.tr);
  hd.setAttribute('role','switch');let hold1=false;{const s=el('span','','Tenir le son');s.append(el('small','','Il se répète tant que la touche est appuyée'));hd.append(s,el('i'));hd.setAttribute('aria-checked','false');hd.onclick=()=>{hold1=!hold1;hd.setAttribute('aria-checked',hold1)}}
  const op=()=>{tl.hidden=hd.hidden=kind===1;seek1();draw2()};if(!real())go.textContent='Mettre dans le simulateur';go.disabled=!raw;const g3=el('div','two');g3.append(ll,tl);R.append(kd,nl,g3,hd,go,bar1,out);
  if(raw){a=raw.a;z=raw.z;nm.value=rawName.replace(/\.[^.]*$/,'').normalize('NFD').replace(/[^ -~]/g,'').toUpperCase().slice(0,8)}op();
  let used=[];const slots=async()=>{const r=await talk(15);let i=2;used=[];for(let k=0;k<r[0];k++){const n=r[i];let t;[t,i]=str0(r,i+1);i++;used.push(n?t||'?':'')}const v=sl.value;sl.replaceChildren(...used.map((n,k)=>new Option('USR'+(k+1)+(n?' : '+n:' : libre'),k)));sl.value=v!==''?v:Math.max(0,used.indexOf(''))};await slots();if(S!==me)return;
  let sureN=0;sl.addEventListener('change',()=>{sureN=0;go.textContent=lbl});const lbl=go.textContent;
  go.onclick=async()=>{if(!raw||S.busy)return;const k=+sl.value;if(used[k]&&!sureN){sureN=1;go.textContent='Remplacer '+used[k]+' ?';setTimeout(()=>{if(sureN){sureN=0;go.textContent=lbl}},4000);return}sureN=0;go.textContent=lbl;go.disabled=true;bar1.hidden=false;bi.style.transform='scaleX(0)';
    const job=async()=>{S.busy=true;sampling=true;try{await halt();const s=slotOf(raw,a,z,kind,nm.value.trim()||'SON',hold1,hits);out.textContent='Envoi, ne débranche rien…';
        const rc=(r,i)=>{if(r[i])throw new Error('écriture refusée (code '+r[i]+')')};rc(await talk(11,[k],{ms:3000,tries:1}),1);const d=new Uint8Array(Math.ceil(s.data.length/256)*256).fill(255);d.set(s.data);
        for(let o=0;o<d.length;o+=256){const w=[o+512&127,o+512>>7&127,o+512>>14&127];rc(await talk(12,[k,...w,...pack(d.subarray(o,Math.min(s.data.length,o+256)))],{same:r=>r[0]===k&&w.every((v,j)=>r[1+j]===v),ms:1500,tries:2}),4);bi.style.transform='scaleX('+(o+256)/d.length+')'}
        rc(await talk(13,[k,...pack(s.hdr)],{ms:3000,tries:1}),1);const t=kind===1?3:+ts.value;await talk(27,[t],{tries:1});if(kind===0){await talk(3,[1,20,...v14(ENG.indexOf('SAMPLE'))],{tries:1,ms:2500,same:r=>r[0]===1&&r[1]===20});await nap(120)}
        let set=false;for(let id=E0;id<E0+(kind===1?1:8)&&!set;id++){const q=await desc(id),i=q.names.indexOf('USR'+(k+1));if(i>=0){await talk(3,[0,id,...v14(q.min+i)],{same:r=>r[0]===0&&r[1]===id});set=true}}
        S.tr=t;await tracks();out.textContent=kind===1?'Prêt : la batterie joue tes sons. Ouvre Motifs pour les placer.':'Prêt : ton son est sur la piste '+(t+1)+'. Ouvre Motifs pour écrire une mélodie.';ping(kind===1?36:60)}
      finally{if(S)S.busy=false;sampling=false}};
    try{await(real()&&wire.hush?wire.hush(job):job());norOut(true)}catch(e){out.textContent="Ça n'a pas marché : "+(e.message||e)+'.'}bar1.hidden=true;go.disabled=false;slots().catch(()=>{})};
  requestAnimationFrame(()=>S===me&&S.tab==='smp'&&draw2())}
let soundsKept=null;                                    /* (app.js: the recordings) */
/* the chosen part, as a slot: one sound over the keyboard (C4 its own pitch), or each hit on its key */
function slotOf(r,a,z,kind,name,held1,hits){const X=r.x,room=2*SMP.MAX_DATA,cut=(s,e,pk)=>{const n=e-s,o=new Int16Array(n),fi=Math.min(CHOP.FADE_IN,n>>2),fo=Math.min(CHOP.FADE_OUT,n>>2);for(let i=0;i<n;i++)o[i]=Math.trunc(X[s+i]/pk*30000*Math.min(1,i<fi?i/fi:1,i>=n-fo?(n-i)/fo:1));return o};
  const top1=(s,e)=>{let p=1e-6;for(let i=s;i<e;i++)p=Math.max(p,Math.abs(X[i]));return p};
  if(kind!==1){const e=Math.min(z,a+room-2);return buildSlot(name,[{s:cut(a,e,top1(a,e)),root:60,lo:0,hi:127,loop:held1?2:0,...(held1?(([ls,le])=>({ls,le}))(LOOP.snapRange(cut(a,e,top1(a,e)),(e-a)*.35|0,(e-a)*.9|0)):{})}])}
  const H=hits.length?hits:[a];let C=chopList(H,z,SMP.RATE*1.5|0);const F=chopFit(C,room-2*C.length);if(isFinite(F))C=C.map(c=>({...c,end:Math.min(c.end,c.start+F)}));const pk=top1(a,z);
  return buildSlot(name,C.slice(0,16).map((c,i)=>({s:cut(c.start,c.end,pk),root:GM[i],lo:GM[i],hi:GM[i]})))}
{const b=window.back;window.back=()=>{if(!st.hidden){studioOff();return true}return b()}}
$('renew').onclick=()=>{const b=$('renew'),t='Remettre le simulateur à neuf';if(!b.on1){b.on1=setTimeout(()=>{b.on1=0;b.textContent=t},4000);b.textContent='Tout effacer dans le simulateur ?';return}clearTimeout(b.on1);b.on1=0;b.textContent=t;held.forEach(f=>f());boot(true).then(()=>say('Simulateur remis à neuf'))};
