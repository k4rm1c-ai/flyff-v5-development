"""Read-only resource catalog for the copied v5 client and server trees."""
from __future__ import annotations
import collections
import hashlib
import json
import re
import sys
import argparse
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
import studio_profile as workspace_profile
WORK = workspace_profile.WORK
INSTALLED_ORIGINAL = WORK == HERE.parent
RUNTIME = (workspace_profile.original_runtime() if INSTALLED_ORIGINAL
           else WORK / "FullDbClone175" / "RuntimeBase")
SIDES = {"client": RUNTIME / "Client", "server": RUNTIME / "Server" / "Resource"}
OUT = HERE.parent / "catalog_original" if INSTALLED_ORIGINAL else HERE
IGNORE_NAMES = {"Thumbs.db", "desktop.ini"}
OPERATIONAL = {".exe", ".dll", ".asi", ".log", ".jsonl", ".fvs2", ".dmp", ".pdb", ".dat"}
STRUCTURED = {
    "propItem.txt": "item table",
    "propMover.txt": "monster and pet table",
    "propSkill.txt": "skill table",
    "propSkillAdd.csv": "skill level table",
    "propPackItem.inc": "pack contents",
    "mdlDyna.inc": "model mapping",
    "resdata.inc": "window layout",
    "defineItem.h": "item identifiers",
    "defineObj.h": "object identifiers",
    "Masquerade.prj": "resource project",
}
VISUAL = {".dds", ".tga", ".bmp", ".jpg", ".jpeg", ".png", ".thm"}
MODEL = {".o3d", ".chr", ".ani", ".ase"}
WORLD = {".wld", ".lnd", ".dyo", ".rgn"}
AUDIO = {".wav", ".mp3", ".ogg", ".sfx", ".bgm"}
TEXT = {".inc", ".txt", ".csv", ".h", ".ini", ".prj", ".json"}
REF_RE = re.compile(
    r"(?i)(?<![A-Za-z0-9_])([A-Za-z0-9_./\\-]+\."
    r"(?:dds|tga|bmp|jpg|jpeg|png|o3d|chr|ani|ase|wld|lnd|dyo|rgn|wav|mp3|ogg|sfx))\b"
)
SCAN_LINKS = {
    "mdlDyna.inc", "propItem.txt", "propMover.txt", "resdata.inc",
    "propSound.inc", "propEffect.inc", "propMotion.inc", "World.inc",
}


def resolve_reference(side: str, target: str, basename: dict) -> tuple[str, list[str]]:
    """Resolve Server art/audio on Client when Server has no local copy.

    Preserve ambiguous and absent references; a basename match is evidence of
    an asset location, not proof that the game loader uses that asset.
    """
    key = target.replace('\\', '/').rsplit('/', 1)[-1].casefold()
    local = basename[side].get(key, [])
    if local:
        return side, local
    if side == 'server':
        client = basename['client'].get(key, [])
        if client:
            return 'client', client
    return side, []


def sha(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            h.update(block)
    return h.hexdigest().upper()


def fmt(path: Path) -> dict:
    ext = path.suffix.lower()
    if path.name.lower() == "resolution":
        return {"family": "operational", "editor": "read-only client display settings",
                "support": "outside Resource Studio editing scope"}
    if path.name in STRUCTURED:
        return {"family": "structured text", "editor": STRUCTURED[path.name],
                "support": "table or resource-specific editor"}
    if ext in VISUAL:
        return {"family": "image", "editor": "image preview and pixel editor",
                "support": "preview; DDS/TGA decoder needed"}
    if ext in MODEL:
        return {"family": "model or animation", "editor": "3D model and animation viewer",
                "support": "importer needed"}
    if ext in WORLD:
        return {"family": "world", "editor": "world and terrain editor",
                "support": "format-specific importer needed"}
    if ext in AUDIO:
        return {"family": "audio", "editor": "audio preview and metadata",
                "support": "format-specific decoder needed" if ext in {".sfx", ".bgm"} else "preview"}
    if ext in TEXT:
        return {"family": "text or config", "editor": "text editor with encoding preservation",
                "support": "text"}
    if ext in OPERATIONAL:
        return {"family": "operational", "editor": "read-only diagnostics",
                "support": "outside Resource Studio editing scope"}
    return {"family": "unknown", "editor": "hex preview and format investigation",
            "support": "unsupported"}


def text_decode(raw: bytes):
    if raw.startswith(b"\xff\xfe"):
        return raw.decode("utf-16"), "UTF-16LE BOM"
    if raw.startswith(b"\xef\xbb\xbf"):
        return raw.decode("utf-8-sig"), "UTF-8 BOM"
    for encoding in ("utf-8", "cp1252"):
        try:
            return raw.decode(encoding), encoding
        except UnicodeDecodeError:
            pass
    return None, "binary or unknown"


def stage_hints():
    hints = {}
    path = WORK / "B222PetOn221" / "stage_manifest222.json"
    if path.is_file():
        manifest = json.loads(path.read_text(encoding="utf-8"))
        for row in manifest.get("files", []):
            target = row.get("target", "").replace("\\", "/")
            if target.startswith("Client/"):
                hints[("client", target[7:].casefold())] = ("B222 staged candidate", row.get("source_sha256"))
            if target.startswith("Server/Resource/"):
                hints[("server", target[16:].casefold())] = ("B222 staged candidate", row.get("source_sha256"))
    for side in SIDES:
        path = WORK / "B229PetMotion" / "ResourceCandidate" / ("Client" if side == "client" else "Server/Resource") / "mdlDyna.inc"
        if path.is_file():
            hints[(side, "mdldyna.inc")] = ("B229 pet-motion candidate", sha(path))
    return hints


def build():
    for root in SIDES.values():
        if not root.is_dir():
            raise FileNotFoundError(root)
    hints = stage_hints() if RUNTIME == WORK / "FullDbClone175" / "RuntimeBase" else {}
    rows = []
    basename = {side: collections.defaultdict(list) for side in SIDES}
    by_rel = {side: {} for side in SIDES}
    for side, root in SIDES.items():
        for path in sorted(root.rglob("*")):
            if not path.is_file() or path.name in IGNORE_NAMES:
                continue
            rel = path.relative_to(root).as_posix()
            typ = fmt(path)
            digest = sha(path)
            hint, expected = hints.get((side, rel.casefold()), (None, None))
            row = {
                "side": side, "path": rel, "bytes": path.stat().st_size,
                "sha256": digest, "extension": path.suffix.lower(),
                **typ,
                "stage_hint": hint if expected and expected.upper() == digest else None,
            }
            rows.append(row)
            by_rel[side][rel.casefold()] = row
            basename[side][path.name.casefold()].append(rel)
    for row in rows:
        other = "server" if row["side"] == "client" else "client"
        peer = by_rel[other].get(row["path"].casefold())
        row["pair"] = "missing counterpart" if peer is None else (
            "identical" if peer["sha256"] == row["sha256"] else "different"
        )
    (OUT / "files.jsonl").write_text(
        "".join(json.dumps(r, ensure_ascii=False) + "\n" for r in rows),
        encoding="utf-8",
    )
    refs = []
    for side, root in SIDES.items():
        for name in SCAN_LINKS:
            path = root / name
            if not path.is_file():
                continue
            source = path.relative_to(root).as_posix()
            decoded, encoding = text_decode(path.read_bytes())
            if decoded is None:
                continue
            for target in sorted(set(m[1].replace("\\", "/") for m in REF_RE.finditer(decoded))):
                match_side, matches = resolve_reference(side, target, basename)
                refs.append({
                    "side": side, "source": source, "target_token": target,
                    "target_extension": Path(target).suffix.lower(),
                    "matches": matches[:20], "match_count": len(matches),
                    "match_side": match_side,
                    "cross_side": bool(matches and match_side != side),
                    "resolution": "missing" if not matches else "unique" if len(matches) == 1 else "ambiguous",
                    "source_encoding": encoding,
                })
    (OUT / "references.jsonl").write_text(
        "".join(json.dumps(r, ensure_ascii=False) + "\n" for r in refs),
        encoding="utf-8",
    )
    counts = collections.Counter((r["side"], r["family"], r["pair"]) for r in rows)
    extensions = collections.Counter((r["side"], r["extension"]) for r in rows)
    missing = [r for r in refs if r["resolution"] == "missing"]
    unsupported = [r for r in rows if r["support"] == "unsupported"]
    summary = {
        "runtime": str(RUNTIME),
        "files": len(rows), "bytes": sum(r["bytes"] for r in rows),
        "sides": {side: sum(r["side"] == side for r in rows) for side in SIDES},
        "pair": dict(collections.Counter(r["pair"] for r in rows)),
        "reference_tokens": len(refs),
        "missing_reference_tokens": len(missing),
        "ambiguous_reference_tokens": sum(r["resolution"] == "ambiguous" for r in refs),
        "unsupported_files": len(unsupported),
        "stage_hint_counts": dict(collections.Counter(r["stage_hint"] or "unattributed" for r in rows)),
        "by_family_pair": [
            {"side": side, "family": family, "pair": pair, "count": count}
            for (side, family, pair), count in sorted(counts.items())
        ],
        "by_extension": [
            {"side": side, "extension": extension, "count": count}
            for (side, extension), count in sorted(extensions.items())
        ],
        "missing_examples": missing[:100],
        "unsupported_examples": [
            {"side": r["side"], "path": r["path"], "extension": r["extension"]}
            for r in unsupported[:100]
        ],
    }
    (OUT / "summary.json").write_text(json.dumps(summary, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    registry = {
        "structured": STRUCTURED,
        "image_extensions": sorted(VISUAL),
        "model_extensions": sorted(MODEL),
        "world_extensions": sorted(WORLD),
        "audio_extensions": sorted(AUDIO),
        "text_extensions": sorted(TEXT),
        "operational_extensions": sorted(OPERATIONAL),
        "unknown_editor": "hex preview and format investigation",
        "pairing": "same relative path across selected Client and Server/Resource; unequal hashes are reported, not rewritten",
        "provenance": "stage_hint requires exact hash match to pinned B222 or B229 copied candidate; staging and original final profiles have no stage hints",
        "reference_limit": "explicit filename tokens in selected text resources only; extensionless model references require dedicated parsers",
    }
    (OUT / "format_registry.json").write_text(json.dumps(registry, indent=2) + "\n", encoding="utf-8")
    print(f"cataloged {len(rows)} files, {len(refs)} explicit references; {len(missing)} unresolved tokens")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="Build hash-only Studio catalog for an explicit runtime profile")
    parser.add_argument("--profile", choices=("copied", "local", "original"),
                        default="original" if INSTALLED_ORIGINAL else "copied")
    args = parser.parse_args()
    if args.profile == "local":
        RUNTIME = workspace_profile.local_runtime()
        SIDES = {"client": RUNTIME / "Client", "server": RUNTIME / "Server" / "Resource"}
        OUT = HERE.parent / "catalog_local"
        OUT.mkdir(exist_ok=True)
    elif args.profile == "original":
        RUNTIME = workspace_profile.original_runtime()
        SIDES = {"client": RUNTIME / "Client", "server": RUNTIME / "Server" / "Resource"}
        OUT = HERE.parent / "catalog_original"
        OUT.mkdir(exist_ok=True)
    else:
        RUNTIME = workspace_profile.copied_runtime()
        SIDES = {"client": RUNTIME / "Client", "server": RUNTIME / "Server" / "Resource"}
        OUT = HERE
    build()
