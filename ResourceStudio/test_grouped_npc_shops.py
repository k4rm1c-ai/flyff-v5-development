"""NPC vendor rows are source-backed and regenerate exact native scripts."""
from __future__ import annotations

import copy
import json
import tempfile
import unittest
from pathlib import Path

import grouped_original_json as grouped
import npc_shop_json as shops
import studio_profile


class NpcShopTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.bundle = studio_profile.WORK / 'ResourceStudioGroupedOriginal'
        cls.group = json.loads((cls.bundle / 'npcs.json').read_text(encoding='utf-8'))

    def test_all_vendor_rows_and_exact_roundtrip(self):
        self.assertEqual(len(self.group['shops']['client/character.inc']), 263)
        self.assertEqual(len(self.group['shops']['client/character-school.inc']), 2090)
        with tempfile.TemporaryDirectory() as directory:
            result = grouped.generate(self.group, Path(directory), self.bundle)
            self.assertEqual(result['files'], 4)
            self.assertEqual(result['edited_fields'], 0)
            for source in self.group['sources']:
                self.assertEqual((Path(directory) / source['side'] / source['native_path']).read_bytes(),
                                 (self.bundle / source['baseline_path']).read_bytes())

    def test_paired_vendor_quantity_edit(self):
        edited = copy.deepcopy(self.group)
        for side in ('client', 'server'):
            edited['shops'][f'{side}/character.inc'][0]['fields']['total_number'] = '51'
        with tempfile.TemporaryDirectory() as directory:
            result = grouped.generate(edited, Path(directory), self.bundle)
            self.assertEqual(result['edited_fields'], 2)
            client = (Path(directory) / 'client/character.inc').read_bytes()
            self.assertEqual(client, (Path(directory) / 'server/character.inc').read_bytes())
            self.assertEqual(shops.records(client, 'character.inc')[0]['fields']['total_number'], '51')
        edited['shops']['server/character.inc'][0]['fields']['total_number'] = '50'
        with tempfile.TemporaryDirectory() as directory:
            with self.assertRaisesRegex(ValueError, 'paired NPC shop edit required'):
                grouped.generate(edited, Path(directory), self.bundle)

    def test_invalid_vendor_range_rejected(self):
        edited = copy.deepcopy(self.group)
        for side in ('client', 'server'):
            edited['shops'][f'{side}/character.inc'][0]['fields']['unique_max'] = '0'
        with tempfile.TemporaryDirectory() as directory:
            with self.assertRaisesRegex(ValueError, 'numeric range'):
                grouped.generate(edited, Path(directory), self.bundle)


if __name__ == '__main__':
    unittest.main()
