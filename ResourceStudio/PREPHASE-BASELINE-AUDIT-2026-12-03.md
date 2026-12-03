# `FlyffOriginalV5` baseline provenance — 2026-12-03

Read-only comparison of `<ORIGINAL_V5_ROOT>` with `repair\Run` and the isolated `B232CombinedPromotion`. No script, game binary, database, or baseline file was run or modified. `PREPHASE-BASELINE-TARGETED-HASHES.json` holds exact SHA-256 values for 27 selected binaries, definitions, resources, art and configuration paths.

## What the folder is

`FlyffOriginalV5` is a **local playable runtime**, not a source tree. It contains `Client`, `Server` and launch `scripts`, but no `Source` or SQL schema folder. Its own `README.txt` says the game files came from `repair\Run` and that this copy uses separate `v5orig_*` ODBC names on `CIFRAPORTDEV`. The README also describes a synchronized earlier DatabaseServer save fix, so the folder name does not prove an untouched pre-repair binary baseline.

The Client has 19,228 files (1.04 GiB) and Server 6,072 files (0.40 GiB). `repair\Run` has 19,234 Client and 6,081 Server files (1.10 and 0.69 GiB). A path-only census found **25,299 shared paths**, one baseline-only path (`Server/errorseq.txt`), and 16 repair-only paths. The repair-only set is mainly PDB symbols, old backups, updater/uninstaller and logs. Twelve same-path files differ in size, all logs or local `.ini`/state files; these are metadata results, not a full content-hash comparison.

## Targeted hash findings

- Of 27 selected paths, 22 existing baseline/repair pairs have identical SHA-256 values. Their eight game executable hashes match: Neuz and the seven servers. `Client/Flyff.exe` matches too. Client and Server copies of `defineItem.h`, `defineObj.h`, `mdlDyna.inc`, `propItem.txt`, `propMover.txt` and `resdata.inc` also match `repair\Run`.
- `Server/script/DatabaseServer.ini` is the one selected shared file with a different hash, consistent with the baseline's separate database profile. Two other selected server INI paths were absent in both trees at that exact path; no equivalence claim is made for them.
- The passed equipment art `WndExInventoryEquipTopV5.tga` and new neutral pet icon `Itm_D2PetBox.dds` are absent from both old runtime trees at the selected paths. They exist in B232's isolated resource candidate. All eight B232 game executable hashes and its selected resource definitions differ from this baseline; that is expected for the later combined candidate, not evidence of a live deployment.

## Project implications

1. Treat `FlyffOriginalV5` as a **separate old runtime/profile** and possible rollback reference. It is not the canonical original source to upload to Git. The source promotion must still come from a reviewed combined `Source` candidate.
2. Preserve its DSN/profile isolation. Do not point B232 or the copied QA runtime at its `v5orig_*` DSNs or run the baseline's start/stop scripts while other stacks are active.
3. The exact content relationship of all 25,299 shared files was not established; only the 27 targeted paths were hashed. The path/size census and README support the reported lineage, but a later release manifest should hash the full chosen asset bundle before deleting any older runtime.
4. Keep this baseline until the final Git source/asset upload and a fresh checkout have passed build, login, save/rejoin and rollback checks. Git source alone does not replace a playable runtime or its database backups.
