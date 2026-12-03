"""Grouped Original settings regenerate exact bytes and validate paired edits."""
from __future__ import annotations

import copy
import json
import tempfile
import unittest
from pathlib import Path

import grouped_original_json as grouped
import studio_profile


class GroupedSettingsTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.bundle = studio_profile.WORK / 'ResourceStudioGroupedOriginal'
        cls.group = json.loads((cls.bundle / 'settings.json').read_text(encoding='utf-8'))

    def test_exact_original_roundtrip(self):
        with tempfile.TemporaryDirectory() as directory:
            result = grouped.generate(self.group, Path(directory), self.bundle)
            self.assertEqual(result['files'], 8)
            self.assertEqual(result['edited_fields'], 0)
            for source in self.group['sources']:
                side, name = source['side'], source['native_path']
                self.assertEqual((Path(directory) / side / name).read_bytes(),
                                 (self.bundle / source['baseline_path']).read_bytes())

    def test_paired_typed_edit_and_unilateral_rejection(self):
        edited = copy.deepcopy(self.group)
        for side in ('client', 'server'):
            edited['records'][f'{side}/Constant.inc'][0]['fields'][1]['value'] = '1.5'
        with tempfile.TemporaryDirectory() as directory:
            result = grouped.generate(edited, Path(directory), self.bundle)
            self.assertEqual(result['edited_fields'], 2)
            self.assertEqual((Path(directory) / 'client/Constant.inc').read_bytes(),
                             (Path(directory) / 'server/Constant.inc').read_bytes())
            self.assertIn(b'itemDropRate = 1.5',
                          (Path(directory) / 'client/Constant.inc').read_bytes())
        edited['records']['server/Constant.inc'][0]['fields'][1]['value'] = '1.0'
        with tempfile.TemporaryDirectory() as directory:
            with self.assertRaisesRegex(ValueError, 'paired settings edit required'):
                grouped.generate(edited, Path(directory), self.bundle)

    def test_uncharacterized_experience_field_stays_read_only(self):
        edited = copy.deepcopy(self.group)
        record = next(row for row in edited['records']['client/expTable.inc']
                      if any(field['name'].startswith('token_') for field in row['fields']))
        field = next(field for field in record['fields'] if field['name'].startswith('token_'))
        field['value'] = '12345'
        matching = next(row for row in edited['records']['server/expTable.inc'] if row['id'] == record['id'])
        next(f for f in matching['fields'] if f['name'] == field['name'])['value'] = '12345'
        with tempfile.TemporaryDirectory() as directory:
            with self.assertRaisesRegex(ValueError, 'not characterized'):
                grouped.generate(edited, Path(directory), self.bundle)


if __name__ == '__main__':
    unittest.main()
