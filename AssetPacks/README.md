# FlyFF v5 asset pack

`union-2026-12-03/` stores the deduplicated binary asset union for three local profiles: the original game folder, the current `repair/Run` folder, and the copied QA runtime. The profiles contain **16,784 unique byte blobs** before compression. The 16 `assets-*.zip` shards are stored with Git LFS; `asset-union.json` maps each content hash back to its original Client or Server/Resource path, and `pack-index.json` pins each shard hash.

The pack includes image, model, animation, world, and audio resources. It excludes executables, source text, logs, local settings, SQL, accounts, and database backups. Source text and JSON tooling are tracked separately in `GameSource/` and `ResourceStudio/`.

After cloning, fetch LFS objects with `git lfs pull`. Run `python ResourceStudio/asset_union_lfs.py restore-pack --manifest AssetPacks/union-2026-12-03/asset-union.json --package AssetPacks/union-2026-12-03 --profile original --destination <new-empty-folder>` to reconstruct one profile into a new folder. Choose `local` or `copied` for the other profiles. The restore tool verifies shard and blob hashes and refuses to overwrite an existing destination.

This is an asset archive, not a playable game by itself. The B238 source is still a development candidate and copied gameplay/save tests remain open. Keep the local originals until a fresh checkout can fetch, restore, build, and enter the world.
