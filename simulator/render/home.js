
/* ------ held upright, the room above and below the machine: its tempo and tracks, a few effects, PLAY and REC; on the FM-1 if it is there, else on the simulator ------ */
{const up=$('up'),dn=$('dn'),H={l:null,real:null,named:0,bad:0,busy:false,bpm:0,hot:0,off:true},html=document.documentElement,err=e=>say(String(e.message||e));
const act=f=>{if(!H.l)return;if(!real())sound();f().then(r=>{if(Array.isArray(r)&&r.length>40)see(r);clearTimeout(next);next=setTimeout(beat,80)}).catch(err)},key=(y,k)=>act(()=>L77(2,y,k,1).then(()=>L77(2,y,k,0)));
/* the tracks: touched, chosen; M, silent */
const T4=[0,1,2,3].map(t=>{const d=el('div','ht'),b=el('button','trk'),n=el('b','',t===3?'DRUMS':'–'),x=el('span','tx'),v=el('i','lvb'),m=el('button','hm','M');d.translate=false;d.style.setProperty('--c',TC[t]);x.append(n);b.append(el('i','ico t'+t),x,v);
  b.onclick=()=>act(()=>talk(27,[t],{tries:1}));m.onclick=()=>key(6,t);m.setAttribute('aria-label','MUTE '+(t+1));d.append(b,m);$('up-t').append(d);return{d,b,n,m,v:0}});
/* eight of its PUNCH effects, for as long as they are held */
const FX=[['STUTT',4],['REV',5],['LOW',8],['HIGH',9],['CRUSH',11],['GATE',13],['ECHO',14],['WOBBLE',15]].map(([n,k],i)=>{const b=el('button','',n);b.translate=false;b.style.setProperty('--c',MC[i%4]);
  b.off=()=>{if(b.in){b.in=false;b.classList.remove('on');L77(3,k,0).catch(()=>{})}};b.onpointerdown=e=>{e.preventDefault();if(!H.l)return;b.setPointerCapture(e.pointerId);b.in=true;b.classList.add('on');act(()=>L77(3,k,1))};b.onpointerup=b.onpointercancel=b.onlostpointercapture=b.off;b.oncontextmenu=e=>e.preventDefault();$('dn-s').append(b);return b});
document.addEventListener('visibilitychange',()=>FX.forEach(b=>b.off()));
$('dn-p').onclick=()=>act(()=>L77(1,H.l.on?0:1));$('dn-r').onclick=()=>act(()=>L77(4));
const tempo=v=>{if(v!==H.bpm){H.bpm=v;put2($('up-n'),String(v));$('up-n').setAttribute('aria-valuenow',v)}};
{const go=feed(v=>talk(3,[1,0,...v14(v)],{same:z=>z[0]===1&&z[1]===0}));$('up-n').setAttribute('aria-label','Tempo');turned($('up-n'),{min:40,max:240,names:[]},()=>H.bpm,v=>{H.hot=Date.now();tempo(v)},v=>{H.hot=Date.now();go(v)},-420)}
const see=r=>{const l=H.l=liveOf(r);$('dn-p').classList.toggle('on',!!l.on);$('dn-p').setAttribute('aria-label',l.on?'Arrêter':'Jouer');$('dn-r').classList.toggle('on',!!(l.rec||l.recs));if(Date.now()-H.hot>900)tempo(l.bpm);
  const q=l.on?Math.floor(l.st[3]%16/4):-1;[...$('up-d').children].forEach((d,k)=>d.classList.toggle('on',k===q));put2($('up-s'),l.on&&l.sec>=0?'SECTION '+'ABCD'[l.sec]:'LOOP');
  T4.forEach((o,t)=>{const mute=l.mute>>t&1,v=l.on?Math.max(0,Math.min(1,(l.lv[t]-56)/72)):0;o.v=Math.max(v,o.v*.7);o.d.style.setProperty('--v',o.v<.03?0:o.v.toFixed(2));o.b.classList.toggle('on',t===l.sel);o.d.classList.toggle('mu',!!mute);o.b.setAttribute('aria-pressed',t===l.sel);o.m.setAttribute('aria-pressed',!!mute)});
  $('dn-s').classList.toggle('still',!l.on)};
const names=async()=>{const r=await talk(27);for(let t=0;t<3;t++){const e=r[2+t*6],p=(await presets(e))[r[3+t*6]];if(p)put2(T4[t].n,p)}};
/* in the middle of the room there is; with too little, or a page, a lesson, the studio: away */
const place1=()=>{const off=html.classList.contains('wide')||page||!st.hidden||helping||les>=0||Z.k>1.02||!H.l||!real()&&grey;if(off){if(!H.off){up.hidden=dn.hidden=true;H.off=true}return false}
  const sig=[innerWidth,innerHeight,Z.s,Z.y,$('alert').hidden,html.className].join();if(!H.off&&sig===H.sig)return true;H.sig=sig;const s=$('stage').getBoundingClientRect(),m=273*Z.s,c=s.top+s.height/2+Z.y,al=$('alert'),t0=Math.max(s.top,al.hidden?0:al.getBoundingClientRect().bottom+6);up.hidden=dn.hidden=false;H.off=false;
  const one=(e,a,b)=>{e.classList.remove('few');if(b-a<e.offsetHeight+8)e.classList.add('few');const h=e.offsetHeight,ok=b-a>=h+4;e.style.visibility=ok?'':'hidden';e.style.top=Math.round((a+b-h)/2)+'px'};one(up,t0,c-m);one(dn,c+m,s.bottom);return true};
const free1=()=>x&&!html.classList.contains('wide')&&!page&&st.hidden&&!document.hidden;let next=0;
const beat=async()=>{clearTimeout(next);let wait=1000;const n=performance.now();if(!free1()){place1();next=setTimeout(beat,wait);return}if(H.busy)return;H.busy=true;if(!H.born)H.born=n;
  try{if(real()!==H.real){H.real=real();H.named=0;H.l=null;H.bad=0;for(const k in nameCache)delete nameCache[k]}
    if(real()?H.bad<4:!grey&&n-H.born>5000){see(real()?await L77(0):simAsk(77,[0]));H.bad=0;if(n-H.named>(H.l.on||n-woke<10000?2500:20000)){H.named=n;await names()}}
    wait=!H.l?500:H.l.on?eco||live?250:120:n-woke>10000?1500:300}catch(e){if(++H.bad>2)H.l=null;wait=H.bad>3?10000:700;if(H.bad>5)H.bad=2}
  H.busy=false;place1();next=setTimeout(beat,wait)};
addEventListener('pointerdown',()=>{if(performance.now()-woke>400||H.off){clearTimeout(next);next=setTimeout(beat,60)}},true);
addEventListener('resize',()=>setTimeout(place1));document.addEventListener('visibilitychange',()=>{if(!document.hidden)beat()});
{const h=show;show=id=>{h(id);if(!page)beat();else place1()}}{const f=studioOff;studioOff=()=>{f();beat()}}
beat()}
