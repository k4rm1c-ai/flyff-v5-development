"""Read-only JSON link view for defineSound.h, sound.inc, and audio assets."""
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

DEFINE = re.compile(r'^\s*#define\s+((?:SND|VOC)_[A-Za-z0-9_]+)\s+(0[xX][0-9A-Fa-f]+|[0-9]+)\b')
SCRIPT = re.compile(r'^\s*((?:SND|VOC|BGM)_[A-Za-z0-9_]+)\s+"([^"\r\n]*)"')


def envelope(raw: bytes, name: str) -> dict:
    text, encoding, bom = legacy.decode(raw)
    result = {'schema': 'flyff-sound-source-text-v1', 'path': name,
              'source_sha256': legacy.digest(raw), 'encoding': encoding,
              'bom_hex': bom, 'lines': [[body, ending] for body, ending in legacy.physical(text)]}
    if restore(result) != raw:
        raise ValueError(f'{name} failed JSON round-trip')
    return result


def restore(doc: dict) -> bytes:
    text = ''.join(body + eol for body, eol in doc['lines'])
    raw = bytes.fromhex(doc['bom_hex']) + text.encode(doc['encoding'])
    if legacy.digest(raw) != doc['source_sha256']:
        raise ValueError('Source hash mismatch')
    return raw


def parse_defines(raw: bytes) -> list[dict]:
    text, _, _ = legacy.decode(raw)
    active = legacy.mask_comments(text).splitlines()
    result = []
    for line, content in enumerate(active, 1):
        match = DEFINE.match(content)
        if match:
            symbol, value = match.groups()
            result.append({'symbol': symbol,
                           'numeric_id': int(value, 16 if value.lower().startswith('0x') else 10),
                           'line': line})
    if len({x['symbol'] for x in result}) != len(result):
        raise ValueError('Duplicate sound define symbol')
    return result


def parse_script(raw: bytes) -> tuple[list[dict], list[int]]:
    text, _, _ = legacy.decode(raw)
    active = legacy.mask_comments(text).splitlines()
    rows, unparsed = [], []
    for line, content in enumerate(active, 1):
        stripped = content.strip()
        if not stripped or stripped.startswith('//'):
            continue
        match = SCRIPT.match(content)
        if match:
            symbol, filename = match.groups()
            rows.append({'symbol': symbol, 'filename': filename, 'line': line})
        else:
            unparsed.append(line)
    if len({x['symbol'] for x in rows}) != len(rows):
        raise ValueError('Duplicate sound script symbol')
    return rows, unparsed


def inspect(define_path: Path, script_path: Path, asset_manifest: Path) -> dict:
    define_raw, script_raw = Path(define_path).read_bytes(), Path(script_path).read_bytes()
    envelope(define_raw, 'defineSound.h')
    envelope(script_raw, 'sound.inc')
    definitions = parse_defines(define_raw)
    script, unparsed = parse_script(script_raw)
    by_symbol = {row['symbol']: row for row in definitions}
    by_number = collections.defaultdict(list)
    for row in definitions:
        by_number[row['numeric_id']].append(row['symbol'])
    assets = json.loads(Path(asset_manifest).read_text(encoding='utf-8'))
    if assets.get('schema') != 'flyff-binary-asset-metadata-v1' or assets.get('catalog_drift'):
        raise ValueError('Unverified or stale asset manifest')
    audio = collections.defaultdict(lambda: collections.defaultdict(list))
    for sha, asset in assets['assets'].items():
        if asset['family'] != 'audio':
            continue
        for side, location in asset['locations']:
            if side == 'client':
                audio[Path(location).name.casefold()][sha].append(location)
    records = []
    for row in script:
        symbol, filename = row['symbol'], row['filename']
        matches = audio[Path(filename).name.casefold()] if filename else {}
        if not filename:
            state = 'disabled'
        elif len(matches) == 0:
            state = 'missing'
        elif len(matches) == 1:
            state = 'resolved'
        else:
            state = 'ambiguous'
        records.append({**row, 'numeric_id': by_symbol.get(symbol, {}).get('numeric_id'),
                        'define_line': by_symbol.get(symbol, {}).get('line'),
                        'asset_state': state,
                        'asset_candidates': [{'sha256': sha, 'locations': paths}
                                             for sha, paths in sorted(matches.items())]})
    scripted = {x['symbol'] for x in script}
    collisions = [{'numeric_id': number, 'symbols': sorted(names)}
                  for number, names in sorted(by_number.items()) if len(names) > 1]
    return {
        'schema': 'flyff-linked-sound-json-v1',
        'scope': 'copied QA client sound script and B238 source defines; filename-only audio links',
        'sources': {'defineSound.h': {'sha256': legacy.digest(define_raw), 'bytes': len(define_raw)},
                    'sound.inc': {'sha256': legacy.digest(script_raw), 'bytes': len(script_raw)},
                    'binary_asset_manifest': {'sha256': legacy.digest(Path(asset_manifest).read_bytes())}},
        'counts': {'defines': len(definitions), 'script_rows': len(script),
                   'missing_define': sum(x['numeric_id'] is None and x['symbol'].startswith(('SND_', 'VOC_')) for x in records),
                   'define_without_script': len(set(by_symbol) - scripted),
                   'resolved_audio': sum(x['asset_state'] == 'resolved' for x in records),
                   'missing_audio': sum(x['asset_state'] == 'missing' for x in records),
                   'ambiguous_audio': sum(x['asset_state'] == 'ambiguous' for x in records),
                   'disabled_audio': sum(x['asset_state'] == 'disabled' for x in records),
                   'unparsed_script_lines': len(unparsed),
                   'numeric_define_collisions': len(collisions)},
        'numeric_define_collisions': collisions,
        'define_without_script': sorted(set(by_symbol) - scripted),
        'unparsed_script_lines': unparsed,
        'limits': ['Filename matching does not prove a sound plays; audio decoding and native loader QA remain.',
                   'A duplicate numeric define may be a legacy alias or an ID collision; no value is changed here.'],
        'records': records,
    }


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument('--define', type=Path, default=ROOT / 'GameSource/resource/defineSound.h')
    parser.add_argument('--script', type=Path, required=True)
    parser.add_argument('--asset-manifest', type=Path, default=HERE / 'Json/BINARY-ASSET-METADATA-2026-12-03.json')
    parser.add_argument('--output', type=Path, default=HERE / 'Json/SOUND-LINKS.json')
    args = parser.parse_args()
    report = inspect(args.define, args.script, args.asset_manifest)
    args.output.write_text(json.dumps(report, ensure_ascii=False, separators=(',', ':')), encoding='utf-8')
    (HERE / 'Json/defineSound.h.json').write_text(json.dumps(envelope(args.define.read_bytes(), 'defineSound.h'), ensure_ascii=False, separators=(',', ':')), encoding='utf-8')
    (HERE / 'Json/sound.inc.json').write_text(json.dumps(envelope(args.script.read_bytes(), 'sound.inc'), ensure_ascii=False, separators=(',', ':')), encoding='utf-8')
    print(json.dumps(report['counts'], sort_keys=True))


if __name__ == '__main__':
    main()
