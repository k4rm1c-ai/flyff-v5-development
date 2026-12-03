"""Retire eight inert scrolls from paired native resources and pinned CoreJson.

Run without --apply to inspect the exact candidate. The IDs stay reserved in
defineItem.h. The tool rejects any baseline drift and rolls back write errors.
"""
from __future__ import annotations

import argparse
import copy
import hashlib
import json
import os
import re
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(Path(__file__).resolve().parent / "CoreJsonCodec"))
import legacy_resources as codec  # noqa: E402
import resource_schema as schema_codec  # noqa: E402

RETIRED = {
    "II_SYS_SYS_SCR_GCHANAM": 10463,
    "II_SYS_SYS_SCR_GLVCHEER": 10467,
    "II_SYS_SYS_SCR_SMELTING": 10468,
    "II_SYS_SYS_SCR_RETURN": 10469,
    "II_SYS_SYS_SCR_AMPES": 10473,
    "II_SYS_SYS_SCR_SKLINSTRUCT": 10477,
    "II_SYS_SYS_SCR_CUSTODY": 15083,
    "II_SYS_SYS_SCR_CUSTODY2": 15220,
}
NATIVE = [ROOT / rel for rel in (
    "Client/propItem.txt", "Server/Resource/propItem.txt",
    "Source/resource/propItem.txt")]
AUTHOR = ROOT / "ResourceStudio/CoreJsonAuthoring/propItem.txt.json"
RUNTIMES = [ROOT / rel for rel in (
    "Client/CoreJson/propItem.txt.runtime.json",
    "Server/Resource/CoreJson/propItem.txt.runtime.json")]
MANIFESTS = [ROOT / rel for rel in (
    "Client/CoreJson/manifest.json", "Server/Resource/CoreJson/manifest.json")]
CONTRACT = ROOT / "Source/Program/_Common/CoreJsonVendor/BundleContract.h"
BRIDGE = ROOT / "Source/Program/_Common/CoreJsonBridge.cpp"


def digest(raw: bytes) -> str:
    return hashlib.sha256(raw).hexdigest()


def canonical(value: object, out: bytearray) -> None:
    if value is None:
        out.extend(b"n;")
    elif isinstance(value, bool):
        out.extend(b"b1;" if value else b"b0;")
    elif isinstance(value, int):
        out.extend(b"i" + str(value).encode("ascii") + b";")
    elif isinstance(value, float):
        out.extend(b"f" + struct.pack("<d", value))
    elif isinstance(value, str):
        encoded = value.encode("utf-8")
        out.extend(b"s" + str(len(encoded)).encode("ascii") + b":" + encoded)
    elif isinstance(value, list):
        out.extend(b"a" + str(len(value)).encode("ascii") + b":")
        for member in value:
            canonical(member, out)
    elif isinstance(value, dict):
        out.extend(b"o" + str(len(value)).encode("ascii") + b":")
        for key in sorted(value):
            canonical(key, out)
            canonical(value[key], out)
    else:
        raise TypeError(type(value))


def immutable_hash(author: dict, runtime_rows: list[dict], schema: dict) -> tuple[str, list[int]]:
    record_rows = [row for row in author["rows"] if row["kind"] == "record"]
    assert [row["id"] for row in record_rows] == [row["symbol"] for row in runtime_rows]
    fields = sorted(codec.EDITABLE["propItem.txt"])
    mapping = {field["legacy_label"]: field["destination"]
               for field in schema["tables"]["propItem.txt"]["fields"]
               if field["legacy_label"] in fields}
    assert set(mapping) == set(fields)
    scrubbed = copy.deepcopy(runtime_rows)
    masks: list[int] = []
    for source, typed in zip(record_rows, scrubbed):
        mask = 0
        for bit, label in enumerate(fields):
            if source["values"][label]["kind"] == "integer":
                mask |= 1 << bit
                typed["properties"][mapping[label]] = 0
        masks.append(mask)
    encoded = bytearray()
    canonical(scrubbed, encoded)
    return digest(encoded), masks


def replace_once(text: str, pattern: str, replacement: str, flags: int = 0) -> str:
    value, count = re.subn(pattern, lambda _: replacement, text, count=1, flags=flags)
    if count != 1:
        raise ValueError(f"Expected one replacement: {pattern}")
    return value


def prepare() -> tuple[dict[Path, bytes], dict]:
    baseline = NATIVE[0].read_bytes()
    assert all(path.read_bytes() == baseline for path in NATIVE), "Native pair differs"
    old_doc = codec.parse("propItem.txt", baseline)
    old_author = json.loads(AUTHOR.read_text(encoding="utf-8"))
    assert old_author == old_doc, "Authoring JSON does not match native resource"
    old_runtime_raw = RUNTIMES[0].read_bytes()
    assert all(path.read_bytes() == old_runtime_raw for path in RUNTIMES), "Runtime pair differs"
    old_runtime = json.loads(old_runtime_raw)
    old_ids = [row["id"] for row in old_doc["rows"] if row["kind"] == "record"]
    assert old_ids == [row["symbol"] for row in old_runtime["rows"]]
    assert old_runtime["source_sha256"] == digest(baseline)
    assert old_runtime["authoring_sha256"] == digest(AUTHOR.read_bytes())
    for symbol, item_id in RETIRED.items():
        assert old_ids.count(symbol) == 1
        assert re.search(r"^#define\s+" + symbol + r"\s+" + str(item_id) + r"\b",
                         (ROOT / "Source/resource/defineItem.h").read_text(encoding="cp949"), re.M)

    text = baseline.decode("utf-16")
    lines = text.splitlines(keepends=True)
    removed = [line.split("\t", 1)[0] for line in lines
               if line.split("\t", 1)[0] in RETIRED]
    assert set(removed) == set(RETIRED) and len(removed) == len(RETIRED)
    native = "".join(line for line in lines
                     if line.split("\t", 1)[0] not in RETIRED).encode("utf-16")
    new_doc = codec.parse("propItem.txt", native)
    author_raw = (json.dumps(new_doc, ensure_ascii=True, separators=(",", ":")) + "\n").encode("utf-8")
    new_runtime = copy.deepcopy(old_runtime)
    new_runtime["source_sha256"] = digest(native)
    new_runtime["authoring_sha256"] = digest(author_raw)
    new_runtime["rows"] = [row for row in old_runtime["rows"]
                           if row["symbol"] not in RETIRED]
    assert len(old_runtime["rows"]) - len(new_runtime["rows"]) == 8
    runtime_raw = (json.dumps(new_runtime, ensure_ascii=False,
                              separators=(",", ":"), allow_nan=False) + "\n").encode("utf-8")

    manifest_raw = MANIFESTS[0].read_bytes()
    assert all(path.read_bytes() == manifest_raw for path in MANIFESTS), "Manifest pair differs"
    manifest = json.loads(manifest_raw)
    assert manifest["tables"]["propItem.txt"]["records"] == len(old_ids)
    docs = {name: codec.parse(name, (ROOT / "Server/Resource" / name).read_bytes())
            for name in codec.TABLES}
    docs["propItem.txt"] = new_doc
    definitions = codec.numeric_definitions(ROOT / "Server/Resource")
    schema = schema_codec.load_schema(docs)
    summary = schema_codec.summarize(schema, docs, definitions)
    table = manifest["tables"]["propItem.txt"]
    table.update(records=len(new_runtime["rows"]), bytes=len(runtime_raw),
                 sha256=digest(runtime_raw), schema_summary=summary["propItem.txt"])
    new_manifest = (json.dumps(manifest, indent=2) + "\n").encode("utf-8")

    contract = CONTRACT.read_text(encoding="ascii")
    old_immutable, old_masks = immutable_hash(old_author, old_runtime["rows"], schema)
    assert old_immutable in contract and len(old_masks) == len(old_ids)
    new_immutable, masks = immutable_hash(new_doc, new_runtime["rows"], schema)
    mask_lines = [" " + ",".join(map(str, masks[index:index + 80])) + ","
                  for index in range(0, len(masks), 80)]
    contract = replace_once(contract, r"inline constexpr unsigned char Masks1\[\] = \{\n.*?\n\};",
                            "inline constexpr unsigned char Masks1[] = {\n" + "\n".join(mask_lines) + "\n};",
                            re.S)
    contract = replace_once(contract,
                            r'(\{"propItem\.txt","propItem\.txt\.runtime\.json",)"[a-f0-9]{64}","[a-f0-9]{64}",\d+,',
                            '{"propItem.txt","propItem.txt.runtime.json","' + digest(native) + '","' + new_immutable + '",' + str(len(masks)) + ',',
                            )
    bridge = BRIDGE.read_text(encoding="utf-8")
    bridge = replace_once(bridge, r'ManifestPin="[a-f0-9]{64}"',
                          'ManifestPin="' + digest(new_manifest) + '"')
    payloads = {path: native for path in NATIVE}
    payloads[AUTHOR] = author_raw
    payloads.update({path: runtime_raw for path in RUNTIMES})
    payloads.update({path: new_manifest for path in MANIFESTS})
    payloads[CONTRACT] = contract.encode("ascii")
    payloads[BRIDGE] = bridge.encode("utf-8")
    return payloads, {"retired": RETIRED, "before_rows": len(old_ids),
                      "after_rows": len(new_runtime["rows"]),
                      "native_sha256": digest(native),
                      "runtime_sha256": digest(runtime_raw),
                      "manifest_sha256": digest(new_manifest)}


def apply(payloads: dict[Path, bytes]) -> None:
    before = {path: path.read_bytes() for path in payloads}
    written: list[Path] = []
    try:
        for path, content in payloads.items():
            temporary = path.with_name(path.name + ".scroll-retire-tmp")
            with temporary.open("xb") as output:
                output.write(content)
            os.replace(temporary, path)
            written.append(path)
    except BaseException:
        for path in reversed(written):
            path.write_bytes(before[path])
        raise


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--apply", action="store_true")
    args = parser.parse_args()
    changes, report = prepare()
    report["applied"] = args.apply
    if args.apply:
        apply(changes)
    print(json.dumps(report, indent=2))
