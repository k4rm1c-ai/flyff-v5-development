'''Exact native model and placement edit fixtures. Active game resources are read only.'''
from pathlib import Path
import base64,concurrent.futures,struct,tempfile,sys
HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE.parent))
import workspace as ws,native_model as m,native_placement as p
from native_ui import sha
ROOT=ws.ROOT
MODEL='Client/Model/Item_RidRidAnipiyoco01.o3d'
DYO='Client/World/WdMadrigal/WdMadrigal.dyo'
def raw(rel):return (ROOT/rel).read_bytes()
def catalog(rel):
    c=ws.Catalog(ROOT);q=ROOT/rel;c.byid[rel]=c._row(rel,q.stat());return c
def reject(fn):
    try:fn()
    except (ValueError,OSError,KeyError,TypeError):return
    raise AssertionError('Unexpected accepted edit')
def model_decode():
    d=m.parse(raw(MODEL),Path(MODEL).name,True)
    # This riding mesh uses its companion CHR, not embedded matrices.
    from native_motion_fx import skeleton
    rig=skeleton(raw(str(Path(MODEL).with_suffix('.chr')).replace(chr(92),'/')))
    assert d['version']==22 and d['bone_count']==0 and d['objects'][0]['kind']=='skin' and rig['bone_count']==11
    assert len(base64.b64decode(d['objects'][0]['vertices']))==d['objects'][0]['vertex_count']*20
    assert len(base64.b64decode(d['objects'][0]['indices']))==d['objects'][0]['index_count']*2
def scroll_fields():
    a=raw(MODEL);name=Path(MODEL).name;d=m.parse(a,name);b,meta=m.patch(a,name,{'scroll':[.125,.25]},lambda x:True);i=d['scroll_offset']
    assert b[:i]==a[:i] and b[i+8:]==a[i+8:] and m.parse(b,name)['scroll']==[.125,.25]
def material_color():
    a=raw(MODEL);name=Path(MODEL).name;d=m.parse(a,name);b,_=m.patch(a,name,{'materials':[{'object':0,'material':0,'fields':{'diffuse':[.25,.5,.75,1]}}]},lambda x:True)
    i=d['objects'][0]['materials'][0]['offset'];assert b[:i]==a[:i] and b[i+16:]==a[i+16:]
def texture_relink():
    a=raw(MODEL);name=Path(MODEL).name;d=m.parse(a,name);tex=d['objects'][0]['materials'][0];new='fixture_new.dds'
    b,_=m.patch(a,name,{'materials':[{'object':0,'material':0,'fields':{'texture':new}}]},lambda x:x==new)
    i=tex['name_offset'];assert b[:i]==a[:i] and b[i+5+len(new):]==a[i+4+tex['name_length']:]
    assert m.parse(b,name)['objects'][0]['materials'][0]['texture']==new
def model_guards():
    a=raw(MODEL);name=Path(MODEL).name
    for edit in ({'scroll':[float('nan'),0]},{'scroll':[True,0]},{'materials':[{'object':0,'material':0,'fields':{'texture':'../x.dds'}}]},{'materials':[{'object':0,'material':0,'fields':{'diffuse':[2,0,0,1]}}]},{'materials':[{'object':0,'material':0,'fields':{'power':129}}]},{'vertices':[]}):
        reject(lambda:m.patch(a,name,edit,lambda x:True))
    reject(lambda:m.parse(a[:-1],name));reject(lambda:m.parse(a,'unrelated.o3d'))
def model_draft():
    a=raw(MODEL)
    with tempfile.TemporaryDirectory() as td:
        d=m.draft(catalog(MODEL),{'id':MODEL,'sha256':sha(a),'changes':{'scroll':[.125,.25]}},drafts=Path(td))
        assert not d['runtime_modified'] and d['validation']['geometry_preserved']
        for row in d['files']:
            assert raw(row['path'])==a
            assert sha((Path(td)/d['id']/'files'/row['path']).read_bytes())==row['after']
def all_placements():
    rows=[]
    for q in (ROOT/'Client/World').rglob('*.dyo'):
        a=q.read_bytes();rows+=p.parse(a)
        assert (ROOT/'Server/Resource'/q.relative_to(ROOT/'Client')).read_bytes()==a
    assert len(rows)==179 and sum(r['kind']=='NPC' for r in rows)==166 and sum(r['kind']=='Control' for r in rows)==13
def placement_coordinates():
    a=raw(DYO);d=p.parse(a);old=d[0];b,_=p.patch(a,[{'id':0,'fields':{'x':old['x']+4}}],15360,15360)
    assert b[:20]==a[:20] and b[24:]==a[24:]
    assert p.parse(b)[0]['x']==old['x']+4 and p.parse(b)[1:]==d[1:]
def placement_control_tail():
    rel='Client/World/DuDaDk/DuDaDk.dyo';a=raw(rel);row=next(x for x in p.parse(a) if x['type']==2);b,_=p.patch(a,[{'id':row['id'],'fields':{'y':row['y']+1}}],2560,2560)
    i=row['offset']+24;assert b[:i]==a[:i] and b[i+4:]==a[i+4:]
def placement_guards():
    a=raw(DYO)
    for edit in ({'x':-1},{'x':True},{'object_id':3},{'scale':[0,1,1]},{'angle':float('nan')},{'z':16000}):
        reject(lambda:p.patch(a,[{'id':0,'fields':edit}],15360,15360))
    reject(lambda:p.parse(a[:-1]));reject(lambda:p.patch(a,[{'id':0,'fields':{'x':0}},{'id':0,'fields':{'z':0}}],15360,15360))
def placement_draft():
    a=raw(DYO);x=p.parse(a)[0]
    with tempfile.TemporaryDirectory() as td:
        d=p.draft(catalog(DYO),{'id':DYO,'sha256':sha(a),'changes':[{'id':0,'fields':{'x':x['x']+4}}]},drafts=Path(td))
        assert len(d['files'])==2 and not d['runtime_modified']
        for row in d['files']:
            assert raw(row['path'])==a and sha((Path(td)/d['id']/'files'/row['path']).read_bytes())==row['after']
checks=[model_decode,scroll_fields,material_color,texture_relink,model_guards,model_draft,all_placements,placement_coordinates,placement_control_tail,placement_guards,placement_draft]
if __name__=='__main__':
    def run(f):
        try:f();return f.__name__,True,''
        except Exception as e:return f.__name__,False,repr(e)
    with concurrent.futures.ThreadPoolExecutor(max_workers=16) as pool:results=list(pool.map(run,checks))
    for n,ok,e in results:print('PASS' if ok else 'FAIL',n,e,flush=True)
    assert all(x[1] for x in results),results
    print(f'{len(results)}/{len(results)} model and placement checks passed; active files unchanged.',flush=True)
