window.openWorldEditor=async function(){
 const v=version,w=el('div','wrap');$('content').append(w);
 title(w,'World & terrain','Native spawn regions and terrain height editing. Client/server copies are reviewed together; collisions, textures and world objects remain untouched.');
 const bar=el('div','toolbar'),worldSelect=select([]),tileSelect=select([]),status=el('div','note','Loading worlds...');
 const search=inp('Filter monster name or ID');search.classList.add('grow');
 const mode=select([['spawns','Spawn regions'],['terrain','Terrain tile']],'spawns');
 const save=btn('Save review draft',async()=>saveDraft(),'primary');save.disabled=true;put(bar,worldSelect,mode,tileSelect,search,save);w.append(bar,status);
 const split=el('div','world-editor-grid'),map=el('div','pane'),detail=el('div','pane'),list=el('div','list'),props=el('div','meta'),canvas=el('canvas','world-canvas');canvas.width=760;canvas.height=760;canvas.tabIndex=0;canvas.setAttribute('aria-label','Interactive world map or heightmap');
 put(map,el('div','pane-head','Native coordinate map'),canvas);put(detail,el('div','pane-head','Inspector'),props,list);put(split,map,detail);w.append(split);
 let worlds=[],doc=null,tile=null,selected=null,edits=new Map(),token=0,point=null,changedTerrain=new Map(),brushHistory=[],brushRedo=[];
 const brushBar=el('div','toolbar'),brushMode=select([['inspect','Inspect vertex'],['raise','Raise'],['lower','Lower'],['flatten','Flatten'],['smooth','Smooth']],'inspect');
 const radius=inp('Radius',4,'number'),strength=inp('Strength',1,'number'),flat=inp('Target height',100,'number');radius.min=1;radius.max=12;strength.min=.01;strength.max=100;strength.step='.25';flat.step='.1';radius.style.width='70px';strength.style.width='85px';flat.style.width='90px';
 const undo=btn('Undo terrain',()=>history(false)),redo=btn('Redo terrain',()=>history(true));
 put(brushBar,el('small','','Terrain brush'),brushMode,el('small','','Radius'),radius,el('small','','Strength'),strength,el('small','','Target'),flat,undo,redo);brushBar.classList.add('hidden');w.insertBefore(brushBar,split);
 function history(forward){const src=forward?brushRedo:brushHistory,dest=forward?brushHistory:brushRedo;if(!src.length)return;dest.push(new Map(changedTerrain));changedTerrain=src.pop();mark();draw();if(point)inspectVertex(...point)}
 function setHeights(next){if(next.size>2048){toast('Draft limit is 2,048 vertices; save this draft before another brush pass.');return false}brushHistory.push(new Map(changedTerrain));if(brushHistory.length>50)brushHistory.shift();brushRedo=[];changedTerrain=next;mark();draw();return true}
 function brush(x,z){const r=Math.max(1,Math.min(12,Math.round(Number(radius.value)||1))),s=Math.max(.01,Math.min(100,Number(strength.value)||1)),target=Number(flat.value),next=new Map(changedTerrain);
  const height=(a,b)=>changedTerrain.get(a+','+b)??tile.heights[b*129+a];let count=0;
  for(let zz=Math.max(1,z-r);zz<=Math.min(127,z+r);zz++)for(let xx=Math.max(1,x-r);xx<=Math.min(127,x+r);xx++){const dist=Math.hypot(xx-x,zz-z);if(dist>r)continue;const h=height(xx,zz),weight=Math.max(0,1-dist/(r+.1));let value=h;
   if(brushMode.value==='raise')value=h+s*weight;else if(brushMode.value==='lower')value=h-s*weight;else if(brushMode.value==='flatten'&&Number.isFinite(target))value=h+(target-h)*Math.min(1,s/10)*weight;else if(brushMode.value==='smooth'){const average=(height(xx-1,zz)+height(xx+1,zz)+height(xx,zz-1)+height(xx,zz+1))/4;value=h+(average-h)*Math.min(1,s/10)*weight}
   const i=zz*129+xx;value=Math.max(tile.flags[i]?0:-999,Math.min(998.9,value));value=Math.round(value*10000)/10000;const k=xx+','+zz;if(value===tile.heights[i])next.delete(k);else next.set(k,value);count++;
  }if(count)setHeights(next)
 }
 function field(label,val,fn,step='1'){const f=el('div','field'),i=inp('',val,'number');i.step=step;i.onchange=()=>{const x=Number(i.value);if(i.value!==''&&Number.isFinite(x))fn(x);else i.value=val};put(f,el('label','',label),i);return f}
 function mark(){dirty=edits.size+changedTerrain.size>0;save.disabled=!dirty;undo.disabled=!brushHistory.length;redo.disabled=!brushRedo.length;status.textContent=(mode.value==='spawns'?fmt(doc?.spawns.length||0)+' spawn records; ':'129 x 129 height vertices; ')+(edits.size+changedTerrain.size)+' pending draft records'}
 function coord(e){const b=canvas.getBoundingClientRect();return [(e.clientX-b.left)/b.width,(e.clientY-b.top)/b.height]}
 function spawnRows(){return doc.spawns.map(x=>({...x,...edits.get(x.id)}))}
 function draw(){
  const ctx=canvas.getContext('2d'),W=canvas.width,H=canvas.height;ctx.clearRect(0,0,W,H);ctx.fillStyle='#181818';ctx.fillRect(0,0,W,H);
  if(mode.value==='spawns'&&doc){const sx=W/doc.width,sy=H/doc.height;ctx.strokeStyle='#444';ctx.lineWidth=.7;
   for(let x=0;x<=doc.width;x+=512){ctx.beginPath();ctx.moveTo(x*sx,0);ctx.lineTo(x*sx,H);ctx.stroke()}
   for(let z=0;z<=doc.height;z+=512){ctx.beginPath();ctx.moveTo(0,z*sy);ctx.lineTo(W,z*sy);ctx.stroke()}
   const q=search.value.toLowerCase();for(const a of spawnRows()){if(q&&!((a.name+' '+a.object_id).toLowerCase().includes(q)))continue;const sel=a.id===selected;ctx.fillStyle=sel?'#fff':a.editable?'#61c9a8':'#9a9a9a';ctx.globalAlpha=sel?1:.7;ctx.beginPath();ctx.arc(a.x*sx,a.z*sy,sel?6:2.7,0,Math.PI*2);ctx.fill();if(sel){ctx.strokeStyle='#10a37f';ctx.lineWidth=2;ctx.strokeRect(a.left*sx,a.top*sy,(a.right-a.left)*sx,(a.bottom-a.top)*sy);ctx.font='13px Segoe UI';ctx.fillText(a.name,a.x*sx+9,a.z*sy-8)}}
   ctx.globalAlpha=1;ctx.fillStyle='#aaa';ctx.font='12px Segoe UI';ctx.fillText('X / Z native coordinates',12,H-12);
  }else if(tile){const a=tile.heights,flags=tile.flags,range=Math.max(1,tile.max-tile.min),cw=W/129,ch=H/129;
   for(let z=0;z<129;z++)for(let x=0;x<129;x++){const i=z*129+x,h=changedTerrain.get(x+','+z)??a[i],n=Math.max(0,Math.min(1,(h-tile.min)/range));const k=Math.round(38+200*n);ctx.fillStyle=flags[i]?'rgb('+Math.round(k*.68)+','+Math.round(k*.85)+','+k+')':'rgb('+k+','+k+','+k+')';ctx.fillRect(x*cw,z*ch,Math.ceil(cw),Math.ceil(ch))}
   for(const key of changedTerrain.keys()){const [x,z]=key.split(',').map(Number);ctx.fillStyle='#10a37f';ctx.fillRect(x*cw,z*ch,cw+1,ch+1)}
   if(point){ctx.strokeStyle='#ffdf9c';ctx.lineWidth=2;ctx.strokeRect(point[0]*cw,point[1]*ch,cw,ch)}
  }
 }
 function inspectSpawn(id){selected=id;const a=spawnRows().find(x=>x.id===id),o=doc.spawns.find(x=>x.id===id);if(!a)return;props.replaceChildren(el('h3','',a.name),el('small','mono','Object '+a.object_id+' | '+a.version+' | line '+a.line));
  if(!a.editable){props.append(el('div','note','Native control-event tail preserved. This record is read-only.'));draw();return}
  const grid=el('div','fields');for(const k of ['x','y','z','count','respawn_time','attack_limit','left','top','right','bottom','day_min','day_max','hour_min','hour_max','item_min','item_max']){
   grid.append(field(k.replaceAll('_',' '),a[k],value=>{const p=edits.get(id)||{};if(value===o[k])delete p[k];else p[k]=value;if(Object.keys(p).length)edits.set(id,p);else edits.delete(id);mark();draw()},['x','y','z'].includes(k)?'.001':'1'))
  }props.append(grid);props.append(el('p','','Click a spawn on the map or in the list to inspect it. Position, rectangle and timing are edited explicitly.'));draw()
 }
 function spawnList(){list.replaceChildren();const q=search.value.toLowerCase();for(const a of spawnRows()){if(q&&!((a.name+' '+a.object_id).toLowerCase().includes(q)))continue;const b=btn('',()=>inspectSpawn(a.id),'file-row'+(a.id===selected?' selected':''));put(b,el('strong','',a.name),el('small','',a.object_id+' | '+a.count+' units | '+(a.editable?'Editable':'Read only')));list.append(b)}}
 function inspectVertex(x,z){point=[x,z];const i=z*129+x,old=tile.heights[i],h=changedTerrain.get(x+','+z)??old;props.replaceChildren(el('h3','','Terrain vertex '+x+', '+z),el('small','','Collision flag '+tile.flags[i]),el('p','','Native elevation '+old+'; tile-edge vertices are intentionally locked to prevent seams.'));
  if(x>0&&x<128&&z>0&&z<128)props.append(field('Height',h,value=>{const next=new Map(changedTerrain);if(value===old)next.delete(x+','+z);else next.set(x+','+z,value);setHeights(next)},'.01'));
  else props.append(el('div','note','Tile boundary: inspect only.'));draw()
 }
 canvas.onclick=e=>{const [x,z]=coord(e);if(mode.value==='terrain'&&tile){const xx=Math.min(128,Math.max(0,Math.floor(x*129))),zz=Math.min(128,Math.max(0,Math.floor(z*129)));if(brushMode.value!=='inspect')brush(xx,zz);inspectVertex(xx,zz)}else if(doc){let best=null,dist=Infinity;for(const a of spawnRows()){const d=Math.hypot(a.x/doc.width-x,a.z/doc.height-z);if(d<dist){dist=d;best=a}}if(best&&dist<.04)inspectSpawn(best.id)}};
 async function load(reset=true){if(reset&&!confirmLeave())return;const t=++token;dirty=false;edits.clear();changedTerrain.clear();brushHistory=[];brushRedo=[];selected=null;point=null;props.replaceChildren(el('p','','Select an object or height vertex.'));list.replaceChildren();status.textContent='Reading native files...';
  try{doc=await api('/v2/world?'+new URLSearchParams({id:worldSelect.value}));if(v!==version||t!==token)return;const last=tileSelect.value;tileSelect.replaceChildren(...doc.tiles.map(x=>option(x,x.split('/').pop())));if(doc.tiles.includes(last))tileSelect.value=last;
   if(mode.value==='terrain'){tile=await api('/v2/terrain?'+new URLSearchParams({id:tileSelect.value}));if(v!==version||t!==token)return;props.append(el('h3','',tile.id.split('/').pop()),el('p','','Native v'+tile.version+' | '+tile.layers+' layers | elevation '+tile.min.toFixed(1)+' to '+tile.max.toFixed(1)));list.replaceChildren()}else{tile=null;spawnList()}
   tileSelect.disabled=mode.value!=='terrain';search.disabled=mode.value==='terrain';brushBar.classList.toggle('hidden',mode.value!=='terrain');mark();draw()
  }catch(e){err(props,e);status.textContent=e.message}
 }
 let prevWorld='',prevMode='spawns',prevTile='';
 async function switchMode(){if(!confirmLeave()){worldSelect.value=prevWorld;mode.value=prevMode;tileSelect.value=prevTile;return}dirty=false;await load(false);prevWorld=worldSelect.value;prevMode=mode.value;prevTile=tileSelect.value}
 worldSelect.onchange=mode.onchange=tileSelect.onchange=switchMode;search.oninput=()=>{if(doc&&mode.value==='spawns'){spawnList();draw()}};
 async function saveDraft(){try{let result;if(mode.value==='spawns')result=await api('/v2/world/draft',{id:doc.id,sha256:doc.sha256,changes:[...edits].map(([id,fields])=>({id,fields}))});else result=await api('/v2/terrain/draft',{id:tile.id,sha256:tile.sha256,changes:[...changedTerrain].map(([key,height])=>{const [x,z]=key.split(',').map(Number);return{x,z,height}})});dirty=false;toast('Draft '+result.id+' saved; original resources unchanged');navigate('drafts')}catch(e){toast(e.message)}}
 try{worlds=await api('/v2/worlds');if(v!==version)return;worldSelect.replaceChildren(...worlds.map(x=>option(x.id,x.name+' ('+x.spawns+' spawns)')));worldSelect.value=worlds.find(x=>x.name==='WdMadrigal')?.id||worlds[0]?.id;await switchMode()}catch(e){err(status,e)}
};
