# Investigation status

Outcome: CODEBASE INTELLIGENCE PARTIALLY COMPLETE

14 of 28 gates passed; 14 partially satisfied; 0 failed. Persistent documentation, full Release Win32 frontend matrix, graph, specialized indexes, retrieval tools, source integrity and final report saved. 1444 source files unchanged. See state/investigation.json, state/tasks.jsonl, state/coverage.json and state/blockers.jsonl. Remaining meaningful static behavioral investigation is unfinished; do not treat this report as a completed exhaustive semantic investigation.

Next: GAP-006 — expand feature/domain flow evidence and formula recovery, prioritizing the uncharacterized systems. External blockers B-001 through B-005 are recorded; do not violate scope to bypass them.

## Latest targeted work
Economy and administrative flows expanded. See docs/11_ECONOMY_ADMIN.md and GAP-006-A. Continue GAP-006.

## Progression and banking follow-up
GAP-006-B source and preprocessing pass saved. Continue GAP-006; parameter modifiers, job initialization, scripts and exact timing remain.

## Modifier and recovery follow-up
GAP-006-C saved. Continue GAP-006 with vital point mutation, effect ownership, client skill snapshots and combat formulas.

## Vital and skill state follow-up
GAP-006-D saved. Continue GAP-006 with effect application/removal, DB restoration and combat formulas.

## Effect application and persistence follow-up
GAP-006-E saved. Continue with database record validation, effect cleanup and combat calculations.

## Database parsing and combat follow-up
GAP-006-F saved. Continue weapon power, multipliers, DPC, resurrection and error ownership.

## Weapon and database ownership follow-up
GAP-006-G saved. Continue broader feature coverage, including session and character lifecycle, quest and guild states.

## Session and character lifecycle follow-up
GAP-006-H saved. Continue quest and guild lifecycle and broader coverage reconciliation.

## Quest and guild lifecycle follow-up
GAP-006-I saved. Continue party lifecycle, guild authority, and broader coverage reconciliation.

## Party progression and guild authority follow-up
GAP-006-J saved. Continue specialized SQL, resources and UI subsystem coverage and completion reconciliation.

## Database resource and UI follow-up
GAP-006-K saved; gate counts and limitations reconciled. Continue resource/parser and UI device contracts and include coverage.

## Parser and graphics follow-up
GAP-006-L saved; full include scan integration next.

## Full compiler include follow-up
GAP-006-M saved. Include trees now cover all planned Release Win32 entries. Continue remaining semantic and feature coverage.

## Audio and input follow-up
GAP-006-N saved. Continue taskbar/skill dispatch, mouse targeting, resources and remaining gameplay coverage.

## Taskbar and skill follow-up
GAP-006-O saved. Continue regional resource transitions, skill completion and item enhancements.

## Equipment and skill completion follow-up
GAP-006-P saved. Continue regional transitions, item use and set bonuses.

## Regional and consumable follow-up
GAP-006-Q saved. Continue broader features and gate assessment.

## Social, dialogue and cooldown follow-up
GAP-006-R saved. Continue vendor, NPC shop and other remaining feature coverage.

## Shop, vendor and mail follow-up
GAP-006-S saved. Next map remaining packet/applet families against documented features and contracts.

## Engineering phase: working-copy stabilization
See STABILIZATION.md and state/engineering-lifecycle.json. Source remains baseline; ../StabilizationSource contains user-authorized fixes. Three batches, 14 groups, 10 changed files, 30/30 affected compilation contexts, 57 working isolated cases. Not release-ready; original intelligence gates separate.

## Batch 004: database restoration

Five new repair groups FIX-015..019, five database source/header files changed. All 59 DatabaseServer/Query compilation contexts passed with six workers. 34 isolated working-copy parser and column-read regression cases passed; corrected harness to actual SHORTCUT_CHAT=8 and MAX_SHORTCUT_STRING=64 before final run. Original 1,444 files remain identical; 15 modified working-copy files match manifest. Current total 19 fix groups, 91 working-copy test cases, 18 baseline cases, 86 distinct checked contexts. The active request ownership conflict is addressed for detected nested validation failures; legacy bank/item parser safety, cached bank rollback, query errors, unpropagated returns, and isolated SQL integration remain open. No schema change or live database access. No release claim.

## Batches 005 and 006: inventory and bank persistence

FIX-020..023: staged active inventory and selected bank restoration; bounded job/equipment lists; character selection slot/job guards with existing S2 preview column contract; bounded shared active container writer. Two /EP macro probes passed. Batch 005 initial 58/59 compile pass exposed a constructor incompatibility; corrected to explicit container initialization, then 59/59 passed. Batch 006 59/59 passed. Ten parallel compiler workers. 26 isolated parser cases and 43 final parser/writer cases (26 repeated; 17 new); tested ordinary and cloak layouts, mapping consistency, malformed input and writer capacity; known fixture bytes preserved. Total 23 fix groups, 134 distinct working-copy test cases, 18 baseline cases, 86 distinct checked contexts. All 1444 original files unchanged; 15 working files differ and match manifests. No full runtime or SQL verification. Strict save/load validation may reject previously tolerated malformed or historical data; actual schema/row compatibility and durable retry behavior remain open. No automatic merge or deployment.

## Batches 007 and 008: progression and admission boundaries

FIX-024..031; 27 parser and 35 quest/messenger/query cases passed. Corrected prior FIX-018 pointer-size bound (completed quest storage allocated 300, BYTE count max255). Runtime mutation and wire restore bounded without changing layout. All 540 Release Win32 frontend contexts passed using 16 workers, including established diagnostic ResourceTool include fix. 17 working files match chained manifests; 1,444 original files unchanged. Total 31 fix groups, 196 distinct working test cases, 18 baseline cases; 21 groups have focused coverage and 10 compiler/static only. No full link or SQL integration. The user directed maximum practical parallelism and no stop for checkpoint approvals; stop before refactoring. Cached bank rollback, admission response cleanup, save/delete ordering, malformed whole-character save atomicity and multi-character economy remain open.

## Batch 009: economy and bank boundaries

FIX-032..036: checked arithmetic, NPC price bounds, bank session and transfer checks, vendor listing and purchase context, password diagnostic removal and vital arithmetic. Seven affected compiler contexts and 27 isolated regression cases passed. Total 36 groups, 223 working cases, 18 baseline cases; 24 groups with focused coverage, 12 compiler/static only. 17 changed working files; original 1,444 unchanged. Cross-actor transactions, integrated bank/vendor behavior, save/delete ordering and full build/runtime/SQL acceptance remain open.

## Batch 010: utility and progression table bounds

FIX-037..040: zero random divisor, bounded diagnostics, negative skill index, bounded progression table iteration. All 21 matched frontend contexts (including dxutil due to suffix matching) and 25 focused regression cases passed. Test harness initially missed tchar.h; corrected harness and reran successfully. Total 40 groups, 248 working cases, 18 baseline cases; 28 groups with focused coverage, 12 compiler/static only. 19 changed working files; original 1,444 unchanged. Real resources, full row grammar, static diagnostic concurrency, world queue lifetime, script interpreter failure propagation, persistence and full integrated acceptance remain open. No refactoring started.

## Batch 011: admission, authority and client stability

FIX-041..048: guild rank and membership checks, pre-registration login validation, modular logout deadlines, null-safe window teardown, matched array delete, missing applet guard, D3D back-buffer error checks, checked layout-file reads and archive bounds. 17 isolated cases passed. Full Release Win32 build/link 9/9 projects on batch010 and again batch011; all nine x86 PE outputs verified and hashed. Build clones retained outside the knowledge repository at ../StabilizationBuild010 and ../StabilizationBuild011, not deployed or run. Total 48 groups, 265 working cases, 18 baseline cases; 31 groups focused coverage, 17 build/static only. 26 modified working files; all original 1,444 files unchanged. Layout archive size cap 16 MiB per record; no full layout rollback. Remaining persistence, world queue, script, resource and integrated runtime/SQL acceptance unresolved. Refactoring not started; user requires stopping before refactoring.

## Batch 012: bounded raw and packaged file I/O

FIX-049..052: raw file lifetime and whole-read correctness, packaged entry bounds and decryption, checked seek and mapped extent, initialized raw DWORD read. 27 focused tests passed using real CRT files and mocked MFC file dependencies. Full isolated Release Win32 build/link passed 9/9 and all nine x86 PE outputs verified. Build clone retained at ../StabilizationBuild012, not deployed or launched. Total 52 groups, 292 working cases, 18 baseline cases; 35 groups focused coverage, 17 build/static only. 28 modified working files; original 1,444 unchanged. No package grammar conversion. Current ResourceTool writer uses a different header format than client reader; actual package fixtures and header validation remain open. No integrated gameplay/SQL acceptance. User reiterated stop before refactoring; refactoring not started.

## Batch 013: resource archive header boundaries

FIX-053..054: bounded header parser and staged index, scan path bounds, reparse-point guard, map and search lifetime repairs. 18 source-extracted cases passed, 9/9 full isolated builds linked and PE outputs hashed. Total 54 groups, 310 working test cases, 18 baseline cases; 36 groups focused coverage, 18 build/static only. 28 modified working files; original 1,444 unchanged. 64 MiB defensive header cap; synthetic fixtures preserve existing reader grammar and time_t width, not actual package compatibility. ResourceTool format mismatch remains open. No refactoring started.

## Batch 014: interpreter stack and compilation boundaries

FIX-055..058: local/call stack bounds, selected identifier and label guards, argument/parameter count and frame bounds, selected failure propagation through Run and dialog, dynamic compiled output and unterminated enum guard. 23 source-extracted tests and all 5 affected frontend contexts passed. Total 58 groups, 333 working cases, 18 baseline cases; 40 groups focused coverage, 18 build/static only. 30 modified files; original 1,444 unchanged. Latest full link remains batch013. Actual script grammar, general syntax errors, PreScan, scanner, side-effect rollback, world ownership and persistence/runtime acceptance remain open. Conditional deployment authorization recorded; no deployment because readiness not established. No refactoring started.

## Batch 015: script declaration and world deletion boundaries

FIX-059..061: prescan enum and include recursion, function/global table bounds, checked definition body, parent buffer restore, active caller propagation, deletion queue capacity and ownership guards. 27 source-extracted tests, all 13 matched frontend contexts and full isolated 9/9 Release Win32 build/link passed. Total 61 groups, 360 working cases, 18 baseline cases; 43 groups focused coverage, 18 build/static only. 35 modified files; original 1,444 unchanged. First-definition duplicate enum rule chosen defensively; partial definitions, actual script grammar, caller ownership, automatic deletion retry, world add queue and array capacity, persistence and integrated runtime remain open. No refactoring or deployment started.

## Batch 016: world admission and array capacity

FIX-062..064: bounded add queue publication, admission outcome through world manager, client active mover guard, world array high-water/recycled index bounds, clearing released index and unattached delete guard. Corrected unused-slot read before final checks. 20 isolated source-extracted tests and 13 matched frontend contexts passed. Total 64 groups, 380 working cases, 18 baseline cases; 46 groups focused coverage, 18 build/static only. 37 modified files; original 1,444 unchanged. Last full link 9/9 at batch015. Simulated saturation not a concurrent test. Direct callers, asynchronous _add failures, cross-world transfer rollback and full integrated acceptance remain open. No refactoring or deployment started.

## Batch 017: deferred ownership and failed admission cleanup

FIX-065..068: deferred add retry, pending cancellation and deletion ownership, guarded registry erasure, bounded join tags/strings and immediate admission cleanup, initialized diagnostic values. 17 focused source-extracted cases, 26 matched frontend contexts and full isolated Release Win32 build/link 9/9 passed. Total 68 groups, 397 working cases, 18 baseline cases; 48 groups focused coverage, 20 build/static only. 39 modified files; original 1,444 unchanged. Permanent failed queue entries, distributed cache handshake, full restore rollback, SQL and integrated runtime remain open. No refactoring or deployment started.

## Batch 018: database request and query boundaries

FIX-069..071: explicit capacities for selected request reads, malformed frame rejection, check query-format failures before execution, create no-row error, remove credential-bearing player-list and bank logs, exact four-digit bank PIN validation and bounded query text. 15 source-extracted cases passed with mocked database and archive; 4 matched frontend contexts passed. Total 71 groups, 412 working cases, 18 baseline cases; 49 groups focused coverage, 22 build/static only. 40 modified files; original 1,444 unchanged. Latest full link remains batch017. No bank acknowledgement protocol, save/delete ordering guarantee or SQL procedure validation; no refactoring or deployment.

## Batch 019: optimized equipment snapshot boundaries

FIX-072..073: validate and stage sparse equipment array decoding, early archive overrun/player flag/sex/action mover guards. 10 source-extracted tests and 4 matched frontend contexts passed. Batch018 full isolated Release Win32 build/link 9/9 verified, x86 binaries hashed, retained in ../StabilizationBuild018; initial preparation script incorrectly reapplied the audited patch, corrected to verify current manifest. Total 73 groups, 422 working cases, 18 baseline cases; 50 groups focused coverage, 23 compiler/static only. 40 modified files; original 1,444 unchanged. Whole snapshot mutation remains nontransactional: DatabaseServer OnSavePlayer deserializes into cached mover, and InitProp resets inventory/bank before complete archive validation; existing Copy method does not cover full snapshot and requires world context in some builds. No deployment or refactoring.

## Batch 020: character save preflight

FIX-074..076: temporary DB-only mover decode before cached replay, exact ID/name/slot and complete-frame checks, finite position and logout flag, preserve bank PIN and defer logout/cache state until replay succeeds; release DB property bounds and lightweight mover initialization guards. 17 source-extracted tests with mocked DB mover serializer and archive, 16 selected compiler contexts and full isolated Release Win32 build/link 9/9 passed. Total 76 groups, 439 working cases, 18 baseline cases; 51 groups focused coverage, 25 compiler/static only. 43 modified files; original 1,444 unchanged. Corrected prior characterization: DB-specific lightweight InitProp resets PIN and job defaults, not inventory/bank allocation (the common world mover implementation does). No wire format changes. Preflight rejects malformed input before cached mutation in synthetic fixtures, but state-dependent replay, allocation failure rollback, actual snapshot fixtures and durable SQL commit remain unverified. No deployment or refactoring.

## Batch 021: database save/delete ordering

FIX-077: idle-only deletion barrier reserves all save queue slots, checks recovery ready and dirty set under cache ownership, and holds cache lock through D1 execution and retirement. Busy requests use existing retry response. 16 source-extracted tests using native Windows synchronization and mocked SQL/packet/cache passed. All 9 projects linked in isolated Release Win32 build. Initial harness compile had Windows error constant naming conflict; corrected harness and reran. Total 77 groups, 455 working cases, 18 baseline cases; 52 groups focused coverage, 25 compiler/static only. 43 modified files; original 1,444 unchanged. Conservative global barrier chosen because bank snapshots can affect siblings; can reject deletion under load and cache lock may delay activity during SQL. No claim of stored procedure transaction correctness, ambiguous commit recovery or concurrent acceptance. No refactoring or deployment.

## Batch 022: bank request transport and queue boundaries

FIX-078..080: immediate send result propagates to world; rejected transport preserves prior PIN and sends existing failure mode, bank DB request allocation/queue rejection cleanup, malformed bank response mode guard on client. 15 source-extracted tests with actual Windows IOCP and mocked network, UI and archive passed. Full isolated Release Win32 build/link 9/9 passed. Total 80 groups, 470 working cases, 18 baseline cases; 55 groups focused coverage, 25 compiler/static only. 45 modified files; original 1,444 unchanged. Existing wire layout and client response modes preserved; transport failure may use wrong-password UI text. Successful send remains optimistic, not durable SQL confirmation; no internal DB-to-world acknowledgement currently exists and BANK_STR result contract unavailable. No integrated runtime, deployment or refactoring.

## Batch 023: scanner token boundaries

FIX-081..083: bounded token and encoding conversion, latched malformed input, checked hexadecimal values, safe diagnostic line scan, selected script error propagation. 33 default and 37 CP932 test executions passed (37 distinct scenarios); all 9 projects built/linked in isolated Release Win32. Script propagation is compiler/static verified only. Total 83 groups, 540 working test executions, 18 baseline; 57 focused groups, 26 compiler/static only. 46 modified files; original 1,444 unchanged. Generic loader failure propagation, comma-mode hex prefix compatibility, actual localized resources, interpreter rollback and integration remain open. No deployment or refactoring.

## Batch 024: pending world cancellation and scanner compatibility

FIX-084..086: checked comma hex parsing, pending removal cancels without nonexistent slot removal, stale ownership and deleted admission guards, selected rejected allocation cleanup. 41 default and 45 CP932 scanner runs plus 18 world cases passed; 70 reruns not added to cumulative count. All 9 projects built/linked in isolated Release Win32. Total 86 groups, 574 working suite executions, 18 baseline; 59 focused groups, 27 compiler/static only. 47 modified files; original 1,444 unchanged. World tests use native lock and mocked object/link-map/AI. Fresh allocation cleanup compile/static only; concurrent admission, transfer rollback and permanent deferred failures remain open. No deployment or refactoring.


## Batch 025: integrated regression fixture modernization and pack loader rejection

FIX-087 rejects a latched scanner failure before staged pack publication. Reproduced failing case on batch024 and passed corrected candidate, then all 9 isolated Release Win32 projects compiled/linked and x86 artifacts verified. Promoted only Project.cpp after original 1,444 file hashes and current working hashes were verified; 47 changed working files, 87 fix groups, 60 focused-tested groups, 27 compile/static-only groups. 16/16 focused suites passed (488 executions, reruns not added to historical cumulative count); updated combined lifecycle fixture passed 38 assertions, including 9 additional assertions. Direct stabilized resource regression and static resource checks passed. New runners preserve legacy baseline tests. SQL scripts exist, but no isolated V5 SQL instance or destination is verified. No game services launched, no live database operations, deployment or refactoring. Generated validation artifacts retained; previous cleanup command blocked and remains outstanding. Evidence: stabilization/batch-025.json, isolated-build025-results.json and batch025-*.json.


## Batch025 isolated live SQL integration

SQL Server 2022 Express FLYFFV5DEV installed locally with Windows authentication, network protocols disabled and manual startup. x86 ODBC 17 verified. Four fresh game databases initialized at compatibility 100 using a guarded script without destructive cleanup. Two starter templates seeded. Live SQL fixture passed after moving the intentional capacity rejection to the end and selecting the replacement character; rollback left zero character and retirement rows. Four checksum backups and four independent restores passed DBCC CHECKDB. Evidence: stabilization/batch025-live-sql-integration.json and StabilizationSql025 logs. Original fixture preserved, restored copies retained. Game authentication/runtime connections, deployment target, integrated gameplay and full rollback remain unverified. No production deployment or refactoring.


## Batch 026: WorldServer experience capacity

FIX-088: internal experience capacity 200 -> 201, shipped rows 0..200 unchanged. Native source-extracted regression reproduced failure and accepted all 201 rows, rejected 202. Verified 1,444 baseline and working files plus build clone with 16 workers. 9/9 isolated Release Win32 projects and x86 binaries verified. Actual isolated game server startup reached 7/7 expected ports, 42 game SQL sessions and 8 TCP connections; no new entries in monitored error log. Controlled processes stopped and staged batch025 binaries restored (9/9 hashes). Promoted the one header correction to StabilizationSource. 88 fix groups, 48 modified files. Candidate binaries retained at StabilizationBuild026. No client gameplay, production deployment or refactoring. Evidence: stabilization/batch-026.json, batch026-experience-regression.json, batch026-runtime-smoke.json, isolated-build026-results.json.


## Batch 026 client and responsiveness follow-up

All seven servers and native Neuz window started; client responsive, login not attempted. WorldServer responsive at seven samples over 30 seconds, peer TCP connections retained; seven server shutdowns graceful and staged binary rollback hash verified. Earlier account fixture command blocked before execution. User authorizes disposable entries in dedicated V5 instance, but no account was created. Both client and server reported scanner warnings; source remains to be isolated. No gameplay acceptance or deployment. Evidence: stabilization/batch026-client-smoke.json and batch026-world-responsiveness.json.


## Incremental staging deployment

User approved persistent local staging deployments of verified components. Batch026 executables installed in StabilizationRuntime025, 9/9 SHA256 verified; batch025 binaries and previous manifest retained. S8 correction remains applied to FLYFFV5DEV only, verified 100 columns; prior procedure and checksum backup retained. Native client authentication, creation and character list persistence passed. World entry pending retest; not production-ready. No refactoring.


Batch027/FIX-089: guild loader bounded transactional table update; 11 focused checks, all 60 shipped values exact, 9/9 full build. Persistent staging deployment completed with graceful 8/8 shutdown and startup. Batch026 rollback retained. Live re-entry pending. No refactoring.


Batch028/FIX-090: scanner diagnostic improved, 5 native checks, 9/9 build and staging startup, 8/8 graceful restart, character DB preserved. Both runtime roles identify textClient.inc:11821 and propSkillAdd.csv:2720; causes not yet established. Batch027 rollback retained. No refactoring.


Batch029/FIX-091 and FIX-092: 67456 skill fields matched across 2176 rows, exact legacy color retained, 9/9 full build, 8/8 graceful staging restart, both patched resources verified, no new scanner startup warnings in either eh.log. Character SQL snapshot unchanged. Original Run and Source untouched; rollback to Batch028 available. Live re-entry pending. No refactoring.


Batch030/FIX-093: 1237 shipped text IDs and colors verified, malformed resource rejection before publishing, 9/9 full build, 8/8 graceful staging restart, both cumulative resource patches verified, no new scanner startup warnings. Character SQL snapshot unchanged. Original Run and Source untouched; rollback to Batch029 available. Live re-entry pending. No refactoring.


Batch031/FIX-094: 2176 published skill rows and 67456 fields matched, 4 malformed input cases rejected, 9/9 full build, 14/14 offline/native suites with 14 workers, 8/8 graceful staging restart, both cumulative resource patches verified, zero new scanner startup warnings. Character SQL snapshot unchanged. Rollback to Batch030 available. Live re-entry pending. No refactoring.


Batch032/FIX-095 and FIX-096: filter bounds and transactional parsing; piercing capacity and staged parsing; 14/14 focused cases including 15 shipped piercing entries, 9/9 full build, 8/8 graceful staging restart, both cumulative resources verified, zero new scanner warnings. Character snapshot unchanged. Rollback to Batch031 available. Full gameplay acceptance and allocation failure checks pending. No refactoring.


Batch033/FIX-097: drop event grammar and capacity preflight; 6/6 focused cases including 130 shipped rules and 1943 fixture entries, 9/9 full build, 8/8 graceful staging restart, both cumulative resources verified, zero new scanner warnings. Character snapshot unchanged. Rollback to Batch032 available. Full gameplay acceptance and allocation failure checks pending. No refactoring.


Batch033 actual native login and world re-entry verified at 14:27:26 local. Previously saved character, inventory and equipment match post-startup SQL snapshot. Ordinary disposable fixture only; client remains running, config restored. NPC dialogue/combat/trade/bank and movement displacement remain open. No refactoring.


Batch034/FIX-098 and FIX-099: native virtual-world rollback 23/23, 80000 concurrent save-generation requests with 238 assertions, interrupted trade 95 assertions, actual restored SQL messenger 320 calls/16 sessions (298 baseline deadlocks, zero candidate), bank rollback passed. 9/9 build; full binary deployment failed WorldServer startup and safely rolled back. Minimal deployment (034 WorldServer, eight 033 binaries, SQL index) passed all 8 startups, persisted snapshot comparison and DBCC CHECKDB; 16/16 final regressions. Official local development target authorized. World re-entry and residual exceptional coverage pending; no refactoring.


Recovery035: actual SQL client process interruption 5/5 rollback and 3/3 committed bank snapshot replays on restored copy; original fixture restored. Native save journal separate process tests 7/7, including abrupt publication/acknowledgement exit, temporary-record interruption and 64-record capacity. No live server crash or SQL service outage asserted. Batch034 deployment unchanged.


Batch035 and cumulative Batch037 deployed successfully. 106 tracked fix groups, 52 changed source files, 1444 original source files verified, 9/9 build, 18/18 final suites. Native archive 17870 assertions across both implementations; vending 822 assertions/100 races, guild bank 234 assertions/200 races, six request handlers 248 framing assertions, drop cleanup 32 assertions across two respawn branches. Batch036 was superseded before deployment due detached-object destructor dependency. Batch037 startup 8/8, 12 listeners, DBCC and unchanged persisted character snapshots, four fresh backups verified. Security scope remains open: 34 partial evidence, 39 require mapping, 1 deferred public-edge infrastructure. Live reentry pending. No refactoring.


Batch038 deployed successfully. 109 tracked fix groups, 54 changed source files, 1444 original files verified, 9/9 build, 18/18 suites. Native combat target eligibility 34/34; pickup guard and mocked transfer 209/209 including 100 races; party recipient selection 12/12. Startup 8/8, 12 listeners, DBCC, unchanged persisted character snapshot and four fresh backups. Five passive runtime samples, not a load test. Security scope 36 partial evidence, 37 require mapping, 1 deferred public-edge infrastructure. Live feature acceptance pending; no refactoring.


Batch039 deployed successfully. 110 tracked fix groups, 54 changed source files, 1444 original files verified, 9/9 build, 18/18 suites. Equipment durability multiplier native 2218/2218; ordinary unchanged combat tables and finite attack-speed calculation 11445/11445 across three configurations. Equipment resource audit 2108 records, one bare-hand fallback. Startup 8/8, 12 listeners, DBCC, unchanged persisted character snapshot and four fresh backups. Security scope 38 partial evidence, 35 require mapping, 1 deferred public-edge infrastructure. Actual damage authority, timing and live feature acceptance pending; no refactoring.


Batch040 deployed successfully. 111 tracked fix groups, 58 changed source files, 1444 original files verified, 9/9 build, 18/18 suites. Queue bookkeeping native 131312/131312 across four header variants; baseline empty removal failed in all four. Startup 8/8, 12 listeners, DBCC, unchanged persisted character snapshot and four fresh backups. Security scope 39 partial evidence, 34 require mapping, 1 deferred public-edge infrastructure. Queue saturation, load, damage authority, timing and live feature acceptance pending; no refactoring.


Batch041 deployed successfully. 112 tracked fix groups, 58 changed source files, 1444 original files verified, 9/9 build, 18/18 suites. Skill lookup native 104/104 across two configurations; baseline missing-definition stale outputs reproduced. Startup 8/8, 12 listeners, DBCC, unchanged persisted character snapshot and four fresh backups. Security scope remains 39 partial evidence, 34 require mapping, 1 deferred public-edge infrastructure. Actual casting, damage authority, timing and live feature acceptance pending; no refactoring.


Batch041 intelligence reconciliation: 15 gates PASS, 13 PARTIAL; 2992 active item rows, 50 disabled, 101 command handlers, 81 privileged, 13/13 preprocessing, 1444 original and working hashes, all 58 changed files mapped. No game source changes or release gate changes. Historical provenance and full semantic/runtime acceptance remain open.
