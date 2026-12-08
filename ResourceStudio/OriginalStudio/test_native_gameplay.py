'''Offline script editor checks; only isolated drafts are written.'''
from pathlib import Path
import sys,concurrent.futures,tempfile,json,hashlib,shutil
HERE=Path(__file__).resolve().parent;sys.path[:0]=[str(HERE.parent),str(HERE.parents[1]/'Tools')]
import native_gameplay as g,workspace as ws
ROOT=ws.ROOT
def reject(fn):
    try:fn()
    except (ValueError,KeyError,TypeError,OSError):return
    raise AssertionError('Unexpected accepted edit')
def find(domain,name,kind,which=None):
    raw=g.load(domain,name,ROOT)
    row=next(x for x in g.parsed(domain,name,raw) if x['kind']==kind and any(f['editable'] for f in x['fields']) and (which is None or which(x)))
    return raw,row
def exact(domain,name,kind,key,value,which=None):
    raw,r=find(domain,name,kind,which)
    out,report=g.patch(domain,name,raw,r['id'],{key:value})
    f=next(x for x in r['fields'] if x['key']==key)
    if f['span']:
        a,b=f['span'];assert out==raw[:a]+report[0]['after'].encode('utf-16le' if raw[:2]==b'\xff\xfe' else 'ascii')+raw[b:]
    assert len(report)==1 and g.load(domain,name,ROOT)==raw
    return raw,r,out,report
def quest_reward():
    raw,r,out,report=exact('quests','propQuest-RequestBox.inc','SetEndRewardGold','1',3501)
    assert r['group']=='2000' and report[0]['before']=='3500'
def quest_bounds():
    raw,r=find('quests','propQuest-RequestBox.inc','SetEndRewardGold')
    for change in ({'0':3502,'1':3501},{'1':True},{'1':-1},{'9':1}):reject(lambda:g.patch('quests','propQuest-RequestBox.inc',raw,r['id'],change))
def npc_filters():
    raw,r,out,report=exact('npcs','character.inc','Vendor category','unique_max',28)
    from npc_shop_json import records
    old,new=records(raw,'character.inc'),records(out,'character.inc')
    assert old[0]['id']=='MaFl_Boboku/1' and new[0]['fields']['unique_max']=='28' and old[1:]==new[1:]
def npc_guards():
    raw,r=find('npcs','character.inc','Vendor category')
    for change in ({'total_number':10},{'vendor_slot':4},{'unique_min':28},{'item_job':16},{'item_kind3':1}):reject(lambda:g.patch('npcs','character.inc',raw,r['id'],change))
def drop_item():
    raw,r=find('drops','propMoverEx.inc','DropItem')
    old=int(r['fields'][3]['value'])
    exact('drops','propMoverEx.inc','DropItem','3',old+1)
    reject(lambda:g.patch('drops','propMoverEx.inc',raw,r['id'],{'1':3000000001}))
    reject(lambda:g.patch('drops','propMoverEx.inc',raw,r['id'],{'0':1}))
def drop_gold():
    raw,r=find('drops','propMoverEx.inc','DropGold')
    exact('drops','propMoverEx.inc','DropGold','1',int(r['fields'][1]['value'])+1)
    reject(lambda:g.patch('drops','propMoverEx.inc',raw,r['id'],{'0':int(r['fields'][1]['value'])+1}))
def event_drop():
    raw,r,out,_=exact('events','propDropEvent.inc','DropItem','1',100001)
    reject(lambda:g.patch('events','propDropEvent.inc',raw,r['id'],{'3':1}))
    reject(lambda:g.patch('events','propDropEvent.inc',raw,r['id'],{'5':120}))
def rates():
    raw,r,out,_=exact('settings','Constant.inc','rate','1',2.5)
    reject(lambda:g.patch('settings','Constant.inc',raw,r['id'],{'1':float('nan')}))
    reject(lambda:g.patch('settings','Constant.inc',raw,r['id'],{'1':101}))
def pack_duration():
    raw,r,out,_=exact('drops','propPackItem.inc','Pack duration (minutes)','duration_minutes',1)
    a=g.packs.parse('propPackItem.inc',raw)['records'];b=g.packs.parse('propPackItem.inc',out)['records']
    assert a[0]['items']==b[0]['items'] and b[0]['duration_minutes']==1 and a[1:]==b[1:]
def paired_draft():
    raw,r=find('settings','Constant.inc','rate')
    with tempfile.TemporaryDirectory() as td:
        root=Path(td)
        for rel in g.paths('Constant.inc'):
            p=root/rel;p.parent.mkdir(parents=True);p.write_bytes(raw)
        data={'domain':'settings','name':'Constant.inc','id':r['id'],'sha256':g.sha(raw),'changes':{'1':2.5}}
        dest=root/'drafts';m=g.draft(data,root,drafts=dest)
        assert len(m['files'])==3 and not m['runtime_modified']
        for f in m['files']:
            assert (root/f['path']).read_bytes()==raw and g.sha((dest/m['id']/'files'/f['path']).read_bytes())==f['after']
        reject(lambda:g.draft({**data,'sha256':'0'*64},root,drafts=dest))
        p=root/g.paths('Constant.inc')[1];p.write_bytes(raw+b' ')
        reject(lambda:g.draft(data,root,drafts=dest))
def coverage():
    expected={'quests':(4,649),'npcs':(2,2353),'drops':(2,7715),'events':(1,130),'settings':(8,30)}
    for domain,(count,editable) in expected.items():
        rows=g.sources(domain)
        assert sum(x['available'] for x in rows)==count,(domain,rows)
        assert sum(x.get('editable_records',0) for x in rows)==editable,(domain,rows)
    assert not next(x for x in g.sources('quests') if x['name']=='propQuest-Scenario.inc')['available']
def unsupported():
    raw=g.load('settings','expTable.inc',ROOT);r=g.parsed('settings','expTable.inc',raw)[0]
    reject(lambda:g.patch('settings','expTable.inc',raw,r['id'],{'0':1}))
    reject(lambda:g.load('quests','../propQuest.inc',ROOT))
checks=[quest_reward,quest_bounds,npc_filters,npc_guards,drop_item,drop_gold,event_drop,rates,pack_duration,paired_draft,coverage,unsupported]
if __name__=='__main__':
    def run(f):
        try:f();return f.__name__,True,''
        except Exception as e:return f.__name__,False,repr(e)
    with concurrent.futures.ThreadPoolExecutor(max_workers=16) as pool:results=list(pool.map(run,checks))
    for n,ok,e in results:print('PASS' if ok else 'FAIL',n,e,flush=True)
    assert all(x[1] for x in results),results
    print(f'{len(results)}/{len(results)} native gameplay checks passed; no active files changed.',flush=True)
