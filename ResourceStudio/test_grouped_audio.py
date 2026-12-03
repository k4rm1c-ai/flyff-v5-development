"""Sound mappings are source-backed and accept only existing WAV replacements."""
from __future__ import annotations

import copy
import json
import tempfile
import unittest
import threading
from http.server import ThreadingHTTPServer
from pathlib import Path
from unittest.mock import patch
from urllib.request import Request, urlopen

import grouped_original_json as grouped
import audio_script_json as audio
import studio_profile
import server


class GroupedAudioTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.bundle = studio_profile.WORK / 'ResourceStudioGroupedOriginal'
        cls.group = json.loads((cls.bundle / 'audio.json').read_text(encoding='utf-8'))

    def test_exact_native_roundtrip(self):
        self.assertEqual(len(self.group['linked_audio']['client']), 1167)
        with tempfile.TemporaryDirectory() as directory:
            result = grouped.generate(self.group, Path(directory), self.bundle)
            self.assertEqual(result['files'], 3)
            for source in self.group['sources']:
                self.assertEqual((Path(directory) / source['side'] / source['native_path']).read_bytes(),
                                 (self.bundle / source['baseline_path']).read_bytes())

    def test_existing_wav_can_be_drafted(self):
        edited = copy.deepcopy(self.group)
        mapping = next(row for row in edited['records']['client/Client/sound.inc']
                       if row['id'] == 'SND_INF_CLICK')
        mapping['filename'] = 'InfOpen.wav'
        with tempfile.TemporaryDirectory() as directory:
            result = grouped.generate(edited, Path(directory), self.bundle)
            self.assertEqual(result['edited_fields'], 1)
            output = (Path(directory) / 'client/Client/sound.inc').read_bytes()
            self.assertEqual(next(row['filename'] for row in audio.records(output)
                                  if row['id'] == 'SND_INF_CLICK'), 'InfOpen.wav')

    def test_missing_wav_and_identity_change_rejected(self):
        edited = copy.deepcopy(self.group)
        mapping = next(row for row in edited['records']['client/Client/sound.inc']
                       if row['id'] == 'SND_INF_CLICK')
        mapping['filename'] = 'NoSuchSound.wav'
        with tempfile.TemporaryDirectory() as directory:
            with self.assertRaisesRegex(ValueError, 'does not exist'):
                grouped.generate(edited, Path(directory), self.bundle)
        mapping['filename'] = 'InfClick.wav'
        mapping['id'] = 'SND_OTHER'
        with tempfile.TemporaryDirectory() as directory:
            with self.assertRaisesRegex(ValueError, 'identity changed'):
                grouped.generate(edited, Path(directory), self.bundle)

    def test_studio_endpoint_writes_draft_only(self):
        with tempfile.TemporaryDirectory() as directory:
            http = ThreadingHTTPServer(('127.0.0.1', 0), server.Handler)
            thread = threading.Thread(target=http.serve_forever, daemon=True)
            thread.start()
            try:
                body = json.dumps({'id': 'SND_INF_CLICK', 'filename': 'InfOpen.wav'}).encode('utf-8')
                request = Request(f'http://127.0.0.1:{http.server_port}/api/grouped-audio-draft',
                                  data=body, headers={'Content-Type': 'application/json',
                                                      'X-Studio-Profile': 'original'})
                with patch.object(server, 'profile_drafts', return_value=Path(directory)):
                    response = json.load(urlopen(request, timeout=15))
                saved = Path(response['saved'])
                self.assertTrue(saved.is_relative_to(Path(directory)))
                self.assertFalse(response['runtime_modified'])
                output = (saved / 'Native/client/Client/sound.inc').read_bytes()
                self.assertEqual(next(row['filename'] for row in audio.records(output)
                                      if row['id'] == 'SND_INF_CLICK'), 'InfOpen.wav')
            finally:
                http.shutdown()
                http.server_close()
                thread.join(timeout=5)


if __name__ == '__main__':
    unittest.main()
