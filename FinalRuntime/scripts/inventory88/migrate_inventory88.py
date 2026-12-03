"""Offline, lossless conversion of a v5 42+26 inventory record to 88+26.

This module never connects to SQL.  A caller must back up and validate a
disposable character row before applying its returned strings.
"""

from __future__ import annotations

from dataclasses import dataclass
import argparse
import json
from pathlib import Path

OLD_BAG = 42
NEW_BAG = 88
EQUIPMENT = 26
OLD_TOTAL = OLD_BAG + EQUIPMENT
NEW_TOTAL = NEW_BAG + EQUIPMENT
NULL_ID = 0xFFFFFFFF


@dataclass(frozen=True)
class InventoryFields:
    inventory: str
    index: str
    object_index: str


def _tokens(raw: str, expected: int) -> list[int]:
    if not raw.endswith('$'):
        raise ValueError('missing inventory terminator')
    values = raw[:-1].split('/')
    if values and values[-1] == '':
        values.pop()
    if len(values) != expected:
        raise ValueError(f'expected {expected} entries, found {len(values)}')
    result = [int(value) for value in values]
    if any(value < -1 or value > NULL_ID for value in result):
        raise ValueError('index outside DWORD range')
    result = [NULL_ID if value == -1 else value for value in result]
    return result


def _map(value: int) -> int:
    if value == NULL_ID:
        return value
    if value >= OLD_TOTAL:
        raise ValueError(f'legacy index out of range: {value}')
    return value if value < OLD_BAG else value + (NEW_BAG - OLD_BAG)


def _encode(values: list[int]) -> str:
    # Existing C++ uses sprintf("%d", DWORD), so NULL_ID is persisted as -1.
    return '/'.join(str(-1 if value == NULL_ID else value) for value in values) + '/$'


def convert_legacy(fields: InventoryFields) -> InventoryFields:
    """Translate one verified legacy row; refuse mixed or malformed formats."""
    old_index = _tokens(fields.index, OLD_TOTAL)
    old_object_index = _tokens(fields.object_index, OLD_TOTAL)

    new_index = list(range(NEW_BAG)) + [NULL_ID] * EQUIPMENT
    new_object_index = list(range(NEW_BAG)) + [NULL_ID] * EQUIPMENT
    for old_slot in range(OLD_TOTAL):
        new_slot = _map(old_slot)
        new_index[new_slot] = _map(old_index[old_slot])
        new_object_index[new_slot] = _map(old_object_index[old_slot])

    if not fields.inventory.endswith('$'):
        raise ValueError('missing item terminator')
    rows = fields.inventory[:-1].split('/')
    if rows and rows[-1] == '':
        rows.pop()
    seen: set[int] = set()
    migrated: list[str] = []
    for row in rows:
        first, separator, rest = row.partition(',')
        if not separator:
            raise ValueError('malformed inventory item')
        old_slot = int(first)
        new_slot = _map(old_slot)
        if new_slot in seen:
            raise ValueError(f'duplicate inventory item slot: {old_slot}')
        seen.add(new_slot)
        migrated.append(f'{new_slot},{rest}')

    return InventoryFields(
        inventory='/'.join(migrated) + ('/' if migrated else '') + '$',
        index=_encode(new_index),
        object_index=_encode(new_object_index),
    )


def main() -> None:
    parser = argparse.ArgumentParser(description='Offline inventory-88 row conversion; no SQL writes')
    parser.add_argument('input', type=Path, help='JSON with inventory, index, object_index')
    parser.add_argument('output', type=Path, help='new JSON path; must not exist')
    args = parser.parse_args()
    if args.output.exists():
        raise SystemExit('output already exists; refusing to overwrite')
    raw = json.loads(args.input.read_text(encoding='utf-8'))
    fields = InventoryFields(raw['inventory'], raw['index'], raw['object_index'])
    migrated = convert_legacy(fields)
    payload = {
        'format_version': 2,
        'source_format_version': 1,
        'inventory': migrated.inventory,
        'index': migrated.index,
        'object_index': migrated.object_index,
    }
    args.output.write_text(json.dumps(payload, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    print(f"Converted legacy row; inventory={len(payload['inventory'])} bytes, "
          f"index={len(payload['index'])} bytes, object_index={len(payload['object_index'])} bytes")


if __name__ == '__main__':
    main()
