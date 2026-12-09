const $=id=>document.getElementById(id);
const el=(tag,cls='',text)=>{const e=document.createElement(tag);if(cls)e.className=cls;if(text!==undefined)e.textContent=text;return e};
const put=(p,...nodes)=>{for(const n of nodes)p.append(n);return p};
const btn=(label,fn,cls='')=>{const b=el('button',cls,label);b.onclick=fn;return b};
const inp=(placeholder,value='',type='text')=>{const e=el('input');e.type=type;e.placeholder=placeholder;e.value=value;return e};
const option=(value,text=value)=>{const e=el('option','',text);e.value=value;return e};
const select=(items,value)=>{const e=el('select');items.forEach(v=>e.append(option(typeof v==='string'?v:v[0],typeof v==='string'?v:v[1])));if(value!==undefined)e.value=value;return e};
const fmt=n=>Number(n).toLocaleString();
const size=n=>n<1024?n+' B':n<1048576?(n/1024).toFixed(1)+' KB':(n/1048576).toFixed(1)+' MB';
const clone=x=>JSON.parse(JSON.stringify(x));
let view='home',version=0,stats=null,currentFile=null,queryState={q:'',root:'',kind:'',page:1},dirty=false,toastTimer;
const groups=[
 ['Workspace',[['home','Overview','\u25a6'],['files','Project explorer','\u2315'],['drafts','Drafts & review','\u2630']]],
 ['Source',[['source','Source center','\u25a4'],['source-files','Source files','\u25a7'],['qa','Tests & QA','\u2611']]],
 ['Programs',[['servers','Server Control Center','\u25a5'],['build','Build manager','\u2692'],['coordinated-release','Coordinated build & installation','\u2692'],['release','Release & recovery','\u25a4'],['corejson','CoreJson release candidates','\u25c7'],['program-files','Server program files','\u25cb']]],
 ['Database',[['database','Database center','\u2699'],['database-files','SQL & database files','\u25a4']]],
 ['Resources',[['ui','UI layout editor','\u25a3'],['items','Item editor','\u25c7'],['monsters','Monster & NPC editor','\u25ce'],['skills','Skill editor','\u2726'],['skill-levels','Skill levels','\u2699'],['drops','Drops & rewards','\u25bd'],['npcs','NPC shops & scripts','\u2302'],['quests','Quest editor','\u2611'],['world','World & terrain','\u25eb'],['multi-terrain','Connected terrain editor','\u25eb'],['terrain-surface','Terrain texture & water','\u25eb'],['world-minimap','World minimap generator','\u25eb'],['world-create','New world & landscape','\u25eb'],['world-scene','3D world scene','\u25c8'],['placements','World objects & NPCs','\u25c9'],['character-compose','Character & equipment preview','\u25c8'],['models','Models & animations','\u25c8'],['model-create','New static O3D','\u25c8'],['effects','Effects & particles','\u2728'],['sfx-create','New native effect','\u2728'],['textures','Textures & icons','\u25a7'],['audio','Audio & music','\u266b'],['collection','Collection & pets','\u2606'],['events','Events & weather','\u25d0'],['event-climate','Weather & moon settings','\u2600'],['localization','Localization','Aa'],['settings','Gameplay settings','\u2637'],['native','All native text','\u2261']]],
 ['Client',[['client','Client center','\u25c9'],['client-files','Client files','\u25a7'],['legacy','Classic ResourceStudio','\u25a6']]]];
const legacy={items:'/item-properties',monsters:'/mover-properties',npcs:'/grouped-center',quests:'/grouped-center',localization:'/original-text',settings:'/grouped-center',native:'/original-text',source:'/source-center',client:'/client-center',servers:'/server-center',database:'/database-center',build:'/program-center',legacy:'/legacy'};
const filters={drops:'Drops & rewards',world:'World & terrain',models:'Models / animation / effects',textures:'Textures & images',audio:'Audio',events:'Events & weather',qa:'Builds & QA'};
const labels=Object.fromEntries(groups.flatMap(x=>x[1]).map(x=>[x[0],x[1]]));
async function api(path,data){const r=await fetch(path,data===undefined?{}:{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(data)});const j=await r.json();if(!r.ok||j.error)throw Error(j.error||'Request failed');return j}
function toast(s){const x=$('toast');x.textContent=s;x.style.display='block';clearTimeout(toastTimer);toastTimer=setTimeout(()=>x.style.display='none',4000)}
function err(p,e){p.replaceChildren(el('div','note error',e.message||String(e)))}
function title(p,h,sub){put(p,el('h1','',h),el('p','',sub))}
function confirmLeave(){return !dirty||confirm('Discard unsaved editor changes?')}
function setTheme(theme){document.documentElement.dataset.theme=theme;localStorage.setItem('original-studio-theme',theme);$('theme').textContent=theme==='dark'?'\u263c   Light mode':'\u263d   Dark mode';try{const doc=$('legacy-frame')?.contentDocument;doc?.documentElement.setAttribute('data-theme',theme)}catch{}}
setTheme(localStorage.getItem('original-studio-theme')||'dark');$('theme').onclick=()=>setTheme(document.documentElement.dataset.theme==='dark'?'light':'dark');
$('collapse').onclick=()=>{$('sidebar').classList.add('hidden');$('expand').classList.remove('hidden')};$('expand').onclick=()=>{$('sidebar').classList.remove('hidden');$('expand').classList.add('hidden')};
for(const [g,items] of groups){const section=el('details','nav-section');section.open=g==='Workspace'||g==='Resources';section.dataset.group=g;section.append(el('summary','nav-label',g));for(const [id,name,symbol] of items){const b=btn('',()=>navigate(id),'nav-item');b.dataset.nav=id;put(b,el('span','nav-symbol',symbol),el('span','',name));section.append(b)}$('nav').append(section)}
$('sidebar').querySelector('.new').onclick=()=>navigate('home');
$('refresh').onclick=async()=>{const b=$('refresh');b.disabled=true;b.textContent='Indexing...';try{stats=await api('/v2/refresh',{});toast(fmt(stats.count)+' files indexed');if(view==='home')home();if(view==='files')loadFiles()}catch(e){toast(e.message)}finally{b.disabled=false;b.textContent='\u21bb Refresh'}};
window.addEventListener('beforeunload',e=>{if(dirty){e.preventDefault();e.returnValue=''}});
function navigate(id,force=false,record=null){
 if(!force&&!confirmLeave())return;dirty=false;view=id;version++;currentFile=null;$('content').classList.remove('frame-mode');$('content').replaceChildren();$('crumb').textContent=labels[id]||'Workspace';
 document.querySelectorAll('.nav-item').forEach(x=>{const active=x.dataset.nav===id;x.classList.toggle('active',active);if(active)x.closest('details').open=true});
 location.hash=id;
 if(id==='home')home();else if(id==='ui')window.openLayoutEditor($('content'));else if(id==='drafts')drafts();else if(['items','monsters','skills','skill-levels'].includes(id))window.openCoreResourceEditor(id,record);else if(id==='corejson')window.openCoreJsonCandidates();else if(id==='event-climate')window.openEventClimate();else if(id==='character-compose')window.openCharacterComposer();else if(['quests','npcs','drops','events','settings'].includes(id))window.openGameplayEditor(id);
 else if(id==='world')window.openWorldEditor();else if(id==='multi-terrain')window.openMultiTileTerrain();else if(id==='terrain-surface')window.openTerrainSurface();else if(id==='world-minimap')window.openWorldMinimap();else if(id==='world-create')window.openWorldCreate();else if(id==='world-scene')window.openWorldScene();else if(id==='placements')window.openPlacementEditor();else if(id==='models'||id==='effects')window.openMotionEffects(id);else if(id==='sfx-create')window.openSfxCreate();else if(id==='model-create')window.openModelCreate();else if(id==='servers')window.openServerManager();else if(id==='source')window.openSourceManagement();else if(id==='qa')window.openQARegister();else if(id==='build')window.openBuildManagement();else if(id==='coordinated-release')window.openCoordinatedRelease();else if(id==='release')window.openReleaseCenter();else if(id==='localization')window.openLocalizationEditor();else if(id==='collection')window.openCollectionEditor();else if(id==='database')window.openDatabaseManagement();else if(id==='client')window.openClientManagement();
 else if(legacy[id])openLegacy(id);else{const rootMap={'source-files':'Source','program-files':'Server','database-files':'Database','client-files':'Client'};queryState={q:id==='collection'?'collection':id==='program-files'?'Program/':'',root:rootMap[id]||'',kind:filters[id]||'',page:1};explorer(id)}
}
function openLegacy(id){const main=$('content');main.classList.add('frame-mode');const f=el('iframe','frame');f.id='legacy-frame';f.title=labels[id];f.src=legacy[id];f.onload=()=>{try{f.contentDocument.documentElement.dataset.theme=document.documentElement.dataset.theme;const domain=f.contentDocument.getElementById('domain');const map={npcs:'npcs',quests:'quests',settings:'gameplay'};if(domain&&map[id]){domain.value=map[id];domain.dispatchEvent(new Event('change'))}}catch{}};main.append(f)}
async function home(){let v=version,p=$('content');p.replaceChildren();const w=el('div','wrap');p.append(w);const h=el('div','hero');put(h,el('div','eyebrow','Your development workspace'),el('h1','','Original Studio'),el('p','','Manage FlyFF Original V5 from one local workspace. Your game resources remain unchanged until a reviewed deployment.'));w.append(h);
 try{stats=stats||await api('/v2/stats');const ui=await api('/v2/ui');if(v!==version)return;const m=el('div','grid');for(const [k,x,n] of [['Project files',fmt(stats.count),'Across all indexed project folders'],['Project size',(stats.bytes/1073741824).toFixed(2)+' GB','Including builds and existing backups'],['Native UI',fmt(ui.rows.length)+' / '+fmt(ui.controls),'Applet records / controls'],['Workers',String(stats.workers),'Parallel project indexing']]){const c=el('div','card');put(c,el('small','',k),el('div','metric',x),el('small','',n));m.append(c)}w.append(m);
 const search=el('div','toolbar');const q=inp('Search across all project files');q.classList.add('grow');const go=()=>{navigate('files');queryState.q=q.value;const si=$('file-search');if(si){si.value=q.value;loadFiles()}};q.onkeydown=e=>{if(e.key==='Enter')go()};put(search,q,btn('Search',go,'primary'));w.append(search);
 w.append(el('h2','','Project centers'));const centers=el('div','grid center-grid');for(const [id,name,desc] of [['source','Source','C++ source, symbols, code references and tests.'],['servers','Programs','Server controls, channel status, builds and save journals.'],['database','Database','SQL schema, migrations, table counts and backups.'],['ui','Resources','UI, gameplay tables, worlds, models, effects, and assets.'],['client','Client','Runtime identity, client resources and configuration inspection.']]){const c=btn('',()=>navigate(id),'card action');put(c,el('h3','',name),el('p','',desc));centers.append(c)}w.append(centers);
 w.append(el('h2','','Continue working'));const cards=el('div','grid');for(const [id,name,desc] of [['ui','UI layout editor','Move, resize and relabel native V5 controls. Review paired draft changes before applying.'],['items','Item editor','Existing named-field editor and reviewed native/JSON drafts.'],['files','Project explorer','Search all folders, inspect assets and save isolated text drafts.'],['drafts','Draft review','Compare original and proposed bytes before promotion.'],['servers','Server manager','Existing guarded local start/stop workflow.'],['skills','Skill editor','Search actual active skill records and level properties.']]){const c=btn('',()=>navigate(id),'card action');put(c,el('h3','',name),el('p','',desc));cards.append(c)}w.append(cards);
 w.append(el('h2','','Project coverage'));const tbl=el('table','data-table');for(const [root,n] of Object.entries(stats.roots)){const tr=el('tr');const b=btn(root,()=>{navigate('files');queryState.root=root;$('file-root').value=root;loadFiles()},'ghost');put(tr,put(el('td'),b),el('td','',fmt(n)+' files'));tbl.append(tr)}w.append(tbl);w.append(el('div','note','All file classes are discoverable. Native spawn, terrain height, animation and SFX editors now support scoped review drafts. Full 3D modeling, world-object editing and unsupported formats remain separate native-format work. Credentials, recovery packets and private backups are metadata-only. No game source or data is automatically rewritten.'));
 }catch(e){if(v===version)err(w,e)}}
async function explorer(id){const v=version,p=$('content'),w=el('div','wrap');p.append(w);title(w,labels[id], 'Search and inspect the actual Original project. Generic text editing produces a draft only.');try{stats=stats||await api('/v2/stats');if(v!==version)return;
 const bar=el('div','toolbar'),q=inp('Search filename or path',queryState.q);q.id='file-search';q.classList.add('grow');const root=select([['','All folders'],...Object.keys(stats.roots)],queryState.root);root.id='file-root';const kind=select([['','All file categories'],...Object.keys(stats.categories).sort()],queryState.kind);kind.id='file-kind';
 const run=()=>{queryState={q:q.value,root:root.value,kind:kind.value,page:1};loadFiles()};q.onkeydown=e=>{if(e.key==='Enter')run()};root.onchange=kind.onchange=run;put(bar,q,root,kind,btn('Search',run,'primary'));w.append(bar);
 const split=el('div','split'),left=el('div','pane'),right=el('div','pane');const head=el('div','pane-head','Files');head.id='file-count';const list=el('div','list');list.id='file-list';const page=el('div','toolbar');page.style.padding='0 10px';page.id='file-page';put(left,head,list,page);right.id='file-detail';put(right,el('div','pane-head','File inspector'),el('div','meta muted','Select a file from the list.'));put(split,left,right);w.append(split);loadFiles()}catch(e){if(v===version)err(w,e)}}
let fileRequest=0;
async function loadFiles(){const l=$('file-list');if(!l)return;const v=version,req=++fileRequest;l.replaceChildren(el('div','meta muted','Searching...'));try{const j=await api('/v2/files?'+new URLSearchParams({...queryState,limit:80}));if(v!==version||req!==fileRequest)return;l.replaceChildren();$('file-count').textContent=fmt(j.total)+' matching files';for(const x of j.rows){const b=btn('',()=>inspectFile(x.id,b),'file-row');put(b,el('strong','',x.name),el('small','',x.folder+' - '+size(x.size)+(x.protected?' - Protected':'')));l.append(b)}if(!j.rows.length)l.append(el('div','meta muted','No files match.'));const page=$('file-page');page.replaceChildren(btn('\u2190 Previous',()=>{queryState.page--;loadFiles()}),el('small','',j.page+' / '+Math.max(1,Math.ceil(j.total/j.limit))),btn('Next \u2192',()=>{queryState.page++;loadFiles()}));page.firstChild.disabled=j.page<=1;page.lastChild.disabled=j.page*j.limit>=j.total}catch(e){if(v===version)err(l,e)}}
async function inspectFile(id,b){if(!confirmLeave())return;dirty=false;const v=version,p=$('file-detail');currentFile=id;document.querySelectorAll('.file-row.selected').forEach(x=>x.classList.remove('selected'));b.classList.add('selected');p.replaceChildren(el('div','meta muted','Opening file...'));try{const x=await api('/v2/file?'+new URLSearchParams({id}));if(v!==version||currentFile!==id)return;p.replaceChildren(el('div','pane-head',x.name));const w=el('div','meta');p.append(w);put(w,el('small','mono',x.id),el('p','',x.category+' - '+size(x.size)+(x.encoding?' - '+x.encoding:'')));if(x.note)w.append(el('div','note',x.note));if(x.sha256)w.append(el('small','mono','SHA-256: '+x.sha256));
 if(x.name.toLowerCase()==='resdata.inc'&&x.id==='Client/resdata.inc')w.append(btn('Open visual UI editor',()=>navigate('ui'),'primary'));
 if(x.preview_data_url){const im=el('img','asset-image');im.src=x.preview_data_url;im.alt=x.name;w.append(im)}
 if(x.mode==='asset'&&['.wav','.mp3','.ogg'].includes(x.extension)){
  const player=el('audio');player.controls=true;player.preload='none';player.src='/v2/audio?'+new URLSearchParams({id:x.id});player.style.width='100%';w.append(player);
 }
 if(x.mode==='asset'&&x.id.startsWith('Client/')&&['.dds','.tga','.bmp','.png','.jpg','.jpeg','.gif','.webp','.wav','.mp3','.ogg'].includes(x.extension)&&x.size<=16*1024*1024)window.mountAssetLibrary(w,x,v);else if(x.replacement_supported){const box=el('div','card');put(box,el('h3','','Replace asset (draft only)'),el('p','','Choose an edited native file with matching format and dimensions or PCM settings. The active resource will not change.'));
  const file=el('input');file.type='file';file.accept=x.extension;const save=btn('Save replacement draft',async()=>{if(!file.files.length)return;const f=file.files[0];if(f.size>4000000){toast('Replacement exceeds 4 MB');return}try{const base64=await new Promise((ok,fail)=>{const fr=new FileReader();fr.onload=()=>ok(String(fr.result).split(',')[1]);fr.onerror=fail;fr.readAsDataURL(f)});const d=await api('/v2/asset/draft',{id:x.id,sha256:x.sha256,base64});toast('Replacement draft '+d.id+' saved.');navigate('drafts')}catch(e){toast(e.message)}},'primary');put(box,file,save);w.append(box);
 }
 if(x.mode==='asset'){const meta=Object.entries(x).filter(([k,v])=>!['preview_data_url','id','name','folder','sha256','text'].includes(k)&&['number','string','boolean'].includes(typeof v));const t=el('table','data-table');for(const [k,v] of meta)t.append(put(el('tr'),el('td','',k),el('td','',String(v))));w.append(t)}
 if(x.mode==='text'){if(x.editable)w.append(btn('Open in native editor',()=>nativeOpen('project-text',x.id,x.sha256,1)));const area=el('textarea','editor');area.value=x.text;area.readOnly=!x.editable;area.spellcheck=false;area.oninput=()=>dirty=true;w.append(area);if(x.editable){const bar=el('div','toolbar');put(bar,btn('Reset',()=>{area.value=x.text;dirty=false}),btn('Save review draft',async()=>{try{const d=await api('/v2/text/draft',{id:x.id,sha256:x.sha256,text:area.value});dirty=false;toast('Draft '+d.id+' saved - original unchanged')}catch(e){toast(e.message)}},'primary'));w.append(bar)}}
 }catch(e){if(v===version)err(p,e)}}
async function drafts(){
 const v=version,w=el('div','wrap');$('content').append(w);
 title(w,'Drafts & review','Review, validate and deploy native resource changes. No executable, SQL or generated CoreJson files are applied from this screen.');
 try{
  const [list,status]=await Promise.all([api('/v2/drafts'),api('/v2/promotions')]);if(v!==version)return;
  w.append(el('div','note',status.blocked?'Incomplete or active transaction: deployment blocked pending completion or manual review.':status.offline?'Game processes are offline. Reviewed resource application is available.':'Game processes or compilers are running. Deployment requires a normal shutdown.'));
  const latest=status.history.find(x=>x.state==='applied');
  if(latest){
   const c=el('div','card'),kind=latest.kind||'Native UI layout',ui=kind==='Native UI layout',word=ui?'UNDO UI':'UNDO RESOURCE';
   const undo=btn('Undo latest applied change',async()=>{if(prompt('Restore exact pre-edit files? Type '+word+' to confirm.')!==word)return;try{undo.disabled=true;await api(ui?'/v2/ui/undo':'/v2/deploy/undo',{id:latest.id,confirm:word});toast('Previous resource files restored and verified');navigate('drafts',true)}catch(e){toast(e.message);undo.disabled=false}},'primary');undo.disabled=!status.offline||status.blocked;
   put(c,el('h3','','Latest applied change'),el('p','',kind),el('small','mono',latest.id),undo);w.append(c)
  }
  if(status.history.length){
   const h=el('details','card');h.append(el('summary','','Deployment history ('+status.history.length+')'));const table=el('table','data-table');table.append(put(el('tr'),el('th','','Transaction'),el('th','','State'),el('th','','Files')));
   for(const x of status.history){table.append(put(el('tr'),el('td','',(x.kind||'Native UI layout')+' | '+x.id),el('td','',x.state),el('td','',String(x.files?.length??0))))}h.append(table);w.append(h)
  }
  if(!list.length){w.append(el('div','note','No new drafts yet. Save a native resource draft from an editor to review it here.'));return}
  for(const d of list){
   const c=el('div','card');c.style.margin='10px 0';
   const deployable=status.supported.includes(d.kind)&&(d.kind==='Native UI layout'||!!d.validation?.replay_v1);
   put(c,el('h3','',d.kind+' - '+d.id),el('small','',d.created+' - '+d.files.length+' files - '+(deployable?'Replay validation available':'Review only')),btn('Review changes',async()=>{
    try{
     const j=await api('/v2/draft?id='+d.id);if(v!==version)return;let pane=c.querySelector('.review');if(!pane){pane=el('div','review');c.append(pane)}pane.replaceChildren();
     for(const f of j.files){put(pane,el('h3','',f.path+(f.stale?' - Source changed':'')),el('small','mono',f.before+' -> '+f.after));const diff=el('pre','diff');for(const line of f.diff.split('\n'))diff.append(el('div',line.startsWith('+')?'diff-add':line.startsWith('-')?'diff-del':'',line||' '));pane.append(diff)}
     if(j.validation){
      const validation=el('details');validation.append(el('summary','','Validation and edit details'));const pre=el('pre','diff',JSON.stringify(j.validation,null,2));validation.append(pre);pane.append(validation)
     }
     if(j.kind==='Native new model package'){
      pane.append(el('div','note','New model package: both client/server targets must be absent. Native registration, collision, LOD and deployment review required; no direct Apply.'));
      const exportBtn=btn('Download verified model ZIP',async()=>{exportBtn.disabled=true;try{await window.downloadNewModel(j.id,j.validation.name);toast('Verified model package exported')}catch(e){toast(e.message)}finally{exportBtn.disabled=false}},'primary');
      pane.append(exportBtn);return
     }
     if(j.kind==='Native new effect package'){
      pane.append(el('div','note','New effect package: the client SFX target must be absent. Native registration and deployment review required; no direct Apply.'));
      const exportBtn=btn('Download verified effect ZIP',async()=>{exportBtn.disabled=true;try{await window.downloadNewEffect(j.id,j.validation.name);toast('Verified effect package exported')}catch(e){toast(e.message)}finally{exportBtn.disabled=false}},'primary');
      pane.append(exportBtn);return
     }
     if(j.kind==='Native new world package'){
      pane.append(el('div','note','New world package: all file targets must be absent. Native registration, world ID and entry/revival review are required before any live deployment.'));
      const exportBtn=btn('Download verified world ZIP',async()=>{exportBtn.disabled=true;try{await window.downloadNewWorld(j.id,j.validation.name);toast('Verified world package exported')}catch(e){toast(e.message)}finally{exportBtn.disabled=false}},'primary');
      pane.append(exportBtn);return
     }
     if(!deployable){pane.append(el('div','note','Review only. This format or older draft requires its own deployment gate. Resave older native drafts from their editor.'));return}
     if(j.files.some(f=>f.stale)){pane.append(el('div','note error','Source changed after draft creation. Reopen the resource and save a new draft.'));return}
     const result=el('div','meta'),validate=btn('Validate native draft',async()=>{
      validate.disabled=true;result.replaceChildren(el('small','','Replaying native writer against current resource bytes...'));
      try{
       const p=await api('/v2/deploy/preview',{id:j.id});if(v!==version)return;
       result.replaceChildren(el('div','note','Native replay passed. Exact proposed bytes and file targets verified.'),el('p','',p.note));
       for(const f of p.files)result.append(el('small','mono',f.path+' | '+size(f.bytes_before)+' -> '+size(f.bytes_after)));
       result.append(el('h3','','Verified field changes ('+fmt(p.change_count)+')'));
       const compare=el('table','data-table');compare.append(put(el('tr'),el('th','','Record / field'),el('th','','Before'),el('th','','After')));
       for(const x of p.changes){const label=el('td');put(label,el('strong','',x.record),el('small','',x.field));compare.append(put(el('tr'),label,el('td','mono',JSON.stringify(x.before)),el('td','mono',JSON.stringify(x.after))))}
       result.append(compare);if(p.changes_truncated)result.append(el('small','','Showing the first 150 fields. All '+fmt(p.change_count)+' changes were replay-validated; full edit details remain in the draft.'));
       const apply=btn(j.kind==='Native UI layout'?'Apply paired UI draft':'Apply native resource draft',async()=>{
        if(prompt('Apply only the reviewed files above, with verified rollback backups? Close all game processes and do not start external launchers during deployment. Type '+p.confirmation+' to confirm.')!==p.confirmation)return;
        apply.disabled=true;
        try{await api(j.kind==='Native UI layout'?'/v2/ui/apply':'/v2/deploy/apply',{id:j.id,confirm:p.confirmation,review_sha256:p.review_sha256});toast('Native resources applied and verified. In-game testing still required.');navigate('drafts',true)}catch(e){toast(e.message);apply.disabled=false}
       },'primary');apply.disabled=!status.offline||status.blocked;result.append(apply)
      }catch(e){err(result,e)}finally{validate.disabled=false}
     },'primary');pane.append(validate,result)
    }catch(e){toast(e.message)}
   }));w.append(c)
  }
 }catch(e){err(w,e)}
}
async function records(table){const v=version,w=el('div','wrap');$('content').append(w);title(w,labels[table],'Actual active CoreJson records. This inspector is read-only; use the existing structured editors or reviewed native drafts for edits.');let page=1;const bar=el('div','toolbar'),q=inp('Search skill name, symbol or ID');q.classList.add('grow');const pane=el('div','split'),l=el('div','pane'),r=el('div','pane'),foot=el('div','toolbar');put(pane,l,r);const load=async()=>{l.replaceChildren(el('div','meta muted','Loading records...'));try{const j=await api('/v2/records?'+new URLSearchParams({table,q:q.value,page}));if(v!==version)return;l.replaceChildren(el('div','pane-head',fmt(j.total)+' records'));const list=el('div','list');l.append(list);for(const x of j.rows){const b=btn('',()=>{r.replaceChildren(el('div','pane-head',x.symbol));const t=el('table','data-table');for(const [k,v] of Object.entries(x.properties))t.append(put(el('tr'),el('td','',k),el('td','',typeof v==='object'?JSON.stringify(v):String(v))));r.append(t)},'file-row');put(b,el('strong','',x.names?.[1]||x.symbol),el('small','',x.symbol));list.append(b)}foot.replaceChildren(btn('\u2190 Previous',()=>{page--;load()}),el('small','',page+' / '+Math.max(1,Math.ceil(j.total/30))),btn('Next \u2192',()=>{page++;load()}));foot.firstChild.disabled=page<=1;foot.lastChild.disabled=page*30>=j.total}catch(e){err(l,e)}};q.onkeydown=e=>{if(e.key==='Enter'){page=1;load()}};put(bar,q,btn('Search',()=>{page=1;load()},'primary'));put(w,bar,pane,foot);load()}
navigate(labels[location.hash.slice(1)]?location.hash.slice(1):'home',true);
