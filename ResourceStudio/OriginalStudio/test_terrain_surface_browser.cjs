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
  await cdp('Runtime.enable');await cdp('Page.enable');await cdp('Page.navigate',{url:base+'/#terrain-surface'});
  const can='document.querySelector("canvas[aria-label=\\\"Terrain surface paint canvas\\\"]")';
  await expect(can+'?.dataset.surfaceReady==="true"','Native terrain composite loaded');
  await expect('Array.from(document.querySelectorAll("select")).find(s=>s.getAttribute("aria-label")==="Registered texture").options.length>100','Registered texture catalog available');
  const set=(label,value)=>ev('(()=>{const e=Array.from(document.querySelectorAll("[aria-label]")).find(x=>x.getAttribute("aria-label")==='+JSON.stringify(label)+');e.value='+JSON.stringify(String(value))+';e.dispatchEvent(new Event("change",{bubbles:true}));return true})()');
  await click('Add texture layer');
  await expect('document.body.innerText.includes("6 texture layers")&&document.body.innerText.includes("1 queued operations")','New texture layer queued');
  await set('Brush radius',3);await set('Brush strength',100);
  const stamp=async(x,z)=>ev('(()=>{const n='+can+',r=n.getBoundingClientRect();n.dispatchEvent(new MouseEvent("click",{clientX:r.left+r.width*'+x+',clientY:r.top+r.height*'+z+',bubbles:true}));return true})()');
  await stamp((12+.5)/128,(12+.5)/128);
  await expect('document.body.innerText.includes("2 queued operations")','Texture brush stroke queued');
  await set('Surface tool','water');await set('Water patch height',110);await set('Water patch type',2);
  await stamp(7.5/16,7.5/16);
  await expect('document.body.innerText.includes("3 queued operations")&&document.body.innerText.includes("Water @ 110")','Water patch queued');
  await click('Validate and preview');
  await expect('document.body.innerText.includes("Validated surface preview: 1 brush strokes, 1 water edits")&&document.body.innerText.includes("Validated preview")&&'+can+'?.dataset.surfaceReady==="true"','Actual surface preview renders edited texture and water');
  await click('Undo surface');
  await expect('document.body.innerText.includes("2 queued operations")&&!document.body.innerText.includes("Validated preview")','Undo returns to baseline preview with two operations');
  await click('Redo surface');
  await expect('document.body.innerText.includes("3 queued operations")','Redo restores water operation');
  await click('Validate and preview');
  await expect('document.body.innerText.includes("Validated preview")&&'+can+'?.dataset.surfaceReady==="true"','Redo validated without writing resources');
  await ev('(()=>{const old=window.fetch;window.fetch=async(u,o)=>{if(String(u)==="/v2/terrain-surface/draft"){window.__surfaceDraft=JSON.parse(o.body);return new Response(JSON.stringify({id:"fixture"}),{status:200,headers:{"Content-Type":"application/json"}})}return old(u,o)};return true})()');
  await click('Save paired surface draft');
  await expect('window.__surfaceDraft?.changes.length===3&&window.__surfaceDraft.changes[0].operation==="add_layer"&&window.__surfaceDraft.changes[0].texture_sha256.length===64&&window.__surfaceDraft.changes[2].type===2','Draft action includes pinned texture and exact surface operations');
  assert.deepEqual(errors,[]);console.log(checks.length+'/'+checks.length+' terrain surface browser checks passed; no JS exceptions. No live resource or real draft written.');
  await cdp('Browser.close').catch(()=>{});
 }finally{if(sock)sock.close();proc.kill();await sleep(500);try{fs.rmSync(dir,{recursive:true,force:true,maxRetries:4,retryDelay:300})}catch(e){console.error('Temporary browser profile cleanup:',e.message)}}
})().catch(e=>{console.error(e);process.exitCode=1});
