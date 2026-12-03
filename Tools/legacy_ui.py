"""Lossless semantic JSON for v5 window resources and their ID headers.

The source ledger is retained for exact export. `applets` and `definitions`
are named browser records derived from active source lines.
"""

from __future__ import annotations

import hashlib
import re
from pathlib import Path

import legacy_resources as core

FILES = ('resdata.inc', 'ResData.h', 'WndStyle.h')
VERSION = 1
DEFINE = re.compile(r'^\s*#define\s+([A-Za-z_]\w*)\s+(0[xX][0-9A-Fa-f]+|\d+)\b')
APPLET = re.compile(r'^(APP_[A-Za-z0-9_]+)\s+"([^"]*)"\s+(-?\d+)\s+(\d+)\s+(\d+)\s+(\S+)\s+(\S+)')
CONTROL = re.compile(r'^\s+(WTYPE_[A-Za-z0-9_]+)\s+(WIDC_[A-Za-z0-9_]+)\s+"([^"]*)"\s+(-?\d+)\s+(-?\d+)\s+(-?\d+)\s+(-?\d+)\s+(-?\d+)\s+(\S+)')
ENGLISH = re.compile(r'^\s*LANG_ENG(?:\s+(.*))?$')


def _active_lines(rows: list[dict]) -> list[str]:
    text = ''.join(row['text'] + row['eol'] for row in rows)
    masked = core.physical(core.mask_comments(text))
    if len(masked) != len(rows):
        raise ValueError('UI comment masking changed line count')
    return [body for body, _ in masked]


def _english(lines: list[str], start: int, stop: int) -> list[str]:
    values = []
    for body in lines[start:stop]:
        m = ENGLISH.match(body)
        if m:
            values.append((m.group(1) or '').strip())
    return values


def semantic(name: str, rows: list[dict]) -> dict:
    active = _active_lines(rows)
    if name != 'resdata.inc':
        defs = []
        for row, body in zip(rows, active):
            m = DEFINE.match(body)
            if m:
                number = int(m.group(2), 16 if m.group(2).lower().startswith('0x') else 10)
                defs.append({'record_key': f"{m.group(1)}@{row['line']}",
                             'id': m.group(1), 'numeric_id': number, 'line': row['line']})
        return {'definitions': defs}
    headers = []
    for i, body in enumerate(active):
        app = APPLET.match(body)
        ctl = CONTROL.match(body)
        if app:
            headers.append((i, 'applet', app))
        elif ctl:
            headers.append((i, 'control', ctl))
    applets = []
    current = None
    for n, (i, kind, match) in enumerate(headers):
        stop = headers[n + 1][0] if n + 1 < len(headers) else len(rows)
        labels = _english(active, i + 1, stop)
        line = i + 1
        if kind == 'applet':
            current = {'record_key': f'{match.group(1)}@{line}',
                       'id': match.group(1), 'image': match.group(2),
                       'width': int(match.group(4)), 'height': int(match.group(5)),
                       'style': match.group(6), 'title_eng': labels[0] if labels else '',
                       'help_eng': labels[1] if len(labels) > 1 else '',
                       'line': line, 'controls': []}
            applets.append(current)
        else:
            if current is None:
                raise ValueError(f'Control outside applet at line {line}')
            current['controls'].append({
                'record_key': f'{match.group(2)}@{line}',
                'type': match.group(1), 'id': match.group(2),
                'image': match.group(3), 'x1': int(match.group(5)),
                'y1': int(match.group(6)), 'x2': int(match.group(7)),
                'y2': int(match.group(8)), 'style': match.group(9),
                'title_eng': labels[0] if labels else '',
                'tooltip_eng': labels[1] if len(labels) > 1 else '',
                'line': line})
    return {'applets': applets}


def parse(name: str, raw: bytes) -> dict:
    if name not in FILES:
        raise ValueError('Unsupported UI resource')
    text, encoding, bom = core.decode(raw)
    rows = [{'line': i, 'text': body, 'eol': eol}
            for i, (body, eol) in enumerate(core.physical(text), 1)]
    if not rows:
        raise ValueError('Empty UI resource')
    doc = {'schema_version': VERSION, 'resource': name,
           'source_sha256': hashlib.sha256(raw).hexdigest(),
           'encoding': encoding, 'bom_hex': bom, 'rows': rows,
           **semantic(name, rows)}
    validate(doc)
    return doc


def raw_bytes(doc: dict) -> bytes:
    text = ''.join(row['text'] + row['eol'] for row in doc['rows'])
    return bytes.fromhex(doc['bom_hex']) + text.encode(doc['encoding'])


def validate(doc: dict) -> dict:
    if doc.get('schema_version') != VERSION or doc.get('resource') not in FILES:
        raise ValueError('Invalid UI schema or resource')
    if doc.get('encoding') not in ('utf-8', 'utf-16-le', 'utf-16-be', 'latin-1'):
        raise ValueError('Invalid UI encoding')
    if doc.get('bom_hex') not in ('', 'fffe', 'feff', 'efbbbf'):
        raise ValueError('Invalid UI BOM')
    rows = doc.get('rows')
    if not isinstance(rows, list) or not rows:
        raise ValueError('Missing UI source ledger')
    for i, row in enumerate(rows, 1):
        if row.get('line') != i or not isinstance(row.get('text'), str):
            raise ValueError('UI source line order changed')
        if any(c in row['text'] for c in '\r\n') or row.get('eol') not in ('', '\r', '\n', '\r\n'):
            raise ValueError('Invalid UI physical line')
        if i < len(rows) and not row['eol']:
            raise ValueError('Missing UI line ending')
    current = hashlib.sha256(raw_bytes(doc)).hexdigest()
    if current != doc.get('edited_sha256', doc.get('source_sha256')):
        raise ValueError('UI source bytes changed without a staged edit')
    expected = semantic(doc['resource'], rows)
    for key, value in expected.items():
        if doc.get(key) != value:
            raise ValueError(f'UI {key} differs from source')
    return {'applets': len(expected.get('applets', [])),
            'controls': sum(len(a['controls']) for a in expected.get('applets', [])),
            'definitions': len(expected.get('definitions', []))}


def export(doc: dict) -> bytes:
    validate(doc)
    return raw_bytes(doc)


def require_baseline(base: dict, staged: dict) -> None:
    validate(base)
    validate(staged)
    if base['resource'] != staged['resource'] or base['source_sha256'] != staged['source_sha256']:
        raise ValueError('UI staged JSON does not match this baseline')
    changed = [i for i, (a, b) in enumerate(zip(base['rows'], staged['rows'])) if a != b]
    if len(base['rows']) != len(staged['rows']) or len(changed) > 1:
        raise ValueError('UI edit must change at most one physical line')
    for i in changed:
        if base['rows'][i]['eol'] != staged['rows'][i]['eol']:
            raise ValueError('UI line ending changed')
        old = base['rows'][i]['text']
        new = staged['rows'][i]['text']
        old_match = APPLET.match(old) or CONTROL.match(old)
        new_match = APPLET.match(new) or CONTROL.match(new)
        if old_match is None or new_match is None or old_match.re != new_match.re:
            raise ValueError('UI edit must stay within a layout header')
        editable = {2, 4, 5} if old_match.re is APPLET else {3, 5, 6, 7, 8}
        diffs = [g for g in range(1, old_match.lastindex + 1)
                 if old_match.group(g) != new_match.group(g)]
        if len(diffs) != 1 or diffs[0] not in editable:
            raise ValueError('UI edit changed unsupported header fields')
        spans = old_match.span(diffs[0]), new_match.span(diffs[0])
        if old[:spans[0][0]] != new[:spans[1][0]] or old[spans[0][1]:] != new[spans[1][1]:]:
            raise ValueError('UI edit changed surrounding source text')


def staged_edit(base: dict, record_key: str, field: str, value: str,
                available_images: set[str]) -> dict:
    """Return a single-line staged UI edit; the baseline stays untouched."""
    import copy
    validate(base)
    if base['resource'] != 'resdata.inc':
        raise ValueError('Only resdata.inc records are editable')
    candidates = [a for a in base['applets'] if a['record_key'] == record_key]
    candidates += [c for a in base['applets'] for c in a['controls']
                   if c['record_key'] == record_key]
    if len(candidates) != 1:
        raise ValueError('Unknown or ambiguous UI record')
    record = candidates[0]
    applet = 'controls' in record
    allowed = {'image', 'width', 'height'} if applet else {'image', 'x1', 'y1', 'x2', 'y2'}
    if field not in allowed:
        raise ValueError('Unsupported UI field edit')
    if field == 'image':
        if '"' in value or '\r' in value or '\n' in value or '/' in value or '\\' in value:
            raise ValueError('Invalid UI image name')
        if value and value.lower() not in available_images:
            raise ValueError('UI image does not exist in resource tree')
    else:
        number = int(value)
        if not -32768 <= number <= 32767 or (field in ('width', 'height') and number <= 0):
            raise ValueError('UI geometry out of range')
        value = str(number)
    doc = copy.deepcopy(base)
    row = doc['rows'][record['line'] - 1]
    pattern = APPLET if applet else CONTROL
    match = pattern.match(row['text'])
    if match is None:
        raise ValueError('UI source header disappeared')
    groups = {'image': 2, 'width': 4, 'height': 5} if applet else {
        'image': 3, 'x1': 5, 'y1': 6, 'x2': 7, 'y2': 8}
    group = groups[field]
    row['text'] = row['text'][:match.start(group)] + value + row['text'][match.end(group):]
    doc.update(semantic('resdata.inc', doc['rows']))
    doc['edited_sha256'] = hashlib.sha256(raw_bytes(doc)).hexdigest()
    require_baseline(base, doc)
    return doc


def import_directory(source: Path) -> dict[str, dict]:
    return {name: parse(name, (source / name).read_bytes()) for name in FILES}


def compact_view(doc: dict) -> dict:
    """Readable Studio index; immutable source bytes live in a named sidecar."""
    counts = validate(doc)
    return {'schema_version': VERSION, 'resource': doc['resource'],
            'source_sha256': doc['source_sha256'],
            'source_sidecar': doc['resource'] + '.source',
            'encoding': doc['encoding'], 'counts': counts,
            'records': doc.get('applets', doc.get('definitions', []))}


def from_compact(view: dict, sidecar: bytes) -> dict:
    if hashlib.sha256(sidecar).hexdigest() != view.get('source_sha256'):
        raise ValueError('UI compact source sidecar hash mismatch')
    doc = parse(view['resource'], sidecar)
    if compact_view(doc) != view:
        raise ValueError('UI compact records differ from immutable source')
    return doc


def reference_report(docs: dict[str, dict], resource_root: Path) -> dict:
    app_ids = {r['id'] for r in docs['ResData.h']['definitions']}
    styles = {r['id'] for r in docs['WndStyle.h']['definitions']}
    applets = docs['resdata.inc']['applets']
    ui_images = {a['image'] for a in applets if a['image']}
    ui_images.update(c['image'] for a in applets for c in a['controls'] if c['image'])
    existing = {p.name.lower() for p in resource_root.rglob('*') if p.is_file()}
    return {'unresolved_applet_ids': sorted({a['id'] for a in applets if a['id'] not in app_ids}),
            'unresolved_control_ids': sorted({c['id'] for a in applets for c in a['controls']
                                              if c['id'] not in app_ids}),
            'missing_images': sorted(image for image in ui_images if Path(image).name.lower() not in existing),
            'style_definitions': len(styles)}
