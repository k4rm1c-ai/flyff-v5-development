# Merging the anti-cheat (phase 1 server-move fix + phase 2 heartbeat)

Patches are applied from the `FlyffOriginalV5` folder, in this order.

| # | Patch | Files | Shared? | Preimage SHA256 |
| --- | --- | --- | --- | --- |
| 1 | `anticheat-own-files.patch` | Anti-cheat files only: `WorldServer/AntiCheat.cpp`, `AntiCheat.h`, `AntiCheatEngine.h`, `ANTICHEAT.md`, `Tests/AntiCheatEngineTest.cpp` (changed). New: `WorldServer/AntiCheatHeartbeat.h`, `ANTICHEAT-QA.md`, `_Common/AntiCheatProtocol.h`, `Neuz/AntiCheatClient.cpp/.h`, `Neuz/AntiCheatClientGlue.cpp/.h`, `Neuz/AntiCheatQA.cpp` (QA project only), `Tests/AntiCheatHeartbeatTest.cpp`, `Tests/AntiCheatClientTest.cpp` | No | `49d2f806…`, `25524299…`, `4624fd04…`, `4162fbee…`, `7eb89741…` |
| 1b | `anticheat-own-files-update-from-826d2130.patch` | Same files. **Use instead of 1** only if the previous own-files patch (commit `826d2130`) is already applied | No | the files as patch 826d2130 left them |
| 2 | `anticheat-usercpp-hook.patch` | `WorldServer/User.cpp` | **Yes** | `3ce447ba9cf602b2…` |
| 3 | `anticheat-phase2-hooks.patch` (+26/-0) | `_Network/MsgHdr.h`, `WorldServer/DPSrvr.h`, `DPSrvr.cpp`, `Neuz/DPClient.cpp`, `Neuz.vcxproj`, `Neuz.ResizeQA.vcxproj`, `Neuz.Inventory88QA.vcxproj` | **Yes** | `anticheat-phase2-base-hashes.sha256` |

Patch 3 only adds lines:

- the two message IDs
- the `OnAntiCheatReport` declaration, its `ON_MSG` line and a 6-line handler
- one `case SNAPSHOTTYPE_ANTICHEAT:` line plus an include in `DPClient.cpp`
- two `<ClCompile>` entries per client project

The phase 2 code is inert until `Heartbeat=1` is set in `AntiCheat.ini` (default 0).

## The User.cpp hook: 4 lines in 2 places

If `User.cpp` has changed again and the patch no longer applies, add these by hand. Nothing else in `User.cpp` changes.

1. **Include:** directly after `#include "RequestValidation.h"` (line 15 today):

   ```cpp
   #include "AntiCheat.h"
   ```

2. **Hook:** first statements inside `void CUserMng::AddSetPos( CCtrl* pCtrl, D3DXVECTOR3 & vPos )` (line 3606 today), before `CAr ar;`:

   ```cpp
   	// Server-authorized position (summon, teleport, Blink, revival, corrections): new anti-cheat baseline.
   	if( pCtrl && pCtrl->GetType() == OT_MOVER && ( (CMover*)pCtrl )->IsPlayer() )
   		AntiCheat_OnServerMove( (CUser*)pCtrl, vPos );
   ```

The hook must stay in `AddSetPos` itself, not in its callers, so that every server-side move is covered, including future ones. It only records the position; it doesn't change what `AddSetPos` sends.

## Apply

```
git apply --check --whitespace=nowarn Source\...\anticheat-own-files.patch
git apply --check --whitespace=nowarn Source\...\anticheat-usercpp-hook.patch
git apply --check --whitespace=nowarn Source\...\anticheat-phase2-hooks.patch
```

Then run them without `--check`, and build WorldServer, Neuz and (for QA only) `Neuz.AntiCheatQA.vcxproj`, all Release|Win32. Keep `Mode=1` and `Heartbeat=0` in `Server\Resource\AntiCheat.ini`.

`Heartbeat=1` may only be set once the WorldServer **and every client in use** come from this build. A client without the handler cannot parse the new snapshot and disconnects.

To undo, run `git apply -R` with the patches in reverse order, then rebuild.
