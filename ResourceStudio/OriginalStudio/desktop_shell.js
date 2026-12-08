/* Desktop workspace chrome, no privileged browser integrations. */
(()=>{
 const root=document.documentElement,sidebar=$('sidebar'),splitter=$('sidebar-splitter'),main=$('content');
 const get=(k,fallback)=>{try{return localStorage.getItem(k)??fallback}catch{return fallback}};
 const store=(k,v)=>{try{localStorage.setItem(k,String(v))}catch{}};
 const width=v=>{v=Math.max(185,Math.min(420,Number(v)||256));root.style.setProperty('--sidebar-width',v+'px');store('original-studio-sidebar-width',v)};
 width(get('original-studio-sidebar-width',256));
 let drag=null;
 splitter.onpointerdown=e=>{if(e.button!==0)return;drag={x:e.clientX,w:sidebar.getBoundingClientRect().width};splitter.setPointerCapture(e.pointerId);root.classList.add('resizing-panel')};
 splitter.onpointermove=e=>{if(drag)width(drag.w+e.clientX-drag.x)};
 splitter.onpointerup=splitter.onpointercancel=()=>{drag=null;root.classList.remove('resizing-panel')};
 splitter.onkeydown=e=>{if(['ArrowLeft','ArrowRight'].includes(e.key)){e.preventDefault();width(sidebar.getBoundingClientRect().width+(e.key==='ArrowRight'?12:-12))}};
 const dlg=el('dialog','command-palette'),query=inp('Search editors and project centers'),results=el('div','command-results');query.setAttribute('aria-label','Search Studio commands');put(dlg,query,results,el('small','command-hint','Enter to open | Esc to close'));document.body.append(dlg);
 let index=0,items=[];
 function render(){
  const q=query.value.trim().toLowerCase(),all=groups.flatMap(([group,entries])=>entries.map(([id,name,symbol])=>({id,name,group,symbol})));
  items=all.filter(x=>(x.name+' '+x.group).toLowerCase().includes(q));index=Math.min(index,Math.max(0,items.length-1));results.replaceChildren();
  for(let i=0;i<items.length;i++){const x=items[i],b=btn('',()=>open(i),'command-result'+(i===index?' selected':''));put(b,el('span','nav-symbol',x.symbol),el('span','',x.name),el('small','',x.group));results.append(b)}
  if(!items.length)results.append(el('p','','No matching editor.'));
 }
 function open(i){const row=items[i];if(!row)return;dlg.close();navigate(row.id)}
 function palette(){if(dlg.open)return;query.value='';index=0;render();dlg.showModal();query.focus()}
 $('command-open').onclick=palette;query.oninput=()=>{index=0;render()};query.onkeydown=e=>{
  if(e.key==='ArrowDown'||e.key==='ArrowUp'){e.preventDefault();index=Math.max(0,Math.min(items.length-1,index+(e.key==='ArrowDown'?1:-1)));render();results.children[index]?.scrollIntoView({block:'nearest'})}
  else if(e.key==='Enter'){e.preventDefault();open(index)}
 };
 document.addEventListener('keydown',e=>{
  if((e.ctrlKey||e.metaKey)&&e.key.toLowerCase()==='k'){e.preventDefault();palette()}
  if((e.ctrlKey||e.metaKey)&&e.key.toLowerCase()==='b'){e.preventDefault();(sidebar.classList.contains('hidden')?$('expand'):$('collapse')).click()}
 });
 function updateStatus(){const n=$('workspace-status');n.textContent=dirty?'Unsaved edits':'Ready';n.classList.toggle('has-edits',dirty);$('desktop-file-count').textContent=stats?.count?fmt(stats.count)+' files':''}
 setInterval(updateStatus,400);updateStatus();
 async function online(){try{const j=await api('/v2/stats');$('connection-status').textContent='Local workspace connected';$('connection-status').classList.remove('status-disconnected');$('desktop-file-count').textContent=fmt(j.count)+' files';if(!stats)stats=j}catch{$('connection-status').textContent='Studio connection unavailable';$('connection-status').classList.add('status-disconnected')}}
 online();setInterval(()=>{if(!document.hidden)online()},30000);
})();
