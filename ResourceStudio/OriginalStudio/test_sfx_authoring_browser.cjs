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
  await expect('Array.from(document.querySelectorAll("input")).some(i=>i.placeholder==="Find native asset")','Native effect editor opens');
  await ev('(()=>{const i=Array.from(document.querySelectorAll("input")).find(i=>i.placeholder==="Find native asset");i.value="cure.sfx";return true})()');
  await click('Search');
  await expect('Array.from(document.querySelectorAll(".file-row strong")).some(n=>n.textContent==="cure.sfx")','Actual native effect asset found');
  await ev('Array.from(document.querySelectorAll(".file-row")).find(n=>n.querySelector("strong")?.textContent==="cure.sfx").click()');
  await expect('document.body.innerText.includes("8 parts | 23 keyframes")&&document.body.innerText.includes("Native part properties")','Native effect properties loaded');
  await ev('(()=>{const s=Array.from(document.querySelectorAll("select")).find(s=>Array.from(s.options).some(o=>o.textContent.includes("Particle")));s.value=Array.from(s.options).find(o=>o.textContent.includes("Particle")).value;s.dispatchEvent(new Event("change"));return true})()');
  await expect('Array.from(document.querySelectorAll(".field label")).some(n=>n.textContent==="acceleration x")&&document.body.innerText.includes("Particle emission and transform parameters")','Full particle fields editable');
  const field=(label,value)=>ev('(()=>{const f=Array.from(document.querySelectorAll(".field")).find(f=>f.querySelector("label")?.textContent==='+JSON.stringify(label)+');if(!f)throw Error("Field missing");const i=f.querySelector("input");i.value='+JSON.stringify(String(value))+';i.dispatchEvent(new Event("change"));return true})()');
  await field('acceleration x',0.625);await field('alpha type',1);
  await ev('(()=>{const i=Array.from(document.querySelectorAll("input")).find(i=>i.placeholder==="New part frames");i.value="45";return true})()');
  await click('Create part from asset reference');
  await expect('document.body.innerText.includes("create part")&&document.body.innerText.includes("Duration 45")','Fresh native part operation queued');
  await click('Validate and preview queued effect');
  await expect('document.body.innerText.includes("Validated effect preview")&&document.body.innerText.includes("9 parts | 25 keyframes")','Actual native draft preview has fresh part');
  await ev('(()=>{const s=Array.from(document.querySelectorAll("select")).find(s=>Array.from(s.options).some(o=>o.textContent.startsWith("8 Particle")));s.value="8";s.dispatchEvent(new Event("change"));return true})()');
  await expect('Array.from(document.querySelectorAll("table.data-table tr")).some(t=>t.cells[0]?.textContent==="45"&&t.cells[3]?.textContent==="0")','Fresh keyframe duration and alpha verified');
  await click('Undo structural edit');
  await click('Validate and preview queued effect');
  await expect('document.body.innerText.includes("Validated effect preview")&&document.body.innerText.includes("8 parts | 23 keyframes | legacy")','Undo structure preserves scalar edits');
  assert.deepEqual(errors,[]);console.log(checks.length+'/'+checks.length+' SFX authoring browser checks passed; no JS exceptions. No live resource or real draft written.');
  await cdp('Browser.close').catch(()=>{});
 }finally{if(sock)sock.close();proc.kill();await sleep(500);try{fs.rmSync(dir,{recursive:true,force:true,maxRetries:4,retryDelay:300})}catch(e){console.error('Temporary browser profile cleanup:',e.message)}}
})().catch(e=>{console.error(e);process.exitCode=1});
