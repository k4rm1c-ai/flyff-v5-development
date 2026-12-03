"""Focused provenance checks for the isolated draft reviewer."""
from __future__ import annotations

import hashlib
import json
import unittest
from pathlib import Path

from draft_review import HERE, review


class DraftReviewTest(unittest.TestCase):
    def test_diff_and_stale_source_guard(self):
        marker = "_draft_review_fixture_"
        draft_dir = HERE / "Drafts" / marker
        catalog = draft_dir / "catalog"
        runtime = draft_dir / "runtime"
        source = runtime / "Client" / "sample.txt"
        original, changed = b"name 1\n", b"name 2\n"
        draft = draft_dir / f"client.sample.txt.{hashlib.sha256(changed).hexdigest()[:12]}.draft"
        try:
            catalog.mkdir(parents=True, exist_ok=False)
            source.parent.mkdir(parents=True, exist_ok=True)
            source.write_bytes(original)
            draft.write_bytes(changed)
            (catalog / "files.jsonl").write_text(json.dumps({"side": "client", "path": "sample.txt",
                "sha256": hashlib.sha256(original).hexdigest()}) + "\n", encoding="utf-8")
            result = review(draft, catalog, runtime)
            self.assertEqual(result["kind"], "text")
            self.assertEqual(result["resource_key"], "client:sample.txt")
            self.assertEqual(result["status"], "reviewed")
            self.assertEqual(result["diff_summary"]["added_lines"], 1)
            self.assertEqual(result["validation_errors"], [])
            self.assertIn("+name 2", result["diff"])
            self.assertFalse(result["ready_to_install"])
            source.write_bytes(b"name 3\n")
            with self.assertRaisesRegex(ValueError, "changed since catalog"):
                review(draft, catalog, runtime)
        finally:
            for path in (draft, source, catalog / "files.jsonl"):
                path.unlink(missing_ok=True)
            for path in (source.parent, runtime, catalog, draft_dir):
                if path.exists():
                    path.rmdir()

    def test_unknown_provenance_rejected(self):
        draft_dir = HERE / "Drafts"
        draft = draft_dir / "unattributed.000000000000.draft"
        draft.write_bytes(b"test")
        try:
            with self.assertRaisesRegex(ValueError, "content hash"):
                review(draft, HERE / "catalog", HERE)
        finally:
            draft.unlink(missing_ok=True)


if __name__ == "__main__":
    unittest.main()
