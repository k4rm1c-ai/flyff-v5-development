# World registry JSON view

`world_links_json.py` converts `GameSource/resource/World.inc` and `defineWorld.h` into exact-byte source envelopes and a linked read-only world list. The envelopes retain each physical line, original line endings, encoding, BOM, and SHA-256. A no-edit restore must reproduce the source bytes exactly. The linked view maps `WI_*` symbols to numeric IDs and world folders from `CWorldMng::LoadScript` in `GameSource/Program/_Common/worldmng.cpp`.

`CWorld::Load` in `GameSource/Program/_Common/worldfile.cpp` derives `World/<folder>/<folder>.wld`. The current copied QA asset manifest resolves five of ten registered worlds on both client and server: Madrigal, Kebaras, Event01, FlMas, and DaDk. Test, Lux, Lux2, 0425, and GuildWar have no matching `.wld` in that catalog. This is a catalog gap, not proof that every historical or live installation lacks those maps.

The linked view lists `.lnd`, `.dyo`, and `.rgn` files found in each world folder. These are **directory associations**. The loader derives `.dyo` and `.rgn` names in separate paths, and `.lnd` tile names depend on world size and runtime loading conditions. The JSON does not claim every associated file is opened unconditionally. `parse_wld` exposes known loader token names and uncharacterized tokens without guessing edit semantics.

Run `python ResourceStudio/world_links_json.py` to regenerate the three JSON files. Run `python -m unittest discover -s ResourceStudio -p test_world_links_json.py` to verify roundtrip, current links, and duplicate handling. This view is not a world file editor or a runtime map test.
