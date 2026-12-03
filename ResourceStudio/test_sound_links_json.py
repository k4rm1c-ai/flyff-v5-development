import os
import unittest
from pathlib import Path

import sound_links_json as sound


HERE = Path(__file__).resolve().parent
REPAIR = Path(os.environ['FLYFF_REPAIR_ROOT']) if os.environ.get('FLYFF_REPAIR_ROOT') else None


class SoundLinksJsonTests(unittest.TestCase):
    def test_exact_byte_roundtrip_and_stale_guard(self):
        raw = b'// comment\r\nSND_ONE "One.wav"\n'
        doc = sound.envelope(raw, 'sound.inc')
        self.assertEqual(sound.restore(doc), raw)
        doc['lines'][1][0] += ' changed'
        with self.assertRaisesRegex(ValueError, 'hash mismatch'):
            sound.restore(doc)

    def test_duplicate_symbol_rejected(self):
        with self.assertRaisesRegex(ValueError, 'Duplicate sound define'):
            sound.parse_defines(b'#define SND_ONE 1\n#define SND_ONE 2\n')

    def test_current_copied_source_and_audio_manifest(self):
        if not REPAIR:
            self.skipTest('Set FLYFF_REPAIR_ROOT for the local copied QA resource check')
        script = REPAIR / 'RefactoringWorkspace001/FullDbClone175/RuntimeBase/Client/Client/sound.inc'
        if not script.is_file():
            self.skipTest('Copied QA sound.inc is unavailable')
        report = sound.inspect(HERE.parent / 'GameSource/resource/defineSound.h', script,
                               HERE / 'Json/BINARY-ASSET-METADATA-2026-12-03.json')
        self.assertEqual(report['counts']['script_rows'], 1206)
        self.assertEqual(report['counts']['missing_define'], 0)
        self.assertEqual(report['counts']['unparsed_script_lines'], 0)
        self.assertEqual(report['counts']['numeric_define_collisions'], 1)
        self.assertEqual(report['counts']['resolved_audio'], 701)


if __name__ == '__main__':
    unittest.main()
