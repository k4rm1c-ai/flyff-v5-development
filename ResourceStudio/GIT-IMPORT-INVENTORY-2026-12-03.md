# Reviewable Git import inventory — 2026-12-03

Read-only inventory of the `repair` tree and the selected copied QA runtime. No file was copied, committed, or pushed. Sizes are apparent bytes, not Git pack sizes. The original `C:\Users\jenca\FlyffOriginalV5` remains a separate historical baseline and was not recursively scanned here.

| Candidate folder | Files | Bytes | Import boundary |
|---|---:|---:|---|
| `repair/Source` | 1,444 | 54,208,864 | Historical base, not the final integrated source |
| `repair/Database` | 11 | 759,239 | Review SQL and redact local login setup |
| `repair/Docs` | 18 | 940,041 | Review concise documentation |
| `repair/Tools` | 8 | 105,884 | Review maintained tools |
| `repair/Tests` | 26 | 218,946 | Keep meaningful tests and fixtures |
| `B235CombinedTyping/Source` | 1,512 | 67,274,220 | Combined feature source, before two JSON pin fixes |
| `B238CoreJsonManifestPin/Source` | 1,512 | 67,274,332 | Latest combined **source candidate** for the staged copied server/client, before B240 diagnostic trace |
| `ResourceStudioCurrent231` | 281 | 36,880,439 | Studio code plus generated catalog, drafts, preview profile and reports; curate before import |
| copied `RuntimeBase/Client` | 18,579 | 1,079,031,849 | Runtime and assets, not a Git source tree |
| copied `RuntimeBase/Server/Resource` | 6,088 | 432,445,536 | Duplicates many Client resources; pin only server-only needs |

No individual file at or above 100 MiB was found in these ten scoped folders. The size risk is the aggregate asset set (~1.51 GB across copied Client and Server Resource), plus duplication. The catalog reported 11,556 byte-identical Client/Server pairs when built; this is a snapshot and should be refreshed before final packaging. Source's 48 `.lib` files total 27,584,142 bytes in the B238 candidate; keep only build-required vendor inputs after a clean build.

## Ownership and current QA status

The root `repair/Source` is older than the integrated B235/B238 source. B235 adds the combined features; B237 corrected JSON header pins, and B238 corrected the JSON manifest pin in both WorldServer and Neuz. B238 is the source candidate to review for the first integrated source batch. B240 adds temporary startup tracing and should remain diagnostic evidence, not the canonical source. The copied QA client currently stalls at the splash screen with `APP_LOGIN` absent after project loading, so B238 is **not gameplay accepted** and should be labeled candidate in Git. Do not replace `repair/Source` or delete historical candidates based solely on this inventory.

## Credential and generated-file review flags

Filename/content pattern checks found credential or login terms in `Database/1.DBSetup.sql`, `2.CHARACTER_STR.sql`, `3.Create-Logins.sql`, `5.Apply-Character-Save-Fix.sql`, and `6.Apply-V5-Database-Compatibility.sql`. This is a review queue, not proof that each contains a secret. The prior database audit specifically flagged local credential material in `1.DBSetup.sql` and `3.Create-Logins.sql`; promote redacted templates only. Root `Source` contains five server `.ini` files and `Program/_Common/World.h.bak`; verify whether INIs embed machine-specific addresses, DSNs, or login settings and exclude the backup header. Studio's generated catalog and reports contain absolute local paths; remove or relativize those before any public upload. Do not upload DPAPI credentials, SQL backups, DB files, logs, dumps, or copied runtime INIs.

## Suggested reviewable batches

1. **Studio source and docs:** `.py`, `.html`, schemas and curated guides; regenerate the 8.2 MB `catalog/files.jsonl`, 0.8 MB references index, Drafts and browser profile locally. Show a staged-file/size/secret report before commit.
2. **Integrated source candidate:** B238 `Source` under a clearly named candidate path, minus generated outputs, local INIs, backup headers, and unneeded libraries. Record exact source hash manifest and build provenance. Do not call it final until login and gameplay gates pass.
3. **Database migrations:** reviewed, non-destructive migrations and fresh-install SQL clearly separated; use redacted examples for login/DSN configuration. Keep binary backups outside Git.
4. **Resource text and metadata:** source-backed JSON tables and reversible text envelopes, plus hash/reference manifests. Keep each converted source file and schema contract together until native JSON loading is verified.
5. **Playable binary assets:** select one authoritative asset snapshot, deduplicate Client/Server pairs, then choose Git LFS or a versioned external archive after checking host quota. A plain Git commit of both copied trees is unsuitable. Keep exact SHA-256 manifest and fetch/verify instructions.

For each batch, inspect `git diff --cached --stat`, the staged filename list, files above 50 MiB, and a content-based secret scan before any push. Repository visibility must be checked explicitly: the user's earlier screenshot showed `Public` selected during creation, while the privacy status of the finished repository was not freshly verified here.
