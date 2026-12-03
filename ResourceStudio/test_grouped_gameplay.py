"""Gameplay group native regeneration and guarded field edits."""
from __future__ import annotations

import copy
import json
import tempfile
import unittest
from pathlib import Path

import grouped_original_json as grouped
import studio_profile


class GroupedGameplayTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.bundle = studio_profile.WORK / 'ResourceStudioGroupedOriginal'
        cls.group = json.loads((cls.bundle / 'gameplay.json').read_text(encoding='utf-8'))

    def test_exact_roundtrip(self):
        with tempfile.TemporaryDirectory() as directory:
            result = grouped.generate(self.group, Path(directory), self.bundle)
            self.assertEqual(result['files'], 12)
            self.assertEqual(result['edited_fields'], 0)
            for source in self.group['sources']:
                generated = Path(directory) / source['side'] / source['native_path']
                self.assertEqual(generated.read_bytes(),
                                 (self.bundle / source['baseline_path']).read_bytes())

    def test_paired_named_edit_and_unilateral_rejection(self):
        edited = copy.deepcopy(self.group)
        for side in ('client', 'server'):
            record = edited['records'][f'{side}/propKarma.txt'][0]
            next(field for field in record['fields'] if field['name'] == 'dwKarmaPoint')['value'] = '50001'
        with tempfile.TemporaryDirectory() as directory:
            result = grouped.generate(edited, Path(directory), self.bundle)
            self.assertEqual(result['edited_fields'], 2)
            self.assertEqual((Path(directory) / 'client/propKarma.txt').read_bytes(),
                             (Path(directory) / 'server/propKarma.txt').read_bytes())
        server_record = edited['records']['server/propKarma.txt'][0]
        next(field for field in server_record['fields'] if field['name'] == 'dwKarmaPoint')['value'] = '50000'
        with tempfile.TemporaryDirectory() as directory:
            with self.assertRaisesRegex(ValueError, 'paired settings edit required'):
                grouped.generate(edited, Path(directory), self.bundle)

    def test_unknown_argument_rejected(self):
        edited = copy.deepcopy(self.group)
        for side in ('client', 'server'):
            edited['records'][f'{side}/propDropEvent.inc'][0]['fields'][1]['value'] = '99999'
        with tempfile.TemporaryDirectory() as directory:
            with self.assertRaisesRegex(ValueError, 'meaning unverified'):
                grouped.generate(edited, Path(directory), self.bundle)

    def test_named_numeric_column_rejects_text(self):
        edited = copy.deepcopy(self.group)
        for side in ('client', 'server'):
            record = edited['records'][f'{side}/propKarma.txt'][0]
            next(field for field in record['fields'] if field['name'] == 'dwKarmaPoint')['value'] = 'not_a_number'
        with tempfile.TemporaryDirectory() as directory:
            with self.assertRaisesRegex(ValueError, 'requires a number'):
                grouped.generate(edited, Path(directory), self.bundle)


if __name__ == '__main__':
    unittest.main()
