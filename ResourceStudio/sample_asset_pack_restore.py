"""Restore bounded real-pack samples for every asset profile into a temp tree."""
from __future__ import annotations

import argparse
import hashlib
import json
import shutil
import tempfile
import zipfile
from pathlib import Path

import asset_bundle


def sha(path: Path) -> str:
    h = hashlib.sha256()
    with path.open('rb') as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b''):
            h.update(block)
    return h.hexdigest()


def sample(package: Path) -> list[dict]:
    union = json.loads((package / 'asset-union.json').read_text(encoding='utf-8'))
    choices = {}
    for digest, info in union['blobs'].items():
        if not 0 < info['bytes'] <= 1024 * 1024:
            continue
        for label, rel in info['locations']:
            profile, side = label.split('/', 1)
            if profile in {'copied', 'original', 'local'} and side in {'client', 'server'}:
                key = (profile, side)
                choices.setdefault(key, (digest, rel, info['bytes']))
    if len(choices) != 6:
        raise ValueError(f'Expected both sides for all three profiles; got {len(choices)}')
    results = []
    with tempfile.TemporaryDirectory(prefix='flyff-asset-restore-') as tmp:
        root = Path(tmp)
        for (profile, side), (digest, rel, length) in sorted(choices.items()):
            relative = asset_bundle.safe_relative(rel)
            output = root / profile / ('Client' if side == 'client' else 'Server/Resource') / relative
            output.parent.mkdir(parents=True, exist_ok=True)
            with zipfile.ZipFile(package / f'assets-{digest[0]}.zip') as archive:
                with archive.open(f'sha256/{digest}.bin') as inp, output.open('xb') as out:
                    shutil.copyfileobj(inp, out, 1024 * 1024)
            if output.stat().st_size != length or sha(output) != digest:
                raise ValueError(f'Sample restore failed: {profile}/{side}/{rel}')
            results.append({'profile': profile, 'side': side, 'path': rel, 'bytes': length, 'sha256': digest})
    return results


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('package', type=Path)
    args = parser.parse_args()
    print(json.dumps(sample(args.package.resolve()), separators=(',', ':')))
