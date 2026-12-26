/* ------ in the Android app only: newer pages at each start, and the FM-1's firmware, both from the project's GitHub releases ------ */
let flashing=false;
if(APP)(()=>{
@OTA@
@PKG@
const PRODUCT='FM-1_900',SIZE=[300000,700000],READS=1253;
const call=(m,o={})=>window.Capacitor.nativePromise('Maj',m,o);
const api=async p=>{const r=await fetch('https://api.github.com/repos/Ginkyo111/pink-sloop/'+p,{headers:{Accept:'application/vnd.github+json'},cache:'no-store'});
  if(!r.ok)throw new Error(r.status===403||r.status===429?'GitHub demande de patienter une heure':'GitHub répond '+r.status);return r.json()};
const nums=async pre=>(await api('git/matching-refs/tags/'+pre)).map(q=>+q.ref.slice(10+pre.length)).filter(n=>n>0).sort((a,b)=>b-a);
const file=(rel,n)=>{const a=rel.assets.find(a=>a.name===n&&/^sha256:[0-9a-f]{64}$/.test(a.digest||''));return a&&{url:a.browser_download_url,sha256:a.digest.slice(7),size:a.size}};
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
p.innerHTML='<b>Mettre à jour la FM-1</b><p id="mt"></p><label id="ml">Version<select id="ms"></select></label><div class="lv"><i id="mp"></i></div><button id="mb" disabled>Installer</button>';$('rel').after(p);
const say2=t=>$('mt').textContent=t,bar=v=>$('mp').style.transform='scaleX('+Math.min(1,v)+')';
const IDLE="Branche la FM-1 en USB et allume-la. Enregistre ton travail avant.";
let list=[],asked=false;
async function builds(){list=(await nums('build-')).slice(0,8);
  $('ms').replaceChildren(...list.map((n,i)=>new Option('Build '+n+(i?'':' (le plus récent)'),n)));$('mb').disabled=!list.length;
  let had=0;try{had=+localStorage.getItem('fm1-build')||0}catch(e){}
  $('mdot').hidden=!(had&&list[0]>had);say2((had?'Dernier installé par cette application : build '+had+'. ':'')+IDLE)}
const load=()=>{say2('Je regarde les versions sur GitHub…');return builds().catch(e=>{$('mb').disabled=true;say2('Pas de liste : '+(e instanceof TypeError?'GitHub ne répond pas, vérifie ta connexion Internet':e.message)+'. Ferme et rouvre ce panneau pour réessayer.')})};
const plain=()=>{asked=false;$('mb').textContent='Installer'};
b.onclick=()=>{if(flashing)return;$('cols').hidden=$('rel').hidden=true;p.hidden=!p.hidden;plain();if(!p.hidden)load()};
for(const q of['col','relay'])$(q).addEventListener('click',()=>{if(!flashing)p.hidden=true});
$('stage').addEventListener('pointerdown',()=>{if(!flashing)p.hidden=true},true);
$('ms').onchange=plain;
const WHY={notfound:"FM-1 introuvable. Vérifie qu'elle est allumée et que le câble transmet les données.",model:"Cette machine n'utilise pas SLOOP : la première installation se fait avec l'installateur de SLOOP.",
  stopped:"Interrompu. Débranche et rebranche la FM-1, puis appuie encore sur Installer pour reprendre.",lost:"La FM-1 s'est déconnectée. Rebranche-la, puis appuie encore sur Installer pour reprendre.",
  noloader:"La FM-1 n'est pas revenue en mode mise à jour. Débranche et rebranche-la, puis appuie encore sur Installer : elle attend la suite.",
  noreturn:"Écrit, mais la FM-1 n'est pas revenue. Éteins-la et rallume-la.",mismatch:"Écrit, mais la FM-1 annonce un autre firmware : ",foreign:"La FM-1 est en mode mise à jour d'un autre firmware : termine-la avec son propre installateur.",badreq:"La FM-1 a demandé quelque chose d'inattendu. Rebranche-la et recommence."};
const step=(k,a)=>{if(k==='start')say2('FM-1 trouvée. Je prépare…');if(k==='verify'){say2('Étape 1 sur 2 : préparation. Ne débranche rien.');bar(a/READS)}
  if(k==='loader')say2('La FM-1 redémarre en mode mise à jour…');if(k==='write'){say2('Étape 2 sur 2 : écriture '+Math.min(99,Math.round(100*(74+a)/READS))+' %. Ne débranche rien.');bar((74+a)/READS)}
  if(k==='reboot')say2('Écrit. La FM-1 redémarre…')};
$('mb').onclick=async()=>{
  if(flashing)return;const n=+$('ms').value;if(!n)return;
  if(!asked){asked=true;$('mb').textContent='Oui, installer le build '+n;say2("Garde le câble branché et l'application ouverte jusqu'à la fin. La FM-1 et le téléphone doivent être bien chargés.");return}
  flashing=true;plain();$('mb').disabled=$('ms').disabled=true;if(rst)rstop();bar(0);
  try{
    await call('busy',{on:true});say2('Téléchargement du build '+n+'…');
    const f=file(await api('releases/tags/build-'+n),'pink-sloop.fwsc');if(!f||f.size<SIZE[0]||f.size>SIZE[1])throw new Error('ce build n\'a pas de firmware utilisable');
    const raw=Uint8Array.from(atob((await call('get',{url:f.url,sha256:f.sha256})).data),c=>c.charCodeAt(0));
    if(raw.length!==f.size||productOf(raw)!==PRODUCT)throw new Error("ce fichier n'est pas un firmware pour la FM-1");
    const image=logicalImage(raw);say2('Je cherche la FM-1…');
    if(!navigator.requestMIDIAccess)throw new Error('ce téléphone ne donne pas accès au MIDI');
    const up=new Updater(await navigator.requestMIDIAccess({sysex:true})),ota=await up.find(IS_OTA,true);
    if(ota){ota.link.close();if(!await up.resume(image,step))throw fail('stopped','')}else await up.install(image,PRODUCT,step);
    bar(1);try{localStorage.setItem('fm1-build',n)}catch(e){}$('mdot').hidden=true;say2('Terminé : le build '+n+' est installé sur la FM-1.')}
  catch(e){say2(e.code&&WHY[e.code]?WHY[e.code]+(e.code==='mismatch'?e.detail:e.code==='notfound'?e.detail:''):"Ça n'a pas marché : "+(e.message||e))}
  flashing=false;call('busy',{on:false}).catch(()=>{});$('mb').disabled=$('ms').disabled=false};
booted.then(()=>{call('ok').catch(()=>{});return pages()}).catch(()=>{});
nums('build-').then(l=>{let h=0;try{h=+localStorage.getItem('fm1-build')||0}catch(e){}$('mdot').hidden=!(h&&l[0]>h)}).catch(()=>{});
})();
