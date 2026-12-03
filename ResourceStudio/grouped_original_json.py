"""Canonical grouped resource drafts and byte-exact native regeneration.

No Original game paths are written. Four domain JSON files group related
definitions; the native generator writes into a separate review directory.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import re
import sys
from pathlib import Path

import lossless_text_json as text_codec
import studio_profile
sys.path.insert(0, str(Path(__file__).resolve().parent.parent / 'Tools'))
import legacy_resources
import legacy_blocks
import character_tree_json
import quest_graph_json
import world_links_json
import linked_text_codec
import semantic_four
import semantic_six
import npc_shop_json
import quest_title_json
import sound_links_json
import audio_script_json
import world_title_json
import skill_title_json

DOMAINS = {
    'items': ('defineItem.h', 'propItem.txt', 'propPackItem.inc'),
    'movers': ('defineObj.h', 'propMover.txt', 'mdlDyna.inc'),
    'skills': ('propSkill.txt', 'propSkillAdd.csv'),
    'interface': ('resdata.inc', 'resdata.h', 'WndStyle.h'),
    'npcs': ('character.inc', 'character-school.inc'),
    'quests': ('propQuest.inc', 'propQuest-RequestBox.inc', 'PropQuest-DungeonandPK.inc'),
    'worlds': ('defineWorld.h', 'World.inc'),
    'strings': ('defineText.h', 'textClient.inc'),
    'settings': semantic_four.NAMES,
    'gameplay': semantic_six.NAMES,
    'audio': ('defineSound.h', audio_script_json.SCRIPT),
}


def other_records(name: str, raw: bytes, source_root: Path) -> list[dict] | None:
    if name == 'defineSound.h':
        return [{'id': row['symbol'], **row} for row in sound_links_json.parse_defines(raw)]
    if name == audio_script_json.SCRIPT:
        return audio_script_json.records(raw)
    if name in semantic_six.NAMES:
        return [
            {'id': f"{record['kind']}/{record['line']}", 'line': record['line'],
             'kind': record['kind'], 'key': record['key'],
             'fields': [{'name': field.get('name') or f'column_{index}'
                         if record['kind'] == 'table_row' else f'argument_{index}',
                         'value': field['value']}
                        for index, field in enumerate(record['fields'])]}
            for record in semantic_six.inspect(name, 'Client', raw, raw)['records']
        ]
    if name in semantic_four.NAMES:
        return [
            {'id': record['key'], 'line': record['line'], 'kind': record['kind'],
             'fields': [{'name': field['name'], 'value': field['value']}
                        for field in record['fields']]}
            for record in semantic_four.inspect(name, raw)['records']
        ]
    if name in character_tree_json.FILES:
        parsed = character_tree_json.parse(raw, name)
        return [{'id': npc['label'], 'line': npc['line'], **npc['overview']}
                for npc in parsed['npcs']]
    if name in quest_graph_json.FILES:
        parsed = quest_graph_json.parse(raw, name)
        return [{'id': quest['key'], 'line': quest['line'],
                 'state_count': len(quest['children']),
                 'statement_count': len(quest['statements'])}
                for quest in parsed['quests']]
    if name == 'World.inc':
        ids = world_links_json.definitions((source_root / 'defineWorld.h').read_bytes())
        return [{'id': row['symbol'], **row}
                for row in world_links_json.parse_worlds(raw, ids)]
    if name == 'defineWorld.h':
        return [{'id': symbol, 'numeric_id': number}
                for symbol, number in world_links_json.definitions(raw).items()]
    if name == 'textClient.inc':
        parsed = linked_text_codec.parse_text(raw)
        return [{'id': entry['id'], 'line': entry['line'],
                 'languages': {lang: value['value'] for lang, value in entry['languages'].items()}}
                for entry in parsed['entries']]
    if name == 'defineText.h':
        return linked_text_codec.parse_defines(raw)['entries']
    return None


def sha(raw: bytes) -> str:
    return hashlib.sha256(raw).hexdigest().upper()


def reference_index(catalog: Path) -> dict:
    index = {}
    with (catalog / 'references.jsonl').open(encoding='utf-8') as stream:
        for line in stream:
            ref = json.loads(line)
            key = (ref['side'], ref['source'].casefold())
            index.setdefault(key, []).append({
                'token': ref['target_token'], 'matches': ref['matches'],
                'resolution': ref['resolution'],
                'match_side': ref.get('match_side', ref['side']),
                'cross_side': ref.get('cross_side', False)})
    return index


def catalog_index(catalog: Path) -> dict:
    with (catalog / 'files.jsonl').open(encoding='utf-8') as stream:
        return {(r['side'], r['path'].casefold()): r for r in map(json.loads, stream)}


def make_group(domain: str, runtime: Path, catalog: Path) -> dict:
    indexed = catalog_index(catalog)
    references = reference_index(catalog)
    sources = []
    records = {}
    columns = {}
    for side in ('client', 'server'):
        base = runtime / ('Client' if side == 'client' else 'Server/Resource')
        for requested in DOMAINS[domain]:
            meta = indexed.get((side, requested.casefold()))
            if meta is None:
                continue
            path = base / meta['path']
            raw = path.read_bytes()
            envelope = text_codec.pack(raw, path=f"{side}/{meta['path']}")
            if requested in legacy_resources.TABLES:
                parsed = legacy_resources.parse(requested, raw)
                named = []
                columns[f'{side}/{requested}'] = [column['label'] for column in parsed['columns']]
                for row in parsed['rows']:
                    if row['kind'] != 'record':
                        continue
                    named.append({'id': row['id'], 'line': row['line'], 'cells': row['cells']})
                records[f'{side}/{requested}'] = named
            elif requested in legacy_blocks.FILES:
                parsed = legacy_blocks.parse(requested, raw)
                records[f'{side}/{requested}'] = parsed['records']
            elif requested == 'resdata.inc':
                text = ''.join(line[1] + line[2] for line in envelope['lines'])
                records[f'{side}/{requested}'] = [
                    {'id': match.group(1), 'line': number, 'declaration': line.strip()}
                    for number, line in enumerate(text.splitlines(), 1)
                    if (match := re.search(r'\b(APP_[A-Za-z0-9_]+)\b', line))]
            else:
                other = other_records(requested, raw, base)
                if other is not None:
                    records[f'{side}/{requested}'] = other
            asset_references = [dict(ref) for ref in references.get((side, meta['path'].casefold()), [])]
            if domain == 'interface' and requested == 'resdata.inc':
                for ref in asset_references:
                    active = runtime / 'Client' / 'Theme' / 'Default' / ref['token']
                    ref['active_client_theme_path'] = f"Theme/Default/{ref['token']}"
                    ref['active_client_theme_exists'] = active.is_file()
                    ref['audit_class'] = ('active_theme_found' if active.is_file() else
                                          'missing_client_asset') if side == 'client' else 'server_ui_reference'
            sources.append({
                'side': side, 'native_path': meta['path'], 'source_sha256': sha(raw),
                'catalog_sha256': meta['sha256'],
                'catalog_stale': sha(raw) != meta['sha256'].upper(),
                'byte_length': len(raw), 'text': envelope,
                'asset_references': asset_references,
            })
    group = {'schema': 'flyff-grouped-resource-v1', 'domain': domain,
             'editable_format': 'named records for review; native edits require specialized validation',
             'source_root': str(runtime), 'sources': sources,
             'columns': columns, 'records': records}
    if domain == 'npcs':
        group['shops'] = {
            f"{source['side']}/{source['native_path']}": npc_shop_json.records(
                (runtime / ('Client' if source['side'] == 'client' else 'Server/Resource') /
                 source['native_path']).read_bytes(), source['native_path'])
            for source in sources
        }
    if domain == 'quests':
        group['titles'] = {
            f"{source['side']}/{source['native_path']}": quest_title_json.records(
                (runtime / ('Client' if source['side'] == 'client' else 'Server/Resource') /
                 source['native_path']).read_bytes(), source['native_path'])
            for source in sources
        }
    if domain == 'audio':
        for side in ('client', 'server'):
            definitions = {row['id']: row['numeric_id'] for row in
                           records.get(f'{side}/defineSound.h', [])}
            sound_dir = runtime / 'Client' / 'Sound'
            group.setdefault('linked_audio', {})[side] = [
                {**row, 'numeric_id': definitions.get(row['id']),
                 'asset_exists': bool(row['filename']) and (sound_dir / row['filename']).is_file()}
                for row in records.get(f'{side}/{audio_script_json.SCRIPT}', [])]
    if domain == 'skills':
        group['skill_titles'] = {
            f"{source['side']}/propSkill.txt": skill_title_json.records(
                (runtime / ('Client' if source['side'] == 'client' else 'Server/Resource') /
                 'propSkill.txt').read_bytes())
            for source in sources if source['native_path'] == 'propSkill.txt'
        }
    if domain == 'items':
        for side in ('client', 'server'):
            definitions = {r['id']: r['numeric_id'] for r in records.get(f'{side}/defineItem.h', [])}
            packs = records.get(f'{side}/propPackItem.inc', [])
            pack_membership = {}
            for pack in packs:
                for item in pack['items']:
                    pack_membership.setdefault(item['item_id'], []).append(pack['numeric_id'])
            group.setdefault('linked_items', {})[side] = [
                {'id': row['id'], 'numeric_id': definitions.get(row['id']),
                 'pack_ids': pack_membership.get(row['id'], []),
                 'icon_tokens': sorted({value.strip('"') for value in row['cells']
                                        if re.search(r'\.(?:dds|tga|bmp)$', value.strip('"'), re.I)})}
                for row in records.get(f'{side}/propItem.txt', [])]
    elif domain == 'movers':
        for side in ('client', 'server'):
            definitions = {r['id']: r['numeric_id'] for r in records.get(f'{side}/defineObj.h', [])}
            model_map = {}
            for row in records.get(f'{side}/mdlDyna.inc', []):
                model_map.setdefault(row['object_id'], []).append(row['model_name'])
            group.setdefault('linked_movers', {})[side] = [
                {'id': row['id'], 'numeric_id': definitions.get(row['id']),
                 'models': model_map.get(row['id'], [])}
                for row in records.get(f'{side}/propMover.txt', [])]
    elif domain == 'skills':
        for side in ('client', 'server'):
            names = {row['id'] for row in records.get(f'{side}/propSkill.txt', [])}
            labels = columns.get(f'{side}/propSkillAdd.csv', [])
            name_index = labels.index('dwName') if 'dwName' in labels else -1
            group.setdefault('skill_links', {})[side] = [
                {'id': row['id'], 'skill': row['cells'][name_index].strip() if name_index >= 0 else None,
                 'resolved': name_index >= 0 and row['cells'][name_index].strip() in names}
                for row in records.get(f'{side}/propSkillAdd.csv', [])]
    return group


def generate(group: dict, output: Path, bundle_root: Path) -> dict:
    if group.get('schema') != 'flyff-grouped-resource-v1' or group.get('domain') not in DOMAINS:
        raise ValueError('unknown grouped resource schema or domain')
    if group['domain'] in ('settings', 'gameplay'):
        source_hashes = {(source['side'], source['native_path']): source['source_sha256']
                         for source in group['sources']}
        for name in DOMAINS[group['domain']]:
            if source_hashes.get(('client', name)) == source_hashes.get(('server', name)):
                client = group.get('records', {}).get(f'client/{name}')
                server = group.get('records', {}).get(f'server/{name}')
                if client != server:
                    raise ValueError(f'paired settings edit required: {name}')
    if group['domain'] == 'skills':
        hashes = {(s['side'], s['native_path']): s['source_sha256'] for s in group['sources']}
        if hashes.get(('client', 'propSkill.txt')) == hashes.get(('server', 'propSkill.txt')) and \
           group.get('skill_titles', {}).get('client/propSkill.txt') != \
           group.get('skill_titles', {}).get('server/propSkill.txt'):
            raise ValueError('paired skill title edit required: propSkill.txt')
    if group['domain'] == 'strings':
        hashes = {(s['side'], s['native_path']): s['source_sha256'] for s in group['sources']}
        if hashes.get(('client', 'textClient.inc')) == hashes.get(('server', 'textClient.inc')) and \
           group.get('records', {}).get('client/textClient.inc') != \
           group.get('records', {}).get('server/textClient.inc'):
            raise ValueError('paired English text edit required: textClient.inc')
    if group['domain'] == 'npcs':
        source_hashes = {(source['side'], source['native_path']): source['source_sha256']
                         for source in group['sources']}
        for name in npc_shop_json.FILES:
            if source_hashes.get(('client', name)) == source_hashes.get(('server', name)) and \
               group.get('shops', {}).get(f'client/{name}') != group.get('shops', {}).get(f'server/{name}'):
                raise ValueError(f'paired NPC shop edit required: {name}')
    if group['domain'] == 'quests':
        source_hashes = {(source['side'], source['native_path']): source['source_sha256']
                         for source in group['sources']}
        for name in quest_title_json.FILES:
            if source_hashes.get(('client', name)) == source_hashes.get(('server', name)) and \
               group.get('titles', {}).get(f'client/{name}') != group.get('titles', {}).get(f'server/{name}'):
                raise ValueError(f'paired quest title edit required: {name}')
    if group['domain'] == 'worlds':
        source_hashes = {(source['side'], source['native_path']): source['source_sha256']
                         for source in group['sources']}
        if source_hashes.get(('client', 'World.inc')) == source_hashes.get(('server', 'World.inc')) and \
           group.get('records', {}).get('client/World.inc') != group.get('records', {}).get('server/World.inc'):
            raise ValueError('paired world title edit required: World.inc')
    counts = {'files': 0, 'bytes': 0, 'edited_fields': 0}
    for source in group['sources']:
        side, name = source['side'], source['native_path']
        if side not in ('client', 'server') or name.casefold() not in [n.casefold() for n in DOMAINS[group['domain']]]:
            raise ValueError('source outside domain')
        root = (output / side).resolve()
        target = (root / name).resolve()
        if not target.is_relative_to(root):
            raise ValueError('native output escapes destination')
        baseline = (bundle_root / source['baseline_path']).resolve()
        if not baseline.is_relative_to(bundle_root.resolve()):
            raise ValueError('baseline path escapes bundle')
        raw = baseline.read_bytes()
        if sha(raw) != source['source_sha256'].upper():
            raise ValueError(f'edited native content needs review: {side}/{name}')
        key = f'{side}/{name}'
        if name == 'propSkill.txt':
            # The table's named cells and all numeric gameplay fields remain fixed.
            original = legacy_resources.parse(name, raw)
            named = [{'id': row['id'], 'line': row['line'], 'cells': row['cells']}
                     for row in original['rows'] if row['kind'] == 'record']
            if group.get('records', {}).get(key) != named or \
               group.get('columns', {}).get(key) != [column['label'] for column in original['columns']]:
                raise ValueError(f'unsupported skill table edit: {key}')
            desired = group.get('skill_titles', {}).get(key)
            before = skill_title_json.records(raw)
            raw = skill_title_json.edit_bytes(raw, desired)
            counts['edited_fields'] += sum(a['english_title'] != b['english_title']
                                           for a, b in zip(before, desired))
        elif name in legacy_resources.TABLES:
            baseline = legacy_resources.parse(name, raw)
            candidate = legacy_resources.parse(name, raw)
            if group.get('columns', {}).get(key) != [column['label'] for column in baseline['columns']]:
                raise ValueError(f'column schema changed: {key}')
            named = group.get('records', {}).get(key)
            baseline_rows = {row['id']: row for row in baseline['rows'] if row['kind'] == 'record'}
            if not isinstance(named, list) or len(named) != len(baseline_rows):
                raise ValueError(f'named record count changed: {key}')
            columns = baseline['columns']
            for record in named:
                identifier = record['id']
                row = baseline_rows.get(identifier)
                if row is None or record.get('line') != row['line']:
                    raise ValueError(f'named record identity changed: {key}/{identifier}')
                values = record.get('cells')
                if not isinstance(values, list) or len(values) != len(row['cells']):
                    raise ValueError(f'named cell count changed: {key}/{identifier}')
                for index, value in enumerate(values):
                    if value == row['cells'][index]:
                        continue
                    label = columns[index]['label']
                    if label not in legacy_resources.EDITABLE[name] or not isinstance(value, str) or not re.fullmatch(r'\d+', value):
                        raise ValueError(f'unsupported edit: {key}/{identifier}/{label}@{index}')
                    legacy_resources.staged_edit(candidate, identifier, label, int(value))
                    counts['edited_fields'] += 1
            legacy_resources.require_baseline_compatible(baseline, candidate)
            raw = legacy_resources.export(candidate)
        elif name == 'World.inc':
            desired = group.get('records', {}).get(key)
            if not isinstance(desired, list):
                raise ValueError(f'world records missing: {key}')
            define_raw = (bundle_root / 'BaselineNative' / side / 'defineWorld.h').read_bytes()
            before = other_records(name, raw, bundle_root / 'BaselineNative' / side)
            raw = world_title_json.edit_bytes(raw, define_raw, desired)
            counts['edited_fields'] += sum(old['titles'].get('LANG_ENG') != new['titles'].get('LANG_ENG')
                                           for old, new in zip(before, desired))
        elif name == audio_script_json.SCRIPT:
            desired = group.get('records', {}).get(key)
            if not isinstance(desired, list):
                raise ValueError(f'sound records missing: {key}')
            original_rows = audio_script_json.records(raw)
            raw = audio_script_json.edit_bytes(raw, desired,
                                               studio_profile.original_runtime() / 'Client' / 'Sound')
            counts['edited_fields'] += sum(before['filename'] != after['filename']
                                           for before, after in zip(original_rows, desired))
        elif name in quest_title_json.FILES:
            expected = other_records(name, raw, bundle_root / 'BaselineNative' / side)
            if group.get('records', {}).get(key) != expected:
                raise ValueError(f'unsupported quest graph edit: {key}')
            desired = group.get('titles', {}).get(key)
            if not isinstance(desired, list):
                raise ValueError(f'quest title records missing: {key}')
            original_titles = quest_title_json.records(raw, name)
            raw = quest_title_json.edit_bytes(raw, name, desired)
            counts['edited_fields'] += sum(before['english_title'] != after['english_title']
                                           for before, after in zip(original_titles, desired))
        elif name in npc_shop_json.FILES:
            expected = other_records(name, raw, bundle_root / 'BaselineNative' / side)
            if group.get('records', {}).get(key) != expected:
                raise ValueError(f'unsupported NPC overview edit: {key}')
            desired = group.get('shops', {}).get(key)
            if not isinstance(desired, list):
                raise ValueError(f'NPC shop records missing: {key}')
            original_shops = npc_shop_json.records(raw, name)
            raw = npc_shop_json.edit_bytes(raw, name, desired)
            counts['edited_fields'] += sum(
                original_row['fields'][field] != edited_row['fields'][field]
                for original_row, edited_row in zip(original_shops, desired)
                for field in npc_shop_json.FIELDS)
        elif name == 'textClient.inc':
            before = other_records(name, raw, bundle_root / 'BaselineNative' / side)
            desired = group.get('records', {}).get(key)
            if not isinstance(desired, list) or len(desired) != len(before):
                raise ValueError(f'text record count changed: {key}')
            edits = []
            for old, new in zip(before, desired):
                if set(new) != set(old) or new['id'] != old['id'] or new['line'] != old['line'] or \
                   set(new['languages']) != set(old['languages']):
                    raise ValueError(f'text identity or language set changed: {key}')
                for language, value in new['languages'].items():
                    previous = old['languages'][language]
                    if value == previous:
                        continue
                    if language != 'ENG' or not isinstance(value, str) or len(value) > 500 or \
                       re.search(r'[\r\n\x00-\x08\x0b\x0c\x0e-\x1f]', value):
                        raise ValueError(f'unsupported English text edit: {key}/{old["id"]}')
                    edits.append({'id': old['id'], 'language': 'ENG',
                                  'old_value': previous, 'new_value': value})
            raw = linked_text_codec.render_text_draft(raw, sha(raw), edits)
            if other_records(name, raw, bundle_root / 'BaselineNative' / side) != desired:
                raise ValueError('English text native round-trip failed')
            counts['edited_fields'] += len(edits)
        elif name in semantic_six.NAMES:
            expected = other_records(name, raw, bundle_root / 'BaselineNative' / side)
            named = group.get('records', {}).get(key)
            if not isinstance(named, list) or len(named) != len(expected):
                raise ValueError(f'gameplay record count changed: {key}')
            edits = []
            for actual_record, expected_record in zip(named, expected):
                if {k: v for k, v in actual_record.items() if k != 'fields'} != \
                   {k: v for k, v in expected_record.items() if k != 'fields'}:
                    raise ValueError(f'gameplay identity changed: {key}')
                actual_fields = actual_record.get('fields')
                expected_fields = expected_record['fields']
                if not isinstance(actual_fields, list) or len(actual_fields) != len(expected_fields):
                    raise ValueError(f'gameplay field count changed: {key}')
                for index, (field, original_field) in enumerate(zip(actual_fields, expected_fields)):
                    if field.get('name') != original_field['name'] or set(field) != {'name', 'value'}:
                        raise ValueError(f'gameplay field identity changed: {key}')
                    if field['value'] != original_field['value']:
                        if field['name'].startswith(('column_', 'argument_')):
                            raise ValueError(f'gameplay field meaning unverified: {key}')
                        old_value, new_value = original_field['value'], field['value']
                        if re.fullmatch(r'[+-]?(?:\d+(?:\.\d*)?|\.\d+|0x[0-9A-Fa-f]+)', old_value) and \
                           not re.fullmatch(r'[+-]?(?:\d+(?:\.\d*)?|\.\d+|0x[0-9A-Fa-f]+)', new_value):
                            raise ValueError(f'gameplay numeric field requires a number: {key}')
                        edits.append({'line': actual_record['line'], 'field': index,
                                      'value': field['value']})
            raw = semantic_six.edit_bytes(name, raw, edits, 'Client' if side == 'client' else 'Server')
            counts['edited_fields'] += len(edits)
        elif name in semantic_four.NAMES:
            baseline_doc = semantic_four.inspect(name, raw)
            expected = other_records(name, raw, bundle_root / 'BaselineNative' / side)
            named = group.get('records', {}).get(key)
            if not isinstance(named, list) or len(named) != len(expected):
                raise ValueError(f'setting record count changed: {key}')
            changes = []
            for actual_record, expected_record in zip(named, expected):
                if {k: v for k, v in actual_record.items() if k != 'fields'} != \
                   {k: v for k, v in expected_record.items() if k != 'fields'}:
                    raise ValueError(f'setting identity changed: {key}')
                actual_fields = actual_record.get('fields')
                expected_fields = expected_record['fields']
                if not isinstance(actual_fields, list) or len(actual_fields) != len(expected_fields):
                    raise ValueError(f'setting field count changed: {key}')
                for field, original_field in zip(actual_fields, expected_fields):
                    if field.get('name') != original_field['name'] or set(field) != {'name', 'value'}:
                        raise ValueError(f'setting field identity changed: {key}')
                    if field['value'] != original_field['value']:
                        changes.append({'record': actual_record['id'], 'field': field['name'],
                                        'value': field['value']})
            raw = semantic_four.export(baseline_doc, raw, changes)
            counts['edited_fields'] += len(changes)
        elif key in group.get('records', {}):
            if name in legacy_blocks.FILES:
                expected = legacy_blocks.parse(name, raw)['records']
            elif name == 'resdata.inc':
                text = text_codec.decode(raw)[0]
                expected = [{'id': match.group(1), 'line': number, 'declaration': line.strip()}
                            for number, line in enumerate(text.splitlines(), 1)
                            if (match := re.search(r'\b(APP_[A-Za-z0-9_]+)\b', line))]
            else:
                expected = other_records(name, raw, bundle_root / 'BaselineNative' / side)
            if group['records'][key] != expected:
                raise ValueError(f'unsupported named record edit: {key}')
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(raw)
        counts['files'] += 1
        counts['bytes'] += len(raw)
    return counts


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('command', choices=('export', 'generate', 'verify'))
    parser.add_argument('--output', type=Path)
    parser.add_argument('--domain', choices=tuple(DOMAINS),
                        help='Process one related resource group')
    args = parser.parse_args()
    catalog, runtime = studio_profile.selected('original')
    directory = args.output or studio_profile.WORK / 'ResourceStudioGroupedOriginal'
    directory.mkdir(parents=True, exist_ok=True)
    report = {}
    for domain in ((args.domain,) if args.domain else DOMAINS):
        path = directory / f'{domain}.json'
        if args.command == 'export':
            group = make_group(domain, runtime, catalog)
            for source in group['sources']:
                relative = Path('BaselineNative') / source['side'] / source['native_path']
                baseline = directory / relative
                baseline.parent.mkdir(parents=True, exist_ok=True)
                baseline.write_bytes(text_codec.unpack(source.pop('text')))
                source['baseline_path'] = relative.as_posix()
            path.write_text(json.dumps(group, ensure_ascii=False, separators=(',', ':')), encoding='utf-8')
            report[domain] = {'sources': len(group['sources']),
                              'unresolved_assets': sum(r['resolution'] != 'unique'
                                                       for s in group['sources'] for r in s['asset_references'])}
        else:
            group = json.loads(path.read_text(encoding='utf-8'))
            counts = generate(group, directory / 'GeneratedNative', directory)
            if args.command == 'verify':
                mismatches = []
                for s in group['sources']:
                    base = runtime / ('Client' if s['side'] == 'client' else 'Server/Resource')
                    actual = (base / s['native_path']).read_bytes()
                    generated = (directory / 'GeneratedNative' / s['side'] / s['native_path']).read_bytes()
                    if actual != generated:
                        mismatches.append(f"{s['side']}/{s['native_path']}")
                counts['matches_current_original'] = not mismatches
                counts['mismatches'] = mismatches
            report[domain] = counts
    print(json.dumps(report, ensure_ascii=False))


if __name__ == '__main__':
    main()
