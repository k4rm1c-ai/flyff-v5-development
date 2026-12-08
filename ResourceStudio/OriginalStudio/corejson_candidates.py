'''Generate a complete, isolated pinned CoreJson candidate.
No live writes, compilation, binary installation, or automatic game restart.
Preserve schema, macros, masks, identities, row order, sentinels and unrelated fields.
'''
from __future__ import annotations
import copy,hashlib,json,re,struct,tempfile,threading,uuid,datetime,os
from pathlib import Path
import workspace as ws,promotion as pm,skill_editor as se
import legacy_resources as codec,resource_schema as schema_codec
import native_json_release_gate as gate
from native_ui import sha
TABLES={'items':'propItem.txt','monsters':'propMover.txt',**se.TABLES}
INDEX={'propMover.txt':0,'propItem.txt':1,'propSkill.txt':2,'propSkillAdd.csv':3}
BRIDGE='Source/Program/_Common/CoreJsonBridge.cpp'
CONTRACT='Source/Program/_Common/CoreJsonVendor/BundleContract.h'
GUARD='Source/Program/_Common/CoreJsonVendor/BundleGuard.h'
SCHEMA='ResourceStudio/CoreJsonCodec/Evidence/LoaderContracts002/positional-schema.json'
MANIFEST='Client/CoreJson/manifest.json'
SERVER_MANIFEST='Server/Resource/CoreJson/manifest.json'
GUIDES={
 'items':{'dwPackMax':('Maximum stack',1,32767),'dwCost':('Base price',0,2147483647),'dwItemLV':('Item level',0,2147483647)},
 'monsters':{'dwLevel':('Level',1,2147483647),'dwExpValue':('Base EXP reward',0,2147483647)},
 'skills':se.GUIDES,'skill-levels':se.GUIDES}
LOCK=threading.Lock()
def need(ok,message):
    if not ok:raise ValueError(message)
def root_dir(root):return root/'ResourceStudio/Drafts/CoreJsonCandidates'
def native_paths(name):return tuple(f'{x}/{name}' for x in ('Client','Server/Resource','Source/resource'))
def runtime_paths(name):return tuple(f'{x}/CoreJson/{name}.runtime.json' for x in ('Client','Server/Resource'))
def author_path(name):return 'ResourceStudio/CoreJsonAuthoring/'+name+'.json'
def raw(root,rel):return pm.safe(root,rel).read_bytes()
def same(root,paths):
    b=raw(root,paths[0]);need(all(raw(root,p)==b for p in paths[1:]),'Canonical counterparts differ: '+paths[0]);return b
def compact(doc):return (json.dumps(doc,ensure_ascii=False,separators=(',',':'),allow_nan=False)+'\n').encode('utf-8')
def one(t,pattern,replacement,flags=0):
    t,n=re.subn(pattern,lambda m:replacement(m) if callable(replacement) else replacement,t,flags=flags)
    need(n==1,'Compiled pin occurrence is missing or ambiguous');return t
def fields(bridge,name):
    p=re.search(r'static const Field Fields'+str(INDEX[name])+r'\[\] = \{(.*?)\n\};',bridge,re.S)
    need(p is not None,'Missing compiled field types')
    return dict(re.findall(r'\{"([^"]+)",(U32|S32|S16|S64|F32)\}',p[1]))
def contract_entry(contract,name):
    p=re.search(r'(\{"'+re.escape(name)+r'","'+re.escape(name)+r'\.runtime\.json",")([a-f0-9]{64})","([a-f0-9]{64})",(\d+),(\d+),Masks(\d+),(?:Edits\d+|nullptr),(\d+)\}',contract)
    need(p is not None,'Missing compiled table contract')
    i=int(p[6]);need(i==INDEX[name],'Wrong compiled table index')
    masks_match=re.search(r'Masks'+str(i)+r'\[\]\s*=\s*\{(.*?)\};',contract,re.S)
    need(masks_match is not None,'Missing compiled edit masks')
    masks=[int(x) for x in re.findall(r'\d+',masks_match[1])]
    ed=re.search(r'Edits'+str(i)+r'\[\]\s*=\s*\{(.*?)\};',contract,re.S)
    edits=re.findall(r'\{"([^"]+)",(true|false)\}',ed[1]) if ed else []
    need(len(masks)==int(p[4]) and len(edits)==int(p[7]) and all(0<=x<(1<<len(edits)) for x in masks),'Compiled edit mask mismatch')
    return {'source':p[2],'immutable':p[3],'rows':int(p[4]),'fields':int(p[5]),'masks':masks,'edits':edits}
def append_canonical(v,out):
    # Same byte encoding as BundleGuard.h::appendCanonical.
    if v is None:out.extend(b'n;')
    elif type(v) is bool:out.extend(b'b1;' if v else b'b0;')
    elif type(v) is int:out.extend(b'i'+str(v).encode('ascii')+b';')
    elif type(v) is float:out.extend(b'f'+struct.pack('<d',v))
    elif type(v) is str:
        b=v.encode('utf-8');out.extend(b's'+str(len(b)).encode('ascii')+b':'+b)
    elif isinstance(v,list):
        out.extend(b'a'+str(len(v)).encode('ascii')+b':')
        for x in v:append_canonical(x,out)
    elif isinstance(v,dict):
        out.extend(b'o'+str(len(v)).encode('ascii')+b':')
        for k in sorted(v):append_canonical(k,out);append_canonical(v[k],out)
    else:raise ValueError('Unsupported canonical value')
def immutable(rows,c):
    need(len(rows)==c['rows'],'Runtime row count changed')
    h=hashlib.sha256();h.update(b'a'+str(len(rows)).encode('ascii')+b':')
    for i,r in enumerate(rows):
        p=r['properties'];need(len(p)==c['fields'],'Runtime property count changed')
        tmp=dict(r);tmp['properties']=dict(p)
        for bit,(name,positive) in enumerate(c['edits']):
            if c['masks'][i]&(1<<bit):
                v=p[name];need(type(v) is int and 0<=v<=2147483647 and (positive!='true' or v>0),'Existing editable value violates compiled guard')
                tmp['properties'][name]=0
        b=bytearray();append_canonical(tmp,b);h.update(b)
    return h.hexdigest()
def limits(kind):
    return {'U32':(0,4294967295),'S32':(-2147483648,2147483647),'S16':(-32768,32767),'S64':(-9223372036854775808,9223372036854775807)}.get(kind)
def load_table(table,root):
    need(table in TABLES,'Unknown resource table')
    name=TABLES[table];b=same(root,native_paths(name));doc=se.parsed(name,b)
    schema=json.loads(raw(root,SCHEMA));fs=schema['tables'][name]['fields']
    need(len(fs)==len(doc['columns']),'Schema column width drift')
    need(all((f['index'],f['key'],f['legacy_label'])==(c['index'],c['key'],c['label']) for f,c in zip(fs,doc['columns'])),'Schema position drift')
    kinds=fields(raw(root,BRIDGE).decode('utf-8'),name)
    return name,b,doc,fs,kinds
def list_rows(table,q='',page=1,root=ws.ROOT):
    name,b,doc,fs,kinds=load_table(table,root)
    q=str(q).casefold()[:120];page=max(1,min(10000,int(page)));cols=se.columns(doc)
    rows=[{'id':r['id'],'name':se.name_of(r,cols),'line':r['line']} for r in se.entries(doc)]
    rows=[r for r in rows if q in (r['id']+' '+r['name']).casefold()]
    return {'table':name,'sha256':sha(b),'total':len(rows),'page':page,'rows':rows[(page-1)*50:page*50]}
def editable_fields(table,doc,fs,kinds,row):
    cols=se.columns(doc);out=[]
    for f in fs:
        i=f['index'];label=f['legacy_label'];destination=f['destination'];token=codec.token(row['cells'][i]);g=GUIDES[table].get(label);bound=limits(kinds.get(destination))
        enabled=False;lo=hi=None
        if g and bound and cols.get(label)==i and token['kind']=='integer' and row['id'] not in ('II_DEFAULT','MI_DEFAULT'):
            lo=max(g[1],bound[0]);hi=min(g[2],bound[1]);enabled=lo<=token['value']<=hi
        out.append({'key':f['key'],'label':label,'destination':destination,'raw':row['cells'][i].strip(),'value':token['value'],'kind':token['kind'],'editable':enabled,'guide':g[0] if g else 'Native field (read-only)','min':lo,'max':hi})
    return out
def inspect(table,id,root=ws.ROOT):
    name,b,doc,fs,kinds=load_table(table,root);r=next((r for r in se.entries(doc) if r['id']==id),None)
    need(r is not None,'Unknown record')
    return {'id':id,'name':se.name_of(r,se.columns(doc)),'table':name,'sha256':sha(b),'fields':editable_fields(table,doc,fs,kinds,r)}
def stage_gate(root,baseline,payload):
    # Supply only the exact files needed by the existing gate. All writes
    # are within a temporary directory, never the installed game.
    bridge=baseline[BRIDGE].decode('utf-8')
    headers=re.findall(r'\{"((?:define[^"]*|lang)\.h)","([a-f0-9]{64})"\}',bridge)
    need(len(headers)==13,'Header pin count changed')
    with tempfile.TemporaryDirectory(prefix='corejson-candidate-gate-') as td:
        stage=Path(td)
        for rel,b in {**baseline,**payload}.items():
            if rel.startswith(('Client/','Server/Resource/','Source/Program/')) and (rel in (BRIDGE,CONTRACT) or '/CoreJson/' in rel):
                q=stage/rel;q.parent.mkdir(parents=True,exist_ok=True);q.write_bytes(b)
        for d in ('Client','Server/Resource'):
            for name in ('Masquerade.prj',*(x[0] for x in headers)):
                q=stage/d/name;q.parent.mkdir(parents=True,exist_ok=True);q.write_bytes(baseline.get(d+'/'+name) or raw(root,d+'/'+name))
        report=gate.verify(stage/'Source',stage/'Client',stage/'Server/Resource',stage/'Client/CoreJson')
    need(report['passed'],'Candidate release gate failed: '+str([x['name'] for x in report['checks'] if not x['passed']][:6]))
    return len(report['checks'])
def prepare(data,root=ws.ROOT):
    root=Path(root).resolve();need(isinstance(data,dict) and set(data)=={'table','id','sha256','changes'},'Invalid candidate request')
    table=data['table'];name,old,doc,fs,kinds=load_table(table,root)
    need(sha(old)==data['sha256'],'Native table changed; reload')
    changes=data['changes'];need(isinstance(changes,dict) and 1<=len(changes)<=20,'Choose 1 to 20 numeric edits')
    # Verify the original release pins before generating any new ones.
    original_gate=gate.verify(root/'Source',root/'Client',root/'Server/Resource',root/'Client/CoreJson')
    need(original_gate['passed'],'Existing CoreJson release gate failed; repair baseline first')
    bridge_raw=raw(root,BRIDGE);contract_raw=raw(root,CONTRACT);bridge=bridge_raw.decode('utf-8');contract=contract_raw.decode('ascii')
    manifest_raw=same(root,(MANIFEST,SERVER_MANIFEST));manifest=json.loads(manifest_raw)
    schema_raw=raw(root,SCHEMA);need(sha(schema_raw)==manifest['schema_sha256'],'Schema hash mismatch')
    baseline={BRIDGE:bridge_raw,CONTRACT:contract_raw,MANIFEST:manifest_raw,SERVER_MANIFEST:manifest_raw}
    docs={};runtimes={};entries={}
    for n in INDEX:
        b=same(root,native_paths(n));a=raw(root,author_path(n));d=se.parsed(n,b)
        need(json.loads(a)==d,'Lossless authoring baseline mismatch: '+n)
        rb=same(root,runtime_paths(n));rt=json.loads(rb);c=contract_entry(contract,n)
        need(rt['source_sha256']==sha(b)==c['source'] and rt['authoring_sha256']==sha(a),'Runtime provenance mismatch: '+n)
        need([r['id'] for r in se.entries(d)]==[r['symbol'] for r in rt['rows']],'Runtime identity/order drift: '+n)
        need(immutable(rt['rows'],c)==c['immutable'],'Immutable baseline pin mismatch: '+n)
        docs[n]=d;runtimes[n]=rt;entries[n]=c
        for rel in native_paths(n):baseline[rel]=b
        for rel in runtime_paths(n):baseline[rel]=rb
        baseline[author_path(n)]=a
    definition_paths=tuple(p.relative_to(root).as_posix() for p in sorted((root/'Source/resource').glob('define*.h')))
    definition_bytes={p:raw(root,p) for p in definition_paths}
    definitions=codec.numeric_definitions(root/'Source/resource');codec.validate_bundle(docs,definitions)
    baseline.update(definition_bytes)
    schema=json.loads(schema_raw)
    target=next((x for x in se.entries(docs[name]) if x['id']==data['id']),None);need(target is not None,'Unknown record')
    allowed={f['label']:f for f in editable_fields(table,docs[name],fs,kinds,target) if f['editable']}
    # Copy only the edited document and typed table. Never modify cached baseline.
    edited=copy.deepcopy(docs[name]);row=next(x for x in se.entries(edited) if x['id']==data['id'])
    rt=copy.deepcopy(runtimes[name]);typed=next(x for x in rt['rows'] if x['symbol']==data['id'])
    before=next(x for x in runtimes[name]['rows'] if x['symbol']==data['id'])
    cols=se.columns(edited);report=[]
    for field,v in changes.items():
        f=allowed.get(field)
        need(f is not None and type(v) is int and f['min']<=v<=f['max'],'Unsupported field/value: '+str(field))
        if v==f['value']:continue
        dest=f['destination'];need(type(before['properties'][dest]) is int and before['properties'][dest]==f['value'],'Native and typed baseline disagree: '+field)
        i=cols[field];row['cells'][i]=re.sub(r'[+-]?\d+',str(v),row['cells'][i],count=1)
        if field in row['values']:row['values'][field]=codec.token(row['cells'][i])
        typed['properties'][dest]=v
        report.append({'record':data['id'],'field':field,'destination':dest,'before':f['value'],'after':v})
    need(bool(report),'No changed numeric fields')
    upper='dwAbilityMax' if 'dwAbilityMax' in cols else 'dwAtkAbilityMax'
    if {'dwAbilityMin',upper}&changes.keys():
        lo=codec.token(row['cells'][cols['dwAbilityMin']]);hi=codec.token(row['cells'][cols[upper]])
        need(lo['kind']!='integer' or hi['kind']!='integer' or lo['value']<=hi['value'],'Minimum ability exceeds maximum')
    codec.validate(edited);codec.verify_reimport(edited);native=codec.export(edited);new_doc=codec.parse(name,native)
    # Reparse and compare all cells; only the selected row/fields may differ.
    expected={(data['id'],cols[x['field']]) for x in report};actual=set()
    for a,b in zip(docs[name]['rows'],new_doc['rows']):
        need(a['kind']==b['kind'] and a['line']==b['line'] and a['eol']==b['eol'],'Native row structure changed')
        if a['kind']=='opaque':need(a==b,'Opaque native row changed');continue
        need(a['id']==b['id'] and len(a['cells'])==len(b['cells']),'Native identity/width changed')
        actual.update((a['id'],i) for i,(x,y) in enumerate(zip(a['cells'],b['cells'])) if x!=y)
    need(actual==expected and len(new_doc['rows'])==len(docs[name]['rows']),'Unexpected native cell change')
    author=compact(new_doc);rt['source_sha256']=sha(native);rt['authoring_sha256']=sha(author)
    rb=compact(rt);c=entries[name];new_immutable=immutable(rt['rows'],c)
    # The mask/schema/row count never changes. A new immutable hash for
    # edited unmasked skills is a candidate source-pin update, not a bypass.
    pat=r'(\{"'+re.escape(name)+r'","'+re.escape(name)+r'\.runtime\.json",")[a-f0-9]{64}","[a-f0-9]{64}"'
    contract=one(contract,pat,lambda m:m[1]+sha(native)+'","'+new_immutable+'"')
    meta=manifest['tables'][name];meta.update(bytes=len(rb),sha256=sha(rb))
    # Numeric-to-numeric edits leave schema summary counts unchanged.
    manifest_new=(json.dumps(manifest,indent=2)+'\n').encode('utf-8')
    bridge=one(bridge,r'ManifestPin="[a-f0-9]{64}"','ManifestPin="'+sha(manifest_new)+'"')
    payload={p:native for p in native_paths(name)}
    payload.update({p:rb for p in runtime_paths(name)})
    payload.update({author_path(name):author,MANIFEST:manifest_new,SERVER_MANIFEST:manifest_new,BRIDGE:bridge.encode('utf-8'),CONTRACT:contract.encode('ascii')})
    # Record the exact release dependencies, including the native guard
    # and pinned headers. The candidate is a delta, not a standalone build.
    baseline[SCHEMA]=schema_raw;baseline[GUARD]=raw(root,GUARD)
    for folder in ('Client','Server/Resource'):
        for header in ('Masquerade.prj',*(x[0] for x in re.findall(r'\{"((?:define[^"]*|lang)\.h)","([a-f0-9]{64})"\}',bridge))):
            rel=folder+'/'+header;baseline[rel]=raw(root,rel)
    checks=stage_gate(root,baseline,payload)
    need(all(sha(raw(root,p))==sha(b) for p,b in baseline.items()),'Baseline changed during candidate generation')
    return baseline,payload,{'dependencies':{p:sha(b) for p,b in baseline.items()},'table':name,'changes':report,'candidate_manifest_sha256':sha(manifest_new),'source_sha256':sha(native),'immutable_sha256':new_immutable,'existing_immutable_sha256':c['immutable'],'baseline_gate_checks':len(original_gate['checks']),'candidate_gate_checks':checks,'native_guard_compiled':False,'binary_rebuild_required':True,'native_engine_verified':False,'scope':'Candidate only; never copy these files into a running or existing pinned build.'}
def create(data,root=ws.ROOT,*,destination=None):
    root=Path(root).resolve();base=Path(destination or root_dir(root))
    if not LOCK.acquire(blocking=False):raise ValueError('Another CoreJson candidate is being generated')
    try:
        baseline,payload,report=prepare(data,root)
        uid=uuid.uuid4().hex[:16];dest=base/uid;dest.mkdir(parents=True,exist_ok=False)
        records=[]
        for rel,b in payload.items():
            q=dest/'files'/rel;q.parent.mkdir(parents=True,exist_ok=True);q.write_bytes(b)
            need(sha(q.read_bytes())==sha(b),'Candidate write verification failed')
            records.append({'path':rel,'before':sha(baseline[rel]),'after':sha(b),'bytes':len(b)})
        report.update(id=uid,created=datetime.datetime.now(datetime.timezone.utc).isoformat(),files=records,kind='Pinned CoreJson candidate',runtime_modified=False,request=data)
        (dest/'manifest.json').write_bytes(compact(report))
        return report
    finally:LOCK.release()
def candidates(root=ws.ROOT):
    base=root_dir(root);result=[]
    if not base.is_dir():return result
    for p in base.iterdir():
        if p.is_dir() and re.fullmatch('[a-f0-9]{16}',p.name) and not p.is_symlink() and not ws.is_reparse(p):
            try:
                m=json.loads(pm.safe(p,'manifest.json').read_bytes())
                if m['id']==p.name and m['kind']=='Pinned CoreJson candidate':
                    # Verify the stored delta bytes, the source baseline and
                    # unchanged dependencies. Do not trust a manifest status.
                    name=m['table'];need(name in INDEX,'Unknown candidate table')
                    expected=set(native_paths(name)+runtime_paths(name)+(author_path(name),MANIFEST,SERVER_MANIFEST,BRIDGE,CONTRACT))
                    need(len(m['files'])==len(expected) and {f['path'] for f in m['files']}==expected,'Unexpected candidate file list')
                    bridge=raw(root,BRIDGE).decode('utf-8')
                    allowed=set((BRIDGE,CONTRACT,GUARD,SCHEMA,MANIFEST,SERVER_MANIFEST))
                    for n in INDEX:allowed.update(native_paths(n)+runtime_paths(n)+(author_path(n),))
                    for folder in ('Client','Server/Resource'):
                        allowed.update(folder+'/'+n for n in ('Masquerade.prj',*(x[0] for x in re.findall(r'\{"((?:define[^"]*|lang)\.h)","([a-f0-9]{64})"\}',bridge))))
                    allowed.update(q.relative_to(root).as_posix() for q in (root/'Source/resource').glob('define*.h'))
                    deps=m.get('dependencies',{});need(set(deps)==allowed,'Candidate dependency list incomplete')
                    stale=any(sha(raw(root,rel))!=digest for rel,digest in deps.items())
                    intact=all(sha(raw(p,'files/'+f['path']))==f['after'] and (p/'files'/f['path']).stat().st_size==f['bytes'] and deps[f['path']]==f['before'] for f in m['files'])
                    result.append({**m,'stale':stale,'intact':intact})
            except (OSError,ValueError,KeyError,TypeError):continue
    return sorted(result,key=lambda m:m['created'],reverse=True)[:50]
