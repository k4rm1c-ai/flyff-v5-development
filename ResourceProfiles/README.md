# Native resource text profiles

`v5-2026-12-03/` preserves the Client and Server/Resource text definitions from three local states: `original` (`FlyffOriginalV5`), `local` (`repair/Run` after the corrected `textClient.inc`), and `copied` (the B238 copied QA runtime). There are 1,365 native files totaling 111,794,751 apparent bytes across the three profiles. `manifest.json` pins each relative path, byte count and SHA-256; identical files are deduplicated by Git automatically.

The snapshot includes `.inc`, `.txt`, `.csv`, `.h`, `.prj`, and `.json` resource files. It excludes local `.ini` settings, `error.txt`, `DisconnectLog.txt`, executables, databases, and runtime logs. The companion [asset pack](../AssetPacks/README.md) contains the binary art, model, world, and audio files.

Run `python ResourceStudio/text_profile_bundle.py verify --destination ResourceProfiles/v5-2026-12-03` after checkout. These are native game inputs, retained until each loader has been migrated and verified against structured JSON. The copied QA profile is a development candidate; no full gameplay or save acceptance is implied by this snapshot.
