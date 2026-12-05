#pragma once
// Backend-neutral rendering interface for FlyFF.
//
// No Direct3D, DXGI or Windows types cross this header, so game code written
// against it can run on the Direct3D 9 fallback or the native Direct3D 12
// backend unchanged. Milestone 1 covers what the shared 2D renderer
// (_Common/2DRender.cpp) needs: pre-transformed screen-space vertices with a
// D3DCOLOR diffuse colour and one texture coordinate, modulated by a texture.
//
// Threading: one device per window, used from a single thread.
#include <cstdint>
#include <memory>

namespace FlyffRender {

enum class Backend : uint8_t { D3D9, D3D12 };
enum class Adapter : uint8_t { Hardware, Warp };   // Warp: Microsoft software rasterizer
// Premultiplied: ONE / INVSRCALPHA (colour already multiplied by alpha), used for
// D3D9 3D previews composited over the DirectX 12 UI.
enum class BlendMode : uint8_t { Opaque, Alpha, Additive, Premultiplied, Count };
enum class Filter : uint8_t { Point, Linear };
enum class Address : uint8_t { Wrap, Clamp };

// Texture-stage combine for one draw, as FlyFF's 2D code configures texture
// stage 0: result = op(arg1, arg2) separately for colour and alpha.
enum class TexArg : uint8_t { Texture, Diffuse, Factor };
enum class TexOp : uint8_t { Modulate, SelectArg1, SelectArg2 };

struct Material2D {
    BlendMode blend = BlendMode::Alpha;
    Filter filter = Filter::Point;
    Address address = Address::Wrap;
    TexOp colorOp = TexOp::Modulate;
    TexArg colorArg1 = TexArg::Texture, colorArg2 = TexArg::Diffuse;
    TexOp alphaOp = TexOp::Modulate;
    TexArg alphaArg1 = TexArg::Texture, alphaArg2 = TexArg::Diffuse;
    uint32_t textureFactor = 0xFFFFFFFFu;   // D3DRS_TEXTUREFACTOR (0xAARRGGBB)
    uint8_t alphaRef = 0;                    // alpha test: keep pixels with alpha >= alphaRef/255 (0 = keep all)

    static Material2D Simple(BlendMode b, Filter f) { Material2D m; m.blend = b; m.filter = f; return m; }
    bool operator==(const Material2D& o) const {
        return blend == o.blend && filter == o.filter && address == o.address && colorOp == o.colorOp &&
               colorArg1 == o.colorArg1 && colorArg2 == o.colorArg2 && alphaOp == o.alphaOp &&
               alphaArg1 == o.alphaArg1 && alphaArg2 == o.alphaArg2 && textureFactor == o.textureFactor &&
               alphaRef == o.alphaRef;
    }
    bool operator!=(const Material2D& o) const { return !(*this == o); }
};

// Texel formats accepted by CreateTextureData. BGRA8 = D3DFMT_A8R8G8B8 bytes,
// B5G5R5A1 = D3DFMT_A1R5G5B5, B5G6R5 = D3DFMT_R5G6B5, B4G4R4A4 = D3DFMT_A4R4G4B4,
// BC1/2/3 = DXT1/3/5 blocks.
enum class TextureFormat : uint8_t { BGRA8, B5G5R5A1, B5G6R5, B4G4R4A4, BC1, BC2, BC3 };

enum class DeviceStatus : uint8_t {
    Ok,         // drawing normally
    Minimized,  // zero-sized window; BeginFrame returns false, nothing is lost
    Lost,       // device removed or reset; call Recover(), then recreate textures
    Failed      // unrecoverable; fall back to another backend
};

// A texture reference. Handles are invalidated by DestroyTexture() and by
// Recover(); using a stale handle draws nothing instead of reading freed memory.
struct TextureHandle {
    uint32_t index = 0;
    uint32_t generation = 0;
    bool Valid() const { return generation != 0; }
};

// Matches FlyFF's TEXTUREVERTEX2 (D3DFVF_XYZRHW|D3DFVF_DIFFUSE|D3DFVF_TEX1)
// minus the constant z/rhw. Positions are screen pixels with Direct3D 9 pixel
// centres; color is a D3DCOLOR (0xAARRGGBB).
struct Vertex2D {
    float x, y;
    uint32_t color;
    float u, v;
};

struct CreateOptions {
    void* window = nullptr;      // HWND
    uint32_t width = 0, height = 0;
    Adapter adapter = Adapter::Hardware;
    bool validation = false;     // D3D12 debug layer when installed (see ValidationActive)
    uint32_t syncInterval = 1;   // 1 = vsync, 0 = uncapped (benchmarks)
    bool batching = true;        // D3D9 only: false reproduces 2DRender's one-draw-per-quad pattern
};

struct FrameStats {
    uint32_t drawCalls = 0;
    uint32_t stateChanges = 0;   // pipeline or texture switches inside a frame
    uint32_t quads = 0;
    uint32_t triangles = 0;
    uint32_t lines = 0;
    uint64_t uploadBytes = 0;    // vertex + texture bytes sent to the GPU this frame
    double cpuMs = 0;            // BeginFrame..EndFrame on the CPU
    double gpuMs = -1;           // GPU time of the most recent completed frame (-1 = unavailable)
};

struct DeviceStats {
    uint64_t framesPresented = 0;
    uint64_t texturesCreated = 0;
    uint64_t texturesAlive = 0;
    uint64_t pipelinesCreated = 0;
    uint64_t resizes = 0;
    uint64_t recoveries = 0;
    uint64_t deferredReleasesPending = 0;
    uint64_t textureHeaps = 0;       // D3D12: texture memory heaps created (placed resources)
    uint64_t videoMemoryBytes = 0;   // adapter-local usage when the backend can report it
    uint64_t validationMessages = 0; // debug-layer errors/corruption (0 if validation inactive)
};

class IRenderDevice {
public:
    virtual ~IRenderDevice() {}

    virtual Backend Kind() const = 0;
    virtual const wchar_t* AdapterName() const = 0;
    virtual bool ValidationActive() const = 0;
    virtual DeviceStatus Status() const = 0;

    // Window size changed (WM_SIZE). 0x0 means minimized and keeps all resources.
    virtual void Resize(uint32_t width, uint32_t height) = 0;
    virtual uint32_t Width() const = 0;
    virtual uint32_t Height() const = 0;

    // Returns false when nothing should be drawn (minimized, lost or failed).
    virtual bool BeginFrame(uint32_t clearColor) = 0;
    // quadCount quads of 4 vertices each, triangle-strip order: TL, TR, BL, BR.
    virtual void DrawQuads(TextureHandle texture, const Material2D& material,
                           const Vertex2D* vertices, uint32_t quadCount) = 0;
    // Triangle list, 3 vertices per triangle.
    virtual void DrawTriangles(TextureHandle texture, const Material2D& material,
                               const Vertex2D* vertices, uint32_t triangleCount) = 0;
    // Line list, 2 vertices per line (aliased, Direct3D 9 pixel centres).
    virtual void DrawLines(TextureHandle texture, const Material2D& material,
                           const Vertex2D* vertices, uint32_t lineCount) = 0;

    void DrawQuads(TextureHandle t, BlendMode b, Filter f, const Vertex2D* v, uint32_t n) { DrawQuads(t, Material2D::Simple(b, f), v, n); }
    void DrawTriangles(TextureHandle t, BlendMode b, Filter f, const Vertex2D* v, uint32_t n) { DrawTriangles(t, Material2D::Simple(b, f), v, n); }

    // Clip subsequent draws to a screen rectangle (FlyFF window clipping).
    // width or height <= 0 clips everything; ResetClipRect restores the full target.
    virtual void SetClipRect(int x, int y, int width, int height) = 0;
    virtual void ResetClipRect() = 0;
    // Optionally copies the finished frame (width*height 0xAARRGGBB, top-down)
    // before presenting. capture may be null. Returns the status after presenting.
    virtual DeviceStatus EndFrame(uint32_t* capture = nullptr, bool present = true) = 0;

    // pixels: 0xAARRGGBB rows, pitch in bytes. Returns an invalid handle on failure.
    virtual TextureHandle CreateTexture(uint32_t width, uint32_t height,
                                        const uint32_t* pixels, uint32_t pitch) = 0;
    // Any TextureFormat; pitch is bytes per row (per block row for BC formats).
    // BC textures need width and height that are multiples of 4.
    virtual TextureHandle CreateTextureData(uint32_t width, uint32_t height, TextureFormat format,
                                            const void* data, uint32_t pitch) = 0;
    virtual bool UpdateTexture(TextureHandle texture, uint32_t x, uint32_t y,
                               uint32_t width, uint32_t height,
                               const uint32_t* pixels, uint32_t pitch) = 0;
    // Same as UpdateTexture but in the texture's own format (BC: 4x4-aligned rectangles).
    virtual bool UpdateTextureData(TextureHandle texture, uint32_t x, uint32_t y,
                                   uint32_t width, uint32_t height, const void* data, uint32_t pitch) = 0;
    // Replaces the contents for the WHOLE current frame: inside a frame the copy is
    // ordered before this frame's draws, including draws already recorded. The caller
    // must not have drawn the texture earlier in this frame expecting the old
    // contents, nor update it twice in one frame. Lets a caller record a draw first
    // and supply its pixels at the end of the frame (deferred readback). Backends
    // without the distinction fall back to UpdateTextureData.
    virtual bool UpdateTextureDataForFrame(TextureHandle texture, uint32_t x, uint32_t y,
                                           uint32_t width, uint32_t height, const void* data, uint32_t pitch)
    {
        return UpdateTextureData(texture, x, y, width, height, data, pitch);
    }
    virtual void DestroyTexture(TextureHandle texture) = 0;

    // After DeviceStatus::Lost: rebuild the device on the same window. Every
    // existing TextureHandle becomes invalid; recreate textures afterwards
    // (the same contract as FlyFF's InvalidateDeviceObjects/RestoreDeviceObjects).
    virtual bool Recover() = 0;

    // Test hook: force a device removal (D3D12: ID3D12Device5::RemoveDevice).
    virtual bool SimulateDeviceLoss() = 0;

    virtual const FrameStats& LastFrame() const = 0;
    virtual DeviceStats Stats() const = 0;

    // True while the last Present reported the window as fully hidden (minimized
    // without a WM_SIZE, covered by a full-screen window, locked screen). BeginFrame
    // returns false until it is visible again.
    virtual bool Occluded() const { return false; }
};

// Returns null (with a reason in *error when given) if the backend can't start.
std::unique_ptr<IRenderDevice> CreateDevice(Backend backend, const CreateOptions& options,
                                            const char** error = nullptr);

const char* BackendName(Backend backend);

} // namespace FlyffRender
