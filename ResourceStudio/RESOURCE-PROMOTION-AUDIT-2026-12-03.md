# Resource promotion audit — 2026-12-03

Read-only comparison of the original `repair/Run` and `repair/Source/resource`, the copied QA `FullDbClone175/RuntimeBase`, and the separate B230 Baby pet and B231 fashion resource candidates. The targeted candidate files and common text definitions were compared by SHA-256. A whole-tree binary hash pass was stopped after it proved too I/O-heavy; **binary equality across the full asset trees is not certified**. No runtime or source file was changed.

## Current boundaries

| Root | Files | Apparent size | Meaning |
| --- | ---: | ---: | --- |
| Original `Run/Client` | 19,234 | 1.10 GiB | Original playable client tree, not proven current |
| Original `Run/Server/Resource` | 6,049 | 0.48 GiB | Original server resources |
| Original `Source/resource` | 16 | negligible | Source-side header/definition subset, not a playable resource bundle |
| Copied QA `RuntimeBase/Client` | 18,577 | 1.00 GiB | Current copied test client |
| Copied QA `RuntimeBase/Server/Resource` | 6,088 | 0.40 GiB | Current copied test server resources |

The original Client has **918 paths absent from the copied Client**, mainly 596 DDS, 167 TGA, and 129 BMP files; the copied Client has **261 paths absent from original**, including 198 DDS and 34 WAV files. The original Server/Resource has 5 paths absent from the copy (PDB/DLL/metadata/backup); the copy has 44 absent from original (including CoreJson, pet assets and save/log artifacts). These are path-set differences, not proof of which assets are referenced by the final loader. Do not discard either tree until a reviewed union and native client/server load test succeeds.

For common text-like paths (`.inc`, `.txt`, `.csv`, `.h`, `.prj`, `.json`), exact hashes show **59 changed Client files out of 100 common** and **146 changed Server/Resource files out of 345 common**. The original `Source/resource` has only 16 files and cannot stand in for either runtime bundle. Copied QA text includes the CoreJson four-table manifest and exports; that authoring/runtime contract needs its own loader check before promotion.

## Isolated overlay deltas against copied QA

| Candidate | Same as copied | Changed | New | Required changed or new paths |
| --- | ---: | ---: | ---: | --- |
| B230 Baby Client | 165 | 6 | 1 | `defineItem.h`, `defineObj.h`, `mdlDyna.inc`, `propItem.txt`, `propMover.txt`, `resdata.inc`; new `Item/Itm_D2PetBox.dds` |
| B230 Baby Server/Resource | 63 | 5 | 0 | `defineItem.h`, `defineObj.h`, `mdlDyna.inc`, `propItem.txt`, `propMover.txt` |
| B231 Fashion Client | 62 | 5 | 0 | `defineItem.h`, `mdlDyna.inc`, `propItem.txt`, `propPackItem.inc`, `resdata.inc` |
| B231 Fashion Server/Resource | 63 | 4 | 0 | `defineItem.h`, `mdlDyna.inc`, `propItem.txt`, `propPackItem.inc` |

Exact candidate hashes are in `RESOURCE-CANDIDATE-DELTA.json`, with corrected Server rows also recorded separately in `RESOURCE-CANDIDATE-SERVER-DELTA.json`. These are bounded overlays, **not whole-folder replacements**. B230 and B231 both change `defineItem.h`, `mdlDyna.inc`, `propItem.txt`, and Client `resdata.inc`; merge those records/controls deliberately. B230 alone changes `defineObj.h`, `propMover.txt` and adds the icon; B231 alone changes `propPackItem.inc`. Then verify Client/Server symbols and item IDs, icon/model/motion references, PackItem contents, exact-byte export, native loader startup, pet summon and fashion box grant/save.

## Minimal promotion manifest and storage policy

1. Select the pinned copied QA resource pair as the starting **test baseline**, retaining its file hashes and CoreJson manifest. Do not assume it is the final canonical source simply because it is newest.
2. Apply only the changed B230 and B231 records/assets above into a new paired candidate; hash and diff each output against the baseline. Preserve earlier accepted B229 Inspect Equipment art and chat/UI assets. Do not copy an entire B230 or B231 resource folder over the baseline.
3. Build an authoritative path/hash manifest for the resulting Client and Server/Resource. Resolve original-only and copied-only asset paths against actual resource references and native loaders before pruning. Exclude logs, PDBs, `.fvs2` save captures, local INIs and backups from the release asset set.
4. Store **one** versioned binary asset set plus path/hash manifest, rather than both copied runtimes in ordinary Git. Use Git LFS or a versioned external archive after checking hosting capacity. Keep text definitions, schema/manifest, importer and validation code in the main Git repository. A fresh checkout must be able to fetch/verify assets and reproduce the bundle.
5. Promote to original `Source/resource`, `Run/Client`, and `Run/Server/Resource` only after the combined copied-runtime build, startup, client world entry, pet/fashion, ordinary save/rejoin and rollback gates pass. Hash-compare promoted originals with the accepted candidate before deleting retired copies.

This audit does not certify a complete asset union, compiled-source compatibility, gameplay behavior, or installed database state.
