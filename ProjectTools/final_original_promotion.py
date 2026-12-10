"""Manifest, copy, and verify the final Original FlyFF tree without deleting files.

This tool does not run game binaries, SQL, Git, or Git LFS. Build a manifest only
after the Original source and resources are frozen for release. Every copy checks
the source hash before and after writing, and restore refuses divergent targets
unless --replace is explicit.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import re
import shutil
import subprocess
from collections import Counter
from pathlib import Path, PurePosixPath

DEFAULT_ORIGINAL = Path.home() / "FlyffOriginalV5"
DEFAULT_REPO = Path(__file__).resolve().parents[1]
DEFAULT_MANIFEST = DEFAULT_REPO / "ProjectDocs/final-original-manifest.json"
PARTS = {"Source": "GameSource", "Client": "FinalRuntime/Client",
         "Server": "FinalRuntime/Server", "Database": "GameDatabase/Original",
         "scripts": "FinalRuntime/scripts", "Deploy": "Deploy",
         "Docs": "ProjectDocs/Original", "Tests": "GameTests",
         "Tools": "GameTools", "ResourceStudio": "ResourceStudio"}
ROOT_FILES = ("README.txt", "Start Game.bat", "Start Servers.bat",
              "Start Servers and Game.bat", "Stop Servers.bat")
BUILD_DIRS = {"build", "debug", "release", "x64", ".vs", "__pycache__",
              ".pytest_cache", "testresults", "ipch"}
RUN_DIRS = {"backups", "backup", "logs", "log", "crashdumps"}
EXCLUDE_SUFFIXES = {".bak", ".mdf", ".ldf", ".log", ".dmp", ".tmp",
                    ".cache", ".obj", ".pdb", ".ilk", ".pch", ".tlog",
                    ".lastbuildstate", ".pem", ".der", ".key", ".pfx", ".p12",
                    ".crt", ".cer", ".dpapi"}
PRIVATE_NAMES = {"3.create-logins.sql", "local.ini", "create-logins.local.sql",
                 "voicerelayservice.json"}
RUNTIME_GENERATED_ROOT_NAMES = {
    "Client": {"connect.txt", "disconnectlog.txt", "error.txt", "reginfo.dat", "resolution"},
    "Server": {"cquery-logfile.txt", "error.txt", "errorseq.txt", "mymap.txt"},
}
STUDIO_CLIENT_DIAGNOSTICS = {"connect.txt", "disconnectlog.txt", "error.txt"}
STUDIO_CLIENT_SETTINGS = {"reginfo.dat", "resolution"}
STUDIO_OPERATIONAL_METADATA = {
    "client": {"catcherpick080.log.json", "corejsonstartup.log.json", "error.log.json"},
    "server": {"corejsonstartup.log.json"},
}
LFS_SUFFIXES = {".dds", ".tga", ".bmp", ".png", ".jpg", ".jpeg", ".gif",
                ".o3d", ".ani", ".lnd", ".sfx", ".wav", ".mp3", ".ogg",
                ".zip", ".rar", ".7z", ".exe", ".dll", ".lib"}
LFS_SIZE = 5 * 1024 * 1024
AUDIT_TEXT_SUFFIXES = {".txt", ".sql", ".ps1", ".py", ".cpp", ".h", ".hpp",
                       ".json", ".jsonl", ".xml", ".cs", ".js", ".html", ".md",
                       ".bat", ".cmd", ".ini", ".cfg", ".config"}
AUDIT_RULES = {
    "private_key": re.compile(rb"-----BEGIN (?:RSA |EC |OPENSSH )?PRIVATE KEY-----", re.I),
    "sql_password": re.compile(rb"(?i)(?:password|pwd)\s*[:=]\s*\S{4,}"),
    "token_assignment": re.compile(rb"(?i)(?:api[_-]?key|access[_-]?token|secret[_-]?key)\s*[:=]\s*\S{8,}"),
}


def sha256(path: Path) -> str:
    value = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            value.update(block)
    return value.hexdigest()


def decision(part: str, rel: Path) -> str | None:
    names = [name.casefold() for name in rel.parts]
    if len(names) == 1 and names[0] in RUNTIME_GENERATED_ROOT_NAMES.get(part, set()):
        return "runtime-generated diagnostic or client setting"
    if part == "ResourceStudio" and len(names) == 4 and names[:3] in (
        ["originaltextbundle", "json", "client"],
        ["originaltextbundle", "generatednative", "client"],
        ["resourcestudiojsonoriginal", "files", "client"],
    ):
        suffix = ".json" if names[1] in ("json", "files") else ""
        if names[3] in {name + suffix for name in STUDIO_CLIENT_DIAGNOSTICS}:
            return "JSON snapshot of a runtime-generated diagnostic"
        if names[:3] == ["resourcestudiojsonoriginal", "files", "client"] and \
                names[3] in {name + ".json" for name in STUDIO_CLIENT_SETTINGS}:
            return "JSON snapshot of a runtime-generated client setting"
    if part == "ResourceStudio" and len(names) == 4 and names[:2] == [
            "resourcestudiojsonoriginal", "files"] and \
            names[3] in STUDIO_OPERATIONAL_METADATA.get(names[2], set()):
        return "JSON metadata for a runtime-generated diagnostic"
    if any(name in BUILD_DIRS for name in names[:-1]):
        return "build output or cache"
    if any(name in RUN_DIRS for name in names[:-1]):
        return "backup, log, or crash folder"
    if rel.name.casefold() in PRIVATE_NAMES:
        return "local credential or login template"
    suffix = rel.suffix.casefold()
    if suffix in EXCLUDE_SUFFIXES:
        return "backup, generated build file, diagnostic, or key material"
    if (part in ("Client", "Server", "Source") and
            suffix in (".ini", ".cfg", ".config") and
            not rel.name.casefold().endswith((".example.ini", ".example.cfg", ".example.config"))):
        return "machine-specific configuration; package a reviewed template separately"
    if part == "Database" and suffix not in (".sql", ".py", ".json", ".md", ".txt"):
        return "database package non-source file"
    return None


def enumerate_tree(original: Path, with_hash: bool) -> dict:
    rows, excluded = [], []
    for part, target_root in PARTS.items():
        root = original / part
        if not root.is_dir():
            raise FileNotFoundError(root)
        for path in sorted(root.rglob("*"), key=lambda p: p.as_posix().casefold()):
            if not path.is_file():
                continue
            rel = path.relative_to(root)
            reason = "symbolic link" if path.is_symlink() else decision(part, rel)
            if reason:
                excluded.append({"source": f"{part}/{rel.as_posix()}", "reason": reason,
                                 "bytes": path.stat().st_size})
                continue
            size = path.stat().st_size
            rows.append({"source": f"{part}/{rel.as_posix()}",
                         "target": f"{target_root}/{rel.as_posix()}", "bytes": size,
                         "sha256": sha256(path) if with_hash else None,
                         "lfs_required": path.suffix.casefold() in LFS_SUFFIXES or size >= LFS_SIZE})
    for name in ROOT_FILES:
        path = original / name
        if not path.is_file() or path.is_symlink():
            raise FileNotFoundError(path)
        rows.append({"source": name, "target": f"FinalRuntime/Root/{name}",
                     "bytes": path.stat().st_size,
                     "sha256": sha256(path) if with_hash else None,
                     "lfs_required": path.suffix.casefold() in LFS_SUFFIXES or
                                     path.stat().st_size >= LFS_SIZE})
    folded = [row["target"].casefold() for row in rows]
    if len(folded) != len(set(folded)):
        raise ValueError("Case-insensitive destination collision")
    return {"schema": "flyff-final-original-manifest-v1", "original_root": str(original.resolve()),
            "mapping": PARTS, "files": rows, "excluded": excluded}


def load_manifest(path: Path) -> dict:
    doc = json.loads(path.read_text(encoding="utf-8"))
    if doc.get("schema") != "flyff-final-original-manifest-v1":
        raise ValueError("Unsupported manifest schema")
    for row in doc["files"]:
        for field in ("source", "target"):
            value = PurePosixPath(row[field])
            if value.is_absolute() or ".." in value.parts or not value.parts:
                raise ValueError(f"Unsafe manifest path: {row[field]}")
        if not isinstance(row["sha256"], str) or len(row["sha256"]) != 64:
            raise ValueError("Manifest is a plan, not a frozen SHA manifest")
    return doc


def summary(doc: dict) -> dict:
    return {"files": len(doc["files"]), "bytes": sum(row["bytes"] for row in doc["files"]),
            "lfs_files": sum(row["lfs_required"] for row in doc["files"]),
            "lfs_bytes": sum(row["bytes"] for row in doc["files"] if row["lfs_required"]),
            "excluded_files": len(doc["excluded"]),
            "excluded_by_reason": dict(Counter(row["reason"] for row in doc["excluded"]))}


def secret_audit(doc: dict, original: Path) -> dict:
    """Report only manifest paths and hit counts; never display matched values."""
    hits = []
    skipped = []
    large_scanned = 0
    for row in doc["files"]:
        rel = row["source"]
        if Path(rel).suffix.casefold() not in AUDIT_TEXT_SUFFIXES:
            continue
        path = checked_path(original, rel)
        if path.stat().st_size > 8 * 1024 * 1024:
            large_scanned += 1
            counts = {kind: 0 for kind in AUDIT_RULES}
            with path.open("rb") as stream:
                carry = b""
                while chunk := stream.read(1024 * 1024):
                    block = carry + chunk
                    last = len(block) - 512
                    for kind, regex in AUDIT_RULES.items():
                        counts[kind] += sum(match.start() < last for match in regex.finditer(block))
                    carry = block[last:]
                for kind, regex in AUDIT_RULES.items():
                    counts[kind] += len(regex.findall(carry))
        else:
            raw = path.read_bytes()
            if raw.startswith((b"\xff\xfe", b"\xfe\xff")) or raw[:1024].count(b"\x00") > 100:
                try:
                    raw = raw.decode("utf-16").encode("utf-8")
                except UnicodeError:
                    skipped.append(rel)
                    continue
            counts = {kind: len(regex.findall(raw)) for kind, regex in AUDIT_RULES.items()}
        if any(counts.values()):
            hits.append({"path": rel, "counts": {key: value for key, value in counts.items() if value}})
    return {"files_with_possible_secrets": len(hits), "large_text_files_scanned": large_scanned,
            "skipped_undecodable_text_paths": skipped,
            "paths": hits, "note": "Potential matches need manual review; values are never printed."}


def secret_audit_tree(original: Path) -> dict:
    """Walk publishable text directly, without sorting or hashing binary assets."""
    rows = []
    for part in PARTS:
        base = original / part
        if not base.is_dir():
            raise FileNotFoundError(base)
        for folder, dirs, files in os.walk(base):
            dirs[:] = [name for name in dirs if name.casefold() not in BUILD_DIRS | RUN_DIRS]
            for name in files:
                path = Path(folder) / name
                rel = path.relative_to(base)
                if path.is_symlink() or decision(part, rel):
                    continue
                if path.suffix.casefold() in AUDIT_TEXT_SUFFIXES:
                    rows.append({"source": f"{part}/{rel.as_posix()}"})
    for name in ROOT_FILES:
        path = original / name
        if path.is_file() and not path.is_symlink():
            rows.append({"source": name})
    return secret_audit({"files": rows}, original)


def checked_path(root: Path, relative: str) -> Path:
    path = (root / Path(*PurePosixPath(relative).parts)).resolve()
    if not path.is_relative_to(root.resolve()):
        raise ValueError(f"Path leaves selected root: {relative}")
    if os.name == "nt" and len(str(path)) >= 248:
        # Python can read the source, but Windows rename/stat calls on long
        # checkout paths still need the extended-length namespace.
        return Path("\\\\?\\" + str(path))
    return path


def verify(doc: dict, root: Path, side: str) -> dict:
    failed = []
    for row in doc["files"]:
        relative = row["target"] if side == "repo" else row["source"]
        path = checked_path(root, relative)
        if not path.is_file() or path.stat().st_size != row["bytes"] or sha256(path) != row["sha256"]:
            failed.append(relative)
    return {"side": side, "checked": len(doc["files"]), "passed": len(doc["files"]) - len(failed),
            "failed": failed[:50], "additional_failures": max(0, len(failed) - 50)}


def copy_manifest(doc: dict, source_root: Path, target_root: Path, direction: str,
                  execute: bool, replace: bool) -> dict:
    if source_root.resolve() == target_root.resolve():
        raise ValueError("Source and destination are the same directory")
    planned = Counter()
    for row in doc["files"]:
        source = checked_path(source_root, row["source" if direction == "sync" else "target"])
        target = checked_path(target_root, row["target" if direction == "sync" else "source"])
        if not source.is_file() or source.stat().st_size != row["bytes"] or sha256(source) != row["sha256"]:
            raise ValueError(f"Source changed since manifest: {source}")
        if target.exists():
            if target.is_symlink() or not target.is_file():
                raise ValueError(f"Destination is not a regular file: {target}")
            if target.stat().st_size == row["bytes"] and sha256(target) == row["sha256"]:
                planned["identical"] += 1
                continue
            if not replace:
                raise ValueError(f"Different destination needs --replace: {target}")
        planned["replace" if target.exists() else "add"] += 1
        if execute:
            target.parent.mkdir(parents=True, exist_ok=True)
            # Keep the temporary name short: some original third-party filenames
            # are already at the Windows path-length boundary.
            token = hashlib.sha256(row["target"].encode("utf-8")).hexdigest()[:16]
            temporary = target.parent / (".prom-" + token)
            if temporary.exists():
                raise ValueError(f"Temporary path already exists: {temporary}")
            try:
                with temporary.open("xb") as output, source.open("rb") as input_file:
                    shutil.copyfileobj(input_file, output, 1024 * 1024)
                if sha256(temporary) != row["sha256"]:
                    raise ValueError(f"Copied bytes differ: {target}")
                os.replace(temporary, target)
            finally:
                if temporary.exists():
                    temporary.unlink()
    return {"direction": direction, "executed": execute, **planned}


def lfs_attributes(doc: dict) -> list[str]:
    suffixes = sorted({PurePosixPath(row["target"]).suffix.casefold()
                       for row in doc["files"] if row["lfs_required"] and
                       PurePosixPath(row["target"]).suffix.casefold() in LFS_SUFFIXES})
    lines = [f"**/*{suffix} filter=lfs diff=lfs merge=lfs -text" for suffix in suffixes]
    lines += [f'{row["target"]} filter=lfs diff=lfs merge=lfs -text'
              for row in doc["files"] if row["lfs_required"] and
              PurePosixPath(row["target"]).suffix.casefold() not in LFS_SUFFIXES]
    return lines


def check_lfs(doc: dict, repo: Path) -> None:
    paths = [row["target"] for row in doc["files"] if row["lfs_required"]]
    if not paths:
        return
    command = subprocess.run(["git", "check-attr", "--stdin", "filter"], cwd=repo,
                             input=("\n".join(paths) + "\n").encode("utf-8"),
                             capture_output=True, check=True)
    missing = [line for line in command.stdout.decode("utf-8").splitlines()
               if not line.endswith(": lfs")]
    if missing:
        raise ValueError(f"Git LFS attributes missing for {len(missing)} assets; "
                         "review lfs-plan and .gitattributes before sync")


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("command", choices=("plan", "manifest", "verify", "sync", "restore", "lfs-plan", "secret-audit"))
    parser.add_argument("--original", type=Path, default=DEFAULT_ORIGINAL)
    parser.add_argument("--repo", type=Path, default=DEFAULT_REPO)
    parser.add_argument("--manifest", type=Path, default=DEFAULT_MANIFEST)
    parser.add_argument("--destination", type=Path, help="Restore target; required for restore")
    parser.add_argument("--side", choices=("original", "repo", "restored"), default="original")
    parser.add_argument("--execute", action="store_true", help="Actually copy; otherwise report a dry run")
    parser.add_argument("--replace", action="store_true", help="Permit overwriting a different file")
    args = parser.parse_args()
    if args.command == "secret-audit":
        print(json.dumps(secret_audit_tree(args.original)))
        return
    if args.command in ("plan", "manifest"):
        doc = enumerate_tree(args.original, with_hash=args.command == "manifest")
        if args.command == "manifest":
            args.manifest.parent.mkdir(parents=True, exist_ok=True)
            args.manifest.write_text(json.dumps(doc, sort_keys=True, separators=(",", ":")) + "\n", encoding="utf-8")
        print(json.dumps({"command": args.command, **summary(doc),
                          "manifest": str(args.manifest) if args.command == "manifest" else None}))
        return
    doc = load_manifest(args.manifest)
    if args.command == "lfs-plan":
        print("\n".join(lfs_attributes(doc)))
        return
    if args.command == "verify":
        root = args.original if args.side == "original" else args.repo if args.side == "repo" else args.destination
        if root is None:
            parser.error("--destination is required for restored verification")
        result = verify(doc, root, args.side)
    else:
        if args.command == "restore" and args.destination is None:
            parser.error("--destination is required for restore")
        if args.command == "restore" and args.destination.resolve() == Path(doc["original_root"]).resolve():
            parser.error("Restore into an empty review directory; direct Original overwrite is not supported")
        source_root = args.original if args.command == "sync" else args.repo
        target_root = args.repo if args.command == "sync" else args.destination
        if args.command == "sync" and args.execute:
            check_lfs(doc, args.repo)
        result = copy_manifest(doc, source_root, target_root, args.command, args.execute, args.replace)
    print(json.dumps(result))
    if result.get("failed") or result.get("additional_failures"):
        raise SystemExit(1)


if __name__ == "__main__":
    main()
