/* Native tool shortcuts and explicit, narrowly scoped control-center actions. */
async function nativeOpen(action,id='',sha256='',line=1){
 try{const d=await api('/v2/actions/open-tool',{action,id,sha256,line});toast('Opened request: '+d.tool)}catch(e){toast(e.message)}
}
async function sourceToolBar(parent,valid){
 try{const t=await api('/v2/actions/tools');if(!valid())return;const b=btn('Open Visual Studio solution',()=>nativeOpen('solution'));b.disabled=!t.visual_studio;parent.append(b,el('small','',t.visual_studio?'Existing IDE available':'Full Visual Studio IDE not installed; source files open in '+(t.editor||'no local editor')+'.'))}catch(e){if(valid())toast(e.message)}
}
async function programActions(parent,valid,release){
 const panel=el('div','card'),result=el('div'),bar=el('div','toolbar'),backup=select(release.backups.filter(x=>x.has_activation).map(x=>[x.name,x.name]),release.latest_backup?.name);
 let busy=false,seq=0;const install=btn('Preview beta installation',()=>preview('install'),'primary'),rollback=btn('Preview binary rollback',()=>preview('rollback'));
 panel.append(el('h2','','Native program actions'),el('p','','Use the existing Original install and rollback scripts. Verify the offline gate, current Run candidate, source, activation, exact backup and native preflight before every action. No resource drafts or database changes are included.'),put(bar,install,backup,rollback),result);parent.append(panel);
 function lock(v){busy=v;install.disabled=v||release.guard.blocked||!release.guard.offline||release.build_matches!==10||release.installed_matches===10;rollback.disabled=v||release.guard.blocked||!release.guard.offline||!backup.value;backup.disabled=v}
 lock(false);backup.onchange=()=>{seq++;result.replaceChildren();lock(false)};
 async function preview(action){if(busy)return;const t=++seq;lock(true);result.replaceChildren(el('p','','Running read-only native preflight...'));
  try{const q=await api('/v2/actions/program-preview',{action,backup:action==='rollback'?backup.value:''});if(!valid()||t!==seq)return;
   result.replaceChildren(el('div','note',q.note),el('small','mono',q.plan_sha256));managementTable(result,['File','Before','After'],q.files.map(f=>[f.path,f.before.slice(0,12),f.after.slice(0,12)]));
   const go=btn(action==='install'?'Install verified beta binaries':'Restore verified binary backup',async()=>{if(busy||!valid()||t!==seq)return;if(prompt('This modifies installed native binaries/configuration. All game processes must remain stopped. Type '+q.confirm+' to continue.')!==q.confirm)return;lock(true);go.disabled=true;
    try{const r=await api('/v2/actions/program-execute',{action,backup:action==='rollback'?backup.value:'',plan_sha256:q.plan_sha256,confirm:q.confirm});if(valid()){result.replaceChildren(el('div','note','Verified '+r.operation+'; retained action backup '+r.backup+'. Native gameplay remains unverified.'));toast('Native program action verified');navigate('release',true)}}catch(e){if(valid())err(result,e)}finally{if(valid())lock(false)}
   },'primary');result.append(go)
  }catch(e){if(valid()&&t===seq)err(result,e)}finally{if(valid()&&t===seq)lock(false)}
 }
}
async function databaseBackupPanel(body,valid){
 const rows=await api('/v2/actions/db-backups');if(!valid())return;body.replaceChildren(el('p','','Use the existing Character DB COPY_ONLY/CHECKSUM backup script, or verify a retained full backup through SQL Server. This does not restore or modify database rows.'));
 const list=select(rows.map(r=>[r.id,r.name+' | '+size(r.bytes)])),out=el('div'),verify=btn('Verify selected backup',async()=>action(false)),create=btn('Create verified character backup',async()=>action(true),'primary'),tools=await api('/v2/actions/tools');if(!valid())return;
 const ssms=btn('Open SSMS',()=>nativeOpen('ssms'));ssms.disabled=!tools.ssms;
 body.append(put(el('div','toolbar'),create,list,verify,ssms),el('small','',tools.ssms?'Restore and approved SQL editing use the existing DBA tools.':'SSMS not installed. Live restore and arbitrary SQL execution are not offered by Studio.'),out);verify.disabled=!rows.length;
 async function action(createBackup){if(createBackup&&prompt('Stop all game programs before creating a verified character backup. Type BACK UP ORIGINAL CHARACTER DB.')!=='BACK UP ORIGINAL CHARACTER DB')return;verify.disabled=create.disabled=true;out.replaceChildren(el('p','','Running the native SQL backup tool...'));try{const d=await api(createBackup?'/v2/actions/db-backup':'/v2/actions/db-verify',createBackup?{confirm:'BACK UP ORIGINAL CHARACTER DB'}:{id:list.value});if(!valid())return;out.replaceChildren(el('div','note',d.note),el('p','',d.id),el('small','mono',d.sha256));if(d.header)managementTable(out,['Database','Full backup','Backup checksums'],[[d.header.database,d.header.type===1?'Yes':'No',d.header.checksums?'Present':'Not recorded']]);if(createBackup){list.prepend(option(d.id,d.id.split('/').pop()+' | '+size(d.bytes)));list.value=d.id}}catch(e){if(valid())err(out,e)}finally{if(valid()){verify.disabled=!list.options.length;create.disabled=false}}}
}
async function databaseMigrationPanel(body,valid){
 const d=await api('/v2/management/migrations');if(!valid())return;body.replaceChildren(el('div','note',d.note));const pick=select(d.migrations.map(x=>[x.path,x.name])),out=el('div');let seq=0;
 const open=btn('Review selected migration',async()=>{const t=++seq;out.replaceChildren(el('p','','Reading authored SQL...'));try{const j=await api('/v2/actions/migration?'+new URLSearchParams({id:pick.value}));if(!valid()||t!==seq)return;out.replaceChildren(el('p','',j.note),el('small','mono',j.sha256),el('p','',j.lines+' lines'+(j.truncated?' | preview truncated':'')),el('pre','diff',j.preview),btn('Open SQL in local editor',()=>nativeOpen('source',j.path,j.sha256,1)))}catch(e){if(valid()&&t===seq)err(out,e)}});
 pick.onchange=()=>{seq++;out.replaceChildren()};const ssms=btn('Open SSMS',()=>nativeOpen('ssms'));ssms.disabled=!(await api('/v2/actions/tools')).ssms;if(!valid())return;
 body.append(put(el('div','toolbar'),pick,open,ssms),out);managementTable(body,['Migration file','Size','Execution status'],d.migrations.map(x=>[x.name,size(x.bytes),x.execution_status]))
}
async function clientActions(parent,valid){
 const d=await api('/v2/actions/display');if(!valid())return;
 const panel=el('div','card'),fields=el('div','fields'),result=el('div'),picks={};panel.append(el('h2','','Client display settings'),el('p','',d.note),fields,result);
 const labels={resolution:'Startup resolution',fullscreen:'Fullscreen',WindowAlpha:'Window transparency',Interface:'Interface mode'};
 for(const [key,choices] of Object.entries(d.choices)){const s=select(choices.map(v=>[v,key==='fullscreen'?(v==='1'?'Fullscreen':'Windowed'):key==='WindowAlpha'?(v==='128'?'Transparent':'Opaque'):v]),d.values[key]);s.setAttribute('aria-label',labels[key]);picks[key]=s;fields.append(put(el('label',''),el('small','',labels[key]),s))}
 let hash=d.sha256,baseline=d.values,busy=false;const save=btn('Apply display settings',async()=>{if(busy)return;const changes=Object.fromEntries(Object.entries(picks).filter(([k,v])=>v.value!==baseline[k]).map(([k,v])=>[k,v.value]));if(!Object.keys(changes).length)return;if(prompt('All game programs must be stopped. Type APPLY DISPLAY SETTINGS to save only the selected native display fields.')!=='APPLY DISPLAY SETTINGS')return;busy=true;save.disabled=true;
  try{const r=await api('/v2/actions/display-apply',{sha256:hash,changes,confirm:'APPLY DISPLAY SETTINGS'});if(!valid())return;hash=r.sha256;baseline=r.values;result.replaceChildren(el('div','note','Settings saved. Previous configuration retained in '+r.backup+'.'))}catch(e){if(valid())err(result,e)}finally{busy=false;if(valid())mark()}
 },'primary');function mark(){save.disabled=busy||!Object.entries(picks).some(([k,v])=>v.value!==baseline[k])}
 for(const p of Object.values(picks))p.onchange=mark;mark();panel.append(save);parent.append(panel);
 const logs=await api('/v2/actions/diagnostics');if(!valid())return;const diag=el('div','card');diag.append(el('h2','','Client diagnostics'),el('p','',logs.note));managementTable(diag,['Recent startup receipt','PID','Codepage','Manifest matches current'],logs.receipts.map(r=>[r.file,r.pid,r.codepage,r.manifest_sha256.toLowerCase()===logs.active_manifest.toLowerCase()?'Yes':'No']));
 for(const r of logs.logs)diag.append(put(el('div','toolbar'),btn('Open '+r.name,()=>nativeOpen('log',r.name)),el('small','',size(r.bytes)+' | '+new Date(r.modified*1000).toLocaleString())));
 const launch=btn('Launch Original client',async()=>{if(prompt('Launch installed Neuz only if the Original servers and three channel listeners are ready? Type LAUNCH ORIGINAL CLIENT.')!=='LAUNCH ORIGINAL CLIENT')return;launch.disabled=true;try{const j=await api('/v2/actions/client-launch',{confirm:'LAUNCH ORIGINAL CLIENT'});toast(j.note)}catch(e){toast(e.message)}finally{launch.disabled=false}},'primary');
 const control=await api('/v2/control');if(!valid())return;
 const ready=control.all_seven_running&&control.all_channels_listening&&!control.neuz_open;
 launch.disabled=!ready;diag.append(el('small','',ready?'Original listeners ready; launch requires confirmation.':'Client launch unavailable until Original services and three channel listeners are ready and no client is open.'),put(el('div','toolbar'),launch,btn('Server controls',()=>navigate('servers'))));parent.append(diag)
}
