# Cleanup groups after content check — 2026-12-03

Read-only rescan after the reported Rioka deletion. All paths below existed at this scan. No files or processes were changed. The Rioka folders are absent from this report. C: had 18,464,342,016 free bytes (17.20 GiB) when checked.

## What can be cleaned now

The first audit’s 26 retired generated folders are already absent. The only remaining regenerable cache group is **0.044 GiB** across 4 browser profiles. Close their Studio preview/browser processes before removing them.

| GiB | Exact path |
| ---: | --- |
| 0.010 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\ResourceStudioCurrent231\ChromePreviewProfile` |
| 0.011 | `C:\Users\jenca\AppData\Local\Temp\FlyffStudioHeadless231` |
| 0.011 | `C:\Users\jenca\AppData\Local\Temp\FlyffStudioHeadless232` |
| 0.011 | `C:\Users\jenca\AppData\Local\Temp\FlyffStudioHeadless233` |

## After final QA and source promotion

**125 folders; 12.035 GiB.** These folders contain only compiled output types (`.exe`, `.dll`, `.pdb`, `.obj`, `.pch`, `.tlog`, build recipes and similar). No source/config/log/resource extension was observed inside them. Preserve the final source, release binaries, and rollback copy elsewhere first; confirm no process runs from these exact paths. They are the strongest cleanup group after promotion.

Largest ten:

| GiB | Exact path |
| ---: | --- |
| 0.589 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\StabilizationBuild041\Build` |
| 0.589 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\StabilizationBuild040\Build` |
| 0.368 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\ResourceValidation014\EngineCandidate014\Run` |
| 0.267 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B231TypingRoute\Build` |
| 0.202 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B228PetProbe\Build` |
| 0.201 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B227PetCreateTrace\Build` |
| 0.201 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B226PetCrash\Build` |
| 0.201 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\PetLoot119\PetIntegration197\Build` |
| 0.200 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B230BabyPetFamilies\Build` |
| 0.200 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B222PetOn221\Build` |

**Hold for evidence review: 8 mixed folders; 0.474 GiB.** They include build logs or test bundle data beyond compiled output. Inspect or retain their unique logs, macros, ID/name/text/TSV artifacts before deleting any whole folder.

| GiB | Exact path |
| ---: | --- |
| 0.200 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\Build` |
| 0.199 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\PetLoot119\PetIntegration138\BundleTest` |
| 0.019 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\PetLoot119\PetIntegration197\BundleTest` |
| 0.011 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B222PetOn221\BundleTest` |
| 0.011 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B223PetUse\BundleTest` |
| 0.011 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B226PetCrash\BundleTest` |
| 0.011 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B227PetCreateTrace\BundleTest` |
| 0.011 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B228PetProbe\BundleTest` |

**Hold copied runtimes: 2 folders; 2.040 GiB.** These contain client models/resources and runtime settings/logs, not just compiled binaries. Compare configuration and evidence, verify no process uses them, and retain the final runtime before considering them.

| GiB | Exact path |
| ---: | --- |
| 1.426 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B208Save\TestRuntime` |
| 0.613 | `C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\B208Save\TestRuntime.interrupted-20261203-1330` |

The accompanying JSON lists all 125 generated-only exact paths and their observed file extensions. These categories do not overlap. Active normal/copied seven-server runtimes, B232–B240 candidate lineages, source/resource trees, SQL backups, and original game files are outside these cleanup groups. Git push alone does not reduce local disk use.
