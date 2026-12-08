/* Focused browser checks for native UI preview. Valid save is intercepted. */
const assert=require('node:assert/strict');
const fs=require('node:fs'),os=require('node:os'),path=require('node:path'),net=require('node:net');
const {spawn}=require('node:child_process');
const sleep=ms=>new Promise(r=>setTimeout(r,ms));
const base=process.env.STUDIO_URL||'http://127.0.0.1:8767';
const edge=process.env.STUDIO_EDGE||'C:\\Program Files (x86)\\Microsoft\\Edge\\Application\\msedge.exe';
async function wait(fn,label,ms=25000){const end=Date.now()+ms;let last;while(Date.now()<end){try{if(await fn())return}catch(e){last=e}await sleep(150)}throw Error(label+(last?': '+last.message:''))}
async function port(){const s=net.createServer();await new Promise(r=>s.listen(0,'127.0.0.1',r));const p=s.address().port;await new Promise(r=>s.close(r));return p}
(async()=>{
 const dir=fs.mkdtempSync(path.join(os.tmpdir(),'studio-native-ui-qa-')),p=await port(),checks=[],errors=[];
 const proc=spawn(edge,['--headless=new','--window-size=1440,1000','--use-angle=swiftshader','--enable-unsafe-swiftshader','--no-first-run','--disable-extensions','--remote-debugging-address=127.0.0.1','--remote-debugging-port='+p,'--user-data-dir='+dir,'about:blank'],{stdio:'ignore',windowsHide:true});let sock;
 proc.on('error',e=>errors.push(e.message));
 try{
  let target;await wait(async()=>{const r=await fetch('http://127.0.0.1:'+p+'/json/list');target=(await r.json()).find(x=>x.type==='page');return !!target},'Edge debugging target');
  sock=new WebSocket(target.webSocketDebuggerUrl);await new Promise((ok,fail)=>{sock.addEventListener('open',ok,{once:true});sock.addEventListener('error',fail,{once:true})});
  let seq=0;const pending=new Map();sock.addEventListener('message',e=>{const m=JSON.parse(e.data);if(m.id){const cb=pending.get(m.id);if(cb){pending.delete(m.id);m.error?cb.reject(Error(m.error.message)):cb.resolve(m.result)}}else if(m.method==='Runtime.exceptionThrown')errors.push(m.params.exceptionDetails.text)});
  const cdp=(method,params={})=>new Promise((resolve,reject)=>{const id=++seq;pending.set(id,{resolve,reject});sock.send(JSON.stringify({id,method,params}));setTimeout(()=>{if(pending.delete(id))reject(Error('CDP timeout '+method))},15000).unref()});
  const ev=async expression=>{const r=await cdp('Runtime.evaluate',{expression,returnByValue:true,awaitPromise:true,userGesture:true});if(r.exceptionDetails)throw Error(r.exceptionDetails.exception?.description||r.exceptionDetails.text);return r.result.value};
  const expect=async (expression,label)=>{await wait(()=>ev(expression),label);checks.push(label);console.log('PASS '+label)};
  const click=async label=>ev('Array.from(document.querySelectorAll("button")).find(x=>x.textContent.trim()==='+JSON.stringify(label)+').click()');
  const win='document.querySelector(".native-resource-window")',skin='document.querySelector(".native-skin")';
  const selectApplet=async key=>ev('(()=>{const input=document.querySelector("input[placeholder=\\"Find window by ID or title\\"]");input.value='+JSON.stringify(key.split(':')[0])+';input.dispatchEvent(new Event("input",{bubbles:true}));const b=Array.from(document.querySelectorAll(".ui-list .file-row")).find(x=>x.textContent.includes('+JSON.stringify(key)+'+" |"));if(!b)throw Error("Missing applet");b.click();return true})()');
  const setState=async state=>ev('(()=>{let s=document.querySelector("[aria-label=\\"Native button state\\"]");s.value='+JSON.stringify(state)+';s.dispatchEvent(new Event("change"));return true})()');
  const visual=key=>'Array.from(document.querySelectorAll(".native-control-visual")).find(n=>n.dataset.control==='+JSON.stringify(key)+')';
  const ready=key=>win+'?.dataset.applet==='+JSON.stringify(key)+' && '+skin+'?.dataset.skinReady==="true" && '+skin+'.complete && '+skin+'.naturalWidth>0';
  await cdp('Runtime.enable');await cdp('Page.enable');await cdp('Page.navigate',{url:base+'/#world-minimap'});
  await expect('Array.from(document.querySelectorAll("select")).some(n=>n.getAttribute("aria-label")==="Minimap world"&&n.options.length>=5)','World minimap generator opens with registered worlds');
  const set=(label,value)=>ev('(()=>{const e=Array.from(document.querySelectorAll("[aria-label]")).find(x=>x.getAttribute("aria-label")==='+JSON.stringify(label)+');if(e.type==="checkbox")e.checked='+JSON.stringify(value)+';else e.value='+JSON.stringify(String(value))+';e.dispatchEvent(new Event("change",{bubbles:true}));return true})()');
  const map='document.querySelector("canvas[aria-label=\\\"Full world minimap\\\"]")';
  await set('Minimap world','Client/World/DuDaDk/DuDaDk.rgn');await set('Minimap resolution',32);
  await click('Generate world minimap');
  await expect(map+'?.dataset.ready==="true"&&'+map+'.width===160&&'+map+'.height===160&&document.body.innerText.includes("25/25 landscape tiles")','All 25 native dungeon tiles rendered at chosen scale');
  const before=await ev(map+'.toDataURL()');
  await set('Minimap grid',true);
  await expect(map+'.toDataURL()!=='+JSON.stringify(before),'Optional tile grid renders as a preview overlay');
  await ev('(()=>{const n='+map+',r=n.getBoundingClientRect();n.dispatchEvent(new MouseEvent("click",{clientX:r.left+r.width*.5,clientY:r.top+r.height*.5,bubbles:true}));return true})()');
  await expect('document.body.innerText.includes("Tile 2, 2 | approximate world X")','Map click identifies native tile and approximate world coordinates');
  const dl=path.join(dir,'downloads');fs.mkdirSync(dl,{recursive:true});
  await cdp('Browser.setDownloadBehavior',{behavior:'allow',downloadPath:dl,eventsEnabled:true});
  await click('Export world PNG');
  const file=path.join(dl,'DuDaDk-minimap-preview-32.png');
  await wait(()=>fs.existsSync(file)&&fs.statSync(file).size>32,'Actual PNG download');
  const raw=fs.readFileSync(file);assert.equal(raw.subarray(0,8).toString('hex'),'89504e470d0a1a0a');assert.equal(raw.readUInt32BE(16),160);assert.equal(raw.readUInt32BE(20),160);
  const digest=require('node:crypto').createHash('sha256').update(raw).digest('hex');
  await expect('document.body.innerText.includes('+JSON.stringify('PNG SHA-256: '+digest)+')','Downloaded PNG matches native preview fingerprint and dimensions');
  await set('Minimap water',false);
  await expect(map+'?.dataset.ready==="false"&&Array.from(document.querySelectorAll("button")).find(b=>b.textContent==="Export world PNG").disabled','Changing options invalidates the old export');
  await click('Generate world minimap');await expect(map+'?.dataset.ready==="true"&&'+map+'.width===160','Water option regenerates map');
  await set('Minimap resolution',64);await click('Generate world minimap');await expect(map+'?.dataset.ready==="true"&&'+map+'.width===320&&'+map+'.height===320','High-resolution map generated');
  assert.deepEqual(errors,[]);console.log(checks.length+'/'+checks.length+' world minimap browser checks passed; no JS exceptions. No live resource written; PNG download used a temporary directory.');
  await cdp('Browser.close').catch(()=>{});
 }finally{if(sock)sock.close();proc.kill();await sleep(500);try{fs.rmSync(dir,{recursive:true,force:true,maxRetries:4,retryDelay:300})}catch(e){console.error('Temporary browser profile cleanup:',e.message)}}
})().catch(e=>{console.error(e);process.exitCode=1});
