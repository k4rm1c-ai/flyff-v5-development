# Deep retirement scan — 2026-12-04

## User cleanup update, 09:44

The user reported deleting five historical compiler-output `Build` folders. A fresh path check confirms all five are absent: `B232CombinedPromotion`, `B233CombinedFashion`, `B235CombinedTyping`, `StabilizationBuild040`, and `StabilizationBuild041`. Their combined measured size before removal was about 3.0 GiB. The user performed this deletion; this audit did not.

The 45-path table below is the original scan snapshot. **Forty listed paths remain conditional candidates** (about 5.2 GiB by the original measurements). The full Git restore gate remains open: the pushed checkpoint contains 86 raw Git blobs that should be LFS pointers and 22 files with a checkout line-ending mismatch. Corrections are staged locally, but no corrected commit has been pushed or verified from the fresh restore clone yet.

Read-only audit after the full Original candidate push. No deletion was performed by this scan. The seven earlier Original QA compiler-output folders in the merged list are already absent following user-side deletion.

Scope: this pass rechecked the 187 Build/Run/RuntimeBase candidates from the prior repair audit, measured the major Original generated/backup folders, fully hashed the repair root Run copy, and compared the VoiceOpus135 donor to the pushed Original manifest. The 146 other historical Run folders and other retained source/resource trees have not all received a full-file hash comparison; they are deliberately excluded from deletion recommendations.

## Conditional generated-output folders: 45 exact paths, about 8.18 GiB

The 37 previously identified repair-workspace Build/BundleTest folders total 7.350 GiB. The eight additional repair root Build program folders total about 846.7 MiB and contain compiler outputs only; scan found zero source, resource, SQL, INI, TXT, or JSON content files. These are manual deletion candidates only after Original runtime, save/recovery, and fresh Git restore acceptance. The pushed Git candidate is not by itself those three acceptance results.

| GiB | Files | Exact folder | Reason |
| ---: | ---: | --- | --- |
| 0.600 | 680 | `<USER_HOME>\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B232CombinedPromotion\Build` | generated build output; 0 source/resource files |
| 0.600 | 680 | `<USER_HOME>\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B235CombinedTyping\Build` | generated build output; 0 source/resource files |
| 0.600 | 680 | `<USER_HOME>\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B233CombinedFashion\Build` | generated build output; 0 source/resource files |
| 0.589 | 677 | `<USER_HOME>\Documents\Codex\2026-11-25\new-chat-24\repair\StabilizationBuild041\Build` | generated build output; 0 source/resource files |
| 0.589 | 677 | `<USER_HOME>\Documents\Codex\2026-11-25\new-chat-24\repair\StabilizationBuild040\Build` | generated build output; 0 source/resource files |
| 0.267 | 410 | `<USER_HOME>\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B231TypingRoute\Build` | generated build output; 0 source/resource files |
| 0.202 | 357 | `<USER_HOME>\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B228PetProbe\Build` | generated build output; 0 source/resource files |
| 0.201 | 357 | `<USER_HOME>\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B227PetCreateTrace\Build` | generated build output; 0 source/resource files |
| 0.201 | 357 | `<USER_HOME>\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B226PetCrash\Build` | generated build output; 0 source/resource files |
| 0.201 | 357 | `<USER_HOME>\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\PetLoot119\PetIntegration197\Build` | generated build output; 0 source/resource files |
| 0.201 | 357 | `<USER_HOME>\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B238CoreJsonManifestPin\Build` | generated build output; 0 source/resource files |
| 0.200 | 357 | `<USER_HOME>\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B230BabyPetFamilies\Build` | generated build output; 0 source/resource files |
| 0.200 | 357 | `<USER_HOME>\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B222PetOn221\Build` | generated build output; 0 source/resource files |
| 0.200 | 357 | `<USER_HOME>\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B223PetUse\Build` | generated build output; 0 source/resource files |
| 0.200 | 359 | `<USER_HOME>\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\Build` | generated build output; 0 source/resource files |
| 0.157 | 197 | `<USER_HOME>\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B236Fvs2TestActivation\Build` | generated build output; 0 source/resource files |
| 0.157 | 197 | `<USER_HOME>\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B239Fvs2OnCoreJson\Build` | generated build output; 0 source/resource files |
| 0.157 | 197 | `<USER_HOME>\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B220Reconnect\Build` | generated build output; 0 source/resource files |
| 0.157 | 197 | `<USER_HOME>\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B207Save\Build` | generated build output; 0 source/resource files |
| 0.157 | 197 | `<USER_HOME>\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B206Save\Build` | generated build output; 0 source/resource files |
| 0.157 | 197 | `<USER_HOME>\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B202Save\Build` | generated build output; 0 source/resource files |
| 0.157 | 197 | `<USER_HOME>\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B201Save\Build` | generated build output; 0 source/resource files |
| 0.118 | 232 | `<USER_HOME>\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B230TypingOnEquip\Build` | generated build output; 0 source/resource files |
| 0.118 | 232 | `<USER_HOME>\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B226Typing\Build` | generated build output; 0 source/resource files |
| 0.118 | 232 | `<USER_HOME>\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B240NeuzStartupTrace\Build` | generated build output; 0 source/resource files |
| 0.118 | 232 | `<USER_HOME>\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B224EquipmentInterior\Build` | generated build output; 0 source/resource files |
| 0.118 | 232 | `<USER_HOME>\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B223ChatRoutingTyping\Build` | generated build output; 0 source/resource files |
| 0.118 | 232 | `<USER_HOME>\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B227EquipFullFrame\Build` | generated build output; 0 source/resource files |
| 0.118 | 232 | `<USER_HOME>\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B234TypingCue\Build` | generated build output; 0 source/resource files |
| 0.118 | 232 | `<USER_HOME>\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B226EquipTitle\Build` | generated build output; 0 source/resource files |
| 0.118 | 232 | `<USER_HOME>\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B225ChatEquip\Build` | generated build output; 0 source/resource files |
| 0.083 | 125 | `<USER_HOME>\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B237CoreJsonPins\Build` | generated build output; 0 source/resource files |
| 0.011 | 28 | `<USER_HOME>\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B222PetOn221\BundleTest` | generated build output; 0 source/resource files |
| 0.011 | 28 | `<USER_HOME>\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B223PetUse\BundleTest` | generated build output; 0 source/resource files |
| 0.011 | 28 | `<USER_HOME>\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B226PetCrash\BundleTest` | generated build output; 0 source/resource files |
| 0.011 | 28 | `<USER_HOME>\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B227PetCreateTrace\BundleTest` | generated build output; 0 source/resource files |
| 0.011 | 28 | `<USER_HOME>\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B228PetProbe\BundleTest` | generated build output; 0 source/resource files |

| MiB | Exact additional folder | Reason |
| ---: | --- | --- |
| 86.7 | <USER_HOME>\Documents\Codex\2026-11-25\new-chat-24\repair\Build\AccountServer | generated compiler artifacts only |
| 78.2 | <USER_HOME>\Documents\Codex\2026-11-25\new-chat-24\repair\Build\CacheServer | generated compiler artifacts only |
| 78.5 | <USER_HOME>\Documents\Codex\2026-11-25\new-chat-24\repair\Build\Certifier | generated compiler artifacts only |
| 94.3 | <USER_HOME>\Documents\Codex\2026-11-25\new-chat-24\repair\Build\CoreServer | generated compiler artifacts only |
| 113.3 | <USER_HOME>\Documents\Codex\2026-11-25\new-chat-24\repair\Build\DatabaseServer | generated compiler artifacts only |
| 77.6 | <USER_HOME>\Documents\Codex\2026-11-25\new-chat-24\repair\Build\LoginServer | generated compiler artifacts only |
| 161.2 | <USER_HOME>\Documents\Codex\2026-11-25\new-chat-24\repair\Build\Neuz | generated compiler artifacts only |
| 156.9 | <USER_HOME>\Documents\Codex\2026-11-25\new-chat-24\repair\Build\WorldServer | generated compiler artifacts only |

## Larger copies with unmatched historical bytes: retain

Repair root Run: <USER_HOME>\Documents\Codex\2026-11-25\new-chat-24\repair\Run — 25,319 files, about 1.83 GiB. Hash comparison to the pushed Original manifest found 25,180 same-relative exact files (1,494.66 MB), three same-content files elsewhere, and eight excluded-but-current exact files. It also found 101 same-relative differing files (59.58 MB), 20 files absent from current Original/Git snapshot (414.54 MB, chiefly nine PDBs), and seven excluded-current differing config/log files. The differing resource definitions and symbolic backups mean the entire Run copy is not yet a deletion recommendation. Details: REPAIR-RUN-HASH-AUDIT-2026-12-04.json.

VoiceOpus135 donor: <USER_HOME>\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\VoiceOpus135 — about 175 MiB. Hash comparison found 8,591 exact files (132.65 MB) and 188 unmatched files (55.36 MB), including the CMake download archive and donor Git/test/source material. Retain until unmatched files are classified or preserved.

Original Inventory88QA Runtime: <USER_HOME>\FlyffOriginalV5\Build\Inventory88QA\Runtime — about 1,648.8 MiB. The four QA-only files have two SHA-matched preservation copies under Original Build\Checks and Database\Backups. The runtime copy still needs inventory/resource acceptance before removal; the preservation alone is not that acceptance.

## Original folders to retain

Original Build is 2.24 GiB after the seven user-deleted QA subfolders. Its remaining Inventory88QA runtime copy is about 1.65 GiB; normal eight-program Release caches total about 0.59 GiB and will regenerate. Keep Build\Logs, Build\Checks, ExpBoxQA diagnostic source/backups, and QA SQL/probes. Original Run is about 0.46 GiB and contains the latest built game/voice binaries, logs, compiler outputs, and local voice test key/certs; retain while install/rebuild is active.

Keep Original Server\Backups (0.11 GiB), Database\Backups (0.08 GiB, including protected QA copies), ResourceStudio\Backups (0.08 GiB), and Source\docs\integration\backups (0.16 GiB) until release and recovery checks are accepted. Do not publish private configs/keys.

## Process-path check and limitations

At scan time, all 48 tested paths (45 generated candidates plus repair Run, VoiceOpus135, Inventory88QA Runtime) existed. Among 439 running processes, zero executable or command-line paths pointed inside them, excluding the scanner process itself. This does not prove that no process has an open file handle or working directory inside those folders; handle.exe was unavailable. Recheck immediately before manual deletion.

Automatic approval review blocked an earlier assistant deletion attempt. Do not retry it through another command. This report provides paths and evidence for the user to review manually.
