/* Byte-exact, one-line draft editor for cataloged text without a named-field editor. */
const genericTextPreviousSelect = selectRuntime;
const genericTextExtensions=/\.(inc|txt|csv|h|ini|prj|json)$/i;
const genericTextReserved=new Set(['textclient.inc','definetext.h','resdata.inc','resdata.h','wndstyle.h']);
selectRuntime=async function(side,path){
  if(!genericTextExtensions.test(path)||genericTextReserved.has(path.split(/[\\/]/).pop().toLowerCase()))return genericTextPreviousSelect(side,path);
  const answer=await fetch('/api/generic-text?side='+encodeURIComponent(side)+'&path='+encodeURIComponent(path));
  if(!answer.ok)return genericTextPreviousSelect(side,path);
  return genericTextOpen(side,path,0,await answer.json());
};
async function genericTextOpen(side,path,offset=0,initial){
  try{
    const data=initial||await(await fetch('/api/generic-text?side='+encodeURIComponent(side)+'&path='+encodeURIComponent(path)+'&offset='+offset)).json();
    if(data.error)throw new Error(data.error);
    current=null;$('#save').style.display='none';$('#notice').textContent='';$('#title').textContent=path;
    $('#intro').textContent=`${side} · ${data.total_lines.toLocaleString()} lines · ${data.encoding} · hash ${data.source_sha256.slice(0,12)}…`;
    $('#tags').innerHTML='<span class="tag">Lossless text JSON</span><span class="tag">One line per draft</span><span class="tag">Source hash checked</span>';
    $('#links').innerHTML='<h3>Original resource</h3><p>SHA-256 <code>'+escape(data.source_sha256)+'</code></p><p>Encoding: '+escape(data.encoding)+' · BOM: '+escape(data.bom_hex||'none')+'</p><p>A draft retains all other lines and original line endings.</p>';
    $('#fieldHelp').innerHTML='<h3>How to edit</h3><p>Pick one content line, edit its value, and review the before/after text. Saving creates a separate draft. Field meanings are not inferred for this generic editor.</p>';
    const buttons='<div style="display:flex;gap:10px"><button class="action" id="genericPrev" '+(offset?'':'disabled')+'>Previous 100</button><button class="action" id="genericNext" '+(offset+100<data.total_lines?'':'disabled')+'>Next 100</button></div>';
    $('#fields').innerHTML='<p class="lead">Lines '+(offset+1)+'–'+Math.min(offset+100,data.total_lines)+' of '+data.total_lines+'</p>'+buttons+'<div id="genericLines"></div><div id="genericEdit"></div>';
    $('#genericPrev').onclick=()=>genericTextOpen(side,path,Math.max(0,offset-100));
    $('#genericNext').onclick=()=>genericTextOpen(side,path,offset+100);
    $('#genericLines').innerHTML=data.lines.map(row=>'<button class="record" data-line="'+row.number+'"><span>'+row.number+' · '+escape(row.kind)+'</span>'+escape(row.value.slice(0,180)||'(empty line)')+'</button>').join('');
    $('#genericLines').onclick=event=>{const button=event.target.closest('[data-line]');if(!button)return;const row=data.lines.find(x=>x.number===Number(button.dataset.line));genericTextEdit(side,path,data,row)};
  }catch(error){$('#notice').textContent=error.message}
}
function genericTextEdit(side,path,data,row){
  $('#genericEdit').innerHTML='<div class="sidecard"><h3>Line '+row.number+'</h3><p>Original value</p><code style="white-space:pre-wrap">'+escape(row.value)+'</code><p>New value</p><input class="search" id="genericValue" aria-label="New line value"><button class="action" id="genericReview">Review one-line draft</button></div>';
  $('#genericValue').value=row.value;$('#genericValue').focus();
  $('#genericReview').onclick=()=>{
    const value=$('#genericValue').value;
    if(value===row.value){$('#notice').textContent='Change this line before saving.';return}
    if(/[\r\n]/.test(value)){$('#notice').textContent='Only one line may be changed.';return}
    $('#genericEdit').innerHTML='<div class="sidecard"><h3>Review draft: line '+row.number+'</h3><p>Before</p><code style="white-space:pre-wrap">'+escape(row.value)+'</code><p>After</p><code style="white-space:pre-wrap">'+escape(value)+'</code><p>All other bytes stay unchanged.</p><button class="action" id="genericSave">Save isolated draft</button><button class="record" id="genericCancel">Cancel</button></div>';
    $('#genericCancel').onclick=()=>genericTextEdit(side,path,data,row);
    $('#genericSave').onclick=async()=>{try{const response=await fetch('/api/generic-text-draft',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({side,path,source_sha256:data.source_sha256,line:row.number,old_value:row.value,new_value:value})});const result=await response.json();if(!response.ok||result.error)throw new Error(result.error||'Draft failed');$('#notice').textContent='Draft saved outside runtime: '+result.saved+' · '+result.validation}catch(error){$('#notice').textContent=error.message}};
  };
}
