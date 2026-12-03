"""Lossless semantic drafts for six current FlyFF gameplay resources.

The original bytes are authoritative. JSON records contain byte spans, so a
draft changes only the selected token and retains comments, spacing and EOLs.
This module never writes to Client or Server/Resource.
"""
from __future__ import annotations

import hashlib
import json
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent
import studio_profile as workspace_profile
RUNTIME = (workspace_profile.original_runtime() if workspace_profile.WORK == workspace_profile.HERE
           else workspace_profile.copied_runtime())
NAMES = ("propItemEtc.inc", "propMoverEx.inc", "propDropEvent.inc",
         "propKarma.txt", "propMotion.txt", "propTroupeSkill.txt")
TABLES = set(NAMES[-3:])
CALLS = {"propDropEvent.inc": {"DropItem"},
         "propMoverEx.inc": {"DropItem", "DropKind", "DropQuestItem", "DropGold",
                              "QuestItem", "SetRunAway", "SetCallHelper"}}
TOKEN = re.compile(rb'"(?:[^"\r\n]|"")*"|[^\s,(){};]+')
CALL = re.compile(rb'\b([A-Za-z_]\w*)\s*\(([^)\r\n]*)\)')
PIERCING = re.compile(rb'^\s*Piercing\s+(\w+)\s*$', re.I)


def path_for(name: str, side: str) -> Path:
    if name not in NAMES or side not in ("Client", "Server"):
        raise ValueError("unknown resource or side")
    return RUNTIME / ("Client" if side == "Client" else "Server/Resource") / name


def digest(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest().upper()


def _lines(data: bytes):
    offset = 0
    for number, line in enumerate(data.splitlines(keepends=True), 1):
        yield number, offset, line
        offset += len(line)


def _comment_start(line: bytes) -> int:
    """Find // outside doubled-quote strings."""
    quoted = False
    i = 0
    while i + 1 < len(line):
        if line[i] == 34:
            if quoted and line[i:i+2] == b'""':
                i += 2
                continue
            quoted = not quoted
        if not quoted and line[i:i+2] == b'//':
            return i
        i += 1
    return len(line)


def _val(raw: bytes, utf16: bool = False) -> str:
    return raw.decode("utf-16le" if utf16 else "cp949", errors="replace").strip('"')


def _fields(source: bytes, base: int, start: int = 0, *, original: bytes, utf16: bool):
    factor = 2 if utf16 else 1
    bom = 2 if utf16 else 0
    def item(m):
        a, b = bom + factor * (base + start + m.start()), bom + factor * (base + start + m.end())
        raw = original[a:b]
        return {"value": _val(raw, utf16), "raw_hex": raw.hex(), "start": a, "end": b}
    return [item(m) for m in TOKEN.finditer(source)]


def inspect(name: str, side: str = "Client", data: bytes | None = None,
            other: bytes | None = None) -> dict:
    if name not in NAMES or side not in ("Client", "Server"):
        raise ValueError("unknown resource or side")
    source = path_for(name, side) if data is None else None
    data = source.read_bytes() if data is None else data
    other = (path_for(name, "Server" if side == "Client" else "Client").read_bytes()
             if other is None else other)
    utf16 = data.startswith(b'\xff\xfe')
    view = bytes(data[i] if data[i+1] == 0 else 63 for i in range(2, len(data), 2)) if utf16 else data
    fields_at = lambda source, base, start=0: _fields(source, base, start, original=data, utf16=utf16)
    records = []
    header = []
    active_piercing = None
    in_block_comment = False
    for number, base, line in _lines(view):
        # Mask C-style comments in place, preserving every token's offset.
        masked = bytearray(line)
        pos = 0
        while pos < len(line):
            if in_block_comment:
                end = line.find(b'*/', pos)
                stop = len(line) if end < 0 else end + 2
                masked[pos:stop] = b' ' * (stop - pos)
                in_block_comment = end < 0
                pos = stop
            else:
                start = line.find(b'/*', pos)
                if start < 0:
                    break
                end = line.find(b'*/', start + 2)
                stop = len(line) if end < 0 else end + 2
                masked[start:stop] = b' ' * (stop - start)
                in_block_comment = end < 0
                pos = stop
        active = bytes(masked)[:_comment_start(bytes(masked))]
        if name in TABLES:
            if line.lstrip().startswith(b"//dwID") or (name == "propKarma.txt" and line.lstrip().startswith(b"//nGrade")):
                header = [_val(part.strip()) for part in line.lstrip()[2:].rstrip(b'\r\n').split(b'\t')]
            if not active.strip():
                continue
            fields = fields_at(active, base)
            if fields:
                for idx, field in enumerate(fields):
                    field["name"] = header[idx] if idx < len(header) else f"column_{idx}"
                records.append({"kind": "table_row", "line": number, "key": fields[0]["value"],
                                "fields": fields, "column_count": len(fields)})
        elif name == "propItemEtc.inc":
            m = PIERCING.match(active.rstrip(b'\r\n'))
            if m:
                fields = fields_at(m.group(1), base + m.start(1))
                active_piercing = fields[0]["value"]
                records.append({"kind": "piercing_item", "line": number, "key": active_piercing,
                                "fields": fields})
            elif active_piercing and b'}' in active:
                active_piercing = None
            elif active_piercing and active.strip() and b'{' not in active:
                fields = fields_at(active, base)
                if len(fields) >= 2:
                    records.append({"kind": "piercing_bonus", "line": number,
                                    "key": active_piercing, "fields": fields})
        else:
            for match in CALL.finditer(active):
                call = match.group(1).decode("ascii")
                if call not in CALLS[name]:
                    continue
                fields = fields_at(match.group(2), base + match.start(2))
                records.append({"kind": "call", "line": number, "key": call,
                                "fields": fields})
            if name == "propMoverEx.inc":
                m = re.match(rb'^\s*(MI_\w+)\s*$', active)
                if m:
                    records.append({"kind": "mover_block", "line": number,
                                    "key": _val(m.group(1)),
                                    "fields": fields_at(m.group(1), base + m.start(1))})
    links = []
    for rec in records:
        for field in rec["fields"]:
            value = field["value"]
            if re.match(r'(?i)^[A-Za-z0-9_./\\-]+\.(dds|tga|bmp|wav|mp3|o3d|chr|ani)$', value):
                links.append({"line": rec["line"], "value": value, "type": "asset"})
            elif re.match(r'^(II_|MI_|MOT_|ST_|DST_|XI_|MTI_)\w+$', value):
                links.append({"line": rec["line"], "value": value, "type": "define"})
    return {"schema": "flyff-semantic-six-v1", "name": name, "side": side,
            "source": str(source) if source is not None else "provided native bytes", "sha256": digest(data),
            "paired_sha256": digest(other), "paired_equal": data == other,
            "byte_length": len(data), "header": header, "records": records, "links": links}


def edit_bytes(name: str, data: bytes, edits: list[dict], side: str = "Client") -> bytes:
    """Return native bytes with characterized token edits; never write a game path."""
    parsed = inspect(name, side, data, data)
    lookup = {(r["line"], i): f for r in parsed["records"]
              for i, f in enumerate(r["fields"])}
    replacements = []
    for edit in edits:
        field = lookup.get((edit["line"], edit["field"]))
        if field is None:
            raise ValueError(f"unknown field: {edit}")
        value = edit["value"]
        if not isinstance(value, str) or any(c in value for c in '\r\n\0'):
            raise ValueError("value must be one line of text")
        raw = data[field["start"]:field["end"]]
        encoding = "utf-16le" if data.startswith(b'\xff\xfe') else "cp949"
        old_text = raw.decode(encoding)
        if old_text.startswith('"'):
            quote_count = len(old_text) - len(old_text.lstrip('"'))
            if not old_text.endswith('"' * quote_count):
                raise ValueError("unbalanced quoted token")
            wrapper = '"' * quote_count
            replacement = (wrapper + value.replace('"', '""') + wrapper).encode(encoding)
        else:
            if not re.fullmatch(r'[A-Za-z0-9_.+-]+', value):
                raise ValueError("unquoted token contains punctuation or whitespace")
            replacement = value.encode(encoding)
        replacements.append((field["start"], field["end"], replacement))
    spans = sorted((a, b) for a, b, _ in replacements)
    if any(a < previous_end for (_, previous_end), (a, _) in zip(spans, spans[1:])):
        raise ValueError("overlapping edits")
    for start, end, value in sorted(replacements, reverse=True):
        data = data[:start] + value + data[end:]
    return data


def draft_edit(name: str, edits: list[dict], expected_sha256: str,
               side: str = "Client", output: Path | None = None) -> Path:
    """Apply {line, field, value} edits to a separate draft after hash check."""
    source = path_for(name, side)
    data = source.read_bytes()
    if digest(data) != expected_sha256:
        raise ValueError("source changed; refresh the JSON inspection")
    data = edit_bytes(name, data, edits, side)
    output = output or (ROOT / "Drafts" / "SemanticSix" / side /
                        f"{name}.{digest(data)[:12]}.draft")
    output = output.resolve()
    if not output.is_relative_to((ROOT / "Drafts").resolve()):
        raise ValueError("draft output must stay inside Resource Studio Drafts")
    output.parent.mkdir(parents=True, exist_ok=True)
    with output.open("xb") as draft:
        draft.write(data)
    return output


def draft_pair(name: str, edits: list[dict], expected_sha256: str) -> tuple[Path, Path]:
    """Stage identical Client and Server drafts only when current inputs match."""
    client = path_for(name, "Client").read_bytes()
    server = path_for(name, "Server").read_bytes()
    if client != server or digest(client) != expected_sha256:
        raise ValueError("Client/Server inputs differ or source hash is stale")
    left = draft_edit(name, edits, expected_sha256, "Client")
    right = draft_edit(name, edits, expected_sha256, "Server")
    if left.read_bytes() != right.read_bytes():
        raise AssertionError("paired draft differs")
    return left, right


if __name__ == "__main__":
    import argparse
    parser = argparse.ArgumentParser()
    parser.add_argument("name", choices=NAMES)
    parser.add_argument("--side", choices=("Client", "Server"), default="Client")
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    doc = inspect(args.name, args.side)
    rendered = json.dumps(doc, ensure_ascii=False, indent=2) + "\n"
    if args.output:
        args.output.write_text(rendered, encoding="utf-8")
    else:
        print(rendered)
