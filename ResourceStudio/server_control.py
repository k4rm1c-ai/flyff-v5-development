"""Guarded Original server controls. Never accepts caller-supplied paths."""
from __future__ import annotations

import json
import secrets
import subprocess
import locale
import tempfile
import threading
import time
from pathlib import Path

ROOT = Path(r'C:\Users\jenca\FlyffOriginalV5')
NAMES = ('AccountServer', 'Certifier', 'DatabaseServer', 'CoreServer',
         'CacheServer', 'LoginServer', 'WorldServer')
BINARIES = {
    'AccountServer': 'Server/Program/AccountServer/AccountServer.exe',
    'Certifier': 'Server/Program/Certifier/Certifier.exe',
    'DatabaseServer': 'Server/Resource/DatabaseServer.exe',
    'CoreServer': 'Server/Program/CoreServer/CoreServer.exe',
    'CacheServer': 'Server/Program/CacheServer/CacheServer.exe',
    'LoginServer': 'Server/Program/LoginServer/LoginServer.exe',
    'WorldServer': 'Server/Resource/WorldServer.exe',
    'VoiceRelayServer': 'Server/Resource/VoiceRelayServer.exe',
    'Neuz': 'Client/Neuz.exe',
}
_lock = threading.Lock()
_pending: dict[str, tuple[str, float]] = {}


def _run(args: list[str], timeout: int) -> subprocess.CompletedProcess:
    # Native launchers start long-lived child programs. On Windows those
    # children can inherit capture pipes and keep communicate() waiting even
    # after the launcher has exited. Capture to files instead; wait only for
    # the actual launcher, never for EOF from the game servers.
    with tempfile.TemporaryFile(mode='w+b') as out, tempfile.TemporaryFile(mode='w+b') as err:
        try:
            result = subprocess.run(args, stdout=out, stderr=err, timeout=timeout,
                                    check=False, creationflags=getattr(subprocess, 'CREATE_NO_WINDOW', 0))
        except subprocess.TimeoutExpired as exc:
            raise ValueError('Native server operation timed out; inspect process and save state before retrying.') from exc
        encoding = locale.getpreferredencoding(False)
        out.seek(0); err.seek(0)
        stdout = out.read(1024*1024 + 1)
        stderr = err.read(1024*1024 + 1)
        if len(stdout)>1024*1024 or len(stderr)>1024*1024:
            raise ValueError('Native launcher output exceeds review limit; inspect process state.')
        return subprocess.CompletedProcess(args, result.returncode,
            stdout.decode(encoding, errors='replace'), stderr.decode(encoding, errors='replace'))


def _canonical(root: Path) -> Path:
    if root.resolve() != ROOT.resolve():
        raise ValueError('Server controls are available only for the canonical Original folder.')
    return ROOT


def _processes(runner=_run) -> list[dict]:
    command = ('Get-CimInstance Win32_Process | Where-Object { '
               "$_.Name -in @('AccountServer.exe','Certifier.exe','DatabaseServer.exe',"
               "'CoreServer.exe','CacheServer.exe','LoginServer.exe','WorldServer.exe',"
               "'VoiceRelayServer.exe','Neuz.exe') } | "
               'Select-Object Name,ProcessId,ExecutablePath | ConvertTo-Json -Compress')
    result = runner(['powershell.exe', '-NoProfile', '-NonInteractive', '-Command', command], 10)
    if result.returncode:
        raise ValueError('Process inventory unavailable; controls disabled.')
    rows = json.loads(result.stdout or '[]')
    return rows if isinstance(rows, list) else [rows]


def status(root: Path = ROOT, runner=_run) -> dict:
    root = _canonical(root)
    rows = _processes(runner)
    by_name: dict[str, list[dict]] = {}
    for row in rows:
        by_name.setdefault(str(row.get('Name', '')).casefold(), []).append(row)
    services = []
    for name, relative in BINARIES.items():
        expected = (root / relative).resolve()
        matches = by_name.get((name + '.exe').casefold(), [])
        own, foreign = [], []
        for row in matches:
            path = row.get('ExecutablePath')
            pid = int(row.get('ProcessId', 0))
            (own if path and Path(path).resolve() == expected else foreign).append(pid)
        services.append({'name': name, 'binary_present': expected.is_file(),
                         'pids': sorted(own), 'conflicting_pids': sorted(foreign)})
    return {'root': str(root), 'services': services,
            'all_seven_running': all(s['pids'] for s in services if s['name'] in NAMES),
            'voice_running': bool(next(s for s in services if s['name'] == 'VoiceRelayServer')['pids']),
            'neuz_open': bool(next(s for s in services if s['name'] == 'Neuz')['pids']),
            'readiness_note': 'Process presence is not proof of login, world entry, or save health.'}


def _script(action: str, root: Path) -> Path:
    if action not in ('start', 'stop'):
        raise ValueError('Unknown server action.')
    name = 'start-original.ps1' if action == 'start' else 'stop-original.ps1'
    path = root / 'scripts' / name
    if not path.is_file() or path.resolve().parent != (root / 'scripts').resolve():
        raise ValueError('Canonical Original script is unavailable.')
    return path


def _guard(action: str, state: dict) -> None:
    services = state['services']
    if any(s['conflicting_pids'] for s in services):
        raise ValueError('A same-named process outside Original is running; action refused.')
    if action == 'start':
        if any(s['pids'] for s in services):
            raise ValueError('Original client or servers already running; start refused.')
        if any(not s['binary_present'] for s in services):
            raise ValueError('An Original client or server binary is missing.')
    elif action == 'stop':
        if state['neuz_open']:
            raise ValueError('Log out normally and close Neuz before stopping servers.')
        if not any(s['pids'] for s in services if s['name'] != 'Neuz'):
            raise ValueError('No Original server is running.')


def preview(action: str, root: Path = ROOT, runner=_run) -> dict:
    root = _canonical(root)
    path = _script(action, root)
    state = status(root, runner)
    _guard(action, state)
    result = runner(['powershell.exe', '-NoProfile', '-NonInteractive', '-File',
                     str(path), '-PreflightOnly'] + (['-NoClient'] if action == 'start' else []), 45)
    if result.returncode:
        raise ValueError('Original script preflight failed: ' + (result.stderr or result.stdout)[-1200:])
    token = secrets.token_urlsafe(24)
    with _lock:
        _pending.clear()
        _pending[token] = (action, time.monotonic() + 60)
    return {'action': action, 'token': token, 'expires_seconds': 60,
            'script': str(path), 'preflight': result.stdout[-1200:],
            'effect': ('Start voice relay and seven Original servers; leave Neuz closed.' if action == 'start'
                       else 'Close seven Original servers in save-safe order, then stop voice relay.'),
            'state': state}


def execute(action: str, token: str, root: Path = ROOT, runner=_run) -> dict:
    root = _canonical(root)
    with _lock:
        entry = _pending.pop(token, None)
        if not entry or entry[0] != action or time.monotonic() > entry[1]:
            raise ValueError('Preview expired or already used; preview again.')
        state = status(root, runner)
        _guard(action, state)
        path = _script(action, root)
        result = runner(['powershell.exe', '-NoProfile', '-NonInteractive', '-File', str(path)] +
                        (['-NoClient'] if action == 'start' else []), 180)
    return {'action': action, 'ok': result.returncode == 0, 'exit_code': result.returncode,
            'output': result.stdout[-4000:], 'error': result.stderr[-2000:],
            'state': status(root, runner)}
