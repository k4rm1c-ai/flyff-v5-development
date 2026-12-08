"""Small control-center adapters for existing native tools.

No arbitrary shell, SQL, filesystem targets, or automatic installation.
All mutations require a separately confirmed owner action.
"""
from __future__ import annotations
import datetime,json,os,re,subprocess,uuid
from pathlib import Path
import workspace as ws,promotion as pm,management_center as mc,release_review as rr,coordinated_release as cr,control_center as cc
from native_ui import sha

ROOT=ws.ROOT
INSTALL=rr.pc.SCRIPT
RESTORE='scripts/inventory88/Restore-FinalOriginalBuildInstall.ps1'
DB_BACKUP='scripts/inventory88/Backup-OriginalCharacterBeforeCutover.ps1'
DISPLAY='Client/neuz.ini'
LOGS=('error.log','error.txt','CoreJsonStartup.log','DisconnectLog.txt','CatcherPick080.log')
DISPLAY_VALUES={'resolution':('800 600','1024 768','1280 1024'),'fullscreen':('0','1'),'WindowAlpha':('128','255'),'Interface':('0','1')}
def need(ok,msg):
    if not ok:raise ValueError(msg)
def canonical(root):
    need(Path(root).resolve()==ROOT.resolve(),'Canonical Original profile required')
def shape(d,keys):
    need(isinstance(d,dict) and set(d)==set(keys),'Invalid action request')
def digest(root,rel):return sha(pm.safe(root,rel).read_bytes())
def ps_runner(args,timeout):
    try:return subprocess.run(['powershell.exe','-NoProfile','-NonInteractive',*args],cwd=ROOT,capture_output=True,text=True,encoding='utf-8',errors='replace',timeout=timeout,creationflags=getattr(subprocess,'CREATE_NO_WINDOW',0))
    except subprocess.SubprocessError as e:raise ValueError('Native tool did not complete; review its local status') from e
def native_tool(name):
    pf=Path(os.environ.get('ProgramFiles',r'C:\Program Files'))
    px=Path(os.environ.get('ProgramFiles(x86)',r'C:\Program Files (x86)'))
    local=Path(os.environ.get('LOCALAPPDATA',str(Path.home()/'AppData/Local')))
    if name=='editor':
        paths=[base/'Microsoft Visual Studio'/year/edition/'Common7/IDE/devenv.exe' for base in (pf,px) for year in ('2026','18','2022','2019') for edition in ('Community','Professional','Enterprise')]
        paths += [local/'Programs/Microsoft VS Code/Code.exe',pf/'Microsoft VS Code/Code.exe',Path(os.environ.get('SystemRoot',r'C:\Windows'))/'System32/notepad.exe']
    elif name=='ssms':
        paths=[base/f'Microsoft SQL Server Management Studio {v}'/suffix for base in (pf,px) for v in ('22','21','20','19','18') for suffix in ('Release/Common7/IDE/Ssms.exe','Common7/IDE/Ssms.exe')]
    else:raise ValueError('Unknown external tool')
    return next((p for p in paths if p.is_file()),None)
def tools():
    e=native_tool('editor');s=native_tool('ssms')
    return {'editor':e.name if e else None,'visual_studio':bool(e and e.name.casefold()=='devenv.exe'),'ssms':bool(s),
            'note':'Use installed tools; Studio does not install third-party software.'}
def launch(args,cwd):
    subprocess.Popen([str(x) for x in args],cwd=cwd,creationflags=getattr(subprocess,'CREATE_NEW_PROCESS_GROUP',0))
def open_tool(catalog,d,launcher=launch):
    shape(d,('action','id','sha256','line'))
    root=catalog.root;canonical(root);a=d['action'];rel=d['id']
    need(type(d['line']) is int and 1<=d['line']<=1_000_000,'Invalid source line')
    if a=='ssms':
        need(rel=='' and d['sha256']=='','Unexpected tool arguments')
        exe=native_tool('ssms');need(exe is not None,'SSMS is not installed on this machine')
        launcher([exe],root);return {'requested':True,'tool':'SSMS'}
    if a=='solution':
        need(rel=='' and d['sha256']=='','Unexpected tool arguments')
        exe=native_tool('editor');need(exe is not None and exe.name.casefold()=='devenv.exe','Full Visual Studio IDE is not installed; use Build manager')
        target=pm.safe(root,'Source/Program/Neurospace.sln');args=[exe,target]
    elif a=='source':
        target=mc.source_file(catalog,rel);need(d['sha256']==sha(target.read_bytes()),'Source changed; reopen')
        exe=native_tool('editor');need(exe is not None,'No supported local editor found')
        args=[exe,target]
        if exe.name.casefold()=='code.exe':args=[exe,'--goto',str(target)+':'+str(d['line'])]
        elif exe.name.casefold()=='devenv.exe':args=[exe,'/Edit',target]
    elif a=='project-text':
        target,row=catalog.resolve(rel)
        need(ws.editable(row) and not ws.restricted(rel) and target.stat().st_size<=16*1024*1024,'Protected, non-text or oversized file; use specialized tools')
        raw=target.read_bytes();ws.decode_text(raw);need(d['sha256']==sha(raw),'Project file changed; reopen')
        exe=native_tool('editor');need(exe is not None,'No supported local editor found')
        args=[exe,'/Edit',target] if exe.name.casefold()=='devenv.exe' else [exe,target]
    elif a=='log':
        need(rel in LOGS and d['sha256']=='','Unknown diagnostic log')
        target=pm.safe(root,'Client/'+rel);exe=Path(os.environ.get('SystemRoot',r'C:\Windows'))/'System32/notepad.exe'
        need(exe.is_file(),'Notepad unavailable');args=[exe,target]
    else:raise ValueError('Unknown external tool action')
    launcher(args,root);return {'requested':True,'tool':exe.name,'note':'Native application launch requested; its window is managed by Windows.'}

def display_values(raw):
    text,enc,bom=ws.decode_text(raw);out={};spans={}
    for key,options in DISPLAY_VALUES.items():
        m=list(re.finditer(r'(?m)^([ \t]*'+re.escape(key)+r'[ \t]+)([0-9]+(?:[ \t]+[0-9]+)?)([ \t]*)(?=\r?$)',text))
        need(len(m)==1,'Missing or duplicate native display setting: '+key)
        value=' '.join(m[0][2].split());need(value in options,'Current setting outside supported native choices: '+key)
        out[key]=value;spans[key]=m[0].span(2)
    return text,enc,bom,out,spans
def display_info(root=ROOT):
    raw=pm.safe(root,DISPLAY).read_bytes();_,_,_,values,_=display_values(raw)
    return {'sha256':sha(raw),'values':values,'choices':DISPLAY_VALUES,'note':'Only native resolution, fullscreen, interface and window transparency fields are exposed. Other configuration bytes are preserved.'}
def display_patch(raw,d):
    shape(d,('sha256','changes'));need(d['sha256']==sha(raw),'Client settings changed; refresh')
    text,enc,bom,old,spans=display_values(raw);changes=d['changes']
    need(isinstance(changes,dict) and changes and set(changes)<=set(DISPLAY_VALUES) and all(v in DISPLAY_VALUES[k] for k,v in changes.items()),'Unsupported display setting')
    edits=[(spans[k],v) for k,v in changes.items() if old[k]!=v];need(edits,'No display setting changes')
    for (a,b),v in sorted(edits,reverse=True):text=text[:a]+v+text[b:]
    new=bom+text.encode(enc,'strict');need(display_values(new)[3]=={**old,**changes},'Display round trip failed')
    return new
def action_folder(root,kind):
    base=pm.check_chain(root,'ResourceStudio/Backups/StudioActions',must_exist=False,directory=True);base.mkdir(parents=True,exist_ok=True)
    folder=base/(kind+'-'+uuid.uuid4().hex[:16]);folder.mkdir();return folder
def save_report(folder,d):pm.atomic_bytes(folder/'report.json',(json.dumps(d,indent=2)+'\n').encode())
def display_apply(d,root=ROOT,check=pm.offline):
    shape(d,('sha256','changes','confirm'));need(d['confirm']=='APPLY DISPLAY SETTINGS','Explicit display confirmation required')
    with pm.operation(root):
        pm.verify_offline(root,check);p=pm.safe(root,DISPLAY);old=p.read_bytes();new=display_patch(old,{k:d[k] for k in ('sha256','changes')})
        folder=action_folder(root,'display');pm.atomic_bytes(folder/'neuz.ini.before',old)
        need((folder/'neuz.ini.before').read_bytes()==old,'Configuration backup verification failed')
        need(p.read_bytes()==old,'Client configuration changed during preparation')
        pm.atomic_bytes(p,new);need(p.read_bytes()==new,'Configuration write verification failed')
        save_report(folder,{'kind':'display','before':sha(old),'after':sha(new),'changes':d['changes']})
        return {'applied':True,'backup':folder.name,'sha256':sha(new),'values':display_values(new)[3]}
def diagnostics(root=ROOT):
    rows=[]
    for name in LOGS:
        p=pm.check_chain(root,'Client/'+name,must_exist=False)
        if p.is_file():rows.append({'name':name,'bytes':p.stat().st_size,'modified':p.stat().st_mtime})
    receipts=[]
    pattern=re.compile(r'CORE_JSON_READY ([a-fA-F0-9]{64}) PID (\d+) LANG (\d+) CP (\d+) ROWS (\d+) (\d+) (\d+) (\d+)\s*')
    for p in sorted((root/'Client').glob('CoreJsonStartup-*.log'),key=lambda p:p.stat().st_mtime,reverse=True)[:12]:
        if p.is_symlink() or ws.is_reparse(p) or p.stat().st_size>4096:continue
        m=pattern.fullmatch(p.read_text(encoding='ascii',errors='replace').strip())
        if m:receipts.append({'file':p.name,'modified':p.stat().st_mtime,'manifest_sha256':m[1],'pid':int(m[2]),'language':int(m[3]),'codepage':int(m[4]),'rows':list(map(int,m.groups()[4:]))})
    return {'logs':rows,'receipts':receipts,'active_manifest':digest(root,'Client/CoreJson/manifest.json'),'note':'Historical startup receipts only, not current login or gameplay acceptance. Raw logs open in local Notepad, not the browser.'}
def launch_client(d,root=ROOT,launcher=launch,status=cc.snapshot):
    shape(d,('confirm',));need(d['confirm']=='LAUNCH ORIGINAL CLIENT','Explicit client launch confirmation required');canonical(root)
    with pm.operation(root):
        state=status(root)
        need(state['all_seven_running'] and state['all_channels_listening'] and not state['neuz_open'],'Verified Original servers and three listeners required; close existing client first')
        need(rr.verify_activation_files(root,rr.ACTIVATION)['verified'],'Installed activation differs')
        exe=pm.safe(root,'Client/Neuz.exe');launcher([exe,'sunkist'],exe.parent)
    return {'requested':True,'note':'Client launch requested; login and world entry are not verified.'}

def backup_list(root=ROOT):
    base=pm.check_chain(root,'Database/Backups',directory=True);rows=[]
    for p in base.rglob('*.bak'):
        if p.is_symlink() or ws.is_reparse(p):continue
        rel=p.relative_to(root).as_posix()
        try:pm.safe(root,rel)
        except (OSError,ValueError):continue
        rows.append({'id':rel,'name':p.name,'bytes':p.stat().st_size,'modified':p.stat().st_mtime})
    return sorted(rows,key=lambda x:x['modified'],reverse=True)[:150]
def backup_path(root,rel):
    need(isinstance(rel,str) and re.fullmatch(r'Database/Backups/(?:[A-Za-z0-9_.-]+/)*[A-Za-z0-9_.-]+\.bak',rel,re.I),'Select a local database backup')
    return pm.safe(root,rel)
def backup_verify(d,root=ROOT,runner=ps_runner):
    shape(d,('id',));canonical(root);p=backup_path(root,d['id']);h=rr.read_hash(root,d['id']).lower()
    # Fixed local instance, parameterized path; only header metadata and VERIFYONLY.
    path=str(p).replace("'","''")
    # Existing SQL backup scripts keep a server-readable copy in the instance's
    # default backup directory. Verify only a byte-identical copy if present.
    script=r"""$ErrorActionPreference='Stop';$c=New-Object Data.SqlClient.SqlConnection('Server=lpc:localhost\CIFRAPORTDEV;Database=master;Integrated Security=SSPI;Connect Timeout=5');try{$c.Open();$q=$c.CreateCommand();$q.CommandTimeout=180;$q.CommandText="SELECT CONVERT(nvarchar(4000),SERVERPROPERTY('InstanceDefaultBackupPath'))";$dir=[string]$q.ExecuteScalar();$original='"""+path+r"""';$want='"""+h.upper()+r"""';$verify=$original;$copy=Join-Path $dir ([IO.Path]::GetFileName($original));if((Test-Path -LiteralPath $copy -PathType Leaf) -and (Get-FileHash -LiteralPath $copy -Algorithm SHA256).Hash -ceq $want){$verify=$copy};$q.CommandText='RESTORE HEADERONLY FROM DISK=@path';[void]$q.Parameters.Add('@path',[Data.SqlDbType]::NVarChar,4000);$q.Parameters['@path'].Value=$verify;$r=$q.ExecuteReader();try{$rows=@();while($r.Read()){$rows+=@{database=[string]$r['DatabaseName'];type=[int]$r['BackupType'];position=[int]$r['Position'];checksums=[bool]$r['HasBackupChecksums'];damaged=[bool]$r['IsDamaged']}}}finally{$r.Close()};if($rows.Count -ne 1 -or $rows[0].type -ne 1 -or $rows[0].position -ne 1 -or $rows[0].damaged -or $rows[0].database -notin @('ACCOUNT_DBF','CHARACTER_01_DBF','LOGGING_01_DBF','RANKING_DBF')){throw 'Backup is not a single undamaged Original full database backup'};$q.CommandText='RESTORE VERIFYONLY FROM DISK=@path WITH FILE=1';if($rows[0].checksums){$q.CommandText+=', CHECKSUM'};[void]$q.ExecuteNonQuery();if((Get-FileHash -LiteralPath $verify -Algorithm SHA256).Hash -cne $want){throw 'Backup changed during verification'};$rows[0]['verified_identical_sql_copy']=($verify -ne $original);$rows[0]|ConvertTo-Json -Compress}finally{$c.Dispose()}"""
    result=runner(['-Command',script],240)
    need(result.returncode==0,'SQL backup verification failed or SQL service cannot read the selected file')
    row=json.loads(result.stdout);need(row['database'] in ('ACCOUNT_DBF','CHARACTER_01_DBF','LOGGING_01_DBF','RANKING_DBF') and row['type']==1 and row['position']==1 and not row['damaged'],'Unexpected backup header')
    need(rr.read_hash(root,d['id']).lower()==h,'Backup changed during verification')
    return {'id':d['id'],'sha256':h,'verified':True,'header':row,'restore_executed':False,'note':'SQL VERIFYONLY is not a test restore. Restore using the existing DBA tools after database, schema and rollback review.'}
def database_backup(d,root=ROOT,runner=ps_runner,check=pm.offline):
    shape(d,('confirm',));need(d['confirm']=='BACK UP ORIGINAL CHARACTER DB','Explicit database backup confirmation required');canonical(root)
    with pm.operation(root):
        pm.verify_offline(root,check)
        script=pm.safe(root,DB_BACKUP)
        result=runner(['-Command',"& '"+str(script).replace("'","''")+"' -Label studio_manual | ConvertTo-Json -Compress"],600)
        need(result.returncode==0,'Canonical SQL backup failed; inspect the local backup tool')
        row=json.loads(result.stdout);p=Path(row['PreservedPath']).resolve();need(p.is_relative_to(root/'Database/Backups'),'Unexpected backup location')
        rel=p.relative_to(root).as_posix();p=backup_path(root,rel);h=rr.read_hash(root,rel).lower()
        need(h.upper()==row['SHA256'].upper() and p.stat().st_size==row['Bytes'],'Backup fingerprint differs')
        return {'id':rel,'sha256':h,'bytes':p.stat().st_size,'verified':True,'note':'Canonical COPY_ONLY backup, SQL VERIFYONLY and preserved file hash verified.'}
def migration_review(root,rel):
    need(isinstance(rel,str) and re.fullmatch(r'Database/PendingMigrations/[A-Za-z0-9_]+\.sql',rel),'Select an authored migration')
    row=next((x for x in mc.migration_inventory(root)['migrations'] if x['path']==rel),None);need(row is not None,'Unknown migration')
    text,enc,_=ws.decode_text(pm.safe(root,rel).read_bytes());need(digest(root,rel)==row['sha256'],'Migration changed; refresh')
    return {**row,'encoding':enc,'lines':len(text.splitlines()),'preview':text[:24000],'truncated':len(text)>24000,
            'note':'Review-only. Apply only a separately approved migration through the existing database tools. File presence does not establish installation status.'}

def program_plan(d,root=ROOT,audit=rr.preflight,check=pm.offline):
    shape(d,('action','backup'));a=d['action'];canonical(root)
    need(a in ('install','rollback'),'Unknown binary operation')
    pm.verify_offline(root,check)
    need(not pm.build_running(),'Build in progress')
    pre=audit(root);need(all(x['passed'] for x in pre['checks']),'Native release preflight is not satisfied')
    need(all(rr.read_hash(root,rel)==h for rel,h in pre['manifest_fingerprints'].items()),'Preflight fingerprints changed')
    need(rr.verify_activation_files(root,rr.ACTIVATION)['verified'],'Current activation baseline does not match')
    if a=='install':
        need(d['backup']=='','Unexpected backup selection')
        p,package=cr.prepare(root,[],None)
        old_doc,_=rr.activation(root,rr.ACTIVATION)
        target=json.loads(package[-1][2].decode('utf-8-sig'))
        need(any(r['changes'] for r in p['programs']),'Installed binaries already match the Run candidate')
        inputs={'candidate':p['plan_sha256']}
        script=INSTALL
    else:
        name=d['backup'];need(isinstance(name,str) and rr.BACKUP_NAME.fullmatch(name),'Select a verified retained binary backup')
        b=rr.verify_backup(name,root);need(b['verified'],'Retained backup is incomplete or has mismatched hashes')
        base=pm.check_chain(root,rr.BACKUPS+'/'+name,directory=True)
        target,_=rr.activation(base,'inventory88-activation.json')
        package=[(p,pm.safe(root,p).read_bytes(),pm.safe(base,p).read_bytes()) for p in (*rr.BINARIES,*rr.VOICE)]
        package.append((rr.ACTIVATION,pm.safe(root,rr.ACTIVATION).read_bytes(),pm.safe(base,'inventory88-activation.json').read_bytes()))
        need(any(a!=b for _,a,b in package),'Selected backup is already installed')
        inputs={'backup':name};script=RESTORE
    identity={'action':a,'backup':d['backup'],'inputs':inputs,'script':script,'script_sha256':digest(root,script),
              'control_fingerprints':pre['manifest_fingerprints'],
              'files':[{'path':p,'before':sha(old),'after':sha(new),'bytes':len(new)} for p,old,new in package]}
    return {'plan_sha256':rr.fingerprint(identity),'identity':identity,'action':a,'files':identity['files'],
            'source_audit':pre['source_audit'],'confirm':'INSTALL BETA BINARIES' if a=='install' else 'ROLL BACK BETA BINARIES',
            'note':'Only the ten binaries, three voice configuration files and activation record are in scope. No resource draft, CoreJson change, SQL migration/restore or game launch. Native gameplay acceptance is separate.'},package,target
def program_preview(d,root=ROOT):
    with pm.operation(root):return program_plan(d,root)[0]
def program_execute(d,root=ROOT,runner=ps_runner,audit=rr.preflight,check=pm.offline):
    shape(d,('action','backup','plan_sha256','confirm'));canonical(root)
    with pm.operation(root):
        p,package,target=program_plan({k:d[k] for k in ('action','backup')},root,audit,check)
        need(d['plan_sha256']==p['plan_sha256'] and d['confirm']==p['confirm'],'Plan or explicit confirmation differs; preview again')
        folder=action_folder(root,'program');files=p['identity']['files']
        for i,(rel,old,new) in enumerate(package):
            pm.atomic_bytes(folder/(str(i)+'.before'),old)
            need(sha((folder/(str(i)+'.before')).read_bytes())==files[i]['before'],'Binary rollback backup failed')
        report={'kind':'program','state':'prepared','plan':p,'runtime_modified':False}
        save_report(folder,report)
        def original():return all(pm.safe(root,rel).read_bytes()==old for rel,old,new in package)
        try:
            pm.verify_offline(root,check);need(original(),'Installed baseline changed')
            cmd=['-File',str(pm.safe(root,p['identity']['script']))]
            if d['action']=='install':cmd+=['-Install']
            else:cmd+=['-BackupDir',str(pm.check_chain(root,rr.BACKUPS+'/'+d['backup'],directory=True))]
            result=runner(cmd,600);need(result.returncode==0,'Canonical binary operation failed')
            pm.verify_offline(root,check)
            actual,_=rr.activation(root,rr.ACTIVATION)
            need(actual==target and rr.verify_activation_files(root,rr.ACTIVATION)['verified'],'Installed activation verification failed')
            need(all(pm.safe(root,rel).read_bytes()==new for rel,old,new in package[:-1]),'Installed binary/configuration verification failed')
            post=audit(root);need(all(x['passed'] for x in post['checks']),'Post-operation launcher preflight failed')
            report.update(state='verified',runtime_modified=True,activation_verified=13,native_gameplay_verified=False)
        except Exception as e:
            report.update(state='incomplete',runtime_modified=None,error=str(e)[:240])
            # Only restore from our exact saved baseline after the stopped-process
            # gate. Unknown third-party changes are not overwritten.
            try:
                pm.verify_offline(root,check)
                for rel,old,new in package[:-1]:
                    q=pm.safe(root,rel);need(q.read_bytes() in (old,new),'Unexpected active binary bytes; manual recovery required')
                q=pm.safe(root,rr.ACTIVATION);current=q.read_bytes()
                if current!=package[-1][1]:
                    doc,_=rr.activation(root,rr.ACTIVATION);need(doc==target,'Unexpected activation; manual recovery required')
                for i,(rel,old,new) in enumerate(package):
                    b=(folder/(str(i)+'.before')).read_bytes();need(sha(b)==files[i]['before'],'Rollback backup changed')
                    pm.atomic_bytes(pm.safe(root,rel),b)
                need(original(),'Rollback verification failed');report.update(state='rolled_back',runtime_modified=False)
            finally:save_report(folder,report)
            raise ValueError('Binary operation failed; recorded state: '+report['state']+'; review '+folder.name) from e
        save_report(folder,report)
        return {'verified':True,'operation':d['action'],'backup':folder.name,'activation_verified':13,
                'native_gameplay_verified':False,'note':'Binary action completed; no SQL or gameplay acceptance performed.'}
