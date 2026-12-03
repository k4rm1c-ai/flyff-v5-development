"""Hash-guarded, paired NPC vendor drafts outside the Original game runtime."""
from __future__ import annotations

import copy
import hashlib
import json
import re
import shutil
import tempfile
from pathlib import Path

import grouped_original_json
import npc_shop_json
import studio_profile

FILES = frozenset(npc_shop_json.FILES)
HELP = {
    'vendor_slot': ('Shop tab', '0–3. The native NPC has exactly four vendor tabs.', '0'),
    'item_kind3': ('Item category', 'An IK3 symbol from defineItemkind.h; this selects a category, not one item ID.', 'IK3_SWD'),
    'item_job': ('Job filter', '-1 shows all jobs; otherwise only items with this exact job ID are eligible.', '1'),
    'unique_min': ('Minimum rarity index', 'Lowest item rarity index considered by the native shop generator (0–399).', '15'),
    'unique_max': ('Maximum rarity index', 'Highest item rarity index considered; must be at least the minimum (0–399).', '27'),
    'total_number': ('Stored legacy total', 'The loader stores this number, but the current shop generator does not read it. Kept read only.', '50'),
}
EDITABLE = frozenset(HELP) - {'total_number'}


def field_guide() -> list[dict]:
    return [{'field': field, 'label': label, 'help': help_text, 'example': example,
             'editable': field in EDITABLE}
            for field, (label, help_text, example) in HELP.items()]


def _kinds(root: Path) -> set[str]:
    path = root / 'Source' / 'resource' / 'defineItemkind.h'
    text = path.read_text(encoding='latin-1')
    return set(re.findall(r'^\s*#define\s+(IK3_[A-Za-z0-9_]+)\b', text, re.M))


def save(payload: dict, *, root: Path | None = None,
         bundle: Path | None = None, drafts: Path | None = None) -> dict:
    if not isinstance(payload, dict) or set(payload) != {'source_file', 'id', 'field', 'value'}:
        raise ValueError('Choose one NPC shop row and one named field')
    name, identifier, field, value = (payload[key] for key in
                                      ('source_file', 'id', 'field', 'value'))
    if name not in FILES or not isinstance(identifier, str) or not identifier:
        raise ValueError('Unknown NPC shop row')
    if field not in EDITABLE or not isinstance(value, str) or len(value) > 80:
        raise ValueError('Choose an editable NPC shop field and a short value')
    root = root or studio_profile.original_runtime()
    bundle = bundle or studio_profile.WORK / 'ResourceStudioGroupedOriginal'
    drafts = drafts or studio_profile.WORK / 'Drafts' / 'OriginalFinal'
    if field == 'item_kind3' and value not in _kinds(root):
        raise ValueError('Item category is not defined in defineItemkind.h')
    original = json.loads((bundle / 'npcs.json').read_text(encoding='utf-8'))
    if Path(original['source_root']).resolve() != root.resolve():
        raise ValueError('NPC bundle targets a different game root')
    draft = copy.deepcopy(original)
    previous = None
    for side in ('client', 'server'):
        source = next((source for source in draft['sources']
                       if source['side'] == side and source['native_path'] == name), None)
        if source is None:
            raise ValueError('Paired NPC source is missing')
        live = root / ('Client' if side == 'client' else 'Server/Resource') / name
        if hashlib.sha256(live.read_bytes()).hexdigest().upper() != source['source_sha256'].upper():
            raise ValueError('NPC source changed; re-export grouped JSON')
        rows = draft['shops'][f'{side}/{name}']
        row = next((row for row in rows if row['id'] == identifier), None)
        if row is None:
            raise ValueError('Unknown NPC shop row')
        before = row['fields'][field]
        if previous is not None and previous != before:
            raise ValueError('Paired NPC shop values differ')
        previous = before
        row['fields'][field] = value
    if previous == value:
        raise ValueError('Value is unchanged')
    digest = hashlib.sha256(json.dumps([name, identifier, field, value,
                                         [source['source_sha256'] for source in draft['sources']]],
                                        sort_keys=True).encode('utf-8')).hexdigest()[:16]
    destination = drafts / 'GroupedNpcShops' / digest
    if destination.exists():
        raise ValueError('This NPC shop draft already exists')
    destination.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='npc-shop-', dir=destination.parent) as temporary:
        staged = Path(temporary)
        result = grouped_original_json.generate(draft, staged / 'Native', bundle)
        if result['edited_fields'] != 2:
            raise ValueError('NPC shop draft did not change both native copies')
        (staged / 'npcs.json').write_text(json.dumps(draft, ensure_ascii=False,
                                                  separators=(',', ':')), encoding='utf-8')
        (staged / 'review.json').write_text(json.dumps({
            'npc_row': identifier, 'source_file': name, 'field': field,
            'label': HELP[field][0], 'before': previous, 'after': value,
            'client_server_edits': 2, 'runtime_modified': False,
        }, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
        shutil.copytree(staged, destination)
    return {'saved': str(destination), 'runtime_modified': False,
            'validation': 'source hashes, known field, paired native generation',
            'before': previous, 'after': value}
