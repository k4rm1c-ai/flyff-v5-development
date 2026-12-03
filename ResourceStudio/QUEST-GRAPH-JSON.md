# Quest graph JSON

`quest_graph_json.py` reads `GameSource/resource/propQuest.inc`, `propQuest-RequestBox.inc`, `PropQuest-DungeonandPK.inc`, and `definequest.h`. The B238 loader in `GameSource/Program/_Common/Project.cpp:1666-2766` reads quest IDs, nested settings/states, titles, conditions, rewards, and links. This converter preserves every native source byte in `Json/*.source.json`, exposes the block/statement tree in `Json/*.tree.json`, and builds `Json/QUEST-GRAPH.json` with resolved quest IDs and quest-to-quest links.

The B238 source has **171** quest blocks and **191** links through `SetBeginCondPreviousQuest`, `SetBeginCondExclusiveQuest`, `SetEndCondCompleteQuest`, `SetEndRemoveQuest`, or `SetHeadQuest`. All quest heads and link tokens resolve to a numeric ID in `definequest.h` or a literal. There are **zero missing** link targets. **15** links target ID **1995**, which occurs in both the main and Dungeon/PK quest files; those links are marked ambiguous rather than assigned arbitrarily. Other command lines remain in the tree. The graph explicitly lists 32 command kinds whose gameplay fields this converter has not characterized, including the source spelling `SetBeginCondExecusivQuest`.

The dependency argument shapes follow the enabled `__V050322_CACHEQUEST` branch in `VersionCommon.h`. This is a read-only graph, not a complete quest editor or native loader test. Quest categories may intentionally share an ID across files; resolving this requires gameplay and source review. Item, NPC, state and dialog references are visible in the raw commands but are not yet validated by this graph. The JSON does not replace native quest scripts at runtime.

Run from `ResourceStudio/`:

```powershell
python -m unittest -v test_quest_graph_json
python quest_graph_json.py
```
