window.openMotionEffects=async function(domain){
 const v=version,w=el('div','wrap');$('content').append(w);const fx=domain==='effects';
 title(w,fx?'Effects & particles':'Models & animations',fx?'Native SFX parts, particle parameters and editable keyframes. The timeline is schematic; the native game remains the rendering authority.':'Browse actual model, skeleton and animation files. Inspect hierarchy and edit supported motion speed and translation keys; model materials have bounded draft edits; export static OBJ/MTL geometry with materials and collision references; bounded native static scale/translation authoring supports individual LODs, collision and topology-matched affine OBJ transforms; review-only topology replacement supports a restricted static-object subset.');
 const bar=el('div','toolbar'),q=inp('Find native asset');q.classList.add('grow');const kind=select(fx?[['.sfx','SFX effects']]:[['.ani','Animations'],['.chr','Skeletons'],['.o3d','3D models']],fx?'.sfx':'.ani');
 const split=el('div','split'),left=el('div','pane'),right=el('div','pane');w.append(bar,split);put(split,left,right);
 let page=1,req=0,current=null;
 async function load(){if(!confirmLeave())return;dirty=false;const t=++req;left.replaceChildren(el('div','meta muted','Searching native assets...'));right.replaceChildren(el('div','meta muted','Select an asset.'));
  try{const j=await api('/v2/files?'+new URLSearchParams({root:'Client',q:(q.value+' '+kind.value).trim(),page,limit:80}));if(v!==version||t!==req)return;left.replaceChildren(el('div','pane-head',fmt(j.total)+' matching files'));const l=el('div','list');left.append(l);for(const x of j.rows){const b=btn('',()=>open(x.id,x.extension),'file-row');put(b,el('strong','',x.name),el('small','mono',x.folder));l.append(b)}
   const f=el('div','toolbar');put(f,btn('Previous',()=>{page--;load()}),el('small','',page+' / '+Math.max(1,Math.ceil(j.total/80))),btn('Next',()=>{page++;load()}));f.firstChild.disabled=page<=1;f.lastChild.disabled=page*80>=j.total;left.append(f)
  }catch(e){err(left,e)}
 }
 function numberField(parent,name,value,fn,step='.001'){const f=el('div','field'),i=inp('',value,'number');i.step=step;i.onchange=()=>{if(i.value!==''&&Number.isFinite(Number(i.value)))fn(Number(i.value))};put(f,el('label','',name),i);parent.append(f)}
 async function open(id,extension){if(!confirmLeave())return;dirty=false;const t=++req;current=id;right.replaceChildren(el('div','meta muted','Reading native asset...'));
  try{if(extension==='.o3d'){right.replaceChildren(el('div','pane-head',id.split('/').pop()));await window.mountModelViewer(right,id);return}
   const d=await api('/v2/motion-fx?'+new URLSearchParams({id}));if(v!==version||t!==req)return;const body=el('div','meta');right.replaceChildren(el('div','pane-head',id.split('/').pop()),body);body.append(el('small','mono',d.format+' | '+d.sha256.slice(0,16)));
   let changes=extension==='.sfx'?[]:{},structure=[],compositionDirty=false,compositionOps=[],compositionRefresh=()=>{};
   const save=btn('Save native review draft',async()=>{try{const j=await api('/v2/motion-fx/draft',{id,sha256:d.sha256,changes:extension==='.sfx'?[...changes,...structure]:changes});dirty=false;toast('Native draft '+j.id+' saved');navigate('drafts')}catch(e){toast(e.message)}},'primary');save.disabled=true;
   function mark(){const local=Array.isArray(changes)?changes.length+structure.length>0:Object.keys(changes).length>0;dirty=local||compositionDirty;save.disabled=!local||compositionDirty;compositionRefresh()}
   if(extension==='.ani'||extension==='.chr'){
    body.append(el('h3','',d.bone_count+' bones'+(d.frames?' | '+d.frames+' frames':'')));
    if(extension==='.ani'){numberField(body,'Native frame advance',d.speed,x=>{if(x===d.speed)delete changes.speed;else changes.speed=x;mark()});body.append(el('p','','Frame-advance edits affect animation timing; game testing is required. Existing hit and sound events are preserved.'));
     const row=el('div','toolbar'),bone=select(d.bones.map((b,i)=>[String(i),b.name+(b.animated?'':' (static)')])),frame=inp('Frame',0,'number'),keyBox=el('div','fields');frame.min=0;frame.max=d.frames-1;frame.step=1;
     const inspect=btn('Inspect animation key',async()=>{try{const a=await api('/v2/motion-fx/key?'+new URLSearchParams({id,bone:bone.value,frame:frame.value}));if(v!==version||current!==id)return;keyBox.replaceChildren();const b=a.bone,f=a.frame;const existing=changes.keys?.find(k=>k.bone===b&&k.frame===f);const values=[...(existing?.translation||a.translation)],q=[...(existing?.quaternion||a.quaternion)],qbox=el('div','fields');
      const sync=()=>{const keys=(changes.keys||[]).filter(k=>k.bone!==b||k.frame!==f),k={bone:b,frame:f};if(values.some((x,j)=>x!==a.translation[j]))k.translation=values.slice();if(q.some((x,j)=>x!==a.quaternion[j]))k.quaternion=q.slice();if(Object.keys(k).length>2)keys.push(k);if(keys.length)changes.keys=keys;else delete changes.keys;mark()};
      for(let i=0;i<3;i++)numberField(keyBox,['X translation','Y translation','Z translation'][i],values[i],value=>{values[i]=value;sync()});
      const renderQ=()=>{qbox.replaceChildren();for(let i=0;i<4;i++)numberField(qbox,['X quaternion','Y quaternion','Z quaternion','W quaternion'][i],q[i],value=>{q[i]=value;sync()})};renderQ();
      keyBox.append(qbox,btn('Normalize quaternion',()=>{const n=Math.hypot(...q);if(!n||!Number.isFinite(n)){toast('Zero or invalid quaternion');return}for(let i=0;i<4;i++)q[i]/=n;renderQ();sync()}),el('small','','Rotation must be a unit quaternion. Normalize explicitly before saving.'));
     }catch(e){toast(e.message)}});put(row,bone,frame,inspect);body.append(row,keyBox);
     const event=el('details');event.append(el('summary','','Hit / sound event records ('+d.events.length+')'));const t=el('table','data-table');for(const x of d.events)t.append(put(el('tr'),el('td','','Frame '+x.frame),el('td','','Flags '+x.flags+' | sound '+x.sound)));event.append(t);body.append(event)
    }
    const hierarchy=el('details');hierarchy.open=true;hierarchy.append(el('summary','','Bone hierarchy'));const t=el('table','data-table');d.bones.forEach((b,i)=>t.append(put(el('tr'),el('td','',i+' '+b.name),el('td','',b.parent<0?'Root':'Parent '+d.bones[b.parent].name))));hierarchy.append(t);body.append(hierarchy);if(extension==='.ani')body.append(save);else{
      const ap=el('div','meta');body.append(ap);ap.append(el('h3','','Equipment attachment offsets'),el('p','','Edit the native local X/Y/Z offsets. Bone identity, rotations, inverse-bind matrices and events are locked.'));
      try{const a=await api('/v2/attachments?'+new URLSearchParams({id}));if(v!==version||current!==id)return;
       if(!a.attachments.length){ap.append(el('div','note','No named native equipment attachment bones in this skeleton.'));return}
       let pending={};const pick=select(a.attachments.map(x=>[x.name,x.name+' / '+x.bone])),grid=el('div','fields');
       const saveAttachment=btn('Save attachment review draft',async()=>{try{const d=await api('/v2/attachments/draft',{id,sha256:a.sha256,changes:Object.entries(pending).map(([name,translation])=>({name,translation}))});dirty=false;toast('Attachment draft '+d.id+' saved');navigate('drafts')}catch(e){toast(e.message)}},'primary');saveAttachment.disabled=true;
       function showAttachment(){grid.replaceChildren();const x=a.attachments.find(x=>x.name===pick.value);const val=[...(pending[x.name]||x.translation)];for(let k=0;k<3;k++)numberField(grid,'Local '+['X','Y','Z'][k],val[k],value=>{val[k]=value;if(val.every((n,i)=>n===x.translation[i]))delete pending[x.name];else pending[x.name]=val.slice();dirty=Object.keys(pending).length>0;saveAttachment.disabled=!dirty})}
       pick.onchange=showAttachment;ap.append(pick,grid,saveAttachment);showAttachment()
      }catch(e){err(ap,e)}
     }
   }else{
    body.append(el('h3','',d.part_count+' parts | '+d.key_count+' keyframes'));const choose=select(d.parts.map(p=>[String(p.index),p.index+' '+p.kind+' - '+p.name])),pane=el('div','meta');const structPane=el('div','card'),structList=el('div'),structBar=el('div','toolbar');
    structPane.append(el('h3','','Effect structure'),el('p','','Duplicate or remove native parts and keyframes. Queued edits use original record identities; review exact bytes before application.'),structBar,structList);
    function structural(op,part,key,frame){const entry={operation:op,part};if(op==='create_part')entry.duration=frame;else{if(key!==undefined)entry.key=key;if(frame!==undefined)entry.frame=frame;}
      if(structure.some(x=>JSON.stringify(x)===JSON.stringify(entry))){toast('This operation is already queued');return}
      if(op==='delete_part'&&(changes.some(x=>x.part===part)||structure.some(x=>x.part===part))){toast('Remove other edits to this part before deleting it');return}
      if(structure.some(x=>x.part===part&&x.operation==='delete_part')){toast('This part is queued for deletion');return}
      structure.push(entry);renderStructure();mark()
    }
    function renderStructure(){structList.replaceChildren();for(let i=0;i<structure.length;i++){const x=structure[i];structList.append(put(el('div','toolbar'),el('small','',x.operation.replaceAll('_',' ')+' | Part '+x.part+(x.key===undefined?'':' / Key '+x.key)+(x.frame===undefined?'':' -> Frame '+x.frame)+(x.duration===undefined?'':' | Duration '+x.duration)),btn('Remove operation',()=>{structure.splice(i,1);renderStructure();mark()})))}if(!structure.length)structList.append(el('small','','No structural edits queued.'))}
    const duration=inp('New part frames',30,'number');duration.min=1;duration.max=65535;duration.step=1;put(structBar,duration,btn('Create part from asset reference',()=>{const n=Number(duration.value);if(!Number.isInteger(n)||n<1||n>65535){toast('Enter 1–65535 frames');return}structural('create_part',Number(choose.value),undefined,n)}),btn('Duplicate part',()=>structural('duplicate_part',Number(choose.value))),btn('Delete part',()=>structural('delete_part',Number(choose.value))),btn('Undo structural edit',()=>{structure.pop();renderStructure();mark()}));
    const result=el('div','meta'),previewBtn=btn('Validate and preview queued effect',async()=>{
      const pending=[...changes,...structure];if(!pending.length){toast('Queue an effect edit first');return}
      previewBtn.disabled=true;result.replaceChildren(el('small','','Reading validated draft...'));
      try{const j=await api('/v2/motion-fx/preview',{id,sha256:d.sha256,changes:pending});if(v!==version||current!==id)return;
       result.replaceChildren(el('h3','','Validated effect preview'),el('p','',j.part_count+' parts | '+j.key_count+' keyframes | '+j.format),el('small','','Native record preview only. Playback in Neuz is a separate test.'));
       const pick=select(j.parts.map(p=>[String(p.index),p.index+' '+p.kind+' ? '+p.name])),detail=el('div','meta');
       function show(){detail.replaceChildren();const p=j.parts[Number(pick.value)];if(!p)return;detail.append(el('small','',p.texture));const table=el('table','data-table');table.append(put(el('tr'),el('th','','Frame'),el('th','','Position'),el('th','','Scale'),el('th','','Alpha')));for(const k of p.keys)table.append(put(el('tr'),el('td','',String(k.frame)),el('td','',k.position.map(n=>Number(n.toFixed(3))).join(', ')),el('td','',k.scale.map(n=>Number(n.toFixed(3))).join(', ')),el('td','',String(k.alpha))));detail.append(table)}
       pick.onchange=show;result.append(pick,detail);show()
      }catch(e){err(result,e)}finally{previewBtn.disabled=false}
    });body.append(choose,structPane,pane,previewBtn,result,save);renderStructure();
    const edit=(id,value)=>{if(structure.some(x=>x.part===id.part&&x.operation==='delete_part')){toast('This part is queued for deletion');return}const field=x=>'key'in x?'key:'+x.key:'properties'in x?'properties':'particle';changes=changes.filter(x=>x.part!==id.part||field(x)!==field({...id,...value}));if(value)changes.push({...id,...value});mark()};
    function part(){pane.replaceChildren();const p=d.parts[Number(choose.value)];if(!p)return;pane.append(el('small','','Asset: '+p.texture+' | '+p.texture_frames+' frames'));
     const props=el('div','fields'),pending=changes.find(x=>x.part===p.index&&x.properties)?.properties||{},pf={...pending};
     for(const [k,val] of Object.entries(p.properties||{}))numberField(props,k.replaceAll('_',' '),pf[k]??val,x=>{if(x===val)delete pf[k];else pf[k]=x;edit({part:p.index,properties:{}},{properties:{...pf}});if(!Object.keys(pf).length){changes=changes.filter(c=>c.part!==p.index||!c.properties);mark()}},'1');
     pane.append(el('h3','','Native part properties'),props,el('small','','Texture frame count cannot exceed the existing sequence; the original asset reference is preserved.'));
     if(p.particle){const grid=el('div','fields'),old=changes.find(x=>x.part===p.index&&x.particle)?.particle||{},fields={...old};for(const [k,val] of Object.entries(p.particle))numberField(grid,k.replaceAll('_',' '),fields[k]??val,x=>{if(x===val)delete fields[k];else fields[k]=x;edit({part:p.index},Object.keys(fields).length?{particle:{...fields}}:null)},p.particle_spans?.[k]?.[1]==='f'?'0.001':'1');pane.append(el('h3','','Particle emission and transform parameters'),grid)}
     const timeline=el('div','effect-timeline'),max=Math.max(1,...p.keys.map(x=>x.frame));for(const k of p.keys){const marker=btn(String(k.frame),()=>{keySelect.value=String(k.index);key()});marker.style.left=(k.frame/max*92)+'%';timeline.append(marker)}
     const keySelect=select(p.keys.map(k=>[String(k.index),'Frame '+k.frame])),keyPane=el('div','fields');pane.append(el('h3','','Keyframe timeline'),timeline,keySelect,keyPane);
     function key(){keyPane.replaceChildren();const k=p.keys[Number(keySelect.value)];if(!k)return;const f=clone(changes.find(x=>x.part===p.index&&x.key===k.index)?.fields||{});
      const ops=el('div','toolbar'),frame=inp('New frame',Math.min(65535,Math.max(...p.keys.map(k=>k.frame))+1),'number');frame.min=0;frame.max=65535;frame.step=1;
      put(ops,frame,btn('Duplicate key at frame',()=>{const n=Number(frame.value);if(!Number.isInteger(n)||n<0||n>65535){toast('Enter a frame from 0 to 65535');return}structural('duplicate_key',p.index,k.index,n)}),btn('Delete key',()=>structural('delete_key',p.index,k.index)));keyPane.append(ops);
      for(const prop of ['position','position_rotation','scale','rotation']){const arr=[...(f[prop]||k[prop])];for(let i=0;i<3;i++)numberField(keyPane,prop.replaceAll('_',' ')+' '+['X','Y','Z'][i],arr[i],x=>{arr[i]=x;if(arr.every((v,j)=>v===k[prop][j]))delete f[prop];else f[prop]=arr.slice();edit({part:p.index,key:k.index},Object.keys(f).length?{fields:clone(f)}:null)})}
      numberField(keyPane,'Alpha',f.alpha??k.alpha,x=>{if(x===k.alpha)delete f.alpha;else f.alpha=x;edit({part:p.index,key:k.index},Object.keys(f).length?{fields:clone(f)}:null)},'1')
     }keySelect.onchange=key;key()
    }choose.onchange=part;part();
    window.mountSfxComposition(body,id,d,()=>changes.length+structure.length===0,(flag,ops)=>{
     compositionDirty=flag;compositionOps=ops||[];choose.disabled=flag;structPane.inert=pane.inert=flag;previewBtn.disabled=flag;mark()
    }).then(refresh=>{if(typeof refresh==='function'){compositionRefresh=refresh;refresh()}});
    window.mountSfxPlayback(body,id,d,()=>compositionOps.length?{id,sha256:d.sha256,mode:'composition',changes:clone(compositionOps)}:(changes.length+structure.length?{id,sha256:d.sha256,mode:'edits',changes:clone([...changes,...structure])}:null))
   }
  }catch(e){err(right,e)}
 }
 q.onkeydown=e=>{if(e.key==='Enter'){page=1;load()}};kind.onchange=()=>{page=1;load()};put(bar,q,kind,btn('Search',()=>{page=1;load()},'primary'));load()
};
