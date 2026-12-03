"""Quest English titles are source-backed and regenerate exact native scripts."""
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
import quest_title_json as titles
import studio_profile
import server


class QuestTitleTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.bundle = studio_profile.WORK / 'ResourceStudioGroupedOriginal'
        cls.group = json.loads((cls.bundle / 'quests.json').read_text(encoding='utf-8'))

    def test_all_titles_and_exact_roundtrip(self):
        self.assertEqual(sum(len(rows) for key, rows in self.group['titles'].items()
                             if key.startswith('client/')), 171)
        with tempfile.TemporaryDirectory() as directory:
            result = grouped.generate(self.group, Path(directory), self.bundle)
            self.assertEqual(result['files'], 6)
            self.assertEqual(result['edited_fields'], 0)
            for source in self.group['sources']:
                self.assertEqual((Path(directory) / source['side'] / source['native_path']).read_bytes(),
                                 (self.bundle / source['baseline_path']).read_bytes())

    def test_paired_english_title_edit(self):
        edited = copy.deepcopy(self.group)
        for side in ('client', 'server'):
            edited['titles'][f'{side}/propQuest.inc'][0]['english_title'] = 'Job Transfer (First)'
        with tempfile.TemporaryDirectory() as directory:
            result = grouped.generate(edited, Path(directory), self.bundle)
            self.assertEqual(result['edited_fields'], 2)
            client = (Path(directory) / 'client/propQuest.inc').read_bytes()
            self.assertEqual(client, (Path(directory) / 'server/propQuest.inc').read_bytes())
            self.assertEqual(titles.records(client, 'propQuest.inc')[0]['english_title'],
                             'Job Transfer (First)')
        edited['titles']['server/propQuest.inc'][0]['english_title'] = 'Job Transfer(1st)'
        with tempfile.TemporaryDirectory() as directory:
            with self.assertRaisesRegex(ValueError, 'paired quest title edit required'):
                grouped.generate(edited, Path(directory), self.bundle)

    def test_unsafe_quote_rejected(self):
        edited = copy.deepcopy(self.group)
        for side in ('client', 'server'):
            edited['titles'][f'{side}/propQuest.inc'][0]['english_title'] = 'A "quoted" title'
        with tempfile.TemporaryDirectory() as directory:
            with self.assertRaisesRegex(ValueError, 'plain quoted value'):
                grouped.generate(edited, Path(directory), self.bundle)

    def test_studio_post_saves_review_draft_outside_original(self):
        with tempfile.TemporaryDirectory() as directory:
            http = ThreadingHTTPServer(('127.0.0.1', 0), server.Handler)
            thread = threading.Thread(target=http.serve_forever, daemon=True)
            thread.start()
            try:
                body = json.dumps({'source_file': 'propQuest.inc', 'id': '1993/9',
                                   'english_title': 'Job Transfer (First)'}).encode('utf-8')
                request = Request(f'http://127.0.0.1:{http.server_port}/api/grouped-quest-title-draft',
                                  data=body, headers={'Content-Type': 'application/json',
                                                      'X-Studio-Profile': 'original'})
                with patch.object(server, 'profile_drafts', return_value=Path(directory)):
                    response = json.load(urlopen(request, timeout=15))
                saved = Path(response['saved'])
                self.assertTrue(saved.is_relative_to(Path(directory)))
                self.assertFalse(response['runtime_modified'])
                self.assertEqual(titles.records((saved / 'Native/client/propQuest.inc').read_bytes(),
                                                'propQuest.inc')[0]['english_title'],
                                 'Job Transfer (First)')
            finally:
                http.shutdown()
                http.server_close()
                thread.join(timeout=5)


if __name__ == '__main__':
    unittest.main()
