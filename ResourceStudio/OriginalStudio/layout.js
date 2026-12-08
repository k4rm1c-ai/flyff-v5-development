/* Native V5 visual layout editing. Draft-only, token-preserving exports. */
window.openLayoutEditor=async function(root){
 const generation=version;
 const w=el('div');root.append(w);title(w,'UI layout editor','Edit native V5 geometry and English labels. Preview uses original textures; the game renderer remains the authority.');
 const status=el('div','note','Loading native resources?');w.append(status);
 let index,hash;try{const j=await api('/v2/ui');if(version!==generation)return;index=j.rows;hash=j.sha256;status.textContent=fmt(index.length)+' native applet records ? '+fmt(j.controls)+' controls ? Client and Source paired export ? Server copy untouched.'}catch(e){err(status,e);return}
 const edits=new Map(),originals=new Map(),working=new Map();let active=null,selected=null,zoom=1,snap=1,showTextures=true,undo=[],redo=[],loadToken=0;
 const toolbar=el('div','toolbar'),search=inp('Find window by ID or title'),zoomSelect=select([['.75','75%'],['1','100%'],['1.25','125%'],['1.5','150%'],['2','200%']],'1'),snapSelect=select([['1','1 px'],['4','4 px'],['8','8 px'],['16','16 px']],'1');
 const textureToggle=btn('Textures on',()=>{showTextures=!showTextures;textureToggle.textContent=showTextures?'Textures on':'Textures off';paint()});
 const undoBtn=btn('? Undo',()=>history(false)),redoBtn=btn('? Redo',()=>history(true));
 const validate=btn('Validate',async()=>action(false)),save=btn('Save paired draft',async()=>action(true),'primary');
 const changes=el('small','','0 changes');put(toolbar,undoBtn,redoBtn,el('small','','Zoom'),zoomSelect,el('small','','Grid'),snapSelect,textureToggle,el('span','spacer'),changes,validate,save);w.append(toolbar);
 zoomSelect.onchange=()=>{zoom=Number(zoomSelect.value);paint()};snapSelect.onchange=()=>snap=Number(snapSelect.value);
 const grid=el('div','ui-layout'),left=el('div','pane'),center=el('div','pane'),right=el('div','pane');const titleBar=el('div','pane-head','Select a window'),canvas=el('div','ui-canvas-wrap'),inspector=el('div','inspector'),appletList=el('div','ui-list');
 search.style.margin='10px';search.style.width='calc(100% - 20px)';put(left,el('div','pane-head','Native windows'),search,appletList);put(center,titleBar,canvas);put(right,el('div','pane-head','Properties'),inspector);put(grid,left,center,right);w.append(grid);w.append(el('p','','Drag a selected control to move it, or drag its bottom-right handle to resize. The window list includes alternate native applet definitions. Drafts preserve every unchanged byte, native flags, other languages and original theme assets.'));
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
  if((field==='width'||field==='height')&&(!Number.isInteger(value)||value<16||value>4096)){toast('Window size must be 16?4096 pixels');paint();return}
  obj[field]=clone(value);undo.push({app:active,key,field,before:old,after:clone(value)});redo=[];mark();paint()
 }
 function history(forward){const from=forward?redo:undo,to=forward?undo:redo;const h=from.pop();if(!h)return;const a=working.get(h.app);object(a,h.key)[h.field]=clone(forward?h.after:h.before);to.push(h);active=h.app;selected=h.key;mark();list();paint()}
 function list(){const q=search.value.toLowerCase();appletList.replaceChildren();for(const x of index){if(q&&!(x.id+' '+x.title).toLowerCase().includes(q))continue;const b=btn('',()=>open(x.key),'file-row'+(x.key===active?' selected':''));put(b,el('strong','',x.title||x.id),el('small','mono',x.key+' ? '+x.width+'?'+x.height+' ? '+x.count));appletList.append(b)}}
 async function open(key){const token=++loadToken;try{if(!working.has(key)){const j=await api('/v2/ui/applet?'+new URLSearchParams({key}));if(j.sha256!==hash)throw Error('Native UI changed; reopen editor');originals.set(key,clone(j.applet));working.set(key,clone(j.applet))}if(version!==generation||token!==loadToken)return;active=key;selected=key;list();paint()}catch(e){toast(e.message)}}
 function fitField(label,value,change,type='number'){const f=el('div','field');put(f,el('label','',label));const i=inp('',value,type);i.onchange=()=>change(type==='number'?Number(i.value):i.value);f.append(i);return f}
 function props(){
  inspector.replaceChildren();const a=app();if(!a)return;const obj=object(a,selected)||a,isApp=obj===a;put(inspector,el('h3','',obj.id),el('small','mono',isApp?obj.key:obj.type+' ? '+obj.key),el('p','',obj.texture||'No texture'));
  const field=el('div','fields');
  if(isApp){put(field,fitField('Width',a.width,v=>update(a.key,'width',v)),fitField('Height',a.height,v=>update(a.key,'height',v)))}
  else{const [x,y,r,b]=obj.rect,ww=r-x,hh=b-y;put(field,fitField('X',x,v=>update(obj.key,'rect',[v,y,v+ww,b])),fitField('Y',y,v=>update(obj.key,'rect',[x,v,r,v+hh])),fitField('Width',ww,v=>update(obj.key,'rect',[x,y,x+v,b])),fitField('Height',hh,v=>update(obj.key,'rect',[x,y,r,y+v])));
   if(!(0<=x&&x<r&&r<=a.width&&0<=y&&y<b&&b<=a.height))inspector.append(el('p','error','Outside window bounds. Existing native exceptions are retained until changed.'));
  }inspector.append(field);const t=fitField('English title / label',obj.title,v=>update(obj.key,'title',v),'text');t.style.marginTop='12px';inspector.append(t);inspector.append(el('p','mono','Style: '+obj.style+' ? Tile: '+obj.tile));
  inspector.append(el('h2','','Controls'));const all=btn('Window properties',()=>{selected=a.key;paint()},'file-row'+(selected===a.key?' selected':''));inspector.append(all);for(const c of a.controls){const b=btn('',()=>{selected=c.key;paint()},'file-row'+(selected===c.key?' selected':''));put(b,el('strong','',c.id),el('small','',c.title||c.type));inspector.append(b)}
 }
 function textureStyle(node,name,tile){if(!showTextures||!name)return;const url='/v2/texture?'+new URLSearchParams({name});node.style.backgroundImage='url("'+url+'")';node.style.backgroundRepeat=tile===1?'repeat':'no-repeat';node.style.backgroundSize=tile===1?'auto':'100% 100%'}
 function paint(){
  const a=app();if(!a){canvas.replaceChildren(el('div','note','Choose a native applet.'));return}
  titleBar.textContent=(a.title||a.id)+' ? '+a.width+' ? '+a.height;
  canvas.replaceChildren();const space=el('div','canvas-space');space.style.minWidth=Math.max(a.width*zoom,260)+'px';space.style.minHeight=(a.height*zoom+25)+'px';const wrapper=el('div');wrapper.style.width=a.width*zoom+'px';wrapper.style.height=a.height*zoom+'px';
  const win=el('div','game-window');win.style.width=a.width+'px';win.style.height=a.height+'px';win.style.transform='scale('+zoom+')';textureStyle(win,a.texture,a.tile);win.onclick=e=>{if(e.target===win){selected=a.key;paint()}};
  // A schematic caption overlay is not a claim of exact D3D frame rendering.
  const header=el('div','game-title',a.title||a.id);header.style.opacity='.65';win.append(header);
  for(const c of a.controls){
   const [x,y,r,b]=c.rect,node=el('div','game-control'+(c.type==='WTYPE_STATIC'?' static':'')+(selected===c.key?' selected':'')+((x<0||y<0||r>a.width||b>a.height||r<=x||b<=y)?' invalid':''));
   Object.assign(node.style,{left:x+'px',top:y+'px',width:Math.max(1,r-x)+'px',height:Math.max(1,b-y)+'px'});node.title=c.id+' ? '+c.rect.join(', ');textureStyle(node,c.texture,c.tile);node.append(el('span','',c.title||(c.type==='WTYPE_BUTTON'?c.id.replace('WIDC_',''):'')));
   node.onpointerdown=e=>{if(e.button!==0)return;e.preventDefault();e.stopPropagation();const resize=e.target.classList.contains('handle');selected=c.key;props();document.querySelectorAll('.game-control.selected').forEach(n=>n.classList.remove('selected'));node.classList.add('selected');const start=[e.clientX,e.clientY],before=c.rect.slice();let next=before.slice();node.setPointerCapture(e.pointerId);
    node.onpointermove=m=>{if(!node.hasPointerCapture(m.pointerId))return;const dx=Math.round((m.clientX-start[0])/zoom/snap)*snap,dy=Math.round((m.clientY-start[1])/zoom/snap)*snap;
     next=resize?[before[0],before[1],Math.min(a.width,Math.max(before[0]+1,before[2]+dx)),Math.min(a.height,Math.max(before[1]+1,before[3]+dy))]:[Math.max(0,Math.min(a.width-(before[2]-before[0]),before[0]+dx)),Math.max(0,Math.min(a.height-(before[3]-before[1]),before[1]+dy)),0,0];
     if(!resize){next[2]=next[0]+before[2]-before[0];next[3]=next[1]+before[3]-before[1]}Object.assign(node.style,{left:next[0]+'px',top:next[1]+'px',width:Math.max(1,next[2]-next[0])+'px',height:Math.max(1,next[3]-next[1])+'px'})};
    node.onpointerup=m=>{if(node.hasPointerCapture(m.pointerId))node.releasePointerCapture(m.pointerId);node.onpointermove=node.onpointerup=node.onpointercancel=null;if(JSON.stringify(next)===JSON.stringify(before))paint();else update(c.key,'rect',next)};node.onpointercancel=()=>paint();
   };
   if(selected===c.key)node.append(el('div','handle'));win.append(node);
  }
  wrapper.append(win);space.append(wrapper);canvas.append(space);props();
 }
 async function action(exportDraft){if(!edits.size)return;const v=version;try{
   const body={sha256:hash,patches:[...edits.values()]};const j=await api(exportDraft?'/v2/ui/draft':'/v2/ui/validate',body);if(v!==version)return;
   if(exportDraft){toast('Paired UI draft '+j.id+' saved. Original unchanged.');status.textContent='Draft '+j.id+' created. Review its diff in Drafts & review.';dirty=false}
   else{status.textContent='Validation passed: '+j.applet_count+' applet records, '+j.control_count+' controls, '+j.changed_fields+' token changes. Original unchanged.';toast('Native layout validation passed')}
 }catch(e){toast(e.message);status.textContent=e.message}}
 search.oninput=list;list();mark();if(index.length)open(index[0].key);
};
