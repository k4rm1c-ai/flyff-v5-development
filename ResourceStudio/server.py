"""Local Resource Studio preview. Game runtimes are read-only."""
from __future__ import annotations

import json
import copy
import base64
import hashlib
import os
import re
import sys
import subprocess
import threading
import tempfile
import shutil
from contextvars import ContextVar
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import parse_qs, urlsplit

HERE = Path(__file__).resolve().parent
import studio_profile as workspace_profile
WORK = workspace_profile.WORK
ORIGINAL_INSTALL = WORK == HERE
AUTHORING = (HERE.parent / 'Server' / 'Resource' if ORIGINAL_INSTALL
             else WORK / 'B230BabyPetFamilies' / 'AuthoringBaby')
PETS = WORK / 'B231PetStudioCatalog' / 'catalog.json'
DRAFTS = HERE / 'Drafts'
TOOLS = HERE.parent / 'Tools'
sys.path.insert(0, str(TOOLS if TOOLS.is_dir() else WORK / 'Tools'))
import legacy_resources as codec
import legacy_blocks as blocks
import resource_help as help_docs
import server_db_snapshot
import server_control
import anticheat_center
import database_health
import source_center
import source_symbol_index
import client_center
import semantic_six
import semantic_four
import asset_preview
import linked_text_codec
import lossless_text_json
import grouped_original_json
import grouped_guidance
import npc_shop_studio
import original_text_studio

DOCS = ({name: codec.parse(name, (AUTHORING / name).read_bytes()) for name in codec.TABLES}
        if ORIGINAL_INSTALL else
        {name: json.loads((AUTHORING / (name + '.json')).read_text(encoding='utf-8'))
         for name in codec.TABLES})
ROWS = {name: {r['id']: r for r in doc['rows'] if r['kind'] == 'record'} for name, doc in DOCS.items()}
PETS_DATA = json.loads(PETS.read_text(encoding='utf-8')) if PETS.is_file() else []
INDEX = {name: [{'id': r['id'], 'line': r['line'], 'name': r['cells'][2].strip('"') if len(r['cells']) > 2 else ''}
                for r in rows.values()] for name, rows in ROWS.items()}
SOURCE = (HERE.parent / 'Source' / 'resource' if ORIGINAL_INSTALL
          else WORK / 'B230BabyPetFamilies' / 'Source' / 'resource')
OTHER_FILES = sorted(p.name for p in SOURCE.iterdir() if p.is_file() and p.name not in DOCS and p.name not in blocks.FILES)
EXTRA = {}
for name in blocks.FILES:
    try:
        EXTRA[name] = blocks.parse(name, (SOURCE / name).read_bytes())
    except ValueError:
        # Keep the preview available if an experimental semantic parser rejects
        # one legacy file. Its rows remain inspectable and cannot be edited.
        text, _, _ = codec.decode((SOURCE / name).read_bytes())
        EXTRA[name] = {'rows': [{'line': i, 'id': f'line_{i}', 'kind': 'raw', 'text': line}
                                for i, line in enumerate(text.splitlines(), 1) if line.strip()]}
for name, doc in EXTRA.items():
    ROWS[name] = {r.get('record_key', r.get('id')): r for r in doc['records']}
    INDEX[name] = [{'id': key, 'line': r['line'], 'name': r.get('model_name', r.get('numeric_id', ''))} for key, r in ROWS[name].items()]
SAFE = re.compile(r'[A-Za-z_][A-Za-z_0-9]*\Z')
CURRENT_CACHE = {}
ACTIVE_PROFILE = ContextVar('studio_profile', default='original')
PROFILE_CACHE = {}
CATALOG_REFRESH_LOCK = threading.Lock()
GROUPED_CACHE = {}


def grouped_document(domain):
    if domain not in ('items', 'movers', 'skills', 'interface', 'npcs', 'quests', 'worlds', 'strings', 'settings', 'gameplay', 'audio'):
        raise ValueError('Unknown grouped resource domain')
    path = workspace_profile.WORK / 'ResourceStudioGroupedOriginal' / f'{domain}.json'
    if not path.is_file():
        raise ValueError('Grouped Original JSON has not been exported yet')
    identity = (path.stat().st_mtime_ns, path.stat().st_size)
    if domain not in GROUPED_CACHE or GROUPED_CACHE[domain][0] != identity:
        GROUPED_CACHE[domain] = (identity, json.loads(path.read_text(encoding='utf-8')))
    return GROUPED_CACHE[domain][1]


def profile_data():
    profile = ACTIVE_PROFILE.get()
    if profile not in PROFILE_CACHE:
        catalog, runtime = workspace_profile.selected(profile)
        files = [json.loads(line) for line in (catalog / 'files.jsonl').read_text(encoding='utf-8').splitlines()]
        refs = [json.loads(line) for line in (catalog / 'references.jsonl').read_text(encoding='utf-8').splitlines()]
        targets = {}
        for ref in refs:
            for match in ref['matches']:
                targets.setdefault((ref.get('match_side', ref['side']), match.casefold()), []).append(
                    f"{ref['side']}:{ref['source']}")
        PROFILE_CACHE[profile] = (runtime, files, {(r['side'], r['path']): r for r in files}, targets)
    return PROFILE_CACHE[profile]


def require_copied_editor():
    if ACTIVE_PROFILE.get() != 'copied':
        raise ValueError('This editor is available for Copied QA only; select Copied QA explicitly')


def profile_drafts():
    profile = ACTIVE_PROFILE.get()
    return DRAFTS if profile == 'copied' else DRAFTS / ('OriginalFinal' if profile == 'original' else 'LocalStaging')


def paired_file_view(name):
    """Compare registered Client and Server/Resource paths without writing either side."""
    catalog = profile_data()[2]
    metas = {side: catalog.get((side, name)) or next(
        (meta for (registered_side, registered_name), meta in catalog.items()
         if registered_side == side and registered_name.casefold() == name.casefold()), None)
        for side in ('client', 'server')}
    if not all(metas.values()):
        raise ValueError('This file does not have a registered client/server pair')
    raw = {}
    hashes = {}
    for side in ('client', 'server'):
        root = current_root(side).resolve()
        path = (root / metas[side]['path']).resolve()
        if not path.is_relative_to(root) or not path.is_file():
            raise ValueError('Paired resource path is unavailable')
        digest = hashlib.sha256()
        preview = bytearray()
        with path.open('rb') as source:
            for chunk in iter(lambda: source.read(1024 * 1024), b''):
                digest.update(chunk)
                if len(preview) <= 2_000_000:
                    preview.extend(chunk[:max(0, 2_000_001 - len(preview))])
        hashes[side] = digest.hexdigest().upper()
        if hashes[side] != metas[side]['sha256'].upper():
            raise RuntimeError('A paired file changed after indexing. Refresh the file list first.')
        raw[side] = bytes(preview)
    result = {'path': name, 'equal': hashes['client'] == hashes['server'],
              'client': {'path': metas['client']['path'], 'sha256': hashes['client'], 'bytes': metas['client']['bytes']},
              'server': {'path': metas['server']['path'], 'sha256': hashes['server'], 'bytes': metas['server']['bytes']},
              'comparison': 'hashes only', 'differences': []}
    if all(metas[side]['bytes'] <= 2_000_000 and
           metas[side]['family'] in ('structured text', 'text or config', 'operational')
           for side in ('client', 'server')):
        try:
            texts = {side: codec.decode(raw[side])[0].splitlines() for side in ('client', 'server')}
            from itertools import zip_longest
            differences = []
            count = 0
            for number, (left, right) in enumerate(zip_longest(texts['client'], texts['server']), 1):
                if left == right:
                    continue
                count += 1
                if len(differences) < 20:
                    differences.append({'line': number, 'client': (left or '')[:180],
                                        'server': (right or '')[:180]})
            result.update({'comparison': 'line by line', 'difference_count': count,
                           'differences': differences})
        except UnicodeError:
            pass
    return result


def generic_text_source(side, name):
    """Return catalog-pinned bytes for a non-specialized text resource."""
    if side not in ('client', 'server') or not isinstance(name, str):
        raise ValueError('Invalid resource side or path')
    meta = profile_data()[2].get((side, name))
    if (meta is None or meta.get('family') != 'text or config'
            or Path(name).suffix.lower() not in lossless_text_json.EXTENSIONS
            or Path(name).name.casefold() in lossless_text_json.SPECIALIZED
            or Path(name).name.casefold() in ('textclient.inc', 'definetext.h')
            or name.replace('\\', '/').casefold().startswith('corejson/')
            or meta['bytes'] > lossless_text_json.MAX_BYTES):
        raise ValueError('Use a specialized editor or choose a cataloged text resource')
    root = current_root(side).resolve()
    path = (root / name).resolve()
    if not path.is_relative_to(root):
        raise ValueError('Resource path leaves selected runtime')
    raw = path.read_bytes()
    if lossless_text_json.digest(raw).casefold() != meta['sha256'].casefold():
        raise ValueError('Resource changed since catalog snapshot')
    return raw


def six_doc(side, name):
    if ACTIVE_PROFILE.get() != ('original' if ORIGINAL_INSTALL else 'copied'):
        raise ValueError('This editor requires the matching resource profile')
    if side not in ('client', 'server') or name not in semantic_six.NAMES:
        raise ValueError('Unknown semantic resource')
    meta = profile_data()[2].get((side, name))
    if meta is None:
        raise ValueError('Resource is not in the current catalog')
    raw = (current_root(side) / name).read_bytes()
    other_side = 'server' if side == 'client' else 'client'
    other = (current_root(other_side) / name).read_bytes()
    doc = semantic_six.inspect(name, side.capitalize(), data=raw, other=other)
    if doc['sha256'].casefold() != meta['sha256'].casefold():
        raise ValueError('Current file changed since catalog snapshot')
    return doc


def four_doc(side, name):
    if side not in ('client', 'server') or name not in semantic_four.NAMES:
        raise ValueError('Unknown semantic resource')
    meta = profile_data()[2].get((side, name))
    if meta is None:
        raise ValueError('Resource is not in the current catalog')
    raw = (current_root(side) / name).read_bytes()
    doc = semantic_four.inspect(name, raw)
    if doc['source_sha256'].casefold() != meta['sha256'].casefold():
        raise ValueError('Current file changed since catalog snapshot')
    return doc, raw


def four_editable(name, rec, field):
    key = field['name']
    if name == 'Constant.inc':
        return key == 'multiplier'
    if name == 'expTable.inc':
        return (key in ('experience', 'pxp', 'gp', 'limit_experience', 'value')
                and rec.get('schema_status') != 'section_specific_pending')
    if name == 'jobItem.inc':
        return key in ('item_id', 'item_type', 'quantity')
    return key in semantic_four.LANGUAGES


def current_root(side):
    if side not in ('client', 'server'):
        raise ValueError('Unknown resource side')
    return profile_data()[0] / ('Client' if side == 'client' else 'Server/Resource')


def current_doc(side, table):
    if table not in codec.TABLES and table not in blocks.FILES:
        raise ValueError('No semantic editor for this file')
    path = current_root(side) / table
    raw = path.read_bytes()
    meta = profile_data()[2][(side, table)]
    digest = hashlib.sha256(raw).hexdigest()
    if digest.casefold() != meta['sha256'].casefold():
        raise ValueError('Current file changed since registry scan')
    key = (ACTIVE_PROFILE.get(), side, table, digest)
    if key not in CURRENT_CACHE:
        CURRENT_CACHE[key] = codec.parse(table, raw) if table in codec.TABLES else blocks.parse(table, raw)
    return CURRENT_CACHE[key]


def semantic_fields(table, row, doc):
    if table in blocks.FILES:
        fields = [{'index': i, 'key': key, 'label': key, 'raw': str(value), 'editable': False}
                  for i, (key, value) in enumerate(row.items()) if key not in ('line', 'record_key', 'items')]
        allowed = {'defineItem.h': ('numeric_id',), 'defineObj.h': ('numeric_id',),
                   'mdlDyna.inc': ('model_name', 'object_id'), 'propPackItem.inc': ('duration_minutes',)}[table]
        for field in fields:
            field['editable'] = field['key'] in allowed
        if 'items' in row:
            fields.append({'index': len(fields), 'key': 'items', 'label': 'items',
                           'raw': json.dumps(row['items'], ensure_ascii=False), 'editable': False})
        return fields
    return [{'index': i, 'key': doc['columns'][i]['key'], 'label': doc['columns'][i]['label'],
             'raw': cell, 'editable': doc['columns'][i]['label'] in codec.EDITABLE[table]}
            for i, cell in enumerate(row['cells'])]


class Handler(BaseHTTPRequestHandler):
    def log_message(self, _format, *_args):
        pass

    def respond(self, value, status=200):
        payload = json.dumps(value, ensure_ascii=False).encode('utf-8')
        self.send_response(status)
        self.send_header('Content-Type', 'application/json; charset=utf-8')
        self.send_header('Content-Length', str(len(payload)))
        self.send_header('Cache-Control', 'no-store')
        self.end_headers()
        self.wfile.write(payload)

    def do_GET(self):
        profile = self.headers.get('X-Studio-Profile', 'original')
        try:
            workspace_profile.selected(profile)
        except (ValueError, RuntimeError) as exc:
            return self.respond({'error': str(exc)}, 400)
        token = ACTIVE_PROFILE.set(profile)
        try:
            self._do_GET()
        finally:
            ACTIVE_PROFILE.reset(token)

    def _do_GET(self):
        uri = urlsplit(self.path)
        q = parse_qs(uri.query)
        if uri.path == '/':
            data = (HERE / 'index.html').read_bytes()
            self.send_response(200)
            self.send_header('Content-Type', 'text/html; charset=utf-8')
            self.send_header('Content-Length', str(len(data)))
            self.end_headers()
            self.wfile.write(data)
        elif uri.path == '/original-text':
            data = (HERE / 'original-text.html').read_bytes()
            self.send_response(200)
            self.send_header('Content-Type', 'text/html; charset=utf-8')
            self.send_header('Content-Length', str(len(data)))
            self.send_header('Cache-Control', 'no-store')
            self.end_headers()
            self.wfile.write(data)
        elif uri.path == '/api/original-text-files':
            try:
                if ACTIVE_PROFILE.get() != 'original':
                    raise ValueError('Select Original final for this editor')
                self.respond(original_text_studio.entries(q.get('side', [''])[0],
                                                          q.get('q', [''])[0]))
            except (ValueError, OSError) as exc:
                self.respond({'error': str(exc)}, 400)
        elif uri.path == '/api/original-text':
            try:
                if ACTIVE_PROFILE.get() != 'original':
                    raise ValueError('Select Original final for this editor')
                self.respond(original_text_studio.inspect(q.get('side', [''])[0],
                                                          q.get('path', [''])[0],
                                                          int(q.get('offset', ['0'])[0])))
            except (ValueError, OSError, KeyError, TypeError, UnicodeError) as exc:
                self.respond({'error': str(exc)}, 400)
        elif uri.path == '/api/original-text-draft-download':
            try:
                if ACTIVE_PROFILE.get() != 'original':
                    raise ValueError('Select Original final for this editor')
                side, name, digest = (q.get(key, [''])[0] for key in ('side', 'path', 'sha256'))
                payload = original_text_studio.draft_native(side, name, digest)
                self.send_response(200)
                self.send_header('Content-Type', 'application/octet-stream')
                self.send_header('Content-Disposition', 'attachment; filename="' + Path(name).name + '"')
                self.send_header('Content-Length', str(len(payload)))
                self.end_headers()
                self.wfile.write(payload)
            except (ValueError, OSError, KeyError) as exc:
                self.respond({'error': str(exc)}, 400)
        elif uri.path in ('/studio_field_help.js', '/grouped_guidance.js', '/npc_shop_editor.js'):
            data = (HERE / uri.path.lstrip('/')).read_bytes()
            self.send_response(200)
            self.send_header('Content-Type', 'text/javascript; charset=utf-8')
            self.send_header('Content-Length', str(len(data)))
            self.send_header('Cache-Control', 'no-store')
            self.end_headers()
            self.wfile.write(data)
        elif uri.path == '/linked_text_ui.js':
            data = (HERE / 'linked_text_ui.js').read_bytes()
            self.send_response(200)
            self.send_header('Content-Type', 'text/javascript; charset=utf-8')
            self.send_header('Content-Length', str(len(data)))
            self.send_header('Cache-Control', 'no-store')
            self.end_headers()
            self.wfile.write(data)
        elif uri.path == '/generic_text_ui.js':
            data = (HERE / 'generic_text_ui.js').read_bytes()
            self.send_response(200)
            self.send_header('Content-Type', 'text/javascript; charset=utf-8')
            self.send_header('Content-Length', str(len(data)))
            self.send_header('Cache-Control', 'no-store')
            self.end_headers()
            self.wfile.write(data)
        elif uri.path in ('/server-db', '/server-center', '/database-center'):
            data = (HERE / ('server-control.html' if uri.path == '/server-center' else 'server-db.html')).read_bytes()
            self.send_response(200)
            self.send_header('Content-Type', 'text/html; charset=utf-8')
            self.send_header('Content-Length', str(len(data)))
            self.send_header('Cache-Control', 'no-store')
            self.end_headers()
            self.wfile.write(data)
        elif uri.path in ('/source-center', '/client-center', '/studio', '/grouped-center'):
            page = {'/source-center': 'source-center.html', '/client-center': 'client-center.html',
                    '/studio': 'studio-hub.html', '/grouped-center': 'grouped-center.html'}[uri.path]
            data = (HERE / page).read_bytes()
            self.send_response(200)
            self.send_header('Content-Type', 'text/html; charset=utf-8')
            self.send_header('Content-Length', str(len(data)))
            self.send_header('Cache-Control', 'no-store')
            self.end_headers()
            self.wfile.write(data)
        elif uri.path == '/api/server-db':
            package_dir = os.environ.get('FLYFF_RIOKA_DATABASE')
            package = Path(package_dir) if package_dir else None
            self.respond(server_db_snapshot.snapshot(profile_data()[0], package))
        elif uri.path == '/anticheat':
            data = (HERE / 'anticheat.html').read_bytes()
            self.send_response(200)
            self.send_header('Content-Type', 'text/html; charset=utf-8')
            self.send_header('Content-Length', str(len(data)))
            self.send_header('Cache-Control', 'no-store')
            self.end_headers()
            self.wfile.write(data)
        elif uri.path == '/api/anticheat':
            try:
                self.respond(anticheat_center.status(workspace_profile.original_runtime()))
            except (ValueError, OSError, RuntimeError) as exc:
                self.respond({'error': str(exc)}, 503)
        elif uri.path == '/api/server-control':
            try:
                self.respond(server_control.status(workspace_profile.original_runtime()))
            except (ValueError, OSError, subprocess.SubprocessError) as exc:
                self.respond({'error': str(exc)}, 503)
        elif uri.path == '/api/database-health':
            try:
                self.respond(database_health.snapshot(workspace_profile.original_runtime()))
            except ValueError as exc:
                self.respond({'error': str(exc)}, 503)
        elif uri.path == '/api/client-center':
            self.respond(client_center.snapshot(profile_data()[0]))
        elif uri.path == '/api/source-center':
            try:
                self.respond(source_center.index(q.get('q', [''])[0]))
            except ValueError as exc:
                self.respond({'error': str(exc)}, 400)
        elif uri.path == '/api/source-symbols':
            try:
                self.respond(source_symbol_index.declarations(q.get('q', [''])[0]))
            except ValueError as exc:
                self.respond({'error': str(exc)}, 400)
        elif uri.path == '/api/source-references':
            try:
                self.respond(source_symbol_index.references(q.get('symbol', [''])[0]))
            except ValueError as exc:
                self.respond({'error': str(exc)}, 400)
        elif uri.path == '/api/grouped-npc-shop-fields':
            self.respond({'fields': npc_shop_studio.field_guide(),
                          'note': 'NPC shops select categories and rarity ranges; they do not list exact item IDs.'})
        elif uri.path == '/api/grouped-records':
            try:
                domain = q.get('domain', ['items'])[0]
                side = q.get('side', ['client'])[0]
                if side not in ('client', 'server'):
                    raise ValueError('Unknown resource side')
                document = grouped_document(domain)
                needle = q.get('q', [''])[0].casefold()[:120]
                offset = max(0, min(int(q.get('offset', ['0'])[0]), 100000))
                if domain == 'items':
                    records = document.get('linked_items', {}).get(side, [])
                elif domain == 'movers':
                    records = document.get('linked_movers', {}).get(side, [])
                elif domain == 'skills':
                    links = {row['skill']: row['id'] for row in
                             document.get('skill_links', {}).get(side, []) if row['resolved']}
                    records = [{**row, 'source_file': 'propSkill.txt',
                                'addition_example': links.get(row['id'])}
                               for row in document.get('skill_titles', {}).get(f'{side}/propSkill.txt', [])]
                elif domain == 'audio':
                    records = [{**row, 'source_file': 'Client/sound.inc',
                                'guide': 'Sound symbol and WAV filename. A replacement must already exist in Original Client/Sound; numeric sound IDs are read only.'}
                               for row in document.get('linked_audio', {}).get(side, [])]
                elif domain == 'strings':
                    records = [{**row, 'source_file': 'textClient.inc',
                                'english_text': row['languages'].get('ENG', ''),
                                'guide': 'English game text. The text ID and other languages are read only.'}
                               for row in document.get('records', {}).get(f'{side}/textClient.inc', [])]
                elif domain == 'interface':
                    records = document.get('records', {}).get(f'{side}/resdata.inc', [])
                else:
                    main = {'npcs': ('character.inc', 'character-school.inc'),
                            'quests': ('propQuest.inc', 'propQuest-RequestBox.inc',
                                       'PropQuest-DungeonandPK.inc'),
                            'worlds': ('World.inc',), 'strings': ('textClient.inc',),
                            'settings': ('Constant.inc', 'expTable.inc', 'jobItem.inc', 'etc.inc'),
                            'gameplay': ('propItemEtc.inc', 'propMoverEx.inc', 'propDropEvent.inc',
                                         'propKarma.txt', 'propMotion.txt', 'propTroupeSkill.txt')}[domain]
                    records = [{**row, 'source_file': name}
                               for name in main
                               for row in document.get('records', {}).get(f'{side}/{name}', [])]
                    if domain == 'npcs':
                        records += [{**row, 'source_file': name,
                                     'guide': 'NPC vendor row: shop tab, item category, job filter, rarity index range, and stored legacy total. Edit paired Client/Server values together; category is not an exact item ID.'}
                                    for name in main
                                    for row in document.get('shops', {}).get(f'{side}/{name}', [])]
                    if domain == 'quests':
                        records += [{**row, 'source_file': name,
                                     'guide': 'English title for this quest. Keep the quest ID and all other language strings unchanged; paired Client/Server edits are required.'}
                                    for name in main
                                    for row in document.get('titles', {}).get(f'{side}/{name}', [])]
                if needle:
                    records = [row for row in records if needle in json.dumps(row, ensure_ascii=False).casefold()]
                page = [dict(row) for row in records[offset:offset + 50]]
                if domain == 'worlds':
                    for record in page:
                        record['english_title'] = record.get('titles', {}).get('LANG_ENG', '')
                        record['guide'] = 'Display title for this world. World ID and folder are locked; the Client and Server title must change together.'
                if domain in ('settings', 'gameplay'):
                    guidance = {
                        'Constant.inc': 'Setting and numeric multiplier for a named language and mode. Example: itemDropRate = 1.0. Keep paired Client and Server values together.',
                        'expTable.inc': 'Progression values by section and ordered row. expCharacter fields are experience, PXP, GP, and limit experience. Unnamed section fields stay read only.',
                        'jobItem.inc': 'Starting equipment or item grant for a job and sex. Item IDs must match defined item symbols; quantity is numeric.',
                        'etc.inc': 'Job display names in six languages. A translation is quoted text; symbol and job identity are locked.',
                        'propItemEtc.inc': 'Piercing item and bonus records. Unnamed fields are shown for tracing and remain read only.',
                        'propMoverEx.inc': 'Monster behavior and drop calls grouped by mover. Unnamed call arguments remain read only.',
                        'propDropEvent.inc': 'Event drop calls. Argument positions need loader validation before typed edits.',
                        'propKarma.txt': 'Karma grade, points, penalties, and drops. Named columns may be drafted; unknown columns remain read only.',
                        'propMotion.txt': 'Motion IDs, icons, labels, and descriptions. Keep identity columns stable.',
                        'propTroupeSkill.txt': 'Party skill rows with named value columns and localized labels.',
                    }
                    for record in page:
                        record['fields'] = {field['name']: field['value']
                                            for field in record.get('fields', [])}
                        record['guide'] = guidance[record['source_file']]
                if domain in ('items', 'movers', 'skills', 'interface'):
                    table = {'items': 'propItem.txt', 'movers': 'propMover.txt',
                             'skills': 'propSkillAdd.csv', 'interface': 'resdata.inc'}[domain]
                    details = {row['id']: row for row in document.get('records', {}).get(f'{side}/{table}', [])}
                    for record in page:
                        source_record = details.get(record['id'])
                        if source_record:
                            labels = document.get('columns', {}).get(f'{side}/{table}', [])
                            record['fields'] = {
                                f'{label}@{index}': value
                                for index, (label, value) in enumerate(zip(labels, source_record.get('cells', [])))}
                            record['source_file'] = table
                            record['source_line'] = source_record.get('line')
                self.respond({'domain': domain, 'side': side, 'total': len(records),
                              'offset': offset, 'records': page,
                              'help': grouped_guidance.describe(domain, page, help_docs.schema_for),
                              'sources': [{'side': s['side'], 'path': s['native_path'],
                                           'sha256': s['source_sha256'], 'catalog_stale': s['catalog_stale']}
                                          for s in document['sources'] if s['side'] == side]})
            except (ValueError, OSError) as exc:
                self.respond({'error': str(exc)}, 400)
        elif uri.path == '/api/source-document':
            try:
                self.respond(source_center.document(q.get('id', [''])[0]))
            except ValueError as exc:
                self.respond({'error': str(exc)}, 404)
        elif uri.path == '/api/index':
            runtime, files, _, _ = profile_data()
            self.respond({'tables': INDEX, 'other_files': OTHER_FILES, 'pets': PETS_DATA, 'source': str(AUTHORING), 'runtime': str(runtime), 'profile': ACTIVE_PROFILE.get(), 'registry_count': len(files), 'drafts': str(profile_drafts())})
        elif uri.path == '/api/files':
            side = q.get('side', ['client'])[0]
            needle = q.get('q', [''])[0].casefold()
            try:
                offset = int(q.get('offset', ['0'])[0])
                limit = int(q.get('limit', ['200'])[0])
            except ValueError:
                return self.respond({'error': 'Invalid paging', 'code': 'INVALID_PAGING'}, 400)
            if side not in ('client', 'server') or len(needle) > 200 or offset < 0 or not 1 <= limit <= 200:
                return self.respond({'error': 'Invalid search', 'code': 'INVALID_SEARCH'}, 400)
            matches = [r for r in profile_data()[1] if r['side'] == side and needle in r['path'].casefold()]
            end = offset + limit
            self.respond({'total': len(matches), 'offset': offset, 'limit': limit,
                          'next_offset': end if end < len(matches) else None,
                          'files': matches[offset:end]})
        elif uri.path == '/api/current-file':
            side, name = q.get('side', [''])[0], q.get('path', [''])[0]
            meta = profile_data()[2].get((side, name))
            if meta is None:
                return self.respond({'error': 'Unknown registered file'}, 404)
            path = current_root(side) / Path(name)
            raw = path.read_bytes()
            if hashlib.sha256(raw).hexdigest().upper() != meta['sha256'].upper():
                return self.respond({'error': 'Current file changed since catalog snapshot', 'metadata': meta}, 409)
            info = {'metadata': meta, 'referenced_by': sorted(set(profile_data()[3].get((side, name.casefold()), [])))[:100]}
            if len(raw) > 8_000_000:
                return self.respond({**info, 'kind': 'large', 'preview_hex': raw[:128].hex()})
            text_kind = meta['family'] in ('structured text', 'text or config', 'operational') and meta['extension'] not in ('.exe', '.dll', '.dmp', '.pdb', '.dat', '.asi')
            if text_kind:
                try:
                    value, encoding, bom = codec.decode(raw)
                    if any(ord(c) < 9 or 13 < ord(c) < 32 for c in value[:4096]):
                        text_kind = False
                except UnicodeError:
                    text_kind = False
            if text_kind:
                self.respond({**info, 'kind': 'text', 'encoding': encoding, 'bom_hex': bom, 'text': value})
            else:
                self.respond({**info, 'kind': 'asset', 'preview_hex': raw[:128].hex()})
        elif uri.path == '/api/paired-file':
            name = q.get('path', [''])[0]
            if not name or len(name) > 300:
                return self.respond({'error': 'Invalid paired resource path'}, 400)
            try:
                self.respond(paired_file_view(name))
            except RuntimeError as exc:
                self.respond({'error': str(exc)}, 409)
            except ValueError as exc:
                self.respond({'error': str(exc)}, 404)
        elif uri.path == '/api/linked-text':
            if ACTIVE_PROFILE.get() != 'copied':
                return self.respond({'error': 'Linked text editor is available for Copied QA only'}, 409)
            side = q.get('side', [''])[0]
            needle = q.get('q', [''])[0].casefold().strip()
            selected = q.get('id', [''])[0]
            if side not in ('client', 'server') or len(needle) > 120 or len(selected) > 120:
                return self.respond({'error': 'Invalid linked text request'}, 400)
            try:
                for name in (linked_text_codec.TEXT_NAME, linked_text_codec.DEFINE_NAME):
                    meta = profile_data()[2].get((side, name))
                    if meta is None:
                        raise ValueError(f'{name} is absent from the current catalog')
                    actual = linked_text_codec.digest(linked_text_codec.source_path(side.capitalize(), name).read_bytes())
                    if actual.casefold() != meta['sha256'].casefold():
                        raise ValueError(f'{name} changed since the catalog snapshot')
                doc = linked_text_codec.inspect(side.capitalize())
                defines = {entry['id']: entry for entry in doc['defines']['entries']}
                entries = doc['text']['entries']
                matches = [entry for entry in entries if needle in entry['id'].casefold()
                           or needle in entry['languages'].get('ENG', {}).get('value', '').casefold()]
                detail = next((entry for entry in entries if entry['id'] == selected), None) if selected else None
                self.respond({'side': side, 'text_sha256': doc['text']['sha256'],
                              'define_sha256': doc['defines']['sha256'], 'total': len(entries),
                              'matches': len(matches), 'rows': [{'id': entry['id'], 'line': entry['line'],
                                                                 'english': entry['languages'].get('ENG', {}).get('value', ''),
                                                                 'defined': entry['id'] in defines}
                                                                for entry in matches[:150]],
                              'detail': ({'id': detail['id'], 'line': detail['line'],
                                          'languages': {code: field['value'] for code, field in detail['languages'].items()},
                                          'define': defines.get(detail['id'])} if detail else None),
                              'linkage': doc['linkage']})
            except (ValueError, OSError, UnicodeError) as exc:
                self.respond({'error': str(exc)}, 409)
        elif uri.path == '/api/generic-text':
            side, name = q.get('side', [''])[0], q.get('path', [''])[0]
            try:
                offset = int(q.get('offset', ['0'])[0])
                if offset < 0:
                    raise ValueError('Invalid line offset')
                doc = lossless_text_json.pack(generic_text_source(side, name), path=f'{side}/{name}')
                lines = doc['lines']
                other_side = 'server' if side == 'client' else 'client'
                pair = None
                try:
                    other = lossless_text_json.pack(generic_text_source(other_side, name),
                                                    path=f'{other_side}/{name}')
                    pair = {'side': other_side, 'source_sha256': other['source_sha256'],
                            'total_lines': len(other['lines']),
                            'same_native_bytes': other['source_sha256'] == doc['source_sha256'],
                            'preview': [row[1] for row in other['lines'][:8]]}
                except (ValueError, OSError, UnicodeError):
                    pass
                self.respond({'side': side, 'path': name, 'source_sha256': doc['source_sha256'],
                              'encoding': doc['encoding'], 'bom_hex': doc['bom_hex'],
                              'total_lines': len(lines), 'offset': offset,
                              'pair': pair, 'native_preview': [row[1] for row in lines[:8]],
                              'lines': [{'number': i + 1, 'kind': row[0], 'value': row[1], 'ending': row[2]}
                                        for i, row in enumerate(lines[offset:offset+100], offset)]})
            except (ValueError, OSError, UnicodeError) as exc:
                self.respond({'error': str(exc)}, 400)
        elif uri.path == '/api/generic-text-draft-download':
            side, digest = q.get('side', [''])[0], q.get('sha256', [''])[0]
            if side not in ('client', 'server') or not re.fullmatch(r'[0-9a-fA-F]{64}', digest):
                return self.respond({'error': 'Invalid draft identity'}, 400)
            draft_dir = profile_drafts() / 'GenericText' / side
            matches = list(draft_dir.glob(f'*.{digest[:12]}.draft')) if draft_dir.is_dir() else []
            for draft in matches:
                payload = draft.read_bytes()
                if lossless_text_json.digest(payload).casefold() == digest.casefold():
                    self.send_response(200)
                    self.send_header('Content-Type', 'application/octet-stream')
                    self.send_header('Content-Disposition', f'attachment; filename="{draft.name}"')
                    self.send_header('Content-Length', str(len(payload)))
                    self.end_headers()
                    self.wfile.write(payload)
                    return
            self.respond({'error': 'Draft unavailable for this profile'}, 404)
        elif uri.path == '/api/current-records':
            side, table = q.get('side', [''])[0], q.get('table', [''])[0]
            try:
                doc = current_doc(side, table)
                rows = (r for r in doc['rows'] if r['kind'] == 'record') if table in codec.TABLES else iter(doc['records'])
                result = [{'id': r.get('record_key', r.get('id')), 'line': r['line'],
                           'name': r.get('model_name', r['cells'][2].strip('"') if 'cells' in r and len(r['cells']) > 2 else '')}
                          for r in rows]
                self.respond({'rows': result, 'source_sha256': doc['source_sha256']})
            except (ValueError, KeyError, OSError) as exc:
                self.respond({'error': str(exc)}, 400)
        elif uri.path == '/api/semantic-six-records':
            side, name = q.get('side', [''])[0], q.get('table', [''])[0]
            try:
                doc = six_doc(side, name)
                rows = [{'line': rec['line'], 'key': rec['key'], 'kind': rec['kind'],
                         'summary': ' · '.join(field['value'] for field in rec['fields'][:3])[:120]}
                        for rec in doc['records']]
                self.respond({'rows': rows, 'source_sha256': doc['sha256'],
                              'paired_equal': doc['paired_equal'], 'schema': doc['schema']})
            except (ValueError, KeyError, OSError) as exc:
                self.respond({'error': str(exc)}, 400)
        elif uri.path == '/api/semantic-four-records':
            side, name = q.get('side', [''])[0], q.get('table', [''])[0]
            try:
                doc, _ = four_doc(side, name)
                rows = [{'line': rec['line'], 'key': rec['key'], 'kind': rec['kind'],
                         'summary': ' · '.join(field['value'] for field in rec['fields'][:3])[:120],
                         'editable_fields': sum(four_editable(name, rec, field) for field in rec['fields'])}
                        for rec in doc['records']]
                self.respond({'rows': rows, 'source_sha256': doc['source_sha256'],
                              'encoding': doc['encoding'], 'format_version': doc['format_version']})
            except (ValueError, KeyError, OSError) as exc:
                self.respond({'error': str(exc)}, 400)
        elif uri.path == '/api/asset-preview':
            side, name = q.get('side', [''])[0], q.get('path', [''])[0]
            meta = profile_data()[2].get((side, name))
            if meta is None or side not in ('client', 'server'):
                return self.respond({'error': 'Unknown registered asset'}, 404)
            try:
                yaw = float(q.get('yaw', ['-160'])[0])
                self.respond(asset_preview.preview(current_root(side) / Path(name), meta['sha256'], yaw_degrees=yaw))
            except (ValueError, OSError) as exc:
                self.respond({'error': str(exc)}, 400)
        elif uri.path == '/api/semantic-six-record':
            side, name = q.get('side', [''])[0], q.get('table', [''])[0]
            try:
                line = int(q.get('line', [''])[0])
                doc = six_doc(side, name)
                rec = next(rec for rec in doc['records'] if rec['line'] == line)
                self.respond({'table': name, 'side': side, 'line': line, 'key': rec['key'],
                              'kind': rec['kind'], 'fields': [
                                  {'index': i, 'label': f.get('name') or f'column_{i}',
                                   'value': f['value'],
                                   'editable': i > 0 and bool(f.get('name')),
                                   'start': f['start'], 'end': f['end']}
                                  for i, f in enumerate(rec['fields'])],
                              'source_sha256': doc['sha256'], 'paired_equal': doc['paired_equal'],
                              'note': 'Source token names are preserved. Unnamed fields have no verified loader meaning.'})
            except (ValueError, KeyError, OSError, StopIteration) as exc:
                self.respond({'error': str(exc)}, 400)
        elif uri.path == '/api/semantic-four-record':
            side, name, key = (q.get(label, [''])[0] for label in ('side', 'table', 'key'))
            try:
                doc, _ = four_doc(side, name)
                rec = next(rec for rec in doc['records'] if rec['key'] == key)
                self.respond({'table': name, 'side': side, 'key': key, 'line': rec['line'],
                              'kind': rec['kind'], 'schema_status': rec.get('schema_status', 'loader_named'),
                              'fields': [{'name': f['name'], 'value': f['value'],
                                          'editable': four_editable(name, rec, f)} for f in rec['fields']],
                              'source_sha256': doc['source_sha256'], 'encoding': doc['encoding'],
                              'note': 'Unverified token_N values are read-only until their loader meaning is known.'})
            except (ValueError, KeyError, OSError, StopIteration) as exc:
                self.respond({'error': str(exc)}, 400)
        elif uri.path == '/api/current-record':
            side, table, symbol = q.get('side', [''])[0], q.get('table', [''])[0], q.get('id', [''])[0]
            try:
                doc = current_doc(side, table)
                rows = (r for r in doc['rows'] if r.get('id') == symbol) if table in codec.TABLES else (r for r in doc['records'] if r.get('record_key', r.get('id')) == symbol)
                row = next(rows)
                self.respond({'side': side, 'table': table, 'id': symbol, 'line': row['line'],
                              'fields': semantic_fields(table, row, doc), 'source_sha256': doc['source_sha256'],
                              'help': help_docs.schema_for(table), 'example': help_docs.example_for(doc)})
            except (ValueError, KeyError, OSError, StopIteration) as exc:
                self.respond({'error': str(exc)}, 400)
        elif uri.path == '/api/file':
            name = q.get('name', [''])[0]
            if name not in OTHER_FILES:
                return self.respond({'error': 'Unknown file'}, 404)
            raw = (SOURCE / name).read_bytes()
            if len(raw) > 8_000_000:
                return self.respond({'error': 'File exceeds preview limit', 'size': len(raw)}, 413)
            binary = b'\0' in raw[:4096] and not raw.startswith((b'\xff\xfe', b'\xfe\xff'))
            if not binary:
                try:
                    value, encoding, bom = codec.decode(raw)
                    if any(ord(c) < 9 or 13 < ord(c) < 32 for c in value[:4096]):
                        binary = True
                except UnicodeError:
                    binary = True
            if binary:
                self.respond({'name': name, 'kind': 'binary', 'size': len(raw), 'sha256': hashlib.sha256(raw).hexdigest(), 'preview_hex': raw[:128].hex()})
            else:
                self.respond({'name': name, 'kind': 'text', 'size': len(raw), 'sha256': hashlib.sha256(raw).hexdigest(), 'encoding': encoding, 'bom_hex': bom, 'text': value})
        elif uri.path == '/api/record':
            table, symbol = q.get('table', [''])[0], q.get('id', [''])[0]
            if table not in ROWS or symbol not in ROWS[table]:
                return self.respond({'error': 'Unknown record'}, 404)
            row = ROWS[table][symbol]
            fields = semantic_fields(table, row, EXTRA[table] if table in EXTRA else DOCS[table])
            self.respond({'table': table, 'id': symbol, 'line': row['line'], 'fields': fields,
                          'help': help_docs.schema_for(table), 'example': help_docs.example_for(EXTRA[table] if table in EXTRA else DOCS[table])})
        else:
            self.respond({'error': 'Not found'}, 404)

    def do_POST(self):
        profile = self.headers.get('X-Studio-Profile', 'original')
        try:
            workspace_profile.selected(profile)
        except (ValueError, RuntimeError) as exc:
            return self.respond({'error': str(exc)}, 400)
        token = ACTIVE_PROFILE.set(profile)
        try:
            self._do_POST()
        finally:
            ACTIVE_PROFILE.reset(token)

    def _do_POST(self):
        if self.path == '/api/anticheat/config':
            try:
                if ACTIVE_PROFILE.get() != 'original':
                    raise ValueError('Select Original final to change anti-cheat settings.')
                origin = self.headers.get('Origin', '')
                expected = 'http://' + self.headers.get('Host', '')
                if origin != expected or not expected.startswith('http://127.0.0.1:'):
                    raise ValueError('Settings must be saved from this local Studio page.')
                length = int(self.headers.get('Content-Length', '0'))
                if not 0 < length < 8192:
                    raise ValueError('Invalid settings request size.')
                data = json.loads(self.rfile.read(length))
                self.respond(anticheat_center.save_config(workspace_profile.original_runtime(), data))
            except (ValueError, OSError, KeyError, TypeError, RuntimeError) as exc:
                self.respond({'error': str(exc)}, 400)
            return
        if self.path in ('/api/server-control/preview', '/api/server-control/execute'):
            try:
                if ACTIVE_PROFILE.get() != 'original':
                    raise ValueError('Select Original final for server controls.')
                origin = self.headers.get('Origin', '')
                expected = 'http://' + self.headers.get('Host', '')
                if origin != expected or not expected.startswith('http://127.0.0.1:'):
                    raise ValueError('Server action must come from this local Studio page.')
                length = int(self.headers.get('Content-Length', '0'))
                if not 0 < length < 512:
                    raise ValueError('Invalid action request size.')
                data = json.loads(self.rfile.read(length))
                action = data['action']
                if self.path.endswith('/preview'):
                    self.respond(server_control.preview(action, workspace_profile.original_runtime()))
                else:
                    if data.get('confirm') != action.upper() or not isinstance(data.get('token'), str):
                        raise ValueError('Explicit action confirmation required.')
                    self.respond(server_control.execute(action, data['token'], workspace_profile.original_runtime()))
            except (ValueError, OSError, KeyError, TypeError, subprocess.SubprocessError) as exc:
                self.respond({'error': str(exc)}, 400)
            return
        if self.path == '/api/original-text-draft':
            try:
                if ACTIVE_PROFILE.get() != 'original':
                    raise ValueError('Select Original final for this editor')
                length = int(self.headers.get('Content-Length', '0'))
                if not 0 < length < 65536:
                    raise ValueError('Invalid draft size')
                data = json.loads(self.rfile.read(length))
                self.respond(original_text_studio.save(data))
            except (ValueError, OSError, KeyError, TypeError, UnicodeError) as exc:
                self.respond({'error': str(exc)}, 400)
            return
        if self.path == '/api/grouped-npc-shop-draft':
            try:
                if ACTIVE_PROFILE.get() != 'original':
                    raise ValueError('NPC shop drafts require the Original profile')
                length = int(self.headers.get('Content-Length', '0'))
                if not 0 < length < 2048:
                    raise ValueError('Invalid NPC shop draft size')
                data = json.loads(self.rfile.read(length))
                self.respond(npc_shop_studio.save(data, drafts=profile_drafts()))
            except (ValueError, KeyError, TypeError, OSError, UnicodeError) as exc:
                self.respond({'error': str(exc)}, 400)
            return
        if self.path == '/api/grouped-world-title-draft':
            try:
                if ACTIVE_PROFILE.get() != 'original':
                    raise ValueError('World title drafts require the Original profile')
                length = int(self.headers.get('Content-Length', '0'))
                if not 0 < length < 2048:
                    raise ValueError('Invalid world title draft size')
                data = json.loads(self.rfile.read(length))
                symbol, title = data['id'], data['english_title']
                if not isinstance(symbol, str) or not isinstance(title, str):
                    raise ValueError('Unknown world record')
                original = grouped_document('worlds')
                draft = copy.deepcopy(original)
                changed = 0
                for source in draft['sources']:
                    if source['native_path'] != 'World.inc':
                        continue
                    side = source['side']
                    base = workspace_profile.original_runtime() / (
                        'Client' if side == 'client' else 'Server/Resource')
                    current = (base / 'World.inc').read_bytes()
                    if hashlib.sha256(current).hexdigest().upper() != source['source_sha256'].upper():
                        raise ValueError('Original world source changed; re-export grouped JSON')
                    row = next((row for row in draft['records'][f'{side}/World.inc']
                                if row['id'] == symbol), None)
                    if row is None:
                        raise ValueError('Unknown world record')
                    if row['titles'].get('LANG_ENG') != title:
                        row['titles']['LANG_ENG'] = title
                        changed += 1
                if changed != 2:
                    raise ValueError('Paired Client/Server world title change required')
                digest = hashlib.sha256(json.dumps([symbol, title, original['sources']],
                                                 sort_keys=True).encode('utf-8')).hexdigest()[:16]
                destination = profile_drafts() / 'GroupedWorldTitles' / digest
                if destination.exists():
                    raise ValueError('This world title draft already exists')
                destination.parent.mkdir(parents=True, exist_ok=True)
                with tempfile.TemporaryDirectory(prefix='world-title-', dir=destination.parent) as temporary:
                    staged = Path(temporary)
                    result = grouped_original_json.generate(draft, staged / 'Native',
                                                              workspace_profile.WORK / 'ResourceStudioGroupedOriginal')
                    if result['edited_fields'] != 2:
                        raise ValueError('World title draft did not change both native copies')
                    (staged / 'worlds.json').write_text(json.dumps(draft, ensure_ascii=False,
                                                                  separators=(',', ':')), encoding='utf-8')
                    shutil.copytree(staged, destination)
                self.respond({'saved': str(destination), 'runtime_modified': False,
                              'validation': 'source hashes, paired world title, native generation'})
            except (ValueError, KeyError, TypeError, OSError) as exc:
                self.respond({'error': str(exc)}, 400)
            return
        if self.path == '/api/grouped-audio-draft':
            try:
                if ACTIVE_PROFILE.get() != 'original':
                    raise ValueError('Audio drafts require the Original profile')
                length = int(self.headers.get('Content-Length', '0'))
                if not 0 < length < 2048:
                    raise ValueError('Invalid audio draft size')
                data = json.loads(self.rfile.read(length))
                row_id, filename = data['id'], data['filename']
                if not isinstance(row_id, str) or not isinstance(filename, str):
                    raise ValueError('Unknown sound record')
                original = grouped_document('audio')
                draft = copy.deepcopy(original)
                source = next(source for source in draft['sources']
                              if source['side'] == 'client' and source['native_path'] == 'Client/sound.inc')
                current = (workspace_profile.original_runtime() / 'Client/Client/sound.inc').read_bytes()
                if hashlib.sha256(current).hexdigest().upper() != source['source_sha256'].upper():
                    raise ValueError('Original sound source changed; re-export grouped JSON')
                record = next((row for row in draft['records']['client/Client/sound.inc']
                               if row['id'] == row_id), None)
                if record is None or record['filename'] == filename:
                    raise ValueError('Unknown sound record or no change to save')
                record['filename'] = filename
                digest = hashlib.sha256(json.dumps([row_id, filename, source['source_sha256']],
                                                 sort_keys=True).encode('utf-8')).hexdigest()[:16]
                destination = profile_drafts() / 'GroupedAudio' / digest
                if destination.exists():
                    raise ValueError('This sound draft already exists')
                destination.parent.mkdir(parents=True, exist_ok=True)
                with tempfile.TemporaryDirectory(prefix='audio-', dir=destination.parent) as temporary:
                    staged = Path(temporary)
                    result = grouped_original_json.generate(draft, staged / 'Native',
                                                              workspace_profile.WORK / 'ResourceStudioGroupedOriginal')
                    if result['edited_fields'] != 1:
                        raise ValueError('Sound draft did not change exactly one mapping')
                    (staged / 'audio.json').write_text(json.dumps(draft, ensure_ascii=False,
                                                                 separators=(',', ':')), encoding='utf-8')
                    shutil.copytree(staged, destination)
                self.respond({'saved': str(destination), 'runtime_modified': False,
                              'validation': 'source hash, existing WAV, native generation'})
            except (ValueError, KeyError, TypeError, OSError, StopIteration) as exc:
                self.respond({'error': str(exc)}, 400)
            return
        if self.path == '/api/grouped-english-text-draft':
            try:
                if ACTIVE_PROFILE.get() != 'original':
                    raise ValueError('English text drafts require the Original profile')
                length = int(self.headers.get('Content-Length', '0'))
                if not 0 < length < 8192:
                    raise ValueError('Invalid English text draft size')
                data = json.loads(self.rfile.read(length))
                row_id, value = (data[key] for key in ('id', 'english_text'))
                if not isinstance(row_id, str) or not isinstance(value, str):
                    raise ValueError('Unknown text record')
                original = grouped_document('strings')
                draft = copy.deepcopy(original)
                changed = 0
                for source in draft['sources']:
                    if source['native_path'] != 'textClient.inc':
                        continue
                    base = workspace_profile.original_runtime() / (
                        'Client' if source['side'] == 'client' else 'Server/Resource')
                    current = (base / 'textClient.inc').read_bytes()
                    if hashlib.sha256(current).hexdigest().upper() != source['source_sha256'].upper():
                        raise ValueError('Original text source changed; re-export grouped JSON')
                    rows = draft['records'][f"{source['side']}/textClient.inc"]
                    record = next((row for row in rows if row['id'] == row_id), None)
                    if record is None or 'ENG' not in record['languages']:
                        raise ValueError('Unknown English text record')
                    if record['languages']['ENG'] == value:
                        continue
                    record['languages']['ENG'] = value
                    changed += 1
                if changed != 2:
                    raise ValueError('Paired Client/Server English text change required')
                digest = hashlib.sha256(json.dumps([row_id, value, original['sources']],
                                                 sort_keys=True).encode('utf-8')).hexdigest()[:16]
                destination = profile_drafts() / 'GroupedEnglishText' / digest
                if destination.exists():
                    raise ValueError('This English text draft already exists')
                destination.parent.mkdir(parents=True, exist_ok=True)
                with tempfile.TemporaryDirectory(prefix='english-text-', dir=destination.parent) as temporary:
                    staged = Path(temporary)
                    result = grouped_original_json.generate(draft, staged / 'Native',
                                                              workspace_profile.WORK / 'ResourceStudioGroupedOriginal')
                    if result['edited_fields'] != 2:
                        raise ValueError('English text draft did not change both native copies')
                    (staged / 'strings.json').write_text(json.dumps(draft, ensure_ascii=False,
                                                                   separators=(',', ':')), encoding='utf-8')
                    shutil.copytree(staged, destination)
                self.respond({'saved': str(destination), 'changed_files': 2,
                              'runtime_modified': False,
                              'validation': 'source hashes, paired English text edit, native generation'})
            except (ValueError, KeyError, TypeError, OSError, UnicodeError) as exc:
                self.respond({'error': str(exc)}, 400)
            return
        if self.path == '/api/grouped-skill-title-draft':
            try:
                if ACTIVE_PROFILE.get() != 'original':
                    raise ValueError('Skill title drafts require the Original profile')
                length = int(self.headers.get('Content-Length', '0'))
                if not 0 < length < 4096:
                    raise ValueError('Invalid skill title draft size')
                data = json.loads(self.rfile.read(length))
                row_id, title = (data[key] for key in ('id', 'english_title'))
                if not isinstance(row_id, str) or not isinstance(title, str):
                    raise ValueError('Unknown skill title record')
                original = grouped_document('skills')
                draft = copy.deepcopy(original)
                changed = 0
                for source in draft['sources']:
                    if source['native_path'] != 'propSkill.txt':
                        continue
                    base = workspace_profile.original_runtime() / (
                        'Client' if source['side'] == 'client' else 'Server/Resource')
                    current = (base / 'propSkill.txt').read_bytes()
                    if hashlib.sha256(current).hexdigest().upper() != source['source_sha256'].upper():
                        raise ValueError('Original skill source changed; re-export grouped JSON')
                    rows = draft['skill_titles'][f"{source['side']}/propSkill.txt"]
                    record = next((row for row in rows if row['id'] == row_id), None)
                    if record is None:
                        raise ValueError('Unknown skill title record')
                    if record['english_title'] == title:
                        continue
                    record['english_title'] = title
                    changed += 1
                if changed != 2:
                    raise ValueError('Paired Client/Server title change required')
                digest = hashlib.sha256(json.dumps([row_id, title, original['sources']],
                                                 sort_keys=True).encode('utf-8')).hexdigest()[:16]
                destination = profile_drafts() / 'GroupedSkillTitles' / digest
                if destination.exists():
                    raise ValueError('This skill title draft already exists')
                destination.parent.mkdir(parents=True, exist_ok=True)
                with tempfile.TemporaryDirectory(prefix='skill-title-', dir=destination.parent) as temporary:
                    staged = Path(temporary)
                    result = grouped_original_json.generate(draft, staged / 'Native',
                                                              workspace_profile.WORK / 'ResourceStudioGroupedOriginal')
                    if result['edited_fields'] != 2:
                        raise ValueError('Skill title draft did not change both native copies')
                    (staged / 'skills.json').write_text(json.dumps(draft, ensure_ascii=False,
                                                                  separators=(',', ':')), encoding='utf-8')
                    shutil.copytree(staged, destination)
                self.respond({'saved': str(destination), 'changed_files': 2,
                              'runtime_modified': False,
                              'validation': 'source hashes, paired title edit, native generation'})
            except (ValueError, KeyError, TypeError, OSError) as exc:
                self.respond({'error': str(exc)}, 400)
            return
        if self.path == '/api/grouped-quest-title-draft':
            try:
                if ACTIVE_PROFILE.get() != 'original':
                    raise ValueError('Quest title drafts require the Original profile')
                length = int(self.headers.get('Content-Length', '0'))
                if not 0 < length < 4096:
                    raise ValueError('Invalid quest title draft size')
                data = json.loads(self.rfile.read(length))
                name, row_id, title = (data[key] for key in ('source_file', 'id', 'english_title'))
                if name not in grouped_original_json.quest_title_json.FILES or \
                   not isinstance(row_id, str) or not isinstance(title, str):
                    raise ValueError('Unknown quest title record')
                original = grouped_document('quests')
                draft = copy.deepcopy(original)
                changed = 0
                for source in draft['sources']:
                    if source['native_path'] != name:
                        continue
                    base = workspace_profile.original_runtime() / (
                        'Client' if source['side'] == 'client' else 'Server/Resource')
                    current = (base / name).read_bytes()
                    if hashlib.sha256(current).hexdigest().upper() != source['source_sha256'].upper():
                        raise ValueError('Original quest source changed; re-export grouped JSON')
                    rows = draft['titles'][f"{source['side']}/{name}"]
                    record = next((row for row in rows if row['id'] == row_id), None)
                    if record is None:
                        raise ValueError('Unknown quest title record')
                    if record['english_title'] == title:
                        continue
                    record['english_title'] = title
                    changed += 1
                if changed != 2:
                    raise ValueError('Paired Client/Server title change required')
                digest = hashlib.sha256(json.dumps([name, row_id, title, original['sources']],
                                                 sort_keys=True).encode('utf-8')).hexdigest()[:16]
                destination = profile_drafts() / 'GroupedQuestTitles' / digest
                if destination.exists():
                    raise ValueError('This quest title draft already exists')
                destination.parent.mkdir(parents=True, exist_ok=True)
                with tempfile.TemporaryDirectory(prefix='quest-title-', dir=destination.parent) as temporary:
                    staged = Path(temporary)
                    result = grouped_original_json.generate(draft, staged / 'Native',
                                                              workspace_profile.WORK / 'ResourceStudioGroupedOriginal')
                    if result['edited_fields'] != 2:
                        raise ValueError('Quest title draft did not change both native copies')
                    (staged / 'quests.json').write_text(json.dumps(draft, ensure_ascii=False,
                                                                  separators=(',', ':')), encoding='utf-8')
                    shutil.copytree(staged, destination)
                self.respond({'saved': str(destination), 'changed_files': 2,
                              'runtime_modified': False,
                              'validation': 'source hashes, paired title edit, native generation'})
            except (ValueError, KeyError, TypeError, OSError) as exc:
                self.respond({'error': str(exc)}, 400)
            return
        if self.path == '/api/refresh-catalog':
            if not CATALOG_REFRESH_LOCK.acquire(blocking=False):
                return self.respond({'error': 'A catalog refresh is already running'}, 409)
            try:
                profile = ACTIVE_PROFILE.get()
                command = [sys.executable, str(HERE / 'catalog' / 'build_catalog.py'),
                           '--profile', profile]
                result = subprocess.run(command, cwd=str(HERE), capture_output=True,
                                        text=True, timeout=240, check=False)
                if result.returncode:
                    return self.respond({'error': 'Catalog refresh failed',
                                         'detail': (result.stderr or result.stdout)[-1200:]}, 500)
                PROFILE_CACHE.pop(profile, None)
                files = profile_data()[1]
                return self.respond({'profile': profile, 'registered': len(files),
                                     'message': 'Catalog refreshed. Game files were not modified.'})
            except subprocess.TimeoutExpired:
                return self.respond({'error': 'Catalog refresh timed out'}, 504)
            except (OSError, ValueError, RuntimeError) as exc:
                return self.respond({'error': 'Catalog refresh could not complete',
                                     'detail': str(exc)}, 500)
            finally:
                CATALOG_REFRESH_LOCK.release()
        if self.path == '/api/generic-text-draft':
            try:
                length = int(self.headers.get('Content-Length', '0'))
                if not 0 < length < 65536:
                    raise ValueError('Invalid one-line draft size')
                data = json.loads(self.rfile.read(length))
                side, name = data['side'], data['path']
                raw = generic_text_source(side, name)
                doc = lossless_text_json.pack(raw, path=f'{side}/{name}')
                if data['source_sha256'].casefold() != doc['source_sha256'].casefold():
                    raise ValueError('Source changed since this line was opened')
                number, old, new = data['line'], data['old_value'], data['new_value']
                if type(number) is not int or not 1 <= number <= len(doc['lines']):
                    raise ValueError('Invalid line number')
                if not isinstance(old, str) or not isinstance(new, str) or old == new:
                    raise ValueError('Change exactly one line value')
                if doc['lines'][number-1][1] != old:
                    raise ValueError('Line changed since this draft was prepared')
                if '\r' in new or '\n' in new:
                    raise ValueError('Only one line value may be changed')
                doc['lines'][number-1][1] = new
                doc['lines'][number-1][0] = lossless_text_json.line_kind(new)
                payload = lossless_text_json.unpack(doc)
                if payload == raw:
                    raise ValueError('No byte change to save')
                dest_dir = profile_drafts() / 'GenericText' / side
                dest_dir.mkdir(parents=True, exist_ok=True)
                safe_name = re.sub(r'[^A-Za-z0-9_.-]', '_', name)
                dest = dest_dir / f'{safe_name}.line{number}.{lossless_text_json.digest(payload)[:12]}.draft'
                with dest.open('xb') as out:
                    out.write(payload)
                self.respond({'saved': str(dest), 'source_sha256': doc['source_sha256'],
                              'draft_sha256': lossless_text_json.digest(payload), 'runtime_modified': False,
                              'validation': 'catalog hash, exact line, encoding and byte round-trip'})
            except (ValueError, KeyError, TypeError, OSError, UnicodeError) as exc:
                self.respond({'error': str(exc)}, 400)
            return
        if self.path == '/api/semantic-four-draft':
            try:
                length = int(self.headers.get('Content-Length', '0'))
                if not 0 < length < 8192:
                    raise ValueError('Invalid draft size')
                data = json.loads(self.rfile.read(length))
                side, name, key, field, value = (data[label] for label in
                                                 ('side', 'table', 'key', 'field', 'value'))
                if not all(isinstance(v, str) for v in (side, name, key, field, value)):
                    raise ValueError('Expected text fields')
                doc, original = four_doc(side, name)
                if data['source_sha256'].casefold() != doc['source_sha256'].casefold():
                    raise ValueError('Source changed since record was opened')
                rec = next(rec for rec in doc['records'] if rec['key'] == key)
                token = next(f for f in rec['fields'] if f['name'] == field)
                if not four_editable(name, rec, token):
                    raise ValueError('Field is read-only or its meaning is unverified')
                if value == token['value']:
                    raise ValueError('No change to save')
                payload = semantic_four.export(doc, original, [{'record': key, 'field': field,
                                                                'value': value}])
                dest_dir = profile_drafts() / 'SemanticFour' / side
                dest_dir.mkdir(parents=True, exist_ok=True)
                digest = hashlib.sha256(payload).hexdigest()
                dest = dest_dir / f'{name}.{digest[:12]}.draft'
                with dest.open('xb') as out:
                    out.write(payload)
                self.respond({'saved': str(dest), 'source_sha256': doc['source_sha256'],
                              'draft_sha256': digest, 'runtime_modified': False,
                              'validation': 'source hash, token span and field syntax'})
            except (ValueError, KeyError, TypeError, OSError, StopIteration) as exc:
                self.respond({'error': str(exc)}, 400)
            return
        if self.path == '/api/grouped-motion-description-draft':
            try:
                if ACTIVE_PROFILE.get() != 'original':
                    raise ValueError('Motion drafts require the Original profile')
                length = int(self.headers.get('Content-Length', '0'))
                if not 0 < length < 4096:
                    raise ValueError('Invalid motion draft size')
                data = json.loads(self.rfile.read(length))
                symbol, description = data['id'], data['description']
                if not isinstance(symbol, str) or not isinstance(description, str) or \
                   not description or len(description) > 120 or any(ord(c) < 32 for c in description):
                    raise ValueError('Enter one motion description of 1 to 120 characters')
                original = grouped_document('gameplay')
                draft = copy.deepcopy(original)
                changed = 0
                for source in draft['sources']:
                    if source['native_path'] != 'propMotion.txt':
                        continue
                    side = source['side']
                    base = workspace_profile.original_runtime() / (
                        'Client' if side == 'client' else 'Server/Resource')
                    current = (base / 'propMotion.txt').read_bytes()
                    if hashlib.sha256(current).hexdigest().upper() != source['source_sha256'].upper():
                        raise ValueError('Original motion source changed; re-export grouped JSON')
                    record = next((row for row in draft['records'][f'{side}/propMotion.txt']
                                   if row['key'] == symbol), None)
                    if record is None:
                        raise ValueError('Unknown motion record')
                    field = next((field for field in record['fields']
                                  if field['name'] == 'szDesc'), None)
                    if field is None:
                        raise ValueError('Motion description field is unavailable')
                    if field['value'] != description:
                        field['value'] = description
                        changed += 1
                if changed != 2:
                    raise ValueError('Paired Client/Server motion description change required')
                digest = hashlib.sha256(json.dumps([symbol, description, original['sources']],
                                                 sort_keys=True).encode('utf-8')).hexdigest()[:16]
                destination = profile_drafts() / 'GroupedMotionDescriptions' / digest
                if destination.exists():
                    raise ValueError('This motion description draft already exists')
                destination.parent.mkdir(parents=True, exist_ok=True)
                with tempfile.TemporaryDirectory(prefix='motion-description-', dir=destination.parent) as temporary:
                    staged = Path(temporary)
                    result = grouped_original_json.generate(
                        draft, staged / 'Native', workspace_profile.WORK / 'ResourceStudioGroupedOriginal')
                    if result['edited_fields'] != 2:
                        raise ValueError('Motion draft did not change both native copies')
                    (staged / 'gameplay.json').write_text(json.dumps(draft, ensure_ascii=False,
                                                                  separators=(',', ':')), encoding='utf-8')
                    shutil.copytree(staged, destination)
                self.respond({'saved': str(destination), 'changed_files': 2,
                              'runtime_modified': False,
                              'validation': 'source hashes, named description, paired native generation'})
            except (ValueError, KeyError, TypeError, OSError) as exc:
                self.respond({'error': str(exc)}, 400)
            return
        if self.path == '/api/semantic-six-draft':
            try:
                length = int(self.headers.get('Content-Length', '0'))
                if not 0 < length < 8192:
                    raise ValueError('Invalid draft size')
                data = json.loads(self.rfile.read(length))
                side, name = data['side'], data['table']
                doc = six_doc(side, name)
                if data['source_sha256'].casefold() != doc['sha256'].casefold():
                    raise ValueError('Source changed since record was opened')
                line, field, value = int(data['line']), int(data['field']), data['value']
                rec = next(r for r in doc['records'] if r['line'] == line)
                if not 0 < field < len(rec['fields']):
                    raise ValueError('Choose a value field; record identifiers are locked')
                selected = rec['fields'][field]
                if not selected.get('name'):
                    raise ValueError('Unnamed field meaning is unverified; use a named field')
                old = selected['value']
                if re.fullmatch(r'[+-]?(?:\d+(?:\.\d*)?|\.\d+|0x[0-9A-Fa-f]+)', old) and \
                   not re.fullmatch(r'[+-]?(?:\d+(?:\.\d*)?|\.\d+|0x[0-9A-Fa-f]+)', value):
                    raise ValueError('Numeric field requires a number')
                if value == rec['fields'][field]['value']:
                    raise ValueError('No change to save')
                path = semantic_six.draft_edit(name, [{'line': line, 'field': field, 'value': value}],
                                               doc['sha256'], side.capitalize())
                self.respond({'saved': str(path), 'draft_sha256': hashlib.sha256(path.read_bytes()).hexdigest(),
                              'runtime_modified': False, 'validation': 'token syntax and source hash only'})
            except (ValueError, KeyError, TypeError, OSError, StopIteration) as exc:
                self.respond({'error': str(exc)}, 400)
            return
        if self.path == '/api/current-file-draft':
            try:
                length = int(self.headers.get('Content-Length', '0'))
                if not 0 < length <= 12_000_000:
                    raise ValueError('Draft exceeds request limit')
                data = json.loads(self.rfile.read(length))
                side, name = data['side'], data['path']
                meta = profile_data()[2].get((side, name))
                if meta is None:
                    raise ValueError('Unknown registered resource')
                original = (current_root(side) / Path(name)).read_bytes()
                digest = hashlib.sha256(original).hexdigest()
                if digest.casefold() != meta['sha256'].casefold() or digest.casefold() != data['source_sha256'].casefold():
                    raise ValueError('Current file changed since registry scan')
                if data['kind'] == 'text':
                    _, encoding, bom = codec.decode(original)
                    if not isinstance(data['text'], str):
                        raise ValueError('Expected text')
                    payload = bytes.fromhex(bom) + data['text'].encode(encoding)
                elif data['kind'] == 'asset':
                    payload = base64.b64decode(data['base64'], validate=True)
                else:
                    raise ValueError('Unknown draft type')
                if len(payload) > 8_000_000:
                    raise ValueError('Draft exceeds 8 MB file limit')
                profile_drafts().mkdir(parents=True, exist_ok=True)
                safe_name = re.sub(r'[^A-Za-z0-9_.-]', '_', Path(name).name)
                dest = profile_drafts() / f'{side}.{safe_name}.{hashlib.sha256(payload).hexdigest()[:12]}.draft'
                with dest.open('xb') as out:
                    out.write(payload)
                self.respond({'saved': str(dest), 'source_sha256': digest,
                              'draft_sha256': hashlib.sha256(payload).hexdigest(), 'runtime_modified': False})
            except (ValueError, KeyError, TypeError, OSError, UnicodeError) as exc:
                self.respond({'error': str(exc)}, 400)
            return
        if self.path == '/api/current-draft':
            try:
                length = int(self.headers.get('Content-Length', '0'))
                if not 0 < length < 16384:
                    raise ValueError('Invalid draft size')
                data = json.loads(self.rfile.read(length))
                side, table, symbol, field, value = (data[k] for k in ('side', 'table', 'id', 'field', 'value'))
                base = current_doc(side, table)
                if data['source_sha256'].casefold() != base['source_sha256'].casefold():
                    raise ValueError('Source changed since record was opened')
                if table in codec.TABLES:
                    if type(value) is not int:
                        raise ValueError('Expected whole number')
                    doc = copy.deepcopy(base)
                    codec.staged_edit(doc, symbol, field, value)
                    bundle = {name: current_doc(side, name) for name in codec.TABLES}
                    bundle[table] = doc
                    codec.validate_bundle(bundle, codec.numeric_definitions(current_root(side)))
                    payload = codec.export(doc)
                else:
                    if field in ('numeric_id', 'duration_minutes'):
                        value = int(value)
                    doc = blocks.staged_edit(base, symbol, field, value)
                    bundle = {name: current_doc(side, name) for name in blocks.FILES}
                    bundle[table] = doc
                    blocks.validate_bundle(bundle, codec.numeric_definitions(current_root(side)))
                    payload = blocks.export(doc)
                profile_drafts().mkdir(parents=True, exist_ok=True)
                name = f'{side}.{table}.{hashlib.sha256(payload).hexdigest()[:12]}.draft'
                dest = profile_drafts() / name
                with dest.open('xb') as out:
                    out.write(payload)
                self.respond({'saved': str(dest), 'source_sha256': base['source_sha256'],
                              'draft_sha256': hashlib.sha256(payload).hexdigest(), 'runtime_modified': False})
            except (ValueError, KeyError, TypeError, OSError) as exc:
                self.respond({'error': str(exc)}, 400)
            return
        if self.path == '/api/extended-draft':
            try:
                length = int(self.headers.get('Content-Length', '0'))
                if not 0 < length < 16384:
                    raise ValueError('Invalid draft size')
                data = json.loads(self.rfile.read(length))
                name, key, field, value = data['table'], data['id'], data['field'], data['value']
                if name not in EXTRA or key not in ROWS[name]:
                    raise ValueError('Unknown semantic record')
                if field in ('numeric_id', 'duration_minutes'):
                    value = int(value)
                doc = blocks.staged_edit(EXTRA[name], key, field, value)
                block_bundle = dict(EXTRA); block_bundle[name] = doc
                blocks.validate_bundle(block_bundle, codec.numeric_definitions(SOURCE))
                DRAFTS.mkdir(exist_ok=True)
                path = DRAFTS / f'{name}.{key}.{field}.{value}.json'
                with path.open('x', encoding='utf-8') as file:
                    json.dump(doc, file, ensure_ascii=False, separators=(',', ':'))
                    file.write('\n')
                self.respond({'saved': str(path), 'runtime_modified': False})
            except (ValueError, KeyError, TypeError, FileExistsError) as exc:
                self.respond({'error': str(exc)}, 400)
            return
        if self.path == '/api/file-draft':
            try:
                length = int(self.headers.get('Content-Length', '0'))
                if not 0 < length <= 12_000_000:
                    raise ValueError('Draft exceeds size limit')
                data = json.loads(self.rfile.read(length))
                name = data['name']
                if name not in OTHER_FILES:
                    raise ValueError('Unknown file')
                original = (SOURCE / name).read_bytes()
                if hashlib.sha256(original).hexdigest() != data['source_sha256']:
                    raise ValueError('Source changed since preview')
                if data['kind'] == 'text':
                    _, encoding, bom = codec.decode(original)
                    if not isinstance(data['text'], str):
                        raise ValueError('Expected text')
                    payload = bytes.fromhex(bom) + data['text'].encode(encoding)
                elif data['kind'] == 'binary':
                    payload = base64.b64decode(data['base64'], validate=True)
                else:
                    raise ValueError('Unknown draft kind')
                if len(payload) > 8_000_000:
                    raise ValueError('Draft exceeds file limit')
                DRAFTS.mkdir(exist_ok=True)
                dest = DRAFTS / (name + '.' + hashlib.sha256(payload).hexdigest()[:12] + '.draft')
                with dest.open('xb') as file:
                    file.write(payload)
                self.respond({'saved': str(dest), 'runtime_modified': False, 'sha256': hashlib.sha256(payload).hexdigest()})
            except (ValueError, KeyError, TypeError, UnicodeError, FileExistsError) as exc:
                self.respond({'error': str(exc)}, 400)
            return
        if self.path != '/api/draft':
            return self.respond({'error': 'Not found'}, 404)
        try:
            length = int(self.headers.get('Content-Length', '0'))
            if not 0 < length < 16384:
                raise ValueError('Invalid request size')
            data = json.loads(self.rfile.read(length))
            table, symbol, field, value = data['table'], data['id'], data['field'], data['value']
            if table not in ROWS or symbol not in ROWS[table] or not SAFE.fullmatch(symbol):
                raise ValueError('Unknown record')
            if field not in codec.EDITABLE[table] or type(value) is not int:
                raise ValueError('Field is not enabled for editing')
            doc = json.loads(json.dumps(DOCS[table]))
            codec.staged_edit(doc, symbol, field, value)
            codec.validate(doc)
            DRAFTS.mkdir(exist_ok=True)
            path = DRAFTS / f'{table}.{symbol}.{field}.{value}.json'
            if path.exists():
                raise ValueError('Draft already exists')
            path.write_text(json.dumps({'source_sha256': DOCS[table]['source_sha256'], 'table': table,
                                        'id': symbol, 'field': field, 'value': value,
                                        'record': next(r for r in doc['rows'] if r.get('id') == symbol)},
                                       indent=2, ensure_ascii=False) + '\n', encoding='utf-8')
            self.respond({'saved': str(path), 'runtime_modified': False})
        except (ValueError, KeyError, TypeError) as exc:
            self.respond({'error': str(exc)}, 400)


def studio_port():
    try:
        port = int(os.environ.get('FLYFF_STUDIO_PORT', '8765'))
    except ValueError as exc:
        raise ValueError('FLYFF_STUDIO_PORT must be a number from 1 to 65535') from exc
    if not 1 <= port <= 65535:
        raise ValueError('FLYFF_STUDIO_PORT must be a number from 1 to 65535')
    return port


if __name__ == '__main__':
    codec.validate_bundle(DOCS, codec.numeric_definitions(SOURCE))
    port = studio_port()
    print(f'Resource Studio preview: http://127.0.0.1:{port}', flush=True)
    ThreadingHTTPServer(('127.0.0.1', port), Handler).serve_forever()
