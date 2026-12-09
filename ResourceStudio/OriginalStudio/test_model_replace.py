"""Isolated exact byte-splice tests; no game resources written."""
import unittest,struct
import numpy as np
import native_model as nm
import native_model_create as c
import native_model_replace as r

NAME='obj_studio_replace_fixture'
FILE=NAME+'.o3d'
HEADER='v 0 0 0\nv 1 0 0\nv 0 1 0\nv 0 0 1\nvt 0 0\nvt 1 0\nvt 0 1\n'
FACES=['f 1/1 2/2 3/3','f 1/1 3/2 4/3','f 1/1 4/2 2/3','f 2/1 4/2 3/3']
HIGH=HEADER+'\n'.join(FACES)
LOW=HEADER+FACES[0]
COLL=c.parse_obj('v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3',True)
RAW=c.encode(NAME,[c.parse_obj(HIGH),c.parse_obj(LOW),c.parse_obj(LOW)],COLL,'fixture.dds')
def parse(raw):
    return nm.parse(raw,FILE,edit_detail=True)
class ReplacementTests(unittest.TestCase):
    def test_topology_increase_exact_and_unedited_suffix(self):
        before=parse(RAW)
        out,m=r.patch(RAW,FILE,1,0,HIGH)
        after=parse(out)
        self.assertGreater(len(out),len(RAW))
        self.assertEqual([x['face_count'] for x in after['objects']],[4,4,1])
        c.verify_geometry(out,after['objects'][1],c.parse_obj(HIGH))
        a=before['objects'][2]['edit_offsets']['bounds']
        b=after['objects'][2]['edit_offsets']['bounds']
        self.assertEqual(RAW[a:],out[b:])
        self.assertEqual(RAW[:before['objects'][1]['edit_offsets']['bounds']],out[:before['objects'][1]['edit_offsets']['bounds']])
        self.assertTrue(m['collision_preserved'])
        self.assertFalse(m['native_engine_verified'])
    def test_topology_decrease_and_conservative_bounds(self):
        out,m=r.patch(RAW,FILE,0,0,LOW.replace('v 1 0 0','v 3 0 0'))
        after=parse(out)
        self.assertLess(len(out),len(RAW))
        self.assertEqual(m['before_triangles'],4)
        self.assertEqual(m['after_triangles'],1)
        self.assertEqual(after['bounds'],[0,0,-1,3,1,0])
        self.assertEqual(after['objects'][0]['materials'][0]['texture'],'fixture.dds')
    def test_preserve_reserved_and_material_bytes(self):
        raw=bytearray(RAW);o=parse(raw)['objects'][0];a=o['edit_offsets']['bounds'];m=o['materials'][0]
        raw[a+36:a+64]=bytes(range(28))
        struct.pack_into('<f',raw,m['offset'],.375)
        out,_=r.patch(bytes(raw),FILE,0,0,LOW)
        q=parse(out)['objects'][0];n=q['materials'][0]
        self.assertEqual(out[a+36:a+64],raw[a+36:a+64])
        self.assertEqual(out[n['offset']:n['name_offset']+4+n['name_length']],raw[m['offset']:m['name_offset']+4+m['name_length']])
    def test_supported_static_effects_exact_block_preservation(self):
        m=parse(RAW)['objects'][0]['materials'][0]
        block=m['name_offset']+4+m['name_length']+4
        for effect,amount in ((0,255),(2,128),(4,0),(6,255),(8,0),(12,255)):
            with self.subTest(effect=effect,amount=amount):
                raw=bytearray(RAW)
                struct.pack_into('<2i',raw,block+12,effect,amount)
                out,meta=r.patch(bytes(raw),FILE,0,0,LOW)
                n=parse(out)['objects'][0]['materials'][0]
                at=n['name_offset']+4+n['name_length']+4
                self.assertEqual(out[at+8:at+136],raw[block+8:block+136])
                self.assertEqual(struct.unpack_from('<2i',out,at),(0,1))
                self.assertFalse(meta['native_engine_verified'])
    def test_reject_unsupported_effects_amount_and_palettes(self):
        m=parse(RAW)['objects'][0]['materials'][0]
        block=m['name_offset']+4+m['name_length']+4
        for effect,amount,bones,palette in ((1,0,0,0),(16,0,0,0),(32,0,0,0),(64,0,0,0),
                (10,128,0,0),(-1,0,0,0),(2,-1,0,0),(2,256,0,0),(4,0,1,0),(4,0,0,1)):
            with self.subTest(effect=effect,amount=amount,bones=bones,palette=palette):
                raw=bytearray(RAW)
                struct.pack_into('<4i',raw,block+12,effect,amount,bones,palette)
                with self.assertRaisesRegex(ValueError,'Special material'):
                    r.patch(bytes(raw),FILE,0,0,LOW)
    def test_reject_invalid_geometry_and_targets(self):
        for group,index,obj in [(True,0,HIGH),(0,False,HIGH),(3,0,HIGH),(0,1,HIGH),(0,0,'v 0 0 0'),(0,0,HEADER+'f 1 2 3'),(0,0,HEADER+'f 1/1 1/2 3/3')]:
            with self.subTest(group=group,index=index,obj=obj),self.assertRaises(ValueError):
                r.patch(RAW,FILE,group,index,obj)
    def test_reject_special_block_and_invalid_transform(self):
        o=parse(RAW)['objects'][0];m=o['materials'][0]
        raw=bytearray(RAW);block=m['name_offset']+4+m['name_length']+4
        struct.pack_into('<i',raw,block+12,1)
        with self.assertRaisesRegex(ValueError,'Special material'):
            r.patch(bytes(raw),FILE,0,0,LOW)
        raw=bytearray(RAW);struct.pack_into('<f',raw,o['edit_offsets']['bounds']-4,2)
        with self.assertRaisesRegex(ValueError,'finite affine root'):
            r.patch(bytes(raw),FILE,0,0,LOW)
    def transformed(self,m,group=0):
        raw=bytearray(RAW);at=parse(RAW)['objects'][group]['edit_offsets']['bounds']-64
        struct.pack_into('<16f',raw,at,*m)
        return bytes(raw)
    def test_affine_root_local_geometry_and_world_bounds(self):
        # 90-degree rotation, nonuniform scaling, translation.
        m=[0,2,0,0,-3,0,0,0,0,0,1,0,10,20,30,1]
        raw=self.transformed(m)
        out,meta=r.patch(raw,FILE,0,0,LOW)
        d=parse(out);o=d['objects'][0]
        self.assertEqual(o['local_matrix'],m)
        self.assertEqual(o['bounds'],[0,0,0,1,1,0])
        self.assertEqual(d['bounds'],[0,0,-1,10,22,30])
        self.assertTrue(meta['local_matrix_preserved'])
        c.verify_geometry(out,o,c.parse_obj(LOW))
        a=parse(raw)['objects'][1]['edit_offsets']['bounds']
        b=d['objects'][1]['edit_offsets']['bounds']
        self.assertEqual(raw[a:],out[b:])
    def test_reject_unsafe_affine_roots(self):
        for x in (0,-1,1e-8,1e6,float('nan')):
            m=nm.IDENTITY.copy();m[0]=x
            with self.subTest(x=x),self.assertRaises(ValueError):
                r.patch(self.transformed(m),FILE,0,0,LOW)
        m=nm.IDENTITY.copy();m[12]=100001
        with self.assertRaisesRegex(ValueError,'model-space vertices'):
            r.patch(self.transformed(m),FILE,0,0,LOW)
    def test_reject_world_float32_triangle_collapse(self):
        m=nm.IDENTITY.copy();m[12]=90000;m[13]=90000
        tiny=LOW.replace('v 1 0 0','v 0.001 0 0').replace('v 0 1 0','v 0 0.001 0')
        with self.assertRaisesRegex(ValueError,'collapses triangles'):
            r.patch(self.transformed(m),FILE,0,0,tiny)
    def test_reject_no_change(self):
        with self.assertRaisesRegex(ValueError,'No replacement'):
            r.patch(RAW,FILE,0,0,HIGH)

class MultiMaterialReplacementTests(unittest.TestCase):
    def fixture(self):
        labels=['material_0','material_1']
        obj=HEADER+'usemtl material_0\n'+FACES[0]+'\nusemtl material_1\n'+FACES[1]
        g=c.parse_obj(obj,material_names=labels)
        return c.encode(NAME,[g],COLL,['first.dds','second.dds']),obj
    def test_multi_material_exact(self):
        raw,obj=self.fixture()
        before=parse(raw)['objects'][0]
        obj=HEADER+'usemtl material_1\n'+FACES[1]+'\n'+FACES[2]+'\nusemtl material_0\n'+FACES[0]
        out,m=r.patch(raw,FILE,0,0,obj)
        after=parse(out)['objects'][0]
        self.assertEqual(after['blocks'],[{'start':0,'triangles':1,'material':0},{'start':3,'triangles':2,'material':1}])
        for a,b in zip(before['materials'],after['materials']):
            self.assertEqual(raw[a['offset']:a['name_offset']+4+a['name_length']],out[b['offset']:b['name_offset']+4+b['name_length']])
        c.verify_geometry(out,after,c.parse_obj(obj,material_names=['material_0','material_1']))
        self.assertEqual([x['after_triangles'] for x in m['material_slots']],[1,2])
        self.assertTrue(m['collision_preserved'])
    def test_reject_missing_or_unknown_slots(self):
        raw,obj=self.fixture()
        for bad in (LOW,HEADER+'usemtl material_0\n'+FACES[0],obj.replace('material_1','unknown')):
            with self.subTest(bad=bad),self.assertRaises(ValueError):r.patch(raw,FILE,0,0,bad)
    def test_reject_nonordinary_second_block(self):
        raw,obj=self.fixture();raw=bytearray(raw)
        last=parse(raw)['objects'][0]['materials'][-1]
        block=last['name_offset']+4+last['name_length']+4+136
        struct.pack_into('<i',raw,block+12,1)
        with self.assertRaisesRegex(ValueError,'Special material'):
            r.patch(bytes(raw),FILE,0,0,obj)
    def test_reject_duplicate_or_unordered_blocks(self):
        raw,obj=self.fixture();raw=bytearray(raw)
        last=parse(raw)['objects'][0]['materials'][-1]
        block=last['name_offset']+4+last['name_length']+4+136
        struct.pack_into('<i',raw,block+8,0)
        with self.assertRaisesRegex(ValueError,'ordered, contiguous'):
            r.patch(bytes(raw),FILE,0,0,obj)

class ReviewPackageTests(unittest.TestCase):
    def setUp(self):
        import tempfile
        from pathlib import Path
        import workspace as ws
        self.temp=tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root=Path(self.temp.name)
        self.rel='Client/Model/'+FILE
        self.server='Server/Resource/Model/'+FILE
        for rel in (self.rel,self.server):
            p=self.root/rel;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(RAW)
        self.catalog=ws.Catalog(self.root)
        self.catalog.byid[self.rel]=self.catalog._row(self.rel,(self.root/self.rel).stat())
        self.req={'id':self.rel,'sha256':r.sha(RAW),'group':0,'index':0,'obj':LOW}
    def test_preview_and_exact_paired_zip(self):
        import io,json,zipfile
        m=r.preview(self.catalog,self.req)
        raw,q=r.archive(self.catalog,{**self.req,'review_sha256':m['review_sha256']})
        expected,_=r.patch(RAW,FILE,0,0,LOW)
        with zipfile.ZipFile(io.BytesIO(raw)) as z:
            self.assertEqual(set(z.namelist()),{'manifest.json','README.txt','candidate/'+self.rel,'candidate/'+self.server})
            self.assertEqual(json.loads(z.read('manifest.json')),m)
            self.assertEqual(q,m)
            for row in m['files']:
                actual=z.read('candidate/'+row['path'])
                self.assertEqual(actual,expected)
                self.assertEqual(r.sha(actual),row['after_sha256'])
                self.assertEqual((self.root/row['path']).read_bytes(),RAW)
        self.assertFalse(m['direct_deployment'])
        self.assertFalse(m['runtime_modified'])
    def test_preview_pin_and_changed_obj_rejected(self):
        m=r.preview(self.catalog,self.req)
        for req in ({**self.req,'review_sha256':'0'*64},
                    {**self.req,'obj':LOW.replace('v 1 0 0','v 2 0 0'),'review_sha256':m['review_sha256']},
                    {**self.req,'obj':LOW+' # changed input','review_sha256':m['review_sha256']},
                    self.req):
            with self.assertRaises(ValueError):r.archive(self.catalog,req)
    def test_stale_source_and_divergent_mirror(self):
        with self.assertRaisesRegex(ValueError,'Model changed'):
            r.preview(self.catalog,{**self.req,'sha256':'0'*64})
        (self.root/self.server).write_bytes(RAW+b'bad')
        with self.assertRaisesRegex(ValueError,'copies differ'):
            r.preview(self.catalog,self.req)
    def test_source_mirror_protected_and_client_only_supported(self):
        p=self.root/'Source/resource/Model'/FILE
        p.parent.mkdir(parents=True);p.write_bytes(RAW)
        with self.assertRaisesRegex(ValueError,'Additional source'):
            r.preview(self.catalog,self.req)
        p.unlink();(self.root/self.server).unlink()
        self.assertEqual(len(r.preview(self.catalog,self.req)['files']),1)
    def test_changed_mirror_set_invalidates_review(self):
        m=r.preview(self.catalog,self.req)
        (self.root/self.server).unlink()
        with self.assertRaisesRegex(ValueError,'differs from validated'):
            r.archive(self.catalog,{**self.req,'review_sha256':m['review_sha256']})
    def test_invalid_intent_rejected(self):
        for req in ({**self.req,'extra':True},{**self.req,'id':'../outside.o3d'},
                    {**self.req,'index':True},{**self.req,'obj':'invalid'}):
            with self.assertRaises(ValueError):r.preview(self.catalog,req)

    def http_fixture(self):
        """Real loopback HTTP handler, with only synthetic model files."""
        import app,threading
        from http.server import ThreadingHTTPServer
        from unittest.mock import patch
        server=ThreadingHTTPServer(('127.0.0.1',0),app.Handler)
        host='127.0.0.1:'+str(server.server_address[1])
        state=patch.multiple(app,HOST=host,CATALOG=self.catalog)
        state.start()
        self.addCleanup(state.stop)
        self.addCleanup(server.server_close)
        thread=threading.Thread(target=server.serve_forever,daemon=True)
        thread.start()
        self.addCleanup(thread.join,5)
        self.addCleanup(server.shutdown)
        def post(path,data,origin=True):
            import json,urllib.request,urllib.error
            headers={'Content-Type':'application/json'}
            if origin:headers['Origin']='http://'+host
            request=urllib.request.Request('http://'+host+path,json.dumps(data).encode(),headers=headers)
            try:
                with urllib.request.urlopen(request,timeout=10) as response:
                    return response.status,response.headers.get_content_type(),response.read()
            except urllib.error.HTTPError as response:
                return response.code,response.headers.get_content_type(),response.read()
        return post
    def test_http_preview_and_exact_archive(self):
        import json,zipfile,io
        post=self.http_fixture()
        status,mime,raw=post('/v2/model/replace/preview',self.req)
        self.assertEqual((status,mime),(200,'application/json'))
        meta=json.loads(raw)
        self.assertEqual(meta,r.preview(self.catalog,self.req))
        status,mime,raw=post('/v2/model/replace/archive',{**self.req,'review_sha256':meta['review_sha256']})
        self.assertEqual((status,mime),(200,'application/zip'))
        with zipfile.ZipFile(io.BytesIO(raw)) as z:
            self.assertEqual(json.loads(z.read('manifest.json')),meta)
            expected,_=r.patch(RAW,FILE,0,0,LOW)
            for row in meta['files']:
                self.assertEqual(z.read('candidate/'+row['path']),expected)
                self.assertEqual((self.root/row['path']).read_bytes(),RAW)
        self.assertTrue(meta['review_only'])
        self.assertFalse(meta['direct_deployment'])
    def test_http_invalid_and_stale_preview(self):
        import json
        post=self.http_fixture()
        for data in ({**self.req,'sha256':'0'*64},{**self.req,'obj':'invalid'}, {**self.req,'index':True}):
            status,mime,raw=post('/v2/model/replace/preview',data)
            self.assertEqual((status,mime),(400,'application/json'))
            self.assertTrue(json.loads(raw)['error'])
        self.assertEqual(post('/v2/model/replace/archive',self.req)[0],400)
        meta=r.preview(self.catalog,self.req)
        self.assertEqual(post('/v2/model/replace/archive',{**self.req,'obj':LOW+' # changed','review_sha256':meta['review_sha256']})[0],400)
        (self.root/self.server).write_bytes(RAW+b'changed')
        self.assertEqual(post('/v2/model/replace/archive',{**self.req,'review_sha256':meta['review_sha256']})[0],400)
        self.assertEqual((self.root/self.rel).read_bytes(),RAW)
    def test_http_requires_same_origin_and_has_no_apply_route(self):
        post=self.http_fixture()
        self.assertEqual(post('/v2/model/replace/preview',self.req,False)[0],403)
        self.assertEqual(post('/v2/model/replace/archive',self.req,False)[0],403)
        self.assertEqual(post('/v2/model/replace/apply',self.req)[0],404)
        self.assertEqual((self.root/self.rel).read_bytes(),RAW)

if __name__=='__main__':
    unittest.main(verbosity=2)
