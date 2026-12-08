/* Focused browser checks for coordinated release. Valid save is intercepted. */
const assert=require('node:assert/strict');
const fs=require('node:fs'),os=require('node:os'),path=require('node:path'),net=require('node:net');
const {spawn}=require('node:child_process');
const sleep=ms=>new Promise(r=>setTimeout(r,ms));
const base=process.env.STUDIO_URL||'http://127.0.0.1:8767';
const edge=process.env.STUDIO_EDGE||'C:\\Program Files (x86)\\Microsoft\\Edge\\Application\\msedge.exe';
async function wait(fn,label,ms=25000){const end=Date.now()+ms;let last;while(Date.now()<end){try{if(await fn())return}catch(e){last=e}await sleep(150)}throw Error(label+(last?': '+last.message:''))}
async function port(){const s=net.createServer();await new Promise(r=>s.listen(0,'127.0.0.1',r));const p=s.address().port;await new Promise(r=>s.close(r));return p}
(async()=>{
 const dir=fs.mkdtempSync(path.join(os.tmpdir(),'studio-release-qa-')),p=await port(),checks=[],errors=[];
 const proc=spawn(edge,['--headless=new','--use-angle=swiftshader','--enable-unsafe-swiftshader','--no-first-run','--disable-extensions','--remote-debugging-address=127.0.0.1','--remote-debugging-port='+p,'--user-data-dir='+dir,'about:blank'],{stdio:'ignore',windowsHide:true});let sock;
 proc.on('error',e=>errors.push(e.message));
 try{
  let target;await wait(async()=>{const r=await fetch('http://127.0.0.1:'+p+'/json/list');target=(await r.json()).find(x=>x.type==='page');return !!target},'Edge debugging target');
  sock=new WebSocket(target.webSocketDebuggerUrl);await new Promise((ok,fail)=>{sock.addEventListener('open',ok,{once:true});sock.addEventListener('error',fail,{once:true})});
  let seq=0;const pending=new Map();sock.addEventListener('message',e=>{const m=JSON.parse(e.data);if(m.id){const cb=pending.get(m.id);if(cb){pending.delete(m.id);m.error?cb.reject(Error(m.error.message)):cb.resolve(m.result)}}else if(m.method==='Runtime.exceptionThrown')errors.push(m.params.exceptionDetails.text)});
  const cdp=(method,params={})=>new Promise((resolve,reject)=>{const id=++seq;pending.set(id,{resolve,reject});sock.send(JSON.stringify({id,method,params}));setTimeout(()=>{if(pending.delete(id))reject(Error('CDP timeout '+method))},15000).unref()});
  const ev=async expression=>{const r=await cdp('Runtime.evaluate',{expression,returnByValue:true,awaitPromise:true,userGesture:true});if(r.exceptionDetails)throw Error(r.exceptionDetails.exception?.description||r.exceptionDetails.text);return r.result.value};
  const expect=async (expression,label)=>{await wait(()=>ev(expression),label);checks.push(label);console.log('PASS '+label)};
  const click=async label=>ev('Array.from(document.querySelectorAll("button")).find(x=>x.textContent.trim()==='+JSON.stringify(label)+').click()');
  const enabled='Array.from(document.querySelectorAll("button")).find(x=>x.textContent==="Rehearse install and rollback")';
  await cdp('Runtime.enable');await cdp('Page.enable');await cdp('Page.navigate',{url:base+'/#coordinated-release'});
  await expect('document.body.innerText.includes("Coordinated build & installation")&&document.body.innerText.includes("Pinned plan")','Release workspace loaded');
  await expect('document.body.innerText.includes("10/10")&&document.body.innerText.includes("14")','Fixed program and activation package');
  await expect('document.body.innerText.includes("Install status")&&document.body.innerText.includes("Locked")','Live installation locked');
  await expect('document.body.innerText.includes("Release sequence")&&document.body.innerText.includes("Release blockers")','Ordered release gates');
  await expect('document.body.innerText.includes("Neuz")&&document.body.innerText.includes("VoiceKeyTool")','All program entries exposed');
  await expect('!!'+enabled+'&&!'+enabled+'.disabled','Verified plan enables rehearsal');
  await ev('window.__originalFetch=window.fetch;window.__calls=0;window.prompt=()=>"wrong";window.fetch=async(u,o)=>{if(String(u).endsWith("/v2/coordinated-release/rehearse")){window.__calls++;window.__payload=JSON.parse(o.body);return new Response(JSON.stringify({staged:14,installed_verified:14,rollback_verified:14,activation_verified:13,temporary_stage_removed:true,source_audit:{source_matches_build:false,current_source_fingerprint:"current",recorded_source_fingerprint:"recorded"},note:"Shadow copy only."}),{status:200,headers:{"Content-Type":"application/json"}})}return window.__originalFetch(u,o)};true');
  await click('Rehearse install and rollback');
  await expect('window.__calls===0','Incorrect confirmation prevented request');
  await ev('window.prompt=()=>"REHEARSE RELEASE";true');await click('Rehearse install and rollback');
  await expect('window.__calls===1&&window.__payload.confirm==="REHEARSE RELEASE"&&/^[a-f0-9]{64}$/.test(window.__payload.plan_sha256)','Pinned rehearsal request');
  await expect('document.body.innerText.includes("Isolated installation rehearsal")&&document.body.innerText.includes("Rollback verified")','Rehearsal results rendered');
  await expect('document.body.innerText.includes("Current-source parity")&&document.body.innerText.includes("Mismatch")&&document.body.innerText.includes("Live installation remains locked")','Source mismatch retained as blocker');
  await click('Generate release plan');
  await expect('document.body.innerText.includes("Pinned plan")&&!document.body.innerText.includes("Isolated installation rehearsal")','New plan invalidates old rehearsal result');
  const recovery=process.env.STUDIO_RECOVERY_DRAFT;
  if(recovery){
    const selector='Array.from(document.querySelectorAll("input[data-draft]")).find(x=>x.dataset.draft==='+JSON.stringify(recovery)+')';
    await expect('!!'+selector,'Asset recovery draft selectable');
    await ev(selector+'.click()');
    await expect(enabled+'.disabled&&!document.body.innerText.includes("Pinned plan")','Draft selection invalidates the old plan');
    await click('Generate release plan');
    await expect('document.body.innerText.includes("3 selected resource files")&&document.body.innerText.includes("Native asset compatibility recovery draft")&&document.body.innerText.includes("Pinned plan")','Verified compatibility package planned');
    await ev('window.prompt=()=>"REHEARSE RELEASE";true');
    await click('Rehearse install and rollback');
    await expect('window.__calls===2&&window.__payload.drafts.length===1&&window.__payload.drafts[0]==='+JSON.stringify(recovery),'Compatibility draft identity pinned to rehearsal');
  }
  assert.deepEqual(errors,[]);console.log(checks.length+'/'+checks.length+' coordinated release browser checks passed; no JS exceptions. No live resource or real draft written.');
  await cdp('Browser.close').catch(()=>{});
 }finally{if(sock)sock.close();proc.kill();await sleep(500);try{fs.rmSync(dir,{recursive:true,force:true,maxRetries:4,retryDelay:300})}catch(e){console.error('Temporary browser profile cleanup:',e.message)}}
})().catch(e=>{console.error(e);process.exitCode=1});
