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
/* the phone's sound comes a little after the FM-1's own: by itself, unless both are wanted, the FM-1 is silent then */
const both=()=>pref('fm1-deux')==='1';let mute1=false,told1=0;
const ONE="La FM-1 joue sur le téléphone, son propre son est coupé (firmware 107 ou plus récent). Tu peux quitter cette page : le son continue.";
const volOut=()=>son('volume',{v:mute1&&mir&&mir.vol>=0?(mir.vol/127)**2:1}).catch(()=>{});
const TOO='La FM-1 joue aussi sur le téléphone, volume réglé automatiquement. Tu peux quitter cette page : le son continue.';
const SHOW="Branche la FM-1 en USB, puis démarre : le son passe sur l'enceinte Bluetooth ou le casque du téléphone, sinon sur ses haut-parleurs.";
function sonEnd(t){if(t)log1(t);sonRun++;rst=null;away2=mute1=false;late=0;setTimeout(refresh);try{mirOn()}catch(e){}$('t-fm1').classList.remove('on');$('rb').textContent='Démarrer';$('rb').classList.remove('stop');$('lvi').style.transform='scaleX(0)';$('rt').textContent=t||SHOW;if(!document.hidden)sound()}
async function sonStart(auto){
  if(rbusy||flashing)return;rbusy=true;const g=++sonRun;$('rt').textContent=LOOK;
  try{await son('start',{out:$('rs').value||'auto'});pref('fm1-non','0');rst={getTracks:()=>[]};if(ac&&ac.state==='running')await ac.suspend();
    $('t-fm1').classList.add('on');$('rb').textContent='Arrêter';$('rb').classList.add('stop');$('rt').textContent=both()?TOO:ONE;told1=null;let told=!auto,born=Date.now();
    let pk=0,far=null,n=0;(async function m(){let s;try{s=await son('state')}catch(e){s={on:false,why:'erreur'}}if(g!==sonRun)return;
      if(s.on&&!told&&s.far!==undefined){told=true;say(s.far?"Son de la FM-1 sur l'enceinte ou le casque":'Son de la FM-1 sur le téléphone')}
      if(s.on&&s.far&&far===false&&Date.now()-born>3000&&$('rs').value==='auto'){sonStart(true);return}      /* a speaker has come: begun again, at its own pace */
      if(s.on&&s.far!==undefined&&(s.far!==far||told1!==both()||!(++n%20))){told1=both();mute1=s.far||!both();late=s.late?s.late+(s.cap||0):0;$('rt').textContent=(s.far?"La FM-1 joue sur l'enceinte ou le casque. Son propre son est coupé (firmware 107 ou plus récent).":mute1?ONE:TOO)+(late?' Retard : environ '+late+' ms.':'');far=away2=s.far;quiet(mute1);mirOn();volOut();refresh()}
      if(s.rec!==undefined){if(!recOk){recOk=true;refresh()}taped(s.rec)}
      if(!s.on){sonEnd(SONS[s.why]||"Le son s'est arrêté.");return}
      pk=Math.max(s.peak,pk*.7);$('lvi').style.transform='scaleX('+Math.max(0,Math.min(1,1+20*Math.log10(pk+1e-6)/48))+')';setTimeout(m,document.hidden?4000:$('rel').hidden?900:120)})()}
  catch(e){if(e.message==='refuse')pref('fm1-non','1');sonEnd(SONS[e.message]||"Ça n'a pas marché : "+(e.message||e))}
  rbusy=false}
/* by itself each time the FM-1 is plugged in (a refused permission is not asked again and again); stopped by hand: until the next time */
function sonAuto(){if(!due||!sonOk||document.hidden||flashing||rst||was!=='connectée')return;due=false;if(pref('fm1-non')==='1'||!wantSon())return;$('rs').value='auto';sonStart(true)}
async function sonStop(){sonRun++;await son('stop').catch(()=>{});quiet(false);away2=mute1=false;mirOn();sonEnd()}      /* (the phone silent first, then the FM-1's own output: never both) */
/* the studio's samples: the phone's own microphone, the FM-1 left plugged in (Android would give its USB input). Its relay to the speaker goes on; where the phone cannot do both,
   it waits and starts again by itself. undefined: an older application, the page asks for the microphone as before */
micApp=async(tick,here)=>{const relay=!!rst;let paused=false;const again=async()=>{if(!relay)return;await nap(300);if(paused||!rst)await sonStart(true)};
  const on=()=>son('micStart');try{await on()}catch(e){const w=String(e.message||e);if(w!=='refuse'&&w!=='pris'&&w!=='arret')return;if(w!=='pris'||!relay)throw e;
    paused=true;await sonStop();try{await nap(400);await on()}catch(e){await again();throw e}}
  if(!here()){await son('micStop').catch(()=>{});again();return null}
  return new Promise((ok,no)=>{let over=false;const end=async keep=>{if(over)return;over=true;clearInterval(t);mic=null;try{const r=await son('micStop',{keep});if(!keep||!r.pcm)return ok(null);const b=unb64(r.pcm),d=new DataView(b.buffer),n=b.length>>1,a=new AudioBuffer({length:Math.max(1,n),sampleRate:r.rate}),c=a.getChannelData(0);for(let i=0;i<n;i++)c[i]=d.getInt16(2*i,true)/32768;ok(await mono(a))}catch(e){no(e)}finally{again()}};
    const t=setInterval(async()=>{try{const q=await son('micState');if(over)return;tick(q.s||0,q.p||0);if(!q.on)end(true)}catch(e){}},90);mic={stop:()=>end(false),done:()=>end(true)}})};
/* the recorder: what the FM-1 plays, as it comes, in a WAV of the phone's Music */
let taping=false;
function taped(s){const on=s>=0;if(on===taping&&!on)return;taping=on;$('rec-b').textContent=on?'Arrêter ('+Math.floor(s/60)+':'+String(s%60).padStart(2,'0')+')':'Enregistrer';$('rec-b').classList.toggle('bad',on);$('t-lib').lastElementChild.hidden=!on;$('t-lib').lastElementChild.style.setProperty('--c','var(--bad)')}
$('rec-b').onclick=async()=>{const on=!taping;if(on&&!rst){await sonStart();if(!rst){$('rec-t').textContent=$('rt').textContent;return}await new Promise(k=>setTimeout(k,600))}if(on)$('rec-t').textContent='Enregistrement en cours. Tu peux quitter cette page.';son('record',{on}).then(()=>taped(on?0:-1)).catch(e=>$('rec-t').textContent=e.message==='place'?'Le téléphone manque de place.':"Ça n'a pas marché : lance d'abord le son.")};
function tape(m){if(!m||!m.name&&!m.error)return;taped(-1);const t=m.error?"L'enregistrement n'a pas pu être gardé ("+m.error+').':'Gardé : '+m.name+' ('+Math.floor(m.seconds/60)+' min '+m.seconds%60+' s), dans '+m.where+'.';$('rec-t').textContent=t;say(m.error?t:'Enregistrement gardé dans '+m.where);takeRows()}
/* the simulator's own music goes on in the background if it was playing */
away=h=>{if(!sonOk||rst&&!solo||live||grey)return false;if(!h){son('hold',{on:false}).catch(()=>{});return false}
  if(!x.sim_playing())return false;son('hold',{on:true}).catch(()=>{});return true};
const wordsOut=()=>son('words',{relay:tr('La FM-1 joue sur le téléphone'),sim:tr('Le simulateur joue'),stop:tr('Arrêter'),channel:tr('Son en arrière-plan')}).catch(()=>{});
son('state').then(()=>{sonOk=true;wordsOut();try{window.Capacitor.nativeCallback('Son','addListener',{eventName:'tape'},tape)}catch(e){}refresh();$('rt').textContent=SHOW;
  $('rl').firstChild.data='Sortie';$('rl').hidden=false;$('rs').replaceChildren(new Option('Automatique (Bluetooth ou casque)','auto'),new Option('Haut-parleurs du téléphone','speaker'));
  $('rb').onclick=()=>{if(rst)sonStop();else sonStart()};
  $('rs').onchange=()=>{if(rst)sonStart()};sonAuto()}).catch(e=>log1('son : '+(e&&e.message||e)));
let touched=false;addEventListener('pointerdown',()=>touched=true,{capture:true,once:true});
/* the app's own pages: applied at once if nothing was touched yet, else at the next start; (asked): by hand, from the settings */
let ready=false;
async function pages(asked){
  const i=await call('info'),name='Version '+i.web,out=t=>$('ap-t').textContent=name+'. '+t;out('');if(asked)out('Je regarde…');
  const n=(await nums('apk-')).find(n=>n!==i.bad);if(!(n>i.web)){out(tel0?'À jour.':OLDAPK);return}
  const rel=await api('releases/tags/apk-'+n),f=file(rel,'www-'+i.api+'.zip');
  if(!f){if(rel.assets.some(a=>/^www-/.test(a.name)))out('Une nouvelle application est à télécharger sur la page GitHub du projet.');else out('À jour.');return}
  if(!touched)say("Mise à jour de l'application…");
  await call('install',{url:f.url,sha256:f.sha256,version:n});
  if(touched||flashing){ready=true;out('La version '+n+" est prête : elle s'ouvrira au prochain démarrage.");$('ap-b').textContent='Ouvrir la version '+n;dot('reg','var(--pink)')}else await call('apply')}
$('ap-b').onclick=()=>{if(ready){if(!flashing)call('apply');return}$('ap-b').disabled=true;pages(true).catch(e=>$('ap-t').textContent='Pas de réponse de GitHub : '+(e.message||e)).then(()=>$('ap-b').disabled=false)};

/* ------ the phone itself (TelPlugin; an older app does without) ------ */
const tel=(m,o={})=>window.Capacitor.nativePromise('Tel',m,o),OLDAPK="Installe la dernière application depuis GitHub pour l'aide OTG, les sauvegardes et l'enregistrement.";
let T=null,tel0=false,build=0,bat=127,newest=0,no='';           /* T: the phone's state; build, bat: what the FM-1 tells; no: warnings sent away */
const dot=(k,c)=>{const u=$('t-'+k).lastElementChild;u.hidden=!c;if(c)u.style.setProperty('--c',c)};
const known=()=>build||+pref('fm1-build')||0,isOn=()=>was==='connectée',isLoader=()=>/attente/.test(was||'');
const put=(e,t)=>{if(e.said!==t){e.said=t;e.textContent=t}};
async function phone(){try{T=await tel('state');tel0=true;ecoSet();if(T.corner>=0&&T.corner!==phone.c){phone.c=T.corner;corner(T.corner?Math.min(30,Math.ceil(T.corner*.3)+3):12)}}catch(e){}refresh()}
let phoneN=0;setInterval(()=>{phoneN++;if(document.hidden||!tel0||flashing)return;const near=page==='maj'||!isOn()&&(page==='fm1'||performance.now()-woke<60000);if(near||!(phoneN%(isOn()?24:4)))phone()},2500);
ecoOf=()=>!T?null:T.saver?"économiseur du téléphone":T.battery>=0&&T.battery<=30&&!T.charging?'batterie à '+T.battery+' %':null;
/* the screen stays on while something is being done; else the phone puts it out at its own time, and the sound goes on */
let stay1=null,acted=0;const stay=()=>{if(!T||!(T.v>=3))return;const n=performance.now(),q=n-woke,play=x&&!live&&!grey&&x.sim_playing(),w=flashing||trying||!!mic||(eco?q<30000&&(play||live||!!S):play&&q<600000||live&&Math.min(q,n-acted)<300000||q<120000&&(!!S||les>=0));if(w!==stay1){stay1=w;tel('power',{stay:w}).catch(()=>{})}};setInterval(stay,4000);
const turn1=()=>{const m=pref('fm1-sens')||'auto';if(T&&T.v>=3)tel('power',{turn:m}).catch(()=>{})};
async function otg(){if(!tel0)return say('Dans les réglages du téléphone, cherche « OTG »');
  if(!T||!T.page){say('Dans les réglages, cherche « OTG », puis active « Connexion OTG »');await new Promise(k=>setTimeout(k,1900))}
  tel('open',{what:'otg'}).catch(()=>say('Ouvre les réglages du téléphone et cherche « OTG »'))}
$('otg-b').onclick=otg;
$('bt-b').onclick=()=>tel('open',{what:'bluetooth'}).catch(()=>{});
/* a line of what is to do: its state (ok, warn, bad or '' to do), its words */
function line(li,k,t,d){const c=k||'todo';if(li.className!==c)li.className=c;const [m,x]=li.children;put(m,k==='ok'?'✓':k==='bad'?'!':k==='warn'?'?':li.dataset.n||'');put(x.children[0],t);put(x.children[1],d||'')}
['st-otg','st-usb','st-midi'].forEach((i,n)=>$(i).dataset.n=n+1);
/* all that tells of the FM-1 and the phone, from what is known now */
function refresh(){
  const on=isOn(),ld=isLoader(),u=T?T.usb.length:0,n=known(),bt=bat<=100?bat+' %':'';
  dot('fm1',on?'var(--ok)':was||T&&T.otg===0?'var(--warn)':'');
  const fs=$('fs');fs.className='card big'+(on?' ok':was?' warn':'');
  put($('mc'),on?'FM-1 connectée':ld?'FM-1 à terminer':was?'FM-1 connectée, sans SLOOP':acc===false?'MIDI indisponible':'FM-1 non connectée');
  put($('fd'),on?[n?'Build '+n:'',bt&&'batterie '+bt].filter(Boolean).join(', ')||'Prête':ld?'Sa mise à jour attend la suite : ouvre Firmware.':was?'Installe SLOOP une première fois avec son propre installateur.':acc===false?'Ce téléphone ne donne pas accès au MIDI.':'Ces étapes se cochent toutes seules.');
  $('f-on').hidden=!on;$('f-off').hidden=!!was;sw('w-live',eye);sw('w-son',!!rst);$('w-son').hidden=!sonOk;whoSay();
  /* the steps */
  const o=T?T.otg:-1,sure=o===1||u>0||T&&T.host&&!T.maker&&o<0;
  line($('st-otg'),T&&!T.host?'bad':o===0&&!u?'bad':sure?'ok':T?'warn':'',T&&!T.host?'USB non accepté':o===0&&!u?"L'OTG est désactivé":sure?'OTG prêt':"Active l'OTG",
    T&&!T.host?"Ce téléphone n'accepte pas les appareils USB.":o===0&&!u?'Sans lui, le téléphone ne voit pas la FM-1.':sure?'':"C'est le réglage qui laisse le téléphone voir un appareil USB.");
  $('otg-b').hidden=!!(T&&!T.host);
  line($('st-usb'),u?'ok':'',u?'Câble branché':'Branche le câble',u?'Vu : '+T.usb.join(', ').slice(0,60):'Un câble USB-C qui transmet les données, du téléphone à la FM-1.');
  line($('st-midi'),u&&!was&&seenUsb>2?'warn':'',u&&!was&&seenUsb>2?'La FM-1 ne répond pas':'Allume la FM-1',u&&!was&&seenUsb>2?'Éteins-la, rallume-la, puis rebranche le câble.':'Elle se connecte en quelques secondes.');
  /* always in sight */
  const c=$('c-fm');c.className='chip'+(on?' ok':was?' warn':'');put(c.lastElementChild,on?n?'Build '+n:'FM-1':ld?'À terminer':was?'Sans SLOOP':'Non branchée');c.setAttribute('aria-label',$('mc').said);
  const cb=$('c-bat');cb.hidden=!on||!bt;cb.className='chip'+(bat<20?' low':'');put(cb.lastElementChild,bt);$('batf').setAttribute('d','M6 12.500h'+Math.max(1,bat/10));if(bt)cb.setAttribute('aria-label','Batterie de la FM-1 : '+bt);
  const cs=$('c-son');cs.hidden=!rst;put(cs.lastElementChild,(away2?'Enceinte':'Téléphone')+(away2&&late?' '+late+' ms':''));
  /* the one thing to say first */
  const al=$('alert'),A=flashing||page||Z.k>1.02?null:!was&&T&&T.host&&T.otg===0&&!u?['','OTG désactivé : sans lui, la FM-1 ne peut pas se connecter.','Activer',otg,'otg0']:
    !was&&T&&T.host&&T.otg<0&&T.maker&&!u&&pref('fm1-vue')!=='1'?['warn',"Vérifie que l'OTG est activé : il est indispensable pour connecter la FM-1.",'Ouvrir',otg,'otg1']:
    ld?['warn','La mise à jour de la FM-1 n\'est pas finie.','Terminer',()=>show('maj'),'ld']:
    on&&newest&&n&&newest>n?['new','Build '+newest+' disponible, tu as le '+n+'.','Voir',()=>show('maj'),'b'+newest]:null;
  const a=A&&!no.includes(' '+A[4]+' ')&&!(A[4][0]==='b'&&pref('fm1-lu')===A[4])?A:null;
  if(al.hidden===!!a){al.hidden=!a;document.documentElement.classList.toggle('al',!!a);fit()}
  if(a){al.className='app '+a[0];put(al.firstElementChild,a[1]);put($('al-b'),a[2]);$('al-b').onclick=a[3];$('al-x').onclick=()=>{no+=' '+a[4]+' ';if(a[4][0]==='b')pref('fm1-lu',a[4]);refresh()}}
  const fw=newest&&n&&newest>n||ld;if(fw)dot('fm1','var(--pink)');$('fw-o').hidden=!fw;document.querySelectorAll('[data-p=maj]').forEach(b=>b.classList.toggle('new',!!fw));put($('fw-o'),ld?'Firmware : installation à terminer':fw?'Firmware : build '+newest+' disponible':n?'Firmware : build '+n:'Firmware');
  $('go').hidden=!grey||flashing;$('s-more').hidden=!sonOk;$('bt-b').hidden=!tel0;$('rec-z').hidden=!sonOk||!recOk;$('rec-n').hidden=!$('rec-z').hidden;$('rec-b').disabled=!rst&&!on;if(!taping)put($('rec-t'),on?"Garde ce que joue la FM-1 dans un fichier audio (WAV), sur le téléphone.":"Branche la FM-1 pour l'enregistrer.");
  if(page==='maj')checks()}
let seenUsb=0,late=0,recOk=false;
setInterval(()=>{seenUsb=T&&T.usb.length&&!was?seenUsb+1:0},2500);
$('c-fm').onclick=$('c-bat').onclick=()=>show('fm1');$('c-son').onclick=()=>show('son');
seen.fm1=()=>{phone();look2(0)};seen.son=refresh;seen.prises=()=>{refresh();takeRows()};$('te-o').onclick=()=>show('test');$('fw-o').onclick=()=>show('maj');
$('f-look').onclick=()=>{say('Je cherche la FM-1…');phone();look2(0)};
$('w-live').onclick=()=>eb.onclick();$('go').onclick=()=>{if(!eye)eb.onclick()};
$('w-son').onclick=()=>{if(rst)sonStop();else sonStart()};
/* who is heard: the FM-1 alone (nothing on the phone, not even by itself once plugged in), the phone, both */
const whoNow=()=>!rst&&(pref('fm1-non')==='1')?0:both()?2:1;let whoWas=-1;
$('dx').replaceWith(Object.assign(seg(['FM-1 seule','Téléphone seul','Les deux'],whoNow(),i=>{if(!i){pref('fm1-non','1');if(rst)sonStop();return}pref('fm1-deux',i===2?'1':'0');pref('fm1-non','0');if(!rst&&was==='connectée')sonStart()}),{id:'dx'}));
const whoSay=()=>{const n=whoNow();if(n===whoWas)return;whoWas=n;[...$('dx').children].forEach((b,k)=>{b.classList.toggle('on',k===n);b.setAttribute('aria-pressed',k===n)})};
{const V=['auto','portrait','paysage'];$('or-s').replaceWith(Object.assign(seg(['Auto','Portrait','Paysage'],Math.max(0,V.indexOf(pref('fm1-sens'))),i=>{pref('fm1-sens',V[i]);if(T&&T.v>=3)turn1();else say(OLDAPK)}),{id:'or-s'}))}setTimeout(turn1,1500);
const opt=(id,k,d)=>{const on=()=>(pref(k)||d)==='1';sw(id,on());$(id).onclick=()=>{pref(k,on()?'0':'1');sw(id,on())};return on};
const wantSon=opt('w-as','fm1-auto','1'),wantLive=opt('w-ad','fm1-direct','0');

/* ------ the FM-1 answers to a command of the editor's protocol (web/EDITOR_PROTOCOL.md) ------ */
/* the FM-1 takes nothing in its memory while it plays: the music is stopped first, whoever writes (36 an object, at its start and at its end; 11 a sample; 13 its end; 19, 21, 22 a sound; 69 an FM one) */
let quiet9=null;
let no77=0;const pause9=(why="Musique de la FM-1 mise en pause pour l'envoi")=>quiet9||(Date.now()<no77?Promise.resolve():quiet9=(async()=>{try{for(let k=0;k<12;k++){const r=await ask0(77,[0],r=>r[0]===0,700,2);if(!liveOf(r).on)break;if(!k)say(why);if(k%4===0)await ask0(77,[1,0],r=>r[0]===1,700,1).catch(()=>{});await nap(120)}}catch(e){no77=Date.now()+6e4}quiet9=null})());
async function ask(cmd,a,same,ms,tries){if(writes(cmd,a))await pause9();return ask0(cmd,a,same,ms,tries)}
function ask0(cmd,a,same=()=>true,ms=1500,tries=3){return new Promise((ok,no)=>{
  const p=port;if(!p)return no(new Error('la FM-1 est débranchée'));let t=0;
  const end=(f,v)=>{clearTimeout(t);p.i.removeEventListener('midimessage',h);f(v)},
    h=e=>{const v=e.data;if(v[0]===0xF0&&v[1]===0x7D&&v[2]===0x46&&v[3]===0x4C&&v[4]===cmd){const r=v.slice(5,-1);if(same(r))end(ok,r)}},
    go=()=>{if(!tries--)return end(no,new Error('la FM-1 ne répond pas'));try{p.o.send([0xF0,0x7D,0x46,0x4C,cmd,...a,0xF7])}catch(e){return end(no,new Error('la FM-1 est débranchée'))}t=setTimeout(go,ms)};
  p.i.addEventListener('midimessage',h);go()})}
const e35=v=>[0,1,2,3,4].map(k=>Math.floor(v/2**(7*k))&127),d35=(r,i)=>{let v=0;for(let k=0;k<5;k++)v+=r[i+k]*2**(7*k);return v>>>0};
const p7=b=>{const o=[];for(let i=0;i<b.length;i+=7){let m=0;for(let j=0;j<7&&i+j<b.length;j++)m|=(b[i+j]>>7)<<j;o.push(m);for(let j=0;j<7&&i+j<b.length;j++)o.push(b[i+j]&127)}return o};
const u7=a=>{const o=[];for(let i=0;i<a.length;i+=8)for(let j=0;j<7&&i+1+j<a.length;j++)o.push(a[i+1+j]|(a[i]>>j&1)<<7);return Uint8Array.from(o)};
const C32=(()=>{const t=new Uint32Array(256);for(let n=0;n<256;n++){let c=n;for(let k=0;k<8;k++)c=c&1?0xEDB88320^c>>>1:c>>>1;t[n]=c>>>0}return t})(),crc32=b=>{let c=0xFFFFFFFF;for(const v of b)c=C32[(c^v)&255]^c>>>8;return(c^0xFFFFFFFF)>>>0};
const b64=d=>{let s='';for(let i=0;i<d.length;i+=8192)s+=String.fromCharCode(...d.subarray(i,i+8192));return btoa(s)};

/* ------ the backups: the same files as SLOOP's own editor ------ */
const ORDER=[6,7,8,9,10,11,12,13,15,16,14,2,3,4,5,0,1],SMPS=[32,33,34,35];
async function capture(bar){
  const L=await ask(34,[],undefined,5000,1);if(L[0])throw new Error('la FM-1 refuse (code '+L[0]+')');
  const it=[];for(let i=0,k=2;i<L[1];i++,k+=11)it.push({id:L[k],len:d35(L,k+1),crc:d35(L,k+6)});
  const all=it.reduce((s,o)=>s+o.len,0)||1,objects=[];let done=0;
  for(const o of it){const d=new Uint8Array(o.len);
    for(let f=0;f<o.len;f+=256){const n=Math.min(256,o.len-f),w=e35(f),g=await ask(35,[o.id,...w,n&127,n>>7],r=>r[0]===o.id&&w.every((v,k)=>r[2+k]===v));
      if(g[1])throw new Error('lecture interrompue, recommence');const b=u7(g.subarray(9));if(b.length!==n)throw new Error('lecture incomplète, recommence');d.set(b,f);done+=n;bar(done/all)}
    if(crc32(d)!==o.crc)throw new Error('les morceaux ont changé pendant la copie, arrête la musique et recommence');objects.push({id:o.id,len:o.len,crc:o.crc,data:b64(d)})}
  return{format:'sloop-backup',version:1,firmware:'PINK SLOOP 2.8.5',build:known(),date:new Date().toISOString(),objects}}
/* a file, checked whole before anything is written */
function opened(text){let f;try{f=JSON.parse(text)}catch(e){}if(!f||f.format!=='sloop-backup'||!(f.version>=1)||!Array.isArray(f.objects))throw new Error("ce fichier n'est pas une sauvegarde de FM-1");
  const m=new Map();for(const o of f.objects){let d;try{d=Uint8Array.from(atob(o.data||''),c=>c.charCodeAt(0))}catch(e){d=[]}
    if(![...ORDER,...SMPS].includes(o.id)||d.length!==o.len||crc32(d)!==o.crc>>>0)throw new Error('cette sauvegarde est abîmée');m.set(o.id,d)}
  if(!m.has(0)||!m.has(1))throw new Error('cette sauvegarde est incomplète');return{f,m}}
async function restore({f,m},bar){
  const I=await ask(1,[],undefined,1000);let z=I.indexOf(0);const dev=I[z+2]>=71?6:I[z+2]>=61?5:4;
  for(const k of[0,2,3,4,5]){const d=m.get(k);if(d&&d.length>3&&d[1]===0x4E&&d[2]===0x55&&d[3]===0x46&&d[0]-48>dev)throw new Error('cette sauvegarde vient d\'un firmware plus récent, mets la FM-1 à jour')}
  const v=/(\d+)\.(\d+)(?:\.(\d+))?/.exec(f.firmware||'');if(!m.has(10)&&v&&(v[1]*1e4+v[2]*100+(+v[3]||0)>=20501)){const d=new Uint8Array(40);d.set([1,2,3,10,2],32);m.set(10,d)}
  const all=[...m.values()].reduce((s,d)=>s+d.length,0)||1;let done=0;const bad=(r,i)=>{if(r)throw new Error(r===3?'arrête la musique sur la FM-1, puis recommence':'écriture refusée (objet '+i+', code '+r+'), recommence')};
  for(const id of ORDER){const d=m.get(id);if(!d)continue;const same=op=>r=>r[0]===op&&r[1]===id;
    let r=(await ask(36,[0,id,...e35(d.length),...e35(crc32(d))],same(0),1500,2))[2];if((r===1||r===5)&&id>7&&id<14)continue;bad(r,id);
    for(let o=0;o<d.length;o+=256){bad((await ask(36,[1,id,...e35(o),...p7(d.subarray(o,o+256))],same(1),1500,2))[2],id);done+=Math.min(256,d.length-o);bar(done/all)}
    bad((await ask(36,[2,id],same(2),5000,1))[2],id)}
  for(const id of SMPS){const d=m.get(id),k=id-32,same=r=>r[0]===k;if(!d)continue;
    if(!d.length){bad((await ask(14,[k],same,2500,1))[1],id);continue}
    bad((await ask(11,[k],same,1000,1))[1],id);
    for(let o=512;o<d.length;o+=256){const w=[o&127,o>>7&127,o>>14&127];bad((await ask(12,[k,...w,...p7(d.subarray(o,o+256))],r=>r[0]===k&&w.every((v,j)=>r[1+j]===v),1000,2))[4],id);done+=256;bar(Math.min(1,done/all))}
    bad((await ask(13,[k,...p7(d.subarray(0,480))],same,2500,1))[1],id)}}
/* the live picture and the search rest while something long is done with the FM-1 */
async function hush(f){flashing=true;refresh();call('busy',{on:true}).catch(()=>{});
  try{try{mirOff(true);await calm()}catch(e){mir=live=null}return await f()}
  finally{flashing=false;call('busy',{on:false}).catch(()=>{});try{mirOn()}catch(e){mir=null}panel();look2()}}
const stamp=()=>{const d=new Date(),q=n=>String(n).padStart(2,'0');return d.getFullYear()+'-'+q(d.getMonth()+1)+'-'+q(d.getDate())+' '+q(d.getHours())+'h'+q(d.getMinutes())+'m'+q(d.getSeconds())};
async function keep1(bar,why=''){const t=JSON.stringify(await capture(bar)),name='FM-1 '+stamp()+why+'.json',r=await tel('save',{name,data:t,quiet:/auto/.test(why),keep:named()+'\n'+name});
  if((await tel('read',{name})).data!==t)throw new Error("le fichier n'a pas pu être relu");pref('fm1-save',Date.now());return r.shared}
const svBar=v=>{$('sv-l').hidden=v===null;$('sv-p').style.transform='scaleX('+(v||0)+')'},svSay=t=>$('sv-t').textContent=t;
let sure=null;                                         /* the backup touched once: a second touch restores it */
function again2(q,get){if(flashing)return;if(!isOn())return svSay("Branche d'abord la FM-1.");
  if(sure!==q){if(sure&&sure.isConnected)sure.textContent='Restaurer';sure=q;q.textContent='Confirmer';svSay('Tout ce qui est dans la FM-1 sera remplacé. Une copie en est faite juste avant.');return}
  sure=null;putBack(get)}
async function putBack(get){$('sv-b').disabled=$('sv-i').disabled=true;
  try{const s=opened(await get());await hush(async()=>{await pause9();svSay('Copie de ce qui est dans la FM-1…');await keep1(svBar,' avant');svSay('Restauration, ne débranche rien…');svBar(0);await restore(s,svBar)});svSay('Restauré : tes morceaux sont de retour sur la FM-1.')}
  catch(e){svSay("Ça n'a pas marché : "+(e.message||e)+'.')}
  svBar(null);seen.sauve(true)}
$('sv-b').onclick=async()=>{if(flashing)return;$('sv-b').disabled=$('sv-i').disabled=true;svSay('Copie en cours, ne débranche rien…');
  try{const s=await hush(()=>keep1(svBar));svSay('Sauvegardé dans l\'application'+(s?', et dans Téléchargements/Pink Sloop':'')+'.')}catch(e){svSay("Ça n'a pas marché : "+(e.message||e)+'.')}
  svBar(null);seen.sauve(true)};
$('sv-i').onclick=()=>{if(!flashing){$('sv-f').value='';$('sv-f').click()}};
$('sv-f').onchange=()=>{const f=$('sv-f').files[0];if(f&&!flashing)import1(f)};
seen.sauve=quiet=>{if(quiet!==true){svSay(!tel0?OLDAPK:isOn()?'':"Branche la FM-1 pour sauvegarder ou restaurer.")}
  $('sv-b').disabled=!tel0||!isOn()||flashing;$('sv-i').disabled=!tel0||flashing;rows().catch(()=>{})};

/* ------ the firmware ------ */
const p=$('maj'),say2=t=>$('mt').textContent=t,bar=v=>{$('ml2').hidden=v===null;$('mp').style.transform='scaleX('+Math.min(1,v||0)+')'};
let list=[],asked=null,own=null,net='',saved=0;const news={};
const ago=t=>{const m=Math.round((Date.now()-t)/6e4);return m<2?"à l'instant":m<60?'il y a '+m+' min':m<1440?'il y a '+Math.round(m/60)+' h':'il y a '+Math.round(m/1440)+' j'};
/* what a release says it brings: its lines "- ..." */
const brings=async t=>{const all=(news[t]=news[t]||((await api('releases/tags/'+t)).body||'').split('\n---')[0].split(/\r?\n/)),w=l=>all.filter(q=>q.startsWith(l+'- ')).map(q=>q.slice(l.length+2).trim()).slice(0,8),a=w(lang+' ');return a.length?a:lang==='fr'?w(''):w('en ').length?w('en '):w('')};
spoken=()=>{refresh();wordsOut();(seen[page]||(()=>{}))()};
async function builds(){list=(await nums('build-')).slice(0,8);newest=list[0]||0;const v=$('ms').value;
  $('ms').replaceChildren(...list.map((n,i)=>new Option('Build '+n+(i?'':' (le plus récent)'),n)),...(own?[new Option('Fichier : '+own.name,'f')]:[]));if(v&&[...$('ms').options].some(o=>o.value===v))$('ms').value=v}
async function load(){net='Je regarde les versions…';checks();
  try{await builds();net=''}catch(e){net=e instanceof TypeError?'GitHub ne répond pas : vérifie ta connexion Internet.':e.message}refresh();head()}
/* what is chosen, and what is new in it */
async function head(){const f=$('ms').value==='f',n=+$('ms').value,k=known();
  put($('mh'),f&&own?'Fichier '+own.name:!n?'Pas de liste des versions':n===k?'Build '+n+', déjà sur ta FM-1':n===newest?'Build '+n+' disponible'+(k?', tu as le '+k:''):'Build '+n+(n<k?', plus ancien que le tien':''));
  const u=$('mn');let l=[];u.hidden=true;if(!f&&n)try{l=await brings('build-'+n)}catch(e){}if(String(n)===$('ms').value&&l.length){u.replaceChildren(...l.map(t=>{const i=document.createElement('li');i.textContent=t;return i}));u.hidden=false}}
/* what makes an installation safe: anything red keeps the button shut */
function checks(){
  if(flashing)return;const f=$('ms').value==='f'&&own,ld=isLoader(),on=isOn(),L=[];
  saved=+pref('fm1-save')||0;const fresh=Date.now()-saved<6e5;
  L.push(on||ld?['ok',ld?'FM-1 prête à reprendre':'FM-1 connectée, le câble répond']:['bad',was?'Cette FM-1 n\'a pas SLOOP':'FM-1 non connectée']);
  L.push(f?['ok','Fichier vérifié']:list.length?['ok','Internet']:['bad',net||'Pas de version choisie']);
  if(T&&T.battery>=0)L.push([T.battery>=30||T.charging&&T.battery>=15?'ok':T.battery>=15?'warn':'bad','Téléphone à '+T.battery+' %'+(T.battery<15&&!T.charging?' : charge-le d\'abord':'')]);
  if(on&&bat<=100)L.push([bat>=25?'ok':bat>=10?'warn':'bad','FM-1 à '+bat+' %'+(bat<10?' : charge-la d\'abord':'')]);
  if(on&&tel0)L.push(saved&&Date.now()-saved<864e5?['ok','Morceaux sauvegardés '+ago(saved)]:['warn',saved?'Dernière sauvegarde '+ago(saved):'Morceaux jamais sauvegardés']);
  const u=$('mk');while(u.children.length<L.length){const i=document.createElement('li');i.innerHTML='<span class="m"></span><div><strong></strong><small></small></div>';u.append(i)}while(u.children.length>L.length)u.lastChild.remove();
  L.forEach((l,i)=>line(u.children[i],...l));
  const stop=L.some(l=>l[0]==='bad'),save=on&&tel0&&!fresh,what=f?'ce fichier':'le build '+$('ms').value;
  const m=$('mb'),z=$('mz');m.disabled=stop;z.hidden=stop||!save||!!asked;
  put(m,asked?'Oui, commencer':ld?'Reprendre l\'installation':stop?'Installer':save?'Sauvegarder, puis installer '+what:'Installer '+what)}
seen.maj=()=>{asked=null;bar(null);say2('');if(newest)pref('fm1-lu','b'+newest);phone();look2(0);load()};
$('ms').onchange=()=>{asked=null;say2('');checks();head()};
$('mi').onclick=()=>{if(!flashing){asked=null;$('mf').value='';$('mf').click()}};
$('mf').onchange=async()=>{const f=$('mf').files[0];if(!f||flashing)return;
  try{if(f.size>SIZE[1]+300000)throw new Error("ce fichier est trop gros pour être un firmware");
    const c=check(new Uint8Array(await f.arrayBuffer()));own={name:f.name.replace(/\.fwsc$/i,'').slice(0,40),...c};
    [...$('ms').options].filter(o=>o.value==='f').forEach(o=>o.remove());$('ms').append(new Option('Fichier : '+own.name,'f'));$('ms').value='f';checks();head();
    say2('Fichier vérifié : '+own.name+' ('+Math.round(f.size/1024)+' Ko).')}
  catch(e){say2('Refusé : '+(e.message||e)+'.')}};
const WHY={notfound:"FM-1 introuvable. Vérifie qu'elle est allumée et que le câble transmet les données.",model:"Cette machine n'utilise pas SLOOP : la première installation se fait avec l'installateur de SLOOP.",
  stopped:"Interrompu. Débranche et rebranche la FM-1, puis appuie encore sur Installer pour reprendre.",lost:"La FM-1 s'est déconnectée. Rebranche-la, puis appuie encore sur Installer pour reprendre.",
  noloader:"La FM-1 n'est pas revenue en mode mise à jour. Débranche et rebranche-la, puis appuie encore sur Installer : elle attend la suite.",
  noreturn:"Écrit, mais la FM-1 n'est pas revenue. Éteins-la et rallume-la.",mismatch:"Écrit, mais la FM-1 annonce un autre firmware : ",foreign:"La FM-1 est en mode mise à jour d'un autre firmware : termine-la avec son propre installateur.",badreq:"La FM-1 a demandé quelque chose d'inattendu. Rebranche-la et recommence."};
const step=(k,a)=>{if(k!=='write'&&k!=='verify')log1('install '+k);if(k==='start')say2('FM-1 trouvée. Je prépare…');if(k==='verify'){say2('Étape 1 sur 2 : préparation. Ne débranche rien.');bar(a/READS)}
  if(k==='loader')say2('La FM-1 redémarre en mode mise à jour…');if(k==='write'){say2('Étape 2 sur 2 : écriture '+Math.min(99,Math.round(100*(74+a)/READS))+' %. Ne débranche rien.');bar((74+a)/READS)}
  if(k==='reboot')say2('Écrit. La FM-1 redémarre…')};
$('mb').onclick=()=>asked?install(asked):(asked=$('mz').hidden?'go':'save',ready2());
$('mz').onclick=()=>{asked='go';ready2()};
const ready2=()=>{say2("Garde le câble branché et l'application ouverte jusqu'à la fin, une minute environ. Tes morceaux restent dans la FM-1.");checks()};
async function install(how){
  if(flashing)return;const mine=$('ms').value==='f'&&own,n=+$('ms').value;if(!mine&&!n)return;const what=mine?'fichier '+own.name:'build '+n;asked=null;
  flashing=true;const shut=v=>{for(const i of['mb','mz','ms','mi'])$(i).disabled=v;$('mo').hidden=$('mk').hidden=v;$('mb').hidden=v;if(v)$('mz').hidden=true};shut(true);refresh();
  eye=false;try{mirOff(true);await calm()}catch(e){mir=live=null}bar(0);call('busy',{on:true}).catch(()=>{});
  try{
    if(how==='save'){say2('Sauvegarde de tes morceaux…');try{await keep1(bar)}catch(e){throw new Error('la sauvegarde a échoué ('+(e.message||e)+'). Rien n\'a été installé. Réessaie, ou installe sans sauvegarder')}bar(0)}
    if(rst)sonOk?await sonStop():rstop();
    let pack=mine;
    if(!pack){say2('Téléchargement du build '+n+'…');
      const f=file(await api('releases/tags/build-'+n),'pink-sloop.fwsc');if(!f||f.size<SIZE[0]||f.size>SIZE[1])throw new Error("ce build n'a pas de firmware utilisable");
      pack=check(Uint8Array.from(atob((await call('get',{url:f.url,sha256:f.sha256})).data),c=>c.charCodeAt(0)))}
    const image=pack.image;say2('Je cherche la FM-1…');
    if(!navigator.requestMIDIAccess)throw new Error('ce téléphone ne donne pas accès au MIDI');
    const up=new Updater(await navigator.requestMIDIAccess({sysex:true}));let ota=null;
    for(let k=0;k<3&&!await up.find();k++)await new Promise(k=>setTimeout(k,700));                 /* (an answer may be late: nothing is written yet) */
    ota=await up.find(IS_OTA,true);
    if(ota){ota.link.close();if(!await up.resume(image,step))throw fail('stopped','')}else await up.install(image,pack.id,step);
    bar(1);try{mine?localStorage.removeItem('fm1-build'):localStorage.setItem('fm1-build',n)}catch(e){}build=0;say2('Terminé : le '+what+' est installé sur la FM-1.')}
  catch(e){log1('install : '+(e.code||'')+' '+(e.message||e)+' '+(e.detail||''));say2(e.code&&WHY[e.code]?WHY[e.code]+(e.code==='mismatch'?e.detail:e.code==='notfound'?e.detail:''):"Ça n'a pas marché : "+(e.message||e)+'.')}
  flashing=false;was='';call('busy',{on:false}).catch(()=>{});shut(false);look2();refresh();head()}
locked=()=>flashing;

/* ------ is the FM-1 there: its port appears, it answers with its name ------ */
const keys=new Uint8Array(11),since=[];                 /* held from here, a column each; since when */
let acc=null,was=null,soon=0,seeking=false,due=false,port=null,ear=null;
const tell=(...a)=>{try{port.o.send([0xF0,0x7D,0x46,0x4C,78,...a,0xF7]);return true}catch(e){return false}};
function quiet(v){if(port)tell(3,v?1:0)}
/* what it tells in passing, whatever is asked: its build (from 119 on) and its battery */
function hear(e){const v=e.data;if(v[0]!==0xF0||v[1]!==0x7D||v[2]!==0x46||v[3]!==0x4C)return;
  if(v[4]===78&&v.length>=8){const n=v[5]|v[6]<<7;if(n&&n!==build){build=n;pref('fm1-build',n);refresh()}}
  else if(v[4]===80&&v.length>81&&v[80]!==bat){bat=v[80];refresh()}}
/* asked once a minute, and when it comes: not in the way of anything */
async function peek(n=0){if(!isOn()||flashing||mir)return;tell(0);await new Promise(k=>setTimeout(k,500));if(build<119||!isOn()||flashing||mir){if(!build&&isOn()&&n<3)setTimeout(()=>peek(n+1),2500);return}
  tell(4);await new Promise(k=>setTimeout(k,500));if(!mir&&!flashing&&isOn())tell(0)}
setInterval(()=>{if(!document.hidden)peek(3)},60000);
/* the real FM-1 live: it sends what changes on its screen, its lights, keys and knobs (firmware/src/editor_mirror.c), from build 107 on */
const COL=[[-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1],[5,11,4,10,3,9,2,8,-1,-1,-1],[34,35,36,37,38,40,39,13,7,6,12],[23,24,25,26,27,28,29,30,31,32,33],[0,1,15,14,17,16,19,18,20,21,22]],AT={};
COL.forEach((r,j)=>r.forEach((id,p)=>{if(id>=0)AT[id]=[p,j]}));
let mir=null,old=false,blind=false,eye=false,away2=false;             /* eye: shown live, by its button; away2: it plays on a speaker of the phone's */
const eb=$('eye');
eb.onclick=()=>{if(flashing)return;if(old){say('Mets la FM-1 à jour (firmware 107 ou plus) pour la voir en direct');return}eye=!eye;mirOn();panel()};
/* what is asked of it: 1 all, 4 its knobs alone (its MASTER is the speaker's volume then), 0 nothing */
const wish=()=>!port||flashing||solo||was!=='connectée'?0:eye&&!document.hidden&&!S?1:mute1&&!blind?4:0;
function mirOn(){
  const w=wish();if(mir?mir.w===w:!w||old)return;if(mir)mirOff(!w);if(!w||old)return;
  const d=new MirDec(),m=mir={w,d,i:port.i,last:Date.now(),asked:Date.now(),moved:0,all:0,led:[],down:[],knobs:null,vol:-1};d.want0=true;
  m.h=e=>{const v=e.data;if(mir!==m||v[0]!==0xF0||v[1]!==0x7D||v[2]!==0x46||v[3]!==0x4C)return;m.last=Date.now();
    if(v[4]!==79&&v[4]!==80)return;if(w===4&&v[4]===79){if(m.last-m.asked>1500){blind=true;mirOff(true);mirOn()}return}      /* (before build 115 it knows no 4) */
    const r=d.msg(v);
    if(d.bad&&m.last-m.asked>400){again(m);return}
    if(!r)return;if(w===1&&!live)liveOn(m);
    if(r===1){m.fresh=true;if(m.last-m.asked>1200)m.moved=m.last}else state(m,d.st);if(m.paint&&(m.fresh||m.lit))m.paint()};
  m.i.addEventListener('midimessage',m.h);tell(w===1?2:4);
  m.t=setInterval(()=>{const n=Date.now();if(n-m.last>3500){if(w===1&&!live){old=true;eye=false;say('Mets la FM-1 à jour (firmware 107 ou plus) pour la voir en direct')}mirOff();look2();return}
    if(m.moved&&(n-m.moved>700||n-m.asked>30000))again(m);else tell(w)},1000)}
/* all of it once more: after a lost message, and once it is quiet (a piece in 30000 looks unchanged to it by chance) */
function again(m){m.asked=Date.now();m.moved=0;m.d.want0=true;m.d.bad=false;tell(2)}
/* what the machine had still on its way has come in: nothing for 400 ms, 5 s at most */
async function calm(){if(!port)return;let t=Date.now();const p=port.i,h=()=>t=Date.now(),end=t+5000;p.addEventListener('midimessage',h);
  while(Date.now()-t<400&&Date.now()<end)await new Promise(k=>setTimeout(k,100));p.removeEventListener('midimessage',h)}
function mirOff(bye){const m=mir;if(!m)return;mir=null;clearInterval(m.t);m.i.removeEventListener('midimessage',m.h);if(bye)tell(0);
  letGo();if(live){live=null;hits.forEach(h=>h[4].style.opacity=0);leds.forEach(l=>l.v=-1);$('dev').classList.remove('live')}panel()}
function liveOn(m){live=m.d.px;$('dev').classList.add('live');panel();say(build>=119?'En direct : joue ici ou sur la FM-1':'FM-1 en direct');
  m.paint=()=>{if(m.rq)return;m.rq=requestAnimationFrame(()=>{m.rq=0;if(mir!==m||!live)return;acted=performance.now();if(m.fresh){m.fresh=false;draw()}if(m.lit){m.lit=false;lights(i=>m.led[i]|0,m.lv)}})};m.lit=m.fresh=true;m.paint()}
function state(m,s){
  if(s[65]!==m.vol){m.vol=s[65];volOut();if(m.w===1)dials[-1](0,Math.round(m.vol/127*15)-8)}
  if(m.w!==1)return;
  const btn=m.btn=s.slice(44,58),B=s[66]|s[67]<<7|s[68]<<14|s[69]<<21,K=s[70]|s[71]<<7|s[72]<<14|s[73]<<21;
  for(let i=0;i<41;i++){const id=i<14?btn[i]:i,[p,r]=AT[id]||[0,0],on=o=>s[o+p]>>r&1;m.led[i]=on(0)?2:on(11)?4:on(22)?on(33)?3:1:0;
    const w=(i<14?B>>id:K>>i-14)&1;if(w!==(m.down[i]|0)){m.down[i]=w;hits[i][4].style.opacity=w}}
  m.lv=s[74]===undefined?2:s[74];
  const k=s.slice(58,65);if(m.knobs)k.forEach((v,i)=>{const d=(v-m.knobs[i]+192)%128-64;if(d)dials[i](d)});m.knobs=k;
  m.lit=true}
/* the eye, there with the FM-1; without the live picture the machine is greyed and the simulator waits */
function panel(){const there=was==='connectée'||flashing,g=there&&!live&&!solo;eb.hidden=!there||solo;eb.classList.toggle('on',eye);eb.classList.toggle('wait',eye&&!live);
  const t=eye?'Couper le direct':'Voir la FM-1 en direct';eb.title=t;eb.setAttribute('aria-label',t);eb.setAttribute('aria-pressed',eye);
  if(there&&!grey&&!live)held.forEach(f=>f());if(!there||!live)letGo();
  if(g!==grey){grey=g;$('dev').classList.toggle('grey',g)}
  if(there&&!solo){if(ac&&ac.state==='running')ac.suspend()}else if(ac&&ac.state==='suspended'&&!rst&&!document.hidden)sound();refresh()}
resolo=()=>{try{mirOn()}catch(e){mir=null}panel()};
panel();
/* the keys, buttons and knobs here act on the real FM-1 (its command 78, 5 and 6: build 119 on); a touch lasts 60 ms at least, for it to see it */
const can=()=>{if(build>=119)return true;if(Date.now()-(can.t||0)>4000){can.t=Date.now();say("Pour jouer d'ici sur la FM-1, installe le build 120 ou plus récent")}return false};
const at=i=>AT[i<14?mir&&mir.btn?mir.btn[i]:-1:i];
far=(i,d)=>{const q=at(i);if(!q||!live)return;const m=1<<q[1];
  if(d){if(!can()){hits[i][4].style.opacity=0;return}clearTimeout(since[i]&&since[i].t);since[i]={at:Date.now()};keys[q[0]]|=m;tell(5,...keys);return}
  const s=since[i];if(!s)return;const w=s.at+60-Date.now(),off=()=>{since[i]=null;keys[q[0]]&=~m;tell(5,...keys);setTimeout(()=>{if(mir&&!mir.down[i]&&!since[i])hits[i][4].style.opacity=0},150)};
  if(w>0)s.t=setTimeout(off,w);else off()};
farKnob=(e,d)=>{if(e<0){if(Date.now()-(far.t||0)>4000){far.t=Date.now();say('MASTER se règle sur la FM-1 elle-même')}return}if(can())tell(6,e,64+d)};
function letGo(){since.forEach(s=>s&&clearTimeout(s.t));since.length=0;if(keys.some(v=>v)){keys.fill(0);tell(5,...keys)}}

@LIB@
async function seek(){
  if(flashing||seeking)return;if(mir&&Date.now()-mir.last<2500){look2(4000);return}
  let id=null;seeking=true;
  if(acc)try{const d=await new Updater(acc).find();if(d){id=d.id;port={i:d.link.input,o:d.link.output};d.link.close()}else port=null}catch(e){}
  seeking=false;if(!p.hidden||page==='fm1')look2(4000);if(flashing)return;       // asked again while the panel is open: a silent machine is not there
  const now=id?IS_OTA(id)?"en attente d'une mise à jour":/^FM-1_9\d\d$/.test(id.text)?'connectée':'connectée, sans SLOOP':'';
  if(now!==was&&(was!==null||id))say(id?'FM-1 '+now:'FM-1 débranchée');
  const came=now!==was;if(came){old=blind=eye=false;build=0;bat=127;if(ear)ear.removeEventListener('midimessage',hear);ear=now==='connectée'?port.i:null;if(ear){ear.addEventListener('midimessage',hear);pref('fm1-vue','1')}}
  if(now==='connectée'){if(now!==was)due=true}else due=false;

  was=now;if(came)bid(now==='connectée');if(came&&now==='connectée'){eye=wantLive();peek();setTimeout(autoCopy,4500)}try{mirOn()}catch(e){mir=null}panel();sonAuto()}
function look2(ms=700){clearTimeout(soon);soon=setTimeout(seek,ms)}
(async()=>{try{acc=await navigator.requestMIDIAccess({sysex:true});acc.onstatechange=e=>{if(!e.port||e.port.connection!=='open'||e.port.state==='disconnected')look2()}}catch(e){acc=false}look2()})();phone();
document.addEventListener('visibilitychange',()=>{mirOn();if(!document.hidden){look2(0);phone()}});
booted.then(()=>{call('ok').catch(()=>{});return pages()}).catch(()=>{});
nums('build-').then(l=>{newest=l[0]||0;refresh()}).catch(()=>{});
})();
