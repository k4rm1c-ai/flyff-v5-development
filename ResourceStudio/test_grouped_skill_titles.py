"""English skill display names draft to paired, byte-exact native resources."""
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
import server
import skill_title_json
import studio_profile


class SkillTitleTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.bundle = studio_profile.WORK / 'ResourceStudioGroupedOriginal'
        cls.group = json.loads((cls.bundle / 'skills.json').read_text(encoding='utf-8'))

    def test_exact_native_roundtrip(self):
        self.assertEqual(len(self.group['skill_titles']['client/propSkill.txt']), 157)
        with tempfile.TemporaryDirectory() as directory:
            result = grouped.generate(self.group, Path(directory), self.bundle)
            self.assertEqual((result['files'], result['edited_fields']), (4, 0))
            for source in self.group['sources']:
                self.assertEqual((Path(directory) / source['side'] / source['native_path']).read_bytes(),
                                 (self.bundle / source['baseline_path']).read_bytes())

    def test_paired_edit_and_locked_fields(self):
        edited = copy.deepcopy(self.group)
        for side in ('client', 'server'):
            edited['skill_titles'][f'{side}/propSkill.txt'][0]['english_title'] = 'Clean Hit QA'
        with tempfile.TemporaryDirectory() as directory:
            result = grouped.generate(edited, Path(directory), self.bundle)
            self.assertEqual(result['edited_fields'], 2)
            client = (Path(directory) / 'client/propSkill.txt').read_bytes()
            self.assertEqual(client, (Path(directory) / 'server/propSkill.txt').read_bytes())
            self.assertEqual(skill_title_json.records(client)[0]['english_title'], 'Clean Hit QA')
        edited['skill_titles']['server/propSkill.txt'][0]['english_title'] = 'Clean Hit'
        with tempfile.TemporaryDirectory() as directory:
            with self.assertRaisesRegex(ValueError, 'paired skill title'):
                grouped.generate(edited, Path(directory), self.bundle)
        edited = copy.deepcopy(self.group)
        edited['records']['client/propSkill.txt'][0]['cells'][7] = '9'
        with tempfile.TemporaryDirectory() as directory:
            with self.assertRaisesRegex(ValueError, 'unsupported skill table edit'):
                grouped.generate(edited, Path(directory), self.bundle)

    def test_quote_rejected(self):
        edited = copy.deepcopy(self.group)
        for side in ('client', 'server'):
            edited['skill_titles'][f'{side}/propSkill.txt'][0]['english_title'] = 'A "quoted" skill'
        with tempfile.TemporaryDirectory() as directory:
            with self.assertRaisesRegex(ValueError, 'Invalid English skill title'):
                grouped.generate(edited, Path(directory), self.bundle)

    def test_http_draft_outside_game(self):
        with tempfile.TemporaryDirectory() as directory:
            http = ThreadingHTTPServer(('127.0.0.1', 0), server.Handler)
            thread = threading.Thread(target=http.serve_forever, daemon=True)
            thread.start()
            try:
                row_id = self.group['skill_titles']['client/propSkill.txt'][0]['id']
                body = json.dumps({'id': row_id, 'english_title': 'Clean Hit QA'}).encode()
                request = Request(f'http://127.0.0.1:{http.server_port}/api/grouped-skill-title-draft',
                                  data=body, headers={'Content-Type': 'application/json',
                                                      'X-Studio-Profile': 'original'})
                with patch.object(server, 'profile_drafts', return_value=Path(directory)):
                    result = json.load(urlopen(request, timeout=15))
                saved = Path(result['saved'])
                self.assertTrue(saved.is_relative_to(Path(directory)))
                self.assertFalse(result['runtime_modified'])
                self.assertEqual(skill_title_json.records(
                    (saved / 'Native/client/propSkill.txt').read_bytes())[0]['english_title'],
                    'Clean Hit QA')
            finally:
                http.shutdown()
                http.server_close()
                thread.join(timeout=5)


if __name__ == '__main__':
    unittest.main()
