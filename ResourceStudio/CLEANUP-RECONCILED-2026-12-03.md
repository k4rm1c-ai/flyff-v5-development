# Reconciled cleanup list — 2026-12-03

Read-only check of the two cleanup audits against the current directory inventory. No deletion occurred. Every listed path still exists, and the tiers contain no duplicate or nested folder paths. Sizes are file logical bytes; actual freed space may differ.

## Ready: retired generated output

**0 folders, 0.000 GiB remain.** The 26 retired `Build`/`BundleTest` folders in the first audit are already absent at this scan; do not expect to reclaim their previously reported 0.55 GiB again. No new retired build folder is currently verified for immediate deletion.


## Browser test caches

**4 folders, 0.044 GiB.** Regenerable, but only remove after Studio preview/browser processes using them have closed.

| GiB | Exact folder |
| ---: | --- |
| 0.010 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\ResourceStudioCurrent231\ChromePreviewProfile` |
| 0.011 | `C:\Users\jenca\AppData\Local\Temp\FlyffStudioHeadless231` |
| 0.011 | `C:\Users\jenca\AppData\Local\Temp\FlyffStudioHeadless232` |
| 0.011 | `C:\Users\jenca\AppData\Local\Temp\FlyffStudioHeadless233` |

## Hold until combined QA and source promotion

**135 folders, 14.549 GiB.** These are additional potential savings, not a current deletion list. They include baseline builds, older run binaries, and copied test runtimes. Inspect unique logs/configuration and verify the final source and rollback before retiring each lineage.

Largest ten exact paths:

| GiB | Exact folder |
| ---: | --- |
| 1.426 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B208Save\TestRuntime` |
| 0.613 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B208Save\TestRuntime.interrupted-20261203-1330` |
| 0.589 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\StabilizationBuild041\Build` |
| 0.589 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\StabilizationBuild040\Build` |
| 0.368 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\ResourceValidation014\EngineCandidate014\Run` |
| 0.267 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B231TypingRoute\Build` |
| 0.202 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B228PetProbe\Build` |
| 0.201 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B227PetCreateTrace\Build` |
| 0.201 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B226PetCrash\Build` |
| 0.201 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\PetLoot119\PetIntegration197\Build` |

The complete 135-folder conditional list is in `CLEANUP-RECONCILED-2026-12-03.json` beside this report.

## Protected

Keep both currently running seven-server runtimes under `ResourceValidation048\LocalAcceptanceRuntime` and `FullDbClone175\RuntimeBase`; B232–B240 active candidates and their backups; the pre-Phase-00 `C:\Users\jenca\FlyffOriginalV5`; SQL data/backups; source and resource trees; and the local Git checkout. These are not included in totals.

## Git storage

A Git push uploads a copy and frees **zero** bytes on this PC by itself. The Git checkout and history consume local space. Only a separately verified upload or source promotion followed by explicit removal of selected local generated outputs recovers disk space.
