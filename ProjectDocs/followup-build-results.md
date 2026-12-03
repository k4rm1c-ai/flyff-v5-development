# Follow-up build and regression validation

Final status: all nine Release Win32 builds and all fourteen required test
groups passed. The final run completed 2026-11-25 at 14:30:51 UTC, with all
1,985 hashed inputs unchanged throughout validation. Every expected executable
was present and hashed. No prior build result was reused.

## Validation changes

`repair/Tools/validate_all.py` hashes Source, Database, Tests, and Tools in full
(excluding Python caches). It additionally hashes Run text resources, headers,
configuration, scripts, and native DLL/audio plugin dependencies. This includes
both Client and Server/Resource baselines, supplied server program configuration,
the corrected content, UTF-16 region scripts, and the canonical starter JSON in
Tools. Paths in the manifest are relative to repair. Rebuilt EXEs/debug outputs,
known runtime logs, and binary artwork are excluded from the Run input hash;
the nine EXEs receive separate output hashes.

Hash scope and per-directory counts are stored in the validation summary.
The summary rejects success if any hashed input changes during validation or
any expected EXE is absent. Reusing prior build results with --skip-build is
explicitly marked as nonauthoritative. The authoritative command does not use
that option.

MSBuild discovery uses vswhere with fallbacks for PATH and Visual Studio roots
in both 32-bit and 64-bit Program Files. Project timeouts terminate the MSBuild
process tree, including descendant compilers. Per-project commands, stdout,
stderr, exit codes, timeouts, elapsed times, and logs are retained. Native
persistence test tool discovery now also covers Visual Studio Community under
64-bit Program Files and retains VCToolsInstallDir support.

## Authoritative command

Run from repair:

```powershell
python Tools/validate_all.py --configuration Release --timeout-per-project 600
```

The validator builds AccountServer, Certifier, DatabaseServer, CoreServer,
LoginServer, CacheServer, WorldServer, Neuz, and ResourceTool as Release Win32
with the x64 compiler host. The resource fixture generator runs before the
initial input hash. Fourteen test groups are required; a missing test runner
fails validation instead of being silently skipped:

1. Native network regression using _Network.
2. Native network regression using _Network2.
3. Native resource production-method fixture.
4. Actual resource pack/drop data checks.
5. Native save journal and production CQuery fault injection.
6. Actual-method player-count regression.
7. Actual-method vendor generation regression.
8. Resource follow-up consistency checks.
9. Process feature compatibility preprocessing.
10. Database SQL static contracts and pure boundary/semantic models.
11. Starter profile native World/Database serialization compatibility.
12. Every starter SQL seed field compared with canonical JSON and its hash.
13. Native character creation, retirement, and save-publication lifecycle.
14. Actual character-query envelope and codec boundary regression.

## Scope limits

These tools do not start game services, SQL Server connections, installers, or
ODBC configuration changes. Native extracted-method tests use documented small
platform/game fixtures; SQL static/model tests do not execute T-SQL. Successful
isolated checks do not establish live database migration/recovery correctness,
end-to-end character creation/gameplay, target-machine runtime availability,
race freedom, or load tolerance. Debug configurations and unsupported feature
combinations are outside the Release validation claim.

## Authoritative result

`repair/Build/validation-summary.json` records `success: true`,
`authoritative_build_validation: true`, `artifacts_complete: true`, and
`source_unchanged_during_validation: true`. Input and final tree SHA256 match:

`1814e44c99f68f768b47e4df9e0c3195ee21b5894468e167a58bbe3abc50a295`

The manifest has 1,441 Source files, 10 Database files, 20 Tests files, four
Tools files, and 510 Run inputs. Of the Run inputs, 358 are under
Server/Resource. Input coverage includes eleven DLL copies and the audio
plugin; all ten UTF-16 region scripts are included. This expanded hash scope
differs from the earlier source-only validation hash and must not be compared
as though it described the same file set.

The compiler was MSVC 14.44.35207 Hostx64/x86, with Windows SDK 10.0.26100.0.
All nine project build commands returned exit code zero. The final pass was
incremental following the complete integration attempt; changed DatabaseServer,
WorldServer, and Neuz inputs were rebuilt and linked. Legacy compiler warnings
remain; this is not a warning-free certification.

| Required group | Observed result |
| --- | --- |
| native-network | 39 native assertions, plus expected compile rejection of unsafe pointer string API |
| native-network2 | 39 native assertions, plus expected compile rejection of unsafe pointer string API |
| resource-native | Actual production-method cases, including all 34 supplied packs and 100 content rows |
| resource-data | 34 packs, 100 contents, 130 event rules, 327 monster blocks; maximum 75 drops against capacity 128; eight required files present |
| persistence-native | 257 journal checks (x64), 293 actual CQuery fault checks (x86); 251 handles allocated and released |
| player-count-native | Eight actual-method assertions |
| vendor-native | 16 actual-method assertions |
| resource-followups | Four synchronized client/server files; three dungeon controller targets; Paul quest; three station stocks; ten live starting equipment/consumable entries |
| feature-compatibility | 22 checks over nine process gates and actual dispatch registrations |
| database-static-model | 277 static SQL contracts and boundary/semantic model checks; T-SQL not executed |
| starter-profile-native | 1,331 actual native serialization checks per role (World and Database); both generated profiles match canonical JSON across all 64 fields |
| starter-seed-contract | All 128 SQL seed field values match canonical JSON and its SHA256 |
| lifecycle-native | 29 actual-method lifecycle assertions |
| character-query-native | Eight actual builder/journal assertions; maximum serialized fixture produces 55,697 SQL bytes |

Every group returned exit code zero. Individual wrapper commands, elapsed
times, stdout, stderr, and results are under `repair/Build/Validation`.
Native runners additionally write their own detailed results under Build.
The exact per-file manifest is `repair/Build/source-hashes.json`; project
compiler output and metadata are under `repair/Build/Logs`.

The initial unchanged-input integration attempt exposed an unsupported ranking
handler still registered in the DatabaseServer constructor, and three disabled
school command functions still referenced by the WorldServer/Neuz command
table. Their registration guards were corrected by the owning worker and
actual registration preprocessing coverage added before the final freeze.
All nine projects and fourteen groups were then rerun. Failed-attempt evidence
is retained under `work/followup-first-pass`; its success flag is false and it
is not release proof.

The original archive and extracted baseline were not modified by this worker.
No game process, SQL connection, installer, or ODBC setup action was run.

## Final rebuilt executable hashes

All nine artifacts below have build_passed true in the authoritative summary.

| Project | Bytes | SHA256 |
| --- | ---: | --- |
| AccountServer | 3504128 | 6c9af27baa589fba546006e1d9d86f5c8777d9fdf9255d3802a49b3b48830372 |
| Certifier | 3416576 | a0621bd801cc69b612b78468bcb9ae1c5ff1e2830262df2dae07c3915a25f6fd |
| DatabaseServer | 3943936 | 473736ed080f0f471482229cf71b0582ae9defaa0056b9963a4f12b649a9b8a9 |
| CoreServer | 3663360 | 6fc92f1e50d1f0a5de7931b8288aa4c847b3958a7484ea4e87996cacaf7980d5 |
| LoginServer | 3409408 | 14b482cf1ce173140804adf5823949589cc76d5a9c08347f764fa5bfa7aaebad |
| CacheServer | 3430400 | 45927ba071682c604c7e4beb4ae7f0c8295d3ee8bf47b915cb9c1dc7141e8b6b |
| WorldServer | 6779904 | d87fbb8e100766c84e77a7efb96326bd6da4edaf604cfdbfd9d8f8f6d5c00812 |
| Neuz | 7919104 | a6e253f2ec5182ee12b875d8a510604582414d846d1dcc5eacc4919caf2385a2 |
| ResourceTool | 3390464 | ad25ad7db8820b1f91c0a580ed6067fb13d7f2e61b30ca3797ba8a20ea75c6e3 |
