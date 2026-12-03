"""Check internal consistency of the generated catalog without reopening game files."""
import json
from collections import Counter
from pathlib import Path

HERE = Path(__file__).resolve().parent
rows = [json.loads(line) for line in (HERE / "files.jsonl").open(encoding="utf-8")]
refs = [json.loads(line) for line in (HERE / "references.jsonl").open(encoding="utf-8")]
summary = json.loads((HERE / "summary.json").read_text(encoding="utf-8"))
assert len(rows) == summary["files"] == 24665
assert len(refs) == summary["reference_tokens"] == 3602
assert sum(row["bytes"] for row in rows) == summary["bytes"]
keys = [(row["side"], row["path"].casefold()) for row in rows]
assert len(keys) == len(set(keys))
assert all(len(row["sha256"]) == 64 for row in rows)
assert Counter(row["pair"] for row in rows) == summary["pair"]
assert Counter(row["stage_hint"] or "unattributed" for row in rows) == summary["stage_hint_counts"]
assert sum(row["resolution"] == "missing" for row in refs) == summary["missing_reference_tokens"]
assert sum(row["support"] == "unsupported" for row in rows) == summary["unsupported_files"] == 0
print("PASS: 24,665 indexed files and 3,602 reference tokens are internally consistent")
