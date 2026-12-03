# Feature and persistence follow-up

## Evidence and decision

Scanned every supplied SQL script. `1.DBSetup.sql` defines `RANKING_STR`; none defines `MAKE_RANKING_STR`, `EVENT_FINAL_STR`, or `LOG_EVENT_STR`. The active ranking regeneration call in `_Common/guild.h::RankingDBUpdate` is guarded by `__H0809_GUILDRANK__`. School report/log callers are guarded by `__SCHOOL0701`; dependent school revisions also affect gameplay/client behavior.

Implemented explicit compatibility override in `_Common/DatabaseFeatureCompatibility.h`, included at the end of `_Common/VersionCommon.h`. Disables rank regeneration and school0701/0719/0722/0802. Leaves ordinary guilds and read-only ranking gate `__H0621_GUILDRANK__` unchanged. No placeholder SQL was added. Source-facing `repair/FEATURE-COMPATIBILITY.md` explains the unavailable features and synchronized rebuild requirement.

Audited actual StdAfx include order: the seven server Compile.h headers and NeuzVersion.h precede VersionCommon.h. The only later NeuzVersion include is guarded against redefinition. Preprocessor regression deliberately defines the historical feature macros before loading each actual process gate and confirms they are disabled afterward.

## Serialization capacity coordination

Persistence worker owns all SQL changes. Confirmed active inventory save/load arrays in DbManager.cpp and DbManagerFun.cpp are already12000 bytes, so the complete serialized content limit is11999. Query.cpp previously allocated/bound only8192 bytes. Raised that through named CQuery::COLUMN_TEXT_CAPACITY=12000, and added default-bind mode tracking. Fetch rejects SQLSTATE01004 truncation for default/custom binding and rejects default indicators >=12000 or negative unknown-length values (SQL NULL remains allowed). Nontruncation SQL_SUCCESS_WITH_INFO remains accepted.

Other observed loader capacities coordinated with persistence: job/license1024, equipment500, banks7500, indices512, skillqueue1024, SM/skill influence3072. Taskbar constants derive172bytesper slot: applet3096 and item6192 includingNUL; source definitions were sent to SQL worker. No unrelated parser/schema behavior was invented.

CreatePlayer now distinguishes fError2 starter configuration failures, logs a fixed descriptive message with server/sex only, and returns existing ERROR_FLYFF_DB_JOB_ING; duplicate-name remains the other error branch. No credentials or SQL query text are added to this diagnostic.

## Tests

- New `Tests/run_feature_compatibility_regression.py`:18 checks across9 process headers passed.
- Extended actual-production CQuery fault harness:277 checks passed; includes12000 bind capacity,11999-byte roundtrip,12000indicatorreject, custombind SQLSTATE01004reject, benignwarningacceptance.
- Save journal suite still passes257 checks. No SQL/database connections or game processes.
- Full project integration will be rerun by build worker after source freeze; structural errors from disabled feature branches must be resolved before packaging.

Changes owned here: VersionCommon.h; new DatabaseFeatureCompatibility.h; Query.cpp/h; CreatePlayer branch in DbManager.cpp; new feature test runner; query_failure_tests.cpp; FEATURE-COMPATIBILITY.md. All baseline files remain untouched.

## Final creation/deletion lifecycle additions

- CreatePlayer validates CAr::IsOverrun after its final auth read, nSlot<MAX_CHARACTER_LIST, sex0/1, and JOB_VAGRANT. Spawn vector starts initialized and missing/nonfinite spawn returns a logged database-service error and frees the pooled job before query construction. Its operation-failure log no longer emits the complete SQL.
- RemovePlayer rejects malformed input and missing/unrecognized D1 status. Only verified status0/4 reaches retirement. Operational delete errors no longer log credentials/full SQL.
- RetirePlayerCache waits outside cache/dirty locks for the retired owner's dirty snapshot to be published. That snapshot includes valid sibling banks. Once clean, it atomically marks the ID retired, clears only retired bank references, and removes the actual owner cache even in the active non-ACCOUNT_CACHE build. Published jobs are not discarded.
- OnSavePlayer now retains cache ownership while dereferencing/mutating the mover and posting its dirty update, preventing deletion/free races; missing/retired owners are rejected. Join checks retired IDs after obtaining cache ownership. PostSave validates a live nonretired cache before dirty insertion.
- FinishSavePublication uses find, so a stale completion cannot recreate an erased version; a newer gameplay version remains dirty. Lock order is cache then dirty; waits occur with neither held.
- `Tests/run_lifecycle_regressions.py` compiles actual CreatePlayer, RemovePlayer, RetirePlayerCache, OnSavePlayer, PostSavePlayer, FinishSavePublication with actual CAr.29 assertions passed, including blocked snapshot publication preserving sibling-bank data before owner free, missing/unknown D1 nonretirement, malformed creation/spawn failures, valid creation/OnSave, and stale generation cases.

## Aggregate query envelope repair

SQL column widening exposed a second independent size boundary: the aggregate save query could exceed40960bytes. DBQryCharacter now accepts explicit destination capacity and returns BOOL. All format/append operations are bounded; failure clears the output. Active array callers pass sizeof, while two pointer-only tiny delete helpers build into local256-byte buffers. BuildPlayerSave takes capacity explicitly and checks the query builder before publishing a job; its spooler scratch buffer is65536. SaveJournal::MAX_STATEMENT_BYTES is65535; existing format/version and1MiB maximum record remain unchanged, allowing old records to decode.

CQuery rejects null/empty SQL before ODBC; both execution overloads mark an active transaction failed so ignored formatter failures cannot commit earlier mutations. Its293 production fault checks pass, including the new transaction-poisoning cases. The257 journal checks still pass.

New `Tests/run_character_query_regressions.py` extracts the actual DBQryCharacter declaration/body. Eight native checks pass: full source-sized serialized fields produce55697bytes, fit the new envelope, survive journal encode/decode; insufficient output clears the query and preserves canaries; oversized journal statements reject; append exact-capacity/overflow behavior is checked. No SQL was executed.

Source/test changes are stable pending the final authoritative full-project build and complete regression pass by the build worker. QA is reviewing the final builder/lifecycle snapshot.

## Frozen integration diagnostics and applied correction

The first full frozen rebuild exposed feature-gate asymmetry that macro-only tests could not detect: DatabaseServer registered the disabled ranking-regeneration handler under the broader read-ranking guard; WorldServer/Neuz registered EscapeReset and battle-server commands outside the school guard that contains their definitions.

The reviewed `work/feature_gate_patch.py` correction now wraps only the ranking-regeneration constructor registration and header declaration in H0809, preserving the read handler. It moves the existing school-command table closing guard past EscapeReset/battle registrations so registration matches the existing definitions. No implementations or normal guild/ranking reads are removed.

The shipped feature regression now preprocesses the actual DatabaseServer constructor and actual text-command table as well as the nine process gates:22 checks pass against the actual repaired files, including retained read-ranking/guild registrations and absent unsupported registrations. No frozen Source/Tests files were changed while the first authoritative pass continued. After it completed, root applied the reviewed corrections, ran the actual repaired feature test successfully, and refroze inputs for the final nine-project/fourteen-test-group run.
