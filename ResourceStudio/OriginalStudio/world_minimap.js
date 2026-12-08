/* Read-only whole-world preview; no native game asset replacement. */
window.openWorldMinimap=async function(){
 const generation=version,w=el('div','wrap');$('content').append(w);
 title(w,'World minimap generator','Generate a terrain overview from registered Original landscape tiles, using native texture masks and lightmaps. Export a PNG for planning and review; no native minimap resources are changed.');
 const bar=el('div','toolbar'),world=select([]),resolution=select([['16','16 pixels / tile'],['32','32 pixels / tile'],['64','64 pixels / tile']],'32'),water=el('input'),relief=el('input'),grid=el('input');
 water.type=relief.type=grid.type='checkbox';water.checked=relief.checked=true;
 for(const [n,label] of [[world,'Minimap world'],[resolution,'Minimap resolution'],[water,'Minimap water'],[relief,'Minimap relief'],[grid,'Minimap grid']])n.setAttribute('aria-label',label);
 const generateBtn=btn('Generate world minimap',()=>generate(),'primary'),download=btn('Export world PNG',()=>exportPNG()),status=el('div','note','Select a world and generate its minimap.');
 const toggle=(n,label)=>put(el('label','scene-toggle'),n,el('span','',label));
 put(bar,world,resolution,toggle(water,'Water'),toggle(relief,'Elevation relief'),toggle(grid,'Tile grid'),generateBtn,download);w.append(bar,status);
 const panel=el('div','pane'),holder=el('div','meta'),canvas=el('canvas'),info=el('div','meta'),point=el('p','','Click a generated map to identify tile and approximate world coordinates.');
 canvas.setAttribute('aria-label','Full world minimap');canvas.style.width='100%';canvas.style.height='auto';canvas.style.maxWidth='1200px';canvas.style.display='none';canvas.style.cursor='crosshair';canvas.hidden=true;
 put(holder,canvas,point);put(panel,el('div','pane-head','Top-down terrain overview'),holder,info);w.append(panel);
 let worlds=[],result=null,bitmap=null,busy=false,serial=0;
 const alive=()=>generation===version&&w.isConnected;
 function options(){return {world:world.value,resolution:Number(resolution.value),water:water.checked,relief:relief.checked}}
 function clear(){
  serial++;result=null;bitmap=null;canvas.hidden=true;canvas.style.display='none';canvas.dataset.ready='false';info.replaceChildren();point.textContent='Click a generated map to identify tile and approximate world coordinates.';status.textContent='Generate a map with the current settings.';mark()
 }
 function mark(){for(const n of [world,resolution,water,relief])n.disabled=busy;generateBtn.disabled=busy||!world.value;download.disabled=busy||!result||!bitmap}
 for(const n of [world,resolution,water,relief])n.onchange=clear;
 grid.onchange=draw;
 function draw(){
  if(!result||!bitmap)return;
  canvas.width=result.width;canvas.height=result.height;canvas.hidden=false;canvas.style.display='block';
  const c=canvas.getContext('2d');c.drawImage(bitmap,0,0);
  if(grid.checked){c.strokeStyle='#ffffff38';c.lineWidth=1;
   for(let x=0;x<=result.width;x+=result.resolution){c.beginPath();c.moveTo(x,0);c.lineTo(x,result.height);c.stroke()}
   for(let z=0;z<=result.height;z+=result.resolution){c.beginPath();c.moveTo(0,z);c.lineTo(result.width,z);c.stroke()}
  }
  canvas.dataset.ready='true';mark()
 }
 async function generate(){
  if(busy||!world.value)return;clear();const seq=serial;busy=true;mark();status.textContent='Reading native landscape tiles and generating the map...';
  try{
   const d=await api('/v2/world-minimap',options());if(!alive()||seq!==serial)return;
   result=d;const image=new Image();
   await new Promise((resolve,reject)=>{image.onload=resolve;image.onerror=()=>reject(Error('Minimap PNG decode failed'));image.src='data:image/png;base64,'+d.image});
   if(!alive()||seq!==serial)return;bitmap=image;draw();
   status.textContent=d.name+' | '+d.rendered_tiles+'/'+d.declared_tiles+' landscape tiles | '+d.width+' × '+d.height+' pixels';
   info.replaceChildren(el('p','',d.note),el('p','',d.available_textures_used+' available textures used | '+d.water_patches+' native water patches | '+d.unpainted_pixels+' pixels without a resolved visible texture'));
   if(d.missing_tiles.length)info.append(el('p','error',d.missing_tiles.length+' missing tile(s), shown dark gray: '+d.missing_tiles.slice(0,20).map(x=>x.join(', ')).join('; ')+(d.missing_tiles.length>20?' …':'')));
   if(d.missing_textures.length)info.append(el('p','error','Missing/unreadable textures: '+d.missing_textures.map(t=>t.id+' · '+t.name).join('; ')));
   if(d.legacy_headers.length)info.append(el('p','',d.legacy_headers.length+' legacy tile headers differ from filenames. Preview uses filename coordinates; source bytes are preserved.'));
   info.append(el('small','mono','Source fingerprint: '+d.source_fingerprint),el('small','mono','PNG SHA-256: '+d.image_sha256))
  }catch(e){if(alive()&&seq===serial){result=null;bitmap=null;err(status,e)}}finally{busy=false;if(alive())mark()}
 }
 canvas.onclick=e=>{
  if(!result||!bitmap)return;const r=canvas.getBoundingClientRect(),x=Math.max(0,Math.min(result.width-1,Math.floor((e.clientX-r.left)*result.width/r.width))),z=Math.max(0,Math.min(result.height-1,Math.floor((e.clientY-r.top)*result.height/r.height)));
  const tx=Math.floor(x/result.resolution),tz=Math.floor(z/result.resolution),gx=Math.round((x+.5)*512/result.resolution),gz=Math.round((z+.5)*512/result.resolution),missing=result.missing_tiles.some(t=>t[0]===tx&&t[1]===tz);
  point.textContent='Tile '+tx+', '+tz+' | approximate world X '+gx+', Z '+gz+(missing?' | missing landscape':'')
 };
 function exportPNG(){
  if(!result||!bitmap)return;const a=el('a');a.href='data:image/png;base64,'+result.image;a.download=result.name+'-minimap-preview-'+result.resolution+'.png';a.click()
 }
 try{worlds=await api('/v2/worlds');if(!alive())return;world.replaceChildren(...worlds.map(x=>option(x.id,x.name+' · '+x.tiles+' tiles')));world.value=worlds.find(x=>x.name==='WdMadrigal')?.id||worlds[0]?.id;clear()}catch(e){if(alive())err(status,e)}
};
