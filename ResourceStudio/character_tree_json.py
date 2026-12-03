"""Read-only, source-preserving JSON tree for v5 character scripts.

The loader in GameSource/Program/_Common/Project.cpp:3215-3620 defines the
recognized command names. Unknown statements remain visible as raw source.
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
from Tools import legacy_resources as legacy

FILES = ('character.inc', 'character-school.inc')
IDENT = re.compile(r'[A-Za-z_][A-Za-z0-9_]*')
LOADER_DIRECTIVES = {
    'randomItem', 'SetEquip', 'm_aEquip', 'm_szName', 'SetName',
    'SetFigure', 'SetMusic', 'm_nStructure', 'm_szChar', 'm_szDialog',
    'm_szDlgQuest', 'SetImage', 'AddMenu', 'AddVenderSlot',
    'AddVendorSlot', 'AddVenderItem', 'AddVendorItem',
}
CALL_FIELDS = {
    'AddMenu': ('menu_id',),
    'AddVenderItem': ('vendor_slot', 'item_kind3', 'item_job', 'unique_min', 'unique_max', 'total_number'),
    'AddVendorItem': ('vendor_slot', 'item_kind3', 'item_job', 'unique_min', 'unique_max', 'total_number'),
    'SetMusic': ('music_id',),
}


def _mask(text: str) -> str:
    """Hide comments and quoted strings without moving structural characters."""
    out = list(text)
    state = 'code'
    i = 0
    while i < len(text):
        ch, nxt = text[i], text[i+1] if i+1 < len(text) else ''
        if state == 'code':
            if ch == '/' and nxt == '/':
                out[i] = out[i+1] = ' '; i += 2; state = 'line'; continue
            if ch == '/' and nxt == '*':
                out[i] = out[i+1] = ' '; i += 2; state = 'block'; continue
            if ch == '"':
                out[i] = ' '; state = 'string'; i += 1; continue
        elif state == 'line':
            if ch in '\r\n':
                state = 'code'
            else:
                out[i] = ' '
        elif state == 'block':
            if ch == '*' and nxt == '/':
                out[i] = out[i+1] = ' '; i += 2; state = 'code'; continue
            if ch not in '\r\n': out[i] = ' '
        else:  # string
            if ch == '\\' and nxt:
                out[i] = out[i+1] = ' '; i += 2; continue
            out[i] = ' '
            if ch == '"': state = 'code'
        i += 1
    if state in ('block', 'string'):
        raise ValueError(f'Unterminated {state} in character script')
    return ''.join(out)


def _line(text: str, offset: int) -> int:
    return text.count('\n', 0, offset) + 1


def _fields(command: str, raw: str) -> dict:
    labels = CALL_FIELDS.get(command)
    if not labels:
        return {}
    match = re.search(r'\((.*)\)', raw, re.S)
    if not match:
        return {}
    parts = [part.strip() for part in match.group(1).split(',')]
    if len(parts) != len(labels):
        return {}
    return dict(zip(labels, parts))


def _overview(npc: dict) -> dict:
    """Surface only fields named by LoadCharacter and its GetLangScript path."""
    statements = []
    def visit(block):
        statements.extend(block['statements'])
        for child in block['children']:
            visit(child)
    visit(npc)
    result = {'english_name': None, 'dialog_file': None, 'english_image': None,
              'menus': [], 'vendor_item_rows': 0, 'recognized_action_count': len(statements)}
    for statement in statements:
        command, raw = statement['command'], statement['source']
        if command in ('SetName', 'SetImage'):
            match = re.search(r'\bLANG_ENG\s*,\s*"([^"\r\n]*)"', raw)
            if match:
                result['english_name' if command == 'SetName' else 'english_image'] = match.group(1)
        elif command == 'm_szDialog':
            match = re.search(r'=\s*"([^"\r\n]*)"', raw)
            if match:
                result['dialog_file'] = match.group(1)
        elif command == 'AddMenu':
            result['menus'].append(statement['fields'].get('menu_id', raw))
        elif command in ('AddVendorItem', 'AddVenderItem'):
            result['vendor_item_rows'] += 1
    return result


def envelope(raw: bytes, name: str) -> dict:
    text, encoding, bom = legacy.decode(raw)
    doc = {'schema': 'flyff-character-source-text-v1', 'path': name,
           'source_sha256': legacy.digest(raw), 'encoding': encoding,
           'bom_hex': bom, 'lines': [[body, eol] for body, eol in legacy.physical(text)]}
    if restore(doc) != raw:
        raise ValueError(f'{name} failed exact-byte JSON round-trip')
    return doc


def restore(doc: dict) -> bytes:
    raw = bytes.fromhex(doc['bom_hex']) + ''.join(body + eol for body, eol in doc['lines']).encode(doc['encoding'])
    if legacy.digest(raw) != doc['source_sha256']:
        raise ValueError('Character script source hash mismatch')
    return raw


def parse(raw: bytes, name: str) -> dict:
    source = envelope(raw, name)
    text, _, _ = legacy.decode(raw)
    masked = _mask(text)
    root = {'label': '<root>', 'line': 1, 'children': [], 'statements': []}
    stack = [root]
    start = 0
    for i, ch in enumerate(masked):
        if ch not in '{};':
            continue
        active = masked[start:i].strip()
        original = text[start:i].strip()
        if ch == '{':
            names = IDENT.findall(active)
            if len(names) != 1:
                raise ValueError(f'Unrecognized block header at {name}:{_line(text, start)}')
            label = names[0]
            block = {'label': label, 'line': _line(text, start),
                     'start_offset': start + len(text[start:i]) - len(text[start:i].lstrip()),
                     'children': [], 'statements': []}
            stack[-1]['children'].append(block)
            stack.append(block)
        elif ch == '}':
            if active:
                raise ValueError(f'Unterminated statement before block end at {name}:{_line(text, start)}')
            if len(stack) == 1:
                raise ValueError(f'Unmatched closing brace at {name}:{_line(text, i)}')
            stack.pop()['end_offset'] = i + 1
        elif active:
            match = IDENT.match(active)
            command = match.group() if match else '<unparsed>'
            stack[-1]['statements'].append({
                'command': command, 'line': _line(text, start), 'source': original + ';',
                'loader_recognized': command in LOADER_DIRECTIVES,
                'fields': _fields(command, original),
            })
        start = i + 1
    if len(stack) != 1:
        raise ValueError(f'Unclosed block in {name}')
    if masked[start:].strip():
        raise ValueError(f'Unparsed trailing script at {name}:{_line(text, start)}')
    npcs = root['children']
    if len({n['label'].casefold() for n in npcs}) != len(npcs):
        raise ValueError(f'Duplicate NPC key in {name}')
    for npc in npcs:
        npc['overview'] = _overview(npc)
    unknown = collections.Counter()
    def visit(node):
        for statement in node['statements']:
            if not statement['loader_recognized']:
                unknown[statement['command']] += 1
        for child in node['children']:
            visit(child)
    visit(root)
    return {'schema': 'flyff-character-tree-v1', 'path': name,
            'source_sha256': source['source_sha256'], 'encoding': source['encoding'],
            'npc_count': len(npcs), 'unverified_commands': dict(sorted(unknown.items())),
            'npcs': npcs}


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument('--source', type=Path, default=ROOT / 'GameSource/resource')
    parser.add_argument('--output', type=Path, default=HERE / 'Json')
    args = parser.parse_args()
    for name in FILES:
        raw = (args.source / name).read_bytes()
        for suffix, doc in (('.source.json', envelope(raw, name)), ('.tree.json', parse(raw, name))):
            path = args.output / (name + suffix)
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(json.dumps(doc, ensure_ascii=False, separators=(',', ':')), encoding='utf-8')
            if suffix == '.tree.json':
                print(json.dumps({'file': name, 'npc_count': doc['npc_count'], 'unverified_commands': doc['unverified_commands']}, ensure_ascii=False))


if __name__ == '__main__':
    main()
