"""Software portrait of an Original FlyFF O3D mesh using its native textures.

This intentionally supports the static bind-pose pet meshes verified by the
Original loader. It is a bounded preview, not a game renderer or item editor.
"""
from __future__ import annotations

import io
import math
from pathlib import Path

import numpy as np
from PIL import Image

from o3d_mesh_preview import parse_bind_pose


def render_portrait(model_path: Path, texture_dir: Path, size: int = 256,
                    yaw_degrees: float = 20.0) -> bytes:
    if not 32 <= size <= 512 or not -180 <= yaw_degrees <= 180:
        raise ValueError('Portrait size or angle outside preview limit')
    model_path, texture_dir = Path(model_path), Path(texture_dir)
    model = parse_bind_pose(model_path.read_bytes(), model_path.name)
    objects = [obj for obj in model['objects'] if obj['group'] == 0]
    if not objects:
        raise ValueError('O3D has no near-LOD geometry')
    all_vertices = np.concatenate([np.asarray([v[:3] for v in obj['vertices']], dtype=np.float64)
                                   for obj in objects if obj['vertices']])
    if not np.isfinite(all_vertices).all():
        raise ValueError('Invalid O3D vertex coordinates')
    angle = math.radians(yaw_degrees)
    cosine, sine = math.cos(angle), math.sin(angle)
    rotation = np.array([[cosine, 0, -sine], [0, 1, 0], [sine, 0, cosine]])
    rotated = all_vertices @ rotation.T
    min_x, min_y = rotated[:, :2].min(axis=0)
    max_x, max_y = rotated[:, :2].max(axis=0)
    extent = max(max_x - min_x, max_y - min_y)
    if extent <= 0:
        raise ValueError('O3D projection has zero size')
    scale = (size * 0.82) / extent
    center_x, center_y = (min_x + max_x) / 2, (min_y + max_y) / 2
    color = np.zeros((size, size, 4), dtype=np.uint8)
    depth = np.full((size, size), -np.inf, dtype=np.float64)
    textures: dict[str, np.ndarray] = {}

    def load_texture(name: str) -> np.ndarray:
        key = name.casefold()
        if key in textures:
            return textures[key]
        if not name or Path(name).name != name:
            raise ValueError('Invalid O3D texture reference')
        candidates = [p for p in texture_dir.iterdir() if p.name.casefold() == key]
        if len(candidates) != 1:
            raise ValueError(f'O3D texture missing or ambiguous: {name}')
        with Image.open(candidates[0]) as image:
            if image.width * image.height > 4_000_000:
                raise ValueError('O3D texture exceeds preview limit')
            textures[key] = np.asarray(image.convert('RGBA')).copy()
        return textures[key]

    for obj in objects:
        verts = np.asarray([v[:3] for v in obj['vertices']], dtype=np.float64)
        uv = np.asarray([v[-2:] for v in obj['vertices']], dtype=np.float64)
        if not len(verts):
            continue
        xyz = verts @ rotation.T
        screen = np.column_stack((size / 2 + (xyz[:, 0] - center_x) * scale,
                                  size / 2 - (xyz[:, 1] - center_y) * scale,
                                  xyz[:, 2]))
        indices = obj['indices']
        for block in obj['blocks']:
            texture_id = block['texture_id']
            if texture_id < 0 or texture_id >= len(obj['materials']):
                raise ValueError('O3D material block lacks a texture')
            texture = load_texture(obj['materials'][texture_id])
            th, tw = texture.shape[:2]
            begin, end = block['start'], block['start'] + block['triangles'] * 3
            for offset in range(begin, end, 3):
                ids = indices[offset:offset + 3]
                p = screen[list(ids)]
                x0 = max(0, int(math.floor(p[:, 0].min())))
                x1 = min(size - 1, int(math.ceil(p[:, 0].max())))
                y0 = max(0, int(math.floor(p[:, 1].min())))
                y1 = min(size - 1, int(math.ceil(p[:, 1].max())))
                if x0 > x1 or y0 > y1:
                    continue
                x, y = np.meshgrid(np.arange(x0, x1 + 1) + 0.5,
                                   np.arange(y0, y1 + 1) + 0.5)
                denom = ((p[1, 1] - p[2, 1]) * (p[0, 0] - p[2, 0]) +
                         (p[2, 0] - p[1, 0]) * (p[0, 1] - p[2, 1]))
                if abs(denom) < 1e-10:
                    continue
                a = ((p[1, 1] - p[2, 1]) * (x - p[2, 0]) +
                     (p[2, 0] - p[1, 0]) * (y - p[2, 1])) / denom
                b = ((p[2, 1] - p[0, 1]) * (x - p[2, 0]) +
                     (p[0, 0] - p[2, 0]) * (y - p[2, 1])) / denom
                c = 1 - a - b
                z = a * p[0, 2] + b * p[1, 2] + c * p[2, 2]
                region_z = depth[y0:y1 + 1, x0:x1 + 1]
                visible = (a >= -1e-6) & (b >= -1e-6) & (c >= -1e-6) & (z > region_z)
                if not visible.any():
                    continue
                tex_uv = uv[list(ids)]
                u = a * tex_uv[0, 0] + b * tex_uv[1, 0] + c * tex_uv[2, 0]
                v = a * tex_uv[0, 1] + b * tex_uv[1, 1] + c * tex_uv[2, 1]
                tx = np.mod(np.floor(u * tw).astype(np.int64), tw)
                ty = np.mod(np.floor(v * th).astype(np.int64), th)
                sampled = texture[ty, tx]
                visible &= sampled[:, :, 3] > 0
                color[y0:y1 + 1, x0:x1 + 1][visible] = sampled[visible]
                region_z[visible] = z[visible]
    if not np.any(color[:, :, 3]):
        raise ValueError('O3D portrait produced no visible pixels')
    output = io.BytesIO()
    Image.fromarray(color, 'RGBA').save(output, format='PNG')
    return output.getvalue()
