"""Bounded read-only metadata for native FlyFF O3D meshes.

Field order follows CObject3D::LoadObject in Source/Program/_Common/object3d.cpp.
This does not render or claim to validate vertex, skin, or material payloads.
"""
from __future__ import annotations

import math
import struct
from pathlib import Path

MAX_O3D_BYTES = 16 * 1024 * 1024


def header_preview(raw: bytes, filename: str) -> dict:
    if not 96 <= len(raw) <= MAX_O3D_BYTES:
        raise ValueError('O3D size outside preview limit')
    name_length = raw[0]
    if not 1 <= name_length < 64 or 1 + name_length + 92 > len(raw):
        raise ValueError('Invalid O3D encoded name')
    try:
        embedded = bytes(byte ^ 0xcd for byte in raw[1:1 + name_length]).decode('ascii')
    except UnicodeDecodeError as exc:
        raise ValueError('Invalid O3D encoded name') from exc
    if embedded.casefold() != Path(filename).name.casefold():
        raise ValueError('O3D embedded name differs from filename')
    offset = 1 + name_length
    version, serial = struct.unpack_from('<iI', raw, offset)
    if version < 1 or version > 64:
        raise ValueError('Invalid O3D version')
    offset += 8 + 24 + 8 + 16  # force vectors, texture scroll, reserved
    bounds = struct.unpack_from('<6f', raw, offset)
    if not all(math.isfinite(value) for value in bounds):
        raise ValueError('Invalid O3D bounds')
    minimum, maximum = bounds[:3], bounds[3:]
    if any(lo > hi for lo, hi in zip(minimum, maximum)):
        raise ValueError('Inverted O3D bounds')
    offset += 24 + 4  # bounds and per-slerp
    frames, events = struct.unpack_from('<ii', raw, offset)
    if not 0 <= frames <= 1_000_000 or not 0 <= events <= 100_000:
        raise ValueError('Invalid O3D animation counts')
    offset += 8 + 12 * events
    if offset + 4 > len(raw):
        raise ValueError('Truncated O3D event data')
    collision_mesh = struct.unpack_from('<i', raw, offset)[0] != 0
    return {
        'kind': 'model', 'format': 'FlyFF O3D', 'embedded_name': embedded,
        'version': version, 'serial_id': serial,
        'bounds_min': [round(v, 4) for v in minimum],
        'bounds_max': [round(v, 4) for v in maximum],
        'animation_frames': frames, 'event_points': events,
        'collision_mesh': collision_mesh,
        'preview_note': 'Native model identified; a mesh and material renderer is required for a portrait.',
    }
