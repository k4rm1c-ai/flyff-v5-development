"""Byte-preserving D3D9 call-site transfer in legacy-encoded d3dapp.cpp."""
from pathlib import Path

path = Path(__file__).resolve().parents[1] / "Source/Program/_DirectX/d3dapp.cpp"
data = path.read_bytes()
changes = (
    (b'#include "D3DApp.h"', b'#include "D3DApp.h"\r\n#include "RendererDeviceLifecycle.h"'),
    (b'm_pD3D = Direct3DCreate9( D3D_SDK_VERSION );',
     b'm_pD3D = RendererDeviceLifecycle::CreateApi( Direct3DCreate9 );'),
    (b'm_pD3D->CreateDevice(', b'RendererDeviceLifecycle::CreateDevice( m_pD3D, '),
    (b'm_pd3dDevice->Reset( &m_d3dpp )',
     b'RendererDeviceLifecycle::ResetDevice( m_pd3dDevice, &m_d3dpp )'),
)
for old, new in changes:
    if new in data and old not in data:
        continue
    expected = 3 if old == b'm_pD3D->CreateDevice(' else 1
    count = data.count(old)
    if count != expected:
        raise SystemExit(f"expected {expected} occurrence(s) of {old!r}; found {count}")
    data = data.replace(old, new)
path.write_bytes(data)
print("Renderer lifecycle seam applied to d3dapp.cpp")
