'''Source-backed animation/attachment fixtures. Never write active game files.'''
from pathlib import Path
import sys,tempfile,shutil,json,struct,base64,concurrent.futures
import numpy as np
HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE.parent))
import native_attachment as na,native_rig_preview as nr,native_motion_fx as mf,native_model as nm,promotion as pm,workspace as ws
from native_ui import sha
ROOT=ws.ROOT
CHR='Client/Model/Mvr_AcrGuidepang.chr'
ANI='Client/Model/Item_RidRidAnipiyoco01_stand.ani'
O3D='Client/Model/Item_RidRidAnipiyoco01.o3d'
def raw(p):return (ROOT/p).read_bytes()
def catalog(root,paths):
    c=ws.Catalog(root)
    for rel in paths:
        p=root/rel;c.byid[rel]=c._row(rel,p.stat())
    return c
def reject(f):
    try:f()
    except (ValueError,OSError,KeyError,TypeError):return
    raise AssertionError('Unexpected accepted edit')
def attachment_fields():
    b=raw(CHR);d=na.records(b)
    assert {x['name'] for x in d}=={'Right hand','Left hand','Shield','Knuckle'}
    x=d[0];v=[.25,.5,.75];out,meta=na.patch(b,[{'name':x['name'],'translation':v}]);at=x['offset']
    assert out[:at]==b[:at] and out[at+12:]==b[at+12:]
    assert na.records(out)[0]['translation']==v and meta['hierarchy_and_inverse_bind_preserved']
def attachment_guard():
    b=raw(CHR);x=na.records(b)[0]['name']
    for edit in ([{'name':'invented','translation':[0,0,1]}],[{'name':x,'translation':[False,0,1]}],[{'name':x,'translation':[101,0,0]}],[{'name':x,'translation':[0,float('nan'),0]}],[{'name':x,'rotation':[0,0,0,1]}],[{'name':x,'translation':[1,0,0]}]*2):
        reject(lambda:na.patch(b,edit))
def attachment_replay():
    b=raw(CHR);x=na.records(b)[0];v=[1.25,0,0];server='Server/Resource/'+CHR[len('Client/'):]
    with tempfile.TemporaryDirectory() as td:
        root=Path(td)
        for rel in (CHR,server):
            p=root/rel;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(b)
        c=catalog(root,[CHR]);drafts=root/'drafts';m=na.draft(c,{'id':CHR,'sha256':sha(b),'changes':[{'name':x['name'],'translation':v}]},drafts=drafts)
        assert len(m['files'])==2 and not m['runtime_modified']
        q=pm.preview({'id':m['id']},root,drafts);assert q['changes'][0]['after']==v and q['change_count']==1
        t=pm.apply_transaction({'id':m['id'],'confirm':'APPLY RESOURCE','review_sha256':q['review_sha256']},root,drafts,lambda:True)
        assert t['state']=='applied' and all(na.records((root/rel).read_bytes())[0]['translation']==v for rel in (CHR,server))
        z=pm.undo_transaction({'id':t['id'],'confirm':'UNDO RESOURCE'},root,lambda:True);assert z['state']=='undone' and all((root/rel).read_bytes()==b for rel in (CHR,server))
def rotation_patch():
    b=raw(ANI);d=mf.motion(b);i=next(i for i,x in enumerate(d['bones']) if x['animated']);old=mf.motion_key(b,i,0)
    q=[0,0,0,1] if list(old['quaternion'])!=[0,0,0,1] else [0,0,1,0]
    a,_=mf.motion_patch(b,{'keys':[{'bone':i,'frame':0,'quaternion':q}]});at=d['bones'][i]['offset']
    assert a[:at]==b[:at] and a[at+16:]==b[at+16:] and list(mf.motion_key(a,i,0)['quaternion'])==q
    assert mf.motion(a)['events']==d['events']
def rotation_guards():
    b=raw(ANI);d=mf.motion(b);i=next(i for i,x in enumerate(d['bones']) if x['animated'])
    for v in ([0,0,0,0],[0,0,0,2],[True,0,0,0],[0,0,float('inf'),1],[0,1,0]):
        reject(lambda:mf.motion_patch(b,{'keys':[{'bone':i,'frame':0,'quaternion':v}]}))
def rotation_math():
    m=nr.rotation([0,0,2**-.5,2**-.5],[3,4,5])
    assert np.allclose(np.array([1,0,0,1])@m,[3,5,5,1])
def external_binding():
    c=catalog(ROOT,[O3D,ANI,O3D.replace('.o3d','.chr')]);d=nr.bake(c,O3D,ANI)
    assert d['rig_source']=='companion CHR' and d['native_frames']==41
    a=np.frombuffer(base64.b64decode(d['objects'][0]['positions']),dtype='<f4').reshape(len(d['frames']),-1,3)
    assert a.shape[1]==1427 and np.max(np.ptp(a,axis=0))>.001
def embedded_rigid():
    rel='Client/Model/Ctrl_DuDkKiPro01.o3d';c=catalog(ROOT,[rel]);d=nr.bake(c,rel,'@embedded')
    assert d['rig_source']=='embedded object tracks' and d['native_frames']==101 and len(d['frames'])<=96
    arrays=[np.frombuffer(base64.b64decode(o['positions']),dtype='<f4').reshape(len(d['frames']),-1,3) for o in d['objects'] if o['vertex_count']]
    assert any(np.max(np.ptp(a,axis=0))>.001 for a in arrays)
def paired_clip_guard():
    c=catalog(ROOT,[O3D,ANI,O3D.replace('.o3d','.chr'),CHR])
    reject(lambda:nr.bake(c,O3D,CHR))
def embedded_clip_guard():
    c=catalog(ROOT,[O3D,ANI,O3D.replace('.o3d','.chr')])
    reject(lambda:nr.bake(c,O3D,'@embedded'))
def shared_fixture():
    rel='Client/Model/Part_mAcr01Upper.o3d';rig='Client/Model/mvr_male.chr'
    candidates=[p.relative_to(ROOT).as_posix() for p in (ROOT/'Client/Model').glob('*.ani') if p.stem.lower().startswith('mvr_male_') and 'stand' in p.stem.lower()]
    assert candidates
    c=catalog(ROOT,[rel,rig,*candidates]);info=nr.list_clips(c,rel);assert info['shared_character_rig'] and info['clips']
    d=nr.bake(c,rel,info['clips'][0]['id']);assert d['rig_source']=='shared character CHR' and d['attachments']
def formats():
    assert na.KIND in pm.SUPPORTED and len(pm.SUPPORTED)>=8
checks=[attachment_fields,attachment_guard,attachment_replay,rotation_patch,rotation_guards,rotation_math,external_binding,embedded_rigid,paired_clip_guard,embedded_clip_guard,shared_fixture,formats]
if __name__=='__main__':
    def run(f):
        try:f();return f.__name__,True,''
        except Exception as e:return f.__name__,False,repr(e)
    with concurrent.futures.ThreadPoolExecutor(max_workers=16) as pool:results=list(pool.map(run,checks))
    for name,ok,err in results:print('PASS' if ok else 'FAIL',name,err,flush=True)
    assert all(x[1] for x in results),results
    print(f'{len(results)}/{len(results)} animation and attachment checks passed; active game resources unchanged.',flush=True)
