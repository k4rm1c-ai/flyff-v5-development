/* Unregistered native effect package authoring. No installation. */
window.downloadNewEffect=async function(id,name){
 if(!/^[a-f0-9]{16}$/.test(id)||!/^sfx_[A-Za-z][A-Za-z0-9_]{1,39}$/.test(name))throw Error('Invalid effect package identity');
 const res=await fetch('/v2/sfx-create/archive?'+new URLSearchParams({id}),{credentials:'same-origin'});
 if(!res.ok){let msg='Effect package export failed';try{msg=(await res.json()).error||msg}catch{}throw Error(msg)}
 const blob=await res.blob(),url=URL.createObjectURL(blob),a=el('a');a.href=url;a.download=name+'-effect-review.zip';a.click();setTimeout(()=>URL.revokeObjectURL(url),10000)
};
window.openSfxCreate=function(){
 const generation=version,w=el('div','wrap');$('content').append(w);
 title(w,'New native effect','Create a new unregistered client SFX file from an empty native header. Use independent parts or selected same-version donor parts, inspect the queued effect, and export a verified review ZIP. No numeric ID or live registration is assigned.');
 const name=inp('sfx_studio_...','sfx_studio_01'),format=select([['SFX0.2','SFX 0.2 (default)'],['SFX0.3','SFX 0.3'],['SFX0.1','SFX 0.1'],['legacy','Legacy']],'SFX0.2');
 name.setAttribute('aria-label','New effect filename');name.maxLength=44;format.setAttribute('aria-label','New effect format');
 const start=btn('Start new effect',()=>begin(),'primary'),change=btn('Change effect identity',()=>reset()),status=el('div','note','Choose an unused sfx_ name and native version.'),body=el('div'),savedBox=el('div');
 const ff=(label,node)=>put(el('div','field'),el('label','',label),node);
 w.append(put(el('div','fields'),ff('Effect filename (without .sfx)',name),ff('Native format',format)),put(el('div','toolbar'),start,change),status,savedBox,body);
 let identity=null,ops=[],busy=false,serial=0;
 const alive=()=>generation===version&&w.isConnected;
 function mark(){name.disabled=format.disabled=start.disabled=busy||!!identity;change.disabled=busy||!identity}
 function reset(){if(busy||!identity||!confirmLeave())return;serial++;identity=null;ops=[];dirty=false;body.replaceChildren();savedBox.replaceChildren();status.textContent='Choose a new identity and version.';mark()}
 function saved(doc){
  savedBox.replaceChildren(el('div','note','New effect package '+doc.id+' saved. Existing resources remain unchanged.'));
  const download=btn('Download saved effect ZIP',async()=>{download.disabled=true;try{await window.downloadNewEffect(doc.id,doc.validation.name);toast('Verified native effect ZIP exported')}catch(e){toast(e.message)}finally{download.disabled=false}},'primary');
  savedBox.append(put(el('div','toolbar'),download,btn('Open saved effect in Drafts & review',()=>navigate('drafts'))));
 }
 async function begin(){
  if(busy||identity)return;busy=true;mark();status.textContent='Checking native file and registry conflicts...';const seq=++serial;
  try{
   const d=await api('/v2/sfx-create/identity',{name:name.value.trim(),format:format.value});
   if(!alive()||seq!==serial)return;
   identity=d;status.replaceChildren(el('p','',d.id+' | '+d.format+' | Empty native header'),el('p','','Proposed symbol: '+d.symbol_proposal+' (numeric ID not assigned)'));
   body.replaceChildren();
   window.mountSfxComposition(body,d.id,d,()=>true,(flag,queue)=>{ops=queue||[];dirty=flag},{newEffect:true,name:d.name,onSaved:saved});
   window.mountSfxPlayback(body,d.id,d,()=>ops.length?{name:d.name,format:d.format,operations:clone(ops)}:null,true)
  }catch(e){if(alive()&&seq===serial){identity=null;err(status,e)}}finally{busy=false;if(alive())mark()}
 }
 mark()
};
