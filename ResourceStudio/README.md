# Resource Studio current preview

The left panel now has **Refresh file list** for the selected Original, Local, or Copied profile. It rebuilds only the Studio's hash and reference catalog after game resources have changed; it does not write to the game folder. A paired file can be opened from the right panel in one click, so client and server versions of a definition are easier to compare. When their hashes differ, keep both sides under review before using a draft.

To run the Git Studio beside an older preview, set `FLYFF_STUDIO_PORT` to a free localhost port such as `8766` before launching it. The default remains `8765`.

**Compare client and server** reads both registered copies, verifies each against the selected profile catalog, and shows their hashes, sizes, and up to 20 differing line positions for small text files. Large and binary files receive a hash comparison. If a file changed since indexing, the comparison asks for a catalog refresh rather than showing stale evidence. The comparison makes no runtime changes.

The current branch also includes a compact, lossless JSON fallback for 407 cataloged text/config resources that do not yet have specialized editors. It records source hashes, encoding, BOM, lines and line endings; unchanged JSON round-trips to identical bytes. This is an interim representation, not a typed gameplay schema. The linked `textClient.inc`/`defineText.h` view searches localized text and numeric IDs and flags eight existing definition gaps. Ten structured editors now show field guidance and one-field draft review. The source and copied game runtime are not modified by these views.

The Studio also includes a read-only **Server & Database** page at `/server-db`. It reports the selected copied runtime's seven executable paths and matching process IDs, configured DSN names without credentials, and the original project `Database` file inventory. Set `FLYFF_RIOKA_DATABASE` to a Rioka `DatabaseRioka` folder to show that separate fresh-install package; otherwise it is marked not configured. Process presence does not prove login/world readiness, and this page runs no SQL or server controls. The module and snapshot were checked; the already-running preview process has not been restarted to load the new route.

From this Git checkout, set `FLYFF_REPAIR_ROOT` to the existing repair workspace and run `python ResourceStudio/server.py`; then open `http://127.0.0.1:8765/`. The generated copied-resource catalog and QA runtime stay in that separate workspace. A missing or invalid profile fails with a clear error; the Git copy never defaults to the normal live runtime. The original `RefactoringWorkspace001/ResourceStudioCurrent231/server.py` can still use its own isolated workspace automatically. The server binds to localhost. It reads the isolated B230 Baby pet source and four-table JSON snapshot, plus the B231 pet catalog. It does not open the active client, servers, or database.

The preview opens the current copied runtime by default. Its registry covers 24,665 client and server resource files, including subfolders. Search is performed on the server and returns at most 200 visible matches. Every opened file is checked against the registry SHA-256 before display; the panel shows file pairing, available editor, stage attribution, and explicit filename references. The source selector switches to a separate Baby pet draft with 69 level-sorted catalog entries.

Eight characterized formats have searchable named records and field controls on both sources: four positional tables and four definition/model/pack files. Supported edits are validated against the source hash and resource bundle, then exported as separate draft bytes or JSON. The field guide supplies loader-backed meanings, accepted values, change impact, and an example. Unknown meanings are explicitly marked undocumented. The Baby draft also offers a raw text/binary draft fallback for another 59 resource files.

Six additional current copied-runtime gameplay files now have searchable, lossless record views: `propItemEtc.inc`, `propMoverEx.inc`, `propDropEvent.inc`, `propKarma.txt`, `propMotion.txt`, and `propTroupeSkill.txt`. A one-token edit produces a hash-pinned isolated draft; record identifiers are locked. Source column names are shown when present, while unnamed columns are marked unverified. This checks token syntax and source freshness, not gameplay value ranges. DDS/TGA/BMP/PNG/JPEG/GIF assets have bounded image thumbnails; WAV has duration/channel/sample-rate metadata; MP3/OGG remain metadata-only. Asset previews read only registered, hash-pinned copied-runtime files.

Four more current copied-runtime files are now searchable in the Studio: `Constant.inc`, `expTable.inc`, `jobItem.inc`, and `etc.inc`. Their compact JSON reader preserves original bytes and exposes source-named values when characterized. Verified field tokens can be changed into a hash-pinned, exclusive isolated draft; uncharacterized `expTable.inc` tokens stay read-only. Isolated HTTP checks found 20, 619, 10, and 34 client records respectively, created and removed one temporary Constant draft, and confirmed the source file stayed unchanged. The running preview process still needs to load the updated routes before a browser visual check.

Saving an allowed edit writes only to this folder's `Drafts/` directory. Raw text drafts preserve source encoding and BOM; binary replacements are saved as draft bytes only. Smoke-tested the 24,665-file registry, a current client model record search (3,711 records), current Basque item definition lookup, a validated current-runtime draft, and a lossless Baby raw text draft. Smoke drafts were removed afterward. JavaScript syntax and two 1440×900 visual captures passed. An attempted automated keyboard interaction was rejected by tool policy, so keyboard behavior remains unverified.

For uncharacterized files in the current copied runtime, the preview offers a hash-pinned raw text draft or an asset replacement draft, each capped at 8 MB. The same fallback is available for files in B230's `Source/resource` directory. These drafts save outside the runtime. The full registry remains searchable even for larger assets; those show metadata only until a specialized viewer or larger-file draft workflow exists. Raw or binary envelopes are interim representations; the long-term editor should use named, validated resource fields and link checks.

Current limits: this is an authoring preview, not a complete semantic conversion. Images, models, maps and audio have registry metadata and draft replacement, with specialized preview/editors still pending. One draft change is saved at a time for characterized records. Automated browser keyboard interaction could not be run because the local debugging launch was rejected by tool policy; keyboard focus styling is present but needs manual QA.
# Five-center Studio preview

Open `/studio` for the Resource, Client, Server, Database, and Source centers.
Server and Database are separate read-only views of the same safe snapshot API.
Only supported Resource Studio editors produce isolated drafts; the other
centers do not start programs or modify a database.
`/grouped-center` browses the grouped Original item, mover, skill,
interface, NPC, quest, world, and text records with related IDs and source
provenance. It remains
read-only until generated native output has been reviewed and accepted.

`export_original_json.py` runs a resumable Original resource snapshot into
`RefactoringWorkspace001/ResourceStudioJsonOriginal`. Text uses byte-exact
JSON envelopes; binary files use metadata and hashes only. This snapshot is
provenance, not the editable grouped format.

`grouped_original_json.py export` produces eleven domain documents (items,
movers, skills, interface, NPCs, quests, worlds, strings, settings, gameplay,
and audio) under
`RefactoringWorkspace001/ResourceStudioGroupedOriginal`.
They include named records, cross-file links, asset reference results, and
hash-pinned provenance. The exact native baseline bytes live separately in
`BaselineNative`, preserving comments, encoding and layout for regeneration.
Shared column names are stored once per table, so record values stay compact
while the Studio browser displays named fields.
`verify` regenerates the 63 currently supported native
client/server files into `GeneratedNative` and compares every byte against
the current Original files. Unresolved asset references remain visible and
are not counted as valid links. The native generator accepts selected typed
edits with format validation; full format coverage remains work in progress.

The current grouped exporter has eleven domains and 63 native Client/Server file
copies (27,284,302 bytes) that regenerate byte for byte against the Original
files. Added `settings` and `gameplay` groups offer paired, validated edits for
characterized fields. The `npcs` group also exposes 2,353 source-backed vendor
rows per side with guarded paired edits. See `GROUPED-SETTINGS.md`,
`GROUPED-GAMEPLAY.md`, `NPC-SHOP-JSON.md`, and `GROUPED-AUDIO.md`. These authoring checks do not
replace a native loader and live gameplay test for changed values.

The `worlds` group now also offers paired English world-title drafts while
keeping world IDs and folders fixed. See `GROUPED-WORLD-TITLES.md`. The 328
missing WAV mappings have a static reachability inventory in
`MISSING-SOUND-USAGE-AUDIT.md`; it does not assert live playback.

The `skills` group exposes 157 English display names from `propSkill.txt`.
Changing a name creates matching Client and Server native drafts outside the
game. Skill IDs, effects, level data, and other languages remain locked. See
`GROUPED-SKILL-TITLES.md`.

The `strings` group offers paired English game-text drafts for the 1,238
`textClient.inc` entries. Text IDs and other languages stay locked; unchanged
native files still regenerate byte for byte. See `GROUPED-ENGLISH-TEXT.md`.

