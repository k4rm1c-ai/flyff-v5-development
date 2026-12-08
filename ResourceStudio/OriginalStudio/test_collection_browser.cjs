/* Focused browser checks for Collection & Pets. Valid save is intercepted. */
const assert=require('node:assert/strict');
const fs=require('node:fs'),os=require('node:os'),path=require('node:path'),net=require('node:net');
const {spawn}=require('node:child_process');
const sleep=ms=>new Promise(r=>setTimeout(r,ms));
const base=process.env.STUDIO_URL||'http://127.0.0.1:8767';
const edge=process.env.STUDIO_EDGE||'C:\\Program Files (x86)\\Microsoft\\Edge\\Application\\msedge.exe';
async function wait(fn,label,ms=25000){const end=Date.now()+ms;let last;while(Date.now()<end){try{if(await fn())return}catch(e){last=e}await sleep(150)}throw Error(label+(last?': '+last.message:''))}
async function port(){const s=net.createServer();await new Promise(r=>s.listen(0,'127.0.0.1',r));const p=s.address().port;await new Promise(r=>s.close(r));return p}
(async()=>{
 const dir=fs.mkdtempSync(path.join(os.tmpdir(),'studio-collection-qa-')),p=await port(),checks=[],errors=[];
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
  const search=async term=>ev('(()=>{let i=document.querySelector("input[placeholder=\\"Search stage, name, symbol or numeric ID\\"]");i.value='+JSON.stringify(term)+';i.dispatchEvent(new Event("input",{bubbles:true}));return true})()');
  const fill=async (key,value)=>ev('(()=>{let i=document.querySelector("[data-field="+ '+JSON.stringify(key)+' +"]");i.value='+JSON.stringify(value)+';i.dispatchEvent(new Event("input",{bubbles:true}));return true})()');
  await cdp('Runtime.enable');await cdp('Page.enable');await cdp('Page.navigate',{url:base+'/#collection'});
  await expect('document.body.innerText.includes("78 collection stages") && document.body.innerText.includes("299 spawn variants") && document.body.innerText.includes("82 pet mappings")','Verified collection inventory');
  await expect('document.querySelectorAll(".file-row").length===78','All stages listed');
  await search('II_PET_AIBATT1');
  await expect('document.querySelectorAll(".file-row").length===1','Exact cage search');
  await ev('document.querySelector(".file-row").click()');
  await expect('document.body.innerText.includes("Approved Aibatt rule") && document.body.innerText.includes("Recorded spawn evidence (4)")','Aibatt rule and spawn evidence');
  await expect('document.body.innerText.includes("Complete all three regular ranks OR the Giant requirement") && document.body.innerText.includes("50") && document.body.innerText.includes("25")','Approved quota preserved');
  await expect('document.querySelector(".asset-image")?.complete && document.querySelector(".asset-image").naturalWidth>0','Native pet icon rendered');
  await click('Open cage item editor');
  await expect('document.querySelector("h1")?.textContent==="Item editor" && document.querySelector(".split .pane:last-child")?.textContent.includes("II_PET_AIBATT1")','Deep link to pinned cage item');
  await ev('document.querySelector("[data-nav=collection]").click()');
  await expect('document.querySelectorAll(".file-row").length===78','Return to collection');
  await search('II_PET_AIBATT1');await ev('document.querySelector(".file-row").click()');
  await click('Open pet mover editor');
  await expect('document.querySelector("h1")?.textContent==="Monster & NPC editor" && document.querySelector(".split .pane:last-child")?.textContent.includes("MI_PET_AIBATT")','Deep link to pinned pet mover');
  await ev('document.querySelector("[data-nav=collection]").click()');
  await expect('document.querySelectorAll(".file-row").length===78','Return from mover editor');
  await search('MI_CLOCKWORK1');await ev('document.querySelector(".file-row").click()');
  await expect('document.body.innerText.includes("Encounter pending") && document.body.innerText.includes("No approved hunt quota") && !document.body.innerText.includes("Approved requirement")','Unapproved boss rule locked');
  await click('Looter pet catalog');
  await expect('document.querySelectorAll(".file-row").length===82','All 82 cage mappings listed');
  await search('II_PET_AIBATT1');await ev('document.querySelector(".file-row").click()');
  await expect('document.body.innerText.includes("Cage ownership is not collection entitlement.")','Cage ownership kept separate');
  await click('Looter pet timing');
  await expect('document.querySelector("[data-field=ScanInterval]")?.value==="500" && document.querySelector("[data-field=LootTimeout]")?.value==="8000"','Native timing fields');
  await fill('ScanInterval','750');
  await expect('Array.from(document.querySelectorAll("button")).some(b=>b.textContent==="Save timing review draft"&&!b.disabled)','Timing edit tracked');
  await ev('window.__studioOriginalFetch=window.fetch;window.fetch=async function(u,o){if(String(u).endsWith("/v2/collection/timing-draft")){window.__studioDraftPayload=JSON.parse(o.body);return new Response(JSON.stringify({error:"QA intercepted save"}),{status:400,headers:{"Content-Type":"application/json"}})}return window.__studioOriginalFetch(u,o)};true');
  await click('Save timing review draft');
  await expect('window.__studioDraftPayload?.changes.ScanInterval===750 && Object.keys(window.__studioDraftPayload.changes).length===1 && /^[a-f0-9]{64}$/.test(window.__studioDraftPayload.sha256)','Submit bounded timing payload with fingerprint');
  await expect('document.body.innerText.includes("QA intercepted save") && document.querySelector("[data-field=ScanInterval]")?.value==="750"','Rejected save retains edit');
  await click('Reset timing');
  await expect('document.querySelector("[data-field=ScanInterval]")?.value==="500" && Array.from(document.querySelectorAll("button")).some(b=>b.textContent==="Save timing review draft"&&b.disabled)','Reset timing');
  assert.deepEqual(errors,[]);console.log(checks.length+'/'+checks.length+' collection browser checks passed; no JS exceptions. No live resource or real draft written.');
  await cdp('Browser.close').catch(()=>{});
 }finally{if(sock)sock.close();proc.kill();await sleep(500);try{fs.rmSync(dir,{recursive:true,force:true,maxRetries:4,retryDelay:300})}catch(e){console.error('Temporary browser profile cleanup:',e.message)}}
})().catch(e=>{console.error(e);process.exitCode=1});
