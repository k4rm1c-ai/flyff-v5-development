/* Multi-part shared-rig preview. Visual selections only; no live writes. */
window.openCharacterComposer=async function(){
 const gen=version,w=el('div','wrap');$('content').append(w);
 title(w,'Character & equipment preview','Compose native character parts, armor and fashion models on the shared male/female skeleton. Preview supported rigid equipment and local-pose transitions. No game resources are changed.');
 const panel=el('div','card'),status=el('div','note','Reading shared character catalog...'),selectors=el('div','fields'),toolbar=el('div','toolbar'),viewport=el('div','mesh-viewport'),details=el('div','card');w.append(panel,status,toolbar,viewport,details);
 const sex=select([['male','Male rig'],['female','Female rig']],'male');sex.setAttribute('aria-label','Character rig');panel.append(put(el('div','toolbar'),el('strong','','Character rig'),sex,btn('Model editor',()=>navigate('models'))),selectors);
 let generation=0,catalog=null,parts={},clip=null,previous=null,oldFrame=null,scene=null,paint=()=>{},setFrame=()=>{},raf=0,playing=false,frame=0,dispose=()=>{};
 const alive=()=>gen===version&&w.isConnected;
 const halt=()=>{playing=false;if(raf)cancelAnimationFrame(raf);raf=0;play.textContent='Play'};
 const play=btn('Play',()=>{
  if(!scene)return;if(playing){halt();return}playing=true;play.textContent='Pause';let time=performance.now(),carry=0;
  const tick=now=>{if(!alive()||!playing||!scene){halt();return}carry+=Math.min(150,now-time);time=now;if(carry>=1000/15){const advance=Math.floor(carry/(1000/15));carry%=1000/15;showFrame((frame+advance)%scene.timeline.length)}raf=requestAnimationFrame(tick)};raf=requestAnimationFrame(tick)
 });
 const slide=inp('',0,'range');slide.setAttribute('aria-label','Composition preview frame');slide.min=0;slide.max=0;slide.step=1;slide.disabled=true;play.disabled=true;
 const label=el('small','','No pose loaded'),mode=select([['textured','Textured'],['solid','Solid'],['wire','Wireframe']],'textured');mode.onchange=()=>paint();
 const sk=el('input');sk.type='checkbox';sk.onchange=()=>paint();
 toolbar.append(play,slide,label,mode,put(el('label','rig-toggle'),sk,el('span','','Skeleton')));
 function showFrame(i){if(!scene)return;frame=Math.max(0,Math.min(scene.timeline.length-1,i));slide.value=String(frame);const t=scene.timeline[frame];label.textContent='Frame '+t.frame+' / '+(scene.native_frames-1)+(scene.transition_samples?' · Blend '+Math.round(t.blend*100)+'%':'');setFrame(frame)}
 slide.oninput=()=>{halt();showFrame(Number(slide.value))};
 const filename=id=>id.split('/').pop().replace(/\.(ani|o3d)$/i,'');
 function field(name,control){return put(el('label',''),el('small','',name),control)}
 async function loadCatalog(){
  halt();const token=++generation;scene=null;dispose();viewport.replaceChildren();details.replaceChildren();selectors.replaceChildren();status.textContent='Reading '+sex.value+' rig catalog...';play.disabled=slide.disabled=true;
  try{
   const d=await api('/v2/character/options?'+new URLSearchParams({sex:sex.value}));if(!alive()||token!==generation)return;catalog=d;parts={};
   status.textContent=d.bones+' native bones · '+d.clips.length+' candidate clips · select individual visible parts';
   for(const [slot,items] of Object.entries(d.parts)){
    const pick=select([['','None'],...items.map(x=>[x,filename(x)])],d.defaults[slot]||'');pick.setAttribute('aria-label',slot+' model');parts[slot]=pick;selectors.append(field(slot,pick))
   }
   clip=select(d.clips.map(x=>[x,filename(x)]),d.default_clip);clip.setAttribute('aria-label','Target animation');previous=select([['','No transition'],...d.clips.map(x=>[x,filename(x)])],'');previous.setAttribute('aria-label','Previous animation');oldFrame=inp('',0,'number');oldFrame.min=0;oldFrame.step=1;oldFrame.disabled=true;oldFrame.setAttribute('aria-label','Previous animation frame');previous.onchange=()=>{oldFrame.disabled=!previous.value;if(!previous.value)oldFrame.value='0'};
   selectors.append(field('Target animation',clip),field('Previous animation (optional)',previous),field('Previous native frame',oldFrame),btn('Preview composition',()=>bake(),'primary'));
   await bake()
  }catch(e){if(alive()&&token===generation)err(status,e)}
 }
 async function bake(){
  halt();const token=++generation;play.disabled=slide.disabled=true;status.textContent='Validating shared-rig meshes and sampling native poses...';
  const req={sex:sex.value,parts:Object.fromEntries(Object.entries(parts).filter(([k,p])=>p.value).map(([k,p])=>[k,p.value])),clip:clip.value,previous:previous.value||null,previous_frame:previous.value?Number(oldFrame.value):0};
  try{
   const d=await api('/v2/character/preview',req);if(!alive()||token!==generation)return;
   scene=d;dispose();viewport.replaceChildren();details.replaceChildren();
   status.textContent=d.objects.length+' composed mesh objects · '+d.vertices.toLocaleString()+' vertices · '+d.timeline.length+' sampled poses'+(d.transition_samples?' · '+d.transition_samples+' transition samples':'');
   const tbl=el('table','data-table');for(const o of d.objects)tbl.append(put(el('tr'),el('td','',o.slot),el('td','mono',filename(o.id)),el('td','',o.attachment||'Shared skin'),el('td','',String(o.vertex_count)+' vertices')));
   const src=el('details');src.append(el('summary','','Verified source fingerprints'));for(const [p,h] of Object.entries(d.sources))src.append(el('p','mono',p+' · '+h));
   details.append(el('h3','','Preview composition'),tbl,el('small','',d.note),src);
   render(d);slide.max=d.timeline.length-1;slide.disabled=play.disabled=false;showFrame(0)
  }catch(e){if(alive()&&token===generation){scene=null;dispose();viewport.replaceChildren();details.replaceChildren();err(status,e)}}
 }
 function decode(text,Type){const s=atob(text),b=new Uint8Array(s.length);for(let i=0;i<s.length;i++)b[i]=s.charCodeAt(i);return new Type(b.buffer)}
 function render(d){
  const canvas=el('canvas','mesh-canvas'),overlay=el('canvas','rig-overlay');canvas.width=overlay.width=840;canvas.height=overlay.height=600;canvas.setAttribute('aria-label','Native composed character preview');viewport.append(canvas,overlay);
  const gl=canvas.getContext('webgl2',{antialias:true,alpha:false});if(!gl){status.append(el('div','note','WebGL2 unavailable in this browser. Mesh composition was validated, but rendering is unavailable.'));setFrame=()=>{};paint=()=>{};return}
  const geometries=d.objects.map(o=>({o,v:decode(o.vertices,Float32Array),positions:decode(o.positions,Float32Array),idx:decode(o.indices,Uint16Array)}));const joints=decode(d.joint_positions,Float32Array);
  let min=[Infinity,Infinity,Infinity],max=[-Infinity,-Infinity,-Infinity];for(const g of geometries)for(let j=0;j<g.positions.length;j+=3)for(let k=0;k<3;k++){min[k]=Math.min(min[k],g.positions[j+k]);max[k]=Math.max(max[k],g.positions[j+k])}
  const center=min.map((x,k)=>(x+max[k])/2),extent=Math.max(.001,...max.map((x,k)=>x-min[k]));let yaw=.25,pitch=.08,zoom=1,drag=null,active=true;
  const compile=(type,src)=>{const s=gl.createShader(type);gl.shaderSource(s,src);gl.compileShader(s);if(!gl.getShaderParameter(s,gl.COMPILE_STATUS))throw Error(gl.getShaderInfoLog(s));return s};
  const p=gl.createProgram(),vs=compile(gl.VERTEX_SHADER,'#version 300 es\nprecision highp float;layout(location=0) in vec3 aPos;layout(location=1) in vec2 aUV;uniform vec3 center;uniform vec2 angles;uniform float scale;uniform float aspect;out vec3 pos;out vec2 uv;void main(){vec3 v=aPos-center;float c=cos(angles.x),s=sin(angles.x);v=vec3(v.x*c+v.z*s,v.y,-v.x*s+v.z*c);c=cos(angles.y);s=sin(angles.y);v=vec3(v.x,v.y*c-v.z*s,v.y*s+v.z*c);pos=v;uv=aUV;gl_Position=vec4(v.x*scale/aspect,v.y*scale,v.z*scale*.2,1.0);}'),fs=compile(gl.FRAGMENT_SHADER,'#version 300 es\nprecision highp float;in vec3 pos;in vec2 uv;uniform vec4 color;uniform bool textured;uniform bool wire;uniform sampler2D image;out vec4 outColor;void main(){vec3 n=normalize(cross(dFdx(pos),dFdy(pos)));float l=wire?1.0:(.4+.6*abs(dot(n,normalize(vec3(.5,.8,1.0)))));vec4 t=textured?texture(image,uv):vec4(1.0);if(t.a<.08)discard;outColor=vec4(t.rgb*color.rgb*l,1.0);}');
  gl.attachShader(p,vs);gl.attachShader(p,fs);gl.linkProgram(p);if(!gl.getProgramParameter(p,gl.LINK_STATUS))throw Error(gl.getProgramInfoLog(p));gl.useProgram(p);
  const u=k=>gl.getUniformLocation(p,k),textures=new Map();
  function texture(name){if(!name)return null;if(textures.has(name)){const t=textures.get(name);return t.ready?t.id:null}const t={id:gl.createTexture(),ready:false};textures.set(name,t);const im=new Image();im.onload=()=>{if(!active||!canvas.isConnected)return;gl.bindTexture(gl.TEXTURE_2D,t.id);gl.texImage2D(gl.TEXTURE_2D,0,gl.RGBA,gl.RGBA,gl.UNSIGNED_BYTE,im);gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MIN_FILTER,gl.LINEAR);gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MAG_FILTER,gl.LINEAR);gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_WRAP_S,gl.REPEAT);gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_WRAP_T,gl.REPEAT);t.ready=true;paint()};im.src='/v2/model/texture?'+new URLSearchParams({name});return null}
  for(const g of geometries){
   g.vao=gl.createVertexArray();gl.bindVertexArray(g.vao);g.vbo=gl.createBuffer();gl.bindBuffer(gl.ARRAY_BUFFER,g.vbo);gl.bufferData(gl.ARRAY_BUFFER,g.v,gl.DYNAMIC_DRAW);gl.enableVertexAttribArray(0);gl.vertexAttribPointer(0,3,gl.FLOAT,false,20,0);gl.enableVertexAttribArray(1);gl.vertexAttribPointer(1,2,gl.FLOAT,false,20,12);
   g.ibo=gl.createBuffer();gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER,g.ibo);gl.bufferData(gl.ELEMENT_ARRAY_BUFFER,g.idx,gl.STATIC_DRAW);const edges=new Uint16Array(Math.floor(g.idx.length/3)*6);for(let i=0,j=0;i+2<g.idx.length;i+=3,j+=6)edges.set([g.idx[i],g.idx[i+1],g.idx[i+1],g.idx[i+2],g.idx[i+2],g.idx[i]],j);g.edgeCount=edges.length;g.edge=gl.createBuffer();gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER,g.edge);gl.bufferData(gl.ELEMENT_ARRAY_BUFFER,edges,gl.STATIC_DRAW)
  }
  paint=()=>{
   if(!active||!canvas.isConnected)return;gl.viewport(0,0,canvas.width,canvas.height);gl.clearColor(.10,.10,.10,1);gl.clear(gl.COLOR_BUFFER_BIT|gl.DEPTH_BUFFER_BIT);gl.enable(gl.DEPTH_TEST);gl.uniform3fv(u('center'),center);gl.uniform2f(u('angles'),yaw,pitch);gl.uniform1f(u('scale'),1.6/extent*zoom);gl.uniform1f(u('aspect'),canvas.width/canvas.height);gl.uniform1i(u('wire'),mode.value==='wire');
   for(const g of geometries){gl.bindVertexArray(g.vao);if(mode.value==='wire'){gl.uniform1i(u('textured'),0);gl.uniform4f(u('color'),.65,.9,.85,1);gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER,g.edge);gl.drawElements(gl.LINES,g.edgeCount,gl.UNSIGNED_SHORT,0);continue}
    gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER,g.ibo);const blocks=g.o.blocks.length?g.o.blocks:[{start:0,triangles:Math.floor(g.idx.length/3),material:-1}];for(const b of blocks){const m=g.o.materials[b.material]||{diffuse:[.7,.75,.8,1],texture:''},t=mode.value==='textured'?texture(m.texture):null;gl.uniform4fv(u('color'),m.diffuse.map(x=>Math.max(.05,Math.min(1,x))));gl.uniform1i(u('textured'),t?1:0);if(t){gl.activeTexture(gl.TEXTURE0);gl.bindTexture(gl.TEXTURE_2D,t);gl.uniform1i(u('image'),0)}gl.drawElements(gl.TRIANGLES,b.triangles*3,gl.UNSIGNED_SHORT,b.start*2)}
   }
   const ctx=overlay.getContext('2d');ctx.clearRect(0,0,overlay.width,overlay.height);if(sk.checked){const W=overlay.width,H=overlay.height,cy=Math.cos(yaw),sy=Math.sin(yaw),cp=Math.cos(pitch),sp=Math.sin(pitch),scale=H*.8/extent*zoom,n=d.bones.length;const points=d.bones.map((_,i)=>{let k=(frame*n+i)*3,x=joints[k]-center[0],y=joints[k+1]-center[1],z=joints[k+2]-center[2],a=x*cy+z*sy,b=-x*sy+z*cy;return[W/2+a*scale,H/2-(y*cp-b*sp)*scale]});ctx.strokeStyle='#65dfbd';ctx.lineWidth=1.5;for(let i=0;i<n;i++){const k=d.bones[i].parent;if(k>=0){ctx.beginPath();ctx.moveTo(...points[k]);ctx.lineTo(...points[i]);ctx.stroke()}}}
  };
  setFrame=i=>{for(const g of geometries){const start=i*g.o.vertex_count*3;for(let j=0;j<g.o.vertex_count;j++){g.v[j*5]=g.positions[start+j*3];g.v[j*5+1]=g.positions[start+j*3+1];g.v[j*5+2]=g.positions[start+j*3+2]}gl.bindBuffer(gl.ARRAY_BUFFER,g.vbo);gl.bufferSubData(gl.ARRAY_BUFFER,0,g.v)}canvas.dataset.nativeFrame=String(d.timeline[i].frame);canvas.dataset.blend=String(d.timeline[i].blend);paint()};
  canvas.dataset.renderer='WebGL2';canvas.dataset.composedObjects=String(d.objects.length);canvas.onpointerdown=e=>{if(e.button===0){drag=[e.clientX,e.clientY];canvas.setPointerCapture(e.pointerId)}};canvas.onpointermove=e=>{if(drag){yaw+=(e.clientX-drag[0])*.01;pitch=Math.max(-1.5,Math.min(1.5,pitch+(e.clientY-drag[1])*.01));drag=[e.clientX,e.clientY];paint()}};canvas.onpointerup=canvas.onpointercancel=()=>drag=null;canvas.onwheel=e=>{e.preventDefault();zoom=Math.max(.15,Math.min(8,zoom*Math.exp(-e.deltaY*.001)));paint()};
  dispose=()=>{active=false;for(const g of geometries){gl.deleteVertexArray(g.vao);gl.deleteBuffer(g.vbo);gl.deleteBuffer(g.ibo);gl.deleteBuffer(g.edge)}for(const t of textures.values())gl.deleteTexture(t.id);gl.deleteProgram(p);gl.deleteShader(vs);gl.deleteShader(fs);paint=()=>{};setFrame=()=>{}};
 }
 sex.onchange=loadCatalog;await loadCatalog()
};
