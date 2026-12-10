"""Review-only binary-alpha texture and exact native O3D effect fixtures."""
import base64
import io
import json
import struct
import tempfile
import unittest
import zipfile
from pathlib import Path

from PIL import Image

import native_model as nm
import native_model_create as create
import native_model_materials as mat
from native_ui import sha
from test_model_mipmaps import fixture, png

NAME = 'obj_studio_cutout_fixture'
TEX = 'tex_studio_cutout_fixture.dds'
HEADER = 'v 0 0 0\nv 1 0 0\nv 0 1 0\nv 0 0 1\nvt 0 0\nvt 1 0\nvt 0 1\n'
FACES = ['f 1/1 3/3 2/2', 'f 1/1 2/2 4/3', 'f 1/1 4/2 3/3', 'f 2/1 3/2 4/3']
HIGH = HEADER + 'usemtl Wood\n' + FACES[0] + '\n' + FACES[2] + '\nusemtl Leaf\n' + FACES[1] + '\n' + FACES[3] + '\n'
MID = HEADER + 'usemtl Wood\n' + FACES[0] + '\nusemtl Leaf\n' + FACES[1] + '\n'
LOW = HEADER + 'usemtl Wood\n' + FACES[0] + '\n'


def cutout_png(size=(32,16), sparse=False):
    w,h=size
    im=Image.new('RGBA',size)
    im.putdata([(11,22,33,255) if (x==0 and y==0 if sparse else x<w//2)
                else (200,150,100,0) for y in range(h) for x in range(w)])
    out=io.BytesIO()
    im.save(out,'PNG')
    return out.getvalue()


def request(mipmaps=True, cutout=True):
    art=cutout_png() if cutout else png()
    material={'name':'Leaf','texture':TEX,'png':base64.b64encode(art).decode()}
    if cutout:
        material['alpha_mode']='cutout'
    if mipmaps:
        material['mipmaps']=True
    return {'name':NAME,'texture':'','lods':[HIGH,MID,LOW],'collision_mode':'box',
            'collision_obj':'','materials':[{'name':'Wood','texture':'aaaa.dds','png':''},material]}


def effect_blocks(raw,o):
    last=o['materials'][-1]
    pos=last['name_offset']+4+last['name_length']+4
    return [struct.unpack_from('<34i',raw,pos+i*136) for i in range(len(o['blocks']))]


class CutoutTests(unittest.TestCase):
    def test_every_dds_pixel_and_alpha_coverage(self):
        source=cutout_png()
        for mipmaps in (False,True):
            variants=mat.convert_png(source,alpha_mode='cutout',mipmaps=mipmaps)
            for folder,size in zip(mat.DIRS,[(32,16),(16,8),(8,4)]):
                dds=variants[folder]
                self.assertEqual(struct.unpack_from('<8I',dds,76),
                                 (32,0x41,0,32,0xff0000,0xff00,0xff,0xff000000))
                sizes=mat.mip_sizes(size) if mipmaps else [size]
                with Image.open(io.BytesIO(source)) as im:
                    expected=im.convert('RGBA').resize(size,Image.Resampling.BOX)
                offset=128;coverage=[]
                for w,h in sizes:
                    pixels=list(expected.getdata())
                    raw=b''.join(bytes((b,g,r,a)) for r,g,b,a in pixels)
                    self.assertEqual(dds[offset:offset+len(raw)],raw)
                    coverage.append({'width':w,'height':h,'visible_pixels':sum(a>=176 for r,g,b,a in pixels),'total_pixels':w*h})
                    offset+=len(raw)
                    expected=expected.resize((max(1,w//2),max(1,h//2)),Image.Resampling.BOX)
                self.assertEqual(offset,len(dds))
                self.assertEqual(mat.cutout_coverage(dds),coverage)
                self.assertEqual(coverage[0]['visible_pixels'],size[0]*size[1]//2)
                if mipmaps:
                    self.assertEqual(coverage[-1]['visible_pixels'],0)
                with Image.open(io.BytesIO(dds)) as im:
                    self.assertEqual(im.size,size)
                    self.assertEqual(im.convert('RGBA').getpixel((0,0)),(11,22,33,255))

    def test_explicit_alpha_mode_and_disappearing_base_rejected(self):
        with self.assertRaisesRegex(ValueError,'require an opaque PNG'):
            mat.convert_png(cutout_png())
        for raw in (png(alpha=128),png(alpha=0),png(alpha=255)):
            for mips in (False,True):
                with self.subTest(mips=mips):
                    with self.assertRaisesRegex(ValueError,'binary alpha'):
                        mat.convert_png(raw,alpha_mode='cutout',mipmaps=mips)
        with self.assertRaisesRegex(ValueError,'disappear'):
            mat.convert_png(cutout_png(sparse=True),alpha_mode='cutout')
        with self.assertRaisesRegex(ValueError,'Unsupported alpha mode'):
            mat.convert_png(cutout_png(),alpha_mode='unknown')

    def test_only_explicit_new_pngs_and_matching_shared_texture_modes(self):
        with tempfile.TemporaryDirectory() as td:
            root=Path(td);fixture(root)
            material=request()['materials'][1]
            for row in ({'name':'Wood','texture':'aaaa.dds','png':'','alpha_mode':'cutout'},
                        {**material,'alpha_mode':'unknown'},
                        {**material,'alpha_mode':True}):
                with self.assertRaisesRegex(ValueError,'Alpha mode'):
                    mat.resolve(root,[row],create.texture_pin)
            with self.assertRaisesRegex(ValueError,'Conflicting uploads or mip options or alpha modes'):
                mat.resolve(root,[material,{**material,'name':'Other','alpha_mode':'opaque'}],create.texture_pin)
            _,_,payloads,meta=mat.resolve(root,[material,{**material,'name':'Other'}],create.texture_pin)
            self.assertEqual(len(payloads),3)
            self.assertEqual([r['native_effect'] for r in meta],[2,2])

    def test_native_effects_per_lod_collision_and_exact_opaque_splice(self):
        with tempfile.TemporaryDirectory() as td:
            root=Path(td);fixture(root)
            raw,m,gs,coll=create.plan(request(),root)
            flat,old,_,_=create.plan(request(cutout=False),root)
            expected=bytearray(flat)
            for i,g in enumerate(gs):
                doc=nm.parse(raw,NAME+'.o3d',True,i,edit_detail=True)
                o=next(o for o in doc['objects'] if o['group']==i)
                create.verify_geometry(raw,o,g)
                create.verify_geometry(raw,doc['collision'],coll)
                self.assertEqual(doc['collision']['flags'],(0,0,0))
                self.assertEqual(o['flags'],(int(i<2),0,0))
                self.assertEqual(o['blocks'],mat.blocks(g,2))
                last=o['materials'][-1]
                start=last['name_offset']+4+last['name_length']+4
                if i<2:
                    struct.pack_into('<i',expected,o['edit_offsets']['bounds']+24,1)
                for k,(b,row) in enumerate(zip(effect_blocks(raw,o),o['blocks'])):
                    cutout=row['material']==1
                    self.assertEqual(b[3:],(2 if cutout else 0,255 if cutout else 0,0,*([0]*28)))
                    if cutout:
                        struct.pack_into('<2i',expected,start+k*136+12,2,255)
            self.assertEqual(raw,bytes(expected))
            self.assertFalse(m['native_engine_verified'])
            self.assertFalse(m['registered'])
            self.assertEqual(m['materials'][1]['alpha_ref'],176)
            self.assertEqual(m['materials'][1]['native_amount'],255)
            self.assertNotEqual(m['plan_sha256'],old['plan_sha256'])

    def test_cutout_only_in_lower_lod_rejected(self):
        with tempfile.TemporaryDirectory() as td:
            root=Path(td);fixture(root)
            wood=HEADER+'usemtl Wood\n'+FACES[0]+'\n'+FACES[2]+'\n'
            q={**request(),'lods':[wood,MID,LOW]}
            with self.assertRaisesRegex(ValueError,'appear in LOD 0'):
                create.plan(q,root)

    def test_exact_review_zip_and_alpha_replay(self):
        with tempfile.TemporaryDirectory() as td:
            root=Path(td);fixture(root);drafts=root/'drafts'
            q=request();plan=create.preview(q,root)
            d=create.draft({'request':q,'plan_sha256':plan['plan_sha256']},root,drafts=drafts)
            folder=drafts/d['id']
            raw,m,payloads=create.verify_payloads(root,folder,d)
            with zipfile.ZipFile(io.BytesIO(create.archive(d['id'],root,drafts=drafts)[0])) as z:
                self.assertIsNone(z.testzip())
                self.assertEqual(len(m['files']),5)
                self.assertEqual(z.read(m['files'][0]['path']),z.read(m['files'][1]['path']))
                for row in m['files']:
                    self.assertEqual(z.read(row['path']),payloads[row['path']])
                    self.assertEqual(sha(z.read(row['path'])),row['after'])
                    self.assertFalse((root/row['path']).exists())
                self.assertEqual(json.loads(z.read('inputs/materials.json'))[1]['alpha_mode'],'cutout')
                self.assertEqual(z.read('inputs/textures/'+TEX[:-4]+'.png'),cutout_png())
                self.assertIn(b'Partial-alpha blending is not supported',z.read('REGISTRATION-REVIEW.txt'))
                self.assertIn(b'review measured alpha coverage',z.read('REGISTRATION-REVIEW.txt'))
            info=create.review(root,folder,d)
            self.assertTrue(all('alpha-tested cutout DDS' in row['diff'] for row in info['files'][2:]))
            target=folder/'files'/m['files'][4]['path']
            b=bytearray(target.read_bytes());b[131]^=1;target.write_bytes(b)
            with self.assertRaisesRegex(ValueError,'exact replay'):
                create.archive(d['id'],root,drafts=drafts)


def verify_browser_zip(path,name):
    # Independent post-download browser fixture validation, not the
    # encoder's replay function. Check exact payloads against artist input.
    with zipfile.ZipFile(path) as z:
        manifest=json.loads(z.read('manifest.json'))
        inputs=json.loads(z.read('inputs/materials.json'))
        row=inputs[1]
        assert row['alpha_mode']=='cutout' and row['mipmaps'] is True
        art=z.read('inputs/textures/'+row['texture'][:-4]+'.png')
        assert art==cutout_png()
        files=manifest['files']
        raw=z.read(files[0]['path'])
        assert raw==z.read(files[1]['path'])
        doc=nm.parse(raw,name+'.o3d',edit_detail=True)
        o=doc['objects'][0]
        assert o['flags']==(1,0,0) and doc['collision']['flags']==(0,0,0)
        assert [b[3:6] for b in effect_blocks(raw,o)]==[(0,0,0),(2,255,0)]
        variants=manifest['validation']['materials'][1]['quality_variants']
        for variant in variants:
            dds=z.read(variant['path'])
            size=(variant['width'],variant['height'])
            assert struct.unpack_from('<I',dds,28)[0]==variant['mip_levels']
            with Image.open(io.BytesIO(art)) as im:
                expected=im.convert('RGBA').resize(size,Image.Resampling.BOX)
            offset=128
            for cov in variant['alpha_coverage']:
                w,h=expected.size
                pixels=list(expected.getdata())
                b=b''.join(bytes((b,g,r,a)) for r,g,b,a in pixels)
                assert dds[offset:offset+len(b)]==b
                assert cov=={'width':w,'height':h,'visible_pixels':sum(a>=176 for r,g,b,a in pixels),'total_pixels':w*h}
                offset+=len(b)
                expected=expected.resize((max(1,w//2),max(1,h//2)),Image.Resampling.BOX)
            assert offset==len(dds)
        assert all(sha(z.read(f['path']))==f['after'] for f in files)
        assert b'Partial-alpha blending is not supported' in z.read('REGISTRATION-REVIEW.txt')
        assert not manifest['validation']['deployment_supported']


if __name__=='__main__':
    unittest.main(verbosity=2)
