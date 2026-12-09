"""Explicit static native materials and imported DDS package tests."""
import base64,io,json,struct,sys,tempfile,unittest,zipfile
from pathlib import Path
from unittest.mock import patch
import numpy as np
from PIL import Image
sys.path.insert(0,str(Path(__file__).resolve().parent.parent))
import native_model_create as c,native_model_materials as mat,native_model as nm,workspace as w
import promotion as pm,coordinated_release as cr
from native_ui import sha
from test_model_create import HIGH,FACES,HEADER,grid_obj,AUTO
ROOT=w.ROOT
NAME='obj_studio_material_qa02'
TEX='tex_studio_material_qa02.dds'
REL='Client/Model/'+NAME+'.o3d'
SERVER='Server/Resource/'+REL[7:]
def png(size=(32,16),alpha=255):
    im=Image.new('RGBA',size)
    im.putdata([(x%256,y%256,(x+y)%256,alpha) for y in range(size[1]) for x in range(size[0])])
    out=io.BytesIO();im.save(out,format='PNG');return out.getvalue()
PNG=png()
MATS=[{'name':'Wood','texture':'aaaa.dds','png':''},{'name':'Stone','texture':TEX,'png':base64.b64encode(PNG).decode()}]
OBJ=HEADER+'\n'.join(v for i,f in enumerate(FACES) for v in ('usemtl '+('Wood' if i%2==0 else 'Stone'),f))+'\n'
REQ={'name':NAME,'texture':'','lods':[OBJ],'collision_mode':'box','collision_obj':'','materials':MATS}
def put(root,rel,b):
    p=root/rel;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(b);return p
def fixture(root,q=REQ):
    _,m,_,_=c.plan(q,ROOT)
    for rel in m['dependencies']:put(root,rel,(ROOT/rel).read_bytes())
    return root/'drafts'
class MaterialTests(unittest.TestCase):
    def test_material_blocks_and_native_geometry(self):
        raw,m,gs,coll,files=c._plan(REQ,ROOT)
        self.assertEqual(len(files),5);self.assertEqual(files[REL],files[SERVER])
        d=nm.parse(raw,NAME+'.o3d',True,0,edit_detail=True)
        o=d['objects'][0]
        self.assertEqual([x['texture'] for x in o['materials']],['aaaa.dds',TEX])
        self.assertEqual(o['blocks'],[{'start':0,'triangles':2,'material':0},{'start':6,'triangles':2,'material':1}])
        self.assertEqual(gs[0]['face_materials'].tolist(),[0,0,1,1])
        c.verify_geometry(raw,o,gs[0]);c.verify_geometry(raw,d['collision'],coll)
        self.assertEqual(m['new_texture_files'],3);self.assertEqual(m['model_file_count'],2)
        self.assertEqual(m['materials'][0]['missing_quality_variants'],[])
        for folder in mat.DIRS:self.assertIn('Client/Model/'+folder+'/aaaa.dds',m['dependencies'])
        self.assertFalse(m['native_engine_verified']);self.assertFalse(m['registered'])
    def test_dds_pixel_quality_variants(self):
        variants=mat.convert_png(PNG)
        with Image.open(io.BytesIO(PNG)) as src:
            for folder,size in zip(mat.DIRS,((32,16),(16,8),(8,4))):
                raw=variants[folder]
                self.assertEqual(raw[:4],b'DDS ');self.assertEqual(len(raw),128+size[0]*size[1]*4)
                with Image.open(io.BytesIO(raw)) as im:
                    self.assertEqual(im.size,size)
                    self.assertEqual(im.convert('RGBA').tobytes(),src.convert('RGBA').resize(size,Image.Resampling.BOX).tobytes())
        for b in (png((17,16)),png((16,16),128),b'invalid image'):
            with self.assertRaises(ValueError):mat.convert_png(b)
    def test_explicit_mapping_guards(self):
        for q in ({**REQ,'lods':[HIGH]}, {**REQ,'lods':[OBJ.replace('usemtl Stone','usemtl Missing')]},
                  {**REQ,'materials':MATS[:1]}, {**REQ,'materials':MATS+[MATS[0]]},
                  {**REQ,'materials':MATS+[{'name':'Unused','texture':'aaaa.dds','png':''}]},
                  {**REQ,'materials':[MATS[0],{**MATS[1],'texture':'aaaa.dds'}]},
                  {**REQ,'materials':[MATS[0],{**MATS[1],'png':'invalid!'}]},
                  {**REQ,'texture':'aaaa.dds'}):
            with self.subTest(q=str(q)[:100]),self.assertRaises(ValueError):c.plan(q,ROOT)
    def test_auto_lod_preserves_material_groups(self):
        # A continuous grid with two material regions. The shared original
        # vertices are split at the material boundary, protecting that seam.
        n=24;lines=grid_obj(n).splitlines();face=0;out=[]
        for line in lines:
            if line.startswith('f '):
                x=(face//2)%n
                out.append('usemtl '+('Wood' if x<n//2 else 'Stone'));face+=1
            out.append(line)
        q={**REQ,'lods':['\n'.join(out)],'collision_mode':'none','lod_generation':AUTO}
        raw,m,gs,_=c.plan(q,ROOT)
        self.assertLess(gs[-1]['triangles'],gs[0]['triangles'])
        self.assertGreater(m['lod_generation']['protection']['split_uv_or_normal_vertices'],0)
        for i,g in enumerate(gs):
            d=nm.parse(raw,NAME+'.o3d',True,i)
            o=d['objects'][i];self.assertEqual({b['material'] for b in o['blocks']},{0,1})
            self.assertEqual(sum(b['triangles'] for b in o['blocks']),g['triangles'])
            self.assertEqual(o['blocks'],mat.blocks(g,2))
    def test_artist_lods_preserve_material_assignments(self):
        medium=HEADER+'usemtl Wood\n'+FACES[0]+'\nusemtl Stone\n'+FACES[1]+'\n'
        low=HEADER+'usemtl Stone\n'+FACES[1]+'\n'
        raw,m,gs,coll=c.plan({**REQ,'lods':[OBJ,medium,low]},ROOT)
        self.assertEqual([g['triangles'] for g in gs],[4,2,1])
        self.assertNotIn('lod_generation',m)
        self.assertEqual(m['model_file_count'],2)
        expected=[[0,0,1,1],[0,1],[1]]
        for i,g in enumerate(gs):
            d=nm.parse(raw,NAME+'.o3d',True,i,edit_detail=True)
            o=next(o for o in d['objects'] if o['group']==i)
            self.assertEqual(g['face_materials'].tolist(),expected[i])
            self.assertEqual([a['texture'] for a in o['materials']],['aaaa.dds',TEX])
            self.assertEqual(o['blocks'],mat.blocks(g,2))
            c.verify_geometry(raw,o,g)
        single,_,original,original_coll=c.plan(REQ,ROOT)
        first=nm.parse(single,NAME+'.o3d',True,0,edit_detail=True)
        d=nm.parse(raw,NAME+'.o3d',True,0,edit_detail=True)
        c.verify_geometry(raw,d['objects'][0],original[0])
        c.verify_geometry(raw,d['collision'],original_coll)
        c.verify_geometry(single,first['collision'],coll)
    def test_review_archive_all_five_files(self):
        with tempfile.TemporaryDirectory() as td:
            root=Path(td);drafts=fixture(root);r=c.preview(REQ,root)
            self.assertEqual(r['wireframes'][0]['materials'],[0,0,1,1])
            d=c.draft({'request':REQ,'plan_sha256':r['plan_sha256']},root,drafts=drafts);folder=drafts/d['id']
            raw,m,payloads=c.verify_payloads(root,folder,d)
            with patch.object(w,'ROOT',root),patch.object(w,'DRAFTS',drafts):
                review=w.review_draft(d['id']);self.assertEqual(len(review['files']),5)
                self.assertTrue(all(x['before']=='Absent (new file)' for x in review['files']))
                self.assertTrue(any('New opaque DDS' in x['diff'] for x in review['files']))
            with zipfile.ZipFile(io.BytesIO(c.archive(d['id'],root,drafts=drafts)[0])) as z:
                self.assertIsNone(z.testzip())
                for r in m['files']:self.assertEqual(z.read(r['path']),payloads[r['path']]);self.assertEqual(sha(z.read(r['path'])),r['after'])
                self.assertEqual(z.read('inputs/textures/'+TEX[:-4]+'.png'),PNG)
                self.assertEqual(json.loads(z.read('inputs/materials.json')),[{k:v for k,v in a.items() if k!='png'} for a in MATS])
                self.assertFalse(any((root/r['path']).exists() for r in m['files']))
            with self.assertRaises(ValueError):pm.preview({'id':d['id']},root,drafts)
            with self.assertRaises(ValueError):cr.resource_bundle(root,drafts,[d['id']])
    def test_stale_variants_conflicts_and_tampered_bytes(self):
        with tempfile.TemporaryDirectory() as td:
            root=Path(td);drafts=fixture(root);p=c.preview(REQ,root);d=c.draft({'request':REQ,'plan_sha256':p['plan_sha256']},root,drafts=drafts)
            existing=root/'Client/Model/TextureLow/aaaa.dds';old=existing.read_bytes();existing.write_bytes(old+b'x')
            with self.assertRaises(ValueError):c.archive(d['id'],root,drafts=drafts)
            existing.write_bytes(old)
            target=put(root,'Client/Model/TextureMid/'+TEX.upper(),b'x')
            with self.assertRaisesRegex(ValueError,'filename already exists'):c.archive(d['id'],root,drafts=drafts)
            target.unlink()
            row=next(r for r in d['files'] if '/TextureLow/' in r['path']);f=drafts/d['id']/'files'/row['path'];b=bytearray(f.read_bytes());b[-1]^=1;f.write_bytes(b)
            with self.assertRaises(ValueError):c.archive(d['id'],root,drafts=drafts)
if __name__=='__main__':unittest.main(verbosity=2)
