"""Collection/Pet catalog and source-only timing draft regression checks."""
import concurrent.futures, tempfile, json
from pathlib import Path
import native_collection as nc, workspace as ws
from native_ui import sha
ROOT=ws.ROOT
def reject(f):
    try:f()
    except (ValueError,KeyError,OSError,TypeError):return
    raise AssertionError('Unexpected accepted edit')
def inventory():
    d=nc.catalog();s=d['summary'];assert s=={'stages':78,'variants':299,'pets':82,'approved_rules':1,'icons_available':82,'max_bonus_cap':15}
    assert [x['stage'] for x in d['families']]==list(range(1,79))
    assert sum(x['stage'] is None for x in d['pets'])==4
def entitlement():
    d=nc.catalog();a=d['families'][0]
    assert a['cage']['symbol']=='II_PET_AIBATT1' and a['mover']['symbol']=='MI_PET_AIBATT'
    assert a['quota']==[50,30,20,25] and a['bonus']==1
    assert all(x['quota'] is None and x['bonus'] is None for x in d['families'][1:])
    assert all(x['rule']=='Encounter pending' for x in d['families'][-2:])
def variants():
    d=nc.catalog();a=d['families'][0]
    assert [x['mover_id'] for x in a['variants']]==[20,21,22,23]
    assert [x['rank_label'] for x in a['variants']]==['Small','Normal','Captain','Giant']
    assert all(x['world_symbol']=='WI_WORLD_MADRIGAL' for x in a['variants'])
    assert sum(len(x['variants']) for x in d['families'])==299
def pet_mapping():
    d=nc.catalog();assert len({p['cage']['id'] for p in d['pets']})==82
    for p in d['pets']:
        assert p['icon'].startswith('Client/Item/') and (ROOT/p['icon']).is_file()
        assert p['cage']['name'] and p['mover']['name']
def parser_guards():
    b=nc.read(ROOT,nc.ROSTER);reject(lambda:nc.parse_roster(b.replace(b'{1,21001,721,1,',b'{2,21001,721,1,',1)))
    reject(lambda:nc.parse_roster(b.replace(b'{20,1,1,1,1}',b'{20,1,5,1,1}',1)))
    p=nc.read(ROOT,nc.PETS);reject(lambda:nc.parse_pets(p.replace(b'case II_PET_AIBATT1:',b'case II_PET_LAWOLF1:',1)))
    assert nc.defines(b'/*\n#define MI_X 5\n*/\n#define MI_X 6\n','MI_')=={'MI_X':6}
    reject(lambda:nc.defines(b'#define MI_X 6\n#define MI_X 7\n','MI_'))
def projection_guard():
    name='propMover.txt'; paths=['Client/CoreJson/'+name+'.runtime.json','Server/Resource/CoreJson/'+name+'.runtime.json',*(d+'/'+name for d in ('Client','Server/Resource','Source/resource'))]
    manifest=json.loads(nc.read(ROOT,'Client/CoreJson/manifest.json'))
    with tempfile.TemporaryDirectory() as td:
        r=Path(td)
        for rel in paths:
            p=r/rel;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(nc.read(ROOT,rel))
        assert nc.table(r,name,manifest)[0]['MI_PET_AIBATT']['properties']['dwID']==721
        p=r/paths[-1];p.write_bytes(p.read_bytes()+b'\n');reject(lambda:nc.table(r,name,manifest))
        p.write_bytes(nc.read(ROOT,paths[-1]));p=r/paths[1];p.write_bytes(p.read_bytes()+b'\n');reject(lambda:nc.table(r,name,manifest))
        p.write_bytes(nc.read(ROOT,paths[1]));manifest['tables'][name]['sha256']='0'*64;reject(lambda:nc.table(r,name,manifest))
def timing_exact():
    b=nc.read(ROOT,nc.BEHAVIOR);new,report=nc.patch(b,{'ScanInterval':750,'LootTimeout':9000})
    assert new==b.replace(b'ScanInterval=500,LootTimeout=8000,',b'ScanInterval=750,LootTimeout=9000,',1)
    assert len(report)==2 and nc.read(ROOT,nc.BEHAVIOR)==b
def timing_guards():
    b=nc.read(ROOT,nc.BEHAVIOR)
    for edits in ({'ScanInterval':0},{'ScanInterval':500},{'ScanInterval':True},{'ScanInterval':750.0},{'SearchRadius':20},{'LootTimeout':12000},{'RetryCooldown':9999},{'ScanInterval':'750'},{}, {'foo':1}):
        reject(lambda:nc.patch(b,edits))
    reject(lambda:nc.behavior(b+b'\nconstexpr uint32_t ScanInterval=500,LootTimeout=8000,RetryCooldown=10000;'))
def timing_draft():
    raw=nc.read(ROOT,nc.BEHAVIOR)
    with tempfile.TemporaryDirectory() as td:
        root=Path(td);p=root/nc.BEHAVIOR;p.parent.mkdir(parents=True);p.write_bytes(raw)
        data={'sha256':sha(raw),'changes':{'ScanInterval':750}}
        m=nc.draft(data,root,drafts=root/'drafts');assert len(m['files'])==1 and m['validation']['source_only'] and not m['runtime_modified']
        assert m['files'][0]['path']==nc.BEHAVIOR and p.read_bytes()==raw
        out=root/'drafts'/m['id']/'files'/nc.BEHAVIOR
        assert out.read_bytes()==raw.replace(b'ScanInterval=500,',b'ScanInterval=750,',1)
        reject(lambda:nc.draft({**data,'sha256':'0'*64},root,drafts=root/'drafts'))
        reject(lambda:nc.draft({**data,'path':'Client/resdata.inc'},root,drafts=root/'drafts'))
        assert nc.read(ROOT,nc.BEHAVIOR)==raw
checks=[inventory,entitlement,variants,pet_mapping,parser_guards,projection_guard,timing_exact,timing_guards,timing_draft]
if __name__=='__main__':
    def run(f):
        try:f();return f.__name__,True,''
        except Exception as e:return f.__name__,False,repr(e)
    with concurrent.futures.ThreadPoolExecutor(max_workers=4) as pool:result=list(pool.map(run,checks))
    for name,ok,error in result:print('PASS' if ok else 'FAIL',name,error,flush=True)
    assert all(x[1] for x in result),result
    print(f'{len(result)}/{len(result)} collection checks passed; active resources unchanged.',flush=True)
