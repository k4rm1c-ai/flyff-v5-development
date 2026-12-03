"""Plan a deduplicated original + copied QA asset union for later Git LFS staging.

The plan contains hashes and relative locations only. `stage` is opt-in and
requires a new destination; this script is never run against game runtimes.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import shutil
import zipfile
from collections import Counter
from pathlib import Path

import asset_bundle
import studio_profile

HERE = Path(__file__).resolve().parent
SCHEMA = 'flyff-asset-union-lfs-plan-v1'
PACK_SCHEMA = 'flyff-asset-sharded-zip-v1'


def sha(path: Path) -> str:
    h = hashlib.sha256()
    with path.open('rb') as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b''):
            h.update(block)
    return h.hexdigest()


def roots(original: Path, copied: Path, local: Path | None = None) -> dict[str, Path]:
    result = {
        'copied/client': copied / 'Client',
        'copied/server': copied / 'Server' / 'Resource',
        'original/client': original / 'Client',
        'original/server': original / 'Server' / 'Resource',
    }
    if local is not None:
        result['local/client'] = local / 'Client'
        result['local/server'] = local / 'Server' / 'Resource'
    for label, root in result.items():
        if not root.is_dir():
            raise ValueError(f'Missing asset root {label}: {root}')
    return result


def plan(original: Path, copied_metadata: Path) -> dict:
    if not original.is_dir():
        raise ValueError(f'Missing original root: {original}')
    metadata = json.loads(copied_metadata.read_text(encoding='utf-8'))
    if metadata.get('schema') != 'flyff-binary-asset-metadata-v1' or metadata.get('catalog_drift'):
        raise ValueError('Copied metadata is unsupported or has hash drift')
    blobs = {}
    copied_paths = {}
    for digest, info in metadata['assets'].items():
        blobs[digest] = {'bytes': info['bytes'], 'locations': [['copied/' + side, rel] for side, rel in info['locations']]}
        for side, rel in info['locations']:
            key = (side, rel.casefold())
            if key in copied_paths:
                raise ValueError(f'Copied path collision: {side}/{rel}')
            copied_paths[key] = digest
    measures = Counter()
    original_paths = set()
    original_large = []
    for side, rel_root in (('client', Path('Client')), ('server', Path('Server/Resource'))):
        root = original / rel_root
        for path in sorted(root.rglob('*')):
            if path.is_symlink():
                raise ValueError(f'Symlink in original asset root: {path}')
            if not path.is_file() or path.suffix.lower() not in asset_bundle.ASSET_EXTENSIONS:
                continue
            rel = path.relative_to(root).as_posix()
            key = (side, rel.casefold())
            if key in original_paths:
                raise ValueError(f'Original case-colliding path: {side}/{rel}')
            original_paths.add(key)
            size = path.stat().st_size
            digest = sha(path)
            if size >= 100 * 1024 * 1024:
                original_large.append(['original/' + side, rel, size])
            blob = blobs.setdefault(digest, {'bytes': size, 'locations': []})
            if blob['bytes'] != size:
                raise ValueError(f'SHA-256 size conflict: {digest}')
            blob['locations'].append(['original/' + side, rel])
            measures['original_files'] += 1
            measures['original_bytes'] += size
            prior = copied_paths.get(key)
            if prior is None:
                measures['original_only_paths'] += 1
                measures['original_only_bytes'] += size
            elif prior == digest:
                measures['same_path_identical'] += 1
            else:
                measures['same_path_different'] += 1
                measures['same_path_different_bytes'] += size
    copied_count = sum(len(x['locations']) for x in metadata['assets'].values())
    copied_bytes = sum(x['bytes'] * len(x['locations']) for x in metadata['assets'].values())
    measures['copied_files'] = copied_count
    measures['copied_bytes'] = copied_bytes
    measures['copied_only_paths'] = len(set(copied_paths) - original_paths)
    unique_bytes = sum(x['bytes'] for x in blobs.values())
    return {
        'schema': SCHEMA,
        'selection': 'binary asset extensions only; no runtime/config/database files',
        'copied_metadata_sha256': sha(copied_metadata),
        'original_root_label': 'FlyffOriginalV5',
        'copied_root_label': 'FullDbClone175/RuntimeBase',
        'counts': dict(sorted(measures.items())),
        'unique_blobs': len(blobs),
        'unique_blob_bytes': unique_bytes,
        'duplicate_bytes_avoided': copied_bytes + measures['original_bytes'] - unique_bytes,
        'original_files_over_100_mib': original_large,
        'blobs': blobs,
    }


def extend_local(base: dict, local: Path) -> dict:
    """Add repair/Run without rehashing original or copied asset roots."""
    if base.get('schema') != SCHEMA or not local.is_dir():
        raise ValueError('Unsupported base manifest or missing local runtime')
    if any(label.startswith('local/') for info in base['blobs'].values() for label, _ in info['locations']):
        raise ValueError('Base already contains a local profile')
    result = json.loads(json.dumps(base))
    original_paths = {}
    union_paths = set()
    for digest, info in result['blobs'].items():
        for label, rel in info['locations']:
            key = (label.split('/', 1)[1], rel.casefold())
            if label.startswith('original/'):
                original_paths[key] = digest
            union_paths.add(key)
    measures = Counter()
    seen = set()
    for side, rel_root in (('client', Path('Client')), ('server', Path('Server/Resource'))):
        root = local / rel_root
        if not root.is_dir():
            raise ValueError(f'Missing local asset root: {root}')
        for path in sorted(root.rglob('*')):
            if path.is_symlink():
                raise ValueError(f'Symlink in local asset root: {path}')
            if not path.is_file() or path.suffix.lower() not in asset_bundle.ASSET_EXTENSIONS:
                continue
            rel = path.relative_to(root).as_posix()
            key = (side, rel.casefold())
            if key in seen:
                raise ValueError(f'Local case-colliding path: {side}/{rel}')
            seen.add(key)
            size = path.stat().st_size
            digest = sha(path)
            info = result['blobs'].setdefault(digest, {'bytes': size, 'locations': []})
            if info['bytes'] != size:
                raise ValueError(f'SHA-256 size conflict: {digest}')
            info['locations'].append(['local/' + side, rel])
            measures['local_files'] += 1
            measures['local_bytes'] += size
            prior = original_paths.get(key)
            if prior is None:
                measures['local_only_vs_original_paths'] += 1
            elif prior == digest:
                measures['local_same_path_identical_original'] += 1
            else:
                measures['local_same_path_different_original'] += 1
            if key not in union_paths:
                measures['local_only_vs_union_paths'] += 1
    result['counts'].update(measures)
    result['local_root_label'] = 'repair/Run'
    result['unique_blobs'] = len(result['blobs'])
    result['unique_blob_bytes'] = sum(info['bytes'] for info in result['blobs'].values())
    result['duplicate_bytes_avoided'] = (result['counts']['copied_bytes'] + result['counts']['original_bytes']
                                         + measures['local_bytes'] - result['unique_blob_bytes'])
    return result


def stage(manifest: dict, root_map: dict[str, Path], destination: Path) -> None:
    if manifest.get('schema') != SCHEMA:
        raise ValueError('Unsupported union manifest')
    target = destination.resolve()
    if destination.exists():
        raise FileExistsError(destination)
    for root in root_map.values():
        resolved = root.resolve()
        if target.is_relative_to(resolved) or resolved.is_relative_to(target):
            raise ValueError('Destination overlaps source asset root')
    total = manifest['unique_blob_bytes']
    if not target.parent.is_dir():
        raise ValueError('Destination parent directory must already exist')
    if shutil.disk_usage(target.parent).free < total + 64 * 1024 * 1024:
        raise ValueError('Not enough space for one deduplicated asset set')
    # Verify every chosen source before creating the destination.
    choices = []
    for digest, info in manifest['blobs'].items():
        if len(digest) != 64 or any(c not in '0123456789abcdef' for c in digest):
            raise ValueError('Invalid content hash')
        first_source = None
        for label, rel in info['locations']:
            if label not in root_map:
                raise ValueError(f'Unknown source label: {label}')
            source_root = root_map[label].resolve()
            source = (source_root / asset_bundle.safe_relative(rel)).resolve()
            if not source.is_relative_to(source_root) or not source.is_file():
                raise ValueError(f'Missing/escaped source {label}/{rel}')
            if source.stat().st_size != info['bytes'] or sha(source) != digest:
                raise ValueError(f'Source drift {label}/{rel}')
            if first_source is None:
                first_source = source
        if first_source is None:
            raise ValueError(f'Blob has no source locations: {digest}')
        choices.append((digest, first_source))
    target.mkdir(parents=True, exist_ok=False)
    for digest, source in choices:
        output = target / 'blobs' / 'sha256' / digest[:2] / (digest + '.bin')
        output.parent.mkdir(parents=True, exist_ok=True)
        with source.open('rb') as inp, output.open('xb') as out:
            shutil.copyfileobj(inp, out, 1024 * 1024)
        if sha(output) != digest:
            raise ValueError(f'Staged blob hash mismatch: {digest}')
    (target / 'asset-union.json').write_text(json.dumps(manifest, ensure_ascii=False, separators=(',', ':')), encoding='utf-8')


def verified_choices(manifest: dict, root_map: dict[str, Path]) -> list[tuple[str, Path]]:
    """Validate all source locations, then select one source per content hash."""
    if manifest.get('schema') != SCHEMA:
        raise ValueError('Unsupported union manifest')
    choices = []
    for digest, info in sorted(manifest['blobs'].items()):
        if len(digest) != 64 or any(c not in '0123456789abcdef' for c in digest):
            raise ValueError('Invalid content hash')
        first_source = None
        for label, rel in info['locations']:
            if label not in root_map:
                raise ValueError(f'Unknown source label: {label}')
            source_root = root_map[label].resolve()
            source = (source_root / asset_bundle.safe_relative(rel)).resolve()
            if not source.is_relative_to(source_root) or not source.is_file():
                raise ValueError(f'Missing/escaped source {label}/{rel}')
            if source.stat().st_size != info['bytes'] or sha(source) != digest:
                raise ValueError(f'Source drift {label}/{rel}')
            if first_source is None:
                first_source = source
        if first_source is None:
            raise ValueError(f'Blob has no source locations: {digest}')
        choices.append((digest, first_source))
    return choices


def pack_zips(manifest: dict, root_map: dict[str, Path], destination: Path) -> dict:
    """Create 16 deterministic compressed ZIP shards in a new directory."""
    target = destination.resolve()
    if destination.exists() or not target.parent.is_dir():
        raise ValueError('Pack destination must be new under an existing parent')
    for root in root_map.values():
        resolved = root.resolve()
        if target.is_relative_to(resolved) or resolved.is_relative_to(target):
            raise ValueError('Pack destination overlaps an asset source')
    if shutil.disk_usage(target.parent).free < manifest['unique_blob_bytes'] + 64 * 1024 * 1024:
        raise ValueError('Insufficient space for asset pack')
    choices = verified_choices(manifest, root_map)
    shards: dict[str, list[tuple[str, Path]]] = {f'{i:x}': [] for i in range(16)}
    for digest, source in choices:
        shards[digest[0]].append((digest, source))
    for prefix, rows in shards.items():
        if sum(manifest['blobs'][digest]['bytes'] for digest, _ in rows) >= 2_000_000_000:
            raise ValueError(f'Uncompressed shard {prefix} exceeds 2 GB; increase shard count')
    target.mkdir(parents=True, exist_ok=False)
    union_bytes = json.dumps(manifest, ensure_ascii=False, separators=(',', ':')).encode('utf-8')
    (target / 'asset-union.json').write_bytes(union_bytes)
    index = {
        'schema': PACK_SCHEMA,
        'union_sha256': hashlib.sha256(union_bytes).hexdigest(),
        'compression': 'ZIP_DEFLATED level 6',
        'shards': [],
    }
    for prefix, rows in shards.items():
        name = f'assets-{prefix}.zip'
        output = target / name
        with zipfile.ZipFile(output, 'x', compression=zipfile.ZIP_DEFLATED, compresslevel=6, allowZip64=True) as archive:
            for digest, source in rows:
                info = zipfile.ZipInfo(f'sha256/{digest}.bin', date_time=(1980, 1, 1, 0, 0, 0))
                info.compress_type = zipfile.ZIP_DEFLATED
                info.external_attr = 0o100644 << 16
                with source.open('rb') as inp, archive.open(info, 'w', force_zip64=True) as out:
                    shutil.copyfileobj(inp, out, 1024 * 1024)
        index['shards'].append({
            'name': name, 'sha256': sha(output), 'bytes': output.stat().st_size,
            'blobs': len(rows), 'uncompressed_bytes': sum(manifest['blobs'][d]['bytes'] for d, _ in rows),
        })
    (target / 'pack-index.json').write_text(json.dumps(index, ensure_ascii=False, separators=(',', ':')), encoding='utf-8')
    return index


def restore_zips(package: Path, destination: Path, profile: str) -> int:
    """Verify every shard/blob, then reconstruct one profile into a new tree."""
    package = package.resolve()
    target = destination.resolve()
    if profile not in {'copied', 'original', 'local'} or not package.is_dir():
        raise ValueError('Unknown profile or missing package')
    if destination.exists() or target.is_relative_to(package) or package.is_relative_to(target):
        raise ValueError('Restore destination must be new and separate from package')
    union_bytes = (package / 'asset-union.json').read_bytes()
    manifest = json.loads(union_bytes)
    index = json.loads((package / 'pack-index.json').read_text(encoding='utf-8'))
    if manifest.get('schema') != SCHEMA or index.get('schema') != PACK_SCHEMA:
        raise ValueError('Unsupported asset pack')
    if hashlib.sha256(union_bytes).hexdigest() != index['union_sha256']:
        raise ValueError('Union manifest hash mismatch')
    shard_rows = {row['name']: row for row in index['shards']}
    if set(shard_rows) != {f'assets-{i:x}.zip' for i in range(16)}:
        raise ValueError('Incomplete shard index')
    # Validate all compressed members before creating the output tree.
    for prefix in '0123456789abcdef':
        row = shard_rows[f'assets-{prefix}.zip']
        zip_path = package / row['name']
        if zip_path.stat().st_size != row['bytes'] or sha(zip_path) != row['sha256']:
            raise ValueError(f'Shard hash mismatch: {row["name"]}')
        expected = {f'sha256/{d}.bin': d for d in manifest['blobs'] if d.startswith(prefix)}
        with zipfile.ZipFile(zip_path) as archive:
            if set(archive.namelist()) != set(expected):
                raise ValueError(f'Shard membership mismatch: {row["name"]}')
            for name, digest in expected.items():
                h = hashlib.sha256()
                size = 0
                with archive.open(name) as stream:
                    for block in iter(lambda: stream.read(1024 * 1024), b''):
                        h.update(block)
                        size += len(block)
                if h.hexdigest() != digest or size != manifest['blobs'][digest]['bytes']:
                    raise ValueError(f'Packed blob mismatch: {digest}')
    selected = []
    seen = set()
    for digest, info in manifest['blobs'].items():
        for label, rel in info['locations']:
            if not label.startswith(profile + '/'):
                continue
            side = label.split('/', 1)[1]
            if side not in {'client', 'server'}:
                raise ValueError('Unknown asset side')
            relative = asset_bundle.safe_relative(rel)
            key = (side, rel.casefold())
            if key in seen:
                raise ValueError(f'Case-colliding restore path: {side}/{rel}')
            seen.add(key)
            output = target / ('Client' if side == 'client' else 'Server/Resource') / relative
            selected.append((digest, output))
    target.mkdir(parents=True, exist_ok=False)
    handles = {prefix: zipfile.ZipFile(package / f'assets-{prefix}.zip') for prefix in '0123456789abcdef'}
    try:
        for digest, output in selected:
            output.parent.mkdir(parents=True, exist_ok=True)
            with handles[digest[0]].open(f'sha256/{digest}.bin') as inp, output.open('xb') as out:
                shutil.copyfileobj(inp, out, 1024 * 1024)
            if sha(output) != digest:
                raise ValueError(f'Restored hash mismatch: {output}')
    finally:
        for handle in handles.values():
            handle.close()
    return len(selected)


def restore(manifest: dict, package: Path, destination: Path, profile: str) -> int:
    """Rebuild one profile's asset paths into a new directory from packed blobs."""
    if manifest.get('schema') != SCHEMA or profile not in {'copied', 'original', 'local'}:
        raise ValueError('Unsupported manifest or profile')
    package = package.resolve()
    target = destination.resolve()
    if destination.exists() or target.is_relative_to(package) or package.is_relative_to(target):
        raise ValueError('Restore destination must be new and separate from package')
    if not package.is_dir():
        raise ValueError('Asset package is missing')
    selected = []
    seen = set()
    for digest, info in manifest['blobs'].items():
        blob = package / 'blobs' / 'sha256' / digest[:2] / (digest + '.bin')
        if not blob.is_file() or blob.stat().st_size != info['bytes'] or sha(blob) != digest:
            raise ValueError(f'Missing or changed packed blob: {digest}')
        for label, rel in info['locations']:
            if not label.startswith(profile + '/'):
                continue
            side = label.split('/', 1)[1]
            if side not in {'client', 'server'}:
                raise ValueError('Unknown asset side')
            relative = asset_bundle.safe_relative(rel)
            key = (side, rel.casefold())
            if key in seen:
                raise ValueError(f'Case-colliding restore path: {side}/{rel}')
            seen.add(key)
            output = target / ('Client' if side == 'client' else 'Server/Resource') / relative
            selected.append((digest, blob, output))
    target.mkdir(parents=True, exist_ok=False)
    for digest, blob, output in selected:
        output.parent.mkdir(parents=True, exist_ok=True)
        with blob.open('rb') as inp, output.open('xb') as out:
            shutil.copyfileobj(inp, out, 1024 * 1024)
        if sha(output) != digest:
            raise ValueError(f'Restored file hash mismatch: {output}')
    return len(selected)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('action', choices=('plan', 'extend-local', 'stage', 'restore', 'pack', 'restore-pack'))
    parser.add_argument('--original', type=Path)
    parser.add_argument('--copied', type=Path, default=studio_profile.copied_runtime())
    parser.add_argument('--local', type=Path, help='original repair/Run profile')
    parser.add_argument('--copied-metadata', type=Path, default=HERE / 'Json/BINARY-ASSET-METADATA-2026-12-03.json')
    parser.add_argument('--manifest', type=Path, required=True)
    parser.add_argument('--out', type=Path, help='new manifest for extend-local')
    parser.add_argument('--destination', type=Path)
    parser.add_argument('--package', type=Path, help='staged blob package for restore')
    parser.add_argument('--profile', choices=('copied', 'original', 'local'), help='asset profile to restore')
    args = parser.parse_args()
    if args.action == 'plan':
        if args.original is None:
            parser.error('--original is required for plan')
        output = args.manifest.resolve()
        if not output.is_relative_to((HERE / 'Json').resolve()) or output.suffix.lower() != '.json':
            raise ValueError('Plan output must be a .json file in this Studio Json directory')
        if output.exists():
            raise FileExistsError(output)
        result = plan(args.original.resolve(), args.copied_metadata.resolve())
        output.write_text(json.dumps(result, ensure_ascii=False, separators=(',', ':')), encoding='utf-8')
        print(json.dumps({k: v for k, v in result.items() if k != 'blobs'}, separators=(',', ':')))
        print(f'plan_bytes={output.stat().st_size}')
    elif args.action == 'extend-local':
        if args.local is None or args.out is None:
            parser.error('--local and --out are required for extend-local')
        output = args.out.resolve()
        if not output.is_relative_to((HERE / 'Json').resolve()) or output.suffix.lower() != '.json':
            raise ValueError('Extended plan output must be a .json file in this Studio Json directory')
        if output.exists():
            raise FileExistsError(output)
        base = json.loads(args.manifest.read_text(encoding='utf-8'))
        result = extend_local(base, args.local.resolve())
        output.write_text(json.dumps(result, ensure_ascii=False, separators=(',', ':')), encoding='utf-8')
        print(json.dumps({k: v for k, v in result.items() if k != 'blobs'}, separators=(',', ':')))
        print(f'plan_bytes={output.stat().st_size}')
    elif args.action == 'stage':
        if args.original is None:
            parser.error('--original is required for stage')
        if args.destination is None:
            parser.error('--destination is required for stage')
        manifest = json.loads(args.manifest.read_text(encoding='utf-8'))
        stage(manifest, roots(args.original.resolve(), args.copied.resolve(), args.local.resolve() if args.local else None), args.destination)
        print(f'Staged deduplicated blobs at {args.destination}')
    elif args.action == 'restore':
        if args.package is None or args.destination is None or args.profile is None:
            parser.error('--package, --destination and --profile are required for restore')
        manifest = json.loads(args.manifest.read_text(encoding='utf-8'))
        count = restore(manifest, args.package, args.destination, args.profile)
        print(f'Restored and verified {count} {args.profile} asset files at {args.destination}')
    elif args.action == 'pack':
        if args.original is None or args.destination is None:
            parser.error('--original and --destination are required for pack')
        manifest = json.loads(args.manifest.read_text(encoding='utf-8'))
        index = pack_zips(manifest, roots(args.original.resolve(), args.copied.resolve(), args.local.resolve() if args.local else None), args.destination)
        print(f'Packed {sum(x["blobs"] for x in index["shards"])} unique blobs in 16 ZIP shards')
    else:
        if args.package is None or args.destination is None or args.profile is None:
            parser.error('--package, --destination and --profile are required for restore-pack')
        count = restore_zips(args.package, args.destination, args.profile)
        print(f'Restored and verified {count} {args.profile} asset files at {args.destination}')


if __name__ == '__main__':
    main()
