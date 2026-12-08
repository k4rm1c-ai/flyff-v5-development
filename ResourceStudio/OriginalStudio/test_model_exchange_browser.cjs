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
  await expect('Array.from(document.querySelectorAll(".file-row strong")).some(n=>n.textContent.toLowerCase()==="obj_evexmastree.o3d")','Actual native three-LOD scenery asset found');
  await ev('Array.from(document.querySelectorAll(".file-row")).find(n=>n.querySelector("strong")?.textContent.toLowerCase()==="obj_evexmastree.o3d").click()');
  await expect('document.body.innerText.includes("Collision mesh present")&&Array.from(document.querySelectorAll("details")).some(d=>d.querySelector("summary")?.textContent.includes("Model exchange"))','Native geometry and collision inspection loaded');
  await ev('(()=>{const d=Array.from(document.querySelectorAll("details")).find(d=>d.querySelector("summary")?.textContent.includes("Model exchange"));d.open=true;return true})()');
  await expect('document.body.innerText.includes("Separate collision mesh:")&&document.body.innerText.includes("Indexed vertices")&&document.body.innerText.includes("LOD 2")','All native LOD summaries and collision counts available');
  const dl=path.join(dir,'downloads');fs.mkdirSync(dl,{recursive:true});
  await cdp('Browser.setDownloadBehavior',{behavior:'allow',downloadPath:dl,eventsEnabled:true});
  await click('Download OBJ package');
  const archive=path.join(dl,'obj_evexmastree-geometry.zip');
  await wait(()=>fs.existsSync(archive)&&fs.statSync(archive).size>100,'Actual model ZIP download');
  const script="import sys,zipfile,json,hashlib,pathlib; z=zipfile.ZipFile(sys.argv[1]); m=json.loads(z.read('manifest.json')); assert z.testzip() is None and len(m['lods'])==3 and m['collision_exported'] and not m['native_import_supported']; assert all(hashlib.sha256(z.read(r['path'])).hexdigest()==r['sha256'] for r in m['files']); assert all(('lod%d.obj'%i) in z.namelist() for i in range(3)) and 'collision.obj' in z.namelist(); pathlib.Path(sys.argv[2]).write_bytes(z.read('lod0.obj')); print('ZIP VERIFIED')";
  const obj=path.join(dl,'lod0.obj');assert.match(require('node:child_process').execFileSync('python',['-B','-c',script,archive,obj],{encoding:'utf8'}),/ZIP VERIFIED/);
  checks.push('Actual ZIP download contains three LOD meshes, collision and exact fingerprints');console.log('PASS '+checks.at(-1));
  await cdp('DOM.enable');const dom=await cdp('DOM.getDocument');const node=await cdp('DOM.querySelector',{nodeId:dom.root.nodeId,selector:'input[aria-label="OBJ file for comparison"]'});
  assert.ok(node.nodeId);await cdp('DOM.setFileInputFiles',{nodeId:node.nodeId,files:[obj]});
  await click('Inspect imported OBJ');
  await expect('document.body.innerText.includes("Indexed topology matches exported native LOD. 0 changed positions.")&&document.body.innerText.includes("Native import not enabled.")','Actual imported export matches original topology without native modification');
  const changed=path.join(dl,'changed.obj'),lines=fs.readFileSync(obj,'utf8').split(/\r?\n/);const i=lines.findIndex(x=>x.startsWith('v ')),coords=lines[i].split(/\s+/);coords[1]=String(Number(coords[1])+1);lines[i]=coords.join(' ');fs.writeFileSync(changed,lines.join('\n'));
  await cdp('DOM.setFileInputFiles',{nodeId:node.nodeId,files:[changed]});await click('Inspect imported OBJ');
  await expect('document.body.innerText.includes("1 changed positions. Maximum displacement 1.")','Changed external OBJ position identified without writing O3D');
  const bad=path.join(dl,'invalid.obj');fs.writeFileSync(bad,'v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 4\n');
  await cdp('DOM.setFileInputFiles',{nodeId:node.nodeId,files:[bad]});await click('Inspect imported OBJ');
  await expect('document.body.innerText.includes("OBJ face index out of range")','Invalid external OBJ rejected');
  assert.deepEqual(errors,[]);console.log(checks.length+'/'+checks.length+' model exchange browser checks passed; no JS exceptions. No live resource written; ZIP download and imported OBJ used a temporary directory.');
  await cdp('Browser.close').catch(()=>{});
 }finally{if(sock)sock.close();proc.kill();await sleep(500);try{fs.rmSync(dir,{recursive:true,force:true,maxRetries:4,retryDelay:300})}catch(e){console.error('Temporary browser profile cleanup:',e.message)}}
})().catch(e=>{console.error(e);process.exitCode=1});
