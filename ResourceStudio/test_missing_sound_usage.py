"""Static audio reachability keeps resource-linked missing WAVs visible."""
from __future__ import annotations

import json
import unittest

import audit_missing_sound_usage as audit
import studio_profile
import sound_links_json


class MissingSoundUsageTests(unittest.TestCase):
    def test_current_original_static_references(self):
        group = json.loads((studio_profile.WORK / 'ResourceStudioGroupedOriginal' /
                            'audio.json').read_text(encoding='utf-8'))
        original = studio_profile.original_runtime()
        report = audit.audit(group, original / 'Source/Program', original / 'Client')
        source = next(row for row in group['sources'] if row['side'] == 'client'
                      and row['native_path'].lower().endswith('sound.inc'))
        rows, unparsed = sound_links_json.parse_script((original / 'Client' / source['native_path']).read_bytes())
        self.assertEqual(unparsed, [])
        missing = {r['symbol']: r['filename'] for r in rows if r['filename']
                   and not (original / 'Client/Sound' / r['filename']).is_file()}
        self.assertEqual({r['symbol']: r['filename'] for r in report['entries']}, missing)
        self.assertEqual(report['counts']['missing_nonempty_wav_mappings'], len(missing))
        self.assertEqual(report['counts']['with_client_resource_mention'], 4)
        self.assertEqual(report['counts']['with_direct_source_mention'], 0)
        self.assertEqual(report['counts']['without_source_or_resource_mention'], len(missing) - 4)
        self.assertEqual({row['symbol'] for row in report['entries']
                          if row['client_resource_files']},
                         {'SND_ITEM_GNEATFOOD', 'SND_NPC_POPCRANKIDLE1',
                          'SND_NPC_SCOPICONIDLE1', 'SND_NPC_SYLIACAIDLE1'})


if __name__ == '__main__':
    unittest.main()
