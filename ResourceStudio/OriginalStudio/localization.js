/* Native linked text editor. English edit scope intentionally conservative. */
window.openLocalizationEditor=async function(){
 const v=version,w=el('div','wrap');$('content').append(w);title(w,'Localization','Browse all six native language entries and linked text IDs. Edit supported English prose without changing the other translations, format arguments or numeric definitions.');
 const bar=el('div','toolbar'),q=inp('Search text ID or English text'),status=el('div','note','Reading linked native text...'),queue=el('div','card'),split=el('div','split'),left=el('div','pane'),right=el('div','pane');q.classList.add('grow');put(split,left,right);w.append(bar,status,queue,split);
 let page=1,req=0,hash=null,defHash=null,busy=false,selected=null,activeInput=null;const pending=new Map(),alive=()=>v===version&&w.isConnected;
 function sync(){
  if(!alive())return;
  dirty=pending.size>0;queue.replaceChildren();
  const head=el('div','toolbar');head.append(el('strong','',pending.size+' / 100 changed English entries'));
  const save=btn('Save localization review draft',async()=>{
   if(busy||!pending.size||!alive())return;busy=true;if(activeInput)activeInput.disabled=true;sync();
   try{const j=await api('/v2/localization/draft',{sha256:hash,defines_sha256:defHash,changes:[...pending].map(([id,x])=>({id,english:x.english}))});if(alive()){pending.clear();dirty=false;toast('Localization draft '+j.id+' saved. Three native copies staged.');navigate('drafts',true)}}catch(e){if(alive())toast(e.message)}finally{busy=false;if(alive()){if(activeInput)activeInput.disabled=false;sync()}}
  },'primary');save.disabled=busy||!pending.size;
  const clear=btn('Discard all changes',()=>{if(busy||!pending.size||!confirm('Discard all queued English changes?'))return;pending.clear();if(selected&&activeInput){activeInput.value=selected.original;activeInput.oninput()}sync()});clear.disabled=busy||!pending.size;head.append(save,clear);queue.append(head);
  if(!pending.size){queue.append(el('small','','Changes are collected across searches and pages. Save creates one review-only draft; active native text remains unchanged.'));return}
  const details=el('details');details.append(el('summary','','Review pending changes ('+pending.size+')'));
  const table=el('table','data-table');table.append(put(el('tr'),...['Text ID','Original English','Proposed English',''].map(x=>el('th','',x))));
  for(const [id,x] of pending){const remove=btn('Remove',()=>{if(busy)return;pending.delete(id);if(selected?.id===id&&activeInput){activeInput.value=selected.original;activeInput.oninput()}sync()});remove.disabled=busy;table.append(put(el('tr'),el('td','mono',id),el('td','',x.original),el('td','',x.english),put(el('td'),remove)))}details.append(table);queue.append(details);
 }
 function clearSelection(){selected=null;activeInput=null;right.replaceChildren(el('p','meta','Select a text ID.'))}
 function matches(d){return d.sha256===hash&&d.defines_sha256===defHash}
 async function load(){if(busy||!alive())return;const t=++req;left.replaceChildren(el('p','meta','Loading native text records...'));clearSelection();
  try{const d=await api('/v2/localization/records?'+new URLSearchParams({q:q.value,page}));if(!alive()||t!==req)return;if(pending.size&&!matches(d))throw Error('Native text changed since these edits were queued. Discard the queue and reload before editing.');hash=d.sha256;defHash=d.defines_sha256;status.textContent=fmt(d.all_records)+' linked text IDs | '+fmt(d.editable_records)+' supported English entries | six languages';left.replaceChildren(el('div','pane-head',fmt(d.total)+' matching records'));const list=el('div','list');left.append(list);
   for(const r of d.rows){const b=btn('',()=>open(r.id),'file-row');put(b,el('strong','',r.english||'(Blank)'),el('small','mono',r.id),el('small','',r.editable?'Editable English':'Inspection only'));list.append(b)}
   const f=el('div','toolbar');put(f,btn('Previous',()=>{if(!busy){page--;load()}}),el('small','',page+' / '+Math.max(1,Math.ceil(d.total/50))),btn('Next',()=>{if(!busy){page++;load()}}));f.firstChild.disabled=page<=1;f.lastChild.disabled=page*50>=d.total;left.append(f)
  }catch(e){if(alive()&&t===req)err(left,e)}}
 async function open(id){if(busy||!alive())return;const t=++req;clearSelection();right.replaceChildren(el('p','meta','Reading linked record...'));
  try{const d=await api('/v2/localization/record?'+new URLSearchParams({id}));if(!alive()||t!==req||busy)return;if(!matches(d))throw Error('Native text changed; search again.');const body=el('div','meta');right.replaceChildren(el('div','pane-head',id),body);put(body,el('small','mono','Linked numeric ID '+d.numeric_id+' | line '+d.line),el('h3','','English'));
   const input=el('textarea','editor localization-value');input.value=pending.get(id)?.english??d.languages.ENG;input.readOnly=!d.editable;input.maxLength=d.max_english;input.rows=4;input.spellcheck=true;const count=el('small','','');selected={id,original:d.languages.ENG};activeInput=input;
   const update=()=>{if(!alive()||busy||!d.editable)return;if(input.value===d.languages.ENG)pending.delete(id);else if(pending.has(id)||pending.size<100)pending.set(id,{original:d.languages.ENG,english:input.value});else{input.value=d.languages.ENG;toast('The 100-record limit is reached. Save or remove a queued edit first.')}count.textContent=input.value.length+' / '+d.max_english+' draft characters';sync()};
   input.oninput=update;count.textContent=input.value.length+' / '+d.max_english+' draft characters';body.append(input,count);
   if(d.editable){body.append(el('div','note',d.format_tokens.length?'Preserve exact ordered format tokens: '+d.format_tokens.join('  '):'Plain single-line English text. Existing language and linked ID data remain locked.'),btn('Reset English',()=>{if(!busy){input.value=d.languages.ENG;update()}}))}else body.append(el('div','note','Inspection only: blank, special-character or uncharacterized formatting entry.'));
   body.append(el('h3','','Other native translations (read only)'));managementTable(body,['Language','Native text'],Object.entries(d.languages).filter(([k])=>k!=='ENG'));body.append(el('small','','The draft is review-only. Native scanner and actual display QA are required before installation.'))
  }catch(e){if(alive()&&t===req)err(right,e)}}
 const search=()=>{if(!busy){page=1;load()}};q.onkeydown=e=>{if(e.key==='Enter')search()};put(bar,q,btn('Search',search,'primary'));sync();await load()
};
