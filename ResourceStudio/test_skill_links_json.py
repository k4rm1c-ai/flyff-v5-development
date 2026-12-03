import unittest
from pathlib import Path

import skill_links_json as links


SOURCE = Path(__file__).resolve().parents[1] / 'GameSource' / 'resource'


class SkillLinksJsonTests(unittest.TestCase):
    def test_current_sources_link_and_roundtrip(self):
        report = links.inspect(SOURCE)
        self.assertEqual(report['counts']['define_skills'], 157)
        self.assertEqual(report['counts']['linked_skills'], 157)
        self.assertEqual(report['counts']['skill_add_rows'], 2176)
        self.assertEqual(len({r['numeric_id'] for r in report['records']}), 157)
        raw = (SOURCE / 'defineSkill.h').read_bytes()
        self.assertEqual(links.restore_define(links.define_envelope(raw)), raw)

    def test_duplicate_numeric_identity_is_rejected(self):
        raw = b'#define SI_FIRST 1\r\n#define SI_SECOND 1\r\n'
        with self.assertRaisesRegex(ValueError, 'Duplicate numeric'):
            links._defs(raw)

    def test_stale_header_envelope_is_rejected(self):
        doc = links.define_envelope((SOURCE / 'defineSkill.h').read_bytes())
        doc['lines'][0][0] += ' edited'
        with self.assertRaisesRegex(ValueError, 'source hash mismatch'):
            links.restore_define(doc)


if __name__ == '__main__':
    unittest.main()
