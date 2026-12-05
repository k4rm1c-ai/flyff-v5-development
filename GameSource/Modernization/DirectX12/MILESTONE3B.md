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

`-perflog` on the command line, or `PerfLog=1` in `neuz.ini`, appends one line every 10 s to `Render2D.log` next to the exe, in **both** renderers:

```
2026-12-05 17:21:28 renderer=d3d9 frames=627 fps=62.7 avg_ms=15.96 p99_ms=17.10 max_ms=18.85
2026-12-05 17:21:58 renderer=d3d12 frames=602 fps=60.2 avg_ms=16.62 p99_ms=17.62 max_ms=30.89 world_copy_ms=0.00 panels_per_frame=0.00 panel_ms=0.00 routed=0 unsupported=0 draws=15 gpu_ms=1.12 mirrored=10
```

These two lines are from the login screen on this PC (vsync on in both modes). In DirectX 12 mode, the extra fields show the per-frame cost of the world copy and of previews, the number of draws routed, and anything unsupported.

## Changed shared files

Use `integration/milestone3b-incremental.patch`, applied from `Source\Program`. It touches 4 files; preimages are in `integration/milestone3b-base-hashes.sha256`, and all 4 matched your live files at 17:15.

| File | Preimage | Change |
| --- | --- | --- |
| `_DirectX/d3dapp.cpp` | `64fbf70d…` | Device wrapper after `CreateDevice`; no pure device and an alpha back buffer in DX12 mode; perf log start and one `PerfFrame()` per frame in both paths; `Running()` instead of `Active()` for the frame loop and fullscreen guard. 4 of milestone 2's own lines change. |
| `Neuz/Neuz.vcxproj` | `878bad69…` | Compile `neuz\D3D9Interop.cpp` |
| `Neuz/Neuz.ResizeQA.vcxproj` | `89aa63c4…` | Same |
| `Neuz/Neuz.Inventory88QA.vcxproj` | `1e899d7d…` | Same |

Also copy `GameSource/Modernization/DirectX12` into `Source\Modernization\DirectX12` (new: `neuz/D3D9Interop.cpp`).

```
git apply --check --whitespace=nowarn ..\Modernization\DirectX12\integration\milestone3b-incremental.patch
git apply --whitespace=nowarn ..\Modernization\DirectX12\integration\milestone3b-incremental.patch
```

**Roll back:** the same command with `-R`, or simply run without `-renderer=d3d12`.

## Verified

- **`build.bat test`** passes on Win32 and x64, on hardware and WARP: backend 25/25 and 13/13, bridge 13/13, foundation 4/4.
- **New bridge tests,** each run against a real D3D9 device:
  - `wrapper_direct_2d`: 2DRender recipes plus a gauge vertex buffer drawn directly on the wrapped device. 0 differing pixels; 11+ draws routed; nothing unsupported.
  - `wrapper_3d_preview`: window background, a 3D model (opaque and translucent triangles) drawn over it, and a label over the model. Max difference 1/255. The game's blend state is restored afterwards.
  - `wrapper_offscreen_clear`: render-to-texture is untouched and `Clear(rect)` is mirrored. 0 differing pixels.
  - `wrapper_device_reset`: `Reset` through the wrapper after a preview succeeds, and previews still match afterwards (max 1).
  - `perf_log`: the log line format and the `-perflog` switch.
- **Client build:** with the patch applied to a mirror of your current source, Neuz Release|Win32 builds (exit 0). The apply and reverse checks pass.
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
