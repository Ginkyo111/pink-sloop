/* day and night as outside: the sun's height where the time zone's town is (no position asked for), looked at twice a minute */
const TOWNS='@TOWNS@';
const town=(()=>{let z='';try{z=Intl.DateTimeFormat().resolvedOptions().timeZone||''}catch(e){}
  z={'Asia/Calcutta':'Asia/Kolkata','Asia/Saigon':'Asia/Ho_Chi_Minh','Asia/Katmandu':'Asia/Kathmandu','Asia/Rangoon':'Asia/Yangon','Europe/Kiev':'Europe/Kyiv','America/Buenos_Aires':'America/Argentina/Buenos_Aires','Atlantic/Faeroe':'Atlantic/Faroe','America/Godthab':'America/Nuuk'}[z]||z;
  const i=TOWNS.indexOf(';'+z+':');if(z&&i>=0){const p=TOWNS.slice(i+z.length+2).split(';')[0].split(',');return{y:+p[0],x:+p[1]}}
  const n=new Date().getFullYear(),a=-new Date(n,0,1).getTimezoneOffset(),b=-new Date(n,6,1).getTimezoneOffset();return{y:a===b?15:a<b?45:-35,x:Math.min(a,b)/4}})();
/* the sun's height in degrees at t (ms) */
function sun(t){const R=Math.PI/180,d=t/864e5-10957.5,g=(357.529+.98560028*d)*R,q=280.459+.98564736*d,l=(q+1.915*Math.sin(g)+.02*Math.sin(2*g))*R,e=23.439*R,
  ra=Math.atan2(Math.cos(e)*Math.sin(l),Math.cos(l)),dec=Math.asin(Math.sin(e)*Math.sin(l)),h=((18.697374558+24.06570982441908*d)*15+town.x)*R-ra;
  return Math.asin(Math.sin(town.y*R)*Math.sin(dec)+Math.cos(town.y*R)*Math.cos(dec)*Math.cos(h))/R}
let forced=null,dk=0;                                  /* forced: day (0) or night (1) by hand, until the next touch or the next start */
const sky=t=>{const k=Math.max(0,Math.min(1,(4-sun(t))/11));return k*k*(3-2*k)};         /* full day over 4 degrees, full night under -7 */
function dusk(){const k=forced===null?sky(Date.now()):forced;if(Math.abs(k-dk)<.004&&k%1)return;if(k===dk)return;dk=k;nm=k>0;
  const s=document.documentElement;s.style.setProperty('--d',k.toFixed(3));s.classList.toggle('dark',nm);leds.forEach((l,i)=>l.v>=0&&lamp(l,i))}
/* the next sunrise or sunset, as "coucher du soleil vers 16:58" */
function next(){const now=Date.now(),up=sun(now)>-.83;for(let m=1;m<1440;m++)if(sun(now+m*6e4)>-.83!==up)
  return(up?'coucher':'lever')+' du soleil vers '+new Date(now+m*6e4).toLocaleTimeString('fr-FR',{hour:'2-digit',minute:'2-digit'});return up?'le soleil ne se couche pas':'le soleil ne se lève pas'}
setInterval(dusk,30000);document.addEventListener('visibilitychange',()=>{if(!document.hidden)dusk()});
seen.reg=()=>{for(const b of $('sky').children)b.classList.toggle('on',b.dataset.k===(forced===null?'':''+forced));const n=next();$('sky-t').textContent=forced===null?n[0].toUpperCase()+n.slice(1)+", d'après ton fuseau horaire.":'Garde '+(forced?'la nuit':'le jour')+" jusqu'à la prochaine ouverture."};
for(const b of $('sky').children)b.onclick=()=>{forced=b.dataset.k===''?null:+b.dataset.k;dusk();seen.reg()};
