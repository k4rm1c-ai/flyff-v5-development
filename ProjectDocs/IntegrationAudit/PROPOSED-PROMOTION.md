# Candidate-to-Original consolidation map

This is a **read-only plan**. `promotion-dryrun.json` contains the byte-level donor and Original hashes for 2,727 candidate file rows. The inventory covers B216, B229, B230, B233 and B238 payloads; the separate full-candidate audit covers earlier Phase and Stabilization folders. Nothing in this folder installs files.

## Exact donor lineage

| Area | Proposed donor | Acceptance/evidence | Collision decision |
| --- | --- | --- | --- |
| Source | B238 `Source` | Original `Source` already matches all 1,512 files; direct Release build passed | Retain current Original source |
| Chat and Inspect Equipment UI | B229 `ResourceCandidate/Client` plus its matching Neuz for a baseline test | User passed B229 Inspect Equipment frame and earlier B216 chat | Use B229 `resdata.inc` (`CBE783FA…`) and `ResData.h` (`25885906…`), with B229 UI art. B233 retains these exact UI bytes. B238 changes both files and the mixed version crashed. |
| Item, mover, Baby pet, fashion definitions | B233 `ResourceCandidate/Client` **and** `ResourceCandidate/Server/Resource` | B230/B233 source/build/static validation; Baby family and fashion box gameplay acceptance still open | B233 and B238 hashes are identical for paired `defineItem.h`, `defineObj.h`, `mdlDyna.inc`, `propItem.txt`, `propMover.txt`, and `propPackItem.inc`. Promote both sides together with matching server/client code, not one side. |
| Typed gameplay JSON | B233 `RuntimeBundle` | Native loader and B238 pin checks passed | Install the same five files under both `Client/CoreJson` and `Server/Resource/CoreJson`; current Original lacks both folders. |
| Executables | Build from Original source and matched resource selection | Direct build passed, but selected runtime bundle has not passed Original world/logout/save | Keep current installed server binaries until the DB/save gate is tested; do not use B239's copied-only pair in Original. |
| Database | Original `Database/PendingMigrations` | Source scripts present; Original SQL has not been migrated | Reconcile idempotent migration and seed against restored Original DB copy before applying to live Original DB. |

## Conflicts that require an explicit choice

The 18 same-path donor conflicts are: seven Client native resource paths, seven paired Server resource paths, `Client/ResData.h`, `Client/resdata.inc`, `Client/Neuz.exe`, and `Server/Resource/WorldServer.exe`. The selected UI baseline is B229; the selected content definition baseline is B233. B238 source is retained. The final binary must be built and checked against the **selected** resource profile. There is no evidence that simply mixing B229 resource files with B238 Neuz is safe; the recent copied world-entry chat crash shows this is an active compatibility gate.

## Safe transfer procedure

1. Freeze Original client/server processes and verify no pending save journals or logged-in characters. Hash every target that will be replaced and copy it to a separate recovery directory; record absent target paths as absent.
2. Stage the selected donor files in one fixed staging directory inside Original, preserving relative Client and Server paths. Validate Client/Server paired native definitions byte for byte, all referenced art, unique applet/control IDs, and CoreJson pins **before** copying into installed locations.
3. Apply an atomic file-by-file transfer from that fixed staging directory to Original with a manifest of expected source and installed hashes. Do not copy candidate-specific INIs, DSNs, logs, passwords, save journals or databases.
4. Build from Original `Source` to its fixed `Run`; install only a matched client/server executable set after the database and save gate is ready. Test login, world entry, accepted UI, pet/fashion representative cases, logout/rejoin, SQL save/recovery, then the full regression list. Roll back from the recorded backups if any gate fails.

The B230/B233 content is **not yet a user-passed gameplay checkpoint**, even though the earlier Basque pet and Inspect Equipment tests passed. B239 ordinary-save activation is copied-test-only and is excluded from this promotion map.
