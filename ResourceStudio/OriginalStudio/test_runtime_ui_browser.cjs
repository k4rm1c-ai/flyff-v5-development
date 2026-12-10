/* Actual checkout UI against an isolated source review fixture. Keep all evidence. */
const assert=require('node:assert/strict');
const fs=require('node:fs'),path=require('node:path'),net=require('node:net');
const {spawn}=require('node:child_process');
const sleep=ms=>new Promise(r=>setTimeout(r,ms));
const base=process.env.STUDIO_RUNTIME_UI_URL,root=process.env.STUDIO_RUNTIME_UI_BROWSER_EVIDENCE,revision=process.env.STUDIO_RUNTIME_UI_REVISION;
if(!/^http:\/\/127\.0\.0\.1:\d+$/.test(base||'')||base.endsWith(':8767')||!root||!['direct child creation','native-applet factory'].includes(revision))throw Error('Use isolated runtime UI fixture only');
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
  const rect=id=>'document.querySelector("[data-runtime-control=\\"'+id+'\\"]")?.dataset.rect';
  const validate='Validate runtime position review',download='Download runtime UI review ZIP';
  const dlbtn=btn(download);
  await cdp('Runtime.enable');await cdp('Page.enable');await cdp('Browser.setDownloadBehavior',{behavior:'allow',downloadPath:downloads,eventsEnabled:true});
  await cdp('Page.navigate',{url:base+'/#ui'});
  const listing='Array.from(document.querySelectorAll(".ui-list .file-row")).find(b=>b.querySelector("strong")?.textContent==="Element Change")';
  await expect('!!'+listing,'Element Change listed in runtime C++ windows');
  await expect('!'+btn(validate),'Review controls absent before opening window');
  await ev(listing+'.click()');
  await expect('document.body.innerText.includes('+JSON.stringify('Revision: '+revision)+')&&!!'+btn(validate),'Correct pinned source revision displayed');
  await expect('document.body.innerText.includes("Source review only")&&document.body.innerText.includes("Approximate source-coordinate diagram")','Review-only and preview limitations visible');
  await expect(rect('text')+'==="8,74,290,172"&&'+rect('confirm')+'==="114,228,186,248"&&document.querySelectorAll("[data-runtime-control=reserved]").length===6','Both rectangles and six reserved hit areas displayed');
  await expect(dlbtn+'.disabled','Unverified export disabled');
  await set('Runtime UI X',10);await set('Runtime UI Y',30);await click(validate);
  await expect('document.body.innerText.includes("overlaps another control or reserved hit area")&&'+dlbtn+'.disabled','Overlapping position rejected by backend');
  await set('Runtime UI Y',76);await click(validate);
  await expect('document.body.innerText.includes("Verified source review only")&&'+rect('text')+'==="10,76,292,174"&&!'+dlbtn+'.disabled','Validated text position and exact source diff displayed');
  await expect('document.body.innerText.includes("CRect(10,76,292,174)")','Exact changed C++ rectangle shown');
  await set('Runtime UI X',11);
  await expect(dlbtn+'.disabled&&'+rect('text')+'==="8,74,290,172"','Changing input invalidates reviewed geometry and export');
  await set('Runtime UI control','confirm');
  await expect('document.querySelector("[aria-label=\\"Runtime UI X\\"]")?.value==="114"&&document.querySelector("[aria-label=\\"Runtime UI Y\\"]")?.value==="228"&&'+dlbtn+'.disabled','Switching controls restores that control source coordinates');
  await set('Runtime UI X',118);await set('Runtime UI Y',232);await click(validate);
  await expect(rect('confirm')+'==="118,232,190,252"&&!'+dlbtn+'.disabled','Validated confirmation rectangle with dimensions preserved');
  await click(download);
  const downloaded=path.join(downloads,'element-change-source-review.zip');
  await wait(()=>Array.from(downloadStates.values()).includes('completed')&&fs.existsSync(downloaded)&&fs.statSync(downloaded).size>1000,'Completed source review ZIP download');
  const zip=path.join(root,'browser-source-review.zip');
  fs.copyFileSync(downloaded,zip,fs.constants.COPYFILE_EXCL);
  assert.deepEqual(fs.readFileSync(zip),fs.readFileSync(downloaded));
  checks.push('Completed browser source ZIP retained and byte compared');console.log('PASS '+checks.at(-1));
  await click('Close runtime review');
  await expect('!'+btn(validate)+'&&!'+btn(download),'Closing runtime panel clears independent review state');
  assert.deepEqual(errors,[]);checks.push('No browser JavaScript exceptions');console.log('PASS '+checks.at(-1));
  fs.writeFileSync(path.join(root,'browser-checks.json'),JSON.stringify({checks,errors,revision,zip},null,2),{flag:'wx'});
  console.log(checks.length+'/'+checks.length+' browser checks passed; ZIP retained.');
 }finally{
  if(cdp)try{await cdp('Browser.close')}catch{}
  if(socket)socket.close();
  await sleep(600);
  if(proc.exitCode===null)proc.kill();
 }
})().catch(e=>{console.error(e);process.exitCode=1});
