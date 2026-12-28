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
const seen={},SHEET={acc:'s-acc',fm1:'s-fm1',test:'s-test',son:'rel',maj:'maj',jeu:'s-jeu',jx:'s-jx',look:'s-look',ecole:'s-ecole',songs:'s-songs',prises:'s-prises',sauve:'s-sauve',reg:'s-reg'};let page='',locked=()=>false;
/* what each button of the bar holds, and its pages' names */
const GROUP={look:['Style',['look','']],jx:['Jeux',['jx','']],lib:['Ma musique',['songs','Morceaux'],['prises','Audio'],['sauve','Copies']],fm1:['Ma FM-1',['fm1','Connexion'],['son','Son'],['maj','Firmware']],reg:['Réglages',['reg','Général'],['jeu','Touches'],['ecole','Leçons']]},LAST={},OF={test:'fm1'};
for(const g in GROUP){const P=GROUP[g].slice(1).filter(([k])=>$(SHEET[k]));LAST[g]=P[0]&&P[0][0];for(const [k] of P)OF[k]=g}
/* the head of each page: where one is, the pages beside it, the way out */
for(const k in SHEET){const s=$(SHEET[k]);if(!s)continue;const h=document.createElement('header'),t=document.createElement('h2'),x=document.createElement('button'),g=OF[k];t.textContent=k==='acc'?'Bienvenue':k==='test'?'Vérifier ma FM-1':GROUP[g][0];x.className='x';x.setAttribute('aria-label','Fermer');x.innerHTML='<svg class="i" viewBox="0 0 24 24"><path d="M6 6l12 12M18 6 6 18"/></svg>';x.onclick=()=>show(page);
  if(k==='test'){const b=document.createElement('button');b.className='x bk';b.setAttribute('aria-label','Retour');b.innerHTML='<svg class="i" viewBox="0 0 24 24"><path d="M15 5l-7 7 7 7"/></svg>';b.onclick=()=>show('fm1');h.append(b)}h.append(t,x);
  const P=g&&k!=='test'?GROUP[g].slice(1).filter(([q])=>$(SHEET[q])):[];if(P.length>1){const n=document.createElement('nav');n.className='sub';for(const [q,w] of P){const b=document.createElement('button');b.textContent=w;b.dataset.p=q;if(q===k){b.className='on';b.setAttribute('aria-current','page')}else b.onclick=()=>show(q);n.append(b)}h.append(n);h.classList.add('two2')}s.prepend(h)}
function show(id){if(page&&locked())return say('Patiente, la FM-1 travaille');if(id!==page&&id&&!$(SHEET[id]))id='';page=id===page?'':id;const g=OF[page]||'';if(g&&page!=='test'&&g!=='reg')LAST[g]=page;for(const k in SHEET){const s=$(SHEET[k]);if(s)s.hidden=k!==page}
  for(const b of $('bar').children){const on=b.id==='t-'+(page?g:'mac');b.classList.toggle('sel',on);b.setAttribute('aria-expanded',on)}
  document.documentElement.classList.toggle('open',!!page);if(page){$(SHEET[page]).scrollTop=0;(seen[page]||(()=>{}))()}fit()}
/* the bar works from anywhere: what is open over the machine closes first (jeu.js, studio.js); '': stay */
let leave=async g=>g;const barAt=g=>{for(const b of $('bar').children){const on=b.id==='t-'+g;b.classList.toggle('sel',on);b.setAttribute('aria-expanded',on)}};
const go1=g=>{if(g==='stu')studio();else if(g==='mac'){if(page)show(page)}else if(SHEET[g]&&!GROUP[g])show(g);else if(OF[page]===g){if(page==='test')show('fm1');else $(SHEET[page]).scrollTop=0}else show(LAST[g])};
for(const b of $('bar').children){if(GROUP[b.id.slice(2)]&&!LAST[b.id.slice(2)])b.remove();else b.onclick=()=>leave(b.id.slice(2)).then(g=>{if(g){if(Z.k>1.02)zoom(1,innerWidth/2,innerHeight/2);go1(g)}})}$('t-mac').classList.add('sel');
/* the first time only: what for? */
const hello=()=>{try{localStorage.setItem('fm1-accueil','1')}catch(e){}if(page!=='acc')show('acc')};for(const b of document.querySelectorAll('.hello button'))b.onclick=()=>{show('acc');const g=b.dataset.g;go1(g)};
{let old='1';try{old=localStorage.getItem('fm1-accueil')||localStorage.getItem('fm1-build')||localStorage.getItem('fm1-vue')||localStorage.getItem('fm1-studio')}catch(e){}if(!old)setTimeout(()=>introDone(()=>{if(!page)hello()}),900)}
window.back=()=>{if(Z.k>1.02){zoom(1,innerWidth/2,innerHeight/2);return true}if(!page)return false;show(page);return true};      /* (the phone's own back button) */
addEventListener('keydown',e=>{if(e.key==='Escape')back()});
function sw(id,on){$(id).setAttribute('aria-checked',!!on)}

/* the phone's round corners: how far all keeps from the edges, told by the phone (app.js) or by hand */
const corner=(auto)=>{let k='',a='';try{if(auto!==undefined)localStorage.setItem('fm1-coin-auto',auto);k=localStorage.getItem('fm1-coin')||'';a=localStorage.getItem('fm1-coin-auto')||''}catch(e){}
  const v=k!==''?+k:a!==''?+a:document.querySelector('.app')?12:0,r=$('co-r');document.documentElement.style.setProperty('--K',v+'px');r.value=v;r.style.setProperty('--p',v/40*100+'%');$('co-a').hidden=k==='';fit()};
$('co-r').oninput=()=>{try{localStorage.setItem('fm1-coin',$('co-r').value)}catch(e){}corner()};$('co-a').onclick=()=>{try{localStorage.removeItem('fm1-coin')}catch(e){}corner()};
corner();

/* ------ the phone's battery: fewer pictures, the screen left to go out ------ */
let ultra9=false,eco=false,ecoWhy='',ecoOf=()=>null;                 /* (app.js: ecoOf: the phone's own state) */
const ecoSet=()=>{const m=mem2('fm1-eco')||'auto',w=ecoOf();ecoWhy=m==='1'?'Toujours.':m==='0'?'Jamais.':w?w:'Pas en ce moment.';eco=ultra9||m==='1'||m==='auto'&&!!w;document.documentElement.classList.toggle('eco',eco);$('ec-t').textContent=m==='auto'?w?'Actif : '+w+'.':'Automatique : actif sous 30 % de batterie, ou avec l\'économiseur du téléphone.':m==='1'?'Toujours actif.':'Jamais : 30 images par seconde.'};
const mem2=(k,v)=>{try{if(v===undefined)return localStorage.getItem(k);localStorage.setItem(k,v)}catch(e){}return null};
$('ac-o')&&($('ac-o').onclick=hello);
