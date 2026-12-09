"""Native new-effect creation and verified review ZIP fixtures."""
import io,json,sys,tempfile,unittest,zipfile
from pathlib import Path
from unittest.mock import patch
sys.path.insert(0,str(Path(__file__).resolve().parent.parent))
import native_sfx_create as c,native_motion_fx as fx,native_sfx_composition as comp
import workspace as w,promotion as pm,coordinated_release as cr
from native_ui import sha
from test_sfx_composition import NEW_PARTS
ROOT=w.ROOT
NAME='sfx_studio_qa_new01'
REQ={'name':NAME,'format':'SFX0.2','operations':[{'operation':'create_billboard','asset':'hit1.dds','frames':1,'duration':45},*NEW_PARTS]}
REL='Client/SFX/'+NAME+'.sfx'
def put(root,rel,raw):
    p=root/rel;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(raw);return p
def fixture(root,q=REQ):
    _,_,m=c.plan(q,ROOT)
    for rel in m['all_dependencies']:put(root,rel,(ROOT/rel).read_bytes())
    return root/'drafts'
class NewEffectTests(unittest.TestCase):
    def test_four_native_formats_from_empty_header(self):
        for fmt in c.FORMATS:
            q={**REQ,'format':fmt};files,rows,m=c.plan(q,ROOT)
            self.assertEqual(len(files),1);raw=files[0][1]
            self.assertEqual(fx.sfx(c.empty_header(fmt))['part_count'],0)
            d=fx.sfx(raw);self.assertEqual(d['format'],fmt)
            self.assertEqual([x['kind'] for x in d['parts']],['Billboard','Particle','Mesh','Custom mesh'])
            self.assertEqual(d['key_count'],8);self.assertEqual(m['max_frame'],45)
            self.assertEqual(rows,[{'path':REL,'before':None,'after':sha(raw),'bytes':len(raw),'creation':True}])
            self.assertEqual(len(m['registry_dependencies']),9);self.assertFalse(m['registered'])
            self.assertFalse(m['numeric_id_assigned']);self.assertFalse(m['deployment_supported'])
            self.assertEqual(m['symbol_proposal'],'XI_STUDIO_QA_NEW01')
    def test_compatible_donor_to_fresh_effect(self):
        rel='Client/SFX/obj_clouds01.sfx';raw,d=comp.effect(ROOT,rel)
        q={**REQ,'operations':[{'operation':'merge','source':rel,'source_sha256':sha(raw),'parts':[0]}]}
        files,rows,m=c.plan(q,ROOT);out=files[0][1];p=fx.sfx(out)
        self.assertEqual(p['part_count'],1);self.assertEqual(comp.payload(out,p['parts'][0]),comp.payload(raw,d['parts'][0]))
        self.assertEqual(m['dependencies'][rel],sha(raw))
        with self.assertRaises(ValueError):c.plan({**q,'format':'SFX0.3'},ROOT)
    def test_exact_new_effect_playback(self):
        m=c.preview(REQ,ROOT);p=c.prepare(w.Catalog(ROOT),REQ)
        self.assertEqual(p['mode'],'new-effect');self.assertEqual(p['preview_sha256'],m['preview_sha256'])
        self.assertEqual(p['plan_sha256'],m['plan_sha256']);self.assertEqual(p['max_frame'],45)
        self.assertEqual(p['parts'][1]['particle']['create_count'],8)
        self.assertEqual(p['meshes']['obj_aaaa.o3d']['triangles'],88);self.assertFalse(p['runtime_modified'])
    def test_existing_and_invalid_targets(self):
        for q in ({**REQ,'name':'sfx_HitMiss01'},{**REQ,'name':'../sfx_qa'},{**REQ,'name':'sfx_qa.sfx'},{**REQ,'format':'SFX0.4'},{**REQ,'operations':[]},{**REQ,'operations':[{'operation':'retarget','part':0,'asset':'hit1.dds','frames':1}]}):
            with self.subTest(q=q),self.assertRaises(ValueError):c.plan(q,ROOT)
    def test_reserved_registry_and_case_insensitive_file_collision(self):
        with tempfile.TemporaryDirectory() as td:
            root=Path(td);fixture(root)
            p=root/'Client/mdlDyna.inc';old=p.read_bytes();t,enc,bom=w.decode_text(old)
            p.write_bytes(bom+(t+'\r\n// "'+NAME+'" XI_UNUSED MODELTYPE_SFX ""\r\n').encode(enc))
            with self.assertRaisesRegex(ValueError,'registered or reserved'):c.preview(REQ,root)
            p.write_bytes(old)
            p=root/'Source/resource/defineObj.h';old=p.read_bytes();t,enc,bom=w.decode_text(old)
            p.write_bytes(bom+(t+'\r\n// #define XI_STUDIO_QA_NEW01 9999\r\n').encode(enc))
            with self.assertRaisesRegex(ValueError,'symbol already reserved'):c.preview(REQ,root)
            p.write_bytes(old)
            put(root,'Server/Resource/SFX/'+NAME.upper()+'.SFX',b'x')
            with self.assertRaisesRegex(ValueError,'already exists'):c.preview(REQ,root)
    def test_saved_review_and_verified_archive(self):
        with tempfile.TemporaryDirectory() as td:
            root=Path(td);drafts=fixture(root);p=c.preview(REQ,root)
            d=c.draft({'request':REQ,'plan_sha256':p['plan_sha256']},root,drafts=drafts)
            self.assertEqual(d['kind'],c.KIND);self.assertEqual(d['files'],p['files'])
            folder=drafts/d['id'];files,meta=c.verify_review(root,folder,d)
            with patch.object(w,'ROOT',root),patch.object(w,'DRAFTS',drafts):
                q=w.review_draft(d['id']);self.assertEqual(q['files'][0]['before'],'Absent (new file)')
                self.assertFalse(q['files'][0]['stale'])
            raw,name=c.archive(d['id'],root,drafts=drafts);self.assertEqual(name,NAME)
            with zipfile.ZipFile(io.BytesIO(raw)) as z:
                self.assertIsNone(z.testzip());self.assertEqual(set(z.namelist()),{REL,'manifest.json','REGISTRATION-REVIEW.txt'})
                self.assertEqual(z.read(REL),files[0][1])
                self.assertEqual(sha(z.read(REL)),p['preview_sha256'])
                m=json.loads(z.read('manifest.json'));self.assertFalse(m['validation']['numeric_id_assigned'])
                self.assertIn(b'No numeric ID assigned',z.read('REGISTRATION-REVIEW.txt'))
            self.assertNotIn(c.KIND,pm.SUPPORTED)
            with self.assertRaises(ValueError):pm.preview({'id':d['id']},root,drafts)
            with self.assertRaises(ValueError):cr.resource_bundle(root,drafts,[d['id']])
            self.assertFalse((root/REL).exists())
    def test_stale_plans_dependencies_and_forged_payload(self):
        with tempfile.TemporaryDirectory() as td:
            root=Path(td);drafts=fixture(root);p=c.preview(REQ,root);request={'request':REQ,'plan_sha256':p['plan_sha256']}
            with self.assertRaises(ValueError):c.draft({**request,'plan_sha256':'0'*64},root,drafts=drafts)
            d=c.draft(request,root,drafts=drafts)
            for rel in ('Client/mdlDyna.inc','Client/SFX/Texture/hit1.dds'):
                target=root/rel;old=target.read_bytes();target.write_bytes(old+b'\r\n')
                with self.assertRaises(ValueError):c.archive(d['id'],root,drafts=drafts)
                target.write_bytes(old)
            target=put(root,REL,b'x')
            with self.assertRaises(ValueError):c.archive(d['id'],root,drafts=drafts)
            target.unlink()
            folder=drafts/d['id'];asset=folder/'files'/REL;raw=bytearray(asset.read_bytes());raw[-1]^=1;asset.write_bytes(raw)
            d['files'][0]['after']=sha(raw);(folder/'manifest.json').write_text(json.dumps(d),encoding='utf-8')
            with self.assertRaises(ValueError):c.archive(d['id'],root,drafts=drafts)
            self.assertFalse((root/REL).exists())
if __name__=='__main__':unittest.main(verbosity=2)
