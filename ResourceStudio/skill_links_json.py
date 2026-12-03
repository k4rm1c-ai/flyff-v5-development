"""Source-backed, read-only links between skill defines and the two skill tables.

The existing four-table codec owns the table bytes. This module adds an exact
byte JSON envelope for defineSkill.h and an indexed view of the three sources.
It never edits game files or silently assigns meaning to unverified columns.
"""
from __future__ import annotations

import argparse
import collections
import json
import re
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))
from Tools import legacy_resources as tables

DEFINE_RE = re.compile(r'^\s*#define\s+(SI_[A-Za-z0-9_]+)\s+(0[xX][0-9A-Fa-f]+|[0-9]+)\b')
FILES = ('defineSkill.h', 'propSkill.txt', 'propSkillAdd.csv')


def _defs(raw: bytes) -> list[dict]:
    decoded, _, _ = tables.decode(raw)
    active = tables.mask_comments(decoded).splitlines()
    original = decoded.splitlines()
    if len(active) != len(original):
        raise ValueError('Comment masking changed define line count')
    entries = []
    for line, value in enumerate(active, 1):
        match = DEFINE_RE.match(value)
        if match:
            symbol, number = match.groups()
            entries.append({'symbol': symbol, 'numeric_id': int(number, 16 if number.lower().startswith('0x') else 10), 'line': line})
    if len({row['symbol'] for row in entries}) != len(entries):
        raise ValueError('Duplicate SI_ symbol in defineSkill.h')
    if len({row['numeric_id'] for row in entries}) != len(entries):
        raise ValueError('Duplicate numeric SI_ identity in defineSkill.h')
    return entries


def define_envelope(raw: bytes) -> dict:
    """Represent the full header as JSON lines without a runtime profile dependency."""
    decoded, encoding, bom_hex = tables.decode(raw)
    result = {'schema': 'flyff-define-skill-text-v1', 'source_sha256': tables.digest(raw),
              'encoding': encoding, 'bom_hex': bom_hex,
              'lines': [[body, ending] for body, ending in tables.physical(decoded)]}
    if restore_define(result) != raw:
        raise ValueError('defineSkill.h JSON round-trip failed')
    return result


def restore_define(envelope: dict) -> bytes:
    text = ''.join(body + ending for body, ending in envelope['lines'])
    raw = bytes.fromhex(envelope['bom_hex']) + text.encode(envelope['encoding'])
    if tables.digest(raw) != envelope['source_sha256']:
        raise ValueError('defineSkill.h source hash mismatch')
    return raw


def inspect(source: Path) -> dict:
    source = Path(source)
    raw = {name: (source / name).read_bytes() for name in FILES}
    define_envelope(raw['defineSkill.h'])
    parsed = {name: tables.parse(name, raw[name]) for name in FILES[1:]}
    for name, doc in parsed.items():
        if tables.export(doc) != raw[name]:
            raise ValueError(f'{name} JSON round-trip failed')
        snapshot_path = HERE / 'Json' / (name + '.json')
        snapshot = json.loads(snapshot_path.read_text(encoding='utf-8'))
        if snapshot['source_sha256'] != doc['source_sha256'] or snapshot['rows'] != doc['rows']:
            raise ValueError(f'{name} checked-in JSON differs from source')

    definitions = _defs(raw['defineSkill.h'])
    by_symbol = {row['symbol']: row for row in definitions}
    skill_rows = [row for row in parsed['propSkill.txt']['rows'] if row['kind'] == 'record']
    add_rows = [row for row in parsed['propSkillAdd.csv']['rows'] if row['kind'] == 'record']
    if len({row['id'] for row in skill_rows}) != len(skill_rows):
        raise ValueError('Duplicate propSkill symbol')
    if len({row['id'] for row in add_rows}) != len(add_rows):
        raise ValueError('Duplicate propSkillAdd symbol')
    used = {row['id'] for row in skill_rows}
    missing_defines = sorted(used - by_symbol.keys())
    missing_skill_rows = sorted(by_symbol.keys() - used)
    if missing_defines or missing_skill_rows:
        raise ValueError(f'Skill definition mismatch: {missing_defines[:5]} / {missing_skill_rows[:5]}')
    add_by_skill = collections.defaultdict(list)
    for row in add_rows:
        target = row['values']['dwName']['value']
        if target not in used:
            raise ValueError(f'Unresolved skill reference {target} in {row["id"]}')
        level = row['values']['dwSkillLvl']['value']
        if not isinstance(level, int) or level < 1:
            raise ValueError(f'Invalid skill level in {row["id"]}')
        add_by_skill[target].append({'symbol': row['id'], 'level': level, 'line': row['line']})
    records = []
    for row in skill_rows:
        symbol = row['id']
        add = add_by_skill[symbol]
        levels = [entry['level'] for entry in add]
        records.append({
            'symbol': symbol,
            'numeric_id': by_symbol[symbol]['numeric_id'],
            'define_line': by_symbol[symbol]['line'],
            'skill_line': row['line'],
            'english_name_source': row['cells'][2],
            'add_rows': add,
            'unique_levels': sorted(set(levels)),
            'repeated_level_rows': len(levels) - len(set(levels)),
        })
    records.sort(key=lambda row: (row['numeric_id'], row['symbol']))
    return {
        'schema': 'flyff-linked-skill-json-v1',
        'scope': 'read-only source-backed skill identity and table links',
        'sources': {name: {'sha256': tables.digest(raw[name]), 'bytes': len(raw[name])} for name in FILES},
        'counts': {'define_skills': len(definitions), 'skill_rows': len(skill_rows),
                   'skill_add_rows': len(add_rows), 'linked_skills': len(records),
                   'skills_with_repeated_levels': sum(row['repeated_level_rows'] > 0 for row in records)},
        'unverified': ['Nonidentity propSkill columns are retained in the four-table JSON, not interpreted here.',
                       'Repeated skill-add level rows may be intentional variants; this view reports them without changing them.'],
        'records': records,
    }


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument('--source', type=Path, default=ROOT / 'GameSource' / 'resource')
    parser.add_argument('--output', type=Path, default=HERE / 'Json' / 'SKILL-LINKS.json')
    parser.add_argument('--define-output', type=Path, default=HERE / 'Json' / 'defineSkill.h.json')
    args = parser.parse_args()
    document = inspect(args.source)
    envelope = define_envelope((args.source / 'defineSkill.h').read_bytes())
    for path, value in ((args.output, document), (args.define_output, envelope)):
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(json.dumps(value, ensure_ascii=False, separators=(',', ':')), encoding='utf-8')
    print(json.dumps(document['counts'], sort_keys=True))


if __name__ == '__main__':
    main()
