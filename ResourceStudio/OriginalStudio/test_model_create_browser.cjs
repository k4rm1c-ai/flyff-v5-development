/* Actual new-model creation, review and ZIP download; remove only this test's uniquely named draft. */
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
 const qaName='obj_studio_qa'+require('node:crypto').randomBytes(4).toString('hex'),draftRoot=path.resolve(__dirname,'..','Drafts','OriginalStudio');
 let qaId=null;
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
  await cdp('Runtime.enable');await cdp('Page.enable');await cdp('Page.navigate',{url:base+'/#model-create'});
  const enabled=label=>'!Array.from(document.querySelectorAll("button")).find(b=>b.textContent.trim()==='+JSON.stringify(label)+').disabled';
  const set=(label,value)=>ev('(()=>{const n=Array.from(document.querySelectorAll("[aria-label]")).find(n=>n.getAttribute("aria-label")==='+JSON.stringify(label)+');if(!n)throw Error("Field missing");if(n.type==="checkbox")n.checked='+JSON.stringify(value)+';else n.value='+JSON.stringify(String(value))+';n.dispatchEvent(new Event("input",{bubbles:true}));n.dispatchEvent(new Event("change",{bubbles:true}));return true})()');
  const canvas='Array.from(document.querySelectorAll("canvas")).find(n=>n.getAttribute("aria-label")==="New O3D geometry preview")';
  await expect('Array.from(document.querySelectorAll("select")).some(n=>n.getAttribute("aria-label")==="Native model texture"&&n.value==="aaaa.dds")','New model creator opens with native texture catalog');
  const header='v 0 0 0\nv 1 0 0\nv 0 1 0\nv 0 0 1\nvt 0 0\nvt 1 0\nvt 0 1\n';
  const faces=['f 1/1 3/3 2/2','f 1/1 2/2 4/3','f 1/1 4/2 3/3','f 2/1 3/2 4/3'];
  const meshes=[4,3,2].map((n,i)=>{const f=path.join(dir,'qa-lod'+i+'.obj');fs.writeFileSync(f,header+faces.slice(0,n).join('\n')+'\n');return f});
  await cdp('DOM.enable');const dom=await cdp('DOM.getDocument');
  async function inputFile(label,file){const r=await cdp('DOM.querySelector',{nodeId:dom.root.nodeId,selector:'input[aria-label="'+label+'"]'});assert.ok(r.nodeId);await cdp('DOM.setFileInputFiles',{nodeId:r.nodeId,files:[file]})}
  await set('New model filename','obj_aaaa');await inputFile('LOD 0 OBJ',meshes[0]);await click('Validate new native model');
  await expect('document.body.innerText.includes("Model file already exists")&&!('+enabled('Save new model package')+')','Existing model target cannot be overwritten');
  await set('New model filename',qaName);await set('New model LOD count',3);await inputFile('LOD 1 OBJ',meshes[1]);await inputFile('LOD 2 OBJ',meshes[2]);await set('New model collision mode','box');
  await click('Validate new native model');
  await expect(canvas+'?.dataset.ready==="true"&&document.body.innerText.includes("3 render LODs | 2 matching native files | 12 collision triangles")&&'+enabled('Save new model package'),'New independent O3D with all three authored LODs and box collision validates');
  await expect(canvas+'.dataset.drawnTriangles==="16"','Render mesh and generated collision overlay drawn');
  const high=await ev(canvas+'.toDataURL()');
  await set('Preview model LOD',2);
  await expect(canvas+'.dataset.lod==="2"&&'+canvas+'.dataset.drawnTriangles==="14"&&'+canvas+'.toDataURL()!=='+JSON.stringify(high),'Low-detail native geometry displayed');
  await set('Show collision outline',false);
  await expect(canvas+'.dataset.drawnTriangles==="2"','Collision outline can be isolated from render geometry');
  await set('New model LOD count',1);await expect('!('+enabled('Save new model package')+')&&'+canvas+'.dataset.ready==="false"','Changing input invalidates verified plan');
  await set('New model LOD count',3);await click('Validate new native model');
  await expect(canvas+'?.dataset.ready==="true"&&'+enabled('Save new model package'),'Edited inputs revalidated before save');
  await click('Save new model package');
  await expect('document.body.innerText.includes("saved. Existing resources remain unchanged.")&&'+enabled('Download saved model ZIP'),'Actual new model review package saved');
  qaId=await ev('document.body.innerText.match(/New model package ([a-f0-9]{16}) saved/)[1]');
  const manifest=JSON.parse(fs.readFileSync(path.join(draftRoot,qaId,'manifest.json'),'utf8'));
  assert.equal(manifest.validation.name,qaName);assert.equal(manifest.files.length,2);assert.equal(manifest.validation.numeric_id_assigned,false);
  const dl=path.join(dir,'downloads');fs.mkdirSync(dl,{recursive:true});await cdp('Browser.setDownloadBehavior',{behavior:'allow',downloadPath:dl,eventsEnabled:true});
  await click('Download saved model ZIP');
  const file=path.join(dl,qaName+'-model-review.zip');await wait(()=>fs.existsSync(file)&&fs.statSync(file).size>100,'Actual new model ZIP download');
  const script="import sys,zipfile,json,hashlib,pathlib; import native_model as nm; z=zipfile.ZipFile(sys.argv[1]); m=json.loads(z.read('manifest.json')); rows=m['files']; a,b=[z.read(r['path']) for r in rows]; d=nm.parse(a,sys.argv[2]+'.o3d'); assert z.testzip() is None and len(rows)==2 and a==b and d['version']==22 and d['group_counts']==[1,1,1] and d['collision']['face_count']==12 and [o['face_count'] for o in d['objects']]==[4,3,2]; assert all(hashlib.sha256(z.read(r['path'])).hexdigest()==r['after'] for r in rows); assert all(not (pathlib.Path.cwd().parents[1]/r['path']).exists() for r in rows); assert all('inputs/lod%d.obj'%i in z.namelist() for i in range(3)); print('ZIP VERIFIED')";
  assert.match(require('node:child_process').execFileSync('python',['-B','-c',script,file,qaName],{encoding:'utf8'}),/ZIP VERIFIED/);
  checks.push('Actual ZIP contains exact paired O3D, artist LOD inputs and manifest');console.log('PASS '+checks.at(-1));
  await click('Open saved model in Drafts & review');
  await expect('Array.from(document.querySelectorAll(".card h3")).some(n=>n.textContent==="Native new model package - '+qaId+'")','Saved model is discoverable in Drafts & review');
  await ev('Array.from(document.querySelectorAll(".card")).find(c=>c.querySelector("h3")?.textContent==='+JSON.stringify('Native new model package - '+qaId)+').querySelector("button").click()');
  await expect('document.body.innerText.includes("Absent (new file)")&&document.body.innerText.includes("New model package: both client/server targets must be absent")&&Array.from(document.querySelectorAll("button")).some(b=>b.textContent==="Download verified model ZIP")','New file review and verified archive controls');
  await expect('!Array.from(document.querySelectorAll(".card")).find(c=>c.querySelector("h3")?.textContent==='+JSON.stringify('Native new model package - '+qaId)+').innerText.includes("Apply native resource draft")','Direct live Apply unavailable for new model package');
  assert.deepEqual(errors,[]);console.log(checks.length+'/'+checks.length+' new model authoring browser checks passed; no JS exceptions. No live resource written; the uniquely named QA review draft and ZIP are isolated.');
  await cdp('Browser.close').catch(()=>{});
 }finally{
   if(sock)sock.close();proc.kill();await sleep(500);
   // Never remove another draft. Clean only the exact package created by
   // this test, or its unique test name if the response was interrupted.
   if(fs.existsSync(draftRoot))for(const id of fs.readdirSync(draftRoot)){
    if(!/^[a-f0-9]{16}$/.test(id)||(qaId&&id!==qaId))continue;
    const folder=path.join(draftRoot,id),manifest=path.join(folder,'manifest.json');
    if(!fs.existsSync(manifest)||fs.lstatSync(folder).isSymbolicLink())continue;
    let d;try{d=JSON.parse(fs.readFileSync(manifest,'utf8'))}catch{continue}
    if(d.id===id&&d.kind==='Native new model package'&&d.runtime_modified===false&&d.validation?.request?.name===qaName&&d.files?.length===2&&d.files.every(f=>f.creation===true&&f.before===null&&['Client/Model/'+qaName+'.o3d','Server/Resource/Model/'+qaName+'.o3d'].includes(f.path))){
      fs.rmSync(folder,{recursive:true,force:false,maxRetries:4,retryDelay:300});console.log('Removed exact QA review draft '+id)
    }
   }
   try{fs.rmSync(dir,{recursive:true,force:true,maxRetries:4,retryDelay:300})}catch(e){console.error('Temporary browser profile cleanup:',e.message)}}
})().catch(e=>{console.error(e);process.exitCode=1});
