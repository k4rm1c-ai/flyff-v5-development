/* Actual checkout UI against an isolated source review fixture. Keep all evidence. */
const assert=require('node:assert/strict');
const fs=require('node:fs'),path=require('node:path'),net=require('node:net');
const {spawn}=require('node:child_process');
const sleep=ms=>new Promise(r=>setTimeout(r,ms));
const base=process.env.STUDIO_MODAL_URL,root=process.env.STUDIO_MODAL_BROWSER_EVIDENCE,revision=process.env.STUDIO_MODAL_REVISION;
if(!/^http:\/\/127\.0\.0\.1:\d+$/.test(base||'')||base.endsWith(':8767')||!root||!['runtime','checkout'].includes(revision))throw Error('Use isolated runtime UI fixture only');
const profile=path.join(root,'browser-profile'),downloads=path.join(root,'downloads');
fs.mkdirSync(profile);fs.mkdirSync(downloads);
const edge=process.env.STUDIO_EDGE||'C:\\Program Files (x86)\\Microsoft\\Edge\\Application\\msedge.exe';
async function wait(fn,label,ms=40000){const end=Date.now()+ms;let last;while(Date.now()<end){try{const result=await fn();if(result)return result}catch(e){last=e}await sleep(150)}throw Error(label+(last?': '+last.message:''))}
async function port(){const s=net.createServer();await new Promise(r=>s.listen(0,'127.0.0.1',r));const p=s.address().port;await new Promise(r=>s.close(r));return p}
(async()=>{
 const p=await port(),checks=[],errors=[];
 const proc=spawn(edge,['--headless=new','--window-size=1440,1100','--no-first-run','--disable-extensions','--remote-debugging-address=127.0.0.1','--remote-debugging-port='+p,'--user-data-dir='+profile,'about:blank'],{stdio:'ignore',windowsHide:true});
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
  const set=(label,value)=>ev('(()=>{const n=document.querySelector("[aria-label="+JSON.stringify('+JSON.stringify(label)+')+"]");n.value='+JSON.stringify(String(value))+';n.dispatchEvent(new Event("input",{bubbles:true}));n.dispatchEvent(new Event("change",{bubbles:true}));return true})()');
  const validate='Validate modal source review',download='Download modal review ZIP';
  const dl=btn(download);
  const listing=name=>'Array.from(document.querySelectorAll(".ui-list .file-row")).find(b=>b.querySelector("strong")?.textContent==='+JSON.stringify(name)+')';
  const has=text=>'document.body.innerText.includes('+JSON.stringify(text)+')';
  const rect='document.querySelector("[data-modal-rect]")?.dataset.modalRect';
  const value=label=>'document.querySelector("[aria-label="+JSON.stringify('+JSON.stringify(label)+')+"]")?.value';
  const title='Duration removal confirmation',message='Message boxes (dynamic children)';
  const small=revision==='runtime';
  const zips={};
  async function downloadExact(windowId){
   downloadStates.clear();
   await click(download);
   const downloaded=path.join(downloads,windowId+'-modal-review.zip');
   await wait(()=>Array.from(downloadStates.values()).includes('completed')&&fs.existsSync(downloaded)&&fs.statSync(downloaded).size>1000,'Completed '+windowId+' ZIP download');
   const zip=path.join(root,windowId+'-browser-review.zip');
   fs.copyFileSync(downloaded,zip,fs.constants.COPYFILE_EXCL);
   assert.deepEqual(fs.readFileSync(zip),fs.readFileSync(downloaded));
   zips[windowId]=zip;
   checks.push('Completed '+windowId+' ZIP retained and byte compared');console.log('PASS '+checks.at(-1))
  }
  await cdp('Runtime.enable');await cdp('Page.enable');await cdp('Browser.setDownloadBehavior',{behavior:'allow',downloadPath:downloads,eventsEnabled:true});
  await cdp('Page.navigate',{url:base+'/#ui'});
  await expect('!!'+listing(title)+'&&!!'+listing(message),'Both actual runtime modal windows listed');
  await expect('!'+btn(validate),'No modal controls before opening a window');
  await ev(listing(title)+'.click()');
  await expect(has('Revision: '+revision+' duration revision')+'&&!!'+btn(validate),'Correct Duration source revision displayed');
  await expect(value('Duration title')+'==="Remove duration"&&'+value('Duration prompt')+'==="Remove %s? The remaining duration will be lost."','Original title and item placeholder loaded');
  await expect(has('Duration inherits MB_YESNO geometry')+'&&'+has('No (default focus)')+'&&'+has('Sample client '+(small?'244 x 112':'292 x 128')),'Inherited size and protected default No focus shown');
  await expect(dl+'.disabled','Duration export disabled before review');
  await set('Duration prompt','Remove %s now?');await click(validate);
  await expect(has('Prompt must retain one %s item placeholder')+'&&'+dl+'.disabled','Missing duration-loss warning rejected');
  await set('Duration title','Remove effect duration');await set('Duration prompt','Remove %s now? The remaining duration will be lost.');await click(validate);
  await expect(has('Verified modal source review only')+'&&'+has('Remove effect duration')+'&&!'+dl+'.disabled','Duration title and prompt validated');
  await expect(has('Remove [effect name] now? The remaining duration will be lost.'),'Duration schematic substitutes item-name placeholder');
  await downloadExact('duration');
  await set('Duration title','Remove effect');
  await expect(dl+'.disabled&&!'+has('Verified modal source review only'),'Duration edit invalidates reviewed ZIP');
  await ev(listing(message)+'.click()');
  await expect(has('Revision: '+(small?'runtime dynamic sizing':'checkout minimum outer size 304x160'))+'&&'+value('Message text inset Left')+'==="10"','Correct dynamic-message revision and original inset loaded');
  await expect(has('Shared layout affects supported CWndMessageBox types')+'&&'+has('MB_ABORTRETRYIGNORE')+'&&'+has('existing shared-rectangle overlap'),'Shared modes and existing overlap limitation disclosed');
  await expect(rect+'==='+JSON.stringify(small?'10,10,234,77':'10,10,282,93')+'&&'+dl+'.disabled','Original client-relative text rectangle shown');
  await set('Message text inset Bottom',34);await click(validate);
  await expect(has('Insets must be left/right 10-30')+'&&'+dl+'.disabled','Inset entering reserved button row rejected');
  for(const [label,v] of [['Left',12],['Top',12],['Right',12],['Bottom',38]])await set('Message text inset '+label,v);
  await click(validate);
  await expect(has('Verified modal source review only')+'&&'+rect+'==='+JSON.stringify(small?'12,12,232,74':'12,12,280,90')+'&&!'+dl+'.disabled','New text inset and rectangle validated');
  await expect(has('rect.DeflateRect( 12, 12, 12, 38 );'),'Exact source inset diff displayed');
  await downloadExact('message');
  await set('Message text inset Left',13);
  await expect(dl+'.disabled&&'+rect+'==='+JSON.stringify(small?'10,10,234,77':'10,10,282,93'),'Inset edit clears previous reviewed rectangle and export');
  await click('Close runtime review');
  await expect('!'+btn(validate)+'&&!'+btn(download),'Closing modal editor clears review state');
  assert.deepEqual(errors,[]);checks.push('No browser JavaScript exceptions');console.log('PASS '+checks.at(-1));
  fs.writeFileSync(path.join(root,'browser-checks.json'),JSON.stringify({checks,errors,revision,zips},null,2),{flag:'wx'});
  console.log(checks.length+'/'+checks.length+' modal browser checks passed; ZIPs retained.');
 }finally{
  if(cdp)try{await cdp('Browser.close')}catch{}
  if(socket)socket.close();
  await sleep(600);
  if(proc.exitCode===null)proc.kill();
 }
})().catch(e=>{console.error(e);process.exitCode=1});
