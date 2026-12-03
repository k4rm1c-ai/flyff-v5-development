# Original socket V2 cutover checkpoint (2026-12-04)

## Source and resources

- The Original `Neuz`, `WorldServer`, `CoreServer`, `DatabaseServer`, `Certifier`, `AccountServer`, `CacheServer`, and `LoginServer` normal project files now pair `__SOCKET_V2_LAYOUT` with `__SOCKET_V2_GAMEPLAY_READY` in their Release|Win32 definitions. Debug definitions are unchanged. The eight-card item layout therefore requires a coordinated new Release build and cannot be mixed with old Release binaries.
- `_Common/SocketPolicy172.h` and `_Common/SocketInsertion174.h` implement suit 4, one-hand weapon 4, two-hand right weapon 8, and shield 4. The client target window and World NPC piercing handler call the same policy. The current NPC-only upgrade session check is retained.
- The 20 V15 D/C/B/A weapon/shield card IDs 4552–4571 and their `IK3_SOCKETCARD2` item rows already exist in paired Original Client, Server, and Source resources. Each side has exactly 20 rows with the same identifiers. The `propItemEtc.inc` effect definitions are paired on all three sides. Gameplay effect and tooltip acceptance remain to be observed.

## Database evidence

- SQL target: `lpc:localhost\CIFRAPORTDEV`, `CHARACTER_01_DBF`. Game processes were absent before the migration. V1 table existed with zero rows; V2 table did not.
- A fresh `COPY_ONLY, CHECKSUM` backup passed `RESTORE VERIFYONLY` and was copied to `Database/Backups/CHARACTER_01_DBF_before_socket_v2_20261204_020752.bak`. Both copies had SHA-256 `04320B5AD4F0D8BF87581E312697390BC3E85657E1EAAD7E634EC8B1B221AE4C`.
- The pending V2 SQL script was rehearsed on a restored disposable clone. A synthetic four-card V1 row migrated with the original four IDs, zero values in card4–7, and schema version 2. The disposable clone was dropped after verification.
- The same V2 migration script then created `dbo.ITEM_SOCKET_V2_TBL` on Original `CHARACTER_01_DBF`. V1 and V2 each contain zero rows. V1 remains present; no old rows were deleted.

## Build and runtime gates

1. Complete the eight-card PK ground/drop/pickup codec and transaction bridge currently owned by the parallel PK work. Avoid an eight-card item entering a four-card route.
2. Run one coordinated normal Original Release|Win32 build for all eight projects after parallel source edits stop. Confirm all eight projects use both socket macros and the 88-slot inventory macro.
3. Install only the paired new binaries together. Confirm the V2 table exists before starting DatabaseServer. Do not start any old V1 DatabaseServer after eight-slot items are saved.
4. Test suit, one-hand weapon, two-hand weapon, and shield hole creation at the NPC; test card-type rejection, D through A insertion and effects, saved state after logout/relogin, bank/trade/drop/pickup, and both protected and unprotected failure behavior. Inspect SQL side rows and logs after each save.
5. Preserve the backup and the old V1 table until the connected save/recovery and transfer checks pass.

The normal Original `DatabaseServer` Release|Win32 project was rebuilt after the combined EXP+PK journal, inventory88, and socket V2 source edits. It passed with no compiler errors and produced `Run/Server/Resource/DatabaseServer.exe`, SHA-256 `6069C491BD4F436B3C171912EF69673766FA4948BF3604D5C176F15F6D6B798C` (4,017,664 bytes). It was not installed or started. The remaining seven-project coordinated build and connected gameplay acceptance have not yet run at this checkpoint.
