/* ------ the page to play: the scene, a scale, a MIDI keyboard, what each button does, a first rhythm; and songs to try ------ */
const mem=(k,v)=>{try{if(v===undefined)return localStorage.getItem(k);localStorage.setItem(k,v)}catch(e){}return null};
let solo=false,resolo=()=>{};                           /* solo: the simulator has the sound though the FM-1 is there (app.js) */
function alone(v){if(solo===v)return;solo=v;resolo();if(v&&ac&&ac.state!=='running')ac.resume()}
const pressing=()=>x&&!live&&!grey;
/* the simulator's PLAY, until it plays, or not */
async function transport(on){for(let k=0;k<4&&!!x.sim_playing()!==on;k++){x.sim_button(10,1);await nap(120);x.sim_button(10,0);for(let i=0;i<12&&!!x.sim_playing()!==on;i++)await nap(60)}}
/* past its first pictures, if it has not run yet (the FM-1 was there from the start) */
const past=()=>{for(let i=0;i<130&&!x.sim_frame();i++);};
const nap=ms=>new Promise(k=>setTimeout(k,ms));
/* a scale on the keys: those of the scale alone are lit; the others silent, if asked. Key 0 is F */
const SCALES=[['Majeure',[0,2,4,5,7,9,11]],['Mineure',[0,2,3,5,7,8,10]],['Pentatonique mineure',[0,3,5,7,10]],['Pentatonique majeure',[0,2,4,7,9]],['Blues',[0,3,5,6,7,10]],['Dorienne',[0,2,3,5,7,9,10]],['Mineure harmonique',[0,2,3,5,7,8,11]],['Orientale',[0,1,4,5,7,8,11]]];
const ROOTS=['C','C♯','D','D♯','E','F','F♯','G','G♯','A','A♯','B'];
let gam=null,shut=false;                                /* gam: [is it in, is it the root], by pitch class; shut: the others do not sound */
const inScale=pc=>!gam||gam[0][(pc%12+12)%12];
function scale(){const s=$('ga-s').value,r=+$('ga-r').value;mem('fm1-gamme',s+' '+r);gam=null;if(s!==''){const g=[Array(12).fill(false),Array(12).fill(false)];SCALES[+s][1].forEach(k=>g[0][(k+r)%12]=true);g[1][r]=true;gam=g}
  $("ga-r").parentNode.hidden=$("w-ga").hidden=!gam;if(x)leds.forEach(lamp)}
/* a key's light in a scale (called by lamp) */
const tint=(i,v,o)=>{if(!gam||i<14)return o;const pc=i-14+5;return inScale(pc)?gam[1][pc%12]?1:Math.max(o,.55):v===2?o:0};
$('ga-s').append(new Option('Aucune',''),...SCALES.map((s,i)=>new Option(s[0],i)));$('ga-r').append(...ROOTS.map((n,i)=>new Option(n,i)));
{const [s,r]=(mem('fm1-gamme')||' 0').split(' ');$('ga-s').value=s;$('ga-r').value=r||0;$('ga-s').onchange=$('ga-r').onchange=scale;scale();
  const l=()=>{shut=mem('fm1-verrou')==='1';sw('w-ga',shut)};l();$('w-ga').onclick=()=>{mem('fm1-verrou',shut?'0':'1');l()}}
/* what stands between a touch and the machine: the help takes them all, a closed scale the keys outside it */
let helping=false;
hook=i=>{if(helping){explain(i);return true}return typeof i==='number'&&i>13&&shut&&!inScale(i-14+5)};

const sce=$('scene'),pads=[],spin={};let big=null;
/* the box above the machine, for the help and the lesson; the controls it speaks of are circled */
const tip=$('tip'),rings=[];
function box1(t,s,a,b){if(!t){tip.hidden=true;document.documentElement.classList.remove('tp');ring([]);fit();return}
  tip.children[0].children[0].textContent=t;tip.children[0].children[1].textContent=s||'';const [p,q]=[$('tip-a'),$('tip-b')];p.hidden=!a;q.hidden=!b;if(a){p.textContent=a[0];p.onclick=a[1]}if(b){q.textContent=b[0];q.onclick=b[1]}
  if(tip.hidden){tip.hidden=false;document.documentElement.classList.add('tp');fit()}}
/* i: 0..13 the buttons, 14..40 the keys, 'k-1'..'k6' the knobs */
const spot=i=>typeof i==='string'?[...KX[i.slice(1)],68,68]:hits[i];
function ring(l){const s=l.join();if(ring.s===s)return;ring.s=s;sce.querySelectorAll('.rg').forEach(e=>e.classList.remove('rg'));for(const i of l){const e=typeof i==='string'?sce.querySelector('.dial2[data-k="'+i.slice(1)+'"]'):pads[i]&&pads[i].parentNode;if(e)e.classList.add('rg')}rings.splice(0).forEach(e=>e.remove());for(const i of l){const [x,y,w,h]=spot(i),e=box('ring',x-3,y-3,w+6,h+6);e.style.borderRadius=typeof i==='string'?'50%':i>13?'24px':'11px';rings.push(e)}}
const KX={'-1':[61,67],0:[152.5,67],2:[61,157],1:[152.5,157],3:[474,67],4:[570,67],5:[667,67],6:[763,67]};
const WHAT={0:['FX','Les effets. Un appui ouvre leurs pages. Maintenu avec une touche : un effet en direct, comme une boucle, un filtre ou un arrêt de bande.'],1:['SEL','La tonalité et les accords. Maintenu avec une touche : la tonalité du morceau. Avec KNOB 1 : un accord par touche.'],
  2:['ENV',"L'enveloppe : comment le son commence, dure et s'éteint."],3:['LFO','Le mouvement : il fait bouger le son tout seul, en rythme ou librement.'],4:['EDIT','Les réglages du son choisi. Maintenu avec OCT- : annuler. Avec une touche : effacer cette note ou ce son.'],
  5:['GLO','Les réglages du morceau entier. Maintenu avec les touches 1 à 4 : couper une piste. Avec les KNOB : le volume de chaque piste.'],6:['HOME',"L'écran des pistes. Un autre appui : le visualiseur en plein écran. Maintenu : le menu."],
  7:['SAVE','Les morceaux. Maintenu avec les touches 1 à 4 : jouer la section A, B, C ou D. Avec les touches 5 à 8 : y garder la boucle.'],8:['ARP',"L'arpège : tes accords joués note par note. Maintenu avec une touche : la note se répète en rythme."],
  9:['SEQ','Les pas du motif. Sur la batterie, un appui ouvre la grille : chaque touche blanche est un pas.'],10:['PLAY','Lance ou arrête les quatre pistes.'],11:['REC',"Enregistre ce que tu joues. À l'arrêt, il attend ta première note. Maintenu deux secondes : efface la piste."],
  12:['OCT-','Une octave plus bas. Sur la batterie, maintenu : frappes douces.'],13:['OCT+','Une octave plus haut. Sur la batterie, maintenu : frappes fortes.'],key:['Les touches','Sur les pistes 1 à 3, elles jouent des notes. Sur la piste 4, les blanches jouent 16 sons de batterie.'],
  'k-1':['MASTER','Le volume général.'],k0:['SELECT',"Le tempo, sur l'écran des pistes. Ailleurs : passe d'une page à l'autre."],k2:['PRESETS','Le son de la piste, ou le kit de batterie.'],k1:['ALGORITHM','Choisit la piste : 1, 2 et 3 pour les sons, 4 pour la batterie.'],
  k3:['KNOB 1',"Le premier cadran en bas de l'écran."],k4:['KNOB 2',"Le deuxième cadran en bas de l'écran."],k5:['KNOB 3',"Le troisième cadran en bas de l'écran."],k6:['KNOB 4',"Le quatrième cadran en bas de l'écran."]};
function help(on){helping=on;if(on){if(page)show(page);endLesson();box1('À quoi sert chaque bouton ?','Touche un bouton, une molette ou une touche.',null,['Terminer',()=>help(false)])}else box1()}
function explain(i){const w=WHAT[typeof i==='number'&&i>13?'key':i];ring([i]);box1(w[0],w[1],null,['Terminer',()=>help(false)])}
$('he-b').onclick=()=>help(true);

/* a first rhythm, on the simulator: each step waits until it is done */
const WHITE=[0,2,4,6,7,9,11,12,14,16,18,19,21,23,24,26],stepsOf=(lane,l)=>({lane,need:l,ok:()=>l.every(s=>x.sim_step(lane,s)),ring:()=>x.sim_info(1)===lane?l.filter(s=>!x.sim_step(lane,s)).map(s=>14+WHITE[s]):['k3']});
const LESSON1=[{t:'Choisis la batterie',s:"Tourne ALGORITHM jusqu'à la piste 4 : glisse ton doigt vers la droite.",ok:()=>x.sim_info(0)===3,ring:()=>['k1']},
  {t:'Ouvre la grille',s:'Appuie sur SEQ : les touches blanches deviennent les 16 pas de la mesure.',ok:()=>x.sim_info(2),ring:()=>[9]},
  {t:'KICK',s:'Appuie sur les quatre touches entourées.',grid:1,...stepsOf(0,[0,4,8,12])},
  {t:'Change de son',s:'Tourne KNOB 1 de deux crans : voici SNARE.',grid:1,ok:()=>x.sim_info(1)===2,ring:()=>['k3']},
  {t:'SNARE',s:'Appuie sur les deux touches entourées.',grid:1,...stepsOf(2,[4,12])},
  {t:'Encore un son',s:'Tourne KNOB 1 de deux crans : voici HAT.',grid:1,ok:()=>x.sim_info(1)===4,ring:()=>['k3']},
  {t:'HAT',s:'Appuie sur les quatre touches entourées.',grid:1,...stepsOf(4,[2,6,10,14])},
  {t:'Écoute',s:'Appuie sur PLAY.',ok:()=>x.sim_playing(),ring:()=>[10]}];
/* the next ones go on from the song there (or from a rhythm put there) */
const crcOf=id=>{const L=simAsk(34,[]);for(let i=0,k=2;i<L[1];i++,k+=11)if(L[k]===id)return n35(L,k+6);return 0},liveNow=()=>liveOf(simAsk(77,[0])),wk=n=>14+WHITE[n-1];
let mark0={};const recLes=(t,n,s2,keys)=>[{t:'Prépare l\'enregistrement',s:'Appuie sur REC : il attend ta première note.',ok:()=>x.sim_info(4)||liveNow().rec,ring:()=>[11]},
  {t:n,s:s2,ok:()=>x.sim_info(8+t)-mark0['n'+t]>=(t?2:4),ring:()=>keys},{t:'Termine',s:"Appuie encore sur REC : l'enregistrement s'arrête, la boucle continue.",ok:()=>!x.sim_info(4)&&!liveNow().rec,ring:()=>[11]}];
const LESSONS=[{n:'Créer mon premier rythme',l:LESSON1,end:['Ton premier rythme tourne !','Tourne PRESETS pour changer de batterie. La leçon suivante ajoute une basse.'],fresh:true},
  {n:'Ajouter une basse',l:[{t:'Choisis la piste 1',s:'Tourne ALGORITHM vers la gauche.',ok:()=>x.sim_info(0)===0,ring:()=>['k1']},
    {t:'Choisis un son',s:'Tourne PRESETS et essaie les touches. FUNK BASS ou SUB BASS vont bien.',ok:()=>simAsk(27,[])[3]!==mark0.p,ring:()=>['k2'],wait:1},
    ...recLes(0,'Joue ta basse','Joue quatre notes ou plus, en suivant le rythme. Les touches entourées vont bien ensemble.',[14,17,19,21])],end:['Ta basse est là !','Trop de notes ? Maintiens EDIT et appuie sur OCT- pour annuler. La leçon suivante ajoute des accords.']},
  {n:'Ajouter des accords',l:[{t:'Choisis la piste 2',s:"Tourne ALGORITHM jusqu'à la piste 2.",ok:()=>x.sim_info(0)===1,ring:()=>['k1']},
    {t:'Un accord par touche',s:'Maintiens SEL et tourne KNOB 1 : TRIAD apparaît.',ok:()=>x.sim_info(5)>0,ring:()=>[1,'k3']},
    ...recLes(1,'Joue deux accords','Une seule touche suffit pour chaque accord. Laisse-les durer.',[14,21])],end:['De vrais accords !','Avec SEL et KNOB 1, essaie aussi 7TH et 9TH. La leçon suivante construit un morceau.']},
  {n:'Construire un morceau',l:[{t:'Garde la boucle dans A',s:"Maintiens SAVE et appuie sur la touche entourée. Si l'écran le demande, appuie une deuxième fois.",ok:()=>crcOf(2)!==mark0.a,ring:()=>[7,wk(5)]},
    {t:'Change quelque chose',s:'Maintiens GLO et appuie sur la touche entourée : la batterie se tait.',ok:()=>liveNow().mute&8,ring:()=>[5,wk(4)]},
    {t:'Garde cette version dans B',s:"Maintiens SAVE et appuie sur la touche entourée. Si l'écran le demande, appuie une deuxième fois.",ok:()=>crcOf(3)!==mark0.b,ring:()=>[7,wk(6)]},
    {t:'Lance la musique',s:'Appuie sur PLAY.',ok:()=>x.sim_playing(),ring:()=>[10]},
    {t:'Joue la section A',s:'Maintiens SAVE et appuie sur la touche entourée. Elle arrive à la mesure suivante.',ok:()=>liveNow().sec===0,ring:()=>[7,wk(1)]},
    {t:'Puis la section B',s:'Maintiens SAVE et appuie sur la touche entourée.',ok:()=>liveNow().sec===1,ring:()=>[7,wk(2)]}],end:['Tu as un morceau en deux parties !','Remplis C et D de la même façon. Maintiens SAVE et appuie sur la touche 13 pour les enchaîner toutes seules.']}];
let LESSON=LESSON1,lesN=0;
let les=-1,lt=0;
async function lesson(n=0){if(!x)return;if(page)show(page);helping=false;alone(true);if(!live&&!grey)sound();past();const q=LESSONS[lesN=n];LESSON=q.l;
  if(q.fresh)x.sim_new();else{if(x.sim_info(4)||liveNow().rec){x.sim_button(11,1);await nap(90);x.sim_button(11,0)}
    if(n<3||!x.sim_playing()){let any=0;for(let l=0;l<16;l++)for(let s=0;s<16;s++)any+=x.sim_step(l,s);if(!any)for(let i=0;i<16;i++){const on=(i%4?0:1)|(i%8===4?4:0)|(i%4===2?16:0);simAsk(33,[i,on&127,0,0,0,0,0,0,0,0,0,0,0,0])}}
    if(x.sim_playing())await transport(false);if(n===3&&liveNow().mute&8)for(const d of[1,0])simAsk(77,[2,6,3,d])}
  await nap(200);mark0={p:simAsk(27,[])[3],n0:x.sim_info(8),n1:x.sim_info(9),a:crcOf(2),b:crcOf(3)};les=0;clearInterval(lt);lt=setInterval(follow,150);follow()}
function endLesson(){if(les<0)return;les=-1;clearInterval(lt);box1();alone(false)}
function follow(){const l=LESSON[les];if(!l||!pressing())return;
  if(l.ok()&&(!l.wait||performance.now()-(follow.t||(follow.t=performance.now()))>6000)){follow.t=0;les++;if(les<LESSON.length){follow.b=0;return follow()}clearInterval(lt);ring([]);mem('fm1-lecons',(mem('fm1-lecons')||'')+lesN);lesRows();const q=LESSONS[lesN];
    box1(q.end[0],q.end[1],lesN<3?['Leçon suivante',()=>lesson(lesN+1)]:null,['Terminer',endLesson]);return}
  const lost=l.grid&&!x.sim_info(2),drum=x.sim_info(0)===3;
  if(lost){ring(drum?[9]:['k1']);box1('Reviens à la grille',drum?'Appuie sur SEQ.':"Tourne ALGORITHM jusqu'à la piste 4.",null,['Arrêter',endLesson])}
  else{ring(l.ring());box1(les+1+'/'+LESSON.length+'. '+l.t,l.s,null,['Arrêter',endLesson])}}
const lesRows=()=>$('le-s').replaceChildren(...LESSONS.map((q,n)=>{const b=document.createElement('button');b.className='alt les'+((mem('fm1-lecons')||'').includes(n)?' done':'');b.textContent=q.n;b.onclick=()=>lesson(n);return b}));lesRows();

/* the scene: nothing but the screen and big controls; left by holding the lock */

function scene(dock){
  if(!big){big=$('sc-c').getContext('2d');const g=$('sc-g'),k=$('sc-k'),d=$('sc-d'),a=$('sc-a');
    const pad=(i,p,t)=>{const e=document.createElement('div'),l=document.createElement('i');e.className='pad';e.dataset.i=i;e.append(l);if(t){const s=document.createElement('b');s.textContent=t;s.translate=false;e.append(s)}p.append(e);pads[i]=l;return e};
    ['FX','SEL','ENV','LFO','EDIT','GLO','HOME','SAVE','ARP','SEQ','PLAY','REC'].forEach((n,i)=>pad(i,g,n));
    /* where they are on the machine: MASTER, SELECT, PRESETS, ALGORITHM and the octaves left of the screen, the four KNOBs and the buttons right of it */
    [['MASTER',-1],['SELECT',0],['PRESETS',2],['ALGORITHM',1],['KNOB 1',3],['KNOB 2',4],['KNOB 3',5],['KNOB 4',6]].forEach(([n,e])=>{const q=document.createElement('div'),b=document.createElement('b'),o=document.createElement('i');q.className='dial2';q.dataset.k=e;b.textContent=n;b.translate=false;q.append(o,b);(e<3?a:d).append(q);spin[e]=[o,0]});
    pad(12,a,'OCT-');pad(13,a,'OCT+');
    let w=0,b=0;const W=WX,B=BX,lo=68,hi=839;for(let n=0;n<27;n++){const black=(0x54A>>((n+5)%12))&1,x=black?B[b++]:W[w++],e=pad(14+n,k),W2=black?w-1:w-1,q=W2%8;e.classList.add(black?'bk':'wh');if(W2>7)e.classList.add('up1');e.style.setProperty('--x',(x-3-lo)/(hi-lo)*100+'%');e.style.setProperty('--x2',(black?Math.min(89.500,(q+1)*12.500-5.250):q*12.500+.300)+'%')}
    touchy()}
  if(dock)return;if(page)show(page);if(grey&&$('go'))$('go').click();full=true;docks()}
/* in portrait the big controls are the machine: under the page's own bar, or alone (full) with their lock */
let full=false;const docks=()=>{const up=!document.documentElement.classList.contains('wide'),on=up&&!page&&st.hidden,h=document.documentElement;if(on&&!big)scene(true);sce.hidden=!(full||on);sce.classList.toggle('dock',!full);h.classList.toggle('sc',full);h.classList.toggle('dk',on&&!full);sce.classList.toggle('grey',grey&&!full);
  if(!sce.hidden){leds.forEach(lamp);if(big&&(x||live))draw()}};
/* a pad held or let go, on the simulator or the real FM-1 */
function press(i,d){if(d&&hook&&hook(i))return false;if(d&&grey)return false;const [,,,,cap,set]=hits[i];cap.style.opacity=d?1:0;if(pads[i])pads[i].parentNode.classList.toggle('in',!!d);live?far(i,d):set(d);return true}
function touchy(){const on=new Map(),off=id=>{const o=on.get(id);if(!o)return;on.delete(id);if(o.i!==undefined&&o.i>=0)press(o.i,0)};
  sce.addEventListener('pointerdown',e=>{const p=e.target.closest('.pad'),k=e.target.closest('.dial2');if(p||k)e.preventDefault();
    if(p){const i=+p.dataset.i;on.set(e.pointerId,{i:press(i,1)?i:-1,key:i>13});if(p.hasPointerCapture&&p.hasPointerCapture(e.pointerId))p.releasePointerCapture(e.pointerId)}
    else if(k&&helping)explain('k'+k.dataset.k);else if(k)on.set(e.pointerId,{k:+k.dataset.k,x:e.clientX,y:e.clientY,a:0})});
  sce.addEventListener('pointermove',e=>{const o=on.get(e.pointerId);if(!o)return;
    if(o.k!==undefined){o.a+=e.clientX-o.x-(e.clientY-o.y);o.x=e.clientX;o.y=e.clientY;while(Math.abs(o.a)>=14){const d=Math.sign(o.a);o.a-=14*d;turns[o.k](d);const s=spin[o.k];s[1]+=18*d;s[0].style.transform='rotate('+s[1]+'deg)'}return}
    if(!o.key)return;const t=document.elementFromPoint(e.clientX,e.clientY),p=t&&t.closest('.pad'),i=p?+p.dataset.i:-1;if(i<14||i===o.i)return;if(o.i>=0)press(o.i,0);o.i=press(i,1)?i:-1});
  for(const v of['pointerup','pointercancel'])addEventListener(v,e=>off(e.pointerId));
  const L=$('sc-l');let t=0;const stop=()=>{if(t){clearTimeout(t);t=0;L.classList.remove('go1');say('Maintiens le cadenas pour sortir')}};
  L.onpointerdown=e=>{e.stopPropagation();L.classList.add('go1');t=setTimeout(()=>{t=0;L.classList.remove('go1');[...on.keys()].forEach(off);full=false;docks();fit()},900)};
  L.onpointerup=L.onpointerleave=L.onpointercancel=stop;L.oncontextmenu=e=>e.preventDefault()}
$('sc-b').onclick=()=>scene();
{const b=window.back;window.back=()=>{if(full){say('Maintiens le cadenas pour sortir');return true}if(helping){help(false);return true}if(les>=0){endLesson();return true}return b()}}

/* a MIDI keyboard: its notes go to the FM-1 if it is there (channel 16: the track chosen on it), else to the simulator */
let toFm=()=>false,heard=0;const down1=new Set();
function midiIn(st,a,b){const k=st&0xF0;if(k<0x80||k>0xE0||k===0xA0||k===0xD0||k===0xC0)return;const on=k===0x90&&b>0,note=k===0x90||k===0x80;
  if(note){if(on){if(shut&&!inScale(a))return;down1.add(a)}else if(!down1.delete(a))return;
    if(on&&!heard){heard=1;kbSay()}const i=14+a-53;if(i>13&&i<41){hits[i][4].style.opacity=on?1:0;if(pads[i])pads[i].parentNode.classList.toggle('in',on)}}
  if(!toFm([k|15,a,b])&&x&&!live&&!grey){if(on){voiced=performance.now();if(!ac||ac.state!=='running')sound()}x.sim_midi(k|15,a,b)}}
let kb=null,kbs=new Map(),kbAcc=null;                  /* kb: the Bluetooth one's name; kbs: those the phone gives by USB */
const kbNames=()=>[...(kb?[kb]:[]),...[...kbs.values()].map(q=>q.name)];
const kbSay=t=>{const n=kbNames();$('kb-t').textContent=t||(n.length?(heard?'Connecté : ':'Connecté, joue une note : ')+n.join(', '):'Joue sur la FM-1, ou sur le simulateur, avec un clavier MIDI Bluetooth ou USB.');$('kb-x').hidden=!kb;$('kb-b').textContent=n.length?'Chercher un autre clavier':'Chercher un clavier'};
/* the inputs of the phone but the FM-1's own (its notes sent back to it would not end) */
function inputs(){if(!kbAcc)return;const now=new Map();for(const i of kbAcc.inputs.values())if(i.state==='connected'&&!/fm-?1|felucca|sloop|m-?vave|\bota\b|through/i.test((i.manufacturer||'')+' '+(i.name||''))&&!(notKb&&notKb(i)))now.set(i.id,i);
  for(const [id,i] of kbs)if(!now.has(id))i.onmidimessage=null;for(const [id,i] of now)if(!kbs.has(id)){i.onmidimessage=e=>{const d=e.data;if(d.length>=2)midiIn(d[0],d[1],d[2]|0)};heard=0}
  const had=kbs.size;kbs=now;if(had!==now.size||now.size)kbSay()}
let notKb=null,kbLook=async()=>{                       /* (app.js: by Bluetooth too) */
  if(!navigator.requestMIDIAccess)return kbSay('Ce navigateur ne donne pas accès au MIDI.');
  try{if(!kbAcc){kbAcc=await navigator.requestMIDIAccess();kbAcc.addEventListener('statechange',inputs)}inputs();if(!kbNames().length)kbSay('Aucun clavier trouvé. Branche-le, allume-le, puis recommence.')}catch(e){kbSay('Ce navigateur ne donne pas accès au MIDI.')}};
$('kb-b').onclick=()=>kbLook();kbSay();

/* songs to try, played by the simulator (songs.json: projects, as the FM-1 keeps them) */
const SONGS=@SONGS@,MINE={Synthwave:'100 bpm, basses et cuivres des années 80','Reggae dub':'74 bpm, orgue et basse ronde','Lo-fi':'78 bpm, piano électrique et batterie douce',Amapiano:'112 bpm, percussions et basse profonde','Disco funk':'118 bpm, basse en octaves et cordes',Ambient:'70 bpm, nappes lentes et cloches'};
let song1=-1,songMore=null;
const unb64=t=>Uint8Array.from(atob(t),c=>c.charCodeAt(0)),songOf1=n=>n<SONGS.length?{parts:[SONGS[n].data]}:made1(n);let made1=()=>null,songSaid=null;
/* a song of the lists stops: what was in the simulator comes back (keep: the song stays in its place) */
const fill1=async L=>{for(const [id,d] of L.sort((a,b)=>b[0]-a[0])){let ok=false;for(let k=0;k<25&&!(ok=simPut(d,id));k++)await nap(50);if(!ok)return false}return true};   /* (the song in progress last: a moment, and it is taken) */
async function songEnd(keep){const h=lent;song1=-1;songRows();await transport(false);if(h){if(!keep)await fill1([...h]);lent=null}alone(false);norOut(true)}
let songBusy=false;
async function songPlay(n){if(!x||songBusy)return;songBusy=true;try{if(n===song1)return await songEnd();
  if(live)say('Le direct laisse la place au simulateur');alone(true);sound();past();await transport(false);if(!lent){const m=new Map();for(const id of[0,2,3,4,5])m.set(id,simTake(id));lent=m}
  const P=songOf1(n).parts.map(unb64),all=P.length>1;if(!await fill1([[0,P[0]],...(all?P.map((d,k)=>[2+k,d]):[])])){await songEnd();return say("Ça n'a pas marché : recommence")}
  song1=n;songRows();await nap(200);await transport(true);if(all)simAsk(77,[9,8,0,0,1,1,2,2,3,3])}finally{songBusy=false}}
function songRows(){$('so-s').replaceChildren(...SONGS.map((s,n)=>{const r=document.createElement('div');r.className='row';const t=document.createElement('span'),m=document.createElement('small');t.textContent=s.name;m.textContent=MINE[s.name];t.append(m);
    const q=document.createElement('button');q.className='alt';q.textContent=n===song1?'Arrêter':'Écouter';q.setAttribute('aria-label',(n===song1?'Arrêter':'Écouter')+' '+s.name);q.onclick=()=>songPlay(n);r.append(t,q);if(songMore)r.append(songMore(n,s));return r}));if(songSaid)songSaid()}
songRows();
