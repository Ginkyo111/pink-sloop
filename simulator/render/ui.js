/* the languages (lang.txt): everything is written in French here, and put in the phone's language as it is shown; a line may have holes, {0} */
const LANGS={fr:'Français',en:'English',es:'Español',pt:'Português',de:'Deutsch',it:'Italiano',ru:'Русский',ar:'العربية',zh:'中文',ja:'日本語'},TXT=@LANG@;
let lang='fr',ln=0,words=new Map(),said=new Map(),holes=[];
function find(s){const w=words.get(s);if(w!==undefined)return w;
  for(const [r,o] of holes){const m=r.exec(s);if(m)return o.replace(/\{(\d)\}/g,(_,i)=>tr(m[+i+1]))}return null}
function tr(s){if(!ln||!s)return s;const q=s.trim();let r=said.get(q);if(r===undefined){if(said.size>800)said.clear();said.set(q,r=find(q))}return r===null?s:s.replace(q,()=>r)}
const orig=new WeakMap(),SEEN=['aria-label','title'];
function word(n){const o=orig.get(n),d=n.data;if(o&&d===o.out)return;const out=tr(d);orig.set(n,{fr:d,out});if(out!==d)n.data=out}
function mark1(e){for(const a of SEEN){const d=e.getAttribute(a);if(d===null)continue;const k=orig.get(e)||{},o=k[a];if(o&&o.out===d)continue;const out=tr(d);k[a]={fr:d,out};orig.set(e,k);if(out!==d)e.setAttribute(a,out)}}
function whole1(n,again){if(n.nodeType===3){if(again){const o=orig.get(n);if(o){orig.delete(n);if(n.data!==o.fr)n.data=o.fr}}word(n);return}
  if(n.nodeType!==1||/^(SCRIPT|STYLE|svg|canvas)$/i.test(n.nodeName))return;
  if(again){const k=orig.get(n);if(k){orig.delete(n);for(const a in k)n.setAttribute(a,k[a].fr)}}mark1(n);for(const c of n.childNodes)whole1(c,again)}
const own1=()=>{for(const l of navigator.languages||[navigator.language||'en']){const k=l.toLowerCase().slice(0,2);if(LANGS[k])return k}return'en'};
function speak(){let k='';try{k=localStorage.getItem('fm1-langue')||''}catch(e){}lang=LANGS[k]?k:own1();ln=Object.keys(LANGS).indexOf(lang);said.clear();words=new Map();holes=[];
  if(ln)for(const t of TXT){words.set(t[0],t[ln]);if(t[0].includes('{'))holes.push([new RegExp('^'+t[0].replace(/[.*+?^$()|[\]\\]/g,'\\$&').replace(/\{\d\}/g,'(.*?)')+'$','s'),t[ln],t[0].replace(/\{\d\}/g,'').length])}
  holes.sort((a,b)=>b[2]-a[2]);
  document.documentElement.lang=lang;for(const e of document.querySelectorAll('.sheet,#alert,#msg,#tip,#st-in'))e.dir=lang==='ar'?'rtl':'ltr';whole1(document.body,true)}
new MutationObserver(L=>{for(const m of L){if(m.type==='attributes')mark1(m.target);else if(m.type==='characterData')word(m.target);else m.addedNodes.forEach(n=>whole1(n))}})
  .observe(document.body,{subtree:true,childList:true,characterData:true,attributes:true,attributeFilter:SEEN});
$('lg').replaceChildren(new Option('Automatique ('+LANGS[own1()]+')',''),...Object.entries(LANGS).map(([k,n])=>new Option(n,k)));
try{$('lg').value=localStorage.getItem('fm1-langue')||''}catch(e){}
let spoken=()=>{};$('lg').onchange=()=>{try{localStorage.setItem('fm1-langue',$('lg').value)}catch(e){}speak();spoken()};speak();
/* what happened last, for a report (app.js): the messages shown and the errors */
const LOG=[],log1=t=>{LOG.push(new Date().toTimeString().slice(0,8)+' '+String(t).slice(0,300));if(LOG.length>80)LOG.shift()};
addEventListener('error',e=>log1('ERREUR '+e.message+' '+(e.filename||'').slice(-20)+':'+e.lineno+':'+e.colno));addEventListener('unhandledrejection',e=>log1('REJET '+(e.reason&&(e.reason.stack||e.reason.message)||e.reason)));
/* the pages beside the machine: one at a time, the machine keeps the room that is left; seen: what to refresh as each opens */
const seen={},SHEET={fm1:'s-fm1',jeu:'s-jeu',son:'rel',sauve:'s-sauve',maj:'maj',reg:'s-reg',part:'s-part',test:'s-test'},UNDER={maj:'fm1',test:'fm1'};let page='',locked=()=>false;
function show(id){if(page&&locked())return say('Patiente, la FM-1 travaille');page=id===page?'':id;for(const k in SHEET){const s=$(SHEET[k]),b=$('t-'+k);if(!s)continue;s.hidden=k!==page;if(b){const on=k===(UNDER[page]||page);b.classList.toggle('sel',on);b.setAttribute('aria-expanded',on)}}
  document.documentElement.classList.toggle('open',!!page);if(page){$(SHEET[page]).scrollTop=0;(seen[page]||(()=>{}))()}fit()}
for(const b of $('bar').children)b.onclick=()=>b.id==='t-stu'?studio():show(b.id.slice(2));
for(const b of document.querySelectorAll('.sheet header .x'))b.onclick=()=>show(page);
window.back=()=>{if(Z.k>1.02){zoom(1,innerWidth/2,innerHeight/2);return true}if(!page)return false;show(page);return true};      /* (the phone's own back button) */
addEventListener('keydown',e=>{if(e.key==='Escape')back()});
function sw(id,on){$(id).setAttribute('aria-checked',!!on)}

/* the phone's round corners: how far all keeps from the edges, told by the phone (app.js) or by hand */
const corner=(auto)=>{let k='',a='';try{if(auto!==undefined)localStorage.setItem('fm1-coin-auto',auto);k=localStorage.getItem('fm1-coin')||'';a=localStorage.getItem('fm1-coin-auto')||''}catch(e){}
  const v=k!==''?+k:a!==''?+a:document.querySelector('.app')?12:0,r=$('co-r');document.documentElement.style.setProperty('--K',v+'px');r.value=v;r.style.setProperty('--p',v/40*100+'%');$('co-a').hidden=k==='';fit()};
$('co-r').oninput=()=>{try{localStorage.setItem('fm1-coin',$('co-r').value)}catch(e){}corner()};$('co-a').onclick=()=>{try{localStorage.removeItem('fm1-coin')}catch(e){}corner()};
corner();
