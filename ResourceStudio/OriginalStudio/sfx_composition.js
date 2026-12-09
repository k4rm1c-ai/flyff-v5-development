/* Independent native SFX composition; existing key editor remains separate. */
window.mountSfxComposition=async function(parent,id,d,canEdit,onDirty,options={}){
 const generation=version,root=el('details','card'),creating=!!options.newEffect;parent.append(root);if(creating)root.open=true;
 root.append(el('summary','','Effect composition & asset catalog'),el('p','','Choose a local native texture or mesh independently of the original reference. Create independent billboard, particle, static mesh or custom cylinder parts, or merge selected same-version parts. Save a separate validated draft before returning to keyframe and emitter editing.'));
 const mode=select([...(creating?[]:[['retarget','Replace selected part asset']]),['create_billboard','Create independent billboard'],['create_particle','Create independent particle'],['create_mesh','Create independent static mesh'],['create_custom_mesh','Create independent custom mesh']],creating?'create_billboard':'retarget'),part=select(d.parts.map(p=>[String(p.index),p.index+' · '+p.kind+' · '+p.name])),filter=inp('Search native assets'),asset=select([]),frames=inp('',1,'number'),duration=inp('',30,'number');
 for(const [n,label] of [[mode,'Composition operation'],[part,'Composition target part'],[filter,'Composition asset search'],[asset,'Composition asset'],[frames,'Composition texture frames'],[duration,'Composition billboard duration']])n.setAttribute('aria-label',label);
 frames.min=1;frames.max=64;frames.step=1;duration.min=1;duration.max=65535;duration.step=1;
 const newFields=el('div','card'),commonFields=el('div','fields'),scaleFields=el('div','fields'),emitterFields=el('div','fields');
 const label=inp('Optional modern SFX part name',''),start=inp('',1,'number'),loopFrames=inp('',1,'number'),bill=select([['1','Camera-facing billboard'],['2','Ground plane'],['3','Pole'],['4','Normal orientation']],'1'),alpha=select([['1','Alpha blend'],['2','Additive glow']],'2'),points=select([2,3,4,5,6,9,10,12,15,18,20,30,36,45,60].map(n=>[String(n),String(n)+' ('+(n*2)+' segments)']),'20');
 label.maxLength=80;start.min=0;start.max=65534;start.step=1;loopFrames.min=1;loopFrames.max=65535;loopFrames.step=1;
 for(const [n,t] of [[label,'New SFX part name'],[start,'New SFX start frame'],[loopFrames,'New SFX texture loop'],[bill,'New SFX orientation'],[alpha,'New SFX blend mode'],[points,'New SFX custom points']])n.setAttribute('aria-label',t);
 const scaleInputs=[],particleInputs={};
 const specs=[
  ['create_interval','Birth interval (0 = burst)',2,0,65535,1],['create_count','Particles per birth',8,1,256,1],
  ['appear_frames','Fade-in age',2,0,599,1],['keep_frames','Fade-out start age',10,0,599,1],['disappear_frames','Lifetime (frames)',20,1,600,1],
  ['position_variance','Radial starting offset',.2,0,100,.01],['position_variance_y','Vertical starting offset',.1,0,100,.01],
  ['velocity_y_low','Vertical velocity low',.04,-10,10,.001],['velocity_y_high','Vertical velocity high',.08,-10,10,.001],
  ['velocity_xz_low','Radial velocity low',.02,-10,10,.001],['velocity_xz_high','Radial velocity high',.1,-10,10,.001],
  ...['x','y','z'].map(k=>['acceleration_'+k,'Acceleration '+k.toUpperCase(),k==='y'?-.001:0,-1,1,.001]),
  ...['x','y','z'].map(k=>['scale_'+k,'Particle scale '+k.toUpperCase(),.15,.01,100,.01]),
  ...['x','y','z'].map(k=>['scale_speed_'+k,'Scale change per frame '+k.toUpperCase(),0,-1,1,.001])
 ];
 function boundedInput(value,min,max,step,aria){const n=inp('',value,'number');n.min=min;n.max=max;n.step=step;n.setAttribute('aria-label',aria);return n}
 const info=el('small','','Loading native asset catalog...'),queue=el('div','meta'),reviewBox=el('div','meta'),donorInfo=el('div','meta');
 const donorFilter=inp('Search source effects'),donor=select([]);donorFilter.setAttribute('aria-label','Composition donor search');donor.setAttribute('aria-label','Composition donor');
 const queueAsset=btn('Queue asset operation',()=>queueAssetOp()),loadDonor=btn('Load merge source',()=>readDonor()),queueMerge=btn('Queue selected source parts',()=>merge()),clear=btn('Clear composition queue',()=>{ops=[];invalidate();mark()}),previewBtn=btn(creating?'Validate new effect package':'Validate effect composition',()=>preview(),'primary'),save=btn(creating?'Save new effect package':'Save composition draft',()=>saveDraft(),'primary');
 const ff=(label,node)=>put(el('div','field'),el('label','',label),node);
 const pointField=ff('Native custom points',points);
 put(commonFields,ff('Part name (modern formats)',label),ff('Start frame',start),ff('Texture cycle length (frames)',loopFrames),ff('Orientation',bill),ff('Blend',alpha));
 const scaleLabels=[];
 for(const k of ['X','Y','Z']){const n=boundedInput(1,.01,100,.01,'New SFX scale '+k),f=ff('Scale '+k,n);scaleInputs.push(n);scaleLabels.push(f.querySelector('label'));scaleFields.append(f)}
 for(const [k,title,initial,min,max,step] of specs){const n=boundedInput(initial,min,max,step,'New SFX particle '+k);particleInputs[k]=n;emitterFields.append(ff(title,n))}
 newFields.append(el('h3','','Fresh native part settings'),commonFields,scaleFields,pointField,emitterFields,el('small','','New emitters begin at frame 1 or later. Lifetime and emission count are bounded; extended rotation/repeat fields start at zero/disabled. Custom points use closed native cylinder angles. Static meshes must be non-rigged.'));
 root.append(put(el('div','fields'),ff('Operation',mode),...(creating?[]:[ff('Original part',part)]),ff('Find asset',filter),ff('Asset (first 150 matches)',asset),ff('Texture frames',frames),ff('New part duration (frames)',duration)),newFields,put(el('div','toolbar'),queueAsset),info,
 el('h3','','Merge compatible native effect parts'),put(el('div','toolbar'),donorFilter,donor,loadDonor),donorInfo,queueMerge,
 el('h3','','Composition queue'),queue,put(el('div','toolbar'),clear,previewBtn,save),reviewBox);
 let cat=null,loaded=null,ops=[],review=null,busy=false,serial=0;
 const alive=()=>generation===version&&root.isConnected;
 const newRequest=()=>({name:options.name,format:d.format,operations:clone(ops)});
 const freshKinds={create_billboard:'Billboard',create_particle:'Particle',create_mesh:'Mesh',create_custom_mesh:'Custom mesh'};
 function kind(){return freshKinds[mode.value]||d.parts[Number(part.value)]?.kind}
 function advanced(){return creating||['create_particle','create_mesh','create_custom_mesh'].includes(mode.value)}
 function refreshNewType(){
  const k=kind();start.value=k==='Particle'?'1':'0';bill.value=k==='Particle'||k==='Billboard'?'1':'4';alpha.value=k==='Mesh'?'1':'2';loopFrames.value='1';label.value='';
  scaleInputs.forEach((n,i)=>n.value=String(k==='Mesh'?.5:k==='Custom mesh'?[1,2,.5][i]:1));
  for(let i=0;i<3;i++)scaleLabels[i].textContent=k==='Custom mesh'?['Top radius','Height','Bottom radius'][i]:'Scale '+['X','Y','Z'][i]
 }
 frames.oninput=mark;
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
  for(const n of [mode,part,filter,asset,frames,duration,donorFilter,donor,label,start,loopFrames,bill,alpha,points,...scaleInputs,...Object.values(particleInputs)])n.disabled=disabled;
  part.disabled=disabled||mode.value!=='retarget';frames.disabled=disabled||legacy||isMesh;duration.disabled=disabled||mode.value==='retarget';
  const k=kind(),more=advanced();newFields.style.display=more?'':'none';emitterFields.style.display=k==='Particle'?'':'none';pointField.style.display=k==='Custom mesh'?'':'none';scaleFields.style.display=k==='Particle'?'none':'';
  label.disabled=disabled||!['SFX0.2','SFX0.3'].includes(d.format);loopFrames.disabled=disabled||legacy||isMesh||Number(frames.value)<=1;
  queueAsset.disabled=disabled||!asset.value||!kind()||ops.length>=64;loadDonor.disabled=disabled||!donor.value;
  for(const n of donorInfo.querySelectorAll('input'))n.disabled=disabled;
  queueMerge.disabled=disabled||!loaded||loaded.format!==d.format||!donorInfo.querySelector('input:checked')||ops.length>=64;
  clear.disabled=busy||!ops.length;previewBtn.disabled=disabled||!ops.length;save.disabled=disabled||!review;
  queue.replaceChildren();
  for(let i=0;i<ops.length;i++){const x=ops[i],label=x.operation==='merge'?'Merge '+x.source.split('/').pop()+' · parts '+x.parts.join(', '):x.operation==='retarget'?'Part '+x.part+' → '+x.asset+' ('+x.frames+' frames)':x.operation==='create_native_part'?'Create '+x.kind+' '+x.asset+' | '+x.duration+' frames at '+x.start:'Create billboard '+x.asset+' · '+x.duration+' frames';
   const remove=btn('Remove composition operation',()=>{ops.splice(i,1);invalidate();onDirty(ops.length>0,clone(ops));mark()});remove.disabled=busy;queue.append(put(el('div','toolbar'),el('small','',(i+1)+'. '+label),remove))}
  if(!ops.length)queue.append(el('small','','No composition operations queued.'));
  if(!canEdit())queue.append(el('p','note','Save or discard the existing keyframe/particle edits before composing new parts.'));
 }
 function push(o){if(ops.length>=64||busy||!canEdit())return;if(ops.some(x=>JSON.stringify(x)===JSON.stringify(o))){toast('Operation already queued');return}ops.push(o);invalidate();onDirty(true,clone(ops));mark()}
 function num(n,lo,hi){const v=Number(n.value);if(n.value.trim()===''||!Number.isInteger(v)||v<lo||v>hi)throw Error('Enter an integer from '+lo+' to '+hi);return v}
 function queueAssetOp(){
  try{const n=(d.format==='legacy'||kind()==='Mesh')?1:num(frames,1,64);
   if(mode.value==='retarget')push({operation:'retarget',part:Number(part.value),asset:asset.value,frames:n});
   else if(mode.value==='create_billboard'&&!creating)push({operation:'create_billboard',asset:asset.value,frames:n,duration:num(duration,1,65535)});
   else {
    const k=kind(),begin=num(start,k==='Particle'?1:0,65534),span=num(duration,1,65535-begin);
    const numeric=(field,lo,hi)=>{const v=Number(field.value);if(field.value.trim()===''||!Number.isFinite(v)||v<lo||v>hi)throw Error('Invalid '+field.getAttribute('aria-label'));return v};
    const op={operation:'create_native_part',kind:k,asset:asset.value,frames:n,texture_loop:n>1?num(loopFrames,1,65535):1,start:begin,duration:span,label:label.disabled?'':label.value.trim(),bill_type:Number(bill.value),alpha_type:Number(alpha.value),scale:k==='Particle'?[1,1,1]:scaleInputs.map(f=>numeric(f,.01,100))};
    if(k==='Particle')op.particle=Object.fromEntries(specs.map(([key,title,initial,min,max,step])=>[key,step===1?num(particleInputs[key],min,max):numeric(particleInputs[key],min,max)]));
    if(k==='Custom mesh')op.points=Number(points.value);push(op)
   }
  }catch(e){toast(e.message)}
 }
 mode.onchange=part.onchange=()=>{frames.value=String(d.format==='legacy'||kind()==='Mesh'?1:mode.value==='retarget'?Math.max(1,Math.min(64,d.parts[Number(part.value)]?.texture_frames||1)):1);refreshNewType();refreshAssets()};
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
  try{const r=await (creating?api('/v2/sfx-create/preview',newRequest()):api('/v2/sfx-composition/preview',{id,sha256:d.sha256,changes:clone(ops)}));if(!alive()||token!==serial)return;
   review=creating?{request:newRequest(),plan_sha256:r.plan_sha256}:{id,sha256:d.sha256,changes:r.changes};reviewBox.replaceChildren(el('h3','',creating?'Verified new native effect':'Verified effect composition'),el('p','',r.parts_before+' → '+r.parts_after+' parts | '+r.keyframes_after+' keyframes | '+Object.keys(r.dependencies).length+' pinned dependencies'),el('small','mono','Preview SHA-256: '+r.preview_sha256),el('p','',r.note));
   if(creating){reviewBox.append(el('p','','Proposed symbol: '+r.symbol_proposal+' (numeric ID not assigned)'),el('small','mono','Plan SHA-256: '+r.plan_sha256),el('p','','One new client SFX file; '+Object.keys(r.registry_dependencies).length+' pinned registry mirrors.'));const list=el('ol');for(const line of r.registration_checklist)list.append(el('li','',line));reviewBox.append(list)}
   if(r.new_particle_peak_bound)reviewBox.append(el('p','','New emitters: at most '+r.new_particle_peak_bound+' simultaneously alive particles (conservative bound).'));
   const table=el('table','data-table');table.append(put(el('tr'),el('th','','Part'),el('th','','Asset'),el('th','','Keys')));
   for(const p of r.parts)table.append(put(el('tr'),el('td','',p.index+' · '+p.kind),el('td','',p.texture),el('td','',String(p.keys))));reviewBox.append(table)
  }catch(e){if(alive())err(reviewBox,e)}finally{busy=false;if(alive())mark()}
 }
 async function saveDraft(){
  if(!review||busy||!canEdit())return;busy=true;mark();
  try{const r=await api(creating?'/v2/sfx-create/draft':'/v2/sfx-composition/draft',review);if(alive()){if(creating){options.onSaved(r);review=null;ops=[];onDirty(false,[]);mark();toast('New native effect package saved')}else{ops=[];review=null;onDirty(false);toast('Effect composition draft '+r.id+' saved');navigate('drafts',true)}}}catch(e){if(alive())err(reviewBox,e)}finally{busy=false;if(alive())mark()}
 }
 // The queue is separate from the legacy part/key editor. Clear it before
 // authoring normal field changes; notify the shared dirty guard atomically.
 const update=()=>{onDirty(ops.length>0,clone(ops));mark()};
 clear.onclick=()=>{if(busy)return;ops=[];invalidate();update()};
 // Removal uses a wrapper so discarding the final operation clears dirty.
 const observerMark=mark;
 try{cat=await api('/v2/sfx-composition/catalog');if(!alive())return;if(creating)refreshNewType();refreshAssets();refreshDonors();mark()}catch(e){if(alive())err(info,e)}
 return ()=>{if(alive())observerMark()};
};
