# WorldServer anti-cheat

Server-side checks on what clients send to the WorldServer. The server never trusts a client-reported position, attack or packet rate it can verify itself.

## What it catches

| Check | How | Where |
| --- | --- | --- |
| **SpeedHack** | Each client position is compared with the last accepted one. Allowed distance is the character's server-computed speed (`GetSpeed(m_fSpeed) × 60`) × tolerance. The allowance banks up for a couple of seconds, so lag bursts pass. | 7 position handlers |
| **Teleport** | A client position far from where the server has the character (`TeleportDistance`). | 7 position handlers |
| **PacketFlood** | Packets per player per window, total and movement-only. | `UserMessageHandler` |
| **AttackSpeed** | Melee, magic and range attack requests per window. | `UserMessageHandler` |
| **AttackRange** | Attacker–target distance, plus the target's body radius so big bosses aren't flagged. | `OnMeleeAttack`, `OnMeleeAttack2`, `OnMagicAttack`, `OnRangeAttack` |

The position handlers are `OnPlayerMoved`, `OnPlayerMoved2`, `OnPlayerBehavior`, `OnPlayerBehavior2`, `OnPlayerAngle`, `OnPlayerCorr` and `OnPlayerCorr2`. **`OnPlayerCorr`/`OnPlayerCorr2` previously applied the client position with `ActionForceSet` without any validation**, and `OnPlayerAngle` had none either. They now get the same finite/in-world check and the anti-cheat check.

Game masters (`AUTH_GAMEMASTER` and above) are exempt.

## Server-authorized movement

When the server itself moves a player (GM summon or teleport, Blink, revival, Blink Wing, the server's own position corrections), `CUserMng::AddSetPos` calls `AntiCheat_OnServerMove`. That position becomes the new baseline.

For `ServerMoveGraceMs` afterwards (default 2 s), client positions far from the new spot are treated as **stale**: they were sent before the client heard about the move. Stale positions are never scored or logged. In Watch mode they pass through unchanged; in Block modes they are discarded quietly, because the server has already sent the new position. The first position near the new spot ends the grace period early.

This opens no exemption a cheater can use:

- Only server code opens a grace period; no client packet can.
- During grace, a far-away claim is never applied in Block modes.
- The anti-cheat's own snap-back opens no grace period.

Map changes are recognized automatically from the world ID.

The hook is one line in `User.cpp` (`integration/anticheat-usercpp-hook.patch`).

Other movement rules:

- **Speed changes:** the interval since the last position is judged at the higher of the previous and current speed, so landing from flight or a speed buff running out mid-run is not flagged.
- **After a speed violation**, the next position is measured from the server's position, not from the old baseline. Previously, one missed relocation flagged every packet that followed; in Block mode it would have pinned the player in place.
- **Reconnecting** within `RememberScoreSec` (default 10 minutes) keeps the suspicion score, minus decay.

## Channels

Iblis, Bubble and Shade are separate WorldServer processes. They share `Server\Resource`, so they share one `AntiCheat.ini` and one `AntiCheat.jsonl`. Each process keeps its own player state.

Every log line carries `"channel"`, taken from `FV5_ORIGINAL_CHANNEL`. A suspicion score does not follow a player who switches channels.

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
{"time":"2026-12-05T09:38:13","channel":"Iblis","playerId":110871,"name":"ZoomZoom","check":"SpeedHack","score":42,"action":"blocked","packet":0,"detail":"moved 9.8 (rise 0.0) allowed 3.4 at 9.0 u/s"}
```

## Limits

- Server-side checks can't see client memory edits that the server never hears about, such as wallhacks or auto-loot macros that send legal packets at legal speeds.
- Skills that move the character go through server code (Blink: `TryAuthorizedBlink` → `Replace` → `AddSetPos`), so they reset the baseline instead of being judged.
- A server move that bypasses `AddSetPos` (if any exists) still scores **once** if it is shorter than `TeleportDistance`. Longer ones are recognized from the server position jump.
- Skill packets (`USESKILL`) are not range- or rate-checked yet; only plain melee, magic and ranged attacks are.
- `FlySpeedCapPerSec` (80) is a floor while flying, so flying faster than legitimate broom speed but under 80 u/s is not caught. Measure real broom speeds in Watch mode and lower it.
- The log file grows without limit. Rotate or delete it as needed; the console reads only the newest 5,000 lines.
