"""Export and verify all Original text resources as byte-exact JSON envelopes.

The game continues loading native files. This tool writes only below
ResourceStudio/OriginalTextBundle; generated native files are review copies.
"""
from __future__ import annotations

import argparse
import json
from pathlib import Path

import lossless_text_json as codec
import studio_profile

HERE = Path(__file__).resolve().parent
ROOT = studio_profile.original_runtime()
OUT = HERE / 'OriginalTextBundle'
SIDES = {
    'client': ROOT / 'Client',
    'server': ROOT / 'Server' / 'Resource',
    'source': ROOT / 'Source' / 'resource',
}
EXTENSIONS = codec.EXTENSIONS
LOCAL_CONFIG_SUFFIXES = {'.ini', '.cfg', '.config'}
LOCAL_CONFIG_NAMES = {'voicerelayservice.json', 'local.ini'}
SECRET_SUFFIXES = {'.pem', '.der', '.crt', '.cer', '.key', '.pfx', '.p12', '.dpapi'}


def exportable(relative: Path) -> bool:
    """Keep examples editable; never serialize active machine secrets to JSON."""
    name = relative.name.casefold()
    if relative.suffix.casefold() in SECRET_SUFFIXES or name in LOCAL_CONFIG_NAMES:
        return False
    if relative.suffix.casefold() in LOCAL_CONFIG_SUFFIXES:
        return name.endswith(('.example.ini', '.example.cfg', '.example.config'))
    return True


def candidates():
    catalog = HERE / 'catalog_original' / 'files.jsonl'
    for line in catalog.read_text(encoding='utf-8').splitlines():
        row = json.loads(line)
        # CoreJson contains generated runtime JSON already; wrapping it would
        # duplicate large artifacts without adding an editable native source.
        if (row['family'] == 'text or config'
                and not row['path'].replace('\\', '/').casefold().startswith('corejson/')
                and Path(row['path']).suffix.lower() in EXTENSIONS
                and exportable(Path(row['path']))):
            yield row['side'], Path(row['path']), row['sha256']
    for path in sorted(SIDES['source'].rglob('*')):
        if path.is_file() and path.suffix.lower() in EXTENSIONS and exportable(path):
            yield 'source', path.relative_to(SIDES['source']), None


def safe_path(side: str, relative: Path) -> Path:
    if side not in SIDES or relative.is_absolute() or '..' in relative.parts:
        raise ValueError('invalid resource path')
    return SIDES[side] / relative


def run(command: str) -> dict:
    passed = []
    failed = []
    bytes_total = 0
    for side, relative, expected in candidates():
        label = f'{side}/{relative.as_posix()}'
        source = safe_path(side, relative)
        doc_path = OUT / 'Json' / side / relative.with_name(relative.name + '.json')
        native_path = OUT / 'GeneratedNative' / side / relative
        try:
            raw = source.read_bytes()
            if expected and codec.digest(raw).casefold() != expected.casefold():
                raise ValueError('catalog drift')
            if command == 'export':
                doc = codec.pack(raw, path=label)
                doc_path.parent.mkdir(parents=True, exist_ok=True)
                doc_path.write_text(json.dumps(doc, ensure_ascii=False, separators=(',', ':')), encoding='utf-8')
            else:
                doc = json.loads(doc_path.read_text(encoding='utf-8'))
                if doc['path'] != label or doc['source_sha256'].casefold() != codec.digest(raw).casefold():
                    raise ValueError('JSON source identity drift')
                restored = codec.unpack(doc)
                if restored != raw:
                    raise ValueError('native bytes differ')
                native_path.parent.mkdir(parents=True, exist_ok=True)
                native_path.write_bytes(restored)
            passed.append(label)
            bytes_total += len(raw)
        except (OSError, UnicodeError, ValueError, AssertionError, KeyError, TypeError) as exc:
            failed.append({'path': label, 'error': str(exc)})
    report = {'schema': 'flyff-original-text-bundle-report-v1', 'command': command,
              'passed': len(passed), 'native_bytes': bytes_total,
              'failed': failed, 'output': str(OUT)}
    (OUT / 'report.json').write_text(json.dumps(report, indent=2), encoding='utf-8')
    return report


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('command', choices=('export', 'verify'))
    args = parser.parse_args()
    OUT.mkdir(exist_ok=True)
    result = run(args.command)
    print(json.dumps(result, ensure_ascii=False))
    if result['failed']:
        raise SystemExit(1)
