# Options control audit — 2026-12-03

The active Options window uses `APP_OPTEX_AV`, `APP_OPTEX_ETC`, and `APP_OPTEX_GAME` in paired `Client/resdata.inc` and `Source/resource/resdata.inc`. Their owning handlers are `WndOption.cpp` for AV/ETC and `WndOptionGame.cpp` for Game.

Removed from `APP_OPTEX_AV`: `WIDC_RADIO16` (offscreen placeholder at negative Y), `WIDC_CHECK4` (Window Mode), and `WIDC_CHECK5` (Off SFX). None has a reference in the owning source handler. The two visible checks had no command path, so clicking them could not change the configured option.

After removal, the active tabs contain 24 AV, 14 ETC, and 16 Game interactive controls. Every remaining interactive ID has an owning-source reference. Static text and background art are not command controls and were retained. Client and Source resdata bytes are identical. A Neuz build and live Options visual check remain required before calling the layout accepted.
