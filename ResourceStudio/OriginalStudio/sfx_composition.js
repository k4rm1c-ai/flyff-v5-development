/* Independent native SFX composition; existing key editor remains separate. */
window.mountSfxComposition=async function(parent,id,d,canEdit,onDirty){
 const generation=version,root=el('details','card');parent.append(root);
 root.append(el('summary','','Effect composition & asset catalog'),el('p','','Choose a local native texture or mesh independently of the original reference. Add a fresh billboard or merge selected same-version parts. Save a separate validated draft before returning to keyframe and emitter editing.'));
 const mode=select([['retarget','Replace selected part asset'],['create_billboard','Create independent billboard']],'retarget'),part=select(d.parts.map(p=>[String(p.index),p.index+' · '+p.kind+' · '+p.name])),filter=inp('Search native assets'),asset=select([]),frames=inp('',1,'number'),duration=inp('',30,'number');
 for(const [n,label] of [[mode,'Composition operation'],[part,'Composition target part'],[filter,'Composition asset search'],[asset,'Composition asset'],[frames,'Composition texture frames'],[duration,'Composition billboard duration']])n.setAttribute('aria-label',label);
 frames.min=1;frames.max=64;frames.step=1;duration.min=1;duration.max=65535;duration.step=1;
 const info=el('small','','Loading native asset catalog...'),queue=el('div','meta'),reviewBox=el('div','meta'),donorInfo=el('div','meta');
 const donorFilter=inp('Search source effects'),donor=select([]);donorFilter.setAttribute('aria-label','Composition donor search');donor.setAttribute('aria-label','Composition donor');
 const queueAsset=btn('Queue asset operation',()=>queueAssetOp()),loadDonor=btn('Load merge source',()=>readDonor()),queueMerge=btn('Queue selected source parts',()=>merge()),clear=btn('Clear composition queue',()=>{ops=[];invalidate();mark()}),previewBtn=btn('Validate effect composition',()=>preview(),'primary'),save=btn('Save composition draft',()=>saveDraft(),'primary');
 const ff=(label,node)=>put(el('div','field'),el('label','',label),node);
 root.append(put(el('div','fields'),ff('Operation',mode),ff('Original part',part),ff('Find asset',filter),ff('Asset (first 150 matches)',asset),ff('Texture frames',frames),ff('New billboard duration (frames)',duration)),put(el('div','toolbar'),queueAsset),info,
 el('h3','','Merge compatible native effect parts'),put(el('div','toolbar'),donorFilter,donor,loadDonor),donorInfo,queueMerge,
 el('h3','','Composition queue'),queue,put(el('div','toolbar'),clear,previewBtn,save),reviewBox);
 let cat=null,loaded=null,ops=[],review=null,busy=false,serial=0;
 const alive=()=>generation===version&&root.isConnected;
 function kind(){return mode.value==='create_billboard'?'Billboard':d.parts[Number(part.value)]?.kind}
 function refreshAssets(){
  const prior=asset.value,q=filter.value.trim().toLowerCase(),names=(kind()==='Mesh'?cat?.meshes:cat?.textures)||[];
  const found=names.filter(x=>x.toLowerCase().includes(q));
  asset.replaceChildren(...found.slice(0,150).map(x=>option(x,x)));if(found.slice(0,150).includes(prior))asset.value=prior;
  info.textContent=found.length+' matching '+(kind()==='Mesh'?'mesh':'texture')+' filenames; assets and any texture sequence frames are verified during composition validation.';
  mark()
 }
 function refreshDonors(){
  const old=donor.value,q=donorFilter.value.trim().toLowerCase(),names=(cat?.effects||[]).filter(x=>x.toLowerCase().includes(q)&&('Client/SFX/'+x).toLowerCase()!==id.toLowerCase());
  donor.replaceChildren(...names.slice(0,150).map(x=>option(x,x)));if(names.slice(0,150).includes(old))donor.value=old;
  if(loaded?.id!=='Client/SFX/'+donor.value){loaded=null;donorInfo.replaceChildren()}mark()
 }
 function invalidate(){serial++;review=null;reviewBox.replaceChildren()}
 function mark(){
  const disabled=!cat||busy||!canEdit(),isMesh=kind()==='Mesh',legacy=d.format==='legacy';
  for(const n of [mode,part,filter,asset,frames,duration,donorFilter,donor])n.disabled=disabled;
  part.disabled=disabled||mode.value==='create_billboard';frames.disabled=disabled||legacy||isMesh;duration.disabled=disabled||mode.value!=='create_billboard';
  queueAsset.disabled=disabled||!asset.value||ops.length>=64;loadDonor.disabled=disabled||!donor.value;
  for(const n of donorInfo.querySelectorAll('input'))n.disabled=disabled;
  queueMerge.disabled=disabled||!loaded||loaded.format!==d.format||!donorInfo.querySelector('input:checked')||ops.length>=64;
  clear.disabled=busy||!ops.length;previewBtn.disabled=disabled||!ops.length;save.disabled=disabled||!review;
  queue.replaceChildren();
  for(let i=0;i<ops.length;i++){const x=ops[i],label=x.operation==='merge'?'Merge '+x.source.split('/').pop()+' · parts '+x.parts.join(', '):x.operation==='retarget'?'Part '+x.part+' → '+x.asset+' ('+x.frames+' frames)':'Create billboard '+x.asset+' · '+x.duration+' frames';
   const remove=btn('Remove composition operation',()=>{ops.splice(i,1);invalidate();onDirty(ops.length>0,clone(ops));mark()});remove.disabled=busy;queue.append(put(el('div','toolbar'),el('small','',(i+1)+'. '+label),remove))}
  if(!ops.length)queue.append(el('small','','No composition operations queued.'));
  if(!canEdit())queue.append(el('p','note','Save or discard the existing keyframe/particle edits before composing new parts.'));
 }
 function push(o){if(ops.length>=64||busy||!canEdit())return;if(ops.some(x=>JSON.stringify(x)===JSON.stringify(o))){toast('Operation already queued');return}ops.push(o);invalidate();onDirty(true,clone(ops));mark()}
 function num(n,lo,hi){const v=Number(n.value);if(n.value.trim()===''||!Number.isInteger(v)||v<lo||v>hi)throw Error('Enter an integer from '+lo+' to '+hi);return v}
 function queueAssetOp(){
  try{const n=(d.format==='legacy'||kind()==='Mesh')?1:num(frames,1,64);
   if(mode.value==='retarget')push({operation:'retarget',part:Number(part.value),asset:asset.value,frames:n});
   else push({operation:'create_billboard',asset:asset.value,frames:n,duration:num(duration,1,65535)})
  }catch(e){toast(e.message)}
 }
 mode.onchange=part.onchange=()=>{frames.value=String(d.format==='legacy'||kind()==='Mesh'?1:mode.value==='retarget'?Math.max(1,Math.min(64,d.parts[Number(part.value)]?.texture_frames||1)):1);refreshAssets()};
 filter.oninput=refreshAssets;asset.onchange=mark;donorFilter.oninput=refreshDonors;donor.onchange=()=>{loaded=null;donorInfo.replaceChildren();mark()};
 async function readDonor(){
  if(busy||!canEdit()||!donor.value)return;busy=true;mark();const source='Client/SFX/'+donor.value;donorInfo.replaceChildren(el('p','','Reading native source effect...'));loaded=null;
  try{const r=await api('/v2/sfx-composition/donor?'+new URLSearchParams({id:source}));if(!alive())return;loaded=r;donorInfo.replaceChildren(el('p','',r.format+' | '+r.parts.length+' parts'));
   if(r.format!==d.format){donorInfo.append(el('p','error','Incompatible version: destination is '+d.format+'. Same-version merge required.'));return}
   const list=el('div','list');
   for(const p of r.parts){const n=el('input');n.type='checkbox';n.value=String(p.index);n.setAttribute('aria-label','Merge source part '+p.index);n.onchange=mark;
    list.append(put(el('label','scene-toggle'),n,el('span','',p.index+' · '+p.kind+' · '+p.texture+' · '+p.keys+' keys')))}
   donorInfo.append(list)
  }catch(e){if(alive())err(donorInfo,e)}finally{busy=false;if(alive())mark()}
 }
 function merge(){if(!loaded||loaded.format!==d.format)return;const ids=Array.from(donorInfo.querySelectorAll('input:checked')).map(n=>Number(n.value));if(ids.length>64){toast('Choose at most 64 source parts');return}if(ids.length)push({operation:'merge',source:loaded.id,source_sha256:loaded.sha256,parts:ids})}
 async function preview(){
  if(!ops.length||busy||!canEdit())return;invalidate();const token=serial;busy=true;mark();reviewBox.append(el('p','','Resolving native asset dependencies and validating exact part records...'));
  try{const r=await api('/v2/sfx-composition/preview',{id,sha256:d.sha256,changes:clone(ops)});if(!alive()||token!==serial)return;
   review={id,sha256:d.sha256,changes:r.changes};reviewBox.replaceChildren(el('h3','','Verified effect composition'),el('p','',r.parts_before+' → '+r.parts_after+' parts | '+r.keyframes_after+' keyframes | '+Object.keys(r.dependencies).length+' pinned dependencies'),el('small','mono','Preview SHA-256: '+r.preview_sha256),el('p','',r.note));
   const table=el('table','data-table');table.append(put(el('tr'),el('th','','Part'),el('th','','Asset'),el('th','','Keys')));
   for(const p of r.parts)table.append(put(el('tr'),el('td','',p.index+' · '+p.kind),el('td','',p.texture),el('td','',String(p.keys))));reviewBox.append(table)
  }catch(e){if(alive())err(reviewBox,e)}finally{busy=false;if(alive())mark()}
 }
 async function saveDraft(){
  if(!review||busy||!canEdit())return;busy=true;mark();
  try{const r=await api('/v2/sfx-composition/draft',review);if(alive()){ops=[];review=null;onDirty(false);toast('Effect composition draft '+r.id+' saved');navigate('drafts',true)}}catch(e){if(alive())err(reviewBox,e)}finally{busy=false;if(alive())mark()}
 }
 // The queue is separate from the legacy part/key editor. Clear it before
 // authoring normal field changes; notify the shared dirty guard atomically.
 const update=()=>{onDirty(ops.length>0,clone(ops));mark()};
 clear.onclick=()=>{if(busy)return;ops=[];invalidate();update()};
 // Removal uses a wrapper so discarding the final operation clears dirty.
 const observerMark=mark;
 try{cat=await api('/v2/sfx-composition/catalog');if(!alive())return;refreshAssets();refreshDonors();mark()}catch(e){if(alive())err(info,e)}
 return ()=>{if(alive())observerMark()};
};
