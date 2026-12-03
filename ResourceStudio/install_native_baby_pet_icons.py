"""Guarded Original-only install of eight staged native Baby pet portraits.

Default mode is a read-only dry-run. --apply requires all game processes stopped,
backs up every changed file, updates paired native/CoreJson resources, refreshes
the grouped items JSON, then runs release gates. --rollback restores a named
backup with the same process guard. No copied game build is created.
"""
from __future__ import annotations

import argparse
import copy
import csv
import hashlib
import io
import json
import os
import re
import shutil
import subprocess
import sys
from datetime import datetime
from pathlib import Path

from PIL import Image

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
sys.path.insert(0, str(HERE / 'CoreJsonCodec'))
import legacy_resources as codec  # noqa: E402
import resource_schema as schema_codec  # noqa: E402
import retire_scrolls_corejson as pinned  # noqa: E402

STAGED = HERE / 'GeneratedPetIcons'
NATIVE = pinned.NATIVE
AUTHOR = pinned.AUTHOR
RUNTIMES = pinned.RUNTIMES
MANIFESTS = pinned.MANIFESTS
CONTRACT = pinned.CONTRACT
BRIDGE = pinned.BRIDGE
BACKUPS = HERE / 'Backups'
GAME_PROCESSES = {name.casefold() for name in (
    'Neuz.exe', 'Certifier.exe', 'AccountServer.exe', 'DatabaseServer.exe',
    'CoreServer.exe', 'CacheServer.exe', 'LoginServer.exe', 'WorldServer.exe',
    'VoiceRelayServer.exe')}


def sha(raw: bytes) -> str:
    return hashlib.sha256(raw).hexdigest()


def active_game_processes() -> list[str]:
    result = subprocess.run(['tasklist', '/FO', 'CSV', '/NH'], capture_output=True,
                            text=True, timeout=15, check=True)
    active = {row[0] for row in csv.reader(io.StringIO(result.stdout))
              if row and row[0].casefold() in GAME_PROCESSES}
    return sorted(active)


def staged_rows(*, allow_installed: bool = False) -> list[dict]:
    manifest = json.loads((STAGED / 'manifest.json').read_text(encoding='utf-8'))
    rows = manifest['rows']
    if manifest['installed'] or len(rows) != 8 or len({r['symbol'] for r in rows}) != 8:
        raise ValueError('Staged icon manifest is not the expected eight-row draft')
    for row in rows:
        path = STAGED / row['icon']
        if Path(row['icon']).name != row['icon'] or not path.is_file() or sha(path.read_bytes()) != row['icon_sha256']:
            raise ValueError(f"Staged icon hash mismatch: {row['icon']}")
        model = ROOT / 'Client' / 'Model' / row['model']
        if not model.is_file() or sha(model.read_bytes()) != row['model_sha256']:
            raise ValueError(f"Original model hash mismatch: {row['model']}")
        with Image.open(path) as image:
            if image.size != (32, 32) or not image.getbbox():
                raise ValueError(f"Invalid icon image: {row['icon']}")
        if not allow_installed and (ROOT / 'Client' / 'Item' / row['icon']).exists():
            raise ValueError(f"Target icon filename already exists: {row['icon']}")
    return rows


def verify_installed() -> dict:
    rows = staged_rows(allow_installed=True)
    symbols = {row['symbol']: row['icon'] for row in rows}
    for row in rows:
        icon = ROOT / 'Client' / 'Item' / row['icon']
        if not icon.is_file() or sha(icon.read_bytes()) != row['icon_sha256']:
            raise ValueError(f"Installed icon hash mismatch: {row['icon']}")
    native = NATIVE[0].read_bytes()
    if any(path.read_bytes() != native for path in NATIVE):
        raise ValueError('Installed native item copies differ')
    lines = {line.split('\t', 1)[0]: line for line in native.decode('utf-16').splitlines()
             if line.split('\t', 1)[0] in symbols}
    if set(lines) != set(symbols):
        raise ValueError('Installed native pet rows missing')
    for symbol, icon in symbols.items():
        if lines[symbol].count(f'"""{icon}"""') != 1 or 'Itm_D2PetBox.dds' in lines[symbol]:
            raise ValueError(f'Installed native icon mapping differs: {symbol}')
    runtime_raw = RUNTIMES[0].read_bytes()
    if any(path.read_bytes() != runtime_raw for path in RUNTIMES):
        raise ValueError('Installed CoreJson item copies differ')
    runtime = json.loads(runtime_raw)
    mapped = {row['symbol']: row['icon'] for row in runtime['rows'] if row['symbol'] in symbols}
    if mapped != symbols or runtime['source_sha256'] != sha(native):
        raise ValueError('Installed CoreJson icon mapping or source pin differs')
    if json.loads(AUTHOR.read_text(encoding='utf-8')) != codec.parse('propItem.txt', native):
        raise ValueError('Installed CoreJson authoring differs from native')
    grouped_root = HERE / 'ResourceStudioGroupedOriginal'
    grouped = json.loads((grouped_root / 'items.json').read_text(encoding='utf-8'))
    for source in grouped['sources']:
        if source.get('native_path') != 'propItem.txt':
            continue
        side = source['side']
        if (source['source_sha256'].casefold() != sha(native) or
                (grouped_root / source['baseline_path']).read_bytes() != native or
                (grouped_root / 'GeneratedNative' / side / 'propItem.txt').read_bytes() != native):
            raise ValueError(f'Grouped item JSON/native parity differs: {side}')
    if any(path.read_bytes() != MANIFESTS[0].read_bytes() for path in MANIFESTS):
        raise ValueError('Installed CoreJson manifests differ')
    command = [sys.executable, str(HERE / 'native_json_release_gate.py'),
               '--source-root', str(ROOT / 'Source'), '--client-root', str(ROOT / 'Client'),
               '--server-resource-root', str(ROOT / 'Server' / 'Resource'),
               '--corejson-root', str(ROOT / 'Client' / 'CoreJson'), '--json']
    result = subprocess.run(command, cwd=ROOT, capture_output=True, text=True,
                            check=True, timeout=120)
    if not json.loads(result.stdout)['passed']:
        raise ValueError('Native CoreJson release gate failed')
    return {'installed': True, 'icons': len(rows), 'native_sha256': sha(native),
            'runtime_sha256': sha(runtime_raw), 'grouped_items_parity': True,
            'corejson_gate': True}


def grouped_files() -> list[Path]:
    folder = HERE / 'ResourceStudioGroupedOriginal'
    return [folder / 'items.json'] + [folder / side / 'propItem.txt'
            for side in ('BaselineNative/client', 'BaselineNative/server',
                         'GeneratedNative/client', 'GeneratedNative/server')]


def prepare() -> tuple[dict[Path, bytes], dict]:
    rows = staged_rows()
    baseline = NATIVE[0].read_bytes()
    if any(path.read_bytes() != baseline for path in NATIVE):
        raise ValueError('Three native propItem copies differ')
    old_doc = codec.parse('propItem.txt', baseline)
    if json.loads(AUTHOR.read_text(encoding='utf-8')) != old_doc:
        raise ValueError('CoreJson authoring item table differs from native resource')
    runtime_raw = RUNTIMES[0].read_bytes()
    if any(path.read_bytes() != runtime_raw for path in RUNTIMES):
        raise ValueError('Client/Server CoreJson runtime item tables differ')
    runtime = json.loads(runtime_raw)
    if runtime['source_sha256'] != sha(baseline) or runtime['authoring_sha256'] != sha(AUTHOR.read_bytes()):
        raise ValueError('CoreJson item source pin differs')
    old_manifest_raw = MANIFESTS[0].read_bytes()
    if any(path.read_bytes() != old_manifest_raw for path in MANIFESTS):
        raise ValueError('Client/Server CoreJson manifests differ')
    manifest = json.loads(old_manifest_raw)
    original_symbols = [r['id'] for r in old_doc['rows'] if r['kind'] == 'record']
    if original_symbols != [r['symbol'] for r in runtime['rows']]:
        raise ValueError('Native and CoreJson item row order differs')
    lines = baseline.decode('utf-16').splitlines(keepends=True)
    replacements = {r['symbol']: r['icon'] for r in rows}
    seen: set[str] = set()
    for index, line in enumerate(lines):
        symbol = line.split('\t', 1)[0]
        if symbol not in replacements:
            continue
        old_icon = '"""Itm_D2PetBox.dds"""'
        if symbol in seen or line.count(old_icon) != 1:
            raise ValueError(f'Expected exactly one generic icon in {symbol}')
        lines[index] = line.replace(old_icon, f'"""{replacements[symbol]}"""')
        seen.add(symbol)
    if seen != set(replacements):
        raise ValueError(f'Native pet rows missing: {sorted(set(replacements) - seen)}')
    native_new = ''.join(lines).encode('utf-16')
    new_doc = codec.parse('propItem.txt', native_new)
    author_new = (json.dumps(new_doc, ensure_ascii=True, separators=(',', ':')) + '\n').encode('utf-8')
    runtime_new = copy.deepcopy(runtime)
    runtime_new['source_sha256'] = sha(native_new)
    runtime_new['authoring_sha256'] = sha(author_new)
    runtime_seen = set()
    for row in runtime_new['rows']:
        if row['symbol'] in replacements:
            if row['icon'] != 'Itm_D2PetBox.dds' or row['symbol'] in runtime_seen:
                raise ValueError(f"CoreJson pet icon differs: {row['symbol']}")
            row['icon'] = replacements[row['symbol']]
            runtime_seen.add(row['symbol'])
    if runtime_seen != seen:
        raise ValueError('CoreJson pet rows differ from native rows')
    runtime_bytes = (json.dumps(runtime_new, ensure_ascii=False, separators=(',', ':'),
                                allow_nan=False) + '\n').encode('utf-8')
    docs = {name: codec.parse(name, (ROOT / 'Server' / 'Resource' / name).read_bytes())
            for name in codec.TABLES}
    docs['propItem.txt'] = new_doc
    definitions = codec.numeric_definitions(ROOT / 'Server' / 'Resource')
    schema = schema_codec.load_schema(docs)
    summary = schema_codec.summarize(schema, docs, definitions)
    table = manifest['tables']['propItem.txt']
    if table['records'] != len(original_symbols):
        raise ValueError('CoreJson manifest item row count differs')
    table.update(records=len(runtime_new['rows']), bytes=len(runtime_bytes),
                 sha256=sha(runtime_bytes), schema_summary=summary['propItem.txt'])
    manifest_new = (json.dumps(manifest, indent=2) + '\n').encode('utf-8')
    contract = CONTRACT.read_text(encoding='ascii')
    old_immutable, old_masks = pinned.immutable_hash(old_doc, runtime['rows'], schema)
    if old_immutable not in contract or len(old_masks) != len(original_symbols):
        raise ValueError('Old item immutable pin differs')
    immutable, masks = pinned.immutable_hash(new_doc, runtime_new['rows'], schema)
    mask_lines = [' ' + ','.join(map(str, masks[i:i + 80])) + ','
                  for i in range(0, len(masks), 80)]
    contract = pinned.replace_once(contract, r'inline constexpr unsigned char Masks1\[\] = \{\n.*?\n\};',
                                   'inline constexpr unsigned char Masks1[] = {\n' +
                                   '\n'.join(mask_lines) + '\n};', re.S)
    contract = pinned.replace_once(contract,
        r'(\{"propItem\.txt","propItem\.txt\.runtime\.json",)"[a-f0-9]{64}","[a-f0-9]{64}",\d+,',
        '{"propItem.txt","propItem.txt.runtime.json","' + sha(native_new) + '","' +
        immutable + '",' + str(len(masks)) + ',')
    bridge = pinned.replace_once(BRIDGE.read_text(encoding='utf-8'),
                                 r'ManifestPin="[a-f0-9]{64}"',
                                 'ManifestPin="' + sha(manifest_new) + '"')
    payloads = {path: native_new for path in NATIVE}
    payloads[AUTHOR] = author_new
    payloads.update({path: runtime_bytes for path in RUNTIMES})
    payloads.update({path: manifest_new for path in MANIFESTS})
    payloads[CONTRACT] = contract.encode('ascii')
    payloads[BRIDGE] = bridge.encode('utf-8')
    payloads.update({ROOT / 'Client' / 'Item' / row['icon']: (STAGED / row['icon']).read_bytes()
                     for row in rows})
    return payloads, {'symbols': replacements, 'native_before_sha256': sha(baseline),
                      'native_after_sha256': sha(native_new),
                      'runtime_after_sha256': sha(runtime_bytes),
                      'manifest_after_sha256': sha(manifest_new),
                      'files_to_change': len(payloads), 'grouped_json_refresh': 'items'}


def write_backup(paths: list[Path]) -> Path:
    folder = BACKUPS / ('native-baby-icons-' + datetime.now().strftime('%Y%m%d-%H%M%S'))
    if folder.exists():
        raise ValueError('Backup folder already exists')
    entries = []
    for path in paths:
        relative = path.relative_to(ROOT)
        existed = path.is_file()
        if existed:
            target = folder / relative
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(path.read_bytes())
        entries.append({'path': relative.as_posix(), 'existed': existed,
                        'sha256': sha(path.read_bytes()) if existed else None})
    (folder / 'backup-manifest.json').write_text(json.dumps({'kind': 'native-baby-icon-backup',
                                                             'entries': entries}, indent=2) + '\n',
                                                  encoding='utf-8')
    return folder


def restore(folder: Path, *, automatic_failure: bool = False) -> None:
    folder = folder.resolve(strict=True)
    if folder.parent != BACKUPS.resolve():
        raise ValueError('Rollback path is outside Original pet icon backups')
    manifest = json.loads((folder / 'backup-manifest.json').read_text(encoding='utf-8'))
    if manifest['kind'] != 'native-baby-icon-backup':
        raise ValueError('Wrong rollback manifest')
    if not automatic_failure:
        for entry in manifest['entries']:
            target = (ROOT / entry['path']).resolve()
            if not target.is_relative_to(ROOT.resolve()):
                raise ValueError('Rollback target outside Original')
            expected = entry.get('installed_sha256')
            if expected is None or not target.is_file() or sha(target.read_bytes()) != expected:
                raise ValueError(f'Installed file drift; rollback refused: {entry["path"]}')
    for entry in manifest['entries']:
        target = (ROOT / entry['path']).resolve()
        if not target.is_relative_to(ROOT.resolve()):
            raise ValueError('Rollback target outside Original')
        if entry['existed']:
            source = folder / entry['path']
            data = source.read_bytes()
            if sha(data) != entry['sha256']:
                raise ValueError(f'Rollback backup hash mismatch: {entry["path"]}')
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(data)
        elif target.exists():
            target.unlink()


def gate() -> None:
    commands = [
        [sys.executable, str(HERE / 'grouped_original_json.py'), 'export', '--domain', 'items'],
        [sys.executable, str(HERE / 'grouped_original_json.py'), 'verify', '--domain', 'items'],
        [sys.executable, str(HERE / 'native_json_release_gate.py'),
         '--source-root', str(ROOT / 'Source'), '--client-root', str(ROOT / 'Client'),
         '--server-resource-root', str(ROOT / 'Server' / 'Resource'),
         '--corejson-root', str(ROOT / 'Client' / 'CoreJson'), '--json'],
    ]
    for command in commands:
        subprocess.run(command, cwd=ROOT, check=True, timeout=120)


def record_installed_hashes(folder: Path) -> None:
    path = folder / 'backup-manifest.json'
    manifest = json.loads(path.read_text(encoding='utf-8'))
    for entry in manifest['entries']:
        target = ROOT / entry['path']
        if not target.is_file():
            raise ValueError(f'Installed target missing: {entry["path"]}')
        entry['installed_sha256'] = sha(target.read_bytes())
    path.write_text(json.dumps(manifest, indent=2) + '\n', encoding='utf-8')


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument('--apply', action='store_true')
    mode.add_argument('--rollback', type=Path)
    mode.add_argument('--verify', action='store_true')
    args = parser.parse_args()
    if args.verify:
        print(json.dumps(verify_installed(), indent=2))
        return
    active = active_game_processes()
    if args.rollback:
        if active:
            raise ValueError(f'Game processes still active: {active}')
        restore(args.rollback)
        print(json.dumps({'rolled_back': str(args.rollback)}, indent=2))
        return
    payloads, report = prepare()
    report['active_game_processes'] = active
    report['applied'] = args.apply
    if not args.apply:
        print(json.dumps(report, indent=2))
        return
    if active:
        raise ValueError(f'Game processes still active: {active}')
    backup = write_backup(list(payloads) + grouped_files())
    try:
        for path, data in payloads.items():
            temporary = path.with_name(path.name + '.baby-icon-tmp')
            with temporary.open('xb') as output:
                output.write(data)
            os.replace(temporary, path)
        gate()
        record_installed_hashes(backup)
    except BaseException:
        restore(backup, automatic_failure=True)
        raise
    report['backup'] = str(backup)
    print(json.dumps(report, indent=2))


if __name__ == '__main__':
    main()
