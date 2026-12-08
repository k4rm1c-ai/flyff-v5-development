/* Focused browser checks against running Studio. No active assets or real drafts are written. */
const assert=require('node:assert/strict');
const fs=require('node:fs'),os=require('node:os'),path=require('node:path'),net=require('node:net');
const {spawn}=require('node:child_process');
const sleep=ms=>new Promise(r=>setTimeout(r,ms));
const base=process.env.STUDIO_URL||'http://127.0.0.1:8767';
const edge=process.env.STUDIO_EDGE||'C:\\Program Files (x86)\\Microsoft\\Edge\\Application\\msedge.exe';
async function wait(fn,label,ms=15000){const end=Date.now()+ms;let last;while(Date.now()<end){try{if(await fn())return}catch(e){last=e}await sleep(150)}throw Error(label+(last?': '+last.message:''))}
async function port(){const s=net.createServer();await new Promise(r=>s.listen(0,'127.0.0.1',r));const p=s.address().port;await new Promise(r=>s.close(r));return p}
(async()=>{
 const dir=fs.mkdtempSync(path.join(os.tmpdir(),'studio-localization-qa-')),p=await port(),checks=[],errors=[];
 const proc=spawn(edge,['--headless=new','--disable-gpu','--no-first-run','--disable-extensions','--remote-debugging-address=127.0.0.1','--remote-debugging-port='+p,'--user-data-dir='+dir,'about:blank'],{stdio:'ignore',windowsHide:true});let sock;
 proc.on('error',e=>errors.push(e.message));
 try{
  let target;await wait(async()=>{const r=await fetch('http://127.0.0.1:'+p+'/json/list');target=(await r.json()).find(x=>x.type==='page');return !!target},'Edge debugging target');
  sock=new WebSocket(target.webSocketDebuggerUrl);await new Promise((ok,fail)=>{sock.addEventListener('open',ok,{once:true});sock.addEventListener('error',fail,{once:true})});
  let seq=0;const pending=new Map();sock.addEventListener('message',e=>{const m=JSON.parse(e.data);if(m.id){const cb=pending.get(m.id);if(cb){pending.delete(m.id);m.error?cb.reject(Error(m.error.message)):cb.resolve(m.result)}}else if(m.method==='Runtime.exceptionThrown')errors.push(m.params.exceptionDetails.text)});
  const cdp=(method,params={})=>new Promise((resolve,reject)=>{const id=++seq;pending.set(id,{resolve,reject});sock.send(JSON.stringify({id,method,params}));setTimeout(()=>{if(pending.delete(id))reject(Error('CDP timeout '+method))},12000).unref()});
  const ev=async expression=>{const r=await cdp('Runtime.evaluate',{expression,returnByValue:true,awaitPromise:true,userGesture:true});if(r.exceptionDetails)throw Error(r.exceptionDetails.exception?.description||r.exceptionDetails.text);return r.result.value};
  const expect=async (expression,label)=>{await wait(()=>ev(expression),label);checks.push(label);console.log('PASS '+label)};
  const click=async label=>ev('Array.from(document.querySelectorAll("button")).find(x=>x.textContent.trim()==='+JSON.stringify(label)+').click()');
  const search=async term=>{await ev('document.querySelector("input[placeholder=\\"Search text ID or English text\\"]").value='+JSON.stringify(term));await click('Search');await expect('document.querySelector(".file-row")?.textContent.includes('+JSON.stringify(term)+')','Search '+term);await ev('document.querySelector(".file-row").click()');await expect('!!document.querySelector(".localization-value")','Inspect '+term)};
  const fill=async value=>ev('(()=>{let e=document.querySelector(".localization-value");e.value='+JSON.stringify(value)+';e.dispatchEvent(new Event("input",{bubbles:true}));return true})()');
  await cdp('Runtime.enable');await cdp('Page.enable');await cdp('Page.navigate',{url:base+'/#localization'});
  await expect('document.body.innerText.includes("1,238 linked text IDs")','Localization inventory');
  await search('TID_APP_NAVIGATOR');await fill('Navigation');
  await expect('document.body.innerText.includes("1 / 100 changed English entries")','Queue first edit');
  await search('TID_EVE_CHGJOB');await fill('Change to %s');
  await expect('document.body.innerText.includes("2 / 100 changed English entries")','Retain edits across search');
  await search('TID_APP_NAVIGATOR');
  await expect('document.querySelector(".localization-value").value==="Navigation"','Reopen queued edit');
  // Intercept only the actual valid save request; isolated Python tests exercise real draft writes.
  await ev('window.__studioOriginalFetch=window.fetch;window.fetch=async function(u,o){if(String(u).endsWith("/v2/localization/draft")){window.__studioDraftPayload=JSON.parse(o.body);return new Response(JSON.stringify({error:"QA intercepted save"}),{status:400,headers:{"Content-Type":"application/json"}})}return window.__studioOriginalFetch(u,o)};true');
  await click('Save localization review draft');
  await expect('window.__studioDraftPayload?.changes.length===2 && window.__studioDraftPayload.changes.some(x=>x.id==="TID_APP_NAVIGATOR"&&x.english==="Navigation") && window.__studioDraftPayload.changes.some(x=>x.id==="TID_EVE_CHGJOB"&&x.english==="Change to %s")','Submit complete reviewed batch');
  await expect('document.body.innerText.includes("QA intercepted save") && document.body.innerText.includes("2 / 100 changed English entries")','Keep queue after rejected save');
  await ev('window.fetch=window.__studioOriginalFetch;document.querySelector(".card details").open=true;Array.from(document.querySelectorAll(".card details tr")).find(x=>x.textContent.includes("TID_APP_NAVIGATOR")).querySelector("button").click();true');
  await expect('document.querySelector(".localization-value").value==="Navigator" && document.body.innerText.includes("1 / 100 changed English entries")','Remove queued edit and restore original');
  await search('TID_EVE_CHGJOB');await click('Reset English');
  await expect('document.body.innerText.includes("0 / 100 changed English entries")','Reset remaining edit');
  await search('TID_BLANK');await expect('document.querySelector(".localization-value").readOnly','Read-only native text');
  await ev('document.querySelector("[data-nav=textures]").click()');
  await expect('!!document.querySelector("#file-search")','Open textures explorer');
  await ev('document.querySelector("#file-search").value="ButtYes.tga"');await click('Search');
  await expect('Array.from(document.querySelectorAll(".file-row")).some(x=>x.textContent.includes("Client/Theme/Default"))','Find actual UI asset');
  await ev('Array.from(document.querySelectorAll(".file-row")).find(x=>x.textContent.includes("Client/Theme/Default")).click()');
  await expect('document.body.innerText.includes("Asset library") && document.body.innerText.includes("canonical copies")','Show asset provenance');
  await click('Find native references');
  await expect('document.body.innerText.includes("25 reference candidates")','Resolve native UI references');
  assert.deepEqual(errors,[]);console.log(checks.length+'/'+checks.length+' focused browser checks passed; no JS exceptions. No draft or active resource written.');
  await cdp('Browser.close').catch(()=>{});
 }finally{if(sock)sock.close();proc.kill();await sleep(500);try{fs.rmSync(dir,{recursive:true,force:true,maxRetries:4,retryDelay:300})}catch(e){console.error('Temporary browser profile cleanup:',e.message)}}
})().catch(e=>{console.error(e);process.exitCode=1});
