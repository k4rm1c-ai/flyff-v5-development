"""Guarded English skill titles in propSkill.txt; all other columns stay locked."""
from __future__ import annotations

import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / 'Tools'))
import legacy_resources


def records(raw: bytes) -> list[dict]:
    doc = legacy_resources.parse('propSkill.txt', raw)
    index = next(c['index'] for c in doc['columns'] if c['label'] == 'szNameEn')
    result = []
    for row in doc['rows']:
        if row['kind'] != 'record':
            continue
        match = re.fullmatch(r'"""([^"\r\n\t]*)"""', row['cells'][index])
        if not match:
            raise ValueError(f'Unsupported English skill title: {row["id"]}')
        result.append({'id': row['id'], 'line': row['line'], 'english_title': match.group(1),
                       'guide': 'English skill display name. Skill ID, effects, levels, and other languages stay fixed.'})
    return result


def edit_bytes(raw: bytes, desired: list[dict]) -> bytes:
    baseline = records(raw)
    if not isinstance(desired, list) or len(desired) != len(baseline):
        raise ValueError('Skill title count changed')
    doc = legacy_resources.parse('propSkill.txt', raw)
    index = next(c['index'] for c in doc['columns'] if c['label'] == 'szNameEn')
    changes = {}
    for old, new in zip(baseline, desired):
        if set(new) != set(old) or any(new[k] != old[k] for k in ('id', 'line', 'guide')):
            raise ValueError('Skill identity or guidance changed')
        title = new['english_title']
        if not isinstance(title, str) or not 1 <= len(title) <= 80 or re.search(r'["\t\r\n\x00-\x1f]', title):
            raise ValueError('Invalid English skill title')
        if title != old['english_title']:
            changes[old['id']] = title
    for row in doc['rows']:
        if row['kind'] == 'record' and row['id'] in changes:
            row['cells'][index] = f'"""{changes[row["id"]]}"""'
    result = legacy_resources.export(doc)
    if records(result) != desired:
        raise ValueError('Skill title native round-trip failed')
    return result
