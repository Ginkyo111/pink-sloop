/* ------ one section of a song alone, onto the FM-1: its objects are 0 (the song in progress) and 2 to 5 (the sections A to D) ------ */
const PART={0:'Morceau en cours',2:'Section A',3:'Section B',4:'Section C',5:'Section D'};
async function putPart(id,d,bar){const same=op=>r=>r[0]===op&&r[1]===id,bad=r=>{if(r)throw new Error(r===3?'arrête la musique sur la FM-1, puis recommence':'écriture refusée (objet '+id+', code '+r+'), recommence')};
  bad((await ask(36,[0,id,...e35(d.length),...e35(crc32(d))],same(0),1500,2))[2]);
  for(let o=0;o<d.length;o+=256){bad((await ask(36,[1,id,...e35(o),...p7(d.subarray(o,o+256))],same(1),1500,2))[2]);bar(Math.min(1,(o+256)/d.length))}
  bad((await ask(36,[2,id],same(2),5000,1))[2])}
/* {d: its bytes, what: its name} into a place chosen there; the whole FM-1 is copied before, unless it just was */
async function place(get,to,out,done){if(flashing)return;if(!isOn()){out("Branche d'abord la FM-1.");return}
  try{const got1=await get(),PS=Array.isArray(got1)?got1:[[to,got1]];await hush(async()=>{if(Date.now()-(+pref('fm1-save')||0)>6e5){out('Copie de ce qui est dans la FM-1…');await keep1(svBar,' avant')}out('Envoi vers la FM-1…');svBar(0);for(const [k,[id,d]] of PS.entries())await putPart(id,d,v=>svBar((k+v)/PS.length))});
    out(PS.length>1?'Envoyé. Appuie sur PLAY. Pour enchaîner les sections : maintiens SAVE et appuie sur les touches blanches 1, 2, 3 et 4.':to?'Envoyé. Pour l\'écouter sur la FM-1 : maintiens SAVE et appuie sur la touche blanche '+(to-1)+'.':'Envoyé. Appuie sur PLAY sur la FM-1.')}
  catch(e){out("Ça n'a pas marché : "+(e.message||e)+'.')}svBar(null);if(done)done()}
const mk=(t,c,x)=>{const e=document.createElement(t);if(c)e.className=c;if(x!==undefined)e.textContent=x;return e};
const more=(title,...c)=>{const d=mk('details','more');d.append(mk('summary','',title),...c);return d};
const pick=(label,o)=>{const l=mk('label','',label),s=mk('select');s.append(...o.map(([v,t])=>new Option(t,v)));l.append(s);return[l,s]};
/* a button asked twice: it says what it will do first */
function twice(b,ask1,f){const t=b.textContent;let on=0;b.onclick=()=>{if(flashing)return;if(on){clearTimeout(on);on=0;b.textContent=t;f();return}b.textContent=ask1;on=setTimeout(()=>{on=0;b.textContent=t},4000)};return b}

/* the backups' names and notes: {file: {t, n}}, kept by the app beside them */
let NOTES={},rowsN=0;
const nice=name=>{const m=/(\d+)-(\d+)-(\d+) (\d+)h(\d+)/.exec(name);return(m?m[3]+'/'+m[2]+' à '+m[4]+':'+m[5]:name.replace(/\.json$/,''))+(/avant/.test(name)?' (avant restauration)':/auto\./.test(name)?' (automatique)':'')};
const noteDown=()=>tel('notes',{text:JSON.stringify(NOTES)}).catch(()=>{});
const named=()=>Object.keys(NOTES).filter(k=>NOTES[k].t||NOTES[k].n).join('\n');
const rows=async()=>{sure=null;const g=++rowsN;let n=[];if(tel0){n=(await tel('saves')).names;try{NOTES=JSON.parse((await tel('notes')).text)||{}}catch(e){}}if(g!==rowsN)return;$('sv-z').hidden=!n.length;
  $('sv-s').replaceChildren(...n.map(name=>{const r=mk('div','row'),s=mk('span'),q=mk('button','alt','Restaurer'),o=NOTES[name]||{},read=async()=>(await tel('read',{name})).data;
    s.append(mk('i','',o.t||nice(name)));const sub=[o.t&&nice(name),o.n].filter(Boolean);for(const t of sub)s.append(mk('small','',t));
    q.onclick=()=>again2(q,read);
    const D=more('Renommer, partager, un seul morceau');let filled=false;D.ontoggle=()=>{if(filled||!D.open)return;filled=true;
      const a=mk('label','','Nom'),i=mk('input'),b=mk('label','','Note'),j=mk('input');i.type=j.type='text';i.maxLength=40;j.maxLength=90;i.value=o.t||'';j.value=o.n||'';a.append(i);b.append(j);
      const sv=mk('button','alt','Enregistrer le nom');sv.onclick=async()=>{NOTES[name]={t:i.value.trim(),n:j.value.trim()};await noteDown();document.activeElement&&document.activeElement.blur();say('Nom enregistré');rows()};
      const sh=mk('button','alt','Partager');sh.onclick=async()=>{try{const f=JSON.parse(await read());if(o.t)f.title=o.t;if(o.n)f.note=o.n;await tel('share',{data:JSON.stringify(f),file:(o.t?o.t+' - ':'')+name,title:o.t||'Pink Sloop'})}catch(e){svSay("Ça n'a pas marché : "+(e.message||e)+'.')}};
      const rm=twice(mk('button','alt','Supprimer'),'Supprimer pour de bon ?',async()=>{try{await tel('remove',{name});delete NOTES[name];noteDown()}catch(e){}rows()}),two=mk('div','two');two.append(sh,rm);
      D.append(a,b,sv,two);
      read().then(t=>{const {m}=opened(t),has=Object.keys(PART).filter(k=>m.get(+k)&&m.get(+k).length);if(!has.length)return;
        const [l1,s1]=pick('Un seul morceau de cette sauvegarde',has.map(k=>[k,PART[k]])),[l2,s2]=pick('À mettre dans',Object.entries(PART).map(([k,t])=>[k,t]));s2.value=2;
        const go=twice(mk('button','alt','Mettre sur la FM-1'),'Remplacer ce qui y est ?',()=>place(async()=>m.get(+s1.value),+s2.value,svSay,()=>seen.sauve(true)));D.append(l1,l2,go)}).catch(e=>D.append(mk('p','s','Refusé : '+(e.message||e)+'.')))};
    r.append(s,q,D);return r}))};
/* a file goes into the list, checked; it is put on the FM-1 from there */
async function import1(f){try{const t=await f.text(),{f:o}=opened(t),m=/(\d+)-(\d+)-(\d+) (\d+)h(\d+)m?(\d*)/.exec(f.name),name='FM-1 '+(m?m[0]+' ':'')+'importe '+Date.now()%1e6+'.json';
    await tel('save',{name,data:t,quiet:true,keep:named()+'\n'+name});NOTES[name]={t:String(o.title||f.name.replace(/\.json$/i,'')).slice(0,40),n:String(o.note||'').slice(0,90)};await noteDown();svSay('Fichier vérifié et ajouté à tes sauvegardes.');rows()}
  catch(e){svSay('Refusé : '+(e.message||e)+'.')}}

/* the songs to try, and the simulator's own, onto the FM-1 */
songMore=(n,s)=>{const D=more('Mettre sur la FM-1');let filled=false;D.ontoggle=()=>{if(filled||!D.open)return;filled=true;const [l,q]=pick('À mettre dans',Object.entries(PART)),t=mk('p','s');q.value=2;
    D.append(l,twice(mk('button','alt','Mettre sur la FM-1'),'Remplacer ce qui y est ?',async()=>{if(song1>=0)await songEnd();place(async()=>Uint8Array.from(atob(s.data),c=>c.charCodeAt(0)),+q.value,x=>t.textContent=x)}),t)};return D};
/* a song made here: a loop goes where one likes, a whole one in the four sections */
sendMade=(s,out)=>{if(s.parts.length===1)return songMore(0,{data:s.parts[0]});const t=mk('p','s'),D=more('Mettre sur la FM-1');D.append(mk('p','s','Les sections A, B, C et D et le morceau en cours seront remplacés. Une copie de la FM-1 est faite avant.'),twice(mk('button','alt','Mettre sur la FM-1'),'Remplacer les quatre sections ?',async()=>{if(song1>=0)await songEnd();place(async()=>[...s.parts.map((d,k)=>[2+k,unb64(d)]),[0,unb64(s.parts[0])]],2,x=>t.textContent=x)}),t);return D};
{const r=mk('div','row'),s=mk('span'),m=mk('small','','Ce que tu as créé ici, par exemple ton premier rythme');s.append('Le morceau du simulateur',m);
  const D=songMore(-1,{get data(){past();return b64(simTake())}});r.append(s,D);$('so-s').after(r)}
songRows();mineRows();madeSay();  /* (another page: the song stops, the FM-1 is back) */
{const h=show;show=id=>{const was1=page;h(id);if(was1==='songs'&&page!=='songs'&&song1>=0)songEnd()}}

/* ------ the recordings: heard, cut, shared, deleted (PrisesPlugin) ------ */
const takes=(m,o={})=>window.Capacitor.nativePromise('Prises',m,o),clock=s=>Math.floor(s/60)+':'+String(Math.floor(s%60)).padStart(2,'0');
let player=null,playing1=null,takesOk=false;
function hush1(){if(player){player.pause();player.ontimeupdate=player.onended=null}if(playing1){playing1.textContent='Écouter';playing1=null}}
function hear1(url,b,from=0,to=0,at){if(playing1===b){hush1();return}hush1();if(!player)player=new Audio();playing1=b;b.textContent='Arrêter';player.src=window.Capacitor.convertFileSrc?window.Capacitor.convertFileSrc(url):url;
  const go=()=>{if(from)player.currentTime=from;player.play().catch(()=>{hush1();$('pr-t').textContent="Ce fichier ne s'ouvre pas."})};player.onended=hush1;player.ontimeupdate=()=>{if(at)at(player.currentTime);if(to&&player.currentTime>=to)hush1()};
  if(from){player.onloadedmetadata=()=>{player.onloadedmetadata=null;go()};player.load()}else go()}
async function takeRows(){let L;try{L=(await takes('list')).list||[];takesOk=true}catch(e){return}$('pr-z').hidden=!L.length;hush1();const out=t=>$('pr-t').textContent=t,err=e=>out("Ça n'a pas marché : "+(e.message||e)+'.');
  $('pr-s').replaceChildren(...L.map(k=>{const r=mk('div','row'),s=mk('span'),b=mk('button','alt','Écouter'),m=/(\d+)-(\d+)-(\d+) (\d+)[.h](\d+)/.exec(k.name);
    s.append(mk('i','',(m?m[3]+'/'+m[2]+' à '+m[4]+':'+m[5]:k.name.replace(/\.wav$/i,''))),mk('small','',clock(k.seconds)+(/ coupe /.test(k.name)?', extrait':'')));b.onclick=()=>hear1(k.url,b);
    const D=more('Couper, partager');let filled=false;D.ontoggle=()=>{if(filled||!D.open)return;filled=true;
      const c=mk('canvas','wave'),w=2*Math.max(200,D.clientWidth),g=c.getContext('2d');c.width=w;c.height=128;let P=[],a=0,z=1,now=-1;
      const draw1=()=>{g.clearRect(0,0,w,128);const n=P.length||1;P.forEach((v,i)=>{const q=(i+.5)/n,h=Math.max(3,v*1.2);g.fillStyle=q>=a&&q<=z?'#ff86bd':'#57525a';g.fillRect(i*w/n+1,64-h/2,Math.max(1,w/n-2),h)});g.fillStyle='#fff';for(const q of[a,z])g.fillRect(Math.min(w-6,Math.max(0,q*w-3)),0,6,128);if(now>=0)g.fillRect(now*w,0,2,128)};
      const t=mk('p','s'),tell1=()=>t.textContent='Garde de '+clock(a*k.seconds)+' à '+clock(z*k.seconds)+'. Fais glisser les deux traits.';let grab=0;
      c.onpointerdown=e=>{c.setPointerCapture(e.pointerId);const q=e.offsetX/c.clientWidth;grab=Math.abs(q-a)<Math.abs(q-z)?1:2;c.onpointermove(e)};
      c.onpointermove=e=>{if(!grab)return;const q=Math.min(1,Math.max(0,e.offsetX/c.clientWidth)),m=Math.min(.5,.3/k.seconds);if(grab===1)a=Math.min(q,z-m);else z=Math.max(q,a+m);draw1();tell1()};c.onpointerup=c.onpointercancel=()=>grab=0;
      const h=mk('button','alt',"Écouter"),x1=mk('button','alt','Couper'),two=mk('div','two');h.onclick=()=>hear1(k.url,h,a*k.seconds,z*k.seconds,v=>{now=v/k.seconds;draw1()});
      x1.onclick=async()=>{x1.disabled=true;out('Je coupe…');try{await takes('cut',{id:k.id,from:a*k.seconds,to:z*k.seconds});out("Coupé : l'extrait est en haut de la liste, l'original est gardé.");takeRows()}catch(e){err(e);x1.disabled=false}};two.append(h,x1);
      const send=light=>async()=>{out(light?'Je prépare le fichier léger…':'Je prépare le fichier…');try{await takes('share',{id:k.id,light,title:'Pink Sloop'});out('')}catch(e){err(e)}};
      const s1=mk('button','alt','Partager (léger)'),s2=mk('button','alt','Partager (WAV)'),tw=mk('div','two');s1.onclick=send(true);s2.onclick=send(false);tw.append(s1,s2);
      D.append(c,t,two,tw,twice(mk('button','alt','Supprimer'),'Supprimer pour de bon ?',async()=>{try{await takes('remove',{id:k.id});out('')}catch(e){err(e)}takeRows()}));draw1();tell1();
      takes('peaks',{id:k.id,n:Math.min(120,Math.round(w/8))}).then(o=>{P=o.peaks;draw1()}).catch(err)};
    r.append(s,b,D);return r}))}

/* ------ a Bluetooth keyboard (ClavierPlugin); the FM-1 plays what a keyboard plays ------ */
const clav=(m,o={})=>window.Capacitor.nativePromise('Clavier',m,o),NOKB={absent:"Ce téléphone n'a pas le MIDI par Bluetooth.",eteint:'Le Bluetooth est éteint. Allume-le, puis recommence.',refuse:"L'accès au Bluetooth est refusé. Autorise les appareils à proximité pour Pink Sloop dans les réglages d'Android.",echec:"Le clavier n'a pas répondu. Éteins-le, rallume-le, puis recommence."};
notKb=i=>!!(port&&i.id===port.i.id);
toFm=b=>{if(!port||!isOn()||flashing||solo)return false;try{port.o.send(b);return true}catch(e){return false}};
let clavOn=false;
try{const on=(n,f)=>window.Capacitor.nativeCallback('Clavier','addListener',{eventName:n},f);
  on('midi',m=>{if(m&&m.d)midiIn(...m.d)});on('gone',()=>{kb=null;kbSay('Le clavier est parti.')});on('done',()=>{if(!kbNames().length&&!$('kb-l').children.length)kbSay('Aucun clavier trouvé. Mets-le en mode appairage, près du téléphone, puis recommence.')});
  on('found',k=>{if(!k||!k.id)return;const b=mk('button','alt',k.name||k.id);b.onclick=()=>join(k);$('kb-l').append(b);kbSay('Touche le nom de ton clavier.')})}catch(e){}
async function join(k,quiet){kbSay('Connexion à '+(k.name||k.id)+'…');try{const r=await clav('connect',{id:k.id});kb=r.name||k.name||'MIDI';heard=0;$('kb-l').replaceChildren();pref('fm1-clavier',JSON.stringify({id:k.id,name:kb}));kbSay();if(!quiet)say('Clavier connecté')}catch(e){kb=null;kbSay(quiet?'':NOKB[e.message]||NOKB.echec)}}
kbLook=async()=>{$('kb-l').replaceChildren();if(!kbAcc&&acc){kbAcc=acc;acc.addEventListener&&acc.addEventListener('statechange',inputs)}inputs();if(!kbNames().length)kbSay('Je cherche un clavier…');
  try{await clav('scan')}catch(e){if(!kbNames().length)kbSay(NOKB[e.message]||'Aucun clavier trouvé. Branche-le, allume-le, puis recommence.')}};
$('kb-x').onclick=()=>{clav('close').catch(()=>{});kb=null;pref('fm1-clavier','');kbSay()};
seen.jeu=()=>{if(!kbAcc&&acc){kbAcc=acc;acc.addEventListener&&acc.addEventListener('statechange',inputs)}inputs();const k=pref('fm1-clavier');if(k&&!kb&&!clavOn){clavOn=true;try{join(JSON.parse(k),true).then(()=>clavOn=false)}catch(e){clavOn=false}}};

/* ------ a report, made here, sent by the person alone ------ */
async function report(){let n='',w={};try{w=await call('info')}catch(e){}try{n=(await tel('log')).text}catch(e){}
  return['PINK SLOOP, rapport du '+new Date().toLocaleString('fr-FR'),'Message : '+($('bug-t').value.trim()||'(rien)'),'Application : pages '+(w.web||'?')+', API '+(w.api||'?')+', langue '+lang,
    'Téléphone : '+(T?T.phone+', Android '+T.android+', batterie '+T.battery+' %, USB '+(T.usb.join(', ')||'rien')+', OTG '+T.otg:'?'),'Navigateur : '+navigator.userAgent.replace(/^.*?(Chrome\/\S+).*$/,'$1')+', écran '+innerWidth+'x'+innerHeight+' x'+devicePixelRatio,
    'FM-1 : '+(was||'non connectée')+', build '+(known()||'?')+', batterie '+(bat<=100?bat+' %':'?')+', direct '+(live?'oui':'non')+', son '+(rst?away2?'enceinte '+late+' ms':'téléphone':'non')+', clavier '+(kbNames().length?'oui':'non'),'','Messages :',...LOG,'','Android :',n.trim()||'(rien)'].join('\n')}
$('bug-s').onclick=async()=>{const text=await report();tel('share',{text,title:'Pink Sloop, rapport'}).catch(()=>say(OLDAPK))};
$('bug-c').onclick=async()=>{const text=await report();tel('clip',{text}).then(()=>say('Rapport copié')).catch(()=>say(OLDAPK))};

/* ------ the studio and the film reach the FM-1, the recordings and the other apps from here ------ */
wire={there:()=>!!port&&isOn()&&!flashing&&!solo||wire.on,ask:(c,a,same,ms,tries)=>ask(c,a,same,ms,tries),on:false,hush:async f=>{wire.on=true;try{return await hush(f)}finally{wire.on=false}}};
soundsKept={list:async()=>((await takes('list')).list||[]),bytes:async k=>{const r=await fetch(window.Capacitor.convertFileSrc?window.Capacitor.convertFileSrc(k.url):k.url);if(!r.ok)throw new Error('illisible');return r.arrayBuffer()}};
const NEWAPK="Installe la dernière application depuis GitHub pour partager ce fichier.";
hand=async(name,bytes,type)=>{if(!T||!(T.v>=2)){try{T=await tel('state')}catch(e){}}if(!T||!(T.v>=2))throw new Error(NEWAPK);
  if(bytes.length<4e5)return tel('share',{b64:b64(bytes),file:name,type,title:'Pink Sloop'});
  await tel('film',{op:'start'});for(let o=0;o<bytes.length;o+=393216)await tel('film',{op:'add',data:b64(bytes.subarray(o,o+393216))});return tel('film',{op:'end',file:name,type,title:'Pink Sloop'})};
/* a quiet copy when the FM-1 comes, if the last is more than a day old: stopped, nothing open, nobody playing */
const wantCopy=opt('w-ac','fm1-copie','1');
async function autoCopy(n=0){if(!wantCopy()||!tel0||!isOn()||Date.now()-(+pref('fm1-save')||0)<864e5)return;
  const free=()=>!flashing&&!page&&!live&&!S&&!taping&&!solo&&!document.hidden;if(!free()){if(n<20)setTimeout(()=>autoCopy(n+1),15000);return}
  try{if(liveOf(await ask(77,[0],r=>r[0]===0,1500,2)).on){if(n<20)setTimeout(()=>autoCopy(n+1),15000);return}if(!free())return;
    say('Copie de sécurité de tes morceaux…');await hush(()=>keep1(()=>{},' auto'));say('Copie de sécurité faite')}catch(e){log1('copie auto : '+(e.message||e))}}
aacOf=async buf=>{if(!T||!(T.v>=2))throw new Error('ancienne application');const n=buf.length,L=buf.getChannelData(0),R=buf.getChannelData(1);await tel('film',{op:'start'});
  for(let o=0;o<n;o+=98304){const m=Math.min(98304,n-o),d=new Int16Array(2*m);for(let i=0;i<m;i++){const g=32767*Math.max(0,Math.min(1,(o+i)/2000,(n-o-i)/(buf.sampleRate*.6)));d[2*i]=Math.max(-32768,Math.min(32767,L[o+i]*g));d[2*i+1]=Math.max(-32768,Math.min(32767,R[o+i]*g))}await tel('film',{op:'add',data:b64(new Uint8Array(d.buffer))})}
  const r=await tel('aac',{rate:buf.sampleRate}),raw=s=>Uint8Array.from(atob(s),c=>c.charCodeAt(0)),D=raw(r.data);let p=0;return{csd:raw(r.csd),s:r.sizes.map(z=>({d:D.subarray(p,p+=z)}))}};

/* ------ is all well with this FM-1? Each thing tried for real; what is changed is put back ------ */
const T1=[],tRow=(k,t,d)=>{let r=T1.find(q=>q[1]===t);if(!r)T1.push(r=['',t,'']);r[0]=k;r[2]=d||'';const u=$('te-l');while(u.children.length<T1.length){const i=mk('li');i.innerHTML='<span class="m"></span><div><strong></strong><small></small></div>';u.append(i)}while(u.children.length>T1.length)u.lastChild.remove();T1.forEach((q,i)=>{line(u.children[i],q[0]==='run'?'':q[0],q[1],q[2]);u.children[i].classList.toggle('run',q[0]==='run')});if(k==='run')u.lastChild.scrollIntoView({block:'nearest'});if(k&&k!=='run')log1('essai '+t+' : '+k+' '+(d||''))};
let trying=false;const until=async(f,ms)=>{for(const t=Date.now();Date.now()-t<ms;){if(f())return true;await nap(60)}return false},teSay=t=>$('te-t').textContent=t;
/* one thing: its name, what it does; it returns what to say, or throws ('?' first: a doubt, not a fault) */
async function one1(t,f){tRow('run',t);try{tRow('ok',t,await f());return true}catch(e){const m=String(e.message||e);tRow(m[0]==='?'?'warn':'bad',t,m.replace(/^\?/,''));return false}}
const cmdA=(c,a,n=1)=>ask(c,a,r=>a.slice(0,n).every((v,i)=>r[i]===v),1200,3);
async function trial(){if(trying||flashing)return;if(!isOn()){teSay("Branche d'abord la FM-1.");return}trying=true;T1.length=0;$('te-l').replaceChildren();$('te-b').disabled=true;$('te-e').hidden=$('te-r').hidden=true;teSay('Essai en cours, une minute environ. Ce que je modifie est remis comme avant.');const eye0=eye;
  try{
    if(!await one1('La FM-1 répond',async()=>{const t=performance.now();for(let i=0;i<10;i++)await ask(25,[],undefined,800,2);const I=await ask(1,[]);if(!(I[I.length-1]>=12))throw new Error('Son firmware est trop ancien : mets-la à jour.');return'Réponse en '+Math.max(1,Math.round((performance.now()-t)/11))+' ms'}))return;
    if(liveOf(await ask(77,[0],r=>r[0]===0)).on){tRow('bad','La FM-1 est arrêtée','Arrête la musique sur la FM-1, puis recommence.');return}
    await one1('Batterie',async()=>{if(!(bat<=100)){await peek(3);await nap(700)}if(!(bat<=100))throw new Error('?Pas de réponse (firmware 119 ou plus récent).');if(bat<15)throw new Error('?'+bat+' % : charge-la bientôt.');return bat+' %'});
    await one1('Modifier un motif',async()=>{const get=()=>cmdA(33,[63]),a=[...await get()].slice(1),b=[...a];b[0]^=1;if(b[0]&1){b[3]&=124;b[8]&=124}let r;try{await ask(33,[63,...b],q=>q[0]===63);r=await get()}finally{await ask(33,[63,...a],q=>q[0]===63)}const z=await get();if((r[1]&1)!==(b[0]&1))throw new Error("La modification n'est pas arrivée.");if(a.some((v,i)=>v!==z[1+i]))throw new Error("Le pas 64 de la batterie n'a pas été remis comme avant : vérifie-le.");return'Écrit, relu, puis remis comme avant'});
    await one1('Régler un son',async()=>{const t=(await ask(27,[]))[0]%3,get=async()=>d14(await cmdA(31,[t,36],2),2),v=await get(),w=v>60?v-20:v+20;let r;try{await ask(31,[t,36,...v14(w)],q=>q[0]===t&&q[1]===36);r=await get()}finally{await ask(31,[t,36,...v14(v)],q=>q[0]===t&&q[1]===36)}if(r!==w||await get()!==v)throw new Error("Le réglage n'est pas arrivé.");return'Écrit, relu, puis remis comme avant'});
    await one1('Lire les morceaux',async()=>{const L=await ask(34,[],undefined,5000,1);if(L[0])throw new Error('La FM-1 refuse de les donner.');let n=0,all=0;for(let i=0,k=2;i<L[1];i++,k+=11){const len=d35(L,k+1);all+=len;if(L[k]>1&&L[k]<6&&len)n++}const d=[];let o=0;const len=(()=>{for(let i=0,k=2;i<L[1];i++,k+=11)if(L[k]===0)return[d35(L,k+1),d35(L,k+6)]})();for(;o<len[0];o+=256){const m=Math.min(256,len[0]-o),w=e35(o),g=await ask(35,[0,...w,m&127,m>>7],r=>r[0]===0&&w.every((v,q)=>r[2+q]===v));d.push(...u7(g.subarray(9)))}if(crc32(Uint8Array.from(d))!==len[1])throw new Error('Le morceau lu est différent : essaie un autre câble.');return n+' sections, '+Math.round(all/1024)+' Ko à sauvegarder'});
    await one1("L'écran en direct",async()=>{if(!live){eye=true;mirOn();panel();if(!await until(()=>live,6000))throw new Error("L'image n'arrive pas.")}await until(()=>mir&&mir.knobs,3000);return"L'écran de la FM-1 est affiché ici"});
    await one1('Les touches de la FM-1',async()=>{if(!live)throw new Error('?Pas essayé : il faut le direct.');teSay('À toi : appuie sur une touche du clavier de la FM-1.');tRow('run','Les touches de la FM-1','À toi : appuie sur une touche du clavier de la FM-1.');const ok=await until(()=>mir&&mir.down.slice(14).some(v=>v),15000);teSay('Essai en cours…');if(!ok)throw new Error("?Aucune touche vue. Recommence si tu n'as pas eu le temps.");return'Vue ici'});
    await one1("Les boutons d'ici",async()=>{if(!live||build<119)throw new Error('?Pas essayé : il faut le direct et le firmware 120.');await until(()=>!mir||!mir.down.some(v=>v),4000);far(6,1);const ok=await until(()=>mir&&mir.down[6],1500);far(6,0);if(!ok)throw new Error("La FM-1 n'a pas vu l'appui.");return'HOME appuyé à distance'});
    await one1('Le son sur le téléphone',async()=>{if(!sonOk)throw new Error('?Installe la dernière application.');if(!rst)await sonStart();if(!rst)throw new Error($('rt').textContent);await nap(1500);let p=0;const m=(a,b,c)=>port.o.send([a,b,c]);for(let k=0;k<3&&p<.004;k++){m(0x9F,60,110);for(let i=0;i<8;i++){await nap(90);p=Math.max(p,(await son('state')).peak||0)}m(0x8F,60,0);await nap(200)}if(p<.004)throw new Error("?Aucun son reçu. Dans le menu de la FM-1, mets USB AUDIO sur FULL.");return'Reçu'+(late?', retard environ '+late+' ms':'')});
  }catch(e){tRow('bad','Essai interrompu',String(e.message||e))}
  finally{$('s-test').scrollTop=0;if(!eye0&&eye){eye=false;try{mirOn()}catch(e){}panel()}trying=false;$('te-b').disabled=false;$('te-b').textContent='Recommencer';$('te-r').hidden=!T1.length;$('te-e').hidden=!T1.length||!isOn()||T1.some(q=>q[0]==='bad');
    const b=T1.filter(q=>q[0]==='bad').length,w=T1.filter(q=>q[0]==='warn').length;teSay(b?b===1?'Un problème trouvé.':b+' problèmes trouvés.':w?'Rien de cassé, mais un point à regarder.':'Tout marche.');if($('te-e').hidden===false)$('te-e').textContent="Essayer l'envoi d'un son"}}
/* a real writing of the flash: only into an empty place, only when asked; read again, then erased */
async function trial2(){if(trying||flashing||!isOn())return;trying=true;$('te-b').disabled=$('te-e').disabled=true;teSay('Envoi dans une place libre, ne débranche rien…');
  await one1("L'envoi d'un son",()=>hush(async()=>{const r=await ask(15,[]);let i=2,k=-1;for(let s=0;s<r[0];s++){const n=r[i];let t;[t,i]=str0(r,i+1);i++;if(!n&&k<0)k=s}if(k<0)throw new Error('?Les quatre places sont prises : libère-en une pour essayer.');
    const s=buildSlot('ESSAI',[{s:Int16Array.from({length:4000},(_,n)=>9000*Math.sin(n/8)*Math.exp(-n/1200)),root:60,lo:0,hi:127}]),same=q=>q[0]===k,rc=(q,n)=>{if(q[n])throw new Error('Écriture refusée (code '+q[n]+').')};let ok=false;
    try{rc(await ask(11,[k],same,3000,1),1);const d=new Uint8Array(Math.ceil(s.data.length/256)*256).fill(255);d.set(s.data);for(let o=0;o<d.length;o+=256){const w=[o+512&127,o+512>>7&127,0];rc(await ask(12,[k,...w,...p7(d.subarray(o,Math.min(s.data.length,o+256)))],q=>q[0]===k&&w.every((v,j)=>q[1+j]===v),1500,2),4)}rc(await ask(13,[k,...p7(s.hdr)],same,3000,1),1);
      const L=await ask(34,[],undefined,5000,1);for(let j=0,q=2;j<L[1];j++,q+=11)if(L[q]===32+k&&d35(L,q+1)>=s.data.length)ok=true}
    finally{const q=await ask(14,[k],same,4000,1);if(q[1])throw new Error("Le son d'essai est resté dans USR"+(k+1)+' : efface-le sur la FM-1.')}
    if(!ok)throw new Error("Le son envoyé n'a pas été retrouvé.");return'Écrit dans USR'+(k+1)+', relu, puis effacé'}));
  trying=false;$('te-b').disabled=$('te-e').disabled=false;teSay(T1.some(q=>q[0]==='bad')?'Un problème trouvé.':'Tout marche.')}
$('te-b').onclick=trial;$('te-e').onclick=trial2;$('te-r').onclick=async()=>{const text=['PINK SLOOP, essai de ma FM-1',...T1.map(q=>(q[0]==='ok'?'✓ ':q[0]==='warn'?'? ':'! ')+q[1]+(q[2]?' : '+q[2]:'')),'',await report()].join('\n');tel('share',{text,title:'Pink Sloop'}).catch(()=>say(OLDAPK))};
seen.test=()=>{if(!trying&&!T1.length)teSay(isOn()?'Je vérifie la connexion, les motifs, les sons, le direct, les touches et le son du téléphone. Arrête la musique avant de commencer.':"Branche d'abord la FM-1.")};

/* ------ the FM-1 as new: what is chosen goes, after a copy of all of it; what replaces it comes from a simulator never used ------ */
{const on={m:true,r:true,s:false},say3=t=>$('rz-t').textContent=t,bar3=v=>{$('rz-l').hidden=v===null;$('rz-p').style.transform='scaleX('+(v||0)+')'},go=$('rz-b');
for(const k in on){const b=$('rz-'+k);sw('rz-'+k,on[k]);b.onclick=()=>{if(flashing)return;on[k]=!on[k];sw('rz-'+k,on[k]);go.disabled=!(on.m||on.r||on.s)}}
const fresh=async()=>{const m=(await WebAssembly.instantiate(bytes,{})).instance.exports;new Uint8Array(m.memory.buffer).fill(255,m.sim_nor(),m.sim_nor()+0x100000);m.sim_init();const turn=n=>{for(let i=0;i<n;i++){m.sim_frame();for(let k=0;k<6;k++)m.sim_audio()}};turn(130);m.sim_new();turn(8);
  const q1=(cmd,a)=>{const q=[0x7D,0x46,0x4C,cmd,...a];new Uint8Array(m.memory.buffer).set(q,m.sim_req());const n=m.sim_ask(q.length),p=m.sim_rep();return new Uint8Array(m.memory.buffer).slice(p+5,p+n-1)},L=q1(34,[]),o=new Map();
  for(let i=0,k=2;i<L[1];i++,k+=11){const id=L[k],len=d35(L,k+1),d=new Uint8Array(len);if(![0,1,9].includes(id))continue;for(let f=0;f<len;f+=256){const n=Math.min(256,len-f);d.set(u7(q1(35,[id,...e35(f),n&127,n>>7]).subarray(9)),f)}if(crc32(d)!==d35(L,k+6))throw new Error('lecture incomplète, recommence');o.set(id,d)}return o};
twice(go,'Tout effacer pour de bon ?',async()=>{if(flashing)return;if(!isOn())return say3("Branche d'abord la FM-1.");go.disabled=true;
  try{const F=await fresh(),none=new Uint8Array(0);await hush(async()=>{await ask(77,[1,0],undefined,800,1).catch(()=>{});await nap(500);
      say3('Copie de ce qui est dans la FM-1…');bar3(0);await keep1(bar3,' avant effacement');
      const m=new Map();
      if(on.m){m.set(0,F.get(0));for(const k of[2,3,4,5])m.set(k,none)}
      if(on.r){/* its own wiring, learned by the machine (32 bytes at 16), stays as it is */
        const L=await ask(34,[],undefined,5000,1);let len=0;for(let i=0,k=2;i<L[1];i++,k+=11)if(L[k]===1)len=d35(L,k+1);const d=F.get(1).slice();if(len!==d.length)throw new Error('mets d\'abord la FM-1 à jour');
        const g=await ask(35,[1,...e35(0),len&127,len>>7],r=>r[0]===1);if(g[1])throw new Error('lecture interrompue, recommence');const w=u7(g.subarray(9));if(w.length!==len||w[16]!==0x35||w[17]!==0x4E||w[18]!==0x41||w[19]!==0x50)throw new Error('lecture incomplète, recommence');d.set(w.subarray(16,48),16);m.set(1,d);
        const q=new Uint8Array(40);q.set([1,2,3,10,2],32);m.set(10,q);m.set(11,none)}
      if(on.s){for(const k of[6,7,8,...SMPS])m.set(k,none);m.set(9,F.get(9))}
      say3('Remise à zéro, ne débranche rien…');bar3(0);await restore({f:{},m},bar3)});for(const k in nameCache)delete nameCache[k];say3('Fait : la FM-1 est remise à zéro. La copie est dans Ma musique, Copies.')}
  catch(e){say3("Ça n'a pas marché : "+(e.message||e)+'.')}
  bar3(null);go.disabled=false});
const r=refresh;refresh=()=>{r();const h=!isOn()&&!flashing;if($('rz').hidden!==h)$('rz').hidden=h}}
