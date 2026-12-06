# Anti-cheat QA procedure

Three stages, in order. Do not set `Mode` to 2 or 3 in the installed development runtime until stages 1–3 have passed and the results are posted on PR #1.

| Stage | Where | Proves |
| --- | --- | --- |
| 1. Automated | Build machine | Detection rules, scoring, decay, modes, kick, server-move handling |
| 2. Watch calibration | Installed runtime, `Mode=1` | Legitimate play produces **no** events |
| 3. Controlled enforcement | Isolated QA runtime only | Block and Block + Kick do the right thing to a cheating test client and nothing to an honest one |

Use two test characters: **Player A** (normal account) and **GM B** (`AUTH_GAMEMASTER`). Before each stage, note the line count of `AntiCheat.jsonl`; evidence is the lines added after it.

## Stage 1: Automated

- `cl /EHsc /W4 /I..\WorldServer ..\Tests\AntiCheatEngineTest.cpp && AntiCheatEngineTest.exe` → expect `62 passed, 0 failed`.
- `cl /EHsc /W4 /I..\WorldServer /I..\_Common ..\Tests\AntiCheatHeartbeatTest.cpp && AntiCheatHeartbeatTest.exe` → `33 passed, 0 failed`.
- `cl /EHsc /W4 /D_MBCS /I..\Neuz /I..\_Common ..\Tests\AntiCheatClientTest.cpp ..\Neuz\AntiCheatClient.cpp && AntiCheatClientTest.exe` → `34 passed, 0 failed`.
- `python -m pytest ResourceStudio\test_anticheat_center.py` → 6 passed.
- WorldServer, Neuz and the QA client build Release|Win32 with `integration/anticheat-usercpp-hook.patch` and `integration/anticheat-phase2-hooks.patch` applied.

These cover:

- speed, teleport, flood, attack speed and attack range detection
- score accumulation, the once-per-second scoring cap, decay, and kick-once
- Watch mode never blocking
- tick wraparound and NaN positions
- summon below and above `TeleportDistance`, stale in-flight positions and attacks, map change, and attempts to abuse the grace period
- landing from flight, buff expiry, and reconnecting

## Stage 2: Watch calibration (installed runtime, `Mode=1`)

Player A does each action below on **every** channel unless the row says otherwise. Pass = **zero** new events for Player A across the whole table. Write down any event with its row number.

| # | Action | Expect |
| --- | --- | --- |
| 1 | Walk and run continuously for 2 minutes, including slopes and stairs | no event |
| 2 | Jump repeatedly; jump or fall off a high ledge | no event |
| 3 | Fly on a broom: take off, fly at full speed for 2 minutes, dive, land at speed | no event |
| 4 | Speed buff on, run, let it expire while running; equip and unequip speed gear | no event |
| 5 | GM B summons Player A from about 20, 45 and 200 units away (Player A idle, then while running) | no event |
| 6 | GM B teleports Player A on the same map, and to another map | no event |
| 7 | Player A uses Blink 10× in a row, and a Blink Wing or town scroll | no event |
| 8 | Die; revive in place; die and respawn in town | no event |
| 9 | Map change through a portal or NPC teleporter | no event |
| 10 | Switch channel Iblis → Bubble → Shade | no event |
| 11 | Log out and back in quickly; kill the client and reconnect | no event |
| 12 | Melee a monster at maximum reach; melee a large boss | no event |
| 13 | Bow and wand attacks at maximum range | no event |
| 14 | Fastest attack speed (buffs + fast weapon) for 1 minute | no event |
| 15 | Attack a monster, then have GM B summon Player A mid-attack | no event |
| 16 | Optional: add 300 ms latency and 2-second freezes with a network-lag tool, then walk and fight | note any events (calibrates `BurstSeconds`) |
| 17 | GM B runs, flies and teleports freely | no event (GM exempt) |

If a row produces events, post the log lines and the row number; the setting to adjust is usually obvious from `detail`. Repeat the row after changing `AntiCheat.ini`; it reloads within 10 seconds.

## Stage 2b: Heartbeat calibration (`Mode=1`, `Heartbeat=1`)

Only after the server and the client in use both have the phase 2 build. Set `Heartbeat=1`; no restart is needed.

| # | Action | Pass |
| --- | --- | --- |
| H1 | Log in on each channel and play 5 minutes | One `ClientInfo` line per login; no Heartbeat or Integrity events |
| H2 | Map change, teleport, channel switch, character reselect | No `no answer` events |
| H3 | Alt-tab away for 2 minutes, minimize, come back | No events |
| H4 | Put the PC under load (a build or video encode) while playing | No `client clock runs fast` |
| H5 | Copy the `exe=` and `data=` values from H1 into `AllowedExeHashes`/`AllowedDataHashes`; log in again | No `unknown client exe` / `modified data files` |
| H6 | Edit one value in a copy of `propItem.txt` in the **isolated QA client folder**, log in with it | One `modified data files` event |
| H7 | Run the QA client from Visual Studio with the debugger attached | One `debugger attached` event |
| H8 | Log in with an older client build | Only if H5 lists are set: one `unknown client exe`. If the client predates phase 2 it disconnects instead: that is why `Heartbeat=0` is the default |

Overlays (Discord, Steam, GPU tools, recording software) may show up as `foreign modules`. Note their names. Raise `MaxForeignModules` or ignore those findings until a name allow-list is added.

## Stage 3: Controlled enforcement (isolated QA runtime only)

Run a **separate copy** of the server folder with its own `Server\Resource\AntiCheat.ini` and log. Either stop the installed runtime first, or give the copy its own ports. Use existing test characters; no database changes are needed. Install the cheat tool only on the QA test client.

**Speed hack** (a speed tool such as Cheat Engine's speedhack, on the test client only):

| # | Mode | Action | Expect |
| --- | --- | --- | --- |
| 1 | 1 Watch | Player A at 2× speed for 20 s | `SpeedHack` events, `"action":"logged"`, score rising; the player is not stopped |
| 2 | 1 Watch | Stop; stand still for 60 s | the console score falls by about 1 point per second |
| 3 | 2 Block | 2× speed for 20 s | `"blocked"`; the player rubber-bands and can't get ahead of normal speed |
| 4 | 2 Block | Speed tool off, walk for 60 s | no new events, no rubber-banding |
| 5 | 3 Block + Kick | 5× speed | `"kicked"` once at score ≥ 100; the player is disconnected |
| 6 | 3 Block + Kick | Reconnect within 10 minutes and repeat briefly | the score continues from where it was (minus decay), so the kick comes sooner |
| 7 | 3 Block + Kick | GM B at 5× speed | no events (GM exempt) |
| 8 | 2 Block | Rows 5–9 of stage 2 with the speed tool **off** | no events, no rubber-banding |

**Channel independence:** do rows 1 and 3 on each channel. Every event must carry the right `"channel"`, and a score built up on one channel must not appear on another.

**Teleport, packet flood, attack speed and attack range** need the QA client, because an unmodified client never sends those requests.

### The QA client

The QA client is a separate executable, `Neuz_ACQA.exe`, built by a separate project. The normal `Neuz.vcxproj` and `Neuz.exe` are not changed, and no shared client source file is touched.

1. **Generate the project:** `powershell -ExecutionPolicy Bypass -File Source\Program\WorldServer\integration\Make-AntiCheatQAProject.ps1 -Neuz Source\Program\Neuz`. It writes `Neuz.AntiCheatQA.vcxproj` from the current `Neuz.vcxproj`, adding only `AntiCheatQA.cpp` and `__ANTICHEAT_QA`. Re-run it whenever `Neuz.vcxproj` changes.
2. **Build:** `Neuz.AntiCheatQA.vcxproj` Release|Win32. Output: `Build\AntiCheatQA\Client\Neuz_ACQA.exe`. It never writes to `Run\Client`.
3. **Set up an isolated QA client folder:** a copy of the client, with `Neuz_ACQA.exe` and `integration\AntiCheatQA.ini` (`Enabled=1`) placed in it.
4. **Start it** with `Neuz_ACQA.exe sunkist` against the **isolated QA server only**.

The tools refuse to run unless the ini says `Enabled=1` **and** the client's server address is loopback (127.x or localhost). Every action goes to `AntiCheatQA.log` and appears in chat.

**Never copy `Neuz_ACQA.exe` or `AntiCheatQA.ini` into the release client.**

| # | Mode | Keys (Player A) | Expect |
| --- | --- | --- | --- |
| 9 | 1 Watch | Ctrl+Alt+F5 (teleport claim 200 units away) | `Teleport` event, `"logged"` |
| 10 | 2 Block | Ctrl+Alt+F5 | `"blocked"`; the player stays where the server has them |
| 11 | 1 Watch | Ctrl+Alt+F6 (25 u/s for 3 s, no external tool) | `SpeedHack` events |
| 12 | 1 Watch | Ctrl+Alt+F7 (400 packets at once) | one `PacketFlood` event per window |
| 13 | 1 Watch | Select a monster in reach, Ctrl+Alt+F8 (40 attacks at once) | `AttackSpeed` event |
| 14 | 1 Watch | Select a monster 20+ units away, Ctrl+Alt+F9 | `AttackRange` event |
| 15 | 3 Block + Kick | F5 repeatedly | kicked once at score ≥ 100 |
| 16 | any | GM B presses F5–F9 | no events (GM exempt) |
| 17 | any | Rename or delete `AntiCheatQA.ini`, press F5 | nothing is sent; the log says nothing new |

## After all stages pass

1. Switch the installed runtime to `Mode=2` (Block) for a week, watching the log daily.
2. Then switch to `Mode=3` only if the log has stayed clean for legitimate players.
3. Rollback at any point: set `Mode=1` or `0`; it takes effect within 10 seconds, with no restart.
