/* ------ held upright, the room above and below the machine: a game and a visualiser to try, and the ways into what the application does ------ */
{const up=$('up'),dn=$('dn'),html=document.documentElement;let off=true,sig0='',born=0,lastG='';
/* above: two pictures, others each time one comes back */
const pick=()=>{const one=game=>{const L=JEUX.map((j,i)=>i).filter(i=>(JEUX[i].g===1)===game&&JEUX[i].n!==lastG);return L[Math.floor(Math.random()*L.length)]};
  up.replaceChildren(...[one(true),one(false)].map((i,k)=>{const j=JEUX[i],b=el('button','hj'),im=el('img'),n=el('b','',j.n);im.src='data:image/webp;base64,'+j.v;im.alt='';n.translate=false;b.append(im,el('small','',k?'Visualiseur':'Mini-jeu'),n);b.onclick=()=>{lastG=j.n;tryJeu(i)};return b}))};
/* below: four ways in */
const I={song:'<path d="M9 18V6l11-2v11"/><circle cx="6.500" cy="18" r="2.500"/><circle cx="17.500" cy="15" r="2.500"/>',abcd:'<rect x="3.500" y="5" width="7" height="6" rx="1.500"/><rect x="13.500" y="5" width="7" height="6" rx="1.500"/><path d="M3.500 16h17M3.500 19h11"/>',bank:'<path d="M4 9v6M8 6v12M12 3.500v17M16 7v10M20 10v4"/>',learn:'<path d="M4 6.500 12 3l8 3.500-8 3.500zM7 8.500V14c2.800 2.300 7.200 2.300 10 0V8.500"/>',save:'<path d="M12 4v10M8 10.500l4 4 4-4M5 19h14"/>'};
let r0=null;const tiles=()=>{const r=!!real(),L=[['song','Créer','Choisis un style, il s\'écrit seul',()=>show('songs')],['abcd','Mon morceau','Les sections et leur ordre',()=>studio('sng')],['bank','Banques','À écouter et installer',()=>studio('bnk')],
    r?['save','Sauvegarder','Une copie de ta FM-1',()=>show('sauve')]:['learn','Apprendre','Quatre leçons courtes',()=>show('ecole')]];r0=r;
  dn.replaceChildren(...L.map(([i,t,s,f],k)=>{const b=el('button','ht');b.style.setProperty('--c',MC[k]);b.innerHTML='<svg class="i" viewBox="0 0 24 24">'+I[i]+'</svg>';b.append(el('b','',t),el('small','',s));b.onclick=f;return b}))};
/* in the middle of the room there is; with too little, or a page, a lesson, the studio: away */
const place1=()=>{const o=!x||!born||performance.now()-born<5000||html.classList.contains('wide')||page||!st.hidden||!$('jx-in').hidden||helping||les>=0||Z.k>1.02||!real()&&grey;if(o){if(!off){up.hidden=dn.hidden=true;off=true}return}
  if(real()!==!!r0||r0===null)tiles();const sig=[innerWidth,innerHeight,Z.s,Z.y,$('alert').hidden,html.className,html.lang].join();if(!off&&sig===sig0)return;sig0=sig;if(off)pick();const s=$('stage').getBoundingClientRect(),m=273*Z.s,c=s.top+s.height/2+Z.y,al=$('alert'),t0=Math.max(s.top,al.hidden?0:al.getBoundingClientRect().bottom+6);up.hidden=dn.hidden=false;off=false;
  const one=(e,a,b)=>{e.classList.remove('few');if(b-a<e.offsetHeight+8)e.classList.add('few');const h=e.offsetHeight,ok=b-a>=h+4;e.style.visibility=ok?'':'hidden';e.style.top=Math.round((a+b-h)/2)+'px'};one(up,t0,c-m);one(dn,c+m,s.bottom)};
setInterval(()=>{if(document.hidden)return;if(x&&!born)born=performance.now();place1()},500);
addEventListener('resize',()=>setTimeout(place1));{const h=show;show=id=>{h(id);place1()}}{const f=studioOff;studioOff=()=>{f();place1()}}}
