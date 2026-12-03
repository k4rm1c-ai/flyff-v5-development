# Original PK item drop connected QA

This checklist uses only the Original `FlyffOriginalV5` client and seven servers.
The player performs the game actions. The observer uses read-only process,
file-hash, log, and SQL checks. Do not create or edit character rows for this
test.

## Before world entry

1. Confirm the running WorldServer and DatabaseServer paths are under
   `C:\Users\jenca\FlyffOriginalV5\Server\Resource` and that their SHA256
   hashes match the final `Run\Server\Resource` binaries.
2. Run `PK_ORIGINAL_READONLY_SNAPSHOT181.sql` against only
   `.\CIFRAPORTDEV`, database `CHARACTER_01_DBF`. It rejects any other target.
3. Preserve the initial character level, EXP, revision, active EXP Box and PK
   rows. On 2026-12-04 before install, Karmic (player 4) was level 110, EXP 0,
   revision 0; there were no EXP Box events, PK ground rows, or save receipts.
4. Confirm the pre-migration backup under `Database\Backups` and the final
   SQL migration. Do not restore it during a normal test.

## Useful v5 item IDs

These are examples for identifying a dropped item; they do not imply the QA
character already owns them. The PK policy chooses an eligible item randomly.

| Type | Symbol | ID |
| --- | --- | ---: |
| Virtual Hand | `II_WEA_HAN_HAND` | 11 |
| Wooden Sword | `II_WEA_SWO_WOODEN` | 21 |
| Wooden Shield | `II_ARM_ARM_SHI_WOODEN` | 2000 |
| Power Dice 4 | `II_GEN_MAT_DIE_FOUR` | 3229 |
| Vision Stone quest item | `II_SYS_SYS_QUE_VISIONSTONE` | 6001 |
| Baby Basque cage | `II_PET_LOOT_BASQUE` | 30051 |

## Player action and expected evidence

1. Gain some EXP and note the displayed amount. A level 110 character with
   zero current EXP cannot demonstrate an EXP loss or an EXP Box amount.
2. Have another player kill the chaotic QA character in a PK-cost area. Note
   the victim, attacker, location, visible item, and time. The normal karma
   drop chance still determines whether a drop attempt occurs.
3. Revive once. The earned-EXP save, tagged death-loss save, and item-drop
   save must commit in that order. On a loss greater than zero, the EXP Box
   may coexist with the item drop at the original death site. At levels 1–10,
   the existing no-loss rule yields no positive EXP Box amount.
4. Before pickup, the SQL PK row should be `state=1` with the victim owner,
   item ID/serial, original world and position, and up to eight socket cards.
   The victim inventory should no longer contain that exact item only after
   the committed and retired item receipt. The item must be visible only to
   its authorized owner.
5. Pick up the item once. The same SQL row should become `state=2` with one
   claim ID and claimant. The item should appear once in inventory; a second
   pickup must not grant another copy.
6. Log out normally, re-enter, and check EXP, item, sockets and taskbar.
   Then perform a clean seven-server restart and re-enter. An unclaimed active
   item should recover from SQL; a claimed item should remain in inventory and
   not reappear on the ground.

The DatabaseServer writes `SaveAudit.jsonl` next to its executable. For each
fenced save, look for `sql_committed` or `sql_duplicate`, then
`journal_retired`, for the same player and save path. A pending `.fvs2` file
under `PendingSavesV2` means the transaction must be replayed or diagnosed;
do not clear it manually. Inspect `Server\error.log` and World error output
for `PK committed drop requires owner SQL reconciliation`,
`PK committed drop publication deferred`, or save-stale messages. Stop the
test and retain logs if any appear.

Use the same read-only SQL snapshot before death, after revival, after claim,
and after restart. Compare the rows and revisions; the query never changes
game state.
