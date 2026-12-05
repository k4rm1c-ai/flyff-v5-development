// Regression tests for the FlyffRender backends.
//
//   test_backend.exe [--warp] [--validation] [--json results.json]
//
// Runs every test against Direct3D 12 (hardware, or WARP with --warp) and the
// shared-interface tests against Direct3D 9, plus a D3D9-vs-D3D12 pixel parity
// test. Checks are explicit (not assert) so Release builds test too.
// Exit code 0 = all passed.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include "../RenderBackend.h"

using namespace FlyffRender;

namespace {

int g_checks = 0, g_failures = 0;
std::string g_current;
struct Result { std::string name, status, note; };
std::vector<Result> g_results;
bool g_testFailed = false;
std::string g_note;

#define CHECK(cond, ...) do { ++g_checks; if (!(cond)) { ++g_failures; g_testFailed = true; \
    std::printf("    FAIL line %d: %s ", __LINE__, #cond); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

// ---- window ---------------------------------------------------------------
UINT g_clientW = 0, g_clientH = 0;
bool g_sized = false;

LRESULT CALLBACK WndProc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    if (m == WM_SIZE) { g_clientW = LOWORD(l); g_clientH = HIWORD(l); g_sized = true; return 0; }
    return DefWindowProcW(h, m, w, l);
}

HWND MakeWindow(UINT w, UINT h)
{
    static bool registered = false;
    if (!registered) {
        WNDCLASSW wc = {};
        wc.lpfnWndProc = WndProc; wc.hInstance = GetModuleHandleW(nullptr);
        wc.lpszClassName = L"FlyffRenderTest"; wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        RegisterClassW(&wc);
        registered = true;
    }
    RECT r = { 0, 0, (LONG)w, (LONG)h };
    AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    HWND hwnd = CreateWindowW(L"FlyffRenderTest", L"FlyffRender test", WS_OVERLAPPEDWINDOW, 40, 40,
                              r.right - r.left, r.bottom - r.top, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
    return hwnd;
}

void Pump()
{
    MSG msg;
    while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageW(&msg); }
}

// ---- helpers --------------------------------------------------------------
struct Options { bool warp = false, validation = false; const char* json = nullptr; };
Options g_opt;

std::unique_ptr<IRenderDevice> Make(Backend b, HWND hwnd, UINT w, UINT h, bool batching = true)
{
    CreateOptions o;
    o.window = hwnd; o.width = w; o.height = h;
    o.adapter = (b == Backend::D3D12 && g_opt.warp) ? Adapter::Warp : Adapter::Hardware;
    o.validation = g_opt.validation; o.syncInterval = 0; o.batching = batching;
    const char* err = nullptr;
    auto d = CreateDevice(b, o, &err);
    if (!d) std::printf("    could not create %s: %s\n", BackendName(b), err ? err : "?");
    return d;
}

void Quad(Vertex2D* v, float x, float y, float w, float h, uint32_t color, float u0 = 0, float v0 = 0, float u1 = 1, float v1 = 1)
{
    v[0] = { x, y, color, u0, v0 };
    v[1] = { x + w, y, color, u1, v0 };
    v[2] = { x, y + h, color, u0, v1 };
    v[3] = { x + w, y + h, color, u1, v1 };
}

int Channel(uint32_t c, int shift) { return (int)((c >> shift) & 255); }
bool Near(uint32_t a, uint32_t b, int tol)   // RGB only (D3D9 back buffers are X8R8G8B8)
{
    for (int s = 0; s <= 16; s += 8) if (std::abs(Channel(a, s) - Channel(b, s)) > tol) return false;
    return true;
}

std::vector<uint32_t> Frame(IRenderDevice& d, uint32_t clear, void (*draw)(IRenderDevice&, void*), void* ctx)
{
    std::vector<uint32_t> px((size_t)d.Width() * d.Height(), 0);
    if (!d.BeginFrame(clear)) return std::vector<uint32_t>();
    if (draw) draw(d, ctx);
    d.EndFrame(px.data(), true);
    return px;
}

uint32_t At(const std::vector<uint32_t>& px, UINT w, UINT x, UINT y) { return px[(size_t)y * w + x]; }

// ---- tests ----------------------------------------------------------------
void TestClear(Backend b)
{
    HWND hwnd = MakeWindow(160, 120);
    auto d = Make(b, hwnd, 160, 120);
    CHECK(d != nullptr, "device");
    if (!d) { DestroyWindow(hwnd); return; }
    g_note = std::string("adapter=") + [&] { char n[256]; WideCharToMultiByte(CP_UTF8, 0, d->AdapterName(), -1, n, 256, 0, 0); return std::string(n); }();
    auto px = Frame(*d, 0xFF336699, nullptr, nullptr);
    CHECK(px.size() == 160 * 120, "capture size");
    bool all = !px.empty();
    for (uint32_t c : px) if (!Near(c, 0xFF336699, 0)) { all = false; break; }
    CHECK(all, "every pixel equals the clear colour");
    d.reset();
    DestroyWindow(hwnd);
}

struct TexCtx { TextureHandle t; };

void TestTexelExact(Backend b)
{
    // 4x4 texture drawn 1:1 with point sampling must reproduce every texel.
    HWND hwnd = MakeWindow(64, 64);
    auto d = Make(b, hwnd, 64, 64);
    CHECK(d != nullptr, "device");
    if (!d) { DestroyWindow(hwnd); return; }
    uint32_t tex[16];
    for (int i = 0; i < 16; ++i) tex[i] = 0xFF000000u | (uint32_t)(i * 16) << 16 | (uint32_t)(255 - i * 16) << 8 | (uint32_t)((i * 37) & 255);
    TexCtx ctx{ d->CreateTexture(4, 4, tex, 16) };
    CHECK(ctx.t.Valid(), "texture created");
    // Classic Direct3D 9 texel-to-pixel mapping: quad corners at -0.5.
    auto px = Frame(*d, 0xFF000000, [](IRenderDevice& dev, void* c) {
        Vertex2D v[4]; Quad(v, 9.5f, 9.5f, 4, 4, 0xFFFFFFFF);
        dev.DrawQuads(((TexCtx*)c)->t, BlendMode::Opaque, Filter::Point, v, 1);
    }, &ctx);
    int wrong = 0;
    for (int y = 0; y < 4; ++y) for (int x = 0; x < 4; ++x)
        if (px.empty() || !Near(At(px, 64, 10 + x, 10 + y), tex[y * 4 + x], 0)) ++wrong;
    CHECK(wrong == 0, "%d of 16 texels wrong", wrong);
    if (!px.empty()) {
        CHECK(Near(At(px, 64, 9, 10), 0xFF000000, 0) && Near(At(px, 64, 14, 10), 0xFF000000, 0), "no bleed outside the quad");
    }
    d.reset();
    DestroyWindow(hwnd);
}

void TestBlendModes(Backend b)
{
    HWND hwnd = MakeWindow(64, 64);
    auto d = Make(b, hwnd, 64, 64);
    CHECK(d != nullptr, "device");
    if (!d) { DestroyWindow(hwnd); return; }
    auto px = Frame(*d, 0xFF0000FF, [](IRenderDevice& dev, void*) {
        Vertex2D v[4];
        Quad(v, 0, 0, 16, 16, 0x80FF0000);                     // alpha 128 red over blue
        dev.DrawQuads(TextureHandle(), BlendMode::Alpha, Filter::Point, v, 1);
        Quad(v, 16, 0, 16, 16, 0x8000FF00);                    // additive half green over blue
        dev.DrawQuads(TextureHandle(), BlendMode::Additive, Filter::Point, v, 1);
        Quad(v, 32, 0, 16, 16, 0x40FFFF00);                    // opaque ignores alpha
        dev.DrawQuads(TextureHandle(), BlendMode::Opaque, Filter::Point, v, 1);
    }, nullptr);
    CHECK(!px.empty(), "frame");
    if (px.empty()) { d.reset(); DestroyWindow(hwnd); return; }
    const uint32_t alpha = At(px, 64, 8, 8), add = At(px, 64, 24, 8), opaque = At(px, 64, 40, 8);
    CHECK(Near(alpha, 0xFF80007F, 2), "alpha blend got %08X", alpha);
    CHECK(Near(add, 0xFF0080FF, 2), "additive blend got %08X", add);
    CHECK(Near(opaque, 0xFFFFFF00, 0), "opaque got %08X", opaque);
    d.reset();
    DestroyWindow(hwnd);
}

struct BatchCtx { TextureHandle a, b; int mode; };

void TestBatching(Backend b)
{
    HWND hwnd = MakeWindow(256, 256);
    auto d = Make(b, hwnd, 256, 256);
    CHECK(d != nullptr, "device");
    if (!d) { DestroyWindow(hwnd); return; }
    const uint32_t red = 0xFFFF0000, green = 0xFF00FF00;
    BatchCtx ctx{ d->CreateTexture(1, 1, &red, 4), d->CreateTexture(1, 1, &green, 4), 0 };
    auto draw = [](IRenderDevice& dev, void* c) {
        BatchCtx& x = *(BatchCtx*)c;
        for (int i = 0; i < 1000; ++i) {
            Vertex2D v[4]; Quad(v, (float)(i % 32) * 8, (float)(i / 32) * 8, 8, 8, 0xFFFFFFFF);
            TextureHandle t = x.mode == 0 ? x.a : ((i & 1) ? x.b : x.a);
            if (x.mode == 2) t = i < 500 ? x.a : x.b;
            dev.DrawQuads(t, BlendMode::Alpha, Filter::Point, v, 1);
        }
    };
    ctx.mode = 0; Frame(*d, 0, draw, &ctx);
    const uint32_t same = d->LastFrame().drawCalls;
    ctx.mode = 2; Frame(*d, 0, draw, &ctx);
    const uint32_t grouped = d->LastFrame().drawCalls;
    ctx.mode = 1; auto px = Frame(*d, 0, draw, &ctx);
    const uint32_t alternating = d->LastFrame().drawCalls;
    CHECK(d->LastFrame().quads == 1000, "quad count %u", d->LastFrame().quads);
    CHECK(same == 1, "1000 same-state quads -> %u draw calls (want 1)", same);
    CHECK(grouped == 2, "two texture groups -> %u draw calls (want 2)", grouped);
    CHECK(alternating == 1000, "alternating textures -> %u draw calls (want 1000)", alternating);
    if (!px.empty()) {
        CHECK(Near(At(px, 256, 4, 4), red, 0) && Near(At(px, 256, 12, 4), green, 0), "alternating colours correct");
    }
    char note[96]; std::snprintf(note, sizeof(note), "draws: same=%u grouped=%u alternating=%u", same, grouped, alternating);
    g_note = note;
    d.reset();
    DestroyWindow(hwnd);
}

void TestStaleHandles(Backend b)
{
    HWND hwnd = MakeWindow(32, 32);
    auto d = Make(b, hwnd, 32, 32);
    CHECK(d != nullptr, "device");
    if (!d) { DestroyWindow(hwnd); return; }
    const uint32_t red = 0xFFFF0000, green = 0xFF00FF00;
    TexCtx ctx{ d->CreateTexture(1, 1, &red, 4) };
    TextureHandle old = ctx.t;
    d->DestroyTexture(old);
    TextureHandle fresh = d->CreateTexture(1, 1, &green, 4);
    CHECK(fresh.Valid() && fresh.index == old.index && fresh.generation != old.generation, "slot reused with a new generation");
    ctx.t = old;
    auto px = Frame(*d, 0xFF000000, [](IRenderDevice& dev, void* c) {
        Vertex2D v[4]; Quad(v, 0, 0, 32, 32, 0xFFFFFFFF);
        dev.DrawQuads(((TexCtx*)c)->t, BlendMode::Opaque, Filter::Point, v, 1);
    }, &ctx);
    CHECK(!px.empty() && Near(At(px, 32, 16, 16), 0xFF000000, 0), "stale handle draws nothing");
    CHECK(!d->UpdateTexture(old, 0, 0, 1, 1, &red, 4), "stale handle cannot be updated");
    d->DestroyTexture(old);   // double destroy is harmless
    CHECK(d->Stats().texturesAlive == 1, "alive=%llu", (unsigned long long)d->Stats().texturesAlive);
    d.reset();
    DestroyWindow(hwnd);
}

void TestTextureChurn(Backend b)
{
    HWND hwnd = MakeWindow(64, 64);
    auto d = Make(b, hwnd, 64, 64);
    CHECK(d != nullptr, "device");
    if (!d) { DestroyWindow(hwnd); return; }
    std::vector<uint32_t> pixels(256 * 256, 0xFF808080);
    const uint64_t before = d->Stats().texturesAlive;
    const UINT sizes[3][2] = { {256, 256}, {32, 32}, {100, 60} };   // mixed sizes to provoke fragmentation
    for (int round = 0; round < 50; ++round) {
        std::vector<TextureHandle> made;
        for (int i = 0; i < 200; ++i) {
            const UINT* sz = sizes[(i + round) % 3];
            made.push_back(d->CreateTexture(sz[0], sz[1], pixels.data(), sz[0] * 4));
        }
        int valid = 0; for (auto& t : made) valid += t.Valid();
        if (valid != 200) { CHECK(valid == 200, "round %d: %d/200 created", round, valid); break; }
        if (d->BeginFrame(0)) {
            Vertex2D v[4]; Quad(v, 0, 0, 8, 8, 0xFFFFFFFF);
            for (auto& t : made) d->DrawQuads(t, BlendMode::Alpha, Filter::Linear, v, 1);
            for (int i = 0; i < 100; ++i) d->DestroyTexture(made[i]);     // destroyed mid-frame, after use
            d->EndFrame(nullptr, true);
        }
        for (int i = 100; i < 200; ++i) d->DestroyTexture(made[i]);
    }
    for (int i = 0; i < 4; ++i) Frame(*d, 0, nullptr, nullptr);
    const DeviceStats s = d->Stats();
    CHECK(s.texturesAlive == before, "alive %llu, want %llu", (unsigned long long)s.texturesAlive, (unsigned long long)before);
    CHECK(s.texturesCreated == 10000, "created %llu", (unsigned long long)s.texturesCreated);
    CHECK(s.deferredReleasesPending == 0, "pending releases %llu", (unsigned long long)s.deferredReleasesPending);
    CHECK(d->Status() == DeviceStatus::Ok, "status");
    if (b == Backend::D3D12)
        CHECK(s.textureHeaps <= 2, "texture heap memory reused: %llu heaps created", (unsigned long long)s.textureHeaps);
    char note[64]; std::snprintf(note, sizeof(note), "heaps=%llu", (unsigned long long)s.textureHeaps);
    g_note = note;
    d.reset();
    DestroyWindow(hwnd);
}

void TestDescriptorExhaustion()
{
    HWND hwnd = MakeWindow(32, 32);
    auto d = Make(Backend::D3D12, hwnd, 32, 32);
    CHECK(d != nullptr, "device");
    if (!d) { DestroyWindow(hwnd); return; }
    const uint32_t px = 0xFFFFFFFF;
    std::vector<TextureHandle> all;
    for (;;) {
        TextureHandle t = d->CreateTexture(1, 1, &px, 4);
        if (!t.Valid() || all.size() > 5000) break;
        all.push_back(t);
    }
    CHECK(all.size() == 4095, "%zu textures fit (want 4095 = heap minus the white texture)", all.size());
    d->DestroyTexture(all.back());
    CHECK(!d->CreateTexture(1, 1, &px, 4).Valid(), "descriptor not reused before the GPU is done");
    Frame(*d, 0, nullptr, nullptr); Frame(*d, 0, nullptr, nullptr); Frame(*d, 0, nullptr, nullptr);
    CHECK(d->CreateTexture(1, 1, &px, 4).Valid(), "descriptor reused after its fence");
    d.reset();
    DestroyWindow(hwnd);
}

void TestUploadGrowth(Backend b)
{
    // 120,000 quads (9.6 MB of vertices) in one frame: beyond the 4 MB ring.
    HWND hwnd = MakeWindow(300, 400);
    auto d = Make(b, hwnd, 300, 400);
    CHECK(d != nullptr, "device");
    if (!d) { DestroyWindow(hwnd); return; }
    auto px = Frame(*d, 0xFF000000, [](IRenderDevice& dev, void*) {
        std::vector<Vertex2D> v(120000 * 4);
        for (int i = 0; i < 120000; ++i) {
            const int x = i % 300, y = (i / 300) % 400;
            const uint32_t c = i >= 119700 ? 0xFF00FF00 : 0xFFFF0000;   // last row-batch green
            Quad(&v[(size_t)i * 4], (float)x - 0.5f, (float)y - 0.5f, 1, 1, c);
        }
        dev.DrawQuads(TextureHandle(), BlendMode::Opaque, Filter::Point, v.data(), 120000);
    }, nullptr);
    CHECK(!px.empty(), "frame rendered");
    if (!px.empty()) {
        // quads 119700..119999 cover row 399 (they wrap: 119700/300 = 399)
        CHECK(Near(At(px, 300, 150, 399), 0xFF00FF00, 0), "last quads drawn (got %08X)", At(px, 300, 150, 399));
        CHECK(Near(At(px, 300, 150, 10), 0xFFFF0000, 0), "early quads drawn");
    }
    CHECK(d->LastFrame().quads == 120000, "quads %u", d->LastFrame().quads);
    char note[64]; std::snprintf(note, sizeof(note), "draws=%u upload=%.1f MB", d->LastFrame().drawCalls, d->LastFrame().uploadBytes / 1048576.0);
    g_note = note;
    d.reset();
    DestroyWindow(hwnd);
}

void TestMidFrameUpdate(Backend b)
{
    HWND hwnd = MakeWindow(64, 32);
    auto d = Make(b, hwnd, 64, 32);
    CHECK(d != nullptr, "device");
    if (!d) { DestroyWindow(hwnd); return; }
    const uint32_t red = 0xFFFF0000;
    TexCtx ctx{ d->CreateTexture(1, 1, &red, 4) };
    auto px = Frame(*d, 0, [](IRenderDevice& dev, void* c) {
        TextureHandle t = ((TexCtx*)c)->t;
        Vertex2D v[4];
        Quad(v, 0, 0, 32, 32, 0xFFFFFFFF);
        dev.DrawQuads(t, BlendMode::Opaque, Filter::Point, v, 1);
        const uint32_t green = 0xFF00FF00;
        dev.UpdateTexture(t, 0, 0, 1, 1, &green, 4);    // e.g. a font glyph cache update
        Quad(v, 32, 0, 32, 32, 0xFFFFFFFF);
        dev.DrawQuads(t, BlendMode::Opaque, Filter::Point, v, 1);
    }, &ctx);
    CHECK(!px.empty() && Near(At(px, 64, 16, 16), 0xFFFF0000, 0), "draw before the update still sees red");
    CHECK(!px.empty() && Near(At(px, 64, 48, 16), 0xFF00FF00, 0), "draw after the update sees green");
    d.reset();
    DestroyWindow(hwnd);
}

// UpdateTextureDataForFrame: pixels supplied at the end of the frame apply to draws
// recorded earlier in the same frame (deferred readback), every frame, including
// uploads above the 4 MB setup-chunk limit that go through the reusable staging pool.
struct ForFrameCtx { TextureHandle small, big; uint32_t color; UINT bigW, bigH; std::vector<uint32_t>* bigPixels; };
void TestUpdateForFrame(Backend b)
{
    const UINT W = 1280, H = 1024;                   // 5 MB BGRA: above the 4 MB chunk limit
    HWND hwnd = MakeWindow(W, H);
    auto d = Make(b, hwnd, W, H);
    CHECK(d != nullptr, "device");
    if (!d) { DestroyWindow(hwnd); return; }
    const uint32_t black = 0xFF000000;
    std::vector<uint32_t> bigPixels((size_t)W * H, black);
    ForFrameCtx ctx{ d->CreateTexture(1, 1, &black, 4), d->CreateTextureData(W, H, TextureFormat::BGRA8, bigPixels.data(), W * 4), 0, W, H, &bigPixels };
    CHECK(ctx.small.Valid() && ctx.big.Valid(), "textures");
    const uint32_t colors[6] = { 0xFFFF0000, 0xFF00FF00, 0xFF0000FF, 0xFFFFFF00, 0xFF00FFFF, 0xFFFF00FF };
    int good = 0, goodBig = 0;
    for (int f = 0; f < 6; ++f) {
        ctx.color = colors[f];
        auto px = Frame(*d, 0, [](IRenderDevice& dev, void* c) {
            ForFrameCtx& x = *(ForFrameCtx*)c;
            Vertex2D v[4];
            Quad(v, 0, 0, (float)x.bigW, (float)x.bigH, 0xFFFFFFFF);
            dev.DrawQuads(x.big, BlendMode::Opaque, Filter::Point, v, 1);    // drawn first ...
            Quad(v, 0, 0, 32, 32, 0xFFFFFFFF);
            dev.DrawQuads(x.small, BlendMode::Opaque, Filter::Point, v, 1);
            for (int i = 0; i < 3; ++i) {                                    // ... unrelated draws ...
                Quad(v, 40.0f + i * 10, 0, 8, 8, 0xFF808080);
                dev.DrawQuads(TextureHandle(), BlendMode::Opaque, Filter::Point, v, 1);
            }
            dev.UpdateTextureDataForFrame(x.small, 0, 0, 1, 1, &x.color, 4); // ... pixels last
            const uint32_t inv = x.color ^ 0x00FFFFFF;
            std::fill(x.bigPixels->begin(), x.bigPixels->end(), inv);
            dev.UpdateTextureDataForFrame(x.big, 0, 0, x.bigW, x.bigH, x.bigPixels->data(), x.bigW * 4);
        }, &ctx);
        if (!px.empty() && Near(At(px, W, 16, 16), colors[f], 0)) ++good;
        if (!px.empty() && Near(At(px, W, W - 10, H - 10), colors[f] ^ 0x00FFFFFF, 0)) ++goodBig;
    }
    CHECK(good == 6, "small texture: each frame shows that frame's pixels (%d/6)", good);
    CHECK(goodBig == 6, "5 MB texture: each frame shows that frame's pixels (%d/6)", goodBig);
    // Outside a frame it behaves like UpdateTextureData.
    const uint32_t white = 0xFFFFFFFF;
    CHECK(d->UpdateTextureDataForFrame(ctx.small, 0, 0, 1, 1, &white, 4), "outside a frame");
    CHECK(!d->UpdateTextureDataForFrame(ctx.small, 0, 0, 2, 1, &white, 4), "out of bounds rejected");
    d.reset();
    DestroyWindow(hwnd);
}

void TestMidFrameCreateDestroy(Backend b)
{
    // A texture created, drawn and destroyed inside one frame must still render,
    // and its memory must outlive that frame's GPU work.
    HWND hwnd = MakeWindow(64, 32);
    auto d = Make(b, hwnd, 64, 32);
    CHECK(d != nullptr, "device");
    if (!d) { DestroyWindow(hwnd); return; }
    auto px = Frame(*d, 0, [](IRenderDevice& dev, void*) {
        for (int i = 0; i < 64; ++i) {
            const uint32_t c = i == 63 ? 0xFF0000FF : 0xFF00FF00;
            std::vector<uint32_t> pixels(64 * 64, c);
            TextureHandle t = dev.CreateTexture(64, 64, pixels.data(), 256);
            Vertex2D v[4]; Quad(v, (float)(i % 2) * 32, 0, 32, 32, 0xFFFFFFFF);
            dev.DrawQuads(t, BlendMode::Opaque, Filter::Point, v, 1);
            dev.DestroyTexture(t);
        }
    }, nullptr);
    CHECK(!px.empty() && Near(At(px, 64, 48, 16), 0xFF0000FF, 0), "last texture drawn (got %08X)", px.empty() ? 0 : At(px, 64, 48, 16));
    CHECK(!px.empty() && Near(At(px, 64, 16, 16), 0xFF00FF00, 0), "earlier texture drawn");
    for (int i = 0; i < 3; ++i) Frame(*d, 0, nullptr, nullptr);
    CHECK(d->Stats().texturesAlive == 0 && d->Stats().deferredReleasesPending == 0, "all released after the frame");
    CHECK(d->Status() == DeviceStatus::Ok, "status");
    d.reset();
    DestroyWindow(hwnd);
}

void TestResize(Backend b)
{
    HWND hwnd = MakeWindow(320, 240);
    ShowWindow(hwnd, SW_SHOWNOACTIVATE);
    Pump();
    auto d = Make(b, hwnd, 320, 240);
    CHECK(d != nullptr, "device");
    if (!d) { DestroyWindow(hwnd); return; }
    const UINT sizes[][2] = { {800, 600}, {1024, 768}, {1280, 720}, {1136, 825}, {64, 64}, {1, 1}, {1920, 1080}, {333, 211} };
    for (auto& s : sizes) {
        RECT r = { 0, 0, (LONG)s[0], (LONG)s[1] };
        AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
        SetWindowPos(hwnd, nullptr, 0, 0, r.right - r.left, r.bottom - r.top, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
        Pump();
        d->Resize(g_clientW, g_clientH);
        auto px = Frame(*d, 0xFF204060, nullptr, nullptr);
        const bool ok = !px.empty() && d->Width() == g_clientW && d->Height() == g_clientH &&
                        Near(px.front(), 0xFF204060, 0) && Near(px.back(), 0xFF204060, 0);
        CHECK(ok, "resize to %ux%u (client %ux%u)", s[0], s[1], g_clientW, g_clientH);
    }
    // Real window state changes, driven through WM_SIZE.
    ShowWindow(hwnd, SW_MINIMIZE); Pump();
    d->Resize(g_clientW, g_clientH);
    CHECK(d->Status() == DeviceStatus::Minimized, "minimized status (client %ux%u)", g_clientW, g_clientH);
    CHECK(!d->BeginFrame(0), "no drawing while minimized");
    ShowWindow(hwnd, SW_RESTORE); Pump();
    d->Resize(g_clientW, g_clientH);
    CHECK(d->Status() == DeviceStatus::Ok && !Frame(*d, 0xFF102030, nullptr, nullptr).empty(), "restored");
    ShowWindow(hwnd, SW_MAXIMIZE); Pump();
    d->Resize(g_clientW, g_clientH);
    auto px = Frame(*d, 0xFF405060, nullptr, nullptr);
    CHECK(!px.empty() && d->Width() == g_clientW && Near(px.back(), 0xFF405060, 0), "maximized to %ux%u", g_clientW, g_clientH);
    ShowWindow(hwnd, SW_RESTORE); Pump();
    d->Resize(g_clientW, g_clientH);
    CHECK(!Frame(*d, 0, nullptr, nullptr).empty(), "restored after maximize");
    char note[64]; std::snprintf(note, sizeof(note), "resizes=%llu", (unsigned long long)d->Stats().resizes);
    g_note = note;
    d.reset();
    DestroyWindow(hwnd);
}

void TestDeviceRemoval()
{
    HWND hwnd = MakeWindow(64, 64);
    auto d = Make(Backend::D3D12, hwnd, 64, 64);
    CHECK(d != nullptr, "device");
    if (!d) { DestroyWindow(hwnd); return; }
    const uint32_t red = 0xFFFF0000;
    TexCtx ctx{ d->CreateTexture(1, 1, &red, 4) };
    Frame(*d, 0, nullptr, nullptr);
    CHECK(d->SimulateDeviceLoss(), "ID3D12Device5::RemoveDevice available");
    bool detected = false;
    for (int i = 0; i < 5 && !detected; ++i) {
        if (d->BeginFrame(0)) d->EndFrame(nullptr, true);
        detected = d->Status() == DeviceStatus::Lost;
    }
    CHECK(detected, "removal detected (status %d)", (int)d->Status());
    CHECK(!d->CreateTexture(1, 1, &red, 4).Valid(), "no texture creation on a lost device");
    CHECK(d->Recover(), "recover");
    CHECK(d->Status() == DeviceStatus::Ok, "ok after recovery");
    CHECK(!d->UpdateTexture(ctx.t, 0, 0, 1, 1, &red, 4), "old handles invalid after recovery");
    const uint32_t blue = 0xFF0000FF;
    ctx.t = d->CreateTexture(1, 1, &blue, 4);
    auto px = Frame(*d, 0, [](IRenderDevice& dev, void* c) {
        Vertex2D v[4]; Quad(v, 0, 0, 64, 64, 0xFFFFFFFF);
        dev.DrawQuads(((TexCtx*)c)->t, BlendMode::Opaque, Filter::Point, v, 1);
    }, &ctx);
    CHECK(!px.empty() && Near(At(px, 64, 32, 32), blue, 0), "renders correctly after recovery");
    CHECK(d->Stats().recoveries == 1, "recoveries");
    d.reset();
    DestroyWindow(hwnd);
}

void TestSustained(Backend b)
{
    HWND hwnd = MakeWindow(640, 480);
    auto d = Make(b, hwnd, 640, 480);
    CHECK(d != nullptr, "device");
    if (!d) { DestroyWindow(hwnd); return; }
    std::vector<uint32_t> pixels(64 * 64);
    for (size_t i = 0; i < pixels.size(); ++i) pixels[i] = 0xFF000000u | (uint32_t)(i * 2654435761u);
    TextureHandle t = d->CreateTexture(64, 64, pixels.data(), 256);
    int failed = 0;
    for (int f = 0; f < 600; ++f) {
        if (!d->BeginFrame(0xFF000000)) { ++failed; continue; }
        for (int i = 0; i < 200; ++i) {
            Vertex2D v[4]; Quad(v, (float)((i * 37 + f) % 600), (float)((i * 53) % 440), 40, 40, 0xC0FFFFFF);
            d->DrawQuads(t, (i & 1) ? BlendMode::Alpha : BlendMode::Additive, Filter::Linear, v, 1);
        }
        if (f % 60 == 0) d->UpdateTexture(t, 0, 0, 8, 8, pixels.data(), 256);
        if (d->EndFrame(nullptr, true) != DeviceStatus::Ok) ++failed;
    }
    CHECK(failed == 0, "%d of 600 frames failed", failed);
    CHECK(d->Stats().framesPresented == 600, "presented %llu", (unsigned long long)d->Stats().framesPresented);
    char note[128];
    std::snprintf(note, sizeof(note), "pipelines=%llu gpuMs=%.3f vram=%.1fMB",
                  (unsigned long long)d->Stats().pipelinesCreated, d->LastFrame().gpuMs, d->Stats().videoMemoryBytes / 1048576.0);
    g_note = note;
    if (b == Backend::D3D12) CHECK(d->Stats().pipelinesCreated == 2, "PSO cache: %llu created for 2 blend modes",
                                   (unsigned long long)d->Stats().pipelinesCreated);
    d.reset();
    DestroyWindow(hwnd);
}

struct ParityScene { TextureHandle tex, grad; };

void DrawParityScene(IRenderDevice& d, void* c)
{
    ParityScene& s = *(ParityScene*)c;
    Vertex2D v[4];
    Quad(v, 9.5f, 9.5f, 64, 64, 0xFFFFFFFF);                                   // magnified, point
    d.DrawQuads(s.tex, BlendMode::Opaque, Filter::Point, v, 1);
    Quad(v, 79.5f, 9.5f, 64, 64, 0xFFFFFFFF);                                  // magnified, linear
    d.DrawQuads(s.tex, BlendMode::Opaque, Filter::Linear, v, 1);
    Quad(v, 150, 10, 60, 60, 0xFFFFFFFF);                                      // integer coords (as 2DRender often passes)
    d.DrawQuads(s.grad, BlendMode::Opaque, Filter::Point, v, 1);
    Quad(v, 9.5f, 89.5f, 100, 40, 0xA0FF8040);                                 // tinted alpha
    d.DrawQuads(s.grad, BlendMode::Alpha, Filter::Linear, v, 1);
    Quad(v, 60.25f, 100.75f, 90.5f, 50.5f, 0x8040C0FF);                        // fractional coords, additive
    d.DrawQuads(s.tex, BlendMode::Additive, Filter::Linear, v, 1);
    Vertex2D tri[3] = { { 170, 90, 0xFFFF0000, 0, 0 }, { 230, 150, 0xFF00FF00, 0, 0 }, { 160, 160, 0xFF0000FF, 0, 0 } };
    d.DrawTriangles(TextureHandle(), BlendMode::Opaque, Filter::Point, tri, 1);   // Gouraud colour interpolation
    Quad(v, 9.5f, 169.5f, 32, 16, 0xFFFFFFFF, -0.5f, 0, 2.5f, 1);             // WRAP addressing
    d.DrawQuads(s.tex, BlendMode::Opaque, Filter::Point, v, 1);
}

void TestParity()
{
    // The same scene through Direct3D 9 (hardware) and Direct3D 12 must match.
    const UINT W = 240, H = 200;
    HWND h9 = MakeWindow(W, H), h12 = MakeWindow(W, H);
    auto d9 = Make(Backend::D3D9, h9, W, H, false);
    auto d12 = Make(Backend::D3D12, h12, W, H);
    CHECK(d9 && d12, "both devices");
    if (!d9 || !d12) { DestroyWindow(h9); DestroyWindow(h12); return; }
    uint32_t tex[8 * 8], grad[16 * 16];
    for (int i = 0; i < 64; ++i) tex[i] = ((i + i / 8) & 1) ? 0xFFF0C020 : 0xC02040A0;
    for (int y = 0; y < 16; ++y) for (int x = 0; x < 16; ++x)
        grad[y * 16 + x] = (uint32_t)(255 - x * 8) << 24 | (uint32_t)(x * 16) << 16 | (uint32_t)(y * 16) << 8 | 0x40;
    ParityScene s9{ d9->CreateTexture(8, 8, tex, 32), d9->CreateTexture(16, 16, grad, 64) };
    ParityScene s12{ d12->CreateTexture(8, 8, tex, 32), d12->CreateTexture(16, 16, grad, 64) };
    auto a = Frame(*d9, 0xFF101820, DrawParityScene, &s9);
    auto b = Frame(*d12, 0xFF101820, DrawParityScene, &s12);
    CHECK(!a.empty() && a.size() == b.size(), "captures");
    if (a.empty() || a.size() != b.size()) { DestroyWindow(h9); DestroyWindow(h12); return; }
    // The integer-coordinate quad (x,y 150..210) stretches a 16-texel texture
    // over 60 pixels, so at offsets 0, 15, 30 and 45 the point-sample position
    // lands exactly on a texel edge. Drivers round such ties differently
    // (measured: D3D9 rounds down, D3D12 rounds up). Those lines are reported
    // separately; every other pixel must match within 1 level.
    auto onTieLine = [](size_t x, size_t y) {
        if (x < 150 || x >= 210 || y < 10 || y >= 70) return false;
        return (x - 150) % 15 == 0 || (y - 10) % 15 == 0;
    };
    int tieDiffs = 0, otherDiffs = 0, otherMax = 0;
    for (size_t i = 0; i < a.size(); ++i) {
        int m = 0;
        for (int sft = 0; sft <= 16; sft += 8) m = std::max(m, std::abs(Channel(a[i], sft) - Channel(b[i], sft)));
        if (m <= 1) continue;
        if (onTieLine(i % W, i / W)) { ++tieDiffs; continue; }
        ++otherDiffs; otherMax = std::max(otherMax, m);
        if (otherDiffs <= 10) std::printf("\n      diff at (%zu,%zu): d3d9=%08X d3d12=%08X", i % W, i / W, a[i], b[i]);
    }
    if (otherDiffs) std::printf("\n    ");
    char note[200];
    std::snprintf(note, sizeof(note), "%zu px: %d differ by >1 off tie lines (max %d); %d on exact texel-edge ties (driver rounding)",
                  a.size(), otherDiffs, otherMax, tieDiffs);
    g_note = note;
    CHECK(otherDiffs == 0, "%s", note);
    d9.reset(); d12.reset();
    DestroyWindow(h9); DestroyWindow(h12);
}

// ---- milestone 2: materials, formats, lines, clipping (D3D9 vs D3D12) -----
struct PairCtx { std::unique_ptr<IRenderDevice> d9, d12; HWND h9 = nullptr, h12 = nullptr; UINT w = 0, h = 0; };

bool MakePair(PairCtx& p, UINT w, UINT h)
{
    p.w = w; p.h = h;
    p.h9 = MakeWindow(w, h); p.h12 = MakeWindow(w, h);
    p.d9 = Make(Backend::D3D9, p.h9, w, h, false);
    p.d12 = Make(Backend::D3D12, p.h12, w, h);
    return p.d9 && p.d12;
}

void FreePair(PairCtx& p) { p.d9.reset(); p.d12.reset(); DestroyWindow(p.h9); DestroyWindow(p.h12); }

// Compares RGB. Returns pixels differing by more than tol; fills worst and a sample location.
int Compare(const std::vector<uint32_t>& a, const std::vector<uint32_t>& b, UINT w, int tol, int* worst, std::string* where)
{
    int bad = 0; *worst = 0;
    for (size_t i = 0; i < a.size() && i < b.size(); ++i) {
        int m = 0;
        for (int s = 0; s <= 16; s += 8) m = std::max(m, std::abs(Channel(a[i], s) - Channel(b[i], s)));
        *worst = std::max(*worst, m);
        if (m > tol) {
            if (!bad && where) { char t[96]; std::snprintf(t, sizeof(t), " first at (%zu,%zu) d3d9=%08X d3d12=%08X", i % w, i / w, a[i], b[i]); *where = t; }
            ++bad;
        }
    }
    return bad;
}

struct MatScene { TextureHandle tex; };

void DrawMaterialScene(IRenderDevice& d, void* c)
{
    TextureHandle t = ((MatScene*)c)->tex;
    struct Case { TexOp co; TexArg c1, c2; TexOp ao; TexArg a1, a2; uint32_t factor; BlendMode blend; Address addr; };
    const Case cases[] = {
        // RenderTexture / RenderTextureEx: colour = texture, alpha = texture * factor.alpha
        { TexOp::SelectArg1, TexArg::Texture, TexArg::Diffuse, TexOp::Modulate, TexArg::Texture, TexArg::Factor, 0xFF000000, BlendMode::Alpha, Address::Wrap },
        { TexOp::SelectArg1, TexArg::Texture, TexArg::Diffuse, TexOp::Modulate, TexArg::Texture, TexArg::Factor, 0x80000000, BlendMode::Alpha, Address::Wrap },
        { TexOp::SelectArg1, TexArg::Texture, TexArg::Diffuse, TexOp::Modulate, TexArg::Texture, TexArg::Factor, 0x30000000, BlendMode::Alpha, Address::Wrap },
        // RenderTexture2 / RenderTextureColor: texture * diffuse
        { TexOp::Modulate, TexArg::Texture, TexArg::Diffuse, TexOp::Modulate, TexArg::Texture, TexArg::Diffuse, 0xFFFFFFFF, BlendMode::Alpha, Address::Wrap },
        // diffuse only, factor only, texture * factor colour
        { TexOp::SelectArg2, TexArg::Texture, TexArg::Diffuse, TexOp::SelectArg2, TexArg::Texture, TexArg::Diffuse, 0xFFFFFFFF, BlendMode::Alpha, Address::Wrap },
        { TexOp::SelectArg1, TexArg::Factor, TexArg::Diffuse, TexOp::SelectArg1, TexArg::Factor, TexArg::Diffuse, 0x9040A0F0, BlendMode::Alpha, Address::Wrap },
        { TexOp::Modulate, TexArg::Texture, TexArg::Factor, TexOp::SelectArg1, TexArg::Texture, TexArg::Diffuse, 0xFF80C040, BlendMode::Additive, Address::Wrap },
        // clamp vs wrap with UVs beyond 0..1
        { TexOp::SelectArg1, TexArg::Texture, TexArg::Diffuse, TexOp::SelectArg1, TexArg::Texture, TexArg::Diffuse, 0xFFFFFFFF, BlendMode::Opaque, Address::Clamp },
        { TexOp::SelectArg1, TexArg::Texture, TexArg::Diffuse, TexOp::SelectArg1, TexArg::Texture, TexArg::Diffuse, 0xFFFFFFFF, BlendMode::Opaque, Address::Wrap },
        // CD3DFont: modulate + alpha test >= 8 (case 9 sets alphaRef)
        { TexOp::Modulate, TexArg::Texture, TexArg::Diffuse, TexOp::Modulate, TexArg::Texture, TexArg::Diffuse, 0xFFFFFFFF, BlendMode::Alpha, Address::Wrap },
    };
    for (int i = 0; i < (int)(sizeof(cases) / sizeof(cases[0])); ++i) {
        const Case& k = cases[i];
        Material2D m;
        m.colorOp = k.co; m.colorArg1 = k.c1; m.colorArg2 = k.c2;
        m.alphaOp = k.ao; m.alphaArg1 = k.a1; m.alphaArg2 = k.a2;
        m.textureFactor = k.factor; m.blend = k.blend; m.address = k.addr;
        for (int f = 0; f < 2; ++f) {
            m.filter = f ? Filter::Linear : Filter::Point;
            // Alpha test is compared with point sampling: with linear filtering, where the interpolated alpha
            // crosses the reference is a 1-bit filter-precision choice that differs between drivers.
            // Diffuse alpha 0x3E keeps every texel alpha x diffuse product >= 1/255 away from the reference.
            m.alphaRef = (i == 9 && !f) ? 8 : 0;
            // 32x32 quads at D3D9 texel-aligned positions (corner at n - 0.5): with an
            // 8-texel texture no pixel centre lands exactly on a texel edge.
            const float x = 4.0f + (float)(i % 3) * 72 + (f ? 34 : 0) - 0.5f, y = 4.0f + (float)(i / 3) * 36 - 0.5f;
            const bool beyond = k.addr == Address::Clamp || i == 8;
            Vertex2D v[4]; Quad(v, x, y, 32, 32, i == 9 ? 0x3EFF8040 : 0xC0FF8040, beyond ? -0.5f : 0, beyond ? -0.5f : 0, beyond ? 1.5f : 1, beyond ? 1.5f : 1);
            d.DrawQuads(t, m, v, 1);
        }
    }
}

void TestMaterialParity()
{
    PairCtx p;
    CHECK(MakePair(p, 220, 148), "devices");
    if (!p.d9 || !p.d12) { FreePair(p); return; }
    uint32_t tex[8 * 8];
    for (int i = 0; i < 64; ++i) tex[i] = (uint32_t)((i * 37) & 255) << 24 | (uint32_t)(i * 4) << 16 | (uint32_t)(255 - i * 4) << 8 | (uint32_t)((i * 53) & 255);
    MatScene s9{ p.d9->CreateTexture(8, 8, tex, 32) }, s12{ p.d12->CreateTexture(8, 8, tex, 32) };
    auto a = Frame(*p.d9, 0xFF203040, DrawMaterialScene, &s9);
    auto b = Frame(*p.d12, 0xFF203040, DrawMaterialScene, &s12);
    int worst = 0; std::string where;
    const int bad = Compare(a, b, p.w, 1, &worst, &where);
    char note[160]; std::snprintf(note, sizeof(note), "20 material/filter cases (incl. alpha test): %d px >1 off (max %d)%s", bad, worst, where.c_str());
    g_note = note;
    CHECK(!a.empty() && bad == 0, "%s", note);
    FreePair(p);
}

struct FmtScene { TextureHandle t[7]; };

void DrawFormatScene(IRenderDevice& d, void* c)
{
    FmtScene& s = *(FmtScene*)c;
    Material2D m; m.blend = BlendMode::Opaque; m.colorOp = TexOp::SelectArg1; m.alphaOp = TexOp::SelectArg1;
    for (int i = 0; i < 7; ++i) {
        Vertex2D v[4]; Quad(v, 3.5f + i * 20.0f, 3.5f, 16, 16, 0xFFFFFFFF);   // 1:1, point
        d.DrawQuads(s.t[i], m, v, 1);
        // second row: alpha-blended over the clear colour to check the alpha bits too
        Material2D ma = m; ma.blend = BlendMode::Alpha;
        Quad(v, 3.5f + i * 20.0f, 23.5f, 16, 16, 0xFFFFFFFF);
        d.DrawQuads(s.t[i], ma, v, 1);
    }
}

void MakeFormatTextures(IRenderDevice& d, FmtScene& s)
{
    std::vector<uint32_t> bgra(16 * 16);
    std::vector<uint16_t> p1555(256), p565(256), p4444(256);
    for (int i = 0; i < 256; ++i) {
        bgra[i] = (uint32_t)(i ^ 0x5A) << 24 | (uint32_t)i << 16 | (uint32_t)(255 - i) << 8 | (uint32_t)((i * 7) & 255);
        p1555[i] = (uint16_t)(((i & 1) << 15) | ((i * 3 & 31) << 10) | ((i * 5 & 31) << 5) | (i * 7 & 31));
        p565[i] = (uint16_t)(((i * 3 & 31) << 11) | ((i * 5 & 63) << 5) | (i * 7 & 31));
        p4444[i] = (uint16_t)(((i & 15) << 12) | ((i * 3 & 15) << 8) | ((i * 5 & 15) << 4) | (i * 7 & 15));
    }
    // BC blocks: 4x4 grid of blocks with varied endpoints and indices.
    std::vector<uint8_t> bc1(16 * 8), bc2(16 * 16), bc3(16 * 16);
    for (int b = 0; b < 16; ++b) {
        const uint16_t c0 = (uint16_t)(0xF800 - b * 0x0841), c1 = (uint16_t)(0x001F + b * 0x0820);
        const uint32_t idx = 0x1B1B1B1Bu * (uint32_t)(b & 3 ? 1 : 3) ^ (uint32_t)(b * 0x01010101u);
        uint8_t* o = &bc1[b * 8];
        std::memcpy(o, &c0, 2); std::memcpy(o + 2, &c1, 2); std::memcpy(o + 4, &idx, 4);
        uint8_t* o2 = &bc2[b * 16];
        for (int k = 0; k < 8; ++k) o2[k] = (uint8_t)(0x10 * (k + b) | (15 - k));
        std::memcpy(o2 + 8, o, 8);
        uint8_t* o3 = &bc3[b * 16];
        o3[0] = (uint8_t)(255 - b * 9); o3[1] = (uint8_t)(b * 7);
        for (int k = 2; k < 8; ++k) o3[k] = (uint8_t)(0x49 * k + b);
        std::memcpy(o3 + 8, o, 8);
    }
    s.t[0] = d.CreateTextureData(16, 16, TextureFormat::BGRA8, bgra.data(), 64);
    s.t[1] = d.CreateTextureData(16, 16, TextureFormat::B5G5R5A1, p1555.data(), 32);
    s.t[2] = d.CreateTextureData(16, 16, TextureFormat::B5G6R5, p565.data(), 32);
    s.t[3] = d.CreateTextureData(16, 16, TextureFormat::B4G4R4A4, p4444.data(), 32);
    s.t[4] = d.CreateTextureData(16, 16, TextureFormat::BC1, bc1.data(), 32);
    s.t[5] = d.CreateTextureData(16, 16, TextureFormat::BC2, bc2.data(), 64);
    s.t[6] = d.CreateTextureData(16, 16, TextureFormat::BC3, bc3.data(), 64);
}

void TestFormatParity()
{
    PairCtx p;
    CHECK(MakePair(p, 144, 44), "devices");
    if (!p.d9 || !p.d12) { FreePair(p); return; }
    FmtScene s9 = {}, s12 = {};
    MakeFormatTextures(*p.d9, s9);
    MakeFormatTextures(*p.d12, s12);
    int created = 0; for (int i = 0; i < 7; ++i) created += s9.t[i].Valid() + s12.t[i].Valid();
    CHECK(created == 14, "%d of 14 textures created", created);
    auto a = Frame(*p.d9, 0xFF406080, DrawFormatScene, &s9);
    auto b = Frame(*p.d12, 0xFF406080, DrawFormatScene, &s12);
    // Per format: point-sampled 1:1, so the texels must match exactly.
    static const char* names[7] = { "BGRA8", "A1R5G5B5", "R5G6B5", "A4R4G4B4", "DXT1", "DXT3", "DXT5" };
    std::string summary;
    int totalBad = 0;
    for (int i = 0; i < 7 && !a.empty() && a.size() == b.size(); ++i) {
        int bad = 0;
        for (int y = 4; y < 20 + 20; ++y) for (int x = 4 + i * 20; x < 20 + i * 20; ++x) {
            if (y >= 20 && y < 24) continue;
            if (!Near(a[y * p.w + x], b[y * p.w + x], 1)) ++bad;
        }
        totalBad += bad;
        if (bad) { summary += names[i]; summary += ":" + std::to_string(bad) + " "; }
    }
    g_note = totalBad ? "mismatches " + summary : "7 formats x (opaque + alpha) identical within 1/255";
    CHECK(!a.empty() && totalBad == 0, "%s", g_note.c_str());
    FreePair(p);
}

void DrawLineScene(IRenderDevice& d, void*)
{
    Material2D m = Material2D::Simple(BlendMode::Alpha, Filter::Point);
    std::vector<Vertex2D> v;
    auto line = [&](float x0, float y0, float x1, float y1, uint32_t c) { v.push_back({ x0, y0, c, 0, 0 }); v.push_back({ x1, y1, c, 0, 0 }); };
    // 2DRender::RenderRect: closed line strip of 5 points -> 4 lines
    const float L = 10, T = 10, R = 70, B = 50;
    line(L, T, R, T, 0xFFFF0000); line(R, T, R, B, 0xFFFF0000); line(R, B, L, B, 0xFFFF0000); line(L, B, L, T, 0xFFFF0000);
    line(80, 10, 140, 10, 0xFF00FF00);                 // horizontal
    line(80, 20, 80, 60, 0xFF0000FF);                  // vertical
    line(90, 20, 140, 60, 0xFFFFFF00);                 // diagonal, shallow
    line(150, 10, 160, 60, 0xFF00FFFF);                // diagonal, steep
    line(90, 60, 140, 20, 0x80FFFFFF);                 // translucent, other direction
    d.DrawLines(TextureHandle(), m, v.data(), (uint32_t)(v.size() / 2));
}

void TestLineParity()
{
    PairCtx p;
    CHECK(MakePair(p, 176, 72), "devices");
    if (!p.d9 || !p.d12) { FreePair(p); return; }
    auto a = Frame(*p.d9, 0xFF000000, DrawLineScene, nullptr);
    auto b = Frame(*p.d12, 0xFF000000, DrawLineScene, nullptr);
    int lit = 0; for (uint32_t c : b) lit += !Near(c, 0xFF000000, 0);
    int worst = 0; std::string where;
    const int bad = Compare(a, b, p.w, 1, &worst, &where);
    char note[160]; std::snprintf(note, sizeof(note), "%d lit px, %d differ (max %d)%s", lit, bad, worst, where.c_str());
    g_note = note;
    CHECK(lit > 300, "lines drawn (%d px)", lit);
    CHECK(bad == 0, "%s", note);
    FreePair(p);
}

void DrawClipScene(IRenderDevice& d, void*)
{
    Vertex2D v[4];
    d.SetClipRect(20, 10, 50, 30);                     // a window's client area
    Quad(v, 0, 0, 120, 80, 0xFFFF0000);
    d.DrawQuads(TextureHandle(), BlendMode::Opaque, Filter::Point, v, 1);
    d.SetClipRect(-10, 50, 40, 100);                   // partly off-screen
    Quad(v, 0, 0, 120, 80, 0xFF00FF00);
    d.DrawQuads(TextureHandle(), BlendMode::Opaque, Filter::Point, v, 1);
    d.SetClipRect(90, 10, 0, 20);                      // empty: draws nothing
    Quad(v, 0, 0, 120, 80, 0xFFFFFFFF);
    d.DrawQuads(TextureHandle(), BlendMode::Opaque, Filter::Point, v, 1);
    d.ResetClipRect();
    Quad(v, 100, 60, 10, 10, 0xFF0000FF);
    d.DrawQuads(TextureHandle(), BlendMode::Opaque, Filter::Point, v, 1);
}

void TestClipParity()
{
    PairCtx p;
    CHECK(MakePair(p, 120, 80), "devices");
    if (!p.d9 || !p.d12) { FreePair(p); return; }
    auto a = Frame(*p.d9, 0xFF000000, DrawClipScene, nullptr);
    auto b = Frame(*p.d12, 0xFF000000, DrawClipScene, nullptr);
    CHECK(!b.empty(), "frame");
    if (b.empty()) { FreePair(p); return; }
    CHECK(Near(At(b, 120, 20, 10), 0xFFFF0000, 0) && Near(At(b, 120, 69, 39), 0xFFFF0000, 0), "inside clip drawn");
    CHECK(Near(At(b, 120, 19, 10), 0xFF000000, 0) && Near(At(b, 120, 70, 10), 0xFF000000, 0) && Near(At(b, 120, 20, 40), 0xFF000000, 0), "outside clip untouched");
    CHECK(Near(At(b, 120, 0, 60), 0xFF00FF00, 0) && Near(At(b, 120, 29, 79), 0xFF00FF00, 0) && Near(At(b, 120, 30, 60), 0xFF000000, 0), "off-screen clip clamped");
    CHECK(Near(At(b, 120, 95, 20), 0xFF000000, 0), "empty clip draws nothing");
    CHECK(Near(At(b, 120, 105, 65), 0xFF0000FF, 0), "reset clip");
    int worst = 0; std::string where;
    const int bad = Compare(a, b, p.w, 0, &worst, &where);
    char note[128]; std::snprintf(note, sizeof(note), "%d px differ from D3D9%s", bad, where.c_str());
    g_note = note;
    CHECK(bad == 0, "%s", note);
    FreePair(p);
}

// ---- runner ---------------------------------------------------------------
void Run(const char* name, void (*fn)())
{
    g_testFailed = false; g_note.clear();
    std::printf("  %-34s ", name); std::fflush(stdout);
    fn();
    std::printf("%s%s%s\n", g_testFailed ? "FAIL" : "PASS", g_note.empty() ? "" : "  ", g_note.c_str());
    g_results.push_back({ name, g_testFailed ? "fail" : "pass", g_note });
}

void Skip(const char* name, const char* why)
{
    std::printf("  %-34s SKIP  %s\n", name, why);
    g_results.push_back({ name, "not tested", why });
}

std::string Escape(const std::string& s)
{
    std::string o;
    for (char c : s) { if (c == '"' || c == '\\') o += '\\'; o += c; }
    return o;
}

} // namespace

int wmain(int argc, wchar_t** argv)
{
    for (int i = 1; i < argc; ++i) {
        if (!wcscmp(argv[i], L"--warp")) g_opt.warp = true;
        else if (!wcscmp(argv[i], L"--validation")) g_opt.validation = true;
        else if (!wcscmp(argv[i], L"--json") && i + 1 < argc) {
            static char path[MAX_PATH];
            WideCharToMultiByte(CP_UTF8, 0, argv[++i], -1, path, MAX_PATH, 0, 0);
            g_opt.json = path;
        }
    }
    SetProcessDPIAware();
    std::printf("FlyffRender backend tests (%s, %s%s, %d-bit)\n", g_opt.warp ? "D3D12 on WARP" : "D3D12 on hardware",
                "validation ", g_opt.validation ? "requested" : "off", (int)(sizeof(void*) * 8));

    // Is validation actually active? (needs the Graphics Tools optional feature)
    bool validationActive = false;
    {
        HWND hwnd = MakeWindow(16, 16);
        auto d = Make(Backend::D3D12, hwnd, 16, 16);
        validationActive = d && d->ValidationActive();
        d.reset();
        DestroyWindow(hwnd);
    }
    if (g_opt.validation)
        std::printf("D3D12 debug layer: %s\n", validationActive ? "ACTIVE" : "NOT INSTALLED (validation not tested)");

    std::printf("Direct3D 12:\n");
    static Backend current = Backend::D3D12;
    current = Backend::D3D12;
    Run("d3d12.clear", [] { TestClear(current); });
    Run("d3d12.texel_exact", [] { TestTexelExact(current); });
    Run("d3d12.blend_modes", [] { TestBlendModes(current); });
    Run("d3d12.batching", [] { TestBatching(current); });
    Run("d3d12.stale_handles", [] { TestStaleHandles(current); });
    Run("d3d12.texture_churn_10000", [] { TestTextureChurn(current); });
    Run("d3d12.descriptor_exhaustion", [] { TestDescriptorExhaustion(); });
    Run("d3d12.upload_ring_growth", [] { TestUploadGrowth(current); });
    Run("d3d12.mid_frame_update_order", [] { TestMidFrameUpdate(current); });
    Run("d3d12.mid_frame_create_destroy", [] { TestMidFrameCreateDestroy(current); });
    Run("d3d12.update_for_frame", [] { TestUpdateForFrame(current); });
    Run("d3d12.resize_min_max_restore", [] { TestResize(current); });
    Run("d3d12.device_removal_recovery", [] { TestDeviceRemoval(); });
    Run("d3d12.sustained_600_frames", [] { TestSustained(current); });

    uint64_t validationMessages = 0;
    if (validationActive) {
        // Separate run with validation forced on, counting debug-layer errors.
        HWND hwnd = MakeWindow(128, 128);
        CreateOptions o; o.window = hwnd; o.width = 128; o.height = 128; o.validation = true; o.syncInterval = 0;
        o.adapter = g_opt.warp ? Adapter::Warp : Adapter::Hardware;
        auto d = CreateDevice(Backend::D3D12, o);
        if (d) {
            std::vector<uint32_t> px(128 * 128, 0xFF808080);
            TextureHandle t = d->CreateTexture(128, 128, px.data(), 512);
            for (int f = 0; f < 60; ++f) {
                if (!d->BeginFrame(0)) continue;
                Vertex2D v[4]; Quad(v, 0, 0, 64, 64, 0x80FFFFFF);
                d->DrawQuads(t, BlendMode::Alpha, Filter::Linear, v, 1);
                d->UpdateTexture(t, 0, 0, 16, 16, px.data(), 512);
                d->DrawQuads(t, BlendMode::Additive, Filter::Point, v, 1);
                d->EndFrame(f == 30 ? px.data() : nullptr, true);
                if (f == 10) d->Resize(200, 150);
            }
            validationMessages = d->Stats().validationMessages;
        }
        d.reset();
        DestroyWindow(hwnd);
        g_note.clear();
        std::printf("  %-34s %s  debug-layer errors=%llu\n", "d3d12.validation_clean", validationMessages ? "FAIL" : "PASS",
                    (unsigned long long)validationMessages);
        ++g_checks; if (validationMessages) ++g_failures;
        g_results.push_back({ "d3d12.validation_clean", validationMessages ? "fail" : "pass",
                              "debug-layer errors=" + std::to_string(validationMessages) });
    } else {
        Skip("d3d12.validation_clean", "D3D12 debug layer not installed (Windows optional feature 'Graphics Tools')");
    }

    if (!g_opt.warp) {
        std::printf("Direct3D 9 (same interface):\n");
        current = Backend::D3D9;
        Run("d3d9.clear", [] { TestClear(current); });
        Run("d3d9.texel_exact", [] { TestTexelExact(current); });
        Run("d3d9.blend_modes", [] { TestBlendModes(current); });
        Run("d3d9.stale_handles", [] { TestStaleHandles(current); });
        Run("d3d9.mid_frame_update_order", [] { TestMidFrameUpdate(current); });
        Run("d3d9.mid_frame_create_destroy", [] { TestMidFrameCreateDestroy(current); });
        Run("d3d9.resize_min_max_restore", [] { TestResize(current); });
        std::printf("Parity:\n");
        Run("parity.d3d9_vs_d3d12", [] { TestParity(); });
        Run("parity.materials", [] { TestMaterialParity(); });
        Run("parity.texture_formats", [] { TestFormatParity(); });
        Run("parity.lines", [] { TestLineParity(); });
        Run("parity.clip_rect", [] { TestClipParity(); });
    } else {
        Skip("parity.d3d9_vs_d3d12", "Direct3D 9 has no WARP device; run without --warp");
    }

    int passed = 0, failed = 0, skipped = 0;
    for (auto& r : g_results) { if (r.status == "pass") ++passed; else if (r.status == "fail") ++failed; else ++skipped; }
    std::printf("\n%d tests passed, %d failed, %d not tested (%d checks, %d failed)\n", passed, failed, skipped, g_checks, g_failures);

    if (g_opt.json) {
        FILE* f = nullptr;
        if (!fopen_s(&f, g_opt.json, "w") && f) {
            std::fprintf(f, "{\n  \"adapter\": \"%s\",\n  \"bits\": %d,\n  \"validationActive\": %s,\n  \"tests\": [\n",
                         g_opt.warp ? "WARP" : "hardware", (int)(sizeof(void*) * 8), validationActive ? "true" : "false");
            for (size_t i = 0; i < g_results.size(); ++i)
                std::fprintf(f, "    {\"name\": \"%s\", \"status\": \"%s\", \"note\": \"%s\"}%s\n", g_results[i].name.c_str(),
                             g_results[i].status.c_str(), Escape(g_results[i].note).c_str(), i + 1 < g_results.size() ? "," : "");
            std::fprintf(f, "  ],\n  \"passed\": %d, \"failed\": %d, \"notTested\": %d\n}\n", passed, failed, skipped);
            fclose(f);
        }
    }
    return failed ? 1 : 0;
}
