/* Native V5 visual layout editing. Draft-only, token-preserving exports. */
window.openLayoutEditor=async function(root){
 const generation=version;
 const w=el('div');root.append(w);title(w,'UI layout editor','Edit native V5 geometry and English labels. Preview reconstructs native resource frames, client offsets and button states. Runtime C++ drawing and Neuz remain the authority.');
 const status=el('div','note','Loading native resources...');w.append(status);
 let index,hash;try{const j=await api('/v2/ui');if(version!==generation)return;index=j.rows;hash=j.sha256;status.textContent=fmt(index.length)+' native applet records | '+fmt(j.controls)+' controls | Client and Source paired export | Server copy untouched.'}catch(e){err(status,e);return}
 const edits=new Map(),originals=new Map(),working=new Map(),appearances=new Map(),skins=new Map();let active=null,selected=null,zoom=1,snap=1,showTextures=true,showGuides=true,undo=[],redo=[],loadToken=0,paintToken=0;
 const toolbar=el('div','toolbar'),search=inp('Find window by ID or title'),zoomSelect=select([['.75','75%'],['1','100%'],['1.25','125%'],['1.5','150%'],['2','200%']],'1'),snapSelect=select([['1','1 px'],['4','4 px'],['8','8 px'],['16','16 px']],'1');
 const textureToggle=btn('Textures on',()=>{showTextures=!showTextures;textureToggle.textContent=showTextures?'Textures on':'Textures off';paint()});
 const guideToggle=btn('Edit guides on',()=>{showGuides=!showGuides;guideToggle.textContent=showGuides?'Edit guides on':'Clean preview';paint()});const stateSelect=select([['idle','Normal'],['hover','Hover'],['pressed','Pressed'],['disabled','Disabled'],['checked','Checked']],'idle');stateSelect.setAttribute('aria-label','Native button state');stateSelect.onchange=()=>paint();
 const undoBtn=btn('Undo',()=>history(false)),redoBtn=btn('Redo',()=>history(true));
 const validate=btn('Validate',async()=>action(false)),save=btn('Save paired draft',async()=>action(true),'primary');
 const changes=el('small','','0 changes');put(toolbar,undoBtn,redoBtn,el('small','','Zoom'),zoomSelect,el('small','','Grid'),snapSelect,textureToggle,guideToggle,el('small','','Button state'),stateSelect,el('span','spacer'),changes,validate,save);w.append(toolbar);
 zoomSelect.onchange=()=>{zoom=Number(zoomSelect.value);paint()};snapSelect.onchange=()=>snap=Number(snapSelect.value);
 const grid=el('div','ui-layout'),left=el('div','pane'),center=el('div','pane'),right=el('div','pane');const titleBar=el('div','pane-head','Select a window'),canvas=el('div','ui-canvas-wrap'),previewInfo=el('div','native-ui-evidence'),inspector=el('div','inspector'),appletList=el('div','ui-list');
 search.style.margin='10px';search.style.width='calc(100% - 20px)';put(left,el('div','pane-head','Native windows'),search,appletList);put(center,titleBar,previewInfo,canvas);put(right,el('div','pane-head','Properties'),inspector);put(grid,left,center,right);w.append(grid);w.append(el('p','','Drag a selected control to move it, or drag its bottom-right handle to resize. Clean preview hides editor outlines. Resource-local coordinates are preserved; framed applet client origin and tile rounding are applied only in preview. Runtime-only controls are identified in guides; no live game rendering is claimed.'));
 function app(){return active?working.get(active):null}
 function object(a,key){return a.key===key?a:a.controls.find(c=>c.key===key)}
 function mark(){
  edits.clear();for(const [key,a] of working){const before=originals.get(key);const p={key};for(const k of ['title','width','height'])if(a[k]!==before[k])p[k]=a[k];if(Object.keys(p).length>1)edits.set(key,p);
   for(let i=0;i<a.controls.length;i++){const c=a.controls[i],o=before.controls[i],p={key:c.key};if(c.title!==o.title)p.title=c.title;if(JSON.stringify(c.rect)!==JSON.stringify(o.rect))p.rect=c.rect.slice();if(Object.keys(p).length>1)edits.set(c.key,p)}}
  changes.textContent=edits.size+' changed records';dirty=edits.size>0;undoBtn.disabled=!undo.length;redoBtn.disabled=!redo.length;validate.disabled=save.disabled=!edits.size
 }
 function update(key,field,value){
  const a=app();if(!a)return;const obj=object(a,key),old=clone(obj[field]);if(JSON.stringify(old)===JSON.stringify(value))return;
  if(field==='rect'&&(!Array.isArray(value)||value.length!==4||!value.every(Number.isInteger)||value[0]>=value[2]||value[1]>=value[3])){toast('Rectangle must have positive size');paint();return}
  if((field==='width'||field==='height')&&(!Number.isInteger(value)||value<16||value>4096)){toast('Window size must be 16-4096 pixels');paint();return}
  obj[field]=clone(value);undo.push({app:active,key,field,before:old,after:clone(value)});redo=[];mark();paint()
 }
 function history(forward){const from=forward?redo:undo,to=forward?undo:redo;const h=from.pop();if(!h)return;const a=working.get(h.app);object(a,h.key)[h.field]=clone(forward?h.after:h.before);to.push(h);active=h.app;selected=h.key;mark();list();paint()}
 function list(){const q=search.value.toLowerCase();appletList.replaceChildren();for(const x of index){if(q&&!(x.id+' '+x.title).toLowerCase().includes(q))continue;const b=btn('',()=>open(x.key),'file-row'+(x.key===active?' selected':''));put(b,el('strong','',x.title||x.id),el('small','mono',x.key+' | '+x.width+' x '+x.height+' | '+x.count));appletList.append(b)}}
 async function open(key){const token=++loadToken;try{if(!working.has(key)){const j=await api('/v2/ui/applet?'+new URLSearchParams({key}));if(j.sha256!==hash)throw Error('Native UI changed; reopen editor');originals.set(key,clone(j.applet));working.set(key,clone(j.applet));appearances.set(key,j.appearance)}if(version!==generation||token!==loadToken)return;active=key;selected=key;list();paint()}catch(e){toast(e.message)}}
 function fitField(label,value,change,type='number'){const f=el('div','field');put(f,el('label','',label));const i=inp('',value,type);i.onchange=()=>change(type==='number'?Number(i.value):i.value);f.append(i);return f}
 function props(){
  inspector.replaceChildren();const a=app();if(!a)return;const obj=object(a,selected)||a,isApp=obj===a;put(inspector,el('h3','',obj.id),el('small','mono',isApp?obj.key:obj.type+' ? '+obj.key),el('p','',obj.texture||'No texture'));
  const m=appearances.get(active);if(isApp&&m){inspector.append(el('p','','Native client inset: '+m.insets.join(', ')+' (L, T, R, B)'));if(m.effective_record&&m.effective_record!==a.key)inspector.append(el('div','note','Earlier resource definition. Native numeric ID '+m.numeric_id+' resolves to '+m.effective_record+'.'))}else if(m){const d=m.controls.find(c=>c.key===obj.key);if(d)inspector.append(el('small','',d.origin==='client'?'Client-relative native coordinates':'Window-relative docking coordinates'),el('small','',d.runtime?'Runtime-dependent control; content not simulated.':d.sprite?d.sprite.frames+' native sprite states, '+d.sprite.frame_width+' x '+d.sprite.height+' px':'Native resource control'))}
  const field=el('div','fields');
  if(isApp){put(field,fitField('Width',a.width,v=>update(a.key,'width',v)),fitField('Height',a.height,v=>update(a.key,'height',v)))}
  else{const [x,y,r,b]=obj.rect,ww=r-x,hh=b-y;put(field,fitField('X',x,v=>update(obj.key,'rect',[v,y,v+ww,b])),fitField('Y',y,v=>update(obj.key,'rect',[x,v,r,v+hh])),fitField('Width',ww,v=>update(obj.key,'rect',[x,y,x+v,b])),fitField('Height',hh,v=>update(obj.key,'rect',[x,y,r,y+v])));
   if(!(0<=x&&x<r&&r<=a.width&&0<=y&&y<b&&b<=a.height))inspector.append(el('p','error','Outside window bounds. Existing native exceptions are retained until changed.'));
  }inspector.append(field);const t=fitField('English title / label',obj.title,v=>update(obj.key,'title',v),'text');t.style.marginTop='12px';inspector.append(t);inspector.append(el('p','mono','Style: '+obj.style+' ? Tile: '+obj.tile));
  inspector.append(el('h2','','Controls'));const all=btn('Window properties',()=>{selected=a.key;paint()},'file-row'+(selected===a.key?' selected':''));inspector.append(all);for(const c of a.controls){const b=btn('',()=>{selected=c.key;paint()},'file-row'+(selected===c.key?' selected':''));put(b,el('strong','',c.id),el('small','',c.title||c.type));inspector.append(b)}
 }
 function effectiveSize(a,m){return m.tiled?[Math.ceil(a.width/16)*16,Math.ceil(a.height/16)*16]:[a.width,a.height]}
 function spriteFrame(frames){const state=stateSelect.value;if(frames===6)return {idle:1,hover:0,pressed:3,disabled:4,checked:3}[state];return {idle:1,hover:0,pressed:2,disabled:3,checked:2}[state]}
 function spriteImage(name,frames,state){const im=el('img','native-sprite');im.alt='';im.draggable=false;im.src='/v2/ui/sprite?'+new URLSearchParams({name,frames,state});return im}
 function nativeSkin(a,m,im,token){
  if(!showTextures)return;
  const rects={};const before=originals.get(active);for(let i=0;i<a.controls.length;i++)if(JSON.stringify(a.controls[i].rect)!==JSON.stringify(before.controls[i].rect))rects[a.controls[i].key]=a.controls[i].rect;
  const body={key:a.key,sha256:hash,width:a.width,height:a.height,rects},key=JSON.stringify(body);
  let promise=skins.get(key);if(!promise){promise=api('/v2/ui/preview-skin',body);skins.set(key,promise);if(skins.size>24)skins.delete(skins.keys().next().value);promise.catch(()=>skins.delete(key))}
  promise.then(d=>{if(version!==generation||token!==paintToken||!im.isConnected)return;im.src=d.image;im.dataset.skinReady='true';if(d.warnings.length){previewInfo.append(el('small','error','Preview asset notes: '+d.warnings.join('; ')))}}).catch(e=>{if(version===generation&&token===paintToken)previewInfo.append(el('small','error',e.message))})
 }
 function paint(){
  const a=app(),m=appearances.get(active),token=++paintToken;if(!a||!m){canvas.replaceChildren(el('div','note','Choose a native applet.'));return}
  const [ww,hh]=effectiveSize(a,m),[il,it,ir,ib]=m.insets;
  titleBar.textContent=(a.title||a.id)+' | '+a.width+' x '+a.height+(ww!==a.width||hh!==a.height?' -> '+ww+' x '+hh+' native':'');
  previewInfo.replaceChildren(el('small','','Resource preview | client origin '+il+', '+it+' | '+m.font));
  if(m.duplicate_records.length>1)previewInfo.append(el('small','',m.effective_record===a.key?'Last-loaded definition for native ID '+m.numeric_id:'Earlier definition; native ID '+m.numeric_id+' resolves to '+m.effective_record));
  if(m.controls.some(c=>c.runtime))previewInfo.append(el('small','muted','Runtime-dependent content is not simulated.'));
  canvas.replaceChildren();const space=el('div','canvas-space');space.style.minWidth=Math.max(ww*zoom,260)+'px';space.style.minHeight=(hh*zoom+25)+'px';const wrapper=el('div');wrapper.style.width=ww*zoom+'px';wrapper.style.height=hh*zoom+'px';
  const win=el('div','game-window native-resource-window'+(showGuides?' guides':''));win.dataset.applet=a.key;win.dataset.clientOrigin=il+','+it;win.style.width=ww+'px';win.style.height=hh+'px';win.style.transform='scale('+zoom+')';
  const visual=el('div','native-visual');win.append(visual);
  if(showTextures){const skin=el('img','native-skin');skin.alt='';skin.draggable=false;visual.append(skin);nativeSkin(a,m,skin,token)}
  if(m.caption){const header=el('div','native-caption',a.title);header.style.left='10px';header.style.top='4px';visual.append(header);
   if(showTextures)m.chrome.forEach((name,i)=>{const im=spriteImage(name,4,1);im.style.left=(ww-7-m.chrome.length*16+i*16)+'px';im.style.top='5px';im.classList.add('native-chrome');visual.append(im)})}
  const hitLayer=el('div','native-hit-layer');win.append(hitLayer);
  if(showGuides){const area=el('div','native-client-guide');Object.assign(area.style,{left:il+'px',top:it+'px',width:Math.max(0,ww-il-ir)+'px',height:Math.max(0,hh-it-ib)+'px'});hitLayer.append(area)}
  win.onclick=e=>{if(e.target===win||e.target===hitLayer){selected=a.key;paint()}};
  for(let i=0;i<a.controls.length;i++){
   const c=a.controls[i],info=m.controls[i],[x,y,r,b]=c.rect,ox=info.origin==='client'?il:0,oy=info.origin==='client'?it:0;
   const rectStyle={left:(x+ox)+'px',top:(y+oy)+'px',width:Math.max(1,r-x)+'px',height:Math.max(1,b-y)+'px'};
   const drawn=el('div','native-control-visual'+(info.label==='fallback-button'?' native-fallback-button':''));drawn.dataset.control=c.key;Object.assign(drawn.style,rectStyle);visual.append(drawn);
   if(info.sprite&&showTextures){const im=spriteImage(info.sprite.name,info.sprite.frames,spriteFrame(info.sprite.frames));im.dataset.frame=String(spriteFrame(info.sprite.frames));drawn.append(im)}
   if(info.label!=='none'&&c.title){
    const text=el('span','native-label '+info.label,c.title);
    if(info.label==='choice')text.style.left=((info.sprite?.frame_width||14)+2)+'px';
    if(info.label==='text-button'&&((parseInt(c.style,16)&0x80)!==0))text.classList.add('native-nocenter');
    drawn.append(text)
   }
   if(!showGuides)continue;
   const invalid=r<=x||b<=y||x<0||y<0||x+ox<0||y+oy<0||r+ox>ww-(info.origin==='client'?ir:0)||b+oy>hh-(info.origin==='client'?ib:0);
   const node=el('div','game-control native-hit'+(selected===c.key?' selected':'')+(invalid?' invalid':'')+(info.runtime?' runtime':''));
   Object.assign(node.style,rectStyle);node.dataset.control=c.key;node.title=c.id+' | local '+c.rect.join(', ')+' | '+info.origin+' relative';
   if(info.runtime&&!c.title)node.append(el('small','native-runtime-guide',c.id));
   if(selected===c.key)node.append(el('div','handle'));
   node.onpointerdown=e=>{if(e.button!==0)return;e.preventDefault();e.stopPropagation();const resize=e.target.classList.contains('handle');selected=c.key;props();hitLayer.querySelectorAll('.native-hit.selected').forEach(n=>n.classList.remove('selected'));node.classList.add('selected');const start=[e.clientX,e.clientY],before=c.rect.slice();let next=before.slice();node.setPointerCapture(e.pointerId);
    node.onpointermove=p=>{if(!node.hasPointerCapture(p.pointerId))return;const dx=Math.round((p.clientX-start[0])/zoom/snap)*snap,dy=Math.round((p.clientY-start[1])/zoom/snap)*snap;
     next=resize?[before[0],before[1],Math.min(a.width,Math.max(before[0]+1,before[2]+dx)),Math.min(a.height,Math.max(before[1]+1,before[3]+dy))]:[Math.max(0,Math.min(a.width-(before[2]-before[0]),before[0]+dx)),Math.max(0,Math.min(a.height-(before[3]-before[1]),before[1]+dy)),0,0];
     if(!resize){next[2]=next[0]+before[2]-before[0];next[3]=next[1]+before[3]-before[1]}const moved={left:(next[0]+ox)+'px',top:(next[1]+oy)+'px',width:Math.max(1,next[2]-next[0])+'px',height:Math.max(1,next[3]-next[1])+'px'};Object.assign(node.style,moved);Object.assign(drawn.style,moved)};
    node.onpointerup=p=>{if(node.hasPointerCapture(p.pointerId))node.releasePointerCapture(p.pointerId);node.onpointermove=node.onpointerup=node.onpointercancel=null;if(JSON.stringify(next)===JSON.stringify(before))paint();else update(c.key,'rect',next)};node.onpointercancel=()=>paint()
   };
   hitLayer.append(node)
  }
  wrapper.append(win);space.append(wrapper);canvas.append(space);props()
 }
 async function action(exportDraft){if(!edits.size)return;const v=version;try{
   const body={sha256:hash,patches:[...edits.values()]};const j=await api(exportDraft?'/v2/ui/draft':'/v2/ui/validate',body);if(v!==version)return;
   if(exportDraft){toast('Paired UI draft '+j.id+' saved. Original unchanged.');status.textContent='Draft '+j.id+' created. Review its diff in Drafts & review.';dirty=false}
   else{status.textContent='Validation passed: '+j.applet_count+' applet records, '+j.control_count+' controls, '+j.changed_fields+' token changes. Original unchanged.';toast('Native layout validation passed')}
 }catch(e){toast(e.message);status.textContent=e.message}}
 search.oninput=list;list();mark();if(index.length)open(index[0].key);
};
