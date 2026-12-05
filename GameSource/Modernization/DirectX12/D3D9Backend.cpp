// Direct3D 9 implementation of FlyffRender::IRenderDevice: the fallback
// backend, and the reference for parity tests and benchmarks.
//
// With batching off it reproduces _Common/2DRender.cpp: pre-transformed
// D3DFVF_XYZRHW|D3DFVF_DIFFUSE|D3DFVF_TEX1 vertices, texture stage 0
// MODULATE for colour and alpha, and one draw call per primitive.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <d3d9.h>
#include <algorithm>
#include <cstring>
#include <vector>
#include "RenderBackend.h"
#include "BackendInternal.h"

#pragma comment(lib, "d3d9.lib")

namespace FlyffRender {
namespace {

struct TLVertex { float x, y, z, rhw; DWORD color; float u, v; };
const DWORD kFVF = D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1;

double NowMs()
{
    static LARGE_INTEGER freq = [] { LARGE_INTEGER f; QueryPerformanceFrequency(&f); return f; }();
    LARGE_INTEGER t; QueryPerformanceCounter(&t);
    return (double)t.QuadPart * 1000.0 / (double)freq.QuadPart;
}

template <typename T> void SafeRelease(T*& p) { if (p) { p->Release(); p = nullptr; } }

class D3D9Device final : public IRenderDevice {
public:
    explicit D3D9Device(const CreateOptions& o) : opt_(o), hwnd_((HWND)o.window) {}
    ~D3D9Device() override { ReleaseAll(); SafeRelease(d3d_); }

    bool Initialize(const char** error)
    {
        if (opt_.adapter == Adapter::Warp) { if (error) *error = "Direct3D 9 has no WARP adapter"; return false; }
        d3d_ = Direct3DCreate9(D3D_SDK_VERSION);
        if (!d3d_) { if (error) *error = "Direct3DCreate9"; return false; }
        D3DADAPTER_IDENTIFIER9 id = {};
        d3d_->GetAdapterIdentifier(D3DADAPTER_DEFAULT, 0, &id);
        MultiByteToWideChar(CP_ACP, 0, id.Description, -1, name_, 128);
        width_ = std::max<UINT>(opt_.width, 1);
        height_ = std::max<UINT>(opt_.height, 1);
        if (!CreateDeviceObjects()) { if (error) *error = "IDirect3D9::CreateDevice"; return false; }
        status_ = (opt_.width == 0 || opt_.height == 0) ? DeviceStatus::Minimized : DeviceStatus::Ok;
        return true;
    }

    Backend Kind() const override { return Backend::D3D9; }
    const wchar_t* AdapterName() const override { return name_; }
    bool ValidationActive() const override { return false; }
    DeviceStatus Status() const override { return status_; }
    uint32_t Width() const override { return width_; }
    uint32_t Height() const override { return height_; }
    const FrameStats& LastFrame() const override { return frame_; }

    DeviceStats Stats() const override
    {
        DeviceStats s = stats_;
        s.texturesAlive = 0;
        for (const Texture& t : textures_) if (t.alive) ++s.texturesAlive;
        return s;
    }

    void Resize(uint32_t w, uint32_t h) override
    {
        if (status_ == DeviceStatus::Lost || status_ == DeviceStatus::Failed || inFrame_) return;
        if (w == 0 || h == 0) { status_ = DeviceStatus::Minimized; return; }
        status_ = DeviceStatus::Ok;
        if (w == width_ && h == height_) return;
        width_ = w; height_ = h;
        pp_.BackBufferWidth = w; pp_.BackBufferHeight = h;
        // Textures are D3DPOOL_MANAGED and survive Reset, like FlyFF's.
        if (FAILED(device_->Reset(&pp_))) status_ = DeviceStatus::Lost;
        else { ++stats_.resizes; SetFixedStates(); }
    }

    bool BeginFrame(uint32_t clearColor) override
    {
        if (status_ != DeviceStatus::Ok || inFrame_) return false;
        const HRESULT coop = device_->TestCooperativeLevel();
        if (coop != D3D_OK) { status_ = DeviceStatus::Lost; return false; }
        frame_ = FrameStats();
        frameStart_ = NowMs();
        device_->Clear(0, nullptr, D3DCLEAR_TARGET, clearColor, 1.0f, 0);
        if (FAILED(device_->BeginScene())) { status_ = DeviceStatus::Lost; return false; }
        boundTexture_ = (IDirect3DTexture9*)-1;
        boundBlend_ = -1; boundFilter_ = -1;
        pending_.clear();
        inFrame_ = true;
        return true;
    }

    void DrawQuads(TextureHandle t, BlendMode b, Filter f, const Vertex2D* v, uint32_t count) override
    {
        Submit(t, b, f, true, v, count);
    }

    void DrawTriangles(TextureHandle t, BlendMode b, Filter f, const Vertex2D* v, uint32_t count) override
    {
        Submit(t, b, f, false, v, count);
    }

    DeviceStatus EndFrame(uint32_t* capture, bool present) override
    {
        if (!inFrame_) return status_;
        Flush();
        inFrame_ = false;
        device_->EndScene();
        if (capture) Capture(capture);
        frame_.cpuMs = NowMs() - frameStart_;
        if (present) {
            const HRESULT hr = device_->Present(nullptr, nullptr, nullptr, nullptr);
            if (hr == D3DERR_DEVICELOST) status_ = DeviceStatus::Lost;
            else if (FAILED(hr)) status_ = DeviceStatus::Failed;
            else ++stats_.framesPresented;
        }
        return status_;
    }

    TextureHandle CreateTexture(uint32_t w, uint32_t h, const uint32_t* pixels, uint32_t pitch) override
    {
        TextureHandle out;
        if (!w || !h || !pixels || pitch < w * 4 || status_ == DeviceStatus::Lost || status_ == DeviceStatus::Failed) return out;
        IDirect3DTexture9* tex = nullptr;
        if (FAILED(device_->CreateTexture(w, h, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &tex, nullptr))) return out;
        if (!Upload(tex, 0, 0, w, h, pixels, pitch)) { tex->Release(); return out; }
        UINT slot = 0;
        while (slot < textures_.size() && textures_[slot].alive) ++slot;
        if (slot == textures_.size()) textures_.push_back(Texture());
        Texture& t = textures_[slot];
        t.texture = tex; t.width = w; t.height = h; t.alive = true; t.generation = ++nextGeneration_;
        out.index = slot; out.generation = t.generation;
        ++stats_.texturesCreated;
        frame_.uploadBytes += (uint64_t)w * h * 4;
        return out;
    }

    bool UpdateTexture(TextureHandle h, uint32_t x, uint32_t y, uint32_t w, uint32_t hgt,
                       const uint32_t* pixels, uint32_t pitch) override
    {
        Texture* t = Find(h);
        if (!t || !w || !hgt || !pixels || pitch < w * 4 || x + w > t->width || y + hgt > t->height) return false;
        if (inFrame_) Flush();   // keep ordering with pending batched draws
        return Upload(t->texture, x, y, w, hgt, pixels, pitch);
    }

    void DestroyTexture(TextureHandle h) override
    {
        Texture* t = Find(h);
        if (!t) return;
        if (inFrame_) Flush();
        if (boundTexture_ == t->texture) { device_->SetTexture(0, nullptr); boundTexture_ = (IDirect3DTexture9*)-1; }
        SafeRelease(t->texture);
        t->alive = false; t->generation = 0;
    }

    bool Recover() override
    {
        if (status_ == DeviceStatus::Ok || status_ == DeviceStatus::Minimized) return true;
        if (status_ == DeviceStatus::Failed) return false;
        inFrame_ = false;
        ReleaseAll();
        if (!CreateDeviceObjects()) { status_ = DeviceStatus::Failed; return false; }
        status_ = DeviceStatus::Ok;
        ++stats_.recoveries;
        return true;
    }

    bool SimulateDeviceLoss() override { return false; }

private:
    struct Texture { IDirect3DTexture9* texture = nullptr; UINT width = 0, height = 0; uint32_t generation = 0; bool alive = false; };
    struct Pending { IDirect3DTexture9* texture; BlendMode blend; Filter filter; bool quads; };

    bool CreateDeviceObjects()
    {
        std::memset(&pp_, 0, sizeof(pp_));
        pp_.Windowed = TRUE;
        pp_.SwapEffect = D3DSWAPEFFECT_DISCARD;
        pp_.BackBufferFormat = D3DFMT_X8R8G8B8;
        pp_.BackBufferWidth = width_; pp_.BackBufferHeight = height_;
        pp_.BackBufferCount = 1;
        pp_.hDeviceWindow = hwnd_;
        pp_.PresentationInterval = opt_.syncInterval ? D3DPRESENT_INTERVAL_ONE : D3DPRESENT_INTERVAL_IMMEDIATE;
        HRESULT hr = d3d_->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, hwnd_,
                                        D3DCREATE_HARDWARE_VERTEXPROCESSING | D3DCREATE_FPU_PRESERVE, &pp_, &device_);
        if (FAILED(hr))
            hr = d3d_->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, hwnd_,
                                    D3DCREATE_SOFTWARE_VERTEXPROCESSING | D3DCREATE_FPU_PRESERVE, &pp_, &device_);
        if (FAILED(hr)) return false;
        SetFixedStates();
        return true;
    }

    void SetFixedStates()
    {
        device_->SetFVF(kFVF);
        device_->SetRenderState(D3DRS_LIGHTING, FALSE);
        device_->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
        device_->SetRenderState(D3DRS_ZENABLE, FALSE);
        device_->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
        device_->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
        device_->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
        device_->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
        device_->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
        device_->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
        if (!white_) {
            device_->CreateTexture(1, 1, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &white_, nullptr);
            const uint32_t px = 0xFFFFFFFFu;
            if (white_) Upload(white_, 0, 0, 1, 1, &px, 4);
        }
    }

    bool Upload(IDirect3DTexture9* tex, UINT x, UINT y, UINT w, UINT h, const uint32_t* pixels, UINT pitch)
    {
        RECT r = { (LONG)x, (LONG)y, (LONG)(x + w), (LONG)(y + h) };
        D3DLOCKED_RECT lr;
        if (FAILED(tex->LockRect(0, &lr, &r, 0))) return false;
        for (UINT row = 0; row < h; ++row)
            std::memcpy((uint8_t*)lr.pBits + (size_t)row * lr.Pitch, (const uint8_t*)pixels + (size_t)row * pitch, (size_t)w * 4);
        tex->UnlockRect(0);
        return true;
    }

    Texture* Find(TextureHandle h)
    {
        if (!h.Valid() || h.index >= textures_.size()) return nullptr;
        Texture& t = textures_[h.index];
        return (t.alive && t.generation == h.generation) ? &t : nullptr;
    }

    void Bind(IDirect3DTexture9* tex, BlendMode b, Filter f)
    {
        if (tex != boundTexture_) { device_->SetTexture(0, tex); boundTexture_ = tex; ++frame_.stateChanges; }
        if ((int)b != boundBlend_) {
            device_->SetRenderState(D3DRS_ALPHABLENDENABLE, b != BlendMode::Opaque);
            device_->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
            device_->SetRenderState(D3DRS_DESTBLEND, b == BlendMode::Additive ? D3DBLEND_ONE : D3DBLEND_INVSRCALPHA);
            boundBlend_ = (int)b;
            ++frame_.stateChanges;
        }
        if ((int)f != boundFilter_) {
            const DWORD filter = f == Filter::Linear ? D3DTEXF_LINEAR : D3DTEXF_POINT;
            device_->SetSamplerState(0, D3DSAMP_MINFILTER, filter);
            device_->SetSamplerState(0, D3DSAMP_MAGFILTER, filter);
            boundFilter_ = (int)f;
        }
    }

    static TLVertex Convert(const Vertex2D& v) { return TLVertex{ v.x, v.y, 0.0f, 1.0f, v.color, v.u, v.v }; }

    void Submit(TextureHandle t, BlendMode b, Filter f, bool quads, const Vertex2D* v, uint32_t count)
    {
        if (!inFrame_ || !v || !count) return;
        IDirect3DTexture9* tex = white_;
        if (t.Valid()) { Texture* found = Find(t); if (!found) return; tex = found->texture; }
        if (quads) frame_.quads += count; else frame_.triangles += count;

        if (!opt_.batching) {
            // 2DRender pattern: set state, one draw per primitive.
            Bind(tex, b, f);
            if (quads) {
                for (uint32_t q = 0; q < count; ++q) {
                    TLVertex s[4];
                    for (int i = 0; i < 4; ++i) s[i] = Convert(v[q * 4 + i]);
                    device_->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, s, sizeof(TLVertex));
                    ++frame_.drawCalls;
                }
            } else {
                for (uint32_t i = 0; i < count; ++i) {
                    TLVertex s[3] = { Convert(v[i * 3]), Convert(v[i * 3 + 1]), Convert(v[i * 3 + 2]) };
                    device_->DrawPrimitiveUP(D3DPT_TRIANGLELIST, 1, s, sizeof(TLVertex));
                    ++frame_.drawCalls;
                }
            }
            frame_.uploadBytes += (uint64_t)count * (quads ? 4 : 3) * sizeof(TLVertex);
            return;
        }

        if (!vertices_.empty() && (pendingState_.texture != tex || pendingState_.blend != b ||
                                   pendingState_.filter != f))
            Flush();
        pendingState_ = Pending{ tex, b, f, quads };
        if (quads) {
            for (uint32_t q = 0; q < count; ++q) {
                const Vertex2D* s = v + q * 4;
                const int order[6] = { 0, 1, 2, 2, 1, 3 };
                for (int i = 0; i < 6; ++i) vertices_.push_back(Convert(s[order[i]]));
            }
        } else {
            for (uint32_t i = 0; i < count * 3; ++i) vertices_.push_back(Convert(v[i]));
        }
    }

    void Flush()
    {
        if (vertices_.empty()) return;
        Bind(pendingState_.texture, pendingState_.blend, pendingState_.filter);
        const UINT maxTris = 65535 / 3;
        const UINT tris = (UINT)(vertices_.size() / 3);
        for (UINT first = 0; first < tris; first += maxTris) {
            const UINT n = std::min(maxTris, tris - first);
            device_->DrawPrimitiveUP(D3DPT_TRIANGLELIST, n, &vertices_[first * 3], sizeof(TLVertex));
            ++frame_.drawCalls;
        }
        frame_.uploadBytes += vertices_.size() * sizeof(TLVertex);
        vertices_.clear();
    }

    void Capture(uint32_t* out)
    {
        IDirect3DSurface9* rt = nullptr;
        IDirect3DSurface9* sys = nullptr;
        if (SUCCEEDED(device_->GetRenderTarget(0, &rt)) &&
            SUCCEEDED(device_->CreateOffscreenPlainSurface(width_, height_, pp_.BackBufferFormat, D3DPOOL_SYSTEMMEM, &sys, nullptr)) &&
            SUCCEEDED(device_->GetRenderTargetData(rt, sys))) {
            D3DLOCKED_RECT lr;
            if (SUCCEEDED(sys->LockRect(&lr, nullptr, D3DLOCK_READONLY))) {
                for (UINT y = 0; y < height_; ++y)
                    std::memcpy(out + (size_t)y * width_, (const uint8_t*)lr.pBits + (size_t)y * lr.Pitch, (size_t)width_ * 4);
                sys->UnlockRect();
            }
        }
        SafeRelease(sys);
        SafeRelease(rt);
    }

    void ReleaseAll()
    {
        for (Texture& t : textures_) SafeRelease(t.texture);
        textures_.clear();
        SafeRelease(white_);
        SafeRelease(device_);
        vertices_.clear();
    }

    CreateOptions opt_;
    HWND hwnd_;
    IDirect3D9* d3d_ = nullptr;
    IDirect3DDevice9* device_ = nullptr;
    IDirect3DTexture9* white_ = nullptr;
    D3DPRESENT_PARAMETERS pp_ = {};
    wchar_t name_[128] = {};
    DeviceStatus status_ = DeviceStatus::Failed;
    bool inFrame_ = false;
    UINT width_ = 0, height_ = 0;
    std::vector<Texture> textures_;
    uint32_t nextGeneration_ = 0;
    std::vector<TLVertex> vertices_;
    Pending pendingState_ = {};
    std::vector<Pending> pending_;
    IDirect3DTexture9* boundTexture_ = nullptr;
    int boundBlend_ = -1, boundFilter_ = -1;
    FrameStats frame_;
    DeviceStats stats_;
    double frameStart_ = 0;
};

} // namespace

std::unique_ptr<IRenderDevice> CreateD3D9Device(const CreateOptions& options, const char** error)
{
    std::unique_ptr<D3D9Device> d(new D3D9Device(options));
    if (!d->Initialize(error)) return nullptr;
    return std::unique_ptr<IRenderDevice>(d.release());
}

std::unique_ptr<IRenderDevice> CreateDevice(Backend backend, const CreateOptions& options, const char** error)
{
    return backend == Backend::D3D12 ? CreateD3D12Device(options, error) : CreateD3D9Device(options, error);
}

const char* BackendName(Backend backend) { return backend == Backend::D3D12 ? "Direct3D 12" : "Direct3D 9"; }

} // namespace FlyffRender
