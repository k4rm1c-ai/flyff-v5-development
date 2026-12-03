"""Paired Original English text edits retain exact native resource structure."""
from __future__ import annotations

import copy
import json
import tempfile
import threading
import unittest
from http.server import ThreadingHTTPServer
from pathlib import Path
from unittest.mock import patch
from urllib.request import Request, urlopen

import grouped_original_json as grouped
import linked_text_codec
import server
import studio_profile


ID = 'TID_APP_NAVIGATOR'
VALUE = 'Navigator QA'


class EnglishTextTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.bundle = studio_profile.WORK / 'ResourceStudioGroupedOriginal'
        cls.group = json.loads((cls.bundle / 'strings.json').read_text(encoding='utf-8'))

    def edited(self):
        document = copy.deepcopy(self.group)
        for side in ('client', 'server'):
            row = next(x for x in document['records'][f'{side}/textClient.inc'] if x['id'] == ID)
            row['languages']['ENG'] = VALUE
        return document

    def test_exact_native_roundtrip(self):
        with tempfile.TemporaryDirectory() as directory:
            result = grouped.generate(self.group, Path(directory), self.bundle)
            self.assertEqual((result['files'], result['edited_fields']), (4, 0))
            for source in self.group['sources']:
                self.assertEqual((Path(directory) / source['side'] / source['native_path']).read_bytes(),
                                 (self.bundle / source['baseline_path']).read_bytes())

    def test_paired_change_and_locked_languages(self):
        document = self.edited()
        with tempfile.TemporaryDirectory() as directory:
            result = grouped.generate(document, Path(directory), self.bundle)
            self.assertEqual(result['edited_fields'], 2)
            client = (Path(directory) / 'client/textClient.inc').read_bytes()
            server_bytes = (Path(directory) / 'server/textClient.inc').read_bytes()
            self.assertEqual(client, server_bytes)
            row = next(x for x in linked_text_codec.parse_text(client)['entries'] if x['id'] == ID)
            self.assertEqual(row['languages']['ENG']['value'], VALUE)
        document['records']['server/textClient.inc'][1]['languages']['ENG'] = 'Navigator'
        with tempfile.TemporaryDirectory() as directory:
            with self.assertRaisesRegex(ValueError, 'paired English text edit'):
                grouped.generate(document, Path(directory), self.bundle)
        document = self.edited()
        document['records']['client/textClient.inc'][1]['languages']['KOR'] = 'changed'
        with tempfile.TemporaryDirectory() as directory:
            with self.assertRaisesRegex(ValueError, 'paired English text edit'):
                grouped.generate(document, Path(directory), self.bundle)

    def test_multiline_rejected(self):
        document = self.edited()
        for side in ('client', 'server'):
            next(x for x in document['records'][f'{side}/textClient.inc'] if x['id'] == ID)['languages']['ENG'] = 'A\nB'
        with tempfile.TemporaryDirectory() as directory:
            with self.assertRaisesRegex(ValueError, 'unsupported English text edit'):
                grouped.generate(document, Path(directory), self.bundle)

    def test_http_draft_stays_outside_game(self):
        with tempfile.TemporaryDirectory() as directory:
            http = ThreadingHTTPServer(('127.0.0.1', 0), server.Handler)
            thread = threading.Thread(target=http.serve_forever, daemon=True)
            thread.start()
            try:
                body = json.dumps({'id': ID, 'english_text': VALUE}).encode()
                request = Request(f'http://127.0.0.1:{http.server_port}/api/grouped-english-text-draft',
                                  data=body, headers={'Content-Type': 'application/json',
                                                      'X-Studio-Profile': 'original'})
                with patch.object(server, 'profile_drafts', return_value=Path(directory)):
                    result = json.load(urlopen(request, timeout=15))
                saved = Path(result['saved'])
                self.assertTrue(saved.is_relative_to(Path(directory)))
                self.assertFalse(result['runtime_modified'])
                row = next(x for x in linked_text_codec.parse_text(
                    (saved / 'Native/client/textClient.inc').read_bytes())['entries'] if x['id'] == ID)
                self.assertEqual(row['languages']['ENG']['value'], VALUE)
            finally:
                http.shutdown()
                http.server_close()
                thread.join(timeout=5)


if __name__ == '__main__':
    unittest.main()
