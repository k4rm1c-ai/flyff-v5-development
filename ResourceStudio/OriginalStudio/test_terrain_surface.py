"""Native surface regression and recovery fixtures; no active writes."""
import tempfile,unittest,struct,json,shutil
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent.parent))
import native_world_surface as s,native_world_scene as ns,workspace as ws,promotion as pm,release_review as rr
from native_ui import sha
ROOT=ws.ROOT
REL='Client/World/WdMadrigal/WdMadrigal13-06.lnd'
SERVER='Server/Resource/'+REL[7:]
RAW=(ROOT/REL).read_bytes()
CAT=s.texture_catalog(ROOT)
T,LAYERS,TAIL,COUNTS=s.sections(RAW)
IDX=next(k for k in range(256) if 0<k%16<15 and 0<k//16<15 and struct.unpack_from('<i',LAYERS[0],2+4*k)[0])
X,Z=IDX%16*8+4,IDX//16*8+4
TEX=next(t for t in CAT['textures'] if t['id'] not in T['texture_ids'])
ADD={'operation':'add_layer','texture_id':TEX['id'],'catalog_sha256':CAT['catalog_sha256'],'texture_sha256':TEX['sha256']}
BLEND={'operation':'blend','layer':len(LAYERS),'x':X,'z':Z,'radius':3,'strength':100,'value':255}
TINT={'operation':'tint','layer':0,'x':X,'z':Z,'radius':0,'strength':100,'value':[150,120,100]}
WATER={'operation':'water','x':7,'z':7,'height':110,'type':2}
OPS=[ADD,BLEND,TINT,WATER]
def fixture(root,operations=OPS):
    paths=[REL,SERVER]+s.dependencies(ROOT,operations)
    for rel in paths:
        p=root/rel;p.parent.mkdir(parents=True,exist_ok=True);shutil.copyfile(ROOT/rel if rel not in (REL,SERVER) else ROOT/REL,p)
    c=ws.Catalog(root)
    for rel in paths:
        p=root/rel;c.byid[rel]=c._row(rel,p.stat())
    return c
class SurfaceTests(unittest.TestCase):
    def test_catalog_available(self):
        self.assertGreaterEqual(len(CAT['textures']),100)
        self.assertEqual(len({r['id'] for r in CAT['textures']}),len(CAT['textures']))
        self.assertEqual(len(s.dependencies(ROOT,[ADD])),2)
    def test_exact_tint_channels(self):
        out,m=s.patch(RAW,[TINT],ROOT);at=s.START+s.LM+(Z*128+X)*4
        self.assertEqual(out[at:at+3],bytes((100,120,150)))
        self.assertEqual(out[:at]+out[at+3:],RAW[:at]+RAW[at+3:])
        self.assertTrue(m['height_collision_land_attributes_preserved'])
    def test_water_exact_bytes(self):
        out,m=s.patch(RAW,[WATER],ROOT);at=s.BASE+(7*16+7)*2
        self.assertEqual(out[at:at+2],bytes((110,2)))
        self.assertEqual(out[:at]+out[at+2:],RAW[:at]+RAW[at+2:])
        self.assertEqual(m['water_edits'],1)
    def test_new_overlay_preserves_every_other_section(self):
        out,m=s.patch(RAW,[ADD,BLEND],ROOT);t,l,tail,c=s.sections(out)
        self.assertEqual(l[:-1],LAYERS);self.assertEqual(out[:s.COUNT],RAW[:s.COUNT]);self.assertEqual(tail,TAIL);self.assertEqual(c,COUNTS)
        self.assertEqual(t['texture_ids'],T['texture_ids']+[TEX['id']])
        self.assertEqual(l[-1][s.LM+(Z*128+X)*4+3],255)
        self.assertGreater(m['activated_patches'],0)
        self.assertTrue(all(l[-1][s.LM+(z*128+x)*4+3]==0 for z in (0,127) for x in range(128)))
    def test_base_opacity_does_not_fake_blending(self):
        with self.assertRaises(ValueError):s.patch(RAW,[{**BLEND,'layer':0}],ROOT)
        for bad in ([{**ADD,'texture_sha256':'0'*64},BLEND],[{**ADD,'catalog_sha256':'0'*64},BLEND],[ADD],[{**BLEND,'x':0}],[{**WATER,'height':256}],[{**WATER,'type':3}],[{**TINT,'value':[0,0,256]}]):
            with self.assertRaises(ValueError):s.patch(RAW,bad,ROOT)
    def test_paired_preview_apply_undo(self):
        with tempfile.TemporaryDirectory() as td:
            root=Path(td);cat=fixture(root);drafts=root/'drafts'
            req={'id':REL,'sha256':sha(RAW),'changes':OPS};m=s.draft(cat,req,drafts=drafts)
            self.assertEqual(m['kind'],s.KIND)
            q=pm.preview({'id':m['id']},root,drafts)
            self.assertEqual(q['change_count'],3)
            self.assertEqual({x['field'] for x in q['changes']},{'Texture layer added','Surface changes','Height/type byte'})
            self.assertEqual((root/REL).read_bytes(),RAW)
            tx=pm.apply_transaction({'id':m['id'],'confirm':'APPLY RESOURCE','review_sha256':q['review_sha256']},root,drafts,lambda:True)
            self.assertEqual(tx['state'],'applied');self.assertEqual((root/REL).read_bytes(),(root/SERVER).read_bytes())
            pm.undo_transaction({'id':tx['id'],'confirm':'UNDO RESOURCE'},root,lambda:True)
            self.assertEqual((root/REL).read_bytes(),RAW);self.assertEqual((root/SERVER).read_bytes(),RAW)
    def test_dependency_and_forged_payload_rejected(self):
        with tempfile.TemporaryDirectory() as td:
            root=Path(td);cat=fixture(root);drafts=root/'drafts';m=s.draft(cat,{'id':REL,'sha256':sha(RAW),'changes':OPS},drafts=drafts)
            tex=root/s.dependencies(root,OPS)[1] if s.dependencies(root,OPS)[1]!=s.CATALOG else root/s.dependencies(root,OPS)[0]
            old=tex.read_bytes();tex.write_bytes(old+b'x')
            with self.assertRaises(ValueError):pm.preview({'id':m['id']},root,drafts)
            tex.write_bytes(old)
            for row in m['files']:
                p=drafts/m['id']/'files'/row['path'];raw=bytearray(p.read_bytes());raw[12]^=1;p.write_bytes(raw);row['after']=sha(raw)
            (drafts/m['id']/'manifest.json').write_text(json.dumps(m),encoding='utf-8')
            with self.assertRaises(ValueError):pm.preview({'id':m['id']},root,drafts)
            self.assertEqual((root/REL).read_bytes(),RAW)
    def test_interrupted_apply_recovery(self):
        with tempfile.TemporaryDirectory() as td:
            root=Path(td);cat=fixture(root);drafts=root/'drafts';m=s.draft(cat,{'id':REL,'sha256':sha(RAW),'changes':OPS},drafts=drafts)
            q=pm.preview({'id':m['id']},root,drafts);tx=pm.apply_transaction({'id':m['id'],'confirm':'APPLY RESOURCE','review_sha256':q['review_sha256']},root,drafts,lambda:True)
            tx['state']='prepared';pm.record(pm.state_dir(root)/tx['id'],tx);(root/REL).write_bytes(RAW)
            p=rr.recovery_preview({'id':tx['id']},root)
            self.assertEqual(p['restored_state'],'rolled_back')
            self.assertEqual({f['current_version'] for f in p['files']},{'Before','After'})
            r=rr.recover({'id':tx['id'],'review_sha256':p['review_sha256'],'confirm':'RECOVER RESOURCE'},root,lambda:True)
            self.assertTrue(r['verified']);self.assertEqual((root/REL).read_bytes(),RAW);self.assertEqual((root/SERVER).read_bytes(),RAW)
if __name__=='__main__':unittest.main(verbosity=2)
