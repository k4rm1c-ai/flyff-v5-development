# FlyFF v5 development

This repository is the curated destination for the maintained FlyFF v5 source, reviewed database migrations, Resource Studio suite, tests, and project documentation.

The original repair workspace and active game runtimes remain separate. No source candidate is treated as final until its build, resource, save, and gameplay gates pass. The current phase and folder inventory are documented in the repair workspace under `RefactoringWorkspace001/ResourceStudioCurrent231`.

The `studio/foundation` branch contains a small Resource Studio **code snapshot** and its parser tools. `snapshot-manifest.json` maps every copied file to its isolated authoring source and SHA-256. The Studio can run from this checkout when `FLYFF_REPAIR_ROOT` points to the separate repair workspace containing the copied QA runtime and generated catalog. Without that explicit setting it fails closed. It is not a promoted game release. Generated catalogs, asset copies, drafts, browser profiles, and local configuration remain outside Git.

The canonical combined game source and database migrations will be added only after the release candidate, configuration boundary, and credential review are settled.
