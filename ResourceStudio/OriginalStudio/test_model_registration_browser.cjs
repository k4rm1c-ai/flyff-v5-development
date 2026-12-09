/* Isolated Original registration review browser test. Retain all evidence. */
const assert=require('node:assert/strict');
const fs=require('node:fs'),path=require('node:path'),net=require('node:net');
const {spawn}=require('node:child_process');
const sleep=ms=>new Promise(r=>setTimeout(r,ms));
const base=process.env.STUDIO_REGISTRATION_URL,root=process.env.STUDIO_REGISTRATION_BROWSER_EVIDENCE;
if(!/^http:\/\/127\.0\.0\.1:\d+$/.test(base||'')||base.endsWith(':8767')||!root)throw Error('Use isolated fixture only');
const profile=path.join(root,'browser-profile'),downloads=path.join(root,'downloads');
fs.mkdirSync(profile);fs.mkdirSync(downloads);
const edge=process.env.STUDIO_EDGE||'C:\\Program Files (x86)\\Microsoft\\Edge\\Application\\msedge.exe';
const qaName='obj_studio_reg_browser_qa';
const obj=path.join(root,'browser-input.obj');
fs.writeFileSync(obj,'v 0 0 0\nv 1 0 0\nv 0 1 0\nvt 0 0\nvt 1 0\nvt 0 1\nf 1/1 2/2 3/3\n',{flag:'wx'});
async function wait(fn,label,ms=40000){const end=Date.now()+ms;let last;while(Date.now()<end){try{const result=await fn();if(result)return result}catch(e){last=e}await sleep(150)}throw Error(label+(last?': '+last.message:''))}
async function port(){const s=net.createServer();await new Promise(r=>s.listen(0,'127.0.0.1',r));const p=s.address().port;await new Promise(r=>s.close(r));return p}
(async()=>{
 const p=await port(),checks=[],errors=[];
 const proc=spawn(edge,['--headless=new','--window-size=1440,1000','--no-first-run','--disable-extensions','--remote-debugging-address=127.0.0.1','--remote-debugging-port='+p,'--user-data-dir='+profile,'about:blank'],{stdio:'ignore',windowsHide:true});
 let socket,cdp;
 proc.on('error',e=>errors.push(e.message));
 try{
  const target=await wait(async()=>{const r=await fetch('http://127.0.0.1:'+p+'/json/list');return (await r.json()).find(x=>x.type==='page')},'fixture browser');
  socket=new WebSocket(target.webSocketDebuggerUrl);
  await new Promise((ok,fail)=>{socket.addEventListener('open',ok,{once:true});socket.addEventListener('error',fail,{once:true})});
  let seq=0;const pending=new Map(),downloadStates=new Map();
  socket.addEventListener('message',e=>{const m=JSON.parse(e.data);if(m.id){const cb=pending.get(m.id);if(cb){pending.delete(m.id);m.error?cb.reject(Error(m.error.message)):cb.resolve(m.result)}}else if(m.method==='Runtime.exceptionThrown')errors.push(m.params.exceptionDetails.text);else if(m.method==='Browser.downloadProgress')downloadStates.set(m.params.guid,m.params.state)});
  cdp=(method,params={})=>new Promise((resolve,reject)=>{const id=++seq;pending.set(id,{resolve,reject});socket.send(JSON.stringify({id,method,params}));setTimeout(()=>{if(pending.delete(id))reject(Error('CDP timeout '+method))},15000).unref()});
  const ev=async expression=>{const r=await cdp('Runtime.evaluate',{expression,returnByValue:true,awaitPromise:true,userGesture:true});if(r.exceptionDetails)throw Error(r.exceptionDetails.exception?.description||r.exceptionDetails.text);return r.result.value};
  const expect=async (expression,label)=>{await wait(()=>ev(expression),label);checks.push(label);console.log('PASS '+label)};
  const btn=label=>'Array.from(document.querySelectorAll("button")).find(b=>b.textContent.trim()==='+JSON.stringify(label)+')';
  const click=async label=>ev(btn(label)+'.click()');
  const set=(label,value)=>ev('(()=>{const n=document.querySelector("[aria-label="+JSON.stringify('+JSON.stringify(label)+')+"]");n.value='+JSON.stringify(value)+';n.dispatchEvent(new Event("input",{bubbles:true}));n.dispatchEvent(new Event("change",{bubbles:true}));return true})()');
  await cdp('Runtime.enable');await cdp('Page.enable');await cdp('DOM.enable');
  await cdp('Browser.setDownloadBehavior',{behavior:'allow',downloadPath:downloads,eventsEnabled:true});
  await cdp('Page.navigate',{url:base+'/#model-create'});
  await expect('document.querySelector("[aria-label=\\"Native model texture\\"]")?.value==="aaaa.dds"','Isolated model creator and texture catalog loaded');
  await expect('!'+btn('Preview static registration review'),'Registration action absent before model is saved');
  await set('New model filename',qaName);
  const dom=await cdp('DOM.getDocument'),node=await cdp('DOM.querySelector',{nodeId:dom.root.nodeId,selector:'input[aria-label="LOD 0 OBJ"]'});
  assert.ok(node.nodeId);await cdp('DOM.setFileInputFiles',{nodeId:node.nodeId,files:[obj]});
  await expect(btn('Validate new native model')+'&&!'+btn('Validate new native model')+'.disabled','Synthetic geometry input accepted');
  await click('Validate new native model');
  await expect('document.querySelector("[aria-label=\\"New O3D geometry preview\\"]")?.dataset.ready==="true"&&!'+btn('Save new model package')+'.disabled','Actual native model preview validated');
  await click('Save new model package');
  await expect('document.body.innerText.includes("Existing resources remain unchanged.")&&!!'+btn('Preview static registration review'),'Saved model exposes registration review');
  await click('Preview static registration review');
  await expect('document.body.innerText.includes("Registry-only candidate ID 792 (not reserved)")&&document.body.innerText.includes("754 -> 755 static registry records")&&!!'+btn('Download registration review ZIP'),'Registry candidate and three mirrored records rendered');
  await expect('document.body.innerText.includes("defineObj.h unchanged")&&document.body.innerText.includes("No registration has been applied.")&&document.body.innerText.includes("world/script references")','Reservation and native acceptance limitations visible');
  await expect('document.body.innerText.includes('+JSON.stringify('"studio_reg_browser_qa" 792 MODELTYPE_MESH')+')&&!Array.from(document.querySelectorAll("button")).some(b=>/apply registration|install registration/i.test(b.textContent))','Exact candidate row shown; no apply or install control');
  await click('Download registration review ZIP');
  const downloaded=path.join(downloads,qaName+'-registration-review.zip');
  await wait(()=>Array.from(downloadStates.values()).includes('completed')&&fs.existsSync(downloaded)&&fs.statSync(downloaded).size>1000,'Completed browser ZIP download');
  const zip=path.join(root,'browser-registration-review.zip');
  fs.copyFileSync(downloaded,zip,fs.constants.COPYFILE_EXCL);
  assert.deepEqual(fs.readFileSync(zip),fs.readFileSync(downloaded));
  checks.push('Completed browser ZIP download retained and byte compared');console.log('PASS '+checks.at(-1));
  await set('New model filename','obj_studio_reg_browser_changed');
  await expect('!'+btn('Preview static registration review')+'&&!'+btn('Download registration review ZIP'),'Changed model inputs invalidate old registration controls');
  assert.deepEqual(errors,[]);
  checks.push('No browser JavaScript exceptions');console.log('PASS '+checks.at(-1));
  fs.writeFileSync(path.join(root,'browser-checks.json'),JSON.stringify({checks,errors,qaName,zip},null,2),{flag:'wx'});
  console.log(checks.length+'/'+checks.length+' browser checks passed; ZIP retained.');
 }finally{
  if(cdp)try{await cdp('Browser.close')}catch{}
  if(socket)socket.close();
  await sleep(600);
  if(proc.exitCode===null)proc.kill();
 }
})().catch(e=>{console.error(e);process.exitCode=1});
