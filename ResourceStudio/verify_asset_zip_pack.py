"""Read-only full shard and decompressed-blob verification for an asset ZIP pack."""
from __future__ import annotations

import argparse
import hashlib
import json
import zipfile
from pathlib import Path


def sha(path: Path) -> str:
    h = hashlib.sha256()
    with path.open('rb') as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b''):
            h.update(block)
    return h.hexdigest()


def verify(package: Path) -> dict:
    union_bytes = (package / 'asset-union.json').read_bytes()
    union = json.loads(union_bytes)
    index = json.loads((package / 'pack-index.json').read_text(encoding='utf-8'))
    if union.get('schema') != 'flyff-asset-union-lfs-plan-v1' or index.get('schema') != 'flyff-asset-sharded-zip-v1':
        raise ValueError('Unsupported pack schemas')
    if hashlib.sha256(union_bytes).hexdigest() != index['union_sha256']:
        raise ValueError('Union manifest hash mismatch')
    rows = {row['name']: row for row in index['shards']}
    if set(rows) != {f'assets-{i:x}.zip' for i in range(16)}:
        raise ValueError('Expected exactly 16 shards')
    count = 0
    size = 0
    for prefix in '0123456789abcdef':
        row = rows[f'assets-{prefix}.zip']
        path = package / row['name']
        if path.stat().st_size != row['bytes'] or sha(path) != row['sha256']:
            raise ValueError(f'Shard hash mismatch: {row["name"]}')
        expected = {f'sha256/{d}.bin': d for d in union['blobs'] if d.startswith(prefix)}
        if row['blobs'] != len(expected) or row['uncompressed_bytes'] != sum(union['blobs'][d]['bytes'] for d in expected.values()):
            raise ValueError(f'Shard index totals mismatch: {row["name"]}')
        with zipfile.ZipFile(path) as archive:
            if set(archive.namelist()) != set(expected):
                raise ValueError(f'Shard membership mismatch: {row["name"]}')
            for name, digest in expected.items():
                h = hashlib.sha256()
                length = 0
                with archive.open(name) as stream:
                    for block in iter(lambda: stream.read(1024 * 1024), b''):
                        h.update(block)
                        length += len(block)
                if h.hexdigest() != digest or length != union['blobs'][digest]['bytes']:
                    raise ValueError(f'Decompressed blob mismatch: {digest}')
                count += 1
                size += length
    if count != union['unique_blobs'] or size != union['unique_blob_bytes']:
        raise ValueError('Full union totals mismatch')
    return {
        'shards': 16, 'blobs': count, 'uncompressed_bytes': size,
        'compressed_bytes': sum(row['bytes'] for row in rows.values()),
        'union_sha256': index['union_sha256'],
        'profile_labels': sorted({label.split('/', 1)[0] for info in union['blobs'].values() for label, _ in info['locations']}),
    }


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('package', type=Path)
    args = parser.parse_args()
    print(json.dumps(verify(args.package.resolve()), separators=(',', ':')))
