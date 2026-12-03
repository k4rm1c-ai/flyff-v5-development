# Neuz graphics and 64-bit port checkpoint

Updated 2026-12-04. The final target is an x64 Neuz with a modern renderer. The current playable Win32 Direct3D 9 client remains the acceptance baseline while the port is built and compared.

## Source facts

`_DirectX/d3dapp.cpp` creates a Direct3D 9 device with `Direct3DCreate9`; `_DirectX/d3dapp.h` stores `LPDIRECT3D9`, and scene/UI code uses D3DX9 types and `LPDIRECT3DDEVICE9`. This is a renderer-wide dependency, not a version number that can be changed in the project settings. `Neuz.vcxproj` lists `Release|x64`, but it has no x64 `ItemDefinitionGroup` for compiler and linker options; the active `Release|Win32` group does. The read-only `scripts/Test-NeuzModernization.ps1` check found 32 bundled static libraries with x86 COFF members and zero with x64 members, including D3DX9 and NPGameLib libraries.

The source also stores process pointers in 32-bit `DWORD` fields and casts, including `_Interface/WndBase.cpp` tooltip keys, `_Interface/WndItemCtrl.cpp` and `_Interface/WndTaskBar.cpp` shortcuts, `_Interface/WndTitle.cpp` server-list item data, and `_Interface/FuncTextCmd.cpp` command scanner data. These must be audited by use: replace process-local pointer storage with `uintptr_t`/`DWORD_PTR` or typed pointers, while preserving 32-bit wire and save fields where they represent IDs. A blanket `DWORD` replacement would change protocol layouts.

The first UI-only correction is in `_Interface/WndControl.h/.cpp` and `_Interface/WndTitle.cpp`: list-box item storage is now `DWORD_PTR`; server-list pointers use `SetItemDataPtr`/`GetItemDataPtr`. Numeric `GetItemData` remains a 32-bit ID API. This does not change network or save data. A combined Neuz Release Win32 build passed on 2026-12-04 (isolated candidate SHA-256 `AA83C91F2A31925B2022C10E41CF1C94A4CFE7361B09525F9C688F72D0A3700E`). Title-screen QA and the rest of the x64 pointer audit remain open.

The next source-only UI correction changes `CToolTip`'s process-local key from `DWORD` to `DWORD_PTR` and updates the three callers that use an object pointer as that key. This edit came after the combined candidate above and has not yet been compiled or included in a runtime binary. The copied EXP Box QA client remains on that earlier candidate; further Neuz builds are paused until its connected test finishes.

## Implementation route

1. Keep the current Direct3D 9 Win32 binary installable and use a separately named x64 build output. Add x64 compiler/linker configuration only after x64 dependencies are available or their source equivalents replace them.
2. Remove pointer truncation and size-dependent struct assumptions. Compile every client-linked library and Neuz for x64, then compare login, world entry, models, UI, audio, effects, save/re-entry, and two-client packets with the Win32 baseline.
3. Introduce a renderer boundary for device creation, textures, buffers, draw submission, text/UI, and device-resize lifecycle. Preserve original resource IDs and data formats at this boundary.
4. Implement the requested latest DirectX destination as Direct3D 12 after the renderer boundary and x64 resource compatibility are proven. A Direct3D 11 backend can be used as a measured intermediate, but is not the final target. Vulkan is feasible as an additional backend, especially for portability, and would need its own shader/resource implementation and testing. Do not switch the installed game to either backend until feature parity and performance are measured.

This checkpoint does not claim an x64 executable or modern renderer. The immediate blockers are x64 library availability, pointer-width correctness, and the fixed-function/D3DX9 rendering path. Run `scripts/Test-NeuzModernization.ps1` after each dependency replacement to measure progress.

Official references: [Direct3D 12 programming guide](https://learn.microsoft.com/en-us/windows/win32/direct3d12/directx-12-programming-guide), [Microsoft DirectX graphics guidance](https://learn.microsoft.com/en-us/windows/win32/getting-started-with-directx-graphics), [Vulkan Guide](https://docs.vulkan.org/guide/latest/).
