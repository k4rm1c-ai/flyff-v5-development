# Original + copied QA asset union for Git LFS

Status: **16 compressed asset shards prepared and verified for Git LFS**. The pack preserves the untouched original game, `repair/Run` local environment, and copied QA asset profiles. It covers binary art, model/animation, world and audio extensions selected by `asset_bundle.py`; game executables, SQL, account data, local INIs, logs and secrets are excluded. Source/text resources belong in separate reviewed Git batches.

## Exact measured union

| Measure | Files or bytes |
|---|---:|
| Copied QA Client + Server/Resource asset occurrences | 24,165 files; 1,433,295,798 bytes |
| Original Client + Server/Resource asset occurrences | 24,796 files; 1,488,021,625 bytes |
| Original paths absent from copied QA | 895 files; 62,373,653 bytes |
| Same side/path, different contents | 49 files; 3,265,061 original bytes |
| Same side/path, identical contents | 23,852 files |
| Copied QA paths absent from original | 264 files |
| Content-addressed union | **16,784 unique blobs; 961,865,185 bytes** |
| Duplicate source bytes avoided by one-blob storage | 1,959,452,238 bytes |
| Original asset files at or above 100 MiB | 0 |

The original two-profile manifest, `Json/ASSET-UNION-LFS-PLAN-2026-12-03.json` in the isolated Studio, is 4,287,415 bytes, with SHA-256 `FA16C0003BE9948204F1E5D66662B5A2884E9E0E7FDE02EBE8A3CE20B1004B4F`. It records each original and copied location under a content hash; a same-name original variant is retained when its bytes differ. Locations are relative labels, with no absolute local paths or asset bytes. The copied side reuses a freshly rehashed metadata manifest with zero drift; the original files were hashed while producing this plan. This size is the data payload before Git LFS storage, transfer, and version overhead.

The later `repair/Run` comparison found 24,796 asset paths and 1,488,021,625 bytes, **all byte-identical to `FlyffOriginalV5`** at the same side/path. The three-profile manifest at `AssetPacks/union-2026-12-03/asset-union.json` adds those locations without adding a blob; it is 5,587,704 bytes, SHA-256 `6891DACAFBA1E6B946B3731233839736B4A38E6812701ECF5F17A2EC2878B0C3`. The two-profile manifest above is retained as provenance; the three-profile manifest is the current pack contract.

## Packaging and recovery

`asset_union_lfs.py plan` generated the original manifest; `extend-local` added the third profile without rehashing original/copy files. Its `pack` action verifies every source location before creating a new destination, and writes 16 deterministic compressed ZIP shards keyed by SHA-256 prefix. `restore-pack` verifies all shard and decompressed-blob hashes before reconstructing a selected profile into a new directory. The small synthetic `test_asset_union_lfs.py` passed same-path-different, original-only, local-profile, pack and restore cases. A full-size profile restore has not been run on game data.

The prepared package is `C:\Users\jenca\Documents\Codex\flyff-v5-development\AssetPacks\union-2026-12-03`: 16 ZIP files totaling **460,061,148 bytes**, with the largest 40,382,086 bytes. The package `pack-index.json` is 2,726 bytes, SHA-256 `15F822C68CFF1B6C5B948B73730803AC17118091042550104403FC9473B58603`; it pins every shard hash and the three-profile manifest hash. `verify_asset_zip_pack.py` passed all 16 shard hashes, exact member sets, and all 16,784 decompressed blob hashes/sizes. `sample_asset_pack_restore.py` restored and verified bounded Client and Server samples for each of the three profiles. The ZIP bytes were not changed when the third profile was added; only the two JSON metadata files were atomically replaced.

Example commands for a later reviewed staging run (replace the destination with a new directory):

```powershell
python verify_asset_zip_pack.py 'C:\Users\jenca\Documents\Codex\flyff-v5-development\AssetPacks\union-2026-12-03'
python asset_union_lfs.py restore-pack --manifest 'C:\Users\jenca\Documents\Codex\flyff-v5-development\AssetPacks\union-2026-12-03\asset-union.json' --package 'C:\Users\jenca\Documents\Codex\flyff-v5-development\AssetPacks\union-2026-12-03' --profile local --destination 'C:\path\to\existing-parent\new-local-assets-restored'
```

The LFS rule for this package should target only `AssetPacks/union-2026-12-03/*.zip`, with the two small JSON metadata files in ordinary Git. Review host quota and repository visibility before uploading. If LFS is unsuitable, the same verified ZIP package can go to another versioned remote store and the JSON manifest can stay in Git. Do not replace the original local game or copied QA runtime until a fresh checkout can download the pack, restore the requested profiles, verify hashes, build the selected source, and enter the world.

This is an **asset backup**, not by itself a playable game backup: executable builds, resource text/JSON, source, SQL migrations, local configuration templates and DB backups have separate boundaries and validation. The copied QA client currently stalls before login, so these assets are preserved as candidate evidence rather than declared final.
