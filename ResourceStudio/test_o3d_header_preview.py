from __future__ import annotations

import hashlib
import base64
import io
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import asset_preview
from PIL import Image
from o3d_header_preview import header_preview
from o3d_mesh_preview import parse_bind_pose


ROOT = Path(__file__).resolve().parents[1]
MODELS = (
    'Mvr_SwKeakoon.o3d', 'Mvr_Flbyrigen.o3d', 'mvr_Scopicon.o3d',
    'Mvr_Rockepeller.o3d', 'Mvr_carrierbomb.o3d',
    'Mvr_AxKeakoon.o3d', 'Mvr_RoachFl.o3d', 'mvr_Trilipy.o3d',
)


class O3DHeaderPreviewTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.has_original_models = (ROOT / 'Client' / 'Model' / MODELS[0]).is_file()

    def test_eight_original_pet_models_have_native_headers(self):
        if not self.has_original_models:
            self.skipTest('Original Client model assets are not present in this checkout')
        for filename in MODELS:
            with self.subTest(filename=filename):
                path = ROOT / 'Client' / 'Model' / filename
                digest = hashlib.sha256(path.read_bytes()).hexdigest()
                metadata = asset_preview.preview(path, digest)
                self.assertEqual(metadata['kind'], 'model')
                self.assertEqual(metadata['embedded_name'].casefold(), filename.casefold())
                self.assertLessEqual(metadata['bounds_min'][1], metadata['bounds_max'][1])
                self.assertIn('preview_data_url', metadata)
                with Image.open(io.BytesIO(base64.b64decode(
                        metadata['preview_data_url'].split(',', 1)[1]))) as portrait:
                    self.assertEqual(portrait.size, (256, 256))
                    self.assertIsNotNone(portrait.getbbox())

    def test_eight_original_pet_meshes_consume_exact_native_bytes(self):
        if not self.has_original_models:
            self.skipTest('Original Client model assets are not present in this checkout')
        for filename in MODELS:
            with self.subTest(filename=filename):
                path = ROOT / 'Client' / 'Model' / filename
                model = parse_bind_pose(path.read_bytes(), filename)
                self.assertEqual(model['parsed_bytes'], model['total_bytes'])
                self.assertEqual(sum(model['group_counts']), len(model['objects']))
                self.assertTrue(any(obj['indices'] for obj in model['objects']))

    def test_rejects_wrong_name_and_truncation(self):
        if not self.has_original_models:
            self.skipTest('Original Client model assets are not present in this checkout')
        raw = (ROOT / 'Client' / 'Model' / MODELS[0]).read_bytes()
        with self.assertRaises(ValueError):
            header_preview(raw, 'not-this-model.o3d')
        with self.assertRaises(ValueError):
            header_preview(raw[:50], MODELS[0])

    def test_staged_icons_match_eight_native_models(self):
        manifest = ROOT / 'ResourceStudio' / 'GeneratedPetIcons' / 'manifest.json'
        import json
        rows = json.loads(manifest.read_text(encoding='utf-8'))['rows']
        self.assertEqual(len(rows), 8)
        for row in rows:
            with self.subTest(icon=row['icon']):
                icon = manifest.parent / row['icon']
                self.assertEqual(hashlib.sha256(icon.read_bytes()).hexdigest(),
                                 row['icon_sha256'])
                with Image.open(icon) as image:
                    self.assertEqual(image.size, (32, 32))
                    self.assertIsNotNone(image.getbbox())


if __name__ == '__main__':
    unittest.main()
