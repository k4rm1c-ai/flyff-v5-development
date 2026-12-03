"""Read-only server and database package snapshot for Resource Studio."""

from __future__ import annotations

import json
import hashlib
import re
import subprocess
from pathlib import Path


SERVERS = ('AccountServer', 'Certifier', 'DatabaseServer', 'CoreServer',
           'LoginServer', 'CacheServer', 'WorldServer')
DSN = re.compile(r'^\s*(DSN_NAME_[A-Za-z0-9_]+)\s+"?([^"\s/]+)"?', re.I)


def _processes() -> tuple[list[dict], str | None]:
    # Fixed read-only CIM query. Never return command lines or environment data.
    command = ('Get-CimInstance Win32_Process | '
               'Select-Object Name,ProcessId,ExecutablePath | ConvertTo-Json -Compress')
    try:
        result = subprocess.run(
            ['powershell.exe', '-NoProfile', '-NonInteractive', '-Command', command],
            capture_output=True, text=True, timeout=8, check=True)
        value = json.loads(result.stdout or '[]')
        return (value if isinstance(value, list) else [value]), None
    except (OSError, ValueError, subprocess.SubprocessError):
        return [], 'Process inventory unavailable; readiness cannot be confirmed.'


def _dsn_names(script_root: Path) -> list[dict]:
    out = []
    if not script_root.is_dir():
        return out
    for path in sorted(script_root.glob('*.ini')):
        for number, line in enumerate(path.read_text(encoding='latin-1').splitlines(), 1):
            if line.lstrip().startswith(('//', '#', ';')):
                continue
            match = DSN.match(line)
            if match:
                out.append({'config': path.name, 'line': number,
                            'setting': match.group(1), 'dsn': match.group(2)})
    return out


def snapshot(runtime_root: Path, database_package: Path | None = None) -> dict:
    runtime_root = runtime_root.resolve()
    server_root = runtime_root / 'Server'
    program = server_root / 'Program'
    processes, process_note = _processes()
    by_name = {}
    for row in processes:
        name = str(row.get('Name', '')).casefold()
        by_name.setdefault(name, []).append(row)
    servers = []
    for name in SERVERS:
        files = list(program.rglob(name + '.exe')) if program.is_dir() else []
        matches = by_name.get((name + '.exe').casefold(), [])
        selected = []
        elsewhere = 0
        for process in matches:
            process_path = process.get('ExecutablePath') or ''
            if process_path and any(Path(process_path).resolve() == item.resolve() for item in files):
                selected.append(int(process['ProcessId']))
            else:
                elsewhere += 1
        servers.append({'name': name, 'copied_executable': str(files[0]) if files else None,
                        'copied_executable_present': bool(files),
                        'copied_process_pids': sorted(selected),
                        'same_named_processes_elsewhere': elsewhere,
                        'readiness': 'unverified',
                        'status': ('process state unknown' if process_note else
                                   'running copied executable' if selected else
                                   'not running from copied executable')})
    manifest_path = database_package / 'Schema_Manifest.json' if database_package else None
    manifest = json.loads(manifest_path.read_text(encoding='utf-8')) if manifest_path and manifest_path.is_file() else None
    scripts = [{'name': path.name, 'bytes': path.stat().st_size}
               for path in sorted(database_package.glob('*') if database_package else []) if path.is_file() and
               path.suffix.lower() in ('.sql', '.ps1', '.json', '.csv', '.txt')]
    original_database = runtime_root.parents[2] / 'Database'
    original_scripts = []
    for path in sorted(original_database.glob('*')):
        if not path.is_file():
            continue
        raw = path.read_bytes()
        original_scripts.append({'name': path.name, 'bytes': len(raw),
                                 'sha256': hashlib.sha256(raw).hexdigest(),
                                 'credential_review': path.name in ('1.DBSetup.sql', '3.Create-Logins.sql')})
    return {'read_only': True, 'runtime_root': str(runtime_root),
            'server_program': str(program), 'server_resource': str(server_root / 'Resource'),
            'server_script': str(server_root / 'script'),
            'client_resource': str(runtime_root / 'Client'),
            'process_note': process_note,
            'servers': servers, 'dsn_names': _dsn_names(server_root / 'script'),
            'database_package': {'path': str(database_package) if database_package else None,
                                 'present': database_package.is_dir() if database_package else False,
                                 'files': scripts, 'manifest': manifest},
            'original_database': {'path': str(original_database), 'files': original_scripts,
                                  'note': 'File inventory only; SQL content and installed schema are not displayed or executed.'},
            'database_connection': 'not attempted',
            'credentials': 'redacted',
            'note': 'A running process does not establish server readiness or SQL connectivity.'}
