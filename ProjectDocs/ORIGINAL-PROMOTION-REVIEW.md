# Original FlyFF v5 promotion review

> Historical comparison, superseded for current release decisions. Its
> source/runtime counts, save activation blocker, and next steps describe an
> earlier checkpoint. The Original 10-binary build was subsequently installed
> and restarted. Read the current status in
> `C:\Users\jenca\FlyffOriginalV5\Source\docs\integration\ORIGINAL-TRANSFER-STATUS-2026-12-04.md`
> and follow `FINAL-ORIGINAL-GIT-PROMOTION-RUNBOOK.md`. Gameplay acceptance and
> a fresh Git restore remain open.

Target: `C:\Users\jenca\FlyffOriginalV5`. This is a read-only comparison, not a deployment approval. The local `original-promotion-audit.json` records per-file paths, sizes, SHA-256 hashes, and states. The audit was rerun after the Original source and client promotion; rerun it if either tree changes.

## Current file sets

| Comparison | Identical | Different | Source only | Target only |
| --- | ---: | ---: | ---: | ---: |
| Git `GameSource` → `repair/Source` | 1,512 | 0 | 0 | 6 |
| Git `GameSource` → Original `Source` | 1,512 | 0 | 0 | 0 |
| `repair/Run/Client` → Original `Client` | 19,222 | 6 | 8 | 0 |
| `repair/Run/Server` → Original `Server` | 6,058 | 13 | 10 | 1 |

Original `Source` is present and all 1,512 candidate source files match Git byte for byte. A direct Release build from Original `Source` passed and writes to the single fixed Original `Run` output tree. The six repair-only source files are older DLLs in `_Network`, `_Network2`, `AccountServer`, and `BetaPatchClient2`; they were preserved in repair.

Original `Client/Neuz.exe` and both `textClient.inc` files were promoted with hash verification after a recoverable backup. The user confirmed the Original client displays its login fields and buttons. Original server executables were not replaced. The runtime counts include settings, logs, PDBs, and local state, so differences are not a copy list.

The native text snapshot has 1,362 files across the three original, local, and copied profiles and 466 distinct side/path keys. `connect.txt` is a runtime log and has been excluded. The native text snapshot is a dated archive; its Original `textClient.inc` entries predate the latest installed correction. The Studio's separately refreshed `catalog_original` is the current hash index and matches the installed Neuz and both installed `textClient.inc` copies. The copied QA profile differs from local at many native text paths; do not blanket overlay it. `AssetPacks/union-2026-12-03` is an archive with profile-specific binary assets, not a runnable installation.

## Critical server promotion blocker

`GameSource/Program/_Database/SavePair179Fvs2File.h` sets `ACTIVATION_READY=FALSE`. `DbManager.cpp` rejects ordinary save jobs while this gate is false and halts on incompatible pending queues. The B239 activation was for copied QA testing and is not accepted for Original. Do not install the newly built DatabaseServer or WorldServer into Original until paired save activation, replay, logout/rejoin persistence, rollback, and the target SQL configuration pass in an isolated copy.

The B238 client and server bundle differs from the current Original client and resource profile. Its copied title-scene evidence does not establish Original gameplay or save acceptance. Keep connection settings, DSNs, SQL paths, logs, and pending save journals specific to the target environment.

## Next validation steps

1. Keep the Original source and fixed build workflow as the editing target. Treat the new Original `Run` executables as build output, not installed server binaries.
2. Validate the Original client against the existing Original servers in a controlled live session, with the user performing in-game checks. The confirmed login UI is a narrower result than world entry or gameplay acceptance.
3. Prepare and test a coherent save activation candidate with matching WorldServer, DatabaseServer, resources, and isolated database. Verify startup, normal save, logout/rejoin persistence, failure recovery, and pending queue handling before a coordinated Original server switch.
4. Promote resources by selected profile and hash. Keep local connection and database settings outside automated overwrite.

The audit verifies byte identity at scan time. Prior user gameplay checks covered selected chat UI, equipment inspection, and Basque pet behavior in copied builds, but not the complete Original installation. Typing cue, 88-slot inventory, all pet families, fashion boxes, and full save activation remain outside this audit's runtime verification. No server was restarted, and no target file was copied or deleted for this review.
