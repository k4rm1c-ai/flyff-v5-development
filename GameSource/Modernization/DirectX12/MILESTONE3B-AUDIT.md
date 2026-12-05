# Milestone 3b: UI draw-path audit

How each client draw path that can reach the hidden D3D9 device outside the world section is handled in DirectX 12 mode. Source: `GameSource/Program` in the development repo. Paths are relative to it.

- **Routed:** drawn by DirectX 12 through the bridge.
- **Panel:** drawn on D3D9, then that viewport is copied and blended over the UI.
- **Pass:** untouched (inside the world section, or rendering into a texture).

## Pre-transformed (XYZRHW / POSITIONT) draws

| Where | What | Handling | Risk |
| --- | --- | --- | --- |
| `_Common/2DRender.cpp` (RenderTexture*, FillRect, RenderRect `:384`, RenderLine `:458` `:486`, FillTriangle `:1039`) | Triangle strips/lists and line strips/lists, FVF DRAWVERTEX / TEXTUREVERTEX / TEXTUREVERTEX2 | Routed (bridged branches, plus the wrapper for direct calls) | Low |
| `_DirectX/d3dfont.cpp:1187` `:1201` `:1309` `:1325` | CD3DFont text: XYZRHW\|DIFFUSE\|TEX1 vertex buffer, `DrawPrimitive` | Routed (pre-transformed VB moved to system memory) | Low |
| `_DirectX/d3dfont.cpp:719` `:765` `:1118` | CD3DFont state blocks: `BeginStateBlock`/`EndStateBlock` at restore; `Capture`/`Apply` around each DrawText | **Was a gap, now fixed.** Capture/Apply reach the real device directly, so text drawn over an open 3D preview saved and restored the panel's coverage blend. This produced wrong text blending and a corrupted blend for the rest of the preview. State blocks are now wrapped and close the panel first. Test: `wrapper_stateblock_font` (fails with the fix disabled) | Was high (character, inventory and select screens draw names over models) |
| `_Interface/ITheme.cpp` (5 draws), `WndBase.cpp`, `WndField.cpp`, `WndWorld.cpp` | Theme gauges, taskbar art, direct `DrawPrimitive(UP)` | Routed | Low |
| `_Common/World3D.cpp:1125` `_DrawRect` | XYZRHW\|DIFFUSE rect | Routed outside the world section, pass inside | Low |
| `_Common/object3d.cpp:417` `:455` | Shadow mask (XYZRHW\|DIFFUSE full-screen quad, **stencil test**) | **Was a gap, now fixed.** If drawn in a preview, it was routed without the stencil test, giving a dark quad over the UI. Stencil-enabled 2D now goes to a panel | Medium (previews with shadows) |
| `_Common/modelglobal.cpp:285` `:1144` `:1257` `:1359` `:1490` `:1621` `:1939` | Glow/blur post-process quads (XYZRHW\|TEX1) | Pass: world section or render-to-texture. Their vertex buffers are now system memory (4 vertices, negligible) | Low |
| `_Common/shader.cpp:46` | Declaration from XYZRHW\|TEX1 for the blur vertex shader | Panel/pass: a vertex shader is bound, so it is classified 3D | Low |
| Any `SetVertexDeclaration` with POSITIONT and no vertex shader | none found in UI code | **Now routed** when the layout is FVF-ordered. Otherwise panel. The declaration is read in preference to `GetFVF`, because the runtime reports a converted FVF even for reordered declarations. Test: `wrapper_positiont_decl` | Low |
| `DrawIndexedPrimitive` with pre-transformed vertices | none found (all 18 calls are terrain/objects: `lod.cpp`, `object3d.cpp`, `World3D.cpp:3108`) | **Now routed** from readable buffers (base vertex honoured). Otherwise panel. Test: `wrapper_indexed` | Low |
| `DrawIndexedPrimitiveUP` strips/fans | none found | **Now routed** (was skipped). Test: `wrapper_indexed` | Low |
| Point lists | `ParticleMng.cpp:466` `:499`, `Graphic3D.cpp:37` are 3D (FVF XYZ). No 2D point lists | A 2D point list now goes to a panel (was silently dropped by the bridge). Test: `wrapper_fallback_panel` | Low |
| Second texture stage in a 2D draw | none found in UI code | Panel when stage 1 has a texture and COLOROP ≠ DISABLE. Test: `wrapper_fallback_panel` | Low |
| Cube/volume texture in a 2D draw | none found | Panel (was drawn untextured) | Low |

Every panel fallback is still logged once through `CountUnsupported` (shown in `Render2D.log` with `-perflog`), so new cases show up in QA.

## D3DX helpers

| Where | What | Handling | Risk |
| --- | --- | --- | --- |
| `_DirectX/d3dfont.cpp:121` `:306`-`:338` (`CD3DFontAPI`) | `ID3DXSprite` + `ID3DXFont`, used by the area-name/title captions (`_Interface/ITheme.cpp:140`, `WndWorld.h:18`) | Panel. D3DX sprites draw transformed geometry through a declaration, so each caption batch costs one viewport copy. Correct, but measured by `panel_ms` | Low (perf only, captions are occasional) |
| `ID3DXLine` | not used | n/a | none |

## Device state while a panel is open

| What | Handling |
| --- | --- |
| `SetRenderState` (blend states) | Recorded as the game's state; the device holds the coverage blend (existing) |
| `GetRenderState` (blend states) | **Was a gap, now fixed.** It returned the coverage blend, so a get-then-restore sequence would have written coverage values into the game's state. It now returns the game's values |
| `CreateStateBlock`, `BeginStateBlock` | Close the panel first, so the game's state is captured. During recording, `SetRenderState` is passed through unmodified |

## Screenshots

`CWndMgr::ScreenCapture` → `SaveBitmap` (`_Interface/WndManager.cpp:3678`, `:3705`) locks the D3D9 back buffer, which in DirectX 12 mode lacks the UI. `CNeuzApp::CaptureBitmap` (`Neuz/Neuz.cpp:1243`) is dead code (commented out). The bridge now has `RequestCapture(path)`, `CapturePending()` and `CaptureFrame()`; the game hook is proposed below and is not applied.

## Not covered

- An XYZRHW draw with a Z test against previously drawn 3D is routed without depth. No UI case was found: `CD3DFont` enables Z only with `D3DFONT_ZENABLE`, which the UI doesn't pass.
- Index buffers in `D3DPOOL_DEFAULT` with `D3DUSAGE_WRITEONLY` can't be read, so such indexed 2D draws go to a panel. None exist.
