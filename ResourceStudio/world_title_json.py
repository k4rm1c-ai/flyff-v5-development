"""Guarded English world-title edits with exact native source preservation."""
from __future__ import annotations

import re

import world_links_json as worlds
from Tools import legacy_resources as legacy

ENGLISH = re.compile(r'\bLANG_ENG\s*,\s*"([^"\\\r\n]*)"')


def _spans(raw: bytes) -> tuple[dict[str, tuple[int, int]], str, str, str]:
    text, encoding, bom = legacy.decode(raw)
    clean = legacy.mask_comments(text)
    spans = {}
    for match in worlds.TITLE.finditer(clean):
        symbol = match.group(1)
        english = list(ENGLISH.finditer(text[match.start():match.end()]))
        if len(english) != 1 or symbol in spans:
            raise ValueError(f'world English title shape uncharacterized: {symbol}')
        part = english[0]
        spans[symbol] = (match.start() + part.start(1), match.start() + part.end(1))
    return spans, text, encoding, bom


def edit_bytes(raw: bytes, define_raw: bytes, desired: list[dict]) -> bytes:
    ids = worlds.definitions(define_raw)
    before = [{'id': row['symbol'], **row} for row in worlds.parse_worlds(raw, ids)]
    spans, text, encoding, bom = _spans(raw)
    if len(before) != len(desired):
        raise ValueError('world record count changed')
    edits = []
    for old, new in zip(before, desired):
        if set(new) != set(old) or any(new[key] != old[key] for key in old if key != 'titles'):
            raise ValueError('world identity or folder changed')
        if set(new['titles']) != set(old['titles']) or \
           any(new['titles'][key] != old['titles'][key] for key in old['titles'] if key != 'LANG_ENG'):
            raise ValueError('only the English world title is editable')
        title = new['titles'].get('LANG_ENG')
        if not isinstance(title, str) or len(title) > 120 or \
           any(char in title for char in ('"', '\\', '\r', '\n', '\0')):
            raise ValueError('English world title must be plain text of at most 120 characters')
        if title != old['titles'].get('LANG_ENG'):
            if old['symbol'] not in spans:
                raise ValueError('world title span is missing')
            try:
                title.encode(encoding)
            except UnicodeEncodeError as exc:
                raise ValueError('world title is not representable in native encoding') from exc
            edits.append((*spans[old['symbol']], title))
    for start, end, title in sorted(edits, reverse=True):
        text = text[:start] + title + text[end:]
    output = bytes.fromhex(bom) + text.encode(encoding)
    after = [{'id': row['symbol'], **row} for row in worlds.parse_worlds(output, ids)]
    if after != desired:
        raise ValueError('world title edit did not round-trip')
    return output
