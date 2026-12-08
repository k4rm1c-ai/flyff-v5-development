'''Read-only management integration and isolated safety tests.'''
from pathlib import Path
import sys,tempfile,subprocess,concurrent.futures,unittest.mock,json,types
HERE=Path(__file__).resolve().parent;sys.path.insert(0,str(HERE.parent))
import management_center as m,workspace as ws,promotion as pm,program_center as pc
from native_ui import sha
ROOT=ws.ROOT
def reject(fn):
    try:fn()
    except (ValueError,OSError,KeyError,TypeError):return
    raise AssertionError('Unexpected accepted request')
def fixture(root):
    c=ws.Catalog(root)
    files={'Source/Program/_Common/Fixture.cpp':b'int MyFixture(int x) {\r\n return x+1;\r\n}\r\nvoid Test(){ MyFixture(1); }\r\n',
           'Database/PendingMigrations/fixture.sql':b'CREATE PROCEDURE dbo.MyFixture AS SELECT 1;\n',
           'Source/Program/_Common/credential.h':b'int MyFixture=1;\n',
           'Source/Program/ThirdParty/fixture.h':b'int MyFixture=1;\n'}
    for rel,b in files.items():
        p=root/rel;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(b);row=c._row(rel,p.stat());c.rows.append(row);c.byid[rel]=row
    return c
def source_lookup():
    with tempfile.TemporaryDirectory() as td:
        c=fixture(Path(td));r=m.source_search(c,'MyFixture','symbols')
        assert r['scanned_files']==2 and r['matches']==2
        assert {x['path'] for x in r['results']}=={'Source/Program/_Common/Fixture.cpp','Database/PendingMigrations/fixture.sql'}
        r=m.source_search(c,'MyFixture','references','_Common');assert r['matches']==2
        x=r['results'][0];p=m.source_snippet(c,x['path'],x['line'],x['sha256'])
        assert p['lines'][0]['text'].startswith('int MyFixture') and p['sha256']==x['sha256']
        reject(lambda:m.source_snippet(c,x['path'],x['line'],'0'*64))
def source_guards():
    with tempfile.TemporaryDirectory() as td:
        c=fixture(Path(td))
        for rel in ('../outside.cpp','Source/Program/_Common/credential.h','Source/Program/ThirdParty/fixture.h','Client/Neuz.exe'):
            reject(lambda:m.source_snippet(c,rel))
        reject(lambda:m.source_search(c,'MyFixture()','references'))
        reject(lambda:m.source_search(c,'x','text'))
        reject(lambda:m.source_search(c,'MyFixture','text','Unknown'))
        reject(lambda:m.source_snippet(c,'Source/Program/_Common/Fixture.cpp',999))
def qa():
    q=m.qa_register()
    assert q['total']==116 and q['deferred']==2 and len({x['id'] for x in q['rows']})==116
    assert {x['id'] for x in q['rows'] if x['deferred']}=={'QA-028','QA-102'}
    assert q['game_checkpoint_files']==398
    s=q['studio_qa']
    assert s['total']==54 and s['verified']+s['pending']+s['delegated']==s['total']
    assert len({x['id'] for x in s['rows']})==54
    assert all(x['id'].startswith('STQA-') for x in s['rows'])
    assert not set(x['id'] for x in s['rows'])&set(x['id'] for x in q['rows'])
def builds():
    j=m.build_overview()
    assert len(j['programs'])==10 and all(x['manifest_match'] for x in j['programs']) and not j['current_source_verified'] and not j['install_supported']
    # A valid Run-only build is allowed to differ from the installed rollback
    # baseline. Verify the installed package against its own activation record.
    import release_review as rr
    assert rr.verify_activation_files(ROOT,rr.ACTIVATION)['verified']
def migration():
    x=m.migration_inventory()
    assert len(x['migrations'])==27
    assert all(r['execution_status']=='Not established from file inventory' and sha((ROOT/r['path']).read_bytes())==r['sha256'] for r in x['migrations'])
def sql_contract():
    calls=[]
    def runner(args,**kw):
        calls.append((args,kw))
        q=args[-1];assert not any(x in q.upper().split() for x in ('INSERT','UPDATE','DELETE','DROP','ALTER','CREATE','EXEC','MERGE'))
        assert '-E' in args and '-P' not in args and kw['check']
        if "FROM sys.columns" in q:
            out='IDENTITY|CHARACTER_01_DBF\nCOLUMN|1|test_id|int|4|10|0|0|1|0\n'
        elif "FROM sys.parameters" in q:
            out='IDENTITY|CHARACTER_01_DBF\nPARAM|1|@value|bigint|8|19|0|1\n'
        else:
            out='IDENTITY|CHARACTER_01_DBF\nOBJECT|10|dbo|fixture|U|7\nOBJECT|20|dbo|fixture_proc|P|\n'
        return types.SimpleNamespace(stdout=out)
    dsn=lambda:r'lpc:localhost\CIFRAPORTDEV'
    a=m.database_objects('CHARACTER_01_DBF',runner,dsn);assert len(a['objects'])==2 and a['objects'][0]['estimated_rows']==7
    a=m.database_object('CHARACTER_01_DBF',10,runner,dsn);assert a['fields'][0]['identity'] and not a['fields'][0]['nullable']
    a=m.database_object('CHARACTER_01_DBF',20,runner,dsn);assert a['fields'][0]['output']
    reject(lambda:m.database_objects('master',runner,dsn))
    reject(lambda:m.database_objects('CHARACTER_01_DBF',runner,lambda:r'otherhost\DEV'))
    reject(lambda:m.database_object('CHARACTER_01_DBF','10; DROP TABLE fixture',runner,dsn))
    reject(lambda:m.database_object('CHARACTER_01_DBF',999,runner,dsn))
def sql_identity():
    def runner(*args,**kw):return types.SimpleNamespace(stdout='IDENTITY|master\n')
    reject(lambda:m.database_objects('CHARACTER_01_DBF',runner,lambda:r'lpc:localhost\CIFRAPORTDEV'))
def live_schema():
    def read(name):
        j=m.database_objects(name);assert j['read_only'] and j['objects']
        o=next(x for x in j['objects'] if x['kind']=='U')
        d=m.database_object(name,o['id']);assert d['read_only'] and d['fields']
        return name,len(j['objects'])
    with concurrent.futures.ThreadPoolExecutor(max_workers=4) as pool:rows=list(pool.map(read,m.dh.DATABASES))
    assert len(rows)==4
def active_build_guard():
    # Test the job lifetime guard sequentially, outside other isolated
    # deployment suites; no real compiler or build is invoked.
    with tempfile.TemporaryDirectory() as td:
        root=Path(td)
        with pc._lock:
            original=dict(pc._job);pc._job['state']='running'
        try:
            assert pm.build_running()
            reject(lambda:execute_operation(root))
            assert not (pm.state_dir(root)/'active.lock').exists()
        finally:
            with pc._lock:pc._job.clear();pc._job.update(original)
        assert not pm.build_running()
        execute_operation(root)
def execute_operation(root):
    with pm.operation(root):pass
checks=[source_lookup,source_guards,qa,builds,migration,sql_contract,sql_identity,live_schema]
if __name__=='__main__':
    def run(f):
        try:f();return f.__name__,True,''
        except Exception as e:return f.__name__,False,repr(e)
    with concurrent.futures.ThreadPoolExecutor(max_workers=16) as pool:rows=list(pool.map(run,checks))
    rows.append(run(active_build_guard))
    for n,ok,e in rows:print('PASS' if ok else 'FAIL',n,e,flush=True)
    assert all(x[1] for x in rows),rows
    print(f'{len(rows)}/{len(rows)} management checks passed. No active game or database data modified.',flush=True)
