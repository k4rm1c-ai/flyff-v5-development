"""Native project management views. No arbitrary shell or SQL commands.
Source search is a text-navigation aid, not a compiler or semantic parser.
Database views expose metadata only, never application table contents.
"""
from __future__ import annotations
import concurrent.futures,hashlib,json,re,os,shutil,subprocess,time
from pathlib import Path
import workspace as ws,promotion as pm
import program_center as pc,database_health as dh,client_center as cc,source_center as sc
from native_ui import sha
ROOT=ws.ROOT
QA='Source/docs/integration/MASTER-QA-REGISTER-2026-12-08.md'
STUDIO_QA='Source/docs/integration/STUDIO-QA-REGISTER-2026-12-08.md'
CHECKPOINT='Build/Checks/consolidated-qa-01-71-repair-20261206/owner-qa-58-71-ui-set-v1.json'
STUDIO_CHECKPOINT='Build/Checks/original-studio-upgrade-20261208/studio-checkpoint.json'
EXT={'.cpp','.c','.h','.hpp','.inl','.rc','.def','.vcxproj','.sql'}
SKIP={'thirdparty','third_party','external','vendor','corejsonvendor','debug','release','build','run','backups','revisionbackups','private','secrets'}
MAX_FILES=6000
MAX_RESULT=120
DECL=re.compile(r'^\s*(?:#\s*define\s+([A-Za-z_]\w*)|(?:class|struct|enum)\s+([A-Za-z_]\w*)|(?:CREATE|ALTER)\s+(?:OR\s+ALTER\s+)?(?:PROC|PROCEDURE)\s+(?:\[?dbo\]?\.)?\[?([A-Za-z_]\w*)\]?|(?:[\w:*&<>~]+\s+){1,5}((?:[A-Za-z_]\w*::)*~?[A-Za-z_]\w*)\s*\()',re.I)
def need(ok,msg):
    if not ok:raise ValueError(msg)
def candidate(rel):
    parts=rel.split('/');ext=Path(rel).suffix.lower()
    return (rel.startswith('Source/Program/') or rel.startswith('Database/PendingMigrations/')) and ext in EXT and not ws.restricted(rel) and not set(x.casefold() for x in parts[:-1])&SKIP
def source_file(catalog,rel):
    need(isinstance(rel,str) and candidate(rel),'Source preview is restricted to project source and migration scripts')
    p,row=catalog.resolve(rel)
    need(not row['protected'] and p.stat().st_size<=ws.MAX_TEXT,'Source file unavailable for inspection')
    return p
def source_search(catalog,q,mode='symbols',owner=''):
    need(isinstance(q,str) and 2<=len(q.strip())<=80 and not any(x in q for x in ('\r','\n','\0')),'Enter a search of 2 to 80 characters')
    need(mode in ('symbols','references','text'),'Unknown search mode')
    q=q.strip()
    if mode=='references':need(re.fullmatch(r'[A-Za-z_]\w{1,79}',q,re.ASCII) is not None,'References require one identifier')
    needle=q.casefold();ref=re.compile(r'\b'+re.escape(q)+r'\b') if mode=='references' else None
    with catalog.lock:
        files=[r['id'] for r in catalog.rows if candidate(r['id']) and not r['protected'] and r['size']<=ws.MAX_TEXT]
    owners=sorted({r.split('/')[2] if r.startswith('Source/Program/') else 'Database migrations' for r in files})
    need(not owner or owner in owners,'Unknown source owner')
    if owner:files=[r for r in files if (r.split('/')[2] if r.startswith('Source/Program/') else 'Database migrations')==owner]
    files=sorted(files,key=str.casefold);need(len(files)<=MAX_FILES,'Source scan exceeds file limit; narrow the owner')
    def scan(rel):
        out=[];count=0
        try:
            p=source_file(catalog,rel);raw=p.read_bytes();digest=sha(raw);lines=ws.decode_text(raw)[0].splitlines()
            for n,line in enumerate(lines,1):
                if len(line)>1200 or needle not in line.casefold():continue
                name=q
                if mode=='symbols':
                    m=DECL.match(line)
                    if not m:continue
                    name=next(x for x in m.groups() if x)
                    if needle not in name.casefold():continue
                elif ref and not ref.search(line):continue
                count+=1
                if len(out)<MAX_RESULT:
                    out.append({'path':rel,'line':n,'name':name,'preview':line.strip()[:200],'owner':rel.split('/')[2] if rel.startswith('Source/Program/') else 'Database migrations','sha256':digest})
            return out,count,False
        except (ValueError,OSError,UnicodeError):return [],0,True
    results=[];total=errors=0
    with concurrent.futures.ThreadPoolExecutor(max_workers=16) as pool:
        for rows,count,error in pool.map(scan,files):
            total+=count;errors+=error
            if len(results)<MAX_RESULT:results.extend(rows[:MAX_RESULT-len(results)])
    return {'query':q,'mode':mode,'owners':owners,'results':results,'matches':total,'scanned_files':len(files),'unreadable_files':errors,'truncated':total>len(results),'note':'Text-based source candidates, including inactive conditional branches; not active-build proof.'}
def source_snippet(catalog,rel,line=1,expected=''):
    p=source_file(catalog,rel);raw=p.read_bytes();digest=sha(raw)
    if expected:need(digest==expected,'Source changed since search; repeat search')
    text,encoding,bom=ws.decode_text(raw);lines=text.splitlines()
    line=int(line);need(1<=line<=max(1,len(lines)),'Line outside source file')
    start=max(1,line-35);end=min(len(lines),line+55)
    return {'path':rel,'sha256':digest,'encoding':encoding,'line':line,'total_lines':len(lines),'lines':[{'number':i,'text':lines[i-1]} for i in range(start,end+1)],'editable_as_draft':True}
def source_overview(catalog):
    with catalog.lock:
        rows=[r for r in catalog.rows if candidate(r['id']) and not r['protected']]
    counts={}
    for r in rows:
        owner=r['id'].split('/')[2] if r['id'].startswith('Source/Program/') else 'Database migrations'
        counts[owner]=counts.get(owner,0)+1
    return {'source_files':len(rows),'owners':[{'name':k,'files':v} for k,v in sorted(counts.items())],
            'documentation':sc.index()['documents'],'note':'Read-only search and source snippets. Full file review drafts use Project explorer.'}
def studio_qa_register(root=ROOT):
    raw=pm.safe(root,STUDIO_QA).read_bytes()
    rows=[];group=''
    for line in raw.decode('utf-8-sig').splitlines():
        if line.startswith('## '):group=line[3:]
        if not re.match(r'^\|\s*STQA-\d{3}\s*\|',line):continue
        c=[x.strip() for x in line.strip('|').split('|')]
        need(len(c)==4 and c[2] in ('Verified','Pending','Delegated'),'Invalid Studio QA row')
        rows.append({'id':c[0],'test':c[1],'status':c[2],'evidence':c[3],'group':group})
    need(rows and len({r['id'] for r in rows})==len(rows),'Invalid Studio QA identities')
    return {'source':STUDIO_QA,'sha256':sha(raw),'total':len(rows),'verified':sum(r['status']=='Verified' for r in rows),
            'pending':sum(r['status']=='Pending' for r in rows),'delegated':sum(r['status']=='Delegated' for r in rows),'rows':rows}
def qa_register(root=ROOT):
    raw=pm.safe(root,QA).read_bytes();text=raw.decode('utf-8-sig');group='';rows=[]
    for line in text.splitlines():
        if line.startswith('## '):group=line[3:]
        if not re.match(r'^\|\s*QA-\d{3}\s*\|',line):continue
        cells=[x.strip() for x in line.strip('|').split('|')]
        need(len(cells)==3,'Unexpected QA register columns')
        rows.append({'id':cells[0],'test':cells[1],'evidence':cells[2],'group':group,'deferred':cells[2].casefold().startswith('deferred')})
    need(rows and len({x['id'] for x in rows})==len(rows),'Invalid QA register identity')
    # Preserve the authored statuses. No invented passes or completion.
    g=json.loads(pm.safe(root,CHECKPOINT).read_bytes())
    s=json.loads(pm.safe(root,STUDIO_CHECKPOINT).read_bytes())
    return {'source':QA,'sha256':sha(raw),'total':len(rows),'deferred':sum(x['deferred'] for x in rows),'rows':rows,
            'game_checkpoint':g['status'],'game_checkpoint_files':len(g['files']),
            'studio_checkpoint':s['status'],'studio_validation':s.get('validation',{}),'studio_qa':studio_qa_register(root),
            'note':'Historical evidence and current acceptance are separate. These register rows are not marked passed by Studio.'}
def build_overview(root=ROOT):
    d=pc.snapshot(root)
    with pc._lock:running=pc._job.get('state')=='running'
    # Do not present stale manifest parity as current source parity.
    return {**d,'build_running':running,'current_source_verified':False,'build_only':True,'install_supported':False}
def build_audit(root=ROOT,runner=subprocess.run):
    need(root.resolve()==ROOT.resolve(),'Canonical build audit only')
    need(not pm.build_running(),'A build is already running')
    need(pm.offline(),'Close the game and compilers before the read-only audit')
    script=pm.safe(root,pc.SCRIPT)
    manifest=pm.safe(root,pc.MANIFEST);before=manifest.read_bytes()
    result=runner(['powershell.exe','-NoProfile','-NonInteractive','-File',str(script),'-AuditOnly'],cwd=root,capture_output=True,text=True,encoding='utf-8',errors='replace',timeout=180,creationflags=getattr(subprocess,'CREATE_NO_WINDOW',0))
    need(result.returncode==0,'Canonical source/profile audit failed: '+result.stderr[-400:])
    match=re.search(r'Source fingerprint:\s*([A-Fa-f0-9]{64})',result.stdout)
    need(match is not None,'Canonical audit did not provide a source fingerprint')
    need(manifest.read_bytes()==before,'Build manifest changed during audit; retry')
    recorded=json.loads(before.decode('utf-8-sig')).get('sourceFingerprint')
    return {'profile_audit_passed':True,'current_source_fingerprint':match[1].upper(),'recorded_source_fingerprint':recorded,'source_matches_build':match[1].upper()==recorded,'runtime_modified':False,'note':'Read-only canonical AuditOnly result; no build, install or gameplay test performed.'}
def db_name(name):
    need(name in dh.DATABASES,'Database is not in the Original allowlist');return name
def sqlcmd():
    return shutil.which('sqlcmd') or os.path.join(os.environ.get('ProgramFiles',r'C:\Program Files'),r'Microsoft SQL Server\Client SDK\ODBC\170\Tools\Binn\SQLCMD.EXE')
def meta_query(name,query,runner=subprocess.run,dsn=dh.local_dsn):
    db_name(name);server=dsn()
    need(re.fullmatch(r'(?i)(?:lpc:)?(?:localhost|\.|127\.0\.0\.1)\\[A-Za-z0-9_]+',server) is not None,'Only the local SQL instance is allowed')
    # Callers below provide only fixed metadata statements and validated
    # integer object IDs. No arbitrary browser SQL or row browsing.
    sql="SET NOCOUNT ON; SET LOCK_TIMEOUT 3000; SELECT 'IDENTITY', DB_NAME();\n"+query
    try:
        result=runner([sqlcmd(),'-S',server,'-d',name,'-E','-b','-W','-h','-1','-s','|','-l','3','-t','10','-Q',sql],capture_output=True,text=True,timeout=20,check=True,creationflags=getattr(subprocess,'CREATE_NO_WINDOW',0))
    except (OSError,subprocess.SubprocessError) as e:raise ValueError('Local read-only SQL metadata query unavailable') from e
    need(len(result.stdout)<=1_000_000,'SQL metadata response exceeds limit')
    rows=[[x.strip() for x in l.split('|')] for l in result.stdout.splitlines() if l.strip()]
    need(rows and rows[0]==['IDENTITY',name],'SQL database identity mismatch')
    return rows[1:]
OBJECT_QUERY="""SELECT 'OBJECT',CONVERT(varchar(12),o.object_id),s.name,o.name,o.type,
COALESCE(CONVERT(varchar(24),p.estimated_rows),'')
FROM sys.objects o JOIN sys.schemas s ON s.schema_id=o.schema_id
LEFT JOIN (SELECT object_id,SUM(rows) estimated_rows FROM sys.partitions WHERE index_id IN (0,1) GROUP BY object_id) p ON p.object_id=o.object_id
WHERE o.is_ms_shipped=0 AND o.type IN ('U','V','P','FN','IF','TF')
ORDER BY s.name,o.name;"""
def database_objects(name,runner=subprocess.run,dsn=dh.local_dsn):
    rows=meta_query(name,OBJECT_QUERY,runner,dsn);out=[]
    for x in rows:
        need(len(x)==6 and x[0]=='OBJECT' and x[4] in ('U','V','P','FN','IF','TF'),'Unexpected SQL metadata row')
        out.append({'id':int(x[1]),'schema':x[2],'name':x[3],'kind':x[4],'estimated_rows':int(x[5]) if x[5] and x[4]=='U' else None})
    return {'database':name,'objects':out,'read_only':True,'note':'Table row estimates come from partition metadata, not application row contents.'}
def database_object(name,object_id,runner=subprocess.run,dsn=dh.local_dsn):
    db_name(name)
    need(type(object_id) is int and 1<=object_id<=2147483647,'Invalid SQL object ID')
    # Require identity to resolve to an allowed non-system object before reading metadata.
    objects=database_objects(name,runner,dsn)['objects'];o=next((x for x in objects if x['id']==object_id),None)
    need(o is not None,'Unknown or system SQL object')
    if o['kind'] in ('U','V','IF','TF'):
        query="""SELECT 'COLUMN',CONVERT(varchar(12),c.column_id),c.name,t.name,CONVERT(varchar(12),c.max_length),
CONVERT(varchar(12),c.precision),CONVERT(varchar(12),c.scale),CONVERT(varchar(1),c.is_nullable),
CONVERT(varchar(1),c.is_identity),CONVERT(varchar(1),c.is_computed)
FROM sys.columns c JOIN sys.types t ON c.user_type_id=t.user_type_id
JOIN sys.objects o ON o.object_id=c.object_id
WHERE o.is_ms_shipped=0 AND o.object_id="""+str(object_id)+" ORDER BY c.column_id;"
        rows=meta_query(name,query,runner,dsn);fields=[]
        for x in rows:
            need(len(x)==10 and x[0]=='COLUMN','Unexpected SQL column metadata')
            fields.append({'position':int(x[1]),'name':x[2],'type':x[3],'length_bytes':int(x[4]),'precision':int(x[5]),'scale':int(x[6]),'nullable':x[7]=='1','identity':x[8]=='1','computed':x[9]=='1'})
    else:
        query="""SELECT 'PARAM',CONVERT(varchar(12),p.parameter_id),COALESCE(NULLIF(p.name,''),'(return)'),t.name,
CONVERT(varchar(12),p.max_length),CONVERT(varchar(12),p.precision),CONVERT(varchar(12),p.scale),CONVERT(varchar(1),p.is_output)
FROM sys.parameters p JOIN sys.types t ON p.user_type_id=t.user_type_id JOIN sys.objects o ON p.object_id=o.object_id
WHERE o.is_ms_shipped=0 AND o.object_id="""+str(object_id)+" ORDER BY p.parameter_id;"
        rows=meta_query(name,query,runner,dsn);fields=[]
        for x in rows:
            need(len(x)==8 and x[0]=='PARAM','Unexpected SQL parameter metadata')
            fields.append({'position':int(x[1]),'name':x[2],'type':x[3],'length_bytes':int(x[4]),'precision':int(x[5]),'scale':int(x[6]),'output':x[7]=='1'})
    return {'database':name,'object':o,'fields':fields,'read_only':True}
def migration_inventory(root=ROOT):
    base=pm.check_chain(root,'Database/PendingMigrations',directory=True)
    out=[]
    for p in sorted(base.glob('*.sql')):
        rel=p.relative_to(root).as_posix()
        if ws.restricted(rel) or p.is_symlink() or ws.is_reparse(p):continue
        b=pm.safe(root,rel).read_bytes()
        if len(b)>ws.MAX_TEXT:continue
        out.append({'path':rel,'name':p.name,'bytes':len(b),'sha256':sha(b),'execution_status':'Not established from file inventory'})
    return {'migrations':out,'note':'File presence does not prove a migration has been applied. No execution or SQL mutation is offered.'}
