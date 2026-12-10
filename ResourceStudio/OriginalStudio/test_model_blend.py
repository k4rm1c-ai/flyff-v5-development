"""Review-only legacy partial-alpha PNG, DDS and O3D exact byte tests."""
import base64,copy,io,json,os,struct,unittest,zipfile
from pathlib import Path

from PIL import Image
import native_model as nm
import native_model_create as create
import native_model_materials as mat
from native_ui import sha
from test_model_cutout import request as cutout_request, cutout_png, effect_blocks, HIGH, MID, LOW, TEX
from test_model_mipmaps import fixture as material_fixture, png, put

HERE=Path(__file__).resolve().parent
CHECKOUT=HERE.parents[1]
NAME='obj_studio_blend_fixture'
AMOUNT=192


def evidence():
    runtime=Path(os.environ['STUDIO_BLEND_PROFILE']).resolve(strict=True)
    base=Path(os.environ['STUDIO_BLEND_EVIDENCE']).resolve(strict=True)
    if not base.is_relative_to(runtime/'Build/Checks') or base==runtime/'Build/Checks':
        raise ValueError('Use isolated Original Build/Checks evidence directory')
    return runtime,base


def fixture(runtime,root):
    root.mkdir(exist_ok=False)
    material_fixture(root)
    for rel,digest in mat.BLEND_SOURCE_PINS.items():
        raw=(runtime/rel).read_bytes()
        assert sha(raw)==digest
        assert (CHECKOUT/('GameSource/'+rel.removeprefix('Source/'))).read_bytes()==raw
        put(root,rel,raw)
    assert mat.blend_pins(root)==mat.BLEND_SOURCE_PINS
    return root


def blend_png(size=(32,16)):
    w,h=size
    # Four bands retain fully transparent, intermediate and fully opaque
    # source alpha at each base quality, and exercise alpha-aware mips.
    image=Image.new('RGBA',size)
    image.putdata([(11+x%17,22+y%13,33,(0,64,160,255)[min(3,x*4//w)]) for y in range(h) for x in range(w)])
    out=io.BytesIO();image.save(out,'PNG');return out.getvalue()


def request(mips=True,amount=AMOUNT):
    data=cutout_request(mipmaps=mips,cutout=False)
    data['name']=NAME
    data['materials'][1].update({'png':base64.b64encode(blend_png()).decode(),'alpha_mode':'blend','blend_amount':amount})
    return data


def tree(root):
    return {p.relative_to(root).as_posix():sha(p.read_bytes()) for p in root.rglob('*') if p.is_file()}


def check_dds(raw,art,size,mips,amount,stats):
    with Image.open(io.BytesIO(art)) as im:
        expected=im.convert('RGBA')
    if expected.size!=size:expected=expected.resize(size,Image.Resampling.BOX)
    sizes=mat.mip_sizes(size) if mips else [size]
    assert raw[:4]==b'DDS ' and struct.unpack_from('<8I',raw,76)==(32,0x41,0,32,0xff0000,0xff00,0xff,0xff000000)
    assert struct.unpack_from('<I',raw,28)[0]==(len(sizes) if mips else 0)
    assert len(stats)==len(sizes)
    offset=128
    for dims,row in zip(sizes,stats):
        w,h=dims; pixels=list(expected.getdata());alphas=[v[3] for v in pixels]
        bgra=b''.join(bytes((b,g,r,a)) for r,g,b,a in pixels)
        assert raw[offset:offset+len(bgra)]==bgra
        assert row=={'width':w,'height':h,'zero_pixels':alphas.count(0),
                    'partial_pixels':sum(0<a<255 for a in alphas),'full_pixels':alphas.count(255),
                    'total_pixels':w*h,'min_alpha':min(alphas),'max_alpha':max(alphas),
                    'max_scaled_alpha_numerator':max(alphas)*amount,'scaled_alpha_denominator':255}
        offset+=len(bgra)
        expected=expected.resize((max(1,w//2),max(1,h//2)),Image.Resampling.BOX)
    assert offset==len(raw)


def verify_zip(blob,root,expected_request=None):
    with zipfile.ZipFile(io.BytesIO(blob)) as z:
        assert z.testzip() is None
        doc=json.loads(z.read('manifest.json'));m=doc['validation'];rows=doc['files']
        assert len(rows)==5 and all(sha(z.read(r['path']))==r['after'] and not (root/r['path']).exists() for r in rows)
        assert z.read(rows[0]['path'])==z.read(rows[1]['path'])
        raw=z.read(rows[0]['path']);name=m['name']+'.o3d'
        material=m['materials'][1];amount=material['native_amount']
        assert material['alpha_mode']=='blend' and material['native_effect']==2 and material['alpha_ref']==0
        assert m['blend_review']['native_source_pins']==mat.BLEND_SOURCE_PINS
        assert not m['blend_review']['native_render_verified'] and not m['blend_review']['depth_write_disabled_by_material']
        assert not m['registered'] and not m['deployment_supported'] and not m['native_engine_verified']
        for lod in range(len(m['lods'])):
            model=nm.parse(raw,name,True,lod,edit_detail=True);o=next(o for o in model['objects'] if o['group']==lod)
            assert o['flags']==(int(any(b['material']==1 for b in o['blocks'])),0,0)
            for row,block in zip(o['blocks'],effect_blocks(raw,o)):
                assert block[3:]==(2 if row['material']==1 else 0,amount if row['material']==1 else 0,0,*([0]*28))
            assert not any(b['material']==1 for b in o['blocks']) or o['blocks'][-1]['material']==1
            if model['collision']:assert model['collision']['flags']==(0,0,0)
        inputs=json.loads(z.read('inputs/materials.json'));assert inputs[1]['alpha_mode']=='blend' and inputs[1]['blend_amount']==amount
        art=z.read('inputs/textures/'+material['texture'][:-4]+'.png')
        if expected_request:
            assert art==base64.b64decode(expected_request['materials'][1]['png'])
        for v in material['quality_variants']:
            check_dds(z.read(v['path']),art,(v['width'],v['height']),bool(v.get('mip_levels')),amount,v['blend_coverage'])
        assert b'zero-alpha fragments may still write depth' in z.read('REGISTRATION-REVIEW.txt')
        return m


class BlendTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        rt,base=evidence()
        cls.base=base/'backend'
        cls.base.mkdir(exist_ok=False)
        cls.root=fixture(rt,cls.base/'resources')
        cls.before=tree(cls.root)
        cls.drafts=cls.base/'drafts'

    @classmethod
    def tearDownClass(cls):
        assert tree(cls.root)==cls.before

    def test_every_blend_dds_pixel_and_level(self):
        art=blend_png()
        for mips in (False,True):
            for folder,size in zip(mat.DIRS,[(32,16),(16,8),(8,4)]):
                dds=mat.convert_png(art,mipmaps=mips,alpha_mode='blend')[folder]
                check_dds(dds,art,size,mips,AMOUNT,mat.blend_coverage(dds,AMOUNT))

    def test_alpha_mode_explicit_and_valid_amount(self):
        for art in (png(),png(alpha=0),cutout_png()):
            with self.assertRaisesRegex(ValueError,'intermediate source alpha'):
                mat.convert_png(art,alpha_mode='blend')
        with self.assertRaisesRegex(ValueError,'require an opaque PNG'):mat.convert_png(blend_png())
        with self.assertRaisesRegex(ValueError,'binary alpha'):mat.convert_png(blend_png(),alpha_mode='cutout')
        for amount in (0,255,-1,True,192.0,None,'192'):
            with self.subTest(amount=amount),self.assertRaisesRegex(ValueError,'amount 1-254'):create.plan(request(amount=amount),self.root)
        d=request();del d['materials'][1]['blend_amount']
        with self.assertRaisesRegex(ValueError,'explicit integer'):create.plan(d,self.root)
        d=request();d['materials'][0]['blend_amount']=192
        with self.assertRaisesRegex(ValueError,'only valid'):create.plan(d,self.root)

    def test_exact_native_splice_and_order(self):
        data=request();raw,m,gs,coll=create.plan(data,self.root)
        opaque=cutout_request(cutout=False);opaque['name']=NAME
        old,_,_,_=create.plan(opaque,self.root)
        expect=bytearray(old)
        for lod in range(len(gs)):
            model=nm.parse(old,NAME+'.o3d',True,lod,edit_detail=True)
            o=next(o for o in model['objects'] if o['group']==lod)
            if any(b['material']==1 for b in o['blocks']):
                struct.pack_into('<i',expect,o['edit_offsets']['bounds']+24,1)
                last=o['materials'][-1];start=last['name_offset']+4+last['name_length']+4
                for k,b in enumerate(o['blocks']):
                    if b['material']==1:struct.pack_into('<2i',expect,start+k*136+12,2,AMOUNT)
        self.assertEqual(raw,bytes(expect))
        self.assertTrue(all(v['blend_last'] for v in m['blend_review']['lod_block_order']))
        self.assertFalse(m['blend_review']['native_triangle_sort_verified'])
        self.assertFalse(m['blend_review']['native_world_sort_verified'])

    def test_order_and_lod_guards(self):
        data=request();data['materials'].reverse()
        with self.assertRaisesRegex(ValueError,'mapped last'):create.plan(data,self.root)
        data=request();data['lods']=[LOW,MID,LOW]
        with self.assertRaisesRegex(ValueError,'appear in LOD 0'):create.plan(data,self.root)
        data=request();data['materials'][0].update({'texture':'tex_other_blend.dds','png':base64.b64encode(blend_png()).decode(),'alpha_mode':'blend','blend_amount':200})
        with self.assertRaisesRegex(ValueError,'one blended material'):create.plan(data,self.root)

    def test_native_pins_and_low_effective_alpha(self):
        rel=next(iter(mat.BLEND_SOURCE_PINS));p=self.root/rel;original=p.read_bytes()
        try:
            p.write_bytes(original+b'\n// drift')
            with self.assertRaisesRegex(ValueError,'renderer revision'):create.plan(request(),self.root)
        finally:p.write_bytes(original)
        data=request(amount=1);data['materials'][1]['png']=base64.b64encode(png(alpha=1)).decode()
        with self.assertRaisesRegex(ValueError,'effectively invisible'):create.plan(data,self.root)

    def test_exact_archive_and_replay_guards(self):
        data=request();p=create.preview(data,self.root)
        doc=create.draft({'request':data,'plan_sha256':p['plan_sha256']},self.root,drafts=self.drafts)
        blob,name=create.archive(doc['id'],self.root,drafts=self.drafts)
        self.assertEqual(name,NAME)
        m=verify_zip(blob,self.root,data)
        self.assertEqual(m['plan_sha256'],p['plan_sha256'])
        with (self.base/'blended-model-review.zip').open('xb') as f:f.write(blob)
        folder=self.drafts/doc['id']
        self.assertTrue(all('legacy blended DDS' in r['diff'] for r in create.review(self.root,folder,doc)['files'][2:]))
        tamper=folder/'files'/doc['files'][2]['path'];old=tamper.read_bytes()
        try:
            tamper.write_bytes(old+b'x')
            with self.assertRaisesRegex(ValueError,'exact replay'):create.archive(doc['id'],self.root,drafts=self.drafts)
        finally:tamper.write_bytes(old)

    def test_opaque_and_cutout_baseline_exact(self):
        # Original plan and DDS outputs are compared against the previous
        # committed codecs outside this suite by the checkpoint runner.
        for data in (cutout_request(cutout=False),cutout_request()):
            raw,m,_,_=create.plan(data,self.root)
            self.assertNotIn('blend_review',m)
            self.assertFalse(m['native_engine_verified'])


if __name__=='__main__':
    unittest.main(verbosity=2)
