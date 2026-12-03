# FlyFF V5 — comprehensive technical review

**Reviewed:** November 25, 2026  
**Input:** `C:\Users\jenca\Downloads\FlyFF V5 Game Files.7z`  
**Baseline:** the untouched archive supplied by the user  
**Purpose:** identify code, gameplay, persistence, resource, and build problems before transferring the installation to another machine.

## Assessment

The package has concrete correctness and reliability defects. The most consequential findings concern character saving and shutdown, mismatched resource syntax, unsafe assumptions in trade and list processing, and gameplay requests that bypass the rules enforced by the ordinary client.

**I would not yet treat this package as a validated baseline for another machine.** The first fixes should protect saving and shutdown, prevent invalid state changes and crashes, and make resource loading fail visibly. Graphics enhancements and new features should follow those fixes.

This is a general technical review. Permission checks and malformed input are included because they affect gameplay correctness and stability. No Daybreak scan was launched, and the archive was not submitted to that plugin.

The findings below distinguish defects established by source inspection from operational risks and issues whose current runtime effect remains untested. No game-code fixes were applied. The original archive, extracted game files, database configuration, and running installation were not intentionally modified.

## What was examined and what was verified

The archive contains 26,746 files, totaling 1,987,764,393 uncompressed bytes. Extraction completed successfully and matched the inventory's file count and byte total. Its SHA-256 is:

`dc51fb8df33501d56ac44a07ebc9a7dc4d72342b3489361966d30a488fe29401`

The source inventory includes **1,142 `.cpp`, `.h`, and `.c` files under `Source/Program`, totaling 634,734 lines**. These figures include SDK material, generated/vendor headers, and duplicated network trees. They are inventory/search coverage, not a claim that every line received a manual audit.

Work completed:

- Catalogued the archive and source/project structure.
- Traced representative client-to-cache-to-world/core request routes and their state changes.
- Examined trading, teleportation, mode changes, shops, bank operations, taskbars, movement, combat request handling, and the downstream code for selected requests.
- Examined shared serialization, list parsing, string handling, and item-container deserialization.
- Examined character save construction, SQL execution/reconnect behavior, the save queue, shutdown flushing, guild creation, and the supplied character stored procedure.
- Examined resource loader contracts, pack-item syntax, item identifiers, monster drops plus event additions, and client/server root-resource consistency.
- Examined logging/error paths and compiler/configuration metadata.
- Attempted a clean Release rebuild of the main solution in a separate copy.

Validation boundaries:

- The source and resource checks ran locally. No SQL setup scripts or game services were launched for this review.
- The Release build **failed to complete successfully**. It ended after approximately ten minutes, reporting two deprecation warnings and zero compiler errors. No successful executable output was established. The available diagnostics do not establish why the build stopped, so this is an unresolved validation limit rather than a confirmed C++ compilation defect.
- No gameplay, load, disconnect/reconnect, shutdown, database-outage, rendering, or persistence fault-injection tests were performed on the running server.
- Findings about packaged source are not proof that every supplied executable has identical behavior. A reproducible build is still needed to establish source/binary correspondence.
- There is no basis to promise that all bugs have been found. This review supplies a broad assessment and a concrete defect backlog; complete assurance requires fixes and runtime acceptance tests.

All evidence locations below are **archive-relative paths**. Shortened code paths such as `WorldServer/...`, `_Common/...`, and `_Database/...` are beneath `Source/Program/`. Line numbers refer to this supplied baseline.

## Priority and evidence conventions

| Priority | Meaning |
|---|---|
| P1 | Address before wider testing: possible data inconsistency, major gameplay rule bypass, severe processing failure, or crash path |
| P2 | Address during stabilization: incorrect behavior, unsafe recovery/error handling, or a boundary defect with narrower conditions |
| P3 | Lower-priority defensive correction or maintenance issue |

**Source-confirmed** means the incorrect operation, missing check, or contract mismatch is visible in the inspected code. **Reliability risk** means the design permits a failure scenario, but that scenario was not reproduced against a running system. Neither label means a live exploit or gameplay reproduction was performed.

## Findings at a glance

| ID | Priority | Finding | Evidence type |
|---|---|---|---|
| R01 | P1 | Client-routed mode changes can enable privileged combat modes | Source-confirmed |
| R02 | P1 | Teleport requests lack server-side skill/permission validation | Source-confirmed |
| R03 | P1 | Trade confirmation casts arbitrary movers to player objects | Source-confirmed |
| R04 | P1 | Messenger loading trusts list counts and leaks rejected duplicate entries | Source-confirmed |
| R05 | P1 | Character saving spans multiple SQL updates without explicit atomicity | Reliability risk |
| R06 | P1 | Database shutdown flush increments the wrong loop variable | Source-confirmed |
| R07 | P1 | Save queue removes work before confirmed durable success | Reliability risk |
| R08 | P1 | Pack-item file syntax does not match the supplied loader | Source/data-confirmed |
| R09 | P2 | Event additions push seven monster drop lists beyond capacity | Resource check plus source |
| R10 | P2 | TXP is saved using FXP's value | Source-confirmed |
| R11 | P2 | Deserialization errors do not prevent state mutation | Source-confirmed |
| R12 | P2 | Legacy string reader still lacks destination-size checks | Source-confirmed |
| R13 | P1 | Guild creation reads an unchecked count into a fixed array | Source-confirmed; internal service boundary |
| R14 | P2 | SQL wrapper retries arbitrary statements after errors | Reliability risk |
| R15 | P2 | Failed database connection attempts can leak ODBC handles | Source-confirmed |
| R16 | P2 | Save-error logging can call `fclose` with a null pointer | Source-confirmed |
| R17 | P2 | Assertion logger uses unsafe formatting and flushes a closed stream | Source-confirmed |
| R18 | P2 | Important resource-loader return values are ignored | Source-confirmed |
| R19 | P2 | World replacement queue relies on a Debug-only capacity assertion | Source-confirmed boundary defect |
| R20 | P3 | Set-bonus lookup accepts zero and returns an invalid array position | Source-confirmed; normal callers currently guard zero |
| R21 | P2 | Item-container loading trusts serialized indices | Source-confirmed boundary defect |
| R22 | P2 | Client snapshot loop accepts negative entry counts | Source-confirmed boundary defect |

## Gameplay, trading, and player-state findings

### R01 — P1: client-routed mode changes can enable privileged combat modes

**Evidence:** `Source/Program/WorldServer/DPSrvr.cpp:106,6794`; `Source/Program/CacheServer/DPCacheSrvr.cpp` default forwarding path; `Source/Program/CacheServer/DPClient.cpp:392`; `Source/Program/_Common/authorization.h:18–29`; `Source/Program/WorldServer/AttackArbiter.cpp:251–254`.

`OnModifyMode` reads a mode mask and a set/clear flag from the request. It checks that the sending player exists, then directly modifies that player's `m_dwMode`. It does not require GM authority or restrict the mask to ordinary player settings.

Those same mode bits include one-hit-kill and invulnerability-related modes. `CAttackArbiter::CalcDamage` returns the defender's current HP when the attacker has the one-hit-kill bit. This is a concrete path from an ordinary player request to privileged gameplay behavior; a client UI restriction does not enforce the server rule.

**Fix direction:** separate ordinary player settings from administrative actions; validate an explicit allowed-bit mask; enforce authority at the receiving server; and ensure an ordinary save cannot preserve unauthorized administrative modes.

**Acceptance test:** normal players cannot alter privileged mode bits through any request route; authorized administrators retain intended controls; forbidden bits remain absent after save and relog.

### R02 — P1: teleport requests bypass skill and permission rules

**Evidence:** `WorldServer/DPSrvr.cpp:166,6442,6817`; `_Common/Mover.cpp:1564–1619`.

`OnTeleSkill` accepts a position and calls `Replace` for the player. The handler does not verify an active teleport skill, cooldown, resource cost, permitted distance, or a server-issued teleport authorization. `OnSummonPlayer` similarly accepts destination world/position fields without establishing the authority represented by the request.

`CMover::Replace` performs structural checks and queues a replacement, but it is not a permission check or skill validator. The ordinary client's decision to send a teleport request is being relied on too heavily.

**Fix direction:** derive or validate the destination against server-owned skill/portal/administrative state. Reject unexpected requests, non-finite coordinates, invalid destinations, and positions outside permitted bounds. Distinguish an administrative summon response from a client-selected teleport.

**Acceptance test:** walking players cannot request arbitrary relocation; valid teleport skills and portals obey costs, cooldowns, destination limits, and world restrictions; invalid coordinates leave state unchanged.

### R03 — P1: trade confirmation can treat an NPC as a player

**Evidence:** `WorldServer/DPSrvr.cpp:146–147,766–810`; `WorldServer/User.cpp:323–343`.

The confirmation handlers resolve a client-supplied object ID as a `CMover`, then cast it to `CUser` to call `AddComfirmTrade` or its cancel counterpart. They do not first require `IsPlayer()`. The initial trade handler does make a player/NPC distinction, but the separate confirmation paths cannot rely on the initial handler having run correctly.

The called functions access the player's snapshot lock, counter, and archive. Those are player-specific members. Using them on an NPC object is invalid object access and can crash or corrupt state.

The cancel path also lacks a meaningful validation of a matching pending trade request. Trade initiation additionally warrants a same-world, proximity, distinct-player, and reciprocal-state check.

**Fix direction:** resolve targets as validated player objects; reject self/NPC/wrong-world targets; tie confirm/cancel to a server-owned pending request; verify reciprocal state and proximity.

**Acceptance test:** confirm/cancel with NPC, stale, self, or unrelated player IDs is rejected without changing snapshots or trade state; the ordinary trade sequence still succeeds.

### Movement and combat: additional review observations

Movement handlers accept numerous client state fields, timestamps, and positions and may use `ActionForceSet` after a delay threshold. A commented-out positional check in a request handler is not enough to establish a bug by itself: downstream movement and action code also matters.

Likewise, melee/magic requests pass action parameters into shared action code, where further checks exist. I have not classified every client-provided combat parameter as an exploitable defect. Attack rate, distance, line of sight, damage calculation, equipment validity, and resource consumption remain important runtime acceptance cases.

Player-vendor cost multiplication uses 32-bit arithmetic. However, registration includes a property-based price cap, and the resource scan did not establish an eligible current stackable item exceeding the scanned arithmetic boundary. This remains a hardening/test item, **not a confirmed current money-duplication finding**.

## Parsing, networking, and client stability

### R04 — P1: messenger deserialization has uncapped loops and rejected-entry leaks

**Evidence:** `_Common/messenger.cpp:173–261`; `CacheServer/DPCacheSrvr.cpp` join handler.

The loading path reads a count and allocates a `FRIEND` for each entry. It neither caps the count to a game limit nor derives a safe maximum from remaining packet bytes. It repeats the pattern for a second list. A short packet causes archive reads to zero fields, but does not stop the loop.

Each insertion uses `map::insert` without inspecting whether insertion succeeded. Duplicate IDs leave the newly allocated object unowned. A large count combined with truncated records can therefore consume processing time and repeatedly leak allocations. The parser runs during cache-server join handling, before that handler finishes validating/forwarding the player's join data.

Some `FRIEND` fields are also not initialized on every construction/loading path. For example, a non-blocked entry's state is not explicitly initialized in the inspected load branch.

**Fix direction:** cap both counts; validate required bytes before allocating; stop on parse failure; construct initialized objects; delete rejected entries or use owned values/smart pointers; validate the entire join payload before mutating player state.

**Acceptance test:** negative, excessive, duplicate-ID, and truncated lists are rejected with bounded CPU/memory use and no partially updated player record.

### R11 — P2: parse errors are recorded but callers continue changing state

**Evidence:** `_Network/Misc/Src/ar.cpp:47–64,115–141`; `_Network/Misc/Include/ar.h:52`; `WorldServer/DPSrvr.cpp:3158–3203`.

The archive reader now checks remaining bytes, zeroes outputs on overrun, and records `m_bOverrun`. This is a useful improvement over unchecked reads. However, the source-wide search found `IsOverrun()` only in its two header declarations, with no calling code checking the flag.

Handlers can consequently continue with zero-filled or partially loaded values. In taskbar loading, fields are read directly into live taskbar state rather than a temporary validated object. A failure partway through can overwrite an existing slot with partial/zero data.

**Fix direction:** make failure sticky and observable through every parse operation; validate full request shape before mutation; parse into temporary values; reject malformed requests before applying changes. Checking after mutation is too late.

**Acceptance test:** truncating a valid request at every byte boundary produces no state change and does not leave locks held.

### R12 — P2: the one-argument string reader cannot protect destination buffers

**Evidence:** `_Network/Misc/Src/ar.cpp:92–112`; mirrored implementation under `_Network2`; remaining calls in account/core/database/client code.

The old `ReadString(destination)` overload validates that a length is nonnegative and fits the packet, but it has no destination capacity. A well-formed string can fit inside the packet and still exceed the caller's array. It then copies the string and writes a terminator using that length.

A separate bounded overload exists, and several exposed handlers already use it. The remaining old overloads should not be mistaken for corrected code. The search found 261 single-argument textual matches and 64 multiple-argument matches; these include declarations/comments and are **not vulnerability counts**.

**Fix direction:** replace the API with an array-size-aware or explicit-capacity API, update call sites, check return status, then remove the unsafe overload so future code cannot use it.

**Acceptance test:** exact-capacity, over-capacity, negative-length, and truncated strings are handled consistently. Include server-to-client and internal service messages, not only login requests.

### R13 — P1: guild creation trusts a count when reading into a fixed stack array

**Evidence:** `_Database/DbManager.cpp:3481` and following loading code; `_Network/Misc/Src/ar.cpp:47,134`.

`CreateGuild` allocates `GUILD_MEMBER_INFO info[MAX_PTMEMBER_SIZE]`, reads `nSize`, and calls `ar.Read(info, sizeof(GUILD_MEMBER_INFO) * nSize)` without validating the count.

The general archive check only knows packet capacity, not the destination array capacity. If the requested read is too large for the packet, the overrun helper zeroes the requested destination size. That can still overwrite beyond the fixed array. If sufficient bytes exist, an oversized copy is also unsafe. A packet-size cap elsewhere does not establish a valid member count.

This is an internal service-boundary defect; I have not demonstrated that a normal player's ordinary guild-creation UI can generate the invalid internal message.

**Fix direction:** validate `0 <= nSize <= MAX_PTMEMBER_SIZE` before multiplication or reading, verify remaining bytes, and reject duplicates/invalid members. Use an explicit bounded read interface for fixed arrays.

**Acceptance test:** count values at, below, and above the limit never write outside the destination or partly create a guild.

### R21 — P2: item-container loading trusts serialized item indices

**Evidence:** `_Common/Item.h:1008–1074`.

The loading branch reads `chSize`, then a serialized byte index `ch`, and calls `m_apItem[ch].Serialize(ar)` without checking `ch < m_dwItemMax`. A malformed snapshot or internal serialized record can select outside the actual container even though the byte value is valid in its own type.

The function also has a fixed `adwObjIndex[128]` temporary while copying `m_dwItemMax` entries. Current standard containers may fit, but the function does not enforce its own limit.

**Fix direction:** validate container capacity, entry count, each index, and duplicate indices before deserializing. Commit a temporary container only after complete success.

**Acceptance test:** invalid count/index combinations and corrupt inventory snapshots fail cleanly. Standard inventory, bank, and trade serialization round-trip correctly.

### R22 — P2: client snapshot count is signed and not validated

**Evidence:** `Neuz/DPClient.cpp:287` and the start of `OnSnapshot`.

The client reads a `short cb` and loops with `while(cb--)`, without rejecting negative counts or checking parse exhaustion. Negative values do not represent a legitimate count, but still enter the loop. Subsequent archive overruns do not terminate processing through the new error flag.

This makes the client unnecessarily fragile to corrupt server snapshots and can trigger many iterations on exhausted data. It is not evidence that every ordinary player can directly send snapshots to another client.

**Fix direction:** validate a nonnegative count against a protocol maximum and available bytes, use an explicitly bounded loop, stop on any archive error, and reject unknown snapshot types in a controlled way.

**Acceptance test:** negative/excessive counts, unknown types, and truncated payloads exit promptly without a rendering/state update from incomplete records.

## Character persistence and database reliability

### R05 — P1: a character save is not explicitly atomic

**Evidence:** `Database/2.CHARACTER_STR.sql:827–1004`; `_Database/DbManager.cpp:2057–2165`; `_Database/Query.cpp` connection/execution paths.

The supplied `CHARACTER_STR` U1 branch updates character state, inventory, bank, taskbars, skill influences, and extension tables in separate statements. It does not wrap these updates in an explicit transaction with rollback and error propagation. Additional bank saves and friend saves occur separately in C++.

A database error or interrupted save can therefore leave one part of a character newer than another part. For example, money/state may be saved while corresponding inventory or bank data remains old. This is a transaction-integrity risk, not a demonstrated duplication incident on this server.

**Fix direction:** define the required atomic save unit; use explicit transactions, checked row counts, error propagation, and a consistent version. Treat cross-character trade/bank consistency as a separate design requirement; making individual saves atomic does not automatically make a trade atomic across two players.

**Acceptance test:** inject a failure after each write stage. A failed save leaves either the previous complete state or the next complete state, with an explicit failure result and recoverable retry.

### R06 — P1: shutdown flush increments `i` instead of iterator `i2`

**Evidence:** `_Database/DbManager.cpp:3452`; `__S0105_ACCOUNT_CACHE` is commented out in the inspected database shared-header branch.

The non-account-cache shutdown branch contains:

```cpp
for (i2 = m_savePlayerset.begin(); i2 != m_savePlayerset.end(); ++i)
```

The iterator being tested never advances. If pending saves exist at shutdown, this loop repeatedly processes the same entry rather than moving to the next one. It can hang shutdown and repeatedly queue save work.

**Fix direction:** correct the iteration, then verify that queued writes complete successfully before process exit. Use a bounded drain with explicit completion/error accounting rather than merely posting save jobs.

**Acceptance test:** stop with zero, one, and many pending characters; every intended save is processed once, shutdown completes, and database state survives restart.

### R07 — P1: queue removal precedes confirmed successful saving

**Evidence:** `_Database/DbManager.cpp:3347,3436`; `UpdateThread` around 3264–3296; `SavePlayer` around 2099–2163.

The spool thread erases pending work before the update worker calls `SavePlayer`. `SavePlayer` returns `void` and returns early on several failure paths. There is no success/failure acknowledgment back to that queue in the inspected route, and no corresponding requeue for the failed save.

A later periodic update may happen to recover state while the server stays up, but that is not a durable retry guarantee. Failures during shutdown or before a subsequent save can lose the intended write.

**Fix direction:** retain a versioned pending save until commit acknowledgment; report failure to the owner queue; retry boundedly with backoff; prevent stale completions from clearing a newer dirty state; expose unsaved work to shutdown logic.

**Acceptance test:** disconnect SQL during a save, restore it, and verify that the exact newest character state is eventually persisted without requiring another gameplay action.

### R10 — P2: save construction uses FXP for both FXP and TXP

**Evidence:** `_Database/DbManager.cpp:2068`; `DBQryCharacter` parameter signature around line 440; `_Database/DbManagerFun.cpp:738`.

The save call passes:

```cpp
pMover->m_nFxp, pMover->m_nFxp
```

The corresponding parameters are `nFxp` and `nTxp`. Loading reads a separate `m_nTxp` database column. The second argument should therefore be reviewed as `pMover->m_nTxp`; currently the two independently named fields are not round-tripped correctly.

**Fix direction:** pass the correct TXP value and add a round-trip test with deliberately different values. Check similar long positional save calls for other swapped/repeated arguments.

**Acceptance test:** set distinct FXP and TXP values, save, reload, and confirm both values independently match.

### R14 — P2: the SQL wrapper replays arbitrary statements after an error

**Evidence:** `_Database/Query.cpp:155–190,208`.

On an unsuccessful `SQLExecDirect`, the wrapper disconnects, reconnects, and executes the same SQL again. This behavior is applied generically rather than limited to demonstrably safe reads or idempotent operations.

If the first operation committed but the connection failed before the application received confirmation, replaying an insert, grant, increment, or multi-step procedure may repeat its effect. Reconnection also cannot preserve a transaction on the old connection. This is a recovery-design risk; no duplicate write was induced during review.

**Fix direction:** classify errors, return ambiguous outcomes, and move retries to operations with explicit idempotency/version keys. Do not blindly repeat arbitrary mutations.

**Acceptance test:** simulate a lost response after commit and demonstrate one logical operation has one durable effect.

### R15 — P2: failed connections can leak handles during repeated retries

**Evidence:** `_Database/Query.cpp:78–127`; `Certifier/DBManager.cpp` worker connection-retry path.

`CQuery::Connect` allocates environment and connection handles, then returns false on connection failure without releasing them. Calling it again overwrites those members with new handles. The certifier's worker retries a failed initial connection on later jobs, which provides a concrete repeated-call scenario during a database outage.

The statement-allocation failure path also lacks complete cleanup of the successfully created connection/environment.

**Fix direction:** initialize temporary handles; check each allocation; release every partial allocation on failure; assign members only after successful setup, or call a reliable cleanup routine before retry.

**Acceptance test:** repeated failed connections do not increase retained ODBC handles/memory; the same worker recovers when SQL becomes available.

### Database issues requiring broader follow-up

SQL is frequently assembled as formatted text, and some error paths log whole query strings or credential-bearing account fields. Existing account/name validation blocks some bad inputs and should be preserved, but parameterized queries and deliberate log redaction would make the contract more dependable.

This review did not establish a general SQL-injection reproduction. A formatted query alone is not enough to assert that every interpolated value is attacker-controlled or unsanitized.

The default SQL setup grants wide `db_owner` privileges, uses development credentials, and can reset existing logins. Those are deployment concerns to resolve before sharing the installation, alongside ordinary data-backup and migration procedures.

## Resource loading, item packs, and drop behavior

### R08 — P1: all 34 active pack headers have a field the loader does not consume

**Evidence:** `Run/Server/Resource/propPackItem.inc`; `_Common/Project.cpp:4682–4713`; `_Common/Script.cpp:335–410`; `_Common/Scanner.cpp:1082`.

The resource file uses this structure:

```text
PackItem ITEM_ID 0
{
    CONTENT_ID ability quantity
}
```

The loader reads the pack ID, calls `GetToken()` with a comment expecting `{`, then calls `GetNumber()` expecting the first content item. It does not consume or validate the numeric header field. With the supplied file, the token assumed to be `{` is the number, and subsequent fields become misaligned.

The static resource check found **34 active packs, all 34 with that extra numeric header field**. The item-ID/property check found their referenced IDs in the inspected definition/property data, so the historical pack errors should not simply be labeled missing item files. The grammar mismatch provides a more specific explanation to verify with the native loader.

**Fix direction:** define the intended pack schema; determine the meaning of the numeric header field; update the loader to consume and validate it or migrate the data deliberately. Validate braces, EOF, item existence, quantities, and capacity. Do not simply discard fields without establishing their meaning.

**Acceptance test:** all supplied packs parse with the expected contents, ability options, quantities, and header semantics; malformed input fails cleanly; opening a pack grants precisely the expected items.

### R09 — P2: monster drops exceed 64 only after event additions

**Evidence:** `_Common/ProjectCmn.h:505`; `_Common/Project.cpp:175–178,2962–3007,4464–4505`; `propMoverEx.inc`; `propDropEvent.inc`.

The source capacity is 64 entries per drop generator. Counting only a monster's ordinary `DropItem` entries misses `DropGold` entries and the event entries appended afterward.

The independent parser found 130 active event-drop declarations and seven monster definitions whose ordinary plus applicable event entries exceed 64. Examples:

| Monster | Level | Base entries including gold | Applicable event entries | Combined | Excess |
|---|---:|---:|---:|---:|---:|
| `MI_NYANGNYANG4` | 21 | 28 | 40 | 68 | 4 |
| `MI_BANG4` | 23 | 29 | 40 | 69 | 5 |
| `MI_CARDPUPPET4` | 45 | 27 | 48 | 75 | 11 |
| `MI_PRANKSTER4` | 51 | 28 | 40 | 68 | 4 |
| `MI_WHEELEM4` | 53 | 28 | 40 | 68 | 4 |

The full computed list is appended to this report. This explains why reviewing base monster data alone would miss the failures recorded in `assert.log`.

With the inspected `chASSERT` helper, an attempted append beyond capacity logs and returns. The effect is rejected/truncated drop entries, not automatic proof of a memory overwrite. A different active assertion macro would need separate verification.

**Fix direction:** establish intended combined drop tables; either reduce/merge obsolete event additions or use a validated container with an explicit supported limit. Make capacity failure a startup validation error with the affected monster and source entry.

**Acceptance test:** startup has no capacity assertions; all intended ordinary and event drops remain reachable; probability/order behavior is preserved.

### R18 — P2: loader errors can be ignored while startup continues

**Evidence:** `_Common/Project.cpp:338` and the resource-loading tail around 635–669.

`OpenProject` invokes multiple loaders without checking their Boolean results, including pack items, event drops, gift boxes, and supplementary data. A loader can return false while the parent continues with a partly populated project.

This makes a successful server window/startup message a weak indicator of resource health. It also makes debugging misleading: the visible failure may occur later when gameplay uses missing or partially loaded data.

**Fix direction:** distinguish mandatory and optional resources; collect precise errors; load into temporary state; reject startup when mandatory validation fails. Optional failures should be explicitly reported with the feature disabled.

**Acceptance test:** remove or corrupt each mandatory resource in an isolated copy; startup must report the exact file/problem and avoid accepting players with partial state.

### R20 — P3: zero is accepted by a one-based set-bonus lookup

**Evidence:** `_Common/Project.cpp:4717–4722`; `_Common/Mover.cpp:8412,8439`; `_Common/MoverEquip.cpp:2114,2283,2387`.

`GetSetItemAvail` rejects values below zero and above ten, then returns `m_aSetItemAvail[nAbilityOption - 1]`. Zero therefore produces the array position before the first element.

The inspected ordinary equipment callers check `nAbilityOption > 0`, so this is a latent API-boundary defect rather than evidence of a reproduced ordinary-equipment crash.

**Fix direction:** reject zero at the function boundary and keep caller checks. Encode the valid one-based range explicitly.

**Acceptance test:** values below one and above the supported maximum return null; each valid level resolves the corresponding entry.

### Resource consistency and historical logs

Across 66 matching root resource files selected by text/data extensions, **65 were byte-identical** between client and server. Only `resdata.inc` differed, including inventory UI layout changes. That difference is an observation, not automatically a bug.

The static item-property scan resolved 2,991 numeric item IDs. It did not establish missing active property IDs for the parsed pack references. It is a lexical/data consistency check, not a replacement for the actual resource engine.

The historical vendor assertion (`nMinIdx >= 0`) remains a separate unresolved data/index issue. Identifying the exact NPC/shop range requires fresh startup diagnostics or an equivalent implementation of the vendor indexing rules. No specific shop is declared fixed or broken by this review alone.

World folders and manifests were inspected for structure, but this review did not load every landscape, verify every quest branch, walk every spawn, or render every model/animation. Asset presence and matching hashes do not demonstrate functional gameplay.

## Error handling, memory boundaries, and shutdown robustness

### R16 — P2: a failed error-log open can trigger another failure

**Evidence:** `_Database/DbManager.cpp:2099–2104,2133–2137,2157–2161`.

The code conditionally writes only when `fopen` succeeds, but calls `fclose(f)` outside that condition. When the file cannot be opened, `f` is null and the close is invalid. A database-save error combined with an unwritable log directory can therefore cause another runtime failure in the error-reporting path.

**Fix direction:** close only successfully opened files, preferably through an owned stream wrapper. Preserve the original database error even if logging fails.

**Acceptance test:** deny access to the log destination during a simulated save error; the worker reports failure and stays recoverable.

### R17 — P2: assertion logging contains two independent defects

**Evidence:** `_Network/Misc/Include/chassert.h:28–30`; mirrored file under `_Network2`.

The logger calls `fprintf(f, pchBuffer)`, treating a constructed message as a format string, rather than using a fixed format. It then closes `f` and calls `fflush(f)` after closure. The latter is invalid stream use.

These defects can make assertions unreliable precisely when they are needed to diagnose another problem. The format-string issue depends on message contents; this review does not assert a remote reproduction through an arbitrary external string.

**Fix direction:** write with `fputs` or a fixed `%s` format, bound message construction, flush before closing if needed, and use a single ownership path. Correct both network copies or remove the duplicate implementation.

**Acceptance test:** assertion messages containing percent signs are written literally; repeated assertions and log-open failures do not crash or leak resources.

### R19 — P2: replacement queue capacity is only asserted before writing

**Evidence:** `_Common/Mover.cpp:1601–1606`; `_Common/World.h:24,139`.

The replacement queue has 1,024 entries. When no existing entry matches the object, code uses `ASSERT(count < MAX_REPLACEOBJ)` and then increments/indexes the array. A Release build does not retain ordinary `ASSERT` enforcement.

If the queue is saturated, the subsequent write has no release-time capacity guard. This requires a load/state condition not reproduced during review; repeatedly moving the same player alone does not necessarily fill it because the code reuses an existing entry for that object.

**Fix direction:** perform a real capacity check and return/queue safely; expose backpressure; validate behavior under simultaneous replacement requests.

**Acceptance test:** filling the queue and submitting one additional distinct-object replacement never writes outside its allocation or silently loses a required move.

## Build, compatibility, and deployment assessment

### Main build attempt

The main solution was copied to `work/review-build/Source` and rebuilt using installed Visual Studio Build Tools 2022, Release, Win32. This avoided overwriting the supplied runtime executable set.

The build log ended with `Build FAILED`, two warnings, and zero errors after about ten minutes. The visible work reached AccountServer and CacheServer precompiled-header compilation. This is **not a passing build** and does not establish a source compiler error. No full Debug build, linker verification, or newly built server/client session was completed.

The deprecation warning for `GetVersionExA` is a maintenance item, not evidence that it caused this failure. Diagnose the stopped compiler/build process before changing code merely to silence warnings.

### Confirmed packaging/configuration observations

- Main solution projects target v143 and SDK `10.0.26100.0`; the solution's older Visual Studio label is stale metadata, not its actual toolset selection.
- All inspected executables are x86. The ODBC helper correctly requests a 32-bit driver/DSNs. A 64-bit ODBC installation alone is insufficient for these binaries.
- ResourceTool targets **v141** and sits outside the main solution. It has a separate dependency unless deliberately retargeted and validated.
- DatabaseServer's project lists the absent header `../_messenger/MessengerHdr.h`. This is stale/missing project metadata; no active compiler dependency failure was demonstrated from it.
- Main Debug and Release output directories point into the runtime tree. Ordinary builds can overwrite working binaries; keep baseline and build artifacts separate.
- `MsgVer.gen.h` references a generation script under `Tools/host`, but the supplied top-level archive contains Database, Run, and Source. The stamped header exists; automatic version regeneration is not established by this package.
- The client, server configs, and protocol stamp use `10112026` in inspected source/settings. Binary equivalence is not verified.
- Existing launcher/updater components carry much older PE timestamps than Neuz and the main servers. Their network endpoints and update behavior were not exercised.
- Runtime config lookup depends on working directories, especially `../script` and `ResourceFolder "."`. A valid file copied to the wrong launch context can appear missing.
- Some WorldServer settings are token-presence switches. `PK 0`, for example, should not be assumed to disable PK without checking its parser branch.
- The SQL setup script deletes and recreates named databases; the ODBC helper removes/recreates matching System DSNs. These are setup actions with existing-state consequences, not ordinary non-destructive migrations.

### Before copying to another machine

Create a reproducible package with a known compiler/SDK/MFC/ODBC environment, explicit launch directories, versioned SQL migrations, unique deployment credentials, and a baseline set of matching runtime resources. Do not copy the current installation and assume localhost settings, DSNs, relative paths, and old launcher behavior will transfer automatically.

## Areas reviewed without a confirmed standalone defect

The trade slot, bank slot, vendor tab, and taskbar index checks already include several prior corrections. They should be tested and retained, not removed in a wholesale rewrite.

Shop buying limits quantity by available money before multiplying the ordinary NPC cost. That is materially different from declaring every multiplication an immediate overflow issue. Player vending still merits wider arithmetic and concurrent-transaction tests, but this review did not reproduce a money-creation event.

Character authority resolution now prefers a recognized character authority and falls back carefully. The presence of this fix does not correct the separate direct gameplay-mode route in R01.

The source contains account/name validation and packet-size guards in several places. These reduce some failure paths but do not validate every nested list, string destination, or transaction. The supplied package is already modified from an older baseline even though the user has left this particular archive untouched.

I have not confirmed a standalone pathfinding, rendering, audio, quest-reward, class-balance, or spawn defect beyond the data/loading issues identified here. These systems remain subject to runtime tests; absence of a finding is not a pass result.

## Recommended fix order

### Stage 1 — protect state and make failures visible

1. Fix the shutdown iterator (R06), error logging (R16/R17), and save completion/retry ownership (R07).
2. Make character saves transactional and define cross-player transaction integrity (R05/R14).
3. Fix the FXP/TXP argument (R10) and test all long save-call argument mappings.
4. Make mandatory resource loading fail clearly (R18) and correct pack syntax/loader mismatch (R08).
5. Resolve combined drop capacities (R09), then obtain clean fresh startup logs and trace vendor range failures.

### Stage 2 — enforce gameplay and parsing contracts

6. Correct mode and teleport validation (R01/R02).
7. Correct trade object/state validation (R03).
8. Bound messenger/guild/container/snapshot counts and indices (R04/R13/R21/R22).
9. Make parsing transactional with sticky failure handling and remove unbounded string APIs (R11/R12).
10. Correct remaining capacity and lookup boundaries and connection cleanup (R15/R19/R20).

### Stage 3 — establish a deployable baseline

11. Complete clean Release and Debug builds and establish binary/source provenance.
12. Validate ResourceTool and any tools actually needed for the intended workflow.
13. Run the acceptance matrix below on isolated test data.
14. Package configuration, migrations, launch paths, dependencies, and recovery instructions together.

## Acceptance matrix — required tests, not claimed as completed

| Test group | Cases | Passing behavior |
|---|---|---|
| Build reproducibility | Clean Release/Debug; all main projects; required tools | Successful builds from documented inputs with known outputs |
| Fresh resource load | Every mandatory file; malformed pack; event drops; vendor ranges | No ignored mandatory failure or unexplained assertion |
| Login and character lifecycle | Create/select/delete; reconnect; wrong credentials; duplicate sessions | Consistent ownership and durable character state |
| Save round trip | Distinct FXP/TXP; inventory; bank; skills; quest progress; equipment | Exact intended state survives save and reload |
| Save interruption | Failure after each SQL stage; lost response; SQL restart | Atomic state or explicit recoverable failure; no repeated grants |
| Shutdown | Zero/one/many pending saves; SQL unavailable; log unwritable | Bounded shutdown with explicit unsaved state and no infinite loop |
| Trade | Cancel/confirm reorder; stale/self/NPC IDs; disconnect; both inventories full | No invalid object access, loss, duplication, or partial exchange |
| Shops and bank | Quantity/cost boundaries; concurrent actions; full containers | Conserved money/items and correct failure handling |
| Movement/teleport | Ordinary movement; portals; teleport skill; invalid coordinates | Server rules enforced; no arbitrary relocation |
| Combat and skills | Rate/range/line of sight; MP/FP; cooldown; equipment; death/revival | Server-derived valid results with no client-selected privileged state |
| Serialization | Truncation at each byte; invalid counts/indices; duplicate entries | Bounded processing and no partial mutation |
| Client snapshots | Invalid counts/types; damaged inventory; missing referenced objects | Prompt rejection/recovery without crashing or processing exhausted data |
| Quests and rewards | Accept/complete/abandon/relog; repeated completion request | Reward issued once; progression remains valid |
| World/content | Map boundaries; spawn/respawn; portals; models/effects/sound | Intended content loads and behaves correctly |
| Soak and load | Repeated joins/leaves; long uptime; many moves/trades/saves | Stable resource use and bounded queues |
| Second-machine rehearsal | Clean OS/user environment; DSNs; launch directories | Documented installation works without hidden local dependencies |

## Final decision

The package is worth repairing, but the current evidence does not support calling it a stable, transferable release. Several findings are direct logic mistakes, and the save/resource problems are relevant even for a private single-user installation.

The review is complete as a **broad source and resource assessment with a prioritized defect backlog**. Build verification and runtime acceptance remain incomplete. Correcting the listed defects and passing the matrix is the next step toward a dependable installation; it should not be represented as already accomplished.

## Appendix — computed resource and review evidence

The final validation pass appends the calculated affected drop entries, source inventory summary, and build outcome below. These are audit outputs, not gameplay test results.

### All seven computed drop-capacity conflicts

| Monster | Source line | Level | Base | Event additions | Combined | Excess |
|---|---:|---:|---:|---:|---:|---:|
| `MI_NYANGNYANG4` | 1875 | 21 | 28 | 40 | 68 | 4 |
| `MI_BANG4` | 2083 | 23 | 29 | 40 | 69 | 5 |
| `MI_CARDPUPPET4` | 4468 | 45 | 27 | 48 | 75 | 11 |
| `MI_PRANKSTER4` | 5144 | 51 | 28 | 40 | 68 | 4 |
| `MI_WHEELEM4` | 5374 | 53 | 28 | 40 | 68 | 4 |
| `MI_LEYENA4` | 5611 | 55 | 27 | 40 | 67 | 3 |
| `MI_STEAMWALKER4` | 5846 | 57 | 27 | 40 | 67 | 3 |

These counts strip line/block comments, read UTF-16 data when marked by a BOM, resolve simple item-definition aliases, count base item and gold entries, and add active event entries whose level range contains the monster level. They do not run the native loader or simulate drop probabilities.

### Repeatable check outcomes

| Check | Result |
|---|---|
| Source inventory | 1,142 C/C++ source/header files; 634,734 lines including vendor/generated material |
| Matching root resources | 65 byte-identical; one difference: resdata.inc |
| Pack headers | 34 active packs; 34 contain the additional numeric header field |
| Pack item/property references | No missing numeric property ID found in parsed pack references; 2991 resolved active numeric item IDs |
| Base drops alone | 0 parsed monster blocks above 64 before events |
| Combined drops | 7 blocks above 64 after applicable events |
| Archive failure-flag checks | Only the two IsOverrun method declarations were found; no caller checks found |
| Release build | Unsuccessful after about ten minutes; two warnings, zero reported compiler errors; cause unresolved |
| Gameplay/database mutation tests | Not run; no SQL setup scripts or game services launched |
| Game-code changes | None |

### Baseline preservation check

Compared CRC values against a fresh UTF-8 listing of the original archive for 1,427 files beneath Source and Database. Mismatches: 0. The CRC check supports that the reviewed source/database baseline was preserved; it is not cryptographic provenance or a malware check.
