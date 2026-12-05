# WorldServer anti-cheat

Server-side checks on what clients send to the WorldServer. The server never trusts a client-reported position, attack or packet rate it can verify itself.

## What it catches

| Check | How | Where |
| --- | --- | --- |
| **SpeedHack** | Each client position is compared with the last accepted one. Allowed distance is the character's server-computed speed (`GetSpeed(m_fSpeed) × 60`) × tolerance. The allowance banks up for a couple of seconds, so lag bursts pass. | 7 position handlers |
| **Teleport** | A client position far from where the server has the character (`TeleportDistance`). Server-side moves (GM teleport, summon, revival, map change) reset the baseline from the server position, so they never trigger it. | 7 position handlers |
| **PacketFlood** | Packets per player per window, total and movement-only. | `UserMessageHandler` |
| **AttackSpeed** | Melee, magic and range attack requests per window. | `UserMessageHandler` |
| **AttackRange** | Attacker–target distance, plus the target's body radius so big bosses aren't flagged. | `OnMeleeAttack`, `OnMeleeAttack2`, `OnMagicAttack`, `OnRangeAttack` |

The position handlers are `OnPlayerMoved`, `OnPlayerMoved2`, `OnPlayerBehavior`, `OnPlayerBehavior2`, `OnPlayerAngle`, `OnPlayerCorr` and `OnPlayerCorr2`. **`OnPlayerCorr`/`OnPlayerCorr2` previously applied the client position with `ActionForceSet` without any validation**, and `OnPlayerAngle` had none either. They now get the same finite/in-world check and the anti-cheat check.

Game masters (`AUTH_GAMEMASTER` and above) are exempt.

## Modes

Set `Mode` in `Server\Resource\AntiCheat.ini`:

| Mode | Effect |
| --- | --- |
| 0 Off | No checks. |
| 1 Watch | **Default.** Log only; nobody is blocked. |
| 2 Block | Cancel the illegal action: snap the player back to the server position (the same response as the existing `__BUGFIX_BOT0415` guard), ignore the attack, or drop the packet. |
| 3 Block + Kick | Also disconnect a player when their suspicion score reaches `KickScore`, using the existing `QueryDestroyPlayer` path. |

Each violation adds points to a per-player score (at most once a second per check, so a single lag spike can't snowball). Scores drain at `DecayPerSec`. The file is re-read within 10 seconds of a change, so no restart is needed.

**Roll out in Watch mode first.** Movement units and speeds were derived from the source (`FRAME_PER_SEC` = 60, `pProp->fSpeed` per frame) but haven't been measured live. Play normally, including flying, buffs and skills like Blink, then check the log for false flags before switching to Block.

## Files

| File | Purpose |
| --- | --- |
| `AntiCheatEngine.h` | Detection rules. Standard C++ only, so they're unit-tested without the game build. |
| `AntiCheat.h` / `.cpp` | WorldServer glue: GM exemption, speed lookup, snap-back, kick, ini loading and hot reload, JSON logging. |
| `DPSrvr.cpp` | One-line hooks in the handlers listed above, plus `AntiCheat_OnLeave` in `OnRemoveUser`. |
| `../Tests/AntiCheatEngineTest.cpp` | Engine tests. Build with `cl /EHsc /I..\WorldServer AntiCheatEngineTest.cpp`. |
| `RuntimeOverlay/current/Server/Resource/AntiCheat.ini` | Default settings (Watch mode). Copy to `Server\Resource`. |
| `ResourceStudio/anticheat.html`, `anticheat_center.py` | AntiCheat console at `/anticheat` in Resource Studio: flagged players, live feed, settings. |

Events go to `Server\Resource\AntiCheat.jsonl`, one JSON object per line:

```json
{"time":"2026-12-05T09:38:13","playerId":110871,"name":"ZoomZoom","check":"SpeedHack","score":42,"action":"blocked","packet":0,"detail":"moved 9.8 (rise 0.0) allowed 3.4 at 9.0 u/s"}
```

## Limits

- Server-side checks can't see client memory edits that the server never hears about, such as wallhacks or auto-loot macros that send legal packets at legal speeds.
- Skills that move the character (Blink is already server-authorized through `TryAuthorizedBlink`) go through server code, not the client position handlers, and aren't affected.
- The log file grows without limit. Rotate or delete it as needed; the console reads only the newest 5,000 lines.
