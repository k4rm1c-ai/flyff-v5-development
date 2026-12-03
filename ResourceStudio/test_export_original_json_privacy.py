"""Focused privacy and byte-preservation tests for the broad Studio exporter."""
from __future__ import annotations

import hashlib
import json
import tempfile
import unittest
from pathlib import Path

from export_original_json import export


class ExportPrivacyTests(unittest.TestCase):
    def test_active_configs_and_secret_material_never_get_json(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            runtime, catalog, output = root / 'runtime', root / 'catalog', root / 'out'
            catalog.mkdir()
            names = [
                'Flyff.ini', 'VoiceRelay.ini', 'local.cfg', 'service.config',
                'VoiceRelayService.json', 'secret.key', 'cert.pem', 'state.dpapi',
                'VoiceRelay.example.ini', 'VoiceRelayService.example.json',
                'plain.txt',
            ]
            rows = []
            for name in names:
                native = runtime / 'Client' / name
                native.parent.mkdir(parents=True, exist_ok=True)
                raw = f'fixture for {name}\n'.encode()
                native.write_bytes(raw)
                rows.append({'side': 'client', 'path': name, 'sha256': hashlib.sha256(raw).hexdigest().upper(),
                             'family': 'text or config'})
            (catalog / 'files.jsonl').write_text(''.join(json.dumps(row) + '\n' for row in rows), encoding='utf-8')
            (catalog / 'references.jsonl').write_text('', encoding='utf-8')
            files = output / 'files' / 'client'
            files.mkdir(parents=True)
            (files / 'Flyff.ini.json').write_text('{"stale":"private"}', encoding='utf-8')

            progress = export(catalog, runtime, output)
            self.assertEqual(progress['total'], 3)
            self.assertEqual(progress['counts']['private_removed'], 1)
            self.assertEqual(progress['counts']['errors'], 0)
            self.assertEqual({p.name for p in files.glob('*.json')},
                             {'VoiceRelay.example.ini.json', 'VoiceRelayService.example.json.json',
                              'plain.txt.json'})
            for name in ('VoiceRelay.example.ini', 'VoiceRelayService.example.json', 'plain.txt'):
                doc = json.loads((files / (name + '.json')).read_text(encoding='utf-8'))
                self.assertEqual(doc['source_sha256'], next(r['sha256'] for r in rows if r['path'] == name))

            # Changed catalog links must refresh metadata even if native bytes
            # are unchanged, including a Server reference to a Client asset.
            (catalog / 'references.jsonl').write_text(json.dumps({
                'side': 'server', 'source': 'propItem.txt', 'target_token': 'plain.txt',
                'matches': ['plain.txt'], 'match_side': 'client', 'resolution': 'unique',
            }) + '\n', encoding='utf-8')
            again = export(catalog, runtime, output)
            self.assertEqual(again['counts']['errors'], 0)
            doc = json.loads((files / 'plain.txt.json').read_text(encoding='utf-8'))
            self.assertEqual(doc['referenced_by'][0]['source'], 'server:propItem.txt')


if __name__ == '__main__':
    unittest.main()
