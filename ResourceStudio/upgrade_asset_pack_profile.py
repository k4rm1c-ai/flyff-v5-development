"""Upgrade a verified two-profile ZIP pack to the byte-identical local profile.

Only the two JSON metadata files are replaced. ZIP bytes are untouched.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import tempfile
from pathlib import Path


def atomic_replace(path: Path, data: bytes) -> None:
    with tempfile.NamedTemporaryFile(dir=path.parent, prefix=path.name + '.tmp-', delete=False) as stream:
        temp = Path(stream.name)
        stream.write(data)
        stream.flush()
        os.fsync(stream.fileno())
    try:
        os.replace(temp, path)
    finally:
        if temp.exists():
            temp.unlink()


def upgrade(package: Path, new_manifest: Path) -> dict:
    union_path = package / 'asset-union.json'
    index_path = package / 'pack-index.json'
    old_bytes = union_path.read_bytes()
    old = json.loads(old_bytes)
    index_bytes = index_path.read_bytes()
    index = json.loads(index_bytes)
    new_bytes = new_manifest.read_bytes()
    new = json.loads(new_bytes)
    if old.get('schema') != 'flyff-asset-union-lfs-plan-v1' or new.get('schema') != old['schema']:
        raise ValueError('Unsupported union schema')
    if index.get('schema') != 'flyff-asset-sharded-zip-v1':
        raise ValueError('Unsupported pack index')
    if hashlib.sha256(old_bytes).hexdigest() != index['union_sha256']:
        raise ValueError('Current package manifest is not pinned')
    if set(old['blobs']) != set(new['blobs']):
        raise ValueError('New manifest changes the content-addressed blob set')
    for digest, info in old['blobs'].items():
        updated = new['blobs'][digest]
        if updated['bytes'] != info['bytes']:
            raise ValueError(f'Blob size changed: {digest}')
        if updated['locations'][:len(info['locations'])] != info['locations']:
            raise ValueError(f'Existing locations changed: {digest}')
        if any(not label.startswith('local/') for label, _ in updated['locations'][len(info['locations']):]):
            raise ValueError(f'Unexpected new profile location: {digest}')
    if new['unique_blobs'] != old['unique_blobs'] or new['unique_blob_bytes'] != old['unique_blob_bytes']:
        raise ValueError('Union blob totals changed')
    if new['counts'].get('local_files') != new['counts'].get('local_same_path_identical_original'):
        raise ValueError('Local assets are not fully identical to original profile')
    new_sha = hashlib.sha256(new_bytes).hexdigest()
    index['union_sha256'] = new_sha
    new_index_bytes = json.dumps(index, ensure_ascii=False, separators=(',', ':')).encode('utf-8')
    try:
        atomic_replace(union_path, new_bytes)
        atomic_replace(index_path, new_index_bytes)
    except Exception:
        atomic_replace(union_path, old_bytes)
        atomic_replace(index_path, index_bytes)
        raise
    return {'old_union_sha256': hashlib.sha256(old_bytes).hexdigest(), 'new_union_sha256': new_sha,
            'zip_blobs_unchanged': len(new['blobs']), 'local_files': new['counts']['local_files']}


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('package', type=Path)
    parser.add_argument('new_manifest', type=Path)
    args = parser.parse_args()
    print(json.dumps(upgrade(args.package.resolve(), args.new_manifest.resolve()), separators=(',', ':')))
