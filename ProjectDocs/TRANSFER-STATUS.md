# Original V5 transfer status

Updated 2026-12-03. `C:\Users\jenca\FlyffOriginalV5` is the canonical game tree. A source build is evidence of compatibility, not gameplay acceptance. This file distinguishes source present, installed binary, database state, and live validation.

| Area | Current Original state | Remaining acceptance gate |
| --- | --- | --- |
| Core gameplay, chat, Messenger, inspection, pets, fashion | Earlier consolidated Client/Server/Source resources are installed. The user passed world entry, save/re-entry, chat, Messenger, Inspect Equipment, Baby pet behavior, and Baseball Set in the Original test. | Additional fashion boxes, rides, pet family icons and hide menu need broad item-by-item QA. |
| Resizable Neuz | Native corner resize and minimize/maximize/close controls are in Original source and installed Neuz; Release build passed. | Drag resize, maximize/restore, minimize/restore, and inspect game HUD at several sizes. |
| GM commands | `/sulvl`, `/sujob`, `/sujoblvl`, `/rb`, `/rball`, `/kill`, `/pushpower` transferred; Core/World Release builds passed and are installed. V15/V21 command matrix records other candidates. | Live authority, matching, feedback and rebuff checks; review remaining applicable donor commands individually. |
| Save schema | Original `CHARACTER_01_DBF` migration applied after `COPY_ONLY CHECKSUM` backup and `RESTORE VERIFYONLY`; four characters preserved. Startup preflight checks SQL objects and resource parity. | FVS2 interrupted-save/replay recovery and broader gameplay save check. |
| Resource Studio | Five centers and eight grouped JSON resource domains exist in Git. Forty native files had byte-identical regeneration in the recorded baseline. | Expand semantic coverage to remaining resource types, verify supported edits generate paired runtime files, and final restore test. |
| 88 inventory slots | Disabled compatibility preparation and offline converter exist in Original. Live game still uses 42 slots. | Coordinate equipment indices, versioned SQL/save conversion, packets, 88-slot client view, legacy restore and re-entry QA before activation. |
| 1H/2H/shield piercing and D–A cards | All 20 V15 D–A card rows and their referenced icon assets already exist. Socket bounds/effects and V1 save/load source are transferred; World/Neuz/DatabaseServer builds passed. DatabaseServer source build is **not installed**. | Restore-clone connected save/rejoin/replay, live V1 migration, v2 wire and item-transfer path, then enable 1H=4, 2H=8, shield=4. |
| Exp Box | Death site and actual EXP-loss capture are in Original source; claim gate remains off. | Tagged durable save, owner-only box object and claim, SQL replay, build and in-game death/claim/rejoin tests. |
| NPC upgrades, scrolls, job change, level down | Core implementation transferred and built; exact B155 save/protection and B148 job skill fix present. | Server-side NPC session enforcement and targeted gameplay/save QA. |
| PK all-item drop and party/nearby voice | Candidate work exists, not fully enabled in Original runtime. | Durable ground drop/claim and FVS2 ownership; authenticated voice capture/relay/playback and two-client QA. |
| Moon events | Blue Moon twice and Super Moon once per 24 hours, random 1–2-hour duration, GM controls, 2x/3x rates are in Original source. | Live schedule, timer, visual and reward QA. |

The Original runtime must be rebuilt and installed as one coherent set after the pending socket/EXP Box source work finishes. Do not delete donor folders merely because a source row is present; each row's save, runtime, Git restore, and gameplay gates determine retirement.
