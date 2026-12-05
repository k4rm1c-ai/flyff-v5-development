# Merging the anti-cheat server-move fix

Two patches, both applied from the `FlyffOriginalV5` folder.

| Patch | Files | Shared? | Preimage SHA256 |
| --- | --- | --- | --- |
| `anticheat-own-files.patch` | `WorldServer/AntiCheat.cpp`, `AntiCheat.h`, `AntiCheatEngine.h`, `ANTICHEAT.md`, `ANTICHEAT-QA.md` (new), `Tests/AntiCheatEngineTest.cpp`, `Neuz/AntiCheatQA.cpp` (new, built only by the QA project) | No, anti-cheat files only | `49d2f806…`, `25524299…`, `4624fd04…`, `4162fbee…`, new, `7eb89741…` |
| `anticheat-usercpp-hook.patch` | `Source/Program/WorldServer/User.cpp` | **Yes** | `3ce447ba9cf602b2…` (includes the Monster Collection GM natural-kill test changes) |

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
```

Then run both without `--check`, and build WorldServer Release|Win32. Keep `Mode=1` in `Server\Resource\AntiCheat.ini`.

To undo, run `git apply -R` with both patches, then rebuild.
