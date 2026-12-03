"""Compact JSON metadata for binary copied-runtime resource families.

Only hashes, sizes, family, locations and cataloged references are emitted.
No asset bytes are embedded or copied. All current source bytes are rehashed.
"""
from __future__ import annotations

import argparse
import hashlib
import json
from collections import Counter
from pathlib import Path

import studio_profile

HERE = Path(__file__).resolve().parent
FAMILIES = {'image', 'model or animation', 'world', 'audio'}


def sha(path: Path) -> str:
    h = hashlib.sha256()
    with path.open('rb') as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b''):
            h.update(block)
    return h.hexdigest()


def build() -> dict:
    catalog = studio_profile.CATALOG
    runtime = studio_profile.copied_runtime()
    roots = {'client': runtime / 'Client', 'server': runtime / 'Server' / 'Resource'}
    groups: dict[str, dict] = {}
    by_location: dict[tuple[str, str], str] = {}
    family_counts = Counter()
    family_bytes = Counter()
    catalog_drift = []
    for line in (catalog / 'files.jsonl').open(encoding='utf-8'):
        row = json.loads(line)
        if row['family'] not in FAMILIES:
            continue
        side, rel = row['side'], row['path']
        path = roots[side] / rel
        if not path.is_file():
            catalog_drift.append([side, rel, 'missing'])
            continue
        stat = path.stat()
        current = sha(path)
        if stat.st_size != row['bytes'] or current.casefold() != row['sha256'].casefold():
            catalog_drift.append([side, rel, 'changed'])
        entry = groups.setdefault(current, {
            'bytes': stat.st_size, 'family': row['family'],
            'extensions': [], 'locations': [],
        })
        if row['extension'] not in entry['extensions']:
            entry['extensions'].append(row['extension'])
        entry['locations'].append([side, rel])
        by_location[(side, rel.casefold())] = current
        family_counts[row['family']] += 1
        family_bytes[row['family']] += stat.st_size
    refs = []
    unresolved = Counter()
    for line in (catalog / 'references.jsonl').open(encoding='utf-8'):
        row = json.loads(line)
        if row.get('resolution') != 'unique':
            unresolved[row.get('resolution', 'unknown')] += 1
            continue
        side = row['side']
        target = row['matches'][0]
        key = by_location.get((side, target.casefold()))
        if key:
            refs.append([side, row['source'], row['target_token'], key])
    return {
        'schema': 'flyff-binary-asset-metadata-v1',
        'source_catalog_sha256': sha(catalog / 'files.jsonl'),
        'source_references_sha256': sha(catalog / 'references.jsonl'),
        'scope': 'current copied runtime binary assets; metadata only',
        'family_files': dict(sorted(family_counts.items())),
        'family_bytes': dict(sorted(family_bytes.items())),
        'unique_content_hashes': len(groups),
        'catalog_drift': catalog_drift,
        'reference_rows': refs,
        'unresolved_reference_counts': dict(sorted(unresolved.items())),
        'assets': groups,
    }


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--out', type=Path, required=True)
    args = parser.parse_args()
    target = args.out.resolve()
    allowed = (HERE / 'Json').resolve()
    if not target.is_relative_to(allowed) or target.suffix.lower() != '.json':
        raise ValueError('output must be a .json file under this Studio Json directory')
    if target.exists():
        raise FileExistsError(target)
    result = build()
    target.write_text(json.dumps(result, ensure_ascii=False, separators=(',', ':')), encoding='utf-8')
    print(json.dumps({k: v for k, v in result.items() if k not in {'assets', 'reference_rows'}}, separators=(',', ':')))
    print(f'reference_rows={len(result["reference_rows"])} output_bytes={target.stat().st_size}')


if __name__ == '__main__':
    main()
