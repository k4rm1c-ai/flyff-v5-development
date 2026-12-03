"""Read-only release gate for pinned native CoreJson resources.

All roots are explicit. The script never writes to the source or runtime trees.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import re
import sys
from pathlib import Path


def digest(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            h.update(chunk)
    return h.hexdigest()


def verify(source: Path, client: Path, server_resource: Path, corejson: Path) -> dict:
    checks: list[dict] = []

    def check(label: str, actual: object, expected: object) -> None:
        checks.append({"name": label, "passed": actual == expected,
                       "actual": actual, "expected": expected})

    def file_hash(label: str, path: Path, expected: str) -> None:
        try:
            check(label, digest(path), expected)
        except OSError as exc:
            check(label, f"unreadable: {exc}", expected)

    bridge_path = source / "Program" / "_Common" / "CoreJsonBridge.cpp"
    contract_path = source / "Program" / "_Common" / "CoreJsonVendor" / "BundleContract.h"
    manifest_path = corejson / "manifest.json"
    try:
        bridge = bridge_path.read_text(encoding="utf-8")
        contract = contract_path.read_text(encoding="ascii")
        manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
    except (OSError, UnicodeError, json.JSONDecodeError) as exc:
        return {"passed": False, "checks": checks, "error": str(exc)}

    def pin(name: str) -> str | None:
        match = re.search(r'\b' + name + r'="([a-f0-9]{64})"', bridge)
        return match.group(1) if match else None

    manifest_pin, project_pin = pin("ManifestPin"), pin("ProjectPin")
    check("bridge manifest pin present", bool(manifest_pin), True)
    check("bridge project pin present", bool(project_pin), True)
    file_hash("corejson manifest", manifest_path, manifest_pin or "missing pin")
    headers = re.findall(r'\{"((?:define[^\"]*|lang)\.h)","([a-f0-9]{64})"\}', bridge)
    check("header pin count", len(headers), 13)
    check("header pin names unique", len({name for name, _ in headers}), len(headers))
    for label, root in (("client", client), ("server", server_resource)):
        file_hash(f"{label} project", root / "Masquerade.prj", project_pin or "missing pin")
        for name, expected in headers:
            file_hash(f"{label} header {name}", root / name, expected)

    def contract_pin(name: str) -> str | None:
        match = re.search(r'\b' + name + r'="([a-f0-9]{64})"', contract)
        return match.group(1) if match else None

    check("schema pin", manifest.get("schema_sha256"), contract_pin("SchemaSha"))
    check("macro pin", manifest.get("macro_snapshot_sha256"), contract_pin("MacroSha"))
    tables = manifest.get("tables")
    if not isinstance(tables, dict):
        check("tables object", type(tables).__name__, "dict")
        return {"passed": False, "checks": checks}
    check("table count", len(tables), 4)
    # The compiled table declarations provide the runtime's frozen row and field counts.
    entries = re.findall(r'\{"([^\"]+)","([^\"]+)","([a-f0-9]{64})","[a-f0-9]{64}",(\d+),(\d+),Masks\d+,', contract)
    check("contract table count", len(entries), 4)
    check("contract table names", set(tables), {item[0] for item in entries})
    for name, file_name, source_sha, rows, fields in entries:
        meta = tables.get(name, {})
        check(f"{name} file name", meta.get("file"), file_name)
        check(f"{name} row count", meta.get("records"), int(rows))
        check(f"{name} numeric fields", meta.get("numeric_fields"), int(fields))
        if Path(file_name).name != file_name:
            check(f"{name} safe file name", file_name, "single filename")
            continue
        baseline = corejson / file_name
        for label, root in (("corejson", corejson), ("client", client / "CoreJson"),
                            ("server", server_resource / "CoreJson")):
            path = root / file_name
            file_hash(f"{name} {label} SHA", path, meta.get("sha256", "missing"))
            try:
                check(f"{name} {label} size", path.stat().st_size, meta.get("bytes"))
            except OSError as exc:
                check(f"{name} {label} size", f"unreadable: {exc}", meta.get("bytes"))
        try:
            doc = json.loads(baseline.read_text(encoding="utf-8"))
            check(f"{name} source SHA", doc.get("source_sha256"), source_sha)
            check(f"{name} document rows", len(doc["rows"]), int(rows))
        except (OSError, UnicodeError, ValueError, KeyError, TypeError) as exc:
            check(f"{name} document", f"invalid: {exc}", "valid JSON rows")
    file_hash("client manifest", client / "CoreJson" / "manifest.json", digest(manifest_path))
    file_hash("server manifest", server_resource / "CoreJson" / "manifest.json", digest(manifest_path))
    return {"passed": all(item["passed"] for item in checks), "checks": checks}


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source-root", required=True, type=Path, help="Source folder containing Program/_Common")
    parser.add_argument("--client-root", required=True, type=Path, help="Client resource folder")
    parser.add_argument("--server-resource-root", required=True, type=Path, help="Server/Resource folder")
    parser.add_argument("--corejson-root", required=True, type=Path, help="frozen CoreJson bundle folder")
    parser.add_argument("--json", action="store_true", help="emit machine-readable results")
    args = parser.parse_args()
    result = verify(args.source_root, args.client_root, args.server_resource_root, args.corejson_root)
    if args.json:
        print(json.dumps(result, indent=2, default=str))
    else:
        failures = [item for item in result["checks"] if not item["passed"]]
        print(f'{"PASS" if result["passed"] else "FAIL"}: {len(result["checks"])} checks, {len(failures)} failures')
        for item in failures:
            print(f'  {item["name"]}: expected {item["expected"]!r}, got {item["actual"]!r}')
        if result.get("error"):
            print("  " + result["error"])
    return 0 if result["passed"] else 1


if __name__ == "__main__":
    sys.exit(main())
