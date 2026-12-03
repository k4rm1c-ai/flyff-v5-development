"""Read-only identity and resource snapshot for the selected copied Neuz client."""
from __future__ import annotations

import hashlib
import json
import subprocess
from datetime import datetime, timezone
from pathlib import Path


UI_FILES = ('resdata.inc', 'ResData.h', 'WndStyle.h', 'defineNeuz.h')
LOG_FILES = ('error.log', 'error.txt', 'connect.txt', 'DisconnectLog.txt',
             'CoreJsonStartup.log', 'CatcherPick080.log')
SAFE_SETTINGS = {'resolution', 'lang', 'fullscreen', 'Interface', 'WindowAlpha'}


def _hash(path: Path) -> str:
    h = hashlib.sha256()
    with path.open('rb') as source:
        for block in iter(lambda: source.read(1024 * 1024), b''):
            h.update(block)
    return h.hexdigest()


def _file(path: Path, with_hash: bool = False) -> dict:
    if not path.is_file():
        return {'path': str(path), 'present': False}
    stat = path.stat()
    item = {'path': str(path), 'present': True, 'bytes': stat.st_size,
            'modified_utc': datetime.fromtimestamp(stat.st_mtime, timezone.utc).isoformat()}
    if with_hash:
        item['sha256'] = _hash(path)
    return item


def _processes(exe: Path) -> tuple[list[int], str | None]:
    command = ('Get-CimInstance Win32_Process -Filter "Name=\'Neuz.exe\'" | '
               'Select-Object ProcessId,ExecutablePath | ConvertTo-Json -Compress')
    try:
        result = subprocess.run(['powershell.exe', '-NoProfile', '-NonInteractive',
                                 '-Command', command], capture_output=True,
                                text=True, timeout=8, check=True)
        rows = json.loads(result.stdout or '[]')
        rows = rows if isinstance(rows, list) else [rows]
        exact = [int(row['ProcessId']) for row in rows
                 if row.get('ExecutablePath') and
                 Path(row['ExecutablePath']).resolve() == exe.resolve()]
        return sorted(exact), None
    except (OSError, ValueError, KeyError, subprocess.SubprocessError):
        return [], 'Process inventory unavailable; running state is unverified.'


def _settings(path: Path) -> dict:
    if not path.is_file():
        return {}
    settings = {}
    for line in path.read_text(encoding='latin-1').splitlines():
        parts = line.split()
        if parts and parts[0] in SAFE_SETTINGS:
            settings[parts[0]] = ' '.join(parts[1:])[:80]
    return settings


def snapshot(runtime_root: Path) -> dict:
    client = runtime_root.resolve() / 'Client'
    exe = client / 'Neuz.exe'
    pids, note = _processes(exe)
    manifest = client / 'CoreJson' / 'manifest.json'
    manifest_info = _file(manifest, with_hash=True)
    if manifest.is_file():
        try:
            value = json.loads(manifest.read_text(encoding='utf-8'))
            manifest_info['format'] = value.get('format') or value.get('schema')
            manifest_info['entry_count'] = len(value.get('files', [])) if isinstance(value.get('files'), list) else None
        except (UnicodeError, ValueError):
            manifest_info['parse_status'] = 'unverified'
    return {'read_only': True, 'profile': 'copied QA runtime',
            'runtime_root': str(runtime_root.resolve()),
            'client_root': str(client), 'executable': _file(exe, with_hash=True),
            'exact_process_pids': pids, 'process_note': note,
            'readiness': 'unverified',
            'ui_resources': {name: _file(client / name, with_hash=True) for name in UI_FILES},
            'recent_logs': {name: _file(client / name) for name in LOG_FILES},
            'safe_settings': _settings(client / 'neuz.ini'),
            'core_json_manifest': manifest_info,
            'note': 'An exact process match does not prove login or world entry. Log contents and account settings are not exposed.'}
