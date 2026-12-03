# Original live acceptance — 2026-12-04

Run only `C:\Users\jenca\FlyffOriginalV5\Client\Neuz.exe` with the seven Original servers and Original voice relay. Use the existing QA accounts and record the first failure in each section. Save by logging out normally before any server update. This list covers checks still open on the consolidated Original build; earlier accepted MineCatcher, `/aroundkill`, and `/sys` checks are not repeated here.

Read-only live database mapping at this checkpoint: `v5test1` owns `Karmic` (level 110, GM P), `M4Fresh1` (level 60, GM P), and `OriginF` (level 1); `v5test2` owns `M46Body1` (level 13). The copied-runtime `v5qamaster` accounts belong to another account database and should not be assumed to own these Original characters. No credentials are stored in this checklist.

| Area | Player action | Pass observation | State |
| --- | --- | --- | --- |
| Entry and persistence | Enter the existing QA character, inspect level, inventory, bank and taskbar, log out and re-enter. | Same character state, no freeze or crash. | Awaiting current user check |
| Window resize | In login and in world, drag two corners, maximize, restore. | Scene and UI fill the client area; no black strip, freeze or crash; restore returns to configured size. | Open on consolidated build |
| Inspect Equipment | Inspect the other character, then move out of visible range. | Complete v5 inventory image inside the pink frame; window closes when target leaves view. | Layout accepted earlier; field-of-view close open |
| Death view | Die to a monster on a disposable character and wait before revival. | Camera follows the visible killer, then 3-second delay and 75% black fade; camera releases when killer leaves view or after revival. | Open on consolidated build |
| 88 slots | Fill/use an item near slots 42 and 88; equip, bank or trade, then re-enter. | Item stays in its exact slot with no duplicate or loss. | Open |
| Two-client social | Open the second Original Neuz and QA character; exchange private messages; check typing/away cues, Search, and status labels. | Messages appear only in Messenger, cues and statuses update. | Open on final installed build |
| Voice | Two clients in party and then nearby, use push to talk and mute. | Audio reaches only intended recipients; reconnect works. | Open |
| Baby pet | Use Baby Basque cage ID 30051, click pet and choose Hide Pet; check follow/pickup/speed. | Menu is visible; pet follows and hides without a disconnect. | Open |
| Baby pet icons | Inspect inventory icons for the eight families listed in `Source/docs/integration/baby-pet-eight-icon-blockers-2026-12-04.md`. | Each icon depicts its own monster family at native 32×32 size. | Installed in Original; visual gameplay check open |
| Moon | GM `/bluemoon start`, then `/bluemoon stop`; repeat with `/supermoon`. | Timer/icon and 2x/3x EXP, drop, penya are correct. | Open |
| EXP Box | With a level-11+ character that has gained EXP, die to a monster, revive, return to death point, click box. | EXP loss, owner-only box, light-blue 1.5x map dot, exact claim, save/re-entry. | Open |
| PK ground drop | On a disposable QA character, test a chaotic player-caused death with ordinary/equipped/virtual/protected/quest and socketed items. | Ground records/owner claim/save/restart recover exactly, no duplicates. | Open |
| Sockets and upgrades | At NPC, test 1H 4, 2H 8, shield 4, D–A cards, protection scrolls, normal/element/pierce outcomes. | Slot caps/effects persist; messages show exact result; protection prevents intended decrease. | Open |
| Scroll and level rules | Use job-change/Forgive on a disposable eligible character; level down at 15. | Job/skill/equipment rules hold, save persists, never below 15; stats/skills unchanged on level loss. | Open |
| Rides and fashion | Use one imported `(v21)` ride and one `(v15)`/`(v21)` fashion box; inspect from second client. | Ride motion/speed and four fashion parts render and survive re-entry. | Open |
| GM rebuff | Test `/rb self`, `/rb <online name>`, `/rball`, invalid/offline/ordinary account. | V15 Assist/RM set applies once to intended online targets only. | Installed; gameplay open |
| Ranking | Inspect fresh DatabaseServer error log after startup and later guild activity. | No copied `FV5ISO..._RANK` query or missing ranking DB. | Installed; clean startup observed |

For each failure, record character, action, visible result, time and screenshot. The operator then checks the matching Original logs and read-only SQL state before changing source. No copied game build should be launched.

New portrait item IDs: Baby Keakoon `30056`, Flybrigen `30058`, Scopicon `30059`, Rockepeller `30061`, Carrierbomb `30063`, dungeon Keakoon `30064`, dungeon Roachfl `30065`, dungeon Trillipy `30066`. Baby Basque remains `30051`.

Sample imported content IDs for the visual check: male Baseball box `(v15)` `31003`, male Snowboarder box `(v21)` `31191`, and Snowboard ride `(v21)` `16319`. Use disposable QA items for opening/equipping tests.
