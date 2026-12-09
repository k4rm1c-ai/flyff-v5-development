"""Source-backed review fixtures; no active runtime or source writes."""
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

import runtime_ui_review as r

ROOT = Path(__file__).resolve().parents[2]
RAW = (ROOT / r.SOURCE).read_bytes()
SHA = r.sha(RAW)


class RuntimeUiReview(unittest.TestCase):
    def test_text_exact_splice(self):
        candidate, result = r.review(RAW, SHA, "text", 10, 76)
        before = b"CRect(8,74,290,172)"
        after = b"CRect(10,76,292,174)"
        self.assertEqual(RAW.count(before), 1)
        self.assertEqual(candidate, RAW.replace(before, after, 1))
        self.assertEqual(result["candidate_sha256"], r.sha(candidate))
        self.assertEqual(result["new_rect"], [10, 76, 292, 174])
        self.assertFalse(result["deployment_supported"])
        self.assertFalse(result["native_engine_verified"])

    def test_confirm_exact_splice_and_diff(self):
        candidate, result = r.review(RAW, SHA, "confirm", 118, 232)
        self.assertEqual(candidate, RAW.replace(b"CRect(114,228,186,248)",
                                                b"CRect(118,232,190,252)", 1))
        changes = [line for line in result["diff"].splitlines()
                   if line.startswith(("+", "-")) and not line.startswith(("+++", "---"))]
        self.assertEqual(len(changes), 2)
        self.assertTrue(all("WIDC_OK" in line for line in changes))

    def test_line_endings_preserved(self):
        raw = RAW.replace(b"\r\n", b"\n").replace(b"\n", b"\r\n")
        candidate, _ = r.review(raw, r.sha(raw), "text", 10, 76)
        self.assertEqual(candidate, raw.replace(b"CRect(8,74,290,172)",
                                                b"CRect(10,76,292,174)", 1))

    def test_stale_and_unsupported_revision(self):
        changed = RAW + b"\n// changed\n"
        with self.assertRaisesRegex(ValueError, "hash changed"):
            r.review(changed, SHA, "text", 10, 76)
        with self.assertRaisesRegex(ValueError, "revision not supported"):
            r.review(changed, r.sha(changed), "text", 10, 76)

    def test_bounds(self):
        for x, y in [(-1, 76), (23, 76), (10, -1), (10, 191)]:
            with self.subTest(x=x, y=y):
                with self.assertRaisesRegex(ValueError, "inside"):
                    r.review(RAW, SHA, "text", x, y)

    def test_reserved_hit_areas_and_other_control(self):
        for control, x, y in [("text", 10, 30), ("text", 10, 100),
                              ("confirm", 110, 110), ("confirm", 132, 30),
                              ("confirm", 28, 188)]:
            with self.subTest(control=control, x=x, y=y):
                with self.assertRaisesRegex(ValueError, "overlaps"):
                    r.review(RAW, SHA, control, x, y)

    def test_unsupported_inputs_and_noop(self):
        for control, x, y in [("gear", 10, 10), ("text", True, 76),
                              ("text", 10.0, 76), ("confirm", 114, 228)]:
            with self.subTest(control=control, x=x, y=y):
                with self.assertRaises(ValueError):
                    r.review(RAW, SHA, control, x, y)

    def test_explicit_checkout_path_and_runtime_path_rejection(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            runtime = root / r.SOURCE.replace("GameSource/", "Source/")
            runtime.parent.mkdir(parents=True)
            runtime.write_bytes(RAW)
            with self.assertRaises(FileNotFoundError):
                r.read_checkout(root)
            checkout = root / r.SOURCE
            checkout.parent.mkdir(parents=True)
            checkout.write_bytes(RAW)
            self.assertEqual(r.read_checkout(root), RAW)
            self.assertEqual(runtime.read_bytes(), RAW)

    def test_cli_read_only(self):
        proc = subprocess.run([sys.executable, "-B", str(Path(r.__file__)),
                               "--root", str(ROOT), "--sha256", SHA,
                               "--control", "text", "--x", "10", "--y", "76"],
                              capture_output=True, text=True, check=True)
        result = json.loads(proc.stdout)
        self.assertEqual(result["source"], r.SOURCE)
        self.assertEqual(result["source_sha256"], SHA)
        self.assertEqual((ROOT / r.SOURCE).read_bytes(), RAW)


if __name__ == "__main__":
    unittest.main()
