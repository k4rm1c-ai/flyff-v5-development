"""Read-only linked text/ID resource view with byte-exact draft rendering.

No runtime paths are written. The UTF-16LE text resource is authoritative;
an edited draft replaces only selected language value byte spans.
"""
from __future__ import annotations

import hashlib
import re
from pathlib import Path

import studio_profile

RUNTIME = (studio_profile.original_runtime() if studio_profile.WORK == studio_profile.HERE
           else studio_profile.copied_runtime())
TEXT_NAME = "textClient.inc"
DEFINE_NAME = "defineText.h"
LANGUAGES = ("KOR", "ENG", "JAP", "CHI", "THA", "TWN")
ID_LINE = re.compile(r"^\s*(TID_[A-Za-z0-9_]+)\s+0x[0-9A-Fa-f]+\s*$")
LANG_LINE = re.compile(r"^(\s*LANG_(KOR|ENG|JAP|CHI|THA|TWN)\s+)(.*?)(\r?\n)?$", re.S)
DEFINE_LINE = re.compile(rb"^\s*#define\s+(TID_[A-Za-z0-9_]+)\s+([^\s/]+)")


def source_path(side: str, name: str) -> Path:
    if side not in ("Client", "Server") or name not in (TEXT_NAME, DEFINE_NAME):
        raise ValueError("unsupported side or name")
    return RUNTIME / ("Client" if side == "Client" else "Server/Resource") / name


def digest(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest().upper()


def _decode_text(data: bytes) -> str:
    if not data.startswith(b"\xff\xfe"):
        raise ValueError("textClient.inc must be UTF-16LE with BOM")
    return data[2:].decode("utf-16le", errors="strict")


def parse_text(data: bytes) -> dict:
    view = _decode_text(data)
    entries = []
    current = None
    offset_chars = 0
    for number, line in enumerate(view.splitlines(keepends=True), 1):
        stripped = line.strip()
        match = ID_LINE.fullmatch(stripped)
        if match:
            current = {"id": match.group(1), "line": number, "languages": {}}
            entries.append(current)
        elif stripped == "}":
            current = None
        elif current is not None:
            language = LANG_LINE.fullmatch(line)
            if language:
                prefix, code, value, _eol = language.groups()
                start = 2 + (offset_chars + len(prefix)) * 2
                end = start + len(value) * 2
                if code in current["languages"]:
                    raise ValueError(f"duplicate language {code} for {current['id']}")
                current["languages"][code] = {"value": value, "start": start, "end": end, "line": number}
        offset_chars += len(line)
    return {"sha256": digest(data), "bytes": len(data), "entries": entries}


def parse_defines(data: bytes) -> dict:
    entries = []
    for number, line in enumerate(data.splitlines(), 1):
        uncommented = line.split(b"//", 1)[0].strip()
        match = DEFINE_LINE.match(uncommented)
        if match:
            symbol = match.group(1).decode("ascii")
            raw = match.group(2).decode("ascii", errors="replace")
            entries.append({"id": symbol, "value": raw, "line": number})
    return {"sha256": digest(data), "bytes": len(data), "entries": entries}


def inspect(side: str = "Client") -> dict:
    text_data = source_path(side, TEXT_NAME).read_bytes()
    define_data = source_path(side, DEFINE_NAME).read_bytes()
    text = parse_text(text_data)
    defines = parse_defines(define_data)
    text_ids = [e["id"] for e in text["entries"]]
    define_ids = [e["id"] for e in defines["entries"]]
    text_set, define_set = set(text_ids), set(define_ids)
    duplicate_text = sorted({x for x in text_ids if text_ids.count(x) > 1})
    duplicate_defines = sorted({x for x in define_ids if define_ids.count(x) > 1})
    return {
        "side": side,
        "text": text,
        "defines": defines,
        "linkage": {
            "text_without_define": sorted(text_set - define_set),
            "define_without_text": sorted(define_set - text_set),
            "duplicate_text_ids": duplicate_text,
            "duplicate_define_ids": duplicate_defines,
        },
    }


def render_text_draft(original: bytes, original_sha256: str, edits: list[dict]) -> bytes:
    """Render an in-memory draft; edits require id/language/old_value/new_value."""
    if digest(original) != original_sha256:
        raise ValueError("source changed since draft was prepared")
    parsed = parse_text(original)
    by_id = {}
    for entry in parsed["entries"]:
        if entry["id"] in by_id:
            raise ValueError("duplicate text IDs cannot be edited safely")
        by_id[entry["id"]] = entry
    patches = []
    seen = set()
    for edit in edits:
        key = (edit["id"], edit["language"])
        if key in seen:
            raise ValueError(f"duplicate edit: {key}")
        seen.add(key)
        field = by_id[edit["id"]]["languages"][edit["language"]]
        if field["value"] != edit["old_value"]:
            raise ValueError(f"stale value: {key}")
        new_value = edit["new_value"]
        if not isinstance(new_value, str) or "\r" in new_value or "\n" in new_value:
            raise ValueError("text value must be a single line")
        encoded = new_value.encode("utf-16le", errors="strict")
        patches.append((field["start"], field["end"], encoded))
    result = bytearray(original)
    for start, end, encoded in sorted(patches, reverse=True):
        result[start:end] = encoded
    return bytes(result)
