'''Release review and recovery tests. All recovery writes use temporary fixtures.'''
from pathlib import Path
import sys,json,tempfile,concurrent.futures,unittest.mock,shutil
HERE=Path(__file__).resolve().parent;sys.path.insert(0,str(HERE.parent))
import release_review as rr,promotion as pm,workspace as ws,corejson_candidates as cj
import test_resource_deployment as fixtures
from native_ui import sha
ROOT=ws.ROOT
def reject(fn):
    try:fn()
    except (ValueError,OSError,KeyError,TypeError):return
    raise AssertionError('Unexpected accepted request')
def staged(root,kind='terrain',state='prepared'):
    d,m,raw=fixtures.fixture(root,kind)
    p=fixtures.request(m,root,d)
    txn=pm.apply_transaction(p,root,d,lambda:True)
    folder=pm.state_dir(root)/txn['id']
    txn['state']=state;pm.record(folder,txn)
    # Simulate a partial write by replacing just one counterpart.
    rel=txn['files'][0]['path'];(root/rel).write_bytes((folder/'0.before').read_bytes())
    return txn,folder
def recover_apply():
    with tempfile.TemporaryDirectory() as td:
        root=Path(td);t,f=staged(root)
        p=rr.recovery_preview({'id':t['id']},root)
        assert p['restored_state']=='rolled_back' and {x['current_version'] for x in p['files']}=={'Before','After'}
        r=rr.recover({'id':t['id'],'review_sha256':p['review_sha256'],'confirm':'RECOVER RESOURCE'},root,lambda:True)
        assert r['verified'] and r['state']=='rolled_back'
        assert all((root/x['path']).read_bytes()==(f/f'{i}.before').read_bytes() for i,x in enumerate(t['files']))
        assert pm.histories(root)[0]['state']=='rolled_back'
def recover_undo():
    with tempfile.TemporaryDirectory() as td:
        root=Path(td);t,f=staged(root,'placement','undo_prepared')
        p=rr.recovery_preview({'id':t['id']},root);assert p['restored_state']=='applied'
        d=rr.recover({'id':t['id'],'review_sha256':p['review_sha256'],'confirm':'RECOVER RESOURCE'},root,lambda:True)
        assert d['state']=='applied' and all((root/x['path']).read_bytes()==(f/f'{i}.after').read_bytes() for i,x in enumerate(t['files']))
def recovery_guards():
    with tempfile.TemporaryDirectory() as td:
        root=Path(td);t,f=staged(root);p=rr.recovery_preview({'id':t['id']},root);q={'id':t['id'],'review_sha256':p['review_sha256'],'confirm':'RECOVER RESOURCE'}
        reject(lambda:rr.recover({**q,'confirm':'YES'},root,lambda:True))
        reject(lambda:rr.recover({**q,'review_sha256':'0'*64},root,lambda:True))
        reject(lambda:rr.recover(q,root,lambda:False))
        lock=pm.state_dir(root)/'active.lock';lock.mkdir();reject(lambda:rr.recover(q,root,lambda:True));lock.rmdir()
        j=root/'Server/Resource/PendingSaves';j.mkdir(parents=True,exist_ok=True);(j/'fixture').write_bytes(b'x')
        reject(lambda:rr.recover(q,root,lambda:True))
        assert pm.histories(root)[0]['state']=='prepared'
def stale_preview():
    with tempfile.TemporaryDirectory() as td:
        root=Path(td);t,f=staged(root);p=rr.recovery_preview({'id':t['id']},root)
        (root/t['files'][0]['path']).write_bytes((f/'0.after').read_bytes())
        reject(lambda:rr.recover({'id':t['id'],'review_sha256':p['review_sha256'],'confirm':'RECOVER RESOURCE'},root,lambda:True))
        assert pm.histories(root)[0]['state']=='prepared'
def corrupted_backup_and_active():
    with tempfile.TemporaryDirectory() as td:
        root=Path(td);t,f=staged(root);a=f/'0.before';old=a.read_bytes();a.write_bytes(old+b'x')
        reject(lambda:rr.recovery_preview({'id':t['id']},root));a.write_bytes(old)
        p=root/t['files'][0]['path'];p.write_bytes(b'unexpected')
        reject(lambda:rr.recovery_preview({'id':t['id']},root))
def forged_backup_replay():
    with tempfile.TemporaryDirectory() as td:
        root=Path(td);t,f=staged(root);b=bytearray((f/'0.after').read_bytes());b[-1]^=1;b=bytes(b)
        for i,row in enumerate(t['files']):
            (f/f'{i}.after').write_bytes(b);row['after']=sha(b)
            if i:(root/row['path']).write_bytes(b)
        pm.record(f,t)
        reject(lambda:rr.recovery_preview({'id':t['id']},root))
def malformed_transaction():
    with tempfile.TemporaryDirectory() as td:
        root=Path(td);t,f=staged(root);t['files'][0]['path']='Client/Neuz.exe';pm.record(f,t)
        reject(lambda:rr.recovery_preview({'id':t['id']},root))
        reject(lambda:rr.recovery_preview({'id':'../outside'},root))
def multiple_pending():
    with tempfile.TemporaryDirectory() as td:
        root=Path(td);t,f=staged(root);x=pm.state_dir(root)/('0'*16);x.mkdir()
        (x/'transaction.json').write_text(json.dumps({'id':x.name,'state':'prepared'}),encoding='utf-8')
        reject(lambda:rr.recovery_preview({'id':t['id']},root))
def recovery_retry():
    with tempfile.TemporaryDirectory() as td:
        root=Path(td);t,f=staged(root);p=rr.recovery_preview({'id':t['id']},root);q={'id':t['id'],'review_sha256':p['review_sha256'],'confirm':'RECOVER RESOURCE'}
        actual=pm.atomic_bytes;target=root/t['files'][1]['path']
        def fail(path,b):
            if path==target:raise OSError('fixture failure')
            return actual(path,b)
        with unittest.mock.patch.object(pm,'atomic_bytes',fail):reject(lambda:rr.recover(q,root,lambda:True))
        assert pm.histories(root)[0]['state']=='prepared'
        p=rr.recovery_preview({'id':t['id']},root)
        assert rr.recover({**q,'review_sha256':p['review_sha256']},root,lambda:True)['state']=='rolled_back'
def install_backup():
    j=rr.release_status();assert not j['ready'] and j['activation']['matched']==13 and j['build_matches']==10
    assert not j['corejson_candidate_install_supported']
    if not j['candidates']:assert not any('Saved CoreJson changes' in v for v in j['blockers'])
    b=rr.verify_backup(j['latest_backup']['name']);assert b['verified'] and b['matched']==13 and not b['restore_supported']
    reject(lambda:rr.verify_backup('../outside'))
def backup_scope():
    with tempfile.TemporaryDirectory() as td:
        root=Path(td);name='inventory88-install-20261208-000000';folder=root/rr.BACKUPS/name;folder.mkdir(parents=True)
        rows={}
        for label,paths in [('binaries',rr.BINARIES),('voiceConfigs',rr.VOICE)]:
            rows[label]=[]
            for rel in paths:
                p=folder/rel;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(rel.encode());rows[label].append({'path':rel,'sha256':sha(p.read_bytes()).upper()})
        doc={'layout':'inventory88-fashion31-v3','socketLayout':'socket-v2','voice':'voice-control-v1',**rows}
        f=folder/'inventory88-activation.json';f.write_text(json.dumps(doc),encoding='utf-8')
        assert rr.verify_backup(name,root)['verified']
        (folder/rr.BINARIES[0]).write_bytes(b'changed');assert not rr.verify_backup(name,root)['verified']
        doc['binaries'][0]['path']='../outside';f.write_text(json.dumps(doc),encoding='utf-8')
        reject(lambda:rr.verify_backup(name,root))
def candidate_replay():
    info=cj.inspect('monsters','MI_AIBATT1');f=next(x for x in info['fields'] if x['label']=='dwExpValue')
    data={'table':'monsters','id':info['id'],'sha256':info['sha256'],'changes':{'dwExpValue':f['value']+1}}
    baseline,payload,report=cj.prepare(data)
    with tempfile.TemporaryDirectory() as td:
        root=Path(td)
        for rel,b in baseline.items():
            p=root/rel;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(b)
        m=cj.create(data,root)
        j=rr.candidate_replay(m['id'],root)
        assert j['replayed'] and j['gate_checks']==84 and not j['install_ready'] and j['dependencies']==len(m['dependencies'])
        folder=cj.root_dir(root)/m['id'];p=folder/'files'/m['files'][0]['path'];b=p.read_bytes();p.write_bytes(b+b'x')
        reject(lambda:rr.candidate_replay(m['id'],root));p.write_bytes(b)
        # Change the request only, keeping valid stored candidate bytes.
        meta=folder/'manifest.json';doc=json.loads(meta.read_bytes());doc['request']['changes']['dwExpValue']+=1;meta.write_text(json.dumps(doc),encoding='utf-8')
        reject(lambda:rr.candidate_replay(m['id'],root))
        assert all(sha((root/rel).read_bytes())==sha(b) for rel,b in baseline.items())
checks=[recover_apply,recover_undo,recovery_guards,stale_preview,corrupted_backup_and_active,forged_backup_replay,malformed_transaction,multiple_pending,install_backup,backup_scope]
if __name__=='__main__':
    def run(f):
        try:f();return f.__name__,True,''
        except Exception as e:return f.__name__,False,repr(e)
    with concurrent.futures.ThreadPoolExecutor(max_workers=16) as pool:rows=list(pool.map(run,checks))
    rows.append(run(recovery_retry));rows.append(run(candidate_replay))
    for name,ok,error in rows:print('PASS' if ok else 'FAIL',name,error,flush=True)
    assert all(x[1] for x in rows),rows
    print(f'{len(rows)}/{len(rows)} release and recovery checks passed. Active game files unchanged.',flush=True)
