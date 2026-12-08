/* Native gameplay script editor. All saves are isolated three-copy review drafts. */
window.openGameplayEditor=async function(domain){
 const v=version,w=el('div','wrap');$('content').append(w);
 const descriptions={quests:'Inspect quest commands, conditions, rewards and referenced IDs. Edit supported numeric rewards, quantities and levels.',npcs:'Search NPC vendor category filters. Shop tab, job filter and rarity ranges are editable; the legacy total and category symbol stay locked.',drops:'Monster drop tables and item packs. Edit supported probabilities, quantities, gold ranges and pack duration.',events:'Global event drop rules. Probability editing preserves eligibility ranges and the native count sentinel.',settings:'Inspect native rate, EXP, job, karma, motion, party skill and other tables. Only characterized rate multipliers are editable.'};
 title(w,labels[domain],descriptions[domain]+' Saves are review drafts, never live edits.');
 const bar=el('div','toolbar'),source=select([]),q=inp('Search record, group or command');q.classList.add('grow');const status=el('div','note','Reading native resources...'),split=el('div','split'),left=el('div','pane'),right=el('div','pane');put(split,left,right);w.append(bar,status,split);
 let sources=[],prev='',page=1,req=0,hash=null,changes={},busy=false;
 const alive=()=>version===v&&w.isConnected;
 async function load(){if(busy||!confirmLeave()){source.value=prev;return}dirty=false;changes={};prev=source.value;const t=++req;left.replaceChildren(el('div','meta muted','Loading native records...'));right.replaceChildren(el('div','meta muted','Select a record.'));
  const meta=sources.find(x=>x.name===source.value);
  if(!meta||!meta.available){status.textContent=meta?.reason||'Resource unavailable';left.replaceChildren(el('div','note','Structured inspection disabled. Use project explorer for the original source.'));return}
  status.textContent=meta.name+' | '+fmt(meta.records)+' native records | '+fmt(meta.editable_records)+' with supported edits';
  try{const j=await api('/v2/gameplay/records?'+new URLSearchParams({domain,name:source.value,q:q.value,page}));if(!alive()||t!==req)return;hash=j.sha256;left.replaceChildren(el('div','pane-head',fmt(j.total)+' matching records'));const list=el('div','list');left.append(list);
   for(const x of j.rows){const b=btn('',()=>open(x.id),'file-row');put(b,el('strong','',x.name),el('small','',x.group+' | '+x.kind+' | line '+x.line+(x.editable?' | Editable':' | Inspect only')));list.append(b)}
   const f=el('div','toolbar');put(f,btn('Previous',()=>{page--;load()}),el('small','',page+' / '+Math.max(1,Math.ceil(j.total/50))),btn('Next',()=>{page++;load()}));f.firstChild.disabled=page<=1;f.lastChild.disabled=page*50>=j.total;left.append(f)
  }catch(e){err(left,e)}}
 async function open(id){if(busy||!confirmLeave())return;const t=++req;dirty=false;changes={};const name=source.value;right.replaceChildren(el('div','meta muted','Opening native record...'));
  try{const j=await api('/v2/gameplay/record?'+new URLSearchParams({domain,name,id}));if(!alive()||t!==req)return;if(j.sha256!==hash)throw Error('Native resource changed; reload the listing.');
   const body=el('div','meta');right.replaceChildren(el('div','pane-head',j.name),body);put(body,el('h3','',j.kind),el('small','mono',j.group+' | line '+j.line),el('p','','Only approved fields may be changed. Existing identities, script commands, comments, symbols and unsupported values are preserved.'));
   const save=btn('Save gameplay review draft',async()=>{if(busy||!dirty)return;if(Object.values(changes).some(x=>!Number.isFinite(x))){toast('Enter finite numeric values.');return}
    busy=true;save.disabled=true;try{const d=await api('/v2/gameplay/draft',{domain,name,id,sha256:hash,changes});if(alive()&&t===req){dirty=false;toast('Draft '+d.id+' saved. Three native copies staged for review.');navigate('drafts',true)}}catch(e){toast(e.message)}finally{busy=false;save.disabled=!dirty}
   },'primary');save.disabled=true;
   const table=el('table','data-table');table.append(put(el('tr'),el('th','','Native field'),el('th','','Value')));
   for(const f of j.fields){const label=el('td'),cell=el('td');put(label,el('strong','',f.label),el('small','',f.editable?'Editable':'Read only'));
    if(f.editable){const i=inp('',f.value,'number');i.min=f.min;i.max=f.max;i.step=f.decimal?'0.001':'1';i.oninput=()=>{const x=i.value===''?null:Number(i.value);if(x===Number(f.value))delete changes[f.key];else changes[f.key]=x;dirty=Object.keys(changes).length>0;save.disabled=!dirty||busy};cell.append(i);if(f.label.includes('probability')){const p=el('small','muted');const update=()=>p.textContent='Raw fraction: '+(Number(i.value)/3000000000*100).toFixed(5)+'% (before game modifiers)';i.addEventListener('input',update);update();cell.append(p)}}
    else cell.append(el('text','mono',f.value));
    table.append(put(el('tr'),label,cell))
   }
   body.append(table);if(j.items){body.append(el('h3','','Pack contents (read only)'));const table2=el('table','data-table');table2.append(put(el('tr'),el('th','','Item ID'),el('th','','Quantity'),el('th','','Ability option')));for(const item of j.items)table2.append(put(el('tr'),el('td','mono',item.item_id),el('td','',String(item.quantity)),el('td','',String(item.ability_option))));body.append(table2)}
   if(j.fields.some(f=>f.editable))body.append(save);else body.append(el('div','note','This record is inspection-only.'));body.append(el('small','','Native loader/startup validation is still required before installing a reviewed gameplay script.'))
  }catch(e){err(right,e)}}
 source.onchange=()=>{page=1;load()};q.onkeydown=e=>{if(e.key==='Enter'){page=1;load()}};put(bar,source,q,btn('Search',()=>{page=1;load()},'primary'));
 try{sources=await api('/v2/gameplay/sources?'+new URLSearchParams({domain}));if(!alive())return;source.replaceChildren(...sources.map(x=>option(x.name,x.name+(x.available?'':' (structured parser blocked)'))));source.value=sources.find(x=>x.available)?.name||sources[0]?.name;await load()}catch(e){err(status,e)}
};
