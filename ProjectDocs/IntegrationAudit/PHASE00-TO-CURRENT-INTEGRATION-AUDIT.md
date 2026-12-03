# Phase 00 through current: Original integration audit

Generated 2026-12-03 before the B229 accepted UI files were installed into Original Client. The counts below describe that pre-install snapshot. This is a file comparison, not a claim that every feature passed live QA. No source, resource, database, or running game file was changed by the audit itself.

## Scope and reading order

1. **Phase 00 intelligence:** `repair/CodebaseKnowledge` contains the initial inventory, docs 01–30, relationships, evidence, and lifecycle state. Its historical status says intelligence and stabilization were partial at that checkpoint. `repair/Docs` has the original technical review and follow-up evidence. Neither is a deployable runtime.
2. **Stabilization:** 49 numbered/source/validation folders at the repair root preserve successive Batch010–041 source and test snapshots. `repair/Source`, `repair/Run`, and `repair/Database` are the local current trees, distinct from the Original target.
3. **Refactoring and feature candidates:** all 322 immediate `RefactoringWorkspace001` folders were inventoried, from early feature overlays through B239 and the Resource Studio. The inventory has folder names, child folders, recursive counts and sizes, and deployable payload counts.
4. **Exact donor comparison:** `checkpoint-donors.json` hashes every file under selected B216, B229, B230, B233, B235, and B238 `ResourceCandidate` and `Source` trees against `C:\Users\jenca\FlyffOriginalV5`. Candidates outside this selected lineage are **metadata only** in `all-folders-metadata.json`; they have not been byte compared and are not declared redundant or safe to delete.

## Source comparison against Original

| Checkpoint | Source files | Files different or absent in Original |
| --- | ---: | ---: |
| B216 accepted chat input | 1,512 | 25 |
| B229 accepted equipment frame | 1,512 | 16 |
| B230 Baby pet content candidate | 1,512 | 12 |
| B233 fashion/CoreJson candidate | 1,512 | 7 |
| B235 typing candidate | 1,512 | 2 |
| B238 corrected CoreJson candidate | 1,512 | **0** |

The current Original `Source` has all 1,512 B238 source files byte for byte. A direct Original Release build passed. This establishes source transfer and compilation, **not** installed-resource or gameplay acceptance.

## ResourceCandidate comparison against installed Original

| Checkpoint | Candidate files | Identical | Different | Missing in Original |
| --- | ---: | ---: | ---: | ---: |
| B216 | 238 | 62 | 88 | 88 |
| B229 | 240 | 64 | 86 | 90 |
| B230 | 240 | 64 | 86 | 90 |
| B233 | 241 | 64 | 86 | 91 |
| B235 | 241 | 64 | 86 | 91 |
| B238 | 241 | 64 | 86 | 91 |

The latest candidate source is in Original, but most of its deployable resource payload is not. A small client-only copy is insufficient for paired item, mover, fashion, and pet definitions.

### Exact changes between selected resource checkpoints

- **B216 → B229:** 13 changed/new Original-different paths: client `resdata.inc`, two equipment images, and paired client/server `defineItem.h`, `defineObj.h`, `mdlDyna.inc`, `propItem.txt`, `propMover.txt`.
- **B229 → B230:** 12 changed/new paths: Baby pet definitions on both sides, client `Item/Itm_D2PetBox.dds`, and client `resdata.inc`.
- **B230 → B233:** 10 changed/new paths: paired fashion `defineItem.h`, `mdlDyna.inc`, `propItem.txt`, `propPackItem.inc`; client `resdata.inc` and equipment art.
- **B233 → B235:** two changed paths, client `ResData.h` and `resdata.inc`, for later UI/typing work.
- **B235 → B238:** no `ResourceCandidate` file changed. B238 changes source and binaries for the CoreJson contract.

The full path/hash records are in `checkpoint-donors.json`. A candidate file changing after an earlier user pass does not inherit that pass automatically. The B235 checklist itself describes B235 as an isolated candidate and leaves FVS2 durable-save acceptance open.

## Integration order from this evidence

1. Use the user-accepted B216 chat and B229 equipment checkpoints as exact feature donors, resolving their resource dependencies against the B238 source already in Original. Keep the UI definition parser and client world-entry checks together.
2. Carry paired client/server item, mover, pet, and fashion resource definitions as one coherent profile. The Baby family and fashion boxes have build/static evidence; do not mark all live cases passed until checked.
3. Carry the five-file B233 CoreJson runtime bundle on both sides only with the matching B238 pins and resource hashes. Original currently lacks this bundle.
4. Keep B239 FVS2 activation separate. It is test-only, needs the copied database and paired World/DatabaseServer binaries, and has not passed ordinary save/recovery/logout/rejoin. Original SQL currently lacks its save-ID objects.
5. After a coherent Original runtime and SQL migration are accepted, run one full live regression, then classify historical Build/Run folders for deletion. The separate cleanup list remains conditional.

## Limits

The 377-folder metadata inventory is exhaustive at the immediate folder level: 55 pre-refactoring and 322 refactoring folders. It is **not** an exhaustive byte comparison of every repeated old Build/Run tree. Generated intermediates, logs, and backups are not donor payloads. The selected checkpoint lineage was fully hashed for `Source` and `ResourceCandidate`; actual installed Client/Server resources, SQL state, and gameplay need their own release gates.
