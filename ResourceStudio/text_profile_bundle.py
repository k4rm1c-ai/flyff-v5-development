"""Copy versioned native text resources into a new, hash-verified Git snapshot.

This intentionally excludes local INIs, diagnostics, executables and databases.
The game still reads native text files; JSON is an authoring representation.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import shutil
from pathlib import Path

EXTENSIONS = {'.inc', '.txt', '.csv', '.h', '.prj', '.json'}
EXCLUDE_NAMES = {'error.txt', 'disconnectlog.txt', 'connect.txt'}
SIDES = {'client': Path('Client'), 'server': Path('Server/Resource')}


def digest(path: Path) -> str:
    h = hashlib.sha256()
    with path.open('rb') as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b''):
            h.update(block)
    return h.hexdigest()


def snapshot(profiles: dict[str, Path], destination: Path) -> dict:
    if destination.exists():
        raise ValueError(f'Destination already exists: {destination}')
    rows: list[dict] = []
    seen: set[tuple[str, str, str]] = set()
    for profile, base in sorted(profiles.items()):
        for side, relative_root in SIDES.items():
            root = base / relative_root
            if not root.is_dir():
                raise ValueError(f'Missing resource root: {root}')
            for source in sorted(root.rglob('*')):
                if source.is_symlink():
                    raise ValueError(f'Symlink in resource root: {source}')
                if not source.is_file() or source.suffix.lower() not in EXTENSIONS:
                    continue
                if source.name.casefold() in EXCLUDE_NAMES:
                    continue
                rel = source.relative_to(root).as_posix()
                key = (profile, side, rel.casefold())
                if key in seen:
                    raise ValueError(f'Case-colliding resource: {key}')
                seen.add(key)
                rows.append({'profile': profile, 'side': side, 'path': rel,
                             'bytes': source.stat().st_size, 'sha256': digest(source)})
    destination.mkdir(parents=True)
    for row in rows:
        source = profiles[row['profile']] / SIDES[row['side']] / row['path']
        target = destination / row['profile'] / SIDES[row['side']] / row['path']
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(source, target)
        if target.stat().st_size != row['bytes'] or digest(target) != row['sha256']:
            raise ValueError(f'Copy mismatch: {target}')
    manifest = {'schema': 'flyff-native-text-profiles-v1', 'files': rows,
                'scope': 'native resource text only; excludes local settings and diagnostics'}
    (destination / 'manifest.json').write_text(json.dumps(manifest, separators=(',', ':'), ensure_ascii=False), encoding='utf-8')
    return manifest


def verify(destination: Path) -> dict:
    manifest = json.loads((destination / 'manifest.json').read_text(encoding='utf-8'))
    if manifest.get('schema') != 'flyff-native-text-profiles-v1':
        raise ValueError('Unsupported manifest')
    for row in manifest['files']:
        profile, side, rel = row['profile'], row['side'], row['path']
        if profile not in {'original', 'local', 'copied'} or side not in SIDES:
            raise ValueError('Unexpected profile/side')
        path = destination / profile / SIDES[side] / rel
        if not path.resolve().is_relative_to(destination.resolve()) or not path.is_file():
            raise ValueError(f'Missing or escaped file: {path}')
        if path.stat().st_size != row['bytes'] or digest(path) != row['sha256']:
            raise ValueError(f'Hash mismatch: {path}')
    return {'files': len(manifest['files']), 'bytes': sum(row['bytes'] for row in manifest['files'])}


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('action', choices=['snapshot', 'verify'])
    parser.add_argument('--original', type=Path)
    parser.add_argument('--local', type=Path)
    parser.add_argument('--copied', type=Path)
    parser.add_argument('--destination', type=Path, required=True)
    args = parser.parse_args()
    if args.action == 'snapshot':
        if not all((args.original, args.local, args.copied)):
            parser.error('snapshot requires --original, --local and --copied')
        result = snapshot({'original': args.original, 'local': args.local, 'copied': args.copied}, args.destination)
        print(json.dumps({'files': len(result['files']), 'bytes': sum(row['bytes'] for row in result['files'])}))
    else:
        print(json.dumps(verify(args.destination)))
