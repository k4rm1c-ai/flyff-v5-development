"""World registry JSON conversion checks against the current source and QA manifest."""
import json
import unittest
import hashlib
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import world_links_json as world


class WorldLinksTests(unittest.TestCase):
    def setUp(self):
        # The original archived QA fixture remains authoritative in the
        # Git checkout. The installed Original tree uses its actual world
        # files instead, never a fabricated copy of that old manifest.
        self.installed = (world.ROOT / 'Source/resource/World.inc').is_file() and (world.ROOT / 'Client/World').is_dir()
        root = world.ROOT / ('Source/resource' if self.installed else 'GameSource/resource')
        self.source = root / 'World.inc'
        self.defines = root / 'defineWorld.h'
        self.manifest = world.HERE / 'Json/BINARY-ASSET-METADATA-2026-12-03.json'

    def installed_manifest(self):
        roots = {'client': world.ROOT / 'Client', 'server': world.ROOT / 'Server/Resource'}
        files = [(side, base, p) for side, base in roots.items()
                 for p in (base / 'World').rglob('*')
                 if p.is_file() and p.suffix.lower() in ('.wld', '.rgn', '.dyo', '.lnd')]
        def read(entry):
            side, base, p = entry
            raw = p.read_bytes()
            return hashlib.sha256(raw).hexdigest(), [side, p.relative_to(base).as_posix()]
        assets = {}
        with ThreadPoolExecutor(max_workers=16) as pool:
            for digest, location in pool.map(read, files):
                assets.setdefault(digest, {'family': 'world', 'locations': []})['locations'].append(location)
        temp = tempfile.TemporaryDirectory(prefix='original-world-test-')
        self.addCleanup(temp.cleanup)
        path = Path(temp.name) / 'world-assets.json'
        path.write_text(json.dumps({'schema': 'flyff-binary-asset-metadata-v1',
                                    'catalog_drift': [], 'assets': assets,
                                    'scope': 'Fresh hash inventory of installed Client and Server world assets'}),
                        encoding='utf-8')
        return path

    def test_exact_byte_roundtrip_and_hash_guard(self):
        for path in (self.source, self.defines):
            raw = path.read_bytes()
            doc = world.envelope(raw, path.name)
            self.assertEqual(world.restore(doc), raw)
            doc['lines'][0][0] += 'changed'
            with self.assertRaises(ValueError):
                world.restore(doc)

    def test_current_links(self):
        manifest = self.installed_manifest() if self.installed else self.manifest
        report = world.inspect(self.source, self.defines, manifest)
        self.assertEqual(report['counts'], {'worlds': 10, 'resolved_world_scripts': 5,
                                           'missing_world_scripts': 5, 'ambiguous_world_scripts': 0})
        self.assertEqual({x['folder'] for x in report['worlds'] if x['world_script_state'] == 'resolved'},
                         {'WdMadrigal', 'WdKebaras', 'WdEvent01', 'DuFlMas', 'DuDaDk'})
        madrigal = next(x for x in report['worlds'] if x['folder'] == 'WdMadrigal')
        self.assertEqual(madrigal['world_id'], 1)
        self.assertEqual(madrigal['directory_asset_counts']['.lnd'], 900)
        self.assertEqual(madrigal['world_script_sides'], ['client', 'server'])
        if not self.installed:
            self.assertEqual(json.loads((world.HERE / 'Json/World.inc.links.json').read_text(encoding='utf-8'))['counts'], report['counts'])
        else:
            # In the installed profile independently verify actual
            # directory population and paired terrain identity.
            client = world.ROOT / 'Client/World/WdMadrigal'
            server = world.ROOT / 'Server/Resource/World/WdMadrigal'
            self.assertEqual(len(list(client.glob('*.lnd'))), 900)
            self.assertEqual(len(list(server.glob('*.lnd'))), 900)
            self.assertTrue(all(len(x['content_hashes']) == 1 and x['sides'] == ['client', 'server']
                                for x in madrigal['directory_assets'] if x['extension'] == '.lnd'))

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
