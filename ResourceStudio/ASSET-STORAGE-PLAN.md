# Final FlyFF asset storage and recovery plan

Status: **plan and tooling only**. No assets were copied, archived, deleted, staged in Git, or uploaded for this task. The final combined resource pair is still under isolated build and gameplay testing. The original runtime and copied QA client have hundreds of nonmatching paths, so neither can be discarded or declared the canonical asset set yet.

## Storage choice

Keep maintained source, text resource definitions, SQL migrations, Studio code, and small manifests in ordinary Git. For the accepted **binary** Client/Server asset set, Git LFS is the simplest GitHub-native choice if the final measured set and expected change history fit the repository owner's quota. The copied QA resource registry currently indexes 24,665 files totaling about 1.41 GiB across both sides; this is a planning measure, not the final union. The existing LFS client is `git-lfs/3.8.1`, but LFS has not been enabled for the new repository.

GitHub currently documents 10 GiB of included LFS storage and 10 GiB monthly download bandwidth for a Free account. Every new version of a changed LFS file counts as another full stored object, and clones/downloads consume bandwidth. A zero spending budget blocks use after the allowance rather than charging overage. These rules should be checked again before upload. See [GitHub LFS billing](https://docs.github.com/en/billing/concepts/product-billing/git-lfs) and [large-file guidance](https://docs.github.com/en/repositories/working-with-files/managing-large-files).

If the final asset union or future revisions would make LFS impractical, use a versioned external binary archive with its SHA-256 and a stable fetch location recorded in Git. A local archive is not a replacement for an independently accessible copy: do not delete the old runtimes until a fresh machine can fetch, verify, build and enter the game. Ordinary Git should never receive the 1+ GiB copied runtime, database backups, logs, PDBs, local INIs, or private account data wholesale. GitHub recommends LFS for binary files and keeping repository history manageable; see [repository limits](https://docs.github.com/en/repositories/creating-and-managing-repositories/repository-limits).

## Manifest workflow

`asset_bundle.py` supports three explicit, non-network actions:

1. `create` hashes binary assets from **selected accepted** Client and Server/Resource roots and writes a versioned JSON manifest with relative paths, side, byte count, SHA-256, profile label and totals. It does not include resource text, configs, executables or logs. It refuses to replace an existing manifest and rejects symlinks/case collisions.
2. `verify` rehashes every listed file against explicit roots and reports missing or changed assets.
3. `materialize` verifies the sources first, then copies assets into a **new, nonexistent** destination and rechecks each copied hash. It never overwrites or deletes. This is a local fetch/assembly step; network retrieval is handled separately by `git lfs pull` or the chosen archive store.

Example shape after a combined candidate is accepted (set the three paths to the actual accepted roots; these names are illustrative):

```powershell
$clientAssets = 'C:\path\to\accepted\Client'
$serverAssets = 'C:\path\to\accepted\Server\Resource'
$assetManifest = 'C:\path\to\repository\assets\v5-release-001.json'
python asset_bundle.py create --client $clientAssets --server $serverAssets --manifest $assetManifest --label 'v5-release-001'
python asset_bundle.py verify --client $clientAssets --server $serverAssets --manifest $assetManifest
python asset_bundle.py materialize --client $clientAssets --server $serverAssets --manifest $assetManifest --destination 'C:\path\to\new\asset-staging'
```

The manifest is a binary-asset selection only. A separate release manifest must cover text resources, executable/source build hashes, SQL migration versions, CoreJson outputs, donor provenance, and QA evidence. Before any upload, compare original-only and copied-only paths against actual native loader references and run a fresh-checkout startup/world-entry test. After upload, fetch from the remote into a clean checkout and run `verify`; only then consider retiring duplicate local copies.

## LFS adoption gate

After measuring the accepted asset manifest, check the GitHub owner's LFS usage and budget. If LFS is chosen, add explicit binary patterns to `.gitattributes` **before** adding assets, review `git lfs ls-files` and the staged byte totals, then upload the reviewed branch. Do not use a blanket `git add .` on the repair root. If archive storage is chosen, record the archive SHA-256, size, version and retrieval method in the repository without embedding secrets in the URL or scripts.

Current limitations: no accepted asset union, no full binary hash equivalence between old/copy trees, no remote storage usage check, no upload, and no fresh-checkout game test. The manifest generator intentionally does not decide which of the 918 original-only and 261 copy-only Client paths belong in the final release.
