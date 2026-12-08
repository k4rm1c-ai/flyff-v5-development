/* Focused browser checks for event climate and progression. Valid save is intercepted. */
const assert=require('node:assert/strict');
const fs=require('node:fs'),os=require('node:os'),path=require('node:path'),net=require('node:net');
const {spawn}=require('node:child_process');
const sleep=ms=>new Promise(r=>setTimeout(r,ms));
const base=process.env.STUDIO_URL||'http://127.0.0.1:8767';
const edge=process.env.STUDIO_EDGE||'C:\\Program Files (x86)\\Microsoft\\Edge\\Application\\msedge.exe';
async function wait(fn,label,ms=25000){const end=Date.now()+ms;let last;while(Date.now()<end){try{if(await fn())return}catch(e){last=e}await sleep(150)}throw Error(label+(last?': '+last.message:''))}
async function port(){const s=net.createServer();await new Promise(r=>s.listen(0,'127.0.0.1',r));const p=s.address().port;await new Promise(r=>s.close(r));return p}
(async()=>{
 const dir=fs.mkdtempSync(path.join(os.tmpdir(),'studio-climate-qa-')),p=await port(),checks=[],errors=[];
 const proc=spawn(edge,['--headless=new','--disable-gpu','--no-first-run','--disable-extensions','--remote-debugging-address=127.0.0.1','--remote-debugging-port='+p,'--user-data-dir='+dir,'about:blank'],{stdio:'ignore',windowsHide:true});let sock;
 proc.on('error',e=>errors.push(e.message));
 try{
  let target;await wait(async()=>{const r=await fetch('http://127.0.0.1:'+p+'/json/list');target=(await r.json()).find(x=>x.type==='page');return !!target},'Edge debugging target');
  sock=new WebSocket(target.webSocketDebuggerUrl);await new Promise((ok,fail)=>{sock.addEventListener('open',ok,{once:true});sock.addEventListener('error',fail,{once:true})});
  let seq=0;const pending=new Map();sock.addEventListener('message',e=>{const m=JSON.parse(e.data);if(m.id){const cb=pending.get(m.id);if(cb){pending.delete(m.id);m.error?cb.reject(Error(m.error.message)):cb.resolve(m.result)}}else if(m.method==='Runtime.exceptionThrown')errors.push(m.params.exceptionDetails.text)});
  const cdp=(method,params={})=>new Promise((resolve,reject)=>{const id=++seq;pending.set(id,{resolve,reject});sock.send(JSON.stringify({id,method,params}));setTimeout(()=>{if(pending.delete(id))reject(Error('CDP timeout '+method))},15000).unref()});
  const ev=async expression=>{const r=await cdp('Runtime.evaluate',{expression,returnByValue:true,awaitPromise:true,userGesture:true});if(r.exceptionDetails)throw Error(r.exceptionDetails.exception?.description||r.exceptionDetails.text);return r.result.value};
  const expect=async (expression,label)=>{await wait(()=>ev(expression),label);checks.push(label);console.log('PASS '+label)};
  const click=async label=>ev('Array.from(document.querySelectorAll("button")).find(x=>x.textContent.trim()==='+JSON.stringify(label)+').click()');
  const search=async term=>{await ev('document.querySelector("input[placeholder=\\"Search record, group, command or field value\\"]").value='+JSON.stringify(term));await click('Search')};
  const fill=async (key,value)=>ev('(()=>{let i=Array.from(document.querySelectorAll("[data-field]")).find(x=>x.dataset.field==='+JSON.stringify(key)+');i.value='+JSON.stringify(value)+';i.dispatchEvent(new Event("input",{bubbles:true}));return true})()');
  const selectSource=async name=>ev('(()=>{let s=document.querySelector(".toolbar select");s.value='+JSON.stringify(name)+';s.dispatchEvent(new Event("change",{bubbles:true}));return true})()');
  await cdp('Runtime.enable');await cdp('Page.enable');await cdp('Page.navigate',{url:base+'/#event-climate'});
  await expect('document.body.innerText.includes("Natural weather duration") && document.querySelectorAll("input[data-field]").length===16','Eight duration rows loaded');
  await expect('document.body.innerText.includes("Weather transition weights (read only)") && document.body.innerText.includes("Native climate profiles (read only)")','Climate evidence visible');
  await expect('Array.from(document.querySelectorAll("[data-field]")).find(i=>i.dataset.field==="Moon.min")?.value==="60"','Native Moon baseline');
  await fill('Sunny.min','70');await fill('Moon.max','150');
  await expect('Array.from(document.querySelectorAll("button")).some(b=>b.textContent==="Save climate review draft"&&!b.disabled)','Duration edits tracked');
  await ev('window.__studioOriginalFetch=window.fetch;window.fetch=async function(u,o){if(String(u).endsWith("/v2/event-climate/draft")){window.__studioDraftPayload=JSON.parse(o.body);return new Response(JSON.stringify({error:"QA intercepted save"}),{status:400,headers:{"Content-Type":"application/json"}})}return window.__studioOriginalFetch(u,o)};true');
  await click('Save climate review draft');
  await expect('window.__studioDraftPayload?.changes["Sunny.min"]===70 && window.__studioDraftPayload?.changes["Moon.max"]===150 && Object.keys(window.__studioDraftPayload.hashes).length===3','Coordinated fingerprint payload');
  await expect('document.body.innerText.includes("QA intercepted save") && Array.from(document.querySelectorAll("[data-field]")).find(i=>i.dataset.field==="Sunny.min").value==="70"','Rejected save retains changes');
  await click('Reset durations');
  await expect('Array.from(document.querySelectorAll("[data-field]")).find(i=>i.dataset.field==="Sunny.min")?.value==="65" && Array.from(document.querySelectorAll("button")).some(b=>b.textContent==="Save climate review draft"&&b.disabled)','Reset durations');
  await ev('window.fetch=window.__studioOriginalFetch;true');
  await click('Global event drops');
  await expect('document.body.innerText.includes("propDropEvent.inc |") && document.querySelector(".file-row")','Event drop editor preserved');
  await click('Weather & moon settings');
  await expect('document.querySelectorAll("input[data-field]").length===16','Return from event editor');
  await click('Gameplay settings');
  await expect('document.body.innerText.includes("Constant.inc |") && document.querySelector(".file-row")','Gameplay settings opens');
  await selectSource('expTable.inc');
  await expect('document.body.innerText.includes("expTable.inc |") && document.querySelector(".file-row")','Progression resource opens');
  await search('expCharacter/2');
  await expect('Array.from(document.querySelectorAll(".file-row")).some(b=>b.textContent.includes("expCharacter/2") && b.textContent.includes("Editable"))','Search editable progression record');
  await ev('Array.from(document.querySelectorAll(".file-row")).find(b=>b.textContent.includes("Editable")).click()');
  await expect('document.body.innerText.includes("Level EXP threshold")&&document.body.innerText.includes("PXP capacity")&&document.body.innerText.includes("Per-gain EXP limit")','Four native progression fields');
  await selectSource('jobItem.inc');
  await expect('document.body.innerText.includes("jobItem.inc |") && document.querySelector(".file-row")','Starter item resource opens');
  await search('II_GEN_FOO_INS_LOLLIPOP');
  await expect('Array.from(document.querySelectorAll(".file-row")).some(b=>b.textContent.includes("Editable"))','Search existing starter grant');
  await ev('Array.from(document.querySelectorAll(".file-row")).find(b=>b.textContent.includes("Editable")).click()');
  await expect('document.body.innerText.includes("Existing starter item quantity")&&document.querySelector("[data-field]")','Starter quantity editable');
  assert.deepEqual(errors,[]);console.log(checks.length+'/'+checks.length+' event settings browser checks passed; no JS exceptions. No live resource or real draft written.');
  await cdp('Browser.close').catch(()=>{});
 }finally{if(sock)sock.close();proc.kill();await sleep(500);try{fs.rmSync(dir,{recursive:true,force:true,maxRetries:4,retryDelay:300})}catch(e){console.error('Temporary browser profile cleanup:',e.message)}}
})().catch(e=>{console.error(e);process.exitCode=1});
