# Platform modernization feasibility (Original source)

Read-only source audit, 2026-12-04. This plan does not change the installed Win32 game, SQL data, resources, or active QA runtime. The current Original Release|Win32 build and gameplay tests remain the comparison baseline. It does not claim that x64, Direct3D 12, Vulkan, or Linux server binaries exist.

## Current dependency map

| Goal | Evidence in Original source | Consequence |
| --- | --- | --- |
| 64-bit Neuz | `Neuz.vcxproj` declares `Release|x64`, but has no matching `ItemDefinitionGroup`; `client-graphics-x64-port.md` records 32 bundled x86 libraries and no x64 replacements. `_Interface/WndControl` and tooltip keys have begun pointer-width corrections. | An x64 configuration label cannot produce a working client. Rebuild or replace every client-linked x86 library, then audit pointer storage without changing fixed-width packet/save IDs. |
| Modern graphics | `_DirectX/d3dapp.cpp` calls `Direct3DCreate9`, owns device reset, and `d3dapp.h` exposes `LPDIRECT3DDEVICE9`; `Neuz.cpp` uses `D3DXMATRIX`. | Rendering, UI, effects, textures, and resize all depend on D3D9/D3DX. A backend boundary and asset/shader conversion are prerequisites for Direct3D 12 or Vulkan. |
| Linux game servers | The eight normal game projects are MSVC `.vcxproj` Release|Win32 builds. `_Network/CmnHdr.h` uses Winsock and IOCP; WorldServer and DatabaseServer run Win32 `GetMessage` loops; `_Network/Mcl` uses `HANDLE`, `CRITICAL_SECTION`, and file mapping. | The present server executables cannot be copied into a native Linux image. Platform services and network completion handling need replacements, with packet compatibility tests. |
| Database portability | The current runtime uses SQL Server; `_Database/Query.cpp` has ODBC transaction handling, while DatabaseServer has Windows UI/file APIs. | A Linux server port must first prove an ODBC driver and the existing SQL schema/transaction semantics on its target host. Changing database engine is a separate migration. |
| Docker | Current programs are Windows executables with Windows APIs and a SQL Server dependency. | A Windows-container proof of concept may be possible after supported base-image, licensing, network and persistent-volume checks; Docker does not by itself make these binaries Linux-native. Native Linux containers require the server port. |

## Phases and acceptance gates

1. **Baseline capture.** Freeze an accepted Original Win32 manifest and protocol/save fixtures. Record login, world entry, combat, inventory 88, socket V2, social, voice, and save/re-entry behavior. This is the parity reference, not a new gameplay feature.
2. **Pointer and dependency audit.** Enumerate every client-linked static library's machine type and every pointer-to-32-bit cast. Correct process-local pointer storage with `uintptr_t`/`DWORD_PTR` while keeping wire and SQL fields fixed width. Gate: normal Win32 build and existing gameplay regression pass after each small change.
3. **x64 client prerequisites.** Acquire or source-build x64 equivalents of D3DX/NPGameLib and other x86-only libraries, add a complete x64 project profile and separate output name, then compile. Gate: x64 login/world entry, model/UI/audio parity, packet interoperability with Win32 servers, and save/re-entry. Do not replace installed Neuz before parity.
4. **Renderer boundary.** Isolate device lifecycle, texture/buffer creation, draw submission, fonts/UI, and resize behind a narrow interface while D3D9 remains the active backend. Gate: visual comparison and repeated resize/device-loss tests on the accepted Win32 client.
5. **Modern renderer.** Build a Direct3D 12 backend (the requested DirectX destination) with shader and fixed-function replacements. Add Vulkan only as a separately measured backend. Gate: models, UI, effects, terrain, text, input, window resize and performance parity on representative hardware. A D3D11 intermediate is optional, not an implicit final target.
6. **Server platform boundary.** Separate Win32 window loop, timers, threading, file mapping, sockets/IOCP, and filesystem calls from game logic. Introduce a Linux implementation with epoll or an equivalent event loop and test the exact packet formats. Gate: multi-process login/world join, reconnect, save/recovery, and two-client gameplay against the existing SQL database.
7. **Deployment packaging.** First prove repeatable Windows deployment; then consider Windows containers if host support and persistence requirements are met. Build native Linux images only after phase 6, with external SQL connectivity, persistent logs/config, health checks, ordered startup/shutdown, and restore drills. Gate: cold start, full save/re-entry, failure recovery, and backup restore.

## Safe first source change after live QA

Add a **compile-only pointer-width guard** in the client list-control and tooltip code: typed `static_assert` checks that process-local item/key storage is at least `sizeof(void*)`, plus a tiny native fixture exercising pointer round-trip on Win32 and x64. It touches no packet, database, resource, or installed runtime layout. The existing list-control and tooltip corrections in `client-graphics-x64-port.md` make this the smallest useful next step. Run the normal Original Win32 compile and fixture before considering any x64 project edit.

The older `client-graphics-x64-port.md` is the detailed Neuz-specific checkpoint. This document adds the server and deployment dependencies and orders the three requested goals without altering current QA.

### First step completed

The list item and tooltip headers now assert at compile time that `DWORD_PTR` can hold a process pointer. `Source/Program/Tests/pointer_width_ui_roundtrip.cpp` round-trips both key forms and checks a nonzero upper 32-bit value on x64. The fixture compiled with `/W4 /WX` and passed on both Win32 and x64 using the Original toolchain; outputs are `Run/UiPointerWidth_x86.exe` and `Run/UiPointerWidth_x64.exe`. This is a source/fixture check only; the Neuz project was not rebuilt and no installed binary or runtime was changed. The next x64 blocker is still the 32 bundled x86 libraries and incomplete `Release|x64` project profile.

### First renderer seam completed

`Source/Program/_DirectX/RendererDeviceLifecycle.h` now forwards the D3D9 API factory, device creation, and reset with the same arguments and return values. The three device-creation branches and the reset call in `d3dapp.cpp` pass through that seam. The legacy file was edited byte-preservingly. `Source/Program/Tests/renderer_device_lifecycle_fixture.cpp` exercises argument and HRESULT forwarding with a mock; `/W4 /WX` fixture builds passed in both Win32 and x64, producing `Run/RendererLifecycle_x86.exe` and `Run/RendererLifecycle_x64.exe`. No game project was rebuilt or installed. This is a D3D9 lifecycle seam only; rendering, resources, and UI still use D3D9/D3DX types directly. The next renderer task is to inventory those calls and define a backend-neutral resource/draw interface before implementing D3D12 or Vulkan.

### Shared 2D draw/resource seam completed

A source scan found the highest concentration of vertex-buffer and draw calls in `_Common/SkyBox.cpp`, `_Common/lod.cpp`, and `_Common/2DRender.cpp`; the last is a shared UI drawing path. `_Common/2DRender.cpp` now forwards its 15 active vertex-buffer creations, one texture creation, and six primitive draws through `_DirectX/RendererDrawResourceAdapter.h`, preserving the original argument order, `HRESULT`, resource pool, and call sequence. The legacy source was edited byte-preservingly and commented-out calls stayed untouched. `Tests/renderer_draw_resource_fixture.cpp` checks argument and error-result forwarding with a mock; `/W4 /WX` fixture builds passed in both x86 and x64 from Original `Run`. The game project and installed client were not rebuilt during live QA.

The exact remaining path to D3D12/Vulkan is: (1) inventory and route shared state/binding calls, including `SetTexture`, `SetFVF`, `SetStreamSource`, and render/sampler states; (2) define backend-neutral vertex/texture/target descriptors and draw commands, plus lifetime and device-loss contracts; (3) port 2D UI and text first, then terrain/models/effects, replacing fixed-function and D3DX code with shaders; (4) add a D3D12 backend, optionally Vulkan, and prove visual, resize, input, and performance parity. The current forwarding seams are intentionally D3D9-shaped and are not themselves a modern renderer.

### Later Original build update

The normal Original Release|Win32 Neuz project subsequently rebuilt successfully with these D3D9 forwarding seams and was installed in the matched 2026-12-04 Original binary set. This is a build check only; repeated resize, device-loss and visual parity remain in-game acceptance items. No x64, D3D12, Vulkan, Linux or Docker binary was produced.
