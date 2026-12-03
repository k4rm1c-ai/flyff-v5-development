"""Repeatable local build/native regression validation; never starts game/SQL services."""
import argparse,datetime,hashlib,json,pathlib,subprocess,sys,time

ROOT=pathlib.Path(__file__).resolve().parents[1]
PROJECTS=['AccountServer','Certifier','DatabaseServer','CoreServer','LoginServer','CacheServer','WorldServer','Neuz','ResourceTool']
RUN_TEXT_EXTENSIONS={'.txt','.h','.inc','.ini','.cfg','.conf','.csv','.prj','.thm','.wld','.rgn','.bgm','.ase','.scc','.lua','.xml','.json','.bat','.cmd','.ps1','.url'}
RUN_BINARY_EXTENSIONS={'.exe','.pdb','.obj','.lib','.ilk','.exp','.dds','.o3d','.ani','.lnd','.wav','.tga','.bmp','.jpg','.jpeg','.png','.mp3','.db','.chr','.sfx','.dyo','.dat'}
RUN_NATIVE_EXTENSIONS={'.dll','.asi','.m3d','.flt','.mix'}
RUN_LOG_NAMES={'cquery-logfile.txt','disconnectlog.txt','error.txt','error.log','log.txt'}

def run_input(p):
    """Include shipped text/config and native dependencies, never build outputs/logs.

    Unknown extensions are checked for text, including legacy ANSI data. Known
    binary artwork is omitted; native DLL/plugin dependencies are always hashed.
    """
    name=p.name.lower(); suffix=p.suffix.lower()
    if suffix=='.log' or name in RUN_LOG_NAMES or name.startswith(('error_','error-','log_','log-')):
        return False
    if suffix in RUN_NATIVE_EXTENSIONS:return True
    if suffix in RUN_BINARY_EXTENSIONS:return False
    if suffix in RUN_TEXT_EXTENSIONS:return True
    with p.open('rb') as f:sample=f.read(8192)
    return sample.startswith((b'\xff\xfe',b'\xfe\xff')) or (b'\0' not in sample and all(c>=32 or c in (9,10,13) for c in sample))

def hashes():
    result={}
    for folder in ['Source','Database','Tests','Tools']:
        for p in sorted((ROOT/folder).rglob('*')):
            if p.is_file() and '__pycache__' not in p.parts:
                result[p.relative_to(ROOT).as_posix()]=hashlib.sha256(p.read_bytes()).hexdigest()
    for p in sorted((ROOT/'Run').rglob('*')):
        if p.is_file() and '__pycache__' not in p.parts and run_input(p):
            result[p.relative_to(ROOT).as_posix()]=hashlib.sha256(p.read_bytes()).hexdigest()
    return result

def tree_hash(h):
    value=''.join(k+'\0'+v+'\n' for k,v in sorted(h.items()))
    return hashlib.sha256(value.encode()).hexdigest()

def run(label,args,timeout,logroot):
    print('Running '+label,flush=True)
    started=time.monotonic()
    try:
        p=subprocess.run([sys.executable]+args,cwd=ROOT,capture_output=True,timeout=timeout)
        r={'name':label,'command':[sys.executable]+args,'working_directory':str(ROOT),'exit_code':p.returncode,'stdout':p.stdout.decode(errors='replace'),'stderr':p.stderr.decode(errors='replace')}
    except subprocess.TimeoutExpired as e:
        r={'name':label,'command':[sys.executable]+args,'working_directory':str(ROOT),'exit_code':124,'timeout_seconds':timeout,'stdout':(e.stdout or b'').decode(errors='replace'),'stderr':(e.stderr or b'').decode(errors='replace')}
    r['elapsed_seconds']=round(time.monotonic()-started,3)
    (logroot/(label+'.json')).write_text(json.dumps(r,indent=2))
    print(label+': exit '+str(r['exit_code']),flush=True)
    return {'name':label,'exit_code':r['exit_code'],'log':str(logroot/(label+'.json'))}

def main():
    p=argparse.ArgumentParser();p.add_argument('--configuration',choices=['Release','Debug'],default='Release');p.add_argument('--timeout-per-project',type=int,default=600);p.add_argument('--skip-build',action='store_true');a=p.parse_args()
    logs=ROOT/'Build/Validation';logs.mkdir(parents=True,exist_ok=True)
    # Generating the fixture is part of the test setup and precedes input hashing.
    setup=run('resource-generator',[str(ROOT/'Tests/generate_resource_regression.py')],60,logs)
    before=hashes();summary={'configuration':a.configuration,'platform':'Win32','host_tool_architecture':'x64','generated_at_utc':datetime.datetime.now(datetime.timezone.utc).isoformat(),'setup':setup,'input_tree_sha256':tree_hash(before),'authoritative_build_validation':not a.skip_build,'input_hash_scope':{'full_trees':['Source','Database','Tests','Tools'],'Run':'Text resources/config/headers/scripts and native DLL/audio plugin dependencies; previous EXEs/debug outputs/logs and binary artwork excluded','run_text_extensions':sorted(RUN_TEXT_EXTENSIONS),'run_native_extensions':sorted(RUN_NATIVE_EXTENSIONS),'run_excluded_binary_extensions':sorted(RUN_BINARY_EXTENSIONS),'run_log_names_excluded':sorted(RUN_LOG_NAMES),'input_counts':{folder:sum(k.startswith(folder+'/') for k in before) for folder in ['Source','Database','Tests','Tools','Run']}},'builds':[],'tests':[]}
    sys.path.insert(0,str(ROOT/'Tests'))
    from run_native_regressions import toolchain
    compiler,environment=toolchain()
    summary['environment']={'compiler':str(compiler),'include_roots':environment['INCLUDE'].split(';'),'library_roots':environment['LIB'].split(';'),'python':sys.executable}
    if not a.skip_build:
        for name in PROJECTS:
            r=run('build-'+name,[str(ROOT/'Tools/build.py'),'--project',name,'--configuration',a.configuration,'--timeout',str(a.timeout_per_project)],a.timeout_per_project+20,logs)
            summary['builds'].append(r)
    else:
        for name in PROJECTS:
            log=ROOT/'Build/Logs'/(name+'-'+a.configuration+'-Build.json')
            data=json.loads(log.read_text()) if log.exists() else {}
            summary['builds'].append({'name':'build-'+name,'exit_code':data.get('exit_code'),'log':str(log),'reused_previous_result':True})
    cases=[('native-network',[str(ROOT/'Tests/run_native_regressions.py')]),('native-network2',[str(ROOT/'Tests/run_native_regressions.py'),'--network','_Network2']),('resource-native',[str(ROOT/'Tests/run_cpp_regression.py'),'ResourceRegression.cpp']),('resource-data',[str(ROOT/'Tests/check_resources.py')])]
    for label,args in cases:summary['tests'].append(run(label,args,90,logs))
    script_cases=[
        ('run_persistence_regressions.py','persistence-native'),
        ('run_player_count_regression.py','player-count-native'),
        ('run_vendor_regressions.py','vendor-native'),
        ('check_resource_followups.py','resource-followups'),
        ('run_feature_compatibility_regression.py','feature-compatibility'),
        ('run_database_regressions.py','database-static-model'),
        ('run_starter_profile_tests.py','starter-profile-native'),
        ('check_starter_seed_values.py','starter-seed-contract'),
        ('run_lifecycle_regressions.py','lifecycle-native'),
        ('run_character_query_regressions.py','character-query-native'),
        ('run_trade_regressions.py','trade-native'),
    ]
    for candidate,label in script_cases:
        script=ROOT/'Tests'/candidate
        summary['tests'].append(run(label,[str(script)],120,logs))
    after=hashes();summary['source_unchanged_during_validation']=before==after;summary['final_tree_sha256']=tree_hash(after)
    if before!=after:summary['changed_during_validation']=sorted(k for k in set(before)|set(after) if before.get(k)!=after.get(k))
    (ROOT/'Build/source-hashes.json').write_text(json.dumps(after,indent=2))
    summary['source_hashes_file']='Build/source-hashes.json'
    summary['success']=setup['exit_code']==0 and before==after and all(x['exit_code']==0 for x in summary['builds']+summary['tests'])
    artifacts={}
    for name in PROJECTS:
        if name=='Neuz':file=ROOT/'Run/Client/Neuz.exe'
        elif name in ['DatabaseServer','WorldServer']:file=ROOT/'Run/Server/Resource'/(name+'.exe')
        elif name=='ResourceTool':file=ROOT/'Run/Tools/ResourceTool/ResourceTool.exe'
        else:file=ROOT/'Run/Server/Program'/name/(name+'.exe')
        if file.exists():artifacts[name]={'path':file.relative_to(ROOT).as_posix(),'size':file.stat().st_size,'sha256':hashlib.sha256(file.read_bytes()).hexdigest(),'build_passed':next((r['exit_code']==0 for r in summary['builds'] if r['name']=='build-'+name),False)}
    summary['artifacts']=artifacts
    summary['artifacts_complete']=set(artifacts)==set(PROJECTS)
    summary['success']=summary['success'] and summary['artifacts_complete']
    summary['completed_at_utc']=datetime.datetime.now(datetime.timezone.utc).isoformat()
    (ROOT/'Build/validation-summary.json').write_text(json.dumps(summary,indent=2))
    print(json.dumps(summary,indent=2));return 0 if summary['success'] else 1

if __name__=='__main__':sys.exit(main())
