# Final Original Git promotion

This runbook applies to `C:\Users\jenca\FlyffOriginalV5` after source, resources, database migrations, installed runtime, and gameplay QA are frozen. The repository branch is `development/current-candidate`. Do not treat `snapshot-manifest.json` or the old repair-workspace `original-promotion-audit.json` as proof of the final Original release.

## Scope and exclusions

`ProjectTools/final_original_promotion.py` maps Original `Source`, `Client`, `Server`, `Database`, `scripts`, `Deploy`, `Docs`, `Tests`, `Tools`, `ResourceStudio`, and the five root README/start/stop files. It excludes build outputs, caches, logs, backups, local database files, keys/certificates, active machine-specific INI/CFG/CONFIG files, and the active voice service JSON. Active SQL data and private configuration must be restored separately from protected local backups; Git restore alone is a code/resource restore.

## Freeze and local checks

1. Finish the Original connected QA and clean shutdown. Freeze source/resources and record installed binary hashes and SQL migration receipts. Resolve the final `Run` versus installed binary manifest before creating the Git manifest.
2. From a clean repository index, run:

   ```powershell
   python ProjectTools/final_original_promotion.py plan
   python ProjectTools/test_final_original_promotion.py
   git lfs version
   ```

3. Generate a fresh SHA manifest only after freeze:

   ```powershell
   python ProjectTools/final_original_promotion.py manifest
   python ProjectTools/final_original_promotion.py verify --side original
   python ProjectTools/final_original_promotion.py lfs-plan
   ```

   Review the manifest's `excluded` list and the LFS plan for local configuration, secrets, oversized text, and unexpected assets. Do not commit a stale manifest after any Original edit.

## Publish

4. Run sync in dry mode first. Review replacements and additions, then execute with `--replace` only for reviewed differences:

   ```powershell
   python ProjectTools/final_original_promotion.py sync --replace
   python ProjectTools/final_original_promotion.py sync --replace --execute
   python ProjectTools/final_original_promotion.py verify --side repo
   ```

5. Review `git status`, `git diff --cached --stat`, and `git lfs ls-files`. Stage only the manifest, selected final Original mapping, and maintained tooling. Keep the old repair audit and unreviewed generated JSON out of the release commit. Commit and push the selected branch with Git LFS enabled.

## Fresh restore gate

6. In a fresh checkout with `git lfs pull`, restore to a new empty review directory, never over the live Original folder:

   ```powershell
   python ProjectTools/final_original_promotion.py restore --destination C:\Path\To\EmptyReview --execute
   python ProjectTools/final_original_promotion.py verify --side restored --destination C:\Path\To\EmptyReview
   ```

7. Verify the restored Source/Client/Server/Database/Studio/tools/scripts and five root files; inspect LFS pointers, native resource hash parity, startup profile templates, and build reproducibility. Restore private INIs/DSNs/SQL backups through the separate local recovery procedure before any live startup. Only then reconsider deleting retired local build folders.
