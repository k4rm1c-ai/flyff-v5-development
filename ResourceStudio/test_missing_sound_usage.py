"""Static audio reachability keeps resource-linked missing WAVs visible."""
from __future__ import annotations

import json
import unittest

import audit_missing_sound_usage as audit
import studio_profile


class MissingSoundUsageTests(unittest.TestCase):
    def test_current_original_static_references(self):
        group = json.loads((studio_profile.WORK / 'ResourceStudioGroupedOriginal' /
                            'audio.json').read_text(encoding='utf-8'))
        original = studio_profile.original_runtime()
        report = audit.audit(group, original / 'Source/Program', original / 'Client')
        self.assertEqual(report['counts']['missing_nonempty_wav_mappings'], 328)
        self.assertEqual(report['counts']['with_client_resource_mention'], 4)
        self.assertEqual(report['counts']['without_source_or_resource_mention'], 324)
        self.assertEqual({row['symbol'] for row in report['entries']
                          if row['client_resource_files']},
                         {'SND_ITEM_GNEATFOOD', 'SND_NPC_POPCRANKIDLE1',
                          'SND_NPC_SCOPICONIDLE1', 'SND_NPC_SYLIACAIDLE1'})


if __name__ == '__main__':
    unittest.main()
