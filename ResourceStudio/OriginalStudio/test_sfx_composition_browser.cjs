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
  await cdp('Runtime.enable');await cdp('Page.enable');await cdp('Page.navigate',{url:base+'/#effects'});
  await expect('Array.from(document.querySelectorAll("input")).some(i=>i.placeholder==="Find native asset")','Native effects browser opens');
  await ev('(()=>{const i=Array.from(document.querySelectorAll("input")).find(i=>i.placeholder==="Find native asset");i.value="cure.sfx";return true})()');
  await click('Search');
  await expect('Array.from(document.querySelectorAll(".file-row strong")).some(n=>n.textContent==="cure.sfx")','Native legacy effect found');
  await ev('Array.from(document.querySelectorAll(".file-row")).find(n=>n.querySelector("strong")?.textContent==="cure.sfx").click()');
  await expect('Array.from(document.querySelectorAll("select")).some(n=>n.getAttribute("aria-label")==="Composition asset"&&n.options.length>100)','Independent texture catalog loaded');
  await ev('(()=>{const d=Array.from(document.querySelectorAll("details")).find(x=>x.querySelector("summary")?.textContent==="Effect composition & asset catalog");d.open=true;return true})()');
  const set=(label,value)=>ev('(()=>{const n=Array.from(document.querySelectorAll("[aria-label]")).find(n=>n.getAttribute("aria-label")==='+JSON.stringify(label)+');if(!n)throw Error("Field missing");if(n.type==="checkbox")n.checked='+JSON.stringify(value)+';else n.value='+JSON.stringify(String(value))+';n.dispatchEvent(new Event("input",{bubbles:true}));n.dispatchEvent(new Event("change",{bubbles:true}));return true})()');
  const enabled=label=>'!Array.from(document.querySelectorAll("button")).find(b=>b.textContent.trim()==='+JSON.stringify(label)+').disabled';
  await set('Composition asset search','hit1.dds');await set('Composition asset','hit1.dds');
  await click('Queue asset operation');
  await expect('document.body.innerText.includes("Part 0 → hit1.dds (1 frames)")&&document.querySelectorAll("[inert]").length>=2&&'+enabled('Validate effect composition'),'Asset retarget queued and original field editor protected');
  await click('Remove composition operation');
  await expect('document.body.innerText.includes("No composition operations queued.")&&document.querySelectorAll("[inert]").length===0','Removing final operation releases original editor');
  await click('Queue asset operation');
  await set('Composition operation','create_billboard');await set('Composition asset search','increase_mark.dds');await set('Composition asset','increase_mark.dds');await set('Composition billboard duration',30);
  await click('Queue asset operation');
  await expect('document.body.innerText.includes("Create billboard increase_mark.dds · 30 frames")','Independent new billboard queued');
  await set('Composition donor search','obj_bu01.sfx');await click('Load merge source');
  await expect('document.body.innerText.includes("Incompatible version: destination is legacy.")&&!('+enabled('Queue selected source parts')+')','Cross-version merge rejected before queuing');
  await set('Composition donor search','hit.sfx');await set('Composition donor','hit.sfx');await click('Load merge source');
  await expect('Array.from(document.querySelectorAll("input")).some(n=>n.getAttribute("aria-label")==="Merge source part 0")','Compatible donor parts loaded');
  await set('Merge source part 0',true);await click('Queue selected source parts');
  await expect('document.body.innerText.includes("Merge hit.sfx · parts 0")','Selected source part queued');
  await click('Validate effect composition');
  await expect('document.body.innerText.includes("Verified effect composition")&&document.body.innerText.includes("8 → 10 parts | 28 keyframes | 3 pinned dependencies")&&'+enabled('Save composition draft'),'Real native preview verifies retarget, creation, merge and dependencies');
  await ev('(()=>{const old=window.fetch;window.fetch=async(u,o)=>{if(String(u)==="/v2/sfx-composition/draft"){window.__sfxCompositionDraft=JSON.parse(o.body);return new Response(JSON.stringify({id:"fixture"}),{status:200,headers:{"Content-Type":"application/json"}})}return old(u,o)};return true})()');
  await click('Save composition draft');
  await expect('window.__sfxCompositionDraft?.changes.operations.length===3&&Object.keys(window.__sfxCompositionDraft.changes.dependencies).length===3&&window.__sfxCompositionDraft.changes.operations[2].source_sha256.length===64&&window.__sfxCompositionDraft.sha256.length===64','Save sends exact pinned composition intent');
  assert.deepEqual(errors,[]);console.log(checks.length+'/'+checks.length+' SFX composition browser checks passed; no JS exceptions. No live resource or real draft written.');
  await cdp('Browser.close').catch(()=>{});
 }finally{if(sock)sock.close();proc.kill();await sleep(500);try{fs.rmSync(dir,{recursive:true,force:true,maxRetries:4,retryDelay:300})}catch(e){console.error('Temporary browser profile cleanup:',e.message)}}
})().catch(e=>{console.error(e);process.exitCode=1});
