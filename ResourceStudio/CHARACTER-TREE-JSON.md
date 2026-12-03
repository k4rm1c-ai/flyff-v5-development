# Character script JSON tree

`character_tree_json.py` reads `GameSource/resource/character.inc` and `character-school.inc`. The owning loader, `GameSource/Program/_Common/Project.cpp:3215-3620`, treats each top-level name as a character key and dispatches commands such as `SetName`, `SetImage`, `m_szDialog`, `AddMenu`, and `AddVendorItem`. The new read-only tree preserves nested `setting` blocks, source lines, raw commands, and the known loader fields. Its NPC overview surfaces the English name/image, dialog filename, menu IDs, and vendor-row count. Commands outside the verified loader list are retained and flagged as unverified instead of being discarded.

The B238 candidate contains **151** NPC keys in `character.inc` and **30** in `character-school.inc`. The parser found no unverified commands or duplicate NPC keys in these files. `Json/*.source.json` stores the complete UTF-16LE source as lines with original line endings; unchanged reconstruction is byte-for-byte identical. `Json/*.tree.json` is a compact search/editing index tied to the source SHA-256. Neither JSON file replaces the native script at runtime.

The tree is a read-only structural view. It does not execute NPC actions, validate every menu/item reference, or prove that an NPC's dialog/image file exists. The loader has conditional compilation branches, so future typed editing must check the exact build macros and native loader response. Unknown commands and malformed braces fail visibly; no game source or runtime file is written by the converter.

Run from `ResourceStudio/`:

```powershell
python -m unittest -v test_character_tree_json
python character_tree_json.py
```
