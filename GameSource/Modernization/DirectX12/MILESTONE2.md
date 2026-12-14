# Milestone 2: DirectX 12 UI preview (2026-12-05)

> **Retired (2026-12-05):** this milestone is integrated, and its patches (milestone2-local.patch, base-hashes.sha256) were removed from `integration/`. To see one: `git show 8551ccfb:GameSource/Modernization/DirectX12/integration/<name>`. The current patch is `milestone3b-incremental.patch` (see MILESTONE3B.md).

The game's 2D layer (windows, theme frames, gauges, textures, fonts) can now be drawn by the Direct3D 12 backend. This is **opt-in**: Direct3D 9 stays the default and is unchanged unless you ask for DirectX 12.

## How to turn it on

- Command line: `Neuz.exe sunkist -renderer=d3d12`
- or add a line `Renderer=d3d12` to `neuz.ini`

The preview works in windowed mode only. If DirectX 12 can't start, the client silently stays on Direct3D 9.

## How it works

- The Direct3D 9 device still exists and still renders the 3D world, but it renders to a hidden window. The DirectX 12 swap chain presents to the visible game window.
- Every 2D draw site listed in [MILESTONE2-INVENTORY.md](MILESTONE2-INVENTORY.md) gets a short `if( Render2DBridge::Active() )` branch. The branch sends the same vertices, with the same texture-stage recipe, to `Render2DBridge::Draw`. With the bridge off, those branches are skipped and the original D3D9 code runs untouched.
- D3D9 textures are copied to D3D12 the first time they are drawn. The copy is evicted when the game releases the texture, and refreshed when font glyphs are written (`Invalidate`).
- Viewport clipping goes through `C2DRender::SetViewport`, which becomes a D3D12 scissor rect.
- `ToggleFullscreen` does nothing while the preview is active. Device loss is handled by `Recover()`.

## Changed shared files

Pure additions, 0 lines removed, CRLF and cp949 bytes preserved. The patch is [`integration/milestone2-local.patch`](integration/milestone2-local.patch), written against your **local** source. The base SHA256 hashes are in [`integration/base-hashes.sha256`](integration/base-hashes.sha256); all 9 still matched at 11:25 today.

| File | Change |
| --- | --- |
| `_Common/2DRender.cpp` | Bridge branches in SetViewport, RenderFillRect, RenderRect, RenderRoundRect, RenderLine, RenderFillTriangle, RenderTriangle, RenderTexture/2/Ex/Ex2/Color/Rotate and CTexturePack::Render |
| `_DirectX/d3dfont.cpp` | Bridge path in both DrawText overloads; Invalidate after glyph upload |
| `_DirectX/d3dapp.cpp` | Opt-in start, hidden D3D9 window, resize, frame loop, windowed-only guard, shutdown (all `#ifdef __CLIENT`) |
| `_Interface/WndBase.cpp` | CWndBase::RenderWnd (window background quad) |
| `_Interface/ITheme.cpp` | RenderDesktop clear, RenderWndBaseFrame frame strips |
| `Neuz/Neuz.cpp` | Frame clear colour |
| `Neuz/Neuz.vcxproj`, `Neuz.ResizeQA.vcxproj`, `Neuz.Inventory88QA.vcxproj` | Compile `D3D12Backend.cpp`, `D3D9Backend.cpp`, `neuz/Render2DBridge.cpp` (no PCH, C++17). The QA projects compile the same shared files, so they need these too. |

## Apply

From `Source\Program`:

```
git apply --check --whitespace=nowarn ..\Modernization\DirectX12\integration\milestone2-local.patch
git apply --whitespace=nowarn ..\Modernization\DirectX12\integration\milestone2-local.patch
```

`GameSource/Modernization/DirectX12` must be present as `Source\Modernization\DirectX12`.

## Roll back

- To keep the code but stop using it: drop `-renderer=d3d12`, or remove `Renderer=d3d12` from `neuz.ini`.
- To remove the code: run `git apply -R --whitespace=nowarn ...milestone2-local.patch` from the same folder.

## Verified

- **Unit and parity tests (`build.bat test`)** pass on Win32 and x64, on AMD hardware and WARP:
  - Backend: 25/25 on hardware, 13/13 on WARP.
  - Bridge: 5/5.
  - Original foundation test: 4/4.
- **New parity tests vs a real Direct3D 9 device:**
  - 20 texture-stage material cases, including alpha test: 0 pixels differ.
  - 7 texture formats.
  - Lines: 449 pixels, 0 differ.
  - Clip rects: 0 differ.
- **Bridge tests** run the 2DRender recipes on real D3D9 and through the bridge (textures, fills, rects, lines, triangles, viewport clip): max difference 0. Texture invalidation, eviction and renderer selection also pass.
- **Client build:** the patch applies cleanly to your local source. With it, `Neuz.vcxproj` Release|Win32 compiles and links (exit 0, rebuilt 11:27 from your source as of 11:25).

- **Client login screen (your agent's QA, 11:41):** patch applied to your live source (`git apply --check` and apply exit 0, reverse check passes). Neuz Release|Win32 built (SHA256 `421F9C22…B2DB`). The client was started with `sunkist` and with `sunkist -renderer=d3d12`. In both runs the game data check passed and the login screen appeared. The DirectX 12 run had the hidden D3D9 window, which confirms the bridge was active.
- **Screenshots at 1024×768:** 786,396 of 786,432 pixels are identical. The 36 that differ are all in the bottom-left and bottom-right corner triangles. That is the Windows 11 rounded window corner, which blends with the desktop behind the window when the screenshot is taken. The game's own pixels match exactly. Evidence is in `Build\Checks\dx12-milestone2-20261205`.

## Not tested yet

- GPU validation. It needs the Windows optional feature *Graphics Tools* (`d3d12SDKLayers.dll`).
- Performance in the real client. The backend benchmarks from milestone 1 still run under `build.bat test`.

## Known limits (deferred to milestone 2b / 3)

- Windowed only.
- In the preview, the 3D world, 3D model panels inside windows, and any UI code that calls D3D9 directly (outside 2DRender, CD3DFont, CWndBase::RenderWnd and the theme functions above) are not shown yet. Those still render to the hidden D3D9 window.
- `CaptureBitmap` (screenshots) and `CScreenEffect` are not migrated.
- With linear filtering plus alpha test, a pixel whose alpha lands exactly on the reference can differ by one step between drivers. Fonts use point sampling, where parity is exact.
