/* Actual new-effect creation, review and ZIP download; remove only this test's uniquely named draft. */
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
 const qaName='sfx_studio_qa'+require('node:crypto').randomBytes(4).toString('hex'),draftRoot=path.resolve(__dirname,'..','Drafts','OriginalStudio');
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
  await cdp('Runtime.enable');await cdp('Page.enable');await cdp('Page.navigate',{url:base+'/#sfx-create'});
  const enabled=label=>'!Array.from(document.querySelectorAll("button")).find(b=>b.textContent.trim()==='+JSON.stringify(label)+').disabled';
  const set=(label,value)=>ev('(()=>{const n=Array.from(document.querySelectorAll("[aria-label]")).find(n=>n.getAttribute("aria-label")==='+JSON.stringify(label)+');if(!n)throw Error("Field missing");n.value='+JSON.stringify(String(value))+';n.dispatchEvent(new Event("input",{bubbles:true}));n.dispatchEvent(new Event("change",{bubbles:true}));return true})()');
  const canvas='Array.from(document.querySelectorAll("canvas")).find(n=>n.getAttribute("aria-label")==="Rendered native SFX preview")';
  await expect('Array.from(document.querySelectorAll("input")).some(n=>n.getAttribute("aria-label")==="New effect filename")','New effect creator opens');
  await set('New effect filename','sfx_HitMiss01');await click('Start new effect');
  await expect('document.body.innerText.includes("Effect file already exists")||document.body.innerText.includes("Effect name already registered")','Existing effect name rejected');
  await set('New effect filename',qaName);await set('New effect format','SFX0.3');await click('Start new effect');
  await expect('document.body.innerText.includes("Empty native header")&&document.body.innerText.includes("numeric ID not assigned")&&Array.from(document.querySelectorAll("select")).some(n=>n.getAttribute("aria-label")==="Composition asset"&&n.options.length>100)','New native format and empty-header identity verified');
  await set('Composition asset search','hit1.dds');await set('Composition asset','hit1.dds');await set('New SFX part name','QA billboard');await set('Composition billboard duration',45);
  await click('Queue asset operation');
  await expect('document.body.innerText.includes("Create Billboard hit1.dds | 45 frames at 0")','Fresh billboard created from selected texture');
  await set('Composition operation','create_particle');await set('Composition asset search','cure1.dds');await set('Composition asset','cure1.dds');await set('Composition billboard duration',30);await click('Queue asset operation');
  await set('Composition operation','create_mesh');await set('Composition asset search','obj_aaaa.o3d');await set('Composition asset','obj_aaaa.o3d');await click('Queue asset operation');
  await set('Composition operation','create_custom_mesh');await set('Composition asset search','cure2.dds');await set('Composition asset','cure2.dds');await click('Queue asset operation');
  await click('Validate new effect package');
  await expect('document.body.innerText.includes("Verified new native effect")&&document.body.innerText.includes("4 parts | 8 keyframes")&&document.body.innerText.includes("9 pinned registry mirrors")&&'+enabled('Save new effect package'),'All four part types validated from an empty SFX0.3 header');
  await ev('(()=>{const d=Array.from(document.querySelectorAll("details")).find(x=>x.querySelector("summary")?.textContent==="SFX rendered preview");d.open=true;return true})()');
  await click('Load playback snapshot');
  await expect(canvas+'?.dataset.ready==="true"&&document.body.innerText.includes("Loaded new-effect snapshot")','Unregistered effect renders without installing a source file');
  await set('SFX solo part',1);await set('SFX preview frame',9);
  await expect(canvas+'.dataset.particles==="40"&&Number('+canvas+'.dataset.sprites)>0','Fresh emitter renders actual textured sprites');
  await set('SFX solo part',2);await set('SFX preview frame',10);
  await expect(canvas+'.dataset.wireframes==="1"','Fresh native mesh renders in new-file playback');
  await click('Save new effect package');
  await expect('document.body.innerText.includes("saved. Existing resources remain unchanged.")&&'+enabled('Download saved effect ZIP'),'Actual new-file review draft saved');
  qaId=await ev('document.body.innerText.match(/New effect package ([a-f0-9]{16}) saved/)[1]');
  assert.match(qaId,/^[a-f0-9]{16}$/);
  const manifest=JSON.parse(fs.readFileSync(path.join(draftRoot,qaId,'manifest.json'),'utf8'));
  assert.equal(manifest.validation.name,qaName);assert.equal(manifest.files.length,1);assert.equal(manifest.validation.numeric_id_assigned,false);
  const dl=path.join(dir,'downloads');fs.mkdirSync(dl,{recursive:true});
  await cdp('Browser.setDownloadBehavior',{behavior:'allow',downloadPath:dl,eventsEnabled:true});
  await click('Download saved effect ZIP');
  const file=path.join(dl,qaName+'-effect-review.zip');
  await wait(()=>fs.existsSync(file)&&fs.statSync(file).size>100,'Actual new effect ZIP download');
  const script="import sys,zipfile,json,hashlib,pathlib; import native_motion_fx as fx; z=zipfile.ZipFile(sys.argv[1]); d=json.loads(z.read('manifest.json')); r=d['files'][0]; raw=z.read(r['path']); f=fx.sfx(raw); assert z.testzip() is None and len(d['files'])==1 and d['validation']['name']==sys.argv[2] and not d['validation']['numeric_id_assigned']; assert f['format']=='SFX0.3' and f['part_count']==4 and f['key_count']==8; assert hashlib.sha256(raw).hexdigest()==r['after']; assert not (pathlib.Path.cwd().parents[1]/r['path']).exists(); assert 'REGISTRATION-REVIEW.txt' in z.namelist(); print('ZIP VERIFIED')";
  assert.match(require('node:child_process').execFileSync('python',['-B','-c',script,file,qaName],{encoding:'utf8'}),/ZIP VERIFIED/);
  checks.push('Actual ZIP contains exact new native SFX, manifest and registration review');console.log('PASS '+checks.at(-1));
  await click('Open saved effect in Drafts & review');
  await expect('Array.from(document.querySelectorAll(".card h3")).some(n=>n.textContent==="Native new effect package - '+qaId+'")','Saved new effect is discoverable in Drafts & review');
  await ev('Array.from(document.querySelectorAll(".card")).find(c=>c.querySelector("h3")?.textContent==='+JSON.stringify('Native new effect package - '+qaId)+').querySelector("button").click()');
  await expect('document.body.innerText.includes("Absent (new file)")&&document.body.innerText.includes("New effect package: the client SFX target must be absent")&&Array.from(document.querySelectorAll("button")).some(b=>b.textContent==="Download verified effect ZIP")','Exact new-file review and verified archive action');
  await expect('!Array.from(document.querySelectorAll(".card")).find(c=>c.querySelector("h3")?.textContent==='+JSON.stringify('Native new effect package - '+qaId)+').innerText.includes("Apply native resource draft")','Direct live Apply unavailable for new effect package');
  assert.deepEqual(errors,[]);console.log(checks.length+'/'+checks.length+' new effect authoring browser checks passed; no JS exceptions. No live resource written; the uniquely named QA review draft and ZIP are isolated.');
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
    if(d.id===id&&d.kind==='Native new effect package'&&d.runtime_modified===false&&d.validation?.request?.name===qaName&&d.files?.length===1&&d.files[0].creation===true&&d.files[0].before===null&&d.files[0].path==='Client/SFX/'+qaName+'.sfx'){
      fs.rmSync(folder,{recursive:true,force:false,maxRetries:4,retryDelay:300});console.log('Removed exact QA review draft '+id)
    }
   }
   try{fs.rmSync(dir,{recursive:true,force:true,maxRetries:4,retryDelay:300})}catch(e){console.error('Temporary browser profile cleanup:',e.message)}}
})().catch(e=>{console.error(e);process.exitCode=1});
