# V15/V21 GM command transfer audit — 2026-12-03

This is a registry comparison against the current canonical Original source. It is not a gameplay certification or blanket permission to copy handlers. `gm-command-v15-v21-matrix-2026-12-03.csv` has each name, version, handler, registration line, declared authority, execution side, preprocessor guards, dependency group and current blocking evidence or review. `gm-command-v15-v21-audit.py` regenerates it from the three source trees and records source hashes in the JSON summary.

| Source registry | Distinct active names | Names absent in current v5 |
| --- | ---: | ---: |
| Current Original v5 | 134 | — |
| V15 | 212 | 122 |
| V21 | 235 | 142 |

The two donors share 73 names absent in v5. The union has 325 names because the current Original also has new project-specific commands. Of the remaining donor-only names, 12 are registered for general players rather than GM use. The broad static pass marks guarded and unguarded donor registrations for source review. “Unguarded” describes only the registration line; the handler and its dependent subsystem can still be conditional or absent from v5. The adjacent JSON summary is generated from the exact current source and contains the current category counts.

## Transfer policy

- Preserve v5’s authority model. V15/V21 `AUTH_GAMEMASTER2/3` values do not map by spelling to v5 roles. New administrative commands must be registered with an explicit v5 authority and checked by the existing dispatcher.
- Use v5’s player, database, item and movement APIs. Direct copying from the V21 `FLWSUser` or packet types is not valid in v5.
- Do not port general-player commands as GM commands merely because they appear in the same donor registry.
- Do not port commands for GuildCombat, housing, campus, election, arena, party-pocket, collector, pet-raising or roulette until the corresponding v5 system and persistence are established.
- Validate argument failures, lower-role denial, on-screen result, persistence and cross-server effects for every mutating command. `/sys` and `/aroundkill` have prior user-reported passes; that is not a pass for the other rows.

## Source-backed candidate decisions

| Donor command | Current v5 evidence | Decision |
| --- | --- | --- |
| V15 `/PushPower` | V5 has `CUserMng::AddPushPower`, player lookup and the matching client snapshot. | Ported as `/pushpower <online player>`, administrator-only, server side; WorldServer build passed; live QA pending. |
| V15 `/Kill` | V5 has `DoDie`, HP state, player lookup and authorization. | Ported as `/kill <online player>`, administrator-only, denying self and equal/higher staff; WorldServer build passed; live QA pending. |
| V21 `/changejob` | V5 has `AddChangeJob`, but that method only populates new skill slots; the scroll path has separate old-skill cleanup/refund logic. | Needs a v5-adapted conversion helper; direct donor copy risks retaining old skills. |
| V21 `/Mute` | No v5 player mute field or persistence. | Needs a new mute system and save/expiration policy. |
| V15/V21 `/RemoveBuff` | Donor alias `/rb` collides with the user-requested Rebuff command; v5 also lacks the donor `RemoveAllBuff` API. | Do not copy the alias or handler. A future debuff command needs its own name and buff-state implementation. |
| V21 `/DisplayAggro` | No matching v5 player display-aggro field. | Blocked pending that client/server feature. |
| V15 `/SaveAll` | Donor invokes an old direct save interface. | Blocked until it can use the current fenced ordinary-save path and recovery gate. |
| V21 `/ReloadConstant` | V5 loads `Constant.inc` at startup but has no cross-server reload packet. | Requires a paired reload contract, not a standalone handler copy. |
| V21 `/ItemLevel`, `/PetLevel`, `/RefineCollector` | Donor depends on later inventory/pet/collector APIs. | Blocked pending subsystem-specific port. |
| V15/V21 GuildCombat, housing, campus, election, roulette and arena commands | Corresponding runtime managers and persistence are not established in v5. | Grouped as later-system commands in the CSV; no direct port. |

The matrix records the remaining names with their donor registration and dependency group. Its groups are a review queue, not proof that every command in a group is inapplicable.

The user’s new `/sulvl`, `/sujob`, `/sujoblvl`, `/rb`, and `/rball` are owned by the separate command implementation. Their current registrations are included when the matrix is regenerated; their build and gameplay evidence belongs to that implementation.

## Original transfer update — 2026-12-04

- `/saveall` now has a v5 WorldServer handler registered at `AUTH_ADMINISTRATOR`. It enumerates active online players under the existing world lock and sends each through the same four-argument `g_dpDBClient.SavePlayer(..., FALSE)` ordinary-save path as `/save all`. It rejects extra arguments and reports the number of save requests sent. It does not claim SQL commits; the database save journal supplies that evidence. This supersedes the earlier blocked `/SaveAll` row above for the adapted v5 implementation.
- `/kill` and `/pushpower` remain the earlier ported administrative commands; `/sys` and `/aroundkill` retain their separate user-reported passes.
- Donor `/changejob` remains excluded because the v5 scroll path has different skill cleanup and refund rules. `/Mute`, `/RemoveBuff`, `/DisplayAggro`, `/ReloadConstant`, pet/collector, GuildCombat, housing, campus, election, roulette, and arena commands still require owning systems or persistence. Client-only `/CommercialElem` is not transferred because the current upgrade policy requires an NPC session.
- The source registration and handler are present; the coordinated Original WorldServer build and live authority/save-journal check have not run yet. The CSV/JSON matrix has been regenerated after this transfer and should be regenerated again if registrations change before final source freeze.
