/* Actual new-model creation, review and ZIP download; remove only this test's uniquely named draft. */
const assert=require('node:assert/strict');
const fs=require('node:fs'),os=require('node:os'),path=require('node:path'),net=require('node:net');
const {spawn}=require('node:child_process');
const sleep=ms=>new Promise(r=>setTimeout(r,ms));
const base=process.env.STUDIO_URL||'http://127.0.0.1:8767';
const fixtureRoot=process.env.STUDIO_MATERIAL_FIXTURE_ROOT,mip=process.env.STUDIO_MATERIAL_MIP_TEST==='1',cutout=process.env.STUDIO_MATERIAL_CUTOUT_TEST==='1';
if((mip||cutout||fixtureRoot)&&(!fixtureRoot||!process.env.STUDIO_MATERIAL_DRAFT_ROOT||!/^http:\/\/127\.0\.0\.1:\d+$/.test(base)||base.endsWith(':8767')))throw Error('Mip/cutout testing requires an isolated local fixture and explicit draft root');
if(mip&&cutout)throw Error('Choose one browser test mode');
const edge=process.env.STUDIO_EDGE||'C:\\Program Files (x86)\\Microsoft\\Edge\\Application\\msedge.exe';
async function wait(fn,label,ms=25000){const end=Date.now()+ms;let last;while(Date.now()<end){try{if(await fn())return}catch(e){last=e}await sleep(150)}throw Error(label+(last?': '+last.message:''))}
async function port(){const s=net.createServer();await new Promise(r=>s.listen(0,'127.0.0.1',r));const p=s.address().port;await new Promise(r=>s.close(r));return p}
(async()=>{
 const dir=fs.mkdtempSync(path.join(os.tmpdir(),'studio-native-ui-qa-')),p=await port(),checks=[],errors=[];
 const qaName='obj_material_qa'+require('node:crypto').randomBytes(4).toString('hex'),draftRoot=process.env.STUDIO_MATERIAL_DRAFT_ROOT||path.resolve(__dirname,'..','Drafts','OriginalStudio');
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
  const set=(label,value)=>ev('(()=>{const n=Array.from(document.querySelectorAll("[aria-label]")).find(n=>n.getAttribute("aria-label")==='+JSON.stringify(label)+');if(!n)throw Error("Field missing");n.value='+JSON.stringify(String(value))+';n.dispatchEvent(new Event("input",{bubbles:true}));n.dispatchEvent(new Event("change",{bubbles:true}));return true})()');
  const canvas='Array.from(document.querySelectorAll("canvas")).find(n=>n.getAttribute("aria-label")==="New O3D geometry preview")';
  await expect('Array.from(document.querySelectorAll("select")).some(n=>n.getAttribute("aria-label")==="Native model texture"&&n.value==="aaaa.dds")','New model creator and texture catalog open');
  const obj=path.join(dir,'two-materials.obj'),png=path.join(dir,'stone.png'),bad=path.join(dir,'alpha.png'),binary=path.join(dir,'binary-alpha.png'),tex=qaName.replace('obj_','tex_')+'.dds';
  fs.writeFileSync(obj,'v 0 0 0\nv 1 0 0\nv 0 1 0\nv 0 0 1\nvt 0 0\nvt 1 0\nvt 0 1\nusemtl Wood\nf 1/1 3/3 2/2\nusemtl Stone\nf 1/1 2/2 4/3\nusemtl Wood\nf 1/1 4/2 3/3\nusemtl Stone\nf 2/1 3/2 4/3\n');
  require('node:child_process').execFileSync('python',['-B','-c',"from PIL import Image; import sys; Image.new('RGB',(32,16),(11,22,33)).save(sys.argv[1]); Image.new('RGBA',(32,16),(11,22,33,128)).save(sys.argv[2])",png,bad]);
  if(cutout)require('node:child_process').execFileSync('python',['-B','-c',"from pathlib import Path; from test_model_cutout import cutout_png; import sys; Path(sys.argv[1]).write_bytes(cutout_png())",binary]);
  await cdp('DOM.enable');const dom=await cdp('DOM.getDocument');
  async function inputFile(label,file){const r=await cdp('DOM.querySelector',{nodeId:dom.root.nodeId,selector:'input[aria-label="'+label+'"]'});assert.ok(r.nodeId);await cdp('DOM.setFileInputFiles',{nodeId:r.nodeId,files:[file]})}
  await set('New model filename',qaName);await set('New model material mode','mapped');await inputFile('LOD 0 OBJ',obj);
  await expect('!('+enabled('Validate new native model')+')&&'+enabled('Read OBJ material names'),'Explicit mapping required before validation');
  await click('Read OBJ material names');
  await expect('document.body.innerText.includes("2 OBJ material names ready for explicit mapping.")&&Array.from(document.querySelectorAll("select")).some(n=>n.getAttribute("aria-label")==="Material source Stone")','Actual OBJ material names discovered');
  await set('Material source Stone','new');await set('New texture filename Stone',tex);await inputFile('New PNG Stone',bad);
  await click('Validate new native model');
  await expect('document.body.innerText.includes("require an opaque PNG")&&!('+enabled('Save new model package')+')','Unsupported transparency blocks native draft');
  await inputFile('New PNG Stone',png);await set('New model collision mode','box');await click('Validate new native model');
  await expect(canvas+'?.dataset.ready==="true"&&document.body.innerText.includes("Verified material assignments")&&document.body.innerText.includes("3 new DDS quality variant files | 5 total package files")&&'+enabled('Save new model package'),'Mixed existing and imported textures generate a valid five-file package');
  await expect('document.body.innerText.includes("Wood 2 triangles | Stone 2 triangles")&&document.body.innerText.includes("32x16, 16x8, 8x4")&&'+canvas+'.dataset.drawnTriangles==="16"','Material block counts, DDS quality sizes and collision overlay are visible');
  if(mip){
   const checkbox='document.querySelector("[aria-label=\\"Generate DDS mip chain Stone\\"]")';
   await expect(checkbox+'?.type==="checkbox"&&!'+checkbox+'.checked','Mip chain generation is opt-in');
   await ev(checkbox+'.click()');
   await expect('!('+enabled('Save new model package')+')&&'+canvas+'.dataset.ready==="false"','Mip option change invalidates the saved plan');
   await click('Validate new native model');
   await expect(canvas+'?.dataset.ready==="true"&&document.body.innerText.includes("32x16 (6 mip levels), 16x8 (5 mip levels), 8x4 (4 mip levels)")&&'+enabled('Save new model package'),'Full mip counts visible for all three quality variants');
   await inputFile('New PNG Stone',bad);await click('Validate new native model');
   await expect('document.body.innerText.includes("require an opaque PNG")&&!('+enabled('Save new model package')+')','Transparent PNG remains blocked with mip chains enabled');
   await inputFile('New PNG Stone',png);await click('Validate new native model');
   await expect(canvas+'?.dataset.ready==="true"&&'+enabled('Save new model package'),'Opaque mip package revalidated');
  }
  if(cutout){
   const alpha='document.querySelector("[aria-label=\\"Material alpha mode Stone\\"]")',checkbox='document.querySelector("[aria-label=\\"Generate DDS mip chain Stone\\"]")';
   await expect(alpha+'?.value==="opaque"','Alpha-tested cutout is explicit opt-in');
   await inputFile('New PNG Stone',binary);await click('Validate new native model');
   await expect('document.body.innerText.includes("require an opaque PNG")&&!('+enabled('Save new model package')+')','Binary alpha is not silently enabled in opaque mode');
   await set('Material alpha mode Stone','cutout');
   await expect('!('+enabled('Save new model package')+')','Alpha-mode changes invalidate the package plan');
   await inputFile('New PNG Stone',bad);await click('Validate new native model');
   await expect('document.body.innerText.includes("requires binary alpha")&&!('+enabled('Save new model package')+')','Partial-alpha blending remains rejected in cutout mode');
   await inputFile('New PNG Stone',png);await click('Validate new native model');
   await expect('document.body.innerText.includes("requires binary alpha")&&!('+enabled('Save new model package')+')','Opaque input is not silently reclassified as cutout');
   await inputFile('New PNG Stone',binary);await click('Validate new native model');
   await expect(canvas+'?.dataset.ready==="true"&&document.body.innerText.includes("Alpha-tested cutout (176); wireframe only")&&document.body.innerText.includes("L0 256/512")&&'+enabled('Save new model package'),'Cutout plan shows measured alpha coverage and native threshold');
   await ev(checkbox+'.click()');
   await expect('!('+enabled('Save new model package')+')&&'+canvas+'.dataset.ready==="false"','Cutout mip option invalidates the plan');
   await click('Validate new native model');
   await expect(canvas+'?.dataset.ready==="true"&&document.body.innerText.includes("6 mip levels")&&document.body.innerText.includes("L5 0/1")&&document.body.innerText.includes("Zero visible pixels at lower mips")&&'+enabled('Save new model package'),'Cutout mip coverage reports disappearing lower-level mask');
  }
  await set('New texture filename Stone',tex.replace('.dds','_changed.dds'));
  await expect('!('+enabled('Save new model package')+')&&'+canvas+'.dataset.ready==="false"','Texture assignment changes invalidate exact package review');
  await set('New texture filename Stone',tex);await click('Validate new native model');
  await expect(canvas+'?.dataset.ready==="true"&&'+enabled('Save new model package'),'Exact material package revalidated');
  await click('Save new model package');
  await expect('document.body.innerText.includes("saved. Existing resources remain unchanged.")&&'+enabled('Download saved model ZIP'),'Actual multi-material review draft saved');
  qaId=await ev('document.body.innerText.match(/New model package ([a-f0-9]{16}) saved/)[1]');
  const d=JSON.parse(fs.readFileSync(path.join(draftRoot,qaId,'manifest.json'),'utf8'));
  assert.equal(d.files.length,5);assert.equal(d.validation.materials.length,2);
  if(mip||cutout)assert.deepEqual(d.validation.materials[1].quality_variants.map(v=>v.mip_levels),[6,5,4]);
  if(cutout){assert.equal(d.validation.materials[1].alpha_mode,'cutout');assert.equal(d.validation.materials[1].native_effect,2);assert.equal(d.validation.materials[1].native_amount,255);}
  const dl=path.join(dir,'downloads');fs.mkdirSync(dl,{recursive:true});await cdp('Browser.setDownloadBehavior',{behavior:'allow',downloadPath:dl,eventsEnabled:true});
  await click('Download saved model ZIP');
  const file=path.join(dl,qaName+'-model-review.zip');await wait(()=>fs.existsSync(file)&&fs.statSync(file).size>100,'Actual material ZIP download');
  const script="import sys,zipfile,json,hashlib,pathlib,io; from PIL import Image; import native_model as nm; z=zipfile.ZipFile(sys.argv[1]); m=json.loads(z.read('manifest.json')); rows=m['files']; a,b=[z.read(r['path']) for r in rows[:2]]; d=nm.parse(a,sys.argv[2]+'.o3d'); assert z.testzip() is None and len(rows)==5 and a==b and len(d['objects'][0]['materials'])==2 and d['objects'][0]['blocks']==[{'start':0,'triangles':2,'material':0},{'start':6,'triangles':2,'material':1}]; assert all(hashlib.sha256(z.read(r['path'])).hexdigest()==r['after'] for r in rows); assert all(not (pathlib.Path(sys.argv[3])/r['path']).exists() for r in rows); assert [Image.open(io.BytesIO(z.read(r['path']))).size for r in rows[2:]]==[(32,16),(16,8),(8,4)]; assert all(Image.open(io.BytesIO(z.read(r['path']))).convert('RGBA').getpixel((0,0))==(11,22,33,255) for r in rows[2:]); assert 'inputs/materials.json' in z.namelist(); print('ZIP VERIFIED')";
  assert.match(require('node:child_process').execFileSync('python',['-B','-c',script,file,qaName,fixtureRoot||path.resolve(__dirname,'..','..')],{encoding:'utf8'}),/ZIP VERIFIED/);
  if(mip){
   const mipScript="import sys,zipfile,json,struct; z=zipfile.ZipFile(sys.argv[1]); d=json.loads(z.read('manifest.json')); files=d['files'][2:]; assert json.loads(z.read('inputs/materials.json'))[1]['mipmaps'] is True; assert len(files)==3; levels=[6,5,4]; pixel=bytes([33,22,11,255]); exec('for row,n in zip(files,levels):\\n b=z.read(row[\\\"path\\\"]); h,w=struct.unpack_from(\\\"<2I\\\",b,12); assert struct.unpack_from(\\\"<I\\\",b,28)[0]==n; assert struct.unpack_from(\\\"<I\\\",b,108)[0]==0x401008; o=128\\n for i in range(n):\\n  k=w*h*4; assert b[o:o+k]==pixel*(w*h); o+=k; w=max(1,w//2); h=max(1,h//2)\\n assert o==len(b)'); print('ALL MIPS VERIFIED')";
   assert.match(require('node:child_process').execFileSync('python',['-B','-c',mipScript,file],{encoding:'utf8'}),/ALL MIPS VERIFIED/);
   checks.push('Actual ZIP includes every exact opaque mip level and pinned input option');console.log('PASS '+checks.at(-1));
  }
  if(cutout){
   const cutoutScript="from test_model_cutout import verify_browser_zip; import sys; verify_browser_zip(sys.argv[1],sys.argv[2]); print('CUTOUT ZIP VERIFIED')";
   assert.match(require('node:child_process').execFileSync('python',['-B','-c',cutoutScript,file,qaName],{encoding:'utf8'}),/CUTOUT ZIP VERIFIED/);
   checks.push('Actual ZIP verifies native cutout flags, every alpha mip pixel, coverage and inputs');console.log('PASS '+checks.at(-1));
  }
  checks.push('Actual ZIP verifies both O3D copies, three DDS variants, pixels and hashes');console.log('PASS '+checks.at(-1));
  await click('Open saved model in Drafts & review');
  await expect('Array.from(document.querySelectorAll(".card h3")).some(n=>n.textContent==="Native new model package - '+qaId+'")','Saved multi-material model available in Drafts & review');
  await ev('Array.from(document.querySelectorAll(".card")).find(c=>c.querySelector("h3")?.textContent==='+JSON.stringify('Native new model package - '+qaId)+').querySelector("button").click()');
  await expect('document.body.innerText.includes('+JSON.stringify(cutout?'New alpha-tested cutout DDS quality variant':'New opaque DDS quality variant')+')&&document.body.innerText.includes("Absent (new file)")&&Array.from(document.querySelectorAll("button")).some(b=>b.textContent==="Download verified model ZIP")','New texture files verified as absent targets in review');
  assert.deepEqual(errors,[]);console.log(checks.length+'/'+checks.length+' multi-material browser checks passed; no JS exceptions. No live resource written; the uniquely named QA review draft and ZIP are isolated.');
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
    if(d.id===id&&d.kind==='Native new model package'&&d.runtime_modified===false&&d.validation?.request?.name===qaName&&d.files?.length===5&&d.files.every(f=>f.creation===true&&f.before===null&&['Client/Model/'+qaName+'.o3d','Server/Resource/Model/'+qaName+'.o3d',...['Texture','TextureMid','TextureLow'].map(k=>'Client/Model/'+k+'/'+qaName.replace('obj_','tex_')+'.dds')].includes(f.path))){
      fs.rmSync(folder,{recursive:true,force:false,maxRetries:4,retryDelay:300});console.log('Removed exact QA review draft '+id)
    }
   }
   try{fs.rmSync(dir,{recursive:true,force:true,maxRetries:4,retryDelay:300})}catch(e){console.error('Temporary browser profile cleanup:',e.message)}}
})().catch(e=>{console.error(e);process.exitCode=1});
