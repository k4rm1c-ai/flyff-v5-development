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
  await cdp('Runtime.enable');await cdp('Page.enable');await cdp('Page.navigate',{url:base+'/#models'});
  await expect('Array.from(document.querySelectorAll("input")).some(n=>n.placeholder==="Find native asset")','Native model browser opens');
  await ev('(()=>{const s=Array.from(document.querySelectorAll("select")).find(s=>Array.from(s.options).some(o=>o.value===".o3d"));s.value=".o3d";s.dispatchEvent(new Event("change",{bubbles:true}));const q=Array.from(document.querySelectorAll("input")).find(n=>n.placeholder==="Find native asset");q.value="obj_evexmastree.o3d";return true})()');
  await click('Search');
  await expect('Array.from(document.querySelectorAll(".file-row strong")).some(n=>n.textContent.toLowerCase()==="obj_evexmastree.o3d")','Native three-LOD model found');
  await ev('Array.from(document.querySelectorAll(".file-row")).find(n=>n.querySelector("strong")?.textContent.toLowerCase()==="obj_evexmastree.o3d").click()');
  await expect('Array.from(document.querySelectorAll("details")).some(d=>d.querySelector("summary")?.textContent==="Native static geometry & collision")','Static geometry panel loaded');
  await ev('(()=>{for(const d of document.querySelectorAll("details"))if(d.querySelector("summary")?.textContent.includes("Model exchange")||d.querySelector("summary")?.textContent==="Native static geometry & collision")d.open=true;return true})()');
  const set=(label,value)=>ev('(()=>{const n=Array.from(document.querySelectorAll("[aria-label]")).find(n=>n.getAttribute("aria-label")==='+JSON.stringify(label)+');n.value='+JSON.stringify(String(value))+';n.dispatchEvent(new Event("input",{bubbles:true}));n.dispatchEvent(new Event("change",{bubbles:true}));return true})()');
  const enabled=label=>'!Array.from(document.querySelectorAll("button")).find(b=>b.textContent.trim()==='+JSON.stringify(label)+').disabled';
  await set('Geometry scale X',1.2);await set('Geometry scale Y',.9);await set('Geometry scale Z',1.1);await set('Geometry translation X',.25);await set('Geometry translation Y',.5);await set('Geometry translation Z',-.25);
  await click('Validate geometry transform');
  await expect('document.body.innerText.includes("10 native mesh records | Exact topology and original vertex mapping retained.")&&'+enabled('Save native geometry draft'),'All three LODs and collision validate together');
  await set('Geometry edit scope','current');
  await expect('!('+enabled('Save native geometry draft')+')','Changing target invalidates verified draft');
  await click('Validate geometry transform');
  await expect('document.body.innerText.includes("3 native mesh records | Exact topology and original vertex mapping retained.")','Only selected LOD transformed');
  await set('Geometry scale X',0);await click('Validate geometry transform');
  await expect('document.body.innerText.includes("Invalid positive XYZ scale")&&!('+enabled('Save native geometry draft')+')','Zero scale rejected; save blocked');
  await set('Geometry scale X',1.2);
  const dl=path.join(dir,'downloads');fs.mkdirSync(dl,{recursive:true});await cdp('Browser.setDownloadBehavior',{behavior:'allow',downloadPath:dl,eventsEnabled:true});
  await click('Download OBJ package');
  const archive=path.join(dl,'obj_evexmastree-geometry.zip');
  await wait(()=>fs.existsSync(archive)&&fs.statSync(archive).size>100,'Actual model ZIP download');
  const obj=path.join(dl,'collision.obj');
  const py="import sys,zipfile,pathlib; z=zipfile.ZipFile(sys.argv[1]); text=z.read('collision.obj').decode('ascii'); lines=[]\nfor l in text.splitlines():\n if l.startswith('v '):\n  p=list(map(float,l.split()[1:])); l='v '+' '.join(format(v*s+t,'.9g') for v,s,t in zip(p,[1.2,.9,1.1],[.25,.5,.25]))\n lines.append(l)\npathlib.Path(sys.argv[2]).write_text('\\n'.join(lines),encoding='ascii')";
  require('node:child_process').execFileSync('python',['-B','-c',py,archive,obj]);
  await set('Geometry edit scope','collision');
  await cdp('DOM.enable');const dom=await cdp('DOM.getDocument');const node=await cdp('DOM.querySelector',{nodeId:dom.root.nodeId,selector:'input[aria-label="OBJ for static geometry import"]'});
  assert.ok(node.nodeId);await cdp('DOM.setFileInputFiles',{nodeId:node.nodeId,files:[obj]});
  await click('Validate OBJ geometry import');
  await expect('document.body.innerText.includes("OBJ transform verified:")&&document.body.innerText.includes("1 native mesh records | Exact topology and original vertex mapping retained.")&&'+enabled('Save native geometry draft'),'Uploaded collision OBJ produces validated native transform');
  const fields=await ev('Array.from(document.querySelectorAll("input")).filter(n=>n.getAttribute("aria-label")?.startsWith("Geometry ")).map(n=>Number(n.value))');
  assert.deepEqual(fields,[1.2,.9,1.1,.25,.5,-.25]);
  checks.push('Imported affine coefficients match native axes');console.log('PASS '+checks.at(-1));
  await ev('(()=>{const f=window.fetch;window.fetch=async(u,o)=>{if(String(u)==="/v2/model/geometry/draft"){window.__geometryDraft=JSON.parse(o.body);return new Response(JSON.stringify({id:"fixture"}),{status:200,headers:{"Content-Type":"application/json"}})}return f(u,o)};return true})()');
  await click('Save native geometry draft');
  await expect('window.__geometryDraft?.changes.scope==="collision"&&window.__geometryDraft.changes.scale.join(",")==="1.2,0.9,1.1"&&window.__geometryDraft.changes.translation.join(",")==="0.25,0.5,-0.25"&&window.__geometryDraft.sha256.length===64','Save uses exact verified native transform intent');
  assert.deepEqual(errors,[]);console.log(checks.length+'/'+checks.length+' static geometry browser checks passed; no JS exceptions. No live resource written; ZIP download and imported OBJ used a temporary directory.');
  await cdp('Browser.close').catch(()=>{});
 }finally{if(sock)sock.close();proc.kill();await sleep(500);try{fs.rmSync(dir,{recursive:true,force:true,maxRetries:4,retryDelay:300})}catch(e){console.error('Temporary browser profile cleanup:',e.message)}}
})().catch(e=>{console.error(e);process.exitCode=1});
