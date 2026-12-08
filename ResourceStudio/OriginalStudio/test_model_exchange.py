"""Native mesh exchange tests; read-only source, temporary export bytes."""
import io,json,zipfile,unittest,base64
from pathlib import Path
import numpy as np
from PIL import Image
import native_model as nm,native_model_exchange as ex,workspace as ws
from native_ui import sha
ROOT=ws.ROOT
SAMPLES=('obj_aaaa.o3d','Item_RidRidAnipiyoco01.o3d','obj_evexmastree.o3d','Obj_DuDkCoPrDaPrSignalLamp.o3d','Part_fCloAlice01Cap.o3d')
def fixture(name,lod='all',collision=True,textures=True):
    rel='Client/Model/'+name;p=ROOT/rel;raw=p.read_bytes()
    c=ws.Catalog(ROOT);c.byid[rel]=c._row(rel,p.stat())
    return c,raw,{'id':rel,'sha256':sha(raw),'lod':lod,'collision':collision,'textures':textures}
class ExchangeTests(unittest.TestCase):
    def test_versions_lods_collision_and_texture_package(self):
        versions=set()
        for name in SAMPLES:
            c,raw,req=fixture(name)
            z,meta=ex.archive(c,req);doc=nm.parse(raw,name);versions.add(doc['version'])
            self.assertEqual(meta['source_sha256'],sha(raw))
            self.assertEqual(len(meta['lods']),doc['lod_groups'])
            self.assertEqual(meta['collision_exported'],bool(doc['collision']))
            self.assertFalse(meta['native_import_supported'])
            with zipfile.ZipFile(io.BytesIO(z)) as f:
                self.assertIsNone(f.testzip())
                self.assertEqual(json.loads(f.read('manifest.json')),meta)
                for r in meta['files']:
                    b=f.read(r['path']);self.assertEqual(sha(b),r['sha256']);self.assertEqual(len(b),r['bytes'])
                    if r['path'].endswith('.png'):
                        with Image.open(io.BytesIO(b)) as im:self.assertEqual(im.format,'PNG')
                for r in meta['lods']:
                    if r['empty']:continue
                    vertices,faces,counts=ex.inspect_obj(f.read('lod%d.obj'%r['lod']))
                    self.assertEqual(len(vertices),sum(o['vertices'] for o in r['objects']))
                    self.assertEqual(len(faces),sum(o['triangles'] for o in r['objects']))
                    self.assertTrue(np.isfinite(vertices).all())
                if doc['collision']:
                    v,faces,_=ex.inspect_obj(f.read('collision.obj'))
                    self.assertEqual(len(faces),doc['collision']['index_count']//3)
            self.assertEqual((ROOT/req['id']).read_bytes(),raw)
        self.assertEqual(versions,{20,21,22})
    def test_native_coordinate_winding_uv_and_normals(self):
        name=SAMPLES[0];c,raw,req=fixture(name,0)
        doc=nm.parse(raw,name,True,0,export_detail=True);objects=[o for o in doc['objects'] if o['group']==0]
        o=objects[0];m=ex.matrices(doc,objects)[0]
        p,u,n,good,f,mat=ex.geometry(o,m)
        native=ex.decode(o['vertices'],'<f4',5).astype(np.float64)
        expected=(native[:,:3]@m[:3,:3]+m[3,:3])*[1,1,-1]
        np.testing.assert_allclose(p,expected)
        np.testing.assert_allclose(u,np.column_stack((native[:,3],1-native[:,4])))
        native_indices=ex.decode(o['indices'],'<u2',1).reshape(-1,3)
        expected_faces=native_indices[:,[0,2,1]] if np.linalg.det(m[:3,:3]@ex.REFLECT)<0 else native_indices
        np.testing.assert_array_equal(f,expected_faces)
        np.testing.assert_allclose(np.linalg.norm(n[good],axis=1),1,atol=1e-6)
        self.assertEqual(len(mat),len(f))
    def test_export_options_and_topology_roundtrip(self):
        c,raw,req=fixture(SAMPLES[2],1,False,False)
        files,m=ex.build(c,req)
        self.assertEqual(set(files),{'lod1.obj','lod1.mtl'})
        self.assertFalse(m['collision_exported'])
        data={'id':req['id'],'sha256':req['sha256'],'lod':1,'obj':files['lod1.obj'].decode('ascii')}
        a=ex.review_import(c,data)
        self.assertTrue(a['same_indexed_topology']);self.assertEqual(a['changed_positions'],0)
        lines=data['obj'].splitlines();i=next(i for i,x in enumerate(lines) if x.startswith('v '))
        p=lines[i].split();p[1]=str(float(p[1])+1);lines[i]=' '.join(p)
        b=ex.review_import(c,{**data,'obj':'\n'.join(lines)})
        self.assertEqual(b['changed_positions'],1);self.assertAlmostEqual(b['maximum_position_delta'],1.)
        i=next(i for i,x in enumerate(lines) if x.startswith('f '));p=lines[i].split();lines[i]=' '.join([p[0],p[1],p[3],p[2]])
        d=ex.review_import(c,{**data,'obj':'\n'.join(lines)})
        self.assertFalse(d['same_indexed_topology']);self.assertIsNone(d['changed_positions'])
        self.assertFalse(d['runtime_modified'])
    def test_import_reference_guards(self):
        v=b'v 0 0 0\nv 1 0 0\nv 0 1 0\n'
        p,f,m=ex.inspect_obj(v+b'mtllib ../../outside.mtl\nf -3 -2 -1\n')
        self.assertEqual(m['unresolved_material_libraries'],1);self.assertEqual(f.tolist(),[[0,1,2]])
        for b in (v+b'f 1 2 4\n',v+b'f 0 2 3\n',v+b'f 1 2 3 1\n',v+b'f 1/2 2 3\n',b'v NaN 0 0\n',v+b'call test.obj\n',v+b'\x00',v+b'f 1 2 3\n'+b'x'*16385):
            with self.assertRaises(ValueError):ex.inspect_obj(b)
    def test_stale_and_invalid_export_options(self):
        c,raw,req=fixture(SAMPLES[0])
        for bad in ({**req,'sha256':'0'*64},{**req,'lod':3},{**req,'lod':True},{**req,'textures':1},{**req,'extra':1}):
            with self.assertRaises(ValueError):ex.build(c,bad)
        with self.assertRaises(ValueError):ex.review_import(c,{'id':req['id'],'sha256':'0'*64,'lod':0,'obj':'x'})
    def test_detail_opt_in_keeps_existing_preview_contract(self):
        c,raw,req=fixture(SAMPLES[1])
        a=nm.parse(raw,SAMPLES[1],True);b=nm.parse(raw,SAMPLES[1],True,export_detail=True)
        self.assertNotIn('normals',a['objects'][0]);self.assertIn('normals',b['objects'][0])
        for x in b['objects']:x.pop('normals',None)
        self.assertEqual(a,b)
if __name__=='__main__':unittest.main(verbosity=2)
