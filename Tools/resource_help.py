"""Plain-language Resource Studio help for the supported, characterized formats.

Descriptions cover the parsed fields only. An unknown engine range is stated
as unknown; the editor's validation range is a separate concern.
"""

from __future__ import annotations

import legacy_resources as tables
import legacy_blocks as blocks
import legacy_ui as ui


def field(label, meaning, editable=False, accepted='unknown', impact='', reference=''):
    return {'label': label, 'meaning': meaning, 'editable': editable,
            'accepted_values': accepted, 'change_impact': impact or 'Review in an isolated build before use.',
            'reference': reference}


SCHEMAS = {
    'propItem.txt': {
        'purpose': 'Item properties used by game items.',
        'fields': {
            'dwID': field('Item ID', 'The symbolic name that identifies this item.', reference='defineItem.h'),
            'dwPackMax': field('Stack limit', 'Maximum items allowed in one stack.', True, 'Positive integer; Studio accepts 1 to 2,147,483,647.', 'Changes inventory stack sizes.'),
            'dwCost': field('Cost', 'The item cost value recorded in this table.', True, 'Integer 0 to 2,147,483,647.', 'May change prices or value calculations; verify the relevant game path.'),
            'dwItemLV': field('Item level', 'The item level value recorded in this table.', True, 'Integer 0 to 2,147,483,647.', 'May change level requirements or item calculations; verify the relevant game path.'),
            'dwItemKind3': field('Item subtype', 'A symbolic category for the item.', reference='Item-kind definitions in source code'),
        }, 'draft_field': 'dwCost', 'draft_value': 'plus_one'},
    'propSkill.txt': {
        'purpose': 'Skill properties.',
        'fields': {
            'dwID': field('Skill ID', 'The symbolic name that identifies this skill.'),
            'dwProbability': field('Probability', 'A probability value recorded for the skill; exact scaling is not established.', accepted='unknown'),
            'dwSkillTime': field('Skill time', 'A time value recorded for the skill; units and use depend on game code.', accepted='unknown'),
        }},
    'propSkillAdd.csv': {
        'purpose': 'Values for individual skill levels.',
        'fields': {
            'dwID': field('Skill-level row ID', 'The symbolic identity for this level row.'),
            'dwName': field('Skill reference', 'The skill this row belongs to.', reference='propSkill.txt dwID'),
            'dwSkillLvl': field('Skill level', 'The skill level for this row.', accepted='Positive integer.'),
            'dwProbability': field('Probability', 'A probability value at this skill level; exact scaling is not established.'),
            'dwSkillTime': field('Skill time', 'A time value at this skill level; exact units are not established.'),
        }},
    'propMover.txt': {
        'purpose': 'Monster and other mover properties.',
        'fields': {
            'dwID': field('Mover ID', 'The symbolic name for this mover.', reference='defineObj.h or other mover definitions'),
            'dwAI': field('AI reference', 'The AI identifier recorded for this mover; behavior requires source review.'),
            'dwLevel': field('Level', 'The mover level value.', True, 'Positive integer; Studio accepts 1 to 2,147,483,647.', 'Changes level-dependent game behavior.'),
            'dwExpValue': field('Experience value', 'Experience value recorded for this mover.', True, 'Integer 0 to 2,147,483,647.', 'Changes experience awarded where this field is used.'),
        }, 'draft_field': 'dwExpValue', 'draft_value': 'plus_one'},
    'defineItem.h': {
        'purpose': 'Numeric IDs assigned to symbolic item names.',
        'fields': {
            'id': field('Item name', 'The symbolic item identifier used by other resource files.', reference='propItem.txt and item references'),
            'numeric_id': field('Numeric item ID', 'The numeric value assigned to this item name.', True, 'Nonnegative integer; must remain unique.', 'Changing an existing ID can break saved items and references.'),
            'line': field('Source line', 'Location of this definition in the original file; shown for review.'),
        }, 'draft_field': 'numeric_id', 'draft_value': 'next_unused'},
    'defineObj.h': {
        'purpose': 'Numeric IDs assigned to object names.',
        'fields': {
            'id': field('Object name', 'The symbolic object identifier.', reference='mdlDyna.inc and mover references'),
            'numeric_id': field('Numeric object ID', 'The numeric value assigned to this object name.', True, 'Nonnegative integer; must remain unique.', 'Changing an existing ID can break object references.'),
            'line': field('Source line', 'Location of this definition in the original file; shown for review.'),
        }, 'draft_field': 'numeric_id', 'draft_value': 'next_unused'},
    'mdlDyna.inc': {
        'purpose': 'Associations between named models and object IDs.',
        'fields': {
            'record_key': field('Studio key', 'Model reference and source line used to identify this row in Studio.'),
            'model_name': field('Model name', 'The model name in this row.', True, 'Existing model name syntax.', 'Changes which model name this row registers.'),
            'object_id': field('Object reference', 'The object identifier associated with the model.', True, 'Existing symbolic or numeric object ID.', 'Changes which object uses this model.', 'defineObj.h'),
            'model_type': field('Model type', 'The model category specified by the resource.'),
            'asset': field('Asset file', 'The model asset filename when this row contains one.'),
            'line': field('Source line', 'Location of this model row in the original file.'),
        }, 'draft_field': 'model_name', 'draft_value': 'same'},
    'propPackItem.inc': {
        'purpose': 'Pack definitions and their contained item references.',
        'fields': {
            'id': field('Pack ID', 'The numeric identity of this pack.'),
            'numeric_id': field('Numeric pack ID', 'The same pack identity as an integer.'),
            'duration_minutes': field('Duration in minutes', 'The duration value stored on the pack header.', True, 'Nonnegative integer.', 'Changes the pack duration where used by game code.'),
            'items': field('Contained items', 'Item entries inside this pack block.', reference='defineItem.h'),
            'item_id': field('Contained item ID', 'The symbolic ID of one item in the pack.', reference='defineItem.h'),
            'ability_option': field('Ability option', 'The option integer stored with this item; exact meaning is not established.'),
            'quantity': field('Quantity', 'The quantity stored for this item.', accepted='Nonnegative integer in characterized records.'),
            'line': field('Source line', 'Location of this pack or item row in the original file.'),
        }, 'draft_field': 'duration_minutes', 'draft_value': 'plus_one'},
    'resdata.inc': {
        'purpose': 'Window layouts, controls, images, and English labels.',
        'fields': {
            'record_key': field('Studio key', 'Window or control ID plus source line; distinguishes repeated variants.'),
            'id': field('Window or control ID', 'Symbolic ID used by the game UI.', reference='ResData.h'),
            'image': field('Image', 'Image filename used by this window or control.', True, 'An existing image in the resource tree.', 'Changes the artwork displayed by this UI element.'),
            'width': field('Window width', 'Width value in the window header.', True, 'Positive integer up to 32,767.', 'Changes window size.'),
            'height': field('Window height', 'Height value in the window header.', True, 'Positive integer up to 32,767.', 'Changes window size.'),
            'x1': field('Left coordinate', 'First horizontal control coordinate.', True, 'Integer -32,768 to 32,767.', 'Moves or resizes the control.'),
            'y1': field('Top coordinate', 'First vertical control coordinate.', True, 'Integer -32,768 to 32,767.', 'Moves or resizes the control.'),
            'x2': field('Right coordinate', 'Second horizontal control coordinate.', True, 'Integer -32,768 to 32,767.', 'Moves or resizes the control.'),
            'y2': field('Bottom coordinate', 'Second vertical control coordinate.', True, 'Integer -32,768 to 32,767.', 'Moves or resizes the control.'),
            'style': field('Style value', 'Flags controlling appearance or behavior; exact flags require source review.', reference='WndStyle.h'),
            'type': field('Control type', 'The kind of control, such as a button.', reference='WndStyle.h'),
            'title_eng': field('English title', 'English visible label recorded in the resource.'),
            'help_eng': field('English help', 'English help text for a window when present.'),
            'tooltip_eng': field('English tooltip', 'English help text for a control when present.'),
            'line': field('Source line', 'Location of this UI element in the original file.'),
            'controls': field('Controls', 'The controls that belong to this window.'),
        }, 'draft_field': 'width', 'draft_value': 'plus_one'},
    'ResData.h': {
        'purpose': 'Numeric IDs for UI windows and controls.',
        'fields': {
            'record_key': field('Studio key', 'Symbolic ID plus source line.'),
            'id': field('UI ID', 'Symbolic UI identifier.', reference='resdata.inc'),
            'numeric_id': field('Numeric UI ID', 'Numeric value assigned to this identifier.'),
            'line': field('Source line', 'Location of this definition in the original file.'),
        }},
    'WndStyle.h': {
        'purpose': 'Numeric UI style and control-type definitions.',
        'fields': {
            'record_key': field('Studio key', 'Symbolic ID plus source line.'),
            'id': field('Style ID', 'Symbolic style or control-type identifier.', reference='resdata.inc'),
            'numeric_id': field('Numeric style ID', 'Numeric value assigned to this style.'),
            'line': field('Source line', 'Location of this definition in the original file.'),
        }},
}


def schema_for(name):
    return SCHEMAS[name]


def example_for(doc):
    """A source-derived draft; never modifies or deploys the given document."""
    name = doc.get('table', doc.get('resource'))
    schema = SCHEMAS[name]
    records = doc.get('records') or doc.get('applets') or doc.get('definitions') or [r for r in doc.get('rows', []) if r.get('kind') == 'record']
    if name == 'resdata.inc':
        records = doc['applets']
    record = next((r for r in records if not str(r.get('id', '')).endswith('_DEFAULT')), None)
    if record is None:
        record = records[0] if records else None
    if not record:
        return {'file': name, 'draft': 'No active records found in this source.', 'editable': False}
    key = record.get('record_key', record.get('id'))
    field_name = schema.get('draft_field')
    if field_name is None:
        return {'file': name, 'record': key, 'draft': 'Open this record and review its named fields. Editing is not enabled for this format.', 'editable': False}
    old = (record.get('values', {}).get(field_name) or {}).get('value') if 'values' in record else record.get(field_name)
    if old is None:
        return {'file': name, 'record': key, 'draft': 'Review this record before proposing a change.', 'editable': False}
    target = schema['draft_value']
    if target == 'plus_one':
        target = old + 1
    elif target == 'same':
        target = old
    elif target == 'next_unused':
        target = 'choose an unused numeric ID after checking saved data and references'
    return {'file': name, 'record': key, 'field': field_name, 'current_value': old,
            'draft_value': target, 'editable': True, 'note': 'Example only. Stage and validate an isolated copy before testing.'}


def check_coverage():
    expected = set(tables.TABLES) | set(blocks.FILES) | set(ui.FILES)
    if set(SCHEMAS) != expected:
        raise ValueError('Resource help file coverage differs from supported codecs')
    for name, fields in SCHEMAS.items():
        if not fields['purpose'] or not fields['fields']:
            raise ValueError('Missing resource purpose or field help: ' + name)
        for key, help_text in fields['fields'].items():
            if not key or not all(help_text.get(part) is not None for part in ('label', 'meaning', 'accepted_values', 'change_impact', 'reference')):
                raise ValueError(f'Unlabeled field in {name}: {key}')
    return len(SCHEMAS)


def check_document_fields(doc):
    """Fail if a field shown by the Studio lacks plain-language help."""
    name = doc.get('table', doc.get('resource'))
    help_fields = set(SCHEMAS[name]['fields'])
    if name in tables.TABLES:
        presented = set(tables.TABLES[name][2])
    elif name in ui.FILES:
        if name == 'resdata.inc':
            presented = {key for applet in doc['applets'] for key in applet}
            presented |= {key for applet in doc['applets'] for control in applet['controls'] for key in control}
        else:
            presented = {key for definition in doc['definitions'] for key in definition}
    else:
        presented = {key for record in doc['records'] for key in record}
        if name == 'propPackItem.inc':
            presented |= {key for record in doc['records'] for item in record['items'] for key in item}
    missing = presented - help_fields
    if missing:
        raise ValueError(f'Missing field help for {name}: {sorted(missing)}')
    return len(presented)
