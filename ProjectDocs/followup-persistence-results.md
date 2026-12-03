# Follow-up database repairs

All changes are confined to `repair/` and documentation under `work/`; the extracted baseline remains untouched. No SQL connection, migration execution, database service, or game process was started. The SQL files remain subject to actual isolated SQL Server validation; native C++ tests and offline contracts do not establish that an existing installation is compatible.

## Delivered changes

- `Database/1.DBSetup.sql`: fresh initializer schema capacities, canonical character procedure, messenger and secondary-bank procedures now match the follow-up repairs. It remains a destructive initializer and is not an existing-data migration.
- `Database/2.CHARACTER_STR.sql`: canonical procedure with completed-quest persistence, explicit serialization limits, omitted-field preservation, atomic template-driven creation, atomic owned-state deletion, monotonic IDs and durable retirement cooperation.
- `Database/5.Apply-Character-Save-Fix.sql` and `6.Apply-V5-Database-Compatibility.sql`: identical migration aliases. Run either one. They widen existing varchar columns only, preserve each column's NULL/NOT NULL setting, validate metadata shape, add two small metadata tables, raise existing ID high-water marks, and ALTER three procedures in one transaction. These are additive schema migrations, no longer literally ALTER-only. They never initialize/drop databases or reset logins, accounts, characters or starter rows.
- `Database/7.Apply-Minimal-V5-Starter-Profile.sql`: additive installation of the explicitly chosen new minimal profile, generated from `Tools/minimal-starter-profile.json`. It is not claimed to recover the historical FlyFF starter profile. Missing sex 0/1 rows are inserted; existing valid rows are retained; duplicates or structurally invalid rows cause rollback without replacement.
- `Database/Check-V5-Compatibility.sql`: read-only destination metadata, procedure-body and aggregate completeness probe. Also mirrored to `work/deployment-schema-check.sql` for the deployment kit.
- `Tests/run_database_regressions.py`: actual-file consistency/contract checks and boundary/semantic models; no SQL execution.
- `Tests/Database/isolated_sql_regressions.sql`: provided, disabled-by-default disposable-instance harness. It exercises creation, 11999-byte inventory transport, 12000-byte rejection, completed quests, extension preservation, friendship insertion/replay, deletion/retirement and non-reused IDs, all inside an outer rollback transaction. It has not been executed.

## Serialization and preservation

The serialized SQL inputs use varchar(MAX) with explicit byte checks, preventing SQL Server from truncating an argument at a narrow procedure parameter before validation can run. Corresponding stored columns are widened, including initializer BASE_VALUE columns. The relevant source capacities are:

| Field | Maximum payload bytes |
|---|---:|
| Inventory | 11999 |
| Bank | 7499 |
| Inventory index / equipment | 499 |
| Object index / bank indices | 511 |
| Job/license skills | 1023 |
| Quest progress | 3071 |
| Completed quests / skill queue | 1023 |
| SM time / skill influence | 3071 |
| Applet taskbar / item taskbar | 3095 / 6191 |

The source owner independently raised CQuery's bound character-column capacity to 12000 and added rejection of ODBC truncation indicators, including custom binds. Existing loader buffers already match these source capacities. This SQL work does not claim unlimited serialized fields: the source query envelope and local buffers remain bounded and fail rather than partially append.

U1 now writes `m_aCompleteQuest`. Omitted extension, piercing and return-position parameters default to NULL and use COALESCE with existing columns. An explicit empty string remains an explicit clear. V5's omitted company value no longer resets the company column. ADD_BANK similarly preserves omitted extension/piercing/pet values. Mandatory character, inventory, bank, taskbar, item-taskbar and skill-influence UPDATEs must each affect exactly one row; unknown missing mandatory state remains a real failure.

MESSENGER A1 uses the supplied state on both INSERT and UPDATE. Its own/caller transaction holds retirement key ranges until the upsert completes, and an update/range lock protects concurrent friendship creation. This closes both first-insert/replay inconsistency and the race in which a friendship could reactivate after a character retired.

## Creation and chosen profile

The original audit's missing-template impact was overstated: although BASE_VALUE_TBL had no seeds, original I1 copied it and then hardcoded most inserted attributes and inventory. Missing BASE rows alone did not prove fresh creation failed. This correction is recorded in the original audit artifacts.

The replacement intentionally consumes the selected profile instead of obsolete hardcoded starter serials/inventory. I1 checks exactly one complete requested-sex row and structural array/capacity requirements before mutation, repeats the full validation while holding a template table lock inside its transaction, and inserts character plus inventory, bank, taskbars, skill influence and extension children atomically. Appearance/name/account/world/position come from the validated creation request; authority follows the account with fallback F. Duplicate name/slot, invalid profile, exhausted IDs or any failed write cannot acknowledge a partial character.

The profile JSON has 64 values per sex. Source-driven native generation and parsing were performed by the gameplay worker: level 1 Vagrant, four stats 15, gold 0, source-derived HP 230 / MP 63 / FP 32, source-shaped skill/job arrays, and sex-specific practice gear. The final canonical JSON hash is `b5a8906d43387c8d89e698ebf5290e5ea7e63877524e0a0a9ed5e63dfcfcabf7`. SQL7 embeds that hash and all 128 values; the independent reviewer verified an exact mirror.

Four reserved negative serial placeholders occupy the actual serial field in each new profile's four gear records. I1 parses that field, requires each marker once, replaces it with `((serverIndex * 1000000 + playerID) * 4 + gearOrdinal)`, checks that no marker remains, and checks the expanded inventory bound. The resulting range is 4 through 399999999. This is distinct across new-profile shard/player/gear keys and does not claim global uniqueness against historic random item serials. Existing non-marker templates are retained with their owner's existing serial policy.

## IDs, deletion and durable pending saves

`V5_PLAYER_ID_ALLOCATOR` retains a per-server committed high-water mark. The migration raises its floor from 34 supplied player/reference columns (including stale child keys, friend references, mail endpoints and pocket/skill records) plus existing retirement metadata. `work/allocator-seed-sources.json` records the exact source list. I1 locks allocator state and current character maximum, advances the high-water mark within the creation transaction, and never recycles a committed ID after D1 deletes the highest character. Six-digit ID exhaustion is a failure, not wraparound. Historic IDs completely erased before migration cannot be reconstructed; future allocation is monotonic after this metadata is installed.

D1 records `V5_DELETED_PLAYER` and deletes owned inventory, bank, taskbar, item-taskbar, skill influence, extension, billing, quest, pocket and skill-point rows in the same transaction as the character. It preserves the existing CoreServer guild-removal handshake and marks messenger relationships deleted in both directions. Mail, logs, shared party/tag state, other-player references and pending item queues are retained. Existing orphan rows are not indiscriminately purged; they contribute to the allocation floor and cannot be reattached through ID recycling. The optimized baseline has no CARD_CUBE_TBL, so no speculative DELETE against that missing table was added.

Retirement is necessary because immutable save jobs may already be journaled before physical deletion. U1 acknowledges a no-op only for a known retired primary key; ADD_BANK does the same only for a known retired bank target; MESSENGER ignores retired owners/friends. Unknown missing state still fails. The worker must continue the rest of a retired primary's batch so another living account slot's bank is not lost. Source coordination cancels unsnapshotted dirty notifications and clears cached bank references after successful D1; published jobs retain FIFO/journal ownership and settle through these SQL rules. The serialization worker owns those C++ lifecycle changes and its corresponding tests.

Metadata tables must travel with a restored/moved database. Never clear the allocator or retirement tables as a journal recovery shortcut. Existing old journals referring to missing characters without a retirement record still fail closed and require investigation/restoration rather than automatic dropping.

## Validation and limits

Offline database regressions passed after final SQL changes; the final check count is reported by the runner. They verify initializer/canonical/migration equality, exact parameter/byte contracts, preservation behavior, retirement and transaction markers, allocator metadata mutation scope, deletion cleanup, profile hash and serial boundary models. The independently executed starter native suite passed 1331 checks for each of WorldServer and DatabaseServer roles. These are actual source writers/parsers plus source vital expressions, not SQL execution.

The native ODBC-wrapper suite is separately maintained by the source owner and build validator. Final consolidated build/test results are authoritative in the root validation report. No live SQL Server syntax/constraint/ODBC integration or online create/login/save/reload smoke test was possible here. Run the read-only probe, review migrations on a backed-up disposable copy, then explicitly run the provided SQL fixture only on an isolated disposable instance before deployment.

Fresh setup: reviewed initializer 1, canonical 2 if desired, login/DSN setup 3/4, then profile 7. Existing V5 target: maintenance window and backup, compatibility probe, either migration 5 or 6, then profile 7 only for absent rows. Preserve custom procedure/schema changes deliberately. The original initializer remains unsuitable as an upgrade.


## 2026-11-27 owner-approved ODBC transaction follow-up

The preceding results describe the historical repair validation. This follow-up records separately authorized diagnosis and a narrow source correction; it does not replace the earlier tree hash or assert a new validation of all nine projects.

The owner approved the original DatabaseServer save fix and restart, then explicitly requested: "Apply the fixes directly to the game source files so they'll be fully updated." Before editing, the owning `Source/Program/_Database/Query.cpp`, `Tests/Persistence/query_failure_tests.cpp`, this note and `REPAIR_VALIDATION.md` were copied with their original relative paths into `C:/Users/jenca/FlyffKit-source/parity/m4-skills/original-save-backups/20261127-101844`; `backup-manifest.json` records the original SHA256 values.

`CQuery::BeginTransaction` now selects `SQL_AUTOCOMMIT_OFF` and lets the ODBC driver begin its transaction with the first statement. The redundant explicit `BEGIN TRANSACTION` was removed. Connection-failure handling, failed-batch commit refusal, rollback and ambiguous-commit handling remain as implemented. The updated owning Query.cpp SHA256 is `19f0db0dcfcfe902d5ad69909f88747cd15f7a68d5e11620bde024f19ec329c4`, exactly matching the reviewed candidate source.

Actual original and patched CQuery implementations were compiled for Win32 against ODBC Driver 17 and connected with a temporary file DSN using Windows trusted authentication. Only connection-local `#m45_cquery_commit_probe` tables were mutated: the original wrapper observed value 10 inside a transaction at `@@TRANCOUNT=2`, reported successful ODBC commit, then read value 1 at count 0. The patched wrapper observed value 10 at count 1 and retained value 10 after successful commit at count 0. Both rejected an invalid statement and refused to commit the failed batch. No application table, procedure, registry DSN or credentials were changed by this probe. This demonstrates the specific transaction defect; it does not substitute for a complete online character-save/relogin smoke test.

The actual DatabaseServer project was built successfully as Release/Win32 in an isolated copy under FlyffKit-source `.test-temp`, with only Query.cpp changed among its 1440 copied source/resource inputs. Candidate DatabaseServer.exe is 3,944,960 bytes, SHA256 `d35b652881887f3f855b1116c5745f228d8f0a303c44c164c57211d7d7b2f1e8`. No original repair `Build`/`Run` executable was overwritten by this follow-up. Deployment/restart and live character persistence checks are tracked separately by the operator, not claimed here.

The owning ODBC fault suite now explicitly injects failed `AUTOCOMMIT_OFF`, checks that failed setup releases handles without SQL/commit/rollback, and rejects any explicit BEGIN during successful driver-owned transaction setup. Compiled against the updated owning source in an isolated Release-style Win32 build, all **306 checks passed**, with **257 handles allocated and 257 released**, and zero real database connections. The same updated tests compiled against the backed-up old Query.cpp failed at the new "begin selects manual-commit mode without explicit BEGIN TRANSACTION" assertion, confirming that the regression detects the original defect. The native runner was reproduced with explicit isolated `/Fo` and `/Fe` paths rather than invoking the original default-output build or its temporary-directory cleanup.

Review/build/actual-ODBC evidence is preserved in `C:/Users/jenca/Documents/Codex/2026-11-27/files-pasted-by-the-user-you/outputs/original-databaseserver-save-fix-20261127-101426/` (`build-manifest.json`, `actual-cquery-odbc-proof.json`, build logs and review ZIP). The post-edit fault logs, source diffs and hashes are in sibling `outputs/original-save-fix-source-regression-20261127/`. No files were deleted during this source follow-up.
