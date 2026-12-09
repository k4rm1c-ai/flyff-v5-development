/* Local native O3D mesh viewer. No external runtime or network dependencies. */
window.mountModelViewer=async function(parent,id){
 const generation=version,wrapper=el('div','meta');parent.append(wrapper);
 const status=el('div','note','Reading native O3D geometry...'),bar=el('div','toolbar'),rigPanel=el('div','rig-panel'),viewport=el('div','mesh-viewport'),info=el('div'),form=el('div');wrapper.append(status,bar,rigPanel,viewport,info,form);const exchange=el('details','card'),geometryPanel=el('details','card');wrapper.append(exchange,geometryPanel);
 let model=null,lod=0,request=0,exchangeBusy=false,exchangeRefresh=()=>{},geometryRefresh=()=>{},yaw=.6,pitch=.25,zoom=1,mode='solid',changes={},dirtyModel=false,paint=()=>{},setPose=()=>{},drawRig=()=>{},animToken=0,baked=null,frame=0,playing=false,raf=0,showRig=false;
 const halt=()=>{playing=false;if(raf)cancelAnimationFrame(raf);raf=0};
 const alive=()=>generation===version&&wrapper.isConnected;
 function disposeClip(){halt();baked=null;frame=0;animToken++;setPose(null,0);drawRig()}
 function mountRigPanel(){
  halt();baked=null;frame=0;animToken++;rigPanel.replaceChildren(el('small','','Checking embedded tracks and verified native rig companions...'));
  const seq=animToken;
  api('/v2/model/clips?'+new URLSearchParams({id})).then(r=>{
   if(!alive()||seq!==animToken)return;
   rigPanel.replaceChildren();const h=el('div','toolbar');h.append(el('strong','','Animation preview'));rigPanel.append(h);
   if(!r.available){rigPanel.append(el('small','',r.note||'No clip passed native bone identity and hierarchy matching. Static preview retained.'))}
   if(r.attachments?.length){const details=el('details','rig-attachments');details.append(el('summary','','Native equipment attachment points ('+r.attachments.length+')'));const tb=el('table','data-table');for(const a of r.attachments)tb.append(put(el('tr'),el('td','',a.name+' / '+a.bone),el('td','mono',a.translation.map(x=>x.toFixed(3)).join(', '))));details.append(tb);rigPanel.append(details)}
   if(!r.available)return;
   const clips=select([['','Bind pose'],...r.clips.map(x=>[x.id,x.name+' ('+x.frames+' frames'+(x.inverse_bind_differences?', CHR bind used':'')+')'])],'');clips.setAttribute('aria-label','Companion animation clip');
   const slide=inp('',0,'range');slide.min=0;slide.max=0;slide.step=1;slide.disabled=true;slide.setAttribute('aria-label','Native animation frame');
   const play=btn('Play animation',()=>togglePlay());play.disabled=true;const label=el('small','','Bind pose'),note=el('small','muted',r.clips.length+' available clips; '+r.rejected.length+' excluded. '+(r.embedded?'Embedded O3D tracks.':r.shared_character_rig?'Shared native character rig.':'Companion CHR inverse bind.'));
   const check=el('input');check.type='checkbox';check.checked=showRig;check.onchange=()=>{showRig=check.checked;drawRig()};const lab=el('label','rig-toggle');put(lab,check,el('span','','Skeleton / attachments'));
   const playback=el('div','toolbar');put(playback,clips,play,lab,label);rigPanel.append(playback,slide,note);
   function showFrame(i){if(!baked)return;frame=Math.max(0,Math.min(baked.frames.length-1,i));slide.value=String(frame);label.textContent='Frame '+baked.frames[frame]+' / '+(baked.native_frames-1);setPose(baked,frame)}
   function togglePlay(){if(!baked)return;if(playing){halt();play.textContent='Play animation';return}playing=true;play.textContent='Pause animation';let last=performance.now(),carry=0;
    const tick=now=>{if(!alive()||!playing||!baked){halt();return}carry+=Math.min(150,now-last);last=now;const interval=1000/15;if(carry>=interval){const step=Math.floor(carry/interval);carry-=step*interval;showFrame((frame+step)%baked.frames.length)}raf=requestAnimationFrame(tick)};raf=requestAnimationFrame(tick)}
   slide.oninput=()=>{halt();play.textContent='Play animation';showFrame(Number(slide.value))};
   clips.onchange=async()=>{halt();play.textContent='Play animation';baked=null;frame=0;const token=++animToken;setPose(null,0);play.disabled=slide.disabled=true;label.textContent='Bind pose';
    if(!clips.value)return;note.textContent='Decoding native pose and skin matrices...';try{
     const d=await api('/v2/model/animation?'+new URLSearchParams({id,animation:clips.value,lod}));if(!alive()||token!==animToken)return;if(d.model_sha256!==model.sha256)throw Error('Model changed; reopen.');
     d.objects.forEach(o=>o.decoded=decode(o.positions,Float32Array));d.joints=decode(d.joint_positions,Float32Array);d.points=decode(d.attachment_positions,Float32Array);baked=d;slide.max=d.frames.length-1;play.disabled=slide.disabled=false;note.textContent=d.frames.length+' sampled native poses at 15 preview frames/sec. '+(d.stride>1?'Sampling stride '+d.stride+'. ':'')+(d.inverse_bind_differences?d.inverse_bind_differences+' ANI inverse-bind copies differ; using the native CHR bind. ':'')+'Rig: '+d.rig_source+'. Preview timing is not native game timing.';showFrame(0)
    }catch(e){if(alive()&&token===animToken)note.textContent=e.message+' Static preview retained.'}
   };
  }).catch(e=>{if(alive()&&seq===animToken){rigPanel.replaceChildren(el('small','muted',e.message+' Static preview retained.'))}})
 }
 const lodSelect=select([]),renderMode=select([['solid','Textured / solid'],['wire','Wireframe'],['collision','Collision mesh']],'solid');
 const save=btn('Save model material draft',async()=>{try{const j=await api('/v2/model/draft',{id,sha256:model.sha256,changes});dirty=false;toast('Model draft '+j.id+' saved');navigate('drafts')}catch(e){toast(e.message)}},'primary');save.disabled=true;
 put(bar,el('small','','LOD'),lodSelect,renderMode,btn('Reset view',()=>{yaw=.6;pitch=.25;zoom=1;paint()}),save);
 renderMode.onchange=()=>{mode=renderMode.value;paint()};lodSelect.onchange=async()=>{if(exchangeBusy){lodSelect.value=String(lod);return}if(!confirmLeave()){lodSelect.value=String(lod);return}disposeClip();dirty=false;changes={};lod=Number(lodSelect.value);await load()};
 function fields(parent,label,value,change,type='number'){const f=el('div','field'),x=inp('',value,type);if(type==='number')x.step='.001';x.onchange=()=>{if(exchangeBusy){x.value=value;return}if(type==='number'&&(!x.value||!Number.isFinite(Number(x.value))))return;change(type==='number'?Number(x.value):x.value)};put(f,el('label','',label),x);parent.append(f)}
 function mark(){dirtyModel=Object.keys(changes).length>0;dirty=dirtyModel;save.disabled=!dirtyModel;exchangeRefresh();geometryRefresh()}
 function renderForm(){
  form.replaceChildren();const scroll=changes.scroll?[...changes.scroll]:[...model.scroll],row=el('div','fields');
  for(let k=0;k<2;k++)fields(row,k?'V texture scroll':'U texture scroll',scroll[k],v=>{scroll[k]=v;if(scroll.every((x,i)=>x===model.scroll[i]))delete changes.scroll;else changes.scroll=scroll.slice();mark()});
  const opts=[];model.objects.forEach((x,i)=>{if(x.group===lod)x.materials.forEach((m,j)=>opts.push([i+':'+j,'Object '+x.id+' / '+(m.texture||'Material '+j)]))});
  const material=select(opts),prop=el('div','meta');form.append(el('h3','','Native material properties'),row,material,prop);
  function selectMaterial(){prop.replaceChildren();if(!material.value)return;const [i,j]=material.value.split(':').map(Number),m=model.objects[i].materials[j],f=clone(changes.materials?.find(x=>x.object===i&&x.material===j)?.fields||{}),color=[...(f.diffuse||m.diffuse)],grid=el('div','fields');
   const set=()=>{const a=(changes.materials||[]).filter(x=>x.object!==i||x.material!==j);if(Object.keys(f).length)a.push({object:i,material:j,fields:clone(f)});if(a.length)changes.materials=a;else delete changes.materials;mark();paint()};
   for(let k=0;k<4;k++)fields(grid,['Diffuse red','Diffuse green','Diffuse blue','Diffuse alpha'][k],color[k],v=>{color[k]=v;if(color.every((x,n)=>x===m.diffuse[n]))delete f.diffuse;else f.diffuse=color.slice();set()});
   fields(grid,'Specular power',f.power??m.power,v=>{if(v===m.power)delete f.power;else f.power=v;set()});
   fields(prop,'Texture filename (existing native asset)',f.texture??m.texture,v=>{if(v===m.texture)delete f.texture;else f.texture=v;set()},'text');prop.append(grid,el('small','','Texture and material edits preserve mesh, collision and animation bytes.'));
  }material.onchange=selectMaterial;selectMaterial()
 }
 function mountExchange(){
  exchange.replaceChildren(el('summary','','Model exchange ? OBJ / MTL'),el('p','','Export native bind-pose geometry for an external 3D editor. Original O3D files remain unchanged. Review a triangulated OBJ against the selected native LOD; it does not install geometry.'));
  const report=el('div','meta'),lodTable=el('table','data-table');lodTable.append(put(el('tr'),el('th','','Native LOD'),el('th','','Objects'),el('th','','Indexed vertices'),el('th','','Triangles')));
  for(let i=0;i<model.lod_groups;i++){const list=model.objects.filter(o=>o.group===i);lodTable.append(put(el('tr'),el('td','','LOD '+i),el('td','',String(list.length)),el('td','',String(list.reduce((n,o)=>n+o.vertex_count,0))),el('td','',String(list.reduce((n,o)=>n+Math.floor(o.index_count/3),0)))))}
  exchange.append(lodTable,el('p','',model.collision?'Separate collision mesh: '+model.collision.vertex_count+' indexed vertices / '+Math.floor(model.collision.index_count/3)+' triangles.':'No separate native collision mesh.'));
  const choice=select([['current','Current LOD'],['all','All available LODs']],'all'),collision=el('input'),textures=el('input'),file=el('input');
  choice.setAttribute('aria-label','Exchange LOD scope');collision.type=textures.type='checkbox';collision.checked=!!model.collision;textures.checked=true;
  collision.setAttribute('aria-label','Export collision geometry');textures.setAttribute('aria-label','Export model textures');file.type='file';file.accept='.obj';file.setAttribute('aria-label','OBJ file for comparison');
  const toggle=(x,t)=>put(el('label','scene-toggle'),x,el('span','',t));
  const exportBtn=btn('Download OBJ package',()=>exportPackage(),'primary'),reviewBtn=btn('Inspect imported OBJ',()=>inspectImport(),'primary');
  exchange.append(put(el('div','toolbar'),choice,toggle(collision,'Collision reference'),toggle(textures,'PNG textures'),exportBtn),
    el('small','','Exports use right-handed Y-up model-space coordinates (Z reflected), with converted winding and UVs. Skin weights and animation are not represented.'),
    el('h3','','Review external OBJ'),put(el('div','toolbar'),file,reviewBtn),el('small','','Triangulated UTF-8 or ASCII OBJ, up to 4 MiB. External material-library references are never opened. Compare against the current LOD, not unsaved material edits.'),report);
  const pin=model.sha256,sourceModel=model,sourceLod=lod;
  const live=()=>alive()&&model===sourceModel&&lod===sourceLod;
  exchangeRefresh=()=>{const blocked=exchangeBusy||dirtyModel||!live();choice.disabled=textures.disabled=file.disabled=exportBtn.disabled=blocked;collision.disabled=blocked||!sourceModel.collision;reviewBtn.disabled=blocked||!file.files?.length};
  file.onchange=()=>{report.replaceChildren();exchangeRefresh()};exchangeRefresh();
  async function exportPackage(){
   if(exchangeBusy||dirtyModel||!live())return;
   exchangeBusy=true;exchangeRefresh();geometryRefresh();report.replaceChildren(el('p','','Preparing native geometry exchange package...'));
   try{
    const req={id,sha256:pin,lod:choice.value==='all'?'all':sourceLod,collision:collision.checked,textures:textures.checked};
    const res=await fetch('/v2/model/exchange/export',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(req),credentials:'same-origin'});
    if(!res.ok){let message='Model export failed';try{message=(await res.json()).error||message}catch{}throw Error(message)}
    const blob=await res.blob();if(!live())return;
    const url=URL.createObjectURL(blob),a=el('a');a.href=url;a.download=id.split('/').pop().replace(/\.o3d$/i,'')+'-geometry.zip';a.click();setTimeout(()=>URL.revokeObjectURL(url),10000);
    report.replaceChildren(el('p','','OBJ geometry package exported. Review manifest.json for exact source and file hashes, collision, LODs and missing textures.'));
   }catch(e){if(live())err(report,e)}finally{exchangeBusy=false;exchangeRefresh();geometryRefresh()}
  }
  async function inspectImport(){
   if(exchangeBusy||dirtyModel||!live()||!file.files?.length)return;
   const selected=file.files[0];if(selected.size<=0||selected.size>4*1024*1024){toast('Choose an OBJ file up to 4 MiB');return}
   exchangeBusy=true;exchangeRefresh();geometryRefresh();report.replaceChildren(el('p','','Validating imported OBJ triangle references...'));
   try{const text=await selected.text();const d=await api('/v2/model/exchange/review',{id,sha256:pin,lod:sourceLod,obj:text});if(!live())return;
    report.replaceChildren(el('h3','','Imported OBJ inspection'),el('p','',d.imported.vertices+' imported vertices | '+d.imported.triangles+' triangles | native LOD '+d.lod),
     el('p','',d.same_indexed_topology?'Indexed topology matches exported native LOD. '+d.changed_positions+' changed positions. Maximum displacement '+Number(d.maximum_position_delta.toFixed(6))+'.':'Indexed topology differs from the exported native LOD.'),
     el('p','','Native import not enabled. '+d.note),el('small','mono','OBJ SHA-256: '+d.obj_sha256));
   }catch(e){if(live())err(report,e)}finally{exchangeBusy=false;exchangeRefresh();geometryRefresh()}
  }
 }
 function mountGeometry(){
  geometryPanel.replaceChildren(el('summary','','Native static geometry & collision'));
  const eligible=model.frames===0&&model.bone_count===0&&model.event_points===0&&model.objects.every(o=>o.kind==='normal'&&!o.physique&&!o.bone_ids.length&&o.parent_type!==2);
  if(!eligible){geometryPanel.append(el('p','','Geometry changes are unavailable for animated, skinned or bone-dependent models. Existing material and animation editors remain available.'));geometryRefresh=()=>{};return}
  const scope=select([['current','Current LOD '+lod],['all','All render LODs'],...(model.collision?[['collision','Collision only'],['all+collision','All render LODs and collision']]:[])],model.collision?'all+collision':'all');
  scope.setAttribute('aria-label','Geometry edit scope');
  const grid=el('div','fields'),values=[],result=el('div','meta'),file=el('input');
  file.type='file';file.accept='.obj';file.setAttribute('aria-label','OBJ for static geometry import');
  function field(label,value,min,max){
   const n=inp('',value,'number');n.min=min;n.max=max;n.step='.001';n.setAttribute('aria-label',label);values.push(n);grid.append(put(el('div','field'),el('label','',label),n));return n
  }
  const scales=['X','Y','Z'].map(k=>field('Geometry scale '+k,1,.1,10)),offsets=['X','Y','Z'].map(k=>field('Geometry translation '+k,0,-1000,1000));
  const previewBtn=btn('Validate geometry transform',()=>validate(),'primary'),importBtn=btn('Validate OBJ geometry import',()=>importOBJ(),'primary'),saveBtn=btn('Save native geometry draft',()=>saveGeometry(),'primary');
  const pin=model.sha256,sourceModel=model,sourceLod=lod;let review=null;
  const live=()=>alive()&&model===sourceModel&&lod===sourceLod;
  geometryPanel.append(el('p','','Edit positive XYZ scale and translation in native model-space units. Original/indexed vertex mappings, triangle order, UVs, material blocks and hierarchy remain unchanged. Normals and edited bounds are validated.'),
   put(el('div','toolbar'),scope),grid,put(el('div','toolbar'),previewBtn,saveBtn),el('small','','Changing only a LOD or collision can create a visible or physical mismatch; use all render LODs and collision for a consistent whole-model transform.'),
   el('h3','','Import an affine OBJ transform'),put(el('div','toolbar'),file,importBtn),el('small','','For one LOD or collision only: use an OBJ from the exchange panel with identical vertex and face order. Only positive axis-aligned scaling and translation are imported; no remeshing, UV, material, or rig changes.'),result);
  function invalidate(){review=null;result.replaceChildren();geometryRefresh()}
  for(const n of values)n.oninput=invalidate;scope.onchange=invalidate;file.onchange=invalidate;
  function target(){return scope.value==='current'?sourceLod:scope.value}
  geometryRefresh=()=>{const blocked=exchangeBusy||dirtyModel||!live();for(const n of [scope,...values,file])n.disabled=blocked;previewBtn.disabled=blocked;importBtn.disabled=blocked||!file.files?.length||!['current','collision'].includes(scope.value);saveBtn.disabled=blocked||!review};
  function number(n){if(n.value.trim()===''||!Number.isFinite(Number(n.value)))throw Error('Enter a finite geometry value');return Number(n.value)}
  function show(d){
   review={id,sha256:pin,changes:d.changes};result.replaceChildren(el('h3','','Verified native geometry transform'),el('p','',d.updated_records+' native mesh records | Exact topology and original vertex mapping retained.'),el('p','','Scale: '+d.scale.join(', ')+' | Native translation: '+d.translation.join(', ')),el('small','mono','Preview SHA-256: '+d.preview_sha256),el('p','',d.note));
   const table=el('table','data-table');table.append(put(el('tr'),el('th','','Record'),el('th','','Before bounds'),el('th','','After bounds / changed vertices')));
   const bounds=b=>b.map(n=>Number(n.toFixed(5))).join(', ');
   for(const r of d.geometry_changes)table.append(put(el('tr'),el('td','',r.record),el('td','mono',bounds(r.before.bounds)),el('td','mono',bounds(r.after.bounds)+(r.after.changed_indexed_positions===undefined?'':' | '+r.after.changed_indexed_positions+' positions'))));
   result.append(table)
  }
  async function validate(){
   if(exchangeBusy||dirtyModel||!live())return;invalidate();exchangeBusy=true;geometryRefresh();exchangeRefresh();
   try{const d=await api('/v2/model/geometry/preview',{id,sha256:pin,changes:{scope:target(),scale:scales.map(number),translation:offsets.map(number)}});if(live())show(d)}catch(e){if(live())err(result,e)}finally{exchangeBusy=false;geometryRefresh();exchangeRefresh()}
  }
  async function importOBJ(){
   if(exchangeBusy||dirtyModel||!live()||!file.files?.length||!['current','collision'].includes(scope.value))return;
   const f=file.files[0];if(f.size<=0||f.size>4*1024*1024){toast('Choose an OBJ file up to 4 MiB');return}
   invalidate();exchangeBusy=true;geometryRefresh();exchangeRefresh();
   try{const d=await api('/v2/model/geometry/import-preview',{id,sha256:pin,scope:target(),obj:await f.text()});if(live()){d.scale.forEach((v,i)=>scales[i].value=String(v));d.translation.forEach((v,i)=>offsets[i].value=String(v));show(d);result.append(el('p','','OBJ transform verified: '+d.imported_positions+' positions; maximum fitting error '+d.maximum_fit_error.toExponential(2)))}}
   catch(e){if(live())err(result,e)}finally{exchangeBusy=false;geometryRefresh();exchangeRefresh()}
  }
  async function saveGeometry(){
   if(!review||exchangeBusy||dirtyModel||!live())return;const exact=review;exchangeBusy=true;geometryRefresh();exchangeRefresh();
   try{const d=await api('/v2/model/geometry/draft',exact);if(live()){review=null;dirty=false;toast('Native geometry draft '+d.id+' saved');navigate('drafts',true)}}catch(e){if(live())err(result,e)}finally{exchangeBusy=false;geometryRefresh();exchangeRefresh()}
  }
  mountReplacement();
  geometryRefresh()
 }
 function mountReplacement(){
  const sourceModel=model,sourceLod=lod,pin=model.sha256;
  const live=()=>alive()&&model===sourceModel&&lod===sourceLod;
  const panel=el('div','meta'),result=el('div','meta');
  geometryPanel.append(panel);
  panel.append(el('h3','','Replace static mesh topology (review only)'),el('p','','Import a triangulated object-local OBJ for one object in the current LOD. Original materials, collision, other objects and LODs stay intact. Only supported affine-root static meshes with ordered supported static material blocks are eligible; OBJ coordinates remain object-local. Native rendering and collision alignment require separate verification.'));
  const candidates=sourceModel.objects.filter(o=>o.group===sourceLod&&o.parent===-1&&o.local_matrix.length===16&&o.local_matrix.every(Number.isFinite)&&o.local_matrix[3]===0&&o.local_matrix[7]===0&&o.local_matrix[11]===0&&o.local_matrix[15]===1&&!sourceModel.objects.some(x=>x.group===sourceLod&&x.parent===o.index)&&o.materials.length>0&&o.materials.length<=16&&o.materials.length===o.blocks.length&&o.blocks.every((b,i)=>b.material===i&&b.triangles>0&&b.start===3*o.blocks.slice(0,i).reduce((n,x)=>n+x.triangles,0))&&o.blocks.reduce((n,b)=>n+b.triangles,0)===o.face_count&&o.index_count===3*o.face_count&&o.flags[1]===0&&o.flags[2]===0);
  if(!candidates.length){panel.append(el('p','muted','No compatible object in this LOD. Other native model editors remain available.'));return}
  const target=select(candidates.map(o=>[String(o.index),'Object '+o.id+' (index '+o.index+', '+o.face_count+' triangles)']));
  target.setAttribute('aria-label','Replacement target object');
  const file=el('input');file.type='file';file.accept='.obj';file.setAttribute('aria-label','OBJ for topology replacement');
  const validate=btn('Validate mesh replacement',()=>preview(),'primary'),download=btn('Download replacement review ZIP',()=>archive(),'primary');
  const slots=el('div','meta');
  function showSlots(){const o=candidates.find(x=>x.index===Number(target.value));slots.replaceChildren(el('p','',o.materials.length===1?'Single material: OBJ may omit usemtl.':'Multi-material OBJ: use every exact usemtl label below. Existing textures and native material records are retained.'));for(const m of o.materials)slots.append(el('div','mono','material_'+m.index+' : '+m.texture))}
  showSlots();
  panel.append(put(el('div','toolbar'),target,file,validate,download),el('small','','Right-handed Y-up OBJ, up to 1 MiB, triangulated faces with UVs. Native validation is authoritative. No direct installation or registration.'),slots,result);
  let review=null,revision=0;
  const affineRefresh=geometryRefresh;
  geometryRefresh=()=>{affineRefresh();const blocked=exchangeBusy||dirtyModel||!live();target.disabled=file.disabled=blocked;validate.disabled=blocked||!file.files?.length;download.disabled=blocked||!review};
  function invalidate(){revision++;review=null;result.replaceChildren();geometryRefresh()}
  target.onchange=()=>{showSlots();invalidate()};file.onchange=invalidate;
  function current(seq){return live()&&seq===revision&&!dirtyModel}
  async function preview(){
   if(exchangeBusy||dirtyModel||!live()||!file.files?.length)return;
   const f=file.files[0],index=Number(target.value);invalidate();
   if(f.size<=0||f.size>1024*1024){err(result,Error('Choose an OBJ file up to 1 MiB'));return}
   const seq=revision;exchangeBusy=true;geometryRefresh();exchangeRefresh();
   try{
    const intent={id,sha256:pin,group:sourceLod,index,obj:await f.text()};
    if(!current(seq))return;
    const d=await api('/v2/model/replace/preview',intent);
    if(!current(seq))return;
    if(!d.review_only||d.direct_deployment!==false||d.runtime_modified!==false||d.id!==id||d.source_sha256!==pin||d.group!==sourceLod||d.index!==index||!d.collision_preserved||!d.other_native_bytes_preserved||!/^([a-f0-9]{64})$/.test(d.review_sha256))throw Error('Invalid replacement review response');
    review={...intent,review_sha256:d.review_sha256};
    result.replaceChildren(el('h3','','Validated mesh replacement'),el('p','',d.before_triangles+' to '+d.after_triangles+' triangles | LOD '+d.group+' / object '+d.index),el('p','','Collision and unedited native bytes preserved.'),el('small','mono','Preview SHA-256: '+d.preview_sha256),el('small','mono','Review SHA-256: '+d.review_sha256),el('p','',d.note));
    const table=el('table','data-table');table.append(put(el('tr'),el('th','','Candidate path'),el('th','','SHA-256')));
    for(const row of d.files)table.append(put(el('tr'),el('td','mono',row.path),el('td','mono',row.after_sha256)));
    result.append(table);
    if(Array.isArray(d.material_slots))for(const m of d.material_slots)result.append(el('p','',m.label+' : '+m.texture+' | '+m.before_triangles+' to '+m.after_triangles+' triangles'))
   }catch(e){if(current(seq)){review=null;err(result,e)}}finally{exchangeBusy=false;geometryRefresh();exchangeRefresh()}
  }
  async function archive(){
   if(!review||exchangeBusy||dirtyModel||!live())return;
   const exact=review,seq=revision;exchangeBusy=true;geometryRefresh();exchangeRefresh();
   try{
    const response=await fetch('/v2/model/replace/archive',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(exact),credentials:'same-origin'});
    if(!response.ok){let message='Replacement archive failed';try{message=(await response.json()).error||message}catch{}throw Error(message)}
    if(!response.headers.get('content-type')?.startsWith('application/zip'))throw Error('Expected a replacement ZIP');
    const blob=await response.blob();if(!current(seq))return;
    const url=URL.createObjectURL(blob),a=el('a');a.href=url;a.download=id.split('/').pop().replace(/\.o3d$/i,'')+'-replacement-review.zip';a.click();setTimeout(()=>URL.revokeObjectURL(url),10000);
    result.append(el('p','','Review ZIP downloaded. Inspect manifest.json before isolated native testing.'))
   }catch(e){if(current(seq)){review=null;err(result,e)}}finally{exchangeBusy=false;geometryRefresh();exchangeRefresh()}
  }
 }
 function decode(text,Type){const s=atob(text),b=new Uint8Array(s.length);for(let i=0;i<s.length;i++)b[i]=s.charCodeAt(i);return new Type(b.buffer)}
 function mul(a,b){const c=new Array(16).fill(0);for(let i=0;i<4;i++)for(let j=0;j<4;j++)for(let k=0;k<4;k++)c[i*4+j]+=a[i*4+k]*b[k*4+j];return c}
 const identity=[1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1];
 function matrices(objects){const ms=[];for(const x of objects){let m=x.kind==='skin'?identity:x.local_matrix;if(x.kind!=='skin'&&x.parent>=0){if(x.parent_type===0&&ms[x.parent])m=mul(m,ms[x.parent]);else if(x.parent_type===2&&model.base_bones[x.parent])m=mul(m,model.base_bones[x.parent])}ms.push(m)}return ms}
 function transformed(o,m){const v=decode(o.vertices,Float32Array);for(let i=0;i<v.length;i+=5){const x=v[i],y=v[i+1],z=v[i+2];v[i]=x*m[0]+y*m[4]+z*m[8]+m[12];v[i+1]=x*m[1]+y*m[5]+z*m[9]+m[13];v[i+2]=x*m[2]+y*m[6]+z*m[10]+m[14]}return v}
 function prepare(){viewport.replaceChildren();const canvas=el('canvas','mesh-canvas');canvas.width=840;canvas.height=600;canvas.setAttribute('aria-label','Interactive native O3D mesh and animation preview');const overlay=el('canvas','rig-overlay');overlay.width=840;overlay.height=600;viewport.append(canvas,overlay);
  const objects=model.objects.filter(x=>x.group===lod),ms=matrices(objects);const geometries=objects.map((o,i)=>o.vertices?({o,v:transformed(o,ms[i]),idx:decode(o.indices,Uint16Array),global:model.objects.indexOf(o)}):null).filter(Boolean);
  for(const g of geometries)g.bind=g.v.slice();
  const collision=model.collision?.vertices?{o:model.collision,v:transformed(model.collision,identity),idx:decode(model.collision.indices,Uint16Array),global:-1}:null;
  let min=[Infinity,Infinity,Infinity],max=[-Infinity,-Infinity,-Infinity];for(const g of geometries.length?geometries:collision?[collision]:[])for(let i=0;i<g.v.length;i+=5)for(let j=0;j<3;j++){min[j]=Math.min(min[j],g.v[i+j]);max[j]=Math.max(max[j],g.v[i+j])}
  if(!min.every(Number.isFinite)){viewport.append(el('div','note','No renderable geometry in this LOD'));paint=()=>{};return}
  const center=min.map((x,i)=>(x+max[i])/2),extent=Math.max(...max.map((x,i)=>x-min[i]),.001);
  const gl=canvas.getContext('webgl2',{antialias:true,alpha:false});
  let updateBuffers=()=>{};
  drawRig=()=>{const ctx=overlay.getContext('2d');ctx.clearRect(0,0,overlay.width,overlay.height);if(!showRig||!baked||mode==='collision')return;
   const n=baked.bones.length,W=overlay.width,H=overlay.height,cy=Math.cos(yaw),sy=Math.sin(yaw),cp=Math.cos(pitch),sp=Math.sin(pitch),scale=H*.8/extent*zoom;
   const project=(arr,k)=>{const x=arr[k]-center[0],y=arr[k+1]-center[1],z=arr[k+2]-center[2],a=x*cy+z*sy,b=-x*sy+z*cy;return[W/2+a*scale,H/2-(y*cp-b*sp)*scale]};
   const joints=baked.bones.map((_,i)=>project(baked.joints,(frame*n+i)*3));
   ctx.strokeStyle='#54dbb6';ctx.lineWidth=1.5;for(let i=0;i<n;i++){const p=baked.bones[i].parent;if(p>=0){ctx.beginPath();ctx.moveTo(...joints[p]);ctx.lineTo(...joints[i]);ctx.stroke()}}
   ctx.fillStyle='#e7fff7';for(const p of joints){ctx.beginPath();ctx.arc(...p,2.7,0,Math.PI*2);ctx.fill()}
   ctx.font='12px Segoe UI';for(let i=0;i<baked.attachments.length;i++){const p=project(baked.points,(frame*baked.attachments.length+i)*3);ctx.fillStyle='#ffce83';ctx.beginPath();ctx.arc(...p,4,0,Math.PI*2);ctx.fill();ctx.fillText(baked.attachments[i].name,p[0]+6,p[1]-5)}
  };
  setPose=(data,i)=>{for(const g of geometries){g.v.set(g.bind);if(data){const obj=data.objects.find(x=>x.index===g.o.index);if(!obj||obj.vertex_count!==g.v.length/5)throw Error('Pose vertex count mismatch');const start=i*obj.vertex_count*3;for(let j=0;j<obj.vertex_count;j++){g.v[j*5]=obj.decoded[start+j*3];g.v[j*5+1]=obj.decoded[start+j*3+1];g.v[j*5+2]=obj.decoded[start+j*3+2]}}}updateBuffers();canvas.dataset.nativeFrame=data?String(data.frames[i]):'bind';paint()};

  function material(g,j){const m=g.o.materials[j]||{diffuse:[.67,.73,.8,1],texture:''},change=changes.materials?.find(x=>x.object===g.global&&x.material===j)?.fields||{};return{...m,...change}}
  if(gl){
   const compile=(type,src)=>{const a=gl.createShader(type);gl.shaderSource(a,src);gl.compileShader(a);if(!gl.getShaderParameter(a,gl.COMPILE_STATUS))throw Error(gl.getShaderInfoLog(a));return a};
   const program=gl.createProgram();
   gl.attachShader(program,compile(gl.VERTEX_SHADER,'#version 300 es\nprecision highp float;layout(location=0) in vec3 aPos;layout(location=1) in vec2 aUV;uniform vec3 center;uniform vec2 angles;uniform float scale;uniform float aspect;out vec3 p;out vec2 uv;void main(){vec3 v=aPos-center;float c=cos(angles.x),s=sin(angles.x);v=vec3(v.x*c+v.z*s,v.y,-v.x*s+v.z*c);c=cos(angles.y);s=sin(angles.y);v=vec3(v.x,v.y*c-v.z*s,v.y*s+v.z*c);p=v;uv=aUV;gl_Position=vec4(v.x*scale/aspect,v.y*scale,v.z*scale*.2,1.0);}'));
   gl.attachShader(program,compile(gl.FRAGMENT_SHADER,'#version 300 es\nprecision highp float;in vec3 p;in vec2 uv;uniform vec4 color;uniform bool textured;uniform bool wire;uniform sampler2D image;out vec4 outColor;void main(){vec3 n=normalize(cross(dFdx(p),dFdy(p)));float lighting=wire?1.0:(.35+.65*abs(dot(n,normalize(vec3(.5,.8,1.0)))));vec4 t=textured?texture(image,uv):vec4(1.0);if(t.a<.08)discard;outColor=vec4(t.rgb*color.rgb*lighting,1.0);}'));
   gl.linkProgram(program);if(!gl.getProgramParameter(program,gl.LINK_STATUS))throw Error(gl.getProgramInfoLog(program));gl.useProgram(program);
   const u=k=>gl.getUniformLocation(program,k),textures=new Map();
   function getTexture(name){if(!name)return null;if(textures.has(name))return textures.get(name).loaded?textures.get(name).tex:null;const entry={tex:gl.createTexture(),loaded:false};textures.set(name,entry);const im=new Image();im.onload=()=>{if(version!==generation||!canvas.isConnected)return;gl.bindTexture(gl.TEXTURE_2D,entry.tex);gl.texImage2D(gl.TEXTURE_2D,0,gl.RGBA,gl.RGBA,gl.UNSIGNED_BYTE,im);gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_WRAP_S,gl.REPEAT);gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_WRAP_T,gl.REPEAT);gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MIN_FILTER,gl.LINEAR);gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MAG_FILTER,gl.LINEAR);entry.loaded=true;paint()};im.src='/v2/model/texture?'+new URLSearchParams({name});return null}
   for(const g of [...geometries,...(collision?[collision]:[])]){g.vao=gl.createVertexArray();gl.bindVertexArray(g.vao);const v=gl.createBuffer();g.vbo=v;gl.bindBuffer(gl.ARRAY_BUFFER,v);gl.bufferData(gl.ARRAY_BUFFER,g.v,gl.DYNAMIC_DRAW);gl.enableVertexAttribArray(0);gl.vertexAttribPointer(0,3,gl.FLOAT,false,20,0);gl.enableVertexAttribArray(1);gl.vertexAttribPointer(1,2,gl.FLOAT,false,20,12);g.ibo=gl.createBuffer();gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER,g.ibo);gl.bufferData(gl.ELEMENT_ARRAY_BUFFER,g.idx,gl.STATIC_DRAW);const edges=new Uint16Array(Math.floor(g.idx.length/3)*6);for(let i=0,j=0;i+2<g.idx.length;i+=3,j+=6)edges.set([g.idx[i],g.idx[i+1],g.idx[i+1],g.idx[i+2],g.idx[i+2],g.idx[i]],j);g.edges=gl.createBuffer();gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER,g.edges);gl.bufferData(gl.ELEMENT_ARRAY_BUFFER,edges,gl.STATIC_DRAW);g.edgeCount=edges.length}
   paint=()=>{if(!canvas.isConnected)return;gl.viewport(0,0,canvas.width,canvas.height);gl.clearColor(.10,.10,.10,1);gl.clear(gl.COLOR_BUFFER_BIT|gl.DEPTH_BUFFER_BIT);gl.enable(gl.DEPTH_TEST);gl.uniform3fv(u('center'),center);gl.uniform2f(u('angles'),yaw,pitch);gl.uniform1f(u('scale'),1.6/extent*zoom);gl.uniform1f(u('aspect'),canvas.width/canvas.height);gl.uniform1i(u('wire'),mode==='wire');const list=mode==='collision'?(collision?[collision]:[]):geometries;for(const g of list){gl.bindVertexArray(g.vao);if(mode==='wire'){gl.uniform1i(u('textured'),0);gl.uniform4f(u('color'),.64,.9,.8,1);gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER,g.edges);gl.drawElements(gl.LINES,g.edgeCount,gl.UNSIGNED_SHORT,0);continue}gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER,g.ibo);const blocks=g.o.blocks.length?g.o.blocks:[{start:0,triangles:Math.floor(g.idx.length/3),material:-1}];for(const b of blocks){const m=material(g,b.material),texture=mode==='collision'?null:getTexture(m.texture);gl.uniform4fv(u('color'),mode==='collision'?[.35,.75,.6,1]:m.diffuse.map(x=>Math.max(.05,Math.min(1,x))));gl.uniform1i(u('textured'),texture?1:0);if(texture){gl.activeTexture(gl.TEXTURE0);gl.bindTexture(gl.TEXTURE_2D,texture);gl.uniform1i(u('image'),0)}gl.drawElements(gl.TRIANGLES,b.triangles*3,gl.UNSIGNED_SHORT,b.start*2)}}};
   updateBuffers=()=>{for(const g of geometries){gl.bindBuffer(gl.ARRAY_BUFFER,g.vbo);gl.bufferSubData(gl.ARRAY_BUFFER,0,g.v)}};
   canvas.dataset.renderer='WebGL2';info.append(el('small','','WebGL2 native geometry preview. Textures load from your local Model/Texture folder.'))
  }else{
   const ctx=canvas.getContext('2d');canvas.dataset.renderer='Canvas2D';
   paint=()=>{const W=canvas.width,H=canvas.height;ctx.fillStyle='#191919';ctx.fillRect(0,0,W,H);const list=mode==='collision'?(collision?[collision]:[]):geometries,faces=[],c=Math.cos(yaw),s=Math.sin(yaw),cp=Math.cos(pitch),sp=Math.sin(pitch),scale=H*.8/extent*zoom;let total=0;
    for(const g of list){const coords=[];for(let i=0;i<g.v.length;i+=5){const x=g.v[i]-center[0],y=g.v[i+1]-center[1],z=g.v[i+2]-center[2],a=x*c+z*s,b=-x*s+z*c;coords.push([W/2+a*scale,H/2-(y*cp-b*sp)*scale,y*sp+b*cp])}const blocks=g.o.blocks.length?g.o.blocks:[{start:0,triangles:Math.floor(g.idx.length/3),material:-1}];for(const b of blocks){const m=material(g,b.material);for(let i=b.start;i<b.start+b.triangles*3&&total<40000;i+=3,total++){const a=coords[g.idx[i]],d=coords[g.idx[i+1]],e=coords[g.idx[i+2]];if(a&&d&&e)faces.push([a,d,e,(a[2]+d[2]+e[2])/3,m.diffuse])}}}
    faces.sort((a,b)=>b[3]-a[3]);for(const [a,b,c,z,col] of faces){ctx.beginPath();ctx.moveTo(a[0],a[1]);ctx.lineTo(b[0],b[1]);ctx.lineTo(c[0],c[1]);ctx.closePath();if(mode==='wire'){ctx.strokeStyle='#8bc8b0';ctx.lineWidth=.5;ctx.stroke()}else{const shade=.45+.5*Math.min(1,Math.abs((b[0]-a[0])*(c[1]-a[1])-(b[1]-a[1])*(c[0]-a[0]))/150);ctx.fillStyle='rgb('+col.slice(0,3).map(x=>Math.round(Math.max(.1,Math.min(1,x))*shade*255)).join(',')+')';ctx.fill()}}
   };info.append(el('small','','CPU geometry fallback (up to 40,000 faces, untextured).'))
  }
  const drawMesh=paint;paint=()=>{drawMesh();drawRig()};
  let dragging=null;canvas.onpointerdown=e=>{if(e.button!==0)return;dragging=[e.clientX,e.clientY];canvas.setPointerCapture(e.pointerId)};canvas.onpointermove=e=>{if(!dragging)return;yaw+=(e.clientX-dragging[0])*.01;pitch=Math.max(-1.5,Math.min(1.5,pitch+(e.clientY-dragging[1])*.01));dragging=[e.clientX,e.clientY];paint()};canvas.onpointerup=canvas.onpointercancel=()=>{dragging=null};canvas.onwheel=e=>{e.preventDefault();zoom=Math.max(.15,Math.min(8,zoom*Math.exp(-e.deltaY*.001)));paint()};paint()
 }
 async function load(){const token=++request;try{model=await api('/v2/model?'+new URLSearchParams({id,lod}));if(version!==generation||token!==request||!wrapper.isConnected)return;lodSelect.replaceChildren(...Array.from({length:model.lod_groups},(_,i)=>option(String(i),'LOD '+i)));lodSelect.value=String(lod);renderMode.options[2].disabled=!model.collision;if(mode==='collision'&&!model.collision){mode='solid';renderMode.value='solid'}status.textContent=model.format+' | '+model.bone_count+' bones | '+model.frames+' embedded frames | '+(model.collision?'Collision mesh present':'No collision mesh');info.replaceChildren(el('p','','Drag to orbit; scroll to zoom. Compatible external, embedded and shared character rigs use sampled native poses. Equipment composition and native D3D effects remain separate.'));renderForm();prepare();mountRigPanel();mountExchange();mountGeometry();mark()}catch(e){err(status,e);viewport.replaceChildren();form.replaceChildren();exchange.replaceChildren();geometryPanel.replaceChildren();exchangeRefresh=geometryRefresh=()=>{};save.disabled=true}}
 await load()
};
