# Socket and inventory Git transfer manifest

Copy from `C:/Users/jenca/FlyffOriginalV5` to the matching paths in
`C:/Users/jenca/Documents/Codex/flyff-v5-development`. This is a file
manifest; it does not include QA executables, restored databases, or local
diagnostic exports.

## GameSource

- `Source/Program/_Common/Item.cpp` → `GameSource/Program/_Common/Item.cpp`
- `Source/Program/_Common/Item.h` → `GameSource/Program/_Common/Item.h`
- `Source/Program/_Common/Mover.cpp` → `GameSource/Program/_Common/Mover.cpp`
- `Source/Program/_Common/ProjectCmn.h` → `GameSource/Program/_Common/ProjectCmn.h`
- `Source/Program/_Common/SocketEffects173.h` → `GameSource/Program/_Common/SocketEffects173.h`
- `Source/Program/_Common/ObjSerialize.cpp` → `GameSource/Program/_Common/ObjSerialize.cpp`
- `Source/Program/_Network/Objects/Obj.h` → `GameSource/Program/_Network/Objects/Obj.h`
- `Source/Program/_Network2/Objects/Obj.h` → `GameSource/Program/_Network2/Objects/Obj.h`
- `Source/Program/_Database/DbManager.cpp` → `GameSource/Program/_Database/DbManager.cpp`
- `Source/Program/_Database/DbManagerFun.cpp` → `GameSource/Program/_Database/DbManagerFun.cpp`
- `Source/Program/_Database/NewDbManager.cpp` → `GameSource/Program/_Database/NewDbManager.cpp`
- `Source/Program/_Database/SocketPersistence129.h` → `GameSource/Program/_Database/SocketPersistence129.h`
- `Source/Program/_Database/SocketPersistence172.h` → `GameSource/Program/_Database/SocketPersistence172.h`
- `Source/docs/integration/weapon-socket-original-transfer-2026-12-03.md` → `GameSource/docs/integration/weapon-socket-original-transfer-2026-12-03.md`
- `Source/docs/integration/inventory-88-transfer.md` → `GameSource/docs/integration/inventory-88-transfer.md`
- `Source/docs/integration/inventory-88-qa-plan.md` → `GameSource/docs/integration/inventory-88-qa-plan.md`

`Mover.cpp` and `DbManager.cpp` are shared with the Exp Box transfer. Copy
only after that worker's changes are stable, and stage the combined files
with both feature owners' review. Do not overwrite a newer Git checkout copy
without comparing it.

## Database and tools

- `Database/PendingMigrations/ITEM_SOCKET_V1_CANDIDATE.sql`
- `Database/PendingMigrations/ITEM_SOCKET_V2_CANDIDATE.sql`
- `Database/PendingMigrations/INVENTORY_88_PROCEDURE_CUTOVER.sql`
- `scripts/inventory88/migrate_inventory88.py`
- `scripts/inventory88/test_migrate_inventory88.py`
- `scripts/inventory88/Invoke-Inventory88Migration.ps1`

Map these to the checkout's database migration and tool folders by existing
convention. Keep all migration scripts unapplied to the live database.
