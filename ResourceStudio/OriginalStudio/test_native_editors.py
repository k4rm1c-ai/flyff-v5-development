'''Offline isolated checks for the source-backed World, terrain, ANI/CHR and SFX editors.'''
from pathlib import Path
import sys, tempfile,struct,json,concurrent.futures,hashlib
HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE.parent))
import workspace as ws,native_world as w,native_motion_fx as m,control_center as cc
from native_ui import sha
ROOT=ws.ROOT
RGN='Client/World/WdMadrigal/WdMadrigal.rgn'
LND='Client/World/DuDaDk/DuDaDk00-00.lnd'
ANI='Client/Model/Item_RidRidAnipiyoco01_stand.ani'
FX='Client/SFX/cure.sfx'
def raw(rel):return (ROOT/rel).read_bytes()
def cat(rel):
    c=ws.Catalog(ROOT);p=ROOT/rel;c.byid[rel]=c._row(rel,p.stat());return c
def reject(fn):
    try:fn()
    except (ValueError,KeyError,OSError,TypeError,struct.error):return
    raise AssertionError('Invalid draft was accepted')
def world_rows():
    worlds=w.worlds();assert len(worlds)==5
    assert sum(x['spawns'] for x in worlds)==829 and sum(x['editable'] for x in worlds)==778
    assert sum(x['tiles'] for x in worlds)==1000
    d=w.world(cat(RGN),RGN);assert len(d['spawns'])==599 and d['width']==15360
def spawn_fixture():
    a=raw(RGN);d=w.Regions(a);p=d.rows[0];new,meta=d.patch([{'id':p['id'],'fields':{'count':p['count']+1}}],15360,15360)
    e=w.Regions(new)
    assert e.rows[0]['count']==p['count']+1 and e.rows[1:]==d.rows[1:]
    assert new[:2]==a[:2] and meta['changed_tokens']==1
def spawn_guards():
    d=w.Regions(raw(RGN));p=d.rows[0]
    for f in ({'count':0},{'count':True},{'x':-1},{'z':float('nan')},{'respawn_time':32768},{'left':15360,'right':0},{'object_id':5},{'day_min':31,'day_max':1}):
        reject(lambda:d.patch([{'id':p['id'],'fields':f}],15360,15360))
    x=w.Regions(raw('Client/World/DuDaDk/DuDaDk.rgn'));p=next(a for a in x.rows if not a['editable'])
    reject(lambda:x.patch([{'id':p['id'],'fields':{'count':1}}],2560,2560))
def spawn_draft():
    a=raw(RGN);p=w.Regions(a).rows[0]
    with tempfile.TemporaryDirectory() as td:
        d=w.world_draft(cat(RGN),{'id':RGN,'sha256':sha(a),'changes':[{'id':p['id'],'fields':{'count':p['count']+1}}]},drafts=Path(td))
        assert len(d['files'])==2 and not d['runtime_modified']
        for row in d['files']:
            assert raw(row['path'])==a
            assert sha((Path(td)/d['id']/'files'/row['path']).read_bytes())==row['after']
def terrain_fixture():
    a=raw(LND);d=w.terrain(a);assert d['grid']==129 and len(d['heights'])==16641
    b,meta=w.terrain_patch(a,[{'x':1,'z':1,'height':101}]);e=w.terrain(b)
    i=130;at=12+4*i
    assert e['heights'][i]==101 and e['flags']==d['flags']
    assert b[:at]==a[:at] and b[at+4:]==a[at+4:] and meta['tile_edges_preserved']
def terrain_guards():
    a=raw(LND)
    for p in ({'x':0,'z':1,'height':110},{'x':128,'z':1,'height':110},{'x':1,'z':1,'height':1000},{'x':1,'z':1,'height':float('inf')},{'x':True,'z':1,'height':110}):
        reject(lambda:w.terrain_patch(a,[p]))
    b=bytearray(a);struct.pack_into('<f',b,12+4*130,3100)
    reject(lambda:w.terrain_patch(bytes(b),[{'x':1,'z':1,'height':-1}]))
    x,meta=w.terrain_patch(bytes(b),[{'x':1,'z':1,'height':110}])
    assert struct.unpack_from('<f',x,12+4*130)[0]==3110
def terrain_draft():
    a=raw(LND)
    with tempfile.TemporaryDirectory() as td:
        d=w.terrain_draft(cat(LND),{'id':LND,'sha256':sha(a),'changes':[{'x':1,'z':1,'height':101}]},drafts=Path(td))
        assert len(d['files'])==2 and all(raw(row['path'])==a for row in d['files'])
def animation_inspect():
    a=raw(ANI);d=m.motion(a);assert d['bone_count']==11 and d['frames']==41
    b=next(i for i,x in enumerate(d['bones']) if x['animated'])
    key=m.motion_key(a,b,0);assert len(key['translation'])==3 and len(key['quaternion'])==4
def animation_speed():
    a=raw(ANI);d=m.motion(a);b,_=m.motion_patch(a,{'speed':.625})
    assert m.motion(b)['speed']==.625 and b[:8]==a[:8] and b[12:]==a[12:]
def animation_key():
    a=raw(ANI);d=m.motion(a);i=next(i for i,b in enumerate(d['bones']) if b['animated']);k=m.motion_key(a,i,0)
    v=[x+.125 for x in k['translation']];b,_=m.motion_patch(a,{'keys':[{'bone':i,'frame':0,'translation':v}]})
    offset=d['bones'][i]['offset']+16
    assert b[:offset]==a[:offset] and b[offset+12:]==a[offset+12:]
    assert all(abs(x-y)<1e-5 for x,y in zip(m.motion_key(b,i,0)['translation'],v))
def animation_guards():
    a=raw(ANI)
    for v in ({'speed':0},{'speed':True},{'speed':float('nan')},{'keys':[{'bone':999,'frame':0,'translation':[0,0,0]}]},{'frame_count':1}):
        reject(lambda:m.motion_patch(a,v))
    reject(lambda:m.motion(a[:-1]))
def skeletons():
    by={}
    for p in (ROOT/'Client/Model').glob('*.chr'):
        d=m.skeleton(p.read_bytes());by.setdefault(d['format'],d)
    assert set(by)=={'CHR v4','CHR v5','CHR v6','CHR v7'}
    assert all(d['bone_count']>0 for d in by.values())
def effect_generations():
    by={}
    for p in (ROOT/'Client/SFX').glob('*.sfx'):
        d=m.sfx(p.read_bytes());by.setdefault(d['format'],d)
    assert set(by)=={'legacy','SFX0.1','SFX0.2','SFX0.3'}
def effect_key():
    a=raw(FX);d=m.sfx(a);k=d['parts'][0]['keys'][0];b,_=m.sfx_patch(a,[{'part':0,'key':0,'fields':{'alpha':128}}]);i=k['offset']+50
    assert b[:i]==a[:i] and b[i+4:]==a[i+4:]
    assert m.sfx(b)['parts'][0]['keys'][0]['alpha']==128
def effect_particle():
    for p in (ROOT/'Client/SFX').glob('*.sfx'):
        a=p.read_bytes();d=m.sfx(a)
        x=next((x for x in d['parts'] if x['kind']=='Particle'),None)
        if x is None:continue
        v=1 if x['particle']['create_count']!=1 else 2
        b,_=m.sfx_patch(a,[{'part':x['index'],'particle':{'create_count':v}}])
        i=x['particle_offset']+2
        assert b[:i]==a[:i] and b[i+2:]==a[i+2:]
        assert m.sfx(b)['parts'][x['index']]['particle']['create_count']==v
        return
    raise AssertionError('Particle fixture unavailable')
def effect_guards():
    a=raw(FX)
    for changes in ([{'part':0,'key':0,'fields':{'alpha':256}}],[{'part':0,'key':0,'fields':{'position':[float('nan'),0,0]}}],[{'part':0,'key':0,'fields':{'frame':0}}]):
        reject(lambda:m.sfx_patch(a,changes))
    reject(lambda:m.sfx(a[:-1]))
def asset_drafts():
    for rel,changes in [(ANI,{'speed':.625}),(FX,[{'part':0,'key':0,'fields':{'alpha':128}}])]:
        a=raw(rel)
        with tempfile.TemporaryDirectory() as td:
            d=m.draft(cat(rel),{'id':rel,'sha256':sha(a),'changes':changes},drafts=Path(td))
            assert all(raw(row['path'])==a for row in d['files'])
            assert all(sha((Path(td)/d['id']/'files'/row['path']).read_bytes())==row['after'] for row in d['files'])
def control_status():
    d=cc.snapshot()
    assert [x['name'] for x in d['channels']]==['Bubble','Shade','Iblis']
    assert [x['port'] for x in d['channels']]==[32401,32501,32601]
    assert not d['gameplay_verified']
    assert all('note' in x for x in d['channels'])
checks=[world_rows,spawn_fixture,spawn_guards,spawn_draft,terrain_fixture,terrain_guards,terrain_draft,animation_inspect,animation_speed,animation_key,animation_guards,skeletons,effect_generations,effect_key,effect_particle,effect_guards,asset_drafts,control_status]
if __name__=='__main__':
    def run(f):
        try:f();return f.__name__,True,''
        except Exception as e:return f.__name__,False,repr(e)
    with concurrent.futures.ThreadPoolExecutor(max_workers=16) as pool:
        results=list(pool.map(run,checks))
    for name,ok,err in results:print(('PASS' if ok else 'FAIL'),name,err,flush=True)
    assert all(x[1] for x in results),results
    print(f'{len(results)}/{len(results)} native editor checks passed; no game resource modified.',flush=True)
