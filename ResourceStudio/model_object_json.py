"""Read-only mdlObj.inc JSON view with source-backed model asset links."""
from __future__ import annotations

import argparse
import collections
import json
import re
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))
from Tools import legacy_resources as legacy

TOKEN = re.compile(r'"(?:[^"\\]|\\.)*"|[^\s]+')
DEFINE = re.compile(r'^\s*#define\s+(OI_[A-Za-z0-9_]+)\s+(0[xX][0-9A-Fa-f]+|[0-9]+)\b')
FIELDS = ('name', 'object_id', 'model_type', 'part', 'fly', 'distant', 'pick',
          'scale', 'transparent', 'shadow', 'texture_ex', 'render_option')


def envelope(raw: bytes) -> dict:
    text, encoding, bom = legacy.decode(raw)
    doc = {'schema': 'flyff-mdlobj-source-text-v1', 'path': 'mdlObj.inc',
           'source_sha256': legacy.digest(raw), 'encoding': encoding, 'bom_hex': bom,
           'lines': [[body, eol] for body, eol in legacy.physical(text)]}
    if restore(doc) != raw:
        raise ValueError('mdlObj.inc failed exact-byte JSON round-trip')
    return doc


def restore(doc: dict) -> bytes:
    raw = bytes.fromhex(doc['bom_hex']) + ''.join(body + eol for body, eol in doc['lines']).encode(doc['encoding'])
    if legacy.digest(raw) != doc['source_sha256']:
        raise ValueError('Model source hash mismatch')
    return raw


def _unquote(token: str) -> str:
    return token[1:-1] if token.startswith('"') and token.endswith('"') else token


def _definitions(raw: bytes) -> dict[str, int]:
    text, _, _ = legacy.decode(raw)
    result = {}
    for line in legacy.mask_comments(text).splitlines():
        match = DEFINE.match(line)
        if match:
            name, value = match.groups()
            number = int(value, 16 if value.lower().startswith('0x') else 10)
            if name in result and result[name] != number:
                raise ValueError(f'Duplicate object definition {name}')
            result[name] = number
    return result


def parse(raw: bytes, definitions: dict[str, int]) -> dict:
    source = envelope(raw)
    text, _, _ = legacy.decode(raw)
    groups, pending, records, unknown = [], None, [], []
    for number, raw_line in enumerate(text.splitlines(), 1):
        line = raw_line.split('//', 1)[0].strip()
        if not line:
            continue
        if line == '{':
            if pending is None:
                raise ValueError(f'Unexpected opening brace at mdlObj.inc:{number}')
            groups.append(pending); pending = None
            continue
        if line == '}':
            if not groups:
                raise ValueError(f'Unexpected closing brace at mdlObj.inc:{number}')
            groups.pop(); pending = None
            continue
        tokens = TOKEN.findall(line)
        if not tokens or not tokens[0].startswith('"'):
            unknown.append(number); continue
        if len(tokens) >= 3 and tokens[2].startswith('MODELTYPE_'):
            if len(tokens) != len(FIELDS):
                raise ValueError(f'Unexpected model row width at mdlObj.inc:{number}: {len(tokens)}')
            cells = dict(zip(FIELDS, tokens))
            object_id = int(tokens[1]) if tokens[1].isdigit() else definitions.get(tokens[1])
            row = {'name': _unquote(tokens[0]), 'object_id_token': tokens[1],
                   'object_id': object_id, 'model_type': tokens[2],
                   'part': _unquote(tokens[3]), 'line': number,
                   'group_path': [group['name'] for group in groups if group['kind'] == 'group'],
                   'source_fields': cells, 'motions': []}
            records.append(row)
            pending = {'kind': 'motions', 'name': row['name'], 'record': row}
            continue
        if groups and groups[-1]['kind'] == 'motions' and len(tokens) == 2:
            if not tokens[1].isdigit():
                unknown.append(number); continue
            groups[-1]['record']['motions'].append({'name': _unquote(tokens[0]),
                                                    'motion_id': int(tokens[1]), 'line': number})
            pending = None
            continue
        if len(tokens) in (1, 2):
            pending = {'kind': 'group', 'name': _unquote(tokens[0]),
                       'type_token': tokens[1] if len(tokens) == 2 else None}
            continue
        unknown.append(number)
    if groups:
        raise ValueError('Unclosed mdlObj.inc group')
    if unknown:
        raise ValueError(f'Unparsed mdlObj.inc lines: {unknown[:10]}')
    return {'schema': 'flyff-mdlobj-tree-v1', 'source_sha256': source['source_sha256'],
            'records': records}


def inspect(source: Path, define_obj: Path, asset_manifest: Path) -> dict:
    raw = Path(source).read_bytes()
    definitions = _definitions(Path(define_obj).read_bytes())
    tree = parse(raw, definitions)
    assets = json.loads(Path(asset_manifest).read_text(encoding='utf-8'))
    if assets.get('schema') != 'flyff-binary-asset-metadata-v1' or assets.get('catalog_drift'):
        raise ValueError('Unverified or stale asset manifest')
    model_assets = collections.defaultdict(lambda: collections.defaultdict(list))
    for sha, entry in assets['assets'].items():
        if entry['family'] != 'model or animation':
            continue
        for side, location in entry['locations']:
            model_assets[Path(location).name.casefold()][sha].append([side, location])
    for row in tree['records']:
        if row['model_type'] == 'MODELTYPE_SFX':
            row['expected_asset'] = None
            row['asset_state'] = 'sfx_script_unverified'
            row['asset_candidates'] = []
            continue
        expected = 'obj_' + row['name'] + '.o3d'
        matches = model_assets[expected.casefold()]
        row['expected_asset'] = expected
        row['asset_state'] = 'missing' if not matches else 'resolved' if len(matches) == 1 else 'ambiguous'
        row['asset_candidates'] = [{'sha256': sha, 'locations': locations}
                                   for sha, locations in sorted(matches.items())]
        row['asset_sides'] = sorted({side for locations in matches.values() for side, _ in locations})
    records = tree['records']
    by_id = collections.defaultdict(list)
    for row in records:
        if row['object_id'] is not None:
            by_id[row['object_id']].append(row['name'])
    collisions = [{'object_id': n, 'names': names} for n, names in sorted(by_id.items()) if len(names) > 1]
    return {'schema': 'flyff-mdlobj-linked-v1',
            'source_sha256': tree['source_sha256'],
            'define_obj_sha256': legacy.digest(Path(define_obj).read_bytes()),
            'asset_manifest_sha256': legacy.digest(Path(asset_manifest).read_bytes()),
            'counts': {'models': len(records), 'resolved_assets': sum(r['asset_state'] == 'resolved' for r in records),
                       'missing_assets': sum(r['asset_state'] == 'missing' for r in records),
                       'ambiguous_assets': sum(r['asset_state'] == 'ambiguous' for r in records),
                       'sfx_script_unverified': sum(r['asset_state'] == 'sfx_script_unverified' for r in records),
                       'client_missing_assets': sum(r['model_type'] != 'MODELTYPE_SFX' and 'client' not in r['asset_sides'] for r in records),
                       'server_missing_assets': sum(r['model_type'] != 'MODELTYPE_SFX' and 'server' not in r['asset_sides'] for r in records),
                       'unresolved_object_ids': sum(r['object_id'] is None for r in records),
                       'duplicate_object_ids': len(collisions)},
            'duplicate_object_ids': collisions,
            'limits': ['The native MakeModelName prefix/extension is checked for Obj mesh rows; playback/rendering is not.',
                       'SFX model names use a different loader path and remain unverified here.',
                       'Field meanings follow ModelMng.cpp:479-638; edits need native loader and client checks.'],
            'records': records}


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument('--source', type=Path, default=ROOT / 'GameSource/resource/mdlObj.inc')
    parser.add_argument('--define-obj', type=Path, default=ROOT / 'GameSource/resource/defineObj.h')
    parser.add_argument('--assets', type=Path, default=HERE / 'Json/BINARY-ASSET-METADATA-2026-12-03.json')
    parser.add_argument('--output', type=Path, default=HERE / 'Json')
    args = parser.parse_args()
    report = inspect(args.source, args.define_obj, args.assets)
    args.output.mkdir(parents=True, exist_ok=True)
    (args.output / 'mdlObj.inc.source.json').write_text(json.dumps(envelope(args.source.read_bytes()), ensure_ascii=False, separators=(',', ':')), encoding='utf-8')
    (args.output / 'mdlObj.inc.links.json').write_text(json.dumps(report, ensure_ascii=False, separators=(',', ':')), encoding='utf-8')
    print(json.dumps(report['counts'], sort_keys=True))


if __name__ == '__main__':
    main()
