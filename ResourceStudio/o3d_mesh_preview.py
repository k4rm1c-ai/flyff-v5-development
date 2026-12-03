"""Read bounded native O3D bind-pose geometry for Studio inspection.

The layout follows the Original CObject3D::LoadObject/LoadGMObject loader.
Only the no-embedded-motion, no-collision variant is supported here. This is
read-only and is not a replacement for the game renderer.
"""
from __future__ import annotations

import struct
from pathlib import Path

from o3d_header_preview import MAX_O3D_BYTES, header_preview

MAX_VERTICES = 300_000
MAX_INDEXES = 900_000


class Reader:
    def __init__(self, raw: bytes):
        self.raw = raw
        self.at = 0

    def take(self, size: int) -> bytes:
        if size < 0 or self.at + size > len(self.raw):
            raise ValueError('Truncated O3D geometry')
        value = self.raw[self.at:self.at + size]
        self.at += size
        return value

    def unpack(self, fmt: str):
        return struct.unpack(fmt, self.take(struct.calcsize(fmt)))

    def skip(self, size: int):
        self.take(size)


def parse_bind_pose(raw: bytes, filename: str) -> dict:
    meta = header_preview(raw, filename)
    if len(raw) > MAX_O3D_BYTES or meta['collision_mesh'] or meta['animation_frames']:
        raise ValueError('O3D variant needs animated or collision model renderer')
    r = Reader(raw)
    name_length = r.unpack('<B')[0]
    r.skip(name_length + 8 + 24 + 8 + 16 + 24 + 4)
    frames, events = r.unpack('<ii')
    r.skip(events * 12)
    collision, lod, bones = r.unpack('<iii')
    if collision or frames or lod not in (0, 1) or not 0 <= bones <= 256:
        raise ValueError('Unsupported O3D header variant')
    r.skip(bones * 128)  # base and inverse D3DXMATRIX arrays
    if bones:
        r.skip(4)  # m_bSendVS
    pool = r.unpack('<i')[0]
    if not 0 <= pool <= 4096:
        raise ValueError('Invalid O3D object count')
    groups = 3 if lod else 1
    parsed = []
    object_total = 0
    group_counts = []
    for group in range(groups):
        count = r.unpack('<i')[0]
        group_counts.append(count)
        object_total += count
        if count < 0 or object_total > pool:
            raise ValueError('Invalid O3D group count')
        for _ in range(count):
            kind, use_bones = r.unpack('<ii')
            kind &= 0xffff
            if kind not in (0, 1) or not 0 <= use_bones <= 28:
                raise ValueError('Unsupported O3D geometry kind')
            bone_ids = r.unpack('<' + 'i' * use_bones) if use_bones else ()
            object_id, parent = r.unpack('<ii')
            if parent != -1:
                r.skip(4)
            local_matrix = r.unpack('<16f')
            r.skip(24 + 12 + 28)  # geometry bounds, flags, reserved
            vertex_count, vb_count, face_count, ib_count = r.unpack('<4i')
            if not (0 <= vertex_count <= MAX_VERTICES and
                    0 <= vb_count <= MAX_VERTICES and
                    0 <= ib_count <= MAX_INDEXES and 0 <= face_count <= MAX_INDEXES // 3):
                raise ValueError('O3D geometry exceeds preview limits')
            positions = [r.unpack('<3f') for _ in range(vertex_count)]
            vertex_fmt = '<3f2fI3f2f' if kind == 1 else '<3f3f2f'
            vertices = [r.unpack(vertex_fmt) for _ in range(vb_count)]
            indices = r.unpack('<' + 'H' * ib_count) if ib_count else ()
            original_ids = r.unpack('<' + 'H' * vb_count) if vb_count else ()
            if any(i >= vb_count for i in indices) or any(i >= vertex_count for i in original_ids):
                raise ValueError('O3D vertex index out of bounds')
            physique = r.unpack('<i')[0]
            if physique:
                r.skip(vertex_count * 4)
            has_material = r.unpack('<i')[0]
            materials = []
            if has_material:
                material_count = r.unpack('<i')[0] or 1
                if not 0 <= material_count <= 16:
                    raise ValueError('Invalid O3D material count')
                for _ in range(material_count):
                    r.skip(68)  # D3DMATERIAL9
                    name_size = r.unpack('<i')[0]
                    if not 0 <= name_size <= 256:
                        raise ValueError('Invalid O3D texture name length')
                    materials.append(r.take(name_size).rstrip(b'\x00').decode('latin-1'))
            block_count = r.unpack('<i')[0]
            if not 0 <= block_count < 32:
                raise ValueError('Invalid O3D material block count')
            blocks = []
            for _ in range(block_count):
                block = r.unpack('<6i28i')
                start, triangles, texture_id = block[:3]
                if start < 0 or triangles < 0 or start + triangles * 3 > ib_count:
                    raise ValueError('Invalid O3D triangle block')
                blocks.append({'start': start, 'triangles': triangles, 'texture_id': texture_id})
            parsed.append({'group': group, 'kind': kind, 'id': object_id, 'parent': parent,
                           'bone_ids': bone_ids, 'local_matrix': local_matrix,
                           'positions': positions, 'vertices': vertices, 'indices': indices,
                           'original_ids': original_ids, 'materials': materials,
                           'blocks': blocks})
            if kind == 0 and frames:
                raise ValueError('Animated object needs renderer')
    if object_total != pool or r.at != len(raw):
        raise ValueError(f'O3D geometry has unparsed bytes or object mismatch: '
                         f'{object_total}/{pool} objects, groups {group_counts}, '
                         f'offset {r.at}/{len(raw)}')
    return {**meta, 'bones': bones, 'lod_groups': groups, 'group_counts': group_counts, 'objects': parsed,
            'parsed_bytes': r.at, 'total_bytes': len(raw)}
