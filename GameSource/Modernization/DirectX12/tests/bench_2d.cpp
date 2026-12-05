// 2D renderer benchmark: one UI-like workload through each backend.
//
//   bench_2d.exe [--warp] [--frames N] [--json results.json]
//
// Workload per frame (modelled on a busy FlyFF screen): 40 windows, each a
// background, 9-slice frame and icon/text quads from its own texture atlas,
// drawn in painter's order: 3,000 textured quads, alpha blended, with blend
// and texture switches between windows. Uncapped (no vsync).
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <psapi.h>
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include "../RenderBackend.h"

#pragma comment(lib, "psapi.lib")

using namespace FlyffRender;

namespace {

LRESULT CALLBACK WndProc(HWND h, UINT m, WPARAM w, LPARAM l) { return DefWindowProcW(h, m, w, l); }

HWND MakeWindow(UINT w, UINT h)
{
    static bool reg = false;
    if (!reg) {
        WNDCLASSW wc = {}; wc.lpfnWndProc = WndProc; wc.hInstance = GetModuleHandleW(nullptr);
        wc.lpszClassName = L"FlyffRenderBench"; RegisterClassW(&wc); reg = true;
    }
    RECT r = { 0, 0, (LONG)w, (LONG)h };
    AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    HWND hwnd = CreateWindowW(L"FlyffRenderBench", L"FlyffRender benchmark", WS_OVERLAPPEDWINDOW, 60, 60,
                              r.right - r.left, r.bottom - r.top, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
    ShowWindow(hwnd, SW_SHOWNOACTIVATE);
    return hwnd;
}

void Pump() { MSG m; while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) DispatchMessageW(&m); }

double NowMs()
{
    static LARGE_INTEGER f = [] { LARGE_INTEGER x; QueryPerformanceFrequency(&x); return x; }();
    LARGE_INTEGER t; QueryPerformanceCounter(&t);
    return (double)t.QuadPart * 1000.0 / (double)f.QuadPart;
}

uint64_t ProcessMemory()
{
    PROCESS_MEMORY_COUNTERS_EX pmc = {};
    GetProcessMemoryInfo(GetCurrentProcess(), (PROCESS_MEMORY_COUNTERS*)&pmc, sizeof(pmc));
    return pmc.PrivateUsage;
}

struct Result {
    std::string name;
    bool ok = false;
    double avgCpuMs = 0, p95CpuMs = 0, avgWallMs = 0, fps = 0, gpuMs = -1;
    uint32_t drawCalls = 0, stateChanges = 0;
    double textureCreateMs = 0;
    uint64_t privateBytesDelta = 0, videoMemory = 0;
};

const int kWindows = 40, kQuadsPerWindow = 75;

void BuildScene(std::vector<Vertex2D>& v)
{
    v.clear();
    for (int w = 0; w < kWindows; ++w) {
        const float wx = (float)((w * 97) % 1100), wy = (float)((w * 61) % 600);
        for (int q = 0; q < kQuadsPerWindow; ++q) {
            const float x = wx + (float)(q % 10) * 18, y = wy + (float)(q / 10) * 18;
            const float u = (float)(q % 8) / 8.0f, t = (float)(q / 8 % 8) / 8.0f;
            const uint32_t c = q == 0 ? 0xD0FFFFFF : 0xFFFFFFFF;
            Vertex2D quad[4] = { { x - 0.5f, y - 0.5f, c, u, t }, { x + 15.5f, y - 0.5f, c, u + 0.125f, t },
                                 { x - 0.5f, y + 15.5f, c, u, t + 0.125f }, { x + 15.5f, y + 15.5f, c, u + 0.125f, t + 0.125f } };
            v.insert(v.end(), quad, quad + 4);
        }
    }
}

Result Run(const char* name, Backend backend, bool batching, bool warp, int frames)
{
    Result r; r.name = name;
    HWND hwnd = MakeWindow(1280, 720);
    Pump();
    const uint64_t memBefore = ProcessMemory();
    CreateOptions o;
    o.window = hwnd; o.width = 1280; o.height = 720; o.syncInterval = 0; o.batching = batching;
    o.adapter = warp ? Adapter::Warp : Adapter::Hardware;
    const char* err = nullptr;
    auto d = CreateDevice(backend, o, &err);
    if (!d) { std::printf("  %-28s unavailable (%s)\n", name, err ? err : "?"); DestroyWindow(hwnd); return r; }

    // Texture creation cost: 40 window atlases of 256x256 plus 200 icons of 32x32.
    std::vector<uint32_t> atlas(256 * 256), icon(32 * 32);
    for (size_t i = 0; i < atlas.size(); ++i) atlas[i] = 0xFF000000u | (uint32_t)(i * 2246822519u);
    for (size_t i = 0; i < icon.size(); ++i) icon[i] = 0xC0000000u | (uint32_t)(i * 3266489917u);
    const double t0 = NowMs();
    std::vector<TextureHandle> atlases, icons;
    for (int i = 0; i < kWindows; ++i) atlases.push_back(d->CreateTexture(256, 256, atlas.data(), 1024));
    for (int i = 0; i < 200; ++i) icons.push_back(d->CreateTexture(32, 32, icon.data(), 128));
    d->BeginFrame(0); d->EndFrame(nullptr, false);   // include GPU upload completion
    r.textureCreateMs = NowMs() - t0;

    std::vector<Vertex2D> scene;
    BuildScene(scene);
    std::vector<double> cpu;
    cpu.reserve(frames);
    double gpuSum = 0; int gpuCount = 0;
    const int warmup = 30;
    double wallStart = 0;
    for (int f = 0; f < frames + warmup; ++f) {
        if (f == warmup) wallStart = NowMs();
        Pump();
        if (!d->BeginFrame(0xFF203040)) break;
        for (int w = 0; w < kWindows; ++w) {
            const Vertex2D* v = &scene[(size_t)w * kQuadsPerWindow * 4];
            d->DrawQuads(atlases[w], BlendMode::Alpha, Filter::Point, v, 1);                 // background
            d->DrawQuads(atlases[w], BlendMode::Alpha, Filter::Point, v + 4, kQuadsPerWindow - 11);
            for (int i = 0; i < 10; ++i)                                                    // icons: own textures
                d->DrawQuads(icons[(w * 10 + i) % 200], BlendMode::Alpha, Filter::Linear, v + (kQuadsPerWindow - 10 + i) * 4, 1);
        }
        d->EndFrame(nullptr, true);
        if (f >= warmup) {
            cpu.push_back(d->LastFrame().cpuMs);
            if (d->LastFrame().gpuMs >= 0) { gpuSum += d->LastFrame().gpuMs; ++gpuCount; }
        }
    }
    const double wall = NowMs() - wallStart;
    if ((int)cpu.size() == frames) {
        r.ok = true;
        double sum = 0; for (double c : cpu) sum += c;
        r.avgCpuMs = sum / frames;
        std::sort(cpu.begin(), cpu.end());
        r.p95CpuMs = cpu[(size_t)(frames * 0.95)];
        r.avgWallMs = wall / frames;
        r.fps = 1000.0 / r.avgWallMs;
        r.gpuMs = gpuCount ? gpuSum / gpuCount : -1;
        r.drawCalls = d->LastFrame().drawCalls;
        r.stateChanges = d->LastFrame().stateChanges;
        r.videoMemory = d->Stats().videoMemoryBytes;
        r.privateBytesDelta = ProcessMemory() - memBefore;
    }
    std::printf("  %-28s cpu %.3f ms (p95 %.3f)  frame %.3f ms  %.0f fps  gpu %s  draws %u  switches %u  textures %.1f ms  mem +%.1f MB\n",
                name, r.avgCpuMs, r.p95CpuMs, r.avgWallMs, r.fps,
                r.gpuMs >= 0 ? (std::to_string(r.gpuMs).substr(0, 5) + " ms").c_str() : "n/a",
                r.drawCalls, r.stateChanges, r.textureCreateMs, r.privateBytesDelta / 1048576.0);
    d.reset();
    DestroyWindow(hwnd);
    return r;
}

} // namespace

int wmain(int argc, wchar_t** argv)
{
    bool warp = false; int frames = 1000; const wchar_t* json = nullptr;
    for (int i = 1; i < argc; ++i) {
        if (!wcscmp(argv[i], L"--warp")) warp = true;
        else if (!wcscmp(argv[i], L"--frames") && i + 1 < argc) frames = std::max(60, _wtoi(argv[++i]));
        else if (!wcscmp(argv[i], L"--json") && i + 1 < argc) json = argv[++i];
    }
    SetProcessDPIAware();
    std::printf("FlyffRender 2D benchmark: %d frames, %d quads/frame, 1280x720, uncapped, %d-bit\n",
                frames, kWindows * kQuadsPerWindow, (int)(sizeof(void*) * 8));
    std::vector<Result> results;
    if (!warp) {
        results.push_back(Run("d3d9 per-quad (2DRender)", Backend::D3D9, false, false, frames));
        results.push_back(Run("d3d9 batched", Backend::D3D9, true, false, frames));
        results.push_back(Run("d3d12 batched", Backend::D3D12, true, false, frames));
    } else {
        results.push_back(Run("d3d12 batched (WARP)", Backend::D3D12, true, true, frames));
    }
    if (json) {
        FILE* f = nullptr;
        if (!_wfopen_s(&f, json, L"w") && f) {
            std::fprintf(f, "{\n  \"frames\": %d, \"quadsPerFrame\": %d, \"resolution\": \"1280x720\", \"bits\": %d,\n  \"runs\": [\n",
                         frames, kWindows * kQuadsPerWindow, (int)(sizeof(void*) * 8));
            for (size_t i = 0; i < results.size(); ++i) {
                const Result& r = results[i];
                std::fprintf(f, "    {\"name\": \"%s\", \"ok\": %s, \"avgCpuMs\": %.4f, \"p95CpuMs\": %.4f, \"avgFrameMs\": %.4f, "
                                "\"fps\": %.1f, \"gpuMs\": %.4f, \"drawCalls\": %u, \"stateChanges\": %u, \"textureCreateMs\": %.2f, "
                                "\"privateBytesDelta\": %llu, \"videoMemoryBytes\": %llu}%s\n",
                             r.name.c_str(), r.ok ? "true" : "false", r.avgCpuMs, r.p95CpuMs, r.avgWallMs, r.fps, r.gpuMs,
                             r.drawCalls, r.stateChanges, r.textureCreateMs, (unsigned long long)r.privateBytesDelta,
                             (unsigned long long)r.videoMemory, i + 1 < results.size() ? "," : "");
            }
            std::fprintf(f, "  ]\n}\n");
            fclose(f);
        }
    }
    for (auto& r : results) if (!r.ok) return 1;
    return 0;
}
