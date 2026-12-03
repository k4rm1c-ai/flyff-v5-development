"""Read-only quest tree and dependency graph, preserving the native script bytes."""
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
from character_tree_json import _mask

FILES = ('propQuest.inc', 'propQuest-RequestBox.inc', 'PropQuest-DungeonandPK.inc')
IDENT = re.compile(r'[A-Za-z_][A-Za-z0-9_]*')
HEADER = re.compile(r'(?:[A-Za-z_][A-Za-z0-9_]*|[0-9]+|state\s+[0-9]+)\Z')
DEFINE = re.compile(r'^\s*#define\s+(QUEST[0-9]*_[A-Za-z0-9_]+)\s+(0[xX][0-9A-Fa-f]+|[0-9]+)\b')
QUEST_LINKS = {
    'SetBeginCondPreviousQuest': 'previous',
    'SetBeginCondExclusiveQuest': 'exclusive',
    'SetEndCondCompleteQuest': 'complete',
    'SetEndRemoveQuest': 'remove',
    'SetHeadQuest': 'head',
}


def envelope(raw: bytes, name: str) -> dict:
    text, encoding, bom = legacy.decode(raw)
    doc = {'schema': 'flyff-quest-source-text-v1', 'path': name,
           'source_sha256': legacy.digest(raw), 'encoding': encoding, 'bom_hex': bom,
           'lines': [[body, eol] for body, eol in legacy.physical(text)]}
    if restore(doc) != raw:
        raise ValueError(f'{name} failed exact-byte JSON round-trip')
    return doc


def restore(doc: dict) -> bytes:
    raw = bytes.fromhex(doc['bom_hex']) + ''.join(body + eol for body, eol in doc['lines']).encode(doc['encoding'])
    if legacy.digest(raw) != doc['source_sha256']:
        raise ValueError('Quest source hash mismatch')
    return raw


def _line(text: str, offset: int) -> int:
    return text.count('\n', 0, offset) + 1


def _split_args(raw: str) -> list[str]:
    match = re.search(r'\((.*)\)', raw, re.S)
    if not match:
        return []
    result, start, quote, escape = [], 0, False, False
    body = match.group(1)
    for i, ch in enumerate(body):
        if escape:
            escape = False; continue
        if ch == '\\' and quote:
            escape = True; continue
        if ch == '"':
            quote = not quote; continue
        if ch == ',' and not quote:
            result.append(body[start:i].strip()); start = i + 1
    result.append(body[start:].strip())
    return result


def parse(raw: bytes, name: str) -> dict:
    source = envelope(raw, name)
    text, _, _ = legacy.decode(raw)
    masked = _mask(text)
    root = {'key': '<root>', 'line': 1, 'children': [], 'statements': []}
    stack = [root]
    start = 0
    for i, ch in enumerate(masked):
        if ch not in '{};':
            continue
        segment = masked[start:i]
        active = segment.strip()
        active_start = start + len(segment) - len(segment.lstrip())
        original = text[active_start:i].strip()
        if ch == '{':
            if not HEADER.fullmatch(active):
                raise ValueError(f'Unrecognized quest block header at {name}:{_line(text, active_start)}')
            block = {'key': active, 'line': _line(text, active_start), 'children': [], 'statements': []}
            stack[-1]['children'].append(block)
            stack.append(block)
        elif ch == '}':
            if active:
                raise ValueError(f'Unterminated quest statement at {name}:{_line(text, start)}')
            if len(stack) == 1:
                raise ValueError(f'Unmatched closing brace at {name}:{_line(text, i)}')
            stack.pop()
        elif active:
            match = IDENT.match(active)
            command = match.group() if match else '<unparsed>'
            stack[-1]['statements'].append({'command': command, 'line': _line(text, active_start),
                                             'start_offset': active_start, 'end_offset': i + 1,
                                             'source': original + ';', 'args': _split_args(original),
                                             'quest_link_type': QUEST_LINKS.get(command)})
        start = i + 1
    if len(stack) != 1:
        raise ValueError(f'Unclosed quest block in {name}')
    if masked[start:].strip():
        raise ValueError(f'Unparsed quest tail at {name}:{_line(text, start)}')
    if root['statements']:
        raise ValueError(f'Unexpected statements outside quests in {name}')
    return {'schema': 'flyff-quest-tree-v1', 'path': name, 'source_sha256': source['source_sha256'],
            'encoding': source['encoding'], 'quest_count': len(root['children']), 'quests': root['children']}


def _defines(raw: bytes) -> dict[str, int]:
    text, _, _ = legacy.decode(raw)
    result = {}
    for line in legacy.mask_comments(text).splitlines():
        match = DEFINE.match(line)
        if match:
            symbol, value = match.groups()
            number = int(value, 16 if value.lower().startswith('0x') else 10)
            if symbol in result and result[symbol] != number:
                raise ValueError(f'Duplicate quest define {symbol}')
            result[symbol] = number
    return result


def graph(source: Path) -> dict:
    source = Path(source)
    define_raw = (source / 'definequest.h').read_bytes()
    envelope(define_raw, 'definequest.h')
    definitions = _defines(define_raw)
    trees = [parse((source / name).read_bytes(), name) for name in FILES]
    nodes = []
    by_numeric = collections.defaultdict(list)
    unresolved_heads = []
    uncharacterized = collections.Counter()
    for tree in trees:
        for quest in tree['quests']:
            key = quest['key']
            number = int(key) if key.isdigit() else definitions.get(key)
            node = {'source': tree['path'], 'key': key, 'numeric_id': number,
                    'line': quest['line'], 'english_title': None,
                    'commands': [], 'links': []}
            if number is None:
                unresolved_heads.append({'source': tree['path'], 'key': key, 'line': quest['line']})
            else:
                by_numeric[number].append(node)
            def visit(block):
                for stmt in block['statements']:
                    command, args = stmt['command'], stmt['args']
                    node['commands'].append({'command': command, 'line': stmt['line'],
                                             'source': stmt['source'],
                                             'semantics': 'quest_link' if command in QUEST_LINKS else
                                             'localized_title' if command == 'SetTitle' else 'uncharacterized'})
                    if command not in QUEST_LINKS and command != 'SetTitle':
                        uncharacterized[command] += 1
                    if command == 'SetTitle':
                        match = re.search(r'\bLANG_ENG\s*,\s*"([^"\r\n]*)"', stmt['source'])
                        if match: node['english_title'] = match.group(1)
                    if command in QUEST_LINKS:
                        targets = args[1:] if command in ('SetBeginCondPreviousQuest', 'SetEndCondCompleteQuest') else args
                        for token in targets:
                            token = token.strip()
                            if not token or token == '0': continue
                            target_id = int(token) if token.isdigit() else definitions.get(token)
                            node['links'].append({'kind': QUEST_LINKS[command], 'token': token,
                                                  'numeric_id': target_id, 'line': stmt['line']})
                for child in block['children']:
                    visit(child)
            visit(quest)
            nodes.append(node)
    for node in nodes:
        for link in node['links']:
            targets = by_numeric.get(link['numeric_id'], ()) if link['numeric_id'] is not None else ()
            link['resolution'] = 'missing' if not targets else 'resolved' if len(targets) == 1 else 'ambiguous'
            link['target_sources'] = [target['source'] for target in targets]
    collisions = [{'numeric_id': number, 'sources': [n['source'] for n in rows],
                   'keys': [n['key'] for n in rows]}
                  for number, rows in sorted(by_numeric.items()) if len(rows) > 1]
    links = [link for node in nodes for link in node['links']]
    return {'schema': 'flyff-quest-graph-v1',
            'source_sha256': {name: legacy.digest((source / name).read_bytes()) for name in FILES + ('definequest.h',)},
            'counts': {'quests': len(nodes), 'links': len(links), 'missing_links': sum(x['resolution'] == 'missing' for x in links),
                       'ambiguous_links': sum(x['resolution'] == 'ambiguous' for x in links),
                       'duplicate_numeric_ids': len(collisions), 'unresolved_quest_heads': len(unresolved_heads)},
            'duplicate_numeric_ids': collisions, 'unresolved_quest_heads': unresolved_heads,
            'uncharacterized_commands': dict(sorted(uncharacterized.items())),
            'limits': ['Quest links use the B238 __V050322_CACHEQUEST argument shape; native loader/gameplay QA remains.',
                       'A duplicate ID across files may be intentional category text or a collision; no value is changed.'],
            'quests': nodes}


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument('--source', type=Path, default=ROOT / 'GameSource/resource')
    parser.add_argument('--output', type=Path, default=HERE / 'Json')
    args = parser.parse_args()
    for name in FILES + ('definequest.h',):
        raw = (args.source / name).read_bytes()
        doc = envelope(raw, name)
        path = args.output / (name + '.source.json')
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(json.dumps(doc, ensure_ascii=False, separators=(',', ':')), encoding='utf-8')
        if name in FILES:
            tree = parse(raw, name)
            (args.output / (name + '.tree.json')).write_text(json.dumps(tree, ensure_ascii=False, separators=(',', ':')), encoding='utf-8')
    result = graph(args.source)
    (args.output / 'QUEST-GRAPH.json').write_text(json.dumps(result, ensure_ascii=False, separators=(',', ':')), encoding='utf-8')
    print(json.dumps(result['counts'], sort_keys=True))


if __name__ == '__main__':
    main()
