# Neuz startup splash checkpoint

The Original Neuz source now displays a small native splash using its existing `IDI_MAIN_ICON` while Direct3D resources and the login UI initialize. The game window is created hidden during this period. On successful `g_Neuz.Create`, the splash closes and the game window appears; if creation fails, the splash closes before Neuz exits. There is no timer or simulated progress percentage.

Owning files: `Source/Program/Neuz/NeuzMsgProc.cpp` and the client-only initial-window flag in `Source/Program/_DirectX/d3dapp.cpp` (shared with the resize changes). A combined isolated Release Win32 Neuz build passed on 2026-12-04; binary SHA-256 `6489C7D8C625D957B93E680221EDD0B5AEA4B415D2175DE8FD6D7BB12364F309` at `Build/ResizeQA/Client/Neuz.exe`.

The copied QA client was still running when this build finished. The binary has not been installed into the copied runtime or Original Client. Live checks still needed: splash appears before the game window, closes when login is drawn, does not obscure a startup error, and the login and world-entry paths remain usable.
