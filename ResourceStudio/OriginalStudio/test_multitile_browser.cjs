/* Focused browser checks for connected terrain. Valid save is intercepted. */
const assert=require('node:assert/strict');
const fs=require('node:fs'),os=require('node:os'),path=require('node:path'),net=require('node:net');
const {spawn}=require('node:child_process');
const sleep=ms=>new Promise(r=>setTimeout(r,ms));
const base=process.env.STUDIO_URL||'http://127.0.0.1:8767';
const edge=process.env.STUDIO_EDGE||'C:\\Program Files (x86)\\Microsoft\\Edge\\Application\\msedge.exe';
async function wait(fn,label,ms=25000){const end=Date.now()+ms;let last;while(Date.now()<end){try{if(await fn())return}catch(e){last=e}await sleep(150)}throw Error(label+(last?': '+last.message:''))}
async function port(){const s=net.createServer();await new Promise(r=>s.listen(0,'127.0.0.1',r));const p=s.address().port;await new Promise(r=>s.close(r));return p}
(async()=>{
 const dir=fs.mkdtempSync(path.join(os.tmpdir(),'studio-multitile-qa-')),p=await port(),checks=[],errors=[];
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
  const set=async (label,value)=>ev('(()=>{let e=Array.from(document.querySelectorAll("[aria-label]")).find(x=>x.getAttribute("aria-label")==='+JSON.stringify(label)+');if(!e)throw Error("Missing input "+'+JSON.stringify(label)+');e.value='+JSON.stringify(String(value))+';e.dispatchEvent(new Event("change",{bubbles:true}));return true})()');
  const selectVertex=async (x,z)=>{await set('Global vertex X',x);await set('Global vertex Z',z);await click('Inspect vertex')};
  const map='document.querySelector("canvas.world-canvas")',canvas='document.querySelector("canvas.mesh-canvas")';
  await cdp('Runtime.enable');await cdp('Page.enable');await cdp('Page.navigate',{url:base+'/#multi-terrain'});
  await expect(map+'?.dataset.tiles==="9" && document.body.innerText.includes("385")','Nine native tiles loaded');
  await expect('document.body.innerText.includes("12 shared tile edges")','Seam report visible');
  await selectVertex(1664,768);
  await expect('document.body.innerText.includes("4 loaded owner(s)") && !!document.querySelector("[aria-label=\\"Vertex height\\"]")','Four-owner corner selectable');
  await set('Vertex height',107.25);await click('Queue height');
  await expect(map+'?.dataset.pending==="1"&&document.body.innerText.includes("1 shared")','Coordinated corner edit queued');
  await click('Undo');
  await expect(map+'?.dataset.pending==="0"','Undo restores baseline');
  await click('Redo');
  await expect(map+'?.dataset.pending==="1"','Redo restores corner edit');
  await selectVertex(1664,832);
  await expect('document.body.innerText.includes("2 loaded owner(s)") && document.body.innerText.includes("independent flags preserved")','Different-flag seam inspector');
  await set('Vertex height',162.5);await click('Queue height');
  await expect(map+'?.dataset.pending==="2"','Second shared vertex queued');
  await selectVertex(1536,832);
  await expect('document.body.innerText.includes("Window or world boundary") && !document.querySelector("[aria-label=\\"Vertex height\\"]")','Incomplete owner boundary locked');
  await set('Terrain view','relief');
  await expect(canvas+'?.dataset.renderer==="WebGL2" && '+canvas+'?.dataset.tiles==="9" && '+canvas+'?.dataset.pending==="2"','Connected relief reflects pending edits');
  await expect('(()=>{const c='+canvas+';const gl=c.getContext("webgl2");c.dispatchEvent(new WheelEvent("wheel",{deltaY:0,cancelable:true}));const b=new Uint8Array(c.width*c.height*4);gl.readPixels(0,0,c.width,c.height,gl.RGBA,gl.UNSIGNED_BYTE,b);let n=0;for(let i=0;i<b.length;i+=4)if(b[i]>30||b[i+1]>30||b[i+2]>30)n++;return n>1000&&gl.getError()===0})()','Native terrain WebGL pixels rendered');
  await set('Terrain view','map');
  await expect(map+'?.dataset.pending==="2" && !'+map+'.classList.contains("hidden")','2D map retains edits');
  await ev('window.__studioOriginalFetch=window.fetch;window.fetch=async function(u,o){if(String(u).endsWith("/v2/multitile/draft")){window.__studioDraftPayload=JSON.parse(o.body);return new Response(JSON.stringify({error:"QA intercepted save"}),{status:400,headers:{"Content-Type":"application/json"}})}return window.__studioOriginalFetch(u,o)};true');
  await click('Save connected terrain draft');
  await expect('window.__studioDraftPayload?.changes.length===2 && Object.keys(window.__studioDraftPayload.fingerprint.tiles).length===9 && window.__studioDraftPayload.changes[0].x===1664','Coordinated draft payload');
  await expect('document.body.innerText.includes("QA intercepted save")&&'+map+'?.dataset.pending==="2"','Failed draft preserves queue');
  await click('Undo');await click('Undo');
  await expect(map+'?.dataset.pending==="0"','Undo all edits');
  await set('Terrain brush','raise');await set('Brush radius',2);await set('Brush strength',1);
  await ev('(()=>{const c='+map+';const r=c.getBoundingClientRect();c.dispatchEvent(new MouseEvent("click",{clientX:r.left+r.width/3,clientY:r.top+r.height/3,bubbles:true}));return true})()');
  await expect('Number('+map+'?.dataset.pending)>1 && document.body.innerText.includes("shared")','Brush crosses tile seam');
  await click('Undo');
  await expect(map+'?.dataset.pending==="0"','Brush undo');
  await ev('window.fetch=window.__studioOriginalFetch;true');
  await set('World','Client/World/WdEvent01/WdEvent01.rgn');await click('Load window');
  await expect(map+'?.dataset.tiles==="9" && document.body.innerText.includes("6 legacy header coordinate differences")','Legacy event world loads by filename coordinates');
  await expect('document.body.innerText.includes("8 existing elevation discrepancies")','Existing elevation discrepancies reported');
  assert.deepEqual(errors,[]);console.log(checks.length+'/'+checks.length+' connected terrain browser checks passed; no JS exceptions. No live resource or real draft written.');
  await cdp('Browser.close').catch(()=>{});
 }finally{if(sock)sock.close();proc.kill();await sleep(500);try{fs.rmSync(dir,{recursive:true,force:true,maxRetries:4,retryDelay:300})}catch(e){console.error('Temporary browser profile cleanup:',e.message)}}
})().catch(e=>{console.error(e);process.exitCode=1});
