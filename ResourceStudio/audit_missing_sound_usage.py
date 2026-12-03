"""Static source mentions for missing Original WAV mappings; no runtime claims."""
from __future__ import annotations

import argparse
import collections
import json
import re
from pathlib import Path

import studio_profile

SYMBOL = re.compile(r'\b(?:SND|VOC|BGM)_[A-Za-z0-9_]+\b')


def audit(group: dict, program: Path, client: Path) -> dict:
    rows = group['linked_audio']['client']
    missing = {row['id']: row for row in rows if row['filename'] and not row['asset_exists']}
    mentions = collections.defaultdict(set)
    resource_mentions = collections.defaultdict(set)
    for source in Path(program).rglob('*'):
        if source.suffix.lower() not in ('.cpp', '.h') or not source.is_file():
            continue
        try:
            text = source.read_text(encoding='utf-8')
        except UnicodeDecodeError:
            text = source.read_text(encoding='latin-1')
        for symbol in set(SYMBOL.findall(text)) & missing.keys():
            mentions[symbol].add(source.relative_to(program).as_posix())
    for resource in Path(client).glob('*'):
        if resource.suffix.lower() not in ('.inc', '.txt', '.csv') or not resource.is_file():
            continue
        if resource.name in ('defineSound.h', 'sound.inc'):
            continue
        raw = resource.read_bytes()
        text = raw.decode('utf-16le' if raw.startswith(b'\xff\xfe') else 'latin-1', errors='replace')
        for symbol in set(SYMBOL.findall(text)) & missing.keys():
            resource_mentions[symbol].add(resource.name)
    entries = [{'symbol': symbol, 'filename': row['filename'],
                'source_files': sorted(mentions[symbol]),
                'client_resource_files': sorted(resource_mentions[symbol])}
               for symbol, row in sorted(missing.items())]
    return {'schema': 'flyff-missing-wav-source-audit-v1',
            'scope': 'static source mentions; comments and inactive branches may count',
            'loader': 'Neuz loads Client/sound.inc at startup; DirectSound resolves Sound/<filename> when Play(id) executes',
            'counts': {'missing_nonempty_wav_mappings': len(entries),
                       'with_direct_source_mention': sum(bool(row['source_files']) for row in entries),
                       'with_client_resource_mention': sum(bool(row['client_resource_files']) for row in entries),
                       'without_source_or_resource_mention': sum(
                           not row['source_files'] and not row['client_resource_files'] for row in entries)},
            'entries': entries}


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--original', type=Path, default=studio_profile.original_runtime())
    parser.add_argument('--group', type=Path,
                        default=studio_profile.WORK / 'ResourceStudioGroupedOriginal' / 'audio.json')
    parser.add_argument('--output', type=Path,
                        default=Path(__file__).resolve().parent / 'MISSING-SOUND-USAGE.json')
    args = parser.parse_args()
    group = json.loads(args.group.read_text(encoding='utf-8'))
    result = audit(group, args.original / 'Source' / 'Program', args.original / 'Client')
    args.output.write_text(json.dumps(result, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    print(json.dumps(result['counts']))


if __name__ == '__main__':
    main()
