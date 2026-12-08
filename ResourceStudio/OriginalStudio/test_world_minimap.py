"""Read-only world preview verification against native and isolated fixtures."""
import base64,io,struct,tempfile,unittest,shutil
from pathlib import Path
import numpy as np
from PIL import Image
import native_world_minimap as m,native_multitile as mt,native_world_surface as s,workspace as ws
from native_ui import sha
ROOT=ws.ROOT
WORLD='Client/World/DuDaDk/DuDaDk.rgn'
MADRIGAL='Client/World/WdMadrigal/WdMadrigal.rgn'
REQ={'world':WORLD,'resolution':16,'water':True,'relief':True}

def image(data):
    raw=base64.b64decode(data['image'],validate=True)
    assert sha(raw)==data['image_sha256']
    with Image.open(io.BytesIO(raw)) as im:
        assert im.format=='PNG' and im.size==(data['width'],data['height'])
        return np.asarray(im.convert('RGB')).copy()

def put(root,rel,raw):
    p=root/rel;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(raw)

def fixture(root):
    for rel in (WORLD,WORLD[:-4]+'.wld','Server/Resource/'+WORLD[7:-4]+'.wld',s.CATALOG):
        put(root,rel,(ROOT/rel).read_bytes())
    names,_=s.read_catalog(root)
    # Isolated fixture with one present tile; absent tiles are deliberate.
    rel=mt.tile_id(WORLD,0,0);raw=(ROOT/rel).read_bytes();put(root,rel,raw)
    _,_,layers,_=m.landscape(raw,16)
    for tid,enabled,_ in layers:
        if enabled.any() and tid in names:
            p='Client/World/Texture/'+names[tid];put(root,p,(ROOT/p).read_bytes())
    return rel,raw

class MinimapTests(unittest.TestCase):
    def test_full_registered_world(self):
        d=m.generate({**REQ,'world':MADRIGAL},ROOT)
        self.assertEqual((d['width'],d['height']),(480,480))
        self.assertEqual(d['rendered_tiles'],900)
        self.assertEqual(d['declared_tiles'],900)
        self.assertEqual(d['missing_tiles'],[])
        self.assertEqual(d['missing_textures'],[])
        self.assertGreater(d['available_textures_used'],40)
        self.assertGreater(d['water_patches'],1000)
        self.assertGreater(float(image(d).std()),10)
    def test_options_and_determinism(self):
        a=m.generate(REQ,ROOT);b=m.generate(REQ,ROOT)
        self.assertEqual(a['source_fingerprint'],b['source_fingerprint'])
        self.assertEqual(a['image_sha256'],b['image_sha256'])
        c=m.generate({**REQ,'water':False},ROOT);d=m.generate({**REQ,'relief':False},ROOT)
        self.assertNotEqual(a['image_sha256'],c['image_sha256'])
        self.assertNotEqual(a['image_sha256'],d['image_sha256'])
        self.assertEqual(a['water_patches'],c['water_patches'])
        self.assertNotEqual(a['source_fingerprint'],c['source_fingerprint'])
        q=m.generate({**REQ,'resolution':64},ROOT)
        self.assertEqual(image(q).shape,(320,320,3))
    def test_missing_tiles_and_texture_are_explicit(self):
        with tempfile.TemporaryDirectory() as td:
            root=Path(td);rel,raw=fixture(root)
            a=m.generate(REQ,root)
            self.assertEqual(a['rendered_tiles'],1);self.assertEqual(len(a['missing_tiles']),24)
            self.assertEqual(a['missing_textures'],[])
            self.assertTrue(np.all(image(a)[16:32,16:32]==np.array(m.MISSING)))
            p=next((root/'Client/World/Texture').iterdir());p.unlink()
            b=m.generate(REQ,root);self.assertEqual(len(b['missing_textures']),1)
            self.assertNotEqual(a['source_fingerprint'],b['source_fingerprint'])
            self.assertEqual((root/rel).read_bytes(),raw)
    def test_height_collision_classes_are_removed(self):
        rel=mt.tile_id(WORLD,0,0);raw=(ROOT/rel).read_bytes()
        original=m.landscape(raw,16)[1]
        changed=bytearray(raw)
        # A flat native height sample with class=4 must decode as 100, not 4100.
        struct.pack_into('<16641f',changed,12,*([4100.]*16641))
        actual=m.landscape(changed,16)[1]
        self.assertTrue(np.all(actual==100.))
        self.assertTrue(np.isfinite(original).all())
    def test_malformed_native_tile_and_request_rejected(self):
        with tempfile.TemporaryDirectory() as td:
            root=Path(td);rel,raw=fixture(root)
            bad=bytearray(raw);bad[m.START-1]=255;put(root,rel,bad)
            with self.assertRaisesRegex(ValueError,'layer count'):m.generate(REQ,root)
        for q in ({**REQ,'resolution':128},{**REQ,'resolution':True},{**REQ,'water':1},{**REQ,'world':'../outside'},{**REQ,'other':0}):
            with self.assertRaises(ValueError):m.generate(q,ROOT)
    def test_source_fingerprint_changes_with_native_bytes(self):
        with tempfile.TemporaryDirectory() as td:
            root=Path(td);rel,raw=fixture(root)
            a=m.generate(REQ,root);edited=bytearray(raw);v=struct.unpack_from('<f',edited,12)[0]
            struct.pack_into('<f',edited,12,v+.125);put(root,rel,edited)
            b=m.generate(REQ,root)
            self.assertNotEqual(a['source_fingerprint'],b['source_fingerprint'])
            self.assertEqual((root/rel).read_bytes(),bytes(edited))
if __name__=='__main__':unittest.main(verbosity=2)
