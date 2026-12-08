/* Bounded multi-record gameplay review drafts, one native resource at a time. */
window.openGameplayEditor=async function(domain){
 const v=version,w=el('div','wrap');$('content').append(w);
 const descriptions={quests:'Inspect quest commands and edit supported rewards, requirements, quest drops, timers and reward visibility.',npcs:'Inspect vendor category filters. Queue changes to shop tab, job filter and rarity ranges. Category symbols and legacy totals remain locked.',drops:'Inspect monster drop tables and item packs. Edit supported drop probabilities, quantities, gold ranges, pack duration and existing pack item quantities/options.',events:'Global event drop rules. Probability editing preserves eligibility ranges and the native count sentinel. Weather and Moon schedules have their own source-backed editor.',settings:'Inspect native rate, EXP, job, karma, motion, party skill and other tables. Edit characterized rate multipliers, character progression and existing starter item quantities. Other tables are inspection-only.'};
 title(w,labels[domain],descriptions[domain]+' Saves are review-only drafts, never live edits.');
 const bar=el('div','toolbar'),source=select([]),q=inp('Search record, group, command or field value');q.classList.add('grow');const status=el('div','note','Reading native resources...'),queue=el('div','card'),split=el('div','split'),left=el('div','pane'),right=el('div','pane');put(split,left,right);w.append(bar,status,queue,split);
 let sources=[],prev='',page=1,req=0,hash=null,busy=false,selected=null,inputs=[];const pending=new Map();
 const alive=()=>version===v&&w.isConnected;
 function sync(){
  if(!alive())return;dirty=pending.size>0;queue.replaceChildren();
  const toolbar=el('div','toolbar');toolbar.append(el('strong','',pending.size+' / 10 changed records'));
  const save=btn('Save gameplay review draft',async()=>{
   if(busy||!pending.size||!alive())return;
   for(const row of pending.values())for(const f of row.fields){const n=row.changes[f.key];if(n!==undefined&&(!Number.isFinite(n)||(!f.decimal&&!Number.isInteger(n))||n<f.min||n>f.max)){toast('Invalid value: '+row.name+' / '+f.label);return}}
   busy=true;source.disabled=true;inputs.forEach(i=>i.disabled=true);sync();
   try{const d=await api('/v2/gameplay/draft',{domain,name:prev,sha256:hash,edits:[...pending].map(([id,r])=>({id,changes:r.changes}))});if(alive()){pending.clear();dirty=false;toast('Draft '+d.id+' saved. Three native copies staged for review.');navigate('drafts',true)}}catch(e){if(alive())toast(e.message)}finally{busy=false;if(alive()){source.disabled=false;inputs.forEach(i=>i.disabled=false);sync()}}
  },'primary');save.disabled=busy||!pending.size;
  const clear=btn('Discard queued edits',()=>{if(!busy&&pending.size&&confirm('Discard all queued record changes?')){pending.clear();restoreSelection();sync()}});clear.disabled=busy||!pending.size;toolbar.append(save,clear);queue.append(toolbar);
  const review=el('details');review.open=pending.size>0;review.append(el('summary','','Review queued changes'));
  const table=el('table','data-table');table.append(put(el('tr'),...['Record / field','Before','After',''].map(k=>el('th','',k))));
  for(const [id,r] of pending){const remove=btn('Remove record',()=>{if(busy)return;pending.delete(id);if(selected?.id===id)restoreSelection();sync()});remove.disabled=busy;
   for(const f of r.fields.filter(f=>Object.prototype.hasOwnProperty.call(r.changes,f.key))){const l=el('td');put(l,el('strong','',r.group+' / '+r.kind),el('small','',f.label+' · line '+r.line));table.append(put(el('tr'),l,el('td','mono',f.value),el('td','mono',r.changes[f.key]===null?'Invalid / empty':String(r.changes[f.key])),put(el('td'),remove.cloneNode(true))));table.lastChild.lastChild.firstChild.onclick=remove.onclick}
  }
  if(pending.size){review.append(table);queue.append(review)}else queue.append(el('small','','Queue edits across record selections and pages. Changing source files discards the queue after confirmation.'));
 }
 function restoreSelection(){for(const i of inputs){i.value=i.dataset.original;i.dispatchEvent(new Event('input',{bubbles:true}))}}
 function clearSelection(){selected=null;inputs=[];right.replaceChildren(el('div','meta muted','Select a record.'))}
 async function load(){
  if(busy||!alive())return;const name=source.value;
  if(prev&&name!==prev&&pending.size&&!confirm('Discard queued edits and switch native resources?')){source.value=prev;return}
  if(name!==prev){if(prev)q.value='';pending.clear();hash=null;prev=name;page=1;sync()}
  const t=++req;left.replaceChildren(el('div','meta muted','Loading native records...'));clearSelection();
  const meta=sources.find(x=>x.name===name);
  if(!meta||!meta.available){status.textContent=meta?.reason||'Resource unavailable';left.replaceChildren(el('div','note','Structured inspection disabled. Use project explorer for the original source.'));return}
  status.textContent=meta.name+' | '+fmt(meta.records)+' native records | '+fmt(meta.editable_records)+' with supported edits';
  try{const j=await api('/v2/gameplay/records?'+new URLSearchParams({domain,name,q:q.value,page}));if(!alive()||t!==req)return;if(pending.size&&hash!==j.sha256)throw Error('Native source changed. Discard queued edits and reload.');hash=j.sha256;left.replaceChildren(el('div','pane-head',fmt(j.total)+' matching records'));const list=el('div','list');left.append(list);
   for(const x of j.rows){const b=btn('',()=>open(x.id),'file-row');put(b,el('strong','',x.name),el('small','',x.group+' | '+x.kind+' | line '+x.line+(x.editable?' | Editable':' | Inspect only')));list.append(b)}
   const f=el('div','toolbar');put(f,btn('Previous',()=>{if(!busy){page--;load()}}),el('small','',page+' / '+Math.max(1,Math.ceil(j.total/50))),btn('Next',()=>{if(!busy){page++;load()}}));f.firstChild.disabled=page<=1;f.lastChild.disabled=page*50>=j.total;left.append(f)
  }catch(e){if(alive()&&t===req)err(left,e)}
 }
 async function open(id){
  if(busy||!alive())return;const t=++req,name=prev;clearSelection();right.replaceChildren(el('div','meta muted','Opening native record...'));
  try{const j=await api('/v2/gameplay/record?'+new URLSearchParams({domain,name,id}));if(!alive()||t!==req||busy)return;if(j.sha256!==hash)throw Error('Native resource changed; reload the listing.');selected=j;
   const body=el('div','meta');right.replaceChildren(el('div','pane-head',j.name),body);put(body,el('h3','',j.kind),el('small','mono',j.group+' | line '+j.line),el('p','','Only approved fields may change. Existing identities, commands, comments and symbols are preserved.'));
   const table=el('table','data-table');table.append(put(el('tr'),el('th','','Native field'),el('th','','Value')));
   for(const f of j.fields){const label=el('td'),cell=el('td');put(label,el('strong','',f.label),el('small','',f.editable?'Editable':'Read only'));
    if(f.editable){const saved=pending.get(id)?.changes;const i=inp('',saved&&Object.prototype.hasOwnProperty.call(saved,f.key)?(saved[f.key]??''):f.value,'number');i.dataset.field=f.key;i.dataset.original=f.value;i.min=f.min;i.max=f.max;i.step=f.decimal?'any':'1';inputs.push(i);
     i.oninput=()=>{if(busy||!alive()||t!==req)return;const existing=pending.get(id);const changes={...(existing?.changes||{})};const x=i.value===''?null:Number(i.value);
      if(x===Number(f.value))delete changes[f.key];else if(!existing&&pending.size>=10){i.value=f.value;toast('The 10-record limit is reached. Save or remove a queued record first.');return}else if(!Object.prototype.hasOwnProperty.call(changes,f.key)&&Object.keys(changes).length>=8){i.value=f.value;toast('Choose at most 8 fields per record.');return}else changes[f.key]=x;
      if(Object.keys(changes).length)pending.set(id,{...j,changes});else pending.delete(id);sync()};
     cell.append(i);if(f.label.includes('probability')){const p=el('small','muted');const update=()=>p.textContent='Raw fraction: '+(Number(i.value)/3000000000*100).toFixed(5)+'% (before game modifiers)';i.addEventListener('input',update);update();cell.append(p)}}
    else cell.append(el('text','mono',f.value));table.append(put(el('tr'),label,cell))
   }
   body.append(table);if(j.items){body.append(el('h3','','Original pack contents'));managementTable(body,['Item ID','Quantity','Enhancement option'],j.items.map(i=>[i.item_id,String(i.quantity),String(i.ability_option)]))}
   if(j.fields.some(f=>f.editable))body.append(btn('Reset selected record',()=>{if(!busy){pending.delete(id);restoreSelection();sync()}}));else body.append(el('div','note','This record is inspection-only.'));
   body.append(el('small','','Native loader/startup validation is required before installing a reviewed gameplay script.'));
  }catch(e){if(alive()&&t===req)err(right,e)}
 }
 source.onchange=()=>load();const search=()=>{if(!busy){page=1;load()}};q.onkeydown=e=>{if(e.key==='Enter')search()};put(bar,source,q,btn('Search',search,'primary'));if(domain==='events')bar.append(btn('Weather & moon settings',()=>navigate('event-climate')));sync();
 try{sources=await api('/v2/gameplay/sources?'+new URLSearchParams({domain}));if(!alive())return;source.replaceChildren(...sources.map(x=>option(x.name,x.name+(x.available?'':' (structured parser blocked)'))));source.value=sources.find(x=>x.available)?.name||sources[0]?.name;await load()}catch(e){if(alive())err(status,e)}
};
