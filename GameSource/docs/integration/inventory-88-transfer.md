# Inventory 88 transfer state

The Original source contains a **disabled** `__INVENTORY_88_SLOTS` build switch
in all three `MAX_INVENTORY` definitions. Normal builds still use 42 bag slots.
Do not enable the switch or run the converter against the live character
database yet.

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
- `scripts/inventory88/Invoke-Inventory88Migration.ps1` accepts only a
  restored `INV88_QA_` database. It adds `inventory_format_version`, keeps a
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
  bytes. DatabaseServer Release Win32 builds with the normal 42-slot switch.
- Isolated Release Win32 builds with `__INVENTORY_88_SLOTS` passed for
  DatabaseServer, CoreServer, WorldServer, and Neuz. Their outputs are under
  `Build/Inventory88QA`; the installed `Server/Resource/DatabaseServer.exe`
  was not replaced. The normal `Run/Server/Resource/DatabaseServer.exe`
  was rebuilt with 42 slots after an initial test-project output collision;
  its post-rebuild SHA-256 is
  `E5CE278F32651AF5E5D4E143D1D5A2EA8D69F1DFFCFF885AC160969D363A3764`.

## Required for activation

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
