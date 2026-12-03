"""Read-only checks for Original final, Local staging, and Copied QA."""
from __future__ import annotations

import hashlib
import json
import sys
import threading
import unittest
from contextlib import contextmanager
from http.server import ThreadingHTTPServer
from pathlib import Path
from urllib.error import HTTPError
from urllib.request import Request, urlopen

sys.path.insert(0, str(Path(__file__).resolve().parent))
import server
import studio_profile


@contextmanager
def selected(name):
    token = server.ACTIVE_PROFILE.set(name)
    try:
        yield
    finally:
        server.ACTIVE_PROFILE.reset(token)


class StudioProfileTests(unittest.TestCase):
    def test_distinct_runtime_and_catalog(self):
        copied_catalog, copied_runtime = studio_profile.selected('copied')
        local_catalog, local_runtime = studio_profile.selected('local')
        original_catalog, original_runtime = studio_profile.selected('original')
        self.assertNotEqual(copied_catalog.resolve(), local_catalog.resolve())
        self.assertNotEqual(copied_runtime.resolve(), local_runtime.resolve())
        self.assertEqual(len({copied_catalog.resolve(), local_catalog.resolve(), original_catalog.resolve()}), 3)
        self.assertEqual(len({copied_runtime.resolve(), local_runtime.resolve(), original_runtime.resolve()}), 3)
        self.assertEqual(local_runtime, (studio_profile.REPAIR / 'Run').resolve())
        self.assertEqual(original_runtime, studio_profile.original_runtime())
        with self.assertRaises(ValueError):
            studio_profile.selected('unknown')

    def test_hash_checked_read_from_each_runtime(self):
        for name in ('copied', 'local', 'original'):
            with self.subTest(profile=name), selected(name):
                runtime, _, lookup, _ = server.profile_data()
                meta = lookup['client', 'propItem.txt']
                path = server.current_root('client') / 'propItem.txt'
                self.assertTrue(path.is_relative_to(runtime))
                raw = path.read_bytes()
                actual = hashlib.sha256(raw).hexdigest().casefold()
                if name in ('local', 'original'):
                    self.assertEqual(actual, meta['sha256'].casefold())
                if actual == meta['sha256'].casefold():
                    doc = server.current_doc('client', 'propItem.txt')
                    self.assertEqual(doc['source_sha256'].casefold(), actual)
                else:
                    # A stale catalog must fail closed instead of displaying a different build.
                    with self.assertRaisesRegex(ValueError, 'changed since registry scan'):
                        server.current_doc('client', 'propItem.txt')

    def test_local_cannot_reach_copied_only_parser(self):
        with selected('local'):
            with self.assertRaisesRegex(ValueError, 'Copied QA only'):
                server.six_doc('client', server.semantic_six.NAMES[0])
            self.assertEqual(server.profile_drafts(), server.DRAFTS / 'LocalStaging')
        with selected('original'):
            with self.assertRaisesRegex(ValueError, 'Copied QA only'):
                server.six_doc('client', server.semantic_six.NAMES[0])
            self.assertEqual(server.profile_drafts(), server.DRAFTS / 'OriginalFinal')
        with selected('copied'):
            self.assertEqual(server.profile_drafts(), server.DRAFTS)

    def test_local_catalog_summary_targets_exact_run(self):
        catalog, runtime = studio_profile.selected('local')
        summary = json.loads((catalog / 'summary.json').read_text(encoding='utf-8'))
        self.assertEqual(runtime, studio_profile.local_runtime())
        self.assertGreater(summary['files'], 1000)
        self.assertEqual(summary['runtime'], str(runtime))

    def test_original_catalog_summary_targets_exact_final(self):
        catalog, runtime = studio_profile.selected('original')
        summary = json.loads((catalog / 'summary.json').read_text(encoding='utf-8'))
        self.assertEqual(runtime, studio_profile.original_runtime())
        self.assertGreater(summary['files'], 1000)
        self.assertEqual(summary['runtime'], str(runtime))

    def test_api_requires_explicit_profile_and_never_falls_back(self):
        http = ThreadingHTTPServer(('127.0.0.1', 0), server.Handler)
        thread = threading.Thread(target=http.serve_forever, daemon=True)
        thread.start()
        try:
            def get(profile=None):
                request = Request(f'http://127.0.0.1:{http.server_port}/api/index',
                                  headers={'X-Studio-Profile': profile} if profile else {})
                with urlopen(request, timeout=5) as response:
                    return json.load(response)
            copied = get('copied')
            local = get('local')
            original = get('original')
            default = get()
            self.assertEqual(copied['profile'], 'copied')
            self.assertEqual(local['profile'], 'local')
            self.assertEqual(original['profile'], 'original')
            self.assertEqual(default['profile'], 'original')
            self.assertEqual(default['runtime'], original['runtime'])
            self.assertNotEqual(copied['runtime'], local['runtime'])
            self.assertNotEqual(original['runtime'], local['runtime'])
            request = Request(f'http://127.0.0.1:{http.server_port}/api/index',
                              headers={'X-Studio-Profile': 'typo'})
            with self.assertRaises(HTTPError) as error:
                urlopen(request, timeout=5)
            self.assertEqual(error.exception.code, 400)
            error.exception.close()
        finally:
            http.shutdown()
            http.server_close()
            thread.join(timeout=5)


if __name__ == '__main__':
    unittest.main()
