import unittest
from pathlib import Path

import model_object_json as model


HERE = Path(__file__).resolve().parent
SOURCE = HERE.parent / 'GameSource' / 'resource'
ASSETS = HERE / 'Json/BINARY-ASSET-METADATA-2026-12-03.json'


class ModelObjectJsonTests(unittest.TestCase):
    def test_current_models_roundtrip_and_asset_links(self):
        raw = (SOURCE / 'mdlObj.inc').read_bytes()
        self.assertEqual(model.restore(model.envelope(raw)), raw)
        report = model.inspect(SOURCE / 'mdlObj.inc', SOURCE / 'defineObj.h', ASSETS)
        self.assertEqual(report['counts']['models'], 754)
        self.assertEqual(report['counts']['resolved_assets'], 718)
        self.assertEqual(report['counts']['missing_assets'], 2)
        self.assertEqual(report['counts']['sfx_script_unverified'], 34)
        self.assertEqual(report['counts']['unresolved_object_ids'], 0)
        missing = {row['name'] for row in report['records'] if row['asset_state'] == 'missing'}
        self.assertEqual(missing, {'MaEveHalloween', 'dunTest'})

    def test_malformed_structure_rejected(self):
        with self.assertRaisesRegex(ValueError, 'Unclosed'):
            model.parse(b'"obj" 0\n{\n"Thing" 1 MODELTYPE_MESH "" 0 0 0 1 0 0 0 1\n', {})
        with self.assertRaisesRegex(ValueError, 'row width'):
            model.parse(b'"obj" 0\n{\n"Thing" 1 MODELTYPE_MESH "" 0\n}\n', {})

    def test_stale_envelope_rejected(self):
        doc = model.envelope(b'"obj" 0\n{\n}\n')
        doc['lines'][0][0] = '"other" 0'
        with self.assertRaisesRegex(ValueError, 'source hash mismatch'):
            model.restore(doc)


if __name__ == '__main__':
    unittest.main()
