/* Unified pinned-table editor. Candidate generation is deliberately separate from Apply. */
window.openCoreResourceEditor=async function(table,initialRecord=null){
 const v=version,w=el('div','wrap');$('content').append(w);
 title(w,labels[table],'Native numeric fields with matching typed runtime projection. Prepare an isolated CoreJson release candidate; the active game and its compiled pins are not changed.');
 const bar=el('div','toolbar'),q=inp('Search record name or symbol');q.classList.add('grow');const left=el('div','pane'),right=el('div','pane'),split=el('div','split');put(split,left,right);w.append(bar,split);
 let page=1,request=0,hash=null,changes={},busy=false; if(initialRecord)q.value=initialRecord;
 async function load(){if(busy||!confirmLeave())return;dirty=false;changes={};const t=++request;left.replaceChildren(el('div','meta muted','Loading native records...'));right.replaceChildren(el('div','meta muted','Select a record.'));
  try{const j=await api('/v2/corejson/records?'+new URLSearchParams({table,q:q.value,page}));if(v!==version||t!==request)return;hash=j.sha256;left.replaceChildren(el('div','pane-head',fmt(j.total)+' records'));const list=el('div','list');left.append(list);
   for(const x of j.rows){const b=btn('',()=>open(x.id),'file-row');put(b,el('strong','',x.name),el('small','mono',x.id));list.append(b)}
   const f=el('div','toolbar');put(f,btn('Previous',()=>{page--;load()}),el('small','',page+' / '+Math.max(1,Math.ceil(j.total/50))),btn('Next',()=>{page++;load()}));f.firstChild.disabled=page<=1;f.lastChild.disabled=page*50>=j.total;left.append(f);if(initialRecord){const target=j.rows.find(x=>x.id===initialRecord);initialRecord=null;if(target)open(target.id)}
  }catch(e){err(left,e)}}
 async function open(id){if(busy||!confirmLeave())return;const t=++request;dirty=false;changes={};right.replaceChildren(el('div','meta muted','Opening native record...'));
  try{const j=await api('/v2/corejson/record?'+new URLSearchParams({table,id}));if(v!==version||t!==request)return;if(j.sha256!==hash)throw Error('Native table changed; search again.');
   const body=el('div','meta');right.replaceChildren(el('div','pane-head',j.name),body);put(body,el('small','mono',j.id),el('div','note','Only supported concrete integer cells can be edited. Native symbols, sentinel defaults, IDs and all other fields remain read-only.'));
   const tb=el('table','data-table');tb.append(put(el('tr'),el('th','','Native field / typed destination'),el('th','','Value')));
   for(const f of j.fields.filter(x=>x.editable)){const label=el('td'),cell=el('td'),i=inp('',f.value,'number');put(label,el('strong','',f.guide),el('small','mono',f.label+' / '+f.destination));i.min=f.min;i.max=f.max;i.step='1';i.oninput=()=>{if(i.value==='')changes[f.label]=null;else if(Number(i.value)===f.value)delete changes[f.label];else changes[f.label]=Number(i.value);dirty=Object.keys(changes).length>0;save.disabled=!dirty||busy};cell.append(i);tb.append(put(el('tr'),label,cell))}
   const save=btn('Prepare CoreJson candidate',async()=>{if(busy)return;
    if(Object.values(changes).some(x=>!Number.isInteger(x))){toast('Enter whole numbers.');return}
    if(!confirm('Prepare isolated native and typed JSON copies plus candidate source pins? No active game or binaries will be modified.'))return;
    busy=true;save.disabled=true;save.textContent='Validating candidate...';try{const d=await api('/v2/corejson/candidate',{table,id,sha256:hash,changes});if(v===version){dirty=false;toast('Candidate '+d.id+' validated and saved.');navigate('corejson',true)}}catch(e){toast(e.message)}finally{busy=false;save.textContent='Prepare CoreJson candidate';save.disabled=!dirty}
   },'primary');save.disabled=true;body.append(tb,save);
   const detail=el('details');detail.append(el('summary','','Read-only fields ('+j.fields.filter(x=>!x.editable).length+')'));const all=el('table','data-table');for(const f of j.fields.filter(x=>!x.editable))all.append(put(el('tr'),el('td','mono',f.label),el('td','',f.raw)));detail.append(all);body.append(detail);
  }catch(e){err(right,e)}}
 q.onkeydown=e=>{if(e.key==='Enter'){page=1;load()}};put(bar,q,btn('Search',()=>{page=1;load()},'primary'),btn('Release candidates',()=>navigate('corejson')));load()
};
window.openCoreJsonCandidates=async function(){
 const v=version,w=el('div','wrap');$('content').append(w);title(w,'CoreJson release candidates','Review synchronized native resources, lossless authoring JSON, typed runtime JSON and compiled source pins. Candidate generation is not installation.');
 const bar=el('div','toolbar');for(const id of ['items','monsters','skills','skill-levels'])bar.append(btn(labels[id],()=>navigate(id)));w.append(bar,el('div','note','A candidate needs a coordinated source-pin update, matching game binary rebuild, release checks and in-game QA before deployment. Never copy candidate files into the active runtime. No Apply button is provided for CoreJson here.'));
 try{const rows=await api('/v2/corejson/candidates');if(v!==version)return;if(!rows.length){w.append(el('p','','No CoreJson candidates yet. Select an editor to prepare one.'));return}
 for(const x of rows){const c=el('div','card');c.style.margin='12px 0';put(c,el('h3','',x.table+' - '+x.id),el('small','',x.created+' | '+x.files.length+' candidate files'),el('p','',!x.intact?'Candidate files failed integrity verification; regenerate.':x.stale?'Baseline changed; regenerate this candidate.':'Candidate bytes and baseline dependencies verified.'),el('p','','Release gate: '+x.candidate_gate_checks+' checks passed. Rebuild required. Native engine validation pending.'));
 const tb=el('table','data-table');tb.append(put(el('tr'),el('th','','Record / field'),el('th','','Before'),el('th','','After')));for(const f of x.changes)tb.append(put(el('tr'),el('td','',f.record+' / '+f.field),el('td','mono',String(f.before)),el('td','mono',String(f.after))));
 const detail=el('details');detail.append(el('summary','','Candidate files and SHA-256 fingerprints'));for(const f of x.files)detail.append(el('div','meta',f.path),el('small','mono',f.before+' -> '+f.after));c.append(tb,detail,el('small','mono','ResourceStudio/Drafts/CoreJsonCandidates/'+x.id));w.append(c)}
 }catch(e){err(w,e)}
};
