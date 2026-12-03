"""Sound symbol and WAV filename records with source-preserving edits."""
from __future__ import annotations

import re
from pathlib import Path

import sound_links_json
from Tools import legacy_resources as legacy

SCRIPT = 'Client/sound.inc'
ROW = re.compile(r'^\s*((?:SND|VOC|BGM)_[A-Za-z0-9_]+)\s+"([^"\r\n]*)"')


def _scan(raw: bytes) -> tuple[list[dict], str, str, str]:
    text, encoding, bom = legacy.decode(raw)
    rows, unparsed = sound_links_json.parse_script(raw)
    if unparsed:
        raise ValueError('uncharacterized sound script lines')
    by_line = {row['line']: row for row in rows}
    result = []
    offset = 0
    for number, line in enumerate(text.splitlines(keepends=True), 1):
        if number in by_line:
            match = ROW.match(line)
            if not match or match.group(1) != by_line[number]['symbol'] or \
               match.group(2) != by_line[number]['filename']:
                raise ValueError(f'sound parser span mismatch at line {number}')
            result.append({'id': match.group(1), 'line': number,
                           'filename': match.group(2),
                           '_span': (offset + match.start(2), offset + match.end(2))})
        offset += len(line)
    return result, text, encoding, bom


def records(raw: bytes) -> list[dict]:
    rows, _, _, _ = _scan(raw)
    return [{key: value for key, value in row.items() if key != '_span'} for row in rows]


def edit_bytes(raw: bytes, desired: list[dict], sound_dir: Path) -> bytes:
    original, text, encoding, bom = _scan(raw)
    if len(desired) != len(original):
        raise ValueError('sound record count changed')
    changes = []
    sound_dir = Path(sound_dir).resolve()
    for before, after in zip(original, desired):
        if set(after) != {'id', 'line', 'filename'} or \
           after['id'] != before['id'] or after['line'] != before['line']:
            raise ValueError('sound identity changed')
        name = after['filename']
        if not isinstance(name, str):
            raise ValueError('sound filename must be text')
        if name != before['filename']:
            if name and not re.fullmatch(r'[A-Za-z0-9_ .-]+\.wav', name, re.I):
                raise ValueError('sound filename must be a simple WAV basename')
            if name and not (sound_dir / name).is_file():
                raise ValueError(f'replacement sound does not exist: {name}')
            changes.append((*before['_span'], name))
    for start, end, name in sorted(changes, reverse=True):
        text = text[:start] + name + text[end:]
    output = bytes.fromhex(bom) + text.encode(encoding)
    if records(output) != desired:
        raise ValueError('sound edit did not round-trip')
    return output
