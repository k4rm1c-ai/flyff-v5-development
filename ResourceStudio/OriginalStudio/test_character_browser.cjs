/* Focused browser checks for character composition and transitions. Valid save is intercepted. */
const assert=require('node:assert/strict');
const fs=require('node:fs'),os=require('node:os'),path=require('node:path'),net=require('node:net');
const {spawn}=require('node:child_process');
const sleep=ms=>new Promise(r=>setTimeout(r,ms));
const base=process.env.STUDIO_URL||'http://127.0.0.1:8767';
const edge=process.env.STUDIO_EDGE||'C:\\Program Files (x86)\\Microsoft\\Edge\\Application\\msedge.exe';
async function wait(fn,label,ms=25000){const end=Date.now()+ms;let last;while(Date.now()<end){try{if(await fn())return}catch(e){last=e}await sleep(150)}throw Error(label+(last?': '+last.message:''))}
async function port(){const s=net.createServer();await new Promise(r=>s.listen(0,'127.0.0.1',r));const p=s.address().port;await new Promise(r=>s.close(r));return p}
(async()=>{
 const dir=fs.mkdtempSync(path.join(os.tmpdir(),'studio-character-qa-')),p=await port(),checks=[],errors=[];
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
  const search=async term=>{await ev('document.querySelector("input[placeholder=\\"Search record, group, command or field value\\"]").value='+JSON.stringify(term));await click('Search')};
  const fill=async (key,value)=>ev('(()=>{let i=Array.from(document.querySelectorAll("[data-field]")).find(x=>x.dataset.field==='+JSON.stringify(key)+');i.value='+JSON.stringify(value)+';i.dispatchEvent(new Event("input",{bubbles:true}));return true})()');
  const selectSource=async name=>ev('(()=>{let s=document.querySelector(".toolbar select");s.value='+JSON.stringify(name)+';s.dispatchEvent(new Event("change",{bubbles:true}));return true})()');
  const choose=async (label,pattern)=>ev('(()=>{let s=Array.from(document.querySelectorAll("select")).find(x=>x.getAttribute("aria-label")==='+JSON.stringify(label)+');let o=Array.from(s.options).find(o=>o.value.toLowerCase().includes('+JSON.stringify(pattern.toLowerCase())+'));if(!o)throw Error("Option missing");s.value=o.value;s.dispatchEvent(new Event("change",{bubbles:true}));return true})()');
  const canvas='document.querySelector("canvas.mesh-canvas")';
  await cdp('Runtime.enable');await cdp('Page.enable');await cdp('Page.navigate',{url:base+'/#character-compose'});
  await expect(canvas+'?.dataset.renderer==="WebGL2" && '+canvas+'?.dataset.composedObjects==="5"','Default male composition rendered');
  await expect('document.body.innerText.includes("30 native bones")||document.body.innerText.includes("5 composed mesh objects")','Native geometry summary');
  await expect('Array.from(document.querySelectorAll("select")).some(s=>s.getAttribute("aria-label")==="Cloak model"&&s.options.length>1)','Cloak catalog exposed');
  await choose('Sword model','item_weaswowooden.o3d');
  await choose('Shield model','item_armshibuckle.o3d');
  await choose('Previous animation','mvr_male_atkstand-01.ani');
  await choose('Target animation','mvr_male_atkwalk-01.ani');
  await click('Preview composition');
  await expect(canvas+'?.dataset.composedObjects==="7" && document.body.innerText.includes("21 transition samples")','Sword, shield, transition composed');
  await expect('document.body.innerText.includes("Right hand")&&document.body.innerText.includes("Shield")','Attachment metadata visible');
  await expect(canvas+'?.dataset.blend==="0"','Transition starts at old pose');
  const scrub=async n=>ev('(()=>{const i=document.querySelector("[aria-label=\\"Composition preview frame\\"]");i.value='+n+';i.dispatchEvent(new Event("input",{bubbles:true}));return true})()');
  await scrub(10);
  await expect(canvas+'?.dataset.blend==="0.5"','Mid-transition scrub');
  await scrub(20);
  await expect(canvas+'?.dataset.blend==="1"','Transition endpoint');
  await click('Play');
  await expect(canvas+'?.dataset.nativeFrame!=="20"','Pose playback advances');
  await click('Pause');
  await ev('(()=>{const i=document.querySelector(".rig-toggle input");i.click();return true})()');
  await expect('document.querySelector(".rig-toggle input").checked','Skeleton overlay toggles');
  await expect('(()=>{const c='+canvas+';const gl=c.getContext("webgl2");const s=Array.from(document.querySelectorAll("select")).find(x=>Array.from(x.options).some(o=>o.value==="wire"));s.value="solid";s.dispatchEvent(new Event("change"));const b=new Uint8Array(c.width*c.height*4);gl.readPixels(0,0,c.width,c.height,gl.RGBA,gl.UNSIGNED_BYTE,b);let n=0;for(let i=0;i<b.length;i+=4)if(b[i]!==26||b[i+1]!==26||b[i+2]!==26)n++;return n>1000&&gl.getError()===0})()','Non-background WebGL pixels and no GL error');
  await choose('Character rig','female');
  await expect(canvas+'?.dataset.composedObjects==="5"&&document.body.innerText.includes("Part_fVag01Upper")','Female shared-rig composition rendered');
  await expect('Array.from(document.querySelectorAll("select")).find(s=>s.getAttribute("aria-label")==="Target animation").value.toLowerCase().includes("mvr_female_")','Female clips selected');
  await click('Model editor');
  await expect('document.body.innerText.includes("Models & animations")','Existing model editor remains reachable');
  assert.deepEqual(errors,[]);console.log(checks.length+'/'+checks.length+' character browser checks passed; no JS exceptions. No live resource or real draft written.');
  await cdp('Browser.close').catch(()=>{});
 }finally{if(sock)sock.close();proc.kill();await sleep(500);try{fs.rmSync(dir,{recursive:true,force:true,maxRetries:4,retryDelay:300})}catch(e){console.error('Temporary browser profile cleanup:',e.message)}}
})().catch(e=>{console.error(e);process.exitCode=1});
