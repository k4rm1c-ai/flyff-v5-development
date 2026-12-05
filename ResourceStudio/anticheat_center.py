"""AntiCheat console backend: reads WorldServer anti-cheat events and edits AntiCheat.ini.

The WorldServer (GameSource/Program/WorldServer/AntiCheat.cpp) writes one JSON
object per line to Server/Resource/AntiCheat.jsonl and re-reads
Server/Resource/AntiCheat.ini within about 10 seconds of a change, so saving
settings here takes effect without restarting any server.
"""
from __future__ import annotations

import json
import os
import tempfile
from collections import Counter, deque
from datetime import datetime, timedelta
from pathlib import Path

INI_NAME = 'AntiCheat.ini'
LOG_NAME = 'AntiCheat.jsonl'
MAX_EVENTS = 5000          # newest log lines read per refresh
FEED_EVENTS = 300          # newest events sent to the page

MODES = [
    {'value': 0, 'key': 'off', 'label': 'Off', 'help': 'No checks run.'},
    {'value': 1, 'key': 'watch', 'label': 'Watch', 'help': 'Log suspicious activity only. Nobody is blocked. Use this while tuning.'},
    {'value': 2, 'key': 'block', 'label': 'Block', 'help': 'Log and cancel the illegal action: snap the player back, drop the attack or packet.'},
    {'value': 3, 'key': 'kick', 'label': 'Block + Kick', 'help': 'Block, and disconnect players whose suspicion score reaches the kick score.'},
]

CHECKS = {
    'SpeedHack': 'Moving faster than the character can move.',
    'Teleport': 'Jumping far from where the server has the character.',
    'PacketFlood': 'Sending far more packets than a real client.',
    'AttackSpeed': 'Attacking more often than any weapon allows.',
    'AttackRange': 'Hitting a target that is too far away.',
}

# key, type, default, minimum, maximum, group, label, help, unit
SETTINGS = [
    ('SpeedTolerance', float, 1.5, 1.0, 5.0, 'Movement', 'Speed tolerance', 'Multiplier on the character\'s real speed before it counts as a speed hack.', '×'),
    ('MinSpeedPerSec', float, 4.0, 0.0, 100.0, 'Movement', 'Minimum allowed speed', 'Floor so slowed or stunned characters are never flagged.', 'units/s'),
    ('FlySpeedCapPerSec', float, 80.0, 1.0, 500.0, 'Movement', 'Flying speed cap', 'Highest speed allowed while flying on a broom or board.', 'units/s'),
    ('BurstSeconds', float, 2.0, 0.0, 30.0, 'Movement', 'Lag allowance', 'How many seconds of movement may arrive at once after lag.', 's'),
    ('BurstDistance', float, 6.0, 0.0, 200.0, 'Movement', 'Extra distance', 'Flat extra distance allowed on top of the lag allowance.', 'units'),
    ('TeleportDistance', float, 60.0, 5.0, 2000.0, 'Movement', 'Teleport distance', 'A single jump this far from the server position counts as a teleport.', 'units'),
    ('VerticalSlack', float, 30.0, 0.0, 500.0, 'Movement', 'Vertical slack', 'Extra height change allowed for falling and slopes.', 'units'),
    ('ServerMoveGraceMs', int, 2000, 0, 10000, 'Movement', 'Server move grace', 'After a summon, teleport or other server move, positions far from the new spot are treated as stale (never scored) for this long.', 'ms'),
    ('Heartbeat', int, 0, 0, 1, 'Heartbeat & integrity', 'Heartbeat on', '1 = send challenges and check client integrity reports. Turn on only after the server AND every client are updated.', '0/1'),
    ('HeartbeatIntervalSec', int, 30, 5, 600, 'Heartbeat & integrity', 'Heartbeat interval', 'Seconds between integrity challenges sent to each client.', 's'),
    ('HeartbeatTimeoutSec', int, 20, 5, 300, 'Heartbeat & integrity', 'Heartbeat timeout', 'A client that has not answered a challenge after this long is reported.', 's'),
    ('MaxClockRatio', float, 1.10, 1.01, 3.0, 'Heartbeat & integrity', 'Clock speed limit', 'A client clock running faster than this multiple of server time (speed hack tools) is reported.', '×'),
    ('MaxForeignModules', int, 0, 0, 50, 'Heartbeat & integrity', 'Foreign modules allowed', 'DLLs from outside the game and Windows folders that a client may load before it is reported (overlays, recording tools).', ''),
    ('WindowMs', int, 1000, 100, 60000, 'Packets & attacks', 'Counting window', 'Length of the window the packet limits below are counted in.', 'ms'),
    ('MaxPacketsPerWindow', int, 200, 10, 100000, 'Packets & attacks', 'Packets per window', 'All packet types together.', 'packets'),
    ('MaxMovePacketsPerWindow', int, 60, 5, 10000, 'Packets & attacks', 'Movement packets per window', 'Position updates only.', 'packets'),
    ('MaxAttacksPerWindow', int, 15, 1, 1000, 'Packets & attacks', 'Attacks per window', 'Melee, magic and ranged attack requests.', 'attacks'),
    ('MeleeRange', float, 12.0, 1.0, 200.0, 'Packets & attacks', 'Melee range', 'Furthest melee hit, plus the target\'s body size.', 'units'),
    ('RangedRange', float, 45.0, 1.0, 500.0, 'Packets & attacks', 'Magic and bow range', 'Furthest ranged hit, plus the target\'s body size.', 'units'),
    ('ScoreSpeed', int, 8, 0, 1000, 'Scoring', 'Speed hack', 'Points added per speed violation (at most once a second).', 'pts'),
    ('ScoreTeleport', int, 25, 0, 1000, 'Scoring', 'Teleport', 'Points added per teleport.', 'pts'),
    ('ScorePacketFlood', int, 10, 0, 1000, 'Scoring', 'Packet flood', 'Points added per flooded window.', 'pts'),
    ('ScoreAttackSpeed', int, 10, 0, 1000, 'Scoring', 'Attack speed', 'Points added per window over the attack limit.', 'pts'),
    ('ScoreAttackRange', int, 10, 0, 1000, 'Scoring', 'Attack range', 'Points added per out-of-range attack.', 'pts'),
    ('ScoreHeartbeat', int, 10, 0, 1000, 'Scoring', 'Heartbeat', 'Points per missing, forged or replayed heartbeat answer.', 'pts'),
    ('ScoreIntegrity', int, 15, 0, 1000, 'Scoring', 'Integrity', 'Points per integrity finding (unknown exe or data, clock drift, debugger, foreign modules).', 'pts'),
    ('KickScore', int, 100, 1, 100000, 'Scoring', 'Kick score', 'In Block + Kick mode, players are disconnected at this score.', 'pts'),
    ('DecayPerSec', float, 1.0, 0.0, 100.0, 'Scoring', 'Forgiveness rate', 'Points removed from every score each second.', 'pts/s'),
    ('RememberScoreSec', int, 600, 0, 86400, 'Scoring', 'Remember score after logout', 'A player who reconnects within this time keeps their suspicion score (minus decay).', 's'),
]
SPEC = {row[0]: row for row in SETTINGS}
# Text settings edited in the file itself (not in the console); kept as they are on save.
PRESERVED_KEYS = ('AllowedExeHashes', 'AllowedDataHashes')


def _resource(root: Path) -> Path:
    path = Path(root) / 'Server' / 'Resource'
    if not path.is_dir():
        raise ValueError(f'Server/Resource folder not found under {root}')
    return path


def read_ini(path: Path) -> dict:
    """Parse [AntiCheat] key=value pairs case-insensitively, like GetPrivateProfile*."""
    values: dict[str, str] = {}
    if not path.is_file():
        return values
    section = ''
    for raw in path.read_text(encoding='utf-8', errors='replace').splitlines():
        line = raw.split(';', 1)[0].strip()
        if line.startswith('[') and line.endswith(']'):
            section = line[1:-1].strip().lower()
        elif '=' in line and section == 'anticheat':
            key, value = line.split('=', 1)
            values[key.strip().lower()] = value.strip()
    return values


def _coerce(key: str, raw) -> int | float:
    _, kind, default, low, high = SPEC[key][:5]
    try:
        value = kind(float(raw)) if kind is int else float(raw)
    except (TypeError, ValueError):
        return default
    if value != value:
        return default
    return min(max(value, low), high)


def config(root: Path) -> dict:
    raw = read_ini(_resource(root) / INI_NAME)
    mode = raw.get('mode', '1')
    mode = int(mode) if mode.strip().isdigit() and 0 <= int(mode) <= 3 else 1
    return {'mode': mode, 'values': {key: _coerce(key, raw.get(key.lower(), SPEC[key][2])) for key in SPEC},
            'exists': (_resource(root) / INI_NAME).is_file()}


def render_ini(mode: int, values: dict, preserved: dict | None = None) -> str:
    lines = ['; WorldServer anti-cheat settings. Edited by the Resource Studio AntiCheat console.',
             '; The WorldServer re-reads this file within 10 seconds of a change.',
             '; Mode: 0 = off, 1 = watch (log only), 2 = block, 3 = block + kick.',
             '[AntiCheat]', f'Mode={mode}']
    group = None
    for key, kind, _default, _low, _high, grp, label, _help, unit in SETTINGS:
        if grp != group:
            lines += ['', f'; {grp}']
            group = grp
        value = values[key]
        text = str(int(value)) if kind is int else f'{float(value):g}'
        lines.append(f'; {label} ({unit.replace("×", "x")})')
        lines.append(f'{key}={text}')
    lines += ['', '; Allow-lists (comma-separated SHA-256, lowercase hex). Empty = report only.',
              '; Copy the exe= and data= values from ClientInfo lines in AntiCheat.jsonl.']
    for key in PRESERVED_KEYS:
        lines.append(f'{key}={(preserved or {}).get(key, "")}')
    return '\r\n'.join(lines) + '\r\n'


def save_config(root: Path, data: dict) -> dict:
    if not isinstance(data, dict):
        raise ValueError('Settings must be an object.')
    mode = data.get('mode')
    if not isinstance(mode, int) or isinstance(mode, bool) or not 0 <= mode <= 3:
        raise ValueError('Mode must be 0, 1, 2 or 3.')
    incoming = data.get('values', {})
    if not isinstance(incoming, dict):
        raise ValueError('Values must be an object.')
    unknown = sorted(set(incoming) - set(SPEC))
    if unknown:
        raise ValueError('Unknown setting: ' + ', '.join(unknown))
    current = config(root)['values']
    raw = read_ini(_resource(root) / INI_NAME)
    preserved = {key: raw.get(key.lower(), '') for key in PRESERVED_KEYS}
    for key, value in incoming.items():
        if isinstance(value, bool) or not isinstance(value, (int, float)):
            raise ValueError(f'{key} must be a number.')
        low, high = SPEC[key][3], SPEC[key][4]
        if not low <= value <= high:
            raise ValueError(f'{SPEC[key][6]} must be between {low:g} and {high:g}.')
        current[key] = _coerce(key, value)
    target = _resource(root) / INI_NAME
    fd, tmp = tempfile.mkstemp(prefix='.AntiCheat.', suffix='.tmp', dir=target.parent)
    try:
        with os.fdopen(fd, 'w', encoding='utf-8', newline='') as handle:
            handle.write(render_ini(mode, current, preserved))
        os.replace(tmp, target)
    except BaseException:
        if os.path.exists(tmp):
            os.unlink(tmp)
        raise
    return config(root)


def read_events(path: Path, limit: int = MAX_EVENTS) -> list[dict]:
    if not path.is_file():
        return []
    events = deque(maxlen=limit)
    with path.open('r', encoding='utf-8', errors='replace') as handle:
        for line in handle:
            line = line.strip()
            if not line:
                continue
            try:
                row = json.loads(line)
            except json.JSONDecodeError:
                continue
            if isinstance(row, dict) and 'check' in row and 'playerId' in row:
                events.append(row)
    return list(events)


def _parse_time(text) -> datetime | None:
    try:
        return datetime.strptime(str(text), '%Y-%m-%dT%H:%M:%S')
    except ValueError:
        return None


def summarize(events: list[dict], now: datetime | None = None) -> dict:
    now = now or datetime.now()
    day_ago = now - timedelta(hours=24)
    players: dict[int, dict] = {}
    by_check = Counter()
    actions = Counter()
    hourly = [0] * 24
    recent = 0
    for row in events:
        when = _parse_time(row.get('time'))
        pid = row.get('playerId')
        player = players.setdefault(pid, {'playerId': pid, 'name': '', 'score': 0, 'peakScore': 0,
                                          'checks': Counter(), 'lastAction': '', 'lastSeen': '', 'lastDetail': '',
                                          'kicks': 0, 'events': 0})
        player['name'] = row.get('name') or player['name']
        player['score'] = int(row.get('score') or 0)
        player['peakScore'] = max(player['peakScore'], player['score'])
        player['checks'][row.get('check', '?')] += 1
        player['lastAction'] = row.get('action', '')
        player['lastSeen'] = row.get('time', '')
        player['lastDetail'] = row.get('detail', '')
        player['events'] += 1
        if row.get('action') == 'kicked':
            player['kicks'] += 1
        if when and when >= day_ago:
            recent += 1
            by_check[row.get('check', '?')] += 1
            actions[row.get('action', '?')] += 1
            hours_back = int((now - when).total_seconds() // 3600)
            if 0 <= hours_back < 24:
                hourly[23 - hours_back] += 1
    rows = []
    for player in players.values():
        player['checks'] = dict(player['checks'].most_common())
        rows.append(player)
    rows.sort(key=lambda p: (p['score'], p['peakScore'], p['lastSeen']), reverse=True)
    return {'players': rows, 'last24h': {'events': recent, 'byCheck': dict(by_check), 'actions': dict(actions),
                                         'hourly': hourly}}


def status(root: Path) -> dict:
    resource = _resource(root)
    log = resource / LOG_NAME
    events = read_events(log)
    summary = summarize(events)
    return {
        'config': config(root),
        'modes': MODES,
        'checks': CHECKS,
        'settings': [{'key': k, 'type': t.__name__, 'default': d, 'min': lo, 'max': hi, 'group': g,
                      'label': lab, 'help': h, 'unit': u} for k, t, d, lo, hi, g, lab, h, u in SETTINGS],
        'log': {'path': str(log), 'exists': log.is_file(), 'bytes': log.stat().st_size if log.is_file() else 0},
        'feed': list(reversed(events[-FEED_EVENTS:])),
        **summary,
    }
