// See Render2DBridge.h.
#include "Render2DBridge.h"
#include <algorithm>
#include <cstdlib>
#include <cctype>
#include <cstdio>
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
    D3DPOOL pool = D3DPOOL_MANAGED;         // D3DPOOL_DEFAULT mirrors are dropped before a D3D9 Reset
    bool dirty = false;
    float uScale = 1.0f, vScale = 1.0f;     // block-compressed textures padded to a multiple of 4
};

std::unique_ptr<IRenderDevice> g_owned;
IRenderDevice* g_device = nullptr;
bool g_inFrame = false;
std::unordered_map<IDirect3DTexture9*, Mirrored> g_mirrors;   // holds one reference per key
std::vector<IDirect3DTexture9*> g_sweep;                        // round-robin eviction order
size_t g_sweepPos = 0;
size_t g_newMirrors = 0;                                        // mirrors created since the last sweep
// Resize requests that arrive mid-frame or while the device is lost are kept
// and applied before the next frame (the backend ignores them in those states).
bool g_resizePending = false;
UINT g_wantW = 0, g_wantH = 0;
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

// Device-level interop (D3D9Interop.cpp)
bool g_offscreen = false;
bool g_panelOpen = false;
bool g_panelCoverage = true;
RECT g_panelRect = {};
IDirect3DDevice9* g_panelDev = nullptr;         // the real device (not the wrapper)
void (*g_panelEnd)(void*) = nullptr;
void* g_panelEndCtx = nullptr;
struct PanelSurface {
    UINT w = 0, h = 0; D3DFORMAT fmt = D3DFMT_UNKNOWN;
    IDirect3DSurface9* rt = nullptr;            // D3DPOOL_DEFAULT: released before Reset
    IDirect3DSurface9* sys = nullptr;
    TextureHandle tex;
    unsigned used = 0;                          // frame serial of its last (deferred) use
};
std::vector<PanelSurface> g_panelSurfaces;
InteropStats g_interop;
std::vector<std::string> g_unsupportedSeen;

// Screenshots
bool g_captureRequested = false;
std::string g_capturePath;
std::vector<uint32_t> g_captureBuf;            // 0xAARRGGBB, width*height
UINT g_captureW = 0, g_captureH = 0;
bool g_captureValid = false;

bool WriteBmp24(const std::string& path, const uint32_t* px, UINT w, UINT h)
{
    const UINT row = (w * 3 + 3) & ~3u;
    BITMAPFILEHEADER fh = {}; BITMAPINFOHEADER ih = {};
    fh.bfType = 0x4D42; fh.bfOffBits = sizeof(fh) + sizeof(ih); fh.bfSize = fh.bfOffBits + row * h;
    ih.biSize = sizeof(ih); ih.biWidth = (LONG)w; ih.biHeight = (LONG)h; ih.biPlanes = 1; ih.biBitCount = 24;
    ih.biCompression = BI_RGB; ih.biSizeImage = row * h;
    FILE* f = nullptr;
    if (fopen_s(&f, path.c_str(), "wb") || !f) return false;
    bool ok = fwrite(&fh, sizeof(fh), 1, f) == 1 && fwrite(&ih, sizeof(ih), 1, f) == 1;
    std::vector<uint8_t> line(row, 0);
    for (UINT y = 0; ok && y < h; ++y) {             // bottom-up
        const uint32_t* src = px + (size_t)(h - 1 - y) * w;
        for (UINT x = 0; x < w; ++x) { line[x * 3] = (uint8_t)src[x]; line[x * 3 + 1] = (uint8_t)(src[x] >> 8); line[x * 3 + 2] = (uint8_t)(src[x] >> 16); }
        ok = fwrite(line.data(), 1, row, f) == row;
    }
    fclose(f);
    return ok;
}
// Deferred readback (default). Copying D3D9 output to the CPU waits for the D3D9
// GPU. Done at each composite, that wait happened once for the world and once per
// 3D preview, in the middle of the frame. Instead, each composite takes a GPU-side
// snapshot (StretchRect into its own render target) and records the DirectX 12
// draw at once; EndFrame then reads every snapshot back in one pass and uploads it
// with UpdateTextureDataForFrame, which DirectX 12 executes before the frame's
// draws. Same frame, same pixels, one wait instead of 1 + previews, and the D3D9
// GPU renders the world while the CPU records the UI.
bool g_deferred = true;
unsigned g_frameSerial = 0;
struct Readback {
    IDirect3DDevice9* dev; IDirect3DSurface9* rt; IDirect3DSurface9* sys;
    TextureHandle tex; UINT w, h; bool opaque, world;
};
std::vector<Readback> g_jobs;
struct WorldSlot {
    UINT w = 0, h = 0; D3DFORMAT fmt = D3DFMT_UNKNOWN; TextureFormat tf = TextureFormat::BGRA8;
    IDirect3DSurface9* rt = nullptr;            // D3DPOOL_DEFAULT: released before Reset
    IDirect3DSurface9* sys = nullptr;
    TextureHandle tex;
    unsigned used = 0;
};
std::vector<WorldSlot> g_worldSlots;
HandoffStats g_handoff;
std::vector<uint8_t> g_blank;
IDirect3DQuery9* g_flushQuery = nullptr;        // event query used only to flush D3D9's command buffer
IDirect3DDevice9* g_flushDev = nullptr;

// Performance log
// Session-wide frame times go into a histogram (0.05 ms bins, 0-1000 ms) so a
// long session costs constant memory; window lines use the exact sorted times.
const double kBinMs = 0.05;
const size_t kBins = 20000;
struct PerfLog {
    bool enabled = false;
    std::string path, renderer;
    unsigned intervalMs = 10000;
    LARGE_INTEGER freq = {}, last = {}, windowStart = {}, sessionStart = {};
    std::vector<float> frameMs;
    ComposeStats composeAtStart; InteropStats interopAtStart; HandoffStats handoffAtStart;
    // session
    std::vector<uint32_t> hist;
    unsigned long long frames = 0;
    double sumMs = 0, maxMs = 0;
    ComposeStats composeAtSession; InteropStats interopAtSession; HandoffStats handoffAtSession;
} g_perf;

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

double MsSince(const LARGE_INTEGER& t0)
{
    LARGE_INTEGER t1, f; QueryPerformanceCounter(&t1); QueryPerformanceFrequency(&f);
    return 1000.0 * (double)(t1.QuadPart - t0.QuadPart) / (double)f.QuadPart;
}

// D3D9 buffers commands until something forces a flush; without one the snapshot
// and everything before it (the world) would only start on the GPU at EndFrame's
// readback. An event query flush submits the buffer without waiting.
void FlushD3D9(IDirect3DDevice9* dev)
{
    if (g_flushDev != dev) {
        if (g_flushQuery) { g_flushQuery->Release(); g_flushQuery = nullptr; }
        g_flushDev = dev;
        if (FAILED(dev->CreateQuery(D3DQUERYTYPE_EVENT, &g_flushQuery))) g_flushQuery = nullptr;
    }
    if (g_flushQuery && SUCCEEDED(g_flushQuery->Issue(D3DISSUE_END)))
        g_flushQuery->GetData(nullptr, 0, D3DGETDATA_FLUSH);
}

void ReleaseFlushQuery()
{
    if (g_flushQuery) g_flushQuery->Release();
    g_flushQuery = nullptr; g_flushDev = nullptr;
}

// A texture whose pixels arrive later this frame (deferred readback).
TextureHandle CreateBlank(UINT w, UINT h, TextureFormat f)
{
    const UINT pitch = RowBytes(f, w);
    g_blank.assign((size_t)pitch * h, 0);
    return g_device->CreateTextureData(w, h, f, g_blank.data(), pitch);
}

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
    g_newMirrors = 0;
}

void ApplyResize()
{
    if (!g_resizePending || !g_device || g_inFrame) return;
    const DeviceStatus s = g_device->Status();
    if (s == DeviceStatus::Lost || s == DeviceStatus::Failed) return;
    g_resizePending = false;
    g_device->Resize(g_wantW, g_wantH);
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

void ReleaseWorldSlots()
{
    for (WorldSlot& s : g_worldSlots) {
        if (s.rt) s.rt->Release();
        if (s.sys) s.sys->Release();
        if (s.tex.Valid() && g_device) g_device->DestroyTexture(s.tex);
    }
    g_worldSlots.clear();
}

void ReleaseCompose()
{
    g_jobs.clear();
    ReleaseWorldSlots();
    ReleaseFlushQuery();
    if (g_readback) { g_readback->Release(); g_readback = nullptr; }
    if (g_composeTex.Valid() && g_device) g_device->DestroyTexture(g_composeTex);
    g_composeTex = TextureHandle(); g_composeW = g_composeH = 0;
    g_pending = nullptr; g_suspend = 0;
}

// Deferred world copy: GPU snapshot of the back buffer now, readback at EndFrame.
// Returns the texture to draw, or an invalid handle to fall back to the immediate copy.
TextureHandle SnapshotWorld(IDirect3DDevice9* dev, IDirect3DSurface9* bb, const D3DSURFACE_DESC& d, TextureFormat fmt)
{
    WorldSlot* s = nullptr;
    for (WorldSlot& w : g_worldSlots)
        if (w.w == d.Width && w.h == d.Height && w.fmt == d.Format && w.used != g_frameSerial) { s = &w; break; }
    if (!s) {
        if (g_worldSlots.size() >= 2) {          // a size change: drop slots not used this frame
            for (size_t i = g_worldSlots.size(); i-- > 0;) {
                WorldSlot& w = g_worldSlots[i];
                if (w.used == g_frameSerial) continue;
                if (w.rt) w.rt->Release();
                if (w.sys) w.sys->Release();
                if (w.tex.Valid()) g_device->DestroyTexture(w.tex);
                g_worldSlots.erase(g_worldSlots.begin() + i);
            }
        }
        WorldSlot w; w.w = d.Width; w.h = d.Height; w.fmt = d.Format; w.tf = fmt;
        g_worldSlots.push_back(w);
        s = &g_worldSlots.back();
    }
    if (!s->rt && FAILED(dev->CreateRenderTarget(s->w, s->h, s->fmt, D3DMULTISAMPLE_NONE, 0, FALSE, &s->rt, nullptr))) s->rt = nullptr;
    if (!s->sys && FAILED(dev->CreateOffscreenPlainSurface(s->w, s->h, s->fmt, D3DPOOL_SYSTEMMEM, &s->sys, nullptr))) s->sys = nullptr;
    if (!s->tex.Valid()) s->tex = CreateBlank(s->w, s->h, s->tf);
    if (!s->rt || !s->sys || !s->tex.Valid() || FAILED(dev->StretchRect(bb, nullptr, s->rt, nullptr, D3DTEXF_NONE)))
        return TextureHandle();
    s->used = g_frameSerial;
    g_jobs.push_back(Readback{ dev, s->rt, s->sys, s->tex, s->w, s->h, false, true });
    FlushD3D9(dev);                                  // the world starts rendering while the UI is recorded
    return s->tex;
}

// Reads back every snapshot taken this frame and hands the pixels to DirectX 12
// ahead of the frame's draws. The first GetRenderTargetData waits for the D3D9 GPU.
void ResolveReadbacks()
{
    if (g_jobs.empty()) return;
    std::vector<Readback> jobs; jobs.swap(g_jobs);
    if (!g_device || !g_inFrame) return;
    LARGE_INTEGER all; QueryPerformanceCounter(&all);
    for (const Readback& j : jobs) {
        LARGE_INTEGER t0; QueryPerformanceCounter(&t0);
        D3DLOCKED_RECT lr;
        if (FAILED(j.dev->GetRenderTargetData(j.rt, j.sys)) || FAILED(j.sys->LockRect(&lr, nullptr, D3DLOCK_READONLY))) {
            CountUnsupported(j.world ? "deferred world readback" : "deferred panel readback");
            continue;
        }
        if (j.opaque) {
            for (UINT y = 0; y < j.h; ++y) {
                uint8_t* row = (uint8_t*)lr.pBits + (size_t)y * lr.Pitch;
                for (UINT x = 0; x < j.w; ++x) row[x * 4 + 3] = 0xFF;
            }
        }
        g_device->UpdateTextureDataForFrame(j.tex, 0, 0, j.w, j.h, lr.pBits, (uint32_t)lr.Pitch);
        j.sys->UnlockRect();
        const double ms = MsSince(t0);
        if (j.world) { g_composeStats.lastMs += ms; g_composeStats.totalMs += ms; }
        else g_interop.panelMs += ms;
    }
    g_handoff.lastResolveMs = MsSince(all);
    g_handoff.totalResolveMs += g_handoff.lastResolveMs;
    ++g_handoff.resolves;
    g_handoff.lastJobs = (unsigned)jobs.size();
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
    TextureHandle tex = g_deferred ? SnapshotWorld(dev, bb, d, fmt) : TextureHandle();
    if (tex.Valid()) {
        bb->Release();
    } else {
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
    tex = g_composeTex;
    }

    // Full screen, opaque: the D3D9 image already contains everything below this point.
    g_device->ResetClipRect();
    const float w = (float)g_device->Width() - 0.5f, h = (float)g_device->Height() - 0.5f;
    Vertex2D v[4] = { { -0.5f, -0.5f, 0xFFFFFFFF, 0, 0 }, { w, -0.5f, 0xFFFFFFFF, 1, 0 },
                      { -0.5f, h, 0xFFFFFFFF, 0, 1 }, { w, h, 0xFFFFFFFF, 1, 1 } };
    Material2D m;
    m.blend = BlendMode::Opaque; m.filter = Filter::Point; m.address = Address::Clamp;
    m.colorOp = TexOp::SelectArg1; m.colorArg1 = TexArg::Texture;
    m.alphaOp = TexOp::SelectArg2; m.alphaArg2 = TexArg::Diffuse;
    g_device->DrawQuads(tex, m, v, 1);
    D3DVIEWPORT9 vp;   // 2D clipping continues from the D3D9 viewport the section left behind
    if (SUCCEEDED(dev->GetViewport(&vp))) g_device->SetClipRect((int)vp.X, (int)vp.Y, (int)vp.Width, (int)vp.Height);

    QueryPerformanceCounter(&t1); QueryPerformanceFrequency(&f);
    g_composeStats.lastMs = 1000.0 * (double)(t1.QuadPart - t0.QuadPart) / (double)f.QuadPart;
    g_composeStats.totalMs += g_composeStats.lastMs; ++g_composeStats.frames;
}

void ReleasePanelSurface(PanelSurface& p)
{
    if (p.rt) { p.rt->Release(); p.rt = nullptr; }
    if (p.sys) { p.sys->Release(); p.sys = nullptr; }
    if (p.tex.Valid() && g_device) g_device->DestroyTexture(p.tex);
    p.tex = TextureHandle();
}

void ReleasePanels()
{
    g_jobs.clear();
    for (PanelSurface& p : g_panelSurfaces) ReleasePanelSurface(p);
    g_panelSurfaces.clear();
    g_panelOpen = false;
    g_panelDev = nullptr;
}

PanelSurface* PanelSurfaceFor(IDirect3DDevice9* dev, UINT w, UINT h, D3DFORMAT fmt)
{
    for (PanelSurface& p : g_panelSurfaces) {
        if (p.w != w || p.h != h || p.fmt != fmt || !p.sys || p.used == g_frameSerial) continue;
        if (!p.rt && FAILED(dev->CreateRenderTarget(w, h, fmt, D3DMULTISAMPLE_NONE, 0, FALSE, &p.rt, nullptr))) { p.rt = nullptr; continue; }
        return &p;
    }
    if (g_panelSurfaces.size() >= 16) {
        // Evict the oldest surface not used this frame (a pending readback still needs it).
        for (size_t i = 0; i < g_panelSurfaces.size(); ++i)
            if (g_panelSurfaces[i].used != g_frameSerial) { ReleasePanelSurface(g_panelSurfaces[i]); g_panelSurfaces.erase(g_panelSurfaces.begin() + i); break; }
    }
    PanelSurface p; p.w = w; p.h = h; p.fmt = fmt;
    if (FAILED(dev->CreateRenderTarget(w, h, fmt, D3DMULTISAMPLE_NONE, 0, FALSE, &p.rt, nullptr)) ||
        FAILED(dev->CreateOffscreenPlainSurface(w, h, fmt, D3DPOOL_SYSTEMMEM, &p.sys, nullptr))) {
        ReleasePanelSurface(p);
        return nullptr;
    }
    g_panelSurfaces.push_back(p);
    return &g_panelSurfaces.back();
}

// Copies the open panel's rectangle from the D3D9 back buffer and blends it over
// what DirectX 12 has drawn so far.
void CompositePanel()
{
    if (!g_panelOpen) return;
    g_panelOpen = false;
    if (g_panelEnd) g_panelEnd(g_panelEndCtx);      // the wrapper restores the game's blend state
    IDirect3DDevice9* dev = g_panelDev;
    if (!dev || !g_device || !g_inFrame) return;
    LARGE_INTEGER t0, t1, f; QueryPerformanceCounter(&t0);
    RECT r = g_panelRect;
    IDirect3DSurface9* bb = nullptr;
    if (FAILED(dev->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &bb)) || !bb) return;
    D3DSURFACE_DESC d; bb->GetDesc(&d);
    r.left = std::max<LONG>(r.left, 0); r.top = std::max<LONG>(r.top, 0);
    r.right = std::min<LONG>(r.right, (LONG)d.Width); r.bottom = std::min<LONG>(r.bottom, (LONG)d.Height);
    const bool hasAlpha = d.Format == D3DFMT_A8R8G8B8;
    if (r.right <= r.left || r.bottom <= r.top || (!hasAlpha && d.Format != D3DFMT_X8R8G8B8)) { bb->Release(); return; }
    const UINT w = (UINT)(r.right - r.left), h = (UINT)(r.bottom - r.top);
    PanelSurface* p = PanelSurfaceFor(dev, w, h, d.Format);
    HRESULT hr = p ? dev->StretchRect(bb, &r, p->rt, nullptr, D3DTEXF_NONE) : E_FAIL;
    bb->Release();
    const bool opaque = !hasAlpha || !g_panelCoverage;   // no coverage: the panel is opaque
    if (SUCCEEDED(hr) && g_deferred) {
        if (!p->tex.Valid()) p->tex = CreateBlank(w, h, TextureFormat::BGRA8);
        if (p->tex.Valid()) {
            p->used = g_frameSerial;
            g_jobs.push_back(Readback{ dev, p->rt, p->sys, p->tex, w, h, opaque, false });
            FlushD3D9(dev);
        }
    } else {
        D3DLOCKED_RECT lr;
        if (FAILED(hr) || FAILED(dev->GetRenderTargetData(p->rt, p->sys)) || FAILED(p->sys->LockRect(&lr, nullptr, D3DLOCK_READONLY))) {
            CountUnsupported("panel copy");
            return;
        }
        if (opaque) {
            for (UINT y = 0; y < h; ++y) {
                uint8_t* row = (uint8_t*)lr.pBits + (size_t)y * lr.Pitch;
                for (UINT x = 0; x < w; ++x) row[x * 4 + 3] = 0xFF;
            }
        }
        if (!p->tex.Valid()) p->tex = g_device->CreateTextureData(w, h, TextureFormat::BGRA8, lr.pBits, (uint32_t)lr.Pitch);
        else g_device->UpdateTextureData(p->tex, 0, 0, w, h, lr.pBits, (uint32_t)lr.Pitch);
        p->sys->UnlockRect();
    }
    if (p->tex.Valid()) {
        const float x0 = (float)r.left - 0.5f, y0 = (float)r.top - 0.5f, x1 = (float)r.right - 0.5f, y1 = (float)r.bottom - 0.5f;
        Vertex2D v[4] = { { x0, y0, 0xFFFFFFFF, 0, 0 }, { x1, y0, 0xFFFFFFFF, 1, 0 },
                          { x0, y1, 0xFFFFFFFF, 0, 1 }, { x1, y1, 0xFFFFFFFF, 1, 1 } };
        Material2D m;
        m.blend = BlendMode::Premultiplied; m.filter = Filter::Point; m.address = Address::Clamp;
        m.colorOp = TexOp::SelectArg1; m.colorArg1 = TexArg::Texture;
        m.alphaOp = TexOp::SelectArg1; m.alphaArg1 = TexArg::Texture;
        g_device->DrawQuads(p->tex, m, v, 1);
    }
    QueryPerformanceCounter(&t1); QueryPerformanceFrequency(&f);
    g_interop.panelMs += 1000.0 * (double)(t1.QuadPart - t0.QuadPart) / (double)f.QuadPart;
    ++g_interop.panels;
}

const char* PerfMode()
{
    const std::string& r = g_perf.renderer;
    if (r == "d3d12") return "dx12";
    if (r == "d3d9") return "dx9";
    return r.c_str();
}

// Client size of the largest visible window owned by this thread (the game window
// in Direct3D 9 mode; the hidden D3D9 window is 1x1 and not visible).
BOOL CALLBACK LargestWindow(HWND h, LPARAM lp)
{
    RECT rc;
    if (IsWindowVisible(h) && GetClientRect(h, &rc)) {
        SIZE* best = (SIZE*)lp;
        if ((long long)rc.right * rc.bottom > (long long)best->cx * best->cy) { best->cx = rc.right; best->cy = rc.bottom; }
    }
    return TRUE;
}

SIZE PerfResolution()
{
    SIZE s = { 0, 0 };
    if (g_device) { s.cx = (LONG)g_device->Width(); s.cy = (LONG)g_device->Height(); return s; }
    EnumThreadWindows(GetCurrentThreadId(), LargestWindow, (LPARAM)&s);
    return s;
}

void PerfStamp(FILE* f)
{
    SYSTEMTIME t; GetLocalTime(&t);
    fprintf(f, "%04d-%02d-%02d %02d:%02d:%02d", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
}

// DirectX 12 cost fields: averages per composite / per panel / per resolving frame.
void PerfCosts(FILE* f, const ComposeStats& c0, const InteropStats& i0, const HandoffStats& h0, unsigned long long frames)
{
    const unsigned long long cf = g_composeStats.frames - c0.frames;
    const double cms = g_composeStats.totalMs - c0.totalMs;
    const unsigned long long panels = g_interop.panels - i0.panels;
    const double pms = g_interop.panelMs - i0.panelMs;
    const unsigned long long rf = g_handoff.resolves - h0.resolves;
    const double rms = g_handoff.totalResolveMs - h0.totalResolveMs;
    fprintf(f, " world_copy_ms=%.2f panels_per_frame=%.2f panel_ms=%.2f resolve_ms=%.2f readback=%s routed=%llu unsupported=%llu",
        cf ? cms / cf : 0.0, frames ? (double)panels / frames : 0.0, panels ? pms / panels : 0.0, rf ? rms / rf : 0.0,
        g_deferred ? "deferred" : "immediate", g_interop.routedDraws - i0.routedDraws, g_interop.unsupported);
}

void WritePerfLine(const LARGE_INTEGER& now)
{
    PerfLog& pl = g_perf;
    if (pl.frameMs.empty()) return;
    std::vector<float> v = pl.frameMs;
    std::sort(v.begin(), v.end());
    double sum = 0; for (float x : v) sum += x;
    const double secs = (double)(now.QuadPart - pl.windowStart.QuadPart) / (double)pl.freq.QuadPart;
    const double fps = secs > 0 ? (double)v.size() / secs : 0;
    const float p50 = v[v.size() / 2];
    const float p99 = v[std::min(v.size() - 1, (size_t)(v.size() * 0.99))];
    FILE* f = nullptr;
    if (fopen_s(&f, pl.path.c_str(), "a") || !f) return;
    const SIZE res = PerfResolution();
    PerfStamp(f);
    fprintf(f, " renderer=%s mode=%s res=%ldx%ld frames=%u fps=%.1f avg_ms=%.2f p50_ms=%.2f p99_ms=%.2f max_ms=%.2f",
        pl.renderer.c_str(), PerfMode(), res.cx, res.cy, (unsigned)v.size(), fps, sum / v.size(), p50, p99, v.back());
    if (g_device) {
        PerfCosts(f, pl.composeAtStart, pl.interopAtStart, pl.handoffAtStart, v.size());
        const FrameStats fs = g_device->LastFrame();
        fprintf(f, " draws=%u gpu_ms=%.2f mirrored=%u", fs.drawCalls, fs.gpuMs, (unsigned)g_mirrors.size());
    }
    fputs("\n", f);
    fclose(f);
}

double HistPercentile(const std::vector<uint32_t>& h, unsigned long long n, double q)
{
    if (!n) return 0;
    const unsigned long long target = std::min(n - 1, (unsigned long long)(n * q));
    unsigned long long seen = 0;
    for (size_t i = 0; i < h.size(); ++i) { seen += h[i]; if (seen > target) return (i + 0.5) * kBinMs; }
    return h.size() * kBinMs;
}

// One "summary" line for the whole session: written when logging stops, the
// bridge stops, or the process exits normally.
void WritePerfSummary()
{
    PerfLog& pl = g_perf;
    if (!pl.enabled || !pl.frames) return;
    LARGE_INTEGER now; QueryPerformanceCounter(&now);
    if (!pl.frameMs.empty()) WritePerfLine(now);     // the partial last window
    pl.frameMs.clear();
    FILE* f = nullptr;
    if (fopen_s(&f, pl.path.c_str(), "a") || !f) return;
    const double secs = (double)(pl.last.QuadPart - pl.sessionStart.QuadPart) / (double)pl.freq.QuadPart;
    const SIZE res = PerfResolution();
    PerfStamp(f);
    fprintf(f, " summary renderer=%s mode=%s res=%ldx%ld seconds=%.1f frames=%llu fps=%.1f avg_ms=%.2f p50_ms=%.2f p99_ms=%.2f max_ms=%.2f",
        pl.renderer.c_str(), PerfMode(), res.cx, res.cy, secs, pl.frames, secs > 0 ? pl.frames / secs : 0.0, pl.sumMs / pl.frames,
        HistPercentile(pl.hist, pl.frames, 0.50), HistPercentile(pl.hist, pl.frames, 0.99), pl.maxMs);
    if (g_device) PerfCosts(f, pl.composeAtSession, pl.interopAtSession, pl.handoffAtSession, pl.frames);
    fputs("\n", f);
    fclose(f);
    pl.frames = 0;                                   // written once
}

void PerfAtExit() { WritePerfSummary(); }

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
    char rb[32] = "";
    if (GetEnvironmentVariableA("FLYFF_DX12_READBACK", rb, sizeof(rb)) && Lower(rb) == "immediate") g_deferred = false;
    g_owned = CreateDevice(Backend::D3D12, o, error);
    g_device = g_owned.get();
    return g_device != nullptr;
}

void Stop()
{
    WritePerfSummary();
    ReleasePanels();
    g_captureRequested = false; g_captureValid = false; g_captureBuf.clear(); g_capturePath.clear();
    g_offscreen = false;
    ReleaseCompose();
    ClearMirrors();
    g_inFrame = false;
    g_resizePending = false;
    g_device = nullptr;
    g_owned.reset();
}

void Attach(IRenderDevice* device)
{
    ClearMirrors();
    ReleasePanels();
    g_offscreen = false;
    ReleaseCompose();
    g_owned.reset();
    g_device = device;
    g_inFrame = false;
    g_resizePending = false;
}

bool Active() { return g_device != nullptr && g_suspend == 0 && !g_offscreen; }
bool Running() { return g_device != nullptr; }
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
    ++g_frameSerial;
    g_jobs.clear();
    ApplyResize();
    g_inFrame = g_device->BeginFrame(clearColor);
    // Hidden window: Present no longer waits for vsync, so the game loop would spin
    // at full speed doing nothing. Yield about one refresh instead.
    if (!g_inFrame && g_device->Occluded()) Sleep(15);
    return g_inFrame;
}

void EndFrame(DWORD* capture)
{
    if (!g_device || !g_inFrame) return;
    if (g_panelOpen) CompositePanel();
    if (g_pending) ComposePending();
    ResolveReadbacks();
    g_suspend = 0;
    g_inFrame = false;
    if (g_captureRequested) {
        const UINT w = g_device->Width(), h = g_device->Height();
        g_captureBuf.assign((size_t)w * h, 0);
        g_device->EndFrame(g_captureBuf.data(), true);
        g_captureW = w; g_captureH = h; g_captureValid = true; g_captureRequested = false;
        if (capture) std::memcpy(capture, g_captureBuf.data(), g_captureBuf.size() * 4);
        if (!g_capturePath.empty()) {
            if (!WriteBmp24(g_capturePath, g_captureBuf.data(), w, h)) OutputDebugStringA("Render2DBridge: screenshot could not be written\n");
            g_capturePath.clear();
        }
    } else {
        g_device->EndFrame((uint32_t*)capture, true);
    }
    // Check at least twice as many mirrors as were created this frame, so a game that
    // creates and frees textures every frame cannot outrun the sweep.
    ReleaseUnused(64 + 2 * g_newMirrors);
    ApplyResize();
}

void RequestCapture(const char* bmpPath)
{
    g_captureRequested = true;
    g_capturePath = bmpPath ? bmpPath : "";
}

bool CapturePending() { return g_captureRequested; }

bool CaptureFrame(std::vector<uint8_t>& bgra, int& width, int& height)
{
    if (!g_captureValid) return false;
    bgra.resize(g_captureBuf.size() * 4);
    std::memcpy(bgra.data(), g_captureBuf.data(), bgra.size());
    width = (int)g_captureW; height = (int)g_captureH;
    return true;
}

void Resize(UINT width, UINT height)
{
    g_wantW = width; g_wantH = height; g_resizePending = true;
    ApplyResize();
}

bool NeedsRecovery() { return g_device && g_device->Status() == DeviceStatus::Lost; }

bool Recover()
{
    if (!g_device) return false;
    // Every handle dies with the old device; forget mirrors without destroying them.
    for (auto& kv : g_mirrors) kv.first->Release();
    g_mirrors.clear(); g_sweep.clear(); g_sweepPos = 0;
    g_composeTex = TextureHandle(); g_composeW = g_composeH = 0; g_pending = nullptr; g_suspend = 0;
    for (PanelSurface& p : g_panelSurfaces) p.tex = TextureHandle();   // D3D12 handles died with the device
    for (WorldSlot& w : g_worldSlots) w.tex = TextureHandle();
    g_jobs.clear();
    g_panelOpen = false;
    g_inFrame = false;
    const bool ok = g_device->Recover();
    if (ok) ApplyResize();
    return ok;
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
    m.width = d.Width; m.height = d.Height; m.format = d.Format; m.pool = d.Pool;
    UINT pitch = 0;
    const bool known = ToFormat(d.Format, &f, &forceAlpha);
    // DXT data is stored in whole 4x4 blocks, so a 30x30 DXT texture holds 32x32 of
    // block data: create it padded and scale texture coordinates (Draw) to match.
    const UINT tw = known && IsBC(f) ? (d.Width + 3) & ~3u : d.Width;
    const UINT th = known && IsBC(f) ? (d.Height + 3) & ~3u : d.Height;
    m.uScale = (float)d.Width / (float)tw; m.vScale = (float)d.Height / (float)th;
    if (known && ReadLevel0(tex, d, f, forceAlpha, g_convert, &pitch)) {
        if (it != g_mirrors.end() && it->second.handle.Valid() && it->second.width == d.Width &&
            it->second.height == d.Height && it->second.format == d.Format &&
            g_device->UpdateTextureData(it->second.handle, 0, 0, tw, th, g_convert.data(), pitch)) {
            it->second.dirty = false;
            return it->second.handle;
        }
        m.handle = g_device->CreateTextureData(tw, th, f, g_convert.data(), pitch);
    }
    if (!m.handle.Valid()) {
        char what[96];
        _snprintf_s(what, sizeof(what), _TRUNCATE, "texture format %d (%ux%u, pool %d, usage 0x%lx)",
                    (int)d.Format, d.Width, d.Height, (int)d.Pool, (unsigned long)d.Usage);
        CountUnsupported(what);
    }
    if (it != g_mirrors.end()) {
        if (it->second.handle.Valid()) g_device->DestroyTexture(it->second.handle);
        it->second = m;           // keeps the existing reference
    } else {
        tex->AddRef();
        g_mirrors.emplace(tex, m);
        g_sweep.push_back(tex);
        ++g_newMirrors;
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
    g_newMirrors = 0;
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
    if (g_panelOpen) CompositePanel();
    if (g_pending) ComposePending();
    TextureHandle h;
    float us = 1.0f, vs = 1.0f;
    if (tex) {
        h = Mirror(tex);
        if (!h.Valid()) return;
        auto it = g_mirrors.find(tex);
        if (it != g_mirrors.end()) { us = it->second.uScale; vs = it->second.vScale; }
    }
    const uint8_t* p = (const uint8_t*)vertices;
    auto at = [&](UINT i) { Vertex2D v = ReadVertex(p + (size_t)i * stride, fvf); v.u *= us; v.v *= vs; return v; };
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
    if (g_panelOpen) CompositePanel();
    if (g_pending) ComposePending();
    const float w = (float)g_device->Width(), h = (float)g_device->Height();
    Vertex2D v[4] = { { -0.5f, -0.5f, color, 0, 0 }, { w - 0.5f, -0.5f, color, 0, 0 },
                      { -0.5f, h - 0.5f, color, 0, 0 }, { w - 0.5f, h - 0.5f, color, 0, 0 } };
    g_device->DrawQuads(TextureHandle(), VertexColour(false), v, 1);   // clipped like D3D9 Clear (viewport)
}

void BeginD3D9Section() { if (g_device) { if (g_panelOpen) CompositePanel(); ++g_suspend; } }

void EndD3D9Section(IDirect3DDevice9* device)
{
    if (g_suspend > 0) --g_suspend;
    if (g_suspend == 0 && g_device && g_inFrame && device) g_pending = device;
}

ComposeStats GetComposeStats() { return g_composeStats; }

void SetOffscreen(bool offscreen)
{
    if (offscreen && g_panelOpen) CompositePanel();
    g_offscreen = offscreen;
}

void BeginPanel(IDirect3DDevice9* real, const RECT& rect, void (*onEnd)(void*), void* ctx, bool coverage)
{
    if (g_panelOpen) CompositePanel();
    if (g_pending) ComposePending();
    g_panelOpen = g_device && g_inFrame && real;
    g_panelDev = real; g_panelRect = rect; g_panelEnd = onEnd; g_panelEndCtx = ctx; g_panelCoverage = coverage;
}

bool PanelOpen() { return g_panelOpen; }
void FlushPanel() { if (g_panelOpen) CompositePanel(); }

void ClearRect(const RECT& rc, DWORD color)
{
    if (!g_device || !g_inFrame || rc.right <= rc.left || rc.bottom <= rc.top) return;
    if (g_panelOpen) CompositePanel();
    if (g_pending) ComposePending();
    const float x0 = (float)rc.left - 0.5f, y0 = (float)rc.top - 0.5f, x1 = (float)rc.right - 0.5f, y1 = (float)rc.bottom - 0.5f;
    Vertex2D v[4] = { { x0, y0, color, 0, 0 }, { x1, y0, color, 0, 0 }, { x0, y1, color, 0, 0 }, { x1, y1, color, 0, 0 } };
    g_device->DrawQuads(TextureHandle(), VertexColour(false), v, 1);
}

void ReleaseDeviceSurfaces()
{
    if (g_panelOpen) CompositePanel();
    ResolveReadbacks();                              // snapshots live in D3DPOOL_DEFAULT surfaces
    for (PanelSurface& p : g_panelSurfaces) if (p.rt) { p.rt->Release(); p.rt = nullptr; }
    for (WorldSlot& w : g_worldSlots) if (w.rt) { w.rt->Release(); w.rt = nullptr; }
    ReleaseFlushQuery();
    // Reset fails while anything holds a D3DPOOL_DEFAULT resource. The panel copy
    // surfaces are recreated on demand.
    ReleasePanels();
    // A render-target texture the game drew through the bridge (and released in
    // InvalidateDeviceObjects) is still referenced by its mirror: drop those too.
    for (auto it = g_mirrors.begin(); it != g_mirrors.end();) {
        if (it->second.pool == D3DPOOL_DEFAULT) {
            Mirrored m = it->second;
            IDirect3DTexture9* tex = it->first;
            it = g_mirrors.erase(it);
            ReleaseMirror(tex, m);       // g_sweep entries are skipped once the key is gone
        } else {
            ++it;
        }
    }
}

void SetDeferredReadback(bool on)
{
    if (on == g_deferred) return;
    ResolveReadbacks();
    g_deferred = on;
}

bool DeferredReadback() { return g_deferred; }
HandoffStats GetHandoffStats() { HandoffStats h = g_handoff; h.deferred = g_deferred; return h; }

void CountUnsupported(const char* what)
{
    ++g_interop.unsupported;
    if (!what || std::find(g_unsupportedSeen.begin(), g_unsupportedSeen.end(), what) != g_unsupportedSeen.end()) return;
    g_unsupportedSeen.push_back(what);
    char msg[160];
    _snprintf_s(msg, sizeof(msg), _TRUNCATE, "Render2DBridge: not routed to DirectX 12: %s\n", what);
    OutputDebugStringA(msg);
    if (g_perf.enabled) { FILE* f = nullptr; if (!fopen_s(&f, g_perf.path.c_str(), "a") && f) { fputs(msg, f); fclose(f); } }
}

InteropStats GetInteropStats()
{
    InteropStats s = g_interop;
    s.panelSurfaces = g_panelSurfaces.size();
    s.d3d9Objects = g_flushQuery ? 1 : 0;
    for (const PanelSurface& p : g_panelSurfaces) s.d3d9Objects += (p.rt ? 1 : 0) + (p.sys ? 1 : 0);
    for (const WorldSlot& w : g_worldSlots) s.d3d9Objects += (w.rt ? 1 : 0) + (w.sys ? 1 : 0);
    return s;
}
void CountRouted() { ++g_interop.routedDraws; }

void EnablePerfLog(const char* path, const char* rendererName, unsigned intervalSec)
{
    WritePerfSummary();                              // of the previous session, if any
    static bool atExit = false;
    if (!atExit) { std::atexit(PerfAtExit); atExit = true; }
    g_perf = PerfLog();
    g_perf.enabled = path && *path;
    if (!g_perf.enabled) return;
    g_perf.path = path; g_perf.renderer = rendererName ? rendererName : "?";
    g_perf.intervalMs = std::max(1u, intervalSec) * 1000u;
    QueryPerformanceFrequency(&g_perf.freq);
    g_perf.frameMs.reserve(4096);
    g_perf.hist.assign(kBins, 0);
}

bool PerfLogEnabled() { return g_perf.enabled; }

void PerfFrame()
{
    PerfLog& pl = g_perf;
    if (!pl.enabled) return;
    LARGE_INTEGER now; QueryPerformanceCounter(&now);
    if (pl.last.QuadPart == 0) {
        pl.last = pl.windowStart = pl.sessionStart = now;
        pl.composeAtStart = pl.composeAtSession = g_composeStats;
        pl.interopAtStart = pl.interopAtSession = g_interop;
        pl.handoffAtStart = pl.handoffAtSession = g_handoff;
        return;
    }
    const double ms = 1000.0 * (double)(now.QuadPart - pl.last.QuadPart) / (double)pl.freq.QuadPart;
    pl.frameMs.push_back((float)ms);
    pl.last = now;
    ++pl.frames; pl.sumMs += ms; pl.maxMs = std::max(pl.maxMs, ms);
    ++pl.hist[std::min(kBins - 1, (size_t)(ms / kBinMs))];
    if ((double)(now.QuadPart - pl.windowStart.QuadPart) * 1000.0 / (double)pl.freq.QuadPart >= pl.intervalMs) {
        WritePerfLine(now);
        pl.frameMs.clear();
        pl.windowStart = now;
        pl.composeAtStart = g_composeStats; pl.interopAtStart = g_interop; pl.handoffAtStart = g_handoff;
    }
}

bool RequestedPerfLog(const char* commandLine, const char* iniPath)
{
    if (commandLine) {
        const std::string c = Lower(commandLine);
        if (c.find("-perflog") != std::string::npos || c.find("/perflog") != std::string::npos) return true;
    }
    if (!iniPath) return false;
    FILE* f = nullptr;
    if (fopen_s(&f, iniPath, "rb") || !f) return false;
    char line[512];
    bool found = false;
    while (!found && fgets(line, sizeof(line), f)) {
        std::string s = Lower(line);
        s.erase(std::remove_if(s.begin(), s.end(), [](char ch) { return ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n'; }), s.end());
        if (s.rfind("perflog=1", 0) == 0) found = true;
    }
    fclose(f);
    return found;
}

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
