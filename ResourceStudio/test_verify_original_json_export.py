import json
import tempfile
import unittest
from pathlib import Path

from verify_original_json_export import verify


class ExportGateTests(unittest.TestCase):
    def test_volatile_log_is_not_authored_hash_drift(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            catalog, output = root / 'catalog', root / 'out'
            catalog.mkdir()
            rows = [
                {'side': 'client', 'path': 'propItem.txt', 'family': 'structured text',
                 'extension': '.txt', 'sha256': 'A'},
                {'side': 'client', 'path': 'CoreJsonStartup.log', 'family': 'operational',
                 'extension': '.log', 'sha256': 'B'},
                {'side': 'client', 'path': 'VoiceRelay.ini', 'family': 'text or config',
                 'extension': '.ini', 'sha256': 'C'},
            ]
            (catalog / 'files.jsonl').write_text(''.join(json.dumps(x) + '\n' for x in rows), encoding='utf-8')
            files = output / 'files' / 'client'
            files.mkdir(parents=True)
            (files / 'propItem.txt.json').write_text('{"source_sha256":"A"}', encoding='utf-8')
            (files / 'CoreJsonStartup.log.json').write_text('{"source_sha256":"OLD"}', encoding='utf-8')
            result = verify(catalog, output)
            self.assertEqual(result['safe_records'], 2)
            self.assertEqual(result['operational_metadata_not_hash_gated'], 1)
            self.assertEqual(result['stale_authored'], [])
            (files / 'propItem.txt.json').write_text('{"source_sha256":"OLD"}', encoding='utf-8')
            (files / 'VoiceRelay.ini.json').write_text('{}', encoding='utf-8')
            result = verify(catalog, output)
            self.assertEqual(result['stale_authored'], ['client/propItem.txt'])
            self.assertEqual(result['blocked_present'], ['client/VoiceRelay.ini'])


if __name__ == '__main__':
    unittest.main()
