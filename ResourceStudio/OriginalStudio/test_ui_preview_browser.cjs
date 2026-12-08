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
  await cdp('Runtime.enable');await cdp('Page.enable');await cdp('Page.navigate',{url:base+'/#ui'});
  await expect(ready('APP_STATE_CONFIRM:0'),'Native tiled applet loaded');
  await expect(win+'.dataset.clientOrigin==="4,22" && '+skin+'.naturalWidth===304 && '+skin+'.naturalHeight===128','Client origin and native frame dimensions');
  await expect(visual('APP_STATE_CONFIRM:0:0')+'.style.left==="12px"&&'+visual('APP_STATE_CONFIRM:0:0')+'.style.top==="30px"','Native client-relative control position');
  const yes=visual('APP_STATE_CONFIRM:0:1');
  await expect(yes+'?.querySelector("img")?.complete&&'+yes+'.querySelector("img").naturalWidth===72&&'+yes+'.querySelector("img").naturalHeight===20&&'+yes+'.querySelector("img").dataset.frame==="1"','Button uses the native idle frame');
  await expect(!false+' && !'+yes+'.querySelector(".native-label")','No duplicate label over baked button art');
  await setState('hover');
  await expect(yes+'.querySelector("img").dataset.frame==="0"&&'+yes+'.querySelector("img").complete','Native hover state');
  await setState('disabled');
  await expect(yes+'.querySelector("img").dataset.frame==="3"','Native disabled state');
  await setState('idle');
  await click('Edit guides on');
  await expect('!document.querySelector(".native-hit")&&'+skin+'?.dataset.skinReady==="true"','Clean preview has no editor overlays');
  await click('Clean preview');
  await expect('document.querySelectorAll(".native-hit").length===3','Editing guides restored');
  await ev('Array.from(document.querySelectorAll(".inspector .file-row")).find(b=>b.textContent.includes("WIDC_TEXT1")).click()');
  await expect('Array.from(document.querySelectorAll(".inspector .field")).some(f=>f.querySelector("label")?.textContent==="X")','Control geometry inspector');
  await ev('(()=>{let f=Array.from(document.querySelectorAll(".inspector .field")).find(f=>f.querySelector("label")?.textContent==="X");let i=f.querySelector("input");i.value="16";i.dispatchEvent(new Event("change"));return true})()');
  await expect(visual('APP_STATE_CONFIRM:0:0')+'.style.left==="20px"&&'+skin+'?.dataset.skinReady==="true"','Edit repositions control and rebuilds skin');
  await click('Undo');
  await expect(visual('APP_STATE_CONFIRM:0:0')+'.style.left==="12px"&&'+skin+'?.dataset.skinReady==="true"','Undo restores native geometry');
  await selectApplet('APP_INVENTORY:113');
  await expect(ready('APP_INVENTORY:113')+'&&document.body.innerText.includes("Earlier definition")','Superseded numeric ID indicated');
  await selectApplet('APP_INVENTORY:114');
  await expect(ready('APP_INVENTORY:114')+'&&'+skin+'.naturalWidth===208&&'+skin+'.naturalHeight===464','Fixed native inventory artwork');
  await expect('document.body.innerText.includes("Last-loaded definition")&&document.body.innerText.includes("Runtime-dependent content")','Effective applet and runtime limitation shown');
  await selectApplet('APP_VOICE_CHAT:204');
  await expect(ready('APP_VOICE_CHAT:204')+'&&'+skin+'.naturalWidth===320&&'+skin+'.naturalHeight===352','Native tile rounding for voice dialog');
  await expect('document.querySelector(".native-label.choice")&&'+visual('APP_VOICE_CHAT:204:0')+'.querySelector("img").naturalWidth===14','Six-state radio and checkbox art');
  await selectApplet('APP_MONSTER_COLLECTION:205');
  await expect(ready('APP_MONSTER_COLLECTION:205')+'&&'+skin+'.naturalWidth===608&&'+skin+'.naturalHeight===320','Collection window rounded preview');
  await expect('document.querySelector(".native-label.text-button")','Text-button labels retained');
  await selectApplet('APP_GUILD_TABAPPELLATION:18');
  await expect(ready('APP_GUILD_TABAPPELLATION:18')+'&&!document.querySelector(".native-caption")','No invented caption for captionless applet');
  await expect('document.body.innerText.includes("No resource frame texture")','Unavailable fallback explicitly indicated');
  assert.deepEqual(errors,[]);console.log(checks.length+'/'+checks.length+' native UI preview browser checks passed; no JS exceptions. No live resource or real draft written.');
  await cdp('Browser.close').catch(()=>{});
 }finally{if(sock)sock.close();proc.kill();await sleep(500);try{fs.rmSync(dir,{recursive:true,force:true,maxRetries:4,retryDelay:300})}catch(e){console.error('Temporary browser profile cleanup:',e.message)}}
})().catch(e=>{console.error(e);process.exitCode=1});
