"""Release readiness, exact candidate replay, and native transaction recovery.
No binary installation, source promotion, arbitrary command, or SQL mutation.
"""
from __future__ import annotations
import concurrent.futures,datetime,hashlib,json,re,tempfile,uuid,shutil,subprocess
from pathlib import Path
import workspace as ws,promotion as pm,program_center as pc,management_center as mc,corejson_candidates as cj
from native_ui import sha
ROOT=ws.ROOT
ACTIVATION='Server/inventory88-activation.json'
BACKUPS='Server/Backups'
VOICE=('Server/Resource/VoiceRelay.ini','Server/Resource/VoiceRelayService.json','Client/VoiceRelay.ini')
BINARIES=tuple(x[3] for x in pc.PROGRAMS)
BACKUP_NAME=re.compile(r'inventory88-install-\d{8}-\d{6}\Z')
DIGEST=re.compile(r'[a-fA-F0-9]{64}\Z')
RECOVERY_STATES={'prepared':'rolled_back','undo_prepared':'applied'}
def need(ok,msg):
    if not ok:raise ValueError(msg)
def fingerprint(doc):
    return sha(json.dumps(doc,sort_keys=True,separators=(',',':'),allow_nan=False).encode())
def read_hash(root,rel):
    p=pm.safe(root,rel);h=hashlib.sha256()
    with p.open('rb') as f:
        for b in iter(lambda:f.read(1024*1024),b''):h.update(b)
    return h.hexdigest().upper()
def activation(root,rel):
    doc=json.loads(pm.safe(root,rel).read_text(encoding='utf-8-sig'))
    need(doc.get('layout')=='inventory88-fashion31-v3' and doc.get('socketLayout')=='socket-v2' and doc.get('voice')=='voice-control-v1','Activation profile is not the current Original format')
    entries={}
    for key,expected in [('binaries',BINARIES),('voiceConfigs',VOICE)]:
        rows=doc.get(key);need(isinstance(rows,list) and len(rows)==len(expected),'Incomplete activation manifest')
        for row in rows:
            p=row['path'].replace('\\','/');h=row['sha256']
            need(p in expected and p not in entries and isinstance(h,str) and DIGEST.fullmatch(h),'Unexpected activation path or fingerprint')
            entries[p]=h.upper()
        need(set(expected)<=set(entries),'Missing activation file')
    return doc,entries
def verify_activation_files(root,manifest):
    doc,entries=activation(root,manifest)
    def row(item):
        rel,want=item
        try:
            actual=read_hash(root,rel);return {'path':rel,'expected':want,'actual':actual,'matches':actual==want}
        except (ValueError,OSError):return {'path':rel,'expected':want,'actual':None,'matches':False}
    with concurrent.futures.ThreadPoolExecutor(max_workers=16) as pool:rows=list(pool.map(row,entries.items()))
    return {'profile':doc['layout'],'built_utc':doc.get('builtUtc'),'files':rows,'verified':all(x['matches'] for x in rows),'matched':sum(x['matches'] for x in rows)}
def backup_list(root=ROOT):
    base=pm.check_chain(root,BACKUPS,directory=True);out=[]
    for p in sorted(base.iterdir(),key=lambda p:p.name,reverse=True):
        if not BACKUP_NAME.fullmatch(p.name) or not p.is_dir() or p.is_symlink() or ws.is_reparse(p):continue
        out.append({'name':p.name,'has_activation':(p/'inventory88-activation.json').is_file(),'note':'Not verified in this listing'})
    return out[:100]
def verify_backup(name,root=ROOT):
    need(isinstance(name,str) and BACKUP_NAME.fullmatch(name),'Unknown install backup name')
    folder=pm.check_chain(root,BACKUPS+'/'+name,directory=True)
    return {'name':name,**verify_activation_files(folder,'inventory88-activation.json'),'restore_supported':False,
            'note':'Binary/configuration byte verification against the retained activation record. Does not certify SQL restore, compatibility with current resources, or gameplay.'}
def candidate_replay(uid,root=ROOT):
    need(isinstance(uid,str) and re.fullmatch(r'[a-f0-9]{16}',uid),'Invalid candidate ID')
    # Existing inventory checks allowed paths, exact deltas and dependencies.
    m=next((x for x in cj.candidates(root) if x['id']==uid),None)
    need(m is not None and m['intact'] and not m['stale'],'Candidate is missing, stale or corrupt')
    baseline,payload,report=cj.prepare(m['request'],root)
    need(report['dependencies']==m['dependencies'] and report['changes']==m['changes'],'Candidate intent or baseline differs from replay')
    folder=pm.check_chain(root,'ResourceStudio/Drafts/CoreJsonCandidates/'+uid,directory=True)
    need({x['path'] for x in m['files']}==set(payload),'Candidate target list differs from replay')
    for row in m['files']:
        rel=row['path'];need(pm.safe(folder,'files/'+rel).read_bytes()==payload[rel] and sha(baseline[rel])==row['before'] and sha(payload[rel])==row['after'],'Candidate bytes differ from native replay')
    return {'id':uid,'table':m['table'],'replayed':True,'gate_checks':report['candidate_gate_checks'],
            'files':m['files'],'changes':report['changes'],'dependencies':len(report['dependencies']),
            'manifest_sha256':report['candidate_manifest_sha256'],'binary_rebuild_required':True,
            'native_engine_verified':False,'install_ready':False,'note':'Replayed in isolated staging. No source pins or live runtime files were changed.'}
def release_status(root=ROOT):
    guard=pm.status(root);j=mc.build_overview(root);qa=mc.qa_register(root)
    activation_info=verify_activation_files(root,ACTIVATION)
    files=backup_list(root);latest=next((x for x in files if x['has_activation']),None)
    # Current source is NOT certified by previous recorded manifest parity.
    candidates=[{k:x[k] for k in ('id','table','created','intact','stale')} for x in cj.candidates(root)]
    blockers=['Fresh current-source AuditOnly comparison required before installation','Native and connected gameplay QA not accepted']
    if candidates:blockers.append('Saved CoreJson changes require a separate coordinated source/binary installation; not enabled')
    if qa['game_checkpoint']:blockers.append('Paused gameplay repair checkpoint must be resolved before coordinated release')
    if guard['blocked']:blockers.append('Build/deployment operation or interrupted transaction blocks release')
    if not guard['offline']:blockers.append('Game processes or compilers are running')
    if not activation_info['verified']:blockers.append('Installed activation hashes do not match')
    if not all(x['manifest_match'] for x in j['programs']):blockers.append('Run artifacts do not match recorded build')
    if not all(x['installed_match'] for x in j['programs']):blockers.append('Verified Run candidate still requires coordinated beta installation')
    journals={}
    for name in ('PendingSaves','PendingSavesV2'):
        p=pm.check_chain(root,'Server/Resource/'+name,must_exist=False,directory=True)
        journals[name]=len(list(p.iterdir())) if p.is_dir() else None
    if any(x!=0 for x in journals.values()):blockers.append('Pending save journals must be present and empty')
    return {'ready':False,'blockers':blockers,'activation':activation_info,'build_matches':sum(x['manifest_match'] for x in j['programs']),
            'installed_matches':sum(x['installed_match'] for x in j['programs']),'journals':journals,'guard':guard,
            'qa_cases':qa['total'],'qa_deferred':qa['deferred'],'backup_count':len(files),'latest_backup':latest,'backups':files,
            'candidates':candidates,'corejson_candidate_install_supported':False,
            'note':'Release review only. No build, database mutation, binary installation or game launch occurs here.'}
def preflight(root=ROOT,runner=subprocess.run):
    need(root.resolve()==ROOT.resolve(),'Canonical release preflight only')
    pm.verify_offline(root,pm.offline)
    audit=mc.build_audit(root,runner)
    gate=cj.gate.verify(root/'Source',root/'Client',root/'Server/Resource',root/'Client/CoreJson')
    activation_info=verify_activation_files(root,ACTIVATION)
    # Fixed existing launcher mode, returns before any server launch.
    script=pm.safe(root,'scripts/start-original.ps1')
    before={rel:read_hash(root,rel) for rel in (ACTIVATION,pc.MANIFEST,cj.MANIFEST,cj.SERVER_MANIFEST)}
    p=runner(['powershell.exe','-NoProfile','-NonInteractive','-File',str(script),'-PreflightOnly','-NoClient'],cwd=root,capture_output=True,text=True,encoding='utf-8',errors='replace',timeout=90,creationflags=getattr(subprocess,'CREATE_NO_WINDOW',0))
    launch_passed=p.returncode==0 and 'Original paths, DSN, SQL target, schema, resource parity, voice configuration, process and three-channel routing checks passed.' in p.stdout
    need(all(read_hash(root,rel)==h for rel,h in before.items()),'Release fingerprints changed during preflight')
    pm.verify_offline(root,pm.offline)
    return {'ready':False,'checks':[
            {'name':'Canonical project profiles','passed':audit['profile_audit_passed']},
            {'name':'Current source matches recorded build','passed':audit['source_matches_build']},
            {'name':'Native CoreJson release gate','passed':gate['passed'],'checks':len(gate['checks'])},
            {'name':'Installed activation file hashes','passed':activation_info['verified'],'checks':len(activation_info['files'])},
            {'name':'Existing launcher preflight (no launch)','passed':launch_passed}],
            'source_audit':audit,'manifest_fingerprints':before,'gameplay_qa_accepted':False,
            'note':'Preflight verifies current source versus recorded Run and the existing installed activation separately. It is not native gameplay acceptance or installation of the Run candidate. No game launched.'}
def transaction_data(uid,root):
    need(isinstance(uid,str) and re.fullmatch(r'[a-f0-9]{16}',uid),'Invalid transaction ID')
    histories=pm.histories(root);pending=[x for x in histories if x['state'] in pm.INCOMPLETE]
    need(len(pending)==1 and pending[0]['id']==uid,'Recovery requires exactly one interrupted transaction')
    doc=pending[0];state=doc['state'];need(state in RECOVERY_STATES,'Incomplete or unreadable journal requires manual review')
    kind=doc.get('kind','Native UI layout');need(kind in pm.SUPPORTED,'Unknown native transaction kind')
    need(not any(x['state']=='applied' and x.get('created_ns',0)>doc.get('created_ns',0) for x in histories),'A newer applied transaction exists')
    rows=doc.get('files');need(isinstance(rows,list) and 1<=len(rows)<=2,'Missing recovery file records')
    paths=pm.FILES if kind=='Native UI layout' else pm.native_paths(root,kind,rows[0]['path'])
    need([x['path'] for x in rows]==list(paths) and all(pm.eligible_path(kind,p) for p in paths),'Invalid recovery target list')
    folder=pm.check_chain(pm.state_dir(root),uid,directory=True);old=[];new=[];current=[]
    for i,row in enumerate(rows):
        a=pm.safe(folder,f'{i}.before').read_bytes();b=pm.safe(folder,f'{i}.after').read_bytes();c=pm.safe(root,row['path']).read_bytes()
        need(0<len(a)<=16*1024*1024 and 0<len(b)<=16*1024*1024 and a!=b,'Invalid recovery backup size or contents')
        need(sha(a)==row['before'] and sha(b)==row['after'],'Recovery backup hash mismatch')
        need(c in (a,b),'Active resource differs from both recorded versions; manual review required')
        old.append(a);new.append(b);current.append(c)
    need(all(x==old[0] for x in old) and all(x==new[0] for x in new),'Recovery counterpart backups differ')
    # Replay exactly from the saved before/after journal copies, not
    # from a live resource in a potentially mixed interrupted state.
    if kind=='Native UI layout':
        intent=doc.get('validation',{}).get('ui_edit_v2')
        if intent is not None:
            import ui_edit
            ui_edit.replay(old[0],new[0],intent,root)
        else:pm.validate_pair(old[0],new[0])
    else:
        intent=doc.get('validation',{}).get('replay_v1')
        need(isinstance(intent,dict) and intent.get('id')==paths[0] and intent.get('sha256')==sha(old[0]),'Recovery replay information missing')
        with tempfile.TemporaryDirectory(prefix='studio-recovery-replay-') as td:
            stage=Path(td);drafts=stage/'drafts';draft=drafts/uid
            for rel,a,b in zip(paths,old,new):
                p=stage/rel;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(a)
                p=draft/'files'/rel;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(b)
            extras=[]
            if kind=='Native terrain surface draft':
                import native_world_surface as surface
                extras.extend(surface.dependencies(root,intent['changes']))
            if kind=='Native landscape object draft':
                import native_world_scene as scene
                extras.extend(scene.placement_dependencies(root,intent['changes']))
            if kind in ('Native world spawn draft','Native world placement draft'):
                extras.append(str(Path(paths[0]).with_suffix('.wld')).replace('\\','/'))
            if kind=='Native effect composition draft':
                import native_sfx_composition as composition
                extras.extend(composition.dependencies(root,intent['changes']))
            if kind=='Native model material draft':
                for edit in intent['changes'].get('materials',[]):
                    name=edit.get('fields',{}).get('texture')
                    if name is not None:
                        need(isinstance(name,str) and re.fullmatch(r'[A-Za-z0-9_(). -]{1,59}\.(?:dds|tga|bmp|png|jpg)',name,re.I),'Invalid recovery texture reference')
                        extras.append('Client/Model/Texture/'+name)
            for rel in extras:
                p=pm.safe(root,rel);need(p.stat().st_size<=16*1024*1024,'Recovery dependency exceeds limit')
                q=stage/rel;q.parent.mkdir(parents=True,exist_ok=True);shutil.copyfile(p,q)
            m={'id':uid,'kind':kind,'validation':doc['validation'],'files':[{**row,'bytes':len(b)} for row,b in zip(rows,new)]}
            (draft/'manifest.json').write_text(json.dumps(m),encoding='utf-8')
            pm.draft_reader(uid,stage,drafts)
    target=old if state=='prepared' else new
    desired=RECOVERY_STATES[state]
    review={'id':uid,'kind':kind,'interrupted_state':state,'restored_state':desired,'files':[{'path':rel,'current':sha(c),'restore':sha(t),'current_version':'Before' if c==a else 'After','restore_version':'Before' if state=='prepared' else 'After'} for rel,a,c,t in zip(paths,old,current,target)]}
    return doc,folder,paths,current,target,{**review,'review_sha256':fingerprint(review)}
def recovery_preview(data,root=ROOT):
    need(isinstance(data,dict) and set(data)=={'id'},'Invalid recovery preview request')
    _,_,_,_,_,review=transaction_data(data['id'],root)
    return {**review,'confirmation':'RECOVER RESOURCE','active_lock_present':(pm.state_dir(root)/'active.lock').exists(),'native_engine_verified':False,
            'note':'Restore the last stable state before interrupted Apply or Undo. Corrupt journals, unrecognized bytes and abandoned lock folders require manual review.'}
def recover(data,root=ROOT,check=pm.offline):
    need(isinstance(data,dict) and set(data)=={'id','review_sha256','confirm'} and data['confirm']=='RECOVER RESOURCE','Explicit recovery confirmation required')
    with pm.operation(root,recover_id=data['id']):
        pm.verify_offline(root,check)
        doc,folder,paths,current,target,review=transaction_data(data['id'],root)
        need(review['review_sha256']==data['review_sha256'],'Recovery review changed; preview again')
        pm.verify_offline(root,check)
        need(all(pm.safe(root,rel).read_bytes()==b for rel,b in zip(paths,current)),'Active files changed during recovery review')
        # Preserve the original interrupted state until all target files
        # are verified. A further interruption remains recoverable.
        for rel,b in zip(paths,target):pm.atomic_bytes(pm.safe(root,rel),b)
        need(all(pm.safe(root,rel).read_bytes()==b for rel,b in zip(paths,target)),'Recovery write verification failed')
        doc['state']=review['restored_state'];doc['recovered_utc']=datetime.datetime.now(datetime.timezone.utc).isoformat();doc['recovery_review_sha256']=review['review_sha256'];pm.record(folder,doc)
        return {'id':doc['id'],'state':doc['state'],'verified':True,'files':review['files'],'native_engine_verified':False}
