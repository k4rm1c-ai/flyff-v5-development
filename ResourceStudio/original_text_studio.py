"""Read, review, and draft the Original text JSON bundle without changing game files."""
from __future__ import annotations

import json
import re
from hashlib import sha256
from pathlib import Path

import lossless_text_json as codec
import original_text_bundle as bundle

BUNDLE = bundle.OUT / 'Json'
DRAFTS = bundle.HERE / 'Drafts' / 'OriginalFinal' / 'OriginalText'
SIDES = frozenset(bundle.SIDES)


def candidates() -> list[tuple[str, str]]:
    """Use the generator's active inventory, excluding stale exported envelopes."""
    return [(side, relative.as_posix()) for side, relative, _ in bundle.candidates()]


def paths(side: str, name: str) -> tuple[Path, Path]:
    if side not in SIDES or not isinstance(name, str) or not name or '\\' in name:
        raise ValueError('Invalid resource identity')
    relative = Path(name)
    if relative.is_absolute() or '..' in relative.parts or relative.as_posix() != name:
        raise ValueError('Invalid resource path')
    native = (bundle.SIDES[side] / relative).resolve()
    root = bundle.SIDES[side].resolve()
    if not native.is_relative_to(root):
        raise ValueError('Resource path leaves Original')
    document = (BUNDLE / side / relative.with_name(relative.name + '.json')).resolve()
    if not document.is_relative_to((BUNDLE / side).resolve()):
        raise ValueError('JSON path leaves bundle')
    return native, document


def load(side: str, name: str) -> tuple[bytes, dict]:
    if (side, name) not in candidates():
        raise ValueError('Resource is outside the active Original text bundle')
    native, document = paths(side, name)
    raw = native.read_bytes()
    doc = json.loads(document.read_text(encoding='utf-8'))
    if doc.get('path') != f'{side}/{name}' or doc.get('source_sha256') != codec.digest(raw):
        raise ValueError('Original changed since JSON export; refresh and verify the bundle')
    if codec.unpack(doc) != raw:
        raise ValueError('JSON does not generate the current native file')
    return raw, doc


def entries(side: str = '', query: str = '') -> dict:
    if side and side not in SIDES:
        raise ValueError('Invalid resource side')
    query = query.casefold().strip()
    rows = [{'side': chosen, 'path': name} for chosen, name in candidates()
            if (not side or chosen == side) and (not query or query in name.casefold())]
    rows.sort(key=lambda row: (row['side'], row['path'].casefold()))
    return {'total': len(rows), 'files': rows, 'truncated': False}


def inspect(side: str, name: str, offset: int = 0) -> dict:
    if type(offset) is not int or offset < 0:
        raise ValueError('Invalid line offset')
    raw, doc = load(side, name)
    lines = doc['lines']
    pair = None
    for other in ('client', 'server', 'source'):
        if other == side:
            continue
        try:
            other_raw, other_doc = load(other, name)
        except (OSError, ValueError, KeyError, UnicodeError):
            continue
        pair = {'side': other, 'source_sha256': codec.digest(other_raw),
                'same_native_bytes': other_raw == raw,
                'total_lines': len(other_doc['lines']),
                'native_preview': [row[1] for row in other_doc['lines'][:8]]}
        break
    sample = next(({'line': i + 1, 'value': row[1]} for i, row in enumerate(lines)
                   if row[0] == 'content'), None)
    return {'side': side, 'path': name, 'source_sha256': doc['source_sha256'],
            'encoding': doc['encoding'], 'bom_hex': doc['bom_hex'],
            'native_bytes': len(raw), 'native_preview': [row[1] for row in lines[:8]],
            'pair': pair, 'example': sample, 'total_lines': len(lines), 'offset': offset,
            'lines': [{'number': i + 1, 'kind': row[0], 'value': row[1], 'ending': row[2]}
                      for i, row in enumerate(lines[offset:offset + 100], offset)]}


def draft_paths(side: str, name: str, digest: str) -> tuple[Path, Path]:
    paths(side, name)
    if not re.fullmatch(r'[0-9a-f]{64}', digest):
        raise ValueError('Invalid draft digest')
    base = DRAFTS / side / Path(name)
    return Path(str(base) + f'.{digest[:12]}.json'), Path(str(base) + f'.{digest[:12]}.native')


def save(data: dict) -> dict:
    side, name = data['side'], data['path']
    raw, doc = load(side, name)
    if data.get('source_sha256') != codec.digest(raw):
        raise ValueError('Original changed since this line was opened')
    number, old, new = data['line'], data['old_value'], data['new_value']
    if type(number) is not int or not 1 <= number <= len(doc['lines']):
        raise ValueError('Invalid line number')
    if not isinstance(old, str) or not isinstance(new, str) or old == new:
        raise ValueError('Change exactly one line value')
    if '\n' in new or '\r' in new or doc['lines'][number - 1][1] != old:
        raise ValueError('Line has changed or contains a line ending')
    doc['lines'][number - 1][:2] = [codec.line_kind(new), new]
    generated = codec.unpack(doc)
    if generated == raw:
        raise ValueError('No native change to review')
    digest = sha256(generated).hexdigest()
    json_path, native_path = draft_paths(side, name, digest)
    json_path.parent.mkdir(parents=True, exist_ok=True)
    # Store both the editable JSON and the exact native output for review.
    with native_path.open('xb') as stream:
        stream.write(generated)
    try:
        with json_path.open('x', encoding='utf-8') as stream:
            json.dump(doc, stream, ensure_ascii=False, separators=(',', ':'))
    except BaseException:
        native_path.unlink(missing_ok=True)
        raise
    return {'side': side, 'path': name, 'line': number, 'before': old, 'after': new,
            'source_sha256': codec.digest(raw), 'draft_sha256': digest,
            'json_draft': str(json_path), 'native_draft': str(native_path),
            'native_bytes': len(generated), 'runtime_modified': False}


def draft_native(side: str, name: str, digest: str) -> bytes:
    _, path = draft_paths(side, name, digest)
    payload = path.read_bytes()
    if sha256(payload).hexdigest() != digest:
        raise ValueError('Draft hash mismatch')
    return payload
