"""Plain-language, source-derived guidance for grouped Original resources.

This is display metadata only. The native generator and its edit allowlists are
the authority for which changes may be exported.
"""
from __future__ import annotations

from pathlib import Path


DOMAINS = {
    'items': ('Items and packs', 'Item properties, IDs, and box contents are linked. Keep saved item IDs stable.', 'Open a named item in the field editor to draft one supported property.'),
    'movers': ('Monsters and models', 'Mover rows connect monster stats to object IDs and model files.', 'Open a named mover in the field editor to draft one supported property.'),
    'skills': ('Skills and additions', 'A skill definition and its level rows describe one ability together.', 'English skill titles have a paired draft control below; numeric skill IDs stay fixed.'),
    'interface': ('Interface windows', 'Window declarations, control IDs, images, and style constants form one UI.', 'Inspect the source and existing image references before changing any layout.'),
    'npcs': ('NPCs and shops', 'NPC entries connect dialog, menus, and vendor rows.', 'Review the shop tab, item category, job filter, and rarity index range before drafting a paired shop change.'),
    'quests': ('Quests', 'Quest graph IDs, conditions, and visible titles are separate linked records.', 'The English title draft edits the paired Client and Server title only.'),
    'worlds': ('Worlds', 'A world ID, folder, and display title must resolve together.', 'The English title draft edits the paired Client and Server title only.'),
    'strings': ('Text and translations', 'Text IDs connect game code to localized messages.', 'The English text draft changes one visible message while preserving its ID and other languages.'),
    'settings': ('Rates and starting values', 'These files define numeric rates, progression, job grants, and labels.', 'Use the named-field editor; unknown token positions remain locked.'),
    'gameplay': ('Gameplay tables', 'Drops, karma, motion, party skill, and item effect rows are grouped here.', 'Use the named-field editor only where a field meaning is verified.'),
    'audio': ('Sounds', 'Sound IDs connect code references to WAV assets.', 'The filename draft requires an existing Original Client sound file.'),
}

FILE_FIELDS = {
    'World.inc': {'english_title': ('English world title', 'Visible title for this world; the numeric world ID and folder stay fixed.')},
    'propQuest.inc': {'english_title': ('English quest title', 'Visible English quest name; quest ID and requirements stay fixed.')},
    'propQuest-RequestBox.inc': {'english_title': ('English quest title', 'Visible English quest name; quest ID and requirements stay fixed.')},
    'PropQuest-DungeonandPK.inc': {'english_title': ('English quest title', 'Visible English quest name; quest ID and requirements stay fixed.')},
    'textClient.inc': {'english_text': ('English game text', 'Visible message for this text ID; other languages stay unchanged.')},
    'Client/sound.inc': {'filename': ('WAV filename', 'Existing WAV asset referenced by this sound symbol; numeric sound ID stays fixed.')},
    'character.inc': {'english_name': ('NPC name', 'Name shown for this NPC; shop and dialog references are separate.'),
                      'dialog_file': ('Dialog file', 'Dialog script linked to this NPC; verify that the file exists.')},
    'character-school.inc': {'english_name': ('NPC name', 'Name shown for this NPC; shop and dialog references are separate.')},
    'resdata.inc': {'declaration': ('Window declaration', 'Source declaration for the UI element; inspect its IDs and referenced images together.')},
    'propMotion.txt': {'szDesc': ('Motion description', 'Visible description for this motion. A draft changes paired Client and Server text while keeping its motion ID and icon.')},
}

EXAMPLE_FIELDS = {
    'items': ('dwCost', 'Changing an item cost requires checking shops, sales, and value calculations.'),
    'movers': ('dwExpValue', 'Changing an experience value needs a monster reward test.'),
    'skills': ('english_title', 'Rename a skill without changing its numeric ID or level rows.'),
    'interface': ('declaration', 'Find the matching image and control IDs before editing a window.'),
    'npcs': ('english_name', 'Find the NPC and review its linked shop or dialog.'),
    'quests': ('english_title', 'Rename one quest in English while preserving its graph.'),
    'worlds': ('english_title', 'Rename one world in English while preserving its folder and ID.'),
    'strings': ('english_text', 'Change the English message for one fixed text ID.'),
    'settings': ('itemDropRate', 'Change only a named rate and check the numeric effect in game.'),
    'gameplay': ('named value', 'Unknown column or argument positions must stay unchanged.'),
    'audio': ('filename', 'Point a sound symbol to a WAV file that already exists.'),
}


def describe(domain: str, records: list[dict], schema_for) -> dict:
    if domain not in DOMAINS:
        raise ValueError('Unknown grouped domain')
    title, purpose, action = DOMAINS[domain]
    field, note = EXAMPLE_FIELDS[domain]
    example = next((row for row in records if isinstance(row.get('id'), str)), None)
    fields_by_file = {}
    for source_file in {row.get('source_file', '') for row in records}:
        names = dict(FILE_FIELDS.get(source_file, {}))
        try:
            schema = schema_for(Path(source_file).name)
        except (KeyError, ValueError):
            schema = None
        if schema:
            for key, item in schema.get('fields', {}).items():
                names[key] = (item['label'], item['meaning'])
        fields_by_file[source_file] = {key: {'label': value[0], 'meaning': value[1]}
                                       for key, value in names.items()}
    return {'title': title, 'purpose': purpose, 'next_step': action,
            'example': {'record': example['id'] if example else None, 'field': field, 'note': note},
            'fields_by_file': fields_by_file,
            'unknown_fields': 'A field without verified loader meaning is shown for tracing, not offered as a typed edit.'}
