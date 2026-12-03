"""NPC shop field drafts preserve paired native files and reject unsafe edits."""
import hashlib
import json
import tempfile
import unittest
from pathlib import Path

import npc_shop_json
import npc_shop_studio
import studio_profile


class NpcShopStudioTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.root = studio_profile.original_runtime()
        cls.bundle = studio_profile.WORK / 'ResourceStudioGroupedOriginal'
        cls.group = json.loads((cls.bundle / 'npcs.json').read_text(encoding='utf-8'))
        cls.row = cls.group['shops']['client/character.inc'][0]

    def test_field_help_and_paired_native_draft(self):
        guide = {row['field']: row for row in npc_shop_studio.field_guide()}
        self.assertIn('rarity', guide['unique_min']['help'])
        self.assertFalse(guide['total_number']['editable'])
        old = self.row['fields']['unique_max']
        new = str(int(old) + 1)
        before_hash = hashlib.sha256((self.root / 'Client/character.inc').read_bytes()).hexdigest()
        with tempfile.TemporaryDirectory() as directory:
            result = npc_shop_studio.save({
                'source_file': 'character.inc', 'id': self.row['id'],
                'field': 'unique_max', 'value': new,
            }, root=self.root, bundle=self.bundle, drafts=Path(directory))
            destination = Path(result['saved'])
            client = (destination / 'Native/client/character.inc').read_bytes()
            server = (destination / 'Native/server/character.inc').read_bytes()
            self.assertEqual(client, server)
            self.assertEqual(npc_shop_json.records(client, 'character.inc')[0]['fields']['unique_max'], new)
            self.assertEqual(json.loads((destination / 'review.json').read_text())['before'], old)
            self.assertFalse(result['runtime_modified'])
        self.assertEqual(hashlib.sha256((self.root / 'Client/character.inc').read_bytes()).hexdigest(), before_hash)

    def test_invalid_kind_slot_and_noop_rejected(self):
        base = {'source_file': 'character.inc', 'id': self.row['id']}
        with tempfile.TemporaryDirectory() as directory:
            options = {'root': self.root, 'bundle': self.bundle, 'drafts': Path(directory)}
            with self.assertRaisesRegex(ValueError, 'not defined'):
                npc_shop_studio.save({**base, 'field': 'item_kind3', 'value': 'IK3_DOES_NOT_EXIST'}, **options)
            with self.assertRaisesRegex(ValueError, 'numeric range'):
                npc_shop_studio.save({**base, 'field': 'vendor_slot', 'value': '4'}, **options)
            with self.assertRaisesRegex(ValueError, 'numeric range'):
                npc_shop_studio.save({**base, 'field': 'unique_max', 'value': '400'}, **options)
            with self.assertRaisesRegex(ValueError, 'unchanged'):
                npc_shop_studio.save({**base, 'field': 'vendor_slot',
                                      'value': self.row['fields']['vendor_slot']}, **options)
            with self.assertRaisesRegex(ValueError, 'editable'):
                npc_shop_studio.save({**base, 'field': 'total_number', 'value': '99'}, **options)


if __name__ == '__main__':
    unittest.main()
