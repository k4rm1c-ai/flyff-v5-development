/* Native V5 visual layout editing. Draft-only, token-preserving exports. */
window.openLayoutEditor=async function(root){
 const generation=version;
 const w=el('div');w.tabIndex=0;root.append(w);title(w,'UI layout editor','Edit native windows, controls and localized properties. Multi-select, align, duplicate, delete and save paired review drafts. Runtime-generated windows link to their C++ source; supported Element Change revisions have a separate review-only position tool.');
 const status=el('div','note','Loading native resources...');w.append(status);
 let index,hash,runtimeWindows=[];try{const j=await api('/v2/ui');if(version!==generation)return;index=j.rows;hash=j.sha256;runtimeWindows=j.runtime_windows||[];status.textContent=fmt(index.length)+' native applet records | '+fmt(j.controls)+' controls | Client and Source paired export | Server copy untouched.'}catch(e){err(status,e);return}
 const edits=new Map(),originals=new Map(),working=new Map(),appearances=new Map(),skins=new Map();let active=null,selected=null,multi=new Set(),clipboard=[],serial=0,zoom=1,snap=1,showTextures=true,showGuides=true,undo=[],redo=[],loadToken=0,paintToken=0;const usage=new Map(),previewEdits=new Map(),previewPending=new Set();
 const toolbar=el('div','toolbar'),search=inp('Find window by ID or title'),zoomSelect=select([['.75','75%'],['1','100%'],['1.25','125%'],['1.5','150%'],['2','200%']],'1'),snapSelect=select([['1','1 px'],['4','4 px'],['8','8 px'],['16','16 px']],'1');
 const textureToggle=btn('Textures on',()=>{showTextures=!showTextures;textureToggle.textContent=showTextures?'Textures on':'Textures off';paint()});
 const guideToggle=btn('Edit guides on',()=>{showGuides=!showGuides;guideToggle.textContent=showGuides?'Edit guides on':'Clean preview';paint()});const stateSelect=select([['idle','Normal'],['hover','Hover'],['pressed','Pressed'],['disabled','Disabled'],['checked','Checked']],'idle');stateSelect.setAttribute('aria-label','Native button state');stateSelect.onchange=()=>paint();
 const undoBtn=btn('Undo',()=>history(false)),redoBtn=btn('Redo',()=>history(true));
 const validate=btn('Validate',async()=>action(false)),save=btn('Save paired draft',async()=>action(true),'primary');
 const changes=el('small','','0 changes');put(toolbar,undoBtn,redoBtn,el('small','','Zoom'),zoomSelect,el('small','','Grid'),snapSelect,textureToggle,guideToggle,el('small','','Button state'),stateSelect,el('span','spacer'),changes,validate,save);w.append(toolbar);
 const tools=el('div','toolbar ui-edit-tools');
 const addType=select([['WTYPE_STATIC','Static label'],['picture','Picture'],['group','Group box'],['WTYPE_BUTTON','Button'],['check','Checkbox'],['radio','Radio button'],['WTYPE_EDITCTRL','Edit field'],['WTYPE_TEXT','Text area'],['WTYPE_LISTBOX','List box'],['WTYPE_COMBOBOX','Combo box'],['WTYPE_LISTCTRL','List control'],['WTYPE_TREECTRL','Tree control'],['WTYPE_TABCTRL','Tab control'],['WTYPE_CUSTOM','Custom']]);
 addType.setAttribute('aria-label','New control type');
 const addBtn=btn('Add control',()=>addControl()),copyBtn=btn('Copy',()=>copySelection(false)),cutBtn=btn('Cut',()=>copySelection(true)),pasteBtn=btn('Paste',()=>paste()),dupBtn=btn('Duplicate',()=>duplicate()),deleteBtn=btn('Delete selected',()=>removeSelected());
 const alignTarget=select([['selection','Selected controls'],['window','Window / client area']],'selection');alignTarget.setAttribute('aria-label','Alignment reference');
 const alignMode=select([['left','Left'],['hcenter','Horizontal center'],['right','Right'],['top','Top'],['vcenter','Vertical center'],['bottom','Bottom'],['distribute-x','Distribute horizontally'],['distribute-y','Distribute vertically'],['width','Equal widths'],['height','Equal heights']]);alignMode.setAttribute('aria-label','Alignment operation');
 const alignBtn=btn('Align / distribute',()=>align());
 const layerFront=btn('Bring to front',()=>layer(true)),layerBack=btn('Send to back',()=>layer(false));
 const newWindowBtn=btn('New window',()=>makeWindow(false)),duplicateWindowBtn=btn('Duplicate window',()=>makeWindow(true)),deleteWindowBtn=btn('Delete window',()=>removeWindow());
 put(tools,newWindowBtn,duplicateWindowBtn,deleteWindowBtn,addType,addBtn,copyBtn,cutBtn,pasteBtn,dupBtn,deleteBtn,el('span','spacer'),alignTarget,alignMode,alignBtn,layerFront,layerBack);w.append(tools);
 zoomSelect.onchange=()=>{zoom=Number(zoomSelect.value);paint()};snapSelect.onchange=()=>snap=Number(snapSelect.value);
 const runtimePanel=el('div','card');runtimePanel.hidden=true;w.append(runtimePanel);let runtimeToken=0;
 const grid=el('div','ui-layout'),left=el('div','pane'),center=el('div','pane'),right=el('div','pane');const titleBar=el('div','pane-head','Select a window'),canvas=el('div','ui-canvas-wrap'),previewInfo=el('div','native-ui-evidence'),inspector=el('div','inspector'),appletList=el('div','ui-list');
 search.style.margin='10px';search.style.width='calc(100% - 20px)';put(left,el('div','pane-head','Native windows'),search,appletList);put(center,titleBar,previewInfo,canvas);put(right,el('div','pane-head','Properties'),inspector);put(grid,left,center,right);w.append(grid);w.append(el('p','','Click a control to select it; Ctrl/Shift-click to multi-select. Drag controls, resize with the handle, or align and distribute using the toolbar. Delete and duplicate are undoable; new or code-referenced controls may require C++/ID review. No live game files are changed by saving a draft.'));
 function app(){const a=active?working.get(active):null;return a&&!a.removed?a:null}
 function object(a,key){return a.key===key?a:a.controls.find(c=>c.key===key)}
 // WndStyle.h + CWndButton::PaintFrame + CTheme::GetButtonTextPos:
 // WBS_TEXT buttons support center or native origin (0,0). Other controls
 // have different drawing paths; never invent static/right-alignment bits.
 function textButtonStyle(c){
  if(c.type!=='WTYPE_BUTTON'||!/^(?:0x[0-9a-f]{1,8}|[0-9]{1,10})$/i.test(c.style))return null;
  const style=Number(c.style);
  return Number.isInteger(style)&&style<=0xffffffff&&(style&1)!==0&&(style&0x4000c)===0?style:null;
 }
 function values(o,isApp){const fields=isApp?['width','height','texture','tile','style','format','labels','help']:['id','type','texture','tile','rect','style','extra','labels','help'];return Object.fromEntries(fields.filter(k=>o[k]!==undefined).map(k=>[k,clone(o[k])]))}
 function fields(a,b){const p={};for(const [k,v] of Object.entries(a)){if(JSON.stringify(v)===JSON.stringify(b[k]))continue;if(k==='labels'||k==='help'){const changed=Object.fromEntries(Object.entries(v).filter(([n,t])=>t!==b[k]?.[n]));if(Object.keys(changed).length)p[k]=changed}else p[k]=v}return p}
 function spec(a){if(a.removed)return a.created?null:{key:a.key,delete_window:true};if(a.created)return {key:a.key,create:{id:a.id,...values(a,true),controls:a.controls.map(c=>values(c,false))}};const before=originals.get(a.key),p={key:a.key,fields:fields(values(a,true),values(before,true)),controls:[]},old=new Map(before.controls.map(c=>[c.key,c])),now=new Map(a.controls.map(c=>[c.key,c]));for(const [k,c] of old){if(!now.has(k))p.controls.push({key:k,delete:true});else{const f=fields(values(now.get(k),false),values(c,false));if(Object.keys(f).length)p.controls.push({key:k,fields:f})}}for(const c of a.controls)if(!old.has(c.key))p.controls.push({key:c.key,add:values(c,false)});
 const natural=[...before.controls.filter(c=>now.has(c.key)).map(c=>c.key),...a.controls.filter(c=>!old.has(c.key)).map(c=>c.key)],order=a.controls.map(c=>c.key);
 if(JSON.stringify(natural)!==JSON.stringify(order))p.order=order;return p}
 function mark(){
  edits.clear();let count=0;for(const [key,a] of working){const p=spec(a);if(p&&(p.create||p.delete_window||Object.keys(p.fields).length||p.controls.length||p.order)){edits.set(key,p);count+=p.create?1+p.create.controls.length:p.delete_window?1:p.controls.length+Number(Object.keys(p.fields).length>0)+Number(!!p.order)}}
  changes.textContent=count+' changed records';dirty=edits.size>0;undoBtn.disabled=!undo.length;redoBtn.disabled=!redo.length;validate.disabled=save.disabled=!edits.size;buttons()
 }
 function selection(){const a=app();return a?a.controls.filter(c=>multi.has(c.key)):[]}
 function choose(key,extend=false){const a=app();if(!a)return;if(key===a.key){multi.clear();selected=key}else if(extend){if(multi.has(key))multi.delete(key);else multi.add(key);selected=multi.has(key)?key:(multi.values().next().value||a.key)}else{multi=new Set([key]);selected=key}buttons()}
 function buttons(){const a=app(),n=selection().length;const structural=!!a?.structural;addBtn.disabled=!structural;copyBtn.disabled=!n;cutBtn.disabled=!n||!structural;pasteBtn.disabled=!structural||!clipboard.length;dupBtn.disabled=!n||!structural;deleteBtn.disabled=!n||!structural;alignBtn.disabled=!n;layerFront.disabled=layerBack.disabled=!n||!structural;duplicateWindowBtn.disabled=!a||!structural;deleteWindowBtn.disabled=!a||!structural}
 function transact(fn){const a=app();if(!a)return;const before=clone(a),sel=[...multi],prior=selected;try{fn(a)}catch(e){working.set(active,before);multi=new Set(sel);selected=prior;toast(e.message);paint();return}if(JSON.stringify(before)===JSON.stringify(a)){paint();return}undo.push({app:active,before,after:clone(a),selectionBefore:sel,selectionAfter:[...multi],selectedBefore:prior,selectedAfter:selected});redo=[];mark();paint()}
 function update(key,field,value){
  const a=app();if(!a)return;const obj=object(a,key);if(!obj)return;
  if(field==='rect'&&(!Array.isArray(value)||value.length!==4||!value.every(Number.isInteger)||value[0]>=value[2]||value[1]>=value[3])){toast('Rectangle must have positive size');paint();return}
  if((field==='width'||field==='height')&&(!Number.isInteger(value)||value<16||value>4096)){toast('Window size must be 16-4096 pixels');paint();return}
  if(field==='tile'||field==='format'){if(!Number.isInteger(value)){toast('Enter an integer');paint();return}}
  transact(()=>{if(field==='title'){obj.labels.LANG_ENG=value;obj.title=value}else{obj[field]=clone(value);if(field==='labels')obj.title=value.LANG_ENG||''}})
 }
 function history(forward){const from=forward?redo:undo,to=forward?undo:redo;const h=from.pop();if(!h)return;working.set(h.app,clone(forward?h.after:h.before));to.push(h);active=h.app;selected=forward?h.selectedAfter:h.selectedBefore;multi=new Set(forward?h.selectionAfter:h.selectionBefore);if(!app()){active=[...working.values()].find(a=>!a.removed)?.key||null;selected=active;multi.clear()}mark();list();paint()}
 function makeWindow(copy){const source=app();if(copy&&(!source||!source.structural))return;
  const used=new Set([...index.map(a=>a.id),...Array.from(working.values()).map(a=>a.id)].map(s=>s.toUpperCase()));let id='APP_STUDIO_WINDOW',n=1;while(used.has(id+'_'+n))n++;id+='_'+n;
  const langs=['LANG_KOR','LANG_ENG','LANG_JAP','LANG_CHI','LANG_THA','LANG_TWN'],labels=Object.fromEntries(langs.map(l=>[l,l==='LANG_ENG'?'New window':''])),help=Object.fromEntries(langs.map(l=>[l,'']));
  const key='draft:'+ ++serial,a=copy?clone(source):{width:320,height:240,texture:'WndTile06.tga',tile:1,style:'0x2410000',format:26,labels,help,title:'New window',controls:[],types:['WTYPE_STATIC','WTYPE_BUTTON','WTYPE_EDITCTRL','WTYPE_TEXT','WTYPE_CUSTOM','WTYPE_TABCTRL','WTYPE_LISTBOX','WTYPE_COMBOBOX','WTYPE_TREECTRL','WTYPE_LISTCTRL']};
  a.key=key;a.id=id;a.created=true;a.removed=false;a.structural=true;a.labels={...a.labels,LANG_ENG:copy?(source.title||source.id)+' copy':'New window'};a.title=a.labels.LANG_ENG;
  a.controls=a.controls.map(c=>({...c,key:'new:'+ ++serial}));
  const baseline={key,numeric_id:null,effective_record:null,duplicate_records:[],insets:nativeInsets(a),caption:true,frame_hidden:false,tiled:a.tile===1,format:a.format,chrome:['ButtWndExit.tga'],controls:[],missing:[],font:'Arial 9pt (browser approximation)'};
  appearances.set(key,baseline);originals.set(key,clone(a));working.set(key,a);active=key;selected=key;multi.clear();
  undo.push({app:key,before:{...clone(a),removed:true},after:clone(a),selectionBefore:[],selectionAfter:[],selectedBefore:key,selectedAfter:key});redo=[];search.value='';mark();list();paint()
 }
 function removeWindow(){const a=app();if(!a?.structural)return;transact(()=>{a.removed=true;multi.clear();selected=a.key});active=[...working.values()].find(v=>!v.removed)?.key||null;selected=active;mark();list();paint();toast('Window removed in review draft; Undo restores it. Native caller review required.') }

 function uniqueId(a,base='WIDC_STUDIO_CONTROL',staticControl=false){const used=new Set(a.controls.map(c=>c.id));if(staticControl){const free=usage.get(a.key)?.available_static_ids?.find(n=>!used.has(n));if(free)return free}let k=base;for(let i=1;used.has(k);i++)k=base+'_'+i;return k}
 function clientBounds(a,c){const m=appearances.get(a.key),[ww,hh]=effectiveSize(a,m),[l,t,r,b]=nativeInsets(a),windowRelative=(parseInt(c.style,0)&0x04000000)!==0;return [Math.min(a.width,windowRelative?ww:ww-l-r),Math.min(a.height,windowRelative?hh:hh-t-b)]}
 function addControl(){
  const a=app();if(!a?.structural)return;const typ=addType.value;let type=typ,style='0x2260000',texture='',tile=0;
  if(typ==='picture'||typ==='group'){type='WTYPE_STATIC';if(typ==='picture')style='0x2260002';else{style='0x2260001';texture='WndEditTile00.tga';tile=1}}
  if(typ==='check'||typ==='radio'||typ==='WTYPE_BUTTON'){type='WTYPE_BUTTON';style=typ==='check'?'0x220018':typ==='radio'?'0x220014':'0x220011';if(typ==='check')texture='ButtCheck.bmp';if(typ==='radio')texture='ButtRadio.bmp'}
  if(type==='WTYPE_EDITCTRL'||type==='WTYPE_TEXT'||type==='WTYPE_LISTBOX'||type==='WTYPE_COMBOBOX'||type==='WTYPE_TREECTRL'||type==='WTYPE_LISTCTRL'){texture='WndEditTile00.tga';tile=1;style='0x20000'}
  if(type==='WTYPE_CUSTOM'||type==='WTYPE_TABCTRL')style='0x260000';
  const id=uniqueId(a,'WIDC_STUDIO_CONTROL',type==='WTYPE_STATIC'),key='new:'+ ++serial,labels=Object.fromEntries(['LANG_KOR','LANG_ENG','LANG_JAP','LANG_CHI','LANG_THA','LANG_TWN'].map(k=>[k,k==='LANG_ENG'?(type==='WTYPE_STATIC'?'New label':type==='WTYPE_BUTTON'?'Button':''):'']));
  const c={key,id,type,style,texture,tile,extra:[0,0,0,0],labels,help:Object.fromEntries(Object.keys(labels).map(k=>[k,''])),rect:[4,4,84,24],title:labels.LANG_ENG};
  const [ww,hh]=clientBounds(a,c);if(ww<8||hh<8){toast('Window is too small');return}c.rect=[4,4,Math.min(ww,84),Math.min(hh,24)];
  transact(()=>{a.controls.push(c);choose(c.key)})
 }
 function copySelection(cut){const items=selection();if(!items.length)return;clipboard=items.map(c=>clone(c));if(cut)removeSelected();else{buttons();toast(items.length+' control(s) copied')}}
 function duplicate(){const old=clipboard;clipboard=selection().map(clone);paste();clipboard=old;buttons()}
 function paste(){const a=app();if(!a?.structural||!clipboard.length)return;transact(()=>{const keys=[];for(const original of clipboard){const c=clone(original);c.key='new:'+ ++serial;c.id=uniqueId(a,c.id+'_COPY',c.type==='WTYPE_STATIC');const [ww,hh]=clientBounds(a,c),[x,y,r,b]=c.rect,w=r-x,h=b-y;if(w>ww||h>hh)throw Error('Copied control does not fit this window');const nx=Math.max(0,Math.min(ww-w,x+8)),ny=Math.max(0,Math.min(hh-h,y+8));c.rect=[nx,ny,nx+w,ny+h];a.controls.push(c);keys.push(c.key)}multi=new Set(keys);selected=keys[0]})}
 function removeSelected(){const a=app(),items=selection();if(!a?.structural||!items.length)return;transact(()=>{a.controls=a.controls.filter(c=>!multi.has(c.key));choose(a.key)});toast('Removed in draft. Undo restores controls. Source dependencies are checked before deployment.')}
 function layer(front){const a=app();if(!a?.structural||!selection().length)return;transact(()=>{const selected=a.controls.filter(c=>multi.has(c.key)),rest=a.controls.filter(c=>!multi.has(c.key));a.controls=front?[...rest,...selected]:[...selected,...rest]})}
 function translated(a,items,dx,dy){let minX=-Infinity,maxX=Infinity,minY=-Infinity,maxY=Infinity;for(const o of items){const [x,y,r,b]=o.rect,[ww,hh]=clientBounds(a,o);minX=Math.max(minX,-Math.max(0,x));maxX=Math.min(maxX,Math.max(0,ww-r));minY=Math.max(minY,-Math.max(0,y));maxY=Math.min(maxY,Math.max(0,hh-b))}dx=Math.max(minX,Math.min(maxX,dx));dy=Math.max(minY,Math.min(maxY,dy));return items.map(o=>[o.key,[o.rect[0]+dx,o.rect[1]+dy,o.rect[2]+dx,o.rect[3]+dy]])}
 function nudge(dx,dy){const a=app(),items=selection();if(!a||!items.length)return;const next=translated(a,items,dx,dy);transact(()=>{for(const [key,rect] of next)object(a,key).rect=rect})}
 function align(){
  const a=app(),cs=selection();if(!cs.length)return;const mode=alignMode.value,toWindow=alignTarget.value==='window'||cs.length===1;
  transact(()=>{const bounds=cs.map(c=>c.rect.slice()),box=[Math.min(...bounds.map(r=>r[0])),Math.min(...bounds.map(r=>r[1])),Math.max(...bounds.map(r=>r[2])),Math.max(...bounds.map(r=>r[3]))];
   if(!toWindow&&new Set(cs.map(c=>(parseInt(c.style,0)&0x04000000)!==0)).size>1)throw Error('Select controls with the same native coordinate origin');
   if(mode.startsWith('distribute-')){if(cs.length<3)throw Error('Select at least three controls to distribute');const axis=mode==='distribute-x'?0:1,ordered=[...cs].sort((l,r)=>l.rect[axis]-r.rect[axis]);const start=toWindow?0:box[axis],end=toWindow?Math.min(...cs.map(c=>clientBounds(a,c)[axis])):box[axis+2];const sum=ordered.reduce((n,c)=>n+c.rect[axis+2]-c.rect[axis],0),gap=(end-start-sum)/(ordered.length-1);if(gap<0)throw Error('Not enough space for distribution');let at=start;for(const c of ordered){const w=c.rect[axis+2]-c.rect[axis],n=Math.round(at);c.rect[axis]=n;c.rect[axis+2]=n+w;at+=w+gap}}
   else for(const c of cs){const [wmax,hmax]=clientBounds(a,c),b=toWindow?[0,0,wmax,hmax]:box;let [x,y,r,z]=c.rect,w=r-x,h=z-y;if(mode==='left')x=b[0];if(mode==='hcenter')x=Math.round((b[0]+b[2]-w)/2);if(mode==='right')x=b[2]-w;if(mode==='top')y=b[1];if(mode==='vcenter')y=Math.round((b[1]+b[3]-h)/2);if(mode==='bottom')y=b[3]-h;if(mode==='width')w=bounds[0][2]-bounds[0][0];if(mode==='height')h=bounds[0][3]-bounds[0][1];c.rect=[x,y,x+w,y+h]}
   for(const c of cs){const [ww,hh]=clientBounds(a,c),[x,y,r,b]=c.rect;if(x<0||y<0||r>ww||b>hh)throw Error('Alignment would place a control outside the native area')}
  })
 }
 function list(){const q=search.value.toLowerCase();appletList.replaceChildren();for(const x of [...index.filter(x=>!working.get(x.key)?.removed),...Array.from(working.values()).filter(a=>a.created&&!a.removed).map(a=>({...a,count:a.controls.length}))]){if(q&&!(x.id+' '+x.title+(x.id==='APP_COMM_ITEM'?' Duration J':'')).toLowerCase().includes(q))continue;const b=btn('',()=>open(x.key),'file-row'+(x.key===active?' selected':''));put(b,el('strong','',x.title||x.id),el('small','mono',x.key+' | '+x.width+' x '+x.height+' | '+x.count));appletList.append(b)}if(runtimeWindows.length){appletList.append(el('div','pane-head','Runtime C++ windows'));for(const r of runtimeWindows){if(q&&!((r.name+' '+r.opening).toLowerCase().includes(q)))continue;const supported=r.name==='Element Change'&&r.path==='Source/Program/_Interface/WndElementChangeV1.h';const modal=r.name==='Duration removal confirmation'&&r.path==='Source/Program/_Interface/wndcommitem.cpp'?'duration':r.name==='Message boxes (dynamic children)'&&r.path==='Source/Program/_Interface/WndMessageBox.cpp'?'message':null;const b=btn('',()=>supported?openRuntimeReview(r):modal?openModalReview(r,modal):nativeOpen('source',r.path,r.sha256,r.line),'file-row');put(b,el('strong','',r.name),el('small','',(supported?'Position review / C++ source | ':modal?'Modal review / C++ source | ':'C++ source | ')+r.opening));appletList.append(b)}}}
 async function openModalReview(location,windowId){
  const token=++runtimeToken,alive=()=>version===generation&&token===runtimeToken&&runtimePanel.isConnected;
  const close=btn('Close runtime review',()=>{runtimeToken++;runtimePanel.hidden=true;runtimePanel.replaceChildren()});
  const sourceLink=btn('Open runtime C++ source',()=>nativeOpen('source',location.path,location.sha256,location.line));
  const heading=location.name+' - source-backed modal review';
  runtimePanel.hidden=false;runtimePanel.replaceChildren(el('h3','',heading),close,sourceLink,el('p','','Loading pinned native source...'));
  try{
   const d=await api('/v2/ui/runtime-modal?'+new URLSearchParams({window:windowId}));if(!alive())return;
   const fields=el('div','fields'),output=el('div','meta'),schematic=el('div','note'),board=el('div');
   const validate=btn('Validate modal source review',()=>validateReview(),'primary'),download=btn('Download modal review ZIP',()=>exportReview());
   let serial=0,verified=null,inputs=[];
   const duration=windowId==='duration',[w,h]=d.client_size;
   function field(label,value,type='text'){
    const n=inp('',value,type);n.setAttribute('aria-label',label);if(type==='number')n.step='1';
    n.oninput=n.onchange=invalidate;inputs.push(n);fields.append(put(el('div','field'),el('label','',label),n));return n
   }
   if(duration){field('Duration title',d.title);field('Duration prompt',d.prompt)}
   else for(const [i,name] of ['Left','Top','Right','Bottom'].entries())field('Message text inset '+name,d.insets[i],'number');
   board.setAttribute('aria-label','Modal source coordinate schematic');Object.assign(board.style,{position:'relative',width:w+'px',height:h+'px',maxWidth:'100%',border:'1px solid currentColor',boxSizing:'content-box',overflow:'hidden'});
   function draw(){
    board.replaceChildren();
    const pads=duration?[10,10,10,35]:verified?verified.new_insets:d.insets;
    const rect=[pads[0],pads[1],w-pads[2],h-pads[3]];
    const text=el('div','',duration?(verified?verified.new_prompt:d.prompt).replace('%s','[effect name]'):'Dynamic message text');
    Object.assign(text.style,{position:'absolute',left:rect[0]/w*100+'%',top:rect[1]/h*100+'%',width:(rect[2]-rect[0])/w*100+'%',height:(rect[3]-rect[1])/h*100+'%',boxSizing:'border-box',border:'1px solid currentColor',overflow:'hidden',fontSize:'11px'});
    text.dataset.modalRect=rect.join(',');board.append(text);
    const row=el('div','',duration?'Yes | No (default focus)':'Existing dynamic button row');
    Object.assign(row.style,{position:'absolute',left:'0',right:'0',top:(h-30)/h*100+'%',height:25/h*100+'%',border:'1px dashed currentColor',textAlign:'center',fontSize:'11px'});board.append(row)
   }
   function invalidate(){serial++;verified=null;download.disabled=true;output.replaceChildren();validate.disabled=false;draw()}
   async function validateReview(){
    const seq=++serial;verified=null;download.disabled=true;validate.disabled=true;output.replaceChildren(el('p','','Checking exact source bytes...'));draw();
    try{
     const request={window:windowId,sha256:d.source_sha256,dependency_hashes:d.dependency_hashes};
     if(duration){request.title=inputs[0].value;request.prompt=inputs[1].value}
     else{if(inputs.some(n=>!n.value.trim()||!Number.isInteger(Number(n.value))))throw Error('Enter four integer text insets');request.insets=inputs.map(n=>Number(n.value))}
     const v=await api('/v2/ui/runtime-modal',request);if(!alive()||seq!==serial)return;
     verified=v;output.replaceChildren(el('h4','','Verified modal source review only'),el('p','',duration?v.new_title+' | '+v.new_prompt:'Text rectangle '+v.old_rect.join(', ')+' - '+v.new_rect.join(', ')),el('pre','diff',v.diff),el('small','mono','Review SHA-256: '+v.review_sha256));download.disabled=false;draw()
    }catch(e){if(alive()&&seq===serial)err(output,e)}
    finally{if(alive()&&seq===serial)validate.disabled=false}
   }
   async function exportReview(){
    if(!verified)return;const v=verified,seq=serial;download.disabled=true;
    try{
     const res=await fetch('/v2/ui/runtime-modal/archive',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({request:v.request,review_sha256:v.review_sha256})});
     if(!res.ok){let message='Modal source review ZIP failed';try{message=(await res.json()).error||message}catch{}throw Error(message)}
     const blob=await res.blob();if(!alive()||seq!==serial||verified!==v)return;
     const url=URL.createObjectURL(blob),a=el('a');a.href=url;a.download=windowId+'-modal-review.zip';a.click();setTimeout(()=>URL.revokeObjectURL(url),10000);toast('Modal review ZIP exported - nothing applied')
    }catch(e){if(alive()&&seq===serial){verified=null;err(output,e);draw()}}
    finally{if(alive()&&seq===serial)download.disabled=!verified}
   }
   schematic.append(el('small','','Source-coordinate schematic, not native rendered pixels. Sample client '+w+' x '+h+'.'),board);
   runtimePanel.replaceChildren(el('h3','',heading),close,sourceLink,el('p','','Revision: '+d.source_revision+' | '+d.source),el('small','mono','Source SHA-256: '+d.source_sha256),el('p','note',d.note),el('p','',d.layout_note),fields,schematic,put(el('div','toolbar'),validate,download),output);
   if(duration)runtimePanel.insertBefore(el('p','note','Keep the %s item placeholder, explicit duration-loss warning and default No focus. Shared geometry is reviewed under Message boxes.'),fields);
   else runtimePanel.insertBefore(el('p','note','Shared layout affects supported CWndMessageBox types: '+d.modes.map(v=>v.mode).join('; ')),fields);
   invalidate()
  }catch(e){if(alive())runtimePanel.append(el('div','note error',e.message))}
 }
 async function openRuntimeReview(location){
  const token=++runtimeToken,alive=()=>version===generation&&token===runtimeToken&&runtimePanel.isConnected;
  const close=btn('Close runtime review',()=>{runtimeToken++;runtimePanel.hidden=true;runtimePanel.replaceChildren()});
  const sourceLink=btn('Open runtime C++ source',()=>nativeOpen('source',location.path,location.sha256,location.line));
  runtimePanel.hidden=false;runtimePanel.replaceChildren(el('h3','','Element Change -> source-backed position review'),close,sourceLink,el('p','','Loading fixed source revision...'));
  try{
   const d=await api('/v2/ui/runtime-review');if(!alive())return;
   const fields=el('div','fields'),selectControl=select(d.controls.map(c=>[c.id,c.name]),d.controls[0].id),x=inp('X','', 'number'),y=inp('Y','', 'number');
   selectControl.setAttribute('aria-label','Runtime UI control');x.setAttribute('aria-label','Runtime UI X');y.setAttribute('aria-label','Runtime UI Y');x.step=y.step='1';
   const schematic=el('div','note'),board=el('div'),output=el('div','meta'),validate=btn('Validate runtime position review',()=>validateReview(),'primary'),download=btn('Download runtime UI review ZIP',()=>exportReview());
   const [width,height]=d.window_size;Object.assign(board.style,{position:'relative',width:width+'px',height:height+'px',maxWidth:'100%',border:'1px solid currentColor',boxSizing:'content-box',overflow:'hidden'});
   board.setAttribute('aria-label','Runtime source coordinate schematic');
   let serial=0,verified=null;
   function field(label,node){return put(el('div','field'),el('label','',label),node)}
   put(fields,field('Control',selectControl),field('Source X',x),field('Source Y',y));
   function draw(){
    board.replaceChildren();
    for(const c of [...d.reserved.map(v=>({...v,reserved:true})),...d.controls]){
     const rect=verified&&c.id===selectControl.value?verified.new_rect:c.rect;
     const [l,t,r,b]=rect,node=el('div','',c.name);
     Object.assign(node.style,{position:'absolute',left:(l/width*100)+'%',top:(t/height*100)+'%',width:((r-l)/width*100)+'%',height:((b-t)/height*100)+'%',boxSizing:'border-box',border:'1px '+(c.reserved?'dashed':'solid')+' currentColor',overflow:'hidden',fontSize:'11px',opacity:c.reserved?'0.65':'1',background:c.id===selectControl.value?'rgba(87,145,220,.24)':'transparent'});
     node.dataset.runtimeControl=c.id||'reserved';node.dataset.rect=rect.join(',');board.append(node);
    }
   }
   function invalidate(){serial++;verified=null;download.disabled=true;output.replaceChildren();validate.disabled=false;draw()}
   function selectPosition(){const c=d.controls.find(v=>v.id===selectControl.value);x.value=c.rect[0];y.value=c.rect[1];invalidate()}
   selectControl.onchange=selectPosition;x.oninput=y.oninput=invalidate;x.onchange=y.onchange=invalidate;
   async function validateReview(){
    const seq=++serial;verified=null;download.disabled=true;validate.disabled=true;output.replaceChildren(el('p','','Checking exact source splice...'));draw();
    try{
     if(!x.value.trim()||!y.value.trim())throw Error('Enter both integer coordinates');
     const req={sha256:d.source_sha256,control:selectControl.value,x:Number(x.value),y:Number(y.value)};
     if(!Number.isInteger(req.x)||!Number.isInteger(req.y))throw Error('Enter integer coordinates');
     const v=await api('/v2/ui/runtime-review',req);if(!alive()||seq!==serial)return;
     verified=v;output.replaceChildren(el('h4','','Verified source review only'),el('p','','Rectangle '+v.old_rect.join(', ')+' -> '+v.new_rect.join(', ')),el('pre','diff',v.diff),el('small','mono','Review SHA-256: '+v.review_sha256));download.disabled=false;draw();
    }catch(e){if(alive()&&seq===serial)err(output,e)}
    finally{if(alive()&&seq===serial)validate.disabled=false}
   }
   async function exportReview(){
    if(!verified)return;const v=verified,seq=serial;download.disabled=true;
    try{
     const res=await fetch('/v2/ui/runtime-review/archive',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({request:v.request,review_sha256:v.review_sha256})});
     if(!res.ok){let message='Source review ZIP failed';try{message=(await res.json()).error||message}catch{}throw Error(message)}
     const blob=await res.blob();if(!alive()||seq!==serial||verified!==v)return;
     const url=URL.createObjectURL(blob),a=el('a');a.href=url;a.download='element-change-source-review.zip';a.click();setTimeout(()=>URL.revokeObjectURL(url),10000);toast('Source review ZIP exported -> nothing applied')
    }catch(e){if(alive()&&seq===serial){verified=null;err(output,e)}}
    finally{if(alive()&&seq===serial)download.disabled=!verified}
   }
   put(schematic,el('small','','Approximate source-coordinate diagram. Reserved gear and element hit areas are not editable.'),board);
   runtimePanel.replaceChildren(el('h3','','Element Change -> source-backed position review'),close,sourceLink,el('p','','Revision: '+d.source_revision+' | '+d.source),el('small','mono','Source SHA-256: '+d.source_sha256),el('p','note','Source review only. No native pixel parity, source reconciliation, build or runtime activation. Neither active source nor native resource drafts are changed.'),fields,schematic,put(el('div','toolbar'),validate,download),output);
   selectPosition();
  }catch(e){if(alive())runtimePanel.append(el('div','note error',e.message))}
 }
 async function open(key){const token=++loadToken;try{if(!working.has(key)){const j=await api('/v2/ui/applet?'+new URLSearchParams({key}));if(j.sha256!==hash)throw Error('Native UI changed; reopen editor');const a=j.applet,ed=j.editor;if(!ed?.editable)throw Error(ed?.note||'Native fields unavailable');Object.assign(a,ed.applet,{structural:ed.structural,types:ed.types});a.controls.forEach(c=>Object.assign(c,ed.controls[c.key]));originals.set(key,clone(a));working.set(key,clone(a));appearances.set(key,j.appearance);api('/v2/ui/usage?'+new URLSearchParams({key})).then(u=>{usage.set(key,u);if(version===generation&&active===key)props()}).catch(()=>{})}if(version!==generation||token!==loadToken)return;active=key;choose(key);list();paint()}catch(e){toast(e.message)}}
 function fitField(label,value,change,type='number'){const f=el('div','field');put(f,el('label','',label));const i=inp('',value,type);i.onchange=()=>change(type==='number'?Number(i.value):i.value);f.append(i);return f}
 function props(){
  inspector.replaceChildren();const a=app();if(!a)return;const obj=object(a,selected)||a,isApp=obj===a;put(inspector,el('h3','',obj.id),el('small','mono',isApp?obj.key:obj.type+' ? '+obj.key),el('p','',obj.texture||'No texture'));
  const m=appearances.get(active);if(isApp&&m){inspector.append(el('p','','Native client inset: '+m.insets.join(', ')+' (L, T, R, B)'));if(m.effective_record&&m.effective_record!==a.key)inspector.append(el('div','note','Earlier resource definition. Native numeric ID '+m.numeric_id+' resolves to '+m.effective_record+'.'))}else if(m){const d=m.controls.find(c=>c.key===obj.key);if(d)inspector.append(el('small','',d.origin==='client'?'Client-relative native coordinates':'Window-relative docking coordinates'),el('small','',d.runtime?'Runtime-dependent control; content not simulated.':d.sprite?d.sprite.frames+' native sprite states, '+d.sprite.frame_width+' x '+d.sprite.height+' px':'Native resource control'))}
  const field=el('div','fields');
  if(isApp){put(field,fitField('Width',a.width,v=>update(a.key,'width',v)),fitField('Height',a.height,v=>update(a.key,'height',v)))}
  else{const [x,y,r,b]=obj.rect,ww=r-x,hh=b-y;put(field,fitField('X',x,v=>update(obj.key,'rect',[v,y,v+ww,b])),fitField('Y',y,v=>update(obj.key,'rect',[x,v,r,v+hh])),fitField('Width',ww,v=>update(obj.key,'rect',[x,y,x+v,b])),fitField('Height',hh,v=>update(obj.key,'rect',[x,y,r,y+v])));
   if(!(0<=x&&x<r&&r<=a.width&&0<=y&&y<b&&b<=a.height))inspector.append(el('p','error','Outside window bounds. Existing native exceptions are retained until changed.'));
   const style=textButtonStyle(obj);
   if(style!==null){
    const f=el('div','field'),sel=select([['center','Centered'],['origin','Top-left (native origin)']],(style&0x80)?'origin':'center');
    sel.setAttribute('aria-label','Native text placement');
    sel.onchange=()=>{const n=textButtonStyle(obj);if(n===null)return;const next=(sel.value==='origin'?n|0x80:n&~0x80)>>>0;update(obj.key,'style',/^0x/i.test(obj.style)?'0x'+next.toString(16):String(next))};
    put(f,el('label','','Native text placement'),sel);field.append(f)
   }
  }inspector.append(field);const t=fitField('English title / label',obj.title,v=>update(obj.key,'title',v),'text');t.style.marginTop='12px';inspector.append(t);const advanced=el('details','ui-advanced');advanced.open=true;advanced.append(el('summary','','Native properties'));
  advanced.append(fitField('Texture filename',obj.texture,v=>update(obj.key,'texture',v),'text'),fitField('Tile value',obj.tile,v=>update(obj.key,'tile',v)),fitField('Style flags (hex)',obj.style,v=>update(obj.key,'style',v),'text'));
  if(isApp){advanced.append(fitField('Surface format (21 / 26)',obj.format,v=>update(obj.key,'format',v)));if(a.created)advanced.append(fitField('New applet ID',obj.id,v=>update(obj.key,'id',v),'text'))}
  else{advanced.append(fitField('Control ID',obj.id,v=>update(obj.key,'id',v),'text'));const f=el('div','field'),sel=select(a.types,obj.type);sel.onchange=()=>update(obj.key,'type',sel.value);put(f,el('label','','Control type'),sel);advanced.append(f);obj.extra.forEach((v,i)=>advanced.append(fitField('Native flag '+(i+1),v,n=>{const next=obj.extra.slice();next[i]=n;update(obj.key,'extra',next)})))}
  for(const k of ['labels','help']){const d=el('details','ui-advanced');d.append(el('summary','',k==='labels'?'Localized titles':'Localized tooltip / help'));for(const [lang,v] of Object.entries(obj[k]||{}))d.append(fitField(lang,v,n=>update(obj.key,k,{...obj[k],[lang]:n}),'text'));advanced.append(d)}
  inspector.append(advanced);
  const u=usage.get(active),where=el('details','ui-advanced');where.open=true;where.append(el('summary','','Used in game'));
  if(u){where.append(el('p','',u.shortcut?'In-game shortcut: '+u.shortcut:'No direct hotkey found; see source opening references.'),el('small','mono',u.resource+':'+u.line),el('small','mono',u.mirror));if(!isApp){const pol=u.deletion.find(x=>x.key===obj.key);where.append(el('p','',pol?.reason||'New control: native ID and source review required.'))}
   for(const r of u.references.slice(0,10)){const b=btn(r.path.split('/').pop()+':'+r.line,()=>nativeOpen('source',r.path,r.sha256,r.line),'file-row');b.title=r.preview;where.append(b)}
   where.append(el('small','muted',u.note));
  }else where.append(el('p','',a.created?'New resource window: proposed native IDs and C++ registration review required before it can open in game.':'Source references loading or unavailable.'));inspector.append(where);
  if(!a.structural)inspector.append(el('div','note','This record contains legacy comments or irregular controls. Structural edits require full-text review; properties remain editable.'));
  inspector.append(el('small','','Selected controls: '+multi.size));
  inspector.append(el('h2','','Controls'));const all=btn('Window properties',()=>{choose(a.key);paint()},'file-row'+(selected===a.key?' selected':''));inspector.append(all);for(const c of a.controls){const b=btn('',e=>{choose(c.key,e.ctrlKey||e.shiftKey||e.metaKey);paint()},'file-row'+(multi.has(c.key)?' selected':''));put(b,el('strong','',c.id),el('small','',c.title||c.type));inspector.append(b)}
 }
 function nativeInsets(a){const flags=parseInt(a.style,0)||0;return flags&0x00200000?[0,0,0,0]:[4,flags&0x02000000?22:4,8,10]}
 function effectiveSize(a,m){return a.tile===1?[Math.ceil(a.width/16)*16,Math.ceil(a.height/16)*16]:[a.width,a.height]}
 function spriteFrame(frames){const state=stateSelect.value;if(frames===6)return {idle:1,hover:0,pressed:3,disabled:4,checked:3}[state];return {idle:1,hover:0,pressed:2,disabled:3,checked:2}[state]}
 function spriteImage(name,frames,state){const im=el('img','native-sprite');im.alt='';im.draggable=false;im.src='/v2/ui/sprite?'+new URLSearchParams({name,frames,state});return im}
 function nativeSkin(a,m,im,token){
  if(!showTextures)return;
  const edit=spec(a),changed=edit.create||Object.keys(edit.fields).length||edit.controls.length||edit.order;
  const body=changed?{sha256:hash,applet:edit}:{key:a.key,sha256:hash,width:a.width,height:a.height,rects:{}},key=JSON.stringify(body);
  let promise=skins.get(key);if(!promise){promise=api(changed?'/v2/ui/preview-edit':'/v2/ui/preview-skin',body);skins.set(key,promise);if(skins.size>24)skins.delete(skins.keys().next().value);promise.catch(()=>skins.delete(key))}
  promise.then(d=>{if(version!==generation||token!==paintToken||!im.isConnected)return;
   if(d.appearance&&!previewEdits.has(key)){if(a.created)d.appearance.controls.forEach((c,i)=>c.key=a.controls[i]?.key);previewEdits.set(key,d.appearance);if(previewEdits.size>24)previewEdits.delete(previewEdits.keys().next().value);paint();return}
   im.src=d.image;im.dataset.skinReady='true';if(d.warnings.length)previewInfo.append(el('small','error','Preview asset notes: '+d.warnings.join('; ')));if(d.review_reasons?.length)previewInfo.append(el('small','error','Deployment review: '+d.review_reasons.join('; ')))
  }).catch(e=>{if(version===generation&&token===paintToken)previewInfo.append(el('small','error',e.message))})
 }
 function paint(){
  const a=app(),baseline=appearances.get(active),token=++paintToken,ed=a?spec(a):null;const m=ed?previewEdits.get(JSON.stringify({sha256:hash,applet:ed}))||baseline:baseline;if(!a||!m){canvas.replaceChildren(el('div','note','Choose a native applet.'));inspector.replaceChildren();titleBar.textContent='Select a window';previewInfo.replaceChildren();buttons();return}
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
  win.onclick=e=>{if(e.target===win||e.target===hitLayer){choose(a.key);paint()}};
  for(let i=0;i<a.controls.length;i++){
   const c=a.controls[i],info=m.controls.find(x=>x.key===c.key)||{origin:(parseInt(c.style,0)&0x04000000)?'window':'client',label:c.type==='WTYPE_STATIC'?'static':c.type==='WTYPE_BUTTON'?'fallback-button':'none',runtime:true},[x,y,r,b]=c.rect,ox=info.origin==='client'?il:0,oy=info.origin==='client'?it:0;
   const rectStyle={left:(x+ox)+'px',top:(y+oy)+'px',width:Math.max(1,r-x)+'px',height:Math.max(1,b-y)+'px'};
   const drawn=el('div','native-control-visual'+(info.label==='fallback-button'?' native-fallback-button':''));drawn.dataset.control=c.key;Object.assign(drawn.style,rectStyle);visual.append(drawn);
   if(info.sprite&&showTextures){const im=spriteImage(info.sprite.name,info.sprite.frames,spriteFrame(info.sprite.frames));im.dataset.frame=String(spriteFrame(info.sprite.frames));drawn.append(im)}
   if(info.label!=='none'&&c.title){
    const text=el('span','native-label '+info.label,c.title);
    if(info.label==='choice')text.style.left=((info.sprite?.frame_width||14)+2)+'px';
    if(info.label==='text-button'&&((textButtonStyle(c)||0)&0x80))text.classList.add('native-nocenter');
    drawn.append(text)
   }
   if(!showGuides)continue;
   const invalid=r<=x||b<=y||x<0||y<0||x+ox<0||y+oy<0||r+ox>ww-(info.origin==='client'?ir:0)||b+oy>hh-(info.origin==='client'?ib:0);
   const node=el('div','game-control native-hit'+(multi.has(c.key)?' selected':'')+(invalid?' invalid':'')+(info.runtime?' runtime':''));
   Object.assign(node.style,rectStyle);node.dataset.control=c.key;node.title=c.id+' | local '+c.rect.join(', ')+' | '+info.origin+' relative';
   if(info.runtime&&!c.title)node.append(el('small','native-runtime-guide',c.id));
   if(selected===c.key)node.append(el('div','handle'));
   node.onpointerdown=e=>{if(e.button!==0)return;e.preventDefault();e.stopPropagation();w.focus({preventScroll:true});const resize=e.target.classList.contains('handle');if(e.ctrlKey||e.shiftKey||e.metaKey){choose(c.key,true);paint();return}if(!multi.has(c.key))choose(c.key);else selected=c.key;props();hitLayer.querySelectorAll('.native-hit').forEach(n=>n.classList.toggle('selected',multi.has(n.dataset.control)));const start=[e.clientX,e.clientY],before=c.rect.slice(),items=resize?[c]:selection();let next=[[c.key,before]],moved=false;node.setPointerCapture(e.pointerId);
    node.onpointermove=p=>{if(!node.hasPointerCapture(p.pointerId))return;const dx=Math.round((p.clientX-start[0])/zoom/snap)*snap,dy=Math.round((p.clientY-start[1])/zoom/snap)*snap;
     const [bw,bh]=clientBounds(a,c);next=resize?[[c.key,[before[0],before[1],Math.max(before[0]+1,Math.min(Math.max(bw,before[2]),before[2]+dx)),Math.max(before[1]+1,Math.min(Math.max(bh,before[3]),before[3]+dy))]]]:translated(a,items,dx,dy);
     moved=next.some(([k,r])=>JSON.stringify(r)!==JSON.stringify(object(a,k).rect));
     for(const [k,r] of next){const o=object(a,k),origin=(parseInt(o.style,0)&0x04000000)?[0,0]:[il,it],box={left:(r[0]+origin[0])+'px',top:(r[1]+origin[1])+'px',width:Math.max(1,r[2]-r[0])+'px',height:Math.max(1,r[3]-r[1])+'px'};for(const target of [...hitLayer.querySelectorAll('.native-hit'),...visual.querySelectorAll('.native-control-visual')])if(target.dataset.control===k)Object.assign(target.style,box)}};
    node.onpointerup=p=>{if(node.hasPointerCapture(p.pointerId))node.releasePointerCapture(p.pointerId);node.onpointermove=node.onpointerup=node.onpointercancel=null;if(!moved)paint();else transact(()=>{for(const [k,r] of next)object(a,k).rect=r})};node.onpointercancel=()=>paint()
   };
   hitLayer.append(node)
  }
  wrapper.append(win);space.append(wrapper);canvas.append(space);props()
 }
 async function action(exportDraft){if(!edits.size)return;const v=version;try{
   const body={sha256:hash,applets:[...edits.values()]};const j=await api(exportDraft?'/v2/ui/draft':'/v2/ui/validate',body);if(v!==version)return;
   if(exportDraft){toast('Paired UI draft '+j.id+' saved. Original unchanged.');status.textContent='Draft '+j.id+' created. '+(j.validation?.deployment_supported===false?'Source/ID review required before deployment.':'Review its diff in Drafts & review.');dirty=false}
   else{status.textContent='Validation passed: '+(j.added_windows||0)+' new windows, '+(j.removed_windows||0)+' removed windows; '+j.added_controls+' controls added, '+j.removed_controls+' deleted, '+(j.reordered_controls||0)+' reordered, '+j.changed_fields+' edits. '+(j.deployment_supported?'Paired deployment available.':'Source review required: '+j.review_reasons.join('; '))+' Original unchanged.';toast('Native layout validation passed')}
 }catch(e){toast(e.message);status.textContent=e.message}}
 w.addEventListener('keydown',e=>{if(['INPUT','TEXTAREA','SELECT'].includes(e.target.tagName)||e.target.isContentEditable)return;const mod=e.ctrlKey||e.metaKey;if(['ArrowLeft','ArrowRight','ArrowUp','ArrowDown'].includes(e.key)&&selection().length&&!mod){e.preventDefault();const step=e.shiftKey?10:1;nudge(e.key==='ArrowLeft'?-step:e.key==='ArrowRight'?step:0,e.key==='ArrowUp'?-step:e.key==='ArrowDown'?step:0)}else if(e.key==='Delete'&&selection().length){e.preventDefault();removeSelected()}else if(mod&&e.key.toLowerCase()==='c'){e.preventDefault();copySelection(false)}else if(mod&&e.key.toLowerCase()==='x'){e.preventDefault();copySelection(true)}else if(mod&&e.key.toLowerCase()==='v'){e.preventDefault();paste()}else if(mod&&e.key.toLowerCase()==='z'){e.preventDefault();history(e.shiftKey)}else if(mod&&e.key.toLowerCase()==='y'){e.preventDefault();history(true)}else if(mod&&e.key.toLowerCase()==='a'&&app()){e.preventDefault();multi=new Set(app().controls.map(c=>c.key));selected=multi.values().next().value||active;paint();buttons()}});
 search.oninput=list;list();mark();if(index.length)open(index[0].key);
};
