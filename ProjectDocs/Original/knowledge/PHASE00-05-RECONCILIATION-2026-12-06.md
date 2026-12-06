# Phase 00-05 reconciliation - 2026-12-06

## Status
Direct main-project source and authoring updates are not yet compiled as one matched game set.
Original V5 gameplay and current currency cap remain unchanged, except for separately approved feature work.

## Evidence
- Phase 00: all 49 preserved knowledge/source-audit artifacts verified against their recorded hashes.
- Phase 01: prior executable manifest is historical; current source changes need one coordinated build.
- Phase 02: added server-side inventory slot and reservation checks, exact request framing and checked trade arithmetic. Extracted native container methods and the actual trade policy passed 49,794 focused checks each on x86 and x64. Run Tests/InventorySecurityV1.py. The focused fixture uses a mocked remove operation; it does not exercise a complete client/server trade.
- Phase 03: read-only schema and save-queue review passed the recorded checks. Durable cross-player transactions and end-to-end interrupted-save/reconnect recovery remain open.
- Phase 04: refreshed the Resource Studio catalog (27,718 native paths, 4,994 references); all 11 grouped domains generated 63 exact file occurrences; 505 lossless text records round-tripped. 27,693 exportable records checked, 393 regenerated, 7 excluded generic copies and 14 obsolete lossless copies removed. Existing drafts and native resources were untouched. 144 unresolved asset-reference tokens require classification; this is not a confirmed count of broken game assets.
- Phase 05: all 84 native resource release checks passed. Full build and live acceptance remain pending.

## Follow-up: bank and shop security
- Active account-bank transfer requests now validate frame, mode, distinct slots, open session and item ownership/reservations. Destination insertion must succeed before source debit and notification.
- Checked currency arithmetic preserves the legacy partial-transfer rule and existing Penya limit. NPC shops reject invalid/dead or cross-world sessions and reserved inventory.
- The reusable extraction fixture now validates 16,828,246 checks on each architecture, including all 256^3 byte header combinations, actual shared ownership predicates and currency boundary cases. This is focused native testing, not connected acceptance.
- Native resource gate: 84/84. No database, resource or installed executable changes. Exact legacy NPC interaction radius, durable trade and save recovery remain open.

## Follow-up: database text and query security
- Active account tracking uses a fixed SQL operation with a bound account parameter. Text-bearing guild notice/vote, tag and bounty requests validate the complete archive frame, identifiers, capacity and embedded NULs before database execution.
- The shared synchronous ODBC input binding routine validates lengths, resets parameters before binding and cleans up after success or failure while retaining a successful result cursor. The existing V5 transaction/result machinery remains intact. Tag result extraction and numeric column-index checks are bounded.
- Verified live procedure metadata read-only; existing SQL widths accommodate the native V5 limits. No schema changes.
- Tests/DatabaseTextSecurityV1.py --local-sql passed 72,822 checks each on x86 and x64. The fixture compiles actual extracted CQuery and CAr methods and uses read-only constant SELECTs through the installed local ODBC driver, including injected bind/reset failures, intentional invalid read-only SQL, handle reuse, and rollback. No game procedures or player records were accessed.
- Native JSON/resource gate: 84/84. Full game build, integrated guild/tag/bounty/account acceptance, remaining interpolated SQL and durable cross-player transactions remain open.

## Follow-up: native trade preflight
- Final trade confirmation validates both physical inventory mappings, owned offer pointers, positive bounded quantities, duplicate/orphan reservations and the native conservative free-slot requirement before any currency or item mutation.
- The existing confirmation sequence, transfer order, client wire and currency cap remain unchanged. Native trade packet handlers use the existing project and per-player access locks in stable participant order. Cancellation avoids dereferencing foreign offer pointers.
- All 3,969 current item definitions have positive pack limits within the native signed-short representation (maximum 9,999). The expanded actual-source inventory fixture passed 16,830,127 checks per architecture, x86 and x64.
- This is preflight hardening, not an atomic durable two-owner trade transaction. Full linked build, concurrent/connected trade QA, arbitrary failure rollback and cold DatabaseServer restart recovery remain open. No database, native resource or installed executable modifications. Native resource gate 84/84.

## Follow-up: prepared save recovery
- Confirmed a gap in the process-local delivery book: an authenticated prepared immutable job could remain in memory after the originating World connection disconnected before queue admission.
- The existing database spool thread now retries the exact prepared job through the existing FVS2 durable publication and queue path. Failed admission retains job ownership. Shutdown closes admission before network teardown and drains prepared work before the worker stop marker. Ordinary save notifications are suppressed for disconnected/reused or closing endpoints.
- Tests/SaveDeliveryRecoveryV1.py passed 634 checks per architecture (x86 and x64), with actual FVS2 files and Windows semaphore in isolated temporary directories, simulated SQL completion, and 64 prepared saves draining through two slots. Prior save-delivery regression passed 212 checks per architecture. Native resource gate 84/84.
- This does not make pre-journal RAM state survive a hard process/power failure. Cold DatabaseServer restart rebinding, durable terminal reconciliation, atomic two-character settlement and connected restart/shutdown acceptance remain open. No schema, production player data, native resource or installed binary modifications.

## Follow-up: FVS2 terminal reconciliation
- The initial exact save-ID/owner/revision/payload-hash guard is the only successful duplicate authority for fenced FVS2 saves. A new identity followed by a duplicate EXP, PK or final-stage result is classified as a conflict and rolled back, not acknowledged as a committed snapshot.
- Stale fenced jobs encountered before the startup replay barrier retain their original pending journal and stop initialization under the existing fail-closed startup policy. No later recovered snapshot or ready marker runs. Live stale FVS2 jobs retain their exact bytes as .fvs2.rejected evidence; automatic replay excludes them. The terminal audit names the retained file. No automatic conflict overwrite or session rebinding.
- Terminal rename is serialized with the existing journal publication lock. Rejected file retention verifies the canonical path, save identity and exact bytes; existing rejection files are not overwritten. Optional experience logs are suppressed for stale outcomes.
- Tests/SaveTerminalReconciliationV1.py passed 121 checks per architecture on actual extracted ExecutePlayerSave and FVS2 helpers, with simulated SQL results and disposable journal files. Prior SaveDeliveryRecoveryV1.py passed 634 checks per architecture; ExpBoxFvs2Journal.cpp passed on both. Live procedure presence checked read-only. Native resource gate 84/84; production pending directories empty.
- No live server restart or integrated build was performed. Full durable SQL receipt/restart acceptance, authoritative reconciliation of held/rejected snapshots, cold session rebinding, and two-character atomic settlement remain open. Do not delete a pending/rejected journal simply to bypass recovery.

## Follow-up: Phase 03 atomic SQL and cold journal recovery foundation
- Refactored the existing save implementation into a caller-transaction-owned body, with a guard against execution outside a usable transaction. Ordinary saves keep the existing transaction wrapper and snapshot lock.
- Candidate paired save execution uses stable owner order, complete FVS2 payload hashing and an exact pair receipt in the same SQL transaction as both individual save identities and snapshots. Mixed fresh/duplicate outcomes, stale revisions and failed projections roll back the whole pair.
- Candidate paired journal uses exact existing FVS2 record bytes, SHA256, one write-through file and strict canonical recovery. It accepts one pair in an otherwise empty queue until the full common FIFO integration; single-owner publication/startup refuses a pending paired file. No live paired route is enabled.
- Exact read-only receipt classification separates replay candidate, current commit, historical commit and conflict. Existing live ordinary EXP/death/claim duplicate results cannot acknowledge an old receipt as the current revision; offline replay retains exact historical duplicate recognition.
- Tests/AtomicTradeSqlV1.py passed 41 paired and 25 single-save actual SQL checks per architecture, with real ODBC and disposable synthetic databases. Fixture process exit interrupted transactions after first owner and before single commit; cold file replay, rollback, exact duplicate and lost-ack recovery passed. Both synthetic databases were dropped after tests. Existing native receipt/EXP migration bodies were used; synthetic CHARACTER_STR is intentionally a minimal projection, not full live U1.
- Prior terminal reconciliation (121 per arch), save-delivery (634 per arch), inventory (16,830,127 per arch), restored migration QA PK rollback/replay/pagination and native resource gate 84/84 passed. Production pair schema is absent and production pending directories empty.
- Phase 03 remains OPEN: authenticated cold-session binding/reconciliation, matched World/DB paired admission/transport, participant mutation fencing and snapshot projection, common FIFO/terminal publication, full native build and connected two-client/restart tests. Do not activate the candidate migration or pair file path as a standalone feature. Do not equate an isolated SQL pass with game-level atomic trade acceptance.

## Follow-up: authoritative fresh session recovery
- World-to-Database join ingress validates the existing bounded frame before issuing a single-use 60-second authorization ticket. The ticket binds account, owner, character slot, authentication key, World nonce and exact current route; disconnect and canceled joins remove it, and stale/reused endpoint responses cannot consume another session's ticket. AccountServer validates the complete round-trip frame before its existing account authorization/reference increment.
- The DatabaseServer consumes that exact ticket while holding the existing delivery lifecycle lock, verifies authoritative SQL account/slot ownership, and requires the existing durable readiness/idle/snapshot gates. The matched final character-keyed cache profile evicts the prior mover before entering the existing full inventory/bank/socket SQL load. Legacy unfenced World saves are rejected in the matched final FVS2 configuration.
- The existing SaveDeliveryRecoveryV1 fixture passed 120,673 checks per architecture on the actual registry and isolated FVS2 files, including disconnect, replay rejection, auth/account/slot/nonce/route mismatch, expiry and wraparound. Native resource gate 84/84. Read-only SQL aggregate checks verified four current alpha and four restored QA rows have valid padded keys/account slots and no duplicate character/server keys.
- Owner confirmed the character data is alpha test data. Controlled test-character changes and actual connected restart/trade validation are acceptable during integrated acceptance. This does not authorize discarding unrelated historical projects or bypassing transaction correctness.
- This is a fresh authenticated login recovery path, not transparent restoration of an old World process session. Full connected account/World/DB restart acceptance, service-loss coordination, live paired-trade transport/FIFO/publication and complete linked build remain open.

## Follow-up: shared paired FIFO and cold replay
- The existing single-writer DatabaseServer queue recognizes a durable paired save as one job, and a recovered pair is processed before the startup-ready marker. Existing ordinary and legacy pending records cannot be mixed with a paired file. The paired SQL schema must be present before paired startup recovery. A conflicting recovered pair retains its original journal.
- The delivery registry admits both participant identities together and completes them as one operation; ordinary save preparation/completion cannot split an admitted pair. A live admission requires a reserved idle queue, authenticated distinct owners/accounts and a durable single pair file. Live admission is compile-disabled until matched World transport and terminal/cache publication are connected.
- Focused SaveDeliveryRecoveryV1 passed 120,700 checks on each architecture; AtomicTradeSqlV1 passed 44 paired and 25 single-save actual SQL checks each; terminal reconciliation passed 121 each. Native resource gate 84/84.
- Actual Release Win32 MSBuild selected-file compilation of DbManager.cpp and the required native PCH passed with zero errors and ten warnings. No game executable was linked, installed or restarted.
- The attempted next live receiver source edit was blocked before execution. The live paired trade receiver, participant projection/mutation fencing, paired result consumer, full connected build and restart/trade acceptance remain unfinished. Do not enable live pair admission or deploy its candidate migration independently.

## Follow-up: disconnected ordinary-save rejoin and native compilation
- A terminally rejected ordinary save no longer necessarily holds a disconnected World session forever. A fresh account-authorized join with a different nonce may replace the old process-local entry only after the existing queue/readiness/snapshot gates, authoritative SQL account-slot and exact terminal revision/EXP checks, and native full character load. The rejected journal remains unchanged. Old session packets remain denied.
- Tagged, paired, prepared/admitted and unknown-authority stale records remain held; this does not restore old sessions or release an active World stale character. Live paired admission is unchanged and disabled.
- The expanded SaveDeliveryRecoveryV1 fixture passed 120,750 checks per architecture, covering the registry, isolated journal files and disconnected ordinary-save recovery; SQL completion in this fixture is simulated. Native resource gate 84/84.
- Release Win32 selected-file compilation passed 10/10 initial translation units in AccountServer, DatabaseServer, WorldServer and Neuz, and 5/5 affected units after the rejoin change. Native compiler errors: zero; existing warnings remain. These are selected source compilations, not a full linked executable build.
- The live paired receiver remains unapplied from the previously blocked edit. The full matched build, connected restart/login and atomic-trade acceptance gates remain open. No database schema/record, historical workspace or installed executable changes.

## Follow-up: coordinated native build and compiler blockers
- Eight normal Release Win32 project profiles passed the source and stopped-process audit. The initial voice dependency failure was caused by PowerShell merging native stderr warnings into terminating errors, not a failed CMake exit. Capturing native streams separately allowed the existing unmodified dependency script to succeed.
- A full coordinated incremental build exposed two malformed Neuz party invitation capacity identifiers in WndFriendCtrl.cpp and WndWorld.cpp. Restored both to the existing MAX_PTMEMBER_SIZE_SPECIAL constant, matching the current CoreServer admission guard; no capacity or other gameplay rule change.
- The coordinated retry succeeded: all eight game executables plus VoiceRelayServer and VoiceKeyTool built in the normal Original Run tree. Exit code zero. All ten output hashes and sizes and the voice configuration hashes verified against the new build manifest. Native resource gate 84/84; existing compiler warnings remain.
- Build source fingerprint: EEA8A46B50AE7366844556BCE68AEF509B4493D8FA636A44095A9DD7F2D2964F. The installed executable set remains historical and has not been overwritten. No character data, schema, prior workspace files or live services changed. This is a successful coordinated linked candidate build, not activation or connected Alpha acceptance.
- Phase 03 remains open: previously blocked live paired-trade receiver and matched World terminal path are not applied/enabled; connected trade, restart and rejoin testing remains outstanding. Full native V15 party capacity parity is a separate open item.

## Follow-up: installed native build and CoreJson alias startup repair
- Installed the coordinated Release Win32 executable set through the canonical backup-and-rollback installer; all ten installed hashes and previous backups verified. Initial startup reached shared infrastructure but WorldServer resource initialization failed on all three channels. The legacy generic WorldServer.ini error did not mean the INI was missing.
- Actual C++ CoreJson staging reproduced an English-name destination capacity failure. The 1-, 15- and 30-day Enhanced Party Skill Range scroll labels exceeded 31 bytes. Shortened duration labels to 1d, 15d and 30d, preserving item IDs, all numeric fields and commands. Updated three native tables, paired runtime bundles, source pins, authoring JSON and grouped item baselines/generated copies; grouped native parity verified. Improved the generic startup error to identify configuration or project-resource initialization failure.
- Tests/CoreJsonRuntimeStartupV1.py passed 16 actual native staging combinations: x86/x64, Client/Server, CP949/CP1252, with and without English aliases. All four tables staged with row counts 481, 3969, 157 and 2176. Native resource gate 84/84.
- Rebuilt and installed all ten matched executables; installer backup Server/Backups/inventory88-install-20261207-064832. Actual canonical server-only startup succeeded with fresh Core registrations and listening ports Bubble 32401, Shade 32501 and Iblis 32601. Shared latest WorldServer JSON startup receipt verified against the new manifest and actual channel PID. Both production pending-save directories empty.
- Connected Alpha startup passes; client login, ordinary trade and restart/rejoin acceptance have not been exercised. Live atomic pair admission remains disabled. Generic derived catalog refresh is outside this targeted repair. Existing historical snapshots and local credentials/configurations remain untouched.

## Remaining gates
1. Complete the outstanding approved V15/V5 party/guild and persistence dependencies.
2. Resolve the remaining Phase 02/03 security, durable trade and save/reconnect work.
3. Perform one coordinated matched build and safe activation.
4. Run all Tests 1-71 and record the actual outcomes.
5. Perform Phase 07 release hardening before broad Phase 08 refactoring (64-bit Penya is planned separately).

## Git hygiene
Publish only reviewed source, resource and authoring data, test fixtures, migration scripts and documentation. Never publish active local configurations, credentials, private keys, database backups, live session/state files or generated game builds. A candidate source commit is not an activated release.
