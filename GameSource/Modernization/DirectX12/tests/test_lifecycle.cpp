// Render2DBridge lifecycle tests (milestone 3b): window resizes, D3D9 device
// Resets through the wrapper, minimize / occlusion, resource leaks and shutdown
// order. Every frame that is drawn is compared with the same Direct3D 9 calls on
// the plain device, at the same size.
//
//   test_lifecycle.exe [--warp] [--json results.json]
//
// The Direct3D 12 device runs with the debug layer when it is installed; any
// debug-layer error fails the run. Exit code 0 = all passed.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <d3d9.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <vector>
#include "../RenderBackend.h"
#include "../neuz/Render2DBridge.h"

using namespace FlyffRender;

namespace {

int g_checks = 0, g_failures = 0;
bool g_failed = false;
std::string g_note;
struct Result { std::string name, status, note; };
std::vector<Result> g_results;

#define CHECK(cond, ...) do { ++g_checks; if (!(cond)) { ++g_failures; g_failed = true; \
    std::printf("    FAIL line %d: %s ", __LINE__, #cond); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

struct DRAWVERTEX { float x, y, z, rhw; DWORD color; };
struct TEXTUREVERTEX { float x, y, z, rhw, u, v; };
struct V3 { float x, y, z; DWORD c; };
const DWORD FVF_DRAW = D3DFVF_XYZRHW | D3DFVF_DIFFUSE;
const DWORD FVF_TEX = D3DFVF_XYZRHW | D3DFVF_TEX1;

bool g_warp = false;
IDirect3D9* g_d3d = nullptr;
D3DPRESENT_PARAMETERS g_pp = {};
IDirect3DDevice9* g_real = nullptr;     // the real device (the test keeps one reference)
IDirect3DDevice9* g_wrap = nullptr;     // what the client holds in DirectX 12 mode
HWND g_h9 = nullptr, g_h12 = nullptr;
std::unique_ptr<IRenderDevice> g_d12;
IDirect3DTexture9* g_tex = nullptr;
ULONG g_realRefsAtStart = 0;

ULONG Refs(IUnknown* p) { p->AddRef(); return p->Release(); }

HWND MakeWindow(UINT w, UINT h, bool show)
{
    static bool reg = false;
    if (!reg) {
        WNDCLASSW wc = {}; wc.lpfnWndProc = DefWindowProcW; wc.hInstance = GetModuleHandleW(nullptr);
        wc.lpszClassName = L"FlyffLifecycleTest"; RegisterClassW(&wc); reg = true;
    }
    RECT r = { 0, 0, (LONG)w, (LONG)h };
    AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    HWND hw = CreateWindowW(L"FlyffLifecycleTest", L"lifecycle test", WS_OVERLAPPEDWINDOW, 60, 60, r.right - r.left, r.bottom - r.top,
                            nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
    if (show) { ShowWindow(hw, SW_SHOWNOACTIVATE); UpdateWindow(hw); }
    return hw;
}

void Pump() { MSG m; while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); } }

void SetClientSize(HWND hw, UINT w, UINT h)
{
    RECT r = { 0, 0, (LONG)w, (LONG)h };
    AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    SetWindowPos(hw, nullptr, 0, 0, r.right - r.left, r.bottom - r.top, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
    Pump();
}

std::unique_ptr<IRenderDevice> MakeD12(HWND hw, UINT w, UINT h)
{
    CreateOptions o; o.window = hw; o.width = w; o.height = h; o.syncInterval = 0; o.validation = true;
    o.adapter = g_warp ? Adapter::Warp : Adapter::Hardware;
    return CreateDevice(Backend::D3D12, o);
}

bool MakeD3D9(HWND hw, UINT w, UINT h, IDirect3DDevice9** out, D3DPRESENT_PARAMETERS* ppOut)
{
    D3DPRESENT_PARAMETERS pp = {};
    pp.Windowed = TRUE; pp.SwapEffect = D3DSWAPEFFECT_DISCARD;
    pp.BackBufferFormat = SUCCEEDED(g_d3d->CheckDeviceType(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, D3DFMT_X8R8G8B8, D3DFMT_A8R8G8B8, TRUE))
                          ? D3DFMT_A8R8G8B8 : D3DFMT_X8R8G8B8;
    pp.BackBufferWidth = w; pp.BackBufferHeight = h; pp.hDeviceWindow = hw;
    pp.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;
    if (ppOut) *ppOut = pp;
    // As in DirectX 12 mode: no PUREDEVICE, so the wrapper can read state.
    return SUCCEEDED(g_d3d->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, hw, D3DCREATE_HARDWARE_VERTEXPROCESSING | D3DCREATE_FPU_PRESERVE, &pp, out));
}

IDirect3DTexture9* MakeTex(IDirect3DDevice9* dev, UINT w, UINT h, uint32_t seed)
{
    IDirect3DTexture9* t = nullptr;
    if (FAILED(dev->CreateTexture(w, h, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &t, nullptr))) return nullptr;
    D3DLOCKED_RECT lr;
    if (SUCCEEDED(t->LockRect(0, &lr, nullptr, 0))) {
        for (UINT y = 0; y < h; ++y) for (UINT x = 0; x < w; ++x)
            ((uint32_t*)((uint8_t*)lr.pBits + y * lr.Pitch))[x] = 0xFF000000u | ((x * 8 + seed) & 255) << 16 | ((y * 8) & 255) << 8 | ((x + y + seed) * 4 & 255);
        t->UnlockRect(0);
    }
    return t;
}

void ClientState(IDirect3DDevice9* dev)
{
    dev->SetRenderState(D3DRS_LIGHTING, FALSE);
    dev->SetRenderState(D3DRS_ZENABLE, FALSE);
    dev->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    dev->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    dev->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
}

void FillState(IDirect3DDevice9* dev, bool blend)
{
    dev->SetTexture(0, nullptr);
    dev->SetRenderState(D3DRS_ALPHABLENDENABLE, blend);
    dev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    dev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
    dev->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    dev->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
    dev->SetFVF(FVF_DRAW);
}

void Fill(IDirect3DDevice9* dev, float l, float t, float r, float b, DWORD top, DWORD bottom, bool blend)
{
    FillState(dev, blend);
    const DRAWVERTEX v[4] = { { l, t, 0, 1, top }, { r, t, 0, 1, top }, { l, b, 0, 1, bottom }, { r, b, 0, 1, bottom } };
    dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, v, sizeof(DRAWVERTEX));
}

void TexQuad(IDirect3DDevice9* dev, IDirect3DTexture9* tex, float l, float t, float r, float b)
{
    dev->SetTexture(0, tex);
    dev->SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
    dev->SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
    dev->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_POINT);
    dev->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
    dev->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    dev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    dev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    dev->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    dev->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    dev->SetFVF(FVF_TEX);
    const TEXTUREVERTEX v[4] = { { l - 0.5f, t - 0.5f, 0, 1, 0, 0 }, { r - 0.5f, t - 0.5f, 0, 1, 1, 0 },
                                 { l - 0.5f, b - 0.5f, 0, 1, 0, 1 }, { r - 0.5f, b - 0.5f, 0, 1, 1, 1 } };
    dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, v, sizeof(TEXTUREVERTEX));
    dev->SetTexture(0, nullptr);
}

// One client frame at w x h: the world (D3D9 section in DirectX 12 mode), a
// textured window, a 3D preview in a viewport, and a label over the preview.
// `bridged`: dev is the wrapper inside a bridge frame.
void Scene(IDirect3DDevice9* dev, UINT w, UINT h, bool bridged)
{
    const float fw = (float)w, fh = (float)h;
    if (bridged) Render2DBridge::BeginD3D9Section();
    D3DVIEWPORT9 full = { 0, 0, w, h, 0, 1 };
    dev->SetViewport(&full);
    dev->Clear(0, nullptr, D3DCLEAR_TARGET, 0xFF305070, 1, 0);
    dev->BeginScene();
    Fill(dev, fw / 8, fh / 8, fw / 2, fh / 2, 0xFFC08040, 0xFF402010, false);
    if (bridged) Render2DBridge::EndD3D9Section(g_real);

    // 1:1 texel mapping (point sampling at a fractional scale rounds texel edges
    // differently between APIs; that is not what these tests are about).
    const float qx = std::floor(fw / 2), qy = std::floor(fh / 8);
    TexQuad(dev, g_tex, qx, qy, qx + 32, qy + 32);

    const DWORD vw = std::max<DWORD>(1, w / 2), vh = std::max<DWORD>(1, h / 2);
    DWORD vx = w / 4, vy = h / 2;
    if (vx + vw > w) vx = w - vw;
    if (vy + vh > h) vy = h - vh;
    D3DVIEWPORT9 vp = { vx, vy, vw, vh, 0, 1 };
    dev->SetViewport(&vp);
    D3DMATRIX id = {}; id._11 = id._22 = id._33 = id._44 = 1;
    dev->SetTransform(D3DTS_WORLD, &id); dev->SetTransform(D3DTS_VIEW, &id); dev->SetTransform(D3DTS_PROJECTION, &id);
    FillState(dev, false);
    dev->SetFVF(D3DFVF_XYZ | D3DFVF_DIFFUSE);
    const V3 tri[3] = { { -0.7f, -0.8f, 0.5f, 0xFF3060E0 }, { 0.0f, 0.8f, 0.5f, 0xFF3060E0 }, { 0.7f, -0.8f, 0.5f, 0xFF60A0FF } };
    dev->DrawPrimitiveUP(D3DPT_TRIANGLELIST, 1, tri, sizeof(V3));

    dev->SetViewport(&full);
    Fill(dev, std::floor(fw / 3), std::floor(fh * 3 / 4), std::floor(fw * 2 / 3), std::floor(fh * 7 / 8), 0xC0102010, 0xC0204020, true);
    dev->EndScene();
}

std::vector<uint32_t> ReadBack9(IDirect3DDevice9* dev, UINT w, UINT h)
{
    std::vector<uint32_t> px;
    IDirect3DSurface9 *bb = nullptr, *sys = nullptr;
    if (FAILED(dev->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &bb)) || !bb) return px;
    D3DSURFACE_DESC d; bb->GetDesc(&d);
    D3DLOCKED_RECT lr;
    if (d.Width == w && d.Height == h && SUCCEEDED(dev->CreateOffscreenPlainSurface(w, h, d.Format, D3DPOOL_SYSTEMMEM, &sys, nullptr)) &&
        SUCCEEDED(dev->GetRenderTargetData(bb, sys)) && SUCCEEDED(sys->LockRect(&lr, nullptr, D3DLOCK_READONLY))) {
        px.resize((size_t)w * h);
        for (UINT y = 0; y < h; ++y) std::memcpy(&px[(size_t)y * w], (uint8_t*)lr.pBits + (size_t)y * lr.Pitch, (size_t)w * 4);
        sys->UnlockRect();
    }
    if (sys) sys->Release();
    bb->Release();
    return px;
}

int Diff(const std::vector<uint32_t>& a, const std::vector<uint32_t>& b, UINT w, int tol, std::string* where)
{
    if (a.empty() || a.size() != b.size()) return -1;
    int bad = 0;
    for (size_t i = 0; i < a.size(); ++i) {
        int m = 0;
        for (int s = 0; s <= 16; s += 8) m = std::max(m, std::abs((int)((a[i] >> s) & 255) - (int)((b[i] >> s) & 255)));
        if (m > tol) {
            if (!bad && where) { char t[96]; std::snprintf(t, sizeof(t), " first at (%zu,%zu) d3d9=%08X d3d12=%08X", i % w, i / w, a[i], b[i]); *where = t; }
            ++bad;
        }
    }
    return bad;
}

// Bridged frame through the wrapper, then the reference on the plain device.
// Returns the number of differing pixels (-1: no frame or size mismatch).
int FrameParity(UINT w, UINT h, std::string* where)
{
    std::vector<uint32_t> got;
    if (!Render2DBridge::BeginFrame(0xFF000000)) return -1;
    IRenderDevice* d = Render2DBridge::Device();
    if (d->Width() != w || d->Height() != h) { Render2DBridge::EndFrame(); if (where) *where = " D3D12 size mismatch"; return -1; }
    got.resize((size_t)w * h);
    Scene(g_wrap, w, h, true);
    Render2DBridge::EndFrame((DWORD*)got.data());
    Scene(g_real, w, h, false);
    return Diff(ReadBack9(g_real, w, h), got, w, 2, where);
}

HRESULT ResetTo(UINT w, UINT h)
{
    D3DPRESENT_PARAMETERS pp = g_pp;
    pp.BackBufferWidth = w; pp.BackBufferHeight = h;
    const HRESULT hr = g_wrap->Reset(&pp);      // through the wrapper, as d3dapp does
    if (SUCCEEDED(hr)) { g_pp = pp; ClientState(g_real); }
    return hr;
}

// Lets deferred D3D12 releases retire.
void IdleFrames(int n) { for (int i = 0; i < n; ++i) { if (Render2DBridge::BeginFrame(0)) Render2DBridge::EndFrame(); } }

uint64_t Validation() { return g_d12 ? g_d12->Stats().validationMessages : 0; }

// ---- cases -------------------------------------------------------------------

// The window is resized 50 times, through tiny, odd and minimized (0x0) sizes, the
// way HandlePossibleSizeChange does it: D3D9 Reset to the new client size, then
// Render2DBridge::Resize.
void TestResizeLoop()
{
    struct Sz { UINT w, h; };
    const Sz sizes[] = { {320,200}, {1,1}, {0,0}, {333,217}, {2,2}, {641,359}, {17,9}, {0,0}, {800,601}, {64,64},
                         {1,480}, {480,1}, {0,0}, {1023,767}, {256,160}, {3,5}, {999,1}, {120,90}, {0,0}, {640,360},
                         {7,7}, {511,513}, {0,0}, {1280,720}, {33,65}, {320,200}, {1,1}, {0,0}, {200,320}, {401,299},
                         {0,0}, {16,16}, {960,540}, {5,3}, {0,0}, {750,433}, {8,1000}, {300,300}, {0,0}, {1,2},
                         {2,1}, {640,480}, {0,0}, {123,77}, {1024,1024}, {0,0}, {11,13}, {700,500}, {0,0}, {320,200} };
    int frames = 0, minimized = 0, worst = 0;
    uint64_t alive0 = 0;
    for (size_t i = 0; i < sizeof(sizes) / sizeof(sizes[0]); ++i) {
        const UINT w = sizes[i].w, h = sizes[i].h;
        if (w == 0) {                                   // WM_SIZE with SIZE_MINIMIZED: the client skips the Reset
            Render2DBridge::Resize(0, 0);
            CHECK(!Render2DBridge::BeginFrame(0), "no frame while minimized (step %zu)", i);
            CHECK(!Render2DBridge::NeedsRecovery(), "minimizing is not a device loss (step %zu)", i);
            ++minimized;
            continue;
        }
        SetClientSize(g_h12, w, h);
        const HRESULT hr = ResetTo(w, h);
        CHECK(SUCCEEDED(hr), "D3D9 Reset to %ux%u (hr=0x%08lx)", w, h, (unsigned long)hr);
        Render2DBridge::Resize(w, h);
        std::string where;
        const int bad = FrameParity(w, h, &where);
        CHECK(bad == 0, "%ux%u: %d px differ%s", w, h, bad, where.c_str());
        worst = std::max(worst, bad);
        ++frames;
        if (i == 0) { IdleFrames(3); alive0 = g_d12->Stats().texturesAlive; }
    }
    IdleFrames(4);
    const DeviceStats st = g_d12->Stats();
    CHECK(st.validationMessages == 0, "no debug-layer errors (%llu)", (unsigned long long)st.validationMessages);
    CHECK(st.texturesAlive <= alive0 + 1, "D3D12 textures do not accumulate (%llu, after first frame %llu)",
          (unsigned long long)st.texturesAlive, (unsigned long long)alive0);
    CHECK(Render2DBridge::GetInteropStats().panelSurfaces <= 16, "panel surface cache bounded (%zu)", Render2DBridge::GetInteropStats().panelSurfaces);
    char n[160]; std::snprintf(n, sizeof(n), "%d sizes drawn with parity, %d minimized steps, %llu D3D12 resizes, textures alive %llu",
                               frames, minimized, (unsigned long long)st.resizes, (unsigned long long)st.texturesAlive);
    g_note = n;
}

// Resize requests that arrive mid-frame or while the D3D12 device is lost were
// dropped by the backend; the bridge keeps them for the next frame.
void TestResizeDeferred()
{
    SetClientSize(g_h12, 320, 200);
    CHECK(SUCCEEDED(ResetTo(320, 200)), "reset");
    Render2DBridge::Resize(320, 200);
    IdleFrames(1);
    CHECK(Render2DBridge::BeginFrame(0), "frame");
    Render2DBridge::Resize(300, 180);                 // e.g. WM_SIZE dispatched from inside Render()
    CHECK(Render2DBridge::Device()->Width() == 320, "the current frame keeps its size");
    Render2DBridge::EndFrame();
    CHECK(Render2DBridge::Device()->Width() == 300 && Render2DBridge::Device()->Height() == 180,
          "mid-frame resize applied after the frame (%ux%u)", Render2DBridge::Device()->Width(), Render2DBridge::Device()->Height());
    SetClientSize(g_h12, 300, 180);
    CHECK(SUCCEEDED(ResetTo(300, 180)), "reset");
    std::string where;
    int bad = FrameParity(300, 180, &where);
    CHECK(bad == 0, "parity after mid-frame resize: %d%s", bad, where.c_str());

    if (g_d12->SimulateDeviceLoss()) {
        IdleFrames(1);
        CHECK(Render2DBridge::NeedsRecovery(), "device loss detected");
        Render2DBridge::Resize(352, 222);              // arrives while lost
        SetClientSize(g_h12, 352, 222);
        CHECK(SUCCEEDED(ResetTo(352, 222)), "reset");
        CHECK(Render2DBridge::Recover(), "recovered");
        CHECK(Render2DBridge::Device()->Width() == 352 && Render2DBridge::Device()->Height() == 222,
              "resize requested while lost applied after Recover (%ux%u)", Render2DBridge::Device()->Width(), Render2DBridge::Device()->Height());
        bad = FrameParity(352, 222, &where);
        CHECK(bad == 0, "parity after recovery: %d%s", bad, where.c_str());
        g_note = "mid-frame and while-lost resizes applied";
    } else {
        g_note = "mid-frame resize applied (device-loss part not supported by this adapter)";
    }
}

// 20 D3D9 Resets through the wrapper with the awkward states the client can be
// in: a 3D preview still open, a texture bound as render target, and a mirrored
// D3DPOOL_DEFAULT render-target texture that the game has already released.
void TestResetLoop()
{
    UINT w = 320, h = 200;
    SetClientSize(g_h12, w, h);
    CHECK(SUCCEEDED(ResetTo(w, h)), "reset");
    Render2DBridge::Resize(w, h);
    IdleFrames(3);
    const uint64_t alive0 = g_d12->Stats().texturesAlive;
    const size_t mirrors0 = Render2DBridge::MirroredCount();
    int ok = 0;
    ULONG refsMid = 0;
    for (int i = 0; i < 20; ++i) {
        if (i == 10) refsMid = Refs(g_real);
        CHECK(Render2DBridge::BeginFrame(0xFF000000), "frame %d", i);
        const int kind = i % 4;
        if (kind == 0) {
            // Preview open when Reset arrives (scene closed on the real device, so the
            // wrapper never saw the EndScene that would have copied it).
            g_wrap->BeginScene();
            D3DVIEWPORT9 vp = { 40, 40, 100, 80, 0, 1 }; g_wrap->SetViewport(&vp);
            D3DMATRIX id = {}; id._11 = id._22 = id._33 = id._44 = 1;
            g_wrap->SetTransform(D3DTS_WORLD, &id); g_wrap->SetTransform(D3DTS_VIEW, &id); g_wrap->SetTransform(D3DTS_PROJECTION, &id);
            FillState(g_wrap, false); g_wrap->SetFVF(D3DFVF_XYZ | D3DFVF_DIFFUSE);
            const V3 tri[3] = { { -1, -1, 0.5f, 0xFFFF0000 }, { 0, 1, 0.5f, 0xFFFF0000 }, { 1, -1, 0.5f, 0xFFFF0000 } };
            g_wrap->DrawPrimitiveUP(D3DPT_TRIANGLELIST, 1, tri, sizeof(V3));
            CHECK(Render2DBridge::PanelOpen(), "panel open before Reset");
            g_real->EndScene();
        } else if (kind == 1) {
            // A texture is the render target when Reset arrives.
            IDirect3DTexture9* rt = nullptr; IDirect3DSurface9* s = nullptr;
            if (SUCCEEDED(g_wrap->CreateTexture(64, 64, 1, D3DUSAGE_RENDERTARGET, D3DFMT_A8R8G8B8, D3DPOOL_DEFAULT, &rt, nullptr)) &&
                SUCCEEDED(rt->GetSurfaceLevel(0, &s))) {
                g_wrap->SetRenderTarget(0, s);
                CHECK(!Render2DBridge::Active(), "offscreen while the texture is bound");
            }
            if (s) s->Release();
            if (rt) rt->Release();                      // the device's binding is the last reference
        } else if (kind == 2) {
            // Render-target texture drawn through the bridge (mirrored), then released by the game.
            IDirect3DTexture9* rt = nullptr; IDirect3DSurface9* s = nullptr; IDirect3DSurface9* bb = nullptr;
            if (SUCCEEDED(g_wrap->CreateTexture(32, 32, 1, D3DUSAGE_RENDERTARGET, D3DFMT_A8R8G8B8, D3DPOOL_DEFAULT, &rt, nullptr)) &&
                SUCCEEDED(rt->GetSurfaceLevel(0, &s)) && SUCCEEDED(g_wrap->GetRenderTarget(0, &bb))) {
                g_wrap->SetRenderTarget(0, s);
                g_wrap->Clear(0, nullptr, D3DCLEAR_TARGET, 0xFF00C0FF, 1, 0);
                g_wrap->SetRenderTarget(0, bb);
                g_wrap->BeginScene();
                TexQuad(g_wrap, rt, 10, 10, 42, 42);
                g_wrap->EndScene();
            }
            if (bb) bb->Release();
            if (s) s->Release();
            if (rt) rt->Release();
        } // kind 3: plain frame
        if (kind >= 2) Scene(g_wrap, w, h, true);
        // kinds 0-2 Reset before EndFrame: the end-of-frame sweep has not yet dropped
        // the released render target's mirror (as with hundreds of mirrors in the client).
        w = (i & 1) ? 320 : 256; h = (i & 1) ? 200 : 160;
        SetClientSize(g_h12, w, h);
        HRESULT hr = S_OK;
        if (kind < 3) hr = ResetTo(w, h);
        Render2DBridge::EndFrame();
        if (kind == 3) hr = ResetTo(w, h);
        CHECK(SUCCEEDED(hr), "Reset %d (kind %d) through the wrapper (hr=0x%08lx)", i, kind, (unsigned long)hr);
        if (FAILED(hr)) continue;
        CHECK(Render2DBridge::Active(), "back on the back buffer after Reset %d", i);
        Render2DBridge::Resize(w, h);
        std::string where;
        const int bad = FrameParity(w, h, &where);
        CHECK(bad == 0, "parity after Reset %d: %d%s", i, bad, where.c_str());
        if (bad == 0) ++ok;
    }
    IdleFrames(4);
    const DeviceStats st = g_d12->Stats();
    CHECK(st.texturesAlive <= alive0 + 2, "D3D12 textures flat across Resets (%llu vs %llu)", (unsigned long long)st.texturesAlive, (unsigned long long)alive0);
    CHECK(Render2DBridge::MirroredCount() <= mirrors0 + 1, "no mirrors of released render targets kept (%zu vs %zu)", Render2DBridge::MirroredCount(), mirrors0);
    CHECK(Render2DBridge::GetInteropStats().panelSurfaces <= 2, "panel copy surfaces recreated, not accumulated (%zu)", Render2DBridge::GetInteropStats().panelSurfaces);
    // The bridge caches a few D3D9 objects (world readback, panel copy surfaces),
    // each holding a device reference; the count must be stable, not growing.
    CHECK(Refs(g_real) == refsMid, "real device references stable across Resets (%lu after 20, %lu after 10)", Refs(g_real), refsMid);
    CHECK(Refs(g_real) <= g_realRefsAtStart + 1 + Render2DBridge::GetInteropStats().d3d9Objects,
          "only the bridge's cached surfaces hold extra references (%lu, start %lu)", Refs(g_real), g_realRefsAtStart);
    CHECK(Validation() == 0, "no debug-layer errors");
    char n[128]; std::snprintf(n, sizeof(n), "20 Resets, %d frames with parity afterwards, textures alive %llu", ok, (unsigned long long)st.texturesAlive);
    g_note = n;
}

// Minimized with WM_SIZE (0x0) and minimized without it (the window is hidden but
// the client keeps drawing): DXGI reports the window occluded; the bridge must
// not spin or fail, and resume on restore.
void TestMinimizeAndOcclusion()
{
    SetClientSize(g_h12, 320, 200);
    CHECK(SUCCEEDED(ResetTo(320, 200)), "reset");
    Render2DBridge::Resize(320, 200);
    IdleFrames(2);

    ShowWindow(g_h12, SW_MINIMIZE); Pump();
    int drawn = 0, skipped = 0; bool sawOccluded = false;
    LARGE_INTEGER f, t0, t1; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&t0);
    for (int i = 0; i < 40; ++i) {
        if (Render2DBridge::BeginFrame(0xFF000000)) { Scene(g_wrap, 320, 200, true); Render2DBridge::EndFrame(); ++drawn; }
        else ++skipped;
        sawOccluded = sawOccluded || Render2DBridge::Device()->Occluded();
        CHECK(!Render2DBridge::NeedsRecovery(), "hidden window is not a device loss");
        Pump();
    }
    QueryPerformanceCounter(&t1);
    const double ms = 1000.0 * (double)(t1.QuadPart - t0.QuadPart) / (double)f.QuadPart;
    if (sawOccluded) {
        CHECK(skipped >= 35, "frames skipped while occluded (%d drawn, %d skipped)", drawn, skipped);
        CHECK(ms >= skipped * 10.0, "skipped frames yield instead of spinning (%.0f ms for %d)", ms, skipped);
    }
    ShowWindow(g_h12, SW_RESTORE); Pump();
    bool resumed = false;
    for (int i = 0; i < 20 && !resumed; ++i) { if (Render2DBridge::BeginFrame(0)) { Render2DBridge::EndFrame(); resumed = true; } Pump(); }
    CHECK(resumed, "frames resume after restore");
    std::string where;
    const int bad = FrameParity(320, 200, &where);
    CHECK(bad == 0, "parity after restore: %d%s", bad, where.c_str());

    Render2DBridge::Resize(0, 0);                       // minimized with WM_SIZE
    for (int i = 0; i < 10; ++i) CHECK(!Render2DBridge::BeginFrame(0), "no frames at 0x0");
    Render2DBridge::Resize(320, 200);
    const int bad2 = FrameParity(320, 200, &where);
    CHECK(bad2 == 0, "parity after 0x0 restore: %d%s", bad2, where.c_str());
    CHECK(Validation() == 0, "no debug-layer errors");
    char n[160];
    std::snprintf(n, sizeof(n), sawOccluded ? "occluded: %d skipped in %.0f ms (no spin), resumed with parity"
                                            : "DXGI did not report occlusion here (%d skipped, %.0f ms); resumed with parity", skipped, ms);
    g_note = n;
}

// Stand-in device that reports an occluded window for a number of frames, for
// machines where DXGI does not report occlusion on minimize (most windowed setups).
class OccludedDevice final : public IRenderDevice {
public:
    explicit OccludedDevice(IRenderDevice* d) : d_(d) {}
    int hiddenFrames = 0;
    Backend Kind() const override { return d_->Kind(); }
    const wchar_t* AdapterName() const override { return d_->AdapterName(); }
    bool ValidationActive() const override { return d_->ValidationActive(); }
    DeviceStatus Status() const override { return d_->Status(); }
    void Resize(uint32_t w, uint32_t h) override { d_->Resize(w, h); }
    uint32_t Width() const override { return d_->Width(); }
    uint32_t Height() const override { return d_->Height(); }
    bool BeginFrame(uint32_t c) override { if (hiddenFrames > 0) { --hiddenFrames; return false; } return d_->BeginFrame(c); }
    void DrawQuads(TextureHandle t, const Material2D& m, const Vertex2D* v, uint32_t n) override { d_->DrawQuads(t, m, v, n); }
    void DrawTriangles(TextureHandle t, const Material2D& m, const Vertex2D* v, uint32_t n) override { d_->DrawTriangles(t, m, v, n); }
    void DrawLines(TextureHandle t, const Material2D& m, const Vertex2D* v, uint32_t n) override { d_->DrawLines(t, m, v, n); }
    void SetClipRect(int x, int y, int w, int h) override { d_->SetClipRect(x, y, w, h); }
    void ResetClipRect() override { d_->ResetClipRect(); }
    DeviceStatus EndFrame(uint32_t* c, bool p) override { return d_->EndFrame(c, p); }
    TextureHandle CreateTexture(uint32_t w, uint32_t h, const uint32_t* px, uint32_t pitch) override { return d_->CreateTexture(w, h, px, pitch); }
    TextureHandle CreateTextureData(uint32_t w, uint32_t h, TextureFormat f, const void* d, uint32_t pitch) override { return d_->CreateTextureData(w, h, f, d, pitch); }
    bool UpdateTexture(TextureHandle t, uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint32_t* px, uint32_t pitch) override { return d_->UpdateTexture(t, x, y, w, h, px, pitch); }
    bool UpdateTextureData(TextureHandle t, uint32_t x, uint32_t y, uint32_t w, uint32_t h, const void* d, uint32_t pitch) override { return d_->UpdateTextureData(t, x, y, w, h, d, pitch); }
    bool UpdateTextureDataForFrame(TextureHandle t, uint32_t x, uint32_t y, uint32_t w, uint32_t h, const void* d, uint32_t pitch) override { return d_->UpdateTextureDataForFrame(t, x, y, w, h, d, pitch); }
    void DestroyTexture(TextureHandle t) override { d_->DestroyTexture(t); }
    bool Recover() override { return d_->Recover(); }
    bool SimulateDeviceLoss() override { return d_->SimulateDeviceLoss(); }
    const FrameStats& LastFrame() const override { return d_->LastFrame(); }
    DeviceStats Stats() const override { return d_->Stats(); }
    bool Occluded() const override { return hiddenFrames > 0; }
private:
    IRenderDevice* d_;
};

void TestOccludedThrottle()
{
    SetClientSize(g_h12, 320, 200);
    CHECK(SUCCEEDED(ResetTo(320, 200)), "reset");
    Render2DBridge::Resize(320, 200);
    IdleFrames(2);
    OccludedDevice occ(g_d12.get());
    Render2DBridge::Attach(&occ);
    occ.hiddenFrames = 20;
    LARGE_INTEGER f, t0, t1; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&t0);
    int skipped = 0;
    for (int i = 0; i < 20; ++i) if (!Render2DBridge::BeginFrame(0)) ++skipped;
    QueryPerformanceCounter(&t1);
    const double ms = 1000.0 * (double)(t1.QuadPart - t0.QuadPart) / (double)f.QuadPart;
    CHECK(skipped == 20, "frames skipped while occluded (%d)", skipped);
    CHECK(ms >= 20 * 10.0 && ms < 20 * 60.0, "about one refresh per skipped frame, no spin (%.0f ms for 20)", ms);
    std::string where;
    const int bad = FrameParity(320, 200, &where);
    CHECK(bad == 0, "parity once visible again: %d%s", bad, where.c_str());
    Render2DBridge::Attach(g_d12.get());
    char n[96]; std::snprintf(n, sizeof(n), "20 occluded frames skipped in %.0f ms, then parity", ms); g_note = n;
}

// The client creates, draws and frees textures every frame (item icons, chat
// images). 100 per frame for 50 frames = 5000 textures: mirrors must not pile up.
void TestMirrorChurn()
{
    SetClientSize(g_h12, 320, 200);
    CHECK(SUCCEEDED(ResetTo(320, 200)), "reset");
    Render2DBridge::Resize(320, 200);
    IdleFrames(3);
    const size_t base = Render2DBridge::MirroredCount();
    const uint64_t alive0 = g_d12->Stats().texturesAlive;
    size_t peak = 0;
    for (int frame = 0; frame < 50; ++frame) {
        CHECK(Render2DBridge::BeginFrame(0), "frame");
        std::vector<IDirect3DTexture9*> made;
        g_wrap->BeginScene();
        for (int i = 0; i < 100; ++i) {
            IDirect3DTexture9* t = MakeTex(g_wrap, 16, 16, (uint32_t)(frame * 100 + i));
            if (!t) continue;
            const float x = (float)(i % 20) * 16, y = (float)(i / 20) * 16;
            TexQuad(g_wrap, t, x, y, x + 16, y + 16);
            made.push_back(t);
        }
        g_wrap->EndScene();
        Render2DBridge::EndFrame();
        for (auto* t : made) t->Release();
        peak = std::max(peak, Render2DBridge::MirroredCount() - base);
    }
    IdleFrames(5);
    const size_t left = Render2DBridge::MirroredCount() - base;
    CHECK(peak <= 300, "mirror count bounded while churning (peak %zu)", peak);
    CHECK(left == 0, "every released texture's mirror dropped (%zu left)", left);
    CHECK(g_d12->Stats().texturesAlive <= alive0, "D3D12 textures back to baseline (%llu vs %llu)",
          (unsigned long long)g_d12->Stats().texturesAlive, (unsigned long long)alive0);
    CHECK(Validation() == 0, "no debug-layer errors");
    char n[128]; std::snprintf(n, sizeof(n), "5000 textures: peak %zu mirrors, %zu left after release", peak, left);
    g_note = n;
}

// Wrapper reference counting: QueryInterface/AddRef/Release on the wrapper never
// touch the real device's count; the real device is released exactly once.
void TestWrapperRefcount()
{
    IDirect3DDevice9* real = nullptr;
    HWND hw = MakeWindow(64, 64, false);
    if (!MakeD3D9(hw, 64, 64, &real, nullptr)) { g_note = "not tested: no second D3D9 device"; DestroyWindow(hw); return; }
    const ULONG before = Refs(real);                   // 1: ours
    real->AddRef();                                    // the reference the wrapper takes over
    IDirect3DDevice9* w = Render2DBridge::WrapDevice(real);
    IDirect3DDevice9* q = nullptr;
    w->QueryInterface(__uuidof(IDirect3DDevice9), (void**)&q);
    CHECK(q == w, "QueryInterface returns the wrapper");
    w->AddRef();
    CHECK(Refs(real) == before + 1, "wrapper AddRef/QI do not touch the real device (%lu)", Refs(real));
    q->Release(); w->Release();
    CHECK(w->Release() == 0, "wrapper freed on its last Release");
    CHECK(Refs(real) == before, "the real device lost exactly the reference the wrapper held (%lu vs %lu)", Refs(real), before);
    CHECK(real->Release() == 0, "real device destroyed");
    DestroyWindow(hw);
}

// Shutdown in both orders, with mirrors, panel surfaces and the world copy alive.
// The client calls Render2DBridge::Stop first (Cleanup3DEnvironment), but a crash
// handler or a failed Reset can release the device first.
void ShutdownCase(bool bridgeFirst, bool* ok)
{
    *ok = false;
    HWND h9 = MakeWindow(160, 120, false), h12 = MakeWindow(160, 120, true);
    IDirect3DDevice9* real = nullptr;
    if (!MakeD3D9(h9, 160, 120, &real, nullptr)) { DestroyWindow(h9); DestroyWindow(h12); return; }
    ClientState(real);
    real->AddRef();
    IDirect3DDevice9* wrap = Render2DBridge::WrapDevice(real);   // real: ours + the wrapper's
    std::unique_ptr<IRenderDevice> d12 = MakeD12(h12, 160, 120);
    if (!d12) { wrap->Release(); real->Release(); DestroyWindow(h9); DestroyWindow(h12); return; }
    Render2DBridge::Attach(d12.get());
    IDirect3DTexture9* tex = MakeTex(wrap, 32, 32, 7);
    IDirect3DDevice9* saveWrap = g_wrap; IDirect3DDevice9* saveReal = g_real; IDirect3DTexture9* saveTex = g_tex;
    g_wrap = wrap; g_real = real; g_tex = tex;
    for (int i = 0; i < 2; ++i) if (Render2DBridge::BeginFrame(0)) { Scene(wrap, 160, 120, true); Render2DBridge::EndFrame(); }
    g_wrap = saveWrap; g_real = saveReal; g_tex = saveTex;
    const bool held = Render2DBridge::MirroredCount() > 0 && Render2DBridge::GetInteropStats().panelSurfaces > 0;
    tex->Release();                                     // the bridge's mirror keeps it alive
    if (bridgeFirst) {
        Render2DBridge::Attach(nullptr);                // Stop(): mirrors and panel surfaces released
        d12.reset();
        wrap->Release();
    } else {
        wrap->Release();                                // the device goes first
        Render2DBridge::Attach(nullptr);
        d12.reset();
    }
    *ok = held && real->Release() == 0;                 // nothing else still holds the device
    DestroyWindow(h9); DestroyWindow(h12);
}

void TestShutdownOrder()
{
    bool a = false, b = false;
    ShutdownCase(true, &a);
    CHECK(a, "bridge stopped first: device fully released");
    ShutdownCase(false, &b);
    CHECK(b, "device released first: bridge stops cleanly and the device is then fully released");
    g_note = "both orders, with mirrors and panel surfaces alive";
    Render2DBridge::Attach(g_d12.get());                // back to the suite's device
}

bool Setup()
{
    g_h9 = MakeWindow(320, 200, false); g_h12 = MakeWindow(320, 200, true);
    g_d3d = Direct3DCreate9(D3D_SDK_VERSION);
    if (!g_d3d || !MakeD3D9(g_h9, 320, 200, &g_real, &g_pp)) return false;
    ClientState(g_real);
    g_realRefsAtStart = Refs(g_real);
    g_real->AddRef();                                   // the reference the wrapper takes over
    g_wrap = Render2DBridge::WrapDevice(g_real);
    g_d12 = MakeD12(g_h12, 320, 200);
    if (!g_d12) return false;
    Render2DBridge::Attach(g_d12.get());
    g_tex = MakeTex(g_real, 32, 32, 0);
    g_realRefsAtStart = Refs(g_real);                   // ours + the wrapper's + the texture's
    return g_tex != nullptr;
}

void Teardown()
{
    Render2DBridge::Attach(nullptr);
    g_d12.reset();
    if (g_tex) g_tex->Release();
    if (g_wrap) g_wrap->Release();
    if (g_real) g_real->Release();
    if (g_d3d) g_d3d->Release();
    DestroyWindow(g_h9); DestroyWindow(g_h12);
}

void Run(const char* name, void (*fn)())
{
    g_failed = false; g_note.clear();
    std::printf("  %-30s ", name); std::fflush(stdout);
    fn();
    std::printf("%s%s%s\n", g_failed ? "FAIL" : "PASS", g_note.empty() ? "" : "  ", g_note.c_str());
    g_results.push_back({ name, g_failed ? "fail" : "pass", g_note });
}

} // namespace

int wmain(int argc, wchar_t** argv)
{
    const wchar_t* json = nullptr;
    for (int i = 1; i < argc; ++i) {
        if (!wcscmp(argv[i], L"--warp")) g_warp = true;
        else if (!wcscmp(argv[i], L"--json") && i + 1 < argc) json = argv[++i];
    }
    SetProcessDPIAware();
    std::printf("Render2DBridge lifecycle tests (%d-bit, D3D12 %s)\n", (int)(sizeof(void*) * 8), g_warp ? "WARP" : "hardware");
    if (!Setup()) { std::printf("setup failed\n"); Teardown(); return 2; }
    std::printf("  debug layer: %s\n", g_d12->ValidationActive() ? "on" : "not installed");
    Run("lifecycle.resize_loop_50", TestResizeLoop);
    Run("lifecycle.resize_deferred", TestResizeDeferred);
    Run("lifecycle.reset_loop_20", TestResetLoop);
    Run("lifecycle.minimize_occlusion", TestMinimizeAndOcclusion);
    Run("lifecycle.occluded_throttle", TestOccludedThrottle);
    Run("lifecycle.mirror_churn_5000", TestMirrorChurn);
    Run("lifecycle.wrapper_refcount", TestWrapperRefcount);
    Run("lifecycle.shutdown_order", TestShutdownOrder);
    const uint64_t vmsg = Validation();
    Teardown();
    int passed = 0, failed = 0;
    for (auto& r : g_results) (r.status == "pass" ? passed : failed)++;
    std::printf("\n%d tests passed, %d failed (%d checks, %d failed), debug-layer errors %llu\n", passed, failed, g_checks, g_failures,
                (unsigned long long)vmsg);
    if (json) {
        FILE* f = nullptr;
        if (!_wfopen_s(&f, json, L"w") && f) {
            std::fprintf(f, "{\n  \"bits\": %d,\n  \"adapter\": \"%s\",\n  \"tests\": [\n", (int)(sizeof(void*) * 8), g_warp ? "warp" : "hardware");
            for (size_t i = 0; i < g_results.size(); ++i)
                std::fprintf(f, "    {\"name\": \"%s\", \"status\": \"%s\", \"note\": \"%s\"}%s\n", g_results[i].name.c_str(),
                             g_results[i].status.c_str(), g_results[i].note.c_str(), i + 1 < g_results.size() ? "," : "");
            std::fprintf(f, "  ],\n  \"passed\": %d, \"failed\": %d\n}\n", passed, failed);
            fclose(f);
        }
    }
    return failed ? 1 : 0;
}
