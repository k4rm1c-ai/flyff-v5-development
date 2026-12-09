/* Focused browser checks for final control-center actions. Valid save is intercepted. */
const assert=require('node:assert/strict');
const fs=require('node:fs'),os=require('node:os'),path=require('node:path'),net=require('node:net');
const {spawn}=require('node:child_process');
const sleep=ms=>new Promise(r=>setTimeout(r,ms));
const base=process.env.STUDIO_URL||'http://127.0.0.1:8767';
const edge=process.env.STUDIO_EDGE||'C:\\Program Files (x86)\\Microsoft\\Edge\\Application\\msedge.exe';
async function wait(fn,label,ms=25000){const end=Date.now()+ms;let last;while(Date.now()<end){try{if(await fn())return}catch(e){last=e}await sleep(150)}throw Error(label+(last?': '+last.message:''))}
async function port(){const s=net.createServer();await new Promise(r=>s.listen(0,'127.0.0.1',r));const p=s.address().port;await new Promise(r=>s.close(r));return p}
(async()=>{
 const dir=fs.mkdtempSync(path.join(os.tmpdir(),'studio-actions-qa-')),p=await port(),checks=[],errors=[];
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
  const nav=async id=>ev('navigate('+JSON.stringify(id)+',true)');
  const button=label=>'Array.from(document.querySelectorAll("button")).find(x=>x.textContent.trim()==='+JSON.stringify(label)+')';
  const set=async(label,value)=>ev('(()=>{const e=document.querySelector("[aria-label="+JSON.stringify('+JSON.stringify(label)+')+"]");e.value='+JSON.stringify(value)+';e.dispatchEvent(new Event("change",{bubbles:true}));return true})()');
  await cdp('Runtime.enable');await cdp('Page.enable');await cdp('Page.navigate',{url:base+'/#source'});
  await expect('document.body.innerText.includes("Source center")&&document.body.innerText.includes("Source files")','Source center loads');
  await expect('!!'+button('Open Visual Studio solution'),'Native IDE shortcut visible');
  await ev('(()=>{const q=document.querySelector("input[placeholder=\\"Search source symbol or text\\"]");q.value="FitRight";return true})()');
  await click('Search source');
  await expect('Array.from(document.querySelectorAll(".file-row")).some(b=>b.textContent.includes("FitRight"))','Source symbol search');
  await ev('Array.from(document.querySelectorAll(".file-row")).find(b=>b.textContent.includes("NativeUiLayoutV1.h")).click()');
  await expect('!!'+button('Open in local editor'),'Verified source editor shortcut');
  await ev('window.__realFetch=window.fetch;window.__actionCalls=[];window.prompt=()=>"wrong";window.fetch=async(u,o)=>{const p=String(u);if(["/v2/actions/open-tool","/v2/actions/display-apply","/v2/actions/client-launch","/v2/actions/db-backup","/v2/actions/program-execute"].includes(p)){const data=JSON.parse(o.body);window.__actionCalls.push({p,data});return new Response(JSON.stringify({error:"QA intercepted native action"}),{status:400,headers:{"Content-Type":"application/json"}})}return window.__realFetch(u,o)};true');
  await click('Open in local editor');
  await expect('window.__actionCalls.some(x=>x.p.endsWith("open-tool")&&x.data.id.endsWith("NativeUiLayoutV1.h")&&x.data.sha256.length===64)','Editor launch pinned to exact source');
  await nav('database');
  await expect('document.body.innerText.includes("Database center")&&document.body.innerText.includes("Database objects")','Database center opens');
  await click('Migrations');
  await expect('!!'+button('Review selected migration'),'Native migration review available');
  await click('Review selected migration');
  await expect('!!'+button('Open SQL in local editor')+'&&document.querySelector("pre.diff")?.textContent.length>0','Exact authored SQL preview');
  await click('Backup history');
  await expect('!!'+button('Verify selected backup')+'&&!!'+button('Create verified character backup'),'Database backup tools available');
  await click('Create verified character backup');
  await expect('!window.__actionCalls.some(x=>x.p.endsWith("db-backup"))','Incorrect DB backup confirmation prevented');
  await ev('window.prompt=()=>"BACK UP ORIGINAL CHARACTER DB";true');await click('Create verified character backup');
  await expect('window.__actionCalls.some(x=>x.p.endsWith("db-backup")&&x.data.confirm==="BACK UP ORIGINAL CHARACTER DB")','Confirmed backup request');
  await nav('client');
  await expect('document.body.innerText.includes("Client display settings")&&!!document.querySelector("[aria-label=\\"Startup resolution\\"]")','Client display controls');
  await expect(button('Apply display settings')+'.disabled','Unchanged display settings not applicable');
  await ev('(()=>{const s=document.querySelector("[aria-label=\\"Startup resolution\\"]");s.value=Array.from(s.options).find(o=>o.value!==s.value).value;s.dispatchEvent(new Event("change"));return true})()');
  await expect('!'+button('Apply display settings')+'.disabled','Changed display setting ready');
  await ev('window.prompt=()=>"APPLY DISPLAY SETTINGS";true');await click('Apply display settings');
  await expect('window.__actionCalls.some(x=>x.p.endsWith("display-apply")&&Object.keys(x.data.changes).length===1&&x.data.sha256.length===64)','Only selected native display fields sent');
  await expect('document.body.innerText.includes("Client diagnostics")&&document.body.innerText.includes("Recent startup receipt")','Structured diagnostic receipts');
  await expect(button('Launch Original client')+'.disabled','Client launch disabled while native servers are offline');
  await ev('window.prompt=()=>"wrong";true');await click('Launch Original client');
  await expect('!window.__actionCalls.some(x=>x.p.endsWith("client-launch"))','Offline client launch prevented');
  await nav('release');
  await expect('!!'+button('Preview beta installation'),'Live beta installation control present');
  const liveRelease=await ev('api("/v2/release")');
  const gated=liveRelease.guard.blocked||!liveRelease.guard.offline||liveRelease.build_matches!==10||liveRelease.installed_matches===10;
  await expect(button('Preview beta installation')+'.disabled==='+JSON.stringify(!!gated),'Live beta install availability matches actual safety gate');
  // Independently exercise a changed, eligible candidate with browser-only
  // response fixtures. Never call real program preview or execute.
  await ev('(()=>{const live='+JSON.stringify(liveRelease)+', prior=window.fetch;window.__programPreviews=[];window.fetch=async(u,o)=>{const p=String(u);if(p==="/v2/release"){return new Response(JSON.stringify({...live,build_matches:10,installed_matches:9,guard:{...live.guard,blocked:false,offline:true}}),{headers:{"Content-Type":"application/json"}})}if(p==="/v2/actions/program-preview"){const data=JSON.parse(o.body);window.__programPreviews.push(data);return new Response(JSON.stringify({action:"install",note:"QA fixture: no native plan or install",plan_sha256:"a".repeat(64),confirm:"INSTALL BETA BINARIES",files:[{path:"fixture.exe",before:"b".repeat(64),after:"c".repeat(64)}]}),{headers:{"Content-Type":"application/json"}})}return prior(u,o)};return true})()');
  await nav('release');
  await expect('!!'+button('Preview beta installation')+'&&!'+button('Preview beta installation')+'.disabled','Fixture beta binary preview available');
  await click('Preview beta installation');
  await expect('window.__programPreviews.length===1&&window.__programPreviews[0].action==="install"&&window.__programPreviews[0].backup===""','Preview uses fixed intercepted install request');
  await expect('!!'+button('Install verified beta binaries'),'Fixture program preview renders fingerprint-pinned package');
  await click('Install verified beta binaries');
  await expect('!window.__actionCalls.some(x=>x.p.endsWith("program-execute"))','Incorrect installation confirmation prevented');
  await ev('window.prompt=()=>"INSTALL BETA BINARIES";true');await click('Install verified beta binaries');
  await expect('window.__actionCalls.some(x=>x.p.endsWith("program-execute")&&x.data.action==="install"&&x.data.plan_sha256.length===64)','Explicit fingerprint-pinned program action');
  await nav('qa');
  await expect('!!'+button('Run selected checks')+'&&document.body.innerText.includes("Run Studio regression checks")','Tests & QA exposes existing suites');
  await expect('document.body.innerText.includes("Full Studio regression (33 suites)")','Full suite selection available');
  await ev('(()=>{const old=window.fetch;window.fetch=async(u,o)=>{if(String(u)==="/v2/actions/qa-run"){const data=JSON.parse(o.body);window.__qaRequest=data;return new Response(JSON.stringify({suite:data.suite,utc:"fixture",seconds:1,suites:3,passed_suites:3,checks_passed:33,results:[{name:"test_studio.py",passed:true,checks:17,seconds:1}],native_gameplay_verified:false,note:"Studio checks only. No connected gameplay acceptance."}),{status:200,headers:{"Content-Type":"application/json"}})}return old(u,o)};return true})()');
  await click('Run selected checks');
  await expect('window.__qaRequest?.suite==="quick"&&Object.keys(window.__qaRequest).length===1','Fixed quick-test request only');
  await expect('document.body.innerText.includes("3/3 suites passed")&&document.body.innerText.includes("33 checks passed")','Regression result rendered');
  assert.deepEqual(errors,[]);console.log(checks.length+'/'+checks.length+' control-center browser checks passed; no JS exceptions. No live resource or real draft written.');
  await cdp('Browser.close').catch(()=>{});
 }finally{if(sock)sock.close();proc.kill();await sleep(500);try{fs.rmSync(dir,{recursive:true,force:true,maxRetries:4,retryDelay:300})}catch(e){console.error('Temporary browser profile cleanup:',e.message)}}
})().catch(e=>{console.error(e);process.exitCode=1});
