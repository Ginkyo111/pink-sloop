/* ------ the simulator's memory, its rest, and one way to talk to it or to the real FM-1 ------ */
/* its flash, kept by the browser: what the FM-1 would find again at power-on (project, sections, sounds, settings, samples) */
const KEEP=[[0x97000,0xE0000],[0xE5000,0xFB000],[0xFC000,0xFF000],[0xFB000,0xFC000],[0xE4000,0xE5000],[0xE1000,0xE4000]];
const bank=(mode,f)=>new Promise((ok,no)=>{try{const o=indexedDB.open('fm1-simulateur',1);o.onupgradeneeded=()=>o.result.createObjectStore('nor');o.onerror=()=>no(o.error);
  o.onsuccess=()=>{const d=o.result;try{const t=d.transaction('nor',mode),r=f(t.objectStore('nor'));t.oncomplete=()=>{d.close();ok(r&&r.result)};t.onerror=t.onabort=()=>{d.close();no(t.error)}}catch(e){d.close();no(e)}}}catch(e){no(e)}});
let norAt=0,norBusy=false;
async function norIn(m){const a=m.sim_nor(),U=new Uint8Array(m.memory.buffer);U.fill(255,a,a+0x100000);
  try{const d=await Promise.race([bank('readonly',s=>s.get(0)),new Promise((_,n)=>setTimeout(n,2500))]);if(d&&d.length>2&&d.length<=KEEP.length&&d.every((p,i)=>p.length===KEEP[i][1]-KEEP[i][0]))d.forEach((p,i)=>U.set(p,a+KEEP[i][0]))}catch(e){}}
/* now: the song in progress is put in it first, playing or not */
let lent=null;                                        /* what was in the simulator, while it plays a song of the lists: not kept, put back after */
async function norOut(now){if(!x||norBusy||lent)return;if(now)x.sim_keep();const n=x.sim_nor_n();if(n===norAt)return;norBusy=true;const a=x.sim_nor(),U=new Uint8Array(x.memory.buffer);
  try{await bank('readwrite',s=>s.put(KEEP.map(([f,t])=>U.slice(a+f,a+t)),0));norAt=n}catch(e){}norBusy=false}
setInterval(()=>norOut(false),4000);setInterval(()=>{if(x&&!live&&!grey&&!idle&&!sampling)norOut(true)},25000);
document.addEventListener('visibilitychange',()=>{if(document.hidden)norOut(true)});addEventListener('pagehide',()=>norOut(true));

/* nothing touched, nothing playing: the picture at 8 a second, then the sound off */
let idle=0,woke=performance.now(),sampling=false;
const wake=()=>{woke=performance.now();const was=idle;idle=0;if(was===2&&x&&!live&&!grey)sound();if(was)soon1(0)};
for(const e of['pointerdown','pointermove','wheel','keydown'])addEventListener(e,wake,{capture:true,passive:true});
let voiced=0;
/* (from the loop) is this picture to be left out? */
function rest(t){if(x.sim_playing()||solo||down1.size||t-voiced<4000){woke=t;if(idle)wake();return false}
  const q=t-woke;if(q>25000&&idle<2&&ac&&ac.state==='running'&&!(rst&&solo)){idle=2;ac.suspend()}else if(q>25000&&(!ac||ac.state!=='running'))idle=2;else if(q>8000&&!idle)idle=1;return idle===2?t-last<950:idle&&t-last<125}

/* the editor's protocol, one request after the other, to the FM-1 if it is there (app.js: wire), else to the simulator */
let wire=null;
const real=()=>!!(wire&&wire.there());let bid=()=>{};      /* (the FM-1 comes or goes: see studio.js) */
const simAsk=(cmd,a)=>{const q=[0x7D,0x46,0x4C,cmd,...a];new Uint8Array(x.memory.buffer).set(q,x.sim_req());const n=x.sim_ask(q.length);if(!n)throw new Error('refusé');const p=x.sim_rep();return[...new Uint8Array(x.memory.buffer).slice(p+5,p+n-1)]};
let line1=Promise.resolve();
/* o: same: which reply is its own, ms and tries on the FM-1 */
function talk(cmd,a=[],o={}){const f=async()=>{if(real())return[...await wire.ask(cmd,a,o.same,o.ms||1200,o.tries||3)];if(!x)throw new Error('refusé');past();if(writes(cmd,a)&&x.sim_playing()){simAsk(77,[1,0]);for(let k=0;k<12&&x.sim_playing();k++)await nap(50)}return simAsk(cmd,a)};const p=line1.then(f,f);line1=p.catch(()=>{});return p}
const v14=v=>[(v+8192)&127,(v+8192)>>7],d14=(r,i)=>(r[i]|r[i+1]<<7)-8192;
const str0=(r,i)=>{let s='';while(i<r.length&&r[i])s+=String.fromCharCode(r[i++]);return[s,i+1]};
const L77=(...a)=>talk(77,a,{same:r=>r[0]===a[0],tries:a[0]?1:3});
/* what LIVE tells */
const liveOf=r=>{const s=r.slice(1),T=k=>[0,1,2,3].map(t=>s[k+3*t]);return{on:s[0]&1,rec:s[1]&1,undo:s[1]>>1&1,redo:s[1]>>2&1,bpm:d14(s,2),sec:s[4]-1,next:s[5]-1,mute:s[8],solo:s[9],recs:s[10],sel:s[11],fx:s[12]-1,used:s[18],st:T(19),len:T(20),lv:T(21),snd:s.slice(33,49)}};
const pack=b=>{const o=[];for(let i=0;i<b.length;i+=7){const g=[...b.slice(i,i+7)];o.push(g.reduce((m,v,j)=>m|(v>>7&1)<<j,0),...g.map(v=>v&127))}return o};
const unpack=a=>{const o=[];for(let i=0;i<a.length;i+=8)for(let j=0;j<7&&i+1+j<a.length;j++)o.push(a[i+1+j]|(a[i]>>j&1)<<7);return Uint8Array.from(o)};
const v35=v=>[0,1,2,3,4].map(k=>Math.floor(v/2**(7*k))&127),n35=(r,i)=>{let v=0;for(let k=0;k<5;k++)v+=r[i+k]*2**(7*k);return v>>>0};
const CT=(()=>{const t=new Uint32Array(256);for(let n=0;n<256;n++){let c=n;for(let k=0;k<8;k++)c=c&1?0xEDB88320^c>>>1:c>>>1;t[n]=c>>>0}return t})(),sum32=b=>{let c=0xFFFFFFFF;for(const v of b)c=CT[(c^v)&255]^c>>>8;return(c^0xFFFFFFFF)>>>0};
/* the simulator's song in progress, as the FM-1 keeps one: out, and in */
function simTake(id=0){if(lent&&lent.has(id))return lent.get(id);const L=simAsk(34,[]);if(L[0])throw new Error('refusé');let n=0;for(let i=0,k=2;i<L[1];i++,k+=11)if(L[k]===id)n=n35(L,k+1);const d=new Uint8Array(n);for(let o=0;o<n;o+=256){const m=Math.min(256,n-o);d.set(unpack(simAsk(35,[id,...v35(o),m&127,m>>7]).slice(9)),o)}return d}
function simPut(d,id=0){if(simAsk(36,[0,id,...v35(d.length),...v35(sum32(d))])[2])return false;for(let o=0;o<d.length;o+=256)if(simAsk(36,[1,id,...v35(o),...pack(d.subarray(o,o+256))])[2])return false;return!simAsk(36,[2,id])[2]}
/* bytes to a file: shared on a phone, downloaded in a browser */
let hand=(name,bytes,type)=>{const a=document.createElement('a');a.href=URL.createObjectURL(new Blob([bytes],{type}));a.download=name;a.click();setTimeout(()=>URL.revokeObjectURL(a.href),4000);return Promise.resolve()};
