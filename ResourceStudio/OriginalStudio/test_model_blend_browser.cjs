/* Isolated Original registration review browser test. Retain all evidence. */
const assert=require('node:assert/strict');
const fs=require('node:fs'),path=require('node:path'),net=require('node:net');
const {spawn}=require('node:child_process');
const sleep=ms=>new Promise(r=>setTimeout(r,ms));
const base=process.env.STUDIO_BLEND_URL,root=process.env.STUDIO_BLEND_BROWSER_EVIDENCE;
if(!/^http:\/\/127\.0\.0\.1:\d+$/.test(base||'')||base.endsWith(':8767')||!root)throw Error('Use isolated fixture only');
const profile=path.join(root,'browser-profile'),downloads=path.join(root,'downloads');
fs.mkdirSync(profile);fs.mkdirSync(downloads);
const edge=process.env.STUDIO_EDGE||'C:\\Program Files (x86)\\Microsoft\\Edge\\Application\\msedge.exe';
const mode=process.env.STUDIO_BLEND_MODE;
if(!['opaque','mip','cutout','blend'].includes(mode))throw Error('Choose isolated material test mode');
const qaName='obj_studio_blend_browser_'+mode,texName='tex_studio_blend_browser_'+mode+'.dds';
const obj=path.join(root,'input.obj'),art=path.join(root,'input.png'),opaque=path.join(root,'opaque.png');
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
  const val='Validate new native model',save='Save new model package',download='Download saved model ZIP';
  const ready='document.querySelector("[aria-label=\\"New O3D geometry preview\\"]")?.dataset.ready==="true"';
  const enabled=label=>'!'+btn(label)+'.disabled';
  const has=text=>'document.body.innerText.includes('+JSON.stringify(text)+')';
  const amount='document.querySelector("[aria-label=\\"Blend amount Leaf\\"]")';
  const alpha='document.querySelector("[aria-label=\\"Material alpha mode Leaf\\"]")';
  const checkbox='document.querySelector("[aria-label=\\"Generate DDS mip chain Leaf\\"]")';
  await cdp('Runtime.enable');await cdp('Page.enable');await cdp('DOM.enable');
  await cdp('Browser.setDownloadBehavior',{behavior:'allow',downloadPath:downloads,eventsEnabled:true});
  await cdp('Page.navigate',{url:base+'/#model-create'});
  await expect('document.querySelector("[aria-label=\\"Native model texture\\"]")?.value==="aaaa.dds"','Isolated model creator and existing texture loaded');
  await set('New model filename',qaName);await set('New model material mode','mapped');
  const dom=await cdp('DOM.getDocument');
  async function inputFile(label,file){
   const n=await cdp('DOM.querySelector',{nodeId:dom.root.nodeId,selector:'input[aria-label="'+label+'"]'});
   assert.ok(n.nodeId);await cdp('DOM.setFileInputFiles',{nodeId:n.nodeId,files:[file]})
  }
  await inputFile('LOD 0 OBJ',obj);
  await expect(btn('Read OBJ material names')+'&&!'+btn('Read OBJ material names')+'.disabled','Explicit material scanning ready');
  await click('Read OBJ material names');
  await expect(has('2 OBJ material names ready for explicit mapping.')+'&&!!'+alpha,'Two actual OBJ material names mapped');
  await set('Material source Leaf','new');await set('New texture filename Leaf',texName);await set('New model collision mode','box');
  await expect(alpha+'.value==="opaque"&&'+amount+'.closest(".field").style.display==="none"','Default opaque mode and hidden blend factor');
  await inputFile('New PNG Leaf',opaque);
  if(mode==='blend'){
   await inputFile('New PNG Leaf',art);await click(val);
   await expect(has('require an opaque PNG')+'&&'+btn(save)+'.disabled','Partial alpha not silently enabled in opaque mode');
   await set('Material alpha mode Leaf','blend');
   await expect(amount+'.value==="254"&&'+amount+'.closest(".field").style.display!== "none"','Explicit blend reveals bounded native factor');
   await set('Blend amount Leaf',255);await click(val);
   await expect(has('amount 1-254')+'&&'+btn(save)+'.disabled','Amount 255 rejected in blend mode');
   await set('Blend amount Leaf',192);await inputFile('New PNG Leaf',opaque);await click(val);
   await expect(has('intermediate source alpha')+'&&'+btn(save)+'.disabled','Opaque PNG not silently treated as partial alpha');
   await inputFile('New PNG Leaf',art);await ev(checkbox+'.click()');await click(val);
   await expect(ready+'&&'+enabled(save)+'&&'+has('Legacy blended alpha (amount 192)'),'Blended package validated');
   await expect(has('zero-alpha fragments may still write depth')+'&&'+has('native depth ordering not verified')+'&&'+has('One blended material mapped last'),'Native depth/order risk and block constraint visible');
   await expect(has('L0 zero 128 / partial 256 / full 128')+'&&'+has('6 mip levels'),'Measured partial alpha and mip statistics shown');
   await set('Blend amount Leaf',191);
   await expect(btn(save)+'.disabled&&document.querySelector("[aria-label=\\"New O3D geometry preview\\"]")?.dataset.ready==="false"','Amount change invalidates previous review');
   await set('Blend amount Leaf',192);
  }else if(mode==='cutout'){
   await set('Material alpha mode Leaf','cutout');await inputFile('New PNG Leaf',art);await ev(checkbox+'.click()');
  }else if(mode==='mip'){await ev(checkbox+'.click()')}
  await click(val);
  await expect(ready+'&&'+enabled(save)+'&&'+has('3 new DDS quality variant files | 5 total package files'),'Exact five-file review validates');
  if(mode==='cutout')await expect(has('Alpha-tested cutout (176); wireframe only')+'&&'+has('alpha-test coverage'),'Cutout behavior retained');
  if(mode==='mip')await expect(has('6 mip levels')+'&&'+has('5 mip levels')+'&&'+has('4 mip levels'),'Opaque mip counts retained');
  if(mode==='opaque')await expect('!'+has('Legacy blended material review'),'Default opaque review remains unchanged');
  await click(save);
  await expect(has('Existing resources remain unchanged.')+'&&'+enabled(download),'Saved review remains creation-only');
  const id=await ev('document.body.innerText.match(/New model package ([a-f0-9]{16}) saved/)[1]');
  downloadStates.clear();await click(download);
  const downloaded=path.join(downloads,qaName+'-model-review.zip');
  await wait(()=>Array.from(downloadStates.values()).includes('completed')&&fs.existsSync(downloaded)&&fs.statSync(downloaded).size>1000,'Completed material review ZIP download');
  const zip=path.join(root,'browser-model-review.zip');
  fs.copyFileSync(downloaded,zip,fs.constants.COPYFILE_EXCL);assert.deepEqual(fs.readFileSync(zip),fs.readFileSync(downloaded));
  checks.push('Completed browser ZIP retained and compared');console.log('PASS '+checks.at(-1));
  await set('New model filename',qaName+'_changed');
  await expect(btn(save)+'.disabled&&'+btn(download)+'.disabled','Changed model input invalidates exported package');
  assert.deepEqual(errors,[]);checks.push('No browser JavaScript exceptions');console.log('PASS '+checks.at(-1));
  fs.writeFileSync(path.join(root,'browser-checks.json'),JSON.stringify({checks,errors,mode,qaName,id,zip},null,2),{flag:'wx'});
  console.log(checks.length+'/'+checks.length+' material browser checks passed; ZIP retained.');
 }finally{
  if(cdp)try{await cdp('Browser.close')}catch{}
  if(socket)socket.close();
  await sleep(600);
  if(proc.exitCode===null)proc.kill();
 }
})().catch(e=>{console.error(e);process.exitCode=1});
