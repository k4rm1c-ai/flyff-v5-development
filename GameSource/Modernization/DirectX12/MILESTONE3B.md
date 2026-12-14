# Milestone 3b: complete UI in DirectX 12 mode (2026-12-05)

Milestone 3b fills the gaps from the 3a video review: HP/MP/FP gauges, the taskbar and action slots, and embedded 3D previews (face portrait, inventory model, character select). It also adds a built-in FPS and frame-time log for fair DX9 vs DX12 comparisons. Direct3D 9 stays the default; nothing changes without `-renderer=d3d12`.

## How it works

In DirectX 12 mode, `d3dapp.cpp` wraps the hidden D3D9 device in `Render2DBridge::WrapDevice` (`neuz/D3D9Interop.cpp`). The wrapper forwards all 119 device methods; 14 are handled. Outside the world section, and only while drawing to the back buffer:

- **Direct 2D draws.** Pre-transformed (`XYZRHW`) draws that bypass 2DRender go to DirectX 12, using the device's current texture, stage-0 ops, blend, alpha test and sampler state, read back with `Get*` at draw time. Examples: `CTheme::RenderGauge` / `RenderWndGauge`, the custom taskbar art in `CWndTaskBar::PaintFrame`, and any future UI code. Pre-transformed vertex buffers are created in system memory so they can be read. This covers future UI code without per-site patches in the main agent's files.
- **3D previews.** A 3D draw opens a *panel* for the current viewport:
  - The viewport is cleared to transparent, and D3D9 blends normally while recording coverage in the back buffer's alpha (separate alpha blend; the game's blend state is restored afterwards).
  - At the next 2D draw, only that rectangle is copied (`StretchRect` → `GetRenderTargetData`).
  - The copy is blended premultiplied over the DirectX 12 window background, so a model sits on the window exactly as in DX9.
- **`Clear(D3DCLEAR_TARGET)`** is mirrored as a filled rectangle.
- **Rendering into a texture** (`SetRenderTarget` to anything but the back buffer) passes through untouched, and 2DRender's bridged branches step aside while it lasts.
- **Device `Reset`** releases the wrapper's video-memory surfaces first.

Other changes:

- **Alpha-channel back buffer:** the hidden device uses `A8R8G8B8` when supported, and is created without `D3DCREATE_PUREDEVICE` so state can be read.
- **Odd-size DXT textures:** DXT textures whose size isn't a multiple of 4 are padded instead of skipped. AMD's D3D9 refuses to create such textures, so this path is untested here.
- **Skipped textures are reported:** any texture or draw the bridge can't route is now written once to the performance log, with its format and size, instead of being skipped silently.

## Performance log

`-perflog` on the command line, or `PerfLog=1` in `neuz.ini`, appends one line every 10 s to `Render2D.log` next to the exe, in **both** renderers. Both modes time the frame the same way: the interval between consecutive presented frames, taken right after Present (D3D9) or after the DirectX 12 EndFrame, which presents.

```
2026-12-05 21:10:10 renderer=d3d9 mode=dx9 res=1024x768 frames=627 fps=62.7 avg_ms=15.96 p50_ms=15.90 p99_ms=17.10 max_ms=18.85
2026-12-05 21:20:10 renderer=d3d12 mode=dx12 res=1024x768 frames=602 fps=60.2 avg_ms=16.62 p50_ms=16.60 p99_ms=17.62 max_ms=30.89 world_copy_ms=2.10 panels_per_frame=1.00 panel_ms=0.40 resolve_ms=2.30 readback=deferred routed=40 unsupported=0 draws=15 gpu_ms=1.12 mirrored=10
2026-12-05 21:25:31 summary renderer=d3d12 mode=dx12 res=1024x768 seconds=321.0 frames=19300 fps=60.1 avg_ms=16.63 p50_ms=16.62 p99_ms=17.70 max_ms=30.89 world_copy_ms=2.10 ...
```

| Field | Meaning |
| --- | --- |
| `mode`, `res` | `dx9`/`dx12` and the client area size |
| `fps`, `avg_ms`, `p50_ms`, `p99_ms`, `max_ms` | frame rate and frame time (average, median, 99th percentile, worst) |
| `world_copy_ms` | DirectX 12: time per frame spent handing the D3D9 world to DirectX 12, including the wait for the D3D9 GPU |
| `panels_per_frame`, `panel_ms` | DirectX 12: 3D previews per frame, and the cost of each |
| `resolve_ms` | DirectX 12: the end-of-frame readback pass (deferred readback) |
| `readback` | `deferred` (default) or `immediate` |
| `summary` | one line for the whole session, written when the client exits normally, with exact session-wide percentiles |

### Comparing DX9 and DX12

1. Add `PerfLog=1` to `neuz.ini` (or start with `-perflog`). Use the same window size, the same vsync setting and the same place in game for both runs. Turn Windows Auto HDR off for `Neuz.exe`.
2. Run 1, Direct3D 9 (the default): play the route for ~5 minutes, exit normally, then rename `Render2D.log` to `Render2D-dx9.log`.
3. Run 2, DirectX 12 (`Renderer=D3D12` in `neuz.ini`, or `-renderer=d3d12`): same route, exit normally, then rename it to `Render2D-dx12.log`.
4. `python GameSource\Modernization\DirectX12\tools\compare_perflog.py Render2D-dx9.log Render2D-dx12.log`

The tool prints a Markdown table and flags anything over 10% worse in DirectX 12 (`--threshold N` changes the limit). It uses the last session in each file and its summary line. Add `--skip 1` to drop the first 10 s window (loading) and use window lines instead. Exit status 1 means a regression was flagged.

## Deferred readback (performance)

DirectX 12 mode reads the D3D9 world and each 3D preview back to the CPU. Each readback waits for the D3D9 GPU. Previously that wait happened once for the world and again for every preview, in the middle of the frame.

Now each composite only takes a GPU-side snapshot (`StretchRect` into its own render target), flushes D3D9 without waiting, and records the DirectX 12 draw. At `EndFrame`, one pass reads every snapshot back and uploads it with `UpdateTextureDataForFrame`, which DirectX 12 runs before the frame's draws. The result is the same frame with the same pixels and one wait instead of 1 + previews, and the D3D9 GPU renders the world while the CPU records the UI.

The backend also reuses its large upload buffers instead of creating and mapping new 8 MB buffers every frame or two.

`FLYFF_DX12_READBACK=immediate` in the environment switches back to the old per-composite copy, as a fallback.

`bench_handoff.exe` (built by `build.bat`, which runs a short smoke pass; the full run is `bench_handoff.exe --frames 240 --reps 3`) results on the development PC (x64, AMD, no vsync). The test world is 40 full-screen blended quads on D3D9, the UI is 1,440 quads through the wrapper, and each preview is a 200-triangle mesh. The figure is the median of 3 alternating runs × 240 frames, as average frame ms:

| Resolution | Previews | Immediate | Deferred | Change |
| --- | --- | --- | --- | --- |
| 1024x768 | 0 | 8.39 | 6.61 | −21% |
| 1024x768 | 1 | 8.08 | 6.12 | −24% |
| 1024x768 | 4 | 7.91 | 7.33 | −7% |
| 1280x720 | 0 | 6.94 | 6.54 | −6% |
| 1280x720 | 1 | 7.74 | 6.96 | −10% |
| 1280x720 | 4 | 8.83 | 8.17 | −7% |
| 1920x1080 | 0 | 16.70 | 16.71 | 0% |
| 1920x1080 | 1 | 17.48 | 16.24 | −7% |
| 1920x1080 | 4 | 17.92 | 17.38 | −3% |

At 1080p, the remaining cost is the 8 MB copy across the bus each frame (`world_copy_ms` ≈ 14–15 ms with this GPU load, about 4 ms without load). Removing that copy needs GPU-to-GPU sharing (a D3D9Ex shared surface), which means a change to how `d3dapp.cpp` creates the device. It's left for a later milestone.

## Changed shared files

Use `integration/milestone3b-incremental.patch` (+48/-4, refreshed at 20:30), applied from `Source\Program`. It replaces the 17:15 version, which was never applied. The refresh makes three changes:
- it is rebased on the vcxproj files as they are after the anti-cheat phase 2 integration
- it adds the device-loss check in `d3dapp.cpp`
- it adds the DX12 screenshot hook in `WndManager.cpp`

It touches 5 files. Preimages are in `integration/milestone3b-base-hashes.sha256`; all 5 match `FlyffOriginalV5\Source` as of 20:20.

| File | Preimage | Change |
| --- | --- | --- |
| `_DirectX/d3dapp.cpp` | `64fbf70d…` | Device wrapper after `CreateDevice`; no pure device and an alpha back buffer in DX12 mode; perf log start and one `PerfFrame()` per frame in both paths; `Running()` instead of `Active()` for the frame loop and fullscreen guard. 4 of milestone 2's own lines change. **New:** in DX12 mode, `TestCooperativeLevel()` on the hidden D3D9 device each frame. Lost: skip the frame. Not reset: `Reset3DEnvironment()`. Without this, the world would stay black after a lock screen or UAC prompt. |
| `_Interface/WndManager.cpp` | `3fc5898b…` | **New:** in DX12 mode, `SaveBitmap` asks the bridge to save the next presented frame, UI included, instead of reading the D3D9 back buffer, which has no UI. One include and 5 lines. |
| `Neuz/Neuz.vcxproj` | `b327e335…` | Compile `neuz\D3D9Interop.cpp` |
| `Neuz/Neuz.ResizeQA.vcxproj` | `6f76843a…` | Same |
| `Neuz/Neuz.Inventory88QA.vcxproj` | `b711b076…` | Same |

Also copy `GameSource/Modernization/DirectX12` into `Source\Modernization\DirectX12` (new: `neuz/D3D9Interop.cpp`).

```
git apply --check --whitespace=nowarn ..\Modernization\DirectX12\integration\milestone3b-incremental.patch
git apply --whitespace=nowarn ..\Modernization\DirectX12\integration\milestone3b-incremental.patch
```

**Roll back:** the same command with `-R`, or simply run without `-renderer=d3d12`.

## Verified

- **New bridge tests,** each run against a real D3D9 device:
  - `wrapper_direct_2d`: 2DRender recipes plus a gauge vertex buffer drawn directly on the wrapped device. 0 differing pixels; 11+ draws routed; nothing unsupported.
  - `wrapper_3d_preview`: window background, a 3D model (opaque and translucent triangles) drawn over it, and a label over the model. Max difference 1/255. The game's blend state is restored afterwards.
  - `wrapper_offscreen_clear`: render-to-texture is untouched and `Clear(rect)` is mirrored. 0 differing pixels.
  - `wrapper_device_reset`: `Reset` through the wrapper after a preview succeeds, and previews still match afterwards (max 1).
  - `perf_log`: the log line format, the session summary and the `-perflog` switch.
  - `deferred_readback`: world + two same-size previews in one frame, 3 frames in a row, pixel parity with D3D9 in both readback modes; one resolve per frame.
  - `deferred_world_1080p`: 8 frames at 1920x1080 each show their own world (never the previous frame's), through the large-staging pool.
  - Backend `update_for_frame`: pixels supplied after the draw apply to that frame, 6 frames, 1x1 and 5 MB textures.
  - `tools/test_compare_perflog.py`: 8 tests for the comparison tool.
- **Client build (20:30):** on a fresh copy of `FlyffOriginalV5\Source`, the refreshed patch applies. Applying it reproduces the built files byte for byte, and the reverse check passes. Neuz, Neuz.ResizeQA and Neuz.Inventory88QA Release|Win32 all build (exit 0) with the merged renderer files. No new warnings in the touched files.
- **Merged suite (worker branches stability + routing + perf, `renderer/directx12`), x86 and x64:**
  - backend 26/26 on hardware and 14 on WARP (2 not tested)
  - bridge 20/20 (77 checks)
  - lifecycle 8/8 (332 checks) on hardware and WARP
  - foundation OK
  - `compare_perflog` pytest 8/8
- **Startup in the client:** in the sandbox, the wrapped client starts and draws the login screen in DX12 mode, and the perf log works in both modes.

## Not tested yet

- **In game.** Gauges, taskbar, inventory model, face portrait and character select models need a login. Please compare DX9 and DX12 screenshots with `-perflog` on, and send `Render2D.log`. If anything is still missing, the log's "not routed" lines say exactly what.
- Resizing and minimise/restore in game.
- GPU validation (needs Graphics Tools).
- Re-recording with Auto HDR off for `Neuz.exe`.

## Lifecycle hardening

`tests/test_lifecycle.cpp` runs as part of `build.bat test`, on hardware and on WARP, x86 and x64. Every drawn frame is compared with plain D3D9 at the same size. It covers:

- 50 window resizes, including 1x1, odd sizes and minimized 0x0
- resizes that arrive mid-frame or while the D3D12 device is lost
- 20 D3D9 Resets through the wrapper, with a preview open, a texture bound as render target, or a released render-target texture still mirrored
- minimize and occlusion
- 5,000 textures created and freed across 50 frames
- wrapper reference counts
- shutdown in both orders

Fixes:

- **D3D9 Reset failed (`D3DERR_INVALIDCALL`)** when a render-target texture the game had drawn and released was still mirrored. Reset now drops `D3DPOOL_DEFAULT` mirrors and all panel copy surfaces first.
- **Mirrors piled up** when more textures were created per frame than the fixed 64-per-frame sweep checked: 3,112 left after 5,000. The sweep now scales with the number of new mirrors.
- **Resizes were lost** when they arrived mid-frame or while the D3D12 device was lost (the backend ignores them then). The bridge now keeps the latest size and applies it before the next frame or after Recover.
- **Hidden-window spin:** when DXGI reports the window occluded, the D3D12 backend skips frames until a test present says it is visible, and the bridge yields about one refresh per skipped frame instead of spinning.

## Known limits

- Windowed only.
- The D3D12 debug layer is not installed on the test PC, so the lifecycle runs report 0 debug-layer messages without it actually checking. DXGI did not report occlusion for a minimized window there either; that path is covered with a stand-in device.
- Each 3D preview costs one small copy per frame (`panel_ms` in the log).
- An indexed pre-transformed draw from a write-only `D3DPOOL_DEFAULT` index buffer can't be read and goes to a panel. None exist in the UI code.
- Screenshots need the one-line `SaveBitmap` hook (proposed, not applied); the bridge side is `RequestCapture`.

## Routing gaps closed (see MILESTONE3B-AUDIT.md)

- **State blocks** created through the wrapper close an open panel before `Capture`/`Apply`. This fixes CD3DFont text drawn over a 3D preview.
- **`GetRenderState` during a panel** returns the game's blend values, not the coverage blend.
- **Panel fallback:** a pre-transformed draw the bridge can't reproduce is drawn on D3D9 inside a panel instead of being lost. This covers point lists, the stencil test (shadow mask), cube/volume textures, a textured second stage, unreadable buffers and unusual declarations.
- **Now routed:** indexed draws from readable buffers, indexed strips and fans from user memory, and POSITIONT vertex declarations in FVF order.
- **Screenshots:** `RequestCapture(bmpPath)` reads back the next DirectX 12 frame (panels and world included) and writes a 24-bit BMP. `CaptureFrame()` returns the pixels.
