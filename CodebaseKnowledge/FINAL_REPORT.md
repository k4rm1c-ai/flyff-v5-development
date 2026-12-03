# Final codebase intelligence report

## Outcome
CODEBASE INTELLIGENCE PARTIALLY COMPLETE. The repository is a usable engineering intelligence foundation, but the full exhaustive goal is not achieved. The remaining behavioral and semantic tasks are documented rather than represented as complete.

## Scope and source identity
Source: C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\Source. Output: C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\CodebaseKnowledge. Source identity is the SHA-256 manifest, not a Git revision. The tree contains an early FlyFF-era native Windows MMORPG client (Neuz), 7 server applications, 1 modern resource utility project, shared implementation modules and historical build/tool variants. The working V5 label is not independently proven release provenance. Neuz resource metadata reports Masquerade, FILEVERSION 3.8.22.1 and PRODUCTVERSION 1.0.0.1; version headers and dated flags show historical variability. Later repairs are present. See intelligence/project_identity.md.

## Development and technology
9 modern projects, 8 primary applications in the main solution; Win32 baseline. Native C++, MSVC v143, MFC, Direct3D 9/D3DX9, Windows APIs, Winsock, MCL, Miles audio, ODBC and custom scripting/serialization. Bundled binaries are x86. 540 project-specific Release Win32 translation units passed MSVC frontend checks (537 first pass plus 3 ResourceTool include-path retries). No linked build or runtime execution. Compiler flags are diagnostic approximations, not evidence of a reproducible production build. See docs/02_BUILD.md and intelligence/analysis_methods.md.

## Existing architecture
Account and Certifier coordinate certification; Login handles character selection/prejoin; Cache routes sessions; Core coordinates shared player/social state; World implements gameplay and simulation; Database owns SQL persistence; Neuz handles desktop input, rendering, UI and client network state. Shared _Common code couples gameplay, resources and presentation. Native transport and archive handling use _Network; _Network2 and other historical variants exist. See docs/01_ARCHITECTURE.md, inventory/components.jsonl and relationships/edges.jsonl.

## Execution and data flow
7 curated overview traces: join/restore, combat/death, player save, world lifecycle, client frame, resource startup and trade. State transitions, packet dispatch, client correction, immutable save jobs, database transactions, deferred world object queues and object ownership are recorded in docs/03_NETWORK.md, 04_PERSISTENCE.md, 05_GAMEPLAY.md, 06_SIMULATION_CLIENT.md, 08_OWNERSHIP_CONCURRENCY.md and relationships/{execution_flows,data_flows}.jsonl. These are source-derived paths, not exhaustive control/data flow graphs.

## Gameplay and resource knowledge
21 curated features and 7 domain rule records document selected combat, progression, party EXP, death, drops, inventory, currency, scripts, guild, bank, respawn, AI and other systems. Source branches and data-driven overrides must be characterized before changing formulas. Complete feature population is unknown; exact effective live rates and maximum level are not verified. Resource manifest and model/animation, terrain and script loaders are mapped, but complete runtime resources and exact binary formats are not fully characterized. See docs/05_GAMEPLAY.md, docs/07_RESOURCES_SCRIPT.md and inventory/{features,domain_rules,formulas}.jsonl.

## Network and database
519 packet registration locations with definition candidates; 1983 packet reference sites including 570 send candidates. Alternative framing and CRC variants, archive validation, join flows, session identity, movement and administrative routing are documented. Sender/receiver pair resolution and exact conditional wire layouts incomplete. Database persistence uses ODBC, character snapshots, ordered transactional jobs and a durable FVS1 journal. Replay after commit but before acknowledgement is a reliability concern. SQL schema and procedure bodies absent. See docs/03_NETWORK.md, docs/04_PERSISTENCE.md, inventory/packet_sites.jsonl and database_operations.jsonl.

## Dependencies, portability and archaeology
26,365 graph entities, 59,784 typed edges, 41,876 evidence records. Includes include 834 compiler-observed source-local occurrences; lexical relationships remain candidates. 111 path-paired _Network/_Network2 files, 91 exact matches; 96 duplicate groups overall. x86 dependencies, DWORD pointer narrowing, platform graphics types, Windows threading and native networking constrain portability. No replacement architecture or implementation change authorized.

## Engineering observations and contracts
14 compatibility contracts and 28 engineering findings in indexes/contracts.json and defects.json. High-priority source observations include ineffective local queue guards, noncomplementary life predicates, fixed interpreter stack bounds, unbounded formatting, unchecked modulo and signed balance arithmetic. 13 focused source expression checks for 11 findings passed; 21 navigation marker samples matched. Reachability, exploitability, runtime correctness and complete semantic proof are not established. Existing save journal and request validation repairs must not be discarded without evidence.

## Coverage and validation
All 1444 enumerated files inventoried; 1029 non-SDK C/C++ files structurally scanned; 540/540 project-specific frontend entries passed; 8 entry macro probes and 9 include probes passed. 519/519 registered handlers have candidate source locations. Semantic understanding percentage is unknown. Runtime coverage outside scope. See state/coverage.json. Structural validation and retrieval smoke checks passed; counts and limitations are in verification/final-validation.json, graph-validation.json, semantic-verification-results.jsonl and focused-finding-verification.jsonl.

## Integrity
Before and after manifest SHA-256: 3830e86e5991d93eee39c02ce8541ddc89f5a4c0a0fe7aba35a04cb9ab41aa51. 1444 source files; no added, deleted or modified source files detected. No binaries generated in knowledge repository. No installs, linked builds, game/server launches or database modifications performed.

## Completion gates
- GATE-01 PASS — Project directory verified: Canonical root and baseline
- GATE-02 PASS — Workspace and repository boundaries: Sibling output; no repo metadata located
- GATE-03 PASS — Accessible contents inventoried: All enumerated files and directories
- GATE-04 PASS — Classified or unknown: Extension/path classification only
- GATE-05 PARTIAL — Identity and lineage: Exact original release provenance unknown
- GATE-06 PASS — Major technologies: Win32, MSVC, DirectX, ODBC, MCL, Miles, scripts and custom protocol
- GATE-07 PARTIAL — Development and build requirements: Declared settings and frontend diagnostics; no linking
- GATE-08 PARTIAL — First-party indexing: Free/inline/template and semantic resolution incomplete
- GATE-09 PASS — Major components: 8 application overviews and utility; varying depth
- GATE-10 PARTIAL — Subsystems and features: 21 curated features, total population unknown
- GATE-11 PARTIAL — Dependency relationships: Compiler includes and lexical candidates; no complete semantic graph
- GATE-12 PARTIAL — Architecture recovery: Process/module overview; incomplete architectural views
- GATE-13 PARTIAL — Execution flows: 7 overview traces; conditional branches incomplete
- GATE-14 PARTIAL — Dataflow and state: Selected flows; full state model absent
- GATE-15 PARTIAL — Domain rules and formulas: Selected rules; exhaustive exact formula recovery incomplete
- GATE-16 PARTIAL — Specialized technical intelligence: Network, persistence, resources, client, ownership, variability studied
- GATE-17 PARTIAL — Historical evidence: Variants and date markers; no commit history
- GATE-18 PASS — Compatibility contracts: 14 source-informed contracts, runtime characterization required
- GATE-19 PARTIAL — Evidence linkage: Graph and curated references; not every prose claim independently verified
- GATE-20 PASS — Unknown and inaccessible areas: Known significant gaps recorded
- GATE-21 PASS — Coverage: Explicit denominators or unknown
- GATE-22 PASS — Structural validation: All generated JSON/JSONL parsed; checked IDs, paths, hashes and graph endpoints. Full semantic verification not implied.
- GATE-23 PARTIAL — Semantic verification: 21 source marker rechecks plus 13 expression checks for 11 engineering findings; exhaustive behavior and formula verification incomplete.
- GATE-24 PASS — Project integrity: Per-file and aggregate hash equality; no added/removed/changed source files or detected generated binaries.
- GATE-25 PASS — Persistent index: Navigation index and retrieval examples saved.
- GATE-26 PASS — Retrieval verified: 12 local retrieval smoke tests; not exhaustive CLI testing.
- GATE-27 PASS — Agent handoff: Handoff, task ledger, scope and outstanding investigations saved.
- GATE-28 PARTIAL — Remaining tasks reconciled: Open domain and semantic gaps

## Unresolved questions and blockers
- B-001 Compiler-resolved symbol/call/data flow graph: No clang compiler executable, clangd, clang-query or libclang located; installed clang-tidy call graph check unavailable; AST dump probe emitted no AST. MSVC /Zs, /EP and /showIncludes performed. Next: Use supported AST extraction/indexing environment under separate authorization.
- B-002 Database definitions: No SQL definitions or stored procedure bodies under Source; application-side SQL contracts only. Next: Read separately authorized SQL schema exports, no live database access.
- B-003 Runtime assets and deployment: Definition headers and loaders present; complete runtime assets/configuration not contained here. Next: Inspect authorized runtime distribution independently; match source and resources.
- B-004 Behavioral verification: Game/server/database execution and binary generation prohibited. Next: Separate controlled characterization authorization.
- B-005 Historical provenance: No Git repository located in source or prior ancestor check; date/version strings do not prove exact release lineage. Next: Obtain provenance/history if available.
- B-006 Exhaustive per-function behavior, formulas, ownership and conditional coverage: Source summaries and candidate graph are selective. No verified full control/dataflow graph or complete feature universe. Further textual inspection is possible; not a hard external blocker. Next: Prioritize uncharacterized systems and verify specific flows against source.

## Retrieval, handoff and readiness
Read INDEX.md, STATUS.md, HANDOFF.md and state/investigation.json. Use Search-Intelligence.js for local feature, symbol, packet, graph, evidence, flow and contract retrieval. The knowledge foundation is sufficient for targeted engineering investigation and preliminary governance discussion, not a blanket declaration of safe refactoring readiness. Keep source read-only; continue remaining static behavioral analysis, then separately authorize characterization and any future changes. No automatic transition into refactoring, modernization or runtime execution.

## Subsequent static investigation extension
Trade completion, banking, vendor and trusted GM routing added in docs/11_ECONOMY_ADMIN.md. Added 6 review observations, 2 features and 3 execution/data flows. See ledger GAP-006-A. Exhaustive goal remains partial.

## Progression and banking follow-up
Six targeted macro probes passed; MAX_LEVEL 150, not intended 110. Six vital/recovery formulas, four findings and additional Cache routing evidence saved. See docs/12_PROGRESSION_FORMULAS.md. Actual deployed limit and resource values unknown; goal partial.

## Modifier and recovery follow-up
Four targeted macro probes passed; modifier precedence, job initialization, scripts and recovery timing recovered. Seven review observations, three features and three execution flows added. See docs/13_MODIFIERS_JOB_RECOVERY.md. Runtime and exhaustive semantics remain unresolved.

## Vital and skill state follow-up
Added six source observations, three features and three flow summaries. Client skill updates and server-side save arrays inspected; conditional archive count and consumption concerns recorded. See docs/14_VITAL_SKILL_STATE.md. Exhaustive goal remains partial.

## Effect application and persistence follow-up
Eight targeted macro probes passed. Four review observations, four domain rules, one feature and one execution flow added. See docs/15_EFFECT_APPLICATION_PERSISTENCE.md. SQL constraints and runtime correctness remain unverified.

## Database parsing and combat follow-up
Three targeted macro probes passed; six observations, twelve formulas, two features and two execution flows added. See docs/16_DATABASE_PARSERS_COMBAT.md. Runtime and exhaustive semantics remain unresolved.

## Weapon, resurrection and database ownership follow-up
Seven observations, ten formulas, three features and three execution flows added. Database join request release conflict documented. See docs/17_WEAPON_DAMAGE_RESURRECTION.md. Runtime and exhaustive semantics remain unresolved.

## Session and character lifecycle follow-up
Six targeted probes passed; six observations, three features, three rules and three execution flows added. Active DB uses character-keyed cache, not ACCOUNT_CACHE; optional 15-second grace inactive. Deletion waits for publication, not commit. Runtime and SQL semantics remain unresolved.

## Quest and guild lifecycle follow-up
Six targeted probes passed; nine observations, three features, five rules and three flows added. Quest condition discrepancies and guild persistence mismatch documented; resource and SQL semantics remain unresolved.

## Party progression and guild authority follow-up
Five targeted probes passed; ten observations, three features, seven rules and three flows added. Active party capacity6, normal cap10. Contribution consistency and party point/validation concerns documented. Runtime and resources remain unresolved.

## Database resource and UI follow-up
Specialized lexical scanner corrected to include SQL literal identifiers; 1280 database candidates, 572 resource references, 66 applet registrations and 2416 UI member candidates. 47 features, 34 flow summaries. Gate statuses unchanged; exact SQL, runtime assets and semantic coverage unresolved.

## Parser, layout and device follow-up
Sixteen observations, three features and three execution flows added. Scanner buffer and ownership, layout archive and graphics/frame coupling documented. Runtime unverified.

## Full compiler include follow-up
540/540 diagnostic project entries, 68737 observed source include occurrences and 2749 unique project-scoped pairs. Expanded dependency coverage, but full semantic graph and linking remain unresolved.

## Audio and input follow-up
Five probes passed; eleven observations, three features, six rules and three flows added. Audio APIs and client input path mapped; runtime behavior unresolved.

## Taskbar and skill dispatch follow-up
Five probes passed; twelve observations, three features, seven rules and three flows added. Existing staged update guards documented; restoration and action point consistency unresolved.

## Equipment and skill completion follow-up
Six probes passed; eleven observations, three features, six rules and three flows added. Resource and runtime semantics remain unresolved.

## Regional and consumable follow-up
Five probes passed; twelve observations, three features, seven rules and three flows added. Pack safeguards and bounded replacement queue preserved. Runtime and resources unresolved.

## Social, dialogue and cooldown follow-up
Five probes passed; eleven observations, three features, five rules and three flows added. Existing messenger restoration safeguards documented. Runtime and resources unresolved.

## Shop, vendor and mail follow-up
Three probes passed; six observations, three feature records (one placeholder), five rules and two flows added. Mail backend not established. Runtime and resources unresolved.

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
