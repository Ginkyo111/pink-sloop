// the trial, in the app's own page (Chrome's remote debugging): the pages' update, then a whole flash of the make-believe FM-1
import { execSync } from 'node:child_process';
import { readFileSync } from 'node:fs';
const N = +process.argv[2], sha = process.argv[3], repo = 'https://github.com/Ginkyo111/pink-sloop/releases/download/';
const sleep = (ms) => new Promise((r) => setTimeout(r, ms));
async function page() {
  for (let i = 0; i < 40; i++) {
    try {
      const t = (await (await fetch('http://localhost:9222/json')).json()).find((t) => t.type === 'page' && t.url.startsWith('https://localhost'));
      if (t) {
        const ws = new WebSocket(t.webSocketDebuggerUrl); await new Promise((ok, no) => { ws.onopen = ok; ws.onerror = no; });
        let id = 0; const wait = new Map(); ws.onmessage = (m) => { const d = JSON.parse(m.data); if (wait.has(d.id)) wait.get(d.id)(d); };
        return (e) => new Promise((ok) => { wait.set(++id, (d) => ok(d.result?.exceptionDetails ? 'ERREUR ' + JSON.stringify(d.result.exceptionDetails).slice(0, 400) : d.result?.result?.value));
          ws.send(JSON.stringify({ id, method: 'Runtime.evaluate', params: { expression: e, awaitPromise: true, returnByValue: true, userGesture: true } })); });
      }
    } catch (_) {}
    await sleep(1000);
  }
  throw new Error('no page');
}
let ev = await page();
const info = "Capacitor.nativePromise('Maj','info',{}).then(JSON.stringify)";
console.log('TRY info', await ev(info), await ev('navigator.userAgent'));
console.log('TRY refused', await ev("Capacitor.nativePromise('Maj','get',{url:'https://example.com/x',sha256:'" + '0'.repeat(64) + "'}).then(()=>'NO',e=>'yes: '+e.message)"),
  '|', await ev(`Capacitor.nativePromise('Maj','install',{url:'${repo}apk-${N}/www-1.zip',sha256:'${'0'.repeat(64)}',version:${N + 1}}).then(()=>'NO',e=>'yes: '+e.message)`));
console.log('TRY newer pages', await ev(`window.OLD=1;Capacitor.nativePromise('Maj','install',{url:'${repo}apk-${N}/www-1.zip',sha256:'${sha}',version:${N + 1}}).then(()=>Capacitor.nativePromise('Maj','apply',{})).then(()=>'applied',e=>e.message)`));
await sleep(9000); ev = await page();
console.log('TRY after', await ev(info), 'fresh page:', await ev('!window.OLD'), 'started:', await ev('!!x&&ac.state'), 'finish:', await ev("fetch('f/b3.webp').then(r=>r.status)"));
await ev("localStorage.setItem('fm1-copie','0')");      // (no copy by itself in the middle of the trial)
console.log('TRY midi', await ev("navigator.requestMIDIAccess({sysex:true}).then(m=>JSON.stringify([...m.inputs.values()].map(i=>i.name+' '+i.state)),e=>String(e))"));
await ev("page==='maj'||show('maj')"); await sleep(4000);
const hash = "(async()=>live?[...new Uint8Array(await crypto.subtle.digest('SHA-256',live.slice().buffer))].map(b=>b.toString(16).padStart(2,'0')).join(''):'not live')()";
console.log('TRY studio offered', await ev("(page&&show(page),new Promise(k=>setTimeout(()=>k(!$('bid').hidden),900)))")); await ev("$('bi-b').click();localStorage.setItem('fm1-stu','non');show('maj')"); await sleep(1500);
console.log('TRY at first', await ev("$('dev').className+' / eye '+(!$('eye').hidden)+' / live '+!!live"));
await ev("$('eye').click()"); await sleep(6000); let seen = ''; const due = readFileSync('simulator/android/fake/mirror.sha256', 'utf8').trim();
for (let i = 0; i < 40 && seen !== due; i++) { seen = await ev(hash); await sleep(250); }          // (the recording is played again and again: caught at its end)
console.log('TRY live', seen === due ? 'THE SAME PICTURE' : seen);
execSync('adb exec-out screencap -p > try-1.png');
console.log('TRY panel', await ev("$('mh').textContent+' / '+$('ms').value+' / '+[...$('mk').children].map(l=>l.className+' '+l.textContent).join(', ')+' / '+$('mb').textContent"));
const there = "$('mc').textContent+' / '+$('fs').className";
console.log('TRY there', await ev(there));
const sh = (c) => execSync('adb shell ' + c).toString().trim();
// a file of one's own, while the live picture runs: the firmware the make-believe FM-1 compares with
const fw = execSync('unzip -p fake-debug.apk assets/pink-sloop.fwsc', { maxBuffer: 1 << 24 }).toString('base64');
await ev(`(async()=>{const d=new DataTransfer();d.items.add(new File([Uint8Array.from(atob('${fw}'),c=>c.charCodeAt(0))],'essai.fwsc'));$('mf').files=d.files;await $('mf').onchange()})()`);
console.log('TRY imported', await ev("$('mt').textContent+' / '+$('ms').value"), 'live:', await ev('!!live'));
await ev("($('mz').hidden?$('mb'):$('mz')).click();$('mb').click()");
let last = '';
for (let i = 0; i < 600; i++) {
  const t = await ev("$('mt').textContent"), k = String(t).replace(/\d+ %/, 'N %');
  if (k !== last) console.log('TRY flash', last = k);
  if (!(await ev('flashing'))) break;
  await sleep(500);
}
await sleep(5000); console.log('TRY after the flash', await ev(there), 'live:', await ev('!!live'));
const tel = (m, o) => ev(`Capacitor.nativePromise('Tel','${m}',${JSON.stringify(o || {})}).then(JSON.stringify,e=>'refused: '+e.message)`);
console.log('TRY phone', await tel('state'));
for (const o of [{ turn: 'portrait' }, { turn: 'auto' }, { stay: true }, { stay: false }]) console.log('TRY power', JSON.stringify(o), await tel('power', o));
for (const v of ['0', '1']) { sh('settings put global persist.sys.oplus.otg_support ' + v); console.log('TRY OTG ' + v, JSON.parse(await tel('state')).otg); }
sh('settings delete global persist.sys.oplus.otg_support');
const prises = (m, o) => ev(`Capacitor.nativePromise('Prises','${m}',${JSON.stringify(o || {})}).then(JSON.stringify,e=>'refused: '+e.message)`);
const clav = (m, o) => ev(`Capacitor.nativePromise('Clavier','${m}',${JSON.stringify(o || {})}).then(JSON.stringify,e=>'refused: '+e.message)`);
console.log('TRY notes', await tel('notes', { text: '{"a":{"t":"é"}}' }), await tel('notes'), 'share', await tel('share', { data: '{}', file: 'Mon tube - FM-1.json', dry: true }), 'log', (await tel('log')).length);
sh('pm grant io.github.ginkyo111.pinksloop android.permission.BLUETOOTH_SCAN'); sh('pm grant io.github.ginkyo111.pinksloop android.permission.BLUETOOTH_CONNECT');
console.log('TRY keyboard scan', await clav('scan'), 'connect', await clav('connect', { id: '00:11:22:33:44:55' }), 'close', await clav('close'));
console.log('TRY save', await tel('save', { name: 'FM-1 essai.json', data: '{"é":1}' }), await tel('saves'), await tel('read', { name: 'FM-1 essai.json' }), await tel('save', { name: '../x.json', data: 'a' }), '|', sh('ls "/sdcard/Download/Pink\\ Sloop/" || true'));
await ev("$('t-reg').click()"); await sleep(600); const pg = "page"; console.log('TRY page', await ev(pg)); execSync('adb exec-out screencap -p > try-2.png'); sh('input keyevent 4'); await sleep(1200); console.log('TRY back', JSON.stringify(await ev(pg)), 'hidden:', await ev('document.hidden'));
console.log('TRY settings', await tel('open', { what: 'otg' })); await sleep(3000); console.log('TRY settings there', sh('dumpsys activity activities | grep -m1 -E "topResumedActivity|ResumedActivity"')); sh('am start -n io.github.ginkyo111.pinksloop/.MainActivity'); await sleep(2500);
await ev("page==='maj'||show('maj')"); await sleep(1500);
const wake = () => sh('am start -n io.github.ginkyo111.fakefm1/.Wake');
sh('pm disable-user --user 0 io.github.ginkyo111.fakefm1'); await sleep(10000); console.log('TRY silent', await ev(there));   // still listed, answers nothing
sh('pm enable io.github.ginkyo111.fakefm1'); wake(); await sleep(8000); console.log('TRY speaks again', await ev(there));
execSync('adb uninstall io.github.ginkyo111.fakefm1'); await sleep(4000); console.log('TRY unplugged', await ev(there));       // its port goes
execSync('adb install -g fake-debug.apk'); wake();
for (let i = 0; i < 30 && !/ ok/.test(await ev(there)); i++) await sleep(2000);                        // (a virtual phone is slow to list it)
console.log('TRY plugged again', await ev(there));
await sleep(4000);
const son = (m, o) => ev(`Capacitor.nativePromise('Son','${m}',${JSON.stringify(o || {})}).then(JSON.stringify,e=>'refused: '+e.message)`);
console.log('TRY sound page', await ev("[...$('rs').options].map(o=>o.value).join()+' / '+$('rs').value+' / '+(String($('rb').onclick).includes('sonStart')?'its own button':'THE OLD BUTTON')"));
console.log('TRY sound, no USB', await son('start', { out: 'speaker' }));
await ev("window.TAPE='';Capacitor.nativeCallback('Son','addListener',{eventName:'tape'},m=>{TAPE=JSON.stringify(m)})");
console.log('TRY sound, trial', await son('start', { out: 'speaker', trial: true }));
await sleep(2000); console.log('TRY record', await son('record', { on: true }));
for (let i = 0; i < 4; i++) { await sleep(3000); console.log('TRY sound', await son('state')); }
console.log('TRY record, stopped', await son('record', { on: false })); await sleep(2500);
const L = JSON.parse(await prises('list')).list, id = L[0] && L[0].id; console.log('TRY takes', JSON.stringify(L));
const pk = JSON.parse(await prises('peaks', { id, n: 40 })); console.log('TRY peaks', pk.peaks && pk.peaks.length, pk.seconds, 'cut', await prises('cut', { id, from: 1, to: 4.5 }), 'light', await prises('share', { id, light: true, dry: true }), 'whole', await prises('share', { id, light: false, dry: true }), 'bad', await prises('peaks', { id: '999999' }));
console.log('TRY heard', await ev(`new Promise(k=>{const a=new Audio(Capacitor.convertFileSrc(${JSON.stringify(L[0] ? L[0].url : '')}));a.onerror=()=>k('error '+(a.error&&a.error.message));a.muted=true;a.oncanplay=()=>{a.oncanplay=null;a.currentTime=5};a.onseeked=()=>{a.play();setTimeout(()=>k(a.duration.toFixed(2)+' s, at '+a.currentTime.toFixed(2)),1000)}})`));
const L2 = JSON.parse(await prises('list')).list; console.log('TRY cut one', JSON.stringify(L2[0]), 'removed', await prises('remove', { id: L2[0].id }), JSON.parse(await prises('list')).list.length); console.log('TRY shared files', sh('run-as io.github.ginkyo111.pinksloop ls -l cache/partage || true').replace(/\n/g, ' '));
console.log('TRY recording', await ev('TAPE'), '|', sh('ls -l "/sdcard/Music/Pink\\ Sloop/" || true').replace(/\n/g, ' '));
const bg = () => sh('dumpsys activity services io.github.ginkyo111.pinksloop | grep -E "isForeground|foregroundId|types" || true').replace(/\s+/g, ' ');
sh('input keyevent 3'); await sleep(3000); const s1 = JSON.parse(await son('state'));                                  // Home: the app goes behind
await sleep(20000); const s2 = JSON.parse(await son('state'));
console.log('TRY behind', await ev('document.hidden'), 'played', ((s2.out - s1.out) / s2.rate).toFixed(1), 's of 20; dry', s2.dry - s1.dry, '|', bg());
sh('input keyevent 26'); await sleep(15000); const s3 = JSON.parse(await son('state')); sh('input keyevent 224'); sh('wm dismiss-keyguard');
console.log('TRY screen off, played', ((s3.out - s2.out) / s3.rate).toFixed(1), 's of 15');
sh('am start -n io.github.ginkyo111.pinksloop/.MainActivity'); await sleep(3000); console.log('TRY in front', await ev('!document.hidden'));
await son('stop'); console.log('TRY sound, stopped', await son('state'));
console.log('TRY banks', await ev("(async()=>{try{const L=JSON.parse(new TextDecoder().decode(await bankGet('index.json'))).packs;let n=0;for(const p of [L[0],L[20],L[L.length-1]]){const b=new Uint8Array(await bankGet(p.file,p.sha));if(b.length===p.size)n++}return L.length+' packs, '+n+' of 3 fetched and right'}catch(e){return 'refused: '+e.message}})()"));
console.log('TRY end', await ev(there));
await ev("$('mi').click()"); await sleep(5000);                 // the phone's own file list opens
console.log('TRY files', sh('dumpsys activity activities | grep -m1 -E "topResumedActivity|ResumedActivity"'));
console.log('TRY corners', JSON.parse(await tel('state')).corner, await ev("getComputedStyle(document.documentElement).getPropertyValue('--K')"));
// the studio and the film, on the simulator
sh('input keyevent 4'); await sleep(1500); await ev("alone(true)"); await sleep(1500); await ev("studio('motif')"); await sleep(4000);
console.log('TRY studio', await ev("$('st-w').textContent+' / '+S.names.join()+' / '+S.steps[S.tr].filter(Boolean).length+' steps, on '+real()")); execSync('adb exec-out screencap -p > try-3.png');
console.log('TRY a step written', await ev("(async()=>{const s=await stepIn(3,1);s.on^=8;await stepOut(3,1,s);return (await stepIn(3,1)).on===s.on})()"));
for (const t of ['son', 'mix', 'smp']) { console.log('TRY studio,', t, await ev(`tabTo('${t}').then(()=>box2.querySelectorAll('button').length+' buttons',e=>'failed: '+e.message)`)); await sleep(800); }
await ev('studioOff()'); await ev("page==='songs'||show('songs')"); await sleep(600); await ev("$('mg-s').value='House';$('mg-s').onchange();$('mg-b').click()"); await sleep(9000);
console.log('TRY a song made', await ev("made?made.name+' '+made.sub+', '+made.parts.length+' parts, playing '+x.sim_playing():'none'")); await ev("show('songs')"); await sleep(2500); console.log('TRY put back', await ev("!lent&&song1===-1"));
await ev("alone(true)"); console.log('TRY kept', await ev("norOut(true).then(()=>nap(1500)).then(()=>bank('readonly',s=>s.get(0))).then(d=>d.map(p=>p.length).join(),e=>'failed: '+e)"));
console.log('TRY codecs', await ev("codecs(720,1280,44100).then(c=>c?c.v.codec+' '+c.a.codec:'none',e=>'failed: '+e)"));
const t0 = Date.now(); await ev("film.s=0;$('vd-m').value='s';$('vd-t').value='Essai';$('vd-b').click()"); for (let i = 0; i < 150 && await ev('film.busy'); i++) await sleep(2000);
console.log('TRY film', ((Date.now() - t0) / 1000).toFixed(0), 's', await ev("$('vd-o').textContent"), await ev("film.out?new Promise(k=>{const v=document.createElement('video');v.muted=true;v.onerror=()=>k('does not open: '+(v.error&&v.error.message));v.onloadeddata=()=>k(v.videoWidth+'x'+v.videoHeight+', '+v.duration.toFixed(1)+' s');v.src=URL.createObjectURL(new Blob([film.out],{type:'video/mp4'}));v.load()}):'none'"));
console.log('TRY film sound', await ev("film.out?(t=>/mp4a/.test(t)?'aac':/Opus/.test(t)?'opus':'?')(String.fromCharCode(...film.out.subarray(0,60000).filter(v=>v>31&&v<127))):'none'"), await ev("LOG.filter(l=>/aac/.test(l)).join()"));
console.log('TRY film kept', await ev("film.out?(async()=>{const b=film.out;await tel1('film',{op:'start'});for(let o=0;o<b.length;o+=393216){let s='';const q=b.subarray(o,o+393216);for(let i=0;i<q.length;i+=8192)s+=String.fromCharCode(...q.subarray(i,i+8192));await tel1('film',{op:'add',data:btoa(s)})}return JSON.stringify(await tel1('film',{op:'end',file:'Essai é.mp4',type:'video/mp4',dry:true}))+' of '+b.length})().catch(e=>'refused: '+e.message):'none'".replaceAll('tel1(', "Capacitor.nativePromise('Tel',")), sh('ls -l "/sdcard/Movies/Pink\\ Sloop/" || true').replace(/\n/g, ' '));
console.log('TRY a MIDI file', await tel('share', { b64: 'TVRoZP/+', file: 'a.mid', type: 'audio/midi', dry: true }), sh('run-as io.github.ginkyo111.pinksloop od -An -tx1 cache/partage/a.mid || true').trim());
await ev('alone(false)');
// other languages, then night: last, a virtual phone was seen to die of it
sh('input keyevent 4'); await sleep(1500);
for (const l of ['fr', 'ar']) { await ev(`$('lg').value='${l}';$('lg').onchange()`); console.log('TRY language', l, await ev("$('t-reg').textContent+' / '+$('mc').textContent")); }
await ev("$('lg').value='';$('lg').onchange()"); console.log('TRY language, the phone\'s', await ev("navigator.language+' / '+$('t-reg').textContent"));
await ev("$('sky').children[2].click()"); await sleep(15000); console.log('TRY night', await Promise.race([ev('dk'), sleep(5000).then(() => 'NO ANSWER')]));
process.exit(0);
