"""Fingerprint-pinned release planning and isolated install/rollback rehearsal.

Uses only the canonical program manifest and replay-validated resource drafts.
Never invokes Install, launches a game process, writes active game paths,
or claims a rehearsal is native engine/SQL/gameplay acceptance.
"""
from __future__ import annotations
import json,re,tempfile
from pathlib import Path
import workspace as ws,promotion as pm,release_review as rr,management_center as mc
import native_multitile as mt,native_scenery_transfer as transfer
import native_asset_recovery as ar
from native_ui import sha

ROOT=ws.ROOT
MAX_DRAFTS=5
MAX_RESOURCE_FILES=32
MAX_BYTES=256*1024*1024
CONTROL=(rr.pc.SCRIPT,'scripts/start-original.ps1',rr.pc.MANIFEST,rr.ACTIVATION,
         rr.cj.MANIFEST,rr.cj.SERVER_MANIFEST,mc.QA,mc.CHECKPOINT,mc.STUDIO_CHECKPOINT)
PROFILES={'layout':'inventory88-fashion31-v3','socketLayout':'socket-v2','voice':'voice-control-v1'}
STEPS=[
 ('Audit current source','Canonical AuditOnly; compare source fingerprint with the recorded Run build.'),
 ('Validate resource drafts','Replay supported native edits and reject overlapping targets or stale dependencies.'),
 ('Build if required','Existing fixed BuildOnly action in Build manager; verify all ten Run outputs. No install.'),
 ('Rehearse package','Copy only the approved fixed-path package into a temporary shadow installation.'),
 ('Verify rollback','Restore the exact shadow baseline; verify binary, configuration, activation and selected resource hashes.'),
 ('Accept native gameplay QA','Resolve the paused checkpoint and obtain native acceptance before release.'),
 ('Install approved release','Canonical Install remains locked here; existing SQL/schema and launcher preflight must pass.')
]
def need(ok,msg):
    if not ok:raise ValueError(msg)
def read(root,rel,limit=MAX_BYTES):
    p=pm.safe(root,rel)
    need(0<p.stat().st_size<=limit,'Missing or oversized release file: '+rel)
    return p.read_bytes()
def digest(b):return sha(b).upper()
def manifest(root):
    raw=read(root,rr.pc.MANIFEST,4*1024*1024)
    d=json.loads(raw.decode('utf-8-sig'))
    need(d.get('kind')=='inventory88-final-original-build' and all(d.get(k)==v for k,v in PROFILES.items()),'Build manifest profile mismatch')
    need(isinstance(d.get('sourceFingerprint'),str) and rr.DIGEST.fullmatch(d['sourceFingerprint']) and isinstance(d.get('builtUtc'),str),'Build manifest source/timestamp missing')
    rows=d.get('binaries')
    need(isinstance(rows,list) and len(rows)==len(rr.pc.PROGRAMS),'Incomplete program manifest')
    expected={name:(run,installed) for name,project,run,installed in rr.pc.PROGRAMS}
    by={}
    for row in rows:
        name=row.get('name');need(name in expected and name not in by,'Unknown/duplicate program in manifest')
        run,installed=expected[name]
        need(row.get('runPath','').replace('\\','/')==run and row.get('path','').replace('\\','/')==installed,'Manifest program paths differ from allowlist')
        need(isinstance(row.get('sha256'),str) and rr.DIGEST.fullmatch(row['sha256']) and type(row.get('bytes')) is int and row['bytes']>0,'Invalid build output fingerprint')
        by[name]=row
    configs=d.get('voiceConfigs')
    need(isinstance(configs,list) and len(configs)==len(rr.VOICE),'Incomplete voice manifest')
    conf={}
    for row in configs:
        p=row.get('path','').replace('\\','/')
        need(p in rr.VOICE and p not in conf and isinstance(row.get('sha256'),str) and rr.DIGEST.fullmatch(row['sha256']),'Unknown voice config fingerprint')
        conf[p]=row['sha256'].upper()
    return d,by,conf,raw
def validate_ids(ids):
    need(isinstance(ids,list) and len(ids)<=MAX_DRAFTS and all(isinstance(x,str) and re.fullmatch(r'[a-f0-9]{16}',x) for x in ids) and len(set(ids))==len(ids),'Select up to five distinct resource drafts')
    return ids
def resource_bundle(root,drafts,ids):
    files=[];reviews=[];seen=set()
    for uid in validate_ids(ids):
        folder=pm.check_chain(drafts,uid,directory=True)
        manifest_raw=pm.safe(folder,'manifest.json').read_bytes()
        doc=json.loads(manifest_raw)
        need(doc.get('id')==uid,'Draft identity mismatch')
        kind=doc.get('kind')
        if kind==mt.KIND:
            meta=mt.verify_review(root,folder,doc)
            triples,_=mt.replay(root,doc['validation']['replay_v1'])
        elif kind==transfer.KIND:
            triples,meta=transfer.verify_review(root,folder,doc)
        elif kind==ar.KIND:
            triples,meta=ar.verify(root,folder,doc)
        else:
            need(kind in pm.SUPPORTED,'Draft type requires a separate source/build or migration plan')
            v=pm.draft_reader(uid,root,drafts)
            triples=list(zip(v['paths'],v['old'],v['new']))
            meta=v['validation']
        for p,a,b in triples:
            need(p.casefold() not in seen,'Overlapping resource drafts: '+p)
            seen.add(p.casefold());files.append((p,a,b))
        need(len(files)<=MAX_RESOURCE_FILES,'Resource package exceeds file budget')
        reviews.append({'id':uid,'kind':kind,'files':len(triples),'verified':True,'manifest_sha256':sha(manifest_raw)})
    return files,reviews
def available(drafts=ws.DRAFTS):
    if not drafts.is_dir():return []
    out=[]
    for folder in sorted(drafts.iterdir(),key=lambda p:p.name):
        if not re.fullmatch(r'[a-f0-9]{16}',folder.name) or not folder.is_dir() or folder.is_symlink() or ws.is_reparse(folder):continue
        try:
            d=json.loads(pm.safe(folder,'manifest.json').read_bytes())
            if d.get('id')==folder.name and d.get('kind') in (*pm.SUPPORTED,mt.KIND,ar.KIND,transfer.KIND):
                out.append({'id':folder.name,'kind':d['kind'],'created':d.get('created'),'files':len(d.get('files',[]))})
        except (OSError,ValueError,KeyError,TypeError):continue
    return out[:100]
def prepare(root,ids,drafts=None):
    drafts=Path(drafts or ws.DRAFTS)
    d,by,conf,manifest_raw=manifest(root)
    old_doc,active=rr.activation(root,rr.ACTIVATION)
    records=[];package=[]
    # Require a known-good installed rollback baseline. The Run candidate may
    # differ from installed, but must match every recorded build hash.
    for name,project,run,installed in rr.pc.PROGRAMS:
        old=read(root,installed);new=read(root,run);row=by[name]
        need(digest(old)==active[installed],'Installed rollback baseline differs from activation: '+name)
        need(digest(new)==row['sha256'].upper() and len(new)==row['bytes'],'Run output differs from manifest: '+name)
        records.append({'name':name,'path':installed,'run':run,'before':digest(old),'after':digest(new),'bytes':len(new),'changes':old!=new})
        package.append((installed,old,new))
    configs=[]
    for rel in rr.VOICE:
        b=read(root,rel,4*1024*1024)
        need(digest(b)==active[rel]==conf[rel],'Voice configuration differs from manifest or activation: '+rel)
        configs.append({'path':rel,'sha256':digest(b)})
        package.append((rel,b,b))
    expected={**PROFILES,'builtUtc':d['builtUtc'],'binaries':[{'path':row['path'],'sha256':row['sha256']} for row in d['binaries']],'voiceConfigs':d['voiceConfigs']}
    old=read(root,rr.ACTIVATION,4*1024*1024)
    # Match canonical activation semantic shape. Exact current bytes are
    # retained if it already describes the same candidate.
    new=old if old_doc==expected else (json.dumps(expected,indent=2,ensure_ascii=False)+'\n').encode()
    package.append((rr.ACTIVATION,old,new))
    resources,reviews=resource_bundle(root,drafts,ids)
    need(not {p.casefold() for p,_,_ in resources}&{p.casefold() for p,_,_ in package},'Resource draft overlaps fixed installation target')
    package.extend(resources)
    need(sum(len(a)+len(b) for _,a,b in package)<=MAX_BYTES,'Release rehearsal exceeds byte budget')
    controls={rel:digest(read(root,rel,16*1024*1024)) for rel in CONTROL}
    need(controls[rr.pc.MANIFEST]==digest(manifest_raw) and controls[rr.ACTIVATION]==digest(old),'Release control files changed during preparation')
    identity={'drafts':ids,'draft_manifests':{r['id']:r['manifest_sha256'] for r in reviews},'controls':controls,'source_fingerprint_recorded':d['sourceFingerprint'].upper(),
              'files':[{'path':p,'before':digest(a),'after':digest(b),'bytes_before':len(a),'bytes_after':len(b)} for p,a,b in package]}
    return {'plan_sha256':rr.fingerprint(identity),'identity':identity,'programs':records,'configs':configs,'resources':reviews,
            'program_count':len(records),'resource_file_count':len(resources),'package_file_count':len(package),
            'bytes':sum(len(b) for _,_,b in package),'built_utc':d['builtUtc'],'install_ready':False,
            'blockers':['Current-source AuditOnly and matching Run build required','Paused gameplay checkpoint and native acceptance remain unresolved','Coordinated live installation is locked; source/CoreJson and SQL migrations are separate approval gates'],
            'steps':[{'name':a,'detail':b} for a,b in STEPS],'note':'Recorded artifact parity only, not current-source or native gameplay acceptance.'},package
def plan(data,root=ROOT,drafts=None):
    need(isinstance(data,dict) and set(data)=={'drafts'},'Invalid release plan request')
    result,_=prepare(root,validate_ids(data['drafts']),drafts)
    return result
def shadow_write(base,rel,b):
    target=pm.check_chain(base,rel,must_exist=False)
    target.parent.mkdir(parents=True,exist_ok=True)
    pm.atomic_bytes(target,b)
def rehearsal_bytes(package,folder,writer=shadow_write):
    # Both old and proposed package are staged under the temporary root only.
    need(folder.is_dir() and not any(folder.iterdir()),'Rehearsal folder must be empty')
    baseline=folder/'backup';target=folder/'installation';candidate=folder/'candidate'
    for p in (baseline,target,candidate):p.mkdir()
    for rel,old,new in package:
        shadow_write(baseline,rel,old);shadow_write(target,rel,old);shadow_write(candidate,rel,new)
    def verify(base,index):
        return all(pm.safe(base,p).read_bytes()==x[index] for x in package for p in [x[0]])
    need(verify(baseline,1) and verify(target,1) and verify(candidate,2),'Shadow staging verification failed')
    try:
        for rel,_,new in package:writer(target,rel,new)
        need(verify(target,2),'Shadow installation verification failed')
        _,active=rr.activation(target,rr.ACTIVATION)
        need(all(digest(pm.safe(target,p).read_bytes())==h for p,h in active.items()),'Shadow activation manifest verification failed')
    finally:
        for rel,old,_ in package:shadow_write(target,rel,old)
        need(verify(target,1) and verify(baseline,1),'Shadow rollback verification failed')
    return {'staged':len(package),'installed_verified':len(package),'rollback_verified':len(package),'activation_verified':len(active),'isolated':True}
def rehearse(data,root=ROOT,drafts=None,check=pm.offline,audit=mc.build_audit):
    need(isinstance(data,dict) and set(data)=={'drafts','plan_sha256','confirm'} and data['confirm']=='REHEARSE RELEASE','Explicit rehearsal confirmation required')
    ids=validate_ids(data['drafts'])
    with pm.operation(root):
        pm.verify_offline(root,check)
        p,package=prepare(root,ids,drafts)
        need(data['plan_sha256']==p['plan_sha256'],'Release plan changed; regenerate')
        source=audit(root)
        # AuditOnly is read-only and may report a stale source fingerprint.
        need(source.get('profile_audit_passed') is True,'Canonical source audit failed')
        pm.verify_offline(root,check)
        again,_=prepare(root,ids,drafts)
        need(again['plan_sha256']==p['plan_sha256'],'Release package changed during source audit')
        with tempfile.TemporaryDirectory(prefix='original-release-rehearsal-') as td:
            result=rehearsal_bytes(package,Path(td))
        final,_=prepare(root,ids,drafts)
        need(final['plan_sha256']==p['plan_sha256'],'Active package changed during isolated rehearsal')
        pm.verify_offline(root,check)
        return {**result,'plan_sha256':p['plan_sha256'],'source_audit':source,'install_ready':False,
                'runtime_modified':False,'native_engine_verified':False,'temporary_stage_removed':not Path(td).exists(),
                'note':'Shadow copy/install/rollback only. No compiler, live installer, server launch or SQL mutation invoked.'}
