# Original ride and fashion resource recheck — 2026-12-04

This is a read-only reconciliation of the current `FlyffOriginalV5` native resources against the recorded V15/V21 donor manifests. It does not certify gameplay.

## Paired resource state

- `defineItem.h`, `propItem.txt`, `mdlDyna.inc`, and `propPackItem.inc` are byte-identical in `Client`, `Server/Resource`, and `Source/resource` (SHA-256 comparison). All three `propItem.txt` files contain 3,970 typed item rows, with no symbol or row differences.
- The ride catalog records 174 unique donor ride symbols: 30 already native to Original, 28 imported board/stick rides with paired rows and definitions, and 116 blocked. All 84 recorded assets for the 28 imports are present in `Client` and match their donor SHA-256 hashes. Their suffix is `(v21)`.
- The fashion manifests record 82 V21 boxes from the first import, 26 additional V21 boxes, and 53 V15 boxes. All 161 boxes and their 644 referenced parts are present in `propItem.txt` on all three sides; all 161 box symbols are present in all three `propPackItem.inc` copies. The 977 first-wave V21, 280 additional V21, and 644 V15 client assets checked are present and hash-identical to their donor manifests. The box names, not individual part names, identify `(v15)` or `(v21)` provenance.

## Remaining donor blockers

- The 116 blocked ride symbols have no current Original typed item row. The catalog records 81 missing donor prop rows, 24 requiring ride kinds absent in v5, 11 schema field conflicts, two unresolved native projections, and missing donor texture, motion, or sound dependencies. These categories overlap; the JSON catalog lists blockers per symbol. The staged 30-row ride manifest includes two rows explicitly rejected by the native projection, so it is not an install list.
- The prior fashion consolidation identified 35 four-part sex/family groups outside the installed set. Thirty-four lacked usable donor prop rows; V15 female Darkfrey lacked `0131.dds`. There is no complete native row/model/asset/box bundle to transfer from that remainder without inventing data or adding subsystem support.

No new native resources were changed in this recheck. Therefore the previously exported Original JSON bundles do not need regeneration for this pass. Runtime acceptance remains: summon and ride one imported board/stick, verify animation and speed, inspect an imported fashion box's four parts, equip and view from a second client, then save and re-enter.
