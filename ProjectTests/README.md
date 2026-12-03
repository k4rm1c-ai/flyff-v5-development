# Focused regression checks

Run from the repaired package root on Windows with Python 3.10+ and Visual Studio
2022 C++ x86 tools plus a Windows SDK installed:

```powershell
py -3 Tests/run_native_regressions.py
py -3 Tests/run_native_regressions.py --network _Network2
py -3 Tests/generate_resource_regression.py
py -3 Tests/run_cpp_regression.py ResourceRegression.cpp
```

The native runner reads the current repaired production CAr and messenger code,
and extracts the current item-container serialization/copy and world-replacement
methods without changing their bodies. It compiles them using small game/heap
stubs and tests boundary handling, state preservation, round trips, logging,
replacement queue capacity, and request-policy checks. This exercises actual C++
control flow; it does not replace a game server/client integration test.
The native runner defines NDEBUG and uses its own always-active checks, so queue
and parsing protections are exercised with ordinary Debug assertions disabled.

ResourceRegression.cpp uses production resource methods with a minimal fixture
scanner. The generation command above refreshes it after implementation changes.
The resource data check is separate:

```powershell
py -3 Tests/check_resources.py
py -3 Tests/run_persistence_regressions.py
py -3 Tests/run_player_count_regression.py
```

These tests do not start any game service, execute SQL, alter an installed ODBC
configuration, or connect to a running server. Generated executables, object
files, and JSON results are placed beneath Build. A passing focused suite does
not establish that database outage recovery, live trading, Blinkpool timing, or
every model, map, quest, and rendering path works correctly.

To build the actual projects with log capture:

```powershell
py -3 Tools/build.py --configuration Release
py -3 Tools/build.py --configuration Debug
py -3 Tools/build.py --project ResourceTool --configuration Release
py -3 Tools/validate_all.py --configuration Release
```

The projects retain their original runtime output locations within this repaired
package. Build in a separate working copy when keeping a known binary baseline.
The consolidated validator allows 600 seconds per project by default; use
`--timeout-per-project 1200` on slower machines. It records tool/build logs,
source hashes, native/data test outcomes, and executable hashes in Build.
The player-count runner extracts the current AccountServer method for its
configuration-boundary cases; the persistence runner exercises SaveJournal and
Query.cpp against file operations and ODBC fault hooks, without SQL connections.

`run_player_count_regression.py` extracts actual AccountServer SendPlayerCount and runs eight native assertions covering zero/64/65 children, descriptor capacity, ordered groups, wire count preservation, no partial sends on later invalid groups, and lock balance. It uses transport/configuration stubs and starts no server. Run with the same Python/Visual Studio prerequisites as the native suite.

`run_lifecycle_regressions.py` compiles actual CreatePlayer/RemovePlayer/cache retirement/save-publication/OnSave methods with the actual archive parser and deterministic cache/transport fixtures. It verifies pending sibling-bank snapshot preservation and dirty-generation behavior.

`run_character_query_regressions.py` executes the actual character SQL formatter with maximum source-sized text fields, checks output canaries on insufficient capacity, and round-trips the resulting large query through the actual journal codec. It executes no SQL.

`run_feature_compatibility_regression.py` preprocesses the real process feature gates to verify deliberate disabling of unsupported school/ranking-generation paths.
