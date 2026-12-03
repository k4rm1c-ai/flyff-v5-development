import unittest
from pathlib import Path

import character_tree_json as character


SOURCE = Path(__file__).resolve().parents[1] / 'GameSource' / 'resource'


class CharacterTreeJsonTests(unittest.TestCase):
    def test_current_scripts_roundtrip_and_known_fields(self):
        expected = {'character.inc': 151, 'character-school.inc': 30}
        for name, count in expected.items():
            raw = (SOURCE / name).read_bytes()
            self.assertEqual(character.restore(character.envelope(raw, name)), raw)
            tree = character.parse(raw, name)
            self.assertEqual(tree['npc_count'], count)
            self.assertEqual(tree['unverified_commands'], {})
        first = character.parse((SOURCE / 'character.inc').read_bytes(), 'character.inc')['npcs'][0]
        self.assertEqual(first['label'], 'MaFl_Mikyel')
        self.assertEqual(first['overview']['english_name'], 'Mikyel')
        self.assertEqual(first['overview']['dialog_file'], 'MaFl_Mikyel.txt')
        self.assertIn('MMI_DIALOG', first['overview']['menus'])

    def test_unknown_command_remains_visible(self):
        tree = character.parse(b'MaTest\n{\nMystery(1);\n}\n', 'fixture.inc')
        self.assertEqual(tree['unverified_commands'], {'Mystery': 1})
        self.assertFalse(tree['npcs'][0]['statements'][0]['loader_recognized'])

    def test_bad_structure_and_stale_source_rejected(self):
        with self.assertRaisesRegex(ValueError, 'Unclosed block'):
            character.parse(b'MaTest\n{\nAddMenu(1);\n', 'fixture.inc')
        doc = character.envelope(b'MaTest\n{\n}\n', 'fixture.inc')
        doc['lines'][0][0] = 'MaOther'
        with self.assertRaisesRegex(ValueError, 'source hash mismatch'):
            character.restore(doc)


if __name__ == '__main__':
    unittest.main()
