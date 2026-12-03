"""Read-only retired repair build inventory; never deletes a source or candidate."""
from __future__ import annotations

import argparse
import hashlib
import json
import os
from collections import Counter, defaultdict
from pathlib import Path

REPAIR = Path(r"C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair")
ORIGINAL = Path(r"C:\Users\jenca\FlyffOriginalV5")
GIT = Path(r"C:\Users\jenca\Documents\Codex\flyff-v5-development")
NAMES = {"build", "bundletest", "run", "runtimebase"}
GENERATED = {".obj", ".tlog", ".lastbuildstate", ".pch", ".recipe",
             ".res", ".pdb", ".ilk", ".idb", ".ipch", ".sdf", ".log",
             ".tmp", ".cache", ".exe", ".dll", ".lib", ".exp", ".manifest"}
CONTENT = {".cpp", ".c", ".h", ".hpp", ".inc", ".txt", ".csv", ".json",
           ".sql", ".py", ".ps1", ".md", ".rc", ".vcxproj", ".sln",
           ".prj", ".dds", ".tga", ".bmp", ".png", ".jpg", ".jpeg",
           ".o3d", ".ani", ".lnd", ".wav", ".mp3", ".ogg", ".sfx"}


def digest(path: Path) -> str:
    hasher = hashlib.sha256()
    with path.open("rb") as source:
        for block in iter(lambda: source.read(1024 * 1024), b""):
            hasher.update(block)
    return hasher.hexdigest()


def inventory(root: Path) -> dict:
    candidates: dict[Path, dict] = {}
    current_by_dir: dict[Path, tuple[Path, ...]] = {}
    for base, dirs, files in os.walk(root):
        folder = Path(base)
        parents = current_by_dir.get(folder.parent, ())
        if folder.name.casefold() in NAMES:
            parents += (folder,)
            candidates[folder] = {"path": str(folder), "files": 0, "bytes": 0,
                                  "extensions": Counter(), "content": []}
        current_by_dir[folder] = parents
        for name in files:
            path = folder / name
            try:
                size = path.stat().st_size
            except OSError:
                continue
            for parent in parents:
                row = candidates[parent]
                row["files"] += 1
                row["bytes"] += size
                row["extensions"][path.suffix.casefold()] += 1
                if path.suffix.casefold() in CONTENT:
                    row["content"].append((path, size))
    return candidates


def matching_index(roots: tuple[Path, ...], wanted: set[tuple[str, int]]) -> dict:
    matches = defaultdict(list)
    for root in roots:
        for base, _, files in os.walk(root):
            folder = Path(base)
            for name in files:
                path = folder / name
                try:
                    key = (name.casefold(), path.stat().st_size)
                except OSError:
                    continue
                if key in wanted:
                    matches[key].append(path)
    return matches


def matches_content(checksum: str, paths: list[Path], cache: dict[Path, str]) -> bool:
    for path in paths:
        if path not in cache:
            cache[path] = digest(path)
        if cache[path] == checksum:
            return True
    return False


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    rows = inventory(REPAIR)
    for path, row in rows.items():
        row["kind"] = path.name.casefold()
        row["retain"] = (row["kind"] in {"run", "runtimebase"}
                         or path == REPAIR / "Build" or "VoiceOpus135" in path.parts)
        row["reason"] = ("copied runtime or candidate; do not remove before final acceptance"
                         if row["kind"] in {"run", "runtimebase"} else
                         "repair root build output retained pending Original acceptance"
                         if path == REPAIR / "Build" else
                         "Original voice build still references CMake from VoiceOpus135"
                         if "VoiceOpus135" in path.parts else
                         "generated build output")
    # Compare source/resource bytes in generated outputs and small isolated
    # runtimes. Full repair/Run and RuntimeBase have 24k+ live/QA asset files;
    # keep them intact and separately audit them at the final restore gate.
    eligible = [row for row in rows.values()
                if not row["retain"] or
                (row["kind"] == "run" and row["path"] != str(REPAIR / "Run")
                 and len(row["content"]) <= 1000)]
    wanted = {(path.name.casefold(), size)
              for row in eligible for path, size in row["content"]}
    index = matching_index((ORIGINAL, GIT), wanted) if wanted else {}
    source_hash_cache: dict[Path, str] = {}
    for row in eligible:
        unique = []
        for path, size in row["content"]:
            key = (path.name.casefold(), size)
            checksum = digest(path)
            if not matches_content(checksum, index.get(key, []), source_hash_cache):
                unique.append(str(path))
        row["unique_content"] = unique
        if unique and row["retain"]:
            row["reason"] = "candidate runtime with unique historical source/resource bytes; retain through final acceptance"
        elif unique:
            row["retain"] = True
            row["reason"] = "source/resource bytes absent from current Original and Git; review before deletion"
        elif row["content"] and row["retain"]:
            row["reason"] = "candidate runtime; source/resource bytes match Original or Git, retain until final acceptance"
        elif row["content"]:
            row["reason"] = "generated output; embedded source/resource bytes match Original or Git"
    for row in rows.values():
        row["content_count"] = len(row.pop("content"))
        row["extensions"] = dict(row["extensions"])
    ordered = sorted(rows.values(), key=lambda row: row["path"].casefold())
    result = {"schema": "flyff-repair-cleanup-audit-v1", "repair": str(REPAIR),
              "original": str(ORIGINAL), "git": str(GIT), "candidates": ordered}
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    deletable = [row for row in ordered if not row["retain"]]
    retained = [row for row in ordered if row["retain"]]
    print(json.dumps({"candidate_dirs": len(ordered), "deletion_list": len(deletable),
                      "deletion_bytes": sum(row["bytes"] for row in deletable),
                      "retained": len(retained), "output": str(args.output)}))


if __name__ == "__main__":
    main()
