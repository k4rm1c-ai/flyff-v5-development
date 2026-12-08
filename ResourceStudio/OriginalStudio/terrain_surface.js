/* Source-backed terrain surface authoring. All writes are review drafts. */
window.openTerrainSurface=async function(){
 const generation=version,w=el('div','wrap');$('content').append(w);
 title(w,'Terrain surface editor','Paint existing or new registered terrain texture layers, tint native lightmap RGB, and author water patches. Height, collision, region attributes, scenery and effects are preserved.');
 const bar=el('div','toolbar'),world=select([]),tile=select([]),status=el('div','note','Loading terrain catalog...'),previewBtn=btn('Validate and preview',()=>preview()),save=btn('Save paired surface draft',()=>saveDraft(),'primary');
 const undo=btn('Undo surface',()=>history(false)),redo=btn('Redo surface',()=>history(true)),exportMap=btn('Export tile minimap',()=>exportTile());
 world.setAttribute('aria-label','Surface world');tile.setAttribute('aria-label','Surface tile');
 put(bar,world,tile,undo,redo,previewBtn,save,exportMap);w.append(bar,status);
 const split=el('div','world-editor-grid'),left=el('div','pane'),right=el('div','pane'),canvas=el('canvas','world-canvas'),props=el('div','meta'),queue=el('div','list');
 canvas.width=canvas.height=512;canvas.tabIndex=0;canvas.setAttribute('aria-label','Terrain surface paint canvas');
 const legend=el('small','meta','Blue = water · white = cloud · outlined = queued edit. Click the surface to apply the selected brush. Preview is approximate; no game asset is changed.');
 put(left,el('div','pane-head','Native texture composite'),canvas,legend);put(right,el('div','pane-head','Surface tools'),props,el('div','pane-head','Queued operations'),queue);put(split,left,right);w.append(split);
 const mode=select([['blend','Texture opacity brush'],['tint','RGB lightmap tint'],['water','Water / cloud patches']],'blend'),layer=select([]),textures=select([]),radius=inp('Brush radius',4,'number'),strength=inp('Brush strength',100,'number'),opacity=inp('Target alpha',255,'number'),color=inp('RGB tint','#808080','color'),waterType=select([['0','None'],['1','Cloud'],['2','Water']],'2'),height=inp('Water height',96,'number');
 for(const [node,name] of [[mode,'Surface tool'],[layer,'Paint layer'],[textures,'Registered texture'],[radius,'Brush radius'],[strength,'Brush strength'],[opacity,'Target alpha'],[color,'Lightmap tint'],[waterType,'Water patch type'],[height,'Water patch height']])node.setAttribute('aria-label',name);
 radius.min=0;radius.max=12;strength.min=1;strength.max=100;opacity.min=0;opacity.max=255;height.min=0;height.max=255;
 const addLayer=btn('Add texture layer',()=>add()),waterOverlay=el('input');waterOverlay.type='checkbox';waterOverlay.checked=true;waterOverlay.onchange=draw;
 const info=el('div','meta'),brushFields=el('div','fields'),waterFields=el('div','fields'),layerFields=el('div','meta');
 function field(label,node){return put(el('div','field'),el('label','',label),node)}
 put(brushFields,field('Radius (lightmap pixels)',radius),field('Strength (%)',strength),field('Target opacity (0–255)',opacity),field('Lightmap RGB tint',color));
 put(waterFields,field('Patch type',waterType),field('Height (0–255)',height));
 put(layerFields,field('Paint layer',layer),field('Registered texture',textures),addLayer);
 props.append(field('Tool',mode),layerFields,brushFields,waterFields,put(el('label','scene-toggle'),waterOverlay,el('span','','Show water and cloud grid')),info);
 let catalog=null,doc=null,shown=null,ops=[],past=[],future=[],token=0,request=0,busy=false,lastWorld='',lastTile='',bitmap=null,imageToken=0;
 const alive=()=>generation===version&&w.isConnected;
 function setMode(){const water=mode.value==='water';layerFields.classList.toggle('hidden',water);brushFields.classList.toggle('hidden',water);waterFields.classList.toggle('hidden',!water);opacity.disabled=mode.value!=='blend';color.disabled=mode.value!=='tint';draw()}
 mode.onchange=setMode;setMode();
 function layerRows(){if(!doc)return[];return [...doc.layers,...ops.filter(x=>x.operation==='add_layer').map((x,i)=>({index:doc.layers.length+i,texture_id:x.texture_id,name:catalog.textures.find(t=>t.id===x.texture_id)?.name||String(x.texture_id),enabled_patches:0,pending:true}))]}
 function mark(){
  const prior=layer.value,rows=layerRows(),ids=new Set(rows.map(x=>x.texture_id)),oldTex=textures.value;
  layer.replaceChildren(...rows.map(x=>option(String(x.index),x.index+' · '+x.name+(x.pending?' (new)':''))));
  if(rows.some(x=>String(x.index)===prior))layer.value=prior;
  textures.replaceChildren(...(catalog?.textures||[]).filter(t=>!ids.has(t.id)).map(t=>option(String(t.id),t.id+' · '+t.name)));
  if(Array.from(textures.options).some(x=>x.value===oldTex))textures.value=oldTex;
  dirty=!!ops.length;previewBtn.disabled=save.disabled=!doc||busy||!ops.length;undo.disabled=busy||!past.length;redo.disabled=busy||!future.length;addLayer.disabled=!doc||busy||rows.length>=20||!textures.options.length||ops.length>=256;exportMap.disabled=!shown||busy;
  queue.replaceChildren();
  ops.forEach((op,i)=>{
   const label=op.operation==='add_layer'?'Add texture '+op.texture_id:op.operation==='water'?'Patch '+op.x+', '+op.z+' → '+['None','Cloud','Water'][op.type]+' @ '+op.height:op.operation+' layer '+op.layer+' @ '+op.x+', '+op.z+' (r '+op.radius+')';
   queue.append(put(el('div','file-row'),el('strong','',(i+1)+'. '+label)));
  });
  if(!ops.length)queue.append(el('small','meta','No pending surface edits.'));
  if(doc)status.textContent='Landscape '+doc.tile_x+', '+doc.tile_z+' | '+rows.length+' texture layers | '+ops.length+' queued operations'+(shown?.preview_sha256!==doc.sha256?' | Validated preview':'');
 }
 function display(data){shown=data;const seq=++imageToken;bitmap=null;if(!data){draw();return}const im=new Image();im.onload=()=>{if(alive()&&seq===imageToken){bitmap=im;draw()}};im.onerror=()=>{if(seq===imageToken)toast('Terrain image could not be rendered')};im.src=data.texture;draw()}
 function invalidate(){request++;display(doc)}
 function commit(next){if(busy)return;if(next.length>256){toast('Save a draft before adding more than 256 operations');return}past.push(ops);if(past.length>256)past.shift();ops=next;future=[];invalidate();mark()}
 function history(forward){const src=forward?future:past,dest=forward?past:future;if(!src.length||busy)return;dest.push(ops);ops=src.pop();invalidate();mark()}
 function draw(){
  const c=canvas.getContext('2d');c.clearRect(0,0,512,512);c.fillStyle='#202020';c.fillRect(0,0,512,512);if(bitmap)c.drawImage(bitmap,0,0,512,512);
  if(shown&&waterOverlay.checked){for(const p of shown.water){if(p.type===2||p.type===1){c.fillStyle=p.type===2?'#4199ed55':'#ffffff16';c.fillRect(p.x*32,p.z*32,32,32)}}c.strokeStyle='#ffffff32';c.lineWidth=1;for(let n=0;n<=512;n+=32){c.beginPath();c.moveTo(n,0);c.lineTo(n,512);c.stroke();c.beginPath();c.moveTo(0,n);c.lineTo(512,n);c.stroke()}}
  if(doc&&shown?.preview_sha256===doc.sha256){c.strokeStyle='#ffda85';c.lineWidth=1.5;for(const op of ops){if(op.operation==='water')c.strokeRect(op.x*32+1,op.z*32+1,30,30);else if(op.operation!=='add_layer'){c.beginPath();c.arc((op.x+.5)*4,(op.z+.5)*4,Math.max(2,op.radius*4),0,Math.PI*2);c.stroke()}}}
  canvas.dataset.surfaceReady=bitmap?'true':'false';
 }
 function num(node,lo,hi){const n=Number(node.value);if(node.value===''||!Number.isInteger(n)||n<lo||n>hi)throw Error('Use an integer from '+lo+' to '+hi+' for '+node.getAttribute('aria-label'));return n}
 function add(){
  if(!doc||!catalog||busy)return;const t=catalog.textures.find(t=>t.id===Number(textures.value));if(!t)return;
  const index=layerRows().length;commit([...ops,{operation:'add_layer',texture_id:t.id,catalog_sha256:catalog.catalog_sha256,texture_sha256:t.sha256}]);layer.value=String(index);mode.value='blend';setMode();
  info.replaceChildren(el('p','','New layer selected. Paint its opacity on an interior patch above an existing base layer, then validate the preview.'));
 }
 canvas.onclick=e=>{
  if(!doc||busy)return;const r=canvas.getBoundingClientRect(),x=Math.max(0,Math.min(.999999,(e.clientX-r.left)/r.width)),z=Math.max(0,Math.min(.999999,(e.clientY-r.top)/r.height));
  try{
   if(mode.value==='water'){
    const px=Math.floor(x*16),pz=Math.floor(z*16),current=shown.water[pz*16+px];
    const op={operation:'water',x:px,z:pz,height:num(height,0,255),type:Number(waterType.value)};
    commit([...ops,op]);info.replaceChildren(el('p','','Patch '+px+', '+pz+' was '+['None','Cloud','Water','Unknown'][current.type]+' @ '+current.height+'. Queued '+['None','Cloud','Water'][op.type]+' @ '+op.height+'. Check adjacent tiles when editing boundary water.'))
   }else{
    const px=Math.floor(x*128),pz=Math.floor(z*128);if(px===0||px===127||pz===0||pz===127)throw Error('Boundary lightmap pixels are locked; choose an interior position');
    const rgb=color.value.match(/[a-f0-9]{2}/gi)?.map(s=>parseInt(s,16));if(!rgb||rgb.length!==3)throw Error('Choose a valid RGB tint');
    commit([...ops,{operation:mode.value,layer:Number(layer.value),x:px,z:pz,radius:num(radius,0,12),strength:num(strength,1,100),value:mode.value==='blend'?num(opacity,0,255):rgb}])
   }
  }catch(e){toast(e.message)}
 };
 async function loadTile(){
  const seq=++token,rel=tile.value;doc=null;shown=null;ops=[];past=[];future=[];bitmap=null;dirty=false;request++;mark();draw();status.textContent='Reading native landscape surface...';
  try{const d=await api('/v2/terrain-surface?'+new URLSearchParams({id:rel}));if(!alive()||seq!==token)return;doc=d;display(d);mark();info.replaceChildren(el('p','','Blend brushes affect an overlay above an existing base. Tint applies to enabled layers. Boundary pixels and automatic boundary-patch activation are protected.'),el('small','',d.missing_textures.length?'Missing textures: '+d.missing_textures.join(', '):'All existing preview textures resolved.'));lastTile=rel}catch(e){if(alive()&&seq===token)err(status,e)}
 }
 async function loadWorld(){
  const seq=++token;try{const d=await api('/v2/world?'+new URLSearchParams({id:world.value}));if(!alive()||seq!==token)return;tile.replaceChildren(...d.tiles.map(t=>option(t,t.split('/').pop())));tile.value=d.tiles.find(t=>t.endsWith('WdMadrigal13-06.lnd'))||d.tiles[0];lastWorld=world.value;await loadTile()}catch(e){if(alive()&&seq===token)err(status,e)}
 }
 world.onchange=()=>{if(busy||!confirmLeave()){world.value=lastWorld;return}loadWorld()};
 tile.onchange=()=>{if(busy||!confirmLeave()){tile.value=lastTile;return}loadTile()};
 async function preview(){
  if(!doc||busy||!ops.length)return;const seq=++request;busy=true;mark();status.textContent='Validating native surface and rendering preview...';
  try{const d=await api('/v2/terrain-surface/preview',{id:doc.id,sha256:doc.sha256,changes:ops});if(!alive()||seq!==request)return;display(d);info.replaceChildren(el('p','','Validated surface preview: '+d.validation.brush_strokes+' brush strokes, '+d.validation.water_edits+' water edits, '+d.validation.activated_patches+' activated patches.'),el('small','',d.validation.skipped_pixels+' ineligible pixels skipped (base/disabled layer or boundary activation). Height, collision, land attributes and object bytes preserved.'));if(d.missing_textures.length)info.append(el('p','error','Missing preview textures: '+d.missing_textures.join(', ')))}catch(e){toast(e.message);info.replaceChildren(el('p','error',e.message))}finally{busy=false;if(alive())mark()}
 }
 async function saveDraft(){
  if(!doc||busy||!ops.length)return;busy=true;mark();try{const d=await api('/v2/terrain-surface/draft',{id:doc.id,sha256:doc.sha256,changes:ops});if(!alive())return;dirty=false;toast('Paired surface draft '+d.id+' saved');navigate('drafts')}catch(e){toast(e.message)}finally{busy=false;if(alive())mark()}
 }
 function exportTile(){if(!shown||!bitmap)return;const im=el('canvas');im.width=im.height=512;im.getContext('2d').drawImage(bitmap,0,0);const a=el('a');a.href=im.toDataURL('image/png');a.download=doc.id.split('/').pop().replace(/\.lnd$/i,'')+'-surface-preview.png';a.click()}
 try{const [worlds,tex]=await Promise.all([api('/v2/worlds'),api('/v2/terrain-surface/textures')]);if(!alive())return;catalog=tex;world.replaceChildren(...worlds.map(x=>option(x.id,x.name)));world.value=worlds.find(x=>x.name==='WdMadrigal')?.id||worlds[0]?.id;await loadWorld()}catch(e){if(alive())err(status,e)}
};
