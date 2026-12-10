/* Static O3D starter packages from artist-authored triangulated OBJ. */
window.downloadNewModel=async function(id,name){
 if(!/^[a-f0-9]{16}$/.test(id)||!/^obj_[A-Za-z][A-Za-z0-9_]{1,39}$/.test(name))throw Error('Invalid model package identity');
 const r=await fetch('/v2/model-create/archive?'+new URLSearchParams({id}),{credentials:'same-origin'});
 if(!r.ok){let message='Model ZIP export failed';try{message=(await r.json()).error||message}catch{}throw Error(message)}
 const blob=await r.blob(),url=URL.createObjectURL(blob),a=el('a');a.href=url;a.download=name+'-model-review.zip';a.click();setTimeout(()=>URL.revokeObjectURL(url),10000)
};
window.openModelCreate=async function(){
 const generation=version,w=el('div','wrap');$('content').append(w);
 title(w,'New static O3D creator','Import triangulated right-handed Y-up OBJ geometry into a fresh native O3D v22. Provide one render mesh, three artist-authored LODs or automatically generate conservative lower-detail meshes. Choose a single existing texture or explicitly map OBJ material names to existing textures or new PNGs (opaque, explicit binary-alpha cutout or legacy blended alpha). Optional collision. No existing model or registry is modified.');
 const fields=el('div','fields'),status=el('div','note','Loading native texture filenames...'),name=inp('New obj_ filename','obj_studio_01'),search=inp('Filter native model textures','aaaa.dds'),texture=select([]),lodMode=select([['1','One render LOD'],['3','Three artist-supplied LODs'],['auto','Generate lower-detail LODs']],'1'),collision=select([['none','No separate collision'],['box','Generated bounding-box collision'],['obj','Import collision OBJ']],'none');
 name.maxLength=44;
 for(const [n,label] of [[name,'New model filename'],[search,'Model texture search'],[texture,'Native model texture'],[lodMode,'New model LOD count'],[collision,'New model collision mode']])n.setAttribute('aria-label',label);
 const ff=(label,n)=>put(el('div','field'),el('label','',label),n),files=[];
 for(const label of ['LOD 0 OBJ','LOD 1 OBJ','LOD 2 OBJ','Collision OBJ']){const f=el('input');f.type='file';f.accept='.obj';f.setAttribute('aria-label',label);files.push(f)}
 const f0=ff('LOD 0 - high',files[0]),f1=ff('LOD 1 - medium',files[1]),f2=ff('LOD 2 - low',files[2]),fc=ff('Collision OBJ (triangles; UVs optional)',files[3]);
 put(fields,ff('Model filename (without .o3d)',name),ff('Find texture',search),ff('Existing native texture (first 150 matches)',texture),ff('Native render LODs',lodMode),f0,f1,f2,ff('Collision geometry',collision),fc);
 const materialMode=select([['single','Single existing texture'],['mapped','Map OBJ material names']],'single'),materialPanel=el('div','card'),materialRows=el('div','meta'),readMaterials=btn('Read OBJ material names',()=>scanMaterials(),'primary'),singleFields=[search.closest('.field'),texture.closest('.field')];
 materialMode.setAttribute('aria-label','New model material mode');
 fields.insertBefore(ff('Material workflow',materialMode),singleFields[0]);
 materialPanel.append(el('h3','','Explicit material assignments'),el('p','','Read the usemtl names from the selected OBJ input(s). Map each to a native texture filename or import an opaque, binary-alpha cutout or explicitly blended PNG (power-of-two dimensions, 4-1024 pixels; 512 KiB each). At most four new PNGs per package. External MTL files are never opened.'),readMaterials,materialRows);
 fields.append(materialPanel);
 const autoFields=el('div','fields'),medium=inp('',65,'number'),low=inp('',35,'number'),error=inp('',10,'number');
 for(const [n,label,min,max,step] of [[medium,'Medium LOD retained percent',6,95,1],[low,'Low LOD retained percent',5,94,1],[error,'LOD displacement percent',.5,25,.5]]){n.setAttribute('aria-label',label);n.min=min;n.max=max;n.step=step}
 put(autoFields,ff('Medium LOD target (% of LOD 0 triangles)',medium),ff('Low LOD target (% of LOD 0 triangles)',low),ff('Max vertex displacement (% of model diagonal)',error));fields.append(autoFields);
 const previewBtn=btn('Validate new native model',()=>preview(),'primary'),saveBtn=btn('Save new model package',()=>save(),'primary'),download=btn('Download saved model ZIP',()=>exportPackage()),savedBox=el('div'),details=el('div','meta'),result=el('div','card');
 const canvas=el('canvas','mesh-canvas'),viewLod=select([]),overlay=el('input'),yaw=inp('',35,'range'),pitch=inp('',25,'range'),zoom=inp('',1,'range');
 canvas.width=760;canvas.height=430;canvas.style.width='100%';canvas.style.height='auto';canvas.style.display='none';canvas.setAttribute('aria-label','New O3D geometry preview');
 overlay.type='checkbox';overlay.checked=true;yaw.min=-180;yaw.max=180;yaw.step=1;pitch.min=-85;pitch.max=85;pitch.step=1;zoom.min=.2;zoom.max=4;zoom.step=.1;
 for(const [n,label] of [[viewLod,'Preview model LOD'],[overlay,'Show collision outline'],[yaw,'New model preview yaw'],[pitch,'New model preview pitch'],[zoom,'New model preview zoom']])n.setAttribute('aria-label',label);
 const camera=el('div','toolbar');put(camera,viewLod,put(el('label','scene-toggle'),overlay,el('span','','Collision outline')),el('small','','Yaw'),yaw,el('small','','Pitch'),pitch,el('small','','Zoom'),zoom);
 result.append(camera,canvas,details);
 w.append(el('p','','Each render OBJ needs triangle faces and UVs for every corner. Separate position/UV/normal indices are supported; absent normals become flat face normals. External MTL paths are never opened. Use one existing texture or map up to 16 material names. No rig, animation or arbitrary existing-model replacement. Automatic LODs preserve protected vertices, check local topology and UV orientation, and report unmet targets. Maximum 1 MiB per OBJ and 2 MiB combined.'),fields,put(el('div','toolbar'),previewBtn,saveBtn,download),status,savedBox,result);
 let catalog=[],doc=null,review=null,saved=null,geometry=[],coll=null,busy=false,serial=0,mappings=[];
 const alive=()=>generation===version&&w.isConnected;
 function mark(){
  for(const n of [name,search,texture,lodMode,collision,...files,medium,low,error])n.disabled=busy||!catalog.length;
  autoFields.style.display=lodMode.value==='auto'?'':'none';
  const multi=materialMode.value==='mapped';
  for(const f of singleFields)f.style.display=multi?'none':'';
  materialPanel.style.display=multi?'':'none';materialMode.disabled=busy||!catalog.length;
  readMaterials.disabled=busy||!catalog.length||!files[0].files?.length||lodMode.value==='3'&&(!files[1].files?.length||!files[2].files?.length);
  for(const row of mappings){const fresh=row.source.value==='new';for(const n of [row.source,row.search,row.texture,row.filename,row.file,row.mipmaps,row.alphaMode,row.blendAmount])n.disabled=busy;row.blendField.style.display=fresh&&row.alphaMode.value==='blend'?'':'none';row.oldFields.style.display=fresh?'none':'';row.newFields.style.display=fresh?'':'none'}
  f1.style.display=f2.style.display=lodMode.value==='3'?'':'none';fc.style.display=collision.value==='obj'?'':'none';
  previewBtn.disabled=busy||!catalog.length||(multi?!mappings.length:!texture.value)||!files[0].files?.length||lodMode.value==='3'&&(!files[1].files?.length||!files[2].files?.length)||collision.value==='obj'&&!files[3].files?.length;
  saveBtn.disabled=busy||!review||!!saved;download.disabled=busy||!saved;for(const n of [viewLod,overlay,yaw,pitch,zoom])n.disabled=!doc||busy;
  overlay.disabled=!doc||busy||!coll
 }
 function invalidate(){
  serial++;doc=review=saved=null;geometry=[];coll=null;canvas.style.display='none';canvas.dataset.ready='false';details.replaceChildren();savedBox.replaceChildren();dirty=true;status.textContent='Validate the current model inputs before saving.';mark()
 }
 function filter(){
  const old=texture.value,q=search.value.trim().toLowerCase(),found=catalog.filter(n=>n.toLowerCase().includes(q));texture.replaceChildren(...found.slice(0,150).map(n=>option(n,n)));if(found.slice(0,150).includes(old))texture.value=old
 }
 search.oninput=()=>{filter();invalidate()};for(const n of [name,texture,collision,files[3],medium,low,error])n.onchange=invalidate;for(const n of [name,medium,low,error])n.oninput=invalidate;
 function resetMappings(){mappings=[];materialRows.replaceChildren();invalidate()}
 lodMode.onchange=materialMode.onchange=resetMappings;for(const f of files.slice(0,3))f.onchange=resetMappings;
 async function scanMaterials(){
  if(busy)return;invalidate();const seq=serial;busy=true;mark();
  try{
   const texts=await Promise.all(files.slice(0,lodMode.value==='3'?3:1).map(fileText));if(!alive()||serial!==seq)return;
   const labels=new Set();
   for(const text of texts)for(const line of text.split(/\r?\n/)){const m=line.split('#')[0].trim().match(/^usemtl\s+(.+)$/);if(m)labels.add(m[1].trim().split(/\s+/).join(' '))}
   if(!labels.size||labels.size>16||Array.from(labels).some(n=>!(/^[A-Za-z0-9_ .()-]{1,80}$/).test(n)))throw Error('OBJ needs 1-16 valid explicit usemtl names. Every render face must be mapped.');
   mappings=[];materialRows.replaceChildren();
   for(const label of labels){
    const source=select([['existing','Existing texture'],['new','Import PNG']],'existing'),find=inp('Search texture filenames','aaaa.dds'),tex=select([]),filename=inp('tex_unique_name.dds',''),file=el('input'),mipmaps=el('input'),alphaMode=select([['opaque','Opaque'],['cutout','Alpha-tested cutout (binary alpha)'],['blend','Legacy blended alpha (review only)']],'opaque'),blendAmount=inp('',254,'number');blendAmount.min=1;blendAmount.max=254;blendAmount.step=1;file.type='file';file.accept='.png';mipmaps.type='checkbox';mipmaps.checked=false;
    for(const [n,t] of [[source,'Material source '+label],[find,'Material texture search '+label],[tex,'Material texture '+label],[filename,'New texture filename '+label],[file,'New PNG '+label],[mipmaps,'Generate DDS mip chain '+label],[alphaMode,'Material alpha mode '+label],[blendAmount,'Blend amount '+label]])n.setAttribute('aria-label',t);
    const oldFields=put(el('div','fields'),ff('Find texture',find),ff('Native texture',tex)),newFields=put(el('div','fields'),ff('New DDS filename (tex_... .dds)',filename),ff('PNG',file),ff('Alpha mode (review only)',alphaMode),put(el('label','scene-toggle'),mipmaps,el('span','','Generate full DDS mip chain (review only)')));
    const blendField=ff('Legacy blend amount (1-254; 254 nearly full texture alpha)',blendAmount);newFields.append(blendField);const row={name:label,source,search:find,texture:tex,filename,file,mipmaps,alphaMode,blendAmount,blendField,oldFields,newFields};mappings.push(row);
    const filterRow=()=>{const old=tex.value,found=catalog.filter(n=>n.toLowerCase().includes(find.value.toLowerCase().trim())).slice(0,150);tex.replaceChildren(...found.map(n=>option(n,n)));if(found.includes(old))tex.value=old;};
    filterRow();find.oninput=()=>{filterRow();invalidate()};for(const n of [source,tex,filename,file,mipmaps,alphaMode,blendAmount])n.onchange=invalidate;filename.oninput=blendAmount.oninput=invalidate;
    materialRows.append(put(el('div','card'),el('h3','',label),ff('Texture source',source),oldFields,newFields))
   }
   status.textContent=labels.size+' OBJ material names ready for explicit mapping.'
  }catch(e){if(alive()){mappings=[];materialRows.replaceChildren();err(status,e)}}finally{busy=false;if(alive())mark()}
 }
 async function materialRequest(){
  const rows=[];
  for(const row of mappings){
   if(row.source.value==='existing'){if(!row.texture.value)throw Error('Select an existing texture for '+row.name);rows.push({name:row.name,texture:row.texture.value,png:''})}
   else{
    const f=row.file.files?.[0],name=row.filename.value.trim();if(!f||!f.name.toLowerCase().endsWith('.png')||f.size<=0||f.size>512*1024)throw Error('Choose a PNG up to 512 KiB for '+row.name);
    if(!/^tex_[A-Za-z][A-Za-z0-9_]{1,39}\.dds$/.test(name))throw Error('Choose a new tex_ filename ending in .dds for '+row.name);
    const a=new Uint8Array(await f.arrayBuffer());let text='';for(let i=0;i<a.length;i+=8192)text+=String.fromCharCode(...a.subarray(i,i+8192));
    rows.push({name:row.name,texture:name,png:btoa(text),...(row.mipmaps.checked?{mipmaps:true}:{}),...(row.alphaMode.value==='cutout'?{alpha_mode:'cutout'}:row.alphaMode.value==='blend'?{alpha_mode:'blend',blend_amount:Number(row.blendAmount.value)}:{})})
   }
  }
  return rows
 }
 function bytes(s,T){const b=atob(s),a=new Uint8Array(b.length);for(let i=0;i<a.length;i++)a[i]=b.charCodeAt(i);return new T(a.buffer)}
 function wire(d){return {v:bytes(d.positions,Float32Array),i:bytes(d.indices,Uint16Array),materials:d.materials||null}}
 function draw(){
  if(!doc||!geometry.length)return;
  const c=canvas.getContext('2d'),[x,y,z,X,Y,Z]=doc.bounds,center=[(x+X)/2,(y+Y)/2,(z+Z)/2],extent=Math.max(X-x,Y-y,Z-z,.0001),a=Number(yaw.value)*Math.PI/180,b=Number(pitch.value)*Math.PI/180,ca=Math.cos(a),sa=Math.sin(a),cb=Math.cos(b),sb=Math.sin(b),factor=canvas.height*.66/extent*Number(zoom.value);
  const project=(x,y,z)=>{x-=center[0];y-=center[1];z-=center[2];const d=-x*sa+z*ca;return [canvas.width/2+(x*ca+z*sa)*factor,canvas.height/2-(y*cb-d*sb)*factor]};
  c.fillStyle='#10151e';c.fillRect(0,0,canvas.width,canvas.height);let count=0;
  function paint(g,color){if(!g)return;c.lineWidth=1;let last=null;c.beginPath();for(let i=0;i+2<g.i.length;i+=3){const chosen=g.materials?'hsl('+((g.materials[i/3]*137.508+190)%360)+' 70% 70%)':color;if(chosen!==last){if(last!==null)c.stroke();c.beginPath();c.strokeStyle=chosen;last=chosen}const points=[g.i[i],g.i[i+1],g.i[i+2]].map(j=>project(g.v[j*3],g.v[j*3+1],g.v[j*3+2]));c.moveTo(...points[0]);c.lineTo(...points[1]);c.lineTo(...points[2]);c.closePath();count++}c.stroke()}
  paint(geometry[Number(viewLod.value)]||geometry[0],'#9ed7ed');if(overlay.checked&&coll)paint(coll,'#e5bc6e');
  canvas.dataset.ready='true';canvas.dataset.lod=viewLod.value;canvas.dataset.drawnTriangles=String(count)
 }
 for(const n of [viewLod,overlay])n.onchange=draw;for(const n of [yaw,pitch,zoom])n.oninput=draw;
 async function fileText(n){
  const f=n.files?.[0];if(!f||!f.name.toLowerCase().endsWith('.obj')||f.size<=0||f.size>1024*1024)throw Error('Choose a triangulated OBJ up to 1 MiB for '+n.getAttribute('aria-label'));
  return f.text()
 }
 async function preview(){
  if(busy)return;invalidate();const seq=serial;busy=true;mark();status.textContent='Generating and checking native indexed geometry...';
  try{
   const n=lodMode.value==='3'?3:1,lods=await Promise.all(files.slice(0,n).map(fileText)),collision_obj=collision.value==='obj'?await fileText(files[3]):'';
   const req={name:name.value.trim(),texture:texture.value,lods,collision_mode:collision.value,collision_obj};
   if(materialMode.value==='mapped'){req.texture='';req.materials=await materialRequest()}
   if(lodMode.value==='auto'){
    const m=Number(medium.value),l=Number(low.value),e=Number(error.value);
    if([medium,low,error].some(n=>!n.value.trim())||!Number.isInteger(m)||!Number.isInteger(l)||l<5||m>95||l>=m||!Number.isFinite(e)||e<.5||e>25)throw Error('Choose low 5% to medium-1%, medium at most 95%, and a displacement limit of 0.5-25%.');
    req.lod_generation={medium_percent:m,low_percent:l,max_error_percent:e}
   }
   if(new TextEncoder().encode(lods.join('')+collision_obj).length>2*1024*1024)throw Error('Combined OBJ inputs exceed 2 MiB');
   const d=await api('/v2/model-create/preview',req);if(!alive()||serial!==seq)return;
   doc=d;review={request:req,plan_sha256:d.plan_sha256};geometry=d.wireframes.map(wire);coll=d.collision_wireframe?wire(d.collision_wireframe):null;
   viewLod.replaceChildren(...d.lods.map((l,i)=>option(String(i),l.name)));viewLod.value='0';canvas.style.display='block';draw();
   details.replaceChildren(el('h3','','Verified new static O3D v22'),el('p','',d.lods.length+' render LODs | '+(d.materials?d.model_file_count:d.files.length)+' matching native files | '+(d.collision?d.collision.triangles+' collision triangles':'No collision mesh')),el('p','',(d.materials?d.materials.length+' explicit material mappings':'Texture: '+d.texture)+' | Proposed symbol: '+d.symbol_proposal+' (numeric registration ID not assigned)'),el('p','',d.note),el('small','mono','Plan SHA-256: '+d.plan_sha256));
   const table=el('table','data-table');table.append(put(el('tr'),el('th','','Record'),el('th','','Original vertices'),el('th','','Indexed vertices'),el('th','','Triangles')));
   for(const r of [...d.lods,...(d.collision?[d.collision]:[])])table.append(put(el('tr'),el('td','',r.name),el('td','',String(r.original_vertices)),el('td','',String(r.indexed_vertices)),el('td','',String(r.triangles))));details.append(table);
   if(d.materials){
    const t=el('table','data-table');t.append(put(el('tr'),el('th','','Material (wireframe color)'),el('th','','Texture'),el('th','','Dependency / creation')));
    for(const row of d.materials){const chip=el('span','',row.name);chip.style.color='hsl('+((row.index*137.508+190)%360)+' 70% 70%)';t.append(put(el('tr'),put(el('td'),chip),el('td','mono',row.texture),el('td','',row.source==='new PNG'?'New DDS variants: '+row.quality_variants.map(v=>v.width+'x'+v.height+(v.mip_levels?' ('+v.mip_levels+' mip levels)':'')).join(', ')+(row.alpha_mode==='cutout'?' | Alpha-tested cutout (176); wireframe only':row.alpha_mode==='blend'?' | Legacy blended alpha (amount '+row.native_amount+'); wireframe only':''):'Existing; '+(row.missing_quality_variants.length?'missing '+row.missing_quality_variants.join(', '):'all quality variants pinned'))))}
    details.append(el('h3','','Verified material assignments'),el('p','',d.new_texture_files+' new DDS quality variant files | '+d.files.length+' total package files'),t);
    for(const row of d.materials.filter(r=>r.alpha_mode==='cutout')){
     const coverage=row.quality_variants.map(v=>v.alpha_coverage.map((m,i)=>'L'+i+' '+m.visible_pixels+'/'+m.total_pixels).join(', ')).join(' | ');
     details.append(el('p','note',row.name+': alpha-test coverage (visible/total pixels, high/mid/low) '+coverage+'. Zero visible pixels at lower mips can occur; native filtering and rendering require acceptance.'));
    }
    if(d.blend_review){
     details.append(el('h3','','Legacy blended material review'),el('p','note',d.blend_review.warning),el('p','','One blended material mapped last; native depth ordering not verified.'));
     for(const row of d.materials.filter(r=>r.alpha_mode==='blend')){
      const stats=row.quality_variants.map(v=>v.blend_coverage.map((m,i)=>'L'+i+' zero '+m.zero_pixels+' / partial '+m.partial_pixels+' / full '+m.full_pixels).join(', ')).join(' | ');
      details.append(el('p','',row.name+': stored alpha pixel counts (high/mid/low) '+stats));
     }
    }
    for(const lod of d.lods)details.append(el('p','',lod.name+' material blocks: '+lod.materials.map(b=>b.name+' '+b.triangles+' triangles').join(' | ')));
   }
   if(d.lod_generation){
    const g=d.lod_generation,p=g.protection,report=el('div','meta'),t=el('table','data-table');
    report.append(el('h3','','Automatic LOD reduction'),el('p','',p.total_protected_vertices+' protected indexed vertices; '+p.boundary_vertices+' boundary, '+p.split_uv_or_normal_vertices+' split UV/normal, '+p.crease_vertices+' crease (categories overlap).'),el('small','','Maximum allowed source vertex displacement: '+Number(g.vertex_displacement_limit.toFixed(6))+' model units. LOD0 and collision unchanged.'));
    t.append(put(el('tr'),el('th','','LOD'),el('th','','Target triangles'),el('th','','Actual triangles'),el('th','','Retained %'),el('th','','Result')));
    for(const l of g.levels)t.append(put(el('tr'),el('td','',String(l.lod)),el('td','',String(l.target_triangles)),el('td','',String(l.actual_triangles)),el('td','',String(l.retained_percent)+'%'),el('td',l.target_met?'':'error',l.target_met?'Target reached':'Target not reached: '+l.stop_reason)));
    report.append(t,el('p','','Endpoint collapse retains the original attributes of surviving vertices; UV distortion, global surface error, self-intersection and in-game transitions require review.'));
    details.append(report)
   }
   const list=el('ol');for(const line of d.registration_checklist)list.append(el('li','',line));details.append(el('h3','','Native review requirements'),list);status.textContent=d.name+' | Validated native bytes; review only'
  }catch(e){if(alive()&&serial===seq){review=null;err(status,e)}}finally{busy=false;if(alive())mark()}
 }
 async function save(){
  if(!review||busy||saved)return;busy=true;mark();
  try{const d=await api('/v2/model-create/draft',review);if(!alive())return;saved={id:d.id,name:d.validation.name};dirty=false;status.textContent='New model package '+d.id+' saved. Existing resources remain unchanged.';savedBox.append(btn('Open saved model in Drafts & review',()=>navigate('drafts')));mountRegistrationReview(saved);toast('Native model review package saved')}
  catch(e){if(alive())err(status,e)}finally{busy=false;if(alive())mark()}
 }
 function mountRegistrationReview(source){
  const panel=el('div','card'),info=el('div','meta');
  const prepare=btn('Preview static registration review',async()=>{
   prepare.disabled=true;info.replaceChildren(el('p','','Checking pinned registry mirrors and the saved model package...'));
   try{
    const d=await api('/v2/model-create/registration-review',{id:source.id});
    if(!alive()||saved!==source||!panel.isConnected)return;
    info.replaceChildren(el('h3','','Registry-only candidate ID '+d.candidate_object_id+' (not reserved)'),
     el('p','','Current maximum ID '+d.previous_max_object_id+' | '+d.existing_records+' -> '+d.candidate_records+' static registry records | '+d.registry_files.length+' matching candidate mirrors'),
     el('p','note','defineObj.h unchanged. Other pending registrations and world/script references must be rechecked before approval. No registration has been applied.'),
     el('pre','diff',d.diff),el('small','mono','Review SHA-256: '+d.review_sha256));
    const checklist=el('ol');for(const line of d.checklist)checklist.append(el('li','',line));info.append(checklist);
    const download=btn('Download registration review ZIP',async()=>{
     download.disabled=true;
     try{
      const r=await fetch('/v2/model-create/registration-archive',{method:'POST',headers:{'Content-Type':'application/json'},credentials:'same-origin',body:JSON.stringify({id:source.id,review_sha256:d.review_sha256})});
      if(!r.ok){let message='Registration ZIP export failed';try{message=(await r.json()).error||message}catch{}throw Error(message)}
      const blob=await r.blob();if(!alive()||saved!==source||!panel.isConnected)return;
      const url=URL.createObjectURL(blob),a=el('a');a.href=url;a.download=source.name+'-registration-review.zip';a.click();setTimeout(()=>URL.revokeObjectURL(url),10000);toast('Registration review ZIP exported; nothing installed')
     }catch(e){if(alive()&&saved===source){info.replaceChildren(el('div','note error',e.message+'; preview again.'))}}
     finally{download.disabled=false}
    },'primary');info.append(download)
   }catch(e){if(alive()&&saved===source)err(info,e)}
   finally{prepare.disabled=false}
  },'primary');
  panel.append(el('h3','','Static resource registration preparation'),el('p','','Optional separate review for the pinned Original V5 registry. Review the next candidate ID and exact mdlObj mirrors; no direct Apply, no header edits and no engine launch.'),prepare,info);
  savedBox.append(panel)
 }
 async function exportPackage(){if(!saved||busy)return;busy=true;mark();try{await window.downloadNewModel(saved.id,saved.name);toast('Verified native model ZIP exported')}catch(e){toast(e.message)}finally{busy=false;if(alive())mark()}}
 try{catalog=await api('/v2/model-create/textures');if(!alive())return;filter();status.textContent='Choose an unused name, texture and OBJ input files.';mark()}catch(e){if(alive())err(status,e)}
};
