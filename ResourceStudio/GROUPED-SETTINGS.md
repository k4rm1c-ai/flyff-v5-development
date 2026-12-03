# Grouped Original settings

The `settings` domain adds four related native resource files to the compact JSON authoring bundle: `Constant.inc`, `expTable.inc`, `jobItem.inc`, and `etc.inc`. Both Client and Server copies are represented in one JSON document. Exact original bytes remain in separate `BaselineNative` sidecars, so comments, encoding, spaces, and line endings survive generation.

| File | What a record means | Example field | Editing rule |
| --- | --- | --- | --- |
| `Constant.inc` | A rate under a language and mode | `itemDropRate = 1.0` means the original numeric multiplier is `1.0` | Change the `multiplier` only; keep the setting identity. |
| `expTable.inc` | An ordered progression row in a named section | `expCharacter/0` exposes experience, PXP, GP, and limit experience | Only loader-named numeric fields are editable. Unnamed section fields are shown for research but cannot generate a changed native file. |
| `jobItem.inc` | Starting equipment or grant for a job and sex | `JOB_VAGRANT/SEX_FEMALE/7` contains an item symbol | Item symbol and grant quantity may be edited only where their fields are characterized; verify the symbol against item definitions before promotion. |
| `etc.inc` | A job or category name in six languages | `job/JOB_VAGRANT` has an English value `"Vagrant"` | Change a quoted translation only; keep symbol and job identity. |

Run `python ResourceStudio/grouped_original_json.py export --domain settings`, then `verify --domain settings` with `FLYFF_REPAIR_ROOT` set to the existing repair workspace. `verify` writes generated files under the Studio bundle and compares them byte for byte with the current Original resource files; it never writes into the game folders. If a Client/Server pair began with identical bytes, a typed edit must be made to both sides. A changed native file still needs loader/build and gameplay review before promotion.

The first export covered eight native copies and 80,304 bytes. Exact-byte regeneration matched all eight current Original copies. A separate paired `itemDropRate` edit generated identical Client/Server output; a one-sided edit and an unnamed experience field edit were rejected. These are authoring checks, not proof that a changed game rate has been accepted by its loader.
