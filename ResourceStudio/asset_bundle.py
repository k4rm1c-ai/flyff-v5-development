"""Create, verify, and locally materialize a versioned FlyFF asset manifest.

This tool never deletes files, overwrites a destination, or contacts a network.
It is for an explicitly selected, already accepted Client/Server resource pair.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import shutil
from datetime import datetime, timezone
from pathlib import Path

ASSET_EXTENSIONS = frozenset({
    '.dds', '.tga', '.bmp', '.png', '.jpg', '.jpeg', '.gif', '.thm',
    '.o3d', '.ani', '.chr', '.ase', '.lnd', '.dyo', '.rgn', '.wld',
    '.wav', '.mp3', '.ogg', '.sfx', '.bgm', '.res',
})
SCHEMA = 'flyff-asset-bundle-v1'


def digest(path: Path) -> str:
    value = hashlib.sha256()
    with path.open('rb') as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b''):
            value.update(block)
    return value.hexdigest()


def safe_relative(value: str) -> Path:
    path = Path(value)
    if path.is_absolute() or not value or '\\' in value or any(part in ('', '.', '..') for part in value.split('/')):
        raise ValueError(f'Unsafe relative asset path: {value!r}')
    return path


def scan_side(root: Path, side: str) -> list[dict]:
    if not root.is_dir():
        raise ValueError(f'{side} root does not exist: {root}')
    rows = []
    for path in sorted(root.rglob('*')):
        if path.is_symlink():
            raise ValueError(f'Symlink is not allowed in asset bundle: {path}')
        if not path.is_file() or path.suffix.lower() not in ASSET_EXTENSIONS:
            continue
        relative = path.relative_to(root).as_posix()
        rows.append({'side': side, 'path': relative, 'bytes': path.stat().st_size,
                     'sha256': digest(path)})
    return rows


def create(client: Path, server: Path, output: Path, label: str) -> dict:
    if output.exists():
        raise FileExistsError(f'Manifest already exists: {output}')
    if not label or len(label) > 100 or any(c in label for c in '\r\n\0'):
        raise ValueError('A concise source-profile label is required')
    files = scan_side(client, 'client') + scan_side(server, 'server')
    keys = [(row['side'], row['path'].casefold()) for row in files]
    if len(keys) != len(set(keys)):
        raise ValueError('Case-insensitive asset path collision')
    manifest = {'schema': SCHEMA, 'created_utc': datetime.now(timezone.utc).isoformat(),
                'profile_label': label,
                'selection': 'explicit accepted resource roots; binary asset extensions only',
                'asset_extensions': sorted(ASSET_EXTENSIONS),
                'files': files, 'file_count': len(files),
                'total_bytes': sum(row['bytes'] for row in files)}
    output.parent.mkdir(parents=True, exist_ok=True)
    with output.open('x', encoding='utf-8', newline='\n') as stream:
        json.dump(manifest, stream, ensure_ascii=False, indent=2)
        stream.write('\n')
    return manifest


def load(manifest_path: Path) -> dict:
    manifest = json.loads(manifest_path.read_text(encoding='utf-8'))
    if manifest.get('schema') != SCHEMA or not isinstance(manifest.get('files'), list) or not isinstance(manifest.get('profile_label'), str):
        raise ValueError('Unsupported asset manifest')
    seen = set()
    for row in manifest['files']:
        if row.get('side') not in ('client', 'server'):
            raise ValueError('Invalid asset side')
        safe_relative(row['path'])
        key = (row['side'], row['path'].casefold())
        if key in seen:
            raise ValueError('Duplicate or case-colliding asset path')
        seen.add(key)
        if type(row.get('bytes')) is not int or row['bytes'] < 0 or not isinstance(row.get('sha256'), str) or len(row['sha256']) != 64:
            raise ValueError('Invalid asset size or digest')
    if manifest.get('file_count') != len(seen) or manifest.get('total_bytes') != sum(row['bytes'] for row in manifest['files']):
        raise ValueError('Manifest totals are inconsistent')
    return manifest


def verify(manifest: dict, client: Path, server: Path) -> list[str]:
    roots = {'client': client.resolve(), 'server': server.resolve()}
    errors = []
    for row in manifest['files']:
        root = roots[row['side']]
        path = (root / safe_relative(row['path'])).resolve()
        if not path.is_relative_to(root) or not path.is_file():
            errors.append(f"missing/escaped: {row['side']}:{row['path']}")
        elif path.stat().st_size != row['bytes'] or digest(path) != row['sha256']:
            errors.append(f"size/hash mismatch: {row['side']}:{row['path']}")
    return errors


def materialize(manifest: dict, client: Path, server: Path, destination: Path) -> None:
    roots = {'client': client.resolve(), 'server': server.resolve()}
    target = destination.resolve()
    if destination.exists():
        raise FileExistsError(f'Destination must not exist: {destination}')
    if any(target.is_relative_to(root) or root.is_relative_to(target) for root in roots.values()):
        raise ValueError('Destination and source asset roots must be separate')
    errors = verify(manifest, client, server)
    if errors:
        raise ValueError(f'{len(errors)} asset verification errors; first: {errors[0]}')
    destination.mkdir(parents=True, exist_ok=False)
    for row in manifest['files']:
        relative = safe_relative(row['path'])
        source = roots[row['side']] / relative
        output = destination / row['side'].capitalize() / relative
        output.parent.mkdir(parents=True, exist_ok=True)
        with source.open('rb') as inp, output.open('xb') as out:
            shutil.copyfileobj(inp, out, 1024 * 1024)
        if digest(output) != row['sha256']:
            raise ValueError(f"Materialized copy failed verification: {row['side']}:{row['path']}")


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('action', choices=('create', 'verify', 'materialize'))
    parser.add_argument('--client', type=Path, required=True, help='Explicit Client resource root')
    parser.add_argument('--server', type=Path, required=True, help='Explicit Server/Resource root')
    parser.add_argument('--manifest', type=Path, required=True)
    parser.add_argument('--label', help='Required candidate/release profile label for create')
    parser.add_argument('--destination', type=Path, help='New, nonexistent output directory for materialize')
    args = parser.parse_args()
    if args.action == 'create':
        result = create(args.client, args.server, args.manifest, args.label or '')
        print(f"Manifest created: {result['file_count']} assets, {result['total_bytes']} bytes")
    else:
        result = load(args.manifest)
        if args.action == 'verify':
            errors = verify(result, args.client, args.server)
            if errors:
                for error in errors[:20]:
                    print(error)
                raise SystemExit(f'{len(errors)} asset verification errors')
            print(f"Verified {result['file_count']} assets")
        else:
            if args.destination is None:
                parser.error('--destination is required for materialize')
            materialize(result, args.client, args.server, args.destination)
            print(f'Materialized and verified: {args.destination}')


if __name__ == '__main__':
    main()
