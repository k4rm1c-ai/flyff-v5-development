"""Source-preserving NPC vendor rows from v5 character scripts."""
from __future__ import annotations

import re

import character_tree_json
from Tools import legacy_resources as legacy

FILES = character_tree_json.FILES
FIELDS = ('vendor_slot', 'item_kind3', 'item_job', 'unique_min',
          'unique_max', 'total_number')
CALL = re.compile(r'\bAddVend[eo]rItem\s*\(([^)]*)\)', re.S)
INTEGER = re.compile(r'-?\d+\Z')
KIND = re.compile(r'IK3_[A-Za-z_0-9]+\Z')


def _scan(raw: bytes, name: str) -> tuple[list[dict], str, str, str]:
    if name not in FILES:
        raise ValueError('unsupported NPC script')
    tree = character_tree_json.parse(raw, name)
    text, encoding, bom = legacy.decode(raw)
    masked = character_tree_json._mask(text)
    npcs = sorted(tree['npcs'], key=lambda row: row['start_offset'])
    records = []
    ordinal = {}
    npc_index = 0
    for match in CALL.finditer(masked):
        while npc_index < len(npcs) and match.start() >= npcs[npc_index]['end_offset']:
            npc_index += 1
        if npc_index >= len(npcs) or match.start() < npcs[npc_index]['start_offset']:
            raise ValueError(f'vendor row outside NPC at {name}:{character_tree_json._line(text, match.start())}')
        npc = npcs[npc_index]
        arguments = match.group(1)
        if arguments.count(',') != 5:
            raise ValueError(f'unexpected vendor argument count in {npc["label"]}')
        spans = []
        cursor = match.start(1)
        for part in arguments.split(','):
            left = len(part) - len(part.lstrip())
            right = len(part.rstrip())
            spans.append((cursor + left, cursor + right))
            cursor += len(part) + 1
        values = [text[start:end] for start, end in spans]
        if not KIND.fullmatch(values[1]) or any(not INTEGER.fullmatch(values[index])
                                                 for index in (0, 2, 3, 4, 5)):
            raise ValueError(f'uncharacterized vendor row in {npc["label"]}')
        count = ordinal.get(npc['label'], 0) + 1
        ordinal[npc['label']] = count
        records.append({'id': f'{npc["label"]}/{count}', 'npc': npc['label'],
                        'npc_name': npc['overview']['english_name'],
                        'line': character_tree_json._line(text, match.start()),
                        'fields': dict(zip(FIELDS, values)), '_spans': spans})
    return records, text, encoding, bom


def records(raw: bytes, name: str) -> list[dict]:
    rows, _, _, _ = _scan(raw, name)
    return [{key: value for key, value in row.items() if key != '_spans'} for row in rows]


def edit_bytes(raw: bytes, name: str, desired: list[dict]) -> bytes:
    original, text, encoding, bom = _scan(raw, name)
    if len(desired) != len(original):
        raise ValueError('NPC vendor row count changed')
    replacements = []
    for current, edited in zip(original, desired):
        for key in ('id', 'npc', 'npc_name', 'line'):
            if edited.get(key) != current[key]:
                raise ValueError('NPC vendor row identity changed')
        if set(edited) != {'id', 'npc', 'npc_name', 'line', 'fields'} or \
           not isinstance(edited.get('fields'), dict) or set(edited['fields']) != set(FIELDS):
            raise ValueError('NPC vendor fields changed')
        values = edited['fields']
        if not KIND.fullmatch(values['item_kind3']) or \
           any(not isinstance(values[field], str) or not INTEGER.fullmatch(values[field])
               for field in FIELDS if field != 'item_kind3'):
            raise ValueError('NPC vendor field must retain its symbol or integer type')
        slot, job, minimum, maximum, total = (int(values[field]) for field in
                                             ('vendor_slot', 'item_job', 'unique_min',
                                              'unique_max', 'total_number'))
        if slot < 0 or slot >= 4 or job < -1 or minimum < 0 or maximum < minimum or maximum >= 400 or total < 0:
            raise ValueError('NPC vendor numeric range is invalid')
        for index, field in enumerate(FIELDS):
            value = values[field]
            if value != current['fields'][field]:
                start, end = current['_spans'][index]
                replacements.append((start, end, value))
    for start, end, value in sorted(replacements, reverse=True):
        text = text[:start] + value + text[end:]
    output = bytes.fromhex(bom) + text.encode(encoding)
    after = records(output, name)
    if after != desired:
        raise ValueError('NPC vendor edit did not round-trip')
    return output
