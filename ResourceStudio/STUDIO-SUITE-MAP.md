# FlyFF Studio suite map

Goal: every game-file folder has a discoverable home in one Studio suite. A center may begin as a read-only inventory, but it must say when editing, validation, build, or live control is unavailable. All views use an explicit source profile: original project, copied QA runtime, isolated candidate, or donor package.

The installed Studio now lives under `C:\Users\jenca\FlyffOriginalV5` and selects that Original tree by default. Its current Original catalog indexes 27,424 Client and Server resource files and 4,916 explicit references. The catalog reports 2,529 unresolved reference tokens; these need format-specific review before interpreting them as missing assets. Studio drafts do not write into the game runtime.

| Domain | Owning folders in this project | Center | Current coverage | Next capability |
| --- | --- | --- | --- | --- |
| Resource definitions and assets | Original `Source/resource`, `Client`, `Server/Resource` | Resource Studio | 27,424 Original resource files indexed; grouped JSON browsers, named-field editors, bounded image/WAV preview, and isolated drafts | More characterized fields, typed references, and reviewed paired export |
| Game source and phases | `Source/Program`, `CodebaseKnowledge`, `Docs`, phase and candidate ledgers | Source Control Center | Phase 00–End timeline and dated evidence document index | Source symbol/owner map, build profile, protocol/SQL call links, verified test results |
| Client build and UI | Original `Client`, `Run/Client`, client build outputs, UI assets | Client Control Center | Client identity, UI hashes, config and log metadata | Build comparison, launch/readiness workflow, visual UI editor links |
| Seven server programs | Original `Server`, `Run/Server`, server builds/config/logs | Server Control Center | Seven executable/process identities and configured paths | Save-aware start/stop, readiness probes, scoped logs, rollback |
| Databases and migrations | Original `Database` and versioned migrations | Database Control Center | Original SQL package inventory and configured database names; no live writes | Read-only live schema/health view and reviewed migration plans |
| Models, animation, effects and worlds | Client/Server resource asset trees and donor V15/V21/Rioka packages | Specialized Studio views inside Resource Studio | File registry, hashes and limited image preview | Model/animation, effect timeline, terrain/world and archive viewers/editors with format fidelity |
| Builds, tests and release evidence | `Build`, `Tests`, `RefactoringWorkspace001`, stabilization folders | QA and Release Center | Metadata inventory plus dated pending checklist and test reports | Candidate graph, reproducible build commands, pass/fail gates, deployment and rollback record |

The earlier repair-root scan on 2026-12-03 covered filenames and sizes, not the contents of every file. See `workspace_inventory.json` and `WORKSPACE-INVENTORY-2026-12-03.md` for that historical snapshot. The installed Original Studio catalog is separate and should be refreshed after any resource change. Grouped settings/gameplay records now link to the Original field editor, with per-record guidance and current examples; unverified token meanings are identified as such. Client, Server, Database and Source centers remain inspection views. The server and database routes share one page but show different sections.

No center may silently switch to another profile or write to the normal game runtime. Drafts, builds and database migrations must remain reviewable and tested against a disposable copy before activation.
