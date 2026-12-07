# Quest content audit and objective-source navigation V2

Owner requested remaining 1-71 tasks, faulty quests, repeated Paul quest, actual NPC map locations and clickable objective items. Original V5 files, classic collision and the last confirmed UI rollback remain authoritative. Beta balance/EXP Box SQL policy stays unchanged.

## Content audit

- 197 definition blocks, 184 with state 0; 154 exact NPC placements cross-checked against 15 matching native DYO/RGN/WLD files. Only duplicate ID is 1995, an identical Dungeon heading, not a duplicate playable quest.
- IDs 500, 501 and 502 are untranslated developer fixtures (Series/MultiQuest NPCs absent from actual map data). Shared acceptance/setter guard and Diary exclude them. Original data is retained for rollback, not silently deleted. Read-only database scan found no matching existing test quest substrings.
- Pure Ribenuum is a valid runtime item (10417), despite trailing whitespace in the native row's identifier. Do not remove quests 75/76 for that false positive.
- Paul/Want To Go Home (19) and Revenge for Puppy (7) explicitly set Repeat(1). All 43 repeatable definitions remain governed by native completion semantics, with visible Repeatable labels. No economy or quest-reward changes.
- Native default finish binding now uses each exact start character key and the per-quest bound item value instead of reusing the first key or indexing an accumulated NPC array. Invalid QuestItem monster pointers are guarded.
- Available catalog lists eligible quests whose start NPC has a verified static placement. Unplaced seasonal/dynamic NPCs, script-only starts, and incomplete job/dungeon chains are not assumed to be permanently invalid; active/completed real quests remain accessible. This is not full restoration of missing NPCs or the V15 quest engine.

## Objective sources

- 735 actual native monster/item respawn rows, 1,091 direct drop relationships, two explicit scripted grants. Use typed runtime item/mover IDs to avoid ambiguous conditional defines. Quest-specific drop sources outrank generic drops, and nearest valid source in the current world is preferred. Cross-map links retain the map notice and original owner-only gold Q marker. No teleportation or drop chance changes.
- To get the Map (22): the English Jeff dialog grants Map Piece 1; Tommy's dialog grants Map Piece 2; Masa assembles the map. Verified coordinates come from native DYO files. Click Find in the Objectives panel to mark the map.
- Available/early-state objective counts are now current/required (active kill progress read from the native quest). Remove redundant active/available start-requirements text; completed detail retains historical requirements. Native UI controls and original blue EXP Box dot unchanged.
- 56 individual item requirements have no verified static direct-drop, ground-spawn or audited NPC grant. Do not invent markers or delete functional scripted quests based on a gap. Further dialog/control/reward-chain tracing needed. Active quest links also require connected UI verification.

## Validation

All 17 automated gates passed, including the source-data reproduction audit, 67,734 native source-selection/content-policy checks on x86 and x64, existing quest catalog tests on both profiles/architectures, 84 resource checks, and prior PK/EXP/scroll/balance regressions. All ten original project executables built. No connected gameplay or visual confirmation yet.
