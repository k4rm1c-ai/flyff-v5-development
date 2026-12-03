# Game source candidate

`GameSource/` is an exact copy of `RefactoringWorkspace001/B238CoreJsonManifestPin/Source` from the local FlyFF v5 repair workspace, taken on 2026-12-03. It contains the combined B235 gameplay/UI work and the B238 native JSON manifest pin correction. This branch is a **development candidate**, not a final release or a copy of the original pre-Phase-00 files.

The copied QA seven-server stack reached native JSON readiness with B238. The copied Neuz reaches the title scene, but its login window is absent; that issue is open. The B239 isolated save activation candidate and later diagnostics are not included here. Normal runtime files, compiled binaries, client art/model/audio, database contents/backups, local credentials, and machine settings are not in this source snapshot.

On 2026-12-03 the B238 candidate files were also copied into the local `repair/Source` development tree at the user's request. Hash checks found 149 changed files, 74 new files and 1,289 already identical files; six older DLLs found only in `repair/Source` were preserved. This source promotion did not deploy a client or server binary. Both seven-server stacks and Neuz were later stopped. Future source changes should be made in that one development tree and synchronized with `GameSource/` in Git.

Before promotion, resolve the login UI, complete copied client gameplay and save tests, compare this source with the original folder, and run the native JSON release gate against the intended resource bundle. The Resource Studio and its conversion utilities live under `ResourceStudio/`.
