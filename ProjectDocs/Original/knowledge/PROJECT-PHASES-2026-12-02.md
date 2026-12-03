# FlyFF V5 project phases — working map

This is a project management map assembled on 2026-12-02 from the codebase intelligence roadmap, repair validation, stabilization status, resource batch records, and B067 evidence. These phase numbers are **not** the historical batch numbers and do not claim that all work in an earlier phase is exhaustive.

| Phase | Purpose | Current status | Completion gate |
| --- | --- | --- | --- |
| 00 Codebase intelligence | Inventory source, map systems and contracts, identify risks | Engineering foundation usable; exhaustive semantic coverage open | Source identity, architecture, critical flows and uncertainty documented |
| 01 Build and repair baseline | Reproducible Win32 build and cumulative repair package | Recorded 9/9 build and native regression validation passed | Repeatable build, manifest and repair package on a clean test extraction |
| 02 Native stabilization | Fix confirmed source defects without altering original baseline | Batch041: 112 tracked fixes, 9/9 build, 18/18 suites; residual failure cases remain | Priority defects closed with focused tests and integrated acceptance |
| 03 Database and recovery | SQL compatibility, character state, bank, backups and interruption recovery | Local disposable SQL integration and selected recovery tests passed; B069 structured save outcome log locally installed and verified with one real save; broad data coverage open | Migration and recovery on representative disposable copies, no lost or corrupted character state |
| 04 Resource recovery and authoring | Catalog, repair and safely edit game resources | Resource Studio and 24,499-resource catalog present; coverage varies by family | Verified source-bound editing/export for supported families and visual/gameplay acceptance |
| 05 Native JSON integration | Preserve legacy semantics through JSON-backed native loading | Four core tables pinned and running in B067; other families remain legacy | Compatibility, rejection, startup and gameplay acceptance for each promoted family |
| 06 Connected local acceptance | Validate integrated candidate in the real local game | B067–B069 accepted for local QA; B075 combined candidate restored after diagnostic tracing and passed a full repeat start; Catcher gameplay check pending; intermittent startup outlier remains | Controlled shutdown/restart, fresh login, persistence and diagnostics reviewed |
| 07 Release hardening | Multiplayer/load/failure tests, exercised rollback and Windows release freeze | Open | Defined release matrix passes with recoverable install and rollback |
| 08 Architectural refactoring | Separate resources/configuration, simulation, transport, persistence and presentation | Isolated resource tooling foundation started; engine source refactoring remains pending | Behavioral parity and compatibility gates pass after each bounded change |
| 09 Portability | Fixed-width/platform adapters, x86 dependency removal, x64 build | Future work | x64 build plus protocol, persistence and gameplay parity |
| 10 Additional platforms | Browser/mobile adapters if explicitly chosen | Optional | Native parity and platform-specific acceptance |
| End Maintained release | Reproducible release, migration/recovery procedures and ongoing regression process | Target state | Release artifacts and support process are repeatable and documented |

## Current handoff

Phase 06 passed for B067 and B068 local QA on 2026-12-02. B069 added structured save outcome logging and passed a controlled local restart plus one real save/retirement audit. B075 combines Catcher focus/server checks with audit rotation. Its first WorldServer start took 48.998 seconds and wrote watchdog diagnostics; three traced starts were quick without reproducing the delay, then the normal B075 binary was restored and a full start passed 240/240 responsiveness. That original failure remains open. User-led Catcher gameplay is pending; the QA account and character were set to P administrator under verified local SQL backups. Phase 07 release hardening and the separate Batch041 stabilization release gaps remain active. Isolated resource tooling refactoring has begun, but engine source refactoring and full release acceptance are not complete. Evidence is in `RefactoringWorkspace001/Combined075/README-BATCH075.md` and the earlier batch handoffs.

## Evidence entry points

- `CodebaseKnowledge/FINAL_REPORT.md` and `CodebaseKnowledge/docs/10_ROADMAP.md`
- `REPAIR_README.md` and `REPAIR_VALIDATION.md`
- `CodebaseKnowledge/STABILIZATION.md`
- `RefactoringWorkspace001/README-BATCH064.md` through `README-BATCH067.md`
