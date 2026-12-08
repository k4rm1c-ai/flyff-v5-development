"""Canonical Original program inventory and guarded build control."""
from __future__ import annotations

import hashlib
import os
import json
import secrets
import subprocess
import threading
import time
from datetime import datetime, timezone
from pathlib import Path

import server_control

ROOT = Path(r'C:\Users\jenca\FlyffOriginalV5')
SCRIPT = 'scripts/inventory88/Invoke-FinalOriginalBuildInstall.ps1'
MANIFEST = 'Source/docs/integration/inventory88-final-build-manifest.json'
PROGRAMS = (
    ('AccountServer', 'Source/Program/AccountServer/AccountServer.vcxproj', 'Run/Server/Program/AccountServer/AccountServer.exe', 'Server/Program/AccountServer/AccountServer.exe'),
    ('Certifier', 'Source/Program/Certifier/Certifier.vcxproj', 'Run/Server/Program/Certifier/Certifier.exe', 'Server/Program/Certifier/Certifier.exe'),
    ('DatabaseServer', 'Source/Program/DatabaseServer/DatabaseServer.vcxproj', 'Run/Server/Resource/DatabaseServer.exe', 'Server/Resource/DatabaseServer.exe'),
    ('CoreServer', 'Source/Program/CoreServer/CoreServer.vcxproj', 'Run/Server/Program/CoreServer/CoreServer.exe', 'Server/Program/CoreServer/CoreServer.exe'),
    ('CacheServer', 'Source/Program/CacheServer/CacheServer.vcxproj', 'Run/Server/Program/CacheServer/CacheServer.exe', 'Server/Program/CacheServer/CacheServer.exe'),
    ('LoginServer', 'Source/Program/LoginServer/LoginServer.vcxproj', 'Run/Server/Program/LoginServer/LoginServer.exe', 'Server/Program/LoginServer/LoginServer.exe'),
    ('WorldServer', 'Source/Program/WorldServer/WorldServer.vcxproj', 'Run/Server/Resource/WorldServer.exe', 'Server/Resource/WorldServer.exe'),
    ('Neuz', 'Source/Program/Neuz/Neuz.vcxproj', 'Run/Client/Neuz.exe', 'Client/Neuz.exe'),
    ('VoiceRelayServer', 'Source/Program/VoiceRelay/build-relay.cmd', 'Run/VoiceRelayServer.exe', 'Server/Resource/VoiceRelayServer.exe'),
    ('VoiceKeyTool', 'Source/Program/VoiceRelay/build-relay.cmd', 'Run/VoiceKeyTool.exe', 'Server/Resource/VoiceKeyTool.exe'),
)
_lock = threading.Lock()
_pending: dict[str, float] = {}
_job: dict = {'state': 'idle'}


def _canonical(root: Path) -> Path:
    if root.resolve() != ROOT.resolve():
        raise ValueError('Program controls require the canonical Original folder.')
    return ROOT


def _hash(path: Path) -> str | None:
    if not path.is_file():
        return None
    digest = hashlib.sha256()
    with path.open('rb') as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b''):
            digest.update(block)
    return digest.hexdigest().upper()


def _file(root: Path, relative: str) -> dict:
    path = root / relative
    if not path.is_file():
        return {'path': relative, 'present': False, 'sha256': None}
    stat = path.stat()
    return {'path': relative, 'present': True, 'sha256': _hash(path), 'bytes': stat.st_size,
            'modified_utc': datetime.fromtimestamp(stat.st_mtime, timezone.utc).isoformat()}


def snapshot(root: Path = ROOT) -> dict:
    root = _canonical(root)
    manifest_path = root / MANIFEST
    try:
        manifest = json.loads(manifest_path.read_text(encoding='utf-8-sig'))
        entries = {item['name']: item for item in manifest.get('binaries', [])}
        manifest_error = None
    except (OSError, ValueError, KeyError, TypeError) as exc:
        manifest, entries, manifest_error = {}, {}, str(exc)
    programs = []
    for name, project, run, installed in PROGRAMS:
        build_info, installed_info = _file(root, run), _file(root, installed)
        entry = entries.get(name, {})
        expected = entry.get('sha256', '').upper()
        recorded_paths = entry.get('runPath', '').replace('\\', '/') == run and entry.get('path', '').replace('\\', '/') == installed
        manifest_match = bool(expected and recorded_paths and build_info['sha256'] == expected)
        installed_match = bool(manifest_match and installed_info['sha256'] == expected)
        programs.append({'name': name, 'project': project, 'project_present': (root / project).is_file(),
                         'build': build_info, 'installed': installed_info,
                         'manifest_match': manifest_match, 'installed_match': installed_match,
                         'parity': 'Installed matches build' if installed_match else
                                   'Build differs from manifest' if build_info['present'] and not manifest_match else
                                   'Installed differs from build' if manifest_match and installed_info['present'] else
                                   'Missing build or installed file'})
    with _lock:
        job = dict(_job)
    return {'root': str(root), 'profile': 'Original', 'read_only_snapshot': True,
            'script': SCRIPT, 'manifest': MANIFEST, 'built_utc': manifest.get('builtUtc'),
            'source_fingerprint_recorded': manifest.get('sourceFingerprint'),
            'manifest_error': manifest_error, 'programs': programs, 'job': job,
            'note': 'Hash parity checks files against the recorded build. It does not prove current source matches that build or that gameplay passes.'}


def preview(root: Path = ROOT) -> dict:
    root = _canonical(root)
    script = root / SCRIPT
    if not script.is_file():
        raise ValueError('Canonical Original build script is missing.')
    with _lock:
        if _job['state'] == 'running':
            raise ValueError('An Original build is already running.')
        _pending.clear()
        token = secrets.token_urlsafe(24)
        _pending[token] = time.monotonic() + 60
    return {'action': 'build', 'token': token, 'expires_seconds': 60, 'script': SCRIPT,
            'effect': 'Rebuild the eight game programs and two voice tools into Original Run, then refresh the manifest. Installed Client and Server binaries stay in place.',
            'preflight': 'Original script verifies the canonical folder and project profiles before building. Build results are inspected separately before any coordinated install.'}


def _build(root: Path, runner) -> None:
    try:
        result = runner(['powershell.exe', '-NoProfile', '-NonInteractive', '-File', str(root / SCRIPT), '-BuildOnly'], 3600)
        update = {'state': 'passed' if result.returncode == 0 else 'failed', 'exit_code': result.returncode,
                  'output': result.stdout[-5000:], 'error': result.stderr[-3000:]}
    except (OSError, subprocess.SubprocessError) as exc:
        update = {'state': 'failed', 'error': str(exc)}
    with _lock:
        _job.update(update)
        _job['finished_utc'] = datetime.now(timezone.utc).isoformat()


def _run(args: list[str], timeout: int) -> subprocess.CompletedProcess:
    # CMake's MSBuild dependency nodes must not outlive a completed build and
    # falsely block the offline resource/deployment gate.
    env = os.environ.copy()
    env['MSBUILDDISABLENODEREUSE'] = '1'
    return subprocess.run(args, capture_output=True, text=True, timeout=timeout,
                          check=False, creationflags=getattr(subprocess, 'CREATE_NO_WINDOW', 0), env=env)


def execute(token: str, root: Path = ROOT, runner=_run) -> dict:
    root = _canonical(root)
    with _lock:
        expiry = _pending.pop(token, None)
        if expiry is None or time.monotonic() > expiry:
            raise ValueError('Build preview expired or was already used.')
        if _job['state'] == 'running':
            raise ValueError('An Original build is already running.')
        if not (root / SCRIPT).is_file():
            raise ValueError('Canonical Original build script is missing.')
        _job.clear()
        _job.update({'state': 'running', 'started_utc': datetime.now(timezone.utc).isoformat()})
    thread = threading.Thread(target=_build, args=(root, runner), daemon=True)
    thread.start()
    return {'state': 'running', 'job': dict(_job)}
