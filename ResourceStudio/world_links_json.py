"""Read-only, source-backed World.inc and world asset JSON view."""
from __future__ import annotations

import argparse
import collections
import json
import re
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
sys.path.insert(0, str(ROOT))
from Tools import legacy_resources as legacy

DEFINE = re.compile(r'^\s*#define\s+(WI_[A-Za-z0-9_]+)\s+(0[xX][0-9A-Fa-f]+|[0-9]+)\b')
WORLD = re.compile(r'^\s*(WI_[A-Za-z0-9_]+)\s+"([^"\r\n]+)"\s*$')
TITLE = re.compile(r'\b(WI_[A-Za-z0-9_]+)\s+SetTitle\s*\((.*?)\)\s*;', re.S)
LANG = re.compile(r'\b(LANG_[A-Za-z]+)\s*,\s*"((?:[^"\\]|\\.)*)"')
WLD_FIELDS = {'size', 'ambient', 'bgColor', 'camera', 'revival', 'indoor', 'fly', 'bgm', 'pkmode'}


def envelope(raw: bytes, name: str) -> dict:
    content, encoding, bom = legacy.decode(raw)
    doc = {'schema': 'flyff-world-source-text-v1', 'path': name,
           'source_sha256': legacy.digest(raw), 'encoding': encoding,
           'bom_hex': bom, 'lines': [[body, eol] for body, eol in legacy.physical(content)]}
    if restore(doc) != raw:
        raise ValueError(f'{name} failed exact-byte roundtrip')
    return doc


def restore(doc: dict) -> bytes:
    raw = bytes.fromhex(doc['bom_hex']) + ''.join(body + eol for body, eol in doc['lines']).encode(doc['encoding'])
    if legacy.digest(raw) != doc['source_sha256']:
        raise ValueError('Source hash mismatch')
    return raw


def definitions(raw: bytes) -> dict[str, int]:
    content, _, _ = legacy.decode(raw)
    found = {}
    for line in legacy.mask_comments(content).splitlines():
        match = DEFINE.match(line)
        if match:
            symbol, token = match.groups()
            number = int(token, 0)
            if symbol in found:
                raise ValueError(f'Duplicate world symbol {symbol}')
            found[symbol] = number
    return found


def parse_worlds(raw: bytes, ids: dict[str, int]) -> list[dict]:
    content, _, _ = legacy.decode(raw)
    clean = legacy.mask_comments(content)
    titles = collections.defaultdict(dict)
    for match in TITLE.finditer(clean):
        symbol, body = match.groups()
        if titles[symbol]:
            raise ValueError(f'Duplicate world title {symbol}')
        titles[symbol] = dict(LANG.findall(body))
    rows, seen_ids, seen_symbols = [], set(), set()
    for line_number, line in enumerate(clean.splitlines(), 1):
        match = WORLD.match(line.split('//', 1)[0])
        if not match:
            continue
        symbol, folder = match.groups()
        if symbol not in ids:
            raise ValueError(f'Undefined world symbol {symbol}')
        if symbol in seen_symbols or ids[symbol] in seen_ids:
            raise ValueError(f'Duplicate world registration {symbol}')
        if '/' in folder or '\\' in folder or folder in ('.', '..'):
            raise ValueError(f'Invalid world folder {folder}')
        seen_symbols.add(symbol); seen_ids.add(ids[symbol])
        rows.append({'symbol': symbol, 'world_id': ids[symbol], 'folder': folder,
                     'line': line_number, 'titles': titles.get(symbol, {}),
                     'expected_world_script': f'World/{folder}/{folder}.wld'})
    unknown_titles = sorted(set(titles) - seen_symbols)
    if unknown_titles:
        raise ValueError(f'Titles without world registrations: {unknown_titles}')
    return rows


def parse_wld(raw: bytes) -> dict:
    content, _, _ = legacy.decode(raw)
    fields, unknown = [], []
    for number, line in enumerate(content.splitlines(), 1):
        stripped = line.split('//', 1)[0].strip()
        if not stripped:
            continue
        key, _, value = stripped.partition(' ')
        record = {'line': number, 'token': key, 'source_value': value.strip()}
        (fields if key in WLD_FIELDS else unknown).append(record)
    return {'known_loader_tokens': fields, 'uncharacterized_tokens': unknown}


def inspect(world_source: Path, define_source: Path, manifest_path: Path) -> dict:
    world_raw, define_raw = world_source.read_bytes(), define_source.read_bytes()
    rows = parse_worlds(world_raw, definitions(define_raw))
    manifest_raw = manifest_path.read_bytes()
    manifest = json.loads(manifest_raw)
    if manifest.get('schema') != 'flyff-binary-asset-metadata-v1' or manifest.get('catalog_drift'):
        raise ValueError('Unverified or stale binary asset manifest')
    locations = collections.defaultdict(lambda: collections.defaultdict(list))
    for sha, item in manifest['assets'].items():
        if item['family'] != 'world':
            continue
        for side, path in item['locations']:
            locations[path.casefold()][sha].append([side, path])
    for row in rows:
        key = row['expected_world_script'].casefold()
        matches = locations.get(key, {})
        row['world_script_state'] = 'missing' if not matches else 'resolved' if len(matches) == 1 else 'ambiguous'
        row['world_script_candidates'] = [{'sha256': sha, 'locations': locs} for sha, locs in sorted(matches.items())]
        row['world_script_sides'] = sorted({side for locs in matches.values() for side, _ in locs})
        prefix = f"world/{row['folder'].casefold()}/"
        siblings = []
        for path, hashes in locations.items():
            if path.startswith(prefix) and Path(path).suffix in {'.lnd', '.dyo', '.rgn'}:
                siblings.append({'path': next(iter(hashes.values()))[0][1],
                                 'extension': Path(path).suffix,
                                 'content_hashes': sorted(hashes),
                                 'sides': sorted({side for locs in hashes.values() for side, _ in locs})})
        row['directory_assets'] = sorted(siblings, key=lambda x: x['path'].casefold())
        row['directory_asset_counts'] = dict(collections.Counter(x['extension'] for x in siblings))
    return {'schema': 'flyff-world-links-v1', 'source_sha256': legacy.digest(world_raw),
            'define_world_sha256': legacy.digest(define_raw),
            'asset_manifest_sha256': legacy.digest(manifest_raw),
            'counts': {'worlds': len(rows),
                       'resolved_world_scripts': sum(x['world_script_state'] == 'resolved' for x in rows),
                       'missing_world_scripts': sum(x['world_script_state'] == 'missing' for x in rows),
                       'ambiguous_world_scripts': sum(x['world_script_state'] == 'ambiguous' for x in rows)},
            'loader_evidence': {'registry': 'GameSource/Program/_Common/worldmng.cpp:CWorldMng::LoadScript',
                                'world_script': 'GameSource/Program/_Common/worldfile.cpp:CWorld::Load',
                                'object_and_region': 'GameSource/Program/_Common/worldfile.cpp:LoadObject/LoadRegion',
                                'terrain_tiles': 'GameSource/Program/_Common/worldfile.cpp:LoadLand/LoadLandAttr'},
            'limits': ['Directory assets are associated by world folder, not asserted as unconditional loader references.',
                       'Terrain tiles use runtime dimensions and loading conditions; this view does not assert every tile is loaded.',
                       'The binary asset manifest covers the copied QA runtime, not every historical source or live installation.',
                       'World script tokens are reported from source text; runtime conditionals and rendering are not validated.'],
            'worlds': rows}


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument('--world-source', type=Path, default=ROOT / 'GameSource/resource/World.inc')
    parser.add_argument('--define-source', type=Path, default=ROOT / 'GameSource/resource/defineWorld.h')
    parser.add_argument('--assets', type=Path, default=HERE / 'Json/BINARY-ASSET-METADATA-2026-12-03.json')
    parser.add_argument('--output', type=Path, default=HERE / 'Json')
    args = parser.parse_args()
    report = inspect(args.world_source, args.define_source, args.assets)
    args.output.mkdir(parents=True, exist_ok=True)
    for path in (args.world_source, args.define_source):
        name = path.name
        (args.output / f'{name}.source.json').write_text(json.dumps(envelope(path.read_bytes(), name), ensure_ascii=False, separators=(',', ':')), encoding='utf-8')
    (args.output / 'World.inc.links.json').write_text(json.dumps(report, ensure_ascii=False, separators=(',', ':')), encoding='utf-8')
    print(json.dumps(report['counts'], sort_keys=True))


if __name__ == '__main__':
    main()
