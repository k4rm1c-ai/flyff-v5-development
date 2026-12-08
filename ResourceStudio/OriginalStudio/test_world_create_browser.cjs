/* Actual new-world creation, review and ZIP download; remove only this test's uniquely named draft. */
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
 const qaName='WdStudioQa'+require('node:crypto').randomBytes(4).toString('hex'),draftRoot=path.resolve(__dirname,'..','Drafts','OriginalStudio');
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
  await cdp('Runtime.enable');await cdp('Page.enable');await cdp('Page.navigate',{url:base+'/#world-create'});
  const enabled=label=>'!Array.from(document.querySelectorAll("button")).find(b=>b.textContent.trim()==='+JSON.stringify(label)+').disabled';
  const set=(label,value)=>ev('(()=>{const e=Array.from(document.querySelectorAll("[aria-label]")).find(n=>n.getAttribute("aria-label")==='+JSON.stringify(label)+');if(!e)throw Error("Field missing");if(e.type==="checkbox")e.checked='+JSON.stringify(value)+';else e.value='+JSON.stringify(String(value))+';e.dispatchEvent(new Event("input",{bubbles:true}));e.dispatchEvent(new Event("change",{bubbles:true}));return true})()');
  const img='Array.from(document.querySelectorAll("img")).find(n=>n.getAttribute("aria-label")==="New world terrain preview")';
  await expect('Array.from(document.querySelectorAll("select")).some(n=>n.getAttribute("aria-label")==="World base texture"&&n.options.length>=100)','Native new-world creator and registered texture picker open');
  await set('New world name','WdMadrigal');
  await click('Preview new world');
  await expect('document.body.innerText.includes("World folder already exists")&&Array.from(document.querySelectorAll("button")).find(b=>b.textContent==="Save new world package").disabled','Existing registered world cannot be overwritten');
  await set('New world name',qaName);await set('World width tiles',2);await set('World depth tiles',2);await set('Base terrain height',100);await set('Terrain relief amplitude',20);await set('Enable world water',true);await set('World water level',100);
  await click('Preview new world');
  await expect('document.body.innerText.includes("4 landscape tiles | 14 native files | 4 exact shared seams")&&'+img+'?.dataset.ready==="true"&&'+img+'.naturalWidth===128&&'+enabled('Save new world package'),'Generated native terrain preview and exact seam/package counts');
  await expect('document.body.innerText.includes("numeric world ID not assigned")&&document.body.innerText.includes("No inherited static objects, dynamic objects or spawn regions")','Registration checklist and empty authored records visible');
  await set('Terrain relief amplitude',0);
  await expect('!('+enabled('Save new world package')+')&&'+img+'.dataset.ready==="false"','Changing settings invalidates the reviewed plan');
  await set('Terrain relief amplitude',20);await click('Preview new world');
  await expect(enabled('Save new world package')+'&&'+img+'?.dataset.ready==="true"','Changed form revalidated before save');
  await click('Save new world package');
  await expect('document.body.innerText.includes("saved. Live game resources unchanged.")&&'+enabled('Download saved world ZIP'),'Actual unregistered package saved through Studio');
  qaId=await ev('document.body.innerText.match(/New world package ([a-f0-9]{16}) saved/)[1]');
  assert.match(qaId,/^[a-f0-9]{16}$/);
  const manifest=JSON.parse(fs.readFileSync(path.join(draftRoot,qaId,'manifest.json'),'utf8'));
  assert.equal(manifest.validation.name,qaName);assert.equal(manifest.files.length,14);assert.equal(manifest.validation.world_id_assigned,false);
  const dl=path.join(dir,'downloads');fs.mkdirSync(dl,{recursive:true});
  await cdp('Browser.setDownloadBehavior',{behavior:'allow',downloadPath:dl,eventsEnabled:true});
  await click('Download saved world ZIP');
  const file=path.join(dl,qaName+'-world-review.zip');
  await wait(()=>fs.existsSync(file)&&fs.statSync(file).size>100,'Actual ZIP download');
  const raw=fs.readFileSync(file);assert.equal(raw.readUInt32LE(0),0x04034b50);
  const script="import sys,zipfile,json,hashlib; z=zipfile.ZipFile(sys.argv[1]); d=json.loads(z.read('manifest.json')); assert z.testzip() is None and len(d['files'])==14 and d['validation']['name']==sys.argv[2] and not d['validation']['world_id_assigned']; assert all(hashlib.sha256(z.read(r['path'])).hexdigest()==r['after'] for r in d['files']); assert 'REGISTRATION-REVIEW.txt' in z.namelist(); print('ZIP VERIFIED')";
  assert.match(require('node:child_process').execFileSync('python',['-B','-c',script,file,qaName],{encoding:'utf8'}),/ZIP VERIFIED/);
  checks.push('Actual ZIP download contains all 14 exact native files');console.log('PASS '+checks.at(-1));
  await click('Open saved world in Drafts & review');
  await expect('Array.from(document.querySelectorAll(".card h3")).some(n=>n.textContent==="Native new world package - '+qaId+'")','Saved package is discoverable in Drafts & review');
  await ev('Array.from(document.querySelectorAll(".card")).find(c=>c.querySelector("h3")?.textContent==='+JSON.stringify('Native new world package - '+qaId)+').querySelector("button").click()');
  await expect('document.body.innerText.includes("Absent (new file)")&&document.body.innerText.includes("New world package: all file targets must be absent")&&Array.from(document.querySelectorAll("button")).some(b=>b.textContent==="Download verified world ZIP")','Verified new-file review and archive action available');
  await expect('!Array.from(document.querySelectorAll(".card")).find(c=>c.querySelector("h3")?.textContent==='+JSON.stringify('Native new world package - '+qaId)+').innerText.includes("Apply native resource draft")','New world cannot be directly applied');
  assert.deepEqual(errors,[]);console.log(checks.length+'/'+checks.length+' new world authoring browser checks passed; no JS exceptions. No live resource written; the uniquely named QA review draft and ZIP are isolated.');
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
    if(d.id===id&&d.kind==='Native new world package'&&d.runtime_modified===false&&d.validation?.request?.name===qaName&&d.files?.every(f=>f.creation===true&&f.before===null&&(f.path.startsWith('Client/World/'+qaName+'/')||f.path.startsWith('Server/Resource/World/'+qaName+'/')))){
      fs.rmSync(folder,{recursive:true,force:false,maxRetries:4,retryDelay:300});console.log('Removed exact QA review draft '+id)
    }
   }
   try{fs.rmSync(dir,{recursive:true,force:true,maxRetries:4,retryDelay:300})}catch(e){console.error('Temporary browser profile cleanup:',e.message)}}
})().catch(e=>{console.error(e);process.exitCode=1});
