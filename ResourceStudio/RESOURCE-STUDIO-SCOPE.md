# Resource Studio scope and acceptance contract

## Product target

One Studio opens the **complete active FlyFF v5 resource tree**. The left pane selects a file or resource type and searches names/IDs. The center pane edits a selected record with field labels and source values. The right pane shows linked items, monsters, models, textures, donor origin, and validation. The supplied NPC Shop Editor and AdminSuite are layout and workflow references; their code and server behavior are not runtime dependencies.

The same catalog and validation rules must support AI-assisted work. Stable machine-readable schemas, searchable IDs, typed references, source hashes, draft diffs, and honest validation states let an agent propose a change without guessing positional columns. See `AI-AUTHORING-CONTRACT.md`.

Each file must be visible and have an appropriate editor. A structured editor is required for characterized formats; a lossless text editor is acceptable as an interim editor for an uncharacterized text file, clearly labeled as such. Binary art/model/audio files need a preview and metadata/replace workflow, with exact hash and dependency checks; they must never be silently treated as text.

## File handling rules

1. Discover client and server resource files recursively, label side/path/encoding/hash/size, and show paired drift or missing files.
2. Keep original bytes, line endings, comments, and record order. JSON drafts are versioned and include source hash, field schema and unresolved tokens. Export must reproduce untouched files byte for byte.
3. Validate duplicate numeric IDs, symbolic references, model/icon/animation existence, slot/pack capacities, and client/server pairing before export. Unknown format or field must fail closed for typed editing; it may remain in a clearly marked raw preview/draft.
4. Editing writes only to a new draft directory. Review shows a per-file and per-field diff. Export writes to a new directory and never overwrites a running game or donor resource. Installation/build/gameplay QA is a separate gate.
5. Every imported v15/v21 row records donor file, donor ID, v5 ID, asset files and hashes, and QA state. Renamed props must retain stable IDs and explicit aliases for saved-item compatibility.

## Current checkpoint

`Json/` is a fresh import of four paired tables from the copied QA runtime: `propItem.txt` (3,071 records), `propMover.txt` (455), `propSkill.txt` (157), and `propSkillAdd.csv` (2,176). Exact-byte import/export and Studio smoke passed. The file registry now indexes 24,665 copied client/server files. Four more definition/model/pack formats have named-record draft editors, six gameplay formats have lossless semantic readers, and the UI resource trio has a compact JSON codec. Other files have interim text or asset drafts, bounded to 8 MB. This is **not a full semantic conversion**; specialized image, model, map, audio, diff, and reviewed export workflows remain.

The separate read-only Server & Database page reports copied-runtime paths, process identity, DSN names, and the Rioka fresh-install package. Rioka's editors and controller were opened for visual inspection; their screens are design evidence, not a tested v5 resource or database conversion. The Rioka SQL omits current v5 save-id, Exp Box, and socket contracts and must not be treated as an update script.

## Next format batches

1. Identity and cross-reference files: `defineItem.h`, `defineObj.h`, `mdlDyna.inc`, `propPackItem.inc`, then `propItemEtc.inc` and `propMoverEx.inc`.
2. Gameplay tables: drops, quests, jobs, skills, shops/NPC dialogs, events, world/terrain, upgrade rules, and text.
3. UI resources: `resdata.inc`, `ResData.h`, styles, localized text and linked sprite assets.
4. Binary assets: DDS/TGA textures, O3D/CHR models/animation, sound and other packaged files with preview, replacement and reference validation.

The format registry should drive the per-file editor selection. A shared generic shell is appropriate, but the parser, validation and field controls must reflect each format's actual loader contract. The final gate is paired native loader acceptance and gameplay after a reviewed export.
