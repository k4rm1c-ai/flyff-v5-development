'''Explicit, replay-validated native resource transactions. Never executes draft content.'''
from __future__ import annotations
import json,os,re,subprocess,threading,time,uuid,tempfile,contextlib
from pathlib import Path
import workspace as ws
from native_ui import Layout,sha

FILES=('Client/resdata.inc','Source/resource/resdata.inc')
LOCK=threading.RLock()
NATIVE_KINDS={
    'Native world spawn draft':('World','.rgn'),
    'Native terrain height draft':('World','.lnd'),
    'Native terrain surface draft':('World','.lnd'),
    'Native landscape object draft':('World','.lnd'),
    'Native world placement draft':('World','.dyo'),
    'Native animation draft':('Model','.ani'),
    'Native skeleton attachment draft':('Model','.chr'),
    'Native effect draft':('SFX','.sfx'),
    'Native effect composition draft':('SFX','.sfx'),
    'Native model material draft':('Model','.o3d'),
    'Native static geometry draft':('Model','.o3d'),
}
SUPPORTED=('Native UI layout',*NATIVE_KINDS)
INCOMPLETE={'prepared','undo_prepared','incomplete'}
def state_dir(root):return root/'ResourceStudio'/'Drafts'/'OriginalStudioPromotions'
def read_json(p):return json.loads(p.read_text(encoding='utf-8'))
def atomic_bytes(path,raw):
    tmp=path.with_name('.'+path.name+'.'+uuid.uuid4().hex+'.studio-tmp')
    try:
        with tmp.open('xb') as f:f.write(raw);f.flush();os.fsync(f.fileno())
        os.replace(tmp,path)
    finally:
        if tmp.exists():tmp.unlink()
def record(folder,doc):atomic_bytes(folder/'transaction.json',(json.dumps(doc,indent=2,allow_nan=False)+'\n').encode())
def relative(rel):
    if not isinstance(rel,str) or not rel or '\\' in rel or ':' in rel or rel.startswith('/') or any(x in ('','.','..') or x.endswith((' ','.')) for x in rel.split('/')):raise ValueError('Invalid relative path')
    return rel.split('/')
def check_chain(root,rel,*,must_exist=True,directory=False):
    if root.is_symlink() or ws.is_reparse(root):raise ValueError('Linked root')
    p=root
    for part in relative(rel):
        p=p/part
        if p.exists() or p.is_symlink():
            if p.is_symlink() or ws.is_reparse(p):raise ValueError('Reparse point or linked path')
        elif must_exist:raise ValueError('Required path missing')
    if not p.resolve().is_relative_to(root.resolve()):raise ValueError('Path outside root')
    if must_exist and not (p.is_dir() if directory else p.is_file()):raise ValueError('Required path has wrong type')
    return p
def safe(root,rel):return check_chain(root,rel)
def offline():
    cmd="if(@(Get-Process Neuz,WorldServer,DatabaseServer,CoreServer,CacheServer,LoginServer,AccountServer,Certifier,VoiceRelayServer,VoiceKeyTool,cl,link,MSBuild -ErrorAction SilentlyContinue).Count){exit 1}else{exit 0}"
    try:return subprocess.run(['powershell.exe','-NoProfile','-NonInteractive','-Command',cmd],capture_output=True,timeout=15).returncode==0
    except (OSError,subprocess.TimeoutExpired):return False
def verify_offline(root,check):
    if not check():raise ValueError('Close all Original game clients, servers and active compilers before applying or undoing resource drafts.')
    for n in ('PendingSaves','PendingSavesV2'):
        p=check_chain(root,'Server/Resource/'+n,must_exist=False,directory=True)
        if p.exists() and (not p.is_dir() or any(p.iterdir())):raise ValueError('Pending save journal must be empty')
        if root==ws.ROOT and not p.is_dir():raise ValueError('Canonical save journal directory unavailable')
def histories(root):
    base=check_chain(root,'ResourceStudio/Drafts/OriginalStudioPromotions',must_exist=False,directory=True)
    if not base.exists():return []
    rows=[]
    for p in base.iterdir():
        if re.fullmatch(r'[a-f0-9]{16}',p.name):
            try:
                if not p.is_dir() or p.is_symlink() or ws.is_reparse(p):raise ValueError('Linked transaction')
                doc=read_json(safe(p,'transaction.json'))
                if doc.get('id')!=p.name or doc.get('state') not in INCOMPLETE|{'applied','undone','rolled_back'}:raise ValueError('Unknown transaction record')
                rows.append(doc)
            except (OSError,ValueError,TypeError,KeyError):rows.append({'id':p.name,'state':'incomplete','created_ns':0})
    return sorted(rows,key=lambda x:x.get('created_ns',0),reverse=True)
def build_running():
    # The legacy backend imports this module in the Studio process.
    # Isolated codec tests need not import the legacy management module.
    import sys
    program_center=sys.modules.get('program_center')
    if program_center is None:return False
    with program_center._lock:return program_center._job.get('state')=='running'
def pending_program_actions(root):
    # An interrupted canonical binary operation is not a native resource
    # transaction. Block further mutations until its saved evidence is reviewed.
    base=check_chain(root,'ResourceStudio/Backups/StudioActions',must_exist=False,directory=True)
    if not base.is_dir():return []
    rows=[]
    for folder in base.glob('program-*'):
        if not re.fullmatch(r'program-[a-f0-9]{16}',folder.name):continue
        try:
            doc=read_json(safe(folder,'report.json'))
            if doc.get('state') not in ('verified','rolled_back'):rows.append(folder.name)
        except (ValueError,OSError,KeyError,TypeError):rows.append(folder.name)
    return sorted(rows)
def status(root=ws.ROOT):
    records=histories(root)
    return {'offline':offline(),'history':records[:50],'build_running':build_running(),'blocked':build_running() or (state_dir(root)/'active.lock').exists() or any(x['state'] in INCOMPLETE for x in records) or bool(pending_program_actions(root)), 'pending_program_actions':pending_program_actions(root),'supported':list(SUPPORTED),'scope':'Native resource files only; executable and CoreJson-pinned table changes require separate deployment.'}
@contextlib.contextmanager
def operation(root=ws.ROOT,*,recover_id=None):
    root=Path(root).resolve()
    with LOCK:
        base=check_chain(root,'ResourceStudio/Drafts/OriginalStudioPromotions',must_exist=False,directory=True)
        base.mkdir(parents=True,exist_ok=True)
        gate=base/'active.lock'
        try:gate.mkdir(exist_ok=False)
        except FileExistsError:raise ValueError('Another Original Studio deployment, recovery or program operation is active')
        try:
            if build_running():raise ValueError('Original build job is still running; resource and server operations are blocked')
            if pending_program_actions(root):raise ValueError('Interrupted binary operation requires manual recovery before new actions')
            pending=[x for x in histories(root) if x['state'] in INCOMPLETE]
            if recover_id is None and pending:raise ValueError('Incomplete deployment requires recovery or manual review; no new operation permitted')
            if recover_id is not None and (len(pending)!=1 or pending[0]['id']!=recover_id or pending[0]['state'] not in ('prepared','undo_prepared')):raise ValueError('Only one fully recorded interrupted transaction can be recovered')
            yield base
        finally:gate.rmdir()
def validate_pair(old,new):
    a,b=Layout(old),Layout(new)
    if len(a.apps)!=len(b.apps):raise ValueError('Window count changed')
    patches=[]
    for x,y in zip(a.apps,b.apps):
        p={'key':x['key']}
        for k in ('title','width','height'):
            if x[k]!=y[k]:p[k]=y[k]
        if len(p)>1:patches.append(p)
        if len(x['controls'])!=len(y['controls']):raise ValueError('Control count changed')
        for c,d in zip(x['controls'],y['controls']):
            p={'key':c['key']}
            for k in ('title','rect'):
                if c[k]!=d[k]:p[k]=d[k]
            if len(p)>1:patches.append(p)
    raw,meta=a.patch(patches)
    if raw!=new:raise ValueError('Draft contains changes outside supported UI fields')
    return meta

def eligible_path(kind,rel):
    if kind=='Native UI layout':return rel in FILES
    prefix,ext=NATIVE_KINDS[kind]
    if not isinstance(rel,str):return False
    parts=relative(rel)
    # Only known runtime directories and extensions. Never write source
    # code, SQL, config, executables, logs or protected backups.
    if len(parts) not in (3,4,5):return False
    if rel.startswith('Client/'+prefix+'/'):
        inner=parts[2:]
    elif rel.startswith('Server/Resource/'+prefix+'/'):
        inner=parts[3:]
    else:return False
    return len(inner)==(2 if prefix=='World' else 1) and Path(rel).suffix.lower()==ext and not ws.restricted(rel)
def native_paths(root,kind,rel):
    if kind=='Native UI layout':return FILES
    if not rel.startswith('Client/') or not eligible_path(kind,rel):raise ValueError('Unsupported canonical native resource path')
    server='Server/Resource/'+rel[len('Client/'):]
    source='Source/resource/'+rel[len('Client/'):]
    # These codecs describe only client/server counterparts. If a third
    # authoritative source copy exists, refuse rather than leave drift.
    if check_chain(root,source,must_exist=False).exists():raise ValueError('Additional source copy requires a separate deployment plan')
    other=check_chain(root,server,must_exist=False)
    if other.exists():return (rel,server)
    if kind.startswith('Native world') or kind in ('Native terrain height draft','Native terrain surface draft','Native landscape object draft'):raise ValueError('Required server counterpart unavailable')
    return (rel,)
def draft_reader(uid,root,drafts,ui_only=False):
    if not isinstance(uid,str) or not re.fullmatch(r'[a-f0-9]{16}',uid):raise ValueError('Invalid draft ID')
    if drafts.is_symlink() or ws.is_reparse(drafts):raise ValueError('Invalid draft root')
    d=check_chain(drafts,uid,directory=True)
    m=read_json(safe(d,'manifest.json'))
    kind=m.get('kind')
    if m.get('id')!=uid or kind not in SUPPORTED or (ui_only and kind!='Native UI layout'):raise ValueError('Draft kind is not enabled for direct deployment')
    rows=m.get('files')
    if not isinstance(rows,list) or not 1<=len(rows)<=2:raise ValueError('Invalid draft file list')
    intent=m.get('validation',{}).get('replay_v1')
    if kind=='Native UI layout':paths=FILES
    else:
        if not isinstance(intent,dict) or set(intent)!={'id','sha256','changes'} or not isinstance(intent['id'],str):raise ValueError('This older draft has no replay record; resave from its editor')
        paths=native_paths(root,kind,intent['id'])
    if [row.get('path') for row in rows]!=list(paths):raise ValueError('Unexpected draft path list')
    old=[];new=[]
    for rel,row in zip(paths,rows):
        if not eligible_path(kind,rel):raise ValueError('Resource path outside deployment scope')
        a=safe(root,rel).read_bytes();b=safe(d,'files/'+rel).read_bytes()
        if len(a)>16*1024*1024 or len(b)>16*1024*1024:raise ValueError('Resource exceeds deployment size limit')
        if sha(a)!=row['before'] or sha(b)!=row['after'] or len(b)!=row['bytes']:raise ValueError('Source or draft changed; review again')
        old.append(a);new.append(b)
    if any(x!=old[0] for x in old) or any(x!=new[0] for x in new):raise ValueError('Resource copies differ')
    if kind=='Native UI layout':
        structural=m.get('validation',{}).get('ui_edit_v2')
        if structural is not None:
            import ui_edit
            validation=ui_edit.replay(old[0],new[0],structural,root)
        else:validation=validate_pair(old[0],new[0])
    else:
        if intent['sha256']!=sha(old[0]):raise ValueError('Replay baseline differs from current resource')
        import native_world,native_model,native_placement,native_motion_fx,native_attachment,native_world_scene,native_world_surface,native_model_geometry,native_sfx_composition
        writers={'Native world spawn draft':native_world.world_draft,'Native terrain height draft':native_world.terrain_draft,'Native terrain surface draft':native_world_surface.draft,'Native world placement draft':native_placement.draft,'Native animation draft':native_motion_fx.draft,'Native effect draft':native_motion_fx.draft,'Native effect composition draft':native_sfx_composition.draft,'Native model material draft':native_model.draft,'Native static geometry draft':native_model_geometry.draft,'Native skeleton attachment draft':native_attachment.draft,'Native landscape object draft':native_world_scene.draft}
        c=ws.Catalog(root);p=safe(root,intent['id']);c.byid[intent['id']]=c._row(intent['id'],p.stat())
        # Read the world dimensions through the same checked path.
        if kind in ('Native world spawn draft','Native world placement draft'):
            safe(root,str(Path(intent['id']).with_suffix('.wld')).replace('\\','/'))
        with tempfile.TemporaryDirectory(prefix='original-studio-replay-') as temp:
            regen=writers[kind](c,intent,drafts=Path(temp))
            if regen['kind']!=kind or [x['path'] for x in regen['files']]!=list(paths):raise ValueError('Replay changed target list')
            for rel,expected in zip(paths,new):
                if safe(Path(temp),regen['id']+'/files/'+rel).read_bytes()!=expected:raise ValueError('Draft bytes do not match native writer replay')
            validation=regen['validation']
    return {'id':uid,'kind':kind,'paths':paths,'old':old,'new':new,'validation':validation}
def review_fingerprint(v):
    identity={'id':v['id'],'kind':v['kind'],'files':[{'path':p,'before':sha(a),'after':sha(b)} for p,a,b in zip(v['paths'],v['old'],v['new'])]}
    return sha(json.dumps(identity,sort_keys=True,separators=(',',':')).encode())
def preview(data,root=ws.ROOT,drafts=None):
    root=Path(root).resolve();drafts=Path(drafts or ws.DRAFTS)
    v=draft_reader(data.get('id'),root,drafts)
    from native_change_review import summarize
    comparison=summarize(v)
    return {**comparison,'id':v['id'],'kind':v['kind'],'validated':True,'native_engine_verified':False,'files':[{'path':p,'before':sha(a),'after':sha(b),'bytes_before':len(a),'bytes_after':len(b)} for p,a,b in zip(v['paths'],v['old'],v['new'])],
            'validation':v['validation'],'review_sha256':review_fingerprint(v),'confirmation':'APPLY UI' if v['kind']=='Native UI layout' else 'APPLY RESOURCE',
            'note':'Offline file deployment only. A successful validator replay is not proof of in-game behavior.'}
def apply_transaction(data,root=ws.ROOT,drafts=None,check=offline,ui_only=False):
    root=Path(root).resolve();drafts=Path(drafts or ws.DRAFTS)
    expected='APPLY UI' if ui_only else 'APPLY RESOURCE'
    if data.get('confirm')!=expected:raise ValueError('Explicit '+expected+' confirmation required')
    with operation(root) as base:
        verify_offline(root,check)
        v=draft_reader(data.get('id'),root,drafts,ui_only)
        if not ui_only and v['kind']=='Native UI layout':raise ValueError('Use the existing UI Apply action')
        if (not ui_only or 'review_sha256' in data) and data.get('review_sha256')!=review_fingerprint(v):raise ValueError('Reviewed draft fingerprint changed; validate again')
        paths=v['paths'];old=v['old'];new=v['new']
        # Check again after potentially expensive replay, under the
        # operation lock, before any active file replacement.
        verify_offline(root,check)
        if any(safe(root,rel).read_bytes()!=a for rel,a in zip(paths,old)):raise ValueError('Source changed during validation')
        ident=uuid.uuid4().hex[:16];folder=base/ident;folder.mkdir()
        doc={'id':ident,'kind':v['kind'],'draft':v['id'],'state':'prepared','created_ns':time.time_ns(),'files':[{'path':rel,'before':sha(a),'after':sha(b)} for rel,a,b in zip(paths,old,new)],'validation':v['validation']}
        for i,(a,b) in enumerate(zip(old,new)):
            atomic_bytes(folder/f'{i}.before',a);atomic_bytes(folder/f'{i}.after',b)
            if safe(folder,f'{i}.before').read_bytes()!=a or safe(folder,f'{i}.after').read_bytes()!=b:raise OSError('Backup verification failed')
        record(folder,doc)
        try:
            verify_offline(root,check)
            if any(safe(root,rel).read_bytes()!=a for rel,a in zip(paths,old)):raise ValueError('Resource changed while backing up')
        except Exception:
            # No active file has been written yet.
            doc['state']='rolled_back';record(folder,doc);raise
        try:
            for rel,b in zip(paths,new):atomic_bytes(safe(root,rel),b)
            if any(safe(root,rel).read_bytes()!=b for rel,b in zip(paths,new)):raise OSError('Resource write verification failed')
            doc['state']='applied';record(folder,doc)
        except Exception:
            for rel,a in zip(paths,old):atomic_bytes(safe(root,rel),a)
            if any(safe(root,rel).read_bytes()!=a for rel,a in zip(paths,old)):raise OSError('Rollback verification failed')
            doc['state']='rolled_back';record(folder,doc);raise
        return doc
def apply(data,root=ws.ROOT,drafts=None,check=offline):
    return apply_transaction(data,root,drafts,check,ui_only=True)
def undo_transaction(data,root=ws.ROOT,check=offline,ui_only=False):
    root=Path(root).resolve()
    expected='UNDO UI' if ui_only else 'UNDO RESOURCE'
    if data.get('confirm')!=expected:raise ValueError('Explicit '+expected+' confirmation required')
    with operation(root) as base:
        verify_offline(root,check)
        doc=next((x for x in histories(root) if x['state']=='applied'),None)
        if not doc or doc['id']!=data.get('id'):raise ValueError('Only the latest applied resource transaction can be undone')
        kind=doc.get('kind','Native UI layout')
        if kind not in SUPPORTED or (ui_only!=(kind=='Native UI layout')):raise ValueError('Wrong undo action for transaction kind')
        rows=doc['files'];paths=FILES if kind=='Native UI layout' else native_paths(root,kind,rows[0]['path'])
        if [x['path'] for x in rows]!=list(paths) or any(not eligible_path(kind,p) for p in paths):raise ValueError('Invalid transaction paths')
        folder=check_chain(base,doc['id'],directory=True);before=[];after=[]
        for i,(rel,row) in enumerate(zip(paths,rows)):
            a=safe(folder,f'{i}.before').read_bytes();b=safe(folder,f'{i}.after').read_bytes()
            if sha(a)!=row['before'] or sha(b)!=row['after'] or safe(root,rel).read_bytes()!=b:raise ValueError('Backup or active resource changed; undo refused')
            before.append(a);after.append(b)
        if any(x!=before[0] for x in before) or any(x!=after[0] for x in after):raise ValueError('Backup counterparts differ')
        verify_offline(root,check);doc['state']='undo_prepared';record(folder,doc)
        try:
            for rel,a in zip(paths,before):atomic_bytes(safe(root,rel),a)
            if any(safe(root,rel).read_bytes()!=a for rel,a in zip(paths,before)):raise OSError('Undo verification failed')
            doc['state']='undone';record(folder,doc)
        except Exception:
            for rel,b in zip(paths,after):atomic_bytes(safe(root,rel),b)
            if any(safe(root,rel).read_bytes()!=b for rel,b in zip(paths,after)):raise OSError('Undo rollback failed')
            doc['state']='applied';record(folder,doc);raise
        return doc
def undo(data,root=ws.ROOT,check=offline):
    return undo_transaction(data,root,check,ui_only=True)
