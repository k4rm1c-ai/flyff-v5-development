"""Small synthetic asset union and restore test; never touches game files."""
import json
import tempfile
import unittest
from pathlib import Path

import asset_union_lfs as m


class AssetUnionTests(unittest.TestCase):
    def test_same_path_difference_original_only_and_restore(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            original = root / 'original'
            copied = root / 'copied'
            for base in (original, copied):
                (base / 'Client').mkdir(parents=True)
                (base / 'Server' / 'Resource').mkdir(parents=True)
            (copied / 'Client' / 'a.dds').write_bytes(b'new')
            (copied / 'Server' / 'Resource' / 'a.dds').write_bytes(b'new')
            (original / 'Client' / 'a.dds').write_bytes(b'old')
            (original / 'Client' / 'extra.o3d').write_bytes(b'model')
            metadata = root / 'copied.json'
            metadata.write_text(json.dumps({
                'schema': 'flyff-binary-asset-metadata-v1',
                'catalog_drift': [],
                'assets': {m.sha(copied / 'Client' / 'a.dds'): {
                    'bytes': 3,
                    'locations': [['client', 'a.dds'], ['server', 'a.dds']],
                }},
            }), encoding='utf-8')
            plan = m.plan(original, metadata)
            self.assertEqual(plan['counts']['original_only_paths'], 1)
            self.assertEqual(plan['counts']['same_path_different'], 1)
            self.assertEqual(plan['unique_blobs'], 3)
            package = root / 'package'
            m.stage(plan, m.roots(original, copied), package)
            restored = root / 'restored-original'
            self.assertEqual(m.restore(plan, package, restored, 'original'), 2)
            self.assertEqual((restored / 'Client' / 'a.dds').read_bytes(), b'old')
            self.assertEqual((restored / 'Client' / 'extra.o3d').read_bytes(), b'model')
            copied_out = root / 'restored-copied'
            self.assertEqual(m.restore(plan, package, copied_out, 'copied'), 2)
            self.assertEqual((copied_out / 'Server' / 'Resource' / 'a.dds').read_bytes(), b'new')
            zips = root / 'zip-package'
            index = m.pack_zips(plan, m.roots(original, copied), zips)
            self.assertEqual(len(index['shards']), 16)
            self.assertTrue(all(row['bytes'] < 2_000_000_000 for row in index['shards']))
            zipped_original = root / 'zip-restored-original'
            self.assertEqual(m.restore_zips(zips, zipped_original, 'original'), 2)
            self.assertEqual((zipped_original / 'Client' / 'a.dds').read_bytes(), b'old')
            zipped_copied = root / 'zip-restored-copied'
            self.assertEqual(m.restore_zips(zips, zipped_copied, 'copied'), 2)
            self.assertEqual((zipped_copied / 'Server' / 'Resource' / 'a.dds').read_bytes(), b'new')
            local = root / 'local'
            (local / 'Client').mkdir(parents=True)
            (local / 'Server' / 'Resource').mkdir(parents=True)
            (local / 'Client' / 'a.dds').write_bytes(b'old')
            (local / 'Client' / 'local-only.ani').write_bytes(b'anim')
            extended = m.extend_local(plan, local)
            self.assertEqual(extended['counts']['local_same_path_identical_original'], 1)
            self.assertEqual(extended['counts']['local_only_vs_union_paths'], 1)
            local_zip = root / 'zip-local-package'
            m.pack_zips(extended, m.roots(original, copied, local), local_zip)
            local_out = root / 'zip-restored-local'
            self.assertEqual(m.restore_zips(local_zip, local_out, 'local'), 2)
            self.assertEqual((local_out / 'Client' / 'local-only.ani').read_bytes(), b'anim')


if __name__ == '__main__':
    unittest.main()
