/* Source-only climate and Moon duration editor; never issues live commands. */
window.openEventClimate=async function(){
 const v=version,w=el('div','wrap');$('content').append(w);
 title(w,'Weather & moon settings','Review the actual native climate profiles, transition weights, and coordinated Moon timing. Only duration settings are editable; drafts require native rebuild and gameplay QA.');
 const bar=el('div','toolbar');bar.append(btn('Global event drops',()=>navigate('events')),btn('Gameplay settings',()=>navigate('settings')));w.append(bar);
 const c=el('div','card');w.append(c);c.append(el('p','','Loading native climate contract...'));
 const alive=()=>v===version&&w.isConnected;
 try{
  const d=await api('/v2/event-climate');if(!alive())return;
  let changes={},busy=false;const inputs=[];
  c.replaceChildren(el('h3','','Natural weather duration'),el('div','note','Native weather persistence accepts up to 180 minutes. These editor bounds preserve that limit. Weather profile and transition weights are inspection-only.'));
  const table=el('table','data-table');table.append(put(el('tr'),...['Weather','Minimum minutes','Maximum minutes'].map(k=>el('th','',k))));
  const save=btn('Save climate review draft',async()=>{
   if(busy||!dirty)return;if(inputs.some(i=>!i.checkValidity())){toast('Use whole minutes between 1 and 180.');return}
   for(const row of [...d.weather,{key:'Moon',...d.moon}]){const a=changes[row.key+'.min']??row.min,b=changes[row.key+'.max']??row.max;if(a>b){toast(row.key+': minimum exceeds maximum.');return}}
   busy=true;save.disabled=true;inputs.forEach(i=>i.disabled=true);
   try{const j=await api('/v2/event-climate/draft',{hashes:d.hashes,changes});if(alive()){dirty=false;toast('Source review draft '+j.id+' saved; game unchanged.');navigate('drafts',true)}}catch(e){if(alive())toast(e.message)}finally{busy=false;inputs.forEach(i=>i.disabled=false);save.disabled=!dirty}
  },'primary');save.disabled=true;
  function input(row,bound){const key=row.key+'.'+bound,i=inp('',row[bound],'number');i.min=1;i.max=180;i.step=1;i.required=true;i.dataset.field=key;i.dataset.original=row[bound];inputs.push(i);
   i.oninput=()=>{if(busy||!alive())return;const n=i.value===''?null:Number(i.value);if(n===row[bound])delete changes[key];else changes[key]=n;dirty=Object.keys(changes).length>0;save.disabled=!dirty||busy};return i}
  function appendRow(target,row){target.append(put(el('tr'),el('td','',row.key),put(el('td'),input(row,'min')),put(el('td'),input(row,'max'))))}
  for(const row of d.weather)appendRow(table,row);c.append(table);
  c.append(el('h3','','Blue / Super Moon duration'),el('p','','One randomized Blue OR Super Moon window per day. Manual and daily duration bounds are kept identical. Blue: 2× EXP, item and Penya rates and natural respawn; HP and attack −25%. Super: 3× rates and respawn; HP and attack −50%. These effects and the schedule algorithm are locked.'));
  const moon=el('table','data-table');moon.append(put(el('tr'),...['Event','Minimum minutes','Maximum minutes'].map(k=>el('th','',k))));appendRow(moon,{key:'Moon',...d.moon});c.append(moon);
  c.append(save,btn('Reset durations',()=>{if(!busy){for(const i of inputs){i.value=i.dataset.original;i.oninput()}}}),el('small','','Source-only changes; no automatic Apply, live weather change, or game restart.'));
  const weights=el('div','card');w.append(weights);weights.append(el('h3','','Weather transition weights (read only)'),el('p','','Relative weights for the next weather from each previous state. Not a fixed schedule.'));
  managementTable(weights,['Previous / next',...d.weather.map(x=>x.key)],d.weights.map((r,i)=>[d.weather[i].key,...r.map(String)]));
  const profiles=el('div','card');w.append(profiles);profiles.append(el('h3','','Native climate profiles (read only)'));
  managementTable(profiles,['Parameter',...d.weather.map(x=>x.key)],d.profile_labels.map((x,i)=>[x,...d.profiles.map(r=>String(r[i]))]));
 }catch(e){if(alive())err(c,e)}
};
