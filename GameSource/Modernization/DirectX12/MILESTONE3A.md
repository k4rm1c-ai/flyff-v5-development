# Milestone 3a: the world in DirectX 12 mode (2026-12-05)

> **Retired (2026-12-05):** this milestone is integrated, and its patches (milestone3a-incremental.patch, milestone3a-local.patch) were removed from `integration/`. To see one: `git show 8551ccfb:GameSource/Modernization/DirectX12/integration/<name>`. The current patch is `milestone3b-incremental.patch` (see MILESTONE3B.md).

Milestone 2 drew the UI with DirectX 12, but in DirectX 12 mode the 3D world was missing. Milestone 3a shows it.

**This is interop, not native DirectX 12 3D.** The world still renders on Direct3D 9, on the hidden device. Each frame the bridge copies that finished image into DirectX 12 once and draws it beneath the UI. Moving terrain, models and effects to native DirectX 12 is later milestone work. Direct3D 9 stays the default; without `-renderer=d3d12` nothing changes.

## How it works

- `Render2DBridge::BeginD3D9Section` / `EndD3D9Section`. Inside a section, `Active()` is false, so all 2D code takes its normal Direct3D 9 path.
- `CWndWorld::OnEraseBkgnd` opens the section; it clears the whole target and renders the world. The section closes when `CWndWorld::OnDraw` returns, so the world overlays (names, damage numbers, captions, focus arrows) are included.
- At the next bridged draw (or at `EndFrame`, if nothing follows), the bridge copies the D3D9 back buffer (`GetRenderTargetData` into a reused system-memory surface), uploads it into one reused DirectX 12 texture, and draws it full-screen and opaque. 2D clipping continues from the D3D9 viewport.
- Frames with no world, such as the login screen and character select, copy nothing and cost nothing extra.
- `C2DRender::SetViewport` now always sets the D3D9 viewport and also sets the DirectX 12 clip, so the world starts with the right viewport.

## Changed shared files

| File | Change |
| --- | --- |
| `_Interface/WndWorld.cpp` (new for 3a) | Include line and one static variable after `stdafx.h`; 5 lines at the top of `OnEraseBkgnd`; 1 line at the top of `OnDraw` |
| `_Common/2DRender.cpp` | The two milestone 2 lines in `SetViewport` no longer skip the D3D9 call |

Your source already has milestone 2 applied, so use `integration/milestone3a-incremental.patch`. It changes 2 files, additions only, and was checked against your live files: `2DRender.cpp` `9ddd44fd…`, `WndWorld.cpp` `d210115f…`. For untouched files, `integration/milestone3a-local.patch` covers milestone 2 and 3a together; its base hashes are in `integration/base-hashes.sha256`.

From `Source\Program`:

```
git apply --check --whitespace=nowarn ..\Modernization\DirectX12\integration\milestone3a-incremental.patch
git apply --whitespace=nowarn ..\Modernization\DirectX12\integration\milestone3a-incremental.patch
```

To undo, run the same command with `-R`.

## Verified

- New test `bridge.world_composite`: the world drawn on real D3D9 (mid-scene, as in the client), then bridged UI on top, compared with an all-D3D9 reference. **0 pixels differ**, on Win32 and x64. It also covers the case with no UI after the world (composited at `EndFrame`), and frames without a world (no copy).
- New test `bridge.composite_cost_1024`: the copy itself takes **1.8–1.9 ms per frame** at 1024×768 (worst 2.5 ms) on the AMD Radeon.
- All earlier tests still pass: backend 25/25 and 13/13, bridge 7/7, foundation 4/4.
- With milestone 2 already applied (14:35), your current source plus the incremental patch builds Neuz Release|Win32 (exit 0).

## Not tested yet

- **In game.** The world appears only after logging in, so this needs a running server. Please compare screenshots of the same spot in both modes, and the FPS in both.
- The real cost in the client. The copy waits for the GPU to finish the world, so expect it to cost more than the 1.8 ms measured in the test.
- GPU validation (needs Graphics Tools).

## Known limits

- 3D panels inside windows (character preview, inventory model) and other direct-D3D9 UI drawn **after** the world are still not shown in DirectX 12 mode.
- Windowed only. Screenshots (`CaptureBitmap`) are not migrated.
