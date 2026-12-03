"""Byte-exact JSON envelope for uncharacterized copied-runtime text resources.

This is a transport/editor fallback, not a semantic resource parser. It never
writes into the copied runtime. `scan` emits counts only, not mirrored files.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import re
from collections import Counter
from pathlib import Path

import studio_profile

HERE = Path(__file__).resolve().parent
EXTENSIONS = {'.inc', '.txt', '.csv', '.h', '.ini', '.prj', '.json'}
SPECIALIZED = {
    'constant.inc', 'exptable.inc', 'jobitem.inc', 'etc.inc',
    'propitemetc.inc', 'propmoverex.inc', 'propdropevent.inc',
    'propkarma.txt', 'propmotion.txt', 'proptroupeskill.txt',
    'propitem.txt', 'propmover.txt', 'propskill.txt', 'propskilladd.csv',
    'proppackitem.inc', 'mdldyna.inc', 'defineitem.h', 'defineobj.h',
    'resdata.inc', 'resdata.h', 'wndstyle.h',
}
MAX_BYTES = 8 * 1024 * 1024
LINE_RE = re.compile(r'([^\r\n]*)(\r\n|\r|\n|$)')


def digest(raw: bytes) -> str:
    return hashlib.sha256(raw).hexdigest()


def decode(raw: bytes) -> tuple[str, str, bytes]:
    choices = []
    if raw.startswith(b'\xff\xfe'):
        choices = [('utf-16-le', b'\xff\xfe')]
    elif raw.startswith(b'\xfe\xff'):
        choices = [('utf-16-be', b'\xfe\xff')]
    elif raw.startswith(b'\xef\xbb\xbf'):
        choices = [('utf-8', b'\xef\xbb\xbf')]
    else:
        choices = [(name, b'') for name in ('utf-8', 'cp949', 'cp1252', 'latin-1')]
    for encoding, bom in choices:
        try:
            text = raw[len(bom):].decode(encoding)
        except UnicodeDecodeError:
            continue
        if bom + text.encode(encoding) == raw:
            return text, encoding, bom
    raise ValueError('no byte-exact text decoding')


def line_kind(text: str) -> str:
    stripped = text.lstrip()
    if not stripped:
        return 'blank'
    if stripped.startswith(('//', '#', ';', '/*', '*', '*/')):
        return 'comment_or_directive'
    return 'content'


def pack(raw: bytes, *, path: str = '') -> dict:
    if len(raw) > MAX_BYTES:
        raise ValueError(f'text resource exceeds {MAX_BYTES} bytes')
    text, encoding, bom = decode(raw)
    lines = []
    for match in LINE_RE.finditer(text):
        content, ending = match.groups()
        if not content and not ending and match.start() == len(text):
            break
        lines.append([line_kind(content), content, ending])
    envelope = {
        'schema': 'flyff-lossless-text-v1',
        'path': path,
        'source_sha256': digest(raw),
        'encoding': encoding,
        'bom_hex': bom.hex(),
        'lines': lines,
    }
    if unpack(envelope) != raw:
        raise AssertionError('round-trip failure')
    return envelope


def unpack(envelope: dict) -> bytes:
    if envelope.get('schema') != 'flyff-lossless-text-v1':
        raise ValueError('unsupported envelope schema')
    encoding = envelope['encoding']
    if encoding not in {'utf-16-le', 'utf-16-be', 'utf-8', 'cp949', 'cp1252', 'latin-1'}:
        raise ValueError('unsupported encoding')
    bom = bytes.fromhex(envelope['bom_hex'])
    if bom not in {b'', b'\xff\xfe', b'\xfe\xff', b'\xef\xbb\xbf'}:
        raise ValueError('unsupported BOM')
    lines = envelope['lines']
    if not isinstance(lines, list):
        raise ValueError('lines must be a list')
    parts = []
    for i, row in enumerate(lines):
        if not isinstance(row, list) or len(row) != 3:
            raise ValueError(f'invalid line {i}')
        kind, content, ending = row
        if not isinstance(content, str) or ending not in {'', '\n', '\r', '\r\n'}:
            raise ValueError(f'invalid line {i}')
        if '\n' in content or '\r' in content or kind != line_kind(content):
            raise ValueError(f'invalid line content/kind {i}')
        if i < len(lines) - 1 and not ending:
            raise ValueError(f'non-final line missing ending {i}')
        parts.append(content + ending)
    return bom + ''.join(parts).encode(encoding)


def catalog_rows():
    catalog_dir = (studio_profile.HERE / 'catalog_original' if studio_profile.WORK == studio_profile.HERE
                   else studio_profile.CATALOG)
    catalog = catalog_dir / 'files.jsonl'
    with catalog.open(encoding='utf-8') as stream:
        for line in stream:
            row = json.loads(line)
            if (row.get('family') == 'text or config'
                    and Path(row['path']).suffix.lower() in EXTENSIONS
                    and not row['path'].replace('\\', '/').casefold().startswith('corejson/')):
                yield row


def scan() -> dict:
    runtime = (studio_profile.original_runtime() if studio_profile.WORK == studio_profile.HERE
               else studio_profile.copied_runtime())
    roots = {'client': runtime / 'Client', 'server': runtime / 'Server' / 'Resource'}
    status = Counter()
    bytes_by_status = Counter()
    examples: dict[str, list[str]] = {}
    cache: dict[str, str] = {}
    for row in catalog_rows():
        label = f"{row['side']}/{row['path']}"
        if Path(row['path']).name.casefold() in SPECIALIZED:
            outcome = 'existing_specialized_editor'
        elif row['bytes'] > MAX_BYTES:
            outcome = 'over_8_mib'
        else:
            key = row['sha256']
            if key in cache:
                outcome = cache[key]
            else:
                path = roots[row['side']] / row['path']
                raw = path.read_bytes()
                if digest(raw).upper() != key.upper():
                    outcome = 'catalog_hash_drift'
                else:
                    try:
                        pack(raw, path=label)
                    except (UnicodeError, ValueError, AssertionError):
                        outcome = 'not_byte_exact_text'
                    else:
                        outcome = 'roundtrip_pass'
                cache[key] = outcome
        status[outcome] += 1
        bytes_by_status[outcome] += row['bytes']
        if outcome != 'roundtrip_pass' and len(examples.setdefault(outcome, [])) < 8:
            examples[outcome].append(label)
    return {
        'schema': 'flyff-lossless-text-coverage-v1',
        'catalog': str((studio_profile.HERE / 'catalog_original' if studio_profile.WORK == studio_profile.HERE
                        else studio_profile.CATALOG) / 'files.jsonl'),
        'max_bytes': MAX_BYTES,
        'files_by_status': dict(sorted(status.items())),
        'bytes_by_status': dict(sorted(bytes_by_status.items())),
        'examples': examples,
        'unique_hashes_scanned': len(cache),
    }


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('command', choices=['scan', 'inspect'])
    parser.add_argument('--side', choices=['client', 'server'])
    parser.add_argument('--path', help='relative resource path for inspect')
    args = parser.parse_args()
    if args.command == 'scan':
        result = scan()
    else:
        if not args.side or not args.path:
            parser.error('inspect requires --side and --path')
        matches = [r for r in catalog_rows() if r['side'] == args.side and r['path'].casefold() == args.path.casefold()]
        if len(matches) != 1:
            raise ValueError('resource is not uniquely cataloged as text')
        row = matches[0]
        if Path(row['path']).name.casefold() in SPECIALIZED:
            raise ValueError('use the existing specialized editor')
        runtime = (studio_profile.original_runtime() if studio_profile.WORK == studio_profile.HERE
                   else studio_profile.copied_runtime())
        root = runtime / ('Client' if args.side == 'client' else 'Server/Resource')
        raw = (root / row['path']).read_bytes()
        if digest(raw).upper() != row['sha256'].upper():
            raise ValueError('catalog hash drift')
        result = pack(raw, path=f"{args.side}/{row['path']}")
    print(json.dumps(result, ensure_ascii=False, separators=(',', ':')))


if __name__ == '__main__':
    main()
