/* Connected native landscape preview and coordinated height review drafts. */
window.openMultiTileTerrain=async function(){
 const gen=version,w=el('div','wrap');$('content').append(w);title(w,'Connected terrain editor','Load a bounded 3 × 3 landscape window. Edit shared global grid vertices across all owning tiles; preserve each native collision flag and all nonheight bytes.');
 const bar=el('div','toolbar'),world=select([]),tx=inp('',13,'number'),tz=inp('',6,'number'),loadBtn=btn('Load window',()=>load(),'primary'),save=btn('Save connected terrain draft',()=>saveDraft(),'primary');world.setAttribute('aria-label','World');tx.setAttribute('aria-label','Center tile X');tz.setAttribute('aria-label','Center tile Z');tx.min=tz.min=0;tx.step=tz.step=1;tx.style.width=tz.style.width='80px';save.disabled=true;
 put(bar,world,el('small','','Center X'),tx,el('small','','Z'),tz,loadBtn,btn('Single-tile scene',()=>navigate('world-scene')),save);
 const status=el('div','note','Loading world catalog...'),brushbar=el('div','toolbar'),mode=select([['inspect','Inspect'],['raise','Raise'],['lower','Lower'],['flatten','Flatten'],['smooth','Smooth']],'inspect'),radius=inp('',4,'number'),strength=inp('',1,'number'),target=inp('',100,'number');
 mode.setAttribute('aria-label','Terrain brush');radius.setAttribute('aria-label','Brush radius');strength.setAttribute('aria-label','Brush strength');target.setAttribute('aria-label','Flatten height');radius.min=1;radius.max=12;radius.step=1;strength.min=.001;strength.max=100;strength.step=.25;target.min=-999;target.max=998.9;for(const i of [radius,strength,target])i.style.width='80px';
 const undo=btn('Undo',()=>history(false)),redo=btn('Redo',()=>history(true)),view=select([['map','2D heightmap'],['relief','3D relief']],'map');view.setAttribute('aria-label','Terrain view');
 put(brushbar,view,mode,el('small','','Radius'),radius,el('small','','Strength'),strength,el('small','','Target'),target,undo,redo);
 const split=el('div','world-editor-grid'),left=el('div','pane'),right=el('div','pane'),map=el('canvas','world-canvas'),stage=el('div','mesh-viewport'),inspect=el('div','meta'),report=el('div','meta');
 map.width=760;map.height=760;map.setAttribute('aria-label','Connected terrain heightmap');map.style.width='100%';
 put(left,el('div','pane-head','Connected landscape'),map,stage,el('small','','Green: queued changes. Blue: collision flags. Amber: existing discontinuity. Edit in the 2D map or coordinate inspector.'));put(right,el('div','pane-head','Global grid vertex'),inspect,el('div','pane-head','Window seam evidence'),report);put(split,left,right);w.append(bar,status,brushbar,split);
 const gx=inp('',0,'number'),gz=inp('',0,'number');gx.setAttribute('aria-label','Global vertex X');gz.setAttribute('aria-label','Global vertex Z');gx.step=gz.step=1;const pick=btn('Inspect vertex',()=>selectPoint(Number(gx.value),Number(gz.value)));let vertexPane=el('div');
 inspect.append(put(el('div','toolbar'),gx,gz,pick),vertexPane);
 let worlds=[],d=null,tiles=[],bounds=null,grid=null,W=0,H=0,changes=new Map(),past=[],future=[],point=null,token=0,busy=false,prior=null,paint3=()=>{},dispose3=()=>{};
 const alive=()=>gen===version&&w.isConnected;
 const key=(x,z)=>z*W+x;
 function decode(s,Type){const raw=atob(s),b=new Uint8Array(raw.length);for(let i=0;i<raw.length;i++)b[i]=raw.charCodeAt(i);return new Type(b.buffer)}
 function mark(){dirty=changes.size>0;save.disabled=busy||!dirty;undo.disabled=busy||!past.length;redo.disabled=busy||!future.length;if(d){let seams=0;for(const k of changes.keys())if(grid[k].owners.length>1)seams++;status.textContent=d.tiles.length+' landscape tiles · '+W+' × '+H+' unique grid coordinates · '+changes.size+' queued vertices ('+seams+' shared)'}}
 function buildGrid(){
  const [a,b,nx,nz]=d.bounds;W=nx*128+1;H=nz*128+1;grid=Array.from({length:W*H},()=>({owners:[],min:Infinity,max:-Infinity,flag:false,editable:false}));tiles=d.tiles.map(t=>({...t,h:decode(t.heights,Float32Array),f:decode(t.flags,Uint8Array)}));
  for(const t of tiles){let ox=(t.x-a)*128,oz=(t.z-b)*128;for(let z=0;z<129;z++)for(let x=0;x<129;x++){const i=z*129+x,g=grid[key(ox+x,oz+z)];g.owners.push({t,i});const v=t.h[i];g.min=Math.min(g.min,v);g.max=Math.max(g.max,v);g.flag||=!!t.f[i]}}
  for(let z=0;z<H;z++)for(let x=0;x<W;x++){const g=grid[key(x,z)],wx=x+a*128,wz=z+b*128;g.height=g.owners[0]?.t.h[g.owners[0].i]??0;g.discontinuity=g.max-g.min>d.seam_tolerance;const n=(wx%128===0?2:1)*(wz%128===0?2:1);g.editable=wx>0&&wz>0&&wx<d.width*128&&wz<d.height*128&&g.owners.length===n&&!g.discontinuity}
 }
 function height(k){return changes.get(k)??grid[k].height}
 function drawMap(){
  if(!d||!grid)return;const ctx=map.getContext('2d'),off=document.createElement('canvas');off.width=W;off.height=H;const oc=off.getContext('2d'),im=oc.createImageData(W,H);let lo=Infinity,hi=-Infinity;for(let i=0;i<grid.length;i++){lo=Math.min(lo,grid[i].height);hi=Math.max(hi,grid[i].height)}const range=Math.max(1,hi-lo);
  for(let i=0;i<grid.length;i++){const g=grid[i],v=Math.round(38+200*Math.max(0,Math.min(1,(height(i)-lo)/range)));let rgb=g.flag?[Math.round(v*.66),Math.round(v*.83),v]:[v,v,v];if(g.discontinuity)rgb=[240,175,65];if(changes.has(i))rgb=[16,180,135];im.data.set([...rgb,255],i*4)}oc.putImageData(im,0,0);ctx.imageSmoothingEnabled=false;ctx.drawImage(off,0,0,map.width,map.height);
  const sx=map.width/(W-1),sz=map.height/(H-1);ctx.strokeStyle='rgba(230,230,230,.7)';ctx.lineWidth=1;for(let x=128;x<W-1;x+=128){ctx.beginPath();ctx.moveTo(x*sx,0);ctx.lineTo(x*sx,map.height);ctx.stroke()}for(let z=128;z<H-1;z+=128){ctx.beginPath();ctx.moveTo(0,z*sz);ctx.lineTo(map.width,z*sz);ctx.stroke()}
  ctx.fillStyle='white';ctx.font='13px Segoe UI';for(const t of tiles)ctx.fillText(t.x+','+t.z,(t.x-bounds[0])*128*sx+7,(t.z-bounds[1])*128*sz+17);
  if(point){ctx.strokeStyle='#ffe09a';ctx.lineWidth=2;ctx.strokeRect(point[0]*sx-4,point[1]*sz-4,8,8)}map.dataset.tiles=String(tiles.length);map.dataset.pending=String(changes.size)
 }
 function refresh(){mark();drawMap();if(view.value==='relief')paint3();if(point)showPoint()}
 function showPoint(){
  if(!point||!d)return;const [x,z]=point,k=key(x,z),g=grid[k],wx=bounds[0]*128+x,wz=bounds[1]*128+z;gx.value=String(wx);gz.value=String(wz);vertexPane.replaceChildren(el('h3','','Vertex '+wx+', '+wz),el('p','','Game X '+wx*4+' · Z '+wz*4+' · '+g.owners.length+' loaded owner(s)'));
  const table=el('table','data-table');table.append(put(el('tr'),el('th','','Tile'),el('th','','Original height'),el('th','','Flag')));for(const {t,i} of g.owners)table.append(put(el('tr'),el('td','',t.x+','+t.z),el('td','mono',t.h[i].toFixed(5)),el('td','',String(t.f[i]))));vertexPane.append(table);
  if(!g.editable){vertexPane.append(el('div','note',g.discontinuity?'Existing height discontinuity is locked.':'Window or world boundary: all owning tiles must be present.'));return}
  const h=inp('',height(k),'number');h.setAttribute('aria-label','Vertex height');h.step='any';h.min=g.flag?0:-999;h.max=998.999;
  const apply=()=>{if(busy||h.value===''||!h.checkValidity())return toast('Enter an elevation in the permitted range.');const next=new Map(changes);setValue(next,k,Number(h.value));commit(next)};
  vertexPane.append(put(el('div','toolbar'),h,btn('Queue height',apply,'primary')),el('small','',g.owners.length>1?'Shared vertex: coordinated common elevation; independent flags preserved.':'Interior vertex: original collision flag preserved.'));
 }
 function selectPoint(wx,wz){
  if(!d||busy)return;const x=wx-bounds[0]*128,z=wz-bounds[1]*128;
  if(!Number.isInteger(x)||!Number.isInteger(z)||x<0||z<0||x>=W||z>=H){toast('Select a vertex inside the loaded window.');return}point=[x,z];showPoint();drawMap()
 }
 function setValue(next,k,v){
  const g=grid[k];if(!g.editable)return false;v=Math.max(g.flag?0:-999,Math.min(998.999,v));v=g.owners.length>1?Math.round(v*2048)/2048:Math.round(v*10000)/10000;
  if(g.owners.every(({t,i})=>Math.fround(v+t.f[i]*1000)===Math.fround(t.h[i]+t.f[i]*1000)))next.delete(k);else next.set(k,v);return true
 }
 function commit(next){if(next.size>2048){toast('A connected draft is limited to 2,048 unique vertices.');return}if(next.size===changes.size&&[...next].every(([k,v])=>changes.get(k)===v))return;past.push(new Map(changes));if(past.length>30)past.shift();future=[];changes=next;refresh()}
 function history(forward){if(busy)return;const src=forward?future:past,dest=forward?past:future;if(!src.length)return;dest.push(new Map(changes));changes=src.pop();refresh()}
 function brush(x,z){
  if(mode.value==='inspect'||busy)return;const r=Math.max(1,Math.min(12,Math.round(Number(radius.value)||1))),s=Math.max(.001,Math.min(100,Number(strength.value)||1)),flat=Number(target.value),next=new Map(changes);
  for(let j=Math.max(0,z-r);j<=Math.min(H-1,z+r);j++)for(let i=Math.max(0,x-r);i<=Math.min(W-1,x+r);i++){const dist=Math.hypot(i-x,j-z);if(dist>r)continue;const k=key(i,j),g=grid[k];if(!g.editable)continue;const h=height(k),weight=Math.max(0,1-dist/(r+.1));let v=h;
   if(mode.value==='raise')v=h+s*weight;else if(mode.value==='lower')v=h-s*weight;else if(mode.value==='flatten'&&Number.isFinite(flat))v=h+(flat-h)*Math.min(1,s/10)*weight;else if(mode.value==='smooth'){const n=[[i-1,j],[i+1,j],[i,j-1],[i,j+1]].filter(([a,b])=>a>=0&&a<W&&b>=0&&b<H);if(n.length){const avg=n.reduce((sum,[a,b])=>sum+height(key(a,b)),0)/n.length;v=h+(avg-h)*Math.min(1,s/10)*weight}}setValue(next,k,v)
  }commit(next)
 }
 map.onclick=e=>{if(!d||busy)return;const b=map.getBoundingClientRect(),x=Math.max(0,Math.min(W-1,Math.round((e.clientX-b.left)/b.width*(W-1)))),z=Math.max(0,Math.min(H-1,Math.round((e.clientY-b.top)/b.height*(H-1))));point=[x,z];brush(x,z);showPoint();drawMap()};
 function seamReport(){report.replaceChildren();const n=d.tiles.filter(t=>t.header[0]!==t.x||t.header[1]!==t.z).length;report.append(el('p','',d.seams.length+' shared tile edges · '+d.seams.reduce((s,x)=>s+x.height_mismatches,0)+' existing elevation discrepancies · '+n+' legacy header coordinate differences'));const tb=el('table','data-table');tb.append(put(el('tr'),...['Tile edge','Height gaps','Flag differences'].map(k=>el('th','',k))));for(const s of d.seams)tb.append(put(el('tr'),el('td','',s.from.join(',')+' → '+s.to.join(',')),el('td','',String(s.height_mismatches)),el('td','',String(s.flag_mismatches))));report.append(tb,el('p','',d.note))}
 function make3(){
  dispose3();stage.replaceChildren();const canvas=el('canvas','mesh-canvas');canvas.width=840;canvas.height=600;canvas.setAttribute('aria-label','Connected native terrain relief');stage.append(canvas);const gl=canvas.getContext('webgl2',{antialias:true});if(!gl){stage.append(el('p','','WebGL2 unavailable. Use the 2D heightmap.'));return}
  const compile=(type,s)=>{const sh=gl.createShader(type);gl.shaderSource(sh,s);gl.compileShader(sh);if(!gl.getShaderParameter(sh,gl.COMPILE_STATUS))throw Error(gl.getShaderInfoLog(sh));return sh};
  const p=gl.createProgram(),vs=compile(gl.VERTEX_SHADER,'#version 300 es\nprecision highp float;layout(location=0) in vec3 pos;uniform vec2 angles;uniform float scale;uniform float aspect;out vec3 v;out float h;void main(){h=pos.y;vec3 q=pos;float c=cos(angles.x),s=sin(angles.x);q=vec3(q.x*c+q.z*s,q.y,-q.x*s+q.z*c);c=cos(angles.y);s=sin(angles.y);q=vec3(q.x,q.y*c-q.z*s,q.y*s+q.z*c);v=q;gl_Position=vec4(q.x*scale/aspect,q.y*scale,-q.z*scale*.2,1.); }'),fs=compile(gl.FRAGMENT_SHADER,'#version 300 es\nprecision highp float;in vec3 v;in float h;uniform float lo;uniform float span;out vec4 color;void main(){vec3 n=normalize(cross(dFdx(v),dFdy(v)));float l=.52+.48*abs(dot(n,normalize(vec3(.4,.7,1.))));float t=clamp((h-lo)/span,0.,1.);color=vec4(mix(vec3(.18,.34,.31),vec3(.88,.84,.69),t)*l,1.);}');gl.attachShader(p,vs);gl.attachShader(p,fs);gl.linkProgram(p);if(!gl.getProgramParameter(p,gl.LINK_STATUS))throw Error(gl.getProgramInfoLog(p));gl.useProgram(p);
  const u=k=>gl.getUniformLocation(p,k),idx=new Uint16Array(128*128*6);for(let z=0,k=0;z<128;z++)for(let x=0;x<128;x++){const i=z*129+x;idx.set([i,i+129,i+1,i+1,i+129,i+130],k);k+=6}
  let lo=Infinity,hi=-Infinity;for(const g of grid){lo=Math.min(lo,g.height);hi=Math.max(hi,g.height)}const center=(lo+hi)/2,extent=Math.max((W-1)*4,(H-1)*4,hi-lo,1);let yaw=.55,pitch=.8,zoom=1,drag=null,active=true;
  const meshes=tiles.map(t=>{const vao=gl.createVertexArray(),vb=gl.createBuffer(),ib=gl.createBuffer(),verts=new Float32Array(16641*3);gl.bindVertexArray(vao);gl.bindBuffer(gl.ARRAY_BUFFER,vb);gl.bufferData(gl.ARRAY_BUFFER,verts,gl.DYNAMIC_DRAW);gl.enableVertexAttribArray(0);gl.vertexAttribPointer(0,3,gl.FLOAT,false,12,0);gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER,ib);gl.bufferData(gl.ELEMENT_ARRAY_BUFFER,idx,gl.STATIC_DRAW);return{t,vao,vb,ib,verts}});
  paint3=()=>{if(!active||!canvas.isConnected)return;gl.viewport(0,0,canvas.width,canvas.height);gl.clearColor(.10,.10,.10,1);gl.clear(gl.COLOR_BUFFER_BIT|gl.DEPTH_BUFFER_BIT);gl.enable(gl.DEPTH_TEST);gl.uniform2f(u('angles'),yaw,pitch);gl.uniform1f(u('scale'),1.6/extent*zoom);gl.uniform1f(u('aspect'),canvas.width/canvas.height);gl.uniform1f(u('lo'),lo-center);gl.uniform1f(u('span'),Math.max(1,hi-lo));
   for(const m of meshes){const ox=(m.t.x-bounds[0])*128,oz=(m.t.z-bounds[1])*128;for(let z=0;z<129;z++)for(let x=0;x<129;x++){const i=z*129+x,g=key(ox+x,oz+z);m.verts.set([(ox+x-(W-1)/2)*4,(changes.get(g)??m.t.h[i])-center,(oz+z-(H-1)/2)*4],i*3)}gl.bindVertexArray(m.vao);gl.bindBuffer(gl.ARRAY_BUFFER,m.vb);gl.bufferSubData(gl.ARRAY_BUFFER,0,m.verts);gl.drawElements(gl.TRIANGLES,idx.length,gl.UNSIGNED_SHORT,0)}canvas.dataset.renderer='WebGL2';canvas.dataset.tiles=String(meshes.length);canvas.dataset.pending=String(changes.size)};
  canvas.onpointerdown=e=>{if(e.button===0){drag=[e.clientX,e.clientY];canvas.setPointerCapture(e.pointerId)}};canvas.onpointermove=e=>{if(drag){yaw+=(e.clientX-drag[0])*.01;pitch=Math.max(.1,Math.min(1.55,pitch+(e.clientY-drag[1])*.01));drag=[e.clientX,e.clientY];paint3()}};canvas.onpointerup=canvas.onpointercancel=()=>drag=null;canvas.onwheel=e=>{e.preventDefault();zoom=Math.max(.3,Math.min(8,zoom*Math.exp(-e.deltaY*.001)));paint3()};dispose3=()=>{active=false;for(const m of meshes){gl.deleteVertexArray(m.vao);gl.deleteBuffer(m.vb);gl.deleteBuffer(m.ib)}gl.deleteProgram(p);gl.deleteShader(vs);gl.deleteShader(fs);paint3=()=>{}};paint3()
 }
 view.onchange=()=>{map.classList.toggle('hidden',view.value==='relief');stage.classList.toggle('hidden',view.value!=='relief');if(d&&view.value==='relief')make3();else{dispose3();stage.replaceChildren()}};stage.classList.add('hidden');
 function chooseWorld(){const r=worlds.find(r=>r.id===world.value);if(!r)return;tx.max=r.width/512-1;tz.max=r.height/512-1;tx.value=String(r.name==='WdMadrigal'?13:1);tz.value=String(r.name==='WdMadrigal'?6:1)}
 world.onchange=chooseWorld;
 async function load(){
  if(busy||!alive())return;if(dirty&&!confirmLeave()){if(prior){world.value=prior.world;tx.value=prior.center[0];tz.value=prior.center[1]}return}
  if(!tx.checkValidity()||!tz.checkValidity()||tx.value===''||tz.value===''){toast('Choose a valid center tile.');return}const t=++token;busy=true;loadBtn.disabled=true;save.disabled=true;status.textContent='Reading and verifying paired native landscape tiles...';
  try{const j=await api('/v2/multitile?'+new URLSearchParams({world:world.value,x:tx.value,z:tz.value}));if(!alive()||t!==token)return;d=j;bounds=j.bounds;prior=j;changes=new Map();past=[];future=[];point=null;buildGrid();seamReport();vertexPane.replaceChildren(el('p','','Click the map or enter global grid coordinates.'));gx.value=String(j.center[0]*128+64);gz.value=String(j.center[1]*128+64);gx.min=bounds[0]*128;gx.max=gx.min*1+W-1;gz.min=bounds[1]*128;gz.max=gz.min*1+H-1;dirty=false;dispose3();stage.replaceChildren();drawMap();if(view.value==='relief')make3()}
  catch(e){if(alive()){err(status,e);if(prior){world.value=prior.world;tx.value=prior.center[0];tz.value=prior.center[1]}}}
  finally{busy=false;loadBtn.disabled=false;mark()}
 }
 async function saveDraft(){if(!d||busy||!changes.size)return;busy=true;mark();
  try{const edits=[...changes].map(([k,height])=>({x:k%W+bounds[0]*128,z:Math.floor(k/W)+bounds[1]*128,height}));const j=await api('/v2/multitile/draft',{world:d.world,center:d.center,fingerprint:d.fingerprint,changes:edits});if(alive()){changes.clear();dirty=false;toast('Connected terrain review draft '+j.id+' saved; original files unchanged');navigate('drafts',true)}}catch(e){if(alive())toast(e.message)}finally{busy=false;if(alive())mark()}
 }
 try{worlds=await api('/v2/worlds');if(!alive())return;world.replaceChildren(...worlds.map(r=>option(r.id,r.name)));world.value=worlds.find(r=>r.name==='WdMadrigal')?.id||worlds[0].id;chooseWorld();await load()}catch(e){if(alive())err(status,e)}
};
