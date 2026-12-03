# Final Original promotion and restore gate

> Historical planning snapshot. The 33,098-file inventory and the statement that
> server binaries are not installed below describe an earlier checkpoint. The
> current Original runtime and transfer state are recorded in
> `C:\Users\jenca\FlyffOriginalV5\Source\docs\integration\ORIGINAL-TRANSFER-STATUS-2026-12-04.md`.
> Use `FINAL-ORIGINAL-GIT-PROMOTION-RUNBOOK.md` for the final upload and restore
> procedure. No full Git restore has passed yet.

The authoritative game tree is `C:\Users\jenca\FlyffOriginalV5`. The Git checkout is `C:\Users\jenca\Documents\Codex\flyff-v5-development`. This plan is **prepared, not executed**: World, Database, Neuz, voice, and resource edits are still being coordinated. Do not freeze the manifest until the final source/resource checkpoint and the normal Original build gates finish.

`ProjectTools/final_original_promotion.py` copies from these exact Original folders without removing any destination file:

| Original folder | Git destination | Included |
| --- | --- | --- |
| `Source` | `GameSource` | Program source, build projects, bundled third-party build inputs, native resource source, and integration evidence |
| `Client` | `FinalRuntime/Client` | Client assets, CoreJson, native resources, and installed executable/DLLs |
| `Server` | `FinalRuntime/Server` | Seven server programs, assets, CoreJson, and native resources |
| `Database` | `GameDatabase/Original` | SQL scripts, migration descriptions, JSON evidence, and Python tools |

The earlier dry inventory included 33,098 files / about 1.99 GB. A new read-only plan on 2026-12-04 counted 69,412 files / 2,330,568,739 bytes, of which 26,825 files / 1,900,618,991 bytes need Git LFS; 1,875 files were excluded. Source and Studio work is ongoing, so these are not frozen SHA manifest counts. The existing `AssetPacks/union-2026-12-03` is an older compressed snapshot and must not be assumed to cover new Original assets; it stays untouched until a hash comparison proves coverage.

## Explicit exclusions and restore gaps

- SQL `.bak`, `.mdf`, `.ldf`, backup folders, logs, crash dumps, compiler objects, caches, and temporary files are excluded. The Git repository alone cannot restore live SQL data or player saves. Keep a separately verified SQL backup and its restore procedure.
- All active runtime `.ini`, `.cfg`, and `.config` files are excluded as machine-specific settings; explicitly named `.example` templates are included. Active `VoiceRelayService.json` is excluded while `VoiceRelayService.example.json` is included. The SQL login template `Database/Templates/3.Create-Logins.sql` is excluded pending a sanitized template review. A restored client/server needs reviewed local configuration before it can start.
- PEM, DER, CRT, CER, key, PFX, P12, and DPAPI files are excluded. Check whether any excluded third-party test fixture is required for a separate developer test; the game build inputs remain included.
- The script never deletes old Git candidate files. Only paths listed in the frozen manifest are part of the restore proof; an extra tracked file is not silently treated as current.
- Git LFS availability and storage/bandwidth for roughly 1.8 GB are a release gate. GitHub publishes a 10 GiB free LFS allowance for personal Free/Pro accounts, but the current account's remaining allowance has not been retrieved. Confirm its current usage and budget before promotion. The script refuses an executed sync until every LFS-listed path is covered by `.gitattributes`.

## Release sequence

Run from the Git checkout after the Original source and resources are frozen. The `plan` command is read-only and can be repeated while development continues.

```powershell
python ProjectTools\final_original_promotion.py plan
python ProjectTools\final_original_promotion.py manifest
python ProjectTools\final_original_promotion.py verify --side original
python ProjectTools\final_original_promotion.py lfs-plan > ProjectDocs\final-original-lfs-attributes.txt
```

Review the manifest's excluded file list and the LFS plan. Append the reviewed LFS attribute lines to `.gitattributes`, then check the source snapshot for credentials and run the native JSON, grouped JSON, all-text JSON, SQL schema, and normal eight-project build gates. The manifest is SHA-256 pinned; any source change after creation requires a new manifest.

```powershell
python ProjectTools\final_original_promotion.py sync --replace
python ProjectTools\final_original_promotion.py sync --execute --replace
python ProjectTools\final_original_promotion.py verify --side repo
git diff --check
git status --short
```

The first `sync` is a full hash-checked dry run. `--execute` copies files, using a temporary file and SHA-256 check before each replacement; it does not delete extras. Review the staged diff, LFS pointers, and credential scan, then commit and push only the manifest-approved files. Keep a release tag or commit SHA for the restore test.

Use a fresh clone with `git lfs pull` for the restore test. Restore into an empty disposable directory with enough free space, not over the running Original install:

```powershell
python ProjectTools\final_original_promotion.py verify --side repo
python ProjectTools\final_original_promotion.py restore --destination C:\FlyFFRestoreQA
python ProjectTools\final_original_promotion.py restore --destination C:\FlyFFRestoreQA --execute
python ProjectTools\final_original_promotion.py verify --side restored --destination C:\FlyFFRestoreQA
```

Restore verification proves the selected file bytes, not SQL data, local configuration, gameplay, or startup. Reconstitute those separately and run login, world entry, save/re-entry, and selected gameplay checks before declaring the final release restorable.
