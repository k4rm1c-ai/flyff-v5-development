"""Read-only review of hash-named Resource Studio draft bytes."""
from __future__ import annotations

import argparse
import difflib
import hashlib
import json
import re
from pathlib import Path

HERE = Path(__file__).resolve().parent
import studio_profile as workspace_profile
HASHED_DRAFT = re.compile(r"^(?P<body>.+)\.(?P<hash>[0-9a-fA-F]{12})\.draft$")
MAX_FILE = 8_000_000
MAX_DIFF_LINES = 300


def sha(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def _decode(raw: bytes) -> str | None:
    if raw.startswith(b"\xff\xfe"):
        return raw[2:].decode("utf-16le", "strict")
    if raw.startswith(b"\xef\xbb\xbf"):
        return raw[3:].decode("utf-8", "strict")
    if b"\0" in raw[:4096]:
        return None
    for encoding in ("utf-8", "cp949"):
        try:
            value = raw.decode(encoding, "strict")
            if any(ord(c) < 9 or 13 < ord(c) < 32 for c in value[:4096]):
                return None
            return value
        except UnicodeDecodeError:
            pass
    return None


def review(draft: Path, catalog: Path, runtime: Path, *, max_diff_lines: int = MAX_DIFF_LINES) -> dict:
    draft, catalog, runtime = draft.resolve(), catalog.resolve(), runtime.resolve()
    if not draft.is_relative_to((HERE / "Drafts").resolve()):
        raise ValueError("Draft is outside Resource Studio Drafts")
    match = HASHED_DRAFT.fullmatch(draft.name)
    if not match:
        raise ValueError("Unknown draft filename or missing content hash")
    if not draft.is_file() or draft.stat().st_size > MAX_FILE:
        raise ValueError("Missing draft or draft exceeds review limit")
    draft_bytes = draft.read_bytes()
    draft_hash = sha(draft_bytes)
    if not draft_hash.startswith(match["hash"].lower()):
        raise ValueError("Draft content hash does not match its filename")
    body = match["body"]
    if draft.parent.name in ("Client", "Server") and draft.parent.parent.name == "SemanticSix":
        side, basename = draft.parent.name.lower(), body
    else:
        side, sep, basename = body.partition(".")
        if not sep or side not in ("client", "server"):
            raise ValueError("Draft has no unambiguous current-runtime side")
    if not basename:
        raise ValueError("Draft has no source filename")
    candidates = []
    with (catalog / "files.jsonl").open(encoding="utf-8") as rows:
        for line in rows:
            row = json.loads(line)
            if row["side"] == side and Path(row["path"]).name == basename:
                candidates.append(row)
    if len(candidates) != 1:
        raise ValueError(f"Source basename resolves to {len(candidates)} catalog files; provenance is ambiguous")
    row = candidates[0]
    root = runtime / ("Client" if side == "client" else "Server/Resource")
    source = (root / row["path"]).resolve()
    if not source.is_relative_to(root.resolve()):
        raise ValueError("Catalog path escapes selected runtime")
    if not source.is_file() or source.stat().st_size > MAX_FILE:
        raise ValueError("Source missing or exceeds review limit")
    before = source.read_bytes()
    source_hash = sha(before)
    if source_hash.casefold() != row["sha256"].casefold():
        raise ValueError("Source changed since catalog scan")
    old_text, new_text = _decode(before), _decode(draft_bytes)
    result = {"schema_version": 1, "status": "reviewed", "resource_key": f"{side}:{row['path']}",
              "relative_path": row["path"], "draft": str(draft), "source": str(source), "side": side,
              "source_sha256": source_hash, "draft_sha256": draft_hash,
              "source_bytes": len(before), "draft_bytes": len(draft_bytes),
              "changed": before != draft_bytes, "source_catalog_verified": True,
              "ready_to_install": False}
    if old_text is None or new_text is None:
        result["kind"], result["diff"] = "binary", None
        result["diff_summary"] = {"added_lines": None, "removed_lines": None,
                                  "changed_bytes": len(draft_bytes) - len(before)}
        result["validation_errors"] = []
        return result
    result["kind"] = "text"
    changes = list(difflib.unified_diff(old_text.splitlines(), new_text.splitlines(),
                                         fromfile="catalog source", tofile="isolated draft", lineterm=""))
    result["diff_total_lines"] = len(changes)
    result["diff_truncated"] = len(changes) > max_diff_lines
    result["diff"] = "\n".join(changes[:max_diff_lines])
    result["diff_summary"] = {"added_lines": sum(line.startswith("+") and not line.startswith("+++") for line in changes),
                              "removed_lines": sum(line.startswith("-") and not line.startswith("---") for line in changes),
                              "changed_bytes": len(draft_bytes) - len(before)}
    result["validation_errors"] = []
    return result


def main() -> int:
    parser = argparse.ArgumentParser(description="Review one current-runtime Resource Studio draft without applying it")
    parser.add_argument("draft", type=Path)
    parser.add_argument("--json", action="store_true")
    args = parser.parse_args()
    catalog = workspace_profile.CATALOG
    summary = json.loads((catalog / "summary.json").read_text(encoding="utf-8"))
    try:
        result = review(args.draft, catalog, Path(summary["runtime"]))
    except (ValueError, OSError, KeyError, json.JSONDecodeError) as exc:
        if args.json:
            print(json.dumps({"schema_version": 1, "status": "refused", "resource_key": None,
                              "validation_errors": [str(exc)], "ready_to_install": False},
                             ensure_ascii=False, indent=2))
            return 2
        parser.exit(2, f"Review refused: {exc}\n")
    if args.json:
        print(json.dumps(result, ensure_ascii=False, indent=2))
    else:
        print(f"{result['side']} {result['source']}\nSource SHA-256: {result['source_sha256']}\n"
              f"Draft SHA-256:  {result['draft_sha256']}\nChanged: {result['changed']}\n"
              f"Kind: {result['kind']}\nReady to install: no")
        if result["diff"] is not None:
            print(result["diff"])
            if result["diff_truncated"]:
                print(f"... diff truncated after {MAX_DIFF_LINES} lines")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
