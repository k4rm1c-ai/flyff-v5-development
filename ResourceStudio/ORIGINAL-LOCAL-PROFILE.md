# Studio resource profiles

The Resource Studio opens on **Original final** (`C:\Users\jenca\FlyffOriginalV5`) by default. Local staging and Copied QA remain explicit choices in the profile selector.

| Choice | Files read | Catalog | Drafts |
| --- | --- | --- | --- |
| Original final | `C:\Users\jenca\FlyffOriginalV5` | `catalog_original` | `Drafts/OriginalFinal` |
| Local staging | `repair/Run` | `catalog_local` | `Drafts/LocalStaging` |
| Copied QA | `RefactoringWorkspace001/FullDbClone175/RuntimeBase` | `catalog` or the isolated Studio catalog | `Drafts` |

Set `FLYFF_REPAIR_ROOT` to the absolute `repair` folder before starting the Git checkout Studio. The default final folder can be overridden with `FLYFF_ORIGINAL_ROOT`. Build catalogs with `python catalog/build_catalog.py --profile original` and `python catalog/build_catalog.py --profile local`. The catalogs store paths, byte counts, hashes, file families and explicit references; they do not copy resource contents. **Refresh the original catalog after promoting updated files into `FlyffOriginalV5`.**

The browser sends an explicit profile with each resource request. Each file is checked against the selected catalog hash before preview or draft creation. A missing or mismatched catalog produces an error; the Studio never substitutes another profile's files. Drafts are separate files under the Studio and never write to any game runtime.

The copied QA catalog currently has at least one known stale entry (`Client/propItem.txt`). Selecting Copied QA shows a warning, and an affected file fails its hash check until that catalog is refreshed. This does not affect Original final.

The named record editors and general text/asset draft flow use the selected runtime. The six-resource experimental editor and linked text view remain copied-QA-only until their source-bound parsers accept an explicit runtime. The Baby pet authoring view is a separate, labeled candidate source and is independent of the runtime choice.

The profile selection controls the resource browser in the main Studio page. Standalone Source, Client, and Server/Database centers retain their own data-source behavior and should not be treated as proof of a profile selection in the main browser.

Verification: `python -m unittest test_studio_profiles.py`. This checks profile isolation, catalog hash matching, local resource reads, and rejection of copied-only editors under the local profile.
