'''Native localization/asset library checks. Writable fixtures are isolated.'''
from pathlib import Path
import sys,base64,io,json,tempfile,concurrent.futures
from PIL import Image
HERE=Path(__file__).resolve().parent;sys.path.insert(0,str(HERE.parent))
import native_localization as nl,asset_library as al,workspace as ws,asset_editor as ae
from native_ui import sha
ROOT=ws.ROOT
def reject(fn):
    try:fn()
    except (ValueError,KeyError,OSError,TypeError):return
    raise AssertionError('Unexpected accepted edit')
def cat(root,paths):
    c=ws.Catalog(root)
    for rel in paths:
        p=root/rel;row=c._row(rel,p.stat());c.byid[rel]=row
    return c
def localization_inventory():
    raw,d,rows=nl.load()
    assert len(rows)==1238 and sum(x['editable'] for x in rows)==1214
    assert all(set(x['languages'])==set(nl.LANGS) for x in rows)
    assert not nl.inspect('TID_BLANK')['editable']
    assert nl.listing('TID_APP_NAVIGATOR')['total']>=1
def exact_localization():
    raw,d,rows=nl.load();r=next(x for x in rows if x['id']=='TID_APP_NAVIGATOR')
    f=r['languages']['ENG'];b,report=nl.patch(raw,d,[{'id':r['id'],'english':'Navigation'}])
    assert b==raw[:f['start']]+'Navigation'.encode('utf-16le')+raw[f['end']:]
    assert report==[{'id':r['id'],'before':'Navigator','after':'Navigation'}]
    assert nl.load()[0]==raw
def multi_record_localization():
    raw,d,rows=nl.load();by={x['id']:x for x in rows}
    changes=[{'id':'TID_APP_NAVIGATOR','english':'Navigation'},{'id':'TID_EVE_CHGJOB','english':'Change to %s'}]
    result,report=nl.patch(raw,d,changes);expected=raw
    for edit in sorted(changes,key=lambda x:by[x['id']]['languages']['ENG']['start'],reverse=True):
        f=by[edit['id']]['languages']['ENG'];expected=expected[:f['start']]+edit['english'].encode('utf-16le')+expected[f['end']:]
    assert result==expected and len(report)==2 and nl.load()[0]==raw
    reject(lambda:nl.patch(raw,d,[changes[0],{'id':'TID_EVE_CHGJOB','english':'Broken %d'}]))
    reject(lambda:nl.patch(raw,d,changes*51))
def formatting():
    raw,d,rows=nl.load();r=next(x for x in rows if x['id']=='TID_EVE_CHGJOB')
    b,_=nl.patch(raw,d,[{'id':r['id'],'english':'Change to %s'}])
    assert next(x for x in nl.parse(b,d) if x['id']==r['id'])['languages']['ENG']['value']=='Change to %s'
    for v in ('Become %d','Become %s %s','Become','Become %n','Become %s#b','Become %s\nNew line','Become %s//comment','Become %s\\n'):
        reject(lambda:nl.patch(raw,d,[{'id':r['id'],'english':v}]))
    assert nl.tokens('Gold %05d #b%s#nb')==['%05d','#b','%s','#nb']
def localization_guards():
    raw,d,rows=nl.load()
    for v in ('','x'*239,' x','x\x00','"test"','{test}','\U0001f600'):
        reject(lambda:nl.patch(raw,d,[{'id':'TID_APP_NAVIGATOR','english':v}]))
    reject(lambda:nl.patch(raw,d,[{'id':'TID_BLANK','english':'Not blank'}]))
    reject(lambda:nl.patch(raw,d,[{'id':'TID_APP_NAVIGATOR','english':'Navigation'}]*2))
def localization_draft():
    raw,d,_=nl.load()
    with tempfile.TemporaryDirectory() as td:
        root=Path(td)
        for rel in (*nl.PATHS,*nl.DEFS):
            p=root/rel;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(raw if rel in nl.PATHS else d)
        data={'sha256':sha(raw),'defines_sha256':sha(d),'changes':[{'id':'TID_APP_NAVIGATOR','english':'Navigation'}]}
        m=nl.draft(data,root,drafts=root/'drafts');assert len(m['files'])==3 and not m['runtime_modified']
        for x in m['files']:
            assert (root/x['path']).read_bytes()==raw and sha((root/'drafts'/m['id']/'files'/x['path']).read_bytes())==x['after']
        reject(lambda:nl.draft({**data,'defines_sha256':'0'*64},root,drafts=root/'drafts'))
        (root/nl.DEFS[1]).write_bytes(d+b'x');reject(lambda:nl.draft(data,root,drafts=root/'drafts'))
def png(color,dim=(8,8)):
    b=io.BytesIO();Image.new('RGBA',dim,color).save(b,format='PNG');return b.getvalue()
def asset_fixture(root):
    rel='Client/Model/Texture/fixture.png';suffix=rel[len('Client/'):]
    paths=[rel,'Server/Resource/'+suffix,'Source/resource/'+suffix]
    old=png((1,2,3,255));new=png((4,5,6,255))
    for x in paths:
        p=root/x;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(old)
    variant='Client/Model/TextureLow/fixture.png';p=root/variant;p.parent.mkdir(parents=True);p.write_bytes(png((10,20,30,255),(4,4)))
    return cat(root,[rel,variant]),paths,old,new,variant
def paired_asset_draft():
    with tempfile.TemporaryDirectory() as td:
        root=Path(td);c,paths,old,new,variant=asset_fixture(root);rel=paths[0]
        i=al.copies(c,rel);assert i['matched'] and len(i['copies'])==3 and len(i['quality_variants'])==1
        m=al.draft(c,{'id':rel,'sha256':sha(old),'base64':base64.b64encode(new).decode()},drafts=root/'drafts')
        assert len(m['files'])==3 and not m['runtime_modified'] and m['validation']['quality_variants_unchanged']
        for f in m['files']:assert (root/f['path']).read_bytes()==old and (root/'drafts'/m['id']/'files'/f['path']).read_bytes()==new
        assert (root/variant).read_bytes()==png((10,20,30,255),(4,4))
def asset_guards():
    with tempfile.TemporaryDirectory() as td:
        root=Path(td);c,paths,old,new,_=asset_fixture(root);rel=paths[0]
        data={'id':rel,'sha256':sha(old),'base64':base64.b64encode(new).decode()}
        reject(lambda:al.draft(c,{**data,'sha256':'0'*64},drafts=root/'drafts'))
        reject(lambda:al.draft(c,{**data,'base64':base64.b64encode(png((1,2,3,4),(4,4))).decode()},drafts=root/'drafts'))
        reject(lambda:al.copies(c,'../outside.png'))
        (root/paths[1]).write_bytes(new)
        assert not al.copies(c,rel)['matched']
        reject(lambda:al.draft(c,data,drafts=root/'drafts'))
def ui_refs():
    rel='Client/Theme/Default/ButtYes.tga';c=cat(ROOT,[rel,'Client/resdata.inc'])
    j=al.references(c,rel);assert j['total']==25 and j['scanned']==1 and all(x['kind']=='Control texture' for x in j['references'])
def model_refs():
    rel='Client/Model/Texture/Item_RidRidAnipiyoco01.dds';model='Client/Model/Item_RidRidAnipiyoco01.o3d';c=cat(ROOT,[rel,model])
    j=al.references(c,rel);assert j['total']==1 and j['references'][0]['path']==model
def effect_refs():
    rel='Client/SFX/Texture/cure1.dds';model='Client/SFX/cure.sfx';c=cat(ROOT,[rel,model])
    j=al.references(c,rel);assert j['total']==6 and all(x['path']==model for x in j['references'])
checks=[localization_inventory,exact_localization,multi_record_localization,formatting,localization_guards,localization_draft,paired_asset_draft,asset_guards,ui_refs,model_refs,effect_refs]
if __name__=='__main__':
    def run(f):
        try:f();return f.__name__,True,''
        except Exception as e:return f.__name__,False,repr(e)
    with concurrent.futures.ThreadPoolExecutor(max_workers=16) as pool:rows=list(pool.map(run,checks))
    for name,ok,error in rows:print('PASS' if ok else 'FAIL',name,error,flush=True)
    assert all(x[1] for x in rows),rows
    print(f'{len(rows)}/{len(rows)} localization and asset checks passed. Active resources unchanged.',flush=True)
