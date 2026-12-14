#pragma once
// Bridge between FlyFF's Direct3D 9 client code and the native Direct3D 12
// 2D renderer during the UI preview milestone.
//
// Default (no switch): Active() is false and the client runs its unchanged
// Direct3D 9 path. With "-renderer=d3d12" on the command line or
// "Renderer=d3d12" in neuz.ini, the visible window presents through
// Direct3D 12 and the shared 2D code (2DRender, CD3DFont, CTheme, CWndBase)
// draws through Render2DBridge instead of IDirect3DDevice9.
//
// Textures: game code still loads textures through Direct3D 9/D3DX on a hidden
// device, exactly as today. Mirror() copies a texture's top level into a
// Direct3D 12 texture on first use (same texel format, so pixels are
// identical) and caches it. A cached texture is released once the game has
// released its own references. Code that rewrites a texture after first use
// (font glyph caches) calls Invalidate(). This is transitional: native
// Direct3D 12 loading replaces it when the 3D milestones remove the hidden device.
//
// No D3D9 calls are intercepted or translated; drawing goes through
// FlyffRender::IRenderDevice. MFC-free so it can be tested standalone.
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <d3d9.h>
#include "../RenderBackend.h"
#include <vector>
#include <cstdint>

namespace Render2DBridge {

// ---- backend selection -----------------------------------------------------
// True when "-renderer=d3d12" is in the command line, or neuz.ini (in the
// working folder) has "Renderer=d3d12" under any section. Case-insensitive.
bool RequestedD3D12(const char* commandLine, const char* iniPath = ".\\neuz.ini");

// Creates the Direct3D 12 device on the visible window. On failure the caller
// keeps the Direct3D 9 path; *error explains why.
bool Start(HWND window, UINT width, UINT height, const char** error);
void Stop();

// Tests: drive an existing device instead of creating one (not owned).
void Attach(FlyffRender::IRenderDevice* device);

// True while 2D draws go to DirectX 12: started, outside a D3D9 section, and
// rendering to the back buffer.
bool Active();
// True while DirectX 12 mode is running at all (frame loop, fullscreen guard).
bool Running();
FlyffRender::IRenderDevice* Device();

// Hidden window that hosts the Direct3D 9 device in preview mode.
HWND CreateHiddenWindow(HINSTANCE instance);

// ---- frame -------------------------------------------------------------------
bool BeginFrame(DWORD clearColor);
void EndFrame(DWORD* capture = nullptr);   // capture: Width()*Height() 0xAARRGGBB, optional
void Resize(UINT width, UINT height);        // safe mid-frame / while lost: applied before the next frame

// ---- screenshots -------------------------------------------------------------
// In DirectX 12 mode the hidden D3D9 back buffer holds only part of the frame
// (the UI is drawn by DirectX 12), so screenshots come from the DirectX 12 frame.
// RequestCapture() asks for the next completed frame: at the end of that frame
// (after panels and the world copy are composited, just before Present) the
// back buffer is read back. With bmpPath, it is also written there as a 24-bit
// BMP (the layout CWndMgr::SaveBitmap produces). CaptureFrame() returns the
// most recent capture as BGRA rows, top-down, width*4 bytes per row.
void RequestCapture(const char* bmpPath = nullptr);
bool CapturePending();
bool CaptureFrame(std::vector<uint8_t>& bgra, int& width, int& height);
bool NeedsRecovery();                       // device lost: call Recover()
bool Recover();                             // drops every mirrored texture

// ---- textures ----------------------------------------------------------------
FlyffRender::TextureHandle Mirror(IDirect3DTexture9* texture);
void Invalidate(IDirect3DTexture9* texture);
size_t MirroredCount();
void ReleaseUnused(size_t maxChecks = 64);  // also runs in EndFrame

// ---- drawing -----------------------------------------------------------------
// Pre-transformed vertices as the client already builds them: any FVF made
// of D3DFVF_XYZRHW, optional D3DFVF_DIFFUSE, optional D3DFVF_SPECULAR and up
// to one texture coordinate set (DRAWVERTEX, TEXTUREVERTEX, TEXTUREVERTEX2,
// font vertices). Primitive types: TRIANGLELIST, TRIANGLESTRIP, TRIANGLEFAN,
// LINELIST, LINESTRIP. A null texture draws untextured (white).
void Draw(IDirect3DTexture9* texture, const FlyffRender::Material2D& material, D3DPRIMITIVETYPE type,
          UINT primitiveCount, const void* vertices, UINT stride, DWORD fvf);

// IDirect3DDevice9::Clear(D3DCLEAR_TARGET) equivalent: fills the current clip rect.
void Clear(DWORD color);

// Viewport clipping (pre-transformed vertices are clipped to the D3D9 viewport).
void SetClip(const D3DVIEWPORT9& viewport);
void ResetClip();

// ---- Direct3D 9 sections (world interop) -------------------------------------
// Inside a section, Active() is false, so 2D code takes its Direct3D 9 path and
// everything renders on the hidden D3D9 device as before. When the section ends,
// the D3D9 back buffer is copied once, at the next bridged draw (or EndFrame),
// and drawn full-screen beneath what follows. Used around the world window,
// which clears the whole target and is the bottom layer.
void BeginD3D9Section();
void EndD3D9Section(IDirect3DDevice9* device);
struct D3D9Section {
    explicit D3D9Section(IDirect3DDevice9* device) : device_(device), on_(Active()) { if (on_) BeginD3D9Section(); }
    ~D3D9Section() { if (on_) EndD3D9Section(device_); }
    D3D9Section(const D3D9Section&) = delete; D3D9Section& operator=(const D3D9Section&) = delete;
private:
    IDirect3DDevice9* device_; bool on_;
};
struct ComposeStats { unsigned long long frames = 0; double lastMs = 0, totalMs = 0; };
ComposeStats GetComposeStats();

// ---- Device-level interop (milestone 3b) --------------------------------------
// WrapDevice returns a thin IDirect3DDevice9 wrapper for the hidden D3D9 device
// (DirectX 12 mode only; Direct3D 9 mode never wraps). Outside the world section:
//   - pre-transformed (XYZRHW) draws that bypass 2DRender (theme gauges, taskbar
//     art, new UI code) are sent to the bridge with the device's current texture
//     stage 0 / blend / sampler state;
//   - a 3D draw (embedded preview: portrait, inventory model, character select)
//     opens a "panel": its viewport is cleared to transparent, D3D9 records
//     coverage in the back buffer's alpha, and at the next bridged draw only that
//     rectangle is copied and blended (premultiplied) over the DirectX 12 UI;
//   - Clear(D3DCLEAR_TARGET) is mirrored as a filled rectangle.
// Rendering into a texture (SetRenderTarget to anything but the back buffer)
// passes through untouched. Takes over the caller's reference to `real`.
IDirect3DDevice9* WrapDevice(IDirect3DDevice9* real);

// Used by the wrapper.
void SetOffscreen(bool offscreen);                  // a render target other than the back buffer is bound
void BeginPanel(IDirect3DDevice9* real, const RECT& rect, void (*onEnd)(void*), void* ctx, bool coverage);
bool PanelOpen();
void FlushPanel();                                  // composite an open panel now
void ClearRect(const RECT& rect, DWORD color);      // Clear(D3DCLEAR_TARGET) equivalent for one rectangle
void ReleaseDeviceSurfaces();                       // before IDirect3DDevice9::Reset (D3DPOOL_DEFAULT surfaces)
void CountUnsupported(const char* what);            // a draw the wrapper could not route (logged once each)
void CountRouted();                                 // a direct 2D draw sent to DirectX 12

struct InteropStats {
    unsigned long long routedDraws = 0, panels = 0, unsupported = 0;
    double panelMs = 0;                             // total time spent copying panels
    size_t panelSurfaces = 0;                       // cached panel copy surfaces (lifecycle checks)
    size_t d3d9Objects = 0;           // D3D9 surfaces/queries the bridge holds (each holds a device reference)
};
InteropStats GetInteropStats();

// Deferred readback (default on): composites take GPU snapshots and EndFrame reads
// them all back in one pass, uploaded ahead of the frame's draws. Same frame, same
// pixels; one wait for the D3D9 GPU per frame instead of one per composite.
// FLYFF_DX12_READBACK=immediate in the environment (read by Start) switches it off.
void SetDeferredReadback(bool on);
bool DeferredReadback();
struct HandoffStats {
    bool deferred = true;
    unsigned long long resolves = 0;                // frames that read snapshots back
    unsigned lastJobs = 0;                          // snapshots in the last resolve
    double lastResolveMs = 0, totalResolveMs = 0;   // EndFrame readback + upload time
};
HandoffStats GetHandoffStats();

// ---- Performance log -----------------------------------------------------------
// PerfFrame() once per presented frame (both renderers). With logging enabled it
// appends one line every `intervalSec` to `path`: FPS, average / 99th percentile /
// worst frame time, and in DirectX 12 mode the copy and routing counters.
void EnablePerfLog(const char* path, const char* rendererName, unsigned intervalSec = 10);
bool PerfLogEnabled();
void PerfFrame();
bool RequestedPerfLog(const char* commandLine, const char* iniPath = ".\\neuz.ini");

// Common 2D materials.
FlyffRender::Material2D TextureTimesFactorAlpha(DWORD alpha255);   // RenderTexture/RenderTextureEx
FlyffRender::Material2D TextureTimesDiffuse(bool linear = true);   // RenderTexture2/RenderTextureColor, fonts
FlyffRender::Material2D VertexColour(bool blend);                  // fill rects, lines, gauges
FlyffRender::Material2D FontText(bool filtered);                   // CD3DFont: modulate, alpha test >= 8

} // namespace Render2DBridge
