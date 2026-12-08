'''Seven-format transaction replay tests. All writable fixtures are isolated.'''
from pathlib import Path
import concurrent.futures,tempfile,json,hashlib,shutil,sys,unittest.mock
HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE.parent))
import workspace as ws,promotion as pm,native_world as nw,native_model as nm,native_motion_fx as mf,native_placement as np
from native_ui import sha
ROOT=ws.ROOT
CASES={
    'spawn':('Client/World/WdMadrigal/WdMadrigal.rgn',nw.world_draft,lambda b:[{'id':nw.Regions(b).rows[0]['id'],'fields':{'count':nw.Regions(b).rows[0]['count']+1}}]),
    'terrain':('Client/World/DuDaDk/DuDaDk00-00.lnd',nw.terrain_draft,lambda b:[{'x':1,'z':1,'height':101}]),
    'placement':('Client/World/WdMadrigal/WdMadrigal.dyo',np.draft,lambda b:[{'id':0,'fields':{'x':np.parse(b)[0]['x']+4}}]),
    'motion':('Client/Model/Item_RidRidAnipiyoco01_stand.ani',mf.draft,lambda b:{'speed':.625}),
    'effect':('Client/SFX/cure.sfx',mf.draft,lambda b:[{'part':0,'key':0,'fields':{'alpha':128}}]),
    'model':('Client/Model/Item_RidRidAnipiyoco01.o3d',nm.draft,lambda b:{'scroll':[.125,.25]})
}
def copy(root,rel):
    src=ROOT/rel;dest=root/rel;dest.parent.mkdir(parents=True,exist_ok=True);shutil.copyfile(src,dest)
    return dest
def fixture(root,name):
    rel,writer,change=CASES[name];p=copy(root,rel);raw=p.read_bytes()
    other='Server/Resource/'+rel[len('Client/'):]
    if (ROOT/other).is_file():copy(root,other)
    if name in ('spawn','placement'):copy(root,str(Path(rel).with_suffix('.wld')).replace('\\','/'))
    c=ws.Catalog(root);c.byid[rel]=c._row(rel,p.stat())
    drafts=root/'drafts';m=writer(c,{'id':rel,'sha256':sha(raw),'changes':change(raw)},drafts=drafts)
    return drafts,m,raw
def reject(f):
    try:f()
    except (ValueError,OSError,KeyError,TypeError):return
    raise AssertionError('Unexpected accepted operation')
def request(m,root,drafts):
    review=pm.preview({'id':m['id']},root,drafts)
    assert review['validated'] and not review['native_engine_verified'] and review['change_count']>0 and all(x['before']!=x['after'] for x in review['changes'])
    return {'id':m['id'],'confirm':'APPLY RESOURCE','review_sha256':review['review_sha256']}
def roundtrip(name):
    with tempfile.TemporaryDirectory() as td:
        root=Path(td);drafts,m,raw=fixture(root,name);q=request(m,root,drafts)
        original={x['path']:(root/x['path']).read_bytes() for x in m['files']}
        r=pm.apply_transaction(q,root,drafts,lambda:True)
        assert r['state']=='applied' and r['kind']==m['kind']
        for row in m['files']:
            rel=row['path'];assert sha((root/rel).read_bytes())==row['after']
            assert (root/rel).read_bytes()==(drafts/m['id']/'files'/rel).read_bytes()
        result=pm.undo_transaction({'id':r['id'],'confirm':'UNDO RESOURCE'},root,lambda:True)
        assert result['state']=='undone'
        assert all((root/rel).read_bytes()==b for rel,b in original.items())
def old_draft_review_only():
    with tempfile.TemporaryDirectory() as td:
        root=Path(td);d,m,_=fixture(root,'effect');p=d/m['id']/'manifest.json'
        del m['validation']['replay_v1'];p.write_text(json.dumps(m),encoding='utf-8')
        reject(lambda:pm.preview({'id':m['id']},root,d))
def replay_tampering():
    with tempfile.TemporaryDirectory() as td:
        root=Path(td);d,m,raw=fixture(root,'terrain');p=d/m['id']/'manifest.json'
        # A matching malicious manifest hash is insufficient: replay
        # must reproduce every byte, including opaque terrain payload.
        for row in m['files']:
            q=d/m['id']/'files'/row['path'];b=bytearray(q.read_bytes());b[-1]^=1;q.write_bytes(b);row['after']=sha(b)
        p.write_text(json.dumps(m),encoding='utf-8')
        reject(lambda:pm.preview({'id':m['id']},root,d))
        assert all((root/x['path']).read_bytes()==raw for x in m['files'])
def stale_source():
    with tempfile.TemporaryDirectory() as td:
        root=Path(td);d,m,_=fixture(root,'placement');q=request(m,root,d)
        p=root/m['files'][0]['path'];p.write_bytes(p.read_bytes()+b'X')
        reject(lambda:pm.apply_transaction(q,root,d,lambda:True))
def exact_review_required():
    with tempfile.TemporaryDirectory() as td:
        root=Path(td);d,m,_=fixture(root,'model');q=request(m,root,d)
        reject(lambda:pm.apply_transaction({'id':m['id'],'confirm':'APPLY RESOURCE'},root,d,lambda:True))
        reject(lambda:pm.apply_transaction({**q,'review_sha256':'0'*64},root,d,lambda:True))
        reject(lambda:pm.apply_transaction({**q,'confirm':'APPLY UI'},root,d,lambda:True))
        assert not pm.histories(root)
def changed_target_set():
    with tempfile.TemporaryDirectory() as td:
        root=Path(td);d,m,raw=fixture(root,'motion');q=request(m,root,d)
        rel=m['files'][0]['path'];extra='Source/resource/'+rel[len('Client/'):]
        p=root/extra;p.parent.mkdir(parents=True);p.write_bytes(raw)
        reject(lambda:pm.apply_transaction(q,root,d,lambda:True))
def offline_and_journal():
    with tempfile.TemporaryDirectory() as td:
        root=Path(td);d,m,raw=fixture(root,'spawn');q=request(m,root,d)
        reject(lambda:pm.apply_transaction(q,root,d,lambda:False))
        p=root/'Server/Resource/PendingSaves';p.mkdir(parents=True);(p/'fixture').write_bytes(b'x')
        reject(lambda:pm.apply_transaction(q,root,d,lambda:True))
        assert all((root/x['path']).read_bytes()==raw for x in m['files'])
def target_scope():
    with tempfile.TemporaryDirectory() as td:
        root=Path(td);d,m,_=fixture(root,'effect')
        p=d/m['id']/'manifest.json';m['files'][0]['path']='Client/Neuz.exe';p.write_text(json.dumps(m),encoding='utf-8')
        reject(lambda:pm.preview({'id':m['id']},root,d))
        for rel in ('../outside','C:/Windows/system.ini','Client/Model/x.o3d:bad','Client/Model/../x.o3d','Client/Model/x.o3d.'):
            reject(lambda:pm.relative(rel))
def ordered_undo():
    with tempfile.TemporaryDirectory() as td:
        root=Path(td);d,a,_=fixture(root,'effect');q=request(a,root,d);first=pm.apply_transaction(q,root,d,lambda:True)
        d,b,_=fixture(root,'model');second=pm.apply_transaction(request(b,root,d),root,d,lambda:True)
        reject(lambda:pm.undo_transaction({'id':first['id'],'confirm':'UNDO RESOURCE'},root,lambda:True))
        assert pm.undo_transaction({'id':second['id'],'confirm':'UNDO RESOURCE'},root,lambda:True)['state']=='undone'
        assert pm.undo_transaction({'id':first['id'],'confirm':'UNDO RESOURCE'},root,lambda:True)['state']=='undone'
def incomplete_and_lock():
    with tempfile.TemporaryDirectory() as td:
        root=Path(td);d,m,_=fixture(root,'effect');q=request(m,root,d);gate=pm.state_dir(root)/'active.lock';gate.mkdir(parents=True)
        reject(lambda:pm.apply_transaction(q,root,d,lambda:True))
        gate.rmdir();f=pm.state_dir(root)/'0123456789abcdef';f.mkdir();(f/'transaction.json').write_text('{"id":"0123456789abcdef","state":"prepared"}',encoding='utf-8')
        reject(lambda:pm.apply_transaction(q,root,d,lambda:True))
def stale_undo():
    with tempfile.TemporaryDirectory() as td:
        root=Path(td);d,m,_=fixture(root,'terrain');r=pm.apply_transaction(request(m,root,d),root,d,lambda:True)
        p=root/m['files'][0]['path'];p.write_bytes(p.read_bytes()+b'x')
        reject(lambda:pm.undo_transaction({'id':r['id'],'confirm':'UNDO RESOURCE'},root,lambda:True))
def interrupted_second_write():
    # Patch a single exact target write in isolation. Automatic restoration
    # must preserve both paired copies and the transaction history.
    with tempfile.TemporaryDirectory() as td:
        root=Path(td);d,m,raw=fixture(root,'terrain');q=request(m,root,d)
        target=root/m['files'][1]['path'];original=pm.atomic_bytes;injected=False
        def fail(path,b):
            nonlocal injected
            if path==target and not injected and b!=raw:injected=True;raise OSError('fixture disk write failure')
            return original(path,b)
        with unittest.mock.patch.object(pm,'atomic_bytes',fail):reject(lambda:pm.apply_transaction(q,root,d,lambda:True))
        assert injected and all((root/x['path']).read_bytes()==raw for x in m['files'])
        assert pm.histories(root)[0]['state']=='rolled_back'
checks=[*(lambda name=n:roundtrip(name) for n in CASES),old_draft_review_only,replay_tampering,stale_source,exact_review_required,changed_target_set,offline_and_journal,target_scope,ordered_undo,incomplete_and_lock,stale_undo]
names=[*CASES,*[x.__name__ for x in checks[len(CASES):]]]
if __name__=='__main__':
    def run(x):
        n,f=x
        try:f();return n,True,''
        except Exception as e:return n,False,repr(e)
    with concurrent.futures.ThreadPoolExecutor(max_workers=16) as pool:results=list(pool.map(run,zip(names,checks)))
    results.append(run(('interrupted_second_write',interrupted_second_write)))
    for n,ok,e in results:print('PASS' if ok else 'FAIL',n,e,flush=True)
    assert all(x[1] for x in results),results
    print(f'{len(results)}/{len(results)} deployment tests passed. No game resources changed.',flush=True)
