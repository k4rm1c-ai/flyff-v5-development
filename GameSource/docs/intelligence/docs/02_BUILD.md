# Build and platform
Recommended baseline: Release|Win32, not verified build. Solution exposes Debug|Win32 and Release|Win32. All 9 vcxproj use v143; SDK 10.0.26100.0 observed. 167 declarations (95 Win32,72 x64), no dedicated x64 ItemDefinitionGroup. AccountServer/DatabaseServer lack x64 declarations.
Prior direct compilation inventory: 540 project entries, 316 unique files; excluded sources not necessarily dead. DatabaseServer selects DbManager.cpp, not NewDbManager.cpp. Seven apps use _Network/Net; AccountServer references _Network/Net2 buffer.
48 .lib and 6 .dll files inspected, all recognized x86 machine identifiers; actual linked subset unverified. D3D9/D3DX9, Winsock2, ODBC, MCL, DirectSound, WinMM, IMM32, PDH, video and diagnostics. Source pragmas add dependencies.
## Portability
Preserve wire widths and vector mathematics. MemPooler casts pointers to DWORD (_Network/Misc/Include/MEMPOOLER.H:109-115): x64 blocker. DirectX types embedded in gameplay headers. Characterize Win32 before x64 or browser changes. No binary build or runtime verification authorized.
