window.openMotionEffects=async function(domain){
 const v=version,w=el('div','wrap');$('content').append(w);const fx=domain==='effects';
 title(w,fx?'Effects & particles':'Models & animations',fx?'Native SFX parts, particle parameters and editable keyframes. The timeline is schematic; the native game remains the rendering authority.':'Browse actual model, skeleton and animation files. Inspect hierarchy and edit supported motion speed and translation keys; model materials have bounded draft edits; mesh topology remains preview-only.');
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
   let changes=extension==='.sfx'?[]:{};
   const save=btn('Save native review draft',async()=>{try{const j=await api('/v2/motion-fx/draft',{id,sha256:d.sha256,changes});dirty=false;toast('Native draft '+j.id+' saved');navigate('drafts')}catch(e){toast(e.message)}},'primary');save.disabled=true;
   function mark(){dirty=Array.isArray(changes)?changes.length>0:Object.keys(changes).length>0;save.disabled=!dirty}
   if(extension==='.ani'||extension==='.chr'){
    body.append(el('h3','',d.bone_count+' bones'+(d.frames?' | '+d.frames+' frames':'')));
    if(extension==='.ani'){numberField(body,'Native frame advance',d.speed,x=>{if(x===d.speed)delete changes.speed;else changes.speed=x;mark()});body.append(el('p','','Frame-advance edits affect animation timing; game testing is required. Existing hit and sound events are preserved.'));
     const row=el('div','toolbar'),bone=select(d.bones.map((b,i)=>[String(i),b.name+(b.animated?'':' (static)')])),frame=inp('Frame',0,'number'),keyBox=el('div','fields');frame.min=0;frame.max=d.frames-1;frame.step=1;
     const inspect=btn('Inspect translation key',async()=>{try{const a=await api('/v2/motion-fx/key?'+new URLSearchParams({id,bone:bone.value,frame:frame.value}));if(v!==version||current!==id)return;keyBox.replaceChildren();const b=a.bone,f=a.frame;const existing=changes.keys?.find(k=>k.bone===b&&k.frame===f);const values=[...(existing?.translation||a.translation)];
      for(let i=0;i<3;i++)numberField(keyBox,['X translation','Y translation','Z translation'][i],values[i],value=>{values[i]=value;const keys=(changes.keys||[]).filter(k=>k.bone!==b||k.frame!==f);if(values.some((x,j)=>x!==a.translation[j]))keys.push({bone:b,frame:f,translation:values.slice()});if(keys.length)changes.keys=keys;else delete changes.keys;mark()})
     }catch(e){toast(e.message)}});put(row,bone,frame,inspect);body.append(row,keyBox);
     const event=el('details');event.append(el('summary','','Hit / sound event records ('+d.events.length+')'));const t=el('table','data-table');for(const x of d.events)t.append(put(el('tr'),el('td','','Frame '+x.frame),el('td','','Flags '+x.flags+' | sound '+x.sound)));event.append(t);body.append(event)
    }
    const hierarchy=el('details');hierarchy.open=true;hierarchy.append(el('summary','','Bone hierarchy'));const t=el('table','data-table');d.bones.forEach((b,i)=>t.append(put(el('tr'),el('td','',i+' '+b.name),el('td','',b.parent<0?'Root':'Parent '+d.bones[b.parent].name))));hierarchy.append(t);body.append(hierarchy);if(extension==='.ani')body.append(save);else body.append(el('div','note','Skeleton preview only: inverse matrices and attachments are not rewritten.'));
   }else{
    body.append(el('h3','',d.part_count+' parts | '+d.key_count+' keyframes'));const choose=select(d.parts.map(p=>[String(p.index),p.index+' '+p.kind+' - '+p.name])),pane=el('div','meta');body.append(choose,pane,save);
    const edit=(id,value)=>{changes=changes.filter(x=>x.part!==id.part||('key'in x?x.key:-1)!==('key'in id?id.key:-1));if(value)changes.push({...id,...value});mark()};
    function part(){pane.replaceChildren();const p=d.parts[Number(choose.value)];if(!p)return;pane.append(el('small','','Texture: '+p.texture+' | '+p.texture_frames+' frames'));
     if(p.particle){const grid=el('div','fields'),old=changes.find(x=>x.part===p.index&&x.particle)?.particle||{},fields={...old};for(const [k,val] of Object.entries(p.particle))numberField(grid,k.replaceAll('_',' '),fields[k]??val,x=>{if(x===val)delete fields[k];else fields[k]=x;edit({part:p.index},Object.keys(fields).length?{particle:{...fields}}:null)},'1');pane.append(el('h3','','Particle emission'),grid)}
     const timeline=el('div','effect-timeline'),max=Math.max(1,...p.keys.map(x=>x.frame));for(const k of p.keys){const marker=btn(String(k.frame),()=>{keySelect.value=String(k.index);key()});marker.style.left=(k.frame/max*92)+'%';timeline.append(marker)}
     const keySelect=select(p.keys.map(k=>[String(k.index),'Frame '+k.frame])),keyPane=el('div','fields');pane.append(el('h3','','Keyframe timeline'),timeline,keySelect,keyPane);
     function key(){keyPane.replaceChildren();const k=p.keys[Number(keySelect.value)];if(!k)return;const f=clone(changes.find(x=>x.part===p.index&&x.key===k.index)?.fields||{});
      for(const prop of ['position','position_rotation','scale','rotation']){const arr=[...(f[prop]||k[prop])];for(let i=0;i<3;i++)numberField(keyPane,prop.replaceAll('_',' ')+' '+['X','Y','Z'][i],arr[i],x=>{arr[i]=x;if(arr.every((v,j)=>v===k[prop][j]))delete f[prop];else f[prop]=arr.slice();edit({part:p.index,key:k.index},Object.keys(f).length?{fields:clone(f)}:null)})}
      numberField(keyPane,'Alpha',f.alpha??k.alpha,x=>{if(x===k.alpha)delete f.alpha;else f.alpha=x;edit({part:p.index,key:k.index},Object.keys(f).length?{fields:clone(f)}:null)},'1')
     }keySelect.onchange=key;key()
    }choose.onchange=part;part()
   }
  }catch(e){err(right,e)}
 }
 q.onkeydown=e=>{if(e.key==='Enter'){page=1;load()}};kind.onchange=()=>{page=1;load()};put(bar,q,kind,btn('Search',()=>{page=1;load()},'primary'));load()
};
