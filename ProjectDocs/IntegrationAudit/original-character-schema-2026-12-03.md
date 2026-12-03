# Original character database schema checkpoint

On 2026-12-03, with all seven game servers and Neuz stopped, the additive migration in `Database/PendingMigrations/FINAL_CHARACTER_SCHEMA_CANDIDATE.sql` was applied to `CHARACTER_01_DBF` on `CIFRAPORTDEV`. The migration had first completed twice against a restored QA database. The live command exited successfully; its output is retained in `Database/Diagnostics/final-character-schema-apply-20261203.log`.

Before applying it, a fresh `COPY_ONLY` SQL backup with `CHECKSUM` was taken in the instance backup directory. `RESTORE VERIFYONLY` succeeded. A hash-identical copy is retained at `Database/Backups/CHARACTER_01_DBF_before_final_schema_20261203_2300.bak` (7,917,568 bytes; SHA-256 `3C02C4F6BE33795F9C34DD8A6B1DC438A625F313E9C70A5E0A1243CD627D0C6D`).

Read-only postchecks confirmed the target database name, all four existing `CHARACTER_TBL` rows, four initialized `EXP_BOX_STATE_V1` rows, `SAVE_IDEMPOTENCY_V2`, and `SAVE_ID_BEGIN_V2`. The Original launcher now checks required save and EXP Box schema objects before starting servers; `-PreflightOnly` passed after the migration.

This checkpoint verifies schema installation and data preservation, not FVS2 interruption/replay recovery or live EXP Box behavior. Those gates remain open.

## Save guard signature correction

The Original FVS2 save builder calls `EXP_BOX_SAVE_GUARD_V1` with four arguments. A later clone fixture exposed that the installed procedure accepted only three. Before any servers were started, a second `COPY_ONLY CHECKSUM` backup was made and passed `RESTORE VERIFYONLY`: `Database/Backups/CHARACTER_01_DBF_before_exp_guard_20261203_233607.bak` (7,983,104 bytes; SHA-256 `E56498AA76043F4A7ABE7EC0E30649EF0B0E006C27815757D188AC68CDFE8C8B`). The focused `EXP_BOX_SAVE_GUARD_REPLAY_V2.sql` was tested on `FV5ORIG_MIGRATION_QA`, then applied to live `CHARACTER_01_DBF`. Postcheck found four procedure parameters, four existing characters, and four EXP Box rows. The Original launcher preflight now rejects the old three-argument signature. This fixes the installed procedure contract; connected ordinary-save and interruption tests remain outstanding.
