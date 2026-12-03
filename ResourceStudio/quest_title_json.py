"""Editable English quest titles with exact native source preservation."""
from __future__ import annotations

import re

import quest_graph_json
from Tools import legacy_resources as legacy

FILES = quest_graph_json.FILES
ENGLISH = re.compile(r'\bLANG_ENG\s*,\s*"([^"\\\r\n]*)"')


def _scan(raw: bytes, name: str) -> tuple[list[dict], str, str, str]:
    if name not in FILES:
        raise ValueError('unsupported quest script')
    parsed = quest_graph_json.parse(raw, name)
    text, encoding, bom = legacy.decode(raw)
    found = []

    def visit(block: dict, quest_key: str, section: str) -> None:
        for statement in block['statements']:
            if statement['command'] != 'SetTitle':
                continue
            begin, end = statement['start_offset'], statement['end_offset']
            source = text[begin:end]
            titles = list(ENGLISH.finditer(source))
            if len(titles) != 1:
                raise ValueError(f'English title shape uncharacterized at {name}:{statement["line"]}')
            match = titles[0]
            found.append({'id': f'{quest_key}/{statement["line"]}',
                          'quest': quest_key, 'section': section,
                          'line': statement['line'], 'english_title': match.group(1),
                          '_span': (begin + match.start(1), begin + match.end(1))})
        for child in block['children']:
            visit(child, quest_key, f'{section}/{child["key"]}')

    for quest in parsed['quests']:
        visit(quest, quest['key'], quest['key'])
    if len({row['id'] for row in found}) != len(found):
        raise ValueError(f'duplicate quest title identity in {name}')
    return found, text, encoding, bom


def records(raw: bytes, name: str) -> list[dict]:
    rows, _, _, _ = _scan(raw, name)
    return [{key: value for key, value in row.items() if key != '_span'} for row in rows]


def edit_bytes(raw: bytes, name: str, desired: list[dict]) -> bytes:
    original, text, encoding, bom = _scan(raw, name)
    if len(desired) != len(original):
        raise ValueError('quest title record count changed')
    replacements = []
    for before, after in zip(original, desired):
        if set(after) != {'id', 'quest', 'section', 'line', 'english_title'} or \
           any(after[key] != before[key] for key in ('id', 'quest', 'section', 'line')):
            raise ValueError('quest title identity changed')
        title = after['english_title']
        if not isinstance(title, str) or len(title) > 120 or \
           any(char in title for char in ('"', '\\', '\r', '\n', '\0')):
            raise ValueError('quest title must be one plain quoted value of at most 120 characters')
        if title != before['english_title']:
            try:
                title.encode(encoding)
            except UnicodeEncodeError as exc:
                raise ValueError('quest title is not representable in source encoding') from exc
            replacements.append((*before['_span'], title))
    for start, end, title in sorted(replacements, reverse=True):
        text = text[:start] + title + text[end:]
    output = bytes.fromhex(bom) + text.encode(encoding)
    if records(output, name) != desired:
        raise ValueError('quest title edit did not round-trip')
    return output
