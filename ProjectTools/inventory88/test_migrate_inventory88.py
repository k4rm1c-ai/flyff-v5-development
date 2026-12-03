from migrate_inventory88 import (
    EQUIPMENT,
    InventoryFields,
    NEW_BAG,
    NEW_TOTAL,
    NULL_ID,
    OLD_BAG,
    OLD_TOTAL,
    convert_legacy,
)
import random


def enc(values):
    return '/'.join(map(str, values)) + '/$'


def test_equipment_mapping_and_new_bag_slots():
    indices = list(range(OLD_BAG)) + [NULL_ID] * EQUIPMENT
    obj = list(range(OLD_BAG)) + [NULL_ID] * EQUIPMENT
    indices[42] = 42
    obj[42] = 42
    old = InventoryFields('41,123,0/42,456,1/59,789,1/$', enc(indices), enc(obj))
    new = convert_legacy(old)
    assert new.inventory == '41,123,0/88,456,1/105,789,1/$'
    values = new.index[:-1].rstrip('/').split('/')
    assert len(values) == NEW_TOTAL
    assert list(map(int, values[42:88])) == list(range(42, 88))
    assert int(values[88]) == 88
    assert int(values[89]) == -1
    assert new.object_index.endswith('/$')


def test_reject_ambiguous_or_corrupt_rows():
    indices = enc(list(range(OLD_TOTAL)))
    obj = enc(list(range(OLD_TOTAL)))
    for inventory in ('42,1/42,2/$', '68,1/$', '42,1/', 'bad/$'):
        try:
            convert_legacy(InventoryFields(inventory, indices, obj))
        except ValueError:
            pass
        else:
            raise AssertionError(f'accepted {inventory!r}')


def test_random_legacy_index_permutations_preserve_references():
    rng = random.Random(88)
    for _ in range(100):
        shuffled = list(range(OLD_TOTAL))
        rng.shuffle(shuffled)
        obj = [0] * OLD_TOTAL
        for position, physical in enumerate(shuffled):
            obj[physical] = position
        old = InventoryFields('42,456,1/59,789,1/$', enc(shuffled), enc(obj))
        new = convert_legacy(old)
        new_indices = [int(v) for v in new.index[:-1].rstrip('/').split('/')]
        new_obj = [int(v) for v in new.object_index[:-1].rstrip('/').split('/')]
        for old_position, physical in enumerate(shuffled):
            position = old_position if old_position < OLD_BAG else old_position + 46
            new_physical = physical if physical < OLD_BAG else physical + 46
            assert new_indices[position] == new_physical
            assert new_obj[new_physical] == position


def test_worst_valid_index_strings_fit_existing_sql_columns():
    # Every valid reference is 0..113 or NULL_ID, serialized as -1.
    longest = enc([113] * NEW_TOTAL)
    nulls = enc([-1] * NEW_TOTAL)
    assert len(longest) == 457
    assert len(nulls) == 343
    assert max(len(longest), len(nulls)) < 500


if __name__ == '__main__':
    test_equipment_mapping_and_new_bag_slots()
    test_reject_ambiguous_or_corrupt_rows()
    test_random_legacy_index_permutations_preserve_references()
    test_worst_valid_index_strings_fit_existing_sql_columns()
    print('PASS: legacy 42+26 to 88+26 indices and malformed-row rejection')
