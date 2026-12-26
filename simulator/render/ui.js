/* the pages beside the machine: one at a time, the machine keeps the room that is left; seen: what to refresh as each opens */
const seen={},SHEET={fm1:'s-fm1',son:'rel',sauve:'s-sauve',maj:'maj',reg:'s-reg'};let page='',locked=()=>false;
function show(id){if(page&&locked())return say('Patiente, la FM-1 travaille');page=id===page?'':id;for(const k in SHEET){const s=$(SHEET[k]),b=$('t-'+k);if(!s)continue;s.hidden=k!==page;b.classList.toggle('sel',k===page);b.setAttribute('aria-expanded',k===page)}
  document.documentElement.classList.toggle('open',!!page);if(page){$(SHEET[page]).scrollTop=0;(seen[page]||(()=>{}))()}fit()}
for(const b of $('bar').children)b.onclick=()=>show(b.id.slice(2));
for(const b of document.querySelectorAll('.sheet header .x'))b.onclick=()=>show(page);
window.back=()=>{if(Z.k>1.02){zoom(1,innerWidth/2,innerHeight/2);return true}if(!page)return false;show(page);return true};      /* (the phone's own back button) */
addEventListener('keydown',e=>{if(e.key==='Escape')back()});
function sw(id,on){$(id).setAttribute('aria-checked',!!on)}
