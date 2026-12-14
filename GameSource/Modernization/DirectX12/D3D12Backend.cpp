// Native Direct3D 12 implementation of FlyffRender::IRenderDevice.
//
// Design (see ARCHITECTURE.md):
//  - Flip-model swap chain (3 buffers), 2 frames in flight, one fence.
//  - Per-frame command allocator and linear upload ring; the ring grows by
//    retiring the old buffer until that frame's fence passes.
//  - Shader-visible SRV heap with a free list; descriptors and resources are
//    released only after the GPU has finished with them (deferred release).
//  - Textures are placed resources sub-allocated from 32 MB heaps (first fit,
//    coalescing free list) instead of one committed allocation each.
//  - Texture uploads are batched: staging comes from a shared ring and the
//    copies are recorded into one setup command list that is submitted with
//    the next frame (or earlier when 64 MB is pending). No CPU wait.
//    Mid-frame texture updates are recorded into the frame's own command list
//    so earlier draws in the same frame still see the old contents.
//  - Consecutive draws with the same texture/blend/filter/topology are merged
//    into one indexed draw (batching).
//  - Pipeline state objects are cached per blend mode.
//  - Device removal is detected (fence, Present, removed reason) and
//    Recover() rebuilds the device on the same window.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <d3d12.h>
#include <dxgi1_6.h>
#include <d3dcompiler.h>
#include <wrl/client.h>
#include <algorithm>
#include <cstring>
#include <unordered_map>
#include <vector>
#include "RenderBackend.h"
#include "BackendInternal.h"

#pragma comment(lib, "d3d12.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "d3dcompiler.lib")

namespace FlyffRender {
namespace {

using Microsoft::WRL::ComPtr;

const UINT kFramesInFlight = 2;
const UINT kBackBuffers = 3;
const UINT kMaxTextures = 4096;          // descriptor 0 is the built-in white texture
const UINT kMaxQuadsPerDraw = 16384;     // 65536 vertices: fits 16-bit indices
const UINT64 kUploadChunk = 4ull << 20;
const UINT64 kSetupChunk = 8ull << 20;          // staging ring for texture uploads
const UINT64 kSetupSubmitThreshold = 64ull << 20;
const UINT64 kTextureHeapSize = 32ull << 20;
const DXGI_FORMAT kFormat = DXGI_FORMAT_B8G8R8A8_UNORM;   // same byte order as D3DCOLOR / A8R8G8B8

struct Fail { const char* what; HRESULT hr; };
inline void Check(HRESULT hr, const char* what) { if (FAILED(hr)) throw Fail{what, hr}; }

double NowMs()
{
    static LARGE_INTEGER freq = [] { LARGE_INTEGER f; QueryPerformanceFrequency(&f); return f; }();
    LARGE_INTEGER t; QueryPerformanceCounter(&t);
    return (double)t.QuadPart * 1000.0 / (double)freq.QuadPart;
}

D3D12_HEAP_PROPERTIES HeapProps(D3D12_HEAP_TYPE type)
{
    D3D12_HEAP_PROPERTIES p = {};
    p.Type = type; p.CreationNodeMask = 1; p.VisibleNodeMask = 1;
    return p;
}

D3D12_RESOURCE_DESC BufferDesc(UINT64 size)
{
    D3D12_RESOURCE_DESC d = {};
    d.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER; d.Width = size; d.Height = 1;
    d.DepthOrArraySize = 1; d.MipLevels = 1; d.SampleDesc.Count = 1;
    d.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    return d;
}

D3D12_RESOURCE_DESC TextureDesc(UINT w, UINT h, DXGI_FORMAT format = kFormat)
{
    D3D12_RESOURCE_DESC d = {};
    d.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D; d.Width = w; d.Height = h;
    d.DepthOrArraySize = 1; d.MipLevels = 1; d.Format = format; d.SampleDesc.Count = 1;
    return d;
}

UINT64 AlignUp(UINT64 v, UINT64 a) { return (v + a - 1) & ~(a - 1); }

const char kShader[] = R"HLSL(
cbuffer Frame : register(b0)
{
    float2 scale; float pixelOffset; uint flags;     // flags: bit0 linear, bit1 clamp, bits 8-15 alpha-test reference
    uint colorOp; uint alphaOp; uint textureFactor; uint pad;
};
Texture2D tex : register(t0);
SamplerState pointWrap : register(s0);
SamplerState linearWrap : register(s1);
SamplerState pointClamp : register(s2);
SamplerState linearClamp : register(s3);
struct VSIn { float2 pos : POSITION; float4 color : COLOR; float2 uv : TEXCOORD; };
struct PSIn { float4 pos : SV_Position; float4 color : COLOR; float2 uv : TEXCOORD; };
PSIn vs(VSIn i)
{
    PSIn o;
    // Direct3D 9 pixel centres sit on integer coordinates; Direct3D 10+ on .5.
    float2 p = i.pos + pixelOffset;
    o.pos = float4(p.x * scale.x - 1.0, 1.0 - p.y * scale.y, 0.0, 1.0);
    o.color = i.color.zyxw;   // D3DCOLOR bytes are B,G,R,A in memory
    o.uv = i.uv;
    return o;
}
float4 Unpack(uint c) { return float4((c >> 16) & 255, (c >> 8) & 255, c & 255, c >> 24) / 255.0; }
float4 Arg(uint a, float4 t, float4 d, float4 f) { return a == 0 ? t : (a == 1 ? d : f); }
float4 Combine(uint op, float4 t, float4 d, float4 f)
{
    // op: bits 0-1 operation (0 modulate, 1 select arg1, 2 select arg2), bits 2-3 arg1, bits 4-5 arg2
    float4 a1 = Arg((op >> 2) & 3, t, d, f), a2 = Arg((op >> 4) & 3, t, d, f);
    uint o = op & 3;
    return o == 0 ? a1 * a2 : (o == 1 ? a1 : a2);
}
float4 ps(PSIn i) : SV_Target
{
    float4 t;
    if (flags & 2) t = (flags & 1) ? tex.Sample(linearClamp, i.uv) : tex.Sample(pointClamp, i.uv);
    else           t = (flags & 1) ? tex.Sample(linearWrap, i.uv) : tex.Sample(pointWrap, i.uv);
    const float4 f = Unpack(textureFactor);
    const float a = Combine(alphaOp, t, i.color, f).a;
    if (a * 255.0 < (float)((flags >> 8) & 255) - 0.5) discard;   // D3DCMP_GREATEREQUAL on 8-bit alpha
    return float4(Combine(colorOp, t, i.color, f).rgb, a);
}
)HLSL";

struct FormatInfo { DXGI_FORMAT dxgi; UINT blockBytes; UINT blockDim; };
FormatInfo Info(TextureFormat f)
{
    switch (f) {
    case TextureFormat::B5G5R5A1: return { DXGI_FORMAT_B5G5R5A1_UNORM, 2, 1 };
    case TextureFormat::B5G6R5:   return { DXGI_FORMAT_B5G6R5_UNORM, 2, 1 };
    case TextureFormat::B4G4R4A4: return { DXGI_FORMAT_B4G4R4A4_UNORM, 2, 1 };
    case TextureFormat::BC1:      return { DXGI_FORMAT_BC1_UNORM, 8, 4 };
    case TextureFormat::BC2:      return { DXGI_FORMAT_BC2_UNORM, 16, 4 };
    case TextureFormat::BC3:      return { DXGI_FORMAT_BC3_UNORM, 16, 4 };
    default:                      return { kFormat, 4, 1 };
    }
}

// Exact expansion of 16-bit texels to 8 bits per channel by bit replication,
// which equals round(v * 255 / max) - what sampling the native format returns.
uint32_t Expand16(TextureFormat f, uint16_t v)
{
    auto rep5 = [](uint32_t x) { return (x << 3) | (x >> 2); };
    switch (f) {
    case TextureFormat::B5G5R5A1:
        return ((v & 0x8000) ? 0xFF000000u : 0u) | rep5((v >> 10) & 31) << 16 | rep5((v >> 5) & 31) << 8 | rep5(v & 31);
    case TextureFormat::B5G6R5: {
        const uint32_t g = (v >> 5) & 63;
        return 0xFF000000u | rep5((v >> 11) & 31) << 16 | ((g << 2) | (g >> 4)) << 8 | rep5(v & 31);
    }
    default:   // B4G4R4A4
        return (uint32_t)((v >> 12) & 15) * 17u << 24 | (uint32_t)((v >> 8) & 15) * 17u << 16 |
               (uint32_t)((v >> 4) & 15) * 17u << 8 | (uint32_t)(v & 15) * 17u;
    }
}

UINT PackOp(TexOp op, TexArg a1, TexArg a2) { return (UINT)op | (UINT)a1 << 2 | (UINT)a2 << 4; }

class D3D12Device final : public IRenderDevice {
public:
    explicit D3D12Device(const CreateOptions& o) : opt_(o), hwnd_((HWND)o.window) {}
    ~D3D12Device() override
    {
        if (status_ != DeviceStatus::Lost && status_ != DeviceStatus::Failed) {
            try { WaitIdle(); } catch (...) {}
        }
        ReleaseAll();
    }

    bool Initialize(const char** error)
    {
        try {
            width_ = std::max<UINT>(opt_.width, 1);
            height_ = std::max<UINT>(opt_.height, 1);
            CreateCore();
            status_ = (opt_.width == 0 || opt_.height == 0) ? DeviceStatus::Minimized : DeviceStatus::Ok;
            return true;
        } catch (const Fail& f) {
            if (error) *error = f.what;
            lastError_ = f.hr;
            return false;
        }
    }

    Backend Kind() const override { return Backend::D3D12; }
    const wchar_t* AdapterName() const override { return adapterDesc_.Description; }
    bool ValidationActive() const override { return validation_; }
    DeviceStatus Status() const override { return status_; }
    uint32_t Width() const override { return width_; }
    uint32_t Height() const override { return height_; }
    const FrameStats& LastFrame() const override { return frame_; }

    DeviceStats Stats() const override
    {
        DeviceStats s = stats_;
        s.texturesAlive = 0;
        for (const Texture& t : textures_) if (t.alive) ++s.texturesAlive;
        s.deferredReleasesPending = deferred_.size() + frameDeferred_.size();
        ComPtr<IDXGIAdapter3> a3;
        DXGI_QUERY_VIDEO_MEMORY_INFO info = {};
        if (adapter_ && SUCCEEDED(adapter_.As(&a3)) &&
            SUCCEEDED(a3->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &info)))
            s.videoMemoryBytes = info.CurrentUsage;
        return s;
    }

    void Resize(uint32_t w, uint32_t h) override
    {
        if (status_ == DeviceStatus::Lost || status_ == DeviceStatus::Failed || inFrame_) return;
        if (w == 0 || h == 0) { status_ = DeviceStatus::Minimized; return; }
        status_ = DeviceStatus::Ok;
        if (w == width_ && h == height_) return;
        Guard([&] {
            SubmitSetup();
            WaitIdle();
            for (UINT i = 0; i < kBackBuffers; ++i) back_[i].Reset();
            Check(swap_->ResizeBuffers(kBackBuffers, w, h, kFormat, swapFlags_), "ResizeBuffers");
            width_ = w; height_ = h;
            CreateBackBufferViews();
            ++stats_.resizes;
        });
    }

    bool Occluded() const override { return occluded_; }

    bool BeginFrame(uint32_t clearColor) override
    {
        if (status_ != DeviceStatus::Ok || inFrame_) return false;
        if (FAILED(device_->GetDeviceRemovedReason())) { status_ = DeviceStatus::Lost; return false; }
        // A hidden window's Present returns at once (no vsync wait), so drawing on
        // would spin. Skip frames until a test present says it is visible again.
        if (occluded_) {
            if (swap_->Present(0, DXGI_PRESENT_TEST) == DXGI_STATUS_OCCLUDED) return false;
            occluded_ = false;
        }
        return Guard([&] {
            const double start = NowMs();
            SubmitSetup();   // textures created since the last frame
            Frame& f = frames_[frameIndex_];
            Wait(f.fence);
            f.retired.clear();
            ReadTimestamps(frameIndex_);
            CollectDeferred();

            frame_ = FrameStats();
            frame_.gpuMs = lastGpuMs_;
            frame_.uploadBytes = pendingUploadBytes_;   // texture uploads since the last frame
            pendingUploadBytes_ = 0;
            frameStart_ = start;
            f.offset = 0;
            Check(f.allocator->Reset(), "reset frame allocator");
            Check(list_->Reset(f.allocator.Get(), nullptr), "reset frame list");
            if (timestamps_) list_->EndQuery(queryHeap_.Get(), D3D12_QUERY_TYPE_TIMESTAMP, frameIndex_ * 2);

            backIndex_ = swap_->GetCurrentBackBufferIndex();
            Barrier(back_[backIndex_].Get(), D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
            const D3D12_CPU_DESCRIPTOR_HANDLE rtv = Rtv(backIndex_);
            list_->OMSetRenderTargets(1, &rtv, FALSE, nullptr);
            const float c[4] = { ((clearColor >> 16) & 255) / 255.0f, ((clearColor >> 8) & 255) / 255.0f,
                                 (clearColor & 255) / 255.0f, (clearColor >> 24) / 255.0f };
            list_->ClearRenderTargetView(rtv, c, 0, nullptr);
            BindFrameState();
            inFrame_ = true;
        });
    }

    void DrawQuads(TextureHandle t, const Material2D& m, const Vertex2D* v, uint32_t count) override
    {
        Submit(t, m, kQuads, v, count, 4);
    }

    void DrawTriangles(TextureHandle t, const Material2D& m, const Vertex2D* v, uint32_t count) override
    {
        Submit(t, m, kTriangles, v, count, 3);
    }

    void DrawLines(TextureHandle t, const Material2D& m, const Vertex2D* v, uint32_t count) override
    {
        Submit(t, m, kLines, v, count, 2);
    }

    void SetClipRect(int x, int y, int w, int h) override
    {
        if (!inFrame_) return;
        D3D12_RECT r = { 0, 0, 0, 0 };
        if (w > 0 && h > 0) {
            r.left = std::max(0, x); r.top = std::max(0, y);
            r.right = std::min((LONG)width_, (LONG)x + w); r.bottom = std::min((LONG)height_, (LONG)y + h);
            if (r.right < r.left) r.right = r.left;
            if (r.bottom < r.top) r.bottom = r.top;
        }
        ApplyScissor(r);
    }

    void ResetClipRect() override
    {
        if (!inFrame_) return;
        const D3D12_RECT r = { 0, 0, (LONG)width_, (LONG)height_ };
        ApplyScissor(r);
    }

    DeviceStatus EndFrame(uint32_t* capture, bool present) override
    {
        if (!inFrame_) return status_;
        inFrame_ = false;
        Guard([&] {
            Flush();
            ID3D12Resource* back = back_[backIndex_].Get();
            if (capture) {
                Barrier(back, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_SOURCE);
                RecordCapture(back);
                Barrier(back, D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_PRESENT);
            } else {
                Barrier(back, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PRESENT);
            }
            if (timestamps_) {
                list_->EndQuery(queryHeap_.Get(), D3D12_QUERY_TYPE_TIMESTAMP, frameIndex_ * 2 + 1);
                list_->ResolveQueryData(queryHeap_.Get(), D3D12_QUERY_TYPE_TIMESTAMP, frameIndex_ * 2, 2,
                                        queryReadback_.Get(), frameIndex_ * 2 * sizeof(UINT64));
            }
            Check(list_->Close(), "close frame list");
            SubmitSetup();   // textures created mid-frame must upload before this frame's draws
            ID3D12CommandList* lists[] = { list_.Get() };
            queue_->ExecuteCommandLists(1, lists);
            frame_.cpuMs = NowMs() - frameStart_;   // excludes the Present wait, like the D3D9 backend
            if (present) {
                const UINT flags = (opt_.syncInterval == 0 && tearing_) ? DXGI_PRESENT_ALLOW_TEARING : 0;
                const HRESULT hr = swap_->Present(opt_.syncInterval, flags);
                if (hr == DXGI_ERROR_DEVICE_REMOVED || hr == DXGI_ERROR_DEVICE_RESET) throw Fail{"Present", hr};
                Check(hr, "Present");
                occluded_ = hr == DXGI_STATUS_OCCLUDED;
                ++stats_.framesPresented;
            }
            Frame& f = frames_[frameIndex_];
            f.fence = Signal();
            f.timingPending = timestamps_;
            for (Deferred& d : frameDeferred_) { d.fence = f.fence; deferred_.push_back(d); }
            frameDeferred_.clear();
            frameIndex_ = (frameIndex_ + 1) % kFramesInFlight;
            if (capture) { Wait(f.fence); CopyCapture(capture); }
            CountValidationMessages();
        });
        return status_;
    }

    TextureHandle CreateTexture(uint32_t w, uint32_t h, const uint32_t* pixels, uint32_t pitch) override
    {
        return CreateTextureData(w, h, TextureFormat::BGRA8, pixels, pitch);
    }

    TextureHandle CreateTextureData(uint32_t w, uint32_t h, TextureFormat format, const void* data, uint32_t pitch) override
    {
        TextureHandle out;
        const FormatInfo fi = Info(format);
        if (!w || !h || w > 16384 || h > 16384 || !data || (UINT)format > (UINT)TextureFormat::BC3) return out;
        if (fi.blockDim == 4 && ((w & 3) || (h & 3))) return out;
        if (pitch < ((w + fi.blockDim - 1) / fi.blockDim) * fi.blockBytes) return out;
        if (status_ == DeviceStatus::Lost || status_ == DeviceStatus::Failed || freeDescriptors_.empty()) return out;
        Guard([&] {
            const bool expand = fi.blockBytes == 2 && !supported16_[(UINT)format - (UINT)TextureFormat::B5G5R5A1];
            const DXGI_FORMAT dxgi = expand ? kFormat : fi.dxgi;
            D3D12_RESOURCE_DESC desc = TextureDesc(w, h, dxgi);
            HeapBlock block;
            ComPtr<ID3D12Resource> res = PlaceTexture(desc, block);
            ID3D12GraphicsCommandList* list = BeginSetup();
            RecordTextureCopy(list, res.Get(), format, expand, 0, 0, w, h, data, pitch, nullptr);
            Barrier(list, res.Get(), D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
            MaybeSubmitSetup();

            const UINT descriptor = freeDescriptors_.back();
            freeDescriptors_.pop_back();
            CreateSrv(res.Get(), descriptor, dxgi);
            UINT slot = 0;
            while (slot < textures_.size() && textures_[slot].alive) ++slot;
            if (slot == textures_.size()) textures_.push_back(Texture());
            Texture& t = textures_[slot];
            t.resource = res; t.descriptor = descriptor; t.width = w; t.height = h; t.block = block;
            t.format = format; t.expanded = expand;
            t.generation = ++nextGeneration_; t.alive = true;
            out.index = slot; out.generation = t.generation;
            ++stats_.texturesCreated;
            const uint64_t bytes = (uint64_t)((w + fi.blockDim - 1) / fi.blockDim) * ((h + fi.blockDim - 1) / fi.blockDim) * fi.blockBytes;
            if (inFrame_) frame_.uploadBytes += bytes; else pendingUploadBytes_ += bytes;
        });
        return out;
    }

    bool UpdateTexture(TextureHandle h, uint32_t x, uint32_t y, uint32_t w, uint32_t hgt,
                       const uint32_t* pixels, uint32_t pitch) override
    {
        Texture* t = Find(h);
        if (!t || t->format != TextureFormat::BGRA8) return false;
        return UpdateTextureData(h, x, y, w, hgt, pixels, pitch);
    }

    bool UpdateTextureData(TextureHandle h, uint32_t x, uint32_t y, uint32_t w, uint32_t hgt,
                           const void* data, uint32_t pitch) override
    {
        Texture* t = Find(h);
        if (!t || !w || !hgt || !data || x + w > t->width || y + hgt > t->height) return false;
        const FormatInfo fi = Info(t->format);
        if (fi.blockDim == 4 && ((x | y | w | hgt) & 3)) return false;
        if (pitch < ((w + fi.blockDim - 1) / fi.blockDim) * fi.blockBytes) return false;
        return Guard([&] {
            if (inFrame_) {
                // Keep ordering with draws already recorded this frame.
                Flush();
                Barrier(t->resource.Get(), D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_COPY_DEST);
                RecordTextureCopy(list_.Get(), t->resource.Get(), t->format, t->expanded, x, y, w, hgt, data, pitch, &frames_[frameIndex_]);
                Barrier(t->resource.Get(), D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
            } else {
                ID3D12GraphicsCommandList* list = BeginSetup();
                Barrier(list, t->resource.Get(), D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_COPY_DEST);
                RecordTextureCopy(list, t->resource.Get(), t->format, t->expanded, x, y, w, hgt, data, pitch, nullptr);
                Barrier(list, t->resource.Get(), D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
                MaybeSubmitSetup();
                pendingUploadBytes_ += (uint64_t)w * hgt * fi.blockBytes / (fi.blockDim * fi.blockDim);
            }
        });
    }

    bool UpdateTextureDataForFrame(TextureHandle h, uint32_t x, uint32_t y, uint32_t w, uint32_t hgt,
                                   const void* data, uint32_t pitch) override
    {
        Texture* t = Find(h);
        if (!t || !w || !hgt || !data || x + w > t->width || y + hgt > t->height) return false;
        const FormatInfo fi = Info(t->format);
        if (fi.blockDim == 4 && ((x | y | w | hgt) & 3)) return false;
        if (pitch < ((w + fi.blockDim - 1) / fi.blockDim) * fi.blockBytes) return false;
        return Guard([&] {
            // The setup list is submitted before this frame's list (EndFrame), so the
            // copy lands before every draw of the frame, with no Flush of the batch.
            ID3D12GraphicsCommandList* list = BeginSetup();
            Barrier(list, t->resource.Get(), D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_COPY_DEST);
            RecordTextureCopy(list, t->resource.Get(), t->format, t->expanded, x, y, w, hgt, data, pitch, nullptr);
            Barrier(list, t->resource.Get(), D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
            MaybeSubmitSetup();
            const uint64_t bytes = (uint64_t)w * hgt * fi.blockBytes / (fi.blockDim * fi.blockDim);
            if (inFrame_) frame_.uploadBytes += bytes; else pendingUploadBytes_ += bytes;
        });
    }

    void DestroyTexture(TextureHandle h) override
    {
        Texture* t = Find(h);
        if (!t) return;
        if (inFrame_) {
            if (batch_.descriptor == t->descriptor) Flush();
            // Released after this frame's own fence (assigned in EndFrame).
            frameDeferred_.push_back(Deferred{ 0, t->resource, (int)t->descriptor, t->block });
        } else {
            // Outside a frame the next signal is the pending upload batch or later.
            deferred_.push_back(Deferred{ lastSignaled_ + 1, t->resource, (int)t->descriptor, t->block });
        }
        t->resource.Reset();
        t->alive = false;
        t->generation = 0;
    }

    bool Recover() override
    {
        if (status_ == DeviceStatus::Ok || status_ == DeviceStatus::Minimized) return true;
        if (status_ == DeviceStatus::Failed) return false;
        inFrame_ = false;
        occluded_ = false;
        ReleaseAll();
        try {
            CreateCore();
            status_ = DeviceStatus::Ok;
            ++stats_.recoveries;
            return true;
        } catch (const Fail& f) {
            lastError_ = f.hr;
            status_ = DeviceStatus::Failed;
            return false;
        }
    }

    bool SimulateDeviceLoss() override
    {
        ComPtr<ID3D12Device5> d5;
        if (!device_ || FAILED(device_.As(&d5))) return false;
        d5->RemoveDevice();
        return true;
    }

private:
    struct Frame {
        ComPtr<ID3D12CommandAllocator> allocator;
        ComPtr<ID3D12Resource> upload;
        uint8_t* mapped = nullptr;
        UINT64 size = 0, offset = 0, fence = 0;
        bool timingPending = false;
        std::vector<ComPtr<ID3D12Resource>> retired;   // grown-out upload buffers
    };
    struct HeapBlock { UINT heap = UINT_MAX; UINT64 offset = 0, size = 0; };
    struct TextureHeap {
        ComPtr<ID3D12Heap> heap;
        UINT64 size = 0;
        std::vector<std::pair<UINT64, UINT64>> free;   // (offset, size), sorted by offset
    };
    struct Texture {
        HeapBlock block;
        ComPtr<ID3D12Resource> resource;
        UINT descriptor = 0, width = 0, height = 0;
        uint32_t generation = 0;
        bool alive = false;
        TextureFormat format = TextureFormat::BGRA8;
        bool expanded = false;      // 16-bit source stored as BGRA8 (format not sampleable on this GPU)
    };
    struct Deferred { UINT64 fence; ComPtr<ID3D12Resource> resource; int descriptor; HeapBlock block; };
    struct SetupAllocator { ComPtr<ID3D12CommandAllocator> allocator; UINT64 fence; };
    enum PrimKind { kQuads, kTriangles, kLines };
    struct Batch {
        UINT descriptor = UINT_MAX;
        Material2D material;
        PrimKind kind = kQuads;
    };

    // ---- error handling -------------------------------------------------
    template <typename F> bool Guard(F&& body)
    {
        try { body(); return true; }
        catch (const Fail& f) {
            lastError_ = f.hr;
            inFrame_ = false;
            const bool removed = device_ && FAILED(device_->GetDeviceRemovedReason());
            status_ = (removed || f.hr == DXGI_ERROR_DEVICE_REMOVED || f.hr == DXGI_ERROR_DEVICE_RESET ||
                       f.hr == DXGI_ERROR_DEVICE_HUNG) ? DeviceStatus::Lost : DeviceStatus::Failed;
            return false;
        }
    }

    // ---- synchronization ------------------------------------------------
    UINT64 Signal()
    {
        const UINT64 v = lastSignaled_ + 1;
        Check(queue_->Signal(fence_.Get(), v), "signal fence");
        lastSignaled_ = v;
        return v;
    }

    UINT64 Completed()
    {
        const UINT64 c = fence_->GetCompletedValue();
        if (c == UINT64_MAX) throw Fail{"fence reports device removed", DXGI_ERROR_DEVICE_REMOVED};
        return c;
    }

    void Wait(UINT64 value)
    {
        if (!value || Completed() >= value) return;
        Check(fence_->SetEventOnCompletion(value, event_), "fence event");
        if (WaitForSingleObject(event_, 10000) != WAIT_OBJECT_0)
            throw Fail{"GPU fence wait timed out", DXGI_ERROR_DEVICE_HUNG};
        if (Completed() < value) throw Fail{"GPU fence incomplete", DXGI_ERROR_DEVICE_REMOVED};
    }

    void WaitIdle() { if (fence_ && queue_) { SubmitSetup(); Wait(Signal()); } }

    void Defer(const ComPtr<ID3D12Resource>& r, int descriptor, UINT64 fence)
    {
        deferred_.push_back(Deferred{ fence, r, descriptor, HeapBlock() });
    }

    void CollectDeferred()
    {
        const UINT64 done = Completed();
        size_t keep = 0;
        for (size_t i = 0; i < deferred_.size(); ++i) {
            if (deferred_[i].fence <= done) {
                if (deferred_[i].descriptor > 0) freeDescriptors_.push_back((UINT)deferred_[i].descriptor);
                deferred_[i].resource.Reset();        // release the placed resource before reusing its memory
                if (deferred_[i].block.heap != UINT_MAX) FreeBlock(deferred_[i].block);
            } else {
                deferred_[keep++] = deferred_[i];
            }
        }
        deferred_.resize(keep);
    }

    // ---- texture heaps (placed resources) ---------------------------------
    ComPtr<ID3D12Resource> PlaceTexture(D3D12_RESOURCE_DESC& desc, HeapBlock& block)
    {
        // Small textures may use 4 KB placement alignment when the driver allows it.
        desc.Alignment = D3D12_SMALL_RESOURCE_PLACEMENT_ALIGNMENT;
        D3D12_RESOURCE_ALLOCATION_INFO info = device_->GetResourceAllocationInfo(0, 1, &desc);
        if (info.Alignment != D3D12_SMALL_RESOURCE_PLACEMENT_ALIGNMENT) {
            desc.Alignment = 0;
            info = device_->GetResourceAllocationInfo(0, 1, &desc);
        }
        if (info.SizeInBytes == UINT64_MAX) throw Fail{"texture allocation info", E_INVALIDARG};
        if (!AllocBlock(info.SizeInBytes, info.Alignment, block)) throw Fail{"texture heap", E_OUTOFMEMORY};
        ComPtr<ID3D12Resource> r;
        const HRESULT hr = device_->CreatePlacedResource(heaps_[block.heap].heap.Get(), block.offset, &desc,
                                                         D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&r));
        if (FAILED(hr)) { FreeBlock(block); throw Fail{"placed texture", hr}; }
        return r;
    }

    bool AllocBlock(UINT64 size, UINT64 align, HeapBlock& out)
    {
        for (UINT h = 0; h < heaps_.size(); ++h) {
            auto& fl = heaps_[h].free;
            for (size_t i = 0; i < fl.size(); ++i) {
                const UINT64 start = AlignUp(fl[i].first, align);
                const UINT64 end = fl[i].first + fl[i].second;
                if (start + size > end) continue;
                const UINT64 before = start - fl[i].first, after = end - (start + size);
                const UINT64 blockStart = fl[i].first;
                fl.erase(fl.begin() + i);
                if (after) fl.insert(fl.begin() + i, std::make_pair(start + size, after));
                if (before) fl.insert(fl.begin() + i, std::make_pair(blockStart, before));
                out.heap = h; out.offset = start; out.size = size;
                return true;
            }
        }
        // Before growing: reclaim memory whose deferred release the GPU has already
        // passed (non-blocking). Otherwise heavy create/destroy between frames grows a
        // new heap while freed blocks only wait for the next BeginFrame to be collected.
        if (!deferred_.empty()) {
            const size_t pending = deferred_.size();
            CollectDeferred();
            if (deferred_.size() != pending) return AllocBlock(size, align, out);
        }
        TextureHeap th;
        th.size = std::max(kTextureHeapSize, AlignUp(size, D3D12_DEFAULT_RESOURCE_PLACEMENT_ALIGNMENT));
        D3D12_HEAP_DESC hd = {};
        hd.SizeInBytes = th.size;
        hd.Properties = HeapProps(D3D12_HEAP_TYPE_DEFAULT);
        hd.Alignment = D3D12_DEFAULT_RESOURCE_PLACEMENT_ALIGNMENT;
        hd.Flags = D3D12_HEAP_FLAG_ALLOW_ONLY_NON_RT_DS_TEXTURES;
        if (FAILED(device_->CreateHeap(&hd, IID_PPV_ARGS(&th.heap)))) return false;
        th.free.push_back(std::make_pair(0ull, th.size));
        heaps_.push_back(th);
        ++stats_.textureHeaps;
        return AllocBlock(size, align, out);
    }

    void FreeBlock(const HeapBlock& b)
    {
        if (b.heap >= heaps_.size()) return;
        auto& fl = heaps_[b.heap].free;
        auto it = std::lower_bound(fl.begin(), fl.end(), std::make_pair(b.offset, 0ull));
        it = fl.insert(it, std::make_pair(b.offset, b.size));
        // Coalesce with the next and previous free ranges.
        auto next = it + 1;
        if (next != fl.end() && it->first + it->second == next->first) { it->second += next->second; fl.erase(next); }
        if (it != fl.begin()) {
            auto prev = it - 1;
            if (prev->first + prev->second == it->first) { prev->second += it->second; fl.erase(it); }
        }
    }

    // ---- creation -------------------------------------------------------
    ComPtr<ID3D12Resource> Committed(const D3D12_RESOURCE_DESC& desc, D3D12_HEAP_TYPE heap, D3D12_RESOURCE_STATES state)
    {
        ComPtr<ID3D12Resource> r;
        const D3D12_HEAP_PROPERTIES props = HeapProps(heap);
        Check(device_->CreateCommittedResource(&props, D3D12_HEAP_FLAG_NONE, &desc, state, nullptr, IID_PPV_ARGS(&r)),
              "create resource");
        return r;
    }

    void CreateCore()
    {
        UINT factoryFlags = 0;
        validation_ = false;
        if (opt_.validation) {
            ComPtr<ID3D12Debug> debug;
            if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&debug)))) {
                debug->EnableDebugLayer();
                validation_ = true;
                factoryFlags = DXGI_CREATE_FACTORY_DEBUG;
            }
        }
        if (FAILED(CreateDXGIFactory2(factoryFlags, IID_PPV_ARGS(&factory_))))
            Check(CreateDXGIFactory2(0, IID_PPV_ARGS(&factory_)), "DXGI factory");

        adapter_.Reset();
        if (opt_.adapter == Adapter::Warp) {
            Check(factory_->EnumWarpAdapter(IID_PPV_ARGS(&adapter_)), "WARP adapter");
        } else {
            ComPtr<IDXGIFactory6> f6;
            const bool byPreference = SUCCEEDED(factory_.As(&f6));
            for (UINT i = 0; !adapter_; ++i) {
                ComPtr<IDXGIAdapter1> a;
                const HRESULT hr = byPreference
                    ? f6->EnumAdapterByGpuPreference(i, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE, IID_PPV_ARGS(&a))
                    : factory_->EnumAdapters1(i, &a);
                if (hr == DXGI_ERROR_NOT_FOUND) break;
                Check(hr, "enumerate adapters");
                DXGI_ADAPTER_DESC1 d = {};
                a->GetDesc1(&d);
                if (d.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) continue;
                if (SUCCEEDED(D3D12CreateDevice(a.Get(), D3D_FEATURE_LEVEL_11_0, __uuidof(ID3D12Device), nullptr)))
                    adapter_ = a;
            }
            if (!adapter_) throw Fail{"no hardware Direct3D 12 adapter", DXGI_ERROR_UNSUPPORTED};
        }
        adapter_->GetDesc1(&adapterDesc_);
        Check(D3D12CreateDevice(adapter_.Get(), D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&device_)), "D3D12 device");
        if (validation_ && FAILED(device_.As(&info_))) info_.Reset();
        const DXGI_FORMAT sixteen[3] = { DXGI_FORMAT_B5G5R5A1_UNORM, DXGI_FORMAT_B5G6R5_UNORM, DXGI_FORMAT_B4G4R4A4_UNORM };
        for (int i = 0; i < 3; ++i) {
            D3D12_FEATURE_DATA_FORMAT_SUPPORT fs = { sixteen[i] };
            supported16_[i] = SUCCEEDED(device_->CheckFeatureSupport(D3D12_FEATURE_FORMAT_SUPPORT, &fs, sizeof(fs))) &&
                              (fs.Support1 & D3D12_FORMAT_SUPPORT1_TEXTURE2D) && (fs.Support1 & D3D12_FORMAT_SUPPORT1_SHADER_SAMPLE);
        }

        D3D12_COMMAND_QUEUE_DESC q = {};
        q.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
        Check(device_->CreateCommandQueue(&q, IID_PPV_ARGS(&queue_)), "command queue");
        Check(device_->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence_)), "fence");
        lastSignaled_ = 0;
        event_ = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        if (!event_) throw Fail{"fence event", HRESULT_FROM_WIN32(GetLastError())};

        // Uncapped presentation (syncInterval 0) in a window needs tearing support.
        tearing_ = false;
        {
            ComPtr<IDXGIFactory5> f5;
            BOOL allow = FALSE;
            if (SUCCEEDED(factory_.As(&f5)) &&
                SUCCEEDED(f5->CheckFeatureSupport(DXGI_FEATURE_PRESENT_ALLOW_TEARING, &allow, sizeof(allow))) && allow)
                tearing_ = true;
        }
        swapFlags_ = tearing_ ? DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING : 0;
        DXGI_SWAP_CHAIN_DESC1 sc = {};
        sc.Width = width_; sc.Height = height_; sc.Format = kFormat; sc.SampleDesc.Count = 1;
        sc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT; sc.BufferCount = kBackBuffers;
        sc.Scaling = DXGI_SCALING_STRETCH; sc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
        sc.Flags = swapFlags_;
        ComPtr<IDXGISwapChain1> sc1;
        Check(factory_->CreateSwapChainForHwnd(queue_.Get(), hwnd_, &sc, nullptr, nullptr, &sc1), "swap chain");
        factory_->MakeWindowAssociation(hwnd_, DXGI_MWA_NO_ALT_ENTER);   // FlyFF owns fullscreen switching
        Check(sc1.As(&swap_), "swap chain 3");

        D3D12_DESCRIPTOR_HEAP_DESC h = {};
        h.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV; h.NumDescriptors = kBackBuffers;
        Check(device_->CreateDescriptorHeap(&h, IID_PPV_ARGS(&rtvHeap_)), "RTV heap");
        rtvStride_ = device_->GetDescriptorHandleIncrementSize(h.Type);
        CreateBackBufferViews();

        h.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV; h.NumDescriptors = kMaxTextures;
        h.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
        Check(device_->CreateDescriptorHeap(&h, IID_PPV_ARGS(&srvHeap_)), "SRV heap");
        srvStride_ = device_->GetDescriptorHandleIncrementSize(h.Type);
        freeDescriptors_.clear();
        for (UINT i = kMaxTextures - 1; i >= 1; --i) freeDescriptors_.push_back(i);

        for (UINT i = 0; i < kFramesInFlight; ++i) {
            Frame& f = frames_[i];
            Check(device_->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&f.allocator)), "frame allocator");
            CreateUpload(f, kUploadChunk);
            f.fence = 0; f.timingPending = false;
        }
        frameIndex_ = 0;
        Check(device_->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, frames_[0].allocator.Get(), nullptr,
                                         IID_PPV_ARGS(&list_)), "frame list");
        Check(list_->Close(), "close frame list");

        CreatePipelineLayout();
        CreateTimestamps();
        CreateStaticResources();
    }

    void CreateUpload(Frame& f, UINT64 size)
    {
        f.upload = Committed(BufferDesc(size), D3D12_HEAP_TYPE_UPLOAD, D3D12_RESOURCE_STATE_GENERIC_READ);
        const D3D12_RANGE none = { 0, 0 };
        void* p = nullptr;
        Check(f.upload->Map(0, &none, &p), "map upload ring");
        f.mapped = (uint8_t*)p; f.size = size; f.offset = 0;
    }

    void CreateBackBufferViews()
    {
        for (UINT i = 0; i < kBackBuffers; ++i) {
            Check(swap_->GetBuffer(i, IID_PPV_ARGS(&back_[i])), "back buffer");
            device_->CreateRenderTargetView(back_[i].Get(), nullptr, Rtv(i));
        }
    }

    void CreatePipelineLayout()
    {
        D3D12_ROOT_PARAMETER params[2] = {};
        params[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
        params[0].Constants.Num32BitValues = 8;
        params[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
        D3D12_DESCRIPTOR_RANGE range = {};
        range.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV; range.NumDescriptors = 1;
        params[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
        params[1].DescriptorTable.NumDescriptorRanges = 1;
        params[1].DescriptorTable.pDescriptorRanges = &range;
        params[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

        // s0 point/wrap, s1 linear/wrap, s2 point/clamp, s3 linear/clamp (D3D9 default: wrap).
        D3D12_STATIC_SAMPLER_DESC s[4] = {};
        for (UINT i = 0; i < 4; ++i) {
            s[i].Filter = (i & 1) ? D3D12_FILTER_MIN_MAG_MIP_LINEAR : D3D12_FILTER_MIN_MAG_MIP_POINT;
            s[i].AddressU = s[i].AddressV = s[i].AddressW = (i & 2) ? D3D12_TEXTURE_ADDRESS_MODE_CLAMP : D3D12_TEXTURE_ADDRESS_MODE_WRAP;
            s[i].MaxAnisotropy = 1; s[i].ComparisonFunc = D3D12_COMPARISON_FUNC_ALWAYS;
            s[i].MaxLOD = D3D12_FLOAT32_MAX; s[i].ShaderRegister = i;
            s[i].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
        }
        D3D12_ROOT_SIGNATURE_DESC desc = {};
        desc.NumParameters = 2; desc.pParameters = params;
        desc.NumStaticSamplers = 4; desc.pStaticSamplers = s;
        desc.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;
        ComPtr<ID3DBlob> blob, errors;
        Check(D3D12SerializeRootSignature(&desc, D3D_ROOT_SIGNATURE_VERSION_1, &blob, &errors), "serialize root signature");
        Check(device_->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(), IID_PPV_ARGS(&root_)),
              "root signature");

        const UINT flags = D3DCOMPILE_ENABLE_STRICTNESS | D3DCOMPILE_OPTIMIZATION_LEVEL3;
        Check(D3DCompile(kShader, sizeof(kShader) - 1, "flyff2d", nullptr, nullptr, "vs", "vs_5_0", flags, 0, &vs_, &errors),
              "compile vertex shader");
        Check(D3DCompile(kShader, sizeof(kShader) - 1, "flyff2d", nullptr, nullptr, "ps", "ps_5_0", flags, 0, &ps_, &errors),
              "compile pixel shader");
        pipelines_.clear();
    }

    ID3D12PipelineState* Pipeline(BlendMode blend, bool lines)
    {
        const UINT key = (UINT)blend | (lines ? 0x100u : 0u);
        auto it = pipelines_.find(key);
        if (it != pipelines_.end()) return it->second.Get();

        static const D3D12_INPUT_ELEMENT_DESC layout[] = {
            { "POSITION", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
            { "COLOR", 0, DXGI_FORMAT_R8G8B8A8_UNORM, 0, 8, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
            { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 12, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
        };
        D3D12_GRAPHICS_PIPELINE_STATE_DESC p = {};
        p.pRootSignature = root_.Get();
        p.VS = { vs_->GetBufferPointer(), vs_->GetBufferSize() };
        p.PS = { ps_->GetBufferPointer(), ps_->GetBufferSize() };
        p.InputLayout = { layout, 3 };
        p.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID;
        p.RasterizerState.CullMode = D3D12_CULL_MODE_NONE;
        p.RasterizerState.DepthClipEnable = TRUE;
        D3D12_RENDER_TARGET_BLEND_DESC& b = p.BlendState.RenderTarget[0];
        b.RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
        b.LogicOp = D3D12_LOGIC_OP_NOOP;
        b.BlendOp = b.BlendOpAlpha = D3D12_BLEND_OP_ADD;
        // Direct3D 9 applies SRCBLEND/DESTBLEND to alpha too (no separate alpha blend).
        switch (blend) {
        case BlendMode::Alpha:
            b.BlendEnable = TRUE;
            b.SrcBlend = b.SrcBlendAlpha = D3D12_BLEND_SRC_ALPHA;
            b.DestBlend = b.DestBlendAlpha = D3D12_BLEND_INV_SRC_ALPHA;
            break;
        case BlendMode::Additive:
            b.BlendEnable = TRUE;
            b.SrcBlend = b.SrcBlendAlpha = D3D12_BLEND_SRC_ALPHA;
            b.DestBlend = b.DestBlendAlpha = D3D12_BLEND_ONE;
            break;
        case BlendMode::Premultiplied:
            b.BlendEnable = TRUE;
            b.SrcBlend = b.SrcBlendAlpha = D3D12_BLEND_ONE;
            b.DestBlend = b.DestBlendAlpha = D3D12_BLEND_INV_SRC_ALPHA;
            break;
        default:
            b.BlendEnable = FALSE;
            b.SrcBlend = b.SrcBlendAlpha = D3D12_BLEND_ONE;
            b.DestBlend = b.DestBlendAlpha = D3D12_BLEND_ZERO;
            break;
        }
        p.DepthStencilState.DepthEnable = FALSE;
        p.DepthStencilState.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO;
        p.DepthStencilState.DepthFunc = D3D12_COMPARISON_FUNC_ALWAYS;
        p.SampleMask = UINT_MAX;
        p.PrimitiveTopologyType = lines ? D3D12_PRIMITIVE_TOPOLOGY_TYPE_LINE : D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
        p.NumRenderTargets = 1; p.RTVFormats[0] = kFormat; p.SampleDesc.Count = 1;
        ComPtr<ID3D12PipelineState> pso;
        Check(device_->CreateGraphicsPipelineState(&p, IID_PPV_ARGS(&pso)), "pipeline state");
        ++stats_.pipelinesCreated;
        pipelines_[key] = pso;
        return pso.Get();
    }

    void CreateTimestamps()
    {
        timestamps_ = false;
        UINT64 freq = 0;
        if (FAILED(queue_->GetTimestampFrequency(&freq)) || !freq) return;
        D3D12_QUERY_HEAP_DESC q = {};
        q.Type = D3D12_QUERY_HEAP_TYPE_TIMESTAMP; q.Count = kFramesInFlight * 2;
        if (FAILED(device_->CreateQueryHeap(&q, IID_PPV_ARGS(&queryHeap_)))) return;
        queryReadback_ = Committed(BufferDesc(q.Count * sizeof(UINT64)), D3D12_HEAP_TYPE_READBACK, D3D12_RESOURCE_STATE_COPY_DEST);
        timestampFreq_ = freq;
        timestamps_ = true;
    }

    void ReadTimestamps(UINT slot)
    {
        Frame& f = frames_[slot];
        if (!f.timingPending) return;
        f.timingPending = false;
        const D3D12_RANGE range = { slot * 2 * sizeof(UINT64), (slot * 2 + 2) * sizeof(UINT64) };
        void* p = nullptr;
        if (FAILED(queryReadback_->Map(0, &range, &p))) return;
        const UINT64* t = (const UINT64*)((const uint8_t*)p + range.Begin);
        if (t[1] >= t[0]) lastGpuMs_ = (double)(t[1] - t[0]) * 1000.0 / (double)timestampFreq_;
        const D3D12_RANGE none = { 0, 0 };
        queryReadback_->Unmap(0, &none);
    }

    void CreateStaticResources()
    {
        // 16-bit quad index buffer: TL,TR,BL / BL,TR,BR per quad (triangle-strip vertex order).
        std::vector<uint16_t> idx(kMaxQuadsPerDraw * 6);
        for (UINT q = 0; q < kMaxQuadsPerDraw; ++q) {
            const uint16_t v = (uint16_t)(q * 4);
            uint16_t* o = &idx[q * 6];
            o[0] = v; o[1] = (uint16_t)(v + 1); o[2] = (uint16_t)(v + 2);
            o[3] = (uint16_t)(v + 2); o[4] = (uint16_t)(v + 1); o[5] = (uint16_t)(v + 3);
        }
        const UINT64 bytes = idx.size() * sizeof(uint16_t);
        indexBuffer_ = Committed(BufferDesc(bytes), D3D12_HEAP_TYPE_DEFAULT, D3D12_RESOURCE_STATE_COPY_DEST);
        ComPtr<ID3D12Resource> staging = Committed(BufferDesc(bytes), D3D12_HEAP_TYPE_UPLOAD, D3D12_RESOURCE_STATE_GENERIC_READ);
        void* p = nullptr;
        const D3D12_RANGE none = { 0, 0 };
        Check(staging->Map(0, &none, &p), "map index staging");
        std::memcpy(p, idx.data(), (size_t)bytes);
        staging->Unmap(0, nullptr);

        // Built-in 1x1 white texture (descriptor 0) for untextured draws.
        const D3D12_RESOURCE_DESC wd = TextureDesc(1, 1);
        white_ = Committed(wd, D3D12_HEAP_TYPE_DEFAULT, D3D12_RESOURCE_STATE_COPY_DEST);
        const uint32_t whitePixel = 0xFFFFFFFFu;

        ID3D12GraphicsCommandList* list = BeginSetup();
        list->CopyBufferRegion(indexBuffer_.Get(), 0, staging.Get(), 0, bytes);
        Barrier(list, indexBuffer_.Get(), D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_INDEX_BUFFER);
        RecordTextureCopy(list, white_.Get(), TextureFormat::BGRA8, false, 0, 0, 1, 1, &whitePixel, 4, nullptr);
        Barrier(list, white_.Get(), D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
        setupStaging_.push_back(staging);
        SubmitSetup();
        CreateSrv(white_.Get(), 0);

        indexView_.BufferLocation = indexBuffer_->GetGPUVirtualAddress();
        indexView_.SizeInBytes = (UINT)bytes;
        indexView_.Format = DXGI_FORMAT_R16_UINT;
    }

    void CreateSrv(ID3D12Resource* r, UINT descriptor, DXGI_FORMAT format = kFormat)
    {
        D3D12_SHADER_RESOURCE_VIEW_DESC v = {};
        v.Format = format; v.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
        v.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
        v.Texture2D.MipLevels = 1;
        D3D12_CPU_DESCRIPTOR_HANDLE h = srvHeap_->GetCPUDescriptorHandleForHeapStart();
        h.ptr += (SIZE_T)descriptor * srvStride_;
        device_->CreateShaderResourceView(r, &v, h);
    }

    void ReleaseAll()
    {
        // Safe on a removed device: nothing here waits on the GPU.
        textures_.clear();
        deferred_.clear();
        frameDeferred_.clear();
        heaps_.clear();
        setupAllocators_.clear();
        setupStaging_.clear(); setupRing_.Reset(); setupRingMapped_ = nullptr; setupRingOffset_ = 0;
        bigStaging_.clear(); ringPool_.clear();
        setupOpen_ = false; setupPendingBytes_ = 0;
        pipelines_.clear();
        for (Frame& f : frames_) { f = Frame(); }
        for (UINT i = 0; i < kBackBuffers; ++i) back_[i].Reset();
        captureReadback_.Reset(); captureBytes_ = 0;
        indexBuffer_.Reset(); white_.Reset();
        queryHeap_.Reset(); queryReadback_.Reset();
        list_.Reset(); setupList_.Reset();
        root_.Reset(); vs_.Reset(); ps_.Reset();
        rtvHeap_.Reset(); srvHeap_.Reset();
        swap_.Reset(); fence_.Reset(); queue_.Reset(); info_.Reset(); device_.Reset();
        adapter_.Reset(); factory_.Reset();
        if (event_) { CloseHandle(event_); event_ = nullptr; }
        batch_ = Batch(); cpuVertices_.clear();
    }

    // ---- setup submissions (texture/index uploads outside the frame list) ----
    // Uploads accumulate in one open setup list and are submitted together.
    ID3D12GraphicsCommandList* BeginSetup()
    {
        if (setupOpen_) return setupList_.Get();
        const UINT64 done = Completed();
        SetupAllocator* chosen = nullptr;
        for (SetupAllocator& a : setupAllocators_) if (a.fence <= done) { chosen = &a; break; }
        if (!chosen) {
            setupAllocators_.push_back(SetupAllocator());
            chosen = &setupAllocators_.back();
            Check(device_->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&chosen->allocator)),
                  "setup allocator");
            chosen->fence = 0;
        }
        Check(chosen->allocator->Reset(), "reset setup allocator");
        if (!setupList_) {
            Check(device_->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, chosen->allocator.Get(), nullptr,
                                             IID_PPV_ARGS(&setupList_)), "setup list");
        } else {
            Check(setupList_->Reset(chosen->allocator.Get(), nullptr), "reset setup list");
        }
        currentSetup_ = (UINT)(chosen - setupAllocators_.data());
        setupOpen_ = true;
        return setupList_.Get();
    }

    void SubmitSetup()
    {
        if (!setupOpen_) return;
        setupOpen_ = false;
        Check(setupList_->Close(), "close setup list");
        ID3D12CommandList* lists[] = { setupList_.Get() };
        queue_->ExecuteCommandLists(1, lists);
        const UINT64 v = Signal();
        setupAllocators_[currentSetup_].fence = v;
        for (auto& r : setupStaging_) Defer(r, -1, v);   // retired staging chunks
        setupStaging_.clear();
        for (BigStaging& b : bigStaging_) if (b.fence == kBigInUse) b.fence = v;
        for (BigStaging& b : ringPool_) if (b.fence == kBigInUse) b.fence = v;
        setupPendingBytes_ = 0;
        setupRingFence_ = v;
    }

    void MaybeSubmitSetup() { if (setupPendingBytes_ >= kSetupSubmitThreshold) SubmitSetup(); }

    UINT64 AllocSetup(UINT64 bytes, UINT64 align, ID3D12Resource** buffer, uint8_t** mapped)
    {
        setupPendingBytes_ += bytes;
        if (bytes > kSetupChunk / 2) {
            // Large upload: a dedicated buffer from a small pool, reused once the batch
            // that last used it has completed (a 1080p readback every frame would
            // otherwise create and destroy an 8 MB committed buffer per frame).
            const UINT64 done = Completed();
            BigStaging* pick = nullptr;
            for (BigStaging& b : bigStaging_)
                if (b.fence != kBigInUse && b.fence <= done && b.size >= bytes && (!pick || b.size < pick->size)) pick = &b;
            if (!pick) {
                if (bigStaging_.size() >= kBigStagingMax) {      // drop the smallest idle one
                    auto victim = bigStaging_.end();
                    for (auto it = bigStaging_.begin(); it != bigStaging_.end(); ++it)
                        if (it->fence != kBigInUse && (victim == bigStaging_.end() || it->size < victim->size)) victim = it;
                    if (victim != bigStaging_.end()) { Defer(victim->res, -1, victim->fence); bigStaging_.erase(victim); }
                }
                BigStaging b;
                b.size = AlignUp(bytes, 1ull << 20);
                b.res = Committed(BufferDesc(b.size), D3D12_HEAP_TYPE_UPLOAD, D3D12_RESOURCE_STATE_GENERIC_READ);
                void* p = nullptr;
                const D3D12_RANGE none = { 0, 0 };
                Check(b.res->Map(0, &none, &p), "map large staging");
                b.mapped = (uint8_t*)p;
                bigStaging_.push_back(b);
                pick = &bigStaging_.back();
            }
            pick->fence = kBigInUse;                               // set to this batch's fence in SubmitSetup
            *buffer = pick->res.Get(); *mapped = pick->mapped;
            return 0;
        }
        UINT64 at = AlignUp(setupRingOffset_, align);
        if (!setupRing_ || at + bytes > kSetupChunk) {
            // Retire the full chunk: it is reused once this batch completes, which is
            // after every earlier batch that used it. Steady per-frame uploads (a
            // deferred readback every frame) then cycle through a few chunks instead
            // of creating and mapping a new 8 MB buffer every couple of frames.
            if (setupRing_) {
                BigStaging old; old.res = setupRing_; old.mapped = setupRingMapped_; old.size = kSetupChunk; old.fence = kBigInUse;
                ringPool_.push_back(old);
            }
            setupRing_.Reset(); setupRingMapped_ = nullptr;
            const UINT64 done = Completed();
            for (size_t i = 0; i < ringPool_.size(); ++i) {
                if (ringPool_[i].fence != kBigInUse && ringPool_[i].fence <= done) {
                    setupRing_ = ringPool_[i].res; setupRingMapped_ = ringPool_[i].mapped;
                    ringPool_.erase(ringPool_.begin() + i);
                    break;
                }
            }
            while (ringPool_.size() > kRingPoolMax) {                // keep the pool small
                auto victim = std::find_if(ringPool_.begin(), ringPool_.end(), [](const BigStaging& b) { return b.fence != kBigInUse; });
                if (victim == ringPool_.end()) break;
                Defer(victim->res, -1, victim->fence);
                ringPool_.erase(victim);
            }
            if (!setupRing_) {
                setupRing_ = Committed(BufferDesc(kSetupChunk), D3D12_HEAP_TYPE_UPLOAD, D3D12_RESOURCE_STATE_GENERIC_READ);
                void* p = nullptr;
                const D3D12_RANGE none = { 0, 0 };
                Check(setupRing_->Map(0, &none, &p), "map setup ring");
                setupRingMapped_ = (uint8_t*)p;
            }
            at = 0;
        }
        setupRingOffset_ = at + bytes;
        *buffer = setupRing_.Get(); *mapped = setupRingMapped_ + at;
        return at;
    }

    // Copies a texel rectangle into a texture. Staging comes from the frame
    // upload ring when `frame` is given, otherwise from the setup staging ring.
    void RecordTextureCopy(ID3D12GraphicsCommandList* list, ID3D12Resource* dst, TextureFormat src, bool expand,
                           UINT x, UINT y, UINT w, UINT h, const void* data, UINT pitch, Frame* frame)
    {
        const FormatInfo fi = Info(src);
        const UINT rows = (h + fi.blockDim - 1) / fi.blockDim;
        const UINT srcRowBytes = ((w + fi.blockDim - 1) / fi.blockDim) * fi.blockBytes;
        const UINT dstRowBytes = expand ? w * 4 : srcRowBytes;
        const UINT rowPitch = (UINT)AlignUp(dstRowBytes, D3D12_TEXTURE_DATA_PITCH_ALIGNMENT);
        const UINT64 bytes = (UINT64)rowPitch * rows;
        uint8_t* dstBytes = nullptr;
        UINT64 offset = 0;
        ID3D12Resource* stagingBuffer = nullptr;
        if (frame) {
            offset = AllocUpload(*frame, bytes, D3D12_TEXTURE_DATA_PLACEMENT_ALIGNMENT);
            dstBytes = frame->mapped + offset;
            stagingBuffer = frame->upload.Get();
        } else {
            offset = AllocSetup(bytes, D3D12_TEXTURE_DATA_PLACEMENT_ALIGNMENT, &stagingBuffer, &dstBytes);
        }
        for (UINT row = 0; row < rows; ++row) {
            const uint8_t* in = (const uint8_t*)data + (UINT64)row * pitch;
            uint8_t* out = dstBytes + (UINT64)row * rowPitch;
            if (expand) {
                for (UINT i = 0; i < w; ++i) {
                    uint16_t v; std::memcpy(&v, in + i * 2, 2);
                    const uint32_t c = Expand16(src, v);
                    std::memcpy(out + i * 4, &c, 4);
                }
            } else {
                std::memcpy(out, in, srcRowBytes);
            }
        }

        D3D12_TEXTURE_COPY_LOCATION from = {};
        from.pResource = stagingBuffer;
        from.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
        from.PlacedFootprint.Offset = offset;
        from.PlacedFootprint.Footprint.Format = expand ? kFormat : fi.dxgi;
        from.PlacedFootprint.Footprint.Width = w;
        from.PlacedFootprint.Footprint.Height = h;
        from.PlacedFootprint.Footprint.Depth = 1;
        from.PlacedFootprint.Footprint.RowPitch = rowPitch;
        D3D12_TEXTURE_COPY_LOCATION to = {};
        to.pResource = dst;
        to.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
        list->CopyTextureRegion(&to, x, y, 0, &from, nullptr);
    }

    // ---- per-frame upload ring -----------------------------------------
    UINT64 AllocUpload(Frame& f, UINT64 bytes, UINT64 align)
    {
        UINT64 at = AlignUp(f.offset, align);
        if (at + bytes > f.size) {
            // Grow: the old buffer may still be referenced by commands recorded
            // this frame, so it is retired until this frame slot is reused.
            f.retired.push_back(f.upload);
            CreateUpload(f, std::max(f.size * 2, AlignUp(bytes, 65536) * 2));
            at = 0;
        }
        f.offset = at + bytes;
        frame_.uploadBytes += bytes;
        return at;
    }

    // ---- drawing --------------------------------------------------------
    Texture* Find(TextureHandle h)
    {
        if (!h.Valid() || h.index >= textures_.size()) return nullptr;
        Texture& t = textures_[h.index];
        return (t.alive && t.generation == h.generation) ? &t : nullptr;
    }

    void BindFrameState()
    {
        ID3D12DescriptorHeap* heaps[] = { srvHeap_.Get() };
        list_->SetDescriptorHeaps(1, heaps);
        list_->SetGraphicsRootSignature(root_.Get());
        const D3D12_VIEWPORT vp = { 0, 0, (float)width_, (float)height_, 0, 1 };
        const D3D12_RECT sc = { 0, 0, (LONG)width_, (LONG)height_ };
        list_->RSSetViewports(1, &vp);
        list_->RSSetScissorRects(1, &sc);
        list_->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        list_->IASetIndexBuffer(&indexView_);
        const float scale[2] = { 2.0f / (float)width_, 2.0f / (float)height_ };
        const float offset = 0.5f;
        list_->SetGraphicsRoot32BitConstants(0, 2, scale, 0);
        list_->SetGraphicsRoot32BitConstants(0, 1, &offset, 2);
        boundPipeline_ = nullptr;
        boundDescriptor_ = UINT_MAX;
        boundTopology_ = 0;
        materialBound_ = false;
        scissor_ = sc;
        batch_ = Batch();
        cpuVertices_.clear();
    }

    void Submit(TextureHandle t, const Material2D& m, PrimKind kind, const Vertex2D* v, uint32_t count, uint32_t per)
    {
        if (!inFrame_ || !v || !count || (UINT)m.blend >= (UINT)BlendMode::Count) return;
        UINT descriptor = 0;
        if (t.Valid()) {
            Texture* tex = Find(t);
            if (!tex) return;          // stale handle: draw nothing
            descriptor = tex->descriptor;
        }
        if (!cpuVertices_.empty() && (batch_.descriptor != descriptor || batch_.material != m || batch_.kind != kind))
            Flush();
        batch_.descriptor = descriptor; batch_.material = m; batch_.kind = kind;
        cpuVertices_.insert(cpuVertices_.end(), v, v + (size_t)count * per);
        if (kind == kQuads) frame_.quads += count; else if (kind == kTriangles) frame_.triangles += count; else frame_.lines += count;
    }

    void Flush()
    {
        if (cpuVertices_.empty()) return;
        Guard([&] {
            const Material2D& m = batch_.material;
            const bool lines = batch_.kind == kLines;
            ID3D12PipelineState* pso = Pipeline(m.blend, lines);
            if (pso != boundPipeline_) { list_->SetPipelineState(pso); boundPipeline_ = pso; ++frame_.stateChanges; }
            if ((int)lines != boundTopology_) {
                list_->IASetPrimitiveTopology(lines ? D3D_PRIMITIVE_TOPOLOGY_LINELIST : D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
                boundTopology_ = (int)lines;
            }
            if (batch_.descriptor != boundDescriptor_) {
                D3D12_GPU_DESCRIPTOR_HANDLE g = srvHeap_->GetGPUDescriptorHandleForHeapStart();
                g.ptr += (UINT64)batch_.descriptor * srvStride_;
                list_->SetGraphicsRootDescriptorTable(1, g);
                boundDescriptor_ = batch_.descriptor;
                ++frame_.stateChanges;
            }
            if (!materialBound_ || m.filter != boundMaterial_.filter || m.address != boundMaterial_.address ||
                PackOp(m.colorOp, m.colorArg1, m.colorArg2) != PackOp(boundMaterial_.colorOp, boundMaterial_.colorArg1, boundMaterial_.colorArg2) ||
                PackOp(m.alphaOp, m.alphaArg1, m.alphaArg2) != PackOp(boundMaterial_.alphaOp, boundMaterial_.alphaArg1, boundMaterial_.alphaArg2) ||
                m.textureFactor != boundMaterial_.textureFactor || m.alphaRef != boundMaterial_.alphaRef) {
                const UINT c[4] = { (m.filter == Filter::Linear ? 1u : 0u) | (m.address == Address::Clamp ? 2u : 0u) | (UINT)m.alphaRef << 8,
                                    PackOp(m.colorOp, m.colorArg1, m.colorArg2), PackOp(m.alphaOp, m.alphaArg1, m.alphaArg2),
                                    m.textureFactor };
                list_->SetGraphicsRoot32BitConstants(0, 4, c, 3);
                boundMaterial_ = m; materialBound_ = true;
            }
            Frame& f = frames_[frameIndex_];
            const bool quads = batch_.kind == kQuads;
            const UINT per = quads ? 4 : (lines ? 2 : 3);
            const UINT maxPrims = quads ? kMaxQuadsPerDraw : 0xFFFFFFu;
            const UINT total = (UINT)(cpuVertices_.size() / per);
            for (UINT first = 0; first < total; first += maxPrims) {
                const UINT n = std::min(maxPrims, total - first);
                const UINT64 bytes = (UINT64)n * per * sizeof(Vertex2D);
                const UINT64 at = AllocUpload(f, bytes, 16);
                std::memcpy(f.mapped + at, &cpuVertices_[(size_t)first * per], (size_t)bytes);
                D3D12_VERTEX_BUFFER_VIEW vb = {};
                vb.BufferLocation = f.upload->GetGPUVirtualAddress() + at;
                vb.SizeInBytes = (UINT)bytes; vb.StrideInBytes = sizeof(Vertex2D);
                list_->IASetVertexBuffers(0, 1, &vb);
                if (quads) list_->DrawIndexedInstanced(n * 6, 1, 0, 0, 0);
                else list_->DrawInstanced(n * per, 1, 0, 0);
                ++frame_.drawCalls;
            }
        });
        cpuVertices_.clear();
    }

    void ApplyScissor(const D3D12_RECT& r)
    {
        if (r.left == scissor_.left && r.top == scissor_.top && r.right == scissor_.right && r.bottom == scissor_.bottom) return;
        Flush();
        list_->RSSetScissorRects(1, &r);
        scissor_ = r;
        ++frame_.stateChanges;
    }

    // ---- capture --------------------------------------------------------
    void RecordCapture(ID3D12Resource* back)
    {
        const D3D12_RESOURCE_DESC d = back->GetDesc();
        UINT64 bytes = 0;
        device_->GetCopyableFootprints(&d, 0, 1, 0, &captureFootprint_, nullptr, nullptr, &bytes);
        if (!captureReadback_ || captureBytes_ < bytes) {
            captureReadback_ = Committed(BufferDesc(bytes), D3D12_HEAP_TYPE_READBACK, D3D12_RESOURCE_STATE_COPY_DEST);
            captureBytes_ = bytes;
        }
        D3D12_TEXTURE_COPY_LOCATION from = {};
        from.pResource = back; from.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
        D3D12_TEXTURE_COPY_LOCATION to = {};
        to.pResource = captureReadback_.Get(); to.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
        to.PlacedFootprint = captureFootprint_;
        list_->CopyTextureRegion(&to, 0, 0, 0, &from, nullptr);
    }

    void CopyCapture(uint32_t* out)
    {
        const D3D12_RANGE range = { 0, (SIZE_T)captureBytes_ };
        void* p = nullptr;
        Check(captureReadback_->Map(0, &range, &p), "map capture");
        const uint8_t* src = (const uint8_t*)p + captureFootprint_.Offset;
        for (UINT y = 0; y < height_; ++y)
            std::memcpy(out + (size_t)y * width_, src + (UINT64)y * captureFootprint_.Footprint.RowPitch, (size_t)width_ * 4);
        const D3D12_RANGE none = { 0, 0 };
        captureReadback_->Unmap(0, &none);
    }

    void CountValidationMessages()
    {
        if (!info_) return;
        const UINT64 n = info_->GetNumStoredMessages();
        for (UINT64 i = 0; i < n; ++i) {
            SIZE_T len = 0;
            info_->GetMessage(i, nullptr, &len);
            std::vector<uint8_t> buf(len);
            D3D12_MESSAGE* m = (D3D12_MESSAGE*)buf.data();
            if (SUCCEEDED(info_->GetMessage(i, m, &len)) &&
                (m->Severity == D3D12_MESSAGE_SEVERITY_ERROR || m->Severity == D3D12_MESSAGE_SEVERITY_CORRUPTION)) {
                ++stats_.validationMessages;
                OutputDebugStringA(m->pDescription);
                OutputDebugStringA("\n");
            }
        }
        info_->ClearStoredMessages();
    }

    // ---- helpers --------------------------------------------------------
    D3D12_CPU_DESCRIPTOR_HANDLE Rtv(UINT i) const
    {
        D3D12_CPU_DESCRIPTOR_HANDLE h = rtvHeap_->GetCPUDescriptorHandleForHeapStart();
        h.ptr += (SIZE_T)i * rtvStride_;
        return h;
    }

    void Barrier(ID3D12Resource* r, D3D12_RESOURCE_STATES before, D3D12_RESOURCE_STATES after)
    {
        Barrier(list_.Get(), r, before, after);
    }

    static void Barrier(ID3D12GraphicsCommandList* list, ID3D12Resource* r, D3D12_RESOURCE_STATES before,
                        D3D12_RESOURCE_STATES after)
    {
        D3D12_RESOURCE_BARRIER b = {};
        b.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        b.Transition.pResource = r;
        b.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
        b.Transition.StateBefore = before; b.Transition.StateAfter = after;
        list->ResourceBarrier(1, &b);
    }

    CreateOptions opt_;
    HWND hwnd_;
    DeviceStatus status_ = DeviceStatus::Failed;
    HRESULT lastError_ = S_OK;
    bool validation_ = false, inFrame_ = false, timestamps_ = false, occluded_ = false;
    UINT width_ = 0, height_ = 0;

    ComPtr<IDXGIFactory4> factory_;
    ComPtr<IDXGIAdapter1> adapter_;
    DXGI_ADAPTER_DESC1 adapterDesc_ = {};
    ComPtr<ID3D12Device> device_;
    ComPtr<ID3D12InfoQueue> info_;
    ComPtr<ID3D12CommandQueue> queue_;
    ComPtr<IDXGISwapChain3> swap_;
    ComPtr<ID3D12Fence> fence_;
    HANDLE event_ = nullptr;
    UINT64 lastSignaled_ = 0;

    ComPtr<ID3D12DescriptorHeap> rtvHeap_, srvHeap_;
    UINT rtvStride_ = 0, srvStride_ = 0;
    ComPtr<ID3D12Resource> back_[kBackBuffers];
    UINT backIndex_ = 0;

    Frame frames_[kFramesInFlight];
    UINT frameIndex_ = 0;
    ComPtr<ID3D12GraphicsCommandList> list_, setupList_;
    std::vector<SetupAllocator> setupAllocators_;
    UINT currentSetup_ = 0;
    bool setupOpen_ = false;
    std::vector<ComPtr<ID3D12Resource>> setupStaging_;
    struct BigStaging { ComPtr<ID3D12Resource> res; uint8_t* mapped = nullptr; UINT64 size = 0, fence = 0; };
    static constexpr UINT64 kBigInUse = ~0ull;
    static constexpr size_t kBigStagingMax = 6;
    std::vector<BigStaging> bigStaging_;
    static constexpr size_t kRingPoolMax = 4;
    std::vector<BigStaging> ringPool_;              // retired setup-ring chunks awaiting reuse
    ComPtr<ID3D12Resource> setupRing_;
    uint8_t* setupRingMapped_ = nullptr;
    UINT64 setupRingOffset_ = 0, setupPendingBytes_ = 0, setupRingFence_ = 0;
    bool tearing_ = false;
    UINT swapFlags_ = 0;

    ComPtr<ID3D12RootSignature> root_;
    ComPtr<ID3DBlob> vs_, ps_;
    std::unordered_map<UINT, ComPtr<ID3D12PipelineState>> pipelines_;
    ComPtr<ID3D12Resource> indexBuffer_, white_;
    D3D12_INDEX_BUFFER_VIEW indexView_ = {};

    std::vector<Texture> textures_;
    std::vector<TextureHeap> heaps_;
    std::vector<UINT> freeDescriptors_;
    std::vector<Deferred> deferred_, frameDeferred_;
    uint32_t nextGeneration_ = 0;

    ComPtr<ID3D12QueryHeap> queryHeap_;
    ComPtr<ID3D12Resource> queryReadback_;
    UINT64 timestampFreq_ = 0;
    double lastGpuMs_ = -1;

    ComPtr<ID3D12Resource> captureReadback_;
    UINT64 captureBytes_ = 0;
    D3D12_PLACED_SUBRESOURCE_FOOTPRINT captureFootprint_ = {};

    Batch batch_;
    std::vector<Vertex2D> cpuVertices_;
    ID3D12PipelineState* boundPipeline_ = nullptr;
    UINT boundDescriptor_ = UINT_MAX;
    int boundTopology_ = 0;
    Material2D boundMaterial_;
    bool materialBound_ = false;
    D3D12_RECT scissor_ = {};
    bool supported16_[3] = { false, false, false };   // B5G5R5A1, B5G6R5, B4G4R4A4 sampleable

    FrameStats frame_;
    DeviceStats stats_;
    double frameStart_ = 0;
    uint64_t pendingUploadBytes_ = 0;
};

} // namespace

std::unique_ptr<IRenderDevice> CreateD3D12Device(const CreateOptions& options, const char** error)
{
    std::unique_ptr<D3D12Device> d(new D3D12Device(options));
    if (!d->Initialize(error)) return nullptr;
    return std::unique_ptr<IRenderDevice>(d.release());
}

} // namespace FlyffRender
