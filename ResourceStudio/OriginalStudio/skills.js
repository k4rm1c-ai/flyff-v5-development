window.openSkillEditor=async function(table){
 const v=version,w=el('div','wrap');$('content').append(w);
 title(w,table==='skills'?'Skill editor':'Skill level editor','Native numeric editing with exact record IDs and paired review drafts. CoreJson pins and game binaries are not changed by saving.');
 let page=1,selected=null,hash=null,changes={},request=0;
 const bar=el('div','toolbar'),q=inp('Search skill name or symbol');q.classList.add('grow');
 const split=el('div','split'),left=el('div','pane'),right=el('div','pane');put(split,left,right);w.append(bar,split);
 const load=async()=>{if(!confirmLeave())return;dirty=false;changes={};selected=null;const token=++request;left.replaceChildren(el('div','meta muted','Loading native records...'));right.replaceChildren(el('div','meta muted','Select a skill.'));
  try{const j=await api('/v2/skills?'+new URLSearchParams({table,q:q.value,page}));if(v!==version||token!==request)return;hash=j.sha256;left.replaceChildren(el('div','pane-head',fmt(j.total)+' records'));const list=el('div','list');left.append(list);
   for(const x of j.rows){const b=btn('',()=>open(x.id),'file-row');put(b,el('strong','',x.name),el('small','mono',x.id));list.append(b)}
   const foot=el('div','toolbar');put(foot,btn('Previous',()=>{page--;load()}),el('small','',page+' / '+Math.max(1,Math.ceil(j.total/50))),btn('Next',()=>{page++;load()}));foot.firstChild.disabled=page<=1;foot.lastChild.disabled=page*50>=j.total;left.append(foot)
  }catch(e){err(left,e)}};
 async function open(id){if(!confirmLeave())return;const token=++request;selected=id;changes={};dirty=false;right.replaceChildren(el('div','meta muted','Opening...'));try{const j=await api('/v2/skill?'+new URLSearchParams({table,id}));if(v!==version||token!==request)return;if(j.sha256!==hash)throw Error('Native skill table changed; reload search.');
  const body=el('div','meta');right.replaceChildren(el('div','pane-head',j.name),body);put(body,el('small','mono',j.id),el('div','note','Editable numeric values are loader-backed fields. Symbols and legacy defaults remain read-only. Drafts do not change gameplay.'));
  const tb=el('table','data-table');put(tb,put(el('tr'),el('th','','Native field'),el('th','','Value')));
  for(const f of j.fields.filter(x=>x.editable)){const tr=el('tr'),label=el('td');put(label,el('strong','',f.guide),el('small','mono',f.label));const cell=el('td'),input=inp('',f.value,'number');input.min=f.min;input.max=f.max;input.step='1';input.oninput=()=>{if(input.value===''||!Number.isInteger(Number(input.value))){changes[f.label]=null}else if(Number(input.value)===f.value){delete changes[f.label]}else changes[f.label]=Number(input.value);dirty=Object.keys(changes).length>0;save.disabled=!dirty};cell.append(input);put(tr,label,cell);tb.append(tr)}
  const save=btn('Save native review draft',async()=>{try{if(Object.values(changes).some(x=>!Number.isInteger(x)))throw Error('Enter whole numbers.');const d=await api('/v2/skill/draft',{table,id,sha256:hash,changes});dirty=false;toast('Draft '+d.id+' saved. CoreJson deployment remains separate.');navigate('drafts')}catch(e){toast(e.message)}},'primary');save.disabled=true;body.append(tb,save);
  const detail=el('details');detail.append(el('summary','','Read-only fields ('+j.fields.filter(x=>!x.editable).length+')'));const all=el('table','data-table');for(const f of j.fields.filter(x=>!x.editable))all.append(put(el('tr'),el('td','mono',f.label),el('td','',f.raw)));detail.append(all);body.append(detail)
 }catch(e){err(right,e)}}
 q.onkeydown=e=>{if(e.key==='Enter'){page=1;load()}};put(bar,q,btn('Search',()=>{page=1;load()},'primary'));load()
};
