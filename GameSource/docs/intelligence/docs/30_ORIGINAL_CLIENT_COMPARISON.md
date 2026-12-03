# Original client comparison against Batch 041

Original client: C:/Users/jenca/Downloads/Flyff V5 Client. Read-only comparison. All 211 archives parsed, 14370 unique entries; 19188 comparable resource paths, 15016 identical, 4120 current-only, 49 different, 3 original-only. The 3 original-only assets are copy-suffixed model textures. Five missing quest item icon references exist unchanged in both clients and neither original archive nor deployed loose assets contains their exact names.

Original/current active rows: item 1962/2992; skill 115/157; skill level 1604/2176; mover 345/402. Item columns 170/173 and skill level columns 29/31. Numeric IDs unchanged for 1980 shared item and 1748 shared skill macros; 3 shared effect IDs differ. No proof of precise release lineage.

Nine matching Assist buff families retain guaranteed probability. Four Catcher definitions have matching shared named fields; collector settings match examined named fields. Four current pet cages and their kind definition are absent from original resources. Runtime behavior still requires tests.

Keep Batch041 as baseline. Original archive evidence is a comparison reference, not a replacement distribution. Do not silently delete newer rows, copy incompatible tables, change probabilities, or substitute textures. Preserve schema differences and stable IDs in future JSON tooling.

Evidence: verification/batch041-intelligence/OriginalClientComparison/comparison-acceptance.json and its referenced reports.


## Asset recovery follow-up

All 3 original-only model textures restored byte-for-byte. The referenced model is identical to the original and the client log contained the missing filename. Additional search across five local v5 asset roots examined 37734 DDS files; none of the five historical quest textures were recovered. Separate verified additive asset supplement: verification/batch041-intelligence/OriginalClientComparison/FlyFF-v5-Batch041-RecoveredAssets.zip. Preserve it in future deployments. Nine runtime executable and two resource-patch hashes remain unchanged. Actual rendering still pending.
