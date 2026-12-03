# Original Resource Studio coverage — 2026-12-04

This audit distinguishes a searchable JSON description from an editable semantic JSON source. The game still loads native resources; Studio generates review copies and drafts outside the running game.

## Measured current coverage

| Layer | Current result | Practical limit |
| --- | --- | --- |
| Original Client + Server catalog | 27,441 file occurrences after the pet-icon update | Every file has identity/hash metadata; this is not an editor for every format. |
| Catalog text | 20 structured text and 459 ordinary text/config occurrences | Some files are only positional lines; their field meanings are not characterized. |
| Binary assets | 14,939 images, 8,707 models/animations, 2,030 world files, 1,256 audio files (26,932 occurrences) | Generic export stores metadata, not editable image/model/world/audio content. Keeping encoded assets outside JSON is intentional. |
| Other catalog entries | 15 operational and four unknown | Two old `.bak` binaries, one batch launcher, and one `.scc` file need explicit classification or exclusion. |
| Generic per-file export | 27,433 safe JSON records: 469 lossless text and 26,964 metadata only; zero missing or exporter errors | Eight active local configs are excluded; three voice `.example` templates are included. Live `.log`/`.dmp` operational metadata is excluded from authored-resource hash gating. The two ~15 MB CoreJson `propItem` runtime files are metadata only because of the 8 MiB text cap. |
| Lossless text bundle | 508/508 currently selected files regenerate exact native bytes, zero failures | Active machine configs are intentionally excluded; this is an interim line editor, not a semantic schema. |
| Grouped JSON | 11 domains, 63 paired native file occurrences regenerate byte for byte, zero edits/mismatches | Many grouped records are browsing or limited drafts; these 11 documents do not replace every native resource or binary asset. |

The generic export uses about 54 MiB; the lossless bundle about 56 MiB; the grouped bundle about 73 MiB, including generated review copies. These overlap. The 27,430 catalog occurrences are not 27,430 distinct authored JSON schemas.

## Validation findings

1. The catalog now resolves Server references against Client assets only when no Server copy matches. It finds 2,245 unique Client-only matches, 144 missing tokens, and 294 ambiguous tokens across both sides. The 147 Server-side ambiguous matches are retained as warnings. Filename matches are static evidence, not proof of loader behavior; a loader-aware check remains necessary before import or deletion.
2. The generic exporter now uses the same active-config exclusion rule as the lossless bundle. Its full refresh removed five old generated config JSON copies, included three voice `.example` templates, and left none of the eight active catalog configs in generated JSON. A focused negative test covers `.ini`, `.cfg`, `.config`, service JSON, key, certificate, and DPAPI paths.
3. The semantic-six record API previously marked every non-ID position editable, including 20,406 unnamed positions across six gameplay files; its direct draft route checked token syntax and source hash without requiring a verified field name. This has been corrected: unnamed positions are read only and numeric fields require a numeric replacement. A new `propMotion.txt` motion-description editor produces matching Client/Server native drafts outside the runtime.
4. A complete typed reference graph, atomic multi-file review, source-backed binary decoders, and native loader/gameplay validation for changed outputs remain open. The Studio must label raw line edits and asset replacements as drafts rather than verified semantic edits.

## Next fixes in order

1. Decide whether to omit the generated CoreJson runtime copies from generic metadata output; their native files are already generated artifacts and contribute no editable fields.
2. Validate the role-aware reference results against the native loader and add path-sensitive matching where same-basename assets occur in multiple themes or directories.
3. Add loader-backed field schemas one family at a time, starting with high-use NPC shop, item effects, drops, and UI control records. Keep unknown arguments locked.
4. Add format-specific asset previews and replacement validation for DDS/TGA, model/animation, world, and audio families. Preserve native binary bytes and dependency checks; JSON should describe edit metadata, not embed assets.
5. Complete paired draft review/export with typed references, a human diff, and a final native loader plus gameplay gate. Only then promote changed resources into the Original runtime and Git release manifest.

## Focused checks performed

- Local Studio HTTP GET checks passed for all 11 grouped domains.
- `grouped_original_json.py verify` passed all 11 domains with exact current native bytes and zero mismatches.
- An isolated Studio draft changed one motion description; generated Client and Server `propMotion.txt` bytes matched while Original remained unchanged.
- Direct attempts to draft an unnamed motion argument or replace a numeric motion value with text returned HTTP 400.
- `test_export_original_json_privacy.py` passed; full generic refresh completed 27,422/27,422 safe records with zero missing or errors. A catalog-to-output check found zero missing safe records and zero blocked records present.
- `catalog/test_role_aware_references.py` passed local, Client-only, ambiguous, and missing cases. The 11 grouped domains were re-exported and verified against current native bytes with zero mismatches after the catalog refresh. The safe generic export has zero missing records and zero blocked records present; the only observed catalog hash drift was the live `client/CoreJsonStartup.log`, which is operational output rather than an authored resource.
