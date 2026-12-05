# Milestone 1 — verified results (2026-12-05)

Machine: AMD Radeon (TM) Graphics (driver 31.0.21912.3005), Windows 11 Home, 16 GB RAM, 16 threads. Compiler: MSVC 14.52 (Visual Studio 2026 Build Tools), Windows SDK 10.0.26100. `/O2 /MT /W4 /WX`. Raw JSON is in [`results/2026-12-05/`](results/2026-12-05).

## Tests

| Run | Passed | Failed | Not tested |
| --- | --- | --- | --- |
| Win32, AMD hardware | 21 | 0 | 1 (validation) |
| Win32, WARP | 13 | 0 | 2 (validation, D3D9 parity) |
| x64, AMD hardware | 21 | 0 | 1 (validation) |
| x64, WARP | 13 | 0 | 2 (validation, D3D9 parity) |
| Original `test_offscreen` (Win32 + x64, hardware + WARP) | 4 / 4 | 0 | — |

**Direct3D 12** (each on hardware and WARP, Win32 and x64):

| Test | What it proves |
| --- | --- |
| `clear` | Swap chain, back-buffer capture, clear colour on every pixel |
| `texel_exact` | Direct3D 9 pixel-centre mapping: a 4×4 texture drawn 1:1 reproduces all 16 texels with no bleed |
| `blend_modes` | Alpha, additive and opaque blending match the Direct3D 9 formulas within 2/255 |
| `batching` | 1,000 same-state quads → 1 draw call; 2 texture groups → 2; alternating textures → 1,000 with correct colours |
| `stale_handles` | Destroyed handles draw nothing and can't be updated; slots are reused with a new generation |
| `texture_churn_10000` | 10,000 mixed-size textures created and destroyed (half mid-frame after use): nothing alive or pending afterwards, heap memory reused (2 heaps total) |
| `descriptor_exhaustion` | 4,095 textures fit; a freed descriptor isn't reused until the GPU has passed it, then it is |
| `upload_ring_growth` | 120,000 quads (9.2 MB) in one frame: ring grows, draws split at 16,384 quads, first and last quads correct |
| `mid_frame_update_order` | Draw red → update texture to green → draw: first draw red, second green |
| `mid_frame_create_destroy` | 64 textures created, drawn and destroyed inside one frame render correctly and are freed afterwards |
| `resize_min_max_restore` | 8 sizes from 1×1 to 1920×1080, plus real minimize/restore/maximize via `WM_SIZE`; no drawing while minimized |
| `device_removal_recovery` | `ID3D12Device5::RemoveDevice` → detected as Lost → old handles invalid → `Recover()` → new texture renders correctly |
| `sustained_600_frames` | 600 presented frames with blend switches and periodic updates; 2 pipelines created for 2 blend modes (cache works) |

**Direct3D 9, same interface**: `clear`, `texel_exact`, `blend_modes`, `stale_handles`, `mid_frame_update_order`, `mid_frame_create_destroy` and `resize_min_max_restore` all pass. Game code written against `IRenderDevice` behaves the same on both backends.

**Parity, Direct3D 9 vs Direct3D 12** (same scene, 240×200): point and linear filtering, tinted alpha, additive blending at fractional coordinates, Gouraud colour interpolation and wrap addressing. **0 of 48,000 pixels differ by more than 1/255**, apart from 177 pixels on predicted exact texel-edge ties: a 16-texel texture stretched over 60 pixels at integer coordinates puts the sample point exactly on a texel edge, and the D3D9 driver rounds those ties down while D3D12 rounds up. The test fails if any difference appears anywhere else.

**Not tested:** GPU validation (D3D12 debug layer). `d3d12SDKLayers.dll` isn't installed on this machine. Installing the Windows optional feature **Graphics Tools** makes `build.bat test` run validation automatically (`d3d12.validation_clean` counts debug-layer errors). Parity on WARP isn't possible because D3D9 has no WARP device.

## Performance

Benchmark: 1280×720, uncapped, 1,000 measured frames after 30 warm-up frames. Each frame draws 3,000 textured, alpha-blended quads as 40 UI windows (atlas background and frame, plus 10 separately textured icons each) in painter's order.

| Backend | Frame time | FPS | Draw calls | CPU submit | GPU | Create 240 textures |
| --- | --- | --- | --- | --- | --- | --- |
| **Win32** D3D9, one draw per quad (current 2DRender) | 26.53 ms | 38 | 3,000 | 1.22 ms | n/a | 9.7 ms |
| **Win32** D3D9 batched | 5.16 ms | 194 | 440 | 1.30 ms | n/a | 8.8 ms |
| **Win32** **D3D12 batched** | **1.74 ms** | **575** | 440 | 1.56 ms | 1.35 ms | 44.9 ms |
| **x64** D3D9, one draw per quad | 24.55 ms | 41 | 3,000 | 0.99 ms | n/a | 14.4 ms |
| **x64** D3D9 batched | 5.05 ms | 198 | 440 | 1.26 ms | n/a | 8.1 ms |
| **x64** **D3D12 batched** | **1.22 ms** | **818** | 440 | 1.06 ms | 0.84 ms | 24.5 ms |
| x64 D3D12 on WARP (software) | 11.38 ms | 88 | 440 | 11.17 ms | 10.59 ms | 12.4 ms |

- On the same workload, D3D12 frames are **15–20× faster** than the current one-draw-per-quad pattern and **3–4× faster** than D3D9 even with batching. An earlier run measured Win32 D3D12 at 1.17 ms; laptop GPU clocks vary between runs.
- Batching alone (D3D9 per-quad → batched) cuts frame time about 5×, so milestone 2's 2DRender migration gets most of its benefit from the batching built here.
- "CPU submit" times differ in meaning: D3D9 drivers defer much of their work into `Present`, which this column excludes, so **frame time is the comparable figure**.
- **Texture creation is slower on D3D12** (24–45 ms vs 8–14 ms). D3D9's managed pool defers the real GPU upload, while the D3D12 figure includes allocating placed resources and queuing the copy. It was 223–252 ms before pooled heaps and batched uploads; further work (a dedicated copy queue, or reusing texture memory by size class) is possible if in-game hitching shows up.
- Video memory reported by DXGI for the D3D12 run: 69 MB, which includes two 32 MB texture heaps.

## Reproduce

```
git checkout renderer/directx12
GameSource\Modernization\DirectX12\build.bat test
```

Output and JSON go to `%TEMP%\flyff-dx12-out`. A test window appears briefly during the resize tests.
