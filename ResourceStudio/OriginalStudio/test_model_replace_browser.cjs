/* Real browser / isolated HTTP replacement review fixture. Never deploys native resources. */
const assert=require('node:assert/strict');
const fs=require('node:fs'),os=require('node:os'),path=require('node:path'),net=require('node:net');
const {spawn}=require('node:child_process');
const sleep=ms=>new Promise(r=>setTimeout(r,ms));
const base=process.env.STUDIO_REPLACE_FIXTURE_URL,multi=process.env.STUDIO_REPLACE_MULTI==='1';
assert.ok(/^http:\/\/127\.0\.0\.1:\d+$/.test(base||''),'Isolated fixture URL required');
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
  await cdp('Runtime.enable');await cdp('Page.enable');await cdp('Page.navigate',{url:base+'/#models'});
  await expect('Array.from(document.querySelectorAll("input")).some(n=>n.placeholder==="Find native asset")','Model browser opens');
  await ev('(()=>{const s=Array.from(document.querySelectorAll("select")).find(s=>Array.from(s.options).some(o=>o.value===".o3d"));s.value=".o3d";s.dispatchEvent(new Event("change",{bubbles:true}));document.querySelector("input[placeholder=\\\"Find native asset\\\"]").value="obj_studio_replace_fixture.o3d";return true})()');
  await click('Search');
  await expect('Array.from(document.querySelectorAll(".file-row strong")).some(n=>n.textContent==="obj_studio_replace_fixture.o3d")','Synthetic native model found');
  await ev('Array.from(document.querySelectorAll(".file-row")).find(n=>n.querySelector("strong")?.textContent==="obj_studio_replace_fixture.o3d").click()');
  await expect('!!document.querySelector("[aria-label=\\\"Replacement target object\\\"]")','Compatible target exposed');
  await ev('Array.from(document.querySelectorAll("details")).find(n=>n.querySelector("summary")?.textContent==="Native static geometry & collision").open=true');
  const enabled=label=>'!Array.from(document.querySelectorAll("button")).find(b=>b.textContent.trim()==='+JSON.stringify(label)+').disabled';
  await expect('!('+enabled('Download replacement review ZIP')+')','Download disabled before validation');
  const good=path.join(dir,'replacement.obj'),bad=path.join(dir,'bad.obj');
  fs.writeFileSync(good,multi?'v 0 0 0\nv 1 0 0\nv 0 1 0\nv 0 0 1\nvt 0 0\nvt 1 0\nvt 0 1\nusemtl material_1\nf 1/1 3/2 4/3\nf 1/1 4/2 2/3\nusemtl material_0\nf 1/1 2/2 3/3\n':'v 0 0 0\nv 2 0 0\nv 0 1 0\nvt 0 0\nvt 1 0\nvt 0 1\nf 1/1 2/2 3/3\n');
  if(multi)await expect('document.body.innerText.includes("material_0 : first.dds")&&document.body.innerText.includes("material_1 : second.dds")','Existing material slot labels exposed');
  fs.writeFileSync(bad,'invalid');
  await cdp('DOM.enable');
  async function upload(file){const dom=await cdp('DOM.getDocument');const node=await cdp('DOM.querySelector',{nodeId:dom.root.nodeId,selector:'input[aria-label="OBJ for topology replacement"]'});assert.ok(node.nodeId);await cdp('DOM.setFileInputFiles',{nodeId:node.nodeId,files:[file]})}
  await upload(bad);await click('Validate mesh replacement');
  await expect('!!document.querySelector(".note.error")&&!('+enabled('Download replacement review ZIP')+')','Invalid OBJ rejected, download blocked');
  await upload(good);await click('Validate mesh replacement');
  await expect('document.body.innerText.includes("Validated mesh replacement")&&document.body.innerText.includes("Collision and unedited native bytes preserved.")&&'+enabled('Download replacement review ZIP'),'Real native preview and fingerprint accepted');
  await expect('document.body.innerText.includes("Server/Resource/Model/obj_studio_replace_fixture.o3d")&&document.body.innerText.includes("Client/Model/obj_studio_replace_fixture.o3d")','Both candidate paths displayed');
  if(multi)await expect('document.body.innerText.includes("material_0 : first.dds | 2 to 1 triangles")&&document.body.innerText.includes("material_1 : second.dds | 2 to 2 triangles")','Per-material triangle counts displayed');
  const dl=path.join(dir,'downloads');fs.mkdirSync(dl);await cdp('Browser.setDownloadBehavior',{behavior:'allow',downloadPath:dl,eventsEnabled:true});
  await click('Download replacement review ZIP');
  const archive=path.join(dl,'obj_studio_replace_fixture-replacement-review.zip');
  await wait(()=>fs.existsSync(archive)&&fs.statSync(archive).size>100,'Actual replacement ZIP download');
  fs.copyFileSync(archive,process.env.STUDIO_REPLACE_FIXTURE_ARCHIVE);
  checks.push('Actual ZIP downloaded');console.log('PASS '+checks.at(-1));
  await upload(bad);await expect('!('+enabled('Download replacement review ZIP')+')','New file invalidates prior review');
  await upload(good);await click('Validate mesh replacement');
  await expect(enabled('Download replacement review ZIP'),'Revalidation works');
  await ev('(()=>{const s=document.querySelector(".mesh-viewport").parentElement.querySelector(".toolbar select");s.value="1";s.dispatchEvent(new Event("change"));return true})()');
  await expect('document.querySelector("[aria-label=\\\"Replacement target object\\\"]")?.selectedOptions[0]?.textContent.includes("'+(multi?'2':'1')+' triangles")&&!('+enabled('Download replacement review ZIP')+')','LOD change resets reviewed target');
  assert.deepEqual(errors,[]);console.log(checks.length+'/'+checks.length+' static replacement browser checks passed; no JS exceptions.');
  await cdp('Browser.close').catch(()=>{});
 }finally{if(sock)sock.close();proc.kill();await sleep(500);try{fs.rmSync(dir,{recursive:true,force:true,maxRetries:4,retryDelay:300})}catch(e){console.error('Temporary browser profile cleanup:',e.message)}}
})().catch(e=>{console.error(e);process.exitCode=1});
