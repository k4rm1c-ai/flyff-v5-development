# Resource JSON coverage and native loader gates

Scope: the current **copied** Client and Server Resource trees, using the catalog snapshot and B238 combined source as the loader reference. The catalog groups 24,665 files: 441 ordinary text/config, 20 structured text, 12,807 image, 8,031 model/animation, 2,030 world, 1,297 audio, 37 operational, and 2 unknown. These are file occurrences across both sides, including duplicate bytes. Counts are from the dated catalog; the binary metadata builder rehashes the current copies and reports drift.

## Representation by family

| Family | JSON representation now | Native loading and next editor gate |
|---|---|---|
| Item, mover, skill and skill-add tables | Existing four-table JSON with schema and generated native bundle | Keep exact macro/project/header/table pins, numerical field checks, and client/server parity. Prove login/world entry and saved-character compatibility before promotion. |
| Other characterized text | Existing specialized readers for model mapping, packs, IDs, UI resources, and ten four/six gameplay files | Add one loader-backed field schema at a time. Show unknown columns as unverified; preserve exact source bytes on unchanged export. |
| Remaining ordinary text/config | `lossless_text_json.py` line envelopes; 407 current catalog entries passed exact-byte round-trip | This is an interim editor. Characterize INI, quest, drop, sound, world and event syntax from owning loaders, then add validation and named fields. The envelope must not be treated as a gameplay schema. |
| Images (`.dds/.tga/.bmp/.jpg/.jpeg/.png/.thm`) | Hash, size, path, pair locations and filename references in the binary metadata JSON; bounded visual preview exists for common image types | Add image-specific decoders and pixel editor/replace review. Preserve dimensions, format, alpha, mipmaps and any color-key behavior. B238 `_Common/2DRender.cpp:1154` loads textures from resource paths. No image bytes belong in JSON. |
| Models and animation (`.o3d/.chr/.ani/.ase`) | Binary metadata and references only | Parse per-format headers, meshes, skeleton and animation bindings before editable JSON records. B238 `_Common/ModelMng.cpp:240-340` resolves model IDs to filenames and calls model loaders. Verify pet/mover model and motion references in-game. |
| World (`.wld/.lnd/.dyo/.rgn`) | Binary metadata and path references only | Build source-backed parsers for world metadata, land chunks, objects and regions; B238 `_Common/worldfile.cpp:252-288,427-507,2156-2207` assembles these files. Validate coordinates, linked assets and load order, then round-trip isolated fixtures before any world rewrite. |
| Audio (`.wav/.mp3/.ogg/.sfx/.bgm`) | Binary metadata; WAV preview metadata already available | Decode only characterized formats. B238 `_Common/Music.cpp:1082-1160,1239` resolves music IDs and loads script/stream sources. Verify loop and trigger semantics. Keep encoded audio outside JSON. |
| Operational (`.exe/.dll/.log/.dmp/.dat/.fvs2/.pdb`) | Read-only metadata and diagnostics | Exclude executables, dumps, logs, saves and DB content from resource editing and ordinary Git import. Native runtime state is separate from resource source. |
| Unknown files | Hash/size/location metadata | Identify magic bytes and an owning loader before assigning an editor or claiming JSON conversion. |

## Compact asset manifest

`binary_asset_manifest.py` reads the existing catalog, rehashes each current image/model/world/audio file, groups byte-identical content by SHA-256, and stores only `bytes`, `family`, `extensions`, `locations` and cataloged filename references. It reports source catalog hash, changed/missing files, unresolved references, family counts and total source bytes. It writes only under this Studio's `Json/` directory. This gives the Studio and AI a searchable JSON map without copying encoded images, geometry, terrain or sound. The manifest does **not** mean those binary formats have editable semantic JSON yet.

The [current metadata manifest](Json/BINARY-ASSET-METADATA-2026-12-03.json) covers 24,165 binary asset occurrences (1,433,295,798 source bytes) under 16,189 unique content hashes, with 1,722 resolved filename-reference rows. Its JSON is 3,568,507 bytes. Rehashing found zero asset drift against the dated catalog. The existing reference index still has 1,873 missing and 7 ambiguous tokens; those are not silently assigned. This scan validates bytes and known filename references, not runtime loading or every extensionless reference.

## Review gates before calling conversion complete

1. Every text family has a named schema tied to its loader, or is clearly marked as a lossless interim envelope.
2. Every binary family has a documented decoder/exporter and a byte- or behavior-preserving round-trip on a representative fixture before editable fields are exposed.
3. Cross-file references resolve, including extensionless model names; ambiguous references remain visible rather than guessed.
4. Changed native JSON must build from the same pinned source/resource snapshot, pass negative drift checks, and load into the copied client and seven servers. Current copied Neuz still stalls before login, so this gate is open.
5. Only reviewed, non-secret, source-backed outputs enter Git. Binary assets follow a single deduplicated storage policy; JSON metadata alone does not make a playable client.
