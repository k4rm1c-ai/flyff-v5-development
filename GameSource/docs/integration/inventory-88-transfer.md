# Inventory 88 transfer state

The Original source now enables `__INVENTORY_88_SLOTS` in all eight normal
`Release|Win32` projects. The live character database now uses the 88+26
layout, and the launcher verifies it. Installed Original binaries still use
the legacy 42+26 layout. Do not start the installed runtime until the
coordinated 88-slot binary installation is complete.

## Verified preparation

- `scripts/inventory88/migrate_inventory88.py` maps legacy bag slots 0–41
  unchanged and equipment slots 42–67 to 88–113. It creates bag slots 42–87.
  The first preparation incorrectly assumed 18 equipment positions; the
  compiled Original uses 26, and all four existing SQL rows have 68 entries.
- `scripts/inventory88/test_migrate_inventory88.py` passes four conversion
  tests, including equipment remapping, malformed records, shuffled slots,
  and maximum valid index-string length.
- `INVENTORY_TBL.m_apIndex` is `varchar(500)` and `m_dwObjIndex` is
  `varchar(512)`; the 114-entry strings fit when values are constrained to
  valid slot indices or `-1`. The saved `m_adwEquipment` values are visual
  item IDs in this build and are deliberately unchanged by slot migration.
- `scripts/inventory88/Invoke-Inventory88Migration.ps1` accepts restored
  `INV88_QA_` databases and a guarded Original cutover. It adds
  `inventory_format_version`, keeps a
  complete V1 inventory snapshot table, and converts all rows atomically.
  On restored `INV88_QA_20261203`, all four rows migrated to version 2, all
  equipment display IDs remained identical, and an independent Python
  converter matched every resulting inventory/index/object-index string.
- `Database/PendingMigrations/INVENTORY_88_PROCEDURE_CUTOVER.sql` passed on
  that restored clone. It snapshots the existing `CHARACTER_STR` definition,
  raises the inventory argument limit from 11,999 to 32,767 bytes, requires
  version 2 for U1 saves, and sets new inventory rows to version 2.
- The active bounded FVS2 read and save buffers in `DbManagerFun.cpp` and
  `DbManager.cpp` and five legacy buffers in `NewDbManager.cpp` now hold 32,768
  bytes.
- Isolated Release Win32 builds with `__INVENTORY_88_SLOTS` passed for
  DatabaseServer, CoreServer, WorldServer, and Neuz. Their outputs are under
  `Build/Inventory88QA`; the installed `Server/Resource/DatabaseServer.exe`
  was not replaced. The normal `Run/Server/Resource/DatabaseServer.exe`
  was rebuilt with 42 slots after an initial test-project output collision;
  its post-rebuild SHA-256 is
  `E5CE278F32651AF5E5D4E143D1D5A2EA8D69F1DFFCFF885AC160969D363A3764`.

## Required for activation

### 2026-12-04 Original source cutover preparation

- All eight normal projects now carry the same 88-slot compile definition.
  XML checks passed; these projects have not yet received a final coordinated
  build after this change.
- The Original launcher checks that every inventory row is format version 2
  and that `CHARACTER_STR` has the 32,767-byte bound and version guard. It also
  requires `Server/inventory88-activation.json` with matching SHA-256 hashes
  for all seven installed servers and Neuz. The file is absent until final
  installation, so the installed legacy binaries cannot start via this launcher.
- `scripts/inventory88/Invoke-FinalOriginalBuildInstall.ps1` audits all eight
  normal Release Win32 profiles, builds them only into their normal `Run`
  outputs, fingerprints source, backs up all eight installed binaries, verifies
  each copied hash, writes the activation manifest, and checks launcher
  preflight. It restores the backed-up binaries if installation fails. Its
  read-only `-AuditOnly` mode passed; `-BuildOnly` and `-Install` have not run.
- The controlled migration script now accepts the exact Original character
  database only with `-OriginalCutover` and a new absolute backup path. It
  refuses a running Original game process, creates a `COPY_ONLY, CHECKSUM`
  backup in SQL Server's writable backup directory, runs `RESTORE VERIFYONLY`,
  copies it to the requested Original backup path, checks both SHA-256 values,
  and then converts the rows in one transaction.
- Precutover read-only checks showed four legacy inventory rows and no version
  column. `CHARACTER_STR` had the required old bound and insertion marker.
  Its header has one space after `CREATE`, so the cutover SQL now accepts that
  exact header as well as the older three-space QA fixture. A read-only
  transformation check of the live procedure passed.
- A fresh `INV88_QA_20261204` clone restored from the verified Original
  pre-socket backup passed the row migration and procedure cutover: four
  version-2 rows, equipment strings unchanged, and 68-to-114 vector lengths.
- On 2026-12-04, with no game servers or Neuz processes running, the same
  controlled migration ran on live `CHARACTER_01_DBF`. The new `COPY_ONLY`
  backup passed `CHECKSUM` and `RESTORE VERIFYONLY`; its hash-identical copy is
  `Database/Backups/CHARACTER_01_DBF_before_inventory88_20261204.bak`, SHA-256
  `C6EE2862F004246C3C966C94EE5FFA9A79EC1E11F0DBB5AFA6B92390A0CEDDA1`.
  The procedure cutover passed. An independent postcheck matched every old
  item record and slot reference against the remapped row, preserved all four
  equipment strings, and confirmed four version-2 rows. Item-record counts
  are 4, 13, 9, and 16. Original launcher `-PreflightOnly -NoClient` passed.
  No runtime binary has been installed or started after this migration.
- `DBConvert.cpp` and `NewDbManager.cpp` contain optional, disabled legacy
  maintenance writers with unbounded string concatenation. An 88-slot build
  that enables those maintenance macros now fails compilation instead of
  allowing an oversized maintenance save. The normal FVS2 save path already
  uses bounded buffers.

### Final coordinated steps

1. Review all remaining inventory readers and maintenance paths for slot
   bounds, especially `NewDbManager.cpp` and `DBConvert.cpp`. The old
   maintenance writers still use legacy concatenation and need a full-bag
   bound check under the 88-slot build.
2. The client inventory control derives its scrollbar range from
   `m_dwIndexNum`, so it should expose 88 bag positions without new artwork;
   verify scrolling and drag, equip, shop, bank and trade at boundary slots.
3. Build the remaining server components with the switch enabled together,
   then run a coordinated isolated runtime. On the restored database, test
   old character join, slots 41/42/87/88/113,
   save, logout, rejoin, full bag, and item preservation. Confirm all save
   statements remain within the 65,535-byte FVS2 journal limit.
4. Only then take a fresh Original DB backup, migrate live rows, install the
   coordinated binaries, and run a second character save/re-entry test.

Changing only `MAX_INVENTORY` would reinterpret equipped items as bag items.
The disabled switch preserves current saves until the full migration passes.
