/* ------ in the Android app only: newer pages at each start, and the FM-1's firmware, both from the project's GitHub releases ------ */
let flashing=false;
if(APP)(()=>{
@OTA@
@PKG@
@MIR@
const SIZE=[300000,700000],READS=1253;
/* what is wrong with a package, or '' (tools/fm1_install.py, package_damage): the machine checks only its loader before it rewrites the rest */
const crc=(d,c=0)=>{for(const b of d){c^=b<<8;for(let i=0;i<8;i++)c=c&0x8000?(c<<1^0x1021)&65535:c<<1&65535}return c};
const dec=d=>{const o=Uint8Array.from(d);let k=65535;for(let i=0;i<o.length;i++){o[i]^=k&255;k=(k<<1^(k&0x8000?0x1021:0))&65535}return o};
const u16=(d,i)=>d[i]|d[i+1]<<8,u32=(d,i)=>(u16(d,i)|u16(d,i+2)<<16)>>>0;
function damage(m){
  if(m.length<64)return'trop court';const h=dec(m.subarray(0,64));if(crc(h.subarray(2))!==u16(h,0))return'en-tête';
  const n=u16(h,8),l=m.subarray(64,64+80*n);if(n<1||n>8||l.length<80*n||crc(l)!==u16(h,2))return'liste';
  for(let i=0;i<n;i++){const e=dec(l.subarray(i*80,i*80+80)),o=u32(e,8),z=u32(e,12);if(o+z>m.length)return'coupé';if(crc(m.subarray(o,o+z))!==u16(e,4))return'contenu'}return''}
const MARK=new TextEncoder().encode('FELUCCA-LOADER-1'),has=(d,w)=>{for(let i=d.indexOf(w[0]);i>=0;i=d.indexOf(w[0],i+1))if(w.every((c,k)=>d[i+k]===c))return true;return false};
/* a file's image and its name, checked whole; nothing reaches the FM-1 before */
function check(raw){let id='';try{id=productOf(raw)}catch(e){}
  if(!/^FM-1_\d+$/.test(id))throw new Error("ce fichier n'est pas un firmware pour la FM-1");
  const other=()=>{throw new Error("c'est un firmware d'un autre type (celui d'origine ?). Installe-le avec son propre programme : ici, seuls SLOOP, Felucca et leurs versions modifiées sont acceptés")};
  if(!/^FM-1_9\d\d$/.test(id))other();
  const image=logicalImage(raw),bad=damage(image);if(bad)throw new Error('ce fichier est abîmé ('+bad+'). Télécharge-le à nouveau');
  if(!has(raw,MARK))other();
  return{image,id}}
const call=(m,o={})=>window.Capacitor.nativePromise('Maj',m,o);
const api=async p=>{const r=await fetch('https://api.github.com/repos/Ginkyo111/pink-sloop/'+p,{headers:{Accept:'application/vnd.github+json'},cache:'no-store'});
  if(!r.ok)throw new Error(r.status===403||r.status===429?'GitHub demande de patienter une heure':'GitHub répond '+r.status);return r.json()};
const nums=async pre=>(await api('git/matching-refs/tags/'+pre)).map(q=>+q.ref.slice(10+pre.length)).filter(n=>n>0).sort((a,b)=>b-a);
const file=(rel,n)=>{const a=rel.assets.find(a=>a.name===n&&/^sha256:[0-9a-f]{64}$/.test(a.digest||''));return a&&{url:a.browser_download_url,sha256:a.digest.slice(7),size:a.size}};
/* the real FM-1's sound on the phone, by the app itself (SonPlugin; an app without it keeps the page's own relay) */
const son=(m,o={})=>window.Capacitor.nativePromise('Son',m,o),pref=(k,v)=>{try{if(v===undefined)return localStorage.getItem(k);localStorage.setItem(k,v)}catch(e){}return null};
let sonOk=false,sonRun=0;
const SONS={absente:"Je ne trouve pas le son de la FM-1. Vérifie qu'elle est allumée et que le câble transmet les données.",refuse:"Accès à l'entrée audio refusé. Autorise le micro pour Pink Sloop dans les réglages d'Android : c'est par là que passe le son USB.",
  occupee:"Le téléphone ne donne pas le son de la FM-1. Ferme les autres applications audio, puis réessaie.",sortie:"La sortie du téléphone s'est coupée. Redémarre.",debranchee:'La FM-1 a été débranchée.'};
const TOO='La FM-1 joue aussi sur le téléphone, volume réglé automatiquement. Tu peux quitter cette page : le son continue.';
const SHOW="Branche la FM-1 en USB, puis démarre : le son passe sur l'enceinte Bluetooth ou le casque du téléphone, sinon sur ses haut-parleurs.";
function sonEnd(t){sonRun++;rst=null;away2=false;try{mirOn()}catch(e){}$('relay').classList.remove('on');$('rb').textContent='Démarrer';$('lvi').style.transform='scaleX(0)';$('rt').textContent=t||SHOW;if(!document.hidden)sound()}
async function sonStart(auto){
  if(rbusy||flashing)return;rbusy=true;const g=++sonRun;$('rt').textContent=LOOK;
  try{await son('start',{out:$('rs').value});pref('fm1-non','0');rst={getTracks:()=>[]};if(ac&&ac.state==='running')await ac.suspend();
    $('relay').classList.add('on');$('rb').textContent='Arrêter';$('rt').textContent=TOO;let told=!auto,born=Date.now();
    let pk=0,far=null,n=0;(async function m(){let s;try{s=await son('state')}catch(e){s={on:false,why:'erreur'}}if(g!==sonRun)return;
      if(s.on&&!told&&s.far!==undefined){told=true;say(s.far?"Son de la FM-1 sur l'enceinte ou le casque":'Son de la FM-1 sur le téléphone')}
      if(s.on&&s.far&&far===false&&Date.now()-born>3000&&$('rs').value==='auto'){sonStart(true);return}      /* a speaker has come: begun again, at its own pace */
      if(s.on&&s.far!==undefined&&(s.far!==far||s.far&&!(++n%20))){if(s.far!==far||s.far&&s.late)$('rt').textContent=s.far?"La FM-1 joue sur l'enceinte ou le casque. Son propre son est coupé (firmware 107 ou plus récent)."+(s.late?' Retard : environ '+s.late+' ms.':''):TOO;far=away2=s.far;quiet(far);mirOn()}
      if(!s.on){sonEnd(SONS[s.why]||"Le son s'est arrêté.");return}
      pk=Math.max(s.peak,pk*.7);$('lvi').style.transform='scaleX('+Math.max(0,Math.min(1,1+20*Math.log10(pk+1e-6)/48))+')';setTimeout(m,$('rel').hidden?700:90)})()}
  catch(e){if(e.message==='refuse')pref('fm1-non','1');sonEnd(SONS[e.message]||"Ça n'a pas marché : "+(e.message||e))}
  rbusy=false}
/* by itself each time the FM-1 is plugged in (a refused permission is not asked again and again); stopped by hand: until the next time */
function sonAuto(){if(!due||!sonOk||document.hidden||flashing||rst||was!=='connectée')return;due=false;if(pref('fm1-non')==='1')return;$('rs').value='auto';sonStart(true)}
async function sonStop(){quiet(false);away2=false;mirOn();son('stop').catch(()=>{});sonEnd()}
/* the simulator's own music goes on in the background if it was playing */
away=h=>{if(!sonOk||rst||live||grey)return false;if(!h){son('hold',{on:false}).catch(()=>{});return false}
  if(!x.sim_playing())return false;son('hold',{on:true}).catch(()=>{});return true};
son('state').then(()=>{sonOk=true;const t='Son de la FM-1 sur le téléphone';$('relay').title=t;$('relay').setAttribute('aria-label',t);$('rel').querySelector('b').textContent=t;$('rt').textContent=SHOW;
  $('rl').firstChild.data='Sortie';$('rl').hidden=false;$('rs').replaceChildren(new Option('Automatique (Bluetooth ou casque, sinon téléphone)','auto'),new Option('Haut-parleurs du téléphone','speaker'));
  $('rb').onclick=()=>{if(rst)sonStop();else sonStart()};
  $('rs').onchange=()=>{if(rst)sonStart()};sonAuto()}).catch(()=>{});
let touched=false;addEventListener('pointerdown',()=>touched=true,{capture:true,once:true});
/* the app's own pages: applied at once if nothing was touched yet, else at the next start */
async function pages(){
  const i=await call('info'),n=(await nums('apk-')).find(n=>n!==i.bad);if(!(n>i.web))return;
  const rel=await api('releases/tags/apk-'+n),f=file(rel,'www-'+i.api+'.zip');
  if(!f){if(rel.assets.some(a=>/^www-/.test(a.name)))say("Une nouvelle application est à installer depuis GitHub");return}
  if(!touched)say("Mise à jour de l'application…");
  await call('install',{url:f.url,sha256:f.sha256,version:n});
  if(touched||flashing)say('Mise à jour prête pour la prochaine ouverture');else await call('apply')}

const b=document.createElement('button');b.id='maj-b';b.title='Mettre à jour la FM-1';b.setAttribute('aria-label',b.title);
b.innerHTML='<svg viewBox="0 0 24 24"><rect x="7" y="7" width="10" height="10" rx="1.5"/><path d="M10 7V4M14 7V4M10 20v-3M14 20v-3M7 10H4M7 14H4M20 10h-3M20 14h-3"/></svg><i id="mdot" hidden></i>';$('bar').append(b);
const p=document.createElement('div');p.id='maj';p.className='pan';p.hidden=true;
p.innerHTML='<b>Mettre à jour la FM-1</b><p id="mc" role="status"></p><p id="mt"></p><label id="ml">Version<select id="ms"></select></label><div class="lv"><i id="mp"></i></div><button id="mb" disabled>Installer</button><button id="mi" class="text">Importer un fichier .fwsc</button><input id="mf" type="file" hidden>';$('rel').after(p);
const say2=t=>$('mt').textContent=t,bar=v=>$('mp').style.transform='scaleX('+Math.min(1,v)+')';
const IDLE="Enregistre ton travail avant d'installer.";
let list=[],asked=false,own=null;
async function builds(){list=(await nums('build-')).slice(0,8);
  $('ms').replaceChildren(...list.map((n,i)=>new Option('Build '+n+(i?'':' (le plus récent)'),n)));if(own)$('ms').append(new Option('Fichier : '+own.name,'f'));$('mb').disabled=!list.length;
  let had=0;try{had=+localStorage.getItem('fm1-build')||0}catch(e){}
  $('mdot').hidden=!(had&&list[0]>had);say2((had?'Dernier installé par cette application : build '+had+'. ':'')+IDLE)}
const load=()=>{say2('Je regarde les versions sur GitHub…');return builds().catch(e=>{list=[];$('ms').replaceChildren(...(own?[new Option('Fichier : '+own.name,'f')]:[]));$('mb').disabled=!own;say2('Pas de liste : '+(e instanceof TypeError?'GitHub ne répond pas, vérifie ta connexion Internet':e.message)+'. Tu peux importer un fichier, ou rouvrir ce panneau pour réessayer.')})};
const plain=()=>{asked=false;$('mb').textContent='Installer'};
b.onclick=()=>{if(flashing)return;$('cols').hidden=$('rel').hidden=true;p.hidden=!p.hidden;plain();if(!p.hidden){load();look2()}};
for(const q of['col','relay'])$(q).addEventListener('click',()=>{if(!flashing)p.hidden=true});
$('stage').addEventListener('pointerdown',()=>{if(!flashing)p.hidden=true},true);
$('ms').onchange=plain;
$('mi').onclick=()=>{if(!flashing){plain();$('mf').value='';$('mf').click()}};
$('mf').onchange=async()=>{const f=$('mf').files[0];if(!f||flashing)return;
  try{if(f.size>SIZE[1]+300000)throw new Error("ce fichier est trop gros pour être un firmware");
    const c=check(new Uint8Array(await f.arrayBuffer()));own={name:f.name.replace(/\.fwsc$/i,'').slice(0,40),...c};
    [...$('ms').options].filter(o=>o.value==='f').forEach(o=>o.remove());$('ms').append(new Option('Fichier : '+own.name,'f'));$('ms').value='f';$('mb').disabled=false;
    say2('Fichier vérifié : '+own.name+' ('+Math.round(f.size/1024)+' Ko). Enregistre ton travail avant de l\'installer.')}
  catch(e){say2('Refusé : '+(e.message||e)+'.')}};
const WHY={notfound:"FM-1 introuvable. Vérifie qu'elle est allumée et que le câble transmet les données.",model:"Cette machine n'utilise pas SLOOP : la première installation se fait avec l'installateur de SLOOP.",
  stopped:"Interrompu. Débranche et rebranche la FM-1, puis appuie encore sur Installer pour reprendre.",lost:"La FM-1 s'est déconnectée. Rebranche-la, puis appuie encore sur Installer pour reprendre.",
  noloader:"La FM-1 n'est pas revenue en mode mise à jour. Débranche et rebranche-la, puis appuie encore sur Installer : elle attend la suite.",
  noreturn:"Écrit, mais la FM-1 n'est pas revenue. Éteins-la et rallume-la.",mismatch:"Écrit, mais la FM-1 annonce un autre firmware : ",foreign:"La FM-1 est en mode mise à jour d'un autre firmware : termine-la avec son propre installateur.",badreq:"La FM-1 a demandé quelque chose d'inattendu. Rebranche-la et recommence."};
const step=(k,a)=>{if(k==='start')say2('FM-1 trouvée. Je prépare…');if(k==='verify'){say2('Étape 1 sur 2 : préparation. Ne débranche rien.');bar(a/READS)}
  if(k==='loader')say2('La FM-1 redémarre en mode mise à jour…');if(k==='write'){say2('Étape 2 sur 2 : écriture '+Math.min(99,Math.round(100*(74+a)/READS))+' %. Ne débranche rien.');bar((74+a)/READS)}
  if(k==='reboot')say2('Écrit. La FM-1 redémarre…')};
$('mb').onclick=async()=>{
  if(flashing)return;const mine=$('ms').value==='f'&&own,n=+$('ms').value;if(!mine&&!n)return;const what=mine?'fichier '+own.name:'build '+n;
  if(!asked){asked=true;$('mb').textContent=mine?'Oui, installer ce fichier':'Oui, installer le build '+n;say2("Garde le câble branché et l'application ouverte jusqu'à la fin. La FM-1 et le téléphone doivent être bien chargés.");return}
  flashing=true;plain();$('mb').disabled=$('ms').disabled=$('mi').disabled=true;eye=false;try{mirOff(true);await calm()}catch(e){mir=live=null}if(rst)sonOk?await sonStop():rstop();bar(0);
  try{
    await call('busy',{on:true});let pack=mine;
    if(!pack){say2('Téléchargement du build '+n+'…');
      const f=file(await api('releases/tags/build-'+n),'pink-sloop.fwsc');if(!f||f.size<SIZE[0]||f.size>SIZE[1])throw new Error("ce build n'a pas de firmware utilisable");
      pack=check(Uint8Array.from(atob((await call('get',{url:f.url,sha256:f.sha256})).data),c=>c.charCodeAt(0)))}
    const image=pack.image;say2('Je cherche la FM-1…');
    if(!navigator.requestMIDIAccess)throw new Error('ce téléphone ne donne pas accès au MIDI');
    const up=new Updater(await navigator.requestMIDIAccess({sysex:true}));let ota=null;
    for(let k=0;k<3&&!await up.find();k++)await new Promise(k=>setTimeout(k,700));                 /* (an answer may be late: nothing is written yet) */
    ota=await up.find(IS_OTA,true);
    if(ota){ota.link.close();if(!await up.resume(image,step))throw fail('stopped','')}else await up.install(image,pack.id,step);
    bar(1);try{mine?localStorage.removeItem('fm1-build'):localStorage.setItem('fm1-build',n)}catch(e){}$('mdot').hidden=true;say2('Terminé : le '+what+' est installé sur la FM-1.')}
  catch(e){say2(e.code&&WHY[e.code]?WHY[e.code]+(e.code==='mismatch'?e.detail:e.code==='notfound'?e.detail:''):"Ça n'a pas marché : "+(e.message||e))}
  flashing=false;was='';call('busy',{on:false}).catch(()=>{});look2();$('mb').disabled=$('ms').disabled=$('mi').disabled=false};
/* is the FM-1 there: its port appears, it answers with its name; the button lights up while it is */
let acc=null,was=null,soon=0,seeking=false,due=false,port=null;
const tell=(...a)=>{try{port.o.send([0xF0,0x7D,0x46,0x4C,78,...a,0xF7]);return true}catch(e){return false}};
function quiet(v){if(port)tell(3,v?1:0)}
/* the real FM-1 live: it sends what changes on its screen, its lights, keys and knobs (firmware/src/editor_mirror.c), from build 107 on */
const COL=[[-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1],[5,11,4,10,3,9,2,8,-1,-1,-1],[34,35,36,37,38,40,39,13,7,6,12],[23,24,25,26,27,28,29,30,31,32,33],[0,1,15,14,17,16,19,18,20,21,22]],AT={};
COL.forEach((r,j)=>r.forEach((id,p)=>{if(id>=0)AT[id]=[p,j]}));
let mir=null,old=false,blind=false,eye=false,away2=false;             /* eye: shown live, by its button; away2: it plays on a speaker of the phone's */
const eb=document.createElement('button');eb.id='eye';eb.hidden=true;
eb.innerHTML='<svg viewBox="0 0 24 24"><path d="M2 12c2.4-4.4 5.8-6.600 10-6.600s7.600 2.200 10 6.600c-2.400 4.400-5.800 6.600-10 6.600S4.400 16.400 2 12z"/><circle cx="12" cy="12" r="3.200"/><path class="no" d="M4 20 20 4"/></svg>';
document.body.append(eb);
eb.onclick=()=>{if(flashing)return;if(old){say('Mets la FM-1 à jour (firmware 107 ou plus) pour la voir en direct');return}eye=!eye;mirOn();panel()};
/* what is asked of it: 1 all, 4 its knobs alone (its MASTER is the speaker's volume then), 0 nothing */
const wish=()=>!port||flashing||was!=='connectée'?0:eye&&!document.hidden?1:away2&&!blind?4:0;
function mirOn(){
  const w=wish();if(mir?mir.w===w:!w||old)return;if(mir)mirOff(!w);if(!w||old)return;
  const d=new MirDec(),m=mir={w,d,i:port.i,last:Date.now(),asked:Date.now(),moved:0,all:0,led:[],down:[],knobs:null,vol:-1};d.want0=true;
  m.h=e=>{const v=e.data;if(mir!==m||v[0]!==0xF0||v[1]!==0x7D||v[2]!==0x46||v[3]!==0x4C)return;m.last=Date.now();
    if(v[4]!==79&&v[4]!==80)return;if(w===4&&v[4]===79){if(m.last-m.asked>1500){blind=true;mirOff(true);mirOn()}return}      /* (before build 115 it knows no 4) */
    const r=d.msg(v);
    if(d.bad&&m.last-m.asked>400){again(m);return}
    if(!r)return;if(w===1&&!live)liveOn(m);
    if(r===1){m.fresh=true;if(m.last-m.asked>1200)m.moved=m.last}else state(m,d.st)};
  m.i.addEventListener('midimessage',m.h);tell(w===1?2:4);
  m.t=setInterval(()=>{const n=Date.now();if(n-m.last>3500){if(w===1&&!live){old=true;eye=false;say('Mets la FM-1 à jour (firmware 107 ou plus) pour la voir en direct')}mirOff();look2();return}
    if(m.moved&&(n-m.moved>700||n-m.asked>30000))again(m);else tell(w)},1000)}
/* all of it once more: after a lost message, and once it is quiet (a piece in 30000 looks unchanged to it by chance) */
function again(m){m.asked=Date.now();m.moved=0;m.d.want0=true;m.d.bad=false;tell(2)}
/* what the machine had still on its way has come in: nothing for 400 ms, 5 s at most */
async function calm(){if(!port)return;let t=Date.now();const p=port.i,h=()=>t=Date.now(),end=t+5000;p.addEventListener('midimessage',h);
  while(Date.now()-t<400&&Date.now()<end)await new Promise(k=>setTimeout(k,100));p.removeEventListener('midimessage',h)}
function mirOff(bye){const m=mir;if(!m)return;mir=null;clearInterval(m.t);m.i.removeEventListener('midimessage',m.h);if(bye)tell(0);
  if(live){live=null;hits.forEach(h=>h[4].style.opacity=0);leds.forEach(l=>l.v=-1);$('dev').classList.remove('live')}panel()}
function liveOn(m){live=m.d.px;$('dev').classList.add('live');panel();say('FM-1 en direct');
  (function f(){if(mir!==m||!live)return;requestAnimationFrame(f);if(m.fresh){m.fresh=false;draw()}if(m.lit){m.lit=false;lights(i=>m.led[i]|0,m.lv)}})()}
function state(m,s){
  if(s[65]!==m.vol){m.vol=s[65];son('volume',{v:(m.vol/127)**2}).catch(()=>{});if(m.w===1)dials[-1](0,Math.round(m.vol/127*15)-8)}
  if(m.w!==1)return;
  const btn=s.slice(44,58),B=s[66]|s[67]<<7|s[68]<<14|s[69]<<21,K=s[70]|s[71]<<7|s[72]<<14|s[73]<<21;
  for(let i=0;i<41;i++){const id=i<14?btn[i]:i,[p,r]=AT[id]||[0,0],on=o=>s[o+p]>>r&1;m.led[i]=on(0)?2:on(11)?4:on(22)?on(33)?3:1:0;
    const w=(i<14?B>>id:K>>i-14)&1;if(w!==(m.down[i]|0)){m.down[i]=w;hits[i][4].style.opacity=w}}
  m.lv=s[74]===undefined?2:s[74];
  const k=s.slice(58,65);if(m.knobs)k.forEach((v,i)=>{const d=(v-m.knobs[i]+192)%128-64;if(d)dials[i](d)});m.knobs=k;
  m.lit=true}
/* the eye, there with the FM-1; without the live picture the machine is greyed and the simulator waits */
function panel(){const there=was==='connectée'||flashing,g=there&&!live;eb.hidden=!there;eb.classList.toggle('on',eye);eb.classList.toggle('wait',eye&&!live);
  const t=eye?'Couper le direct':'Voir la FM-1 en direct';eb.title=t;eb.setAttribute('aria-label',t);eb.setAttribute('aria-pressed',eye);
  if(there&&!grey&&!live)held.forEach(f=>f());
  if(g!==grey){grey=g;$('dev').classList.toggle('grey',g)}
  if(there){if(ac&&ac.state==='running')ac.suspend()}else if(ac&&ac.state==='suspended'&&!rst&&!document.hidden)sound()}
panel();
async function seek(){
  if(flashing||seeking)return;if(mir&&Date.now()-mir.last<2500){look2(4000);return}
  let id=null;seeking=true;
  if(acc)try{const d=await new Updater(acc).find();if(d){id=d.id;port={i:d.link.input,o:d.link.output};d.link.close()}else port=null}catch(e){}
  seeking=false;if(!p.hidden)look2(4000);if(flashing)return;       // asked again while the panel is open: a silent machine is not there
  const now=id?IS_OTA(id)?"en attente d'une mise à jour":/^FM-1_9\d\d$/.test(id.text)?'connectée':'connectée, sans SLOOP':'';
  b.classList.toggle('there',!!id);$('mc').classList.toggle('yes',!!id);$('mc').textContent=id?'FM-1 '+now+(old&&now==='connectée'?' (firmware 107 ou plus pour la voir en direct)':''):acc?'FM-1 non détectée : branche-la en USB, allumée':"Ce téléphone ne donne pas accès au MIDI";
  if(now!==was&&(was!==null||id))say(id?'FM-1 '+now:'FM-1 débranchée');
  if(now!==was)old=blind=eye=false;
  if(now==='connectée'){if(now!==was)due=true}else due=false;

  was=now;try{mirOn()}catch(e){mir=null}panel();sonAuto()}
function look2(ms=700){clearTimeout(soon);soon=setTimeout(seek,ms)}
(async()=>{try{acc=await navigator.requestMIDIAccess({sysex:true});acc.onstatechange=e=>{if(!e.port||e.port.connection!=='open'||e.port.state==='disconnected')look2()}}catch(e){}look2()})();
document.addEventListener('visibilitychange',()=>{mirOn();if(!document.hidden)look2(0)});
booted.then(()=>{call('ok').catch(()=>{});return pages()}).catch(()=>{});
nums('build-').then(l=>{let h=0;try{h=+localStorage.getItem('fm1-build')||0}catch(e){}$('mdot').hidden=!(h&&l[0]>h)}).catch(()=>{});
})();
