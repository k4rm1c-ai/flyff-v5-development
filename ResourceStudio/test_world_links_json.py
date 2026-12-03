"""World registry JSON conversion checks against the current source and QA manifest."""
import json
import unittest
from pathlib import Path

import world_links_json as world


class WorldLinksTests(unittest.TestCase):
    def setUp(self):
        self.source = world.ROOT / 'GameSource/resource/World.inc'
        self.defines = world.ROOT / 'GameSource/resource/defineWorld.h'
        self.manifest = world.HERE / 'Json/BINARY-ASSET-METADATA-2026-12-03.json'

    def test_exact_byte_roundtrip_and_hash_guard(self):
        for path in (self.source, self.defines):
            raw = path.read_bytes()
            doc = world.envelope(raw, path.name)
            self.assertEqual(world.restore(doc), raw)
            doc['lines'][0][0] += 'changed'
            with self.assertRaises(ValueError):
                world.restore(doc)

    def test_current_links(self):
        report = world.inspect(self.source, self.defines, self.manifest)
        self.assertEqual(report['counts'], {'worlds': 10, 'resolved_world_scripts': 5,
                                           'missing_world_scripts': 5, 'ambiguous_world_scripts': 0})
        self.assertEqual({x['folder'] for x in report['worlds'] if x['world_script_state'] == 'resolved'},
                         {'WdMadrigal', 'WdKebaras', 'WdEvent01', 'DuFlMas', 'DuDaDk'})
        madrigal = next(x for x in report['worlds'] if x['folder'] == 'WdMadrigal')
        self.assertEqual(madrigal['world_id'], 1)
        self.assertEqual(madrigal['directory_asset_counts']['.lnd'], 900)
        self.assertEqual(madrigal['world_script_sides'], ['client', 'server'])
        self.assertEqual(json.loads((world.HERE / 'Json/World.inc.links.json').read_text(encoding='utf-8'))['counts'], report['counts'])

    def test_duplicate_registration_rejected(self):
        ids = world.definitions(self.defines.read_bytes())
        with self.assertRaisesRegex(ValueError, 'Duplicate world registration'):
            world.parse_worlds(b'WI_WORLD_TEST "WdTest"\nWI_WORLD_TEST "WdTest2"\n', ids)

    def test_world_script_known_and_unknown_tokens(self):
        parsed = world.parse_wld(b'// comment\r\nsize 30, 30\r\nnewFeature 5\r\n')
        self.assertEqual(parsed['known_loader_tokens'][0]['token'], 'size')
        self.assertEqual(parsed['uncharacterized_tokens'][0]['token'], 'newFeature')


if __name__ == '__main__':
    unittest.main()
