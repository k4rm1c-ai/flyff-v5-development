# V3 trade guard build and regression validation

Final status: all nine Release Win32 builds and all fifteen mandatory test
groups passed. The final run completed 2026-11-25 at 15:16:02 UTC, with all
1,986 hashed inputs unchanged throughout validation. All nine executable
outputs were present and hashed; no previous build results were reused.
The v2 validation and packages remain separate.

The only validator change for v3 is adding mandatory `trade-native`, invoking
Tests/run_trade_regressions.py. A missing runner fails validation. Final proof
requires all nine Release Win32 builds, all fifteen suites, unchanged input
hashes, and all nine rebuilt executable hashes. Build results will not be reused.

Actual authoritative command, from repair:

```powershell
python Tools/validate_all.py --configuration Release --timeout-per-project 600
```

Input coverage remains Source/Database/Tests/Tools plus Run text resources,
headers, configuration, scripts, and native DLL/plugins. Runtime logs, previous
EXEs/debug outputs, and binary artwork are excluded from the Run input hash;
EXEs are hashed separately as outputs. All live SQL/game/service execution
remains outside this offline validation.

## Final input and output proof

The authoritative `repair/Build/validation-summary.json` records success,
source_unchanged_during_validation, authoritative_build_validation, and
artifacts_complete all true. Input and final tree SHA256 are identical:

`cd056a249b2172fdb3dc5c0a1da968e16f93406356bef116ec14655e872f4022`

The manifest contains 1,441 Source files, 10 Database files, 21 Tests files,
four Tools files, and 510 Run inputs. Compared with the preserved v2 manifest
(tree SHA256 `1814e44c99f68f768b47e4df9e0c3195ee21b5894468e167a58bbe3abc50a295`),
exactly these three inputs differ:

- Source/Program/WorldServer/DPSrvr.cpp
- Tests/run_trade_regressions.py (new)
- Tools/validate_all.py

Only the WorldServer output hash differs from v2. Its final executable is
6,779,904 bytes, SHA256:

`708e95f1c64c1f147218e6f475f1edab9f68cf42290580afe73bcc226022f4a9`

All nine project Build commands ran under the final frozen input snapshot and
returned exit code zero: AccountServer, Certifier, DatabaseServer, CoreServer,
LoginServer, CacheServer, WorldServer, Neuz, and ResourceTool. WorldServer's
changed source was compiled and linked; unchanged projects completed their
normal incremental checks. This was not --skip-build. Compiler: MSVC
14.44.35207 Hostx64/x86; Windows SDK 10.0.26100.0. Legacy warnings remain.

## Regression results

Every required group returned exit code zero in this v3 run.

| Group | Observed result |
| --- | --- |
| native-network | 39 assertions and expected rejection of unsafe pointer string overload |
| native-network2 | 39 assertions and expected rejection of unsafe pointer string overload |
| resource-native | Actual-method fixture including all 34 packs and 100 content rows |
| resource-data | 34 packs, 100 contents, 130 event rules, 327 monster blocks; highest combined drops 75 against capacity 128 |
| persistence-native | 257 journal checks; 293 actual CQuery fault checks; 251 handles allocated and released |
| player-count-native | Eight actual-method assertions |
| vendor-native | 16 actual-method assertions |
| resource-followups | Four synchronized files; three controller targets; Paul quest; three station stocks; ten starting equipment/consumable entries |
| feature-compatibility | 22 process gate and actual registration checks |
| database-static-model | 277 static SQL contracts and boundary/semantic models |
| starter-profile-native | 1,331 native serialization checks per World/Database role; generated profiles equal canonical JSON |
| starter-seed-contract | All 128 SQL seed field values match canonical JSON and its SHA256 |
| lifecycle-native | 29 actual-method assertions |
| character-query-native | Eight actual builder/journal assertions; maximum fixture produces 55,697 SQL bytes |
| trade-native | 68 actual trade-handler checks across 38 cases |

The trade fixture compiles the complete seven actual handler bodies and real
CAr with small player/trade/transport fixtures. It exercises the new self-trade
and player-mode guards plus valid trade flows and cancellation. Tests isolate
these behaviors; they do not prove live multiplayer execution, race freedom,
or load tolerance. The other native suites retain their documented stubs.
Database static/model tests do not execute T-SQL. No game process, SQL
connection, installer, or ODBC modification was run. Debug configurations and
unsupported feature combinations were not validated.

## Evidence locations

- repair/Build/validation-summary.json: final statuses, environment, scope, and EXE hashes.
- repair/Build/source-hashes.json: all 1,986 input hashes.
- repair/Build/Validation: each task's command, stdout/stderr, duration, and result.
- repair/Build/Logs: compiler logs and project command metadata.
- repair/Build/TradeRegression: generated trade fixture and its detailed native output.
- work/v3-v2-baseline: preserved v2 summary/manifest for the exact input/output comparison.

This worker made no frozen input edits after the coordinator's v3 freeze.

## Final executable hashes

Every artifact below has build_passed true.

| Project | Bytes | SHA256 |
| --- | ---: | --- |
| AccountServer | 3504128 | 6c9af27baa589fba546006e1d9d86f5c8777d9fdf9255d3802a49b3b48830372 |
| Certifier | 3416576 | a0621bd801cc69b612b78468bcb9ae1c5ff1e2830262df2dae07c3915a25f6fd |
| DatabaseServer | 3943936 | 473736ed080f0f471482229cf71b0582ae9defaa0056b9963a4f12b649a9b8a9 |
| CoreServer | 3663360 | 6fc92f1e50d1f0a5de7931b8288aa4c847b3958a7484ea4e87996cacaf7980d5 |
| LoginServer | 3409408 | 14b482cf1ce173140804adf5823949589cc76d5a9c08347f764fa5bfa7aaebad |
| CacheServer | 3430400 | 45927ba071682c604c7e4beb4ae7f0c8295d3ee8bf47b915cb9c1dc7141e8b6b |
| WorldServer | 6779904 | 708e95f1c64c1f147218e6f475f1edab9f68cf42290580afe73bcc226022f4a9 |
| Neuz | 7919104 | a6e253f2ec5182ee12b875d8a510604582414d846d1dcc5eacc4919caf2385a2 |
| ResourceTool | 3390464 | ad25ad7db8820b1f91c0a580ed6067fb13d7f2e61b30ca3797ba8a20ea75c6e3 |
