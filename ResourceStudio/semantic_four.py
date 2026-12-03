"""Lossless, source-hash-pinned semantic drafts for four v5 resource formats.

No game path is written. The JSON view carries byte spans; an immutable .source
sidecar carries exact original bytes, including comments, encoding and EOLs.
"""
from __future__ import annotations

import hashlib
import json
import re
from pathlib import Path

NAMES = ("Constant.inc", "expTable.inc", "jobItem.inc", "etc.inc")
TOKEN = re.compile(rb'"(?:[^"\\]|\\.)*"|[^\s{}=]+')
NUMBER = re.compile(rb'[+-]?(?:\d+(?:\.\d*)?|\.\d+)\Z')
IDENT = re.compile(rb'[A-Za-z_][A-Za-z_0-9]*\Z')
EXP_FIELDS = {
    "expCharacter": ("experience", "pxp", "gp", "limit_experience"),
    "expLPPoint": ("value",), "expJobLevel": ("value",),
    "expSkill": ("value",), "expFlight": ("value",),
}
LANGUAGES = ("korean", "english", "japanese", "chinese", "thai", "taiwanese")


def _masked(data: bytes):
    """Yield same-length lines with C and C++ comments replaced by spaces."""
    in_block = False
    offset = 0
    for number, line in enumerate(data.splitlines(keepends=True), 1):
        out = bytearray(line)
        i = 0
        quoted = False
        while i < len(line):
            if in_block:
                end = line.find(b'*/', i)
                stop = len(line) if end < 0 else end + 2
                out[i:stop] = b' ' * (stop - i)
                in_block = end < 0
                i = stop
            elif not quoted and line[i:i + 2] == b'/*':
                in_block = True
                out[i:i + 2] = b'  '
                i += 2
            elif not quoted and line[i:i + 2] == b'//':
                out[i:] = b' ' * (len(line) - i)
                break
            elif line[i] == 34:
                quoted = not quoted
                i += 1
            else:
                i += 1
        yield number, offset, bytes(out)
        offset += len(line)


def _field(data: bytes, offset: int, match, label: str, utf16: bool = False) -> dict:
    start = (2 if utf16 else 0) + (2 if utf16 else 1) * (offset + match.start())
    end = (2 if utf16 else 0) + (2 if utf16 else 1) * (offset + match.end())
    raw = data[start:end]
    return {"name": label, "value": raw.decode('utf-16le' if utf16 else 'cp949', errors='replace'),
            "start": start, "end": end,
            "raw_hex": raw.hex()}


def _tokens(data: bytes, line: bytes, offset: int, names: tuple[str, ...] = (), utf16: bool = False) -> list[dict]:
    matches = list(TOKEN.finditer(line))
    return [_field(data, offset, m, names[i] if i < len(names) else f"token_{i}", utf16)
            for i, m in enumerate(matches)]


def inspect(name: str, data: bytes) -> dict:
    if name not in NAMES:
        raise ValueError('unsupported resource')
    utf16 = data.startswith(b'\xff\xfe')
    if data.startswith(b'\xfe\xff'):
        raise ValueError('UTF-16BE variant requires a separate byte-span codec')
    view = bytes(data[i] if data[i + 1] == 0 and data[i] < 128 else 63
                 for i in range(2, len(data) - 1, 2)) if utf16 else data
    records = []
    section = job = sex = language = None
    depth = 0
    row_index = {}
    for number, offset, line in _masked(view):
        stripped = line.strip()
        if not stripped:
            continue
        open_count, close_count = line.count(b'{'), line.count(b'}')
        matches = list(TOKEN.finditer(line))
        raw_tokens = [m.group().decode('cp949', errors='replace') for m in matches]
        if name == 'Constant.inc':
            if raw_tokens[:1] == ['lang'] and len(raw_tokens) >= 2:
                language = raw_tokens[1]
            elif raw_tokens[:1] in (['formula'], ['test']):
                section = raw_tokens[0]
            elif len(raw_tokens) == 2 and b'=' in line and IDENT.fullmatch(matches[0].group()) and NUMBER.fullmatch(matches[1].group()):
                fields = [_field(data, offset, matches[0], 'setting', utf16), _field(data, offset, matches[1], 'multiplier', utf16)]
                records.append({'key': f'{language}/{section}/{fields[0]["value"]}', 'line': number,
                                'kind': 'rate', 'language': language, 'mode': section, 'fields': fields})
        elif name == 'expTable.inc':
            if len(raw_tokens) == 1 and IDENT.fullmatch(matches[0].group()) and not NUMBER.fullmatch(matches[0].group()):
                section = raw_tokens[0]
                row_index.setdefault(section, 0)
            elif section and matches and NUMBER.fullmatch(matches[0].group()):
                labels = EXP_FIELDS.get(section, ())
                fields = _tokens(data, line, offset, labels, utf16)
                index = row_index[section]
                row_index[section] += 1
                records.append({'key': f'{section}/{index}', 'line': number,
                                'kind': 'experience_row', 'section': section, 'index': index,
                                'fields': fields, 'schema_status': 'loader_named' if labels else 'section_specific_pending'})
        elif name == 'jobItem.inc':
            if raw_tokens[:1] == ['job'] and len(raw_tokens) >= 2:
                job = raw_tokens[1]
            elif raw_tokens[:1] == ['sex'] and len(raw_tokens) >= 2:
                sex = raw_tokens[1]
            elif raw_tokens[:1] == ['item'] and len(raw_tokens) >= 4:
                fields = _tokens(data, line, offset, ('directive', 'item_type', 'item_id', 'quantity'), utf16)
                records.append({'key': f'{job}/grant/{number}', 'line': number, 'kind': 'grant',
                                'job': job, 'fields': fields})
            elif sex and len(raw_tokens) == 1 and raw_tokens[0].startswith('II_'):
                fields = _tokens(data, line, offset, ('item_id',), utf16)
                records.append({'key': f'{job}/{sex}/{number}', 'line': number, 'kind': 'equipment',
                                'job': job, 'sex': sex, 'fields': fields})
        else:  # etc.inc: localized categories and six fixed-order language values.
            if len(raw_tokens) == 1 and IDENT.fullmatch(matches[0].group()) and open_count == 0:
                section = raw_tokens[0]
            elif section and len(raw_tokens) >= 7 and not stripped.startswith((b'{', b'}')):
                names = ('symbol', *LANGUAGES, 'base_job', 'job_type') if section == 'job' else ('symbol', *LANGUAGES)
                fields = _tokens(data, line, offset, names, utf16)
                records.append({'key': f'{section}/{raw_tokens[0]}', 'line': number,
                                'kind': 'localized_row', 'section': section, 'fields': fields})
        depth += open_count - close_count
        if close_count and depth <= 0:
            section = sex = job = language = None
            depth = 0
        elif name == 'jobItem.inc' and close_count and depth == 1:
            sex = None
    return {'format_version': 1, 'name': name, 'source_sha256': hashlib.sha256(data).hexdigest(),
            'source_size': len(data), 'encoding': 'utf-16le' if utf16 else 'cp949-compatible bytes', 'records': records,
            'sidecar': 'original bytes required for export'}


def export(doc: dict, original: bytes, changes: list[dict] | None = None) -> bytes:
    """Return exact source bytes or one/more validated token replacements."""
    if hashlib.sha256(original).hexdigest() != doc['source_sha256'] or len(original) != doc['source_size']:
        raise ValueError('source sidecar hash mismatch')
    records = {r['key']: r for r in doc['records']}
    edits = []
    for change in changes or []:
        rec = records[change['record']]
        field = next(f for f in rec['fields'] if f['name'] == change['field'])
        if original[field['start']:field['end']].hex() != field['raw_hex']:
            raise ValueError('field span changed')
        replacement = str(change['value'])
        if '\r' in replacement or '\n' in replacement or '\x00' in replacement:
            raise ValueError('unsafe line break or NUL in field')
        if field['name'].startswith('token_') or rec.get('schema_status') == 'section_specific_pending':
            raise ValueError('field meaning not characterized for typed edit')
        numeric = {'multiplier', 'quantity', 'experience', 'pxp', 'gp', 'limit_experience', 'value'}
        if field['name'] in numeric and not NUMBER.fullmatch(replacement.encode('ascii', errors='replace')):
            raise ValueError('numeric field required')
        if field['name'] in ('item_id', 'item_type') and not IDENT.fullmatch(replacement.encode('ascii', errors='replace')):
            raise ValueError('symbol required')
        if field['name'] in LANGUAGES:
            if not (replacement.startswith('"') and replacement.endswith('"')) or '"' in replacement[1:-1]:
                raise ValueError('localized value must be one quoted string')
        elif field['name'] not in numeric and field['name'] not in ('item_id', 'item_type'):
            raise ValueError('field is identity or loader control and is read-only')
        value = replacement.encode('utf-16le' if doc['encoding'] == 'utf-16le' else 'cp949')
        edits.append((field['start'], field['end'], value))
    out = bytearray(original)
    last = len(original) + 1
    for start, end, value in sorted(edits, reverse=True):
        if end > last:
            raise ValueError('overlapping edits')
        out[start:end] = value
        last = start
    return bytes(out)


def import_file(name: str, source: Path, destination: Path) -> tuple[Path, Path]:
    """Write compact JSON and immutable source sidecar outside runtime."""
    data = source.read_bytes()
    doc = inspect(name, data)
    destination.mkdir(parents=True, exist_ok=True)
    json_path = destination / (name + '.json')
    sidecar = destination / (name + '.source')
    if json_path.exists() or sidecar.exists():
        raise FileExistsError('import destination already exists')
    json_path.write_text(json.dumps(doc, ensure_ascii=False, separators=(',', ':')), encoding='utf-8')
    sidecar.write_bytes(data)
    return json_path, sidecar


def verify_pair(client: Path, server: Path, name: str) -> dict:
    a, b = client.read_bytes(), server.read_bytes()
    one, two = inspect(name, a), inspect(name, b)
    if export(one, a) != a or export(two, b) != b:
        raise AssertionError('roundtrip mismatch')
    return {'name': name, 'client_records': len(one['records']), 'server_records': len(two['records']),
            'byte_identical': a == b, 'roundtrip': True}
