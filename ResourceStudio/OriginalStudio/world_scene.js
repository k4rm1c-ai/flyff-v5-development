/* Source-backed native landscape preview. No external renderer dependencies. */
window.openWorldScene=async function(){
 const generation=version,w=el('div','wrap');$('content').append(w);title(w,'3D world scene','Inspect native terrain, texture layers, water, scenery meshes and world records. Place registered static scenery, move, duplicate or delete placements within a landscape tile, sample terrain elevation, transform selected groups and prepare coordinated cross-tile moves.');
 const toolbar=el('div','toolbar'),world=select([]),tile=select([]),search=inp('Find scenery, NPC or spawn'),save=btn('Save landscape object draft',saveDraft,'primary');save.disabled=true;search.classList.add('grow');
 const status=el('div','note','Loading worlds...'),split=el('div','scene-layout'),left=el('div','pane'),right=el('div','pane'),stage=el('div','scene-stage'),inspector=el('div','meta scenery-inspector'),list=el('div','list'),tilemap=el('canvas','scene-tilemap');tilemap.width=240;tilemap.height=160;tilemap.setAttribute('aria-label','World landscape tile selector');
 const prevX=btn('X -',()=>neighbor(-1,0)),nextX=btn('X +',()=>neighbor(1,0)),prevZ=btn('Z -',()=>neighbor(0,-1)),nextZ=btn('Z +',()=>neighbor(0,1)),top=btn('Top view',()=>{yaw=0;pitch=Math.PI/2;draw()}),orbit=btn('Orbit view',()=>{yaw=.6;pitch=.8;draw()}),reset=btn('Reset camera',()=>{yaw=.6;pitch=.8;zoom=1;panX=panY=0;draw()});
 const flags={objects:true,markers:true,water:true,npcs:true,spawns:true};const viewbar=el('div','toolbar');put(viewbar,prevX,nextX,prevZ,nextZ,top,orbit,reset);
 for(const [key,label] of [['objects','Scenery meshes'],['markers','Scenery markers'],['water','Water'],['npcs','NPCs / controls'],['spawns','Spawns']]){const lab=el('label','scene-toggle'),input=el('input');input.type='checkbox';input.checked=flags[key];input.onchange=()=>{flags[key]=input.checked;draw()};put(lab,input,el('span','',label));viewbar.append(lab)}
 put(toolbar,world,tile,search,btn('Undo scenery operation',()=>{if(transferBusy||!structures.size)return;const id=[...structures.keys()].pop();structures.delete(id);mark();if(typeof id==='string'){selected=null;inspector.replaceChildren(el('p','','Placement removed from draft.'));listRows();draw()}else inspect('s'+id)}),save);put(left,el('div','pane-head','Native landscape scene'),stage,viewbar);put(right,el('div','pane-head','Tile map'),tilemap,el('div','pane-head','Properties'),inspector,el('div','pane-head','Scene records'),list);put(split,left,right);w.append(toolbar,status,split,el('p','','Drag to orbit. Shift-drag to pan. Scroll to zoom. Click a marker or list entry to inspect it. Tile coordinates are local; global coordinates are shown in the inspector. NPC and spawn markers are read-only here; use their dedicated editors.'));
 let doc=null,worldDoc=null,previousWorld='',previousTile='',token=0,catalog=null,placeSerial=0,placeBusy=false,group=new Set(),groupPast=[],groupFuture=[],transferBusy=false,transferReview=null,yaw=.6,pitch=.8,zoom=1,panX=0,panY=0,selected=null,edits=new Map(),structures=new Map(),draw=()=>{},dispose=()=>{},tilesByCoord=new Map();
 const alive=()=>generation===version&&w.isConnected;
 const current=o=>({...o,...edits.get(o.id)});
 const assetPanel=el('details','card'),assetFilter=inp('Search registered static meshes'),assetPick=select([]),assetInfo=el('small',''),px=inp('Local X',256,'number'),py=inp('Local Y',100,'number'),pz=inp('Local Z',256,'number'),pa=inp('Angle',0,'number'),ps=inp('Uniform scale',1,'number');
 assetPick.setAttribute('aria-label','Scenery asset');assetFilter.setAttribute('aria-label','Filter scenery assets');for(const [node,label] of [[px,'Placement X'],[py,'Placement Y'],[pz,'Placement Z'],[pa,'Placement angle'],[ps,'Placement scale']]){node.setAttribute('aria-label',label);node.step='.001'}
 const placeBtn=btn('Queue static placement',()=>queuePlacement(),'primary'),snapBtn=btn('Sample terrain height',()=>{try{py.value=ground(Number(px.value),Number(pz.value)).toFixed(3)}catch(e){toast(e.message)}});
 function ff(label,node){return put(el('div','field'),el('label','',label),node)}
 assetPanel.append(el('summary','','Place registered static scenery'),el('p','','Select an available Original static model. New placements use exact native records, verified model dependencies and a marker preview. Sampled terrain height does not include existing object collision geometry.'),assetFilter,assetPick,assetInfo,put(el('div','fields'),ff('Local X',px),ff('Local Y',py),ff('Local Z',pz),ff('Angle',pa),ff('Uniform scale',ps)),put(el('div','toolbar'),snapBtn,placeBtn));
 right.insertBefore(assetPanel,inspector);
 const groupPanel=el('details','card'),groupInfo=el('p','','Select existing static scenery with Ctrl-click or Cmd-click.'),
  gx=inp('Delta X',0,'number'),gy=inp('Delta Y',0,'number'),gz=inp('Delta Z',0,'number'),ga=inp('Delta angle',0,'number'),gs=inp('Scale multiplier',1,'number'),
  dest=select([]),tx=inp('Destination X',256,'number'),tz=inp('Destination Z',256,'number'),snap=el('input'),transferInfo=el('div','meta');
 const groupApply=btn('Transform selected group',()=>transformGroup(false)),groupSnap=btn('Snap selected to terrain',()=>transformGroup(true)),
  groupUndo=btn('Undo group transform',()=>groupHistory(false)),groupRedo=btn('Redo group transform',()=>groupHistory(true)),
  groupSelect=btn('Select matching static scenery',()=>selectMatching()),groupClear=btn('Clear group selection',()=>{group.clear();invalidateTransfer();listRows();draw();refreshGroup()}),
  transferPreview=btn('Preview cross-tile move',()=>reviewTransfer()),transferSave=btn('Save coordinated transfer draft',()=>saveTransfer(),'primary'),transferClear=btn('Clear transfer preview',()=>{invalidateTransfer();refreshGroup()});
 for(const [node,label] of [[gx,'Group delta X'],[gy,'Group delta Y'],[gz,'Group delta Z'],[ga,'Group delta angle'],[gs,'Group scale multiplier'],[dest,'Transfer destination tile'],[tx,'Transfer anchor X'],[tz,'Transfer anchor Z']]){node.setAttribute('aria-label',label);if(node.tagName==='INPUT')node.step='.001'}
 snap.type='checkbox';snap.setAttribute('aria-label','Snap transfer to destination terrain');
 groupPanel.append(el('summary','','Multi-object and cross-tile editing'),groupInfo,put(el('div','toolbar'),groupSelect,groupClear),
  put(el('div','fields'),ff('Delta X',gx),ff('Delta Y',gy),ff('Delta Z',gz),ff('Yaw delta',ga),ff('Scale multiplier',gs)),
  put(el('div','toolbar'),groupApply,groupSnap,groupUndo,groupRedo),
  el('h3','','Move selected scenery to another tile'),
  el('small','','Uses the lowest selected original record ID as the anchor. Relative X/Z spacing, native identities, rotation and scale are preserved. Save as a separate review-only four-file bundle; no direct live Apply.'),
  ff('Destination tile',dest),put(el('div','fields'),ff('Anchor local X',tx),ff('Anchor local Z',tz)),
  put(el('label','scene-toggle'),snap,el('span','','Snap each object to destination terrain')),put(el('div','toolbar'),transferPreview,transferSave,transferClear),transferInfo);
 right.insertBefore(groupPanel,inspector);
 const selectionIds=()=>[...group].sort((a,b)=>a-b).filter(i=>doc?.objects[i]?.type===0&&doc.objects[i].structural_editable&&!structures.has(i));
 const stateCopy=()=>new Map([...edits].map(([i,v])=>[i,JSON.parse(JSON.stringify(v))]));
 const sig=m=>JSON.stringify([...m].sort((a,b)=>a[0]-b[0]));
 function invalidateTransfer(){transferReview=null;transferInfo.replaceChildren();dirty=!!(edits.size||structures.size)}
 function resetGroup(){group.clear();groupPast=[];groupFuture=[];invalidateTransfer();refreshGroup()}
 function refreshDest(){if(!doc||!worldDoc)return;const old=dest.value,options=worldDoc.tiles.filter(id=>id!==doc.id);dest.replaceChildren(...options.map(id=>option(id,id.split('/').pop())));
  if(options.includes(old))dest.value=old;else dest.value=tilesByCoord.get((doc.tile_x+1)+','+doc.tile_z)||options[0]||'';
 }
 function refreshGroup(){
  refreshCatalog();const ids=selectionIds(),ready=!!doc&&tile.value===doc.id&&worldDoc?.id===world.value&&!placeBusy&&!transferBusy;
  groupInfo.textContent=ids.length+' selected static objects'+(ids.length?' | anchor record '+ids[0]:' | Ctrl/Cmd-click scene records or markers to select')+'. Group edits change each object’s own transform.';
  groupApply.disabled=groupSnap.disabled=!ready||!ids.length;
  groupSelect.disabled=!ready;groupClear.disabled=transferBusy||!group.size;
  groupUndo.disabled=!ready||!groupPast.length||sig(edits)!==sig(groupPast.at(-1).after);
  groupRedo.disabled=!ready||!groupFuture.length||sig(edits)!==sig(groupFuture.at(-1).before);
  transferPreview.disabled=!ready||!ids.length||!dest.value||!!(edits.size||structures.size);
  transferSave.disabled=!ready||!transferReview;transferClear.disabled=transferBusy||!transferReview;
  for(const n of [dest,tx,tz,snap])n.disabled=transferBusy;
 }
 function choose(key,extend=false){
  if(!doc||doc.id!==tile.value||worldDoc?.id!==world.value||transferBusy||placeBusy)return;
  const o=rows().find(r=>r.key===key);if(!o)return;
  if(!extend)group.clear();
  if(o.category==='scenery'&&!o.pendingCopy&&!o.pendingPlacement&&o.structural_editable&&!structures.has(o.id)){
   if(extend&&group.has(o.id))group.delete(o.id);else if(group.size<50)group.add(o.id);else toast('Select at most 50 static objects');
  }
  invalidateTransfer();inspect(key);refreshGroup()
 }
 function selectMatching(){
  if(!doc||transferBusy)return;
  const found=staticRows().filter(o=>matches(o)&&!o.pendingCopy&&!o.pendingPlacement&&o.structural_editable&&!structures.has(o.id));
  if(!found.length||found.length>50){toast('Filter to one to 50 original static records first');return}
  group=new Set(found.map(o=>o.id));invalidateTransfer();inspect(found[0].key);refreshGroup()
 }
 function numeric(node){if(node.value===''||!Number.isFinite(Number(node.value)))throw Error('Enter a finite '+node.getAttribute('aria-label'));return Number(node.value)}
 function setTransform(next,id,fields){const prior=doc.objects[id],p={...(next.get(id)||{})};for(const [k,v] of Object.entries(fields)){if(JSON.stringify(v)===JSON.stringify(prior[k]))delete p[k];else p[k]=v}if(Object.keys(p).length)next.set(id,p);else next.delete(id)}
 function transformGroup(terrainSnap){
  if(!doc||transferBusy||placeBusy)return;
  try{
   const ids=selectionIds();if(!ids.length)throw Error('Select original static objects');
   const [dx,dy,dz,da,scale]=terrainSnap?[0,0,0,0,1]:[gx,gy,gz,ga,gs].map(numeric);
   if(scale<=0)throw Error('Scale multiplier must be positive');
   const before=stateCopy(),next=stateCopy();
   for(const id of ids){
    const o=current(doc.objects[id]),x=o.x+dx,z=o.z+dz,y=terrainSnap?ground(x,z):o.y+dy,angle=da===0?o.angle:((o.angle+da)%360+360)%360,sc=o.scale.map(v=>v*scale);
    if(![x,y,z,angle,...sc].every(Number.isFinite)||x<0||Math.fround(x/4)*4>=512||z<0||Math.fround(z/4)*4>=512||y< -999||y>999||angle< -360||angle>360||sc.some(v=>v<.01||v>100))throw Error('Group transform would put record '+id+' outside supported tile or transform bounds');
    setTransform(next,id,terrainSnap?{y}:{x,y,z,angle,scale:sc})
   }
   if(next.size>200)throw Error('Save existing edits before exceeding 200 changed records');
   if(sig(before)===sig(next)){toast('No group transform changes');return}
   groupPast.push({before,after:new Map([...next].map(([i,v])=>[i,JSON.parse(JSON.stringify(v))]))});if(groupPast.length>50)groupPast.shift();groupFuture=[];edits=next;mark();inspect('s'+ids[0]);refreshGroup()
  }catch(e){toast(e.message)}
 }
 function groupHistory(forward){
  const src=forward?groupFuture:groupPast,dst=forward?groupPast:groupFuture,h=src.at(-1);
  if(!h||sig(edits)!==sig(forward?h.before:h.after)){toast('Group history changed; undo the latest local edit first');return}
  src.pop();dst.push(h);edits=new Map([...(forward?h.after:h.before)].map(([i,v])=>[i,JSON.parse(JSON.stringify(v))]));mark();if(selected)inspect(selected);else draw();refreshGroup()
 }
 for(const n of [dest,tx,tz,snap])n.onchange=()=>{invalidateTransfer();refreshGroup()};
 async function reviewTransfer(){
  if(transferBusy||placeBusy||!doc||!worldDoc||doc.id!==tile.value||worldDoc.id!==world.value||edits.size||structures.size)return;
  try{
   const ids=selectionIds();if(!ids.length)throw Error('Select static scenery first');
   const x=numeric(tx),z=numeric(tz),requestBase={world:worldDoc.id,source:doc.id,destination:dest.value},pin=doc.sha256;
   if(x<0||x>=512||z<0||z>=512)throw Error('Anchor X and Z must be inside destination tile');
   invalidateTransfer();transferBusy=true;refreshGroup();transferInfo.append(el('p','','Checking exact source and destination records...'));
   const b=await api('/v2/scenery-transfer?'+new URLSearchParams(requestBase));if(!alive())return;
   if(b.fingerprint.source_sha256!==pin)throw Error('Source tile changed; reload scene');
   const req={...requestBase,fingerprint:b.fingerprint,ids,x,z,snap:snap.checked};
   const q=await api('/v2/scenery-transfer/preview',req);if(!alive())return;if(doc?.id!==req.source||edits.size||structures.size||JSON.stringify(selectionIds())!==JSON.stringify(ids))throw Error('Scene selection changed; preview again');
   transferReview={req,result:q};dirty=true;
   transferInfo.replaceChildren(el('h3','','Verified cross-tile transfer'),el('p','',q.moved_objects+' objects | source '+q.source_before+' → '+q.source_after+' | destination '+q.destination_before+' → '+q.destination_after),el('small','',q.note));
   const t=el('table','data-table');t.append(put(el('tr'),el('th','','Record'),el('th','','Source world X/Y/Z'),el('th','','Destination world X/Y/Z')));
   for(const m of q.moves)t.append(put(el('tr'),el('td','',String(m.record_id)),el('td','',m.before_world.map(n=>n.toFixed(3)).join(', ')),el('td','',m.after_world.map(n=>n.toFixed(3)).join(', '))));transferInfo.append(t)
  }catch(e){transferInfo.replaceChildren(el('p','error',e.message));toast(e.message)}finally{transferBusy=false;if(alive())refreshGroup()}
 }
 async function saveTransfer(){
  if(!transferReview||transferBusy||edits.size||structures.size)return;
  const req=transferReview.req;transferBusy=true;refreshGroup();
  try{const j=await api('/v2/scenery-transfer/draft',req);if(!alive())return;transferReview=null;dirty=false;toast('Four-file coordinated transfer draft '+j.id+' saved');navigate('drafts')}catch(e){toast(e.message)}finally{transferBusy=false;if(alive())refreshGroup()}
 }
 refreshGroup();
 function refreshCatalog(){const q=assetFilter.value.trim().toLowerCase(),old=assetPick.value;const rows=(catalog?.rows||[]).filter(x=>(x.name+' '+x.object_id).toLowerCase().includes(q));assetPick.replaceChildren(...rows.map(x=>option(String(x.object_id),x.name+' (#'+x.object_id+')')));if(rows.some(x=>String(x.object_id)===old))assetPick.value=old;assetInfo.textContent=rows.length+' matching registered static meshes';placeBtn.disabled=!doc||!rows.length||placeBusy||transferBusy;snapBtn.disabled=!doc}
 assetFilter.oninput=refreshCatalog;
 function ground(x,z){if(!doc||!Number.isFinite(x)||!Number.isFinite(z)||x<0||x>=512||z<0||z>=512)throw Error('Use local X and Z inside 0?512');const h=decode(doc.heights,Float32Array),a=x/4,b=z/4,i=Math.floor(a),j=Math.floor(b),dx=a-i,dz=b-j;return h[j*129+i]*(1-dx)*(1-dz)+h[j*129+i+1]*dx*(1-dz)+h[(j+1)*129+i]*(1-dx)*dz+h[(j+1)*129+i+1]*dx*dz}
 async function queuePlacement(){
  if(!doc||doc.id!==tile.value||worldDoc?.id!==world.value||!catalog||placeBusy||transferBusy||structures.size>=50||!assetPick.value)return;const activeTile=doc.id,assetId=Number(assetPick.value);
  try{if([px,py,pz,pa,ps].some(n=>n.value===''))throw Error('Enter the complete placement transform');const [x,y,z,angle,scale]=[px,py,pz,pa,ps].map(n=>Number(n.value));if(![x,y,z,angle,scale].every(Number.isFinite)||x<0||x>=512||z<0||z>=512||y< -999||y>999||angle< -360||angle>360||scale<.01||scale>100)throw Error('Invalid transform; keep X/Z inside the tile, Y within ?999, angle within ?360 and positive scale 0.01?100');
   placeBusy=true;refreshCatalog();const asset=await api('/v2/scenery-asset?'+new URLSearchParams({object_id:String(assetId)}));
   if(!alive()||doc?.id!==activeTile)return;if(asset.catalog_sha256!==catalog.catalog_sha256)throw Error('Model catalog changed; reload the world scene');
   const k='place:'+ ++placeSerial,op={operation:'place',object_id:asset.object_id,catalog_sha256:asset.catalog_sha256,model_sha256:asset.model_sha256,fields:{x,y,z,angle,scale:[scale,scale,scale]}};
   structures.set(k,op);group.clear();search.value='';mark();inspect(k);toast('Registered static placement queued. Native resources unchanged.')
  }catch(e){toast(e.message)}finally{placeBusy=false;if(alive())refreshCatalog()}
 }
 api('/v2/scenery-catalog').then(r=>{if(alive()){catalog=r;refreshCatalog()}}).catch(e=>{if(alive())assetInfo.textContent=e.message});

 const staticRows=()=>[...doc.objects.filter(o=>structures.get(o.id)?.operation!=='delete').map(o=>({...current(o),category:'scenery',key:'s'+o.id})),...Array.from(structures.values()).filter(e=>e.operation==='duplicate').map(e=>({...current(doc.objects[e.id]),...e.fields,category:'scenery',key:'dup'+e.id,pendingCopy:true})),...Array.from(structures.entries()).filter(([k,e])=>e.operation==='place').map(([k,e])=>({id:k,key:k,object_id:e.object_id,name:catalog?.rows.find(a=>a.object_id===e.object_id)?.name||String(e.object_id),...e.fields,category:'scenery',editable:true,structural_editable:true,pendingPlacement:true,mesh_status:'Marker only (new placement)'}))];
 const rows=()=>[...staticRows(),...doc.dynamic.map(o=>({...o,category:'NPC / control',key:'n'+o.id})),...doc.spawns.map(o=>({...o,category:'Spawn',key:'r'+o.id}))];
 const matches=o=>(o.name+' '+o.object_id+' '+o.category).toLowerCase().includes(search.value.toLowerCase());
 function mark(){invalidateTransfer();dirty=edits.size+structures.size>0;save.disabled=!dirty||transferBusy;refreshCatalog();refreshGroup();if(doc)status.textContent=doc.object_count.toLocaleString()+' static placements | '+doc.rendered_instances+' native meshes | '+doc.dynamic.length+' NPC/control records | '+doc.spawns.length+' spawn regions | '+edits.size+' edited records | '+structures.size+' structural operations'+(doc.missing_textures.length?' | '+doc.missing_textures.length+' missing texture layers':'')}
 function mapDraw(){const ctx=tilemap.getContext('2d'),W=tilemap.width,H=tilemap.height;if(!worldDoc)return;const cols=worldDoc.width/512,rr=worldDoc.height/512,scale=Math.min((W-14)/cols,(H-14)/rr),ox=(W-cols*scale)/2,oy=(H-rr*scale)/2;ctx.fillStyle='#191919';ctx.fillRect(0,0,W,H);ctx.fillStyle='#5c6662';for(const [k,val] of tilesByCoord){const [x,z]=k.split(',').map(Number);ctx.fillStyle=val===tile.value?'#10a37f':'#4a5651';ctx.fillRect(ox+x*scale,oy+z*scale,Math.max(1,scale-.6),Math.max(1,scale-.6))}tilemap.onclick=e=>{const b=tilemap.getBoundingClientRect(),x=Math.floor(((e.clientX-b.left)*W/b.width-ox)/scale),z=Math.floor(((e.clientY-b.top)*H/b.height-oy)/scale),id=tilesByCoord.get(x+','+z);if(id&&id!==tile.value){tile.value=id;loadTile()}}}
 function neighbor(dx,dz){if(!doc)return;const id=tilesByCoord.get((doc.tile_x+dx)+','+(doc.tile_z+dz));if(id){tile.value=id;loadTile()}}
 function listRows(){list.replaceChildren();if(!doc)return;const found=rows().filter(matches);const head=el('small','scene-list-count',found.length+' matching records'+(found.length>400?' (showing first 400; search for others)':''));list.append(head);
  for(const o of found.slice(0,400)){const b=btn('',e=>choose(o.key,e.ctrlKey||e.metaKey),'file-row'+(selected===o.key||(!o.pendingCopy&&!o.pendingPlacement&&o.category==='scenery'&&group.has(o.id))?' selected':''));b.dataset.sceneryKey=o.key;b.dataset.groupSelected=String(!o.pendingCopy&&!o.pendingPlacement&&o.category==='scenery'&&group.has(o.id));put(b,el('strong','',o.name||o.object_id),el('small','',o.category+' | '+o.object_id+(o.mesh_status?' | '+o.mesh_status:'')));list.append(b)}}
 function inspect(key){selected=key;const o=rows().find(x=>x.key===key);if(!o)return;inspector.replaceChildren(el('h3','',o.name||'Object '+o.object_id),el('small','mono',o.category+' | ID '+o.object_id+' | record '+o.id),el('p','','World X '+(doc.origin[0]+o.x).toFixed(3)+' / Z '+(doc.origin[1]+o.z).toFixed(3)));
  if(o.category!=='scenery'||!o.editable){inspector.append(el('div','note','Read-only marker in this view. NPC and spawn edits use the existing dedicated editors.'));listRows();draw();return}
  const old=doc.objects[o.id],fields=el('div','fields');function set(k,val){if(transferBusy)return;if(o.pendingCopy||o.pendingPlacement){structures.get(o.id).fields[k]=val;mark();draw();return}const p=edits.get(o.id)||{};if(JSON.stringify(val)===JSON.stringify(old[k]))delete p[k];else p[k]=val;if(Object.keys(p).length)edits.set(o.id,p);else edits.delete(o.id);mark();draw()}
  function numberField(label,val,fn){const b=el('div','field'),i=inp('',val,'number');i.step='.001';i.onchange=()=>{if(i.value!==''&&Number.isFinite(Number(i.value)))fn(Number(i.value));else i.value=val};put(b,el('label','',label),i);fields.append(b)}
  for(const k of ['x','y','z','angle'])numberField('Local '+k.toUpperCase(),o[k],v=>set(k,v));const sc=[...o.scale];for(let i=0;i<3;i++)numberField('Scale '+['X','Y','Z'][i],sc[i],v=>{sc[i]=v;set('scale',sc.slice())});
  const actions=el('div','toolbar');
  actions.append(btn('Snap to terrain height',()=>{try{set('y',ground(o.x,o.z));inspect(key)}catch(e){toast(e.message)}}));
  if(o.pendingPlacement)actions.append(btn('Remove pending placement',()=>{if(transferBusy)return;structures.delete(o.id);selected=null;mark();inspector.replaceChildren(el('p','','Placement removed from draft.'));listRows();draw()}));
  else if(o.pendingCopy)actions.append(btn('Remove pending copy',()=>{if(transferBusy)return;structures.delete(o.id);mark();inspect('s'+o.id)}));
  else{
   const duplicate=btn('Duplicate scenery',()=>{if(transferBusy)return;if(structures.has(o.id)){toast('This object already has a structural edit');return}const x=o.x<508?o.x+4:o.x-4;structures.set(o.id,{id:o.id,operation:'duplicate',fields:{x}});mark();inspect('dup'+o.id)});
   const remove=btn('Delete scenery',()=>{if(transferBusy)return;if(edits.has(o.id)){toast('Reset this object transform before deleting it');return}if(structures.has(o.id)){toast('Undo this object structural edit first');return}structures.set(o.id,{id:o.id,operation:'delete'});selected=null;mark();inspector.replaceChildren(el('p','','Scenery removed in draft. Undo restores it.'));listRows();draw()});
   duplicate.disabled=remove.disabled=!o.structural_editable||structures.has(o.id)||structures.size>=50;put(actions,duplicate,remove);if(!o.structural_editable)actions.append(el('small','','Special native flags require source review.'));
  }
  inspector.append(fields,actions,el('small','','Draft-only static scenery edits. NPC/control, terrain, water and effect records remain unchanged.'));listRows();draw()
 }
 function decode(s,Type){const t=atob(s),b=new Uint8Array(t.length);for(let i=0;i<t.length;i++)b[i]=t.charCodeAt(i);return new Type(b.buffer)}
 function prepare(){
  dispose();stage.replaceChildren();const canvas=el('canvas','scene-3d'),overlay=el('canvas','scene-overlay');canvas.width=overlay.width=1000;canvas.height=overlay.height=720;canvas.setAttribute('aria-label','Native three-dimensional landscape preview');stage.append(canvas,overlay);
  const gl=canvas.getContext('webgl2',{antialias:true,alpha:false});if(!gl){stage.append(el('div','note','WebGL2 is unavailable. Use the existing 2D terrain and placement editors.'));draw=()=>{};return}
  const compile=(type,source)=>{const sh=gl.createShader(type);gl.shaderSource(sh,source);gl.compileShader(sh);if(!gl.getShaderParameter(sh,gl.COMPILE_STATUS))throw Error(gl.getShaderInfoLog(sh));return sh};
  const program=gl.createProgram();const vs=compile(gl.VERTEX_SHADER,'#version 300 es\nprecision highp float;layout(location=0) in vec3 pos;layout(location=1) in vec2 uv0;uniform vec3 offset;uniform vec3 objScale;uniform float objAngle;uniform vec3 center;uniform vec2 angles;uniform vec2 pan;uniform float zoomScale;uniform float aspect;out vec3 p;out vec2 uv;void main(){vec3 v=pos*objScale;float c=cos(objAngle),s=sin(objAngle);v=vec3(v.x*c+v.z*s,v.y,-v.x*s+v.z*c)+offset-center;c=cos(angles.x);s=sin(angles.x);v=vec3(v.x*c+v.z*s,v.y,-v.x*s+v.z*c);c=cos(angles.y);s=sin(angles.y);v=vec3(v.x,v.y*c-v.z*s,v.y*s+v.z*c);p=v;uv=uv0;gl_Position=vec4(v.x*zoomScale/aspect+pan.x,v.y*zoomScale+pan.y,-v.z/8192.,1.);}');
  const fs=compile(gl.FRAGMENT_SHADER,'#version 300 es\nprecision highp float;in vec3 p;in vec2 uv;uniform vec4 color;uniform bool textured;uniform bool lit;uniform sampler2D image;out vec4 outColor;void main(){vec4 t=textured?texture(image,uv):vec4(1.);if(t.a<.08)discard;vec3 n=normalize(cross(dFdx(p),dFdy(p)));float l=lit?.55+.45*abs(dot(n,normalize(vec3(.3,.6,1.)))):1.;outColor=vec4(t.rgb*color.rgb*l,color.a*t.a);}');
  gl.attachShader(program,vs);gl.attachShader(program,fs);gl.linkProgram(program);if(!gl.getProgramParameter(program,gl.LINK_STATUS))throw Error(gl.getProgramInfoLog(program));gl.useProgram(program);
  const u=n=>gl.getUniformLocation(program,n),texs=new Map(),heights=decode(doc.heights,Float32Array),sorted=[...heights].sort((a,b)=>a-b),center=[256,sorted[Math.floor(sorted.length/2)],256];
  function mesh(v,idx,blocks){const vao=gl.createVertexArray();gl.bindVertexArray(vao);const vb=gl.createBuffer();gl.bindBuffer(gl.ARRAY_BUFFER,vb);gl.bufferData(gl.ARRAY_BUFFER,v,gl.STATIC_DRAW);gl.enableVertexAttribArray(0);gl.vertexAttribPointer(0,3,gl.FLOAT,false,20,0);gl.enableVertexAttribArray(1);gl.vertexAttribPointer(1,2,gl.FLOAT,false,20,12);const ib=gl.createBuffer();gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER,ib);gl.bufferData(gl.ELEMENT_ARRAY_BUFFER,idx,gl.STATIC_DRAW);return{vao,vb,ib,count:idx.length,blocks}}
  const tv=new Float32Array(129*129*5),ti=new Uint16Array(128*128*6);for(let z=0;z<129;z++)for(let x=0;x<129;x++){const i=z*129+x;tv.set([x*4,heights[i],z*4,x/128,z/128],i*5)}
  for(let z=0,k=0;z<128;z++)for(let x=0;x<128;x++){const a=z*129+x,b=a+1,c=a+129,d=c+1;ti.set([a,c,b,b,c,d],k);k+=6}
  const terrain=mesh(tv,ti,[]),models=new Map();for(const [key,parts] of Object.entries(doc.meshes))models.set(key,parts.map(p=>mesh(decode(p.vertices,Float32Array),decode(p.indices,Uint16Array),p.blocks)));
  let water=null;if(doc.water.length){const v=new Float32Array(doc.water.length*4*5),i=new Uint16Array(doc.water.length*6);doc.water.forEach((p,n)=>{v.set([p.x,p.height,p.z,0,0,p.x+32,p.height,p.z,1,0,p.x,p.height,p.z+32,0,1,p.x+32,p.height,p.z+32,1,1],n*20);const k=n*4;i.set([k,k+2,k+1,k+1,k+2,k+3],n*6)});water=mesh(v,i,[])}
  function texture(key,src){if(texs.has(key))return texs.get(key).ready?texs.get(key).tex:null;const entry={tex:gl.createTexture(),ready:false};texs.set(key,entry);const im=new Image();im.onload=()=>{if(!alive()||!canvas.isConnected)return;gl.bindTexture(gl.TEXTURE_2D,entry.tex);gl.texImage2D(gl.TEXTURE_2D,0,gl.RGBA,gl.RGBA,gl.UNSIGNED_BYTE,im);gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MIN_FILTER,gl.LINEAR);gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MAG_FILTER,gl.LINEAR);gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_WRAP_S,gl.REPEAT);gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_WRAP_T,gl.REPEAT);entry.ready=true;draw()};im.src=src;return null}
  function transform(offset,scale,angle){gl.uniform3fv(u('offset'),offset);gl.uniform3fv(u('objScale'),scale);gl.uniform1f(u('objAngle'),angle)}
  function drawPart(m,start,count,color,tex,lit){gl.bindVertexArray(m.vao);gl.uniform4fv(u('color'),color);gl.uniform1i(u('textured'),tex?1:0);gl.uniform1i(u('lit'),lit?1:0);if(tex){gl.activeTexture(gl.TEXTURE0);gl.bindTexture(gl.TEXTURE_2D,tex);gl.uniform1i(u('image'),0)}gl.drawElements(gl.TRIANGLES,count,gl.UNSIGNED_SHORT,start*2)}
  const points=[];const ctx=overlay.getContext('2d'),W=overlay.width,H=overlay.height;
  function project(o){const dx=o.x-center[0],dy=o.y-center[1],dz=o.z-center[2],cy=Math.cos(yaw),sy=Math.sin(yaw),cp=Math.cos(pitch),sp=Math.sin(pitch),x=dx*cy+dz*sy,z=-dx*sy+dz*cy,k=1.65/512*zoom*H/2;return[W/2+x*k+panX*W/2,H/2-(dy*cp-z*sp)*k-panY*H/2]}
  draw=()=>{if(!alive()||!canvas.isConnected)return;gl.viewport(0,0,canvas.width,canvas.height);gl.clearColor(.10,.10,.10,1);gl.clear(gl.COLOR_BUFFER_BIT|gl.DEPTH_BUFFER_BIT);gl.enable(gl.DEPTH_TEST);gl.disable(gl.BLEND);gl.uniform3fv(u('center'),center);gl.uniform2f(u('angles'),yaw,pitch);gl.uniform2f(u('pan'),panX,panY);gl.uniform1f(u('zoomScale'),1.65/512*zoom);gl.uniform1f(u('aspect'),W/H);transform([0,0,0],[1,1,1],0);
   drawPart(terrain,0,terrain.count,[1,1,1,1],texture('@terrain',doc.texture),false);
   if(flags.objects)for(const o of staticRows()){if(o.mesh_status!=='Native mesh')continue;transform([o.x,o.y,o.z],o.scale,-o.angle*Math.PI/180);for(const part of models.get(o.model)||[])for(const b of part.blocks){const tx=b.texture?texture(b.texture,'/v2/model/texture?'+new URLSearchParams({name:b.texture})):null;const color=b.diffuse.slice(0,3).map(x=>Math.max(.12,Math.min(1,x)));drawPart(part,b.start,b.triangles*3,[...color,1],tx,true)}}
   if(flags.water&&water){transform([0,0,0],[1,1,1],0);gl.enable(gl.BLEND);gl.blendFunc(gl.SRC_ALPHA,gl.ONE_MINUS_SRC_ALPHA);gl.depthMask(false);drawPart(water,0,water.count,[.19,.46,.63,.57],null,false);gl.depthMask(true);gl.disable(gl.BLEND)}
   ctx.clearRect(0,0,W,H);points.length=0;for(const o of rows()){if(!matches(o))continue;if(o.category==='scenery'&&!flags.markers&&o.key!==selected&&!group.has(o.id)||o.category==='NPC / control'&&!flags.npcs||o.category==='Spawn'&&!flags.spawns)continue;const p=project(o);if(!p.every(Number.isFinite)||p[0]<0||p[0]>W||p[1]<0||p[1]>H)continue;points.push({p,key:o.key});ctx.fillStyle=o.key===selected||o.category==='scenery'&&group.has(o.id)?'#fff':o.category==='scenery'?'#eac16a':o.category==='Spawn'?'#fc9b9b':'#69e4be';ctx.globalAlpha=o.key===selected||o.category==='scenery'&&group.has(o.id)?1:.75;ctx.beginPath();ctx.arc(...p,o.key===selected||o.category==='scenery'&&group.has(o.id)?6:o.category==='scenery'?2.2:4,0,Math.PI*2);ctx.fill();if(o.key===selected){ctx.font='13px Segoe UI';ctx.fillText(o.name,p[0]+8,p[1]-6)}}ctx.globalAlpha=1;canvas.dataset.rendered='true';canvas.dataset.meshInstances=String(doc.rendered_instances)};
  let drag=null;
  canvas.onpointerdown=e=>{if(e.button!==0)return;drag={x:e.clientX,y:e.clientY,ox:e.clientX,oy:e.clientY,pan:e.shiftKey};canvas.setPointerCapture(e.pointerId)};
  canvas.onpointermove=e=>{if(!drag)return;const dx=e.clientX-drag.x,dy=e.clientY-drag.y;if(drag.pan){const rect=canvas.getBoundingClientRect();panX+=2*dx/rect.width;panY-=2*dy/rect.height}else{yaw+=dx*.01;pitch=Math.max(.15,Math.min(Math.PI/2,pitch+dy*.008))}drag.x=e.clientX;drag.y=e.clientY;draw()};
  canvas.onpointerup=e=>{if(!drag)return;const click=Math.hypot(e.clientX-drag.ox,e.clientY-drag.oy)<5;drag=null;if(click){const rect=canvas.getBoundingClientRect(),x=(e.clientX-rect.left)*W/rect.width,y=(e.clientY-rect.top)*H/rect.height;let best=null,d=15;for(const m of points){const n=Math.hypot(m.p[0]-x,m.p[1]-y);if(n<d){d=n;best=m}}if(best)choose(best.key,e.ctrlKey||e.metaKey)}};
  canvas.onpointercancel=()=>drag=null;canvas.onwheel=e=>{e.preventDefault();zoom=Math.max(.3,Math.min(12,zoom*Math.exp(-e.deltaY*.001)));draw()};
  dispose=()=>{try{gl.getExtension('WEBGL_lose_context')?.loseContext()}catch{}};
  canvas.dataset.renderer='WebGL2';draw()
 }
 async function loadTile(force=false){if(placeBusy||transferBusy){tile.value=previousTile;return}if(!force&&!confirmLeave()){tile.value=previousTile;return}dirty=false;edits.clear();structures.clear();selected=null;resetGroup();const seq=++token;status.textContent='Reading native landscape, texture layers and scenery...';save.disabled=true;inspector.replaceChildren(el('p','','Select a native object.'));list.replaceChildren();
  try{const x=await api('/v2/world-scene?'+new URLSearchParams({id:tile.value}));if(!alive()||seq!==token)return;doc=x;previousTile=tile.value;refreshDest();mapDraw();listRows();yaw=.6;pitch=.8;zoom=1;panX=panY=0;mark();prepare()}catch(e){if(alive()&&seq===token){err(status,e);stage.replaceChildren();doc=null}}}
 async function loadWorld(){if(placeBusy||transferBusy){world.value=previousWorld;return}if(!confirmLeave()){world.value=previousWorld;return}dirty=false;edits.clear();structures.clear();selected=null;resetGroup();const seq=++token;try{const j=await api('/v2/world?'+new URLSearchParams({id:world.value}));if(!alive()||seq!==token)return;worldDoc=j;previousWorld=world.value;tilesByCoord=new Map();for(const id of j.tiles){const m=id.match(/(\d{2})-(\d{2})\.lnd$/i);if(m)tilesByCoord.set(Number(m[1])+','+Number(m[2]),id)}tile.replaceChildren(...j.tiles.map(x=>option(x,x.split('/').pop())));const dense=j.tiles.find(x=>x.endsWith('WdMadrigal13-06.lnd'));tile.value=dense||j.tiles[0];await loadTile(true)}catch(e){err(status,e)}}
 async function saveDraft(){if(!doc||transferBusy||(!edits.size&&!structures.size))return;try{const j=await api('/v2/landscape-objects/draft',{id:doc.id,sha256:doc.sha256,changes:[...[...edits].map(([id,fields])=>({id,fields})),...structures.values()]});dirty=false;toast('Landscape object draft '+j.id+' saved; originals unchanged');navigate('drafts')}catch(e){toast(e.message)}}
 search.oninput=()=>{listRows();draw()};world.onchange=loadWorld;tile.onchange=()=>loadTile();
 try{const worlds=await api('/v2/worlds');if(!alive())return;world.replaceChildren(...worlds.map(x=>option(x.id,x.name)));world.value=worlds.find(x=>x.name==='WdMadrigal')?.id||worlds[0].id;await loadWorld()}catch(e){err(status,e)}
};
