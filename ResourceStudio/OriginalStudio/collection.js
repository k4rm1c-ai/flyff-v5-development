/* Source-backed collection and looter pet workspace. No player progress writes. */
window.openCollectionEditor=async function(){
 const v=version,w=el('div','wrap');$('content').append(w);
 title(w,'Collection & Pets','Inspect the compiled-source collection roster, pet mappings, and linked native item and monster records. Review-only timing changes never alter player progress or game resources.');
 const status=el('div','note','Verifying native catalogs and runtime counterparts...'),bar=el('div','toolbar'),q=inp('Search stage, name, symbol or numeric ID'),list=el('div','pane'),detail=el('div','pane'),split=el('div','split'),body=el('div');q.classList.add('grow');put(split,list,detail);w.append(status,bar,body);
 let tab='families',data=null,selected=null,req=0,busy=false;
 const alive=()=>v===version&&w.isConnected;
 const tabs=[['families','Monster collection'],['pets','Looter pet catalog'],['timing','Looter pet timing']];
 const buttons=tabs.map(([key,label])=>btn(label,()=>switchTab(key)));
 function switchTab(key){
  if(busy||!confirmLeave()||!alive())return;dirty=false;tab=key;selected=null;q.value='';++req;render();
 }
 function render(){
  buttons.forEach((b,i)=>b.classList.toggle('primary',tabs[i][0]===tab));q.disabled=tab==='timing';
  if(tab==='timing'){body.replaceChildren();timing();return}
  body.replaceChildren(split);list.replaceChildren();detail.replaceChildren(el('div','meta','Select a catalog record.'));filter();
 }
 function filter(){
  if(tab==='timing'||!data||!alive())return;
  const needle=q.value.trim().toLowerCase();const rows=data[tab].filter(x=>[x.stage,x.symbol,x.cage.symbol,x.cage.name,x.cage.id,x.mover.symbol,x.mover.name,x.mover.id].some(y=>y!=null&&String(y).toLowerCase().includes(needle)));
  list.replaceChildren(el('div','pane-head',fmt(rows.length)+' matching records'));const l=el('div','list');list.append(l);
  for(const x of rows){const b=btn('',()=>open(x),'file-row');if(x===selected)b.classList.add('selected');put(b,el('strong','',(tab==='families'?'Stage '+x.stage+' · ':'')+x.cage.name),el('small','mono',x.cage.symbol),el('small','',tab==='families'?x.rule:(x.stage?'Collection stage '+x.stage:'Not in collection roster')));l.append(b)}
  if(!rows.length)l.append(el('div','meta','No matching records.'));
 }
 async function open(x){
  if(!alive()||busy)return;selected=x;const t=++req;filter();const box=el('div','meta'),portrait=el('div','toolbar');detail.replaceChildren(el('div','pane-head',x.cage.name),box);box.append(portrait);
  if(x.icon){
   const note=el('small','mono',x.icon);portrait.append(note);
   api('/v2/file?'+new URLSearchParams({id:x.icon})).then(j=>{if(!alive()||t!==req)return;if(j.preview_data_url){const im=el('img','asset-image');im.src=j.preview_data_url;im.alt=x.cage.name;im.style.maxWidth='96px';portrait.prepend(im)}}).catch(()=>{if(alive()&&t===req)portrait.append(el('small','','Icon preview unavailable'))});
  }else portrait.append(el('small','','No verified icon path.'));
  const info=[['Cage item',x.cage.symbol+' ('+x.cage.id+')'],['Pet mover',x.mover.symbol+' ('+x.mover.id+')'],['Base cage price',String(x.price)],['Maximum stack',String(x.stack)],['Pet mover level',String(x.mover_level)]];
  if(x.stage)info.unshift(['Collection stage',String(x.stage)]);
  managementTable(box,['Linked native record','Value'],info);
  const links=el('div','toolbar');put(links,btn('Open cage item editor',()=>navigate('items',false,x.cage.symbol)),btn('Open pet mover editor',()=>navigate('monsters',false,x.mover.symbol)));box.append(links);
  if(tab==='pets'){box.append(el('div','note',x.stage?'This mapping also belongs to collection stage '+x.stage+'. Cage ownership is not collection entitlement.':'A valid native cage-to-mover mapping; not assigned to a collection stage.'));return}
  box.append(el('h3','','Collection rule'),el('p','',x.rule+' | roster level '+x.level+' | '+x.symbol));
  if(x.quota){managementTable(box,['Approved requirement','Count'],['Small','Normal','Captain','Giant'].map((r,i)=>[r,String(x.quota[i])]));box.append(el('div','note','Complete all three regular ranks OR the Giant requirement. Only entitled, active Aibatt grants +'+x.bonus+' all stats. Progression rules are locked.'))}
  else box.append(el('div','note','No approved hunt quota or summon entitlement for this stage. Catalog evidence is not authorization.'));
  box.append(el('h3','','Recorded spawn evidence ('+x.variants.length+')'));
  if(x.variants.length){const table=el('table','data-table');table.append(put(el('tr'),...['Monster / rank','World','Placement',''].map(k=>el('th','',k))));for(const a of x.variants){const label=el('td');put(label,el('strong','',a.mover.name+' · '+a.rank_label),el('small','mono',a.mover.symbol+' ('+a.mover.id+')'));table.append(put(el('tr'),label,el('td','mono',a.world_symbol+' ('+a.world+')'),el('td','',a.spawn_label),put(el('td'),btn('Inspect',()=>navigate('monsters',false,a.mover.symbol)))))}box.append(table)}
  else box.append(el('p','','No recorded spawn variants in the current native roster.'));
 }
 async function timing(){
  const t=++req,c=el('div','card');body.append(c);c.append(el('p','','Loading source timing contract...'));
  try{const d=await api('/v2/collection/timing');if(!alive()||t!==req)return;let changes={};c.replaceChildren(el('h3','','Looter pet timing'),el('small','mono',d.path),el('div','note',d.note));
   const table=el('table','data-table'),inputs=[];table.append(put(el('tr'),el('th','','Source setting'),el('th','','Value')));const save=btn('Save timing review draft',async()=>{
    if(busy||!dirty)return;if(Object.values(changes).some(x=>!Number.isInteger(x))||inputs.some(x=>!x.checkValidity())){toast('Enter whole numbers inside the allowed bounds.');return}
    busy=true;save.disabled=true;inputs.forEach(x=>x.disabled=true);try{const j=await api('/v2/collection/timing-draft',{sha256:d.sha256,changes});if(alive()&&t===req){dirty=false;toast('Source review draft '+j.id+' saved; game unchanged.');navigate('drafts',true)}}catch(e){if(alive())toast(e.message)}finally{busy=false;inputs.forEach(x=>x.disabled=false);save.disabled=!dirty}
   },'primary');save.disabled=true;
   for(const f of d.fields){const i=inp('',f.value,'number'),label=el('td'),cell=el('td');i.dataset.field=f.key;i.min=f.min;i.max=f.max;i.step=1;i.required=true;inputs.push(i);put(label,el('strong','',f.label),el('small','mono',f.key+' · '+f.min+' to '+f.max+' ms'));i.oninput=()=>{const n=i.value===''?null:Number(i.value);if(n===f.value)delete changes[f.key];else changes[f.key]=n;dirty=Object.keys(changes).length>0;save.disabled=!dirty||busy};cell.append(i);table.append(put(el('tr'),label,cell))}
   c.append(table,save,btn('Reset timing',()=>{if(busy)return;for(let n=0;n<inputs.length;n++){inputs[n].value=d.fields[n].value;inputs[n].oninput()}}),el('p','','These conservative editor bounds are not gameplay balance recommendations. Retry cooldown cannot be shorter than the loot timeout. No source deployment is available here.'));
  }catch(e){if(alive()&&t===req)err(c,e)}
 }
 q.oninput=()=>{if(tab!=='timing')filter()};put(bar,...buttons,q);try{data=await api('/v2/collection/catalog');if(!alive())return;const s=data.summary;status.textContent=fmt(s.stages)+' collection stages | '+fmt(s.variants)+' spawn variants | '+fmt(s.pets)+' pet mappings | '+fmt(s.icons_available)+' icons | '+s.approved_rules+' approved hunt rule';render();}catch(e){if(alive())err(status,e)}
};
