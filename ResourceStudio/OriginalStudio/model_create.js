/* Static O3D starter packages from artist-authored triangulated OBJ. */
window.downloadNewModel=async function(id,name){
 if(!/^[a-f0-9]{16}$/.test(id)||!/^obj_[A-Za-z][A-Za-z0-9_]{1,39}$/.test(name))throw Error('Invalid model package identity');
 const r=await fetch('/v2/model-create/archive?'+new URLSearchParams({id}),{credentials:'same-origin'});
 if(!r.ok){let message='Model ZIP export failed';try{message=(await r.json()).error||message}catch{}throw Error(message)}
 const blob=await r.blob(),url=URL.createObjectURL(blob),a=el('a');a.href=url;a.download=name+'-model-review.zip';a.click();setTimeout(()=>URL.revokeObjectURL(url),10000)
};
window.openModelCreate=async function(){
 const generation=version,w=el('div','wrap');$('content').append(w);
 title(w,'New static O3D creator','Import triangulated right-handed Y-up OBJ geometry into a fresh native O3D v22. Provide one render mesh, three artist-authored LODs or automatically generate conservative lower-detail meshes. Select one existing native texture and optional collision. No existing model or registry is modified.');
 const fields=el('div','fields'),status=el('div','note','Loading native texture filenames...'),name=inp('New obj_ filename','obj_studio_01'),search=inp('Filter native model textures','aaaa.dds'),texture=select([]),lodMode=select([['1','One render LOD'],['3','Three artist-supplied LODs'],['auto','Generate lower-detail LODs']],'1'),collision=select([['none','No separate collision'],['box','Generated bounding-box collision'],['obj','Import collision OBJ']],'none');
 name.maxLength=44;
 for(const [n,label] of [[name,'New model filename'],[search,'Model texture search'],[texture,'Native model texture'],[lodMode,'New model LOD count'],[collision,'New model collision mode']])n.setAttribute('aria-label',label);
 const ff=(label,n)=>put(el('div','field'),el('label','',label),n),files=[];
 for(const label of ['LOD 0 OBJ','LOD 1 OBJ','LOD 2 OBJ','Collision OBJ']){const f=el('input');f.type='file';f.accept='.obj';f.setAttribute('aria-label',label);files.push(f)}
 const f0=ff('LOD 0 - high',files[0]),f1=ff('LOD 1 - medium',files[1]),f2=ff('LOD 2 - low',files[2]),fc=ff('Collision OBJ (triangles; UVs optional)',files[3]);
 put(fields,ff('Model filename (without .o3d)',name),ff('Find texture',search),ff('Existing native texture (first 150 matches)',texture),ff('Native render LODs',lodMode),f0,f1,f2,ff('Collision geometry',collision),fc);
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
 w.append(el('p','','Each render OBJ needs triangle faces and UVs for every corner. Separate position/UV/normal indices are supported; absent normals become flat face normals. External MTL paths are never opened. Import one material per LOD; no rig, animation or arbitrary existing-model replacement. Automatic LODs preserve protected vertices, check local topology and UV orientation, and report unmet targets. Maximum 1 MiB per OBJ and 2 MiB combined.'),fields,put(el('div','toolbar'),previewBtn,saveBtn,download),status,savedBox,result);
 let catalog=[],doc=null,review=null,saved=null,geometry=[],coll=null,busy=false,serial=0;
 const alive=()=>generation===version&&w.isConnected;
 function mark(){
  for(const n of [name,search,texture,lodMode,collision,...files,medium,low,error])n.disabled=busy||!catalog.length;
  autoFields.style.display=lodMode.value==='auto'?'':'none';
  f1.style.display=f2.style.display=lodMode.value==='3'?'':'none';fc.style.display=collision.value==='obj'?'':'none';
  previewBtn.disabled=busy||!catalog.length||!texture.value||!files[0].files?.length||lodMode.value==='3'&&(!files[1].files?.length||!files[2].files?.length)||collision.value==='obj'&&!files[3].files?.length;
  saveBtn.disabled=busy||!review||!!saved;download.disabled=busy||!saved;for(const n of [viewLod,overlay,yaw,pitch,zoom])n.disabled=!doc||busy;
  overlay.disabled=!doc||busy||!coll
 }
 function invalidate(){
  serial++;doc=review=saved=null;geometry=[];coll=null;canvas.style.display='none';canvas.dataset.ready='false';details.replaceChildren();savedBox.replaceChildren();dirty=true;status.textContent='Validate the current model inputs before saving.';mark()
 }
 function filter(){
  const old=texture.value,q=search.value.trim().toLowerCase(),found=catalog.filter(n=>n.toLowerCase().includes(q));texture.replaceChildren(...found.slice(0,150).map(n=>option(n,n)));if(found.slice(0,150).includes(old))texture.value=old
 }
 search.oninput=()=>{filter();invalidate()};for(const n of [name,texture,lodMode,collision,...files,medium,low,error])n.onchange=invalidate;for(const n of [name,medium,low,error])n.oninput=invalidate;
 function bytes(s,T){const b=atob(s),a=new Uint8Array(b.length);for(let i=0;i<a.length;i++)a[i]=b.charCodeAt(i);return new T(a.buffer)}
 function wire(d){return {v:bytes(d.positions,Float32Array),i:bytes(d.indices,Uint16Array)}}
 function draw(){
  if(!doc||!geometry.length)return;
  const c=canvas.getContext('2d'),[x,y,z,X,Y,Z]=doc.bounds,center=[(x+X)/2,(y+Y)/2,(z+Z)/2],extent=Math.max(X-x,Y-y,Z-z,.0001),a=Number(yaw.value)*Math.PI/180,b=Number(pitch.value)*Math.PI/180,ca=Math.cos(a),sa=Math.sin(a),cb=Math.cos(b),sb=Math.sin(b),factor=canvas.height*.66/extent*Number(zoom.value);
  const project=(x,y,z)=>{x-=center[0];y-=center[1];z-=center[2];const d=-x*sa+z*ca;return [canvas.width/2+(x*ca+z*sa)*factor,canvas.height/2-(y*cb-d*sb)*factor]};
  c.fillStyle='#10151e';c.fillRect(0,0,canvas.width,canvas.height);let count=0;
  function paint(g,color){if(!g)return;c.strokeStyle=color;c.lineWidth=1;c.beginPath();for(let i=0;i+2<g.i.length;i+=3){const points=[g.i[i],g.i[i+1],g.i[i+2]].map(j=>project(g.v[j*3],g.v[j*3+1],g.v[j*3+2]));c.moveTo(...points[0]);c.lineTo(...points[1]);c.lineTo(...points[2]);c.closePath();count++}c.stroke()}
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
   if(lodMode.value==='auto'){
    const m=Number(medium.value),l=Number(low.value),e=Number(error.value);
    if([medium,low,error].some(n=>!n.value.trim())||!Number.isInteger(m)||!Number.isInteger(l)||l<5||m>95||l>=m||!Number.isFinite(e)||e<.5||e>25)throw Error('Choose low 5% to medium-1%, medium at most 95%, and a displacement limit of 0.5-25%.');
    req.lod_generation={medium_percent:m,low_percent:l,max_error_percent:e}
   }
   if(new TextEncoder().encode(lods.join('')+collision_obj).length>2*1024*1024)throw Error('Combined OBJ inputs exceed 2 MiB');
   const d=await api('/v2/model-create/preview',req);if(!alive()||serial!==seq)return;
   doc=d;review={request:req,plan_sha256:d.plan_sha256};geometry=d.wireframes.map(wire);coll=d.collision_wireframe?wire(d.collision_wireframe):null;
   viewLod.replaceChildren(...d.lods.map((l,i)=>option(String(i),l.name)));viewLod.value='0';canvas.style.display='block';draw();
   details.replaceChildren(el('h3','','Verified new static O3D v22'),el('p','',d.lods.length+' render LODs | '+d.files.length+' matching native files | '+(d.collision?d.collision.triangles+' collision triangles':'No collision mesh')),el('p','','Texture: '+d.texture+' | Proposed symbol: '+d.symbol_proposal+' (numeric registration ID not assigned)'),el('p','',d.note),el('small','mono','Plan SHA-256: '+d.plan_sha256));
   const table=el('table','data-table');table.append(put(el('tr'),el('th','','Record'),el('th','','Original vertices'),el('th','','Indexed vertices'),el('th','','Triangles')));
   for(const r of [...d.lods,...(d.collision?[d.collision]:[])])table.append(put(el('tr'),el('td','',r.name),el('td','',String(r.original_vertices)),el('td','',String(r.indexed_vertices)),el('td','',String(r.triangles))));details.append(table);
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
  try{const d=await api('/v2/model-create/draft',review);if(!alive())return;saved={id:d.id,name:d.validation.name};dirty=false;status.textContent='New model package '+d.id+' saved. Existing resources remain unchanged.';savedBox.append(btn('Open saved model in Drafts & review',()=>navigate('drafts')));toast('Native model review package saved')}
  catch(e){if(alive())err(status,e)}finally{busy=false;if(alive())mark()}
 }
 async function exportPackage(){if(!saved||busy)return;busy=true;mark();try{await window.downloadNewModel(saved.id,saved.name);toast('Verified native model ZIP exported')}catch(e){toast(e.message)}finally{busy=false;if(alive())mark()}}
 try{catalog=await api('/v2/model-create/textures');if(!alive())return;filter();status.textContent='Choose an unused name, texture and OBJ input files.';mark()}catch(e){if(alive())err(status,e)}
};
