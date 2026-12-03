"""Lossless, read-only JSON codec for legacy definition and block resources.

These formats do not share the tabular schema of propItem/propMover.  Every
physical line is retained verbatim; annotations are for review and indexing.
The exporter refuses changed lines, so this first pass cannot silently rewrite
comments, whitespace, encoding, or resource syntax.
"""

from __future__ import annotations

import hashlib
import re
from pathlib import Path

import legacy_resources as core

FILES = ('defineItem.h', 'defineObj.h', 'mdlDyna.inc', 'propPackItem.inc')
SCHEMA_VERSION = 1
DEFINE_RE = re.compile(r'^\s*#define\s+([A-Za-z_]\w*)\s+((?:0[xX][0-9A-Fa-f]+)|(?:\d+))\b')
MODEL_RE = re.compile(r'^\s*(?:"([^"]+)"|([A-Za-z_]\w*))\s+([A-Za-z_]\w*|\d+)\s+(MODELTYPE_[A-Za-z_]\w*)\b')
PACK_RE = re.compile(r'^\s*PackItem\s+(\d+)\s+(\d+)\s*$')
PACK_ITEM_RE = re.compile(r'^\s*(II_[A-Za-z0-9_]+)\s+(-?\d+)\s+(\d+)\s*$')
MODEL_ASSET_RE = re.compile(r'\bMODELTYPE_[A-Za-z_]\w*\s+"([^"]*)"')


def _annotation(name: str, body: str) -> dict:
    if name in ('defineItem.h', 'defineObj.h'):
        m = DEFINE_RE.match(body)
        if m:
            value = m.group(2)
            return {'kind': 'definition', 'id': m.group(1),
                    'number': int(value, 16 if value.lower().startswith('0x') else 10)}
    elif name == 'mdlDyna.inc':
        m = MODEL_RE.match(body)
        if m:
            return {'kind': 'model', 'id': m.group(1) or m.group(2), 'reference': m.group(3),
                    'model_type': m.group(4)}
    else:
        m = PACK_RE.match(body)
        if m:
            return {'kind': 'pack', 'id': m.group(1), 'duration_minutes': int(m.group(2))}
    return {'kind': 'opaque'}


def semantic_records(name: str, rows: list[dict]) -> list[dict]:
    """Named, stable review records derived from the exact source lines."""
    if name in ('defineItem.h', 'defineObj.h'):
        return [{'id': row['id'], 'numeric_id': row['number'], 'line': row['line']}
                for row in rows if row['kind'] == 'definition']
    if name == 'mdlDyna.inc':
        records = []
        for row in rows:
            if row['kind'] != 'model':
                continue
            asset = MODEL_ASSET_RE.search(row['text'])
            records.append({'record_key': f"{row['reference']}@{row['line']}",
                            'model_name': row['id'], 'object_id': row['reference'],
                            'model_type': row['model_type'],
                            'asset': asset.group(1) if asset else None,
                            'line': row['line']})
        return records
    # PackItem blocks have a numeric ID and a list of symbolic item references.
    records = []
    text = ''.join(row['text'] + row['eol'] for row in rows)
    active = core.physical(core.mask_comments(text))
    current = None
    in_block = False
    for row, (body, _) in zip(rows, active):
        if row['kind'] == 'pack':
            if current is not None:
                raise ValueError('Nested or unterminated PackItem block')
            current = {'id': row['id'], 'numeric_id': int(row['id']),
                       'duration_minutes': row['duration_minutes'],
                       'items': [], 'line': row['line']}
            in_block = False
            continue
        if current is None:
            continue
        stripped = body.split('//', 1)[0].strip()
        if stripped == '{':
            if in_block:
                raise ValueError('Nested PackItem brace')
            in_block = True
        elif stripped == '}':
            if not in_block:
                raise ValueError('PackItem closed before opening')
            records.append(current)
            current = None
            in_block = False
        elif in_block:
            match = PACK_ITEM_RE.match(stripped)
            if match:
                current['items'].append({'item_id': match.group(1),
                                         'ability_option': int(match.group(2)),
                                         'quantity': int(match.group(3)),
                                         'line': row['line']})
            elif stripped:
                raise ValueError(f"Unrecognized PackItem entry at line {row['line']}")
    if current is not None:
        raise ValueError('Unterminated PackItem block')
    return records


def parse(name: str, raw: bytes) -> dict:
    if name not in FILES:
        raise ValueError(f'Unsupported extended resource {name}')
    text, encoding, bom = core.decode(raw)
    physical = core.physical(text)
    masked = core.physical(core.mask_comments(text))
    if len(physical) != len(masked):
        raise ValueError('Comment masking changed line count')
    rows = []
    for i, ((body, eol), (active, _)) in enumerate(zip(physical, masked), 1):
        annotation = _annotation(name, active) if body == active else {'kind': 'opaque'}
        rows.append({'line': i, 'text': body, 'eol': eol, **annotation})
    doc = {'schema_version': SCHEMA_VERSION, 'resource': name,
           'source_sha256': hashlib.sha256(raw).hexdigest(),
           'encoding': encoding, 'bom_hex': bom, 'records': semantic_records(name, rows),
           'rows': rows}
    validate(doc)
    return doc


def validate(doc: dict) -> dict:
    if not isinstance(doc, dict) or doc.get('schema_version') != SCHEMA_VERSION:
        raise ValueError('Unsupported extended schema version')
    name = doc.get('resource')
    if name not in FILES:
        raise ValueError('Unsupported extended resource')
    encoding, bom = doc.get('encoding'), doc.get('bom_hex')
    if encoding not in ('utf-8', 'utf-16-le', 'utf-16-be', 'latin-1'):
        raise ValueError('Unknown encoding')
    if bom not in ('', 'efbbbf', 'fffe', 'feff'):
        raise ValueError('Invalid BOM')
    if {'efbbbf': 'utf-8', 'fffe': 'utf-16-le', 'feff': 'utf-16-be'}.get(bom, encoding) != encoding:
        raise ValueError('BOM/encoding mismatch')
    rows = doc.get('rows')
    if not isinstance(rows, list) or not rows:
        raise ValueError('Missing lines')
    counts = {'definition': 0, 'model': 0, 'pack': 0, 'opaque': 0}
    for line, row in enumerate(rows, 1):
        if not isinstance(row, dict) or row.get('line') != line:
            raise ValueError('Line order changed')
        body, eol = row.get('text'), row.get('eol')
        if not isinstance(body, str) or any(c in body for c in '\r\n') or eol not in ('', '\r', '\n', '\r\n'):
            raise ValueError('Invalid physical line')
        if line < len(rows) and not eol:
            raise ValueError('Missing intermediate line ending')
        kind = row.get('kind')
        if kind not in counts:
            raise ValueError('Unknown annotation')
        counts[kind] += 1
    raw = export_unchecked(doc)
    current_hash = hashlib.sha256(raw).hexdigest()
    expected_hash = doc.get('edited_sha256', doc.get('source_sha256'))
    if current_hash != expected_hash:
        raise ValueError('Extended resource changed from its declared bytes')
    if 'edited_sha256' in doc and not isinstance(doc.get('edit'), dict):
        raise ValueError('Edited resource lacks one declared edit')
    # Recompute annotations from active, comment-masked text to prevent forged IDs.
    text = ''.join(row['text'] + row['eol'] for row in rows)
    active = core.physical(core.mask_comments(text))
    for row, (masked, _) in zip(rows, active):
        expected = _annotation(name, masked) if row['text'] == masked else {'kind': 'opaque'}
        if {k: v for k, v in row.items() if k not in ('line', 'text', 'eol')} != expected:
            raise ValueError(f"Annotation mismatch at line {row['line']}")
    if doc.get('records') != semantic_records(name, rows):
        raise ValueError('Named records differ from source lines')
    return counts


def export_unchecked(doc: dict) -> bytes:
    text = ''.join(row['text'] + row['eol'] for row in doc['rows'])
    return bytes.fromhex(doc['bom_hex']) + text.encode(doc['encoding'])


def export(doc: dict) -> bytes:
    validate(doc)
    return export_unchecked(doc)


def require_baseline(base: dict, candidate: dict) -> None:
    validate(base)
    validate(candidate)
    if base['resource'] != candidate['resource'] or base['source_sha256'] != candidate['source_sha256']:
        raise ValueError('Extended resource baseline mismatch')
    for key in ('schema_version', 'resource', 'source_sha256', 'encoding', 'bom_hex'):
        if base[key] != candidate[key]:
            raise ValueError(f'Extended metadata changed: {key}')
    if len(base['rows']) != len(candidate['rows']):
        raise ValueError('Extended line count changed')
    differences = [(a, b) for a, b in zip(base['rows'], candidate['rows']) if a != b]
    if not differences:
        if 'edited_sha256' in candidate or 'edit' in candidate:
            raise ValueError('Spurious edit metadata')
        return
    if len(differences) != 1 or 'edited_sha256' not in candidate:
        raise ValueError('Only one reviewed line edit is supported')
    old, new = differences[0]
    edit = candidate['edit']
    if edit.get('line') != old['line'] or edit.get('old') != old['text']:
        raise ValueError('Edit does not identify original line')
    expected = edited_line(base['resource'], old, edit.get('field'), edit.get('value'))
    if new['text'] != expected or new['eol'] != old['eol']:
        raise ValueError('Unapproved line change')
    if base['resource'] == 'mdlDyna.inc' and edit.get('field') == 'model_name':
        compatible = {r['model_name'] for r in base['records']
                      if r['model_type'] == old['model_type']}
        if edit.get('value') not in compatible:
            raise ValueError('Model name lacks a known asset/type donor')


def edited_line(name: str, row: dict, field: str, value) -> str:
    body = row['text']
    if name in ('defineItem.h', 'defineObj.h') and field == 'numeric_id':
        if type(value) is not int or not 0 <= value <= 0x7FFFFFFF:
            raise ValueError('Numeric ID outside supported range')
        m = DEFINE_RE.match(body)
        if not m:
            raise ValueError('Not a numeric definition')
        start, end = m.span(2)
        return body[:start] + str(value) + body[end:]
    if name == 'mdlDyna.inc' and field in ('model_name', 'object_id'):
        if not isinstance(value, str) or not re.fullmatch(r'[A-Za-z_]\w*', value):
            raise ValueError('Model value must be a plain identifier')
        m = MODEL_RE.match(body)
        if not m:
            raise ValueError('Not a model row')
        group = (1 if m.group(1) is not None else 2) if field == 'model_name' else 3
        start, end = m.span(group)
        return body[:start] + value + body[end:]
    if name == 'propPackItem.inc' and field == 'duration_minutes':
        if type(value) is not int or not 0 <= value <= 5256000:
            raise ValueError('Pack duration outside supported range')
        m = PACK_RE.match(body)
        if not m:
            raise ValueError('Not a PackItem header')
        start, end = m.span(2)
        return body[:start] + str(value) + body[end:]
    raise ValueError('Field is not enabled for this extended resource')


def staged_edit(base: dict, record_key: str, field: str, value) -> dict:
    """Make one constrained edit; caller must validate against the source bundle."""
    import copy
    validate(base)
    if base['resource'] == 'mdlDyna.inc':
        matches = [r for r in base['records'] if r.get('record_key') == record_key]
    else:
        matches = [r for r in base['records'] if r.get('id') == record_key]
    if len(matches) != 1:
        raise ValueError('Unknown or ambiguous extended record')
    line = matches[0]['line']
    doc = copy.deepcopy(base)
    row = doc['rows'][line - 1]
    old = row['text']
    row['text'] = edited_line(base['resource'], row, field, value)
    if row['text'] == old:
        raise ValueError('Edit did not change the value')
    row.update(_annotation(base['resource'], row['text']))
    doc['records'] = semantic_records(base['resource'], doc['rows'])
    doc['edit'] = {'line': line, 'field': field, 'value': value, 'old': old}
    doc['edited_sha256'] = hashlib.sha256(export_unchecked(doc)).hexdigest()
    require_baseline(base, doc)
    return doc


def import_directory(source: Path) -> dict[str, dict]:
    return {name: parse(name, (source / name).read_bytes()) for name in FILES}


def validate_bundle(docs: dict[str, dict], definitions: dict) -> dict:
    if set(docs) != set(FILES):
        raise ValueError('Extended bundle missing files')
    stats = {name: validate(doc) for name, doc in docs.items()}
    items = docs['defineItem.h']['records']
    item_ids = {row['id'] for row in items}
    item_numbers = {row['numeric_id'] for row in items}
    if len(item_ids) != len(items) or len(item_numbers) != len(items):
        raise ValueError('Duplicate item identity or numeric ID')
    obj = docs['defineObj.h']['records']
    if len({row['id'] for row in obj}) != len(obj):
        raise ValueError('Duplicate object symbol')
    for name in ('defineItem.h', 'defineObj.h'):
        edit = docs[name].get('edit')
        if edit and edit['field'] == 'numeric_id':
            changed = docs[name]['rows'][edit['line'] - 1]['id']
            new_value = docs[name]['rows'][edit['line'] - 1]['number']
            if any(r['id'] != changed and r['numeric_id'] == new_value
                   for r in docs[name]['records']):
                raise ValueError('Edited numeric ID collides with an existing definition')
    models = docs['mdlDyna.inc']['records']
    references = [row['object_id'] for row in models]
    if len(references) != len(set(references)):
        raise ValueError('Duplicate model object association')
    for ref in references:
        if not ref.isdecimal() and len(definitions.get(ref, ())) != 1:
            raise ValueError(f'Unresolved model object association {ref}')
    packs = docs['propPackItem.inc']['records']
    if len({p['numeric_id'] for p in packs}) != len(packs):
        raise ValueError('Duplicate PackItem ID')
    for pack in packs:
        if pack['numeric_id'] not in item_numbers:
            raise ValueError(f"Unknown pack item ID {pack['numeric_id']}")
        if len(pack['items']) > 16:
            raise ValueError('Pack exceeds engine MAX_ITEM_PER_PACK')
        for part in pack['items']:
            if part['item_id'] not in item_ids or part['quantity'] <= 0:
                raise ValueError(f"Unresolved or invalid pack entry {part['item_id']}")
    return stats
