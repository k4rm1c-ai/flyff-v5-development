"""Independent static OBJ-to-O3D creation and exact review package fixtures."""
import io,json,sys,tempfile,unittest,zipfile,struct
from pathlib import Path
from unittest.mock import patch
import numpy as np
sys.path.insert(0,str(Path(__file__).resolve().parent.parent))
import native_model_create as c,native_model as nm,native_model_exchange as ex
import workspace as w,promotion as pm,coordinated_release as cr
from native_ui import sha
ROOT=w.ROOT
NAME='obj_studio_qa_new01'
REL='Client/Model/'+NAME+'.o3d'
SERVER='Server/Resource/'+REL[7:]
# Separate UV references and explicit normal, plus generated normals.
HEADER='v 0 0 0\nv 1 0 0\nv 0 1 0\nv 0 0 1\nvt 0 0\nvt 1 0\nvt 0 1\nvt .25 .5\nvn 0 0 -1\n'
FACES=['f 1/1/1 3/3/1 2/2/1','f 1/4 2/2 4/3','f 1/1 4/2 3/3','f 2/1 3/2 4/3']
HIGH=HEADER+'\n'.join(FACES)+'\n'
MID=HEADER+'\n'.join(FACES[:3])+'\n'
LOW=HEADER+'\n'.join(FACES[:2])+'\n'
COLL='v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 3 2\n'
REQ={'name':NAME,'texture':'aaaa.dds','lods':[HIGH,MID,LOW],'collision_mode':'box','collision_obj':''}
def put(root,rel,raw):
    p=root/rel;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(raw);return p
def fixture(root):
    for rel in c.plan(REQ,ROOT)[1]['dependencies']:put(root,rel,(ROOT/rel).read_bytes())
    return root/'drafts'
def grid_obj(n,split=False,fold=False):
    rows=[f'v {x} {y} {max(0,x-n//2)*2 if fold else 0}' for y in range(n+1) for x in range(n+1)]
    rows += [f'vt {x/n:.9f} {y/n:.9f}' for y in range(n+1) for x in range(n+1)]
    count=(n+1)**2
    if split:rows += [f'vt {2+x/n:.9f} {y/n:.9f}' for y in range(n+1) for x in range(n+1)]
    rows.append('vn 0 0 1')
    for y in range(n):
        for x in range(n):
            a=y*(n+1)+x+1;b=a+1;d=a+n+1;e=d+1;offset=count if split and x>=n//2 else 0
            for face in ((a,b,e),(a,e,d)):rows.append('f '+' '.join(f'{i}/{i+offset}/1' for i in face))
    return '\n'.join(rows)+'\n'

AUTO={'medium_percent':65,'low_percent':35,'max_error_percent':10}
class CreateTests(unittest.TestCase):
    def test_new_native_records_three_lods_and_collision(self):
        raw,m,gs,coll=c.plan(REQ,ROOT)
        self.assertEqual(m['format'],'O3D v22');self.assertEqual([l['triangles'] for l in m['lods']],[4,3,2])
        self.assertEqual(m['collision']['triangles'],12);self.assertEqual(m['collision']['original_vertices'],8)
        self.assertEqual([r['path'] for r in m['files']],[REL,SERVER]);self.assertTrue(all(r['creation'] and r['before'] is None and r['after']==sha(raw) for r in m['files']))
        d=nm.parse(raw,NAME+'.o3d',True,0,export_detail=True,edit_detail=True)
        self.assertEqual(d['group_counts'],[1,1,1]);self.assertEqual(d['bone_count'],0);self.assertEqual(d['frames'],0)
        self.assertEqual(d['embedded_name'],NAME+'.o3d')
        self.assertTrue(all(o['parent']==-1 and not o['physique'] and o['local_matrix']==np.eye(4).ravel().tolist() for o in d['objects']))
        self.assertEqual(d['bounds'],[0.,0.,-1.,1.,1.,0.])
        for i,g in enumerate(gs):
            q=nm.parse(raw,NAME+'.o3d',True,i,export_detail=True,edit_detail=True)
            o=q['objects'][i];c.verify_geometry(raw,o,g)
            self.assertEqual(o['materials'][0]['texture'],'aaaa.dds')
            self.assertEqual(o['blocks'],[{'start':0,'triangles':g['triangles'],'material':0}])
            np.testing.assert_array_equal(g['original'][g['mapping']],g['indexed'][:,:3])
        c.verify_geometry(raw,d['collision'],coll);self.assertFalse(m['registered']);self.assertFalse(m['deployment_supported'])
        self.assertEqual(len(m['dependencies']),10)
    def test_native_axis_winding_uv_and_vertex_splits(self):
        g=c.parse_obj(HIGH)
        self.assertEqual(len(g['original']),4)
        self.assertGreater(len(g['indexed']),4)
        a=g['indexed'][g['indices'][:3]]
        np.testing.assert_array_equal(a[:,:3],[[0,0,0],[1,0,0],[0,1,0]])
        np.testing.assert_array_equal(a[:,6:],[[0,1],[1,1],[0,0]])
        np.testing.assert_array_equal(a[:,3:6],[[0,0,1]]*3)
        np.testing.assert_allclose(np.linalg.norm(g['indexed'][:,3:6],axis=1),1,atol=1e-6)
        self.assertTrue(np.any(g['original'][:,2]==-1))
        raw,_,_,_=c.plan({**REQ,'lods':[HIGH],'collision_mode':'none'},ROOT)
        d=nm.parse(raw,NAME+'.o3d',True,0,export_detail=True)
        obj,_,_=ex.obj_file(d,d['objects'],'fixture.mtl',ex.TextureExport(ROOT,False))
        v,f,_=ex.inspect_obj(obj);np.testing.assert_array_equal(v[f[0]],[[0,0,0],[0,1,0],[1,0,0]])
    def test_single_lod_imported_collision_and_preview(self):
        q={**REQ,'lods':[HIGH],'collision_mode':'obj','collision_obj':COLL}
        r=c.preview(q,ROOT);self.assertEqual(len(r['lods']),1)
        self.assertEqual(r['collision']['triangles'],1)
        self.assertEqual(r['wireframes'][0]['drawn_triangles'],4)
        self.assertEqual(r['collision_wireframe']['drawn_triangles'],1)
        a=c.preview(q,ROOT);self.assertEqual(a['plan_sha256'],r['plan_sha256']);self.assertEqual(a['preview_sha256'],r['preview_sha256'])
        b=c.preview({**q,'collision_mode':'none','collision_obj':''},ROOT);self.assertIsNone(b['collision']);self.assertNotEqual(a['plan_sha256'],b['plan_sha256'])
    def test_obj_bounds_and_reference_guards(self):
        for raw in ('v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3\n',HEADER+'f 1/1 2/2 3/3 4/4\n',HEADER+'f 1/1 1/2 3/3\n',HEADER+'f 1/1 2/2 99/3\n',HEADER+'f 1/1 2/2 3/99\n',HEADER+'f 0/1 2/2 3/3\n',HEADER+'call other.obj\n',HEADER+'usemtl a\nusemtl b\n'+FACES[0],HEADER.replace('v 1 0 0','v nan 0 0')+FACES[0]):
            with self.subTest(raw=raw),self.assertRaises(ValueError):c.parse_obj(raw)
        g=c.parse_obj(HEADER+'mtllib ../../outside.mtl\nf -4/1 -3/2 -2/3\n')
        self.assertEqual(g['triangles'],1)
        for q in ({**REQ,'lods':[MID,HIGH,LOW]},{**REQ,'lods':[HIGH,LOW]},{**REQ,'lods':[HIGH,MID,LOW.replace('v 1 0 0','v 10 0 0')]},{**REQ,'collision_mode':'obj','collision_obj':''},{**REQ,'name':'obj_aaaa'},{**REQ,'name':'../obj_bad'}):
            with self.subTest(q=q),self.assertRaises(ValueError):c.plan(q,ROOT)
    def test_box_outward_orientation_and_degenerate_rejection(self):
        q=c.box_collision(np.array([0,0,-1,1,1,0],dtype='<f4'))
        tri=q['indexed'][q['indices'].reshape(-1,3)][:,:,:3]
        cross=np.cross(tri[:,1]-tri[:,0],tri[:,2]-tri[:,0]);centers=tri.mean(axis=1)-[.5,.5,-.5]
        self.assertTrue(np.all((cross*centers).sum(axis=1)>0))
        with self.assertRaises(ValueError):c.box_collision(np.array([0,0,0,1,1,0]))
    def test_review_zip_and_native_deployment_gate(self):
        with tempfile.TemporaryDirectory() as td:
            root=Path(td);drafts=fixture(root);p=c.preview(REQ,root)
            d=c.draft({'request':REQ,'plan_sha256':p['plan_sha256']},root,drafts=drafts)
            folder=drafts/d['id'];raw,m=c.verify_review(root,folder,d)
            with patch.object(w,'ROOT',root),patch.object(w,'DRAFTS',drafts):
                review=w.review_draft(d['id']);self.assertEqual(len(review['files']),2)
                self.assertTrue(all(f['before']=='Absent (new file)' and not f['stale'] for f in review['files']))
            data,name=c.archive(d['id'],root,drafts=drafts);self.assertEqual(name,NAME)
            with zipfile.ZipFile(io.BytesIO(data)) as z:
                self.assertIsNone(z.testzip());self.assertEqual(z.read(REL),raw);self.assertEqual(z.read(SERVER),raw)
                self.assertEqual(z.read('inputs/lod0.obj').decode(),HIGH)
                self.assertEqual(set(z.namelist()),{REL,SERVER,'manifest.json','REGISTRATION-REVIEW.txt','inputs/lod0.obj','inputs/lod1.obj','inputs/lod2.obj'})
                self.assertEqual(json.loads(z.read('manifest.json'))['files'],d['files'])
            self.assertNotIn(c.KIND,pm.SUPPORTED)
            with self.assertRaises(ValueError):pm.preview({'id':d['id']},root,drafts)
            with self.assertRaises(ValueError):cr.resource_bundle(root,drafts,[d['id']])
            self.assertFalse((root/REL).exists());self.assertFalse((root/SERVER).exists())
    def test_reserved_and_stale_and_tampered(self):
        with tempfile.TemporaryDirectory() as td:
            root=Path(td);drafts=fixture(root);p=c.preview(REQ,root)
            req={'request':REQ,'plan_sha256':p['plan_sha256']}
            d=c.draft(req,root,drafts=drafts);folder=drafts/d['id']
            registry=root/'Source/resource/defineObj.h';old=registry.read_bytes()
            registry.write_bytes(old+b'\r\n// #define OI_STUDIO_QA_NEW01 1234\r\n')
            with self.assertRaisesRegex(ValueError,'symbol already reserved'):c.archive(d['id'],root,drafts=drafts)
            registry.write_bytes(old+b'\r\n')
            with self.assertRaises(ValueError):c.archive(d['id'],root,drafts=drafts)
            registry.write_bytes(old)
            tex=root/'Client/Model/Texture/aaaa.dds';old=tex.read_bytes();tex.write_bytes(old+b'x')
            with self.assertRaises(ValueError):c.archive(d['id'],root,drafts=drafts)
            tex.write_bytes(old)
            target=put(root,SERVER.upper(),b'x')
            with self.assertRaises(ValueError):c.archive(d['id'],root,drafts=drafts)
            target.unlink()
            q=folder/'files'/SERVER;bad=bytearray(q.read_bytes());bad[-1]^=1;q.write_bytes(bad)
            with self.assertRaises(ValueError):c.archive(d['id'],root,drafts=drafts)
    def test_automatic_lod_exact_native_reduction_and_unchanged_high(self):
        q={**REQ,'lods':[grid_obj(24)],'collision_mode':'obj','collision_obj':COLL}
        base,mb,gb,cb=c.plan(q,ROOT)
        raw,m,gs,coll=c.plan({**q,'lod_generation':AUTO},ROOT)
        self.assertEqual([g['triangles'] for g in gs],[1152,748,404])
        self.assertEqual(m['lod_generation']['algorithm'],'protected-endpoint-collapse-v1')
        self.assertTrue(all(l['target_met'] for l in m['lod_generation']['levels']))
        self.assertEqual(c.geom(gs[0],q['texture']),c.geom(gb[0],q['texture']))
        self.assertEqual(c.geom(coll,'',True),c.geom(cb,'',True))
        d=nm.parse(raw,NAME+'.o3d',True,0,edit_detail=True)
        self.assertEqual(d['group_counts'],[1,1,1]);self.assertEqual(d['collision']['face_count'],1)
        for i,g in enumerate(gs):
            c.verify_geometry(raw,d['objects'][i],g)
            np.testing.assert_array_equal(g['original'][g['mapping']],g['indexed'][:,:3])
        self.assertFalse(m['native_engine_verified'])
        self.assertFalse(m['lod_generation']['global_intersection_or_surface_error_verified'])
    def test_boundary_seam_and_crease_protection(self):
        import native_lod_simplify as ls
        for split,fold in ((True,False),(False,True)):
            g=c.parse_obj(grid_obj(24,split,fold));s=ls.Simplifier(g,10)
            out,report=ls.generate(g,AUTO)
            locked={g['indexed'][i].tobytes() for i in s.locked}
            self.assertTrue(locked)
            if split:self.assertGreater(report['protection']['split_uv_or_normal_vertices'],0)
            if fold:self.assertGreater(report['protection']['crease_vertices'],0)
            def boundary_keys(mesh):
                e=ls.edges([tuple(map(int,f)) for f in mesh['indices'].reshape(-1,3)])
                boundary,bad=ls.abnormalities(e)
                return {tuple(sorted((mesh['indexed'][a].tobytes(),mesh['indexed'][b].tobytes()))) for a,b in boundary}
            baseline=boundary_keys(g)
            for mesh in out:
                self.assertTrue(locked.issubset({r.tobytes() for r in mesh['indexed']}))
                self.assertEqual(boundary_keys(mesh),baseline)
                self.assertGreater(len(mesh['indices']),0)
    def test_determinism_and_unmet_target_reporting(self):
        import native_lod_simplify as ls
        g=c.parse_obj(grid_obj(12));a,ma=ls.generate(g,AUTO);b,mb=ls.generate(g,AUTO)
        self.assertEqual(ma,mb)
        self.assertEqual([c.geom(x,'aaaa.dds') for x in a],[c.geom(x,'aaaa.dds') for x in b])
        self.assertEqual([x['triangles'] for x in a],[188,156])
        self.assertFalse(ma['levels'][1]['target_met']);self.assertIn('limit',ma['levels'][1]['stop_reason'])
        self.assertLessEqual(max(x['max_vertex_displacement_bound'] for x in ma['levels']),ma['vertex_displacement_limit'])
        self.assertGreaterEqual(ma['levels'][0]['actual_triangles'],ma['levels'][1]['actual_triangles'])
        with self.assertRaisesRegex(ValueError,'No eligible simplification'):ls.generate(c.parse_obj(HIGH),AUTO)
        with self.assertRaisesRegex(ValueError,'No eligible simplification'):ls.generate(g,{**AUTO,'max_error_percent':.5})
    def test_generated_faces_preserve_orientation_and_attributes(self):
        import native_lod_simplify as ls
        g=c.parse_obj(grid_obj(24));out,m=ls.generate(g,AUTO)
        source={row.tobytes() for row in g['indexed']}
        for reduced in out:
            self.assertTrue(all(row.tobytes() in source for row in reduced['indexed']))
            tris=reduced['indexed'][reduced['indices'].reshape(-1,3)]
            normal=np.cross(tris[:,1,:3]-tris[:,0,:3],tris[:,2,:3]-tris[:,0,:3])
            self.assertTrue(np.all(normal[:,2]<0))
            uv=tris[:,:,6:];area=(uv[:,1,0]-uv[:,0,0])*(uv[:,2,1]-uv[:,0,1])-(uv[:,1,1]-uv[:,0,1])*(uv[:,2,0]-uv[:,0,0])
            self.assertTrue(np.all(area>0))
            self.assertEqual(len({tuple(sorted(map(int,t))) for t in reduced['indices'].reshape(-1,3)}),reduced['triangles'])
    def test_automatic_lod_invalid_options_and_busy_guard(self):
        import native_lod_simplify as ls
        g=c.parse_obj(grid_obj(12))
        for bad in ({**AUTO,'low_percent':65},{**AUTO,'medium_percent':True},{**AUTO,'max_error_percent':float('nan')},{**AUTO,'max_error_percent':26},{**AUTO,'extra':1}):
            with self.assertRaises(ValueError):ls.generate(g,bad)
        with self.assertRaisesRegex(ValueError,'exactly one'):c.plan({**REQ,'lod_generation':AUTO},ROOT)
        with ls.LOCK:
            with self.assertRaisesRegex(ValueError,'Another automatic'):ls.generate(g,AUTO)
    def test_automatic_lod_saved_package_replay(self):
        q={**REQ,'lods':[grid_obj(12)],'collision_mode':'obj','collision_obj':COLL,'lod_generation':AUTO}
        with tempfile.TemporaryDirectory() as td:
            root=Path(td);drafts=fixture(root);r=c.preview(q,root)
            d=c.draft({'request':q,'plan_sha256':r['plan_sha256']},root,drafts=drafts)
            raw,m=c.verify_review(root,drafts/d['id'],d)
            self.assertEqual(m['lod_generation'],r['lod_generation'])
            with zipfile.ZipFile(io.BytesIO(c.archive(d['id'],root,drafts=drafts)[0])) as z:
                self.assertEqual(z.read(REL),z.read(SERVER));self.assertEqual(z.read(REL),raw)
                self.assertEqual(z.read('inputs/lod0.obj').decode(),q['lods'][0]);self.assertEqual(z.read('inputs/collision.obj').decode(),COLL)
                self.assertEqual(json.loads(z.read('manifest.json'))['validation']['lod_generation'],r['lod_generation'])
                self.assertNotIn('inputs/lod1.obj',z.namelist())
            self.assertFalse((root/REL).exists());self.assertFalse((root/SERVER).exists())
            with self.assertRaises(ValueError):c.draft({'request':{**q,'lod_generation':{**AUTO,'low_percent':40}},'plan_sha256':r['plan_sha256']},root,drafts=drafts)
if __name__=='__main__':unittest.main(verbosity=2)
