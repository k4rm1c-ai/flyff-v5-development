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
  await expect('Array.from(document.querySelectorAll("input")).some(i=>i.placeholder==="Find native asset")','Effects browser opens');
  await ev('(()=>{const i=Array.from(document.querySelectorAll("input")).find(i=>i.placeholder==="Find native asset");i.value="cure.sfx";return true})()');
  await click('Search');
  await expect('Array.from(document.querySelectorAll(".file-row strong")).some(n=>n.textContent==="cure.sfx")','Actual native legacy effect found');
  await ev('Array.from(document.querySelectorAll(".file-row")).find(n=>n.querySelector("strong")?.textContent==="cure.sfx").click()');
  await expect('Array.from(document.querySelectorAll("select")).some(n=>n.getAttribute("aria-label")==="Composition asset"&&n.options.length>100)','Native asset catalog ready');
  await ev('(()=>{for(const d of document.querySelectorAll("details"))if(["SFX rendered preview","Effect composition & asset catalog"].includes(d.querySelector("summary")?.textContent))d.open=true;return true})()');
  const canvas='Array.from(document.querySelectorAll("canvas")).find(n=>n.getAttribute("aria-label")==="Rendered native SFX preview")';
  const set=(label,value)=>ev('(()=>{const n=Array.from(document.querySelectorAll("[aria-label]")).find(n=>n.getAttribute("aria-label")==='+JSON.stringify(label)+');if(!n)throw Error("Field missing");n.value='+JSON.stringify(String(value))+';n.dispatchEvent(new Event("input",{bubbles:true}));n.dispatchEvent(new Event("change",{bubbles:true}));return true})()');
  const enabled=label=>'!Array.from(document.querySelectorAll("button")).find(b=>b.textContent.trim()==='+JSON.stringify(label)+').disabled';
  await set('Composition operation','create_particle');await set('Composition asset search','hit1.dds');await set('Composition asset','hit1.dds');
  await expect('Array.from(document.querySelectorAll("input")).filter(n=>n.getAttribute("aria-label")?.startsWith("New SFX particle ")).length===20&&Array.from(document.querySelectorAll("input")).find(n=>n.getAttribute("aria-label")==="New SFX start frame").value==="1"','Independent particle exposes all 20 base emitter controls with safe start');
  await set('New SFX particle disappear_frames',31);
  await click('Queue asset operation');await click('Validate effect composition');
  await expect('document.body.innerText.includes("Expected integer 1 to 30")&&!('+enabled('Save composition draft')+')','Invalid lifetime blocks native draft creation');
  await click('Remove composition operation');await set('New SFX particle disappear_frames',20);await click('Queue asset operation');
  await expect('document.body.innerText.includes("Create Particle hit1.dds | 30 frames at 1")','Fresh particle record queued');
  await set('Composition operation','create_mesh');await set('Composition asset search','obj_aaaa.o3d');await set('Composition asset','obj_aaaa.o3d');
  await expect('Array.from(document.querySelectorAll("input")).find(n=>n.getAttribute("aria-label")==="Composition texture frames").disabled&&Array.from(document.querySelectorAll("select")).find(n=>n.getAttribute("aria-label")==="Composition asset").value==="obj_aaaa.o3d"','Independent static mesh uses O3D catalog and disables texture sequence');
  await click('Queue asset operation');
  await expect('document.body.innerText.includes("Create Mesh obj_aaaa.o3d | 30 frames at 0")','Fresh static model part queued');
  await set('Composition operation','create_custom_mesh');await set('Composition asset search','cure2.dds');await set('Composition asset','cure2.dds');
  await set('New SFX custom points',12);await set('New SFX scale Y',2.5);
  await expect('document.body.innerText.includes("Top radius")&&document.body.innerText.includes("Bottom radius")','Custom cylinder dimension fields available');
  await click('Queue asset operation');
  await click('Validate effect composition');
  await expect('document.body.innerText.includes("Verified effect composition")&&document.body.innerText.includes("11 parts | 29 keyframes")&&document.body.innerText.includes("at most 48 simultaneously alive particles")&&'+enabled('Save composition draft'),'Native replay verifies all three new records and bounded particle budget');
  await set('Playback source','pending');await click('Load playback snapshot');
  await expect(canvas+'?.dataset.ready==="true"&&document.body.innerText.includes("Loaded composition snapshot")&&document.body.innerText.includes("11 parts")','Fresh parts are available in queued playback snapshot');
  await set('SFX solo part',8);await set('SFX preview frame',9);
  await expect(canvas+'.dataset.particles==="40"&&Number('+canvas+'.dataset.sprites)>0','Fresh independent particle emits textured sprites');
  await set('SFX solo part',9);await set('SFX preview frame',10);
  await expect(canvas+'.dataset.wireframes==="1"','Fresh static mesh renders native wireframe');
  await set('SFX solo part',10);await set('SFX preview frame',10);
  await expect(canvas+'.dataset.wireframes==="1"','Fresh custom cylinder renders outline');
  await ev('(()=>{const old=window.fetch;window.fetch=async(u,o)=>{if(String(u)==="/v2/sfx-composition/draft"){window.__freshPartsDraft=JSON.parse(o.body);return new Response(JSON.stringify({id:"fixture"}),{status:200,headers:{"Content-Type":"application/json"}})}return old(u,o)};return true})()');
  await click('Save composition draft');
  await expect('window.__freshPartsDraft?.changes.operations.length===3&&window.__freshPartsDraft.changes.operations[0].particle.create_count===8&&window.__freshPartsDraft.changes.operations[0].start===1&&window.__freshPartsDraft.changes.operations[1].asset==="obj_aaaa.o3d"&&window.__freshPartsDraft.changes.operations[2].points===12&&window.__freshPartsDraft.changes.operations[2].scale[1]===2.5&&Object.keys(window.__freshPartsDraft.changes.dependencies).length>=4','Save pins exact independently authored native parts and assets');
  assert.deepEqual(errors,[]);console.log(checks.length+'/'+checks.length+' fresh SFX part browser checks passed; no JS exceptions. No live resource or real draft written.');
  await cdp('Browser.close').catch(()=>{});
 }finally{if(sock)sock.close();proc.kill();await sleep(500);try{fs.rmSync(dir,{recursive:true,force:true,maxRetries:4,retryDelay:300})}catch(e){console.error('Temporary browser profile cleanup:',e.message)}}
})().catch(e=>{console.error(e);process.exitCode=1});
