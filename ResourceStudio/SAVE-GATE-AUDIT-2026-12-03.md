# B233 ordinary-save FVS2 gate audit — 2026-12-03

Read-only source and copied-file inspection. No game process, SQL statement, database object, DSN or save journal was changed. The B233 candidate has a 9/9 isolated build; this audit does **not** establish that its save path works in gameplay.

## Exact activation state

- `B233CombinedFashion/Source/Program/DatabaseServer/DatabaseServer.vcxproj:724` and `WorldServer/WorldServer.vcxproj:586` compile `__FV5_SAVE_PAIR179` in the Release Win32 candidate. That compiles the paired protocol; it does not enable publication.
- `_Database/SavePair179Fvs2File.h:12` sets `SavePair179File::ACTIVATION_READY=FALSE`. `_Database/DbManager.cpp:3512-3515` refuses fenced ordinary-save publication and any durable-accept receipt while false. It does not silently fall back to FVS1.
- `_Database/DbManager.cpp:3644-3653` scans FVS2 at startup and halts on corrupt FVS2, a mixed FVS1/FVS2 queue, or an FVS2 pending file while the gate is false. The copied QA `Server/Resource/PendingSaves` and `PendingSavesV2` directories had zero files at this inspection; that is a point-in-time observation, not an activation test.
- `WorldServer/DPDatabaseClient.cpp:177-275` builds version-5 save envelopes with revision, session and 16-byte save ID, sends an immutable pending packet, and waits for an accepted receipt. `WorldServer/User.cpp:2616-2649` checks owner/session/revision/UUID; a rejected receipt schedules a retry and does not advance the revision or finish logout.
- `WorldServer/DPDatabaseClient.cpp:305-306` separately keeps stale-session discard and Exp Box claim-object application disabled. An ordinary-save test must not be reported as enabling those features.

The copied DatabaseServer executable hash differs from B233's built executable. A source flag cannot be inferred for the copied binary merely from B233's project file. B233 has not been installed into the copied runtime.

## Transaction and journal contract

`_Database/SavePair179Fvs2File.h:39-106` encodes an ordinary job, writes a flushed `.tmp` and atomically renames it into `PendingSavesV2`, rejects an old FVS1 pending file, and returns an existing file only for the same UUID and exact bytes. Lines 118-145 recover and validate ordered FVS2 files; a partial `.tmp`, corruption or wrong server fails closed. The writer accepts ordinary jobs only; `_Database/SavePair179Fvs2.h:10-23` rejects tagged Exp Box jobs.

`_Database/DbManager.cpp:3445-3506` begins one SQL transaction, calls `SAVE_ID_BEGIN_V2` before character/bank/messenger statements, checks the guard and final advance outcome, then commits. The save worker at lines 3540-3607 retries SQL failures, records commit/duplicate/stale, retires the journal and only then sends a commit result. `DatabaseServer/DPDatabaseSrvr.cpp:520-551` sends the early durable receipt only after the file is published. A later SQL commit is distinct from that receipt. `WorldServer/DPDatabaseClient.cpp:322-358` accepts commit results only for the exact session/revision/save ID; stale reconciliation is not fully activated.

Historical evidence in `SaveSql182/README.md:3-13` covered SQL identity and post-commit/pre-ACK **connection** tests on a clone, not a killed DatabaseServer and complete World rejoin. `B191/CAPTURE_REPLAY_TEST.md:11-29` covered a captured complete SQL payload on the separate `FV5ISO187_CHR` test DB with backup/restore, but still not an actual FVS2 worker kill/restart or live pending World session. The copied character DSN currently points to `FV5ISO187_CHR` according to the parallel B233 preflight, while an older profile expected a 175 clone. That target must be resolved before runtime save testing.

## Next isolated test sequence

1. **Freeze the disposable profile.** Identify the exact copied character database and QA characters, record DSN-to-database mapping and object hashes, confirm all copied processes are stopped and no save files are pending, and take a verified independent backup. Keep the normal runtime and `FlyffOriginalV5` profile separate.
2. **Prepare a test-only paired build.** Build WorldServer and DatabaseServer from one source tree with the same packet/schema contract. Enable FVS2 only in a distinct test-only candidate and only after a negative test proves the shipping gate remains false. Ensure old FVS1 pending files are drained or explicitly migrated; never mix queues.
3. **Prove one complete ordinary save.** Capture an immutable save from a copied QA character, verify journal bytes/UUID and full character, inventory, bank, Messenger and EXP advance statements; confirm durable receipt, SQL applied outcome, journal retirement, commit ACK, logout and rejoin. Compare saved rows and player-visible state, not only revision.
4. **Exercise failure boundaries on a disposable copy.** Interrupt before SQL commit (rollback/replay), after commit before ACK (exact duplicate/no second mutation), during temporary-file publication, and during journal retirement. Actually restart copied DatabaseServer with World holding a pending save, then verify status query/reconciliation and same-character rejoin. Confirm no pending file loss or duplicate item/currency/EXP grants.
5. **Stress identity and ownership.** Test two clients, 64-entry pending-map bounds, same UUID/different payload, new UUID/same revision, stale session and wrong owner, SQL outage/recovery latency, and graceful shutdown waiting for commit. Preserve test logs and exact hashes. Tagged Exp Box/PK kinds require their own paired mappings and tests before their gates can open.

Until those checks pass, leave `ACTIVATION_READY=FALSE`; a B233 resource/UI gameplay pass cannot close the ordinary-save release gate.
