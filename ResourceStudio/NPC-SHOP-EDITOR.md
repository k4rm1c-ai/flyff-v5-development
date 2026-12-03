# NPC shop editor — Original Studio

The Grouped Resources page shows each `AddVenderItem`/`AddVendorItem` row from the paired `character.inc` and `character-school.inc` files. Open an NPC shop row to change one named field and save a review draft. The game files are not changed.

| Field | Meaning | Validation |
| --- | --- | --- |
| Shop tab | One of the NPC's four vendor tabs | 0–3 |
| Item category | `IK3_*` kind from `defineItemkind.h`; it is not an exact item ID | Existing kind symbol |
| Job filter | Exact item job ID; `-1` permits all jobs | Integer at least -1 |
| Minimum/maximum rarity index | Range used by the native vendor generator | 0–399, maximum at least minimum |
| Stored legacy total | The loader stores this value, but the current generator does not use it | Shown read only |

For example, Boboku's first row selects `IK3_SWD`, job `1`, rarity indices `15–27` on tab `0`. A draft changing the maximum to `28` writes paired Client and Server native review copies plus `npcs.json` and `review.json` under `ResourceStudio/Drafts/OriginalFinal/GroupedNpcShops`. Source hashes, the item-kind symbol, field range, paired equality, and exact no-op regeneration are checked before the draft is accepted. A saved draft still needs a native loader and gameplay check before promotion.
