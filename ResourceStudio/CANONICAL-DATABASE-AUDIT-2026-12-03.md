# Database promotion audit — 2026-12-03

Read-only review of the original `Database/` folder, staged SQL, and dated copied-database evidence. **No SQL query or migration was executed for this audit.** The clone evidence below describes its state when those tests ran; current installed objects were not re-queried.

## Baseline and copied-database evidence

| Contract | Source and dated evidence | Promotion status |
| --- | --- | --- |
| Original v5 setup | `Database/1.DBSetup.sql` has four `DROP DATABASE` statements at lines 28, 31, 34, 37, then `CREATE DATABASE` at 41, 95, 149, 203. `Database/README.md` explicitly restricts it to a fresh disposable installation. | **Never use as an update** to existing player data. |
| Existing-v5 compatibility | `Database/5.Apply-Character-Save-Fix.sql` and `6.Apply-V5-Database-Compatibility.sql` are byte-identical (SHA-256 `C28CA73ED2E0A026B293B4022C6A346217A34D0754E0AEC49242DDC095596976`). `Database/README.md` says apply one, then optional minimal starter profile 7 and messenger unique-index fix 8 under their own conditions. | Keep one canonical migration plus a compatibility alias or explanatory note. Verify target schema and backup first. |
| Save identity V2 | `SavePair179/SAVE_ID_BEGIN_V2.sql:3-16` creates `SAVE_IDEMPOTENCY_V2` and a procedure requiring the caller's transaction. `SaveSql182/README.md` reports the table/procedure and unique keys on the named character clone, with rollback and post-commit retry fixture passes. | Clone-only test evidence; full character/bank SQL batch, journal replay, rejoin and activation remain gated. |
| Exp Box | `ExpBoxBackend131/backend_contract.sql:3-21` defines state/event/applied tables; `ExpBoxClaim175/claim_apply_v2.sql` and related guard complete its candidate contract. `ExpBoxClaim175/CLONE-SQL-TEST.md` reports five objects installed only in `FV5ISO175_13427826_CHR`; direct claim/replay fixture passed and test rows rolled back. | Do not infer live presence or gameplay readiness. Coordinate with the unified save protocol before promotion. |
| Weapon/shield sockets | `WeaponSockets172/socket_schema_v2_candidate.sql:5-38` requires an existing V1 table and migrates its rows to eight-card V2. `WeaponSockets172/CLONE-SQL-175.md` reports neither V1 nor V2 existed on the restored character clone; synthetic V1→V2 fixture passed and rolled back. | No installed socket table in that dated clone baseline. Need source codec and database cutover test; do not run the V2 script directly on the current V1-absent clone. |
| PK ground events | `PkGroundDB167/pk_ground_schema_v1.sql` is a staged event/claim/expiry contract with socket payload fields. Multiple older `PkGroundDB16x` copies exist. | Select one final schema only after the shared PK/Exp Box save journal and item ownership tests pass. |
| 88-slot inventory | `B231Inventory88` contains a disabled transformer and tests, but no SQL migration script. `Inventory88_Audit_2026-12-03.md:9-25` identifies persisted equipment-index relocation, fixed C++ buffers, and the 11,999-byte SQL cap. | Requires a measured payload bound, paired binary change, disposable data transform and save/rejoin; no SQL-only shortcut. |

The copied runtime's DSN profile is `FullDbClone175/RuntimeBase` and must stay distinct from the original database. Its files and the reports above do **not** prove that every staged procedure remains installed today. A future Database Center health check should connect read-only to the explicitly selected copied instance and compare object definitions/hashes against a versioned manifest before any migration plan is marked ready.

## Proposed promotion order

1. Freeze the intended source/resource candidate and its database profile; take a verified independent backup of the target clone. Record SQL instance, four database names, schema hashes, and applied migrations without secrets.
2. Compare baseline `CHARACTER_STR`, inventory, bank, messenger, and character-create contracts against the chosen binaries. For a fresh disposable instance, use reviewed initialization; for an existing clone, use one compatibility migration (5 **or** 6), followed by the guarded messenger index migration 8 if absent. Never apply script 1 to an occupied database.
3. Promote save identity only with the matching DatabaseServer transaction and FVS2 journal protocol. Re-run full save, retry, failure, rejoin and rollback tests; keep activation disabled until those pass.
4. Add Exp Box state/event/applied/guard only with the same ordered save transaction and tested death/claim lifecycle. Retest replay and player-visible ownership.
5. Promote socket V1/V2 only after deciding how an empty current socket state is initialized, proving inventory/bank codec parity and eight-card save/reload. Keep V1 authoritative until cutover checks pass.
6. Migrate 88-slot records after the C++ buffers, packet bounds and SQL length contract are updated and measured. Preserve every existing equipped item while relocating legacy equipment indices.
7. Add PK ground-event ownership only after the shared save protocol, pickup/expiry, and socket-bearing item payload are stable. Run the final combined multiplayer/save/failure test before normal-runtime activation.

This is a dependency order, **not** a ready-to-run SQL script. Several components remain isolated candidates with no combined release test.

## Git-safe database files

- Keep `Database/3.Create-Logins.sql` out of the repository until its password assignments are replaced by a parameterized example. It contains credential syntax at lines 5–9, 33 and 37; no values are reproduced here.
- Review `Database/1.DBSetup.sql` before staging: it has credential-related procedure text and destructive database drops. The detected lines include 512, 808–844, 919, 1014, 1043 and 1143; a keyword flag is not proof of a live secret.
- Store SQL login names, DSN names and target instance in an example config; inject passwords locally at install time. Exclude actual `.ini`, `.env`, backups, `.mdf` and `.ldf` files. No source file should contain a machine-specific SQL instance or private password.
- Track one canonical migration per contract, a hash manifest, preflight assertions, rollback notes, and read-only verification queries. Keep duplicate experimental SQL copies as evidence outside the promoted migration directory.
