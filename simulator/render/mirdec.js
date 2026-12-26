/* the FM-1's screen as it is sent (firmware/src/mirror.c) */
class MirDec{
  constructor(){this.px=new Uint16Array(57600);this.half=new Uint16Array(256);this.st=null;this.bad=false;this.reset()}
  reset(){this.tab=new Uint16Array(64);this.prev=0;this.seq=0;this.bad=false}
  /* a whole message F0 7D 46 4C cmd .. F7: 1 the screen changed, 2 the state, 0 not ours */
  msg(d){
    if(d[1]!==0x7D||d[2]!==0x46||d[3]!==0x4C)return 0;
    if(d[4]===80){this.st=d.slice(5,-1);return 2}
    if(d[4]!==79)return 0;
    if(this.want0){if(d[5])return 0;this.reset()}           /* (asked from the start: what was still on its way is not) */
    if(d[5]!==(this.seq&127)){this.bad=true;return 0}
    this.seq++;this.want0=false;const P=this.px,T=this.tab,E=d.length-1;let i=6,v=this.prev;
    while(i<E){const h=d[i+3],y=d[i]|(h&1)<<7,x=d[i+1]|(h&2)<<6,n=d[i+2]|(h&4)<<5;i+=4;const H=h&16,w=H?120:240,Q=H?this.half:P;let o=H?0:y*240+x;const z=o+n;
      if(x+n>w||y>239){this.bad=true;return 0}
      if(h&8){P.copyWithin(o,o-240,z-240);continue}           /* (builds 107 to 109) */
      while(o<z&&i<E){const t=d[i++];let r;
        if(t<64){v=T[t];Q[o++]=v;continue}
        if(t<112)r=t-63;else if(t>117){const c=t>119?t-119:(t-118)<<7|d[i++];if(H)for(let k=0;k<c;k++,o++)Q[o]=P[(y-2)*240+2*(x+o)];else{P.copyWithin(o,o-240,o-240+c);o+=c}v=Q[o-1];continue}
        else if(t<116){v=(t&3)<<14|d[i]<<7|d[i+1];i+=2;T[(v^v>>5^v>>10)&63]=v;Q[o++]=v;continue}
        else r=(t-116)<<7|d[i++];
        Q.fill(v,o,o+r);o+=r}
      if(o!==z){this.bad=true;return 0}
      if(H)for(let k=0;k<n;k++){const q=y*240+2*(x+k);P[q]=P[q+1]=P[q+240]=P[q+241]=Q[k]}}
    this.prev=v;return 1}
}
