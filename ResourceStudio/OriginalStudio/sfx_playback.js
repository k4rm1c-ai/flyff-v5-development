/* Source-backed SFX scrubber; Canvas approximation, not native D3D. */
(function(global){
 const clamp=(x,a,b)=>Math.max(a,Math.min(b,x)),rad=a=>a*Math.PI/180;
 const add=(a,b)=>a.map((v,i)=>v+b[i]),lerp=(a,b,t)=>a.map((v,i)=>v+(b[i]-v)*t);
 function keyAt(part,frame){
  const keys=part.keys;if(!part.enabled||!keys.length||frame<keys[0].frame||frame>keys.at(-1).frame)return null;
  let lo=0,hi=keys.length-1;while(lo<hi){const mid=(lo+hi)>>1;if(keys[mid].frame<frame)lo=mid+1;else hi=mid}
  const b=keys[lo],a=b.frame===frame?b:keys[lo-1],t=a===b?0:(frame-a.frame)/(b.frame-a.frame);
  return {position:lerp(a.position,b.position,t),position_rotation:lerp(a.position_rotation,b.position_rotation,t),scale:part.particle?.repeat_scale?a.scale.slice():lerp(a.scale,b.scale,t),rotation:lerp(a.rotation,b.rotation,t),
   alpha:clamp(a.alpha+Math.trunc((b.alpha-a.alpha)*(frame-a.frame)/(b.frame-a.frame||1)),0,255),fraction:t}
 }
 function textureAt(part,age){
  if(!part.textures?.length||age<0)return null;
  if(part.textures.length===1)return part.textures[0];
  return part.texture_loop>0?part.textures[Math.floor(part.textures.length*age/part.texture_loop)%part.textures.length]:null
 }
 // D3DX yaw/pitch/roll applies roll, then pitch, then yaw in local space.
 function rotate(v,r){
  let [x,y,z]=v;const [p,a,b]=r.map(rad);
  [x,y]=[x*Math.cos(b)-y*Math.sin(b),x*Math.sin(b)+y*Math.cos(b)];
  [y,z]=[y*Math.cos(p)-z*Math.sin(p),y*Math.sin(p)+z*Math.cos(p)];
  [x,z]=[x*Math.cos(a)+z*Math.sin(a),-x*Math.sin(a)+z*Math.cos(a)];return [x,y,z]
 }
 function randomFor(part,birth,index){
  let state=(Math.imul(part+1,2654435761)^Math.imul(birth+1,2246822519)^Math.imul(index+1,3266489917))>>>0;
  return ()=>{state=(Math.imul(state,1664525)+1013904223)>>>0;return state/4294967296}
 }
 function particleAlpha(p,age,alpha){
  if(age<p.appear_frames&&p.appear_frames>0)return Math.trunc(age*alpha/p.appear_frames);
  if(age>p.keep_frames&&p.disappear_frames>p.keep_frames)return alpha-Math.trunc(alpha*(age-p.keep_frames)/(p.disappear_frames-p.keep_frames));
  return alpha
 }
 function particlesAt(part,frame,key,budget=192){
  const p=part.particle;if(!p||!key||!part.keys.length||p.disappear_frames<=0||p.create_count<=0)return {particles:[],total:0};
  const first=part.keys[0].frame,last=part.keys.at(-1).frame,interval=p.create_interval,life=p.disappear_frames;
  const end=Math.min(frame,last-life),start=Math.max(first,frame-life+1);
  if(end<start)return {particles:[],total:0};
  let initial,bursts;
  if(interval===0){if(first<start||first>end)return {particles:[],total:0};initial=first;bursts=1}
  else{initial=first+Math.ceil((start-first)/interval)*interval;bursts=initial>end?0:Math.floor((end-initial)/interval)+1}
  const total=bursts*p.create_count,shown=Math.min(total,budget),particles=[];
  for(let j=0;j<shown;j++){
   const n=Math.floor(j*total/shown),birth=initial+Math.floor(n/p.create_count)*interval,idx=n%p.create_count,age=frame-birth,r=randomFor(part.index,birth,idx);
   // Native uses sin/cos of RANDF*360 directly (radians), not degrees.
   const angle=r()*360,sa=Math.sin(angle),ca=Math.cos(angle),y=r()*p.position_variance_y;
   const speed=p.velocity_xz_low+r()*(p.velocity_xz_high-p.velocity_xz_low),vy=p.velocity_y_low+r()*(p.velocity_y_high-p.velocity_y_low);
   const startPos=[sa*p.position_variance,y,ca*p.position_variance],vel=[sa*speed,vy,ca*speed],acc=[p.acceleration_x,p.acceleration_y,p.acceleration_z];
   const pos=startPos.map((v,k)=>v+vel[k]*age+acc[k]*age*(age-1)/2);
   const scale=['x','y','z'].map(k=>p['scale_'+k]+(p.repeat_scale?0:p['scale_speed_'+k])*age);
   const rot=['x','y','z'].map(k=>((p['rotation_low_'+k]||0)+r()*((p['rotation_high_'+k]||0)-(p['rotation_low_'+k]||0)))*key.fraction);
   const center=add(rotate(key.position,key.position_rotation),rotate(pos,add(key.rotation,key.position_rotation)));
   particles.push({position:center,scale,rotation:add(key.rotation,rot),alpha:clamp(particleAlpha(p,age,key.alpha),0,255),texture:textureAt(part,age),age})
  }
  return {particles,total}
 }
 function sample(doc,frame,solo=-1){
  const items=[];let budget=600,totalParticles=0,shownParticles=0,active=0;
  for(const p of doc.parts){
   if(solo>=0&&p.index!==solo)continue;
   const k=keyAt(p,frame);if(!k)continue;active++;
   if(p.kind==='Particle'){
    const r=particlesAt(p,frame,k,Math.min(192,budget));totalParticles+=r.total;shownParticles+=r.particles.length;budget-=r.particles.length;
    for(const v of r.particles)items.push({...v,kind:'Billboard',bill_type:p.bill_type,alpha_type:p.alpha_type,part:p.index})
   }else{
    items.push({...k,position:p.kind==='Custom mesh'?k.position:rotate(k.position,k.position_rotation),kind:p.kind,bill_type:p.bill_type,alpha_type:p.alpha_type,part:p.index,texture:textureAt(p,frame-p.keys[0].frame),mesh:p.mesh,points:p.points})
   }
  }
  return {items,active,totalParticles,shownParticles}
 }
 const math={keyAt,textureAt,rotate,particleAlpha,particlesAt,sample};
 if(typeof module!=='undefined'&&module.exports){module.exports=math;return}
 global.mountSfxPlayback=function(parent,id,baseline,getPending,newEffect=false){
  const generation=version,panel=el('details','card');parent.append(panel);
  panel.append(el('summary','','SFX rendered preview'),el('p','','Inspect a frozen native effect snapshot with textured billboards, sampled particles and mesh outlines. Scrub individual frames; preview speed is not game timing.'));
  const toolbar=el('div','toolbar'),source=select(newEffect?[['pending','Current new effect']]:[['original','Original effect'],['pending','Current queued edits']],newEffect?'pending':'original'),load=btn('Load playback snapshot',()=>loadSnapshot(),'primary');
  source.setAttribute('aria-label','Playback source');
  const play=btn('Play effect',()=>toggle()),step=btn('Next effect frame',()=>{stop();show(frame+1)}),reset=btn('Reset effect frame',()=>{stop();show(0)});
  const frameField=inp('',0,'number'),slider=inp('',0,'range'),speed=select([['15','15 fps'],['30','30 fps'],['60','60 fps']],'30'),solo=select([['-1','All parts']]),zoom=inp('',1,'range'),view=select([['orbit','Isometric'],['front','Front'],['top','Top']],'orbit'),loop=el('input');
  loop.type='checkbox';loop.checked=true;frameField.min=slider.min=0;frameField.step=slider.step=1;zoom.min=.2;zoom.max=4;zoom.step=.1;
  for(const [n,label] of [[frameField,'SFX preview frame'],[slider,'SFX playback scrubber'],[speed,'SFX preview speed'],[solo,'SFX solo part'],[zoom,'SFX preview zoom'],[view,'SFX preview camera'],[loop,'Loop preview']])n.setAttribute('aria-label',label);
  const status=el('div','note','Load an original or queued snapshot.'),report=el('div','meta'),canvas=el('canvas','mesh-canvas'),details=el('div','meta');
  canvas.width=760;canvas.height=440;canvas.setAttribute('aria-label','Rendered native SFX preview');canvas.style.width='100%';canvas.style.height='auto';canvas.style.background='#10151e';
  const controls=[source,load,play,step,reset,frameField,slider,speed,solo,zoom,view,loop];
  const toggleLabel=(n,label)=>put(el('label','scene-toggle'),n,el('span','',label));
  put(toolbar,source,load,play,reset,step,frameField,speed,solo,view,toggleLabel(loop,'Loop'));panel.append(toolbar,slider,put(el('div','toolbar'),el('small','','Preview zoom'),zoom),status,canvas,report,details);
  const ctx=canvas.getContext('2d');let doc=null,frame=0,playing=false,raf=0,busy=false,serial=0,images=new Map(),meshData=new Map(),extent=1;
  const alive=()=>generation===version&&panel.isConnected;
  function mark(){source.disabled=load.disabled=busy;for(const n of controls.slice(2))n.disabled=busy||!doc;play.textContent=playing?'Pause effect':'Play effect'}
  function stop(){playing=false;if(raf)cancelAnimationFrame(raf);raf=0;mark()}
  function clear(){stop();serial++;doc=null;images=new Map();meshData=new Map();canvas.dataset.ready='false';ctx.clearRect(0,0,canvas.width,canvas.height);report.replaceChildren();details.replaceChildren();mark()}
  source.onchange=clear;panel.ontoggle=()=>{if(!panel.open)stop()};
  function decode(text,T){const s=atob(text),b=new Uint8Array(s.length);for(let i=0;i<s.length;i++)b[i]=s.charCodeAt(i);return new T(b.buffer)}
  function sizeOf(d){
   let e=1;
   for(const p of d.parts)for(const k of p.keys){
    const a=Math.hypot(...k.position),s=Math.max(...k.scale.map(Math.abs));e=Math.max(e,a+2*s);
    if(p.particle){const q=p.particle,n=q.disappear_frames;
     const bound=Math.abs(q.position_variance)+Math.abs(q.position_variance_y)+n*Math.max(Math.abs(q.velocity_y_low),Math.abs(q.velocity_y_high),Math.abs(q.velocity_xz_low),Math.abs(q.velocity_xz_high))+n*(n-1)/2*Math.hypot(q.acceleration_x,q.acceleration_y,q.acceleration_z);
     e=Math.max(e,a+bound+Math.max(Math.abs(q.scale_x),Math.abs(q.scale_y))*2)}
   }
   return clamp(e,1,1000000)
  }
  async function loadSnapshot(){
   if(busy)return;clear();const seq=serial;busy=true;mark();status.textContent='Validating effect snapshot and loading native preview assets...';
   try{
    const req=source.value==='original'?{id,sha256:baseline.sha256,mode:'original',changes:[]}:getPending();
    if(!req)throw Error('Queue a keyframe, part or composition edit first.');
    const d=await api(newEffect?'/v2/sfx-create/playback':'/v2/sfx-playback/prepare',req);if(!alive()||seq!==serial)return;
    const loaded=new Map(),entries=Object.entries(d.textures);
    // Limit concurrent image requests; a failed local texture is reported, not synthesized.
    for(let i=0;i<entries.length;i+=8)await Promise.all(entries.slice(i,i+8).map(([name,digest])=>new Promise(resolve=>{
     const im=new Image();im.onload=()=>{loaded.set(name,im);resolve()};im.onerror=()=>resolve();
     im.src='/v2/sfx-playback/texture?'+new URLSearchParams({name,sha256:digest})
    })));
    if(!alive()||seq!==serial)return;
    images=loaded;doc=d;extent=sizeOf(d);meshData=new Map(Object.entries(d.meshes).map(([name,m])=>[name,m.objects.map(o=>({v:decode(o.vertices,Float32Array),i:decode(o.indices,Uint16Array)}))]));
    frameField.max=slider.max=d.max_frame;solo.replaceChildren(option('-1','All parts'),...d.parts.map(p=>option(String(p.index),p.index+' · '+p.kind+' · '+p.name)));solo.value='-1';
    status.textContent='Loaded '+d.mode+' snapshot | '+d.format+' | '+d.parts.length+' parts | '+images.size+'/'+entries.length+' textures decoded';
    const unavailable=d.parts.filter(p=>p.enabled&&p.asset_status!=='ready');
    details.replaceChildren(el('p','',d.note),el('small','mono','Snapshot SHA-256: '+d.preview_sha256),el('small','','Reload snapshot after changing queued edits.'));
    if(unavailable.length||images.size<entries.length)details.append(el('p','error',unavailable.length+' parts have unavailable or limited preview assets; '+(entries.length-images.size)+' texture downloads failed.'),...unavailable.slice(0,12).map(p=>el('small','','Part '+p.index+': '+p.asset_status)));
    for(const warning of d.warnings.slice(0,12))details.append(el('small','',warning));
    show(0);canvas.dataset.ready='true'
   }catch(e){if(alive()&&seq===serial){doc=null;err(status,e)}}finally{busy=false;if(alive())mark()}
  }
  function projection(){
   const [a,b]=view.value==='front'?[0,0]:view.value==='top'?[0,Math.PI/2]:[.55,.4],ca=Math.cos(a),sa=Math.sin(a),cb=Math.cos(b),sb=Math.sin(b),factor=canvas.height*.43/extent*Number(zoom.value);
   return {factor,point:v=>{const [x,y,z]=v;return [canvas.width/2+(x*ca+z*sa)*factor,canvas.height/2-(y*cb-(-x*sa+z*ca)*sb)*factor]}}
  }
  function paint(){
   if(!doc)return;
   const {factor,point}=projection(),r=sample(doc,frame,Number(solo.value));
   ctx.globalAlpha=1;ctx.globalCompositeOperation='source-over';ctx.fillStyle='#10151e';ctx.fillRect(0,0,canvas.width,canvas.height);
   ctx.strokeStyle='#324054';ctx.lineWidth=1;const origin=point([0,0,0]);for(const v of [[extent,0,0],[0,extent,0],[0,0,extent]]){const end=point(v);ctx.beginPath();ctx.moveTo(...origin);ctx.lineTo(...end);ctx.stroke()}
   let sprites=0,wire=0,missing=0,triangleBudget=9000;
   for(const item of r.items){
    if(item.alpha<=0||!item.position.every(Number.isFinite)||!item.scale.every(Number.isFinite))continue;
    ctx.save();ctx.globalAlpha=item.alpha/255;ctx.globalCompositeOperation=item.alpha_type===2?'lighter':'source-over';ctx.strokeStyle='#91d6ee';
    if(item.kind==='Billboard'){
     const im=images.get(item.texture);if(!im){missing++;ctx.restore();continue}
     const [sx,sy]=item.scale,angle=rad(item.rotation[2]),center=point(item.position);let a,b,c;
     if(item.bill_type===1||item.bill_type===3){
      const u=[Math.cos(angle)*sx*factor, -Math.sin(angle)*sx*factor],v=[Math.sin(angle)*sy*factor,Math.cos(angle)*sy*factor];
      a=[center[0]-u[0]-v[0],center[1]-u[1]-v[1]];b=[a[0]+2*u[0],a[1]+2*u[1]];c=[a[0]+2*v[0],a[1]+2*v[1]]
     }else{
      const convert=v=>add(item.position,item.bill_type===2?rotate(rotate(v,[0,0,item.rotation[2]]),[90,0,0]):rotate(v,item.rotation));
      a=point(convert([-sx,sy,0]));b=point(convert([sx,sy,0]));c=point(convert([-sx,-sy,0]))
     }
     if([...a,...b,...c].every(Number.isFinite)){ctx.setTransform(b[0]-a[0],b[1]-a[1],c[0]-a[0],c[1]-a[1],a[0],a[1]);ctx.drawImage(im,0,0,1,1);sprites++}
    }else if(item.kind==='Custom mesh'){
     const n=clamp((item.points||0)*2,0,128);if(n<2){missing++;ctx.restore();continue}
     const top=[],bottom=[],transform=v=>point(add(item.position,rotate(v,item.bill_type===2?[90,0,item.rotation[2]]:item.rotation)));
     for(let i=0;i<=n;i++){const a=rad(Math.floor(360/n)*i);top.push(transform([Math.sin(a)*item.scale[0],item.scale[1],Math.cos(a)*item.scale[0]]));bottom.push(transform([Math.sin(a)*item.scale[2],0,Math.cos(a)*item.scale[2]]))}
     ctx.beginPath();for(let i=0;i<n;i++){ctx.moveTo(...top[i]);ctx.lineTo(...top[i+1]);ctx.moveTo(...bottom[i]);ctx.lineTo(...bottom[i+1]);ctx.moveTo(...top[i]);ctx.lineTo(...bottom[i])}ctx.stroke();wire++;
    }else if(item.kind==='Mesh'){
     const objs=meshData.get(item.mesh);if(!objs){missing++;ctx.restore();continue}
     ctx.beginPath();
     for(const o of objs){const points=[];for(let i=0;i<o.v.length;i+=5)points.push(point(add(item.position,rotate([o.v[i]*item.scale[0],o.v[i+1]*item.scale[1],o.v[i+2]*item.scale[2]],item.rotation))));
      for(let i=0;i+2<o.i.length&&triangleBudget>0;i+=3,triangleBudget--){const a=points[o.i[i]],b=points[o.i[i+1]],c=points[o.i[i+2]];if(a&&b&&c){ctx.moveTo(...a);ctx.lineTo(...b);ctx.lineTo(...c);ctx.closePath()}}}
     ctx.stroke();wire++
    }
    ctx.restore()
   }
   canvas.dataset.sprites=String(sprites);canvas.dataset.wireframes=String(wire);canvas.dataset.particles=String(r.shownParticles);canvas.dataset.frame=String(frame);
   report.textContent='Frame '+frame+' / '+doc.max_frame+' | '+r.active+' active parts | '+sprites+' textured sprites | '+wire+' mesh outlines | '+r.shownParticles+'/'+r.totalParticles+' sampled particles'+(missing?' | '+missing+' unresolved draw items':'')+(triangleBudget===0?' | mesh triangle budget reached':'');
  }
  function show(n){if(!doc)return;frame=clamp(Math.floor(Number(n)||0),0,doc.max_frame);frameField.value=slider.value=String(frame);paint()}
  function toggle(){
   if(!doc)return;if(playing){stop();return}if(frame===doc.max_frame)show(0);
   playing=true;mark();let prior=performance.now(),carry=0;
   const tick=now=>{if(!alive()||!panel.open||!playing){stop();return}carry+=Math.min(250,now-prior);prior=now;const interval=1000/Number(speed.value);if(carry>=interval){const count=Math.floor(carry/interval);carry-=count*interval;let next=frame+count;if(next>doc.max_frame){if(loop.checked)next%=doc.max_frame+1;else{show(doc.max_frame);stop();return}}show(next)}raf=requestAnimationFrame(tick)};raf=requestAnimationFrame(tick)
  }
  slider.oninput=()=>{stop();show(slider.value)};frameField.onchange=()=>{stop();show(frameField.value)};solo.onchange=paint;zoom.oninput=paint;view.onchange=paint;
  mark()
 };
})(typeof window!=='undefined'?window:globalThis);
