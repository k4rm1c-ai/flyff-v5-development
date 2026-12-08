"""New-world creation, review and ZIP fixtures. Never register a live world."""
import base64,io,json,struct,sys,tempfile,unittest,zipfile
from pathlib import Path
from unittest.mock import patch
sys.path.insert(0,str(Path(__file__).resolve().parent.parent))
import native_world_create as c,native_world_surface as surface,native_world_scene as scene
import native_world as nw,native_placement as placement,promotion as pm,workspace as ws,coordinated_release as cr
from native_ui import sha
from PIL import Image
ROOT=ws.ROOT
CAT=surface.texture_catalog(ROOT)
TEX=next(t for t in CAT['textures'] if t['id']==0)
REQ={'name':'WdStudioQA01','tiles_x':2,'tiles_z':2,'texture_id':0,'catalog_sha256':CAT['catalog_sha256'],
     'texture_sha256':TEX['sha256'],'base_height':100,'relief':20,'water_level':100,'indoor':False,'fly':False}

def put(root,rel,raw):
    p=root/rel;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(raw);return p

def fixture(root):
    deps=c.validate(ROOT,REQ)['dependencies']
    for rel in deps:put(root,rel,(ROOT/rel).read_bytes())
    return root/'drafts'

class WorldCreationTests(unittest.TestCase):
    def test_generated_native_files_and_seams(self):
        files,rows,meta,tiles=c.plan(REQ,ROOT)
        self.assertEqual(meta['world_size'],[1024,1024])
        self.assertEqual(meta['tile_count'],4);self.assertEqual(meta['native_file_count'],14)
        self.assertEqual(meta['shared_seams_verified'],4)
        self.assertEqual((meta['height_min'],meta['height_max']),(80.,120.))
        self.assertGreater(meta['water_patches'],0);self.assertLess(meta['water_patches'],1024)
        self.assertTrue(all(r['before'] is None and r['creation'] for r in rows))
        self.assertFalse(meta['world_id_assigned']);self.assertFalse(meta['deployment_supported'])
        pairs=dict(files)
        for rel,b in files[:7]:
            self.assertEqual(pairs['Server/Resource/'+rel[7:]],b)
        for (x,z),raw in tiles.items():
            t,objs,n=scene.parse(raw)
            self.assertEqual((t['tile_x'],t['tile_z'],t['version']),(x,z,3))
            self.assertEqual(t['texture_ids'],[0]);self.assertFalse(any(t['flags']))
            self.assertEqual(objs,[]);self.assertEqual(n,[0,0])
            self.assertEqual(struct.unpack_from('<256i',raw,scene.BASE+769+2),(1,)*256)
            a=struct.unpack_from('<16641f',raw,12)
            if x==0:
                b=struct.unpack_from('<16641f',tiles[1,z],12)
                self.assertEqual([a[i*129+128] for i in range(129)],[b[i*129] for i in range(129)])
            if z==0:
                b=struct.unpack_from('<16641f',tiles[x,1],12)
                self.assertEqual(a[-129:],b[:129])
    def test_flat_dry_indoor_and_empty_scripts(self):
        q={**REQ,'tiles_x':1,'tiles_z':1,'base_height':90,'relief':0,'water_level':None,'indoor':True}
        files,rows,m,tiles=c.plan(q,ROOT)
        self.assertEqual(m['native_file_count'],8);self.assertEqual(m['shared_seams_verified'],0)
        self.assertEqual(m['water_patches'],0);self.assertEqual((m['height_min'],m['height_max']),(90.,90.))
        d=dict(files);p='Client/World/WdStudioQA01/WdStudioQA01'
        self.assertEqual(placement.parse(d[p+'.dyo']),[])
        self.assertEqual(nw.Regions(d[p+'.rgn']).rows,[])
        self.assertIn(b'size 1, 1\r\nindoor 1',d[p+'.wld']);self.assertIn(b'fly 0\r\n',d[p+'.wld'])
        self.assertIn(b'revival 0 ""',d[p+'.wld'])
        self.assertEqual(tiles[0,0][scene.BASE:scene.BASE+768],bytes(768))
    def test_preview_deterministic_and_png(self):
        p=c.preview(REQ,ROOT);q=c.preview(REQ,ROOT)
        self.assertEqual(p['plan_sha256'],q['plan_sha256']);self.assertEqual(p['image'],q['image'])
        with Image.open(io.BytesIO(base64.b64decode(p['image']))) as im:self.assertEqual(im.size,(128,128))
        self.assertEqual(p['static_objects'],0);self.assertEqual(p['dynamic_objects'],0);self.assertEqual(p['spawn_regions'],0)
        self.assertNotEqual(c.preview({**REQ,'water_level':None},ROOT)['plan_sha256'],p['plan_sha256'])
    def test_review_and_exact_zip_no_install(self):
        with tempfile.TemporaryDirectory() as td:
            root=Path(td);drafts=fixture(root);preview=c.preview(REQ,root)
            doc=c.draft({'request':REQ,'plan_sha256':preview['plan_sha256']},root,drafts=drafts)
            self.assertEqual(doc['kind'],c.KIND);self.assertFalse(doc['runtime_modified'])
            folder=drafts/doc['id'];files,meta=c.verify_review(root,folder,doc)
            with patch.object(ws,'ROOT',root),patch.object(ws,'DRAFTS',drafts):
                review=ws.review_draft(doc['id'])
                self.assertEqual(len(review['files']),14)
                self.assertTrue(all(f['before']=='Absent (new file)' and not f['stale'] for f in review['files']))
            raw,name=c.archive(doc['id'],root,drafts=drafts)
            self.assertEqual(name,REQ['name'])
            with zipfile.ZipFile(io.BytesIO(raw)) as z:
                self.assertEqual(set(z.namelist()),{p for p,_ in files}|{'manifest.json','REGISTRATION-REVIEW.txt'})
                self.assertEqual(z.testzip(),None)
                for p,b in files:self.assertEqual(z.read(p),b)
                m=json.loads(z.read('manifest.json'));self.assertEqual(m['files'],doc['files'])
                self.assertFalse(m['validation']['world_id_assigned'])
                self.assertIn(b'No numeric world ID assigned.',z.read('REGISTRATION-REVIEW.txt'))
            with self.assertRaises(ValueError):pm.preview({'id':doc['id']},root,drafts)
            with self.assertRaises(ValueError):cr.resource_bundle(root,drafts,[doc['id']])
            self.assertNotIn(c.KIND,pm.SUPPORTED)
            self.assertFalse((root/'Client/World'/REQ['name']).exists())
            self.assertFalse((root/'Server/Resource/World'/REQ['name']).exists())
    def test_invalid_and_reserved_requests(self):
        invalid=[{'name':'../WdTest'},{'name':'WdMadrigal'},{'name':'WdTest'},{'name':'WdSecretWorld'},
                 {'name':'WdA'},{'tiles_x':9},{'tiles_z':0},{'tiles_x':True},{'relief':81},
                 {'base_height':10},{'water_level':256},{'water_level':False},{'indoor':1},
                 {'indoor':True,'fly':True},{'texture_sha256':'0'*64},{'catalog_sha256':'0'*64},{'texture_id':65535}]
        for overrides in invalid:
            with self.subTest(overrides=overrides),self.assertRaises(ValueError):c.plan({**REQ,**overrides},ROOT)
    def test_name_collision_and_stale_preview(self):
        with tempfile.TemporaryDirectory() as td:
            root=Path(td);drafts=fixture(root);p=c.preview(REQ,root)
            with self.assertRaises(ValueError):c.draft({'request':REQ,'plan_sha256':'0'*64},root,drafts=drafts)
            target=root/'Server/Resource/World'/REQ['name'].lower();target.mkdir(parents=True)
            with self.assertRaisesRegex(ValueError,'already exists'):c.draft({'request':REQ,'plan_sha256':p['plan_sha256']},root,drafts=drafts)
            self.assertFalse(drafts.exists())
    def test_changed_dependencies_and_forged_payload(self):
        with tempfile.TemporaryDirectory() as td:
            root=Path(td);drafts=fixture(root);p=c.preview(REQ,root)
            doc=c.draft({'request':REQ,'plan_sha256':p['plan_sha256']},root,drafts=drafts)
            folder=drafts/doc['id'];reg=root/c.REGISTRY[1];old=reg.read_bytes();reg.write_bytes(old+b'\r\n')
            with self.assertRaisesRegex(ValueError,'fingerprint changed'):c.archive(doc['id'],root,drafts=drafts)
            reg.write_bytes(old)
            row=next(r for r in doc['files'] if r['path'].endswith('.lnd'))
            asset=folder/'files'/row['path'];raw=bytearray(asset.read_bytes());raw[12]^=1;asset.write_bytes(raw);row['after']=sha(raw)
            (folder/'manifest.json').write_text(json.dumps(doc),encoding='utf-8')
            with self.assertRaises(ValueError):c.archive(doc['id'],root,drafts=drafts)
if __name__=='__main__':unittest.main(verbosity=2)
