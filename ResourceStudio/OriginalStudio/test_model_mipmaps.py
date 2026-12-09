"""Opaque DDS mip chains: exact legacy format, replay and isolated packages."""
import base64
import io
import json
import struct
import tempfile
import unittest
import zipfile
from pathlib import Path
from PIL import Image

import native_model_create as create
import native_model_materials as mat
from native_ui import sha

OBJ = 'v 0 0 0\nv 1 0 0\nv 0 1 0\nvt 0 0\nvt 1 0\nvt 0 1\nusemtl Opaque\nf 1/1 2/2 3/3\n'
TEX = 'tex_studio_mip_fixture.dds'


def png(size=(32, 16), alpha=255):
    im = Image.new('RGBA', size)
    im.putdata([(x % 256, y % 256, (x+y) % 256, alpha)
                for y in range(size[1]) for x in range(size[0])])
    out = io.BytesIO()
    im.save(out, 'PNG')
    return out.getvalue()


def put(root, rel, data):
    p = root / rel
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_bytes(data)
    return p


def fixture(root):
    for rel in create.REGISTRIES:
        put(root, rel, b'// isolated empty registry fixture\n')
    for folder, raw in mat.convert_png(png()).items():
        put(root, 'Client/Model/' + folder + '/aaaa.dds', raw)


def request(mips=True):
    row = {'name': 'Opaque', 'texture': TEX, 'png': base64.b64encode(png()).decode()}
    if mips:
        row['mipmaps'] = True
    return {'name': 'obj_studio_mip_fixture', 'texture': '', 'lods': [OBJ],
            'collision_mode': 'none', 'collision_obj': '', 'materials': [row]}


class MipTests(unittest.TestCase):
    def test_exact_legacy_headers_and_each_pixel(self):
        source = png()
        flat = mat.convert_png(source)
        chains = mat.convert_png(source, mipmaps=True)
        for folder, sizes in zip(mat.DIRS, [
            [(32,16),(16,8),(8,4),(4,2),(2,1),(1,1)],
            [(16,8),(8,4),(4,2),(2,1),(1,1)],
            [(8,4),(4,2),(2,1),(1,1)]
        ]):
            dds = chains[folder]
            self.assertEqual(dds[:4], b'DDS ')
            self.assertEqual(struct.unpack_from('<I', dds, 8)[0], 0x2100f)
            self.assertEqual(struct.unpack_from('<I', dds, 28)[0], len(sizes))
            self.assertEqual(struct.unpack_from('<I', dds, 108)[0], 0x401008)
            self.assertEqual(struct.unpack_from('<8I', dds, 76),
                             (32,0x41,0,32,0xff0000,0xff00,0xff,0xff000000))
            self.assertEqual(dds[128:len(flat[folder])], flat[folder][128:])
            with Image.open(io.BytesIO(source)) as original:
                expected = original.convert('RGBA').resize(sizes[0], Image.Resampling.BOX)
            offset = 128
            for size in sizes:
                self.assertEqual(expected.size, size)
                length = 4 * size[0] * size[1]
                # Independent channel-order assertion for every byte/level.
                expected_bgra = b''.join(bytes((b,g,r,a)) for r,g,b,a in expected.getdata())
                self.assertEqual(dds[offset:offset+length], expected_bgra)
                offset += length
                expected = expected.resize((max(1,size[0]//2),max(1,size[1]//2)), Image.Resampling.BOX)
            self.assertEqual(offset, len(dds))
            with Image.open(io.BytesIO(dds)) as decoded:
                self.assertEqual(decoded.size, sizes[0])
                self.assertEqual(decoded.convert('RGBA').tobytes(),
                                 Image.open(io.BytesIO(flat[folder])).convert('RGBA').tobytes())

    def test_aspect_ratio_clamps_at_one(self):
        self.assertEqual(mat.mip_sizes((4, 32)), [(4,32),(2,16),(1,8),(1,4),(1,2),(1,1)])
        for folder, raw in mat.convert_png(png((4,32)), mipmaps=True).items():
            h,w = struct.unpack_from('<2I', raw, 12)
            sizes = mat.mip_sizes((w,h))
            self.assertEqual(len(raw), 128+sum(a*b*4 for a,b in sizes))
            self.assertEqual(struct.unpack_from('<I', raw, 28)[0], len(sizes))

    def test_default_is_unchanged_and_alpha_stays_blocked(self):
        self.assertEqual(mat.convert_png(png()), mat.convert_png(png(), mipmaps=False))
        for folder, raw in mat.convert_png(png()).items():
            h,w = struct.unpack_from('<2I', raw, 12)
            self.assertEqual(len(raw),128+w*h*4)
            self.assertEqual(struct.unpack_from('<I',raw,28)[0],0)
        for mips in (False,True):
            with self.assertRaisesRegex(ValueError, 'require an opaque PNG'):
                mat.convert_png(png(alpha=128), mipmaps=mips)
        with self.assertRaisesRegex(ValueError, 'boolean'):
            mat.convert_png(png(), mipmaps=1)

    def test_only_new_pngs_and_consistent_duplicate_options(self):
        with tempfile.TemporaryDirectory() as td:
            root=Path(td)
            fixture(root)
            rows=request()['materials']
            with self.assertRaisesRegex(ValueError,'optional only'):
                mat.resolve(root,[{'name':'bad','texture':'aaaa.dds','png':'','mipmaps':True}],create.texture_pin)
            with self.assertRaisesRegex(ValueError,'optional only'):
                mat.resolve(root,[{**rows[0],'mipmaps':'true'}],create.texture_pin)
            with self.assertRaisesRegex(ValueError,'Conflicting uploads or mip options'):
                mat.resolve(root,[rows[0],{**rows[0],'name':'Other','mipmaps':False}],create.texture_pin)
            _,_,payloads,meta=mat.resolve(root,[rows[0],{**rows[0],'name':'Other'}],create.texture_pin)
            self.assertEqual(len(payloads),3)
            self.assertEqual([r['mipmaps'] for r in meta],[True,True])

    def test_package_plan_pins_options_and_exact_archive(self):
        with tempfile.TemporaryDirectory() as td:
            root=Path(td);fixture(root);drafts=root/'isolated-drafts'
            old=create.preview(request(False),root)
            new=create.preview(request(True),root)
            self.assertNotEqual(old['plan_sha256'],new['plan_sha256'])
            self.assertEqual(old['preview_sha256'],new['preview_sha256'])
            self.assertEqual([r['mip_levels'] for r in new['materials'][0]['quality_variants']],[6,5,4])
            self.assertFalse(new['deployment_supported'])
            self.assertFalse(new['native_engine_verified'])
            self.assertFalse(new['registered'])
            d=create.draft({'request':request(),'plan_sha256':new['plan_sha256']},root,drafts=drafts)
            _,m,payloads=create.verify_payloads(root,drafts/d['id'],d)
            with zipfile.ZipFile(io.BytesIO(create.archive(d['id'],root,drafts=drafts)[0])) as z:
                self.assertIsNone(z.testzip())
                self.assertEqual(len(m['files']),5)
                for row in m['files']:
                    self.assertEqual(z.read(row['path']),payloads[row['path']])
                    self.assertEqual(sha(z.read(row['path'])),row['after'])
                    self.assertFalse((root/row['path']).exists())
                self.assertTrue(json.loads(z.read('inputs/materials.json'))[0]['mipmaps'])
                self.assertIn(b'requests four levels',z.read('REGISTRATION-REVIEW.txt'))
                self.assertEqual(z.read('inputs/textures/'+TEX[:-4]+'.png'),png())
            rel=next(row['path'] for row in m['files'] if '/TextureLow/' in row['path'])
            file=drafts/d['id']/'files'/rel
            file.write_bytes(file.read_bytes()[:-1])
            with self.assertRaisesRegex(ValueError,'exact replay'):
                create.archive(d['id'],root,drafts=drafts)

if __name__=='__main__':
    unittest.main(verbosity=2)
