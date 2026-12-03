# FlyFF v5 database files

This folder records database scripts beside the Original game source. The scripts under `Templates` are the sanitized baseline templates from the Git project. The four files under `PendingMigrations` are candidate inputs for the newer save and EXP Box work. **Copying them here did not execute any SQL or change a live database.**

## Current Original database

The Original character DSN `v5orig_character01` points to `CHARACTER_01_DBF` on `lpc:localhost\CIFRAPORTDEV`. A read-only check on 2026-12-03 found `CHARACTER_STR`, but none of these newer objects: `SAVE_IDEMPOTENCY_V2`, `SAVE_ID_BEGIN_V2`, `EXP_BOX_STATE_V1`, `EXP_BOX_EVENT_V1`, `EXP_BOX_APPLIED_V1`, `EXP_BOX_SAVE_GUARD_V1`, `EXP_BOX_SAVE_ADVANCE_V1`, or `EXP_BOX_APPLY_V2`.

The copied QA database `FV5ISO187_CHR` on `FLYFFV5DEV` has the save-ID table and procedure and the EXP Box tables and procedures. Its `CHARACTER_STR` definition differs from the Original definition. This is a schema and procedure difference, not just missing data.

## Pending migrations

| File | Purpose | Current status |
| --- | --- | --- |
| `SAVE_ID_BEGIN_V2.sql` | Save UUID and owner/revision idempotency table and procedure | Tested on copied SQL; requires paired WorldServer/DatabaseServer FVS2 validation before Original use. |
| `EXP_BOX_STATE_TABLES.sql` | Owner EXP state, event, and replay tables | Original design contract says disposable database only; do not apply as a standalone live migration. |
| `EXP_BOX_SAVE_PROCS.sql` | EXP save guard and revision advance procedures | Requires the exact tables, seeded owner rows, and matching save transaction. |
| `EXP_BOX_APPLY_V2.sql` | Tagged death/claim apply procedure | Candidate for copied validation; tagged job activation remains off. |

The four historical files are source artifacts, **not an ordered deployment script**. In particular, `EXP_BOX_STATE_TABLES.sql` has plain `CREATE TABLE` statements. Do not run those files directly against `CHARACTER_01_DBF`.

`FINAL_CHARACTER_SCHEMA_CANDIDATE.sql` reconciles the four contracts with the exact current Original `CHARACTER_STR` procedure, adding an EXP state row to the new-character transaction and seeding existing characters from their current EXP. It requires an explicit SQLCMD `TargetDatabase` value and checks the current procedure definition before changing anything. It was run twice on a separate restored copy of the Original character database; both runs passed with four matching state rows and all eight required objects. A wrong-target test failed closed. The live `CHARACTER_01_DBF` still has zero new objects and the same procedure hash. See `Diagnostics/migration-evidence.json`.

This is a **candidate schema migration**, not permission to change live SQL. It still needs integrated server save/replay and recovery validation on the restored copy before promotion.

## Promotion gate

1. Take and verify a fresh backup of each Original database affected by the release; record object definitions and current character rows.
2. Reconcile the exact current copied SQL definitions with these source files. Build a transaction-aware, idempotent migration for the Original schema, including state rows for every existing character. Do not hard-code copied QA player IDs.
3. Apply and test the migration on a restored copy of the Original databases. Verify ordinary save, logout/rejoin, replay, rollback, and two-client behavior with matching WorldServer and DatabaseServer binaries.
4. Only after copied recovery and gameplay checks pass, schedule a coordinated Original server/database switch with a tested rollback path. Existing Original server binaries and SQL remain in use until that gate closes.

The newer B239 server pair is currently restricted to `FV5ISO187_CHR`; it cannot be installed in the Original runtime by merely running these SQL files.
