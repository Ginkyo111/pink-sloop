
/* ------ songs made here (gen.js): what is asked, the song that comes, those one keeps ------ */
let made=null,mineRows=()=>{},madeSay=()=>{},sendMade=null,maker=null;
{const NOTE=['C','C#','D','D#','E','F','F#','G','G#','A','A#','B'],W=(()=>{try{return JSON.parse(mem2('fm1-idee'))||{}}catch(e){return{}}})(),keepW=()=>mem2('fm1-idee',JSON.stringify(W));
const opts=(s,L)=>{s.replaceChildren(...L.map(([v,t,own])=>{const o=new Option(t,v);if(own)o.translate=false;return o}))},sel=(label,L,k,f)=>{const l=el('label','',label),s=el('select');opts(s,L);s.value=W[k]===undefined?L[0][0]:W[k];if(s.selectedIndex<0)s.selectedIndex=0;s.onchange=()=>{W[k]=s.value;keepW();if(f)f()};l.append(s);return[l,s]};
const ss=$('mg-s');ss.append(new Option('Au hasard',''));for(const g of[...new Set(GEN.ALL.map(s=>s.g))]){const o=el('optgroup');o.label=tr(g);for(const s of GEN.ALL.filter(s=>s.g===g)){const q=new Option(s.n,s.n);q.translate=false;o.append(q)}ss.append(o)}
ss.value=W.style||'';if(ss.selectedIndex<0)ss.value='';ss.onchange=()=>{W.style=ss.value;keepW()};
const put1=(id,names,k,d)=>{if(W[k]===undefined)W[k]=d;const s=seg(names,W[k],i=>{W[k]=i;keepW()});s.id=id;$(id).replaceWith(s)};
put1('mg-m',['Selon le style','Sombre','Lumineux'],'mood',0);put1('mg-e',['Calme','Moyenne','Forte'],'force',1);put1('mg-w',['Boucle','Morceau entier'],'whole',1);
/* its own simulator: the one that is heard goes on */
const shop=async()=>{if(maker)return maker;const m=(await WebAssembly.instantiate(bytes,{})).instance.exports;new Uint8Array(m.memory.buffer).fill(255,m.sim_nor(),m.sim_nor()+0x100000);m.sim_init();for(let i=0;i<130;i++)m.sim_frame();return maker=m};
let filled=false;$('mg-p').parentNode.ontoggle=async()=>{if(filled)return;filled=true;const m=await shop(),S=GEN.sounds(m),K=GEN.kits(m),auto=['','Selon le style'],box=$('mg-p');
  const snd=()=>{const L=[auto];for(const n in S)L.push([n,n,1]);return L},two=(...c)=>{const d=el('div','two');d.append(...c);return d};
  box.append(two(sel('Tempo',[auto,...Array.from({length:29},(_,i)=>[50+i*5,50+i*5+' bpm',1])],'bpm')[0],sel('Tonalité',[auto,...NOTE.map((n,i)=>[i,n,1])],'key')[0]),
    two(sel('Batterie',[auto,...K.map(n=>[n,n,1])],'kit')[0],sel('Basse',snd(),'s0')[0]),two(sel('Accords',snd(),'s1')[0],sel('Mélodie',snd(),'s2')[0]));
  const l=el('label','lg','Place de la mélodie');box.append(l);const s=seg(['Aucune','Discrète','Présente'],W.tune===undefined?1:W.tune,i=>{W.tune=i;keepW()});box.append(s)};
const rnd=()=>1+Math.floor(Math.random()*1e6),b64s=d=>{let s='';for(let i=0;i<d.length;i+=8192)s+=String.fromCharCode(...d.subarray(i,i+8192));return btoa(s)};
let busy=false;
async function make(o){if(busy||!x)return;busy=true;$('mg-b').disabled=true;try{const m=await shop();await nap(20);const s=GEN.write(o),D=GEN.bake(m,s),minor=!/maj|lyd|mix/.test(s.mode);if(song1===1000)await songEnd();
    made={name:o.name,sub:NOTE[s.key]+(minor?'m':'')+', '+s.bpm+' bpm',parts:D.map(b64s),o:{...o,key:s.key,bpm:s.bpm}};madeSay();$('mg-r').scrollIntoView({block:'nearest',behavior:'smooth'});await songPlay(1000)}
  catch(e){say("Ça n'a pas marché : "+(e.message||e))}busy=false;$('mg-b').disabled=false}
$('mg-b').onclick=()=>{const style=W.style||GEN.ALL[Math.floor(Math.random()*GEN.ALL.length)].n;
  make({style,name:style,mood:W.mood,force:W.force,whole:!!W.whole,bpm:+W.bpm||0,key:W.key===undefined||W.key===''?-1:+W.key,kit:W.kit||-1,snd:[W.s0||'',W.s1||'',W.s2||''],tune:W.tune===undefined?1:W.tune,seeds:{h:rnd(),d:rnd(),b:rnd(),c:rnd(),l:rnd()}})};
let mine=[];try{mine=JSON.parse(mem2('fm1-creations'))||[]}catch(e){}const save=()=>{try{localStorage.setItem('fm1-creations',JSON.stringify(mine));return true}catch(e){return false}};
made1=n=>n===1000?made:mine[n-1001];
const hearB=n=>{const b=el('button','alt',song1===n?'Arrêter':'Écouter');b.onclick=()=>songPlay(n);return b};
/* in the studio, on the simulator: in the place of what was there */
const open1=n=>twice2(el('button','alt','Ouvrir dans le studio'),'Remplacer le morceau du simulateur ?',async()=>{if(song1!==n)await songPlay(n);await songEnd(true);studio('motif')});
madeSay=()=>{const z=$('mg-r');z.hidden=!made;if(!made)return;const n=1000,h=el('div','row'),s=el('span'),nm=el('i','',made.name);nm.translate=false;s.append(nm,el('small','',made.sub));s.lastChild.translate=false;h.append(s,hearB(n));
  const again=el('div','again');again.append(el('span','s','Refaire'));for(const [k,t] of[['d','Batterie'],['b','Basse'],['c','Accords'],['l','Mélodie']]){const b=el('button','alt',t);b.onclick=()=>make({...made.o,seeds:{...made.o.seeds,[k]:rnd()}});again.append(b)}
  const kp=el('button','alt',made.kept?'Gardé':'Garder');kp.disabled=!!made.kept;kp.onclick=()=>{if(mine.length>=40)return say('La liste est pleine : efface une création');mine.unshift({name:made.name,sub:made.sub,parts:made.parts,o:made.o});if(song1>1000)song1++;if(!save()){mine.shift();return say('Plus de place sur le téléphone')}made.kept=true;madeSay();mineRows()};
  const two=el('div','two');two.append(kp);if(!real())two.append(open1(n));z.replaceChildren(h,again,two);if(sendMade)z.append(sendMade(made))};
mineRows=()=>{$('mg-z').hidden=!mine.length;$('mg-l').replaceChildren(...mine.map((q,i)=>{const n=1001+i,r=el('div','row'),s=el('span'),nm=el('i','',q.name);nm.translate=false;s.append(nm,el('small','',q.sub));s.lastChild.translate=false;r.append(s,hearB(n));
  const d=el('details','more');d.append(el('summary','','Renommer, ouvrir, effacer'));let f=false;d.ontoggle=()=>{if(f||!d.open)return;f=true;const l=el('label','','Nom'),t=el('input');t.type='text';t.maxLength=40;t.value=q.name;t.onchange=()=>{q.name=t.value.trim()||q.name;save();nm.textContent=q.name};l.append(t);
    const two=el('div','two');if(!real())two.append(open1(n));two.append(twice2(el('button','alt','Effacer'),'Effacer pour de bon ?',async()=>{if(song1>1000)await songEnd();mine.splice(i,1);save();mineRows()}));d.append(l,two);if(sendMade)d.append(sendMade(q))};r.append(d);return r}))};
let was9=-1;songSaid=()=>{if(was9===song1)return;was9=song1;const B=$('mg-r').querySelector('.row>.alt');if(B)B.textContent=song1===1000?'Arrêter':'Écouter';[...$('mg-l').children].forEach((r,i)=>r.querySelector(':scope>.alt').textContent=song1===1001+i?'Arrêter':'Écouter')};
mineRows()}
