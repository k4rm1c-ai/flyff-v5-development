// Device-level interop for the DirectX 12 UI preview (milestone 3b). See
// Render2DBridge.h (WrapDevice) for what is routed and why.
//
// The wrapper forwards every IDirect3DDevice9 call to the real device. Only these
// are handled: QueryInterface/AddRef/Release, Reset, CreateVertexBuffer (pre-
// transformed buffers go to system memory so they can be read), SetRenderTarget,
// SetRenderState (while a 3D panel is open), Clear, EndScene, the four Draw*
// calls, and state blocks (CreateStateBlock/BeginStateBlock/EndStateBlock return
// a wrapper whose Capture/Apply first close an open panel, so CD3DFont's
// Capture-Apply-draw-Apply sequence never saves or restores the panel's coverage
// blend). Device state is read back with Get* at draw time, so state blocks and
// D3DX helpers that set state directly on the device are always honoured.
//
// A pre-transformed draw that can't be routed (point list, stencil test, cube
// texture, second texture stage, unreadable buffer, unusual vertex declaration)
// is not lost: it is drawn on D3D9 inside a panel, like a 3D preview, and logged
// once through CountUnsupported.
#include "Render2DBridge.h"
#include <algorithm>
#include <cstring>
#include <vector>

using namespace FlyffRender;

namespace Render2DBridge {
namespace {

UINT VertexCount(D3DPRIMITIVETYPE t, UINT prims)
{
    switch (t) {
    case D3DPT_POINTLIST: return prims;
    case D3DPT_LINELIST: return prims * 2;
    case D3DPT_LINESTRIP: return prims + 1;
    case D3DPT_TRIANGLELIST: return prims * 3;
    case D3DPT_TRIANGLESTRIP: case D3DPT_TRIANGLEFAN: return prims + 2;
    default: return 0;
    }
}

TexArg Arg(DWORD a)
{
    switch (a & D3DTA_SELECTMASK) {
    case D3DTA_TEXTURE: return TexArg::Texture;
    case D3DTA_TFACTOR: return TexArg::Factor;
    default: return TexArg::Diffuse;           // D3DTA_DIFFUSE, and D3DTA_CURRENT at stage 0
    }
}

class D3D9Proxy;
void ClosePanelFor(D3D9Proxy* dev);

// State blocks created through the wrapper. Capture/Apply act on the real device
// directly, bypassing the wrapper, so an open panel is closed (composited, and
// the game's blend restored) first.
class StateBlockProxy final : public IDirect3DStateBlock9 {
public:
    StateBlockProxy(IDirect3DStateBlock9* real, IDirect3DDevice9* dev, D3D9Proxy* owner) : r_(real), dev_(dev), owner_(owner) { dev_->AddRef(); }
    ~StateBlockProxy() { r_->Release(); dev_->Release(); }
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppv) override
    {
        if (!ppv) return E_POINTER;
        if (riid == __uuidof(IUnknown) || riid == __uuidof(IDirect3DStateBlock9)) { *ppv = this; AddRef(); return S_OK; }
        *ppv = nullptr; return E_NOINTERFACE;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return (ULONG)InterlockedIncrement(&refs_); }
    ULONG STDMETHODCALLTYPE Release() override
    {
        const LONG n = InterlockedDecrement(&refs_);
        if (n == 0) delete this;
        return (ULONG)n;
    }
    HRESULT STDMETHODCALLTYPE GetDevice(IDirect3DDevice9** ppDevice) override
    {
        if (!ppDevice) return D3DERR_INVALIDCALL;
        dev_->AddRef(); *ppDevice = dev_; return D3D_OK;
    }
    HRESULT STDMETHODCALLTYPE Capture() override { ClosePanelFor(owner_); return r_->Capture(); }
    HRESULT STDMETHODCALLTYPE Apply() override { ClosePanelFor(owner_); return r_->Apply(); }
private:
    IDirect3DStateBlock9* r_;
    IDirect3DDevice9* dev_;     // the wrapper (what GetDevice returns)
    D3D9Proxy* owner_;
    volatile LONG refs_ = 1;
};

class D3D9Proxy final : public IDirect3DDevice9 {
public:
    explicit D3D9Proxy(IDirect3DDevice9* real) : r_(real)
    {
        D3DCAPS9 caps = {};
        r_->GetDeviceCaps(&caps);
        coverage_ = (caps.PrimitiveMiscCaps & D3DPMISCCAPS_SEPARATEALPHABLEND) &&
                    (caps.SrcBlendCaps & D3DPBLENDCAPS_BLENDFACTOR);
    }
    ~D3D9Proxy() { r_->Release(); }

    // ---- IUnknown ----
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppv) override
    {
        if (!ppv) return E_POINTER;
        if (riid == __uuidof(IUnknown) || riid == __uuidof(IDirect3DDevice9)) { *ppv = this; AddRef(); return S_OK; }
        return r_->QueryInterface(riid, ppv);
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return (ULONG)InterlockedIncrement(&refs_); }
    ULONG STDMETHODCALLTYPE Release() override
    {
        const LONG n = InterlockedDecrement(&refs_);
        if (n == 0) delete this;
        return (ULONG)n;
    }

    // ---- handled calls ----
    HRESULT STDMETHODCALLTYPE Reset(D3DPRESENT_PARAMETERS* pp) override
    {
        EndPanelState();
        ReleaseDeviceSurfaces();
        onBackBuffer_ = true; SetOffscreen(false);
        return r_->Reset(pp);
    }
    HRESULT STDMETHODCALLTYPE Present(const RECT* a, const RECT* b, HWND c, const RGNDATA* d) override { return r_->Present(a, b, c, d); }

    HRESULT STDMETHODCALLTYPE CreateVertexBuffer(UINT len, DWORD usage, DWORD fvf, D3DPOOL pool,
                                                 IDirect3DVertexBuffer9** vb, HANDLE* shared) override
    {
        // Pre-transformed (2D) buffers: system memory and readable, so draws from
        // them can be routed to DirectX 12. They are small UI buffers.
        if ((fvf & D3DFVF_POSITION_MASK) == D3DFVF_XYZRHW && !shared) {
            HRESULT hr = r_->CreateVertexBuffer(len, usage & ~D3DUSAGE_WRITEONLY, fvf, D3DPOOL_SYSTEMMEM, vb, shared);
            if (SUCCEEDED(hr)) return hr;
        }
        return r_->CreateVertexBuffer(len, usage, fvf, pool, vb, shared);
    }

    HRESULT STDMETHODCALLTYPE SetRenderTarget(DWORD index, IDirect3DSurface9* rt) override
    {
        if (index == 0) {
            IDirect3DSurface9* bb = nullptr;
            bool onBB = rt == nullptr;
            if (rt && SUCCEEDED(r_->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &bb)) && bb) { onBB = (bb == rt); bb->Release(); }
            if (!onBB) EndPanelState();
            onBackBuffer_ = onBB;
            SetOffscreen(!onBB);                    // composites an open panel first
        }
        return r_->SetRenderTarget(index, rt);
    }

    HRESULT STDMETHODCALLTYPE SetRenderState(D3DRENDERSTATETYPE st, DWORD v) override
    {
        if (inPanel_ && !recording_) {
            switch (st) {
            case D3DRS_ALPHABLENDENABLE: app_.blend = v; ApplyCoverage(); return S_OK;
            case D3DRS_SRCBLEND: app_.src = v; ApplyCoverage(); return S_OK;
            case D3DRS_DESTBLEND: app_.dst = v; ApplyCoverage(); return S_OK;
            case D3DRS_SEPARATEALPHABLENDENABLE: app_.sep = v; return S_OK;
            case D3DRS_SRCBLENDALPHA: app_.srcA = v; return S_OK;
            case D3DRS_DESTBLENDALPHA: app_.dstA = v; return S_OK;
            case D3DRS_BLENDFACTOR: app_.factor = v; return S_OK;
            default: break;
            }
        }
        return r_->SetRenderState(st, v);
    }

    HRESULT STDMETHODCALLTYPE Clear(DWORD count, const D3DRECT* rects, DWORD flags, D3DCOLOR color, float z, DWORD stencil) override
    {
        if ((flags & D3DCLEAR_TARGET) && Routing()) {
            D3DVIEWPORT9 vp; r_->GetViewport(&vp);
            const RECT view = { (LONG)vp.X, (LONG)vp.Y, (LONG)(vp.X + vp.Width), (LONG)(vp.Y + vp.Height) };
            if (!count || !rects) ClearRect(view, color);
            else for (DWORD i = 0; i < count; ++i) {
                RECT c = { std::max<LONG>(rects[i].x1, view.left), std::max<LONG>(rects[i].y1, view.top),
                           std::min<LONG>(rects[i].x2, view.right), std::min<LONG>(rects[i].y2, view.bottom) };
                ClearRect(c, color);
            }
        }
        return r_->Clear(count, rects, flags, color, z, stencil);
    }

    HRESULT STDMETHODCALLTYPE EndScene() override
    {
        if (inPanel_) FlushPanel();                 // copy before the scene closes
        return r_->EndScene();
    }

    HRESULT STDMETHODCALLTYPE DrawPrimitive(D3DPRIMITIVETYPE t, UINT start, UINT prims) override
    {
        DWORD fvf = 0;
        switch (Classify(t, &fvf)) {
        case Kind::TwoD: {
            IDirect3DVertexBuffer9* vb = nullptr; UINT offset = 0, stride = 0;
            if (SUCCEEDED(r_->GetStreamSource(0, &vb, &offset, &stride)) && vb && stride) {
                void* data = nullptr;
                const UINT bytes = VertexCount(t, prims) * stride;
                HRESULT hr = vb->Lock(offset + start * stride, bytes, &data, D3DLOCK_READONLY);
                if (SUCCEEDED(hr) && data) {
                    RouteDraw(t, prims, data, stride, fvf);
                    vb->Unlock(); vb->Release();
                    return S_OK;
                }
                vb->Release();
            } else if (vb) vb->Release();
            Fallback("DrawPrimitive from an unreadable pre-transformed vertex buffer");
            break;
        }
        case Kind::ThreeD: EnterPanel(); break;
        default: break;
        }
        return r_->DrawPrimitive(t, start, prims);
    }

    HRESULT STDMETHODCALLTYPE DrawPrimitiveUP(D3DPRIMITIVETYPE t, UINT prims, const void* data, UINT stride) override
    {
        DWORD fvf = 0;
        switch (Classify(t, &fvf)) {
        case Kind::TwoD: RouteDraw(t, prims, data, stride, fvf); return S_OK;
        case Kind::ThreeD: EnterPanel(); break;
        default: break;
        }
        return r_->DrawPrimitiveUP(t, prims, data, stride);
    }

    HRESULT STDMETHODCALLTYPE DrawIndexedPrimitive(D3DPRIMITIVETYPE t, INT base, UINT minIndex, UINT numVerts, UINT startIndex, UINT prims) override
    {
        DWORD fvf = 0;
        switch (Classify(t, &fvf)) {
        case Kind::TwoD:
            if (RouteIndexedFromBuffers(t, base, minIndex, numVerts, startIndex, prims, fvf)) return S_OK;
            Fallback("DrawIndexedPrimitive with pre-transformed vertices from an unreadable vertex or index buffer");
            break;
        case Kind::ThreeD: EnterPanel(); break;
        default: break;
        }
        return r_->DrawIndexedPrimitive(t, base, minIndex, numVerts, startIndex, prims);
    }

    HRESULT STDMETHODCALLTYPE DrawIndexedPrimitiveUP(D3DPRIMITIVETYPE t, UINT minIndex, UINT numVerts, UINT prims,
                                                     const void* indices, D3DFORMAT ifmt, const void* data, UINT stride) override
    {
        DWORD fvf = 0;
        switch (Classify(t, &fvf)) {
        case Kind::TwoD:
            if (indices && data && stride) {
                // Expand to a non-indexed primitive of the same type, vertices in index order.
                const UINT n = VertexCount(t, prims);
                const UINT avail = minIndex + numVerts;
                if (Expand(t, n, indices, ifmt == D3DFMT_INDEX32, 0, (const uint8_t*)data, avail, stride)) {
                    RouteDraw(t, prims, expanded_.data(), stride, fvf);
                    return S_OK;
                }
            }
            Fallback("DrawIndexedPrimitiveUP with out-of-range indices");
            break;
        case Kind::ThreeD: EnterPanel(); break;
        default: break;
        }
        return r_->DrawIndexedPrimitiveUP(t, minIndex, numVerts, prims, indices, ifmt, data, stride);
    }

    // ---- everything else: forwarded unchanged (generated from d3d9.h) ----
    HRESULT STDMETHODCALLTYPE TestCooperativeLevel() override { return r_->TestCooperativeLevel(); }
    UINT STDMETHODCALLTYPE GetAvailableTextureMem() override { return r_->GetAvailableTextureMem(); }
    HRESULT STDMETHODCALLTYPE EvictManagedResources() override { return r_->EvictManagedResources(); }
    HRESULT STDMETHODCALLTYPE GetDirect3D(IDirect3D9** ppD3D9) override { return r_->GetDirect3D(ppD3D9); }
    HRESULT STDMETHODCALLTYPE GetDeviceCaps(D3DCAPS9* pCaps) override { return r_->GetDeviceCaps(pCaps); }
    HRESULT STDMETHODCALLTYPE GetDisplayMode(UINT iSwapChain,D3DDISPLAYMODE* pMode) override { return r_->GetDisplayMode(iSwapChain, pMode); }
    HRESULT STDMETHODCALLTYPE GetCreationParameters(D3DDEVICE_CREATION_PARAMETERS *pParameters) override { return r_->GetCreationParameters(pParameters); }
    HRESULT STDMETHODCALLTYPE SetCursorProperties(UINT XHotSpot,UINT YHotSpot,IDirect3DSurface9* pCursorBitmap) override { return r_->SetCursorProperties(XHotSpot, YHotSpot, pCursorBitmap); }
    void STDMETHODCALLTYPE SetCursorPosition(int X,int Y,DWORD Flags) override { r_->SetCursorPosition(X, Y, Flags); }
    BOOL STDMETHODCALLTYPE ShowCursor(BOOL bShow) override { return r_->ShowCursor(bShow); }
    HRESULT STDMETHODCALLTYPE CreateAdditionalSwapChain(D3DPRESENT_PARAMETERS* pPresentationParameters,IDirect3DSwapChain9** pSwapChain) override { return r_->CreateAdditionalSwapChain(pPresentationParameters, pSwapChain); }
    HRESULT STDMETHODCALLTYPE GetSwapChain(UINT iSwapChain,IDirect3DSwapChain9** pSwapChain) override { return r_->GetSwapChain(iSwapChain, pSwapChain); }
    UINT STDMETHODCALLTYPE GetNumberOfSwapChains() override { return r_->GetNumberOfSwapChains(); }
    HRESULT STDMETHODCALLTYPE GetBackBuffer(UINT iSwapChain,UINT iBackBuffer,D3DBACKBUFFER_TYPE Type,IDirect3DSurface9** ppBackBuffer) override { return r_->GetBackBuffer(iSwapChain, iBackBuffer, Type, ppBackBuffer); }
    HRESULT STDMETHODCALLTYPE GetRasterStatus(UINT iSwapChain,D3DRASTER_STATUS* pRasterStatus) override { return r_->GetRasterStatus(iSwapChain, pRasterStatus); }
    HRESULT STDMETHODCALLTYPE SetDialogBoxMode(BOOL bEnableDialogs) override { return r_->SetDialogBoxMode(bEnableDialogs); }
    void STDMETHODCALLTYPE SetGammaRamp(UINT iSwapChain,DWORD Flags,const D3DGAMMARAMP* pRamp) override { r_->SetGammaRamp(iSwapChain, Flags, pRamp); }
    void STDMETHODCALLTYPE GetGammaRamp(UINT iSwapChain,D3DGAMMARAMP* pRamp) override { r_->GetGammaRamp(iSwapChain, pRamp); }
    HRESULT STDMETHODCALLTYPE CreateTexture(UINT Width,UINT Height,UINT Levels,DWORD Usage,D3DFORMAT Format,D3DPOOL Pool,IDirect3DTexture9** ppTexture,HANDLE* pSharedHandle) override { return r_->CreateTexture(Width, Height, Levels, Usage, Format, Pool, ppTexture, pSharedHandle); }
    HRESULT STDMETHODCALLTYPE CreateVolumeTexture(UINT Width,UINT Height,UINT Depth,UINT Levels,DWORD Usage,D3DFORMAT Format,D3DPOOL Pool,IDirect3DVolumeTexture9** ppVolumeTexture,HANDLE* pSharedHandle) override { return r_->CreateVolumeTexture(Width, Height, Depth, Levels, Usage, Format, Pool, ppVolumeTexture, pSharedHandle); }
    HRESULT STDMETHODCALLTYPE CreateCubeTexture(UINT EdgeLength,UINT Levels,DWORD Usage,D3DFORMAT Format,D3DPOOL Pool,IDirect3DCubeTexture9** ppCubeTexture,HANDLE* pSharedHandle) override { return r_->CreateCubeTexture(EdgeLength, Levels, Usage, Format, Pool, ppCubeTexture, pSharedHandle); }
    HRESULT STDMETHODCALLTYPE CreateIndexBuffer(UINT Length,DWORD Usage,D3DFORMAT Format,D3DPOOL Pool,IDirect3DIndexBuffer9** ppIndexBuffer,HANDLE* pSharedHandle) override { return r_->CreateIndexBuffer(Length, Usage, Format, Pool, ppIndexBuffer, pSharedHandle); }
    HRESULT STDMETHODCALLTYPE CreateRenderTarget(UINT Width,UINT Height,D3DFORMAT Format,D3DMULTISAMPLE_TYPE MultiSample,DWORD MultisampleQuality,BOOL Lockable,IDirect3DSurface9** ppSurface,HANDLE* pSharedHandle) override { return r_->CreateRenderTarget(Width, Height, Format, MultiSample, MultisampleQuality, Lockable, ppSurface, pSharedHandle); }
    HRESULT STDMETHODCALLTYPE CreateDepthStencilSurface(UINT Width,UINT Height,D3DFORMAT Format,D3DMULTISAMPLE_TYPE MultiSample,DWORD MultisampleQuality,BOOL Discard,IDirect3DSurface9** ppSurface,HANDLE* pSharedHandle) override { return r_->CreateDepthStencilSurface(Width, Height, Format, MultiSample, MultisampleQuality, Discard, ppSurface, pSharedHandle); }
    HRESULT STDMETHODCALLTYPE UpdateSurface(IDirect3DSurface9* pSourceSurface,const RECT* pSourceRect,IDirect3DSurface9* pDestinationSurface,const POINT* pDestPoint) override { return r_->UpdateSurface(pSourceSurface, pSourceRect, pDestinationSurface, pDestPoint); }
    HRESULT STDMETHODCALLTYPE UpdateTexture(IDirect3DBaseTexture9* pSourceTexture,IDirect3DBaseTexture9* pDestinationTexture) override { return r_->UpdateTexture(pSourceTexture, pDestinationTexture); }
    HRESULT STDMETHODCALLTYPE GetRenderTargetData(IDirect3DSurface9* pRenderTarget,IDirect3DSurface9* pDestSurface) override { return r_->GetRenderTargetData(pRenderTarget, pDestSurface); }
    HRESULT STDMETHODCALLTYPE GetFrontBufferData(UINT iSwapChain,IDirect3DSurface9* pDestSurface) override { return r_->GetFrontBufferData(iSwapChain, pDestSurface); }
    HRESULT STDMETHODCALLTYPE StretchRect(IDirect3DSurface9* pSourceSurface,const RECT* pSourceRect,IDirect3DSurface9* pDestSurface,const RECT* pDestRect,D3DTEXTUREFILTERTYPE Filter) override { return r_->StretchRect(pSourceSurface, pSourceRect, pDestSurface, pDestRect, Filter); }
    HRESULT STDMETHODCALLTYPE ColorFill(IDirect3DSurface9* pSurface,const RECT* pRect,D3DCOLOR color) override { return r_->ColorFill(pSurface, pRect, color); }
    HRESULT STDMETHODCALLTYPE CreateOffscreenPlainSurface(UINT Width,UINT Height,D3DFORMAT Format,D3DPOOL Pool,IDirect3DSurface9** ppSurface,HANDLE* pSharedHandle) override { return r_->CreateOffscreenPlainSurface(Width, Height, Format, Pool, ppSurface, pSharedHandle); }
    HRESULT STDMETHODCALLTYPE GetRenderTarget(DWORD RenderTargetIndex,IDirect3DSurface9** ppRenderTarget) override { return r_->GetRenderTarget(RenderTargetIndex, ppRenderTarget); }
    HRESULT STDMETHODCALLTYPE SetDepthStencilSurface(IDirect3DSurface9* pNewZStencil) override { return r_->SetDepthStencilSurface(pNewZStencil); }
    HRESULT STDMETHODCALLTYPE GetDepthStencilSurface(IDirect3DSurface9** ppZStencilSurface) override { return r_->GetDepthStencilSurface(ppZStencilSurface); }
    HRESULT STDMETHODCALLTYPE BeginScene() override { return r_->BeginScene(); }
    HRESULT STDMETHODCALLTYPE SetTransform(D3DTRANSFORMSTATETYPE State,const D3DMATRIX* pMatrix) override { return r_->SetTransform(State, pMatrix); }
    HRESULT STDMETHODCALLTYPE GetTransform(D3DTRANSFORMSTATETYPE State,D3DMATRIX* pMatrix) override { return r_->GetTransform(State, pMatrix); }
    HRESULT STDMETHODCALLTYPE MultiplyTransform(D3DTRANSFORMSTATETYPE a0,const D3DMATRIX* a1) override { return r_->MultiplyTransform(a0, a1); }
    HRESULT STDMETHODCALLTYPE SetViewport(const D3DVIEWPORT9* pViewport) override { return r_->SetViewport(pViewport); }
    HRESULT STDMETHODCALLTYPE GetViewport(D3DVIEWPORT9* pViewport) override { return r_->GetViewport(pViewport); }
    HRESULT STDMETHODCALLTYPE SetMaterial(const D3DMATERIAL9* pMaterial) override { return r_->SetMaterial(pMaterial); }
    HRESULT STDMETHODCALLTYPE GetMaterial(D3DMATERIAL9* pMaterial) override { return r_->GetMaterial(pMaterial); }
    HRESULT STDMETHODCALLTYPE SetLight(DWORD Index,const D3DLIGHT9* a1) override { return r_->SetLight(Index, a1); }
    HRESULT STDMETHODCALLTYPE GetLight(DWORD Index,D3DLIGHT9* a1) override { return r_->GetLight(Index, a1); }
    HRESULT STDMETHODCALLTYPE LightEnable(DWORD Index,BOOL Enable) override { return r_->LightEnable(Index, Enable); }
    HRESULT STDMETHODCALLTYPE GetLightEnable(DWORD Index,BOOL* pEnable) override { return r_->GetLightEnable(Index, pEnable); }
    HRESULT STDMETHODCALLTYPE SetClipPlane(DWORD Index,const float* pPlane) override { return r_->SetClipPlane(Index, pPlane); }
    HRESULT STDMETHODCALLTYPE GetClipPlane(DWORD Index,float* pPlane) override { return r_->GetClipPlane(Index, pPlane); }
    // While a panel is open the device holds the coverage blend; the game sees its own.
    HRESULT STDMETHODCALLTYPE GetRenderState(D3DRENDERSTATETYPE State,DWORD* pValue) override
    {
        if (inPanel_ && coverage_ && pValue) {
            switch (State) {
            case D3DRS_ALPHABLENDENABLE: *pValue = app_.blend; return D3D_OK;
            case D3DRS_SRCBLEND: *pValue = app_.src; return D3D_OK;
            case D3DRS_DESTBLEND: *pValue = app_.dst; return D3D_OK;
            case D3DRS_SEPARATEALPHABLENDENABLE: *pValue = app_.sep; return D3D_OK;
            case D3DRS_SRCBLENDALPHA: *pValue = app_.srcA; return D3D_OK;
            case D3DRS_DESTBLENDALPHA: *pValue = app_.dstA; return D3D_OK;
            case D3DRS_BLENDFACTOR: *pValue = app_.factor; return D3D_OK;
            default: break;
            }
        }
        return r_->GetRenderState(State, pValue);
    }
    HRESULT STDMETHODCALLTYPE CreateStateBlock(D3DSTATEBLOCKTYPE Type,IDirect3DStateBlock9** ppSB) override
    {
        EndPanelState();                            // capture the game's state, not the panel's
        HRESULT hr = r_->CreateStateBlock(Type, ppSB);
        return Wrap(hr, ppSB);
    }
    HRESULT STDMETHODCALLTYPE BeginStateBlock() override
    {
        EndPanelState();
        HRESULT hr = r_->BeginStateBlock();
        if (SUCCEEDED(hr)) recording_ = true;
        return hr;
    }
    HRESULT STDMETHODCALLTYPE EndStateBlock(IDirect3DStateBlock9** ppSB) override
    {
        recording_ = false;
        HRESULT hr = r_->EndStateBlock(ppSB);
        return Wrap(hr, ppSB);
    }
    HRESULT STDMETHODCALLTYPE SetClipStatus(const D3DCLIPSTATUS9* pClipStatus) override { return r_->SetClipStatus(pClipStatus); }
    HRESULT STDMETHODCALLTYPE GetClipStatus(D3DCLIPSTATUS9* pClipStatus) override { return r_->GetClipStatus(pClipStatus); }
    HRESULT STDMETHODCALLTYPE GetTexture(DWORD Stage,IDirect3DBaseTexture9** ppTexture) override { return r_->GetTexture(Stage, ppTexture); }
    HRESULT STDMETHODCALLTYPE SetTexture(DWORD Stage,IDirect3DBaseTexture9* pTexture) override { return r_->SetTexture(Stage, pTexture); }
    HRESULT STDMETHODCALLTYPE GetTextureStageState(DWORD Stage,D3DTEXTURESTAGESTATETYPE Type,DWORD* pValue) override { return r_->GetTextureStageState(Stage, Type, pValue); }
    HRESULT STDMETHODCALLTYPE SetTextureStageState(DWORD Stage,D3DTEXTURESTAGESTATETYPE Type,DWORD Value) override { return r_->SetTextureStageState(Stage, Type, Value); }
    HRESULT STDMETHODCALLTYPE GetSamplerState(DWORD Sampler,D3DSAMPLERSTATETYPE Type,DWORD* pValue) override { return r_->GetSamplerState(Sampler, Type, pValue); }
    HRESULT STDMETHODCALLTYPE SetSamplerState(DWORD Sampler,D3DSAMPLERSTATETYPE Type,DWORD Value) override { return r_->SetSamplerState(Sampler, Type, Value); }
    HRESULT STDMETHODCALLTYPE ValidateDevice(DWORD* pNumPasses) override { return r_->ValidateDevice(pNumPasses); }
    HRESULT STDMETHODCALLTYPE SetPaletteEntries(UINT PaletteNumber,const PALETTEENTRY* pEntries) override { return r_->SetPaletteEntries(PaletteNumber, pEntries); }
    HRESULT STDMETHODCALLTYPE GetPaletteEntries(UINT PaletteNumber,PALETTEENTRY* pEntries) override { return r_->GetPaletteEntries(PaletteNumber, pEntries); }
    HRESULT STDMETHODCALLTYPE SetCurrentTexturePalette(UINT PaletteNumber) override { return r_->SetCurrentTexturePalette(PaletteNumber); }
    HRESULT STDMETHODCALLTYPE GetCurrentTexturePalette(UINT *PaletteNumber) override { return r_->GetCurrentTexturePalette(PaletteNumber); }
    HRESULT STDMETHODCALLTYPE SetScissorRect(const RECT* pRect) override { return r_->SetScissorRect(pRect); }
    HRESULT STDMETHODCALLTYPE GetScissorRect(RECT* pRect) override { return r_->GetScissorRect(pRect); }
    HRESULT STDMETHODCALLTYPE SetSoftwareVertexProcessing(BOOL bSoftware) override { return r_->SetSoftwareVertexProcessing(bSoftware); }
    BOOL STDMETHODCALLTYPE GetSoftwareVertexProcessing() override { return r_->GetSoftwareVertexProcessing(); }
    HRESULT STDMETHODCALLTYPE SetNPatchMode(float nSegments) override { return r_->SetNPatchMode(nSegments); }
    float STDMETHODCALLTYPE GetNPatchMode() override { return r_->GetNPatchMode(); }
    HRESULT STDMETHODCALLTYPE ProcessVertices(UINT SrcStartIndex,UINT DestIndex,UINT VertexCount,IDirect3DVertexBuffer9* pDestBuffer,IDirect3DVertexDeclaration9* pVertexDecl,DWORD Flags) override { return r_->ProcessVertices(SrcStartIndex, DestIndex, VertexCount, pDestBuffer, pVertexDecl, Flags); }
    HRESULT STDMETHODCALLTYPE CreateVertexDeclaration(const D3DVERTEXELEMENT9* pVertexElements,IDirect3DVertexDeclaration9** ppDecl) override { return r_->CreateVertexDeclaration(pVertexElements, ppDecl); }
    HRESULT STDMETHODCALLTYPE SetVertexDeclaration(IDirect3DVertexDeclaration9* pDecl) override { return r_->SetVertexDeclaration(pDecl); }
    HRESULT STDMETHODCALLTYPE GetVertexDeclaration(IDirect3DVertexDeclaration9** ppDecl) override { return r_->GetVertexDeclaration(ppDecl); }
    HRESULT STDMETHODCALLTYPE SetFVF(DWORD FVF) override { return r_->SetFVF(FVF); }
    HRESULT STDMETHODCALLTYPE GetFVF(DWORD* pFVF) override { return r_->GetFVF(pFVF); }
    HRESULT STDMETHODCALLTYPE CreateVertexShader(const DWORD* pFunction,IDirect3DVertexShader9** ppShader) override { return r_->CreateVertexShader(pFunction, ppShader); }
    HRESULT STDMETHODCALLTYPE SetVertexShader(IDirect3DVertexShader9* pShader) override { return r_->SetVertexShader(pShader); }
    HRESULT STDMETHODCALLTYPE GetVertexShader(IDirect3DVertexShader9** ppShader) override { return r_->GetVertexShader(ppShader); }
    HRESULT STDMETHODCALLTYPE SetVertexShaderConstantF(UINT StartRegister,const float* pConstantData,UINT Vector4fCount) override { return r_->SetVertexShaderConstantF(StartRegister, pConstantData, Vector4fCount); }
    HRESULT STDMETHODCALLTYPE GetVertexShaderConstantF(UINT StartRegister,float* pConstantData,UINT Vector4fCount) override { return r_->GetVertexShaderConstantF(StartRegister, pConstantData, Vector4fCount); }
    HRESULT STDMETHODCALLTYPE SetVertexShaderConstantI(UINT StartRegister,const int* pConstantData,UINT Vector4iCount) override { return r_->SetVertexShaderConstantI(StartRegister, pConstantData, Vector4iCount); }
    HRESULT STDMETHODCALLTYPE GetVertexShaderConstantI(UINT StartRegister,int* pConstantData,UINT Vector4iCount) override { return r_->GetVertexShaderConstantI(StartRegister, pConstantData, Vector4iCount); }
    HRESULT STDMETHODCALLTYPE SetVertexShaderConstantB(UINT StartRegister,const BOOL* pConstantData,UINT  BoolCount) override { return r_->SetVertexShaderConstantB(StartRegister, pConstantData, BoolCount); }
    HRESULT STDMETHODCALLTYPE GetVertexShaderConstantB(UINT StartRegister,BOOL* pConstantData,UINT BoolCount) override { return r_->GetVertexShaderConstantB(StartRegister, pConstantData, BoolCount); }
    HRESULT STDMETHODCALLTYPE SetStreamSource(UINT StreamNumber,IDirect3DVertexBuffer9* pStreamData,UINT OffsetInBytes,UINT Stride) override { return r_->SetStreamSource(StreamNumber, pStreamData, OffsetInBytes, Stride); }
    HRESULT STDMETHODCALLTYPE GetStreamSource(UINT StreamNumber,IDirect3DVertexBuffer9** ppStreamData,UINT* pOffsetInBytes,UINT* pStride) override { return r_->GetStreamSource(StreamNumber, ppStreamData, pOffsetInBytes, pStride); }
    HRESULT STDMETHODCALLTYPE SetStreamSourceFreq(UINT StreamNumber,UINT Setting) override { return r_->SetStreamSourceFreq(StreamNumber, Setting); }
    HRESULT STDMETHODCALLTYPE GetStreamSourceFreq(UINT StreamNumber,UINT* pSetting) override { return r_->GetStreamSourceFreq(StreamNumber, pSetting); }
    HRESULT STDMETHODCALLTYPE SetIndices(IDirect3DIndexBuffer9* pIndexData) override { return r_->SetIndices(pIndexData); }
    HRESULT STDMETHODCALLTYPE GetIndices(IDirect3DIndexBuffer9** ppIndexData) override { return r_->GetIndices(ppIndexData); }
    HRESULT STDMETHODCALLTYPE CreatePixelShader(const DWORD* pFunction,IDirect3DPixelShader9** ppShader) override { return r_->CreatePixelShader(pFunction, ppShader); }
    HRESULT STDMETHODCALLTYPE SetPixelShader(IDirect3DPixelShader9* pShader) override { return r_->SetPixelShader(pShader); }
    HRESULT STDMETHODCALLTYPE GetPixelShader(IDirect3DPixelShader9** ppShader) override { return r_->GetPixelShader(ppShader); }
    HRESULT STDMETHODCALLTYPE SetPixelShaderConstantF(UINT StartRegister,const float* pConstantData,UINT Vector4fCount) override { return r_->SetPixelShaderConstantF(StartRegister, pConstantData, Vector4fCount); }
    HRESULT STDMETHODCALLTYPE GetPixelShaderConstantF(UINT StartRegister,float* pConstantData,UINT Vector4fCount) override { return r_->GetPixelShaderConstantF(StartRegister, pConstantData, Vector4fCount); }
    HRESULT STDMETHODCALLTYPE SetPixelShaderConstantI(UINT StartRegister,const int* pConstantData,UINT Vector4iCount) override { return r_->SetPixelShaderConstantI(StartRegister, pConstantData, Vector4iCount); }
    HRESULT STDMETHODCALLTYPE GetPixelShaderConstantI(UINT StartRegister,int* pConstantData,UINT Vector4iCount) override { return r_->GetPixelShaderConstantI(StartRegister, pConstantData, Vector4iCount); }
    HRESULT STDMETHODCALLTYPE SetPixelShaderConstantB(UINT StartRegister,const BOOL* pConstantData,UINT  BoolCount) override { return r_->SetPixelShaderConstantB(StartRegister, pConstantData, BoolCount); }
    HRESULT STDMETHODCALLTYPE GetPixelShaderConstantB(UINT StartRegister,BOOL* pConstantData,UINT BoolCount) override { return r_->GetPixelShaderConstantB(StartRegister, pConstantData, BoolCount); }
    HRESULT STDMETHODCALLTYPE DrawRectPatch(UINT Handle,const float* pNumSegs,const D3DRECTPATCH_INFO* pRectPatchInfo) override { return r_->DrawRectPatch(Handle, pNumSegs, pRectPatchInfo); }
    HRESULT STDMETHODCALLTYPE DrawTriPatch(UINT Handle,const float* pNumSegs,const D3DTRIPATCH_INFO* pTriPatchInfo) override { return r_->DrawTriPatch(Handle, pNumSegs, pTriPatchInfo); }
    HRESULT STDMETHODCALLTYPE DeletePatch(UINT Handle) override { return r_->DeletePatch(Handle); }
    HRESULT STDMETHODCALLTYPE CreateQuery(D3DQUERYTYPE Type,IDirect3DQuery9** ppQuery) override { return r_->CreateQuery(Type, ppQuery); }
    void ClosePanel() { EndPanelState(); }

private:
    enum class Kind { Pass, TwoD, ThreeD };

    HRESULT Wrap(HRESULT hr, IDirect3DStateBlock9** ppSB)
    {
        if (SUCCEEDED(hr) && ppSB && *ppSB) *ppSB = new StateBlockProxy(*ppSB, this, this);
        return hr;
    }
    struct Blend { DWORD blend = 0, src = D3DBLEND_ONE, dst = D3DBLEND_ZERO, sep = 0, srcA = D3DBLEND_ONE, dstA = D3DBLEND_ZERO, factor = 0xFFFFFFFF; };

    // Bridge active (outside the world section, rendering to the back buffer).
    bool Routing() const { return onBackBuffer_ && Active(); }

    // Pass: not routing. ThreeD: open a panel. TwoD: route to DirectX 12 with *fvf.
    // A pre-transformed draw the bridge can't reproduce goes through a panel too
    // (Fallback), so it is drawn by D3D9 instead of lost.
    Kind Classify(D3DPRIMITIVETYPE t, DWORD* fvfOut)
    {
        if (!Routing()) return Kind::Pass;
        IDirect3DVertexShader9* vs = nullptr;
        if (SUCCEEDED(r_->GetVertexShader(&vs)) && vs) { vs->Release(); return Kind::ThreeD; }
        // The bound declaration is the truth: SetFVF binds an FVF-ordered one, and
        // GetFVF may report a converted FVF even for a declaration in another order.
        DWORD fvf = 0;
        const DeclResult d = FvfFromDeclaration(&fvf);
        if (d == DeclResult::NoDeclaration) r_->GetFVF(&fvf);
        else if (d == DeclResult::NotPreTransformed) return Kind::ThreeD;
        else if (d == DeclResult::Unsupported) { Fallback("pre-transformed vertex declaration with an unusual layout"); return Kind::ThreeD; }
        if ((fvf & D3DFVF_POSITION_MASK) != D3DFVF_XYZRHW) return Kind::ThreeD;
        if (const char* why = WhyNotRoutable(t)) { Fallback(why); return Kind::ThreeD; }
        *fvfOut = fvf;
        return Kind::TwoD;
    }

    // Reasons a pre-transformed draw can't be reproduced by the 2D renderer.
    const char* WhyNotRoutable(D3DPRIMITIVETYPE t)
    {
        if (t == D3DPT_POINTLIST) return "pre-transformed point list";
        DWORD stencil = FALSE; r_->GetRenderState(D3DRS_STENCILENABLE, &stencil);
        if (stencil) return "pre-transformed draw with stencil test (shadow mask)";
        IDirect3DBaseTexture9* t0 = nullptr;
        if (SUCCEEDED(r_->GetTexture(0, &t0)) && t0) {
            const bool flat = t0->GetType() == D3DRTYPE_TEXTURE;
            t0->Release();
            if (!flat) return "cube or volume texture in a 2D draw";
        }
        DWORD op1 = D3DTOP_DISABLE; r_->GetTextureStageState(1, D3DTSS_COLOROP, &op1);
        if (op1 != D3DTOP_DISABLE) {
            IDirect3DBaseTexture9* t1 = nullptr;
            if (SUCCEEDED(r_->GetTexture(1, &t1)) && t1) { t1->Release(); return "second texture stage in a 2D draw"; }
        }
        return nullptr;
    }

    // Vertex declarations: POSITIONT (+ COLOR0, COLOR1, TEXCOORD0 float2) in
    // stream 0, in FVF order, is the same as an XYZRHW FVF.
    enum class DeclResult { NoDeclaration, NotPreTransformed, Ok, Unsupported };
    DeclResult FvfFromDeclaration(DWORD* fvf)
    {
        IDirect3DVertexDeclaration9* decl = nullptr;
        if (FAILED(r_->GetVertexDeclaration(&decl)) || !decl) return DeclResult::NoDeclaration;
        D3DVERTEXELEMENT9 e[MAXD3DDECLLENGTH + 1]; UINT n = MAXD3DDECLLENGTH + 1;
        const HRESULT hr = decl->GetDeclaration(e, &n);
        decl->Release();
        if (FAILED(hr)) return DeclResult::NotPreTransformed;
        bool positionT = false;
        for (UINT i = 0; i < n && e[i].Stream != 0xFF; ++i) if (e[i].Usage == D3DDECLUSAGE_POSITIONT) positionT = true;
        if (!positionT) return DeclResult::NotPreTransformed;
        DWORD f = 0; WORD off = 0; int stage = 0;   // 0 position, 1 diffuse, 2 specular, 3 texcoord, 4 done
        for (UINT i = 0; i < n && e[i].Stream != 0xFF; ++i) {
            const D3DVERTEXELEMENT9& x = e[i];
            if (x.Stream != 0 || x.Offset != off || x.Method != D3DDECLMETHOD_DEFAULT) return DeclResult::Unsupported;
            if (stage == 0 && x.Usage == D3DDECLUSAGE_POSITIONT && x.Type == D3DDECLTYPE_FLOAT4) { f |= D3DFVF_XYZRHW; off += 16; stage = 1; }
            else if (stage >= 1 && stage <= 1 && x.Usage == D3DDECLUSAGE_COLOR && x.UsageIndex == 0 && x.Type == D3DDECLTYPE_D3DCOLOR) { f |= D3DFVF_DIFFUSE; off += 4; stage = 2; }
            else if (stage >= 1 && stage <= 2 && x.Usage == D3DDECLUSAGE_COLOR && x.UsageIndex == 1 && x.Type == D3DDECLTYPE_D3DCOLOR) { f |= D3DFVF_SPECULAR; off += 4; stage = 3; }
            else if (stage >= 1 && stage <= 3 && x.Usage == D3DDECLUSAGE_TEXCOORD && x.UsageIndex == 0 && x.Type == D3DDECLTYPE_FLOAT2) { f |= D3DFVF_TEX1; off += 8; stage = 4; }
            else return DeclResult::Unsupported;
        }
        if (!(f & D3DFVF_XYZRHW)) return DeclResult::Unsupported;
        *fvf = f;
        return DeclResult::Ok;
    }

    // Draw on D3D9 inside a panel, so what the bridge can't reproduce still shows.
    void Fallback(const char* why)
    {
        CountUnsupported(why);
        EnterPanel();
    }

    // Gathers `count` vertices in index order into expanded_. Indices are relative
    // to `base`; vertices outside [0, avail) make it fail.
    bool Expand(D3DPRIMITIVETYPE t, UINT count, const void* indices, bool idx32, INT base, const uint8_t* verts, UINT avail, UINT stride)
    {
        if (t == D3DPT_POINTLIST || !count) return false;
        expanded_.resize((size_t)count * stride);
        for (UINT i = 0; i < count; ++i) {
            const INT idx = base + (INT)(idx32 ? ((const UINT*)indices)[i] : ((const WORD*)indices)[i]);
            if (idx < 0 || (UINT)idx >= avail) return false;
            memcpy(&expanded_[(size_t)i * stride], verts + (size_t)idx * stride, stride);
        }
        return true;
    }

    // DrawIndexedPrimitive from a readable vertex buffer (pre-transformed buffers
    // are created in system memory by CreateVertexBuffer) and a readable index
    // buffer (system memory or managed).
    bool RouteIndexedFromBuffers(D3DPRIMITIVETYPE t, INT base, UINT minIndex, UINT numVerts, UINT startIndex, UINT prims, DWORD fvf)
    {
        IDirect3DVertexBuffer9* vb = nullptr; UINT offset = 0, stride = 0;
        IDirect3DIndexBuffer9* ib = nullptr;
        bool ok = false;
        if (SUCCEEDED(r_->GetStreamSource(0, &vb, &offset, &stride)) && vb && stride && SUCCEEDED(r_->GetIndices(&ib)) && ib) {
            D3DINDEXBUFFER_DESC id = {}; D3DVERTEXBUFFER_DESC vd = {};
            ib->GetDesc(&id); vb->GetDesc(&vd);
            const bool idx32 = id.Format == D3DFMT_INDEX32;
            const UINT isize = idx32 ? 4 : 2, count = VertexCount(t, prims);
            const bool readableIb = id.Pool != D3DPOOL_DEFAULT || !(id.Usage & D3DUSAGE_WRITEONLY);
            const bool readableVb = vd.Pool != D3DPOOL_DEFAULT || !(vd.Usage & D3DUSAGE_WRITEONLY);
            void* ip = nullptr; void* vp = nullptr;
            if (readableIb && readableVb && vd.Size > offset && (UINT64)(startIndex + count) * isize <= id.Size &&
                SUCCEEDED(ib->Lock(startIndex * isize, count * isize, &ip, D3DLOCK_READONLY)) && ip) {
                if (SUCCEEDED(vb->Lock(offset, vd.Size - offset, &vp, D3DLOCK_READONLY)) && vp) {
                    const UINT avail = (vd.Size - offset) / stride;
                    (void)minIndex; (void)numVerts;     // hints only; indices are checked against the buffer
                    if (Expand(t, count, ip, idx32, base, (const uint8_t*)vp, avail, stride)) {
                        RouteDraw(t, prims, expanded_.data(), stride, fvf);
                        ok = true;
                    }
                    vb->Unlock();
                }
                ib->Unlock();
            }
        }
        if (ib) ib->Release();
        if (vb) vb->Release();
        return ok;
    }

    // Material2D from the device's current texture stage 0, blend and sampler state.
    Material2D CurrentMaterial()
    {
        DWORD ab = 0, sb = 0, db = 0, at = 0, aref = 0, afunc = D3DCMP_ALWAYS, tf = 0xFFFFFFFF;
        r_->GetRenderState(D3DRS_ALPHABLENDENABLE, &ab);
        r_->GetRenderState(D3DRS_SRCBLEND, &sb);
        r_->GetRenderState(D3DRS_DESTBLEND, &db);
        r_->GetRenderState(D3DRS_ALPHATESTENABLE, &at);
        r_->GetRenderState(D3DRS_ALPHAREF, &aref);
        r_->GetRenderState(D3DRS_ALPHAFUNC, &afunc);
        r_->GetRenderState(D3DRS_TEXTUREFACTOR, &tf);
        Material2D m;
        if (!ab) m.blend = BlendMode::Opaque;
        else if (db == D3DBLEND_ONE) m.blend = BlendMode::Additive;
        else if (sb == D3DBLEND_ONE && db == D3DBLEND_INVSRCALPHA) m.blend = BlendMode::Premultiplied;
        else {
            m.blend = BlendMode::Alpha;
            if (sb != D3DBLEND_SRCALPHA || db != D3DBLEND_INVSRCALPHA) CountUnsupported("blend factors other than SRCALPHA/INVSRCALPHA (drawn as alpha blend)");
        }
        DWORD mag = D3DTEXF_POINT, au = D3DTADDRESS_WRAP;
        r_->GetSamplerState(0, D3DSAMP_MAGFILTER, &mag);
        r_->GetSamplerState(0, D3DSAMP_ADDRESSU, &au);
        m.filter = mag == D3DTEXF_POINT ? Filter::Point : Filter::Linear;
        m.address = au == D3DTADDRESS_CLAMP ? Address::Clamp : Address::Wrap;
        DWORD cop = 0, ca1 = 0, ca2 = 0, aop = 0, aa1 = 0, aa2 = 0;
        r_->GetTextureStageState(0, D3DTSS_COLOROP, &cop);
        r_->GetTextureStageState(0, D3DTSS_COLORARG1, &ca1);
        r_->GetTextureStageState(0, D3DTSS_COLORARG2, &ca2);
        r_->GetTextureStageState(0, D3DTSS_ALPHAOP, &aop);
        r_->GetTextureStageState(0, D3DTSS_ALPHAARG1, &aa1);
        r_->GetTextureStageState(0, D3DTSS_ALPHAARG2, &aa2);
        auto op = [&](DWORD o, TexOp* out, TexArg* a1, TexArg* a2, DWORD r1, DWORD r2) {
            *a1 = Arg(r1); *a2 = Arg(r2);
            switch (o) {
            case D3DTOP_MODULATE: *out = TexOp::Modulate; break;
            case D3DTOP_SELECTARG1: *out = TexOp::SelectArg1; break;
            case D3DTOP_SELECTARG2: *out = TexOp::SelectArg2; break;
            case D3DTOP_DISABLE: *out = TexOp::SelectArg1; *a1 = TexArg::Diffuse; break;
            default: *out = TexOp::Modulate; CountUnsupported("texture op other than MODULATE/SELECTARG (drawn as MODULATE)"); break;
            }
        };
        op(cop, &m.colorOp, &m.colorArg1, &m.colorArg2, ca1, ca2);
        op(aop, &m.alphaOp, &m.alphaArg1, &m.alphaArg2, aa1, aa2);
        m.textureFactor = tf;
        if (at && (afunc == D3DCMP_GREATEREQUAL || afunc == D3DCMP_GREATER))
            m.alphaRef = (uint8_t)std::min<DWORD>(255, aref + (afunc == D3DCMP_GREATER ? 1 : 0));
        return m;
    }

    void RouteDraw(D3DPRIMITIVETYPE t, UINT prims, const void* data, UINT stride, DWORD fvf)
    {
        EndPanelState();                            // the game's own blend state, not the panel's coverage state
        IDirect3DBaseTexture9* bt = nullptr;
        IDirect3DTexture9* tex = nullptr;
        if (SUCCEEDED(r_->GetTexture(0, &bt)) && bt) {
            if (bt->GetType() == D3DRTYPE_TEXTURE) tex = (IDirect3DTexture9*)bt;   // other types: Classify sent it to a panel
        }
        D3DVIEWPORT9 vp;
        if (SUCCEEDED(r_->GetViewport(&vp))) SetClip(vp);   // D3D9 clips pre-transformed draws to the viewport
        Draw(tex, CurrentMaterial(), t, prims, data, stride, fvf);
        CountRouted();
        if (bt) bt->Release();
    }

    // ---- 3D panels ----
    void EnterPanel()
    {
        if (inPanel_ && PanelOpen()) return;
        D3DVIEWPORT9 vp; r_->GetViewport(&vp);
        const RECT rc = { (LONG)vp.X, (LONG)vp.Y, (LONG)(vp.X + vp.Width), (LONG)(vp.Y + vp.Height) };
        BeginPanel(r_, rc, &D3D9Proxy::PanelEnded, this, coverage_);
        if (!PanelOpen()) return;
        inPanel_ = true;
        if (!coverage_) return;
        // Transparent start: what the panel draws accumulates premultiplied colour
        // and coverage in the back buffer's alpha.
        D3DRECT d = { rc.left, rc.top, rc.right, rc.bottom };
        r_->Clear(1, &d, D3DCLEAR_TARGET, 0x00000000, 1.0f, 0);
        r_->GetRenderState(D3DRS_ALPHABLENDENABLE, &app_.blend);
        r_->GetRenderState(D3DRS_SRCBLEND, &app_.src);
        r_->GetRenderState(D3DRS_DESTBLEND, &app_.dst);
        r_->GetRenderState(D3DRS_SEPARATEALPHABLENDENABLE, &app_.sep);
        r_->GetRenderState(D3DRS_SRCBLENDALPHA, &app_.srcA);
        r_->GetRenderState(D3DRS_DESTBLENDALPHA, &app_.dstA);
        r_->GetRenderState(D3DRS_BLENDFACTOR, &app_.factor);
        ApplyCoverage();
    }

    // Colour blends exactly as the game asked; alpha becomes coverage:
    //   opaque draw  -> colour replaces, alpha = 1
    //   alpha blend  -> premultiplied colour, alpha = a + dst*(1-a)
    //   additive     -> colour adds, alpha unchanged (adds light over the UI)
    void ApplyCoverage()
    {
        if (!coverage_) return;
        r_->SetRenderState(D3DRS_SEPARATEALPHABLENDENABLE, TRUE);
        r_->SetRenderState(D3DRS_BLENDFACTOR, 0xFFFFFFFF);
        if (!app_.blend) {
            r_->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
            r_->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_ONE);
            r_->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ZERO);
            r_->SetRenderState(D3DRS_SRCBLENDALPHA, D3DBLEND_BLENDFACTOR);
            r_->SetRenderState(D3DRS_DESTBLENDALPHA, D3DBLEND_ZERO);
            return;
        }
        r_->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
        r_->SetRenderState(D3DRS_SRCBLEND, app_.src);
        r_->SetRenderState(D3DRS_DESTBLEND, app_.dst);
        const bool additive = app_.dst == D3DBLEND_ONE;
        r_->SetRenderState(D3DRS_SRCBLENDALPHA, additive ? D3DBLEND_ZERO : D3DBLEND_ONE);
        r_->SetRenderState(D3DRS_DESTBLENDALPHA, additive ? D3DBLEND_ONE : D3DBLEND_INVSRCALPHA);
    }

    void EndPanelState()
    {
        if (PanelOpen()) FlushPanel();              // calls PanelEnded
        else if (inPanel_) RestoreBlend();
    }

    void RestoreBlend()
    {
        inPanel_ = false;
        if (!coverage_) return;
        r_->SetRenderState(D3DRS_ALPHABLENDENABLE, app_.blend);
        r_->SetRenderState(D3DRS_SRCBLEND, app_.src);
        r_->SetRenderState(D3DRS_DESTBLEND, app_.dst);
        r_->SetRenderState(D3DRS_SEPARATEALPHABLENDENABLE, app_.sep);
        r_->SetRenderState(D3DRS_SRCBLENDALPHA, app_.srcA);
        r_->SetRenderState(D3DRS_DESTBLENDALPHA, app_.dstA);
        r_->SetRenderState(D3DRS_BLENDFACTOR, app_.factor);
    }

    static void PanelEnded(void* ctx) { ((D3D9Proxy*)ctx)->RestoreBlend(); }

    IDirect3DDevice9* r_;
    volatile LONG refs_ = 1;
    bool onBackBuffer_ = true;
    bool inPanel_ = false;
    bool recording_ = false;                        // between BeginStateBlock and EndStateBlock
    bool coverage_ = false;
    Blend app_;
    std::vector<uint8_t> expanded_;
};

void ClosePanelFor(D3D9Proxy* dev) { if (dev) dev->ClosePanel(); }

} // namespace

IDirect3DDevice9* WrapDevice(IDirect3DDevice9* real)
{
    return real ? new D3D9Proxy(real) : nullptr;
}

} // namespace Render2DBridge
