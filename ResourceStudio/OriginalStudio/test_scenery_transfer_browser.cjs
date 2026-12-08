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
  await cdp('Runtime.enable');await cdp('Page.enable');await cdp('Page.navigate',{url:base+'/#world-scene'});
  await expect('document.body.innerText.includes("2,427 static placements")&&document.querySelector(".scene-3d")?.dataset.rendered==="true"','Native source tile loaded');
  await ev('(()=>{const d=Array.from(document.querySelectorAll("details")).find(x=>x.querySelector("summary")?.textContent==="Multi-object and cross-tile editing");d.open=true;return true})()');
  const set=(label,value)=>ev('(()=>{const e=Array.from(document.querySelectorAll("[aria-label]")).find(x=>x.getAttribute("aria-label")==='+JSON.stringify(label)+');e.value='+JSON.stringify(String(value))+';e.dispatchEvent(new Event("input",{bubbles:true}));e.dispatchEvent(new Event("change",{bubbles:true}));return true})()');
  const pick=(key,extend=false)=>ev('(()=>{const e=Array.from(document.querySelectorAll("[data-scenery-key]")).find(x=>x.dataset.sceneryKey==='+JSON.stringify(key)+');if(!e)throw Error("Record missing");e.dispatchEvent(new MouseEvent("click",{ctrlKey:'+extend+',bubbles:true}));return true})()');
  const val=label=>ev('Number(Array.from(document.querySelectorAll(".scenery-inspector .field")).find(f=>f.querySelector("label")?.textContent==='+JSON.stringify(label)+').querySelector("input").value)');
  const enabled=label=>'!Array.from(document.querySelectorAll("button")).find(b=>b.textContent.trim()==='+JSON.stringify(label)+').disabled';
  await pick('s0');const first={x:await val('Local X'),y:await val('Local Y'),z:await val('Local Z'),angle:await val('Local ANGLE')};
  await pick('s1',true);const second={x:await val('Local X'),y:await val('Local Y'),z:await val('Local Z'),angle:await val('Local ANGLE')};
  await expect('document.body.innerText.includes("2 selected static objects")&&document.querySelectorAll("[data-group-selected=true]").length===2','Ctrl-click selects two original scenery records');
  await set('Group delta X',4);await set('Group delta Y',1);await set('Group delta Z',2);await set('Group delta angle',15);await set('Group scale multiplier',1.25);
  await click('Transform selected group');
  await expect('document.body.innerText.includes("2 edited records")&&'+enabled('Undo group transform'),'Two records transformed atomically');
  assert.equal(await val('Local X'),first.x+4);assert.equal(await val('Local Y'),first.y+1);assert.equal(await val('Local Z'),first.z+2);assert.equal(await val('Local ANGLE'),(first.angle+15)%360);assert.equal(await val('Scale X'),1.25);
  await pick('s1');assert.equal(await val('Local X'),second.x+4);assert.equal(await val('Local Y'),second.y+1);assert.equal(await val('Local Z'),second.z+2);
  await pick('s0',true);
  await expect('document.body.innerText.includes("2 selected static objects")','Group offsets preserved for both selected records');
  await expect('!('+enabled('Preview cross-tile move')+')','Cross-tile transfer blocked while local changes are pending');
  await click('Undo group transform');await expect('document.body.innerText.includes("0 edited records")&&'+enabled('Redo group transform'),'Undo restores both native transforms');
  await click('Redo group transform');await expect('document.body.innerText.includes("2 edited records")','Redo restores group transform');
  await click('Undo group transform');
  await expect('document.body.innerText.includes("0 edited records")&&'+enabled('Preview cross-tile move'),'Pristine selection ready for coordinated transfer');
  await set('Transfer destination tile','Client/World/WdMadrigal/WdMadrigal14-06.lnd');await set('Transfer anchor X',256);await set('Transfer anchor Z',256);
  await click('Preview cross-tile move');
  await expect('document.body.innerText.includes("Verified cross-tile transfer")&&document.body.innerText.includes("source 2427 → 2425 | destination 471 → 473")&&'+enabled('Save coordinated transfer draft'),'Real native transfer preview conserves object count');
  await set('Transfer anchor X',250);
  await expect('!('+enabled('Save coordinated transfer draft')+')&&!document.body.innerText.includes("Verified cross-tile transfer")','Changing anchor invalidates old reviewed payload');
  await set('Transfer anchor X',256);
  await ev('(()=>{const n=Array.from(document.querySelectorAll("[aria-label]")).find(n=>n.getAttribute("aria-label")==="Snap transfer to destination terrain");n.checked=true;n.dispatchEvent(new Event("change",{bubbles:true}));return true})()');
  await click('Preview cross-tile move');
  await expect('document.body.innerText.includes("Verified cross-tile transfer")&&'+enabled('Save coordinated transfer draft'),'Destination terrain snap preview verified');
  await ev('(()=>{const old=window.fetch;window.fetch=async(u,o)=>{if(String(u)==="/v2/scenery-transfer/draft"){window.__transferDraft=JSON.parse(o.body);return new Response(JSON.stringify({id:"fixture"}),{status:200,headers:{"Content-Type":"application/json"}})}return old(u,o)};return true})()');
  await click('Save coordinated transfer draft');
  await expect('window.__transferDraft?.ids.join(",")==="0,1"&&window.__transferDraft.snap===true&&window.__transferDraft.fingerprint.source_sha256.length===64&&window.__transferDraft.fingerprint.destination_sha256.length===64&&window.__transferDraft.x===256','Save sends exactly the reviewed four-file transfer intent');
  assert.deepEqual(errors,[]);console.log(checks.length+'/'+checks.length+' multi-object and transfer browser checks passed; no JS exceptions. No live resource or real draft written.');
  await cdp('Browser.close').catch(()=>{});
 }finally{if(sock)sock.close();proc.kill();await sleep(500);try{fs.rmSync(dir,{recursive:true,force:true,maxRetries:4,retryDelay:300})}catch(e){console.error('Temporary browser profile cleanup:',e.message)}}
})().catch(e=>{console.error(e);process.exitCode=1});
