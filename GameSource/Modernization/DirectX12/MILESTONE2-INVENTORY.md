# Milestone 2 — shared-file and function inventory (for coordination)

**Status: proposal. No shared file has been edited.** Work starts only after the owner and the canonical-source agent confirm this list.

Source scanned: the **current local Original tree** (`C:\Users\jenca\FlyffOriginalV5\Source\Program`, read-only, files staged 2026-12-05 10:3x Manila), not the 2026-12-03 Git snapshot, because `WndField`, `WndTaskBar`, `WndWorld`, `WndBase`, `WndControl` and `WndManager` have changed locally since then. Line numbers are the function's definition line in those local files.

## 1. Key findings that shape milestone 2

1. **The UI doesn't draw only through `C2DRender`.** About 590 direct Direct3D 9 calls sit in 26 `_Interface` files, and about 150 places read `CTexture::m_pTexture` (an `IDirect3DTexture9*`) directly. Routing `C2DRender` alone isn't enough for any screen to render correctly on D3D12.
2. **Several UI windows render 3D models themselves** (character select/create, status portrait, navigator minimap, beauty shop, card, guide character). They depend on the 3D pipeline and **belong with milestone 3** (characters).
3. **Texture loading is D3DX-bound.** `CTexture::LoadTexture` calls D3DX with `D3DFMT_A1R5G5B5`, a colour key and triangle filtering. The UI's exact look depends on the 5-bit colour precision and 1-bit alpha that conversion produces, so the D3D12 path needs its own decoder reproducing that output bit-for-bit. Resources are loose files under `Client\Theme`, `Icon`, `Item`: 2,309 DDS (2,200 A1R5G5B5, 50 DXT1, 32 DXT5, 20 A8R8G8B8, 5 R5G6B5, 2 DXT3), 533 TGA, 272 BMP, 149 PNG, 20 JPG.
4. **The game assumes a live `IDirect3DDevice9` everywhere** (models, terrain, effects all use `m_pd3dDevice`). Until milestones 3–6 replace those paths, a D3D12 window can't show the 3D world.

## 2. Decision needed: how D3D12 runs before the 3D world is migrated

| | **A. UI preview mode (recommended)** | **B. Refactor-only** |
| --- | --- | --- |
| What runs on D3D12 | All 2D/UI. Title, login, server select and the in-game UI render on D3D12 over an empty world (clear colour). | Nothing in the client. D3D12 is exercised only by the standalone tests. |
| How | With `-renderer=d3d12` (or `Renderer=d3d12` in `neuz.ini`), the D3D9 device is still created, on a hidden 1×1 window, so all existing 3D code keeps a valid device and can't crash. The visible window presents through D3D12. 3D-model UI panels are skipped in this mode. | `C2DRender`/`CTexture`/`CD3DFont` call `IRenderDevice` with the **D3D9 backend**, so the visible output must be pixel-identical to today. |
| Default behaviour | **Unchanged.** Without the switch the client takes exactly today's D3D9 code path (new branches are skipped). | Unchanged pixels, but the 2D path now runs through the new interface. |
| Verification | Screenshot pairs (D3D9 vs D3D12) of title, login, server select, char-select frame, inventory, taskbar, chat and messenger in the real client, plus automated decoder and bridge tests. | Screenshot pairs D3D9-before vs D3D9-after (must be identical), plus the standalone tests. |
| Risk to default path | Low: new code sits behind `if (backend is D3D12)` branches. | Medium: the default 2D path changes implementation (behind the same pixels). |

**Recommendation: A.** It delivers a visible, testable D3D12 UI now, keeps the default path byte-for-byte equivalent in behaviour, and the hidden D3D9 device is a transitional scaffold that disappears once milestones 3–6 land. B is the conservative alternative if the owner prefers no runtime D3D12 switch yet.

The inventory below is for **option A**. Option B touches the same functions; only `d3dapp`/`Neuz.cpp` differ (B needs no hidden window).

## 3. New isolated files (no coordination needed)

All under `GameSource/Modernization/DirectX12/`:

| File | Purpose |
| --- | --- |
| `RenderBackend.h` (extend) | Add `SetClipRect` (window clipping, replaces `SetViewport` use), `DrawLines` (2DRender line/rect outlines use line lists/strips), and `CreateTexture` from 16-bit A1R5G5B5 source. |
| `D3D12Backend.cpp`, `D3D9Backend.cpp` (extend) | Implement the above. |
| `ImageDecoder.h/.cpp` | DDS (A1R5G5B5, R5G6B5, A8R8G8B8, X8R8G8B8, DXT1/3/5), TGA (raw/RLE, 24/32-bit), BMP, PNG, JPG (via Windows WIC). Applies the colour key, the A1R5G5B5 quantization and the power-of-two padding exactly as the D3D9 loader does. |
| `neuz/RendererSelect.h/.cpp` | Backend choice (`-renderer=d3d12` / `neuz.ini`), default D3D9; owns the `IRenderDevice`. |
| `neuz/Render2DBridge.h/.cpp` | Converts `TEXTUREVERTEX`/`TEXTUREVERTEX2`/`DRAWVERTEX` arrays and D3D9-style blend/filter state into `IRenderDevice` calls; `CTexture` ↔ `TextureHandle` mapping. Shared files call into this, keeping their own edits to short branches. |
| `tests/test_image_decoder.cpp` | Decodes **every** UI resource (Theme/Icon/Item) and compares each pixel with D3DX's A1R5G5B5 output. Release-safe explicit checks. |
| `tests/test_2d_bridge.cpp` | Each `C2DRender` primitive (fill rect, gradient rect, round rect, lines, triangles, every `RenderTexture*` variant, `CTexturePack`, glyph text) on D3D9 vs D3D12, with pixel parity. |

## 4. Shared files to edit (option A) — exact functions

Each edit is an early `if (Render2DBridge::Active()) { …new path…; return …; }` branch at the top of the function, or a member addition. **The existing D3D9 code below each branch is not changed.**

### `_Common/2DRender.h`
- `class C2DRender`: add `FlyffRender::IRenderDevice* m_pRender` (null in D3D9 mode).
- `class CTexture`: add `FlyffRender::TextureHandle m_hTexture` next to `m_pTexture`.
- `class CTexturePack`: add `FlyffRender::TextureHandle m_hTexture`.
- No signature changes. `m_pTexture` and `GetTexture()` stay for D3D9 and 3D code.

### `_Common/2DRender.cpp`
| Line | Function | Change |
| --- | --- | --- |
| L141, L174 | `C2DRender::RestoreDeviceObjects`, `C2DRender::InvalidateDeviceObjects` | Skip VB creation/release in D3D12 mode |
| L192, L205 | `C2DRender::SetViewport` (2 overloads) | Set clip rect on D3D12 |
| L252 | `C2DRender::RenderFillRect` | D3D12 branch |
| L377 | `C2DRender::RenderRect` | D3D12 branch (lines) |
| L451 | `C2DRender::RenderRoundRect` | D3D12 branch |
| L461 | `C2DRender::RenderLine` | D3D12 branch |
| L644 | `C2DRender::RenderTexture2` | D3D12 branch |
| L692 | `C2DRender::RenderTextureColor` | D3D12 branch |
| L740 | `C2DRender::RenderTextureEx` | D3D12 branch |
| L797 | `C2DRender::RenderTextureEx2` | D3D12 branch |
| L846 | `C2DRender::RenderTexture` | D3D12 branch |
| L895 | `C2DRender::RenderTextureRotate` | D3D12 branch |
| L967 | `C2DRender::RenderFillTriangle` | D3D12 branch |
| L1003 | `C2DRender::RenderTriangle` | D3D12 branch |
| L1067 | `CTexture::CreateTexture` | Create via bridge in D3D12 mode |
| L1208 | `CTexture::LoadTexture` | Decode with `ImageDecoder` in D3D12 mode |
| L1062, L1577, L1587 | `CTexture::DeleteDeviceObjects`, `CTexture::Invalidate`, `CTexture::SetInvalidate` | Release/recreate handle |
| L1614, L1620, L1628 | `CTexturePack::DeleteDeviceObjects`, `RestoreDeviceObjects`, `InvalidateDeviceObjects` | Handle lifetime |
| L1695, L1722 | `CTexturePack::Render` (2 overloads) | D3D12 branch |
| L1756 | `CTexturePack::LoadScript` | Decode via bridge (`CTexturePack::LoadTexture` is declared in the header but has no definition, so it isn't touched) |
| L2002, L2019 | `CTextureMng::AddTexture` (2 overloads) | Pass through (no logic change) |

### `_DirectX/d3dfont.h`, `_DirectX/d3dfont.cpp` (`CD3DFont`)
| Line | Function | Change |
| --- | --- | --- |
| L572 | `CD3DFont::InitDeviceObjects` | Keep GDI setup; no D3D9 device use in D3D12 mode |
| L658 | `CD3DFont::CreateTexture` | Glyph-cache page as `TextureHandle` |
| L679 | `CD3DFont::RestoreDeviceObjects` | Skip VB/state blocks in D3D12 mode |
| — | `CD3DFont::InvalidateDeviceObjects`, `DeleteDeviceObjects` (L780, L796) | Handle lifetime |
| L914 | `CD3DFont::CopyToTexture` | `UpdateTexture` instead of `LockRect` |
| L974 | `CD3DFont::GetFontTex` | Uses the above (no logic change) |
| L1108, L1218 | `CD3DFont::DrawText` (2 overloads) | Batched quads via bridge |
| `d3dfont.h` | `struct FONTTEX` / `class CD3DFont` | Add `TextureHandle` per glyph page |

`CD3DFontAPI` (L139/L282/L364) draws through `ID3DXFont` and is **not** migrated; verify whether the client uses it at runtime (if it does, it's added to this list before work).

### `_DirectX/d3dapp.h`, `_DirectX/d3dapp.cpp` (`CD3DApplication`)
| Line | Function | Change |
| --- | --- | --- |
| L872 | `Initialize3DEnvironment` | In D3D12 mode: create the D3D9 device on a hidden window, then `IRenderDevice` on `m_hWnd` |
| L1171 | `Reset3DEnvironment` | D3D12 lost-device path: `Recover()` + `RestoreDeviceObjects` chain |
| L816 | `HandlePossibleSizeChange` | `IRenderDevice::Resize` |
| L1559 | `Render3DEnvironment` | D3D12 present path; D3D9 path unchanged |
| L1838 | `Cleanup3DEnvironment` | Release `IRenderDevice` |
| L542 | `MsgProc` | `WM_SIZE` minimize/restore/maximize → `Resize` |
| `d3dapp.h` | `class CD3DApplication` | Add `FlyffRender::IRenderDevice* m_pRender`, `HWND m_hWndD3D9Hidden` |

### `Neuz/Neuz.cpp` (`CNeuzApp`)
| Line | Function | Change |
| --- | --- | --- |
| L585 | `CNeuzApp::InitDeviceObjects` | Hand `m_pRender` to `C2DRender`, fonts, theme |
| L907 | `CNeuzApp::RestoreDeviceObjects` | Same |
| L1056 | `CNeuzApp::InvalidateDeviceObjects` | Same |
| L1381 | `CNeuzApp::Render` | D3D12 mode: `BeginFrame` → UI → `EndFrame`; 3D world skipped |
| L148 | `CScreenEffect::Render` | Full-screen fade quad via bridge |
| L1269 | `CNeuzApp::CaptureBitmap` | Screenshot from `EndFrame` capture in D3D12 mode |

### `_Interface/ITheme.cpp` (`CTheme`) — window frames, backgrounds, gauges
L449 `RestoreDeviceObjects` · L479 `RenderDesktop` · L572 `RenderWndBaseFrame` · L773 `RenderWndBaseBkgr` · L1252 `MakeGaugeVertex` · L1419 and L1476 `RenderGauge` (2 overloads) · L1699 `RenderWndGauge` · L1785 `RenderWndGauge2`. Also reads `m_pTexture` in L841 `RenderWndButton`, L903 `RenderWndButton_4Texture`, L985 `RenderWndButton_6Texture`, L1100 `RenderWndButtonCheck`, L1128 `RenderWndButtonRadio` (switch to the bridge's texture accessor).

### `_Interface/WndBase.cpp` (`CWndBase`) — every window's paint path
L482 `PaintRoot` · L561 `Paint` · L644 `PaintChild` (viewport → clip rect) · L712 `RenderWnd` · L740 `MakeVertexBuffer` · L772 `RestoreDeviceObjects` · L2723 `AdjustWndBase` (builds window backgrounds by locking a texture → bridge `CreateTexture`).

### `_Interface/WndNeuz.cpp`
L307 `CWndNeuz::AdjustWndBase` (texture build, as above). L44 `CWndTitleBar::OnInitialUpdate` and L734 `CWndNeuz::CreateControl` only pass the device into `CWndBase::SetTexture`: **no change expected** (listed because they reference the device).

### `_Interface/WndControl.cpp`
L1827 `CWndListBox::OnDraw` (render state) · L740 `CWndButton::OnLButtonDown`, L755 `CWndButton::OnMouseMove`, L4926 `CWndComboBox::OnInitialUpdate` (read `m_pTexture`: switch to accessor). L1610 `CWndScrollBar::OnInitialUpdate`, L2484 `CWndText::OnInitialUpdate`: device passed to `SetTexture` only, **no change expected**.

### `_Interface/WndManager.cpp` (`CWndMgr`)
L961 `OpenTitle` (Clear) · L1881 `OnEraseBkgnd` (Clear, render state) · L3705 `SaveBitmap` (screenshot) · L2108 `SetPlayer` (vertex lock; to be confirmed during work).

### `_Interface/WndMessageBox.cpp`
L72 `CWndMessageBox::OnInitialUpdate`, L279 `CWndMessageBoxUpper::OnInitialUpdate`: device passed to `SetTexture` only, **no change expected**.

### `Neuz/Neuz.vcxproj`
Add `ClCompile`/`ClInclude` entries for the new `Modernization\DirectX12` files (backend, decoder, bridge). Includes use relative paths, so **no change to `AdditionalIncludeDirectories`** is needed. Libraries come in via `#pragma comment` (`d3d12`, `dxgi`, `d3dcompiler`, `windowscodecs`). No change to existing configurations or toolset.

## 5. Explicitly out of milestone 2

**3D-model UI (→ milestone 3, character rendering):** `WndTitle.cpp` L1647 `CWndSelectChar::OnDraw`, L2315 `CWndCreateChar::OnDraw`; `WndField.cpp` L6997 `CWndStatus::OnDraw`, L5755 `CWndNavigator::OnEraseBkgnd`, L8468 `CWndCard::OnEraseBkgnd`, L2388/L2640 character windows; `WndShop.cpp` `CWndBeautyShop::OnDraw`; `WndGuideSystem.cpp` `CWndGuideSystem::OnDraw`; `WndActiveDesktop.cpp` `CWndDesktopClockworks::OnDraw`. In D3D12 preview mode these panels show their 2D frame only.

**Remaining in-game 2D (→ milestone 2b, inventoried separately before work):** direct D3D9 drawing in `WndField.cpp` (`CWndStatus::RenderGauge` L7466, `CWndStatus::RestoreDeviceObjects` L7415, `CWndSkillTreeEx::RestoreDeviceObjects` L3468, `CWndVideoCapture::OnDraw` L1846), `WndTaskBar.cpp` (`CWndTaskMenu::OnInitialUpdate` L2790 and 45 `m_pTexture` reads), `WndWorld.cpp` (`RenderDeathFade` L800, `RenderMoonAtmosphere` L858, `OnEraseBkgnd` L934, `RenderArrow` L1202, `RenderWantedArrow` L5689, `CCaption::AddCaption` L203, `CCapTime::SetTime` L379), `DialogMsg.cpp` (`CDialogMsg::Render` L383), the rank/guild/PvP/job windows, and the `m_pTexture` readers in `WndItemCtrl`, `WndTradeCtrl`, `WndMotion`, `WndCommunication`. Until 2b, these elements are missing in D3D12 preview mode; the default D3D9 mode is unaffected.

**3D world, models, terrain, effects:** milestones 3–6.

## 6. Tests and evidence for milestone 2

- `test_image_decoder`: every Theme/Icon/Item file (about 3,280) decoded and compared pixel-for-pixel with D3D9/D3DX A1R5G5B5 output.
- `test_2d_bridge`: each `C2DRender`/`CTexturePack`/font primitive on D3D9 vs D3D12 with pixel parity, plus the milestone-1 suite. Release-safe explicit checks throughout.
- Matched builds of Neuz Release|Win32 in an isolated output folder: default mode verified unchanged (D3D9 screenshots before/after identical), plus D3D12 preview screenshots of title, login, server select, character-select frame, and the in-game UI over an empty world.
- GPU validation stays **not tested** until Graphics Tools is installed.
- No runtime installation, server restart or database change.

## 7. Coordination asks

1. Choose **A** (recommended) or **B**.
2. Confirm that no in-flight canonical work touches the functions in section 4, or name the ones that do so the branches can be placed around them.
3. Confirm the switch name: `-renderer=d3d12` command-line flag and/or `Renderer=d3d12` in `neuz.ini`.
