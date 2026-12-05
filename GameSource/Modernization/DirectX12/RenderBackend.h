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
enum class BlendMode : uint8_t { Opaque, Alpha, Additive, Count };
enum class Filter : uint8_t { Point, Linear };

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
    virtual void DrawQuads(TextureHandle texture, BlendMode blend, Filter filter,
                           const Vertex2D* vertices, uint32_t quadCount) = 0;
    // Triangle list, 3 vertices per triangle.
    virtual void DrawTriangles(TextureHandle texture, BlendMode blend, Filter filter,
                               const Vertex2D* vertices, uint32_t triangleCount) = 0;
    // Optionally copies the finished frame (width*height 0xAARRGGBB, top-down)
    // before presenting. capture may be null. Returns the status after presenting.
    virtual DeviceStatus EndFrame(uint32_t* capture = nullptr, bool present = true) = 0;

    // pixels: 0xAARRGGBB rows, pitch in bytes. Returns an invalid handle on failure.
    virtual TextureHandle CreateTexture(uint32_t width, uint32_t height,
                                        const uint32_t* pixels, uint32_t pitch) = 0;
    virtual bool UpdateTexture(TextureHandle texture, uint32_t x, uint32_t y,
                               uint32_t width, uint32_t height,
                               const uint32_t* pixels, uint32_t pitch) = 0;
    virtual void DestroyTexture(TextureHandle texture) = 0;

    // After DeviceStatus::Lost: rebuild the device on the same window. Every
    // existing TextureHandle becomes invalid; recreate textures afterwards
    // (the same contract as FlyFF's InvalidateDeviceObjects/RestoreDeviceObjects).
    virtual bool Recover() = 0;

    // Test hook: force a device removal (D3D12: ID3D12Device5::RemoveDevice).
    virtual bool SimulateDeviceLoss() = 0;

    virtual const FrameStats& LastFrame() const = 0;
    virtual DeviceStats Stats() const = 0;
};

// Returns null (with a reason in *error when given) if the backend can't start.
std::unique_ptr<IRenderDevice> CreateDevice(Backend backend, const CreateOptions& options,
                                            const char** error = nullptr);

const char* BackendName(Backend backend);

} // namespace FlyffRender
