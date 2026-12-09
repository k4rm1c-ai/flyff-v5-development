'''Exact native landscape decoding, scene data and isolated promotion checks.'''
from pathlib import Path
import tempfile,sys,struct,json,base64,concurrent.futures,io
import numpy as np
from PIL import Image
HERE=Path(__file__).resolve().parent;sys.path.insert(0,str(HERE.parent))
import workspace as ws,native_world_scene as ns,promotion as pm
from native_ui import sha
ROOT=ws.ROOT
REL='Client/World/WdMadrigal/WdMadrigal13-06.lnd'
SERVER='Server/Resource/'+REL[len('Client/'):]
RAW=(ROOT/REL).read_bytes()
def catalog(root,paths):
    c=ws.Catalog(root)
    for rel in paths:
        p=root/rel;c.byid[rel]=c._row(rel,p.stat())
    return c
def reject(f):
    try:f()
    except (ValueError,OSError,TypeError,KeyError):return
    raise AssertionError('Unexpected accepted edit')
def fixture():
    t,rows,counts=ns.parse(RAW)
    assert (t['tile_x'],t['tile_z'])==(13,6) and counts==[2427,1] and len(rows)==2428
    assert all(x['type']==0 for x in rows[:-1]) and rows[-1]['type']==3
def exact_transform():
    t,rows,counts=ns.parse(RAW);x=rows[0];at=x['offset'];v=x['x']+4
    b,meta=ns.patch(RAW,[{'id':0,'fields':{'x':v}}]);assert b[:at+20]==RAW[:at+20] and b[at+24:]==RAW[at+24:]
    t2,r2,c2=ns.parse(b);assert t2==t and c2==counts and r2[0]['x']==v and r2[1:]==rows[1:] and meta['terrain_water_layers_preserved']
def scale_angle():
    t,rows,_=ns.parse(RAW);i=1;at=rows[i]['offset'];b,_=ns.patch(RAW,[{'id':i,'fields':{'scale':[1.25,1.5,2],'angle':30}}])
    assert b[:at+4]==RAW[:at+4] and b[at+8:at+32]==RAW[at+8:at+32] and b[at+44:]==RAW[at+44:]
    assert ns.parse(b)[1][i]['scale']==[1.25,1.5,2] and ns.parse(b)[1][i]['angle']==30
def guard():
    for e in [{'x':-1},{'x':512},{'z':513},{'y':float('nan')},{'angle':True},{'scale':[0,1,1]},{'object_id':3}]:
        reject(lambda:ns.patch(RAW,[{'id':0,'fields':e}]))
    reject(lambda:ns.patch(RAW,[{'id':2427,'fields':{'x':4}}]))
    reject(lambda:ns.patch(RAW,[{'id':0,'fields':{'x':4}},{'id':0,'fields':{'z':8}}]))
    reject(lambda:ns.parse(RAW[:-1]))
def paired_promotion():
    t,rows,_=ns.parse(RAW);new=rows[0]['x']+4
    with tempfile.TemporaryDirectory() as td:
        root=Path(td)
        for rel in (REL,SERVER):
            p=root/rel;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(RAW)
        c=catalog(root,[REL]);drafts=root/'drafts'
        m=ns.draft(c,{'id':REL,'sha256':sha(RAW),'changes':[{'id':0,'fields':{'x':new}}]},drafts=drafts)
        assert m['kind']==ns.KIND and len(m['files'])==2 and not m['runtime_modified']
        preview=pm.preview({'id':m['id']},root,drafts);assert preview['change_count']==1 and preview['changes'][0]['after']==new
        a=pm.apply_transaction({'id':m['id'],'confirm':'APPLY RESOURCE','review_sha256':preview['review_sha256']},root,drafts,lambda:True)
        assert a['state']=='applied' and all(ns.parse((root/q).read_bytes())[1][0]['x']==new for q in (REL,SERVER))
        z=pm.undo_transaction({'id':a['id'],'confirm':'UNDO RESOURCE'},root,lambda:True);assert z['state']=='undone' and all((root/q).read_bytes()==RAW for q in (REL,SERVER))
def tampered_payload():
    with tempfile.TemporaryDirectory() as td:
        root=Path(td)
        for rel in (REL,SERVER):
            p=root/rel;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(RAW)
        c=catalog(root,[REL]);drafts=root/'drafts';m=ns.draft(c,{'id':REL,'sha256':sha(RAW),'changes':[{'id':0,'fields':{'x':4}}]},drafts=drafts)
        for row in m['files']:
            p=drafts/m['id']/'files'/row['path'];b=bytearray(p.read_bytes());b[12]^=1;p.write_bytes(b);row['after']=sha(b)
        (drafts/m['id']/'manifest.json').write_text(json.dumps(m),encoding='utf-8')
        reject(lambda:pm.preview({'id':m['id']},root,drafts))
def scene_fixture():
    paths=[p for p in (ROOT/'Client').iterdir() if p.is_file()]+[p for folder in ('Model','World') for p in (ROOT/'Client'/folder).rglob('*') if p.is_file()]
    c=catalog(ROOT,[p.relative_to(ROOT).as_posix() for p in paths])
    j=ns.scene(c,REL)
    assert j['object_count']==2427 and len(j['objects'])==2428 and 0<j['rendered_instances']<=ns.INSTANCE_BUDGET and j['triangle_count']<=ns.TRI_BUDGET
    assert len(j['water'])==75 and len(j['dynamic'])==17 and len(j['spawns'])==31
    assert len(base64.b64decode(j['heights']))==16641*4
    with Image.open(io.BytesIO(base64.b64decode(j['texture'].split(',',1)[1]))) as im:
        assert im.size==(512,512) and np.asarray(im).std()>10
    assert not j['missing_textures']
    for parts in j['meshes'].values():
        for m in parts:
            assert len(base64.b64decode(m['vertices']))==m['vertex_count']*20
            assert m['triangles']>0
def format():
    assert ns.KIND in pm.SUPPORTED and 'Native terrain surface draft' in pm.SUPPORTED and len(pm.SUPPORTED)==11
checks=[fixture,exact_transform,scale_angle,guard,paired_promotion,tampered_payload,scene_fixture,format]
if __name__=='__main__':
    def run(f):
        try:f();return f.__name__,True,''
        except Exception as e:return f.__name__,False,repr(e)
    with concurrent.futures.ThreadPoolExecutor(max_workers=16) as pool:results=list(pool.map(run,checks))
    for n,ok,e in results:print('PASS' if ok else 'FAIL',n,e,flush=True)
    assert all(x[1] for x in results),results
    print(f'{len(results)}/{len(results)} world scene checks passed. Active resources unchanged.',flush=True)
