'''Isolated fixtures; never modify any active game resource.'''
from pathlib import Path
import tempfile,concurrent.futures,json,hashlib,base64,io,struct,wave,sys,shutil
from PIL import Image
import workspace as ws
import native_ui as nu
import promotion as pm
import skill_editor as sk
import asset_editor as ae
ROOT=ws.ROOT
RAW=(ROOT/'Client/resdata.inc').read_bytes()
assert RAW==(ROOT/'Source/resource/resdata.inc').read_bytes()
LAYOUT=nu.Layout(RAW)
def fixture(root):
    for rel in pm.FILES:
        p=root/rel;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(RAW)
    p=root/'Server/Resource/resdata.inc';p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(b'untouched server')
    app=LAYOUT.apps[0];old=app['title'];new='Studio fixture title' if old!='Studio fixture title' else 'Fixture title 2'
    out,meta=LAYOUT.patch([{'key':app['key'],'title':new}])
    drafts=root/'drafts';doc=ws.export_bundle([(rel,RAW,out) for rel in pm.FILES],'Native UI layout',meta,drafts=drafts)
    return drafts,doc,out
def rejected(fn):
    try:fn()
    except (ValueError,OSError,KeyError):return
    raise AssertionError('Invalid request accepted')
def check_apply_undo():
    with tempfile.TemporaryDirectory() as td:
        root=Path(td);d,m,out=fixture(root)
        a=pm.apply({'id':m['id'],'confirm':'APPLY UI'},root,d,lambda:True)
        assert a['state']=='applied'
        assert all((root/r).read_bytes()==out for r in pm.FILES)
        assert (root/'Server/Resource/resdata.inc').read_bytes()==b'untouched server'
        assert pm.undo({'id':a['id'],'confirm':'UNDO UI'},root,lambda:True)['state']=='undone'
        assert all((root/r).read_bytes()==RAW for r in pm.FILES)
def check_apply_confirm():
    with tempfile.TemporaryDirectory() as td:
        root=Path(td);d,m,_=fixture(root)
        rejected(lambda:pm.apply({'id':m['id'],'confirm':'no'},root,d,lambda:True))
        assert all((root/r).read_bytes()==RAW for r in pm.FILES)
def check_offline():
    with tempfile.TemporaryDirectory() as td:
        root=Path(td);d,m,_=fixture(root)
        rejected(lambda:pm.apply({'id':m['id'],'confirm':'APPLY UI'},root,d,lambda:False))
        assert all((root/r).read_bytes()==RAW for r in pm.FILES)
def check_journals():
    with tempfile.TemporaryDirectory() as td:
        root=Path(td);d,m,_=fixture(root)
        q=root/'Server/Resource/PendingSaves';q.mkdir();(q/'pending').write_text('fixture')
        rejected(lambda:pm.apply({'id':m['id'],'confirm':'APPLY UI'},root,d,lambda:True))
def check_stale():
    with tempfile.TemporaryDirectory() as td:
        root=Path(td);d,m,_=fixture(root);(root/pm.FILES[0]).write_bytes(RAW+b'X')
        rejected(lambda:pm.apply({'id':m['id'],'confirm':'APPLY UI'},root,d,lambda:True))
        assert (root/pm.FILES[1]).read_bytes()==RAW
def check_tampered():
    with tempfile.TemporaryDirectory() as td:
        root=Path(td);d,m,out=fixture(root)
        (d/m['id']/'files'/pm.FILES[0]).write_bytes(out+b'X')
        rejected(lambda:pm.apply({'id':m['id'],'confirm':'APPLY UI'},root,d,lambda:True))
def check_wrong_kind():
    with tempfile.TemporaryDirectory() as td:
        root=Path(td);d,m,_=fixture(root);p=d/m['id']/'manifest.json'
        m['kind']='Generic text';p.write_text(json.dumps(m),encoding='utf-8')
        rejected(lambda:pm.apply({'id':m['id'],'confirm':'APPLY UI'},root,d,lambda:True))
def check_blocked():
    with tempfile.TemporaryDirectory() as td:
        root=Path(td);d,m,_=fixture(root);p=pm.state_dir(root)/'0123456789abcdef';p.mkdir(parents=True)
        (p/'transaction.json').write_text('{"state":"prepared","id":"0123456789abcdef"}',encoding='utf-8')
        rejected(lambda:pm.apply({'id':m['id'],'confirm':'APPLY UI'},root,d,lambda:True))
def check_undo_stale():
    with tempfile.TemporaryDirectory() as td:
        root=Path(td);d,m,out=fixture(root)
        a=pm.apply({'id':m['id'],'confirm':'APPLY UI'},root,d,lambda:True)
        (root/pm.FILES[0]).write_bytes(out+b'X')
        rejected(lambda:pm.undo({'id':a['id'],'confirm':'UNDO UI'},root,lambda:True))
        assert (root/pm.FILES[1]).read_bytes()==out
def check_undo_offline():
    with tempfile.TemporaryDirectory() as td:
        root=Path(td);d,m,out=fixture(root)
        a=pm.apply({'id':m['id'],'confirm':'APPLY UI'},root,d,lambda:True)
        rejected(lambda:pm.undo({'id':a['id'],'confirm':'UNDO UI'},root,lambda:False))
        assert all((root/r).read_bytes()==out for r in pm.FILES)
def check_texture():
    def png(color,dims=(16,16)):
        b=io.BytesIO();Image.new('RGBA',dims,color).save(b,'PNG');return b.getvalue()
    with tempfile.TemporaryDirectory() as td:
        root=Path(td);p=root/'Client/fixture.png';p.parent.mkdir()
        old=png((1,2,3,255));new=png((4,5,6,255));p.write_bytes(old)
        c=ws.Catalog(root);c.refresh();data={'id':'Client/fixture.png','sha256':nu.sha(old),'base64':base64.b64encode(new).decode()}
        m=ae.draft(c,data,drafts=root/'drafts')
        assert m['kind']=='Native asset replacement' and p.read_bytes()==old
        assert (root/'drafts'/m['id']/'files'/data['id']).read_bytes()==new
        rejected(lambda:ae.draft(c,{**data,'base64':base64.b64encode(png((1,2,3,255),(20,16))).decode()},drafts=root/'drafts'))
        rejected(lambda:ae.draft(c,{**data,'sha256':'0'*64},drafts=root/'drafts'))
def check_wav():
    def pcm(rate,amplitude,frames=20):
        b=io.BytesIO()
        with wave.open(b,'wb') as w:
            w.setnchannels(1);w.setsampwidth(2);w.setframerate(rate);w.writeframes(struct.pack('<h',amplitude)*frames)
        return b.getvalue()
    with tempfile.TemporaryDirectory() as td:
        root=Path(td);p=root/'Client/fixture.wav';p.parent.mkdir();old=pcm(22050,0);p.write_bytes(old)
        c=ws.Catalog(root);c.refresh();data={'id':'Client/fixture.wav','sha256':nu.sha(old),'base64':base64.b64encode(pcm(22050,800,40)).decode()}
        assert ae.draft(c,data,drafts=root/'drafts')['validation']['format_checked']
        rejected(lambda:ae.draft(c,{**data,'base64':base64.b64encode(pcm(44100,1)).decode()},drafts=root/'drafts'))
        assert p.read_bytes()==old
def check_skill_list():
    assert sk.list_rows('skills')['total']==157
    assert sk.list_rows('skill-levels')['total']==2176
    f=sk.inspect('skill-levels','SA_CLEANHIT_L01')['fields']
    assert any(x['label']=='dwComboSkillTime' and x['editable'] and x['value']==600 for x in f)
def check_skill_guard():
    rec=sk.inspect('skill-levels','SA_CLEANHIT_L01')
    data={'table':'skill-levels','id':rec['id'],'sha256':rec['sha256']}
    rejected(lambda:sk.draft({**data,'changes':{'dwSkillLvl':2}}))
    rejected(lambda:sk.draft({**data,'changes':{'dwComboSkillTime':True}}))
    rejected(lambda:sk.draft({**data,'changes':{'dwAbilityMin':1000,'dwAtkAbilityMax':1}}))
    rejected(lambda:sk.draft({**data,'changes':{'dwProbability':20}}))
def check_skill_draft():
    rec=sk.inspect('skill-levels','SA_CLEANHIT_L01');raw=(ROOT/'Client/propSkillAdd.csv').read_bytes()
    with tempfile.TemporaryDirectory() as td:
        d=Path(td);m=sk.draft({'table':'skill-levels','id':rec['id'],'sha256':rec['sha256'],'changes':{'dwComboSkillTime':601}},drafts=d)
        assert len(m['files'])==3
        for r in m['files']:
            p=d/m['id']/'files'/r['path'];edited=p.read_bytes()
            assert edited!=raw and (ROOT/r['path']).read_bytes()==raw
            assert nu.sha(edited)==r['after']
def check_ui_nonlayout_bytes():
    a=LAYOUT.apps[0];new,_=LAYOUT.patch([{'key':a['key'],'title':'Fixture 3'}])
    assert pm.validate_pair(RAW,new)
    rejected(lambda:pm.validate_pair(RAW,new+b'X'))
checks=[check_apply_undo,check_apply_confirm,check_offline,check_journals,check_stale,check_tampered,check_wrong_kind,check_blocked,check_undo_stale,check_undo_offline,check_texture,check_wav,check_skill_list,check_skill_guard,check_skill_draft,check_ui_nonlayout_bytes]
if __name__=='__main__':
    def run(f):
        f();return f.__name__
    with concurrent.futures.ThreadPoolExecutor(max_workers=16) as pool:
        for x in pool.map(run,checks):print('PASS',x,flush=True)
    assert all((ROOT/r).read_bytes()==RAW for r in pm.FILES)
    print('16/16 upgrade checks passed. Active UI files unchanged.',flush=True)
