# Resource content follow-up repairs

All four actionable resource findings are repaired in both `repair/Run/Client` and `repair/Run/Server/Resource`. No services were started and no source IDs were arbitrarily renumbered.

| Files | Final change | Evidence and behavior |
|---|---|---|
| defineObj.h | Removed the earlier duplicate assignment of MI_DU_DKROACHFL4 to 706; retained its existing effective value 718. The old line now reserves 706 in a comment. | CScript stores definitions with SetAt, so the final declaration was effective. DuDaDk.rgn lines 28–30 have version-2 controller monster-respawn arrays `[718,0,0]` (tokens 58–60, matching worldfile.cpp:1027–1028). Neighboring IDs 716/717 remain untouched. The active Blue RoachQueen property, model, drops and quest continue using the same symbol at 718. |
| propQuest.inc | Corrected QUEST_12's SetCharacter argument from MaFl_Paul to MaFL_Paul. | The character.inc block already uses MaFL_Paul. WdMadrigal.dyo contains character key `MaFL_Paul` and dialog filename `MaFl_Paul.txt`; that dialog implements QUEST_12. The initial audit's “missing NPC” was specifically a case mismatch. No quest was disabled, no NPC invented, and character.inc remains byte-identical to baseline. |
| propItem.txt | Set II_RID_AFU_ACC_SPEED rarity and dwShopAble to 1 instead of `=`. | It is the sole IK3_ACCEL item. Three station shops already request IK3_ACCEL rarity 1..1. `=` becomes the -1 default sentinel and GenerateVendorItem excludes dwShopAble=-1, so both fields need explicit values. The existing cost 80, stack limit 99, item ID and behavior remain unchanged; each station now has the existing accelerator as an eligible stock candidate. |
| jobItem.inc | Converted the obsolete outer-commented tail after the live Vagrant block into individual line comments. | Nested block comments had leaked obsolete IDs into the scanner. The first 76 lines, including live Vagrant starting equipment and consumables, are unchanged. All obsolete non-Vagrant definitions remain present as comments and inactive. |

The repeated quest category 1995 is already identical title-only metadata and the 13 stale model catalog entries are not active gameplay references. They were not arbitrarily deleted. The intentional MAX_HUMAN_PARTS conditional remains unchanged.

## Validation

- `python repair/Tests/check_resource_followups.py`: passed. Checks four synchronized files; all three controller monster target arrays; the Paul character/world/dialog/quest relationship; one eligible accelerator item for all three declared shops; and the exact live starting gear/consumable count (10 references, nine distinct items).
- `python repair/Tests/check_resources.py`: passed after the content edits. All 34 packs/100 contents and 130 event drops validate; 327 mover blocks fit the 128-entry capacity (highest combined 75).
- Both copies of every changed file are byte-identical. Original encodings, CRLF counts and non-ASCII character sequences are preserved. character.inc is byte-identical to the untouched extracted copy.
- Scanned all five shipped binary DYO files for little-endian DWORD 706 and 718: neither value appears. This is supplemental absence evidence, not a complete binary world parser. Actual target selection is supported by the parsed dungeon controller resource and existing last-definition semantics.

The new test runner is shipped under `repair/Tests/check_resource_followups.py` and accepts an optional candidate root. The baseline deployment audit remains unchanged; `work/followup-deployment-resources.json` records the post-repair rerun.

## Remaining limits

These are data-consistency corrections, not a live quest or shop playthrough. No game process, database service or client session was launched. Existing databases and third-party world files were not inspected; they may contain historical numeric 706 references outside this package. Slot 706 is reserved rather than assigned an invented monster. The new stock exposure uses the existing accelerator's defined price and behavior; it should receive an in-game economy check before release. Native production resource-parser execution and quest completion remain deployment acceptance tasks.
