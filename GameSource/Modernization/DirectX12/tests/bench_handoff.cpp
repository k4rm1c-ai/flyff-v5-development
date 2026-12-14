// D3D9 -> D3D12 handoff benchmark (milestone 3b).
//
//   bench_handoff.exe [--frames N] [--load K] [--json out.json] [--modes immediate,deferred]
//
// Models a DirectX 12 mode client frame through the real bridge and device wrapper:
//   1. World section on the hidden D3D9 device: clear + K full-screen alpha-blended
//      quads (GPU fill load standing in for the 3D world).
//   2. UI on DirectX 12 through the wrapper: 40 windows x 36 textured quads.
//   3. P 3D previews (0, 1 or 4): window background, 3D mesh in a viewport, label.
//   4. EndFrame (DirectX 12 presents, no vsync). The D3D9 device is not presented,
//      as in the client.
// Reports CPU frame time and the bridge's own world_copy / panel costs, for
// 1024x768, 1280x720 and 1920x1080 with 0/1/4 previews.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <d3d9.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <vector>
#include "../RenderBackend.h"
#include "../neuz/Render2DBridge.h"

#define BENCH_HAS_DEFERRED 1

#pragma comment(lib, "d3d9.lib")

using namespace FlyffRender;

namespace {

struct TV { float x, y, z, rhw; DWORD c; float u, v; };
struct CV { float x, y, z, rhw; DWORD c; };
struct V3 { float x, y, z; DWORD c; };
const DWORD FVF_TV = D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1;
const DWORD FVF_CV = D3DFVF_XYZRHW | D3DFVF_DIFFUSE;

double NowMs()
{
    static LARGE_INTEGER f = [] { LARGE_INTEGER x; QueryPerformanceFrequency(&x); return x; }();
    LARGE_INTEGER t; QueryPerformanceCounter(&t);
    return (double)t.QuadPart * 1000.0 / (double)f.QuadPart;
}

void Pump() { MSG m; while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) DispatchMessageW(&m); }

HWND MakeWindow(UINT w, UINT h, const wchar_t* title)
{
    static bool reg = false;
    if (!reg) {
        WNDCLASSW wc = {}; wc.lpfnWndProc = DefWindowProcW; wc.hInstance = GetModuleHandleW(nullptr);
        wc.lpszClassName = L"FlyffHandoffBench"; RegisterClassW(&wc); reg = true;
    }
    RECT r = { 0, 0, (LONG)w, (LONG)h };
    AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    HWND hwnd = CreateWindowW(L"FlyffHandoffBench", title, WS_OVERLAPPEDWINDOW, 0, 0, r.right - r.left, r.bottom - r.top,
                              nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
    return hwnd;
}

struct Case { UINT w, h; int panels; std::string mode; };
struct Stat { double avg = 0, p50 = 0, p99 = 0, max = 0; };
struct Row { Case c; Stat frame; double worldMs = 0, panelMs = 0, resolveMs = 0; bool ok = false; };

Stat Summarize(std::vector<double> v)
{
    Stat s; if (v.empty()) return s;
    std::sort(v.begin(), v.end());
    double sum = 0; for (double x : v) sum += x;
    s.avg = sum / v.size(); s.p50 = v[v.size() / 2]; s.p99 = v[std::min(v.size() - 1, (size_t)(v.size() * 0.99))]; s.max = v.back();
    return s;
}

IDirect3DTexture9* MakeAtlas(IDirect3DDevice9* dev, UINT seed)
{
    IDirect3DTexture9* t = nullptr;
    if (FAILED(dev->CreateTexture(64, 64, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &t, nullptr))) return nullptr;
    D3DLOCKED_RECT lr;
    if (SUCCEEDED(t->LockRect(0, &lr, nullptr, 0))) {
        for (UINT y = 0; y < 64; ++y) for (UINT x = 0; x < 64; ++x)
            ((DWORD*)((BYTE*)lr.pBits + y * lr.Pitch))[x] = 0xC0000000u | ((x * 4 + seed * 40) & 255) << 16 | ((y * 4) & 255) << 8 | (seed * 70 & 255);
        t->UnlockRect(0);
    }
    return t;
}

void Quad(TV* v, float l, float t, float r, float b, DWORD c)
{
    v[0] = { l - 0.5f, t - 0.5f, 0, 1, c, 0, 0 }; v[1] = { r - 0.5f, t - 0.5f, 0, 1, c, 1, 0 };
    v[2] = { l - 0.5f, b - 0.5f, 0, 1, c, 0, 1 }; v[3] = { r - 0.5f, b - 0.5f, 0, 1, c, 1, 1 };
}

void Ui2DState(IDirect3DDevice9* d, IDirect3DTexture9* t)
{
    d->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    d->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA); d->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    d->SetTexture(0, t);
    d->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE); d->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE); d->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
    d->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE); d->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE); d->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
    d->SetFVF(FVF_TV);
}

Row RunCase(IDirect3D9* d3d, const Case& c, int frames, int load)
{
    Row row; row.c = c;
    wchar_t title[96]; swprintf_s(title, L"handoff %ux%u", c.w, c.h);
    HWND h9 = CreateWindowW(L"FlyffHandoffBench", L"", WS_POPUP, 0, 0, 1, 1, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
    HWND h12 = MakeWindow(c.w, c.h, title);
    ShowWindow(h12, SW_SHOWNOACTIVATE);
    D3DPRESENT_PARAMETERS pp = {};
    pp.Windowed = TRUE; pp.SwapEffect = D3DSWAPEFFECT_DISCARD;
    pp.BackBufferFormat = SUCCEEDED(d3d->CheckDeviceType(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, D3DFMT_X8R8G8B8, D3DFMT_A8R8G8B8, TRUE)) ? D3DFMT_A8R8G8B8 : D3DFMT_X8R8G8B8;
    pp.BackBufferWidth = c.w; pp.BackBufferHeight = c.h; pp.hDeviceWindow = h9;
    pp.EnableAutoDepthStencil = TRUE; pp.AutoDepthStencilFormat = D3DFMT_D24S8;
    pp.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;
    IDirect3DDevice9* real = nullptr;
    CreateOptions o; o.window = h12; o.width = c.w; o.height = c.h; o.syncInterval = 0;
    std::unique_ptr<IRenderDevice> d12;
    if (SUCCEEDED(d3d->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, h9, D3DCREATE_HARDWARE_VERTEXPROCESSING | D3DCREATE_FPU_PRESERVE, &pp, &real)))
        d12 = CreateDevice(Backend::D3D12, o);
    if (!real || !d12) { if (real) real->Release(); DestroyWindow(h9); DestroyWindow(h12); return row; }
    Render2DBridge::Attach(d12.get());
#ifdef BENCH_HAS_DEFERRED
    Render2DBridge::SetDeferredReadback(c.mode != "immediate");
#endif
    real->AddRef();
    IDirect3DDevice9* dev = Render2DBridge::WrapDevice(real);
    IDirect3DTexture9* atlas[8] = {};
    for (UINT i = 0; i < 8; ++i) atlas[i] = MakeAtlas(real, i);

    // A 3D mesh for previews: a 20x10 triangle grid.
    std::vector<V3> mesh;
    for (int y = 0; y < 10; ++y) for (int x = 0; x < 20; ++x) {
        const float x0 = -0.8f + x * 0.08f, y0 = -0.8f + y * 0.16f, x1 = x0 + 0.08f, y1 = y0 + 0.16f;
        const DWORD col = 0xFF000000u | ((x * 12) << 16) | ((y * 25) << 8) | 0xA0;
        mesh.push_back({ x0, y0, 0.5f, col }); mesh.push_back({ x1, y0, 0.5f, col }); mesh.push_back({ x0, y1, 0.5f, col });
        mesh.push_back({ x1, y0, 0.5f, col }); mesh.push_back({ x1, y1, 0.5f, col }); mesh.push_back({ x0, y1, 0.5f, col });
    }

    std::vector<double> frameMs; frameMs.reserve(frames);
    double worldTotal = 0, panelTotal = 0, resolveTotal = 0; int measured = 0;
    const int warm = std::min(30, frames / 5);
    double last = NowMs();
    for (int f = 0; f < frames; ++f) {
        Pump();
        const Render2DBridge::ComposeStats cs0 = Render2DBridge::GetComposeStats();
        const Render2DBridge::InteropStats is0 = Render2DBridge::GetInteropStats();
#ifdef BENCH_HAS_DEFERRED
        const Render2DBridge::HandoffStats h0 = Render2DBridge::GetHandoffStats();
#endif
        Render2DBridge::BeginFrame(0xFF000000);

        // 1. World on D3D9.
        Render2DBridge::BeginD3D9Section();
        D3DVIEWPORT9 full = { 0, 0, c.w, c.h, 0, 1 };
        dev->SetViewport(&full);
        dev->Clear(0, nullptr, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, 0xFF305070, 1, 0);
        dev->BeginScene();
        dev->SetRenderState(D3DRS_LIGHTING, FALSE); dev->SetRenderState(D3DRS_ZENABLE, FALSE); dev->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
        Ui2DState(dev, atlas[f & 7]);
        for (int k = 0; k < load; ++k) {
            TV v[4]; Quad(v, (float)(k & 3), 0, (float)c.w, (float)c.h, 0x10FFFFFF);
            dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, v, sizeof(TV));
        }
        Render2DBridge::EndD3D9Section(real);

        // 2. UI through the wrapper.
        TV v[4];
        for (int wnd = 0; wnd < 40; ++wnd) {
            Ui2DState(dev, atlas[wnd & 7]);
            const float x = (float)((wnd * 97) % (c.w - 200)), y = (float)((wnd * 53) % (c.h - 150));
            for (int q = 0; q < 36; ++q) {
                const float qx = x + (q % 6) * 30.0f, qy = y + (q / 6) * 24.0f;
                Quad(v, qx, qy, qx + 28, qy + 22, 0xFFFFFFFF);
                dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, v, sizeof(TV));
            }
        }

        // 3. Previews.
        for (int p = 0; p < c.panels; ++p) {
            const UINT px = 40 + (UINT)p * (c.w / 5), py = c.h / 2, pw = 160, ph = 200;
            Ui2DState(dev, atlas[p]);
            Quad(v, (float)px - 10, (float)py - 10, (float)(px + pw + 10), (float)(py + ph + 30), 0xE0FFFFFF);
            dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, v, sizeof(TV));
            D3DVIEWPORT9 vp = { px, py, pw, ph, 0, 1 };
            dev->SetViewport(&vp);
            dev->Clear(0, nullptr, D3DCLEAR_ZBUFFER, 0, 1, 0);
            D3DMATRIX id = {}; id._11 = id._22 = id._33 = id._44 = 1;
            dev->SetTransform(D3DTS_WORLD, &id); dev->SetTransform(D3DTS_VIEW, &id); dev->SetTransform(D3DTS_PROJECTION, &id);
            dev->SetTexture(0, nullptr);
            dev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1); dev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
            dev->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1); dev->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
            dev->SetFVF(D3DFVF_XYZ | D3DFVF_DIFFUSE);
            dev->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
            dev->DrawPrimitiveUP(D3DPT_TRIANGLELIST, (UINT)mesh.size() / 3, mesh.data(), sizeof(V3));
            dev->SetViewport(&full);
            Ui2DState(dev, atlas[(p + 3) & 7]);
            Quad(v, (float)px, (float)(py + ph + 4), (float)(px + pw), (float)(py + ph + 18), 0xFFFFFFFF);
            dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, v, sizeof(TV));   // composites the preview
        }
        dev->EndScene();
        Render2DBridge::EndFrame();

        const double now = NowMs();
        if (f >= warm) {
            frameMs.push_back(now - last);
            const Render2DBridge::ComposeStats cs1 = Render2DBridge::GetComposeStats();
            const Render2DBridge::InteropStats is1 = Render2DBridge::GetInteropStats();
            worldTotal += cs1.totalMs - cs0.totalMs;
            panelTotal += is1.panelMs - is0.panelMs;
#ifdef BENCH_HAS_DEFERRED
            resolveTotal += Render2DBridge::GetHandoffStats().totalResolveMs - h0.totalResolveMs;
#endif
            ++measured;
        }
        last = now;
    }
    row.frame = Summarize(frameMs);
    row.worldMs = measured ? worldTotal / measured : 0;
    row.panelMs = measured ? panelTotal / measured : 0;
    row.resolveMs = measured ? resolveTotal / measured : 0;
    row.ok = measured > 0;

    for (auto* t : atlas) if (t) t->Release();
    Render2DBridge::Attach(nullptr);
    dev->Release();
    real->Release();
    d12.reset();
    DestroyWindow(h9); DestroyWindow(h12);
    return row;
}

} // namespace

int wmain(int argc, wchar_t** argv)
{
    int frames = 300, load = 40, reps = 3;
    const wchar_t* json = nullptr;
    std::vector<std::string> modes = { "immediate" };
#ifdef BENCH_HAS_DEFERRED
    modes = { "immediate", "deferred" };
#endif
    for (int i = 1; i + 1 < argc; ++i) {
        if (!wcscmp(argv[i], L"--frames")) frames = _wtoi(argv[i + 1]);
        else if (!wcscmp(argv[i], L"--load")) load = _wtoi(argv[i + 1]);
        else if (!wcscmp(argv[i], L"--reps")) reps = std::max(1, _wtoi(argv[i + 1]));
        else if (!wcscmp(argv[i], L"--json")) json = argv[i + 1];
        else if (!wcscmp(argv[i], L"--modes")) {
            modes.clear(); char b[128]; std::snprintf(b, sizeof(b), "%ls", argv[i + 1]);
            char* ctx = nullptr;
            for (char* tok = strtok_s(b, ",", &ctx); tok; tok = strtok_s(nullptr, ",", &ctx)) modes.push_back(tok);
        }
    }
    SetProcessDPIAware();
    IDirect3D9* d3d = Direct3DCreate9(D3D_SDK_VERSION);
    if (!d3d) { std::printf("no Direct3D 9\n"); return 2; }
    std::printf("Handoff benchmark (%d-bit), %d frames x %d runs per case (modes alternate; median run shown), world load %d full-screen quads\n",
                (int)(sizeof(void*) * 8), frames, reps, load);
    std::printf("| mode | resolution | previews | frame avg | p50 | p99 | max | world copy | panels | resolve |\n");
    std::printf("|---|---|---|---|---|---|---|---|---|---|\n");
    const UINT res[3][2] = { { 1024, 768 }, { 1280, 720 }, { 1920, 1080 } };
    const int panels[3] = { 0, 1, 4 };
    std::vector<Row> rows;
    for (auto& r : res) for (int p : panels) {
        // Alternate the modes run by run so background load affects both alike.
        std::vector<std::vector<Row>> runs(modes.size());
        for (int k = 0; k < reps; ++k)
            for (size_t mi = 0; mi < modes.size(); ++mi) runs[mi].push_back(RunCase(d3d, Case{ r[0], r[1], p, modes[mi] }, frames, load));
        for (size_t mi = 0; mi < modes.size(); ++mi) {
        const std::string& m = modes[mi];
        std::vector<Row>& rr = runs[mi];
        std::sort(rr.begin(), rr.end(), [](const Row& a, const Row& b) { return a.frame.avg < b.frame.avg; });
        Row row = rr[rr.size() / 2];
        for (auto& x : rr) if (!x.ok) row.ok = false;
        rows.push_back(row);
        if (!row.ok) { std::printf("| %s | %ux%u | %d | failed |\n", m.c_str(), r[0], r[1], p); continue; }
        std::printf("| %s | %ux%u | %d | %.2f | %.2f | %.2f | %.2f | %.2f | %.2f | %.2f |\n", m.c_str(), r[0], r[1], p,
                    row.frame.avg, row.frame.p50, row.frame.p99, row.frame.max, row.worldMs, row.panelMs, row.resolveMs);
        std::fflush(stdout);
        }
    }
    d3d->Release();
    if (json) {
        FILE* f = nullptr;
        if (!_wfopen_s(&f, json, L"w") && f) {
            std::fprintf(f, "{\n  \"bits\": %d, \"frames\": %d, \"load\": %d,\n  \"rows\": [\n", (int)(sizeof(void*) * 8), frames, load);
            for (size_t i = 0; i < rows.size(); ++i) {
                const Row& r = rows[i];
                std::fprintf(f, "    {\"mode\": \"%s\", \"w\": %u, \"h\": %u, \"panels\": %d, \"ok\": %s, \"avg\": %.3f, \"p50\": %.3f, \"p99\": %.3f, \"max\": %.3f, \"world_ms\": %.3f, \"panel_ms\": %.3f, \"resolve_ms\": %.3f}%s\n",
                             r.c.mode.c_str(), r.c.w, r.c.h, r.c.panels, r.ok ? "true" : "false", r.frame.avg, r.frame.p50, r.frame.p99, r.frame.max,
                             r.worldMs, r.panelMs, r.resolveMs, i + 1 < rows.size() ? "," : "");
            }
            std::fprintf(f, "  ]\n}\n");
            fclose(f);
        }
    }
    for (auto& r : rows) if (!r.ok) return 1;
    return 0;
}
