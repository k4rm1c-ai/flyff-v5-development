"""World title edits preserve native world registrations and paired resources."""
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
import studio_profile
import world_links_json
import server


class WorldTitleTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.bundle = studio_profile.WORK / 'ResourceStudioGroupedOriginal'
        cls.group = json.loads((cls.bundle / 'worlds.json').read_text(encoding='utf-8'))

    def test_exact_native_roundtrip(self):
        with tempfile.TemporaryDirectory() as directory:
            result = grouped.generate(self.group, Path(directory), self.bundle)
            self.assertEqual(result['files'], 4)
            self.assertEqual(result['edited_fields'], 0)
            for source in self.group['sources']:
                self.assertEqual((Path(directory) / source['side'] / source['native_path']).read_bytes(),
                                 (self.bundle / source['baseline_path']).read_bytes())

    def test_paired_english_title_edit(self):
        edited = copy.deepcopy(self.group)
        for side in ('client', 'server'):
            row = next(row for row in edited['records'][f'{side}/World.inc']
                       if row['id'] == 'WI_WORLD_MADRIGAL')
            row['titles']['LANG_ENG'] = 'Madrigal'
        with tempfile.TemporaryDirectory() as directory:
            result = grouped.generate(edited, Path(directory), self.bundle)
            self.assertEqual(result['edited_fields'], 2)
            client = (Path(directory) / 'client/World.inc').read_bytes()
            self.assertEqual(client, (Path(directory) / 'server/World.inc').read_bytes())
            define_raw = (self.bundle / 'BaselineNative/client/defineWorld.h').read_bytes()
            row = next(row for row in world_links_json.parse_worlds(
                client, world_links_json.definitions(define_raw))
                if row['symbol'] == 'WI_WORLD_MADRIGAL')
            self.assertEqual(row['titles']['LANG_ENG'], 'Madrigal')
        edited['records']['server/World.inc'][1]['titles']['LANG_ENG'] = ''
        with tempfile.TemporaryDirectory() as directory:
            with self.assertRaisesRegex(ValueError, 'paired world title edit required'):
                grouped.generate(edited, Path(directory), self.bundle)

    def test_folder_and_id_stay_locked(self):
        edited = copy.deepcopy(self.group)
        for side in ('client', 'server'):
            edited['records'][f'{side}/World.inc'][0]['folder'] = 'OtherWorld'
        with tempfile.TemporaryDirectory() as directory:
            with self.assertRaisesRegex(ValueError, 'identity or folder changed'):
                grouped.generate(edited, Path(directory), self.bundle)

    def test_studio_endpoint_saves_review_draft_only(self):
        with tempfile.TemporaryDirectory() as directory:
            http = ThreadingHTTPServer(('127.0.0.1', 0), server.Handler)
            thread = threading.Thread(target=http.serve_forever, daemon=True)
            thread.start()
            try:
                body = json.dumps({'id': 'WI_WORLD_MADRIGAL',
                                   'english_title': 'Madrigal'}).encode('utf-8')
                request = Request(f'http://127.0.0.1:{http.server_port}/api/grouped-world-title-draft',
                                  data=body, headers={'Content-Type': 'application/json',
                                                      'X-Studio-Profile': 'original'})
                with patch.object(server, 'profile_drafts', return_value=Path(directory)):
                    response = json.load(urlopen(request, timeout=15))
                saved = Path(response['saved'])
                self.assertTrue(saved.is_relative_to(Path(directory)))
                self.assertFalse(response['runtime_modified'])
                client = (saved / 'Native/client/World.inc').read_bytes()
                self.assertEqual(client, (saved / 'Native/server/World.inc').read_bytes())
            finally:
                http.shutdown()
                http.server_close()
                thread.join(timeout=5)


if __name__ == '__main__':
    unittest.main()
