# Merged cleanup list — 2026-12-04

Exact paths and evidence. The automatic approval review rejected the assistant deletion attempt with blocked by policy. The user later deleted the seven section A folders manually; a subsequent path check confirmed all seven absent. No section B or C folder was deleted by this audit.

## A. Original QA compiler outputs — approximately 978 MiB

These seven folders contained only old compiler intermediates, debug symbols, or superseded executables. Current installed Original executables exist. No running process used the listed folders. **User deleted all seven; an independent `Test-Path` check found all seven absent.** Parent QA folders were retained.

| Exact folder | Size |
| --- | ---: |
| `C:\Users\jenca\FlyffOriginalV5\Build\Inventory88QA\obj` | 346.0 MiB |
| `C:\Users\jenca\FlyffOriginalV5\Build\Inventory88QA\bin` | 239.2 MiB |
| `C:\Users\jenca\FlyffOriginalV5\Build\ExpBoxQA\obj` | 158.9 MiB |
| `C:\Users\jenca\FlyffOriginalV5\Build\ExpBoxQA\bin` | 10.9 MiB |
| `C:\Users\jenca\FlyffOriginalV5\Build\ResizeQA\Intermediate` | 119.5 MiB |
| `C:\Users\jenca\FlyffOriginalV5\Build\ResizeQA\Client` | 63.5 MiB |
| `C:\Users\jenca\FlyffOriginalV5\Build\StatusQA\CoreServer` | 40.0 MiB |

## B. Historical repair-workspace generated builds — approximately 7.350 GiB

These 37 disjoint folders contain generated build output, with no source/resource files. Delete manually only after Original runtime acceptance, save/recovery, and a fresh Git restore pass. Recheck that no program is running from a listed folder.

| GiB | Files | Exact folder | Reason |
| ---: | ---: | --- | --- |
| 0.600 | 680 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B232CombinedPromotion\Build` | generated build output; 0 source/resource files |
| 0.600 | 680 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B235CombinedTyping\Build` | generated build output; 0 source/resource files |
| 0.600 | 680 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B233CombinedFashion\Build` | generated build output; 0 source/resource files |
| 0.589 | 677 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\StabilizationBuild041\Build` | generated build output; 0 source/resource files |
| 0.589 | 677 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\StabilizationBuild040\Build` | generated build output; 0 source/resource files |
| 0.267 | 410 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B231TypingRoute\Build` | generated build output; 0 source/resource files |
| 0.202 | 357 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B228PetProbe\Build` | generated build output; 0 source/resource files |
| 0.201 | 357 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B227PetCreateTrace\Build` | generated build output; 0 source/resource files |
| 0.201 | 357 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B226PetCrash\Build` | generated build output; 0 source/resource files |
| 0.201 | 357 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\PetLoot119\PetIntegration197\Build` | generated build output; 0 source/resource files |
| 0.201 | 357 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B238CoreJsonManifestPin\Build` | generated build output; 0 source/resource files |
| 0.200 | 357 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B230BabyPetFamilies\Build` | generated build output; 0 source/resource files |
| 0.200 | 357 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B222PetOn221\Build` | generated build output; 0 source/resource files |
| 0.200 | 357 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B223PetUse\Build` | generated build output; 0 source/resource files |
| 0.200 | 359 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\Build` | generated build output; 0 source/resource files |
| 0.157 | 197 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B236Fvs2TestActivation\Build` | generated build output; 0 source/resource files |
| 0.157 | 197 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B239Fvs2OnCoreJson\Build` | generated build output; 0 source/resource files |
| 0.157 | 197 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B220Reconnect\Build` | generated build output; 0 source/resource files |
| 0.157 | 197 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B207Save\Build` | generated build output; 0 source/resource files |
| 0.157 | 197 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B206Save\Build` | generated build output; 0 source/resource files |
| 0.157 | 197 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B202Save\Build` | generated build output; 0 source/resource files |
| 0.157 | 197 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B201Save\Build` | generated build output; 0 source/resource files |
| 0.118 | 232 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B230TypingOnEquip\Build` | generated build output; 0 source/resource files |
| 0.118 | 232 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B226Typing\Build` | generated build output; 0 source/resource files |
| 0.118 | 232 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B240NeuzStartupTrace\Build` | generated build output; 0 source/resource files |
| 0.118 | 232 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B224EquipmentInterior\Build` | generated build output; 0 source/resource files |
| 0.118 | 232 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B223ChatRoutingTyping\Build` | generated build output; 0 source/resource files |
| 0.118 | 232 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B227EquipFullFrame\Build` | generated build output; 0 source/resource files |
| 0.118 | 232 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B234TypingCue\Build` | generated build output; 0 source/resource files |
| 0.118 | 232 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B226EquipTitle\Build` | generated build output; 0 source/resource files |
| 0.118 | 232 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B225ChatEquip\Build` | generated build output; 0 source/resource files |
| 0.083 | 125 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B237CoreJsonPins\Build` | generated build output; 0 source/resource files |
| 0.011 | 28 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B222PetOn221\BundleTest` | generated build output; 0 source/resource files |
| 0.011 | 28 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B223PetUse\BundleTest` | generated build output; 0 source/resource files |
| 0.011 | 28 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B226PetCrash\BundleTest` | generated build output; 0 source/resource files |
| 0.011 | 28 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B227PetCreateTrace\BundleTest` | generated build output; 0 source/resource files |
| 0.011 | 28 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B228PetProbe\BundleTest` | generated build output; 0 source/resource files |

## C. Larger Original QA runtime copy — 1,648.8 MiB, separate decision

C:\Users\jenca\FlyffOriginalV5\Build\Inventory88QA\Runtime

Of 27,451 files, 27,417 (1,569.13 MiB) are byte-identical to current Original Client/Server. Thirty files are older runtime binaries/resources/config/logs. Four tiny QA probe/config files have no counterpart; preserve those if their diagnostic record matters.

The four unique files have now been copied with matching SHA-256 hashes to both `C:\Users\jenca\FlyffOriginalV5\Build\Checks\Inventory88QA-Unique-20261204` and `C:\Users\jenca\FlyffOriginalV5\Database\Backups\Inventory88QA-Unique-20261204`. Both locations are outside this deletion list and the public Git upload. The historical `databaseserver.ini` is intentionally kept out of Git.

Delete this runtime copy manually only after Original inventory/resource acceptance and preservation of the four unique files.

## Keep

Original Client, Server, Source, Database, scripts, ResourceStudio, Tools, Deploy, Docs, Tests, and root launchers; Build Logs/Checks, QA SQL/probe scripts, ExpBoxQA diagnostic source snapshots/backups, and normal program Release compiler caches until deliberately archived. The 146 historical Run folders and other retained repair trees may contain unique source/resource bytes and are not part of this deletion list.

The two source audits are in Original Docs\cleanup. Sizes and presence should be rechecked before deletion.

Process check at this checkpoint: all 45 listed paths existed; 428 processes were inspected and none had an executable or command line under a listed path. No compiler process was running. This does not establish that no arbitrary file handle is open; repeat the check immediately before manual deletion.
