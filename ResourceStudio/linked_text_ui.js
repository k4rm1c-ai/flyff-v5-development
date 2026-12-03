/* Linked, read-only view of textClient.inc and defineText.h. */
const linkedTextSelectRuntime = selectRuntime;
selectRuntime = async function(side, path) {
  if (path === 'textClient.inc' || path === 'defineText.h') return linkedTextOpen(side, path);
  return linkedTextSelectRuntime(side, path);
};
async function linkedTextFetch(side, query='', id='') {
  const url='/api/linked-text?side='+encodeURIComponent(side)+'&q='+encodeURIComponent(query)+'&id='+encodeURIComponent(id);
  const response=await fetch(url), value=await response.json();
  if (!response.ok || value.error) throw new Error(value.error || 'Linked text lookup failed');
  return value;
}
async function linkedTextOpen(side, path, query='', id='') {
  const restoreSearchFocus=document.activeElement?.id==='linkedSearch';
  current=null;$('#save').style.display='none';$('#title').textContent='Text & ID links';
  $('#intro').textContent='Reading textClient.inc together with defineText.h…';$('#notice').textContent='';
  $('#tags').innerHTML='<span class="tag">Read only</span><span class="tag">Linked resources</span><span class="tag">Source hash checked</span>';
  try {
    const data=await linkedTextFetch(side, query, id);
    $('#intro').textContent=`${side} · ${data.total.toLocaleString()} text records · ${data.matches.toLocaleString()} matches`;
    $('#links').innerHTML='<h3>Source identity</h3><p>textClient.inc<br><code>'+escape(data.text_sha256)+'</code></p><p>defineText.h<br><code>'+escape(data.define_sha256)+'</code></p><p>Both hashes match the copied runtime catalog.</p>';
    const gaps=data.linkage;
    $('#fieldHelp').innerHTML='<h3>Linkage gaps</h3><p>Text without ID: '+gaps.text_without_define.length+'</p><p>ID without text: '+gaps.define_without_text.length+'</p><p>Duplicate text IDs: '+gaps.duplicate_text_ids.length+'</p><p>Duplicate defines: '+gaps.duplicate_define_ids.length+'</p>'+
      ['text_without_define','define_without_text','duplicate_text_ids','duplicate_define_ids'].map(key=>'<details><summary>'+escape(key.replaceAll('_',' '))+'</summary><p>'+escape(gaps[key].slice(0,100).join(', ') || 'None')+(gaps[key].length>100?' …':'')+'</p></details>').join('');
    let html='<p class="lead">Search an ID or English text. Select a row to see all six languages and its numeric define.</p><input class="search" id="linkedSearch" aria-label="Search linked text" placeholder="Search ID or English text"><div class="records" id="linkedRows" style="max-height:48vh"></div><div id="linkedDetail"></div>';
    $('#fields').innerHTML=html;$('#linkedSearch').value=query;
    if(restoreSearchFocus){$('#linkedSearch').focus();$('#linkedSearch').setSelectionRange(query.length,query.length)}
    $('#linkedSearch').oninput=()=>{clearTimeout(window.linkedSearchTimer);window.linkedSearchTimer=setTimeout(()=>linkedTextOpen(side,path,$('#linkedSearch').value),180)};
    $('#linkedRows').innerHTML=data.rows.map(row=>'<button class="record" data-linked-id="'+escape(row.id)+'">'+escape(row.id)+'<span>'+escape(row.english)+' · line '+row.line+(row.defined?' · ID linked':' · missing define')+'</span></button>').join('')+(data.matches>150?'<p class="lead">Showing first 150. Narrow the search.</p>':'');
    $('#linkedRows').onclick=event=>{const button=event.target.closest('[data-linked-id]');if(button)linkedTextOpen(side,path,$('#linkedSearch').value,button.dataset.linkedId)};
    if (data.detail) {
      const row=data.detail;
      $('#linkedDetail').innerHTML='<div class="sidecard"><h3>'+escape(row.id)+'</h3><p>Text line '+row.line+' · '+(row.define?'defineText.h line '+row.define.line+' · value '+escape(row.define.value):'No defineText.h match')+'</p>'+Object.entries(row.languages).map(([code,value])=>'<div class="field"><label>'+escape(code)+'</label><input readonly value="'+escape(value)+'" aria-label="'+escape(code)+' text"></div>').join('')+'</div>';
    }
  } catch(error) {$('#intro').textContent=error.message;$('#fields').innerHTML='';}
}
