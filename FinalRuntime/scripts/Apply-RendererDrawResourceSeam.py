"""Byte-preserving forwarding edits in legacy-encoded 2DRender.cpp."""
from pathlib import Path

path = Path(__file__).resolve().parents[1] / "Source/Program/_Common/2DRender.cpp"
lines = path.read_bytes().splitlines(keepends=True)
replacements = (
    (b'#include "2DRender.h"', b'#include "2DRender.h"\r\n#include "../_DirectX/RendererDrawResourceAdapter.h"', 1),
    (b'm_pd3dDevice->CreateVertexBuffer(', b'RendererDrawResourceAdapter::CreateVertexBuffer( m_pd3dDevice, ', 15),
    (b'pd3dDevice->CreateTexture(', b'RendererDrawResourceAdapter::CreateTexture( pd3dDevice, ', 1),
    (b'm_pd3dDevice->DrawPrimitive(', b'RendererDrawResourceAdapter::DrawPrimitive( m_pd3dDevice, ', 6),
)
for old, new, expected in replacements:
    if any(new in line for line in lines) and not any(
        old in line and not line.lstrip().startswith(b"//") for line in lines
    ):
        continue
    indexes = [i for i, line in enumerate(lines)
               if old in line and not line.lstrip().startswith(b"//")]
    if len(indexes) != expected:
        raise SystemExit(f"expected {expected} active occurrence(s) of {old!r}; found {len(indexes)}")
    for i in indexes:
        lines[i] = lines[i].replace(old, new, 1)
path.write_bytes(b"".join(lines))
print("2D draw/resource forwarding seam applied")
