// the songs of songs.h, as the FM-1 keeps a project: node songs.js songs.wasm songs.json
const fs=require('fs'),NAMES=['Synthwave','Reggae dub','Lo-fi','Amapiano','Disco funk','Ambient'];
WebAssembly.instantiate(fs.readFileSync(process.argv[2]),{env:new Proxy({},{get:()=>()=>0})}).then(({instance:{exports:g}})=>{
  new Uint8Array(g.memory.buffer).fill(255,g.sim_nor(),g.sim_nor()+0x100000);g.sim_init();for(let i=0;i<120;i++)g.sim_frame();
  fs.writeFileSync(process.argv[3],JSON.stringify(NAMES.map((name,n)=>{const z=g.sim_song(n);return{name,data:Buffer.from(new Uint8Array(g.memory.buffer,g.sim_buf(),z)).toString('base64')}})))});
