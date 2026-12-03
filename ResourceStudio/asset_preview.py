"""Bounded, read-only previews for files already pinned in the Studio registry.

The caller must resolve a registry entry and pass its expected SHA-256. This
module never edits the original asset and returns only a small PNG thumbnail.
"""
from __future__ import annotations

import base64
import hashlib
import io
import wave
from pathlib import Path

from PIL import Image, ImageOps, UnidentifiedImageError
from o3d_header_preview import header_preview
from o3d_portrait import render_portrait

IMAGE_TYPES = {'.dds', '.tga', '.bmp', '.png', '.jpg', '.jpeg', '.gif'}
AUDIO_TYPES = {'.wav', '.mp3', '.ogg'}
MODEL_TYPES = {'.o3d'}
MAX_INPUT_BYTES = 16 * 1024 * 1024
MAX_PIXELS = 32_000_000
THUMBNAIL_SIZE = (384, 384)


def preview(path: Path, expected_sha256: str, yaw_degrees: float = -160.0) -> dict:
    """Return safe metadata and an optional PNG data URL for one pinned asset."""
    path = Path(path)
    kind = path.suffix.lower()
    if kind not in IMAGE_TYPES | AUDIO_TYPES | MODEL_TYPES:
        raise ValueError('This asset type has no specialized preview')
    size = path.stat().st_size
    if size > MAX_INPUT_BYTES:
        raise ValueError('Asset exceeds the 16 MiB preview limit')
    raw = path.read_bytes()
    digest = hashlib.sha256(raw).hexdigest()
    if digest.casefold() != expected_sha256.casefold():
        raise ValueError('Asset changed since the catalog scan')
    result = {'name': path.name, 'extension': kind, 'bytes': len(raw),
              'sha256': digest, 'read_only': True}
    if kind in MODEL_TYPES:
        result.update(header_preview(raw, path.name))
        if path.parent.name.casefold() == 'model':
            try:
                portrait = render_portrait(path, path.parent / 'Texture', yaw_degrees=yaw_degrees)
                result.update({'preview_width': 256, 'preview_height': 256,
                               'preview_data_url': 'data:image/png;base64,' +
                               base64.b64encode(portrait).decode('ascii'),
                               'preview_note': 'Rendered from this native O3D mesh and its referenced DDS textures.'})
            except (ValueError, OSError) as exc:
                result['preview_error'] = str(exc)
    elif kind in IMAGE_TYPES:
        try:
            with Image.open(io.BytesIO(raw)) as source:
                width, height = source.size
                if width <= 0 or height <= 0 or width * height > MAX_PIXELS:
                    raise ValueError('Image dimensions exceed the preview limit')
                source.load()
                frame = ImageOps.exif_transpose(source)
                frame.thumbnail(THUMBNAIL_SIZE, Image.Resampling.LANCZOS)
                frame = frame.convert('RGBA')
                buffer = io.BytesIO()
                frame.save(buffer, 'PNG', optimize=True)
                result.update({'kind': 'image', 'width': width, 'height': height,
                               'frames': getattr(source, 'n_frames', 1),
                               'preview_width': frame.width,
                               'preview_height': frame.height,
                               'preview_data_url': 'data:image/png;base64,' +
                               base64.b64encode(buffer.getvalue()).decode('ascii')})
        except (UnidentifiedImageError, OSError) as exc:
            result.update({'kind': 'image', 'preview_error': type(exc).__name__})
    else:
        result['kind'] = 'audio'
        if kind == '.wav':
            try:
                with wave.open(io.BytesIO(raw), 'rb') as sound:
                    rate = sound.getframerate()
                    result.update({'channels': sound.getnchannels(),
                                   'sample_rate': rate,
                                   'duration_seconds': round(sound.getnframes() / rate, 3)
                                   if rate else None})
            except (wave.Error, EOFError):
                result['preview_error'] = 'Unsupported WAV header'
        else:
            result['preview_note'] = 'Audio metadata only; playback is not enabled.'
    return result
