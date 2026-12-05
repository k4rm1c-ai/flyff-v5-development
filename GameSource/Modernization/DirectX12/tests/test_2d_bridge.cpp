// Render2DBridge tests: each case renders once with real Direct3D 9 using the
// exact state recipe of the corresponding _Common/2DRender.cpp function
// (the reference), and once through Render2DBridge onto Direct3D 12 using
// textures mirrored from the same Direct3D 9 objects. Pixels must match.
//
//   test_2d_bridge.exe [--json results.json]
//
// Explicit checks (valid in Release). Exit code 0 = all passed.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <d3d9.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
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

// FlyFF vertex layouts (_Common/2DRender.h)
struct DRAWVERTEX { float x, y, z, rhw; DWORD color; };
struct TEXTUREVERTEX { float x, y, z, rhw, u, v; };
struct TEXTUREVERTEX2 { float x, y, z, rhw; DWORD color; float u, v; };
const DWORD FVF_DRAW = D3DFVF_XYZRHW | D3DFVF_DIFFUSE;
const DWORD FVF_TEX = D3DFVF_XYZRHW | D3DFVF_TEX1;
const DWORD FVF_TEX2 = D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1;

const UINT W = 256, H = 160;
IDirect3D9* g_d3d = nullptr;
D3DPRESENT_PARAMETERS g_pp = {};
IDirect3DDevice9* g_dev = nullptr;
HWND g_h9 = nullptr, g_h12 = nullptr;
std::unique_ptr<IRenderDevice> g_d12;

HWND MakeWindow()
{
    static bool reg = false;
    if (!reg) {
        WNDCLASSW wc = {}; wc.lpfnWndProc = DefWindowProcW; wc.hInstance = GetModuleHandleW(nullptr);
        wc.lpszClassName = L"Flyff2DBridgeTest"; RegisterClassW(&wc); reg = true;
    }
    RECT r = { 0, 0, (LONG)W, (LONG)H };
    AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    return CreateWindowW(L"Flyff2DBridgeTest", L"2D bridge test", WS_OVERLAPPEDWINDOW, 50, 50, r.right - r.left, r.bottom - r.top,
                         nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
}

bool Setup()
{
    g_h9 = MakeWindow(); g_h12 = MakeWindow();
    g_d3d = Direct3DCreate9(D3D_SDK_VERSION);
    if (!g_d3d) return false;
    D3DPRESENT_PARAMETERS pp = {};
    pp.Windowed = TRUE; pp.SwapEffect = D3DSWAPEFFECT_DISCARD;
    // DirectX 12 mode gives the hidden device an alpha channel (d3dapp.cpp) for 3D previews.
    pp.BackBufferFormat = SUCCEEDED(g_d3d->CheckDeviceType(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, D3DFMT_X8R8G8B8, D3DFMT_A8R8G8B8, TRUE))
                          ? D3DFMT_A8R8G8B8 : D3DFMT_X8R8G8B8;
    pp.BackBufferWidth = W; pp.BackBufferHeight = H; pp.hDeviceWindow = g_h9;
    pp.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;
    g_pp = pp;
    if (FAILED(g_d3d->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, g_h9, D3DCREATE_HARDWARE_VERTEXPROCESSING | D3DCREATE_FPU_PRESERVE, &pp, &g_dev)))
        return false;
    // Same global state the client sets before UI painting (CWndBase::PaintRoot, CNeuzApp).
    g_dev->SetRenderState(D3DRS_LIGHTING, FALSE);
    g_dev->SetRenderState(D3DRS_ZENABLE, FALSE);
    g_dev->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    g_dev->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    CreateOptions o; o.window = g_h12; o.width = W; o.height = H; o.syncInterval = 0;
    g_d12 = CreateDevice(Backend::D3D12, o);
    if (!g_d12) return false;
    Render2DBridge::Attach(g_d12.get());
    return true;
}

void Teardown()
{
    Render2DBridge::Attach(nullptr);
    g_d12.reset();
    if (g_dev) g_dev->Release();
    if (g_d3d) g_d3d->Release();
    DestroyWindow(g_h9); DestroyWindow(g_h12);
}

// ---- reference (Direct3D 9) side -----------------------------------------
void Begin9(DWORD clear)
{
    g_dev->Clear(0, nullptr, D3DCLEAR_TARGET, clear, 1, 0);
    g_dev->BeginScene();
    D3DVIEWPORT9 vp = { 0, 0, W, H, 0, 1 };
    g_dev->SetViewport(&vp);
}

std::vector<uint32_t> End9()
{
    g_dev->EndScene();
    std::vector<uint32_t> px(W * H);
    IDirect3DSurface9 *rt = nullptr, *sys = nullptr;
    g_dev->GetRenderTarget(0, &rt);
    D3DSURFACE_DESC rd = {}; if (rt) rt->GetDesc(&rd);
    g_dev->CreateOffscreenPlainSurface(W, H, rd.Format, D3DPOOL_SYSTEMMEM, &sys, nullptr);
    D3DLOCKED_RECT lr;
    if (rt && sys && SUCCEEDED(g_dev->GetRenderTargetData(rt, sys)) && SUCCEEDED(sys->LockRect(&lr, nullptr, D3DLOCK_READONLY))) {
        for (UINT y = 0; y < H; ++y) std::memcpy(&px[y * W], (uint8_t*)lr.pBits + y * lr.Pitch, W * 4);
        sys->UnlockRect();
    }
    if (sys) sys->Release();
    if (rt) rt->Release();
    g_dev->Present(nullptr, nullptr, nullptr, nullptr);
    return px;
}

// C2DRender::RenderTexture / RenderTextureEx state recipe, verbatim.
void Recipe9_RenderTexture(IDirect3DTexture9* t, DWORD alpha)
{
    g_dev->SetSamplerState(0, D3DSAMP_ADDRESSU, 1);
    g_dev->SetSamplerState(0, D3DSAMP_ADDRESSV, 1);
    g_dev->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
    g_dev->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
    g_dev->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    g_dev->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    g_dev->SetRenderState(D3DRS_TEXTUREFACTOR, D3DCOLOR_ARGB(alpha, 0, 0, 0));
    g_dev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    g_dev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    g_dev->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
    g_dev->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    g_dev->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_TFACTOR);
    g_dev->SetVertexShader(nullptr);
    g_dev->SetTexture(0, t);
    g_dev->SetFVF(FVF_TEX);
}

// C2DRender::RenderTexture2 / RenderTextureColor: texture modulated by diffuse.
void Recipe9_RenderTexture2(IDirect3DTexture9* t)
{
    g_dev->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
    g_dev->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
    g_dev->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    g_dev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    g_dev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    g_dev->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
    g_dev->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
    g_dev->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    g_dev->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
    g_dev->SetTexture(0, t);
    g_dev->SetFVF(FVF_TEX2);
}

// C2DRender::RenderFillRect: blend only when a corner is translucent; alpha
// modulate(texture, diffuse); colour op left as the stage default (MODULATE).
void Recipe9_FillRect(bool translucent)
{
    g_dev->SetRenderState(D3DRS_ALPHABLENDENABLE, translucent ? TRUE : FALSE);
    g_dev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    g_dev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    g_dev->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
    g_dev->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
    g_dev->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    g_dev->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
    g_dev->SetTexture(0, nullptr);
    g_dev->SetFVF(FVF_DRAW);
}

// ---- helpers ----------------------------------------------------------------
std::vector<uint32_t> Frame12(void (*draw)())
{
    std::vector<uint32_t> px(W * H);
    if (!Render2DBridge::BeginFrame(0xFF203040)) return std::vector<uint32_t>();
    draw();
    Render2DBridge::EndFrame((DWORD*)px.data());
    return px;
}

int Channel(uint32_t c, int s) { return (int)((c >> s) & 255); }

int Compare(const std::vector<uint32_t>& a, const std::vector<uint32_t>& b, int tol, int* worst, std::string* where)
{
    int bad = 0; *worst = 0;
    if (a.size() != b.size()) return -1;
    for (size_t i = 0; i < a.size(); ++i) {
        int m = 0;
        for (int s = 0; s <= 16; s += 8) m = std::max(m, std::abs(Channel(a[i], s) - Channel(b[i], s)));
        *worst = std::max(*worst, m);
        if (m > tol) {
            if (!bad) { char t[96]; std::snprintf(t, sizeof(t), " first at (%zu,%zu) d3d9=%08X d3d12=%08X", i % W, i / W, a[i], b[i]); *where = t; }
            ++bad;
        }
    }
    return bad;
}

void ExpectParity(const std::vector<uint32_t>& a, const std::vector<uint32_t>& b, int tol, const char* what)
{
    int worst = 0; std::string where;
    const int bad = Compare(a, b, tol, &worst, &where);
    char note[200]; std::snprintf(note, sizeof(note), "%s: %d px differ by >%d (max %d)%s", what, bad, tol, worst, where.c_str());
    g_note = note;
    CHECK(!b.empty() && bad == 0, "%s", note);
}

IDirect3DTexture9* MakeTex9(UINT w, UINT h, D3DFORMAT f, D3DPOOL pool = D3DPOOL_MANAGED)
{
    IDirect3DTexture9* t = nullptr;
    if (FAILED(g_dev->CreateTexture(w, h, 1, 0, f, pool, &t, nullptr))) return nullptr;
    D3DLOCKED_RECT lr;
    if (SUCCEEDED(t->LockRect(0, &lr, nullptr, 0))) {
        for (UINT y = 0; y < h; ++y) {
            uint8_t* row = (uint8_t*)lr.pBits + y * lr.Pitch;
            for (UINT x = 0; x < w; ++x) {
                const UINT i = y * w + x;
                if (f == D3DFMT_A1R5G5B5) {   // what D3DX + colour key produces: 1-bit alpha
                    const uint16_t v = (uint16_t)(((x + y) % 5 ? 0x8000 : 0) | ((i * 3 & 31) << 10) | ((i * 7 & 31) << 5) | (31 - (i & 31)));
                    std::memcpy(row + x * 2, &v, 2);
                } else if (f == D3DFMT_A8R8G8B8) {
                    const uint32_t v = (uint32_t)((i * 29) & 255) << 24 | (uint32_t)(x * 8) << 16 | (uint32_t)(y * 8) << 8 | (uint32_t)(i & 255);
                    std::memcpy(row + x * 4, &v, 4);
                }
            }
        }
        t->UnlockRect(0);
    }
    return t;
}

void TexQuad(TEXTUREVERTEX* v, float l, float t, float r, float b)
{
    // SetTextureVertex subtracts 0.5 from positions.
    v[0] = { l - 0.5f, t - 0.5f, 0, 1, 0, 0 }; v[1] = { r - 0.5f, t - 0.5f, 0, 1, 1, 0 };
    v[2] = { l - 0.5f, b - 0.5f, 0, 1, 0, 1 }; v[3] = { r - 0.5f, b - 0.5f, 0, 1, 1, 1 };
}

void TexQuad2(TEXTUREVERTEX2* v, float l, float t, float r, float b, DWORD c)
{
    v[0] = { l - 0.5f, t - 0.5f, 0, 1, c, 0, 0 }; v[1] = { r - 0.5f, t - 0.5f, 0, 1, c, 1, 0 };
    v[2] = { l - 0.5f, b - 0.5f, 0, 1, c, 0, 1 }; v[3] = { r - 0.5f, b - 0.5f, 0, 1, c, 1, 1 };
}

void FillVerts(DRAWVERTEX* v, float l, float t, float r, float b, DWORD lt, DWORD rt, DWORD lb, DWORD rb)
{
    // ResizeFillRectVB: integer corners, no -0.5.
    v[0] = { l, t, 0, 1, lt }; v[1] = { r, t, 0, 1, rt }; v[2] = { l, b, 0, 1, lb }; v[3] = { r, b, 0, 1, rb };
}

// ---- cases -------------------------------------------------------------------
IDirect3DTexture9 *g_t1555 = nullptr, *g_t8888 = nullptr;

void Draw9_Textures()
{
    TEXTUREVERTEX v[4];
    Recipe9_RenderTexture(g_t1555, 255); TexQuad(v, 10, 10, 42, 42);   // 1:1
    g_dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, v, sizeof(TEXTUREVERTEX));
    Recipe9_RenderTexture(g_t1555, 128); TexQuad(v, 50, 10, 98, 58);   // scaled 1.5x, half alpha
    g_dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, v, sizeof(TEXTUREVERTEX));
    Recipe9_RenderTexture(g_t8888, 200); TexQuad(v, 110, 10, 142, 42);
    g_dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, v, sizeof(TEXTUREVERTEX));
    TEXTUREVERTEX2 v2[4];
    Recipe9_RenderTexture2(g_t8888); TexQuad2(v2, 150, 10, 198, 58, 0xC080FF40);
    g_dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, v2, sizeof(TEXTUREVERTEX2));
    Recipe9_RenderTexture2(g_t1555); TexQuad2(v2, 205, 10, 237, 42, 0xFFFFFFFF);
    g_dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, v2, sizeof(TEXTUREVERTEX2));
}

void Draw12_Textures()
{
    using namespace Render2DBridge;
    TEXTUREVERTEX v[4];
    TexQuad(v, 10, 10, 42, 42);   Draw(g_t1555, TextureTimesFactorAlpha(255), D3DPT_TRIANGLESTRIP, 2, v, sizeof(v[0]), FVF_TEX);
    TexQuad(v, 50, 10, 98, 58);   Draw(g_t1555, TextureTimesFactorAlpha(128), D3DPT_TRIANGLESTRIP, 2, v, sizeof(v[0]), FVF_TEX);
    TexQuad(v, 110, 10, 142, 42); Draw(g_t8888, TextureTimesFactorAlpha(200), D3DPT_TRIANGLESTRIP, 2, v, sizeof(v[0]), FVF_TEX);
    TEXTUREVERTEX2 v2[4];
    TexQuad2(v2, 150, 10, 198, 58, 0xC080FF40); Draw(g_t8888, TextureTimesDiffuse(), D3DPT_TRIANGLESTRIP, 2, v2, sizeof(v2[0]), FVF_TEX2);
    TexQuad2(v2, 205, 10, 237, 42, 0xFFFFFFFF); Draw(g_t1555, TextureTimesDiffuse(), D3DPT_TRIANGLESTRIP, 2, v2, sizeof(v2[0]), FVF_TEX2);
}

void Draw9_Shapes()
{
    DRAWVERTEX v[5];
    Recipe9_FillRect(false); FillVerts(v, 10, 70, 60, 100, 0xFFFF0000, 0xFF00FF00, 0xFF0000FF, 0xFFFFFFFF);   // gradient
    g_dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, v, sizeof(DRAWVERTEX));
    Recipe9_FillRect(true); FillVerts(v, 40, 85, 90, 120, 0x80FFFF00, 0x80FFFF00, 0x40FF00FF, 0x40FF00FF);  // translucent
    g_dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, v, sizeof(DRAWVERTEX));
    // RenderRect: 5-point line strip; RenderLine: line list; RenderFillTriangle: triangle list
    Recipe9_FillRect(true);
    DRAWVERTEX r[5] = { { 100, 70, 0, 1, 0xFFFFFFFF }, { 150, 70, 0, 1, 0xFFFFFFFF }, { 150, 110, 0, 1, 0xFFFFFFFF },
                        { 100, 110, 0, 1, 0xFFFFFFFF }, { 100, 70, 0, 1, 0xFFFFFFFF } };
    g_dev->DrawPrimitiveUP(D3DPT_LINESTRIP, 4, r, sizeof(DRAWVERTEX));
    DRAWVERTEX l[2] = { { 160, 70, 0, 1, 0xFF00FFFF }, { 230, 120, 0, 1, 0xFFFF8000 } };
    g_dev->DrawPrimitiveUP(D3DPT_LINELIST, 1, l, sizeof(DRAWVERTEX));
    DRAWVERTEX t[3] = { { 170, 130, 0, 1, 0xFFFF0000 }, { 240, 150, 0, 1, 0xFF00FF00 }, { 180, 155, 0, 1, 0xC00000FF } };
    g_dev->DrawPrimitiveUP(D3DPT_TRIANGLELIST, 1, t, sizeof(DRAWVERTEX));
    // Clipped by viewport (child window clipping)
    D3DVIEWPORT9 vp = { 20, 125, 60, 25, 0, 1 };
    g_dev->SetViewport(&vp);
    Recipe9_FillRect(false); FillVerts(v, 0, 0, 255, 159, 0xFF8040C0, 0xFF8040C0, 0xFF8040C0, 0xFF8040C0);
    g_dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, v, sizeof(DRAWVERTEX));
    D3DVIEWPORT9 full = { 0, 0, W, H, 0, 1 };
    g_dev->SetViewport(&full);
}

void Draw12_Shapes()
{
    using namespace Render2DBridge;
    DRAWVERTEX v[5];
    FillVerts(v, 10, 70, 60, 100, 0xFFFF0000, 0xFF00FF00, 0xFF0000FF, 0xFFFFFFFF);
    Draw(nullptr, VertexColour(false), D3DPT_TRIANGLESTRIP, 2, v, sizeof(v[0]), FVF_DRAW);
    FillVerts(v, 40, 85, 90, 120, 0x80FFFF00, 0x80FFFF00, 0x40FF00FF, 0x40FF00FF);
    Draw(nullptr, VertexColour(true), D3DPT_TRIANGLESTRIP, 2, v, sizeof(v[0]), FVF_DRAW);
    DRAWVERTEX r[5] = { { 100, 70, 0, 1, 0xFFFFFFFF }, { 150, 70, 0, 1, 0xFFFFFFFF }, { 150, 110, 0, 1, 0xFFFFFFFF },
                        { 100, 110, 0, 1, 0xFFFFFFFF }, { 100, 70, 0, 1, 0xFFFFFFFF } };
    Draw(nullptr, VertexColour(true), D3DPT_LINESTRIP, 4, r, sizeof(r[0]), FVF_DRAW);
    DRAWVERTEX l[2] = { { 160, 70, 0, 1, 0xFF00FFFF }, { 230, 120, 0, 1, 0xFFFF8000 } };
    Draw(nullptr, VertexColour(true), D3DPT_LINELIST, 1, l, sizeof(l[0]), FVF_DRAW);
    DRAWVERTEX t[3] = { { 170, 130, 0, 1, 0xFFFF0000 }, { 240, 150, 0, 1, 0xFF00FF00 }, { 180, 155, 0, 1, 0xC00000FF } };
    Draw(nullptr, VertexColour(true), D3DPT_TRIANGLELIST, 1, t, sizeof(t[0]), FVF_DRAW);
    D3DVIEWPORT9 vp = { 20, 125, 60, 25, 0, 1 };
    SetClip(vp);
    FillVerts(v, 0, 0, 255, 159, 0xFF8040C0, 0xFF8040C0, 0xFF8040C0, 0xFF8040C0);
    Draw(nullptr, VertexColour(false), D3DPT_TRIANGLESTRIP, 2, v, sizeof(v[0]), FVF_DRAW);
    ResetClip();
}

void TestTextures()
{
    Begin9(0xFF203040); Draw9_Textures(); auto a = End9();
    auto b = Frame12(Draw12_Textures);
    ExpectParity(a, b, 1, "RenderTexture/Ex (A1R5G5B5 + A8R8G8B8, factor alpha 255/128/200) + RenderTexture2 (diffuse)");
}

void TestShapes()
{
    Begin9(0xFF203040); Draw9_Shapes(); auto a = End9();
    auto b = Frame12(Draw12_Shapes);
    ExpectParity(a, b, 1, "FillRect (opaque gradient, translucent), RenderRect strip, RenderLine, FillTriangle, viewport clip");
}

void Draw12_One() { TEXTUREVERTEX v[4]; TexQuad(v, 10, 10, 42, 42); Render2DBridge::Draw(g_t8888, Render2DBridge::TextureTimesFactorAlpha(255), D3DPT_TRIANGLESTRIP, 2, v, sizeof(v[0]), FVF_TEX); }

void TestInvalidate()
{
    auto before = Frame12(Draw12_One);
    // Rewrite the D3D9 texture (as CD3DFont does for its glyph cache), then invalidate.
    D3DLOCKED_RECT lr;
    if (SUCCEEDED(g_t8888->LockRect(0, &lr, nullptr, 0))) {
        for (UINT y = 0; y < 32; ++y) for (UINT x = 0; x < 32; ++x) ((uint32_t*)((uint8_t*)lr.pBits + y * lr.Pitch))[x] = 0xFF00FF00;
        g_t8888->UnlockRect(0);
    }
    auto stale = Frame12(Draw12_One);
    Render2DBridge::Invalidate(g_t8888);
    auto after = Frame12(Draw12_One);
    const uint32_t s = stale.empty() ? 0 : stale[26 * W + 26], n = after.empty() ? 0 : after[26 * W + 26];
    CHECK(!before.empty() && stale == before, "without Invalidate the cached mirror is used");
    CHECK((n & 0xFFFFFF) == 0x00FF00, "after Invalidate the new contents draw (got %08X, stale %08X)", n, s);
    char note[96]; std::snprintf(note, sizeof(note), "stale=%08X after Invalidate=%08X", s, n); g_note = note;
}

void TestEviction()
{
    const size_t base = Render2DBridge::MirroredCount();
    std::vector<IDirect3DTexture9*> made;
    for (int i = 0; i < 50; ++i) made.push_back(MakeTex9(16, 16, D3DFMT_A1R5G5B5));
    Render2DBridge::BeginFrame(0);
    TEXTUREVERTEX v[4]; TexQuad(v, 0, 0, 16, 16);
    for (auto* t : made) Render2DBridge::Draw(t, Render2DBridge::TextureTimesFactorAlpha(255), D3DPT_TRIANGLESTRIP, 2, v, sizeof(v[0]), FVF_TEX);
    Render2DBridge::EndFrame();
    CHECK(Render2DBridge::MirroredCount() == base + 50, "50 mirrors (got %zu)", Render2DBridge::MirroredCount() - base);
    for (int i = 0; i < 25; ++i) made[i]->Release();     // the game frees half of them
    Render2DBridge::ReleaseUnused(1000);
    CHECK(Render2DBridge::MirroredCount() == base + 25, "freed textures evicted (left %zu)", Render2DBridge::MirroredCount() - base);
    for (int i = 25; i < 50; ++i) made[i]->Release();
    Render2DBridge::ReleaseUnused(1000);
    CHECK(Render2DBridge::MirroredCount() == base, "all evicted");
    for (int i = 0; i < 3; ++i) { Render2DBridge::BeginFrame(0); Render2DBridge::EndFrame(); }
    CHECK(g_d12->Stats().deferredReleasesPending == 0, "D3D12 resources released");
    char note[64]; std::snprintf(note, sizeof(note), "50 mirrored, evicted as released"); g_note = note;
}

void TestSelection()
{
    char path[MAX_PATH]; GetTempPathA(MAX_PATH, path);
    std::string ini = std::string(path) + "flyff-bridge-test.ini";
    CHECK(!Render2DBridge::RequestedD3D12("Neuz.exe sunkist", nullptr), "default is D3D9");
    CHECK(Render2DBridge::RequestedD3D12("Neuz.exe sunkist -Renderer=D3D12", nullptr), "command line switch");
    FILE* f = nullptr; fopen_s(&f, ini.c_str(), "wb"); if (f) { std::fputs("[Option]\r\nRenderer = d3d12\r\n", f); fclose(f); }
    CHECK(Render2DBridge::RequestedD3D12("Neuz.exe", ini.c_str()), "neuz.ini switch");
    CHECK(!Render2DBridge::RequestedD3D12("Neuz.exe -renderer=d3d9", ini.c_str()), "command line d3d9 overrides ini");
    DeleteFileA(ini.c_str());
}

// World interop: a D3D9 section (the world window) followed by bridged UI.
bool g_activeInSection = true;
void WorldOnD3D9()
{
    Render2DBridge::BeginD3D9Section();
    g_activeInSection = Render2DBridge::Active();
    g_dev->Clear(0, nullptr, D3DCLEAR_TARGET, 0xFF305070, 1, 0);   // CWndWorld::OnEraseBkgnd clears the whole target
    g_dev->BeginScene();                                             // the composite is taken mid-scene, as in the client
    D3DVIEWPORT9 vp = { 0, 0, W, H, 0, 1 };
    g_dev->SetViewport(&vp);
    Draw9_Shapes();
    Render2DBridge::EndD3D9Section(g_dev);
}
void Draw12_WorldThenUi() { WorldOnD3D9(); Draw12_Textures(); }
void Draw12_WorldOnly() { WorldOnD3D9(); }

void TestWorldComposite()
{
    const unsigned long long before = Render2DBridge::GetComposeStats().frames;
    Begin9(0xFF305070); Draw9_Shapes(); Draw9_Textures(); auto a = End9();
    auto b = Frame12(Draw12_WorldThenUi);
    g_dev->EndScene(); g_dev->Present(nullptr, nullptr, nullptr, nullptr);
    CHECK(!g_activeInSection, "Active() is false inside a D3D9 section");
    CHECK(Render2DBridge::Active(), "Active() again after the section");
    ExpectParity(a, b, 1, "world on D3D9 composited beneath bridged UI");
    const std::string note = g_note;

    Begin9(0xFF305070); Draw9_Shapes(); auto c = End9();
    auto d = Frame12(Draw12_WorldOnly);   // no 2D draw after the section: composited at EndFrame
    g_dev->EndScene(); g_dev->Present(nullptr, nullptr, nullptr, nullptr);
    ExpectParity(c, d, 1, "world only (composited at EndFrame)");
    const Render2DBridge::ComposeStats st = Render2DBridge::GetComposeStats();
    CHECK(st.frames == before + 2, "one composite per frame (got %llu)", st.frames - before);

    (void)Frame12(Draw12_Textures);       // no section: no composite, no readback
    CHECK(Render2DBridge::GetComposeStats().frames == before + 2, "frames without a section are not composited");
    char t[160]; std::snprintf(t, sizeof(t), "%s; EndFrame case ok; %.2f ms per composite (%ux%u)", note.c_str(), st.lastMs, W, H);
    g_note = t;
}

// Cost of the per-frame composite at the client's default 1024x768 (readback + upload + draw).
void TestCompositeCost1024()
{
    const UINT w = 1024, h = 768;
    RECT rc = { 0, 0, (LONG)w, (LONG)h }; AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);
    HWND h9 = CreateWindowW(L"Flyff2DBridgeTest", L"cost9", WS_OVERLAPPEDWINDOW, 0, 0, rc.right - rc.left, rc.bottom - rc.top, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
    HWND h12 = CreateWindowW(L"Flyff2DBridgeTest", L"cost12", WS_OVERLAPPEDWINDOW, 0, 0, rc.right - rc.left, rc.bottom - rc.top, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
    D3DPRESENT_PARAMETERS pp = {};
    pp.Windowed = TRUE; pp.SwapEffect = D3DSWAPEFFECT_DISCARD; pp.BackBufferFormat = D3DFMT_X8R8G8B8;
    pp.BackBufferWidth = w; pp.BackBufferHeight = h; pp.hDeviceWindow = h9; pp.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;
    IDirect3DDevice9* dev = nullptr;
    g_d3d->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, h9, D3DCREATE_HARDWARE_VERTEXPROCESSING | D3DCREATE_FPU_PRESERVE, &pp, &dev);
    CreateOptions o; o.window = h12; o.width = w; o.height = h; o.syncInterval = 0;
    std::unique_ptr<IRenderDevice> d12 = CreateDevice(Backend::D3D12, o);
    CHECK(dev && d12, "1024x768 devices");
    if (dev && d12) {
        Render2DBridge::Attach(d12.get());
        const int frames = 120;
        double total = 0, worst = 0;
        for (int i = 0; i < frames; ++i) {
            Render2DBridge::BeginFrame(0xFF000000);
            Render2DBridge::BeginD3D9Section();
            dev->Clear(0, nullptr, D3DCLEAR_TARGET, 0xFF000000 | (DWORD)(i * 2), 1, 0);
            dev->BeginScene();
            Render2DBridge::EndD3D9Section(dev);
            Render2DBridge::EndFrame();
            dev->EndScene(); dev->Present(nullptr, nullptr, nullptr, nullptr);
            const double ms = Render2DBridge::GetComposeStats().lastMs;
            if (i >= 10) { total += ms; worst = std::max(worst, ms); }
        }
        const double avg = total / (frames - 10);
        char t[128]; std::snprintf(t, sizeof(t), "1024x768: %.2f ms average, %.2f ms worst per frame (%d frames)", avg, worst, frames - 10);
        g_note = t;
        CHECK(avg > 0, "composite ran");
        Render2DBridge::Attach(g_d12.get());
    }
    d12.reset();
    if (dev) dev->Release();
    DestroyWindow(h9); DestroyWindow(h12);
}

// ---- Milestone 3b: device wrapper ------------------------------------------
// The client wraps the hidden device in DirectX 12 mode; these run the same D3D9
// code through the wrapper and compare with the plain device.
IDirect3DDevice9* g_plain = nullptr;
void UseWrapper() { g_plain = g_dev; g_dev->AddRef(); g_dev = Render2DBridge::WrapDevice(g_dev); }
void UsePlain() { g_dev->Release(); g_dev = g_plain; g_plain = nullptr; }

// CTheme::RenderGauge style: a pre-transformed vertex buffer drawn with DrawPrimitive.
void Draw9_GaugeVB()
{
    IDirect3DVertexBuffer9* vb = nullptr;
    if (FAILED(g_dev->CreateVertexBuffer(6 * sizeof(DRAWVERTEX), D3DUSAGE_WRITEONLY | D3DUSAGE_DYNAMIC, FVF_DRAW, D3DPOOL_DEFAULT, &vb, nullptr))) return;
    DRAWVERTEX* v = nullptr;
    if (SUCCEEDED(vb->Lock(0, 0, (void**)&v, D3DLOCK_DISCARD))) {
        const DRAWVERTEX q[6] = { { 20, 130, 0, 1, 0xFFE04040 }, { 120, 130, 0, 1, 0xFFE04040 }, { 20, 140, 0, 1, 0xFF802020 },
                                  { 120, 130, 0, 1, 0xFFE04040 }, { 120, 140, 0, 1, 0xFF802020 }, { 20, 140, 0, 1, 0xFF802020 } };
        std::memcpy(v, q, sizeof(q));
        vb->Unlock();
        Recipe9_FillRect(true);
        g_dev->SetStreamSource(0, vb, 0, sizeof(DRAWVERTEX));
        g_dev->DrawPrimitive(D3DPT_TRIANGLELIST, 0, 2);
        g_dev->SetStreamSource(0, nullptr, 0, 0);
    }
    vb->Release();
}

void Draw9_All() { Draw9_Textures(); Draw9_Shapes(); Draw9_GaugeVB(); }
void Draw12_WrappedAll() { UseWrapper(); g_dev->BeginScene(); Draw9_All(); g_dev->EndScene(); UsePlain(); }

void TestWrapper2D()
{
    const Render2DBridge::InteropStats before = Render2DBridge::GetInteropStats();
    Begin9(0xFF203040); Draw9_All(); auto a = End9();
    auto b = Frame12(Draw12_WrappedAll);
    const Render2DBridge::InteropStats st = Render2DBridge::GetInteropStats();
    CHECK(st.routedDraws - before.routedDraws >= 11, "direct draws routed (got %llu)", st.routedDraws - before.routedDraws);
    CHECK(st.unsupported == before.unsupported, "nothing unsupported");
    ExpectParity(a, b, 1, "2DRender recipes + gauge vertex buffer drawn directly on the wrapped device");
}

// An embedded 3D preview: window background (2D), a model (3D in a viewport,
// opaque and translucent triangles, no target clear: the preview draws over the
// window), then 2D drawn over the preview.
void Draw9_Panel()
{
    DRAWVERTEX bg[4];
    Recipe9_FillRect(true); FillVerts(bg, 30, 20, 190, 140, 0xE0C0B0A0, 0xE0C0B0A0, 0xE0806050, 0xE0806050);
    g_dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, bg, sizeof(DRAWVERTEX));

    D3DVIEWPORT9 vp = { 50, 30, 120, 90, 0, 1 };
    g_dev->SetViewport(&vp);
    g_dev->Clear(0, nullptr, D3DCLEAR_ZBUFFER, 0, 1, 0);          // what the client's previews do
    D3DMATRIX id = {}; id._11 = id._22 = id._33 = id._44 = 1;
    g_dev->SetTransform(D3DTS_WORLD, &id); g_dev->SetTransform(D3DTS_VIEW, &id); g_dev->SetTransform(D3DTS_PROJECTION, &id);
    g_dev->SetTexture(0, nullptr);
    g_dev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    g_dev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
    g_dev->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    g_dev->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
    g_dev->SetFVF(D3DFVF_XYZ | D3DFVF_DIFFUSE);
    struct V3 { float x, y, z; DWORD c; };
    const V3 body[3] = { { -0.6f, -0.8f, 0.5f, 0xFF3060E0 }, { 0.0f, 0.8f, 0.5f, 0xFF3060E0 }, { 0.6f, -0.8f, 0.5f, 0xFF60A0FF } };
    g_dev->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    g_dev->DrawPrimitiveUP(D3DPT_TRIANGLELIST, 1, body, sizeof(V3));
    const V3 glow[3] = { { -0.9f, 0.1f, 0.4f, 0x80FFD040 }, { 0.9f, 0.3f, 0.4f, 0x80FFD040 }, { 0.2f, -0.6f, 0.4f, 0x40FF2020 } };
    g_dev->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    g_dev->DrawPrimitiveUP(D3DPT_TRIANGLELIST, 1, glow, sizeof(V3));

    D3DVIEWPORT9 full = { 0, 0, W, H, 0, 1 };
    g_dev->SetViewport(&full);
    DRAWVERTEX label[4];
    Recipe9_FillRect(false); FillVerts(label, 60, 100, 160, 112, 0xFF102010, 0xFF102010, 0xFF204020, 0xFF204020);
    g_dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, label, sizeof(DRAWVERTEX));
}
void Draw12_WrappedPanel() { UseWrapper(); g_dev->BeginScene(); Draw9_Panel(); g_dev->EndScene(); UsePlain(); }

void TestPanel3D()
{
    const Render2DBridge::InteropStats before = Render2DBridge::GetInteropStats();
    Begin9(0xFF203040); Draw9_Panel(); auto a = End9();
    auto b = Frame12(Draw12_WrappedPanel);
    const Render2DBridge::InteropStats st = Render2DBridge::GetInteropStats();
    CHECK(st.panels - before.panels == 1, "one panel for the preview (got %llu)", st.panels - before.panels);
    ExpectParity(a, b, 2, "3D preview over the window (opaque + translucent), label over the preview");
    // The label set ALPHABLENDENABLE = FALSE while the panel was open: that, not the
    // panel's coverage state, must be what the device holds afterwards.
    DWORD blend = 1, sep = 1, src = 0;
    g_dev->GetRenderState(D3DRS_ALPHABLENDENABLE, &blend);
    g_dev->GetRenderState(D3DRS_SEPARATEALPHABLENDENABLE, &sep);
    g_dev->GetRenderState(D3DRS_SRCBLEND, &src);
    CHECK(blend == FALSE && sep == FALSE && src == D3DBLEND_SRCALPHA, "the game's blend state is restored after the panel (%lu %lu %lu)", blend, sep, src);
    CHECK(st.unsupported == before.unsupported, "nothing unsupported (label read with the game's state)");
}

// Rendering into a texture passes straight through; Clear(TARGET) is mirrored.
void Draw12_Offscreen()
{
    UseWrapper();
    g_dev->BeginScene();
    IDirect3DTexture9* rtTex = nullptr; IDirect3DSurface9* rtSurf = nullptr; IDirect3DSurface9* bb = nullptr;
    g_dev->GetRenderTarget(0, &bb);
    if (SUCCEEDED(g_dev->CreateTexture(64, 64, 1, D3DUSAGE_RENDERTARGET, D3DFMT_A8R8G8B8, D3DPOOL_DEFAULT, &rtTex, nullptr)) &&
        SUCCEEDED(rtTex->GetSurfaceLevel(0, &rtSurf))) {
        const unsigned long long before = Render2DBridge::GetInteropStats().routedDraws;
        g_dev->SetRenderTarget(0, rtSurf);
        CHECK(!Render2DBridge::Active(), "bridge inactive while a texture is the render target");
        DRAWVERTEX v[4]; Recipe9_FillRect(false); FillVerts(v, 0, 0, 64, 64, 0xFFFF0000, 0xFFFF0000, 0xFFFF0000, 0xFFFF0000);
        g_dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, v, sizeof(DRAWVERTEX));
        CHECK(Render2DBridge::GetInteropStats().routedDraws == before, "draws into a texture are not routed");
        g_dev->SetRenderTarget(0, bb);
        CHECK(Render2DBridge::Active(), "bridge active again on the back buffer");
    }
    D3DRECT r = { 100, 40, 180, 90 };
    g_dev->Clear(1, &r, D3DCLEAR_TARGET, 0xFF40C080, 1, 0);
    if (rtSurf) rtSurf->Release();
    if (rtTex) rtTex->Release();
    if (bb) bb->Release();
    g_dev->EndScene();
    UsePlain();
}

void TestOffscreenAndClear()
{
    Begin9(0xFF203040);
    D3DRECT r = { 100, 40, 180, 90 };
    g_dev->Clear(1, &r, D3DCLEAR_TARGET, 0xFF40C080, 1, 0);
    auto a = End9();
    auto b = Frame12(Draw12_Offscreen);
    ExpectParity(a, b, 0, "Clear(TARGET, rect) mirrored; render-to-texture untouched");
}

// DXT textures whose size is not a multiple of 4 (previously skipped).
IDirect3DTexture9* g_dxtOdd = nullptr;
void Draw9_DxtOdd() { TEXTUREVERTEX v[4]; Recipe9_RenderTexture(g_dxtOdd, 255); g_dev->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_POINT); g_dev->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_POINT); TexQuad(v, 20, 20, 50, 42); g_dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, v, sizeof(TEXTUREVERTEX)); }
void Draw12_DxtOdd() { TEXTUREVERTEX v[4]; TexQuad(v, 20, 20, 50, 42); Material2D m = Render2DBridge::TextureTimesFactorAlpha(255); m.filter = Filter::Point; Render2DBridge::Draw(g_dxtOdd, m, D3DPT_TRIANGLESTRIP, 2, v, sizeof(v[0]), FVF_TEX); }

void TestDxtOddSize()
{
    if (FAILED(g_dev->CreateTexture(30, 22, 1, 0, D3DFMT_DXT1, D3DPOOL_MANAGED, &g_dxtOdd, nullptr))) { g_note = "not tested: device refuses 30x22 DXT1"; return; }
    D3DLOCKED_RECT lr;
    if (SUCCEEDED(g_dxtOdd->LockRect(0, &lr, nullptr, 0))) {
        for (UINT by = 0; by < 6; ++by) for (UINT bx = 0; bx < 8; ++bx) {
            uint16_t* blk = (uint16_t*)((uint8_t*)lr.pBits + by * lr.Pitch + bx * 8);
            const uint16_t c = (uint16_t)(((bx * 4) << 11) | ((by * 10) << 5) | ((bx + by) * 2 & 31));
            blk[0] = c | 0x0001; blk[1] = 0; blk[2] = blk[3] = 0;       // colour0 > colour1: opaque, all texels = colour0
        }
        g_dxtOdd->UnlockRect(0);
    }
    Begin9(0xFF203040); Draw9_DxtOdd(); auto a = End9();
    auto b = Frame12(Draw12_DxtOdd);
    ExpectParity(a, b, 1, "30x22 DXT1 texture (padded to 32x24)");
    g_dxtOdd->Release(); g_dxtOdd = nullptr;
}

void TestPerfLog()
{
    wchar_t tmp[MAX_PATH]; GetTempPathW(MAX_PATH, tmp);
    char path[MAX_PATH]; std::snprintf(path, sizeof(path), "%lsflyff-perflog-test.log", tmp);
    DeleteFileA(path);
    Render2DBridge::EnablePerfLog(path, "test", 1);
    CHECK(Render2DBridge::PerfLogEnabled(), "enabled");
    const DWORD t0 = GetTickCount();
    while (GetTickCount() - t0 < 1300) { Render2DBridge::PerfFrame(); Sleep(10); }
    Render2DBridge::EnablePerfLog(nullptr, nullptr);   // writes the session summary
    CHECK(!Render2DBridge::PerfLogEnabled(), "disabled");
    FILE* f = nullptr; char line[640] = "", summary[640] = "", any[640] = "";
    int lines = 0;
    if (!fopen_s(&f, path, "rb") && f) {
        while (fgets(any, sizeof(any), f)) {
            if (++lines == 1) std::memcpy(line, any, sizeof(line));
            if (std::strstr(any, " summary ")) std::memcpy(summary, any, sizeof(summary));
        }
        fclose(f);
    }
    CHECK(std::strstr(line, "renderer=test") && std::strstr(line, "fps=") && std::strstr(line, "p50_ms=") && std::strstr(line, "p99_ms=") &&
          std::strstr(line, "world_copy_ms=") && std::strstr(line, "resolve_ms=") && std::strstr(line, "res=") && std::strstr(line, "readback="),
          "log line written: %s", line);
    CHECK(summary[0] && std::strstr(summary, "seconds=") && std::strstr(summary, "frames=") && std::strstr(summary, "p50_ms="),
          "summary line written on disable: %s", summary);
    double sp50 = 0, sp99 = 0;
    const char* q = std::strstr(summary, "p50_ms="); if (q) sp50 = atof(q + 7);
    q = std::strstr(summary, "p99_ms="); if (q) sp99 = atof(q + 7);
    CHECK(sp50 >= 9.0 && sp50 <= 40.0 && sp99 >= sp50, "summary percentiles plausible for Sleep(10) frames (p50 %.2f p99 %.2f)", sp50, sp99);
    CHECK(lines == 3, "window line + partial window + summary (got %d lines)", lines);
    CHECK(Render2DBridge::RequestedPerfLog("Neuz.exe sunkist -perflog", nullptr) && !Render2DBridge::RequestedPerfLog("Neuz.exe sunkist", nullptr), "switch");
    std::string l(line); while (!l.empty() && (l.back() == '\n' || l.back() == '\r')) l.pop_back();
    g_note = l.substr(l.find("renderer="));
}

// Device lifecycle: the client resets the D3D9 device on resize and device loss.
// The wrapper's own D3DPOOL_DEFAULT panel surfaces must not block the Reset, and
// previews must work again afterwards.
void RestoreClientState()
{
    g_dev->SetRenderState(D3DRS_LIGHTING, FALSE);
    g_dev->SetRenderState(D3DRS_ZENABLE, FALSE);
    g_dev->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    g_dev->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
}
HRESULT g_resetHr = E_FAIL;
void Draw12_PanelThenReset()
{
    UseWrapper();
    g_dev->BeginScene(); Draw9_Panel(); g_dev->EndScene();
    D3DPRESENT_PARAMETERS pp = g_pp;
    g_resetHr = g_dev->Reset(&pp);                // through the wrapper, as d3dapp does
    if (SUCCEEDED(g_resetHr)) RestoreClientState();
    UsePlain();
}

void TestDeviceReset()
{
    auto b0 = Frame12(Draw12_PanelThenReset);
    CHECK(SUCCEEDED(g_resetHr), "Reset through the wrapper after a preview (hr=0x%08lx)", (unsigned long)g_resetHr);
    Begin9(0xFF203040); Draw9_Panel(); auto a = End9();
    auto b = Frame12(Draw12_WrappedPanel);
    ExpectParity(a, b, 2, "3D preview after a device Reset");
    CHECK(!b0.empty(), "frame completed");
}

// ---- Milestone 3b routing gaps -------------------------------------------------
// Model in the preview viewport (3D, FVF XYZ|DIFFUSE). additiveGlow: the glow uses
// SRCALPHA/ONE, so a blend restored from the wrong place is visible.
void Draw9_Model(float dx, bool additiveGlow)
{
    D3DMATRIX id = {}; id._11 = id._22 = id._33 = id._44 = 1;
    g_dev->SetTransform(D3DTS_WORLD, &id); g_dev->SetTransform(D3DTS_VIEW, &id); g_dev->SetTransform(D3DTS_PROJECTION, &id);
    g_dev->SetTexture(0, nullptr);
    g_dev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    g_dev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
    g_dev->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    g_dev->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
    g_dev->SetFVF(D3DFVF_XYZ | D3DFVF_DIFFUSE);
    struct V3 { float x, y, z; DWORD c; };
    const V3 body[3] = { { -0.6f + dx, -0.8f, 0.5f, 0xFF3060E0 }, { 0.0f + dx, 0.8f, 0.5f, 0xFF3060E0 }, { 0.6f + dx, -0.8f, 0.5f, 0xFF60A0FF } };
    g_dev->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    g_dev->DrawPrimitiveUP(D3DPT_TRIANGLELIST, 1, body, sizeof(V3));
    const V3 glow[3] = { { -0.9f + dx, 0.1f, 0.4f, 0x80FFD040 }, { 0.9f + dx, 0.3f, 0.4f, 0x80FFD040 }, { 0.2f + dx, -0.6f, 0.4f, 0x40FF2020 } };
    g_dev->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    g_dev->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    g_dev->SetRenderState(D3DRS_DESTBLEND, additiveGlow ? D3DBLEND_ONE : D3DBLEND_INVSRCALPHA);
    g_dev->DrawPrimitiveUP(D3DPT_TRIANGLELIST, 1, glow, sizeof(V3));
}

// CD3DFont::DrawText: state blocks recorded once (RestoreDeviceObjects), then per
// call Capture(saved) / Apply(drawText) / draw / Apply(saved). Here the text is
// drawn over an open 3D preview, then the preview continues.
DWORD g_stateAfter[6];
void ReadBlendState(DWORD* out)
{
    const D3DRENDERSTATETYPE st[6] = { D3DRS_ALPHABLENDENABLE, D3DRS_SRCBLEND, D3DRS_DESTBLEND, D3DRS_SEPARATEALPHABLENDENABLE, D3DRS_SRCBLENDALPHA, D3DRS_DESTBLENDALPHA };
    for (int i = 0; i < 6; ++i) g_dev->GetRenderState(st[i], &out[i]);
}
void RecordFontBlock(bool values)
{
    g_dev->SetRenderState(D3DRS_ALPHABLENDENABLE, values ? TRUE : FALSE);
    g_dev->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    g_dev->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    g_dev->SetRenderState(D3DRS_SEPARATEALPHABLENDENABLE, FALSE);
    g_dev->SetRenderState(D3DRS_ALPHATESTENABLE, values ? TRUE : FALSE);
    g_dev->SetRenderState(D3DRS_ALPHAREF, 0x08);
    g_dev->SetRenderState(D3DRS_ALPHAFUNC, D3DCMP_GREATEREQUAL);
    g_dev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    g_dev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    g_dev->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
    g_dev->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
    g_dev->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    g_dev->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
    g_dev->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_POINT);
    g_dev->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
}
void Draw9_FontOverPreview()
{
    RestoreClientState();                      // both runs start from the client's UI state
    g_dev->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
    IDirect3DStateBlock9 *saved = nullptr, *drawText = nullptr;
    for (int which = 0; which < 2; ++which) {
        g_dev->BeginStateBlock();
        RecordFontBlock(which == 1);
        g_dev->EndStateBlock(which ? &drawText : &saved);
    }
    DRAWVERTEX bg[4];
    Recipe9_FillRect(true); FillVerts(bg, 30, 20, 190, 140, 0xE0C0B0A0, 0xE0C0B0A0, 0xE0806050, 0xE0806050);
    g_dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, bg, sizeof(DRAWVERTEX));
    D3DVIEWPORT9 vp = { 50, 30, 120, 90, 0, 1 };
    g_dev->SetViewport(&vp);
    Draw9_Model(-0.2f, true);
    if (saved && drawText) {
        saved->Capture();
        drawText->Apply();
        TEXTUREVERTEX2 t[4]; TexQuad2(t, 60, 40, 100, 70, 0xFFFFFFFF);
        g_dev->SetVertexShader(nullptr);
        g_dev->SetTexture(0, g_t8888);
        g_dev->SetFVF(FVF_TEX2);
        g_dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, t, sizeof(TEXTUREVERTEX2));
        saved->Apply();
    }
    Draw9_Model(0.3f, true);                  // the preview continues with the restored (additive) blend
    ReadBlendState(g_stateAfter);
    D3DVIEWPORT9 full = { 0, 0, W, H, 0, 1 };
    g_dev->SetViewport(&full);
    DRAWVERTEX label[4];
    Recipe9_FillRect(false); FillVerts(label, 60, 120, 160, 132, 0xFF102010, 0xFF102010, 0xFF204020, 0xFF204020);
    g_dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, label, sizeof(DRAWVERTEX));
    if (saved) saved->Release();
    if (drawText) drawText->Release();
}
void Draw12_WrappedFont() { UseWrapper(); g_dev->BeginScene(); Draw9_FontOverPreview(); g_dev->EndScene(); UsePlain(); }

void TestStateBlockFont()
{
    Begin9(0xFF203040); Draw9_FontOverPreview(); auto a = End9();
    DWORD ref[6]; std::memcpy(ref, g_stateAfter, sizeof(ref));
    const Render2DBridge::InteropStats before = Render2DBridge::GetInteropStats();
    auto b = Frame12(Draw12_WrappedFont);
    const Render2DBridge::InteropStats st = Render2DBridge::GetInteropStats();
    ExpectParity(a, b, 2, "CD3DFont state blocks over an open 3D preview");
    CHECK(std::memcmp(ref, g_stateAfter, sizeof(ref)) == 0, "blend state after saved->Apply() matches D3D9 (%lu %lu %lu %lu %lu %lu vs %lu %lu %lu %lu %lu %lu)",
          ref[0], ref[1], ref[2], ref[3], ref[4], ref[5], g_stateAfter[0], g_stateAfter[1], g_stateAfter[2], g_stateAfter[3], g_stateAfter[4], g_stateAfter[5]);
    CHECK(st.panels - before.panels == 2, "preview split around the text into two panels (got %llu)", st.panels - before.panels);
    CHECK(st.unsupported == before.unsupported, "nothing unsupported");
}

// Pre-transformed draws the 2D renderer can't reproduce go through a panel.
struct TEX2VERTEX { float x, y, z, rhw, u0, v0, u1, v1; };
void Draw9_Fallbacks()
{
    DRAWVERTEX pts[64];
    for (int i = 0; i < 64; ++i) pts[i] = { 20.5f + (i % 16) * 3, 20.5f + (i / 16) * 3, 0, 1, 0xFFFFE000u - (DWORD)i * 0x30000u };
    Recipe9_FillRect(false);
    g_dev->DrawPrimitiveUP(D3DPT_POINTLIST, 64, pts, sizeof(DRAWVERTEX));
    // Two texture stages (texture x second texture).
    Recipe9_RenderTexture2(g_t8888);
    g_dev->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_POINT); g_dev->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
    g_dev->SetSamplerState(1, D3DSAMP_MINFILTER, D3DTEXF_POINT); g_dev->SetSamplerState(1, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
    g_dev->SetTexture(1, g_t1555);
    g_dev->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_MODULATE);
    g_dev->SetTextureStageState(1, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    g_dev->SetTextureStageState(1, D3DTSS_COLORARG2, D3DTA_CURRENT);
    g_dev->SetTextureStageState(1, D3DTSS_TEXCOORDINDEX, 1);
    g_dev->SetFVF(D3DFVF_XYZRHW | D3DFVF_TEX2);
    const TEX2VERTEX q[4] = { { 100 - 0.5f, 60 - 0.5f, 0, 1, 0, 0, 0, 0 }, { 164 - 0.5f, 60 - 0.5f, 0, 1, 1, 0, 2, 0 },
                              { 100 - 0.5f, 124 - 0.5f, 0, 1, 0, 1, 0, 2 }, { 164 - 0.5f, 124 - 0.5f, 0, 1, 1, 1, 2, 2 } };
    g_dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, q, sizeof(TEX2VERTEX));
    g_dev->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
    g_dev->SetTextureStageState(1, D3DTSS_TEXCOORDINDEX, 1);
    g_dev->SetTexture(1, nullptr);
    // 2D drawn after the fallbacks still routes.
    DRAWVERTEX label[4];
    Recipe9_FillRect(true); FillVerts(label, 10, 130, 90, 150, 0xC0FF4040, 0xC0FF4040, 0xC040FF40, 0xC040FF40);
    g_dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, label, sizeof(DRAWVERTEX));
}
void Draw12_WrappedFallbacks() { UseWrapper(); g_dev->BeginScene(); Draw9_Fallbacks(); g_dev->EndScene(); UsePlain(); }

void TestFallbacks()
{
    Begin9(0xFF203040); Draw9_Fallbacks(); auto a = End9();
    const Render2DBridge::InteropStats before = Render2DBridge::GetInteropStats();
    auto b = Frame12(Draw12_WrappedFallbacks);
    const Render2DBridge::InteropStats st = Render2DBridge::GetInteropStats();
    ExpectParity(a, b, 2, "point list + two-stage texture drawn through panels, label routed");
    CHECK(st.unsupported - before.unsupported == 2, "both reported (got %llu)", st.unsupported - before.unsupported);
    CHECK(st.panels - before.panels >= 1, "drawn through a panel (got %llu)", st.panels - before.panels);
    CHECK(st.routedDraws - before.routedDraws == 1, "label routed (got %llu)", st.routedDraws - before.routedDraws);
}

// Indexed pre-transformed draws: from buffers, and strips/fans from user memory.
void Draw9_Indexed()
{
    Recipe9_FillRect(true);
    IDirect3DVertexBuffer9* vb = nullptr; IDirect3DIndexBuffer9* ib = nullptr;
    if (SUCCEEDED(g_dev->CreateVertexBuffer(8 * sizeof(DRAWVERTEX), D3DUSAGE_WRITEONLY, FVF_DRAW, D3DPOOL_DEFAULT, &vb, nullptr)) &&
        SUCCEEDED(g_dev->CreateIndexBuffer(12 * sizeof(WORD), 0, D3DFMT_INDEX16, D3DPOOL_MANAGED, &ib, nullptr))) {
        DRAWVERTEX* v = nullptr; WORD* ix = nullptr;
        if (SUCCEEDED(vb->Lock(0, 0, (void**)&v, 0))) {
            FillVerts(v, 20, 20, 80, 60, 0xC0E04040, 0xC040E040, 0xC04040E0, 0xC0E0E040);
            FillVerts(v + 4, 90, 20, 150, 60, 0xFF208080, 0xFF802080, 0xFF808020, 0xFF202020);
            vb->Unlock();
        }
        if (SUCCEEDED(ib->Lock(0, 0, (void**)&ix, 0))) {
            const WORD q[12] = { 0, 1, 2, 1, 3, 2, 0, 1, 2, 1, 3, 2 };
            std::memcpy(ix, q, sizeof(q));
            ib->Unlock();
        }
        g_dev->SetStreamSource(0, vb, 0, sizeof(DRAWVERTEX));
        g_dev->SetIndices(ib);
        g_dev->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, 0, 4, 0, 2);
        g_dev->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 4, 0, 4, 6, 2);     // base vertex 4: the second quad
        g_dev->SetStreamSource(0, nullptr, 0, 0);
        g_dev->SetIndices(nullptr);
    }
    if (ib) ib->Release();
    if (vb) vb->Release();
    DRAWVERTEX sv[4]; FillVerts(sv, 20, 80, 80, 120, 0xFFFF8000, 0xFF0080FF, 0xFF80FF00, 0xFFFF00FF);
    const WORD strip[4] = { 0, 1, 2, 3 };
    g_dev->DrawIndexedPrimitiveUP(D3DPT_TRIANGLESTRIP, 0, 4, 2, strip, D3DFMT_INDEX16, sv, sizeof(DRAWVERTEX));
    DRAWVERTEX fv[5] = { { 150, 100, 0, 1, 0xFFFFFFFF }, { 120, 80, 0, 1, 0xFFFF0000 }, { 180, 80, 0, 1, 0xFF00FF00 },
                         { 180, 120, 0, 1, 0xFF0000FF }, { 120, 120, 0, 1, 0xFFFFFF00 } };
    const UINT fan[6] = { 0, 1, 2, 3, 4, 1 };
    g_dev->DrawIndexedPrimitiveUP(D3DPT_TRIANGLEFAN, 0, 5, 4, fan, D3DFMT_INDEX32, fv, sizeof(DRAWVERTEX));
}
void Draw12_WrappedIndexed() { UseWrapper(); g_dev->BeginScene(); Draw9_Indexed(); g_dev->EndScene(); UsePlain(); }

void TestIndexed()
{
    Begin9(0xFF203040); Draw9_Indexed(); auto a = End9();
    const Render2DBridge::InteropStats before = Render2DBridge::GetInteropStats();
    auto b = Frame12(Draw12_WrappedIndexed);
    const Render2DBridge::InteropStats st = Render2DBridge::GetInteropStats();
    ExpectParity(a, b, 1, "indexed pre-transformed draws (buffers with base vertex, strip, fan)");
    CHECK(st.routedDraws - before.routedDraws == 4, "all four routed (got %llu)", st.routedDraws - before.routedDraws);
    CHECK(st.unsupported == before.unsupported && st.panels == before.panels, "no fallback");
}

// Pre-transformed vertex declarations (POSITIONT).
void Draw9_Declarations()
{
    const D3DVERTEXELEMENT9 fvfOrder[] = {
        { 0, 0, D3DDECLTYPE_FLOAT4, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITIONT, 0 },
        { 0, 16, D3DDECLTYPE_D3DCOLOR, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_COLOR, 0 },
        { 0, 20, D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 0 }, D3DDECL_END() };
    const D3DVERTEXELEMENT9 reordered[] = {
        { 0, 0, D3DDECLTYPE_FLOAT4, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITIONT, 0 },
        { 0, 16, D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 0 },
        { 0, 24, D3DDECLTYPE_D3DCOLOR, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_COLOR, 0 }, D3DDECL_END() };
    IDirect3DVertexDeclaration9 *d1 = nullptr, *d2 = nullptr;
    g_dev->CreateVertexDeclaration(fvfOrder, &d1);
    g_dev->CreateVertexDeclaration(reordered, &d2);
    Recipe9_RenderTexture2(g_t8888);
    g_dev->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_POINT); g_dev->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
    TEXTUREVERTEX2 q[4]; TexQuad2(q, 20, 20, 84, 84, 0xFFC0FFC0);
    if (d1) { g_dev->SetVertexDeclaration(d1); g_dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, q, sizeof(TEXTUREVERTEX2)); }
    struct RV { float x, y, z, rhw, u, v; DWORD c; };
    RV r[4]; for (int i = 0; i < 4; ++i) { TEXTUREVERTEX2 t[4]; TexQuad2(t, 120, 30, 184, 94, 0xFFFFC0C0); r[i] = { t[i].x, t[i].y, 0, 1, t[i].u, t[i].v, t[i].color }; }
    if (d2) { g_dev->SetVertexDeclaration(d2); g_dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, r, sizeof(RV)); }
    g_dev->SetFVF(FVF_DRAW);
    if (d1) d1->Release();
    if (d2) d2->Release();
}
void Draw12_WrappedDeclarations() { UseWrapper(); g_dev->BeginScene(); Draw9_Declarations(); g_dev->EndScene(); UsePlain(); }

void TestDeclarations()
{
    Begin9(0xFF203040); Draw9_Declarations(); auto a = End9();
    const Render2DBridge::InteropStats before = Render2DBridge::GetInteropStats();
    auto b = Frame12(Draw12_WrappedDeclarations);
    const Render2DBridge::InteropStats st = Render2DBridge::GetInteropStats();
    ExpectParity(a, b, 1, "POSITIONT declaration routed; reordered declaration through a panel");
    CHECK(st.routedDraws - before.routedDraws == 1, "FVF-ordered declaration routed (got %llu)", st.routedDraws - before.routedDraws);
    CHECK(st.unsupported - before.unsupported == 1 && st.panels - before.panels == 1, "reordered declaration drawn through one panel (unsupported %llu, panels %llu)",
          st.unsupported - before.unsupported, st.panels - before.panels);
}

// Screenshots read the DirectX 12 frame (UI included).
void Draw12_TexturesShapes() { Draw12_Textures(); Draw12_Shapes(); }
void TestCaptureFrame()
{
    auto a = Frame12(Draw12_TexturesShapes);             // known rendering, read back by EndFrame(capture)
    wchar_t tmp[MAX_PATH]; GetTempPathW(MAX_PATH, tmp);
    char path[MAX_PATH]; std::snprintf(path, sizeof(path), "%lsflyff-capture-test.bmp", tmp);
    DeleteFileA(path);
    CHECK(!Render2DBridge::CapturePending(), "nothing pending at start");
    Render2DBridge::RequestCapture(path);
    CHECK(Render2DBridge::CapturePending(), "pending after request");
    if (Render2DBridge::BeginFrame(0xFF203040)) { Draw12_Textures(); Draw12_Shapes(); Render2DBridge::EndFrame(nullptr); }
    CHECK(!Render2DBridge::CapturePending(), "taken at the end of the frame");
    std::vector<uint8_t> bgra; int w = 0, h = 0;
    const bool got = Render2DBridge::CaptureFrame(bgra, w, h);
    CHECK(got && w == (int)W && h == (int)H, "frame captured %dx%d", w, h);
    std::vector<uint32_t> b(W * H);
    if (got && bgra.size() == b.size() * 4) std::memcpy(b.data(), bgra.data(), bgra.size());
    ExpectParity(a, b, 0, "RequestCapture frame vs the same frame read back by EndFrame");
    // BMP: 24-bit, bottom-up, same pixels.
    FILE* f = nullptr; std::vector<uint8_t> file;
    if (!fopen_s(&f, path, "rb") && f) { fseek(f, 0, SEEK_END); file.resize((size_t)ftell(f)); fseek(f, 0, SEEK_SET); if (fread(file.data(), 1, file.size(), f) != file.size()) file.clear(); fclose(f); }
    const UINT row = (W * 3 + 3) & ~3u;
    bool bmpOk = file.size() == 54 + (size_t)row * H && file[0] == 'B' && file[1] == 'M' && file[28] == 24;
    for (UINT y = 0; bmpOk && y < H; y += 7) for (UINT x = 0; bmpOk && x < W; x += 5) {
        const uint8_t* p = &file[54 + (size_t)(H - 1 - y) * row + x * 3];
        const uint32_t c = b[y * W + x];
        bmpOk = p[0] == (uint8_t)c && p[1] == (uint8_t)(c >> 8) && p[2] == (uint8_t)(c >> 16);
    }
    CHECK(bmpOk, "BMP written with the captured pixels (%zu bytes)", file.size());
    // Not requested: no capture work and the previous result stays.
    auto c = Frame12(Draw12_One);
    CHECK(!Render2DBridge::CapturePending() && !c.empty(), "normal frame unaffected");
    DeleteFileA(path);
}

// ---- Deferred readback (milestone 3b performance) ------------------------------
// Two same-size previews and the world in one frame: each needs its own snapshot,
// and every readback lands before the frame's draws. Checked in both modes.
void Draw9_PanelAt(float x0, DWORD tint)
{
    DRAWVERTEX bg[4];
    Recipe9_FillRect(true); FillVerts(bg, x0, 30, x0 + 90, 120, 0xD0B0A090, 0xD0B0A090, 0xD0706050, 0xD0706050);
    g_dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, bg, sizeof(DRAWVERTEX));
    D3DVIEWPORT9 vp = { (DWORD)x0 + 15, 40, 60, 60, 0, 1 };
    g_dev->SetViewport(&vp);
    g_dev->Clear(0, nullptr, D3DCLEAR_ZBUFFER, 0, 1, 0);
    D3DMATRIX id = {}; id._11 = id._22 = id._33 = id._44 = 1;
    g_dev->SetTransform(D3DTS_WORLD, &id); g_dev->SetTransform(D3DTS_VIEW, &id); g_dev->SetTransform(D3DTS_PROJECTION, &id);
    g_dev->SetTexture(0, nullptr);
    g_dev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1); g_dev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
    g_dev->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1); g_dev->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
    g_dev->SetFVF(D3DFVF_XYZ | D3DFVF_DIFFUSE);
    struct V3 { float x, y, z; DWORD c; };
    const V3 body[3] = { { -0.7f, -0.8f, 0.5f, tint }, { 0.0f, 0.8f, 0.5f, tint }, { 0.7f, -0.8f, 0.5f, 0xFFFFFFFF } };
    g_dev->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    g_dev->DrawPrimitiveUP(D3DPT_TRIANGLELIST, 1, body, sizeof(V3));
    const V3 glow[3] = { { -0.9f, 0.2f, 0.4f, 0x80FFD040 }, { 0.9f, 0.4f, 0.4f, 0x80FFD040 }, { 0.1f, -0.7f, 0.4f, 0x40FF2020 } };
    g_dev->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    g_dev->DrawPrimitiveUP(D3DPT_TRIANGLELIST, 1, glow, sizeof(V3));
    D3DVIEWPORT9 full = { 0, 0, W, H, 0, 1 };
    g_dev->SetViewport(&full);
    DRAWVERTEX label[4];
    Recipe9_FillRect(false); FillVerts(label, x0 + 10, 104, x0 + 80, 114, 0xFF102010, 0xFF102010, 0xFF204020, 0xFF204020);
    g_dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, label, sizeof(DRAWVERTEX));
}
void Draw9_TwoPanels() { Draw9_PanelAt(20, 0xFF3060E0); Draw9_PanelAt(140, 0xFFE06030); }
void Draw12_WorldTwoPanels() { WorldOnD3D9(); UseWrapper(); Draw9_TwoPanels(); UsePlain(); }

void CheckWorldTwoPanels(bool deferred, std::string* note)
{
    Render2DBridge::SetDeferredReadback(deferred);
    const Render2DBridge::HandoffStats h0 = Render2DBridge::GetHandoffStats();
    const Render2DBridge::InteropStats i0 = Render2DBridge::GetInteropStats();
    std::vector<uint32_t> a, b;
    for (int pass = 0; pass < 3; ++pass) {          // repeated: slots are reused frame after frame
        Begin9(0xFF305070); Draw9_Shapes(); Draw9_TwoPanels(); a = End9();
        b = Frame12(Draw12_WorldTwoPanels);
        g_dev->EndScene(); g_dev->Present(nullptr, nullptr, nullptr, nullptr);
        ExpectParity(a, b, 2, deferred ? "deferred: world + two same-size previews" : "immediate: world + two same-size previews");
    }
    const Render2DBridge::HandoffStats h1 = Render2DBridge::GetHandoffStats();
    const Render2DBridge::InteropStats i1 = Render2DBridge::GetInteropStats();
    CHECK(i1.panels - i0.panels == 6, "two panels per frame (got %llu)", i1.panels - i0.panels);
    CHECK(i1.unsupported == i0.unsupported, "nothing unsupported");
    if (deferred) {
        CHECK(h1.resolves - h0.resolves == 3 && h1.lastJobs == 3, "one resolve per frame with 3 snapshots (resolves %llu, jobs %u)",
              h1.resolves - h0.resolves, h1.lastJobs);
        CHECK(h1.deferred, "reported as deferred");
    } else {
        CHECK(h1.resolves == h0.resolves && !h1.deferred, "immediate mode never resolves at EndFrame");
    }
    char t[96]; std::snprintf(t, sizeof(t), "%s ok", deferred ? "deferred" : "immediate");
    *note += (note->empty() ? "" : "; ") + std::string(t);
}

void TestDeferredReadback()
{
    std::string note;
    CheckWorldTwoPanels(true, &note);
    CheckWorldTwoPanels(false, &note);
    Render2DBridge::SetDeferredReadback(true);
    g_note = note;
}

// 1920x1080: the world readback (8 MB) goes through the backend's large-staging
// pool. Each frame must show that frame's world, never the previous one.
void TestDeferredWorld1080()
{
    const UINT w = 1920, h = 1080;
    HWND h9 = CreateWindowW(L"Flyff2DBridgeTest", L"", WS_POPUP, 0, 0, 1, 1, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
    RECT rc = { 0, 0, (LONG)w, (LONG)h }; AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);
    HWND h12 = CreateWindowW(L"Flyff2DBridgeTest", L"1080", WS_OVERLAPPEDWINDOW, 0, 0, rc.right - rc.left, rc.bottom - rc.top, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
    D3DPRESENT_PARAMETERS pp = g_pp;
    pp.BackBufferWidth = w; pp.BackBufferHeight = h; pp.hDeviceWindow = h9;
    IDirect3DDevice9* dev = nullptr;
    g_d3d->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, h9, D3DCREATE_HARDWARE_VERTEXPROCESSING | D3DCREATE_FPU_PRESERVE, &pp, &dev);
    CreateOptions o; o.window = h12; o.width = w; o.height = h; o.syncInterval = 0;
    std::unique_ptr<IRenderDevice> d12 = CreateDevice(Backend::D3D12, o);
    CHECK(dev && d12, "1920x1080 devices");
    if (dev && d12) {
        Render2DBridge::Attach(d12.get());
        std::vector<uint32_t> px((size_t)w * h);
        int good = 0; const int frames = 8;
        for (int i = 0; i < frames; ++i) {
            const DWORD color = 0xFF000000 | (DWORD)((i * 37) & 255) << 16 | (DWORD)((i * 91) & 255) << 8 | (DWORD)((i * 53) & 255);
            Render2DBridge::BeginFrame(0xFF000000);
            Render2DBridge::BeginD3D9Section();
            dev->Clear(0, nullptr, D3DCLEAR_TARGET, color, 1, 0);
            dev->BeginScene();
            Render2DBridge::EndD3D9Section(dev);
            DRAWVERTEX v[4]; FillVerts(v, 100, 100, 200, 200, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF);
            Render2DBridge::Draw(nullptr, Render2DBridge::VertexColour(false), D3DPT_TRIANGLESTRIP, 2, v, sizeof(v[0]), FVF_DRAW);
            Render2DBridge::EndFrame((DWORD*)px.data());
            dev->EndScene();
            const bool world = (px[(size_t)h / 2 * w + w / 2] & 0xFFFFFF) == (color & 0xFFFFFF) && (px[(size_t)(h - 1) * w + (w - 1)] & 0xFFFFFF) == (color & 0xFFFFFF);
            const bool ui = (px[(size_t)150 * w + 150] & 0xFFFFFF) == 0xFFFFFF;
            if (world && ui) ++good;
        }
        CHECK(good == frames, "every frame shows its own world beneath the UI (%d/%d)", good, frames);
        char t[96]; std::snprintf(t, sizeof(t), "%d/%d frames, last resolve %.2f ms", good, frames, Render2DBridge::GetHandoffStats().lastResolveMs);
        g_note = t;
        Render2DBridge::Attach(g_d12.get());
    }
    d12.reset();
    if (dev) dev->Release();
    DestroyWindow(h9); DestroyWindow(h12);
}

void Run(const char* name, void (*fn)())
{
    g_failed = false; g_note.clear();
    std::printf("  %-28s ", name); std::fflush(stdout);
    fn();
    std::printf("%s%s%s\n", g_failed ? "FAIL" : "PASS", g_note.empty() ? "" : "  ", g_note.c_str());
    g_results.push_back({ name, g_failed ? "fail" : "pass", g_note });
}

} // namespace

int wmain(int argc, wchar_t** argv)
{
    const wchar_t* json = nullptr;
    for (int i = 1; i + 1 < argc; ++i) if (!wcscmp(argv[i], L"--json")) json = argv[i + 1];
    SetProcessDPIAware();
    std::printf("Render2DBridge tests (%d-bit): D3D9 2DRender recipes vs bridge on D3D12\n", (int)(sizeof(void*) * 8));
    if (!Setup()) { std::printf("setup failed\n"); Teardown(); return 2; }
    g_t1555 = MakeTex9(32, 32, D3DFMT_A1R5G5B5);
    g_t8888 = MakeTex9(32, 32, D3DFMT_A8R8G8B8);
    Run("bridge.textures", TestTextures);
    Run("bridge.shapes_lines_clip", TestShapes);
    Run("bridge.invalidate", TestInvalidate);
    Run("bridge.eviction", TestEviction);
    Run("bridge.renderer_selection", TestSelection);
    Run("bridge.world_composite", TestWorldComposite);
    Run("bridge.composite_cost_1024", TestCompositeCost1024);
    Run("bridge.wrapper_direct_2d", TestWrapper2D);
    Run("bridge.wrapper_3d_preview", TestPanel3D);
    Run("bridge.wrapper_offscreen_clear", TestOffscreenAndClear);
    Run("bridge.dxt_odd_size", TestDxtOddSize);
    Run("bridge.perf_log", TestPerfLog);
    Run("bridge.wrapper_device_reset", TestDeviceReset);
    Run("bridge.wrapper_stateblock_font", TestStateBlockFont);
    Run("bridge.wrapper_fallback_panel", TestFallbacks);
    Run("bridge.wrapper_indexed", TestIndexed);
    Run("bridge.wrapper_positiont_decl", TestDeclarations);
    Run("bridge.capture_frame", TestCaptureFrame);
    Run("bridge.deferred_readback", TestDeferredReadback);
    Run("bridge.deferred_world_1080p", TestDeferredWorld1080);
    g_t1555->Release(); g_t8888->Release();
    Teardown();
    int passed = 0, failed = 0;
    for (auto& r : g_results) (r.status == "pass" ? passed : failed)++;
    std::printf("\n%d tests passed, %d failed (%d checks, %d failed)\n", passed, failed, g_checks, g_failures);
    if (json) {
        FILE* f = nullptr;
        if (!_wfopen_s(&f, json, L"w") && f) {
            std::fprintf(f, "{\n  \"bits\": %d,\n  \"tests\": [\n", (int)(sizeof(void*) * 8));
            for (size_t i = 0; i < g_results.size(); ++i)
                std::fprintf(f, "    {\"name\": \"%s\", \"status\": \"%s\", \"note\": \"%s\"}%s\n", g_results[i].name.c_str(),
                             g_results[i].status.c_str(), g_results[i].note.c_str(), i + 1 < g_results.size() ? "," : "");
            std::fprintf(f, "  ],\n  \"passed\": %d, \"failed\": %d\n}\n", passed, failed);
            fclose(f);
        }
    }
    return failed ? 1 : 0;
}
