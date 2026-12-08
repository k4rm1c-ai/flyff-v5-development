/* Native starter-world package authoring; never installs or registers a world. */
window.downloadNewWorld=async function(id,name){
 if(!/^[a-f0-9]{16}$/.test(id)||!(/^(?:Wd|Du)[A-Za-z][A-Za-z0-9_]{1,17}$/).test(name))throw Error('Invalid world package identity');
 const res=await fetch('/v2/world-create/archive?'+new URLSearchParams({id}),{credentials:'same-origin'});
 if(!res.ok){let msg='World package export failed';try{msg=(await res.json()).error||msg}catch{}throw Error(msg)}
 const blob=await res.blob();
 const url=URL.createObjectURL(blob),a=el('a');a.href=url;a.download=name+'-world-review.zip';a.click();setTimeout(()=>URL.revokeObjectURL(url),10000)
};
window.openWorldCreate=async function(){
 const generation=version,w=el('div','wrap');$('content').append(w);
 title(w,'New world & landscape creator','Design an unregistered starter world from Original native terrain records. Create paired landscape, world, region and dynamic-object files in a review package; no live game file, world ID or server configuration is changed.');
 const panel=el('div','card'),fields=el('div','fields'),status=el('div','note','Loading registered terrain textures...');
 const name=inp('New world folder','WdStudio01'),width=inp('',2,'number'),depth=inp('',2,'number'),base=inp('',100,'number'),relief=inp('',20,'number'),texture=select([]),water=el('input'),level=inp('',100,'number'),indoor=el('input'),fly=el('input');
 water.type=indoor.type=fly.type='checkbox';
 const controls=[name,width,depth,base,relief,texture,water,level,indoor,fly];
 for(const [n,label] of [[name,'New world name'],[width,'World width tiles'],[depth,'World depth tiles'],[base,'Base terrain height'],[relief,'Terrain relief amplitude'],[texture,'World base texture'],[water,'Enable world water'],[level,'World water level'],[indoor,'Indoor world'],[fly,'Allow flight']])n.setAttribute('aria-label',label);
 name.maxLength=20;
 for(const [n,min,max] of [[width,1,8],[depth,1,8],[base,1,254],[relief,0,80],[level,0,255]]){n.min=min;n.max=max;n.step=1}
 const ff=(label,node)=>put(el('div','field'),el('label','',label),node);
 const toggle=(node,label)=>put(el('label','scene-toggle'),node,el('span','',label));
 put(fields,ff('World folder (Wd or Du prefix)',name),ff('Width (1-8 tiles)',width),ff('Depth (1-8 tiles)',depth),ff('Base height (1-254)',base),ff('Rolling relief amplitude (0 = flat)',relief),ff('Registered base texture',texture),ff('Water level (0-255)',level));
 panel.append(fields,put(el('div','toolbar'),toggle(water,'Add water below the chosen level'),toggle(indoor,'Indoor'),toggle(fly,'Allow flight')));
 const previewBtn=btn('Preview new world',()=>preview(),'primary'),saveBtn=btn('Save new world package',()=>save(),'primary'),downloadBtn=btn('Download saved world ZIP',()=>download()),actions=el('div','toolbar');
 put(actions,previewBtn,saveBtn,downloadBtn);w.append(panel,actions,status);
 const result=el('div','card'),view=el('div','meta'),map=el('img');map.alt='Generated terrain-only new world preview';map.style.maxWidth='min(100%, 640px)';map.style.imageRendering='pixelated';map.style.display='none';map.setAttribute('aria-label','New world terrain preview');
 result.append(map,view);w.append(result);
 let catalog=null,plan=null,saved=null,busy=false,serial=0;
 const alive=()=>generation===version&&w.isConnected;
 function mark(){for(const n of controls)n.disabled=busy||!catalog;level.disabled=busy||!catalog||!water.checked;fly.disabled=busy||!catalog||indoor.checked;previewBtn.disabled=busy||!catalog;saveBtn.disabled=busy||!plan||!!saved;downloadBtn.disabled=busy||!saved}
 function clear(){serial++;plan=null;saved=null;map.removeAttribute('src');map.style.display='none';map.dataset.ready='false';view.replaceChildren();status.textContent='Preview the current world settings before saving a package.';mark()}
 for(const n of controls)n.onchange=()=>{if(indoor.checked)fly.checked=false;clear()};
 for(const n of [name,width,depth,base,relief,level])n.oninput=clear;
 function int(n,min,max){const v=Number(n.value);if(n.value.trim()===''||!Number.isInteger(v)||v<min||v>max)throw Error(n.getAttribute('aria-label')+' must be an integer from '+min+' to '+max);return v}
 function request(){
  const n=name.value.trim(),x=int(width,1,8),z=int(depth,1,8),h=int(base,1,254),a=int(relief,0,80);
  if(!/^(?:Wd|Du)[A-Za-z][A-Za-z0-9_]{1,17}$/.test(n))throw Error('Choose a new Wd or Du folder name (4-20 ASCII characters)');
  if(h-a<1||h+a>254)throw Error('Base height plus/minus relief must remain inside 1-254');
  const t=catalog.textures.find(t=>t.id===Number(texture.value));if(!t)throw Error('Choose an available registered texture');
  return {name:n,tiles_x:x,tiles_z:z,texture_id:t.id,catalog_sha256:catalog.catalog_sha256,texture_sha256:t.sha256,base_height:h,relief:a,water_level:water.checked?int(level,0,255):null,indoor:indoor.checked,fly:fly.checked}
 }
 function show(d){
  view.replaceChildren(el('h3','','Verified starter-world package'),
   el('p','',d.tile_count+' landscape tiles | '+d.native_file_count+' native files | '+d.shared_seams_verified+' exact shared seams'),
   el('p','','World size: '+d.world_size.join(' × ')+' native units | Height '+d.height_min+'–'+d.height_max+' | '+d.water_patches+' water patches'),
   el('p','','Texture: '+d.texture_name+' | No inherited static objects, dynamic objects or spawn regions.'),
   el('p','','Proposed symbol: '+d.symbol_proposal+' (numeric world ID not assigned)'),
   el('small','mono','Plan SHA-256: '+d.plan_sha256));
  const steps=el('ol');for(const line of d.registration_checklist)steps.append(el('li','',line));view.append(el('h3','','Registration and native acceptance checklist'),steps);
  const fileList=el('details');fileList.append(el('summary','','New native file targets ('+d.files.length+')'));
  const table=el('table','data-table');table.append(put(el('tr'),el('th','','New file (target must be absent)'),el('th','','Bytes')));
  for(const f of d.files)table.append(put(el('tr'),el('td','mono',f.path),el('td','',String(f.bytes))));
  fileList.append(table);view.append(fileList)
 }
 async function preview(){
  if(busy||!catalog)return;
  clear();const seq=serial;busy=true;mark();status.textContent='Generating and validating native starter-world files...';
  try{const req=request(),d=await api('/v2/world-create/preview',req);if(!alive()||serial!==seq)return;
   plan={request:req,plan_sha256:d.plan_sha256};show(d);map.onload=()=>{if(alive()&&serial===seq){map.style.display='block';map.dataset.ready='true'}};map.src='data:image/png;base64,'+d.image;
   status.textContent=d.name+' | '+d.tile_count+' generated tiles | Review only; no world registered'
  }catch(e){if(alive()&&serial===seq){plan=null;err(status,e)}}finally{busy=false;if(alive())mark()}
 }
 async function save(){
  if(!plan||busy||saved)return;const seq=serial;busy=true;mark();status.textContent='Saving the exact reviewed native package...';
  try{const d=await api('/v2/world-create/draft',plan);if(!alive()||serial!==seq)return;
   saved={id:d.id,name:d.validation.name};status.textContent='New world package '+d.id+' saved. Live game resources unchanged.';
   view.append(btn('Open saved world in Drafts & review',()=>navigate('drafts',true)));toast('Unregistered starter-world draft saved')
  }catch(e){if(alive())err(status,e)}finally{busy=false;if(alive())mark()}
 }
 async function download(){
  if(!saved||busy)return;busy=true;mark();try{await window.downloadNewWorld(saved.id,saved.name);toast('Verified review ZIP exported')}catch(e){toast(e.message)}finally{busy=false;if(alive())mark()}
 }
 try{catalog=await api('/v2/terrain-surface/textures');if(!alive())return;texture.replaceChildren(...catalog.textures.map(t=>option(String(t.id),t.id+' · '+t.name)));texture.value=catalog.textures.some(t=>t.id===0)?'0':texture.options[0]?.value||'';clear()}catch(e){if(alive())err(status,e)}
};
