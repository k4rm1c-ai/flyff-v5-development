// See Render2DBridge.h.
#include "Render2DBridge.h"
#include <algorithm>
#include <cctype>
#include <cstring>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

using namespace FlyffRender;

namespace Render2DBridge {
namespace {

struct Mirrored {
    TextureHandle handle;
    UINT width = 0, height = 0;
    D3DFORMAT format = D3DFMT_UNKNOWN;
    bool dirty = false;
};

std::unique_ptr<IRenderDevice> g_owned;
IRenderDevice* g_device = nullptr;
bool g_inFrame = false;
std::unordered_map<IDirect3DTexture9*, Mirrored> g_mirrors;   // holds one reference per key
std::vector<IDirect3DTexture9*> g_sweep;                        // round-robin eviction order
size_t g_sweepPos = 0;
std::vector<Vertex2D> g_scratch;
std::vector<uint8_t> g_convert;

// Direct3D 9 sections
int g_suspend = 0;
IDirect3DDevice9* g_pending = nullptr;        // a section ended; its output is not composited yet
IDirect3DSurface9* g_readback = nullptr;      // system-memory copy of the D3D9 back buffer
D3DSURFACE_DESC g_readbackDesc = {};
TextureHandle g_composeTex;
UINT g_composeW = 0, g_composeH = 0;
ComposeStats g_composeStats;

std::string Lower(std::string s)
{
    for (char& c : s) c = (char)std::tolower((unsigned char)c);
    return s;
}

bool ToFormat(D3DFORMAT f, TextureFormat* out, bool* forceAlpha)
{
    *forceAlpha = false;
    switch (f) {
    case D3DFMT_A8R8G8B8: *out = TextureFormat::BGRA8; return true;
    case D3DFMT_X8R8G8B8: *out = TextureFormat::BGRA8; *forceAlpha = true; return true;
    case D3DFMT_A1R5G5B5: *out = TextureFormat::B5G5R5A1; return true;
    case D3DFMT_X1R5G5B5: *out = TextureFormat::B5G5R5A1; *forceAlpha = true; return true;
    case D3DFMT_R5G6B5:   *out = TextureFormat::B5G6R5; return true;
    case D3DFMT_A4R4G4B4: *out = TextureFormat::B4G4R4A4; return true;
    case D3DFMT_DXT1:     *out = TextureFormat::BC1; return true;
    case D3DFMT_DXT2: case D3DFMT_DXT3: *out = TextureFormat::BC2; return true;
    case D3DFMT_DXT4: case D3DFMT_DXT5: *out = TextureFormat::BC3; return true;
    default: return false;
    }
}

UINT RowBytes(TextureFormat f, UINT w)
{
    switch (f) {
    case TextureFormat::BGRA8: return w * 4;
    case TextureFormat::BC1: return ((w + 3) / 4) * 8;
    case TextureFormat::BC2: case TextureFormat::BC3: return ((w + 3) / 4) * 16;
    default: return w * 2;
    }
}

bool IsBC(TextureFormat f) { return f == TextureFormat::BC1 || f == TextureFormat::BC2 || f == TextureFormat::BC3; }

// Reads level 0. Managed/system-memory textures lock directly; default-pool
// render targets are copied through a system-memory surface.
bool ReadLevel0(IDirect3DTexture9* tex, const D3DSURFACE_DESC& d, TextureFormat f, bool forceAlpha,
                std::vector<uint8_t>& out, UINT* pitch)
{
    const UINT rowBytes = RowBytes(f, d.Width);
    const UINT rows = IsBC(f) ? (d.Height + 3) / 4 : d.Height;
    out.resize((size_t)rowBytes * rows);
    *pitch = rowBytes;

    IDirect3DSurface9* sys = nullptr;
    D3DLOCKED_RECT lr = {};
    bool locked = SUCCEEDED(tex->LockRect(0, &lr, nullptr, D3DLOCK_READONLY));
    if (!locked && (d.Usage & D3DUSAGE_RENDERTARGET)) {
        IDirect3DDevice9* dev = nullptr;
        IDirect3DSurface9* level = nullptr;
        if (SUCCEEDED(tex->GetDevice(&dev)) && SUCCEEDED(tex->GetSurfaceLevel(0, &level)) &&
            SUCCEEDED(dev->CreateOffscreenPlainSurface(d.Width, d.Height, d.Format, D3DPOOL_SYSTEMMEM, &sys, nullptr)) &&
            SUCCEEDED(dev->GetRenderTargetData(level, sys)) && SUCCEEDED(sys->LockRect(&lr, nullptr, D3DLOCK_READONLY)))
            locked = true;
        if (level) level->Release();
        if (dev) dev->Release();
    }
    if (locked) {
        for (UINT r = 0; r < rows; ++r)
            std::memcpy(&out[(size_t)r * rowBytes], (const uint8_t*)lr.pBits + (size_t)r * lr.Pitch, rowBytes);
        if (sys) sys->UnlockRect(); else tex->UnlockRect(0);
    }
    if (sys) sys->Release();
    if (!locked) return false;
    if (forceAlpha) {
        if (f == TextureFormat::BGRA8) for (size_t i = 3; i < out.size(); i += 4) out[i] = 0xFF;
        else for (size_t i = 1; i < out.size(); i += 2) out[i] |= 0x80;   // X1R5G5B5 -> alpha bit set
    }
    return true;
}

void ReleaseMirror(IDirect3DTexture9* tex, Mirrored& m)
{
    if (g_device && m.handle.Valid()) g_device->DestroyTexture(m.handle);
    tex->Release();
}

void ClearMirrors()
{
    for (auto& kv : g_mirrors) {
        if (g_device && kv.second.handle.Valid()) g_device->DestroyTexture(kv.second.handle);
        kv.first->Release();
    }
    g_mirrors.clear();
    g_sweep.clear();
    g_sweepPos = 0;
}

Vertex2D ReadVertex(const uint8_t* p, DWORD fvf)
{
    Vertex2D v;
    std::memcpy(&v.x, p, 4);
    std::memcpy(&v.y, p + 4, 4);
    size_t off = 16;                                  // x, y, z, rhw
    v.color = 0xFFFFFFFFu;                            // D3D9 default diffuse when absent
    if (fvf & D3DFVF_DIFFUSE) { std::memcpy(&v.color, p + off, 4); off += 4; }
    if (fvf & D3DFVF_SPECULAR) off += 4;
    v.u = v.v = 0;
    if ((fvf & D3DFVF_TEXCOUNT_MASK) >> D3DFVF_TEXCOUNT_SHIFT) { std::memcpy(&v.u, p + off, 4); std::memcpy(&v.v, p + off + 4, 4); }
    return v;
}

void ReleaseCompose()
{
    if (g_readback) { g_readback->Release(); g_readback = nullptr; }
    if (g_composeTex.Valid() && g_device) g_device->DestroyTexture(g_composeTex);
    g_composeTex = TextureHandle(); g_composeW = g_composeH = 0;
    g_pending = nullptr; g_suspend = 0;
}

// Copies the D3D9 back buffer into a D3D12 texture and draws it full-screen.
void ComposePending()
{
    IDirect3DDevice9* dev = g_pending;
    g_pending = nullptr;
    if (!dev || !g_device || !g_inFrame) return;
    LARGE_INTEGER t0, t1, f; QueryPerformanceCounter(&t0);
    IDirect3DSurface9* bb = nullptr;
    if (FAILED(dev->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &bb)) || !bb) return;
    D3DSURFACE_DESC d; bb->GetDesc(&d);
    TextureFormat fmt; bool forceAlpha = false;
    if (d.MultiSampleType != D3DMULTISAMPLE_NONE || !ToFormat(d.Format, &fmt, &forceAlpha) || IsBC(fmt)) { bb->Release(); return; }
    if (!g_readback || g_readbackDesc.Width != d.Width || g_readbackDesc.Height != d.Height || g_readbackDesc.Format != d.Format) {
        if (g_readback) { g_readback->Release(); g_readback = nullptr; }
        if (FAILED(dev->CreateOffscreenPlainSurface(d.Width, d.Height, d.Format, D3DPOOL_SYSTEMMEM, &g_readback, nullptr))) { bb->Release(); return; }
        g_readbackDesc = d;
    }
    const HRESULT hr = dev->GetRenderTargetData(bb, g_readback);
    bb->Release();
    D3DLOCKED_RECT lr;
    if (FAILED(hr) || FAILED(g_readback->LockRect(&lr, nullptr, D3DLOCK_READONLY))) return;
    if (!g_composeTex.Valid() || g_composeW != d.Width || g_composeH != d.Height) {
        if (g_composeTex.Valid()) g_device->DestroyTexture(g_composeTex);
        g_composeTex = g_device->CreateTextureData(d.Width, d.Height, fmt, lr.pBits, (uint32_t)lr.Pitch);
        g_composeW = d.Width; g_composeH = d.Height;
    } else {
        g_device->UpdateTextureData(g_composeTex, 0, 0, d.Width, d.Height, lr.pBits, (uint32_t)lr.Pitch);
    }
    g_readback->UnlockRect();
    if (!g_composeTex.Valid()) return;

    // Full screen, opaque: the D3D9 image already contains everything below this point.
    g_device->ResetClipRect();
    const float w = (float)g_device->Width() - 0.5f, h = (float)g_device->Height() - 0.5f;
    Vertex2D v[4] = { { -0.5f, -0.5f, 0xFFFFFFFF, 0, 0 }, { w, -0.5f, 0xFFFFFFFF, 1, 0 },
                      { -0.5f, h, 0xFFFFFFFF, 0, 1 }, { w, h, 0xFFFFFFFF, 1, 1 } };
    Material2D m;
    m.blend = BlendMode::Opaque; m.filter = Filter::Point; m.address = Address::Clamp;
    m.colorOp = TexOp::SelectArg1; m.colorArg1 = TexArg::Texture;
    m.alphaOp = TexOp::SelectArg2; m.alphaArg2 = TexArg::Diffuse;
    g_device->DrawQuads(g_composeTex, m, v, 1);
    D3DVIEWPORT9 vp;   // 2D clipping continues from the D3D9 viewport the section left behind
    if (SUCCEEDED(dev->GetViewport(&vp))) g_device->SetClipRect((int)vp.X, (int)vp.Y, (int)vp.Width, (int)vp.Height);

    QueryPerformanceCounter(&t1); QueryPerformanceFrequency(&f);
    g_composeStats.lastMs = 1000.0 * (double)(t1.QuadPart - t0.QuadPart) / (double)f.QuadPart;
    g_composeStats.totalMs += g_composeStats.lastMs; ++g_composeStats.frames;
}

} // namespace

bool RequestedD3D12(const char* commandLine, const char* iniPath)
{
    if (commandLine) {
        const std::string c = Lower(commandLine);
        if (c.find("-renderer=d3d12") != std::string::npos || c.find("/renderer=d3d12") != std::string::npos) return true;
        if (c.find("-renderer=d3d9") != std::string::npos) return false;
    }
    if (!iniPath) return false;
    FILE* f = nullptr;
    if (fopen_s(&f, iniPath, "rb") || !f) return false;
    char line[512];
    bool found = false;
    while (!found && fgets(line, sizeof(line), f)) {
        std::string s = Lower(line);
        s.erase(std::remove_if(s.begin(), s.end(), [](char ch) { return ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n'; }), s.end());
        if (s.rfind("renderer=d3d12", 0) == 0) found = true;
    }
    fclose(f);
    return found;
}

bool Start(HWND window, UINT width, UINT height, const char** error)
{
    Stop();
    CreateOptions o;
    o.window = window; o.width = width; o.height = height;
    o.syncInterval = 1;
    g_owned = CreateDevice(Backend::D3D12, o, error);
    g_device = g_owned.get();
    return g_device != nullptr;
}

void Stop()
{
    ReleaseCompose();
    ClearMirrors();
    g_inFrame = false;
    g_device = nullptr;
    g_owned.reset();
}

void Attach(IRenderDevice* device)
{
    ClearMirrors();
    ReleaseCompose();
    g_owned.reset();
    g_device = device;
    g_inFrame = false;
}

bool Active() { return g_device != nullptr && g_suspend == 0; }
IRenderDevice* Device() { return g_device; }

HWND CreateHiddenWindow(HINSTANCE instance)
{
    static bool registered = false;
    if (!registered) {
        WNDCLASSW wc = {};
        wc.lpfnWndProc = DefWindowProcW;
        wc.hInstance = instance;
        wc.lpszClassName = L"FlyffD3D9Hidden";
        RegisterClassW(&wc);
        registered = true;
    }
    return CreateWindowW(L"FlyffD3D9Hidden", L"", WS_POPUP, 0, 0, 1, 1, nullptr, nullptr, instance, nullptr);
}

bool BeginFrame(DWORD clearColor)
{
    if (!g_device || g_inFrame) return false;
    g_inFrame = g_device->BeginFrame(clearColor);
    return g_inFrame;
}

void EndFrame(DWORD* capture)
{
    if (!g_device || !g_inFrame) return;
    if (g_pending) ComposePending();
    g_suspend = 0;
    g_inFrame = false;
    g_device->EndFrame((uint32_t*)capture, true);
    ReleaseUnused();
}

void Resize(UINT width, UINT height) { if (g_device) g_device->Resize(width, height); }

bool NeedsRecovery() { return g_device && g_device->Status() == DeviceStatus::Lost; }

bool Recover()
{
    if (!g_device) return false;
    // Every handle dies with the old device; forget mirrors without destroying them.
    for (auto& kv : g_mirrors) kv.first->Release();
    g_mirrors.clear(); g_sweep.clear(); g_sweepPos = 0;
    g_composeTex = TextureHandle(); g_composeW = g_composeH = 0; g_pending = nullptr; g_suspend = 0;
    g_inFrame = false;
    return g_device->Recover();
}

TextureHandle Mirror(IDirect3DTexture9* tex)
{
    if (!g_device || !tex) return TextureHandle();
    auto it = g_mirrors.find(tex);
    if (it != g_mirrors.end() && !it->second.dirty) return it->second.handle;

    D3DSURFACE_DESC d = {};
    if (FAILED(tex->GetLevelDesc(0, &d))) return TextureHandle();
    TextureFormat f; bool forceAlpha = false;
    Mirrored m;
    m.width = d.Width; m.height = d.Height; m.format = d.Format;
    UINT pitch = 0;
    if (ToFormat(d.Format, &f, &forceAlpha) && (!IsBC(f) || ((d.Width | d.Height) & 3) == 0) &&
        ReadLevel0(tex, d, f, forceAlpha, g_convert, &pitch)) {
        if (it != g_mirrors.end() && it->second.handle.Valid() && it->second.width == d.Width &&
            it->second.height == d.Height && it->second.format == d.Format &&
            g_device->UpdateTextureData(it->second.handle, 0, 0, d.Width, d.Height, g_convert.data(), pitch)) {
            it->second.dirty = false;
            return it->second.handle;
        }
        m.handle = g_device->CreateTextureData(d.Width, d.Height, f, g_convert.data(), pitch);
    }
    if (it != g_mirrors.end()) {
        if (it->second.handle.Valid()) g_device->DestroyTexture(it->second.handle);
        it->second = m;           // keeps the existing reference
    } else {
        tex->AddRef();
        g_mirrors.emplace(tex, m);
        g_sweep.push_back(tex);
    }
    return m.handle;   // invalid if the format is unsupported: the draw is skipped
}

void Invalidate(IDirect3DTexture9* tex)
{
    auto it = g_mirrors.find(tex);
    if (it != g_mirrors.end()) it->second.dirty = true;
}

size_t MirroredCount() { return g_mirrors.size(); }

void ReleaseUnused(size_t maxChecks)
{
    // A key whose only remaining reference is ours (AddRef returns 2) has been
    // released by the game: drop the mirror and our reference.
    for (size_t n = 0; n < maxChecks && !g_sweep.empty(); ++n) {
        if (g_sweepPos >= g_sweep.size()) g_sweepPos = 0;
        IDirect3DTexture9* tex = g_sweep[g_sweepPos];
        auto it = g_mirrors.find(tex);
        if (it == g_mirrors.end()) { g_sweep[g_sweepPos] = g_sweep.back(); g_sweep.pop_back(); continue; }
        const ULONG refs = tex->AddRef();
        tex->Release();
        if (refs <= 2) {
            Mirrored m = it->second;
            g_mirrors.erase(it);
            ReleaseMirror(tex, m);
            g_sweep[g_sweepPos] = g_sweep.back();
            g_sweep.pop_back();
        } else {
            ++g_sweepPos;
        }
    }
}

void Draw(IDirect3DTexture9* tex, const Material2D& material, D3DPRIMITIVETYPE type, UINT prims,
          const void* vertices, UINT stride, DWORD fvf)
{
    if (!g_device || !g_inFrame || !vertices || !prims || !(fvf & D3DFVF_XYZRHW)) return;
    if (g_pending) ComposePending();
    TextureHandle h;
    if (tex) { h = Mirror(tex); if (!h.Valid()) return; }
    const uint8_t* p = (const uint8_t*)vertices;
    auto at = [&](UINT i) { return ReadVertex(p + (size_t)i * stride, fvf); };
    g_scratch.clear();
    switch (type) {
    case D3DPT_TRIANGLESTRIP:
        if (prims == 2) {   // the 2D renderer's quad: TL, TR, BL, BR
            for (UINT i = 0; i < 4; ++i) g_scratch.push_back(at(i));
            g_device->DrawQuads(h, material, g_scratch.data(), 1);
            return;
        }
        for (UINT i = 0; i < prims; ++i) { g_scratch.push_back(at(i)); g_scratch.push_back(at(i + 1)); g_scratch.push_back(at(i + 2)); }
        g_device->DrawTriangles(h, material, g_scratch.data(), prims);
        return;
    case D3DPT_TRIANGLEFAN:
        for (UINT i = 0; i < prims; ++i) { g_scratch.push_back(at(0)); g_scratch.push_back(at(i + 1)); g_scratch.push_back(at(i + 2)); }
        g_device->DrawTriangles(h, material, g_scratch.data(), prims);
        return;
    case D3DPT_TRIANGLELIST:
        for (UINT i = 0; i < prims * 3; ++i) g_scratch.push_back(at(i));
        g_device->DrawTriangles(h, material, g_scratch.data(), prims);
        return;
    case D3DPT_LINELIST:
        for (UINT i = 0; i < prims * 2; ++i) g_scratch.push_back(at(i));
        g_device->DrawLines(h, material, g_scratch.data(), prims);
        return;
    case D3DPT_LINESTRIP:
        for (UINT i = 0; i < prims; ++i) { g_scratch.push_back(at(i)); g_scratch.push_back(at(i + 1)); }
        g_device->DrawLines(h, material, g_scratch.data(), prims);
        return;
    default:
        return;   // point lists are not used by the 2D renderer
    }
}

void Clear(DWORD color)
{
    if (!g_device || !g_inFrame) return;
    if (g_pending) ComposePending();
    const float w = (float)g_device->Width(), h = (float)g_device->Height();
    Vertex2D v[4] = { { -0.5f, -0.5f, color, 0, 0 }, { w - 0.5f, -0.5f, color, 0, 0 },
                      { -0.5f, h - 0.5f, color, 0, 0 }, { w - 0.5f, h - 0.5f, color, 0, 0 } };
    g_device->DrawQuads(TextureHandle(), VertexColour(false), v, 1);   // clipped like D3D9 Clear (viewport)
}

void BeginD3D9Section() { if (g_device) ++g_suspend; }

void EndD3D9Section(IDirect3DDevice9* device)
{
    if (g_suspend > 0) --g_suspend;
    if (g_suspend == 0 && g_device && g_inFrame && device) g_pending = device;
}

ComposeStats GetComposeStats() { return g_composeStats; }

void SetClip(const D3DVIEWPORT9& vp)
{
    if (g_device && g_inFrame) g_device->SetClipRect((int)vp.X, (int)vp.Y, (int)vp.Width, (int)vp.Height);
}

void ResetClip()
{
    if (g_device && g_inFrame) g_device->ResetClipRect();
}

Material2D TextureTimesFactorAlpha(DWORD alpha255)
{
    Material2D m;
    m.blend = BlendMode::Alpha; m.filter = Filter::Linear; m.address = Address::Wrap;
    m.colorOp = TexOp::SelectArg1; m.colorArg1 = TexArg::Texture;
    m.alphaOp = TexOp::Modulate; m.alphaArg1 = TexArg::Texture; m.alphaArg2 = TexArg::Factor;
    m.textureFactor = (alpha255 & 0xFFu) << 24;
    return m;
}

Material2D TextureTimesDiffuse(bool linear)
{
    Material2D m;
    m.blend = BlendMode::Alpha; m.filter = linear ? Filter::Linear : Filter::Point;
    return m;
}

Material2D FontText(bool filtered)
{
    Material2D m = TextureTimesDiffuse(filtered);
    m.alphaRef = 8;
    return m;
}

Material2D VertexColour(bool blend)
{
    Material2D m;
    m.blend = blend ? BlendMode::Alpha : BlendMode::Opaque;
    m.colorOp = TexOp::SelectArg2; m.colorArg2 = TexArg::Diffuse;
    m.alphaOp = TexOp::SelectArg2; m.alphaArg2 = TexArg::Diffuse;
    return m;
}

} // namespace Render2DBridge
