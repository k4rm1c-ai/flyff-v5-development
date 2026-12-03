# Original scroll and upgrade recheck — 2026-12-04

This static check compared the Original source/resources with the B143–B155 transfer notes. It does not certify item use or upgrade outcomes in the game.

## Implemented source routes

- Job-change scroll `II_SYS_SYS_SCR_CHACLA` (10425): an eligible second-job character can select another implemented second job at level 60 or above. The server previews the old class skill-point refund, rebuilds skills, removes one scroll, and queues an ordinary save. Live checks still need a Blade-to-Ringmaster change, level/EXP, points, skills, one-scroll consumption, and logout/re-entry.
- Scroll of Forgive `II_SYS_SYS_SCR_FORGIVE` (10427): the server calls `UpgradeKarma` for a Chaotic player. Non-Chaotic use is rejected without consumption. Both cases and saved karma still need live checks.
- NPC normal-upgrade protection: SProtect 10464 and SProtect2 10487 are accepted in the dedicated client protection slot and WorldServer validation. NPC piercing protection: GProtect 10465 is accepted in the client/server slot. Normal, elemental, piercing, and elemental conversion requests use the server-side eligible-NPC session gate. `validate-upgrade-npc-route.py` passed. Forced failure/success, material/gold count, no-NPC rejection, and persistence still need connected tests.
- Death level-down: `SubDieDecExp` enables down-level only above level 15; `DecExperience` prevents a transition below level 15. This path does not reset allocated character stats or skill levels. Test 16→15 and 15→15 with logout/re-entry.
- The 12 B149 retirement symbols have no native `propItem.txt` row on any of the three resource sides; their numeric IDs remain reserved.

## Inert scroll-like rows retired atomically

Eight standalone `IK3_SCROLL` rows with no C++ action path have been retired: GChange Name 10463, Gloves of Cheering 10467, Smelting 10468, Return 10469, AmplificationES 10473, Instructor of Skill 10477, Custody(private) 15083, and Custody 15220. The v5 system-use default rejected unsupported use without consuming the item. V15/V21 effects depend on later buff, guild-name, bank, teleport, or upgrade systems and cannot be copied without those contracts. Their numeric identifiers remain reserved in `defineItem.h`.

Read-only SQL checks found zero matching IDs in `item2row_tbl`, `item_stat_tbl`, `ITEM_SOCKET_V1_TBL`, `ITEM_SOCKET_V2_TBL`, and `MAIL_TBL`, and zero textual matches in `INVENTORY_TBL`, `BASE_VALUE_TBL`, or `INVENTORY_EXT_TBL`. This does not prove every possible external storage is empty. `ResourceStudio/retire_scrolls_corejson.py` removed the eight rows together from all three native `propItem.txt` copies, Original CoreJson authoring JSON, both runtime tables and manifests, the immutable-mask contract, and the compiled manifest pin. Parsed active native and CoreJson rows are both 3940, with none of the eight symbols present; all eight reserved defines remain. Native SHA-256 is `829b1d576ad0cd637f0aca599aa0b5094029dda87b093f0135397d3953118fa3`. The pinned CoreJson release gate passes. Grouped `items` JSON verifies six files with no mismatches; the all-text bundle verifies 510 files with no failures.

Pumpkin Soup and Uriel Cold Noodle also lack a C++ symbol route, but they are live outputs of `BXPUMKSOUP` and `BXURICONDL` pack boxes. Preserve those item/box relationships until a matching food effect or coordinated box/content retirement is available.

Normal Original Neuz and DatabaseServer Release|Win32 rebuilds passed after the retirement. The PK owner separately reported a passing normal Original WorldServer build after the same resource update. These are compile gates; connected gameplay and save/re-entry for the changed bundle remain untested. No binary was installed or started by this scroll retirement.
