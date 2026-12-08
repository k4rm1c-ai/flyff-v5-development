/* Integrates canonical asset provenance and replacement into Project explorer. */
window.mountAssetLibrary=async function(parent,x,generation){
 const box=el('div','card'),copyBox=el('div'),refBox=el('div'),state=el('small','','Reading canonical counterpart metadata...');put(box,el('h3','','Asset library'),state,copyBox,refBox);parent.append(box);
 const alive=()=>generation===version&&currentFile===x.id&&box.isConnected;
 try{
  const d=await api('/v2/asset/copies?'+new URLSearchParams({id:x.id}));if(!alive())return;
  state.textContent=d.copies.length+' canonical copies | '+(d.matched?'Matching bytes':'Counterpart mismatch');
  managementTable(copyBox,['Counterpart','Result'],d.copies.map(c=>[c.path,c.matches?'Matches selected file':'Different bytes']));
  if(d.quality_variants.length){copyBox.append(el('h3','','Quality variants (separate files)'));managementTable(copyBox,['Variant','Size'],d.quality_variants.map(c=>[c.path,size(c.bytes)]))}
  if(d.replacement_supported&&d.matched&&x.replacement_supported){
   const f=el('input');f.type='file';f.accept=x.extension;const save=btn('Save matching-copy asset draft',async()=>{if(!f.files.length)return;save.disabled=true;try{const file=f.files[0];if(file.size>4000000)throw Error('Replacement exceeds 4 MB');const base64=await new Promise((ok,fail)=>{const r=new FileReader();r.onload=()=>ok(String(r.result).split(',')[1]);r.onerror=fail;r.readAsDataURL(file)});const m=await api('/v2/asset/paired-draft',{id:x.id,sha256:d.sha256,base64});if(alive()){toast('Replacement draft '+m.id+' saved for '+m.files.length+' matching copies.');navigate('drafts',true)}}catch(e){toast(e.message)}finally{save.disabled=false}},'primary');
   copyBox.append(el('p','','Select an edited native asset with matching format and dimensions or PCM settings. All existing matching counterparts will be staged; quality variants are not overwritten.'),f,save)
  }else copyBox.append(el('p','','Replacement is unavailable if counterpart bytes differ or the native format is outside the validated replacement scope.'));
  const refs=btn('Find native references',async()=>{refs.disabled=true;const out=el('div');refBox.replaceChildren(refs,el('p','','Scanning bounded native references...'),out);try{const d=await api('/v2/asset/references?'+new URLSearchParams({id:x.id}));if(!alive())return;refBox.replaceChildren(refs,el('p','',fmt(d.total)+' reference candidates | '+fmt(d.scanned)+' files scanned | '+d.unreadable+' unreadable'),el('small','',d.note),out);managementTable(out,['Resource','Record','Kind'],d.references.map(r=>[r.path,r.record,r.kind]));if(d.truncated)out.append(el('small','','First 200 references shown.'))}catch(e){if(alive())err(out,e)}finally{refs.disabled=false}});
  refBox.append(refs)
 }catch(e){if(alive())err(copyBox,e)}
};
