"""Create an unregistered native SFX package from an empty native header.

No active resource, source registry or numeric object ID is assigned.
The actual candidate SFX directory is client-only; server/source registry
mirrors are checked for reserved names and pinned for later registration.
"""
from __future__ import annotations
import io,json,re,struct,time,uuid,zipfile
from pathlib import Path
import workspace as ws,promotion as pm,native_sfx_composition as comp
import native_motion_fx as fx,native_sfx_playback as playback
from native_ui import sha

KIND='Native new effect package'
FORMATS=('legacy','SFX0.1','SFX0.2','SFX0.3')
PREFIXES=('Client','Server/Resource','Source/resource')
REGISTRIES=tuple(f'{p}/{n}' for p in PREFIXES for n in ('mdlDyna.inc','mdlObj.inc','defineObj.h'))
CHECKLIST=[
    'Review the target use: dynamic effect, world-object effect, skill effect or a direct native filename reference.',
    'For a registered dynamic effect, allocate a unique XI_ numeric ID and review the native mdlDyna.inc sfx group and defineObj.h mirrors. The suggested symbol is not a registered ID.',
    'Review world-object registration separately if using mdlObj.inc; do not assume a dynamic XI_ ID is a world object ID.',
    'Review dependency paths and resource packaging, then test the actual client loader, timing, particle limits, blending, geometry and lifetime.',
    'Approve a new-file deployment and rollback plan. Do not overwrite an existing SFX or install this ZIP directly into the active game.'
]
def need(ok,msg):
    if not ok:raise ValueError(msg)

def empty_header(fmt):
    need(fmt in FORMATS,'Unsupported native SFX format')
    return (b'' if fmt=='legacy' else fmt.encode('ascii')+b'  ')+struct.pack('<i',0)

def identity(root,name,fmt):
    need(isinstance(name,str) and re.fullmatch(r'sfx_[A-Za-z][A-Za-z0-9_]{1,39}',name,re.ASCII),'Use a unique sfx_ name (ASCII letters, digits and underscores; no extension)')
    empty=empty_header(fmt)
    rel='Client/SFX/'+name+'.sfx'
    need(not ws.restricted(rel),'Protected native effect name')
    for prefix in PREFIXES:
        folder=pm.check_chain(root,prefix+'/SFX',must_exist=False)
        if folder.exists():
            need(folder.is_dir(),'Invalid native effect directory')
            need(not any(p.name.casefold()==(name+'.sfx').casefold() for p in folder.iterdir()),'Effect file already exists: '+prefix+'/SFX/'+name+'.sfx')
        need(not pm.check_chain(root,prefix+'/SFX/'+name+'.sfx',must_exist=False).exists(),'Effect target already exists')
    symbol='XI_'+name[4:].upper()
    deps={}
    for relpath in REGISTRIES:
        p=pm.safe(root,relpath)
        need(0<p.stat().st_size<=4*1024*1024,'Native registration file exceeds review limit')
        raw=p.read_bytes();text,_,_=ws.decode_text(raw);deps[relpath]=sha(raw)
        # Conservatively reserve commented registration names too. No
        # registry parser/insertion is guessed for a new unregistered asset.
        if relpath.endswith('.inc'):
            rows=re.findall(r'"([^"\r\n]+)"\s+\S+\s+MODELTYPE_SFX\b',text,re.I)
            need(name.casefold() not in {n.casefold().removesuffix('.sfx') for n in rows},'Effect name already registered or reserved: '+relpath)
        need(re.search(r'\b'+re.escape(symbol)+r'\b',text,re.I) is None,'Proposed XI_ symbol already reserved: '+relpath)
    return {'name':name,'format':fmt,'id':rel,'sha256':sha(empty),'symbol_proposal':symbol,
            'registry_dependencies':deps,'parts':[],'registered':False,'numeric_id_assigned':False}

def inspect(root,data):
    need(isinstance(data,dict) and set(data)=={'name','format'},'Invalid new effect identity')
    return identity(root,data['name'],data['format'])

def plan(data,root=ws.ROOT):
    need(isinstance(data,dict) and set(data)=={'name','format','operations'},'Invalid new effect request')
    info=identity(root,data['name'],data['format'])
    ops=data['operations']
    need(isinstance(ops,list) and 1<=len(ops)<=64 and all(isinstance(o,dict) and o.get('operation') in ('create_billboard','create_native_part','merge') for o in ops),'New effects require fresh parts or selected compatible donor parts')
    raw,composition=comp.compose(root,info['id'],empty_header(info['format']),ops)
    parsed=fx.sfx(raw)
    need(parsed['part_count']>0 and parsed['format']==info['format'],'Empty or incompatible new effect')
    rows=[{'path':info['id'],'before':None,'after':sha(raw),'bytes':len(raw),'creation':True}]
    pins={**info['registry_dependencies'],**composition['dependencies']}
    stamp=sha(json.dumps({'request':data,'files':rows,'dependencies':pins},sort_keys=True,separators=(',',':'),allow_nan=False).encode('utf-8'))
    parts=[{'index':p['index'],'kind':p['kind'],'name':p['name'],'texture':p['texture'],'keys':len(p['keys'])} for p in parsed['parts']]
    meta={**composition,'name':info['name'],'id':info['id'],'symbol_proposal':info['symbol_proposal'],
          'registry_dependencies':info['registry_dependencies'],'all_dependencies':pins,'files':rows,'parts':parts,
          'max_frame':max((k['frame'] for p in parsed['parts'] for k in p['keys']),default=0),
          'source_sha256':info['sha256'],'preview_sha256':sha(raw),'plan_sha256':stamp,
          'registered':False,'numeric_id_assigned':False,'creation_only':True,'deployment_supported':False,
          'registration_checklist':CHECKLIST,'runtime_modified':False,
          'note':'New client SFX file only. Existing dependencies remain in place; no registry edits, numeric ID, native rendering acceptance or active installation.'}
    return [(info['id'],raw)],rows,meta

def preview(data,root=ws.ROOT):
    return plan(data,root)[2]

def prepare(catalog,data):
    files,_,meta=plan(data,catalog.root)
    raw=files[0][1]
    d=playback.prepare_bytes(catalog,files[0][0],empty_header(data['format']),raw,'new-effect')
    # Recheck source donors, target absence and all pinned assets after
    # the bounded texture and mesh snapshot preparation.
    _,_,check=plan(data,catalog.root)
    need(check['plan_sha256']==meta['plan_sha256'],'New effect dependencies changed during playback preparation')
    return {**d,'plan_sha256':meta['plan_sha256']}

def draft(data,root=ws.ROOT,*,drafts=None):
    need(isinstance(data,dict) and set(data)=={'request','plan_sha256'},'Invalid new effect draft')
    files,rows,meta=plan(data['request'],root)
    need(data['plan_sha256']==meta['plan_sha256'],'New effect plan changed; preview again')
    base=Path(drafts or ws.DRAFTS);base.mkdir(parents=True,exist_ok=True)
    need(not base.is_symlink() and not ws.is_reparse(base),'Linked draft root')
    uid=uuid.uuid4().hex[:16];folder=base/uid;folder.mkdir(exist_ok=False)
    doc={'id':uid,'kind':KIND,'created':time.strftime('%Y-%m-%dT%H:%M:%SZ',time.gmtime()),
         'files':rows,'runtime_modified':False,'status':'New file only - registration review required',
         'validation':{**meta,'request':data['request']}}
    for rel,raw in files:
        p=pm.check_chain(folder,'files/'+rel,must_exist=False);p.parent.mkdir(parents=True,exist_ok=True);pm.atomic_bytes(p,raw)
    _,again,check=plan(data['request'],root)
    need(again==rows and check['plan_sha256']==meta['plan_sha256'],'Effect plan changed while drafting')
    pm.atomic_bytes(folder/'manifest.json',(json.dumps(doc,indent=2,ensure_ascii=False)+'\n').encode('utf-8'))
    return doc

def verify_review(root,folder,doc):
    need(isinstance(doc,dict) and doc.get('kind')==KIND and doc.get('id')==folder.name,'Unknown new effect package')
    files,rows,meta=plan(doc.get('validation',{}).get('request'),root)
    need(doc.get('files')==rows and doc['validation'].get('plan_sha256')==meta['plan_sha256'],'New effect plan or dependency fingerprint changed')
    for rel,raw in files:need(pm.safe(folder,'files/'+rel).read_bytes()==raw,'New effect package differs from exact native replay')
    return files,meta

def review(root,folder,doc):
    files,meta=verify_review(root,folder,doc)
    rows=[{**r,'before':'Absent (new file)','stale':False,'diff':f'New native SFX: {len(raw)} bytes; {meta["parts_after"]} parts, {meta["keyframes_after"]} keyframes. Registration required.','truncated':False}
          for r,(_,raw) in zip(doc['files'],files)]
    return {**doc,'runtime_modified':False,'files':rows,'validation':{**meta,'request':doc['validation']['request']}}

def archive(uid,root=ws.ROOT,*,drafts=None):
    need(isinstance(uid,str) and re.fullmatch(r'[a-f0-9]{16}',uid),'Unknown new effect package ID')
    folder=pm.check_chain(Path(drafts or ws.DRAFTS),uid,directory=True)
    doc=json.loads(pm.safe(folder,'manifest.json').read_bytes())
    files,meta=verify_review(root,folder,doc)
    doc={**doc,'runtime_modified':False,'validation':{**meta,'request':doc['validation']['request']}}
    out=io.BytesIO()
    with zipfile.ZipFile(out,'w',compression=zipfile.ZIP_DEFLATED,compresslevel=6) as z:
        for rel,raw in files:z.writestr(rel,raw)
        z.writestr('manifest.json',json.dumps(doc,indent=2,ensure_ascii=False)+'\n')
        z.writestr('REGISTRATION-REVIEW.txt','Original Studio - unregistered native SFX review package\n\n'+
                   'Effect: '+meta['name']+'\nFormat: '+meta['format']+'\nProposed symbol: '+meta['symbol_proposal']+
                   '\nNo numeric ID assigned. Dependencies are referenced, not redistributed.\n\n'+
                   '\n'.join(f'{i+1}. {s}' for i,s in enumerate(CHECKLIST))+'\n')
    return out.getvalue(),meta['name']
