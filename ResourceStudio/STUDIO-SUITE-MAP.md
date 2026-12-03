# FlyFF Studio suite map

Goal: every game-file folder has a discoverable home in one Studio suite. A center may begin as a read-only inventory, but it must say when editing, validation, build, or live control is unavailable. All views use an explicit source profile: original project, copied QA runtime, isolated candidate, or donor package.

The user identified `<ORIGINAL_V5_ROOT>` as the **pre-Phase-00 original game files**. It contains Client (19,228 files), Server (6,072 files), scripts (2 files), and launcher/readme files, about 1.44 GiB in Client+Server. Keep it immutable and label it separately from `repair/Run`, `repair/Source`, and copied QA. Its detailed path/hash comparison is pending.

| Domain | Owning folders in this project | Center | Current coverage | Next capability |
| --- | --- | --- | --- | --- |
| Resource definitions and assets | `Source/resource`, copied `Client` and `Server/Resource`, staged resource candidates | Resource Studio | 24,665 copied resource files indexed; 8 field editors, 6 gameplay record editors, 4 more table readers/editors; bounded image/WAV preview; isolated drafts | Typed references, validation and reviewed paired export |
| Game source and phases | `Source/Program`, `CodebaseKnowledge`, `Docs`, phase and candidate ledgers | Source Control Center | Phase 00–End timeline and dated evidence document index | Source symbol/owner map, build profile, protocol/SQL call links, verified test results |
| Client build and UI | `Run/Client`, copied `Client`, client build outputs, UI assets | Client Control Center | Copied QA Neuz identity/hash/process, UI hashes and config/log metadata | Build comparison, launch/readiness workflow, visual UI editor links |
| Seven server programs | `Run/Server`, copied `Server/Program`, server builds/config/logs | Server Control Center | Copied executable identity/process display and DSN names | Save-aware start/stop, readiness probes, scoped logs, rollback |
| Databases and migrations | `Database`, `StabilizationSql025`, staged SQL, Rioka `DatabaseRioka` reference | Database Control Center | Original 11-file SQL inventory with hashes, Rioka package inventory, copied config names, and source/Rioka procedure comparison | Read-only copied-DB schema/health view, versioned migration plan, disposable validation |
| Models, animation, effects and worlds | Client/Server resource asset trees and donor V15/V21/Rioka packages | Specialized Studio views inside Resource Studio | File registry, hashes and limited image preview | Model/animation, effect timeline, terrain/world and archive viewers/editors with format fidelity |
| Builds, tests and release evidence | `Build`, `Tests`, `RefactoringWorkspace001`, stabilization folders | QA and Release Center | Metadata inventory plus dated pending checklist and test reports | Candidate graph, reproducible build commands, pass/fail gates, deployment and rollback record |

The whole repair root was scanned by filename and size on 2026-12-03: 601,800 files, 24,423 directories, 46.98 GiB, zero scan errors. See `workspace_inventory.json` and `WORKSPACE-INVENTORY-2026-12-03.md`. This is **inventory coverage**, not content review. Source/SQL/config/document contents are reviewed by owning format or task; generated binaries and large media are indexed until needed. The existing Resource Studio registry covers 24,665 files within the copied QA Client/Server resources, not the entire root.

No center may silently switch to another profile or write to the normal game runtime. Drafts, builds and database migrations must remain reviewable and tested against a disposable copy before activation.
