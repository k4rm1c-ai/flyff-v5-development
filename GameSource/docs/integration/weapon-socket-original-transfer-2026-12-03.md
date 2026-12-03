# Weapon and shield sockets: Original transfer checkpoint

The Original client and server already contain the 20 V15 D–A weapon/shield card definitions (IDs 4552–4571), item rows, and five matching icon files. A paired read-only audit found 20 client definitions, no missing server definitions, and no missing icons. The older pending-feature table saying the cards are absent is stale.

This checkpoint transferred two active safety fixes from the B172/B173 socket work into Original `_Common`: `CMover::UpdateItem` now bounds socket-count increments and card indexes, and `CItemElem::GetPiercingAvail` uses atomic, validated effect accumulation. WorldServer and Neuz Release Win32 builds passed after the edits. The common mover source also retains the separate EXP Box death hooks from the concurrent transfer.

The B129 V1 socket side-table loader and saver are now integrated into the current Original FVS2 `DbManager.cpp`. Join holds the snapshot lock across legacy item loading and side-row attachment; save appends socket rows in the same journaled transaction before the final EXP/save-fence statement. The transaction acquires the same SQL lock. DatabaseServer Release Win32 built successfully. This binary was **not installed**, because the Original live database has no V1 socket table yet. The helper, migration and integrated path still need connected save/rejoin verification on a restored DB.

The eight-slot item layout and marked wire codec are present behind `__SOCKET_V2_LAYOUT`, which remains undefined in normal builds. The V2 persistence helper is selected only under that macro. No active ABI/wire change has been made.

The donor V1 and V2 table definitions are preserved as `Database/PendingMigrations/ITEM_SOCKET_V1_CANDIDATE.sql` and `ITEM_SOCKET_V2_CANDIDATE.sql`; neither was applied to the Original database. The V2 script requires a V1 source table.

## Cutover work still required

The Original live database has no socket table. The pending V1 and V2 migrations were run on restored database `SOCKET_FVS2_QA_20261203` after the final character schema migration: four character rows and four EXP state rows remained, and both socket tables were created. A test four-card V1 row was written inside a SQL transaction and read back with its last card; rollback removed it. This proves the additive schema and basic SQL transaction behavior, but not C++ save/join or journal replay. Next, run the built DatabaseServer against a restored clone and validate old-item save/rejoin, then migrate live Original with a fresh backup and install the binary. For eight slots, coordinate the item layout and wire codec across Neuz, WorldServer, CoreServer and DatabaseServer, and update all item transfer paths, including PK ground/drop payloads, bank, trade, and pickup. Only after those checks can the B175 NPC hole and card-insertion feature guard be enabled for 1H=4, 2H=8, shield=4.

The active game still supports the legacy four-slot suit path. This checkpoint is not evidence that weapon or shield sockets are playable yet.
