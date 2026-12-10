"""Verify or materialize only the pinned offline native acceptance inputs.

No compiler or game is started. No DB, config, or registry is changed.
The binary/resource inputs are deliberately kept in the separate local evidence
archive; this source bundle does not contain them.
"""
import argparse
import hashlib
import json
import shutil
import os
from pathlib import Path, PurePosixPath

HERE = Path(__file__).resolve().parent
MANIFEST = HERE / "fixture-manifest.json"


def relative(value):
    p = PurePosixPath(value)
    if not value or p.is_absolute() or "\\" in value or ":" in value or any(x in (".", "..", "") for x in p.parts):
        raise ValueError("Unsafe manifest path")
    return Path(*p.parts)


def checked_path(root, rel):
    p = root / relative(rel)
    if not p.is_file() or p.resolve(strict=True) != p:
        raise ValueError("Missing or linked input: " + rel)
    for parent in (p, *p.parents):
        if not parent.is_relative_to(root):
            break
        if parent.is_symlink() or getattr(parent.lstat(), "st_file_attributes", 0) & 1024:
            raise ValueError("Reparse input refused: " + rel)
    return p


def sha(p):
    with p.open("rb") as f:
        return hashlib.file_digest(f, "sha256").hexdigest()


def verify(root, rows):
    result = []
    for row in rows:
        p = checked_path(root, row["path"])
        if p.stat().st_size != row["bytes"] or sha(p) != row["sha256"]:
            raise ValueError("Input fingerprint differs: " + row["path"])
        result.append((row, p))
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--evidence-root", type=Path, required=True)
    parser.add_argument("--runtime-root", type=Path, required=True)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--verify-only", action="store_true")
    mode.add_argument("--output", type=Path)
    args = parser.parse_args()
    evidence = args.evidence_root.resolve(strict=True)
    runtime = args.runtime_root.resolve(strict=True)
    manifest = json.loads(MANIFEST.read_bytes())
    if manifest["schema"] != 1:
        raise ValueError("Unknown manifest schema")
    pairs = verify(HERE / "fixtures", manifest["source_files"])
    pairs += verify(evidence, manifest["external_fixture_inputs"])
    for rel, digest in manifest["runtime_source_pins"].items():
        if sha(checked_path(runtime, rel)) != digest:
            raise ValueError("Native runtime source differs: " + rel)
    names = [row["path"].casefold() for row, p in pairs]
    if len(set(names)) != len(names):
        raise ValueError("Duplicate manifest paths")
    if args.output is not None:
        out = args.output.resolve()
        if out.exists() or any(out.is_relative_to(root) for root in (HERE, evidence)):
            raise ValueError("Choose a new isolated output outside source/evidence directories")
        # Fail if the proposed copy would consume the standing 12 GiB reserve.
        existing_parent = out.parent
        while not existing_parent.exists():
            existing_parent = existing_parent.parent
        if shutil.disk_usage(existing_parent).free < 12 * 1024**3 + sum(row["bytes"] for row, p in pairs):
            raise RuntimeError("Insufficient disk reserve")
        out.mkdir(parents=True, exist_ok=False)
        for row, src in pairs:
            dst = out / relative(row["path"])
            if not dst.resolve().is_relative_to(out):
                raise ValueError("Output escaped fixture")
            dst.parent.mkdir(parents=True, exist_ok=True)
            with dst.open("xb") as stream, src.open("rb") as original:
                shutil.copyfileobj(original, stream)
                stream.flush()
                os.fsync(stream.fileno())
            if sha(dst) != row["sha256"]:
                raise ValueError("Copy fingerprint differs: " + row["path"])
    print("Verified", len(manifest["source_files"]), "source files,",
          len(manifest["external_fixture_inputs"]), "external inputs and",
          len(manifest["runtime_source_pins"]), "native source pins.")
    if args.output:
        print("Prepared isolated fixture; no executable launched.")


if __name__ == "__main__":
    main()
