"""Read-only, file-by-file donor comparison for the Original FlyFF v5 folder.

This program never copies, moves, removes, or executes game/database files.
"""
from __future__ import annotations

import hashlib
import json
from collections import defaultdict
from datetime import datetime
from pathlib import Path

BASE = Path(r"C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001")
ORIGINAL = Path(r"C:\Users\jenca\FlyffOriginalV5")
OUT = Path(__file__).resolve().parent


def digest(path: Path) -> str:
    value = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            value.update(chunk)
    return value.hexdigest().upper()


def add_tree(rows: list[dict], checkpoint: str, evidence: str, source: Path, destination: Path) -> None:
    if not source.is_dir():
        raise FileNotFoundError(source)
    for path in sorted(source.rglob("*")):
        if not path.is_file():
            continue
        relative = path.relative_to(source)
        target = destination / relative
        source_sha = digest(path)
        target_sha = digest(target) if target.is_file() else None
        rows.append({
            "checkpoint": checkpoint,
            "evidence": evidence,
            "relative_path": relative.as_posix(),
            "source": str(path),
            "destination": str(target),
            "source_bytes": path.stat().st_size,
            "source_sha256": source_sha,
            "destination_sha256": target_sha,
            "state": "identical" if source_sha == target_sha else "different" if target_sha else "missing",
        })


def add_file(rows: list[dict], checkpoint: str, evidence: str, source: Path, destination: Path) -> None:
    if not source.is_file():
        rows.append({
            "checkpoint": checkpoint, "evidence": evidence,
            "relative_path": source.name, "source": str(source),
            "destination": str(destination), "source_bytes": None,
            "source_sha256": None, "destination_sha256": digest(destination) if destination.is_file() else None,
            "state": "donor_missing",
        })
        return
    source_sha = digest(source)
    target_sha = digest(destination) if destination.is_file() else None
    rows.append({
        "checkpoint": checkpoint,
        "evidence": evidence,
        "relative_path": source.name,
        "source": str(source),
        "destination": str(destination),
        "source_bytes": source.stat().st_size,
        "source_sha256": source_sha,
        "destination_sha256": target_sha,
        "state": "identical" if source_sha == target_sha else "different" if target_sha else "missing",
    })


def main() -> None:
    rows: list[dict] = []
    add_tree(rows, "B238", "source build passed; gameplay bundle not accepted", BASE / "B238CoreJsonManifestPin/Source", ORIGINAL / "Source")
    for side, target in (("Client", ORIGINAL / "Client"), ("Server", ORIGINAL / "Server")):
        add_tree(rows, "B216", "user passed chat input", BASE / f"B216ChatInput/ResourceCandidate/{side}", target)
        add_tree(rows, "B229", "user passed Inspect Equipment frame; retains chat lineage", BASE / f"B229EquipBorderUp/ResourceCandidate/{side}", target)
        add_tree(rows, "B230", "static checks only; 12 Baby families not gameplay accepted", BASE / f"B230BabyPetFamilies/ResourceCandidate/{side}", target)
        add_tree(rows, "B233", "static checks only; combined fashion/pets not gameplay accepted", BASE / f"B233CombinedFashion/ResourceCandidate/{side}", target)
        add_tree(rows, "B238", "static native JSON pins passed; gameplay not accepted", BASE / f"B238CoreJsonManifestPin/ResourceCandidate/{side}", target)
    for side, target in (("Client", ORIGINAL / "Client/CoreJson"), ("Server", ORIGINAL / "Server/Resource/CoreJson")):
        add_tree(rows, "B233", f"{side} typed JSON bundle; static native loader only", BASE / "B233CombinedFashion/RuntimeBundle", target)
    for checkpoint, directory in (("B216", "B216ChatInput"), ("B229", "B229EquipBorderUp"), ("B238", "B238CoreJsonManifestPin")):
        add_file(rows, checkpoint, "binary compared only; do not install without matching resources", BASE / directory / "Run/Client/Neuz.exe", ORIGINAL / "Client/Neuz.exe")
    for checkpoint, directory in (("B233", "B233CombinedFashion"), ("B238", "B238CoreJsonManifestPin")):
        add_file(rows, checkpoint, "server binary compared only; save/DB gate open", BASE / directory / "Run/Server/Resource/WorldServer.exe", ORIGINAL / "Server/Resource/WorldServer.exe")

    collisions: dict[str, list[dict]] = defaultdict(list)
    for row in rows:
        collisions[row["destination"].casefold()].append(row)
    conflicts = []
    for key, candidates in collisions.items():
        hashes = {row["source_sha256"] for row in candidates if row["source_sha256"]}
        if len(hashes) > 1:
            conflicts.append({
                "destination": candidates[0]["destination"],
                "versions": [{"checkpoint": x["checkpoint"], "sha256": x["source_sha256"]} for x in candidates],
            })
    result = {
        "schema": "flyff-promotion-dryrun-v1",
        "generated_local": datetime.now().isoformat(timespec="seconds"),
        "mode": "read_only_no_install",
        "original": str(ORIGINAL),
        "file_rows": rows,
        "conflicts": conflicts,
    }
    OUT.mkdir(parents=True, exist_ok=True)
    (OUT / "promotion-dryrun.json").write_text(json.dumps(result, indent=2), encoding="utf-8")
    summary: dict[str, dict[str, int]] = defaultdict(lambda: defaultdict(int))
    for row in rows:
        summary[row["checkpoint"]][row["state"]] += 1
    lines = ["# Phase-to-Original promotion dry run", "", "No files were installed or removed.", "", "| Checkpoint | Identical | Different | Missing |", "| --- | ---: | ---: | ---: |"]
    for name in ("B216", "B229", "B230", "B233", "B238"):
        s = summary[name]
        lines.append(f"| {name} | {s['identical']} | {s['different']} | {s['missing']} |")
    lines += ["", f"Conflicting same-path donor versions: **{len(conflicts)}**. See `promotion-dryrun.json` for every SHA-256 and destination.", "", "## Acceptance boundary", "", "B216 chat and B229 equipment frame have user-reported visual passes. B230 Baby families and B233 fashion boxes have static/build checks but are not gameplay accepted. B238 is the current Original source and built directly, but its save-enabled server pair is not accepted. The manifest does not select a conflicting donor or authorize a binary/database switch.", ""]
    (OUT / "PROMOTION-DRYRUN.md").write_text("\n".join(lines), encoding="utf-8")
    print(json.dumps({"rows": len(rows), "conflicts": len(conflicts), "summary": summary}, indent=2))


if __name__ == "__main__":
    main()
