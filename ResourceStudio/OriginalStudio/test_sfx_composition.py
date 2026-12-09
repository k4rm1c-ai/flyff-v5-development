"""Native SFX composition exact-byte and paired recovery tests."""
import sys,unittest,tempfile,json,struct,shutil
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent.parent))
import workspace as w,native_motion_fx as f,native_sfx_composition as c,promotion as pm,release_review as rr
from native_ui import sha
ROOT=w.ROOT
REL='Client/SFX/cure.sfx'
RAW=(ROOT/REL).read_bytes()
DONOR='Client/SFX/hit.sfx'
OPS=[{'operation':'retarget','part':0,'asset':'hit1.dds','frames':1},
     {'operation':'create_billboard','asset':'increase_mark.dds','frames':1,'duration':30},
     {'operation':'merge','source':DONOR,'source_sha256':sha((ROOT/DONOR).read_bytes()),'parts':[0]}]
def fixture(root,ops=OPS):
    _,m=c.compose(ROOT,REL,RAW,ops)
    paths=[REL,'Server/Resource/'+REL[7:]]
    for rel in paths:
        p=root/rel;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(RAW)
    for rel in m['dependencies']:
        p=root/rel;p.parent.mkdir(parents=True,exist_ok=True);shutil.copyfile(ROOT/rel,p)
    return w.Catalog(root),paths,root/'drafts'
def request(cat,ops=OPS):
    p=c.preview(cat,{'id':REL,'sha256':sha(RAW),'changes':ops})
    return {'id':REL,'sha256':sha(RAW),'changes':p['changes']},p
class CompositionTests(unittest.TestCase):
    def test_exact_retarget_fresh_part_and_merge(self):
        out,m=c.compose(ROOT,REL,RAW,OPS);a=f.sfx(RAW);b=f.sfx(out)
        self.assertEqual((m['parts_before'],m['parts_after']), (8,10))
        self.assertEqual(b['parts'][0]['texture'],'hit1.dds')
        self.assertEqual(b['parts'][0]['name'],'hit1.dds')
        self.assertEqual(out[b['parts'][0]['key_count_offset']:b['parts'][0]['part_end']],RAW[a['parts'][0]['key_count_offset']:a['parts'][0]['part_end']])
        for x,y in zip(a['parts'][1:],b['parts'][1:8]):self.assertEqual(c.payload(RAW,x),c.payload(out,y))
        p=b['parts'][8];self.assertEqual(p['kind'],'Billboard');self.assertEqual(p['texture'],'increase_mark.dds');self.assertEqual([k['frame'] for k in p['keys']],[0,30]);self.assertEqual([k['alpha'] for k in p['keys']],[255,0])
        donor,doc=c.effect(ROOT,DONOR);self.assertEqual(c.payload(out,b['parts'][9]),c.payload(donor,doc['parts'][0]))
        self.assertEqual(len(m['dependencies']),3)
    def test_version_specific_merge(self):
        for a,b in [('cure.sfx','hit.sfx'),('sfx_effevefireshower01.sfx','sfx_effevemagicbomb01.sfx'),('obj_bu01.sfx','obj_clouds01.sfx'),('sfx_effchrrocket02.sfx','sfx_level03.sfx')]:
            rel='Client/SFX/'+a;dr='Client/SFX/'+b;raw,doc=c.effect(ROOT,rel);source,ds=c.effect(ROOT,dr)
            ops=[{'operation':'create_billboard','asset':'hit1.dds','frames':1,'duration':45},{'operation':'merge','source':dr,'source_sha256':sha(source),'parts':[0]}]
            out,meta=c.compose(ROOT,rel,raw,ops);after=f.sfx(out)
            self.assertEqual(after['format'],doc['format'])
            self.assertEqual(after['part_count'],doc['part_count']+2)
            self.assertEqual(c.payload(out,after['parts'][-1]),c.payload(source,ds['parts'][0]))
            self.assertEqual(c.payload(out,after['parts'][0]),c.payload(raw,doc['parts'][0]))
            if doc['format'] in ('SFX0.2','SFX0.3'):self.assertEqual(after['parts'][-2]['name'],'Studio Billboard')
    def test_modern_particle_retarget_preserves_name_and_emitter(self):
        rel='Client/SFX/obj_clouds01.sfx';raw,d=c.effect(ROOT,rel);p=next(p for p in d['parts'] if p['kind']=='Particle')
        out,_=c.compose(ROOT,rel,raw,[{'operation':'retarget','part':p['index'],'asset':'hit1.dds','frames':1}]);q=f.sfx(out)['parts'][p['index']]
        self.assertEqual(q['name'],p['name']);self.assertEqual(q['particle'],p['particle']);self.assertEqual(q['texture'],'hit1.dds')
        self.assertEqual(raw[p['key_count_offset']:p['part_end']],out[q['key_count_offset']:q['part_end']])
    def test_sequence_and_mesh_dependencies(self):
        # Native sequence resolver uses the final two digits, not a guessed suffix.
        with tempfile.TemporaryDirectory() as td:
            root=Path(td);p=root/'Client/SFX/Texture';p.mkdir(parents=True)
            raw=(ROOT/'Client/SFX/Texture/hit1.dds').read_bytes()
            for n in ('qa01.dds','qa02.dds'):(p/n).write_bytes(raw)
            dep={};c.assets(root,'Billboard','qa01.dds',2,dep);self.assertEqual(set(dep),{'Client/SFX/Texture/qa01.dds','Client/SFX/Texture/qa02.dds'})
            with self.assertRaises((ValueError,OSError)):c.assets(root,'Particle','qa01.dds',3,{})
        dep={};c.assets(ROOT,'Mesh','obj_evexmastree.o3d',1,dep)
        self.assertIn('Client/Model/obj_evexmastree.o3d',dep);self.assertTrue(any(p.startswith('Client/Model/Texture/') for p in dep))
    def test_invalid_requests(self):
        modern='Client/SFX/obj_bu01.sfx';modernraw=(ROOT/modern).read_bytes()
        for ops in ([{**OPS[0],'asset':'../hit1.dds'}],[{**OPS[0],'asset':'not_a_real_texture.dds'}],[{**OPS[0],'frames':2}],[{**OPS[0],'asset':'obj_evexmastree.o3d'}],[OPS[0],OPS[0]],[{**OPS[2],'source_sha256':'0'*64}],[{**OPS[2],'parts':[0,0]}],[{**OPS[2],'source':modern,'source_sha256':sha(modernraw)}],[{**OPS[2],'source':REL,'source_sha256':sha(RAW)}],[{**OPS[1],'duration':0}]):
            with self.subTest(ops=ops),self.assertRaises((ValueError,OSError)):c.compose(ROOT,REL,RAW,ops)
    def test_paired_apply_undo_and_recovery(self):
        with tempfile.TemporaryDirectory() as td:
            root=Path(td);cat,paths,drafts=fixture(root);req,p=request(cat);d=c.draft(cat,req,drafts=drafts)
            self.assertEqual(d['kind'],c.KIND);q=pm.preview({'id':d['id']},root,drafts)
            self.assertEqual(q['change_count'],3)
            tx=pm.apply_transaction({'id':d['id'],'confirm':'APPLY RESOURCE','review_sha256':q['review_sha256']},root,drafts,lambda:True)
            self.assertEqual(tx['state'],'applied');self.assertTrue(all(sha((root/p_).read_bytes())==p['preview_sha256'] for p_ in paths))
            pm.undo_transaction({'id':tx['id'],'confirm':'UNDO RESOURCE'},root,lambda:True)
            self.assertTrue(all((root/p_).read_bytes()==RAW for p_ in paths))
            tx=pm.apply_transaction({'id':d['id'],'confirm':'APPLY RESOURCE','review_sha256':q['review_sha256']},root,drafts,lambda:True)
            tx['state']='prepared';pm.record(pm.state_dir(root)/tx['id'],tx);(root/paths[0]).write_bytes(RAW)
            z=rr.recovery_preview({'id':tx['id']},root);rr.recover({'id':tx['id'],'review_sha256':z['review_sha256'],'confirm':'RECOVER RESOURCE'},root,lambda:True)
            self.assertTrue(all((root/p_).read_bytes()==RAW for p_ in paths))
    def test_changed_dependencies_and_tamper_rejected(self):
        with tempfile.TemporaryDirectory() as td:
            root=Path(td);cat,paths,drafts=fixture(root);req,p=request(cat);d=c.draft(cat,req,drafts=drafts)
            target=root/DONOR;old=target.read_bytes();target.write_bytes(old+b'x')
            with self.assertRaises(ValueError):pm.preview({'id':d['id']},root,drafts)
            target.write_bytes(old);tex=root/'Client/SFX/Texture/hit1.dds';old=tex.read_bytes();tex.write_bytes(old+b'x')
            with self.assertRaises(ValueError):c.draft(cat,req,drafts=drafts)
            tex.write_bytes(old)
            folder=drafts/d['id']
            for r in d['files']:
                p_=folder/'files'/r['path'];raw=bytearray(p_.read_bytes());raw[-1]^=1;p_.write_bytes(raw);r['after']=sha(raw)
            (folder/'manifest.json').write_text(json.dumps(d),encoding='utf-8')
            with self.assertRaises(ValueError):pm.preview({'id':d['id']},root,drafts)
            self.assertTrue(all((root/p_).read_bytes()==RAW for p_ in paths))
if __name__=='__main__':unittest.main(verbosity=2)
