"""Resumable, read-only Original resource export for Studio browsing.

Text is stored as byte-exact envelopes. Other assets get metadata only. This
does not change the game runtime or claim to understand every text format.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import time
from pathlib import Path

import lossless_text_json as text_codec
from original_text_bundle import exportable
import studio_profile


def write_json(path: Path, value: dict) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    temporary = path.with_name(path.name + '.tmp')
    temporary.write_text(json.dumps(value, ensure_ascii=False, separators=(',', ':')), encoding='utf-8')
    os.replace(temporary, path)


def source_rows(catalog: Path):
    with (catalog / 'files.jsonl').open(encoding='utf-8') as stream:
        for line in stream:
            yield json.loads(line)


def export(catalog: Path, runtime: Path, output: Path, *, limit: int = 0) -> dict:
    output.mkdir(parents=True, exist_ok=True)
    progress = output / 'progress.json'
    journal = output / 'events.jsonl'
    counts = {'text': 0, 'metadata': 0, 'skipped': 0, 'private_removed': 0,
              'missing': 0, 'errors': 0}
    catalog_rows = list(source_rows(catalog))
    rows = [row for row in catalog_rows if exportable(Path(row['path']))]
    if limit:
        rows = rows[:limit]
    else:
        # Remove only exact generated documents for blocked catalog entries.
        # Native resources and unrelated files are never touched.
        files_root = (output / 'files').resolve()
        for row in catalog_rows:
            if exportable(Path(row['path'])):
                continue
            if row['side'] not in {'client', 'server'}:
                continue
            destination = (output / 'files' / row['side'] / (row['path'] + '.json')).resolve()
            if not destination.is_relative_to(files_root):
                raise ValueError('blocked resource path escapes output')
            if destination.is_file():
                destination.unlink()
                counts['private_removed'] += 1
    pair_index = {(row['side'], row['path'].casefold()): row for row in rows}
    references: dict[tuple[str, str], list[dict]] = {}
    with (catalog / 'references.jsonl').open(encoding='utf-8') as stream:
        for line in stream:
            ref = json.loads(line)
            for target in ref.get('matches', []):
                references.setdefault((ref.get('match_side', ref['side']), target.casefold()), []).append({
                    'source': f"{ref['side']}:{ref['source']}", 'token': ref['target_token'],
                    'resolution': ref['resolution']})
    started = time.time()
    def checkpoint(number: int) -> None:
        if number % 100 == 0 or number == len(rows):
            write_json(progress, {'schema': 'flyff-studio-export-progress-v1',
                                  'processed': number, 'total': len(rows), 'counts': counts,
                                  'elapsed_seconds': round(time.time() - started, 1),
                                  'complete': number == len(rows)})
    for number, row in enumerate(rows, 1):
        side, relative = row['side'], row['path']
        base = runtime / ('Client' if side == 'client' else 'Server/Resource')
        source = (base / relative).resolve()
        destination = output / 'files' / side / (relative + '.json')
        try:
            if not source.is_relative_to(base.resolve()) or not source.is_file():
                counts['missing'] += 1
                checkpoint(number)
                continue
            raw = source.read_bytes()
            digest = hashlib.sha256(raw).hexdigest().upper()
            links = references.get((side, relative.casefold()), [])
            # Hash live bytes: a stale catalog is evidence, never a reason to
            # export yesterday's contents or silently skip changed resources.
            if destination.is_file():
                try:
                    old = json.loads(destination.read_text(encoding='utf-8'))
                    if (old.get('source_sha256', '').upper() == digest
                            and old.get('referenced_by') == links):
                        if old.get('kind') == 'lossless_text':
                            counts['text'] += 1
                        elif old.get('kind') == 'binary_metadata':
                            counts['metadata'] += 1
                        else:
                            raise ValueError('unknown cached document kind')
                        counts['skipped'] += 1
                        checkpoint(number)
                        continue
                except (ValueError, OSError):
                    pass
            counterpart = pair_index.get(('server' if side == 'client' else 'client', relative.casefold()))
            provenance = {
                'source_root': str(base), 'side': side, 'path': relative,
                'source_sha256': digest, 'catalog_sha256': row['sha256'],
                'catalog_stale': digest != row['sha256'].upper(), 'bytes': len(raw),
                'family': row['family'],
                'counterpart': ({'side': counterpart['side'], 'path': counterpart['path'],
                                 'catalog_sha256': counterpart['sha256']} if counterpart else None),
                'referenced_by': links,
            }
            if (Path(relative).suffix.lower() in text_codec.EXTENSIONS
                    and len(raw) <= text_codec.MAX_BYTES):
                try:
                    envelope = text_codec.pack(raw, path=f'{side}/{relative}')
                except (UnicodeError, ValueError, AssertionError):
                    envelope = None
                if envelope is not None:
                    document = {'schema': 'flyff-studio-resource-v1', 'kind': 'lossless_text',
                                **provenance, 'envelope': envelope}
                    counts['text'] += 1
                else:
                    document = {'schema': 'flyff-studio-resource-v1', 'kind': 'binary_metadata', **provenance}
                    counts['metadata'] += 1
            else:
                document = {'schema': 'flyff-studio-resource-v1', 'kind': 'binary_metadata', **provenance}
                counts['metadata'] += 1
            write_json(destination, document)
            with journal.open('a', encoding='utf-8') as log:
                log.write(json.dumps({'number': number, 'side': side, 'path': relative,
                                      'kind': document['kind'], 'sha256': digest}, ensure_ascii=False) + '\n')
        except (OSError, ValueError) as exc:
            counts['errors'] += 1
            with journal.open('a', encoding='utf-8') as log:
                log.write(json.dumps({'number': number, 'side': side, 'path': relative,
                                      'error': str(exc)}, ensure_ascii=False) + '\n')
        checkpoint(number)
    return json.loads(progress.read_text(encoding='utf-8'))


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', type=Path)
    parser.add_argument('--limit', type=int, default=0, help='bounded test run')
    args = parser.parse_args()
    catalog, runtime = studio_profile.selected('original')
    output = args.output or studio_profile.WORK / 'ResourceStudioJsonOriginal'
    print(json.dumps(export(catalog, runtime, output, limit=args.limit)))


if __name__ == '__main__':
    main()
