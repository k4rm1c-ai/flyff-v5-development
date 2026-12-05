# FlyFF DirectX 12 renderer — architecture (milestone 1)

This folder holds a native Direct3D 12 rendering backend for FlyFF and a backend-neutral interface it shares with a Direct3D 9 implementation. Milestone 1 builds and tests the renderer infrastructure in isolation. **No existing game source, project file or resource is changed, and the client still renders with Direct3D 9.**

## Layers

```
 game code (2DRender, UI, …)          ← milestone 2 onward
          │
 RenderBackend.h  IRenderDevice       ← backend-neutral, no D3D/DXGI/Windows types
          │
   ┌──────┴────────┐
 D3D9Backend.cpp   D3D12Backend.cpp   ← fallback / reference   native D3D12
```

`RenderBackend.h` exposes what the shared 2D renderer (`_Common/2DRender.cpp`) needs today:

- `Vertex2D`: FlyFF's `TEXTUREVERTEX2` (`D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1`) without the constant z/rhw. Positions are screen pixels with **Direct3D 9 pixel centres**; colours are `D3DCOLOR`.
- Quads in triangle-strip order (TL, TR, BL, BR), as 2DRender builds them, plus triangle lists.
- Blend modes `Opaque`, `Alpha` (SRCALPHA/INVSRCALPHA), `Additive` (SRCALPHA/ONE); point or linear filtering; texture × diffuse modulate for colour and alpha, as 2DRender's stage-0 setup does.
- Textures in `A8R8G8B8` byte order, generation-checked handles, `UpdateTexture` for glyph caches.
- Device status (`Ok`, `Minimized`, `Lost`, `Failed`) and `Recover()`, with the same contract as FlyFF's `InvalidateDeviceObjects`/`RestoreDeviceObjects`.
- Per-frame and per-device statistics: draw calls, state changes, upload bytes, CPU and GPU frame time, video memory, resources, recoveries.

## Direct3D 12 backend

| Area | Implementation |
| --- | --- |
| Presentation | Flip-discard swap chain, 3 back buffers, `B8G8R8A8_UNORM` (same bytes as `A8R8G8B8`). With vsync off it presents with `ALLOW_TEARING` when supported, so windowed mode isn't capped at the refresh rate. Alt+Enter is left to FlyFF. |
| Synchronization | One direct queue, one fence, **2 frames in flight**. The CPU waits only for the frame slot it is about to reuse. |
| Command recording | Per-frame command allocator. Texture uploads accumulate in one setup command list (staging from an 8 MB ring) that is submitted with the next frame, or earlier once 64 MB is pending, **without a CPU wait**. |
| Upload memory | Per-frame linear upload ring (4 MB, grows on demand). A grown-out buffer is retired until that frame's fence passes. |
| Texture memory | Textures are placed resources sub-allocated from 32 MB default heaps (4 KB small-resource alignment when the driver allows it) using a first-fit free list that merges neighbours. Memory returns to the heap only after the GPU has passed the texture's last use. |
| Descriptors | One shader-visible SRV heap of 4,096 with a free list. Slot 0 is a built-in white texture for untextured draws. |
| Resource lifetime | Destroyed textures and their descriptors go on a deferred-release list keyed by fence value and are freed only once the GPU has passed it. Handles carry a generation, so a stale handle draws nothing instead of reading freed memory. |
| Mid-frame updates | `UpdateTexture` during a frame is recorded into the frame's own command list after flushing pending draws, so earlier draws keep the old contents (FlyFF's font cache relies on this ordering). |
| Batching | Consecutive draws with the same texture, blend, filter and topology merge into one `DrawIndexedInstanced` over a static 16-bit quad index buffer (up to 16,384 quads per draw). |
| Pipeline states | Created on first use and cached per blend mode. Filtering is a root constant choosing between two static samplers, so it never forces a pipeline switch. |
| Pixel centres | The vertex shader adds 0.5 px, mapping Direct3D 9 coordinates onto Direct3D 12 pixel centres. Verified texel-exact and against Direct3D 9 output. |
| Device removal | Detected through the fence (`UINT64_MAX`), `Present` results and `GetDeviceRemovedReason`. `Recover()` releases everything without touching the dead GPU and rebuilds on the same window. Tested with `ID3D12Device5::RemoveDevice`. |
| Window states | `Resize(0,0)` (minimized) keeps every resource and skips drawing; other sizes drain the GPU and call `ResizeBuffers`. Tested with real `WM_SIZE` from minimize, maximize and restore. |
| Timing | Timestamp queries per frame give GPU time; QPC gives CPU time. |
| Validation | `CreateOptions::validation` enables the D3D12 debug layer when installed and counts error/corruption messages. |

## Direct3D 9 backend

The same interface over Direct3D 9. With `batching = false` it reproduces 2DRender's pattern: fixed-function stage-0 modulate, pre-transformed vertices, one draw call per primitive. It serves as:

1. the **fallback** until Direct3D 12 reaches feature parity, and
2. the **reference** for the pixel parity test and the benchmark.

Textures are `D3DPOOL_MANAGED`, like FlyFF's, and survive window resizes.

## Pre-existing foundation

`D3D12OffscreenRenderer.h` and `test_offscreen.cpp` are imported **byte-for-byte unchanged** from `Source\Modernization\DirectX12` (SHA-256 `0fc805b4…` and `6375874d…`). The new backend reuses their proven patterns: adapter selection, fence waiting with removal detection, the frame-ticket idea and resize-in-place. It extends them to a swap chain, a general resource manager and batched drawing. Note: `test_offscreen.cpp` checks with `assert`, which compiles out under `NDEBUG`, so `build.bat` compiles it with `/U NDEBUG` to keep its checks active.

## What milestone 1 does not do

- Nothing in `Neuz` calls this code yet. Milestone 2 routes `C2DRender` and `CTexture` through `IRenderDevice` behind a backend switch, with Direct3D 9 the default.
- No 3D: characters, skeletal animation, terrain, lighting, shadows, water and SFX are later milestones (see the plan in the PR).
- No fullscreen-exclusive mode. FlyFF's windowed and borderless behaviour is the target.

## Build and test

```
GameSource\Modernization\DirectX12\build.bat        build Win32 + x64 into %TEMP%\flyff-dx12-out
GameSource\Modernization\DirectX12\build.bat test   build, run tests (hardware + WARP, both architectures), foundation test, benchmarks
```

Results are written as JSON to `%TEMP%\flyff-dx12-out\results`. `OUT` overrides the output folder.
