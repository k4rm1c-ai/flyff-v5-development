import tempfile
import unittest
from pathlib import Path

import quest_graph_json as quest


SOURCE = Path(__file__).resolve().parents[1] / 'GameSource' / 'resource'


class QuestGraphJsonTests(unittest.TestCase):
    def test_current_sources_roundtrip_and_graph(self):
        for name in quest.FILES + ('definequest.h',):
            raw = (SOURCE / name).read_bytes()
            self.assertEqual(quest.restore(quest.envelope(raw, name)), raw)
        report = quest.graph(SOURCE)
        self.assertEqual(report['counts']['quests'], 171)
        self.assertEqual(report['counts']['links'], 191)
        self.assertEqual(report['counts']['missing_links'], 0)
        self.assertEqual(report['counts']['ambiguous_links'], 15)
        self.assertEqual(report['counts']['unresolved_quest_heads'], 0)
        self.assertIn('SetBeginCondExecusivQuest', report['uncharacterized_commands'])

    def test_missing_link_is_reported(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            (root / 'definequest.h').write_bytes(b'#define QUEST_ONE 1\n')
            (root / 'propQuest.inc').write_bytes(b'QUEST_ONE\n{\nSetHeadQuest(999);\nMystery(1);\n}\n')
            for name in quest.FILES[1:]:
                (root / name).write_bytes(b'')
            report = quest.graph(root)
            self.assertEqual(report['counts']['missing_links'], 1)
            self.assertEqual(report['quests'][0]['links'][0]['resolution'], 'missing')
            self.assertEqual(report['uncharacterized_commands']['Mystery'], 1)

    def test_malformed_brace_and_stale_envelope_rejected(self):
        with self.assertRaisesRegex(ValueError, 'Unclosed quest block'):
            quest.parse(b'1\n{\nSetTitle(1);\n', 'fixture.inc')
        doc = quest.envelope(b'1\n{\n}\n', 'fixture.inc')
        doc['lines'][0][0] = '2'
        with self.assertRaisesRegex(ValueError, 'source hash mismatch'):
            quest.restore(doc)


if __name__ == '__main__':
    unittest.main()
