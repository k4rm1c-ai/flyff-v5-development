# Canonical v5 source promotion audit — 2026-12-03

Read-only SHA-256 comparison of the original `repair/Source`, isolated B229 equipment source, B230 typing source, B230 Baby pet source, and selected copied QA runtime files. No source, binary, database, or running process was changed. The copied runtime has binaries/resources but no matching full source tree; hashes tie its pieces to different candidates.

## Source lineage

| Tree | Files | Apparent size | Relationship |
| --- | ---: | ---: | --- |
| Original `repair/Source` | 1,444 | 51.70 MiB | Historical original; 74 files absent and 149 shared files differ relative to B230 Baby. Six original DLLs are absent from that staged tree. |
| `B229EquipBorderUp/Source` | 1,512 | 64.05 MiB | Newer equipment/UI lineage used for the user-passed full inventory frame. |
| `B230TypingOnEquip/Source` | 1,512 | 64.05 MiB | Differs from B229 equipment source only in `WndMessenger.cpp` and `.h`; its typing behavior failed copied two-client QA. |
| `B230BabyPetFamilies/Source` | 1,512 | 64.15 MiB | Adds Baby pet C++/resource content, but began from B225 UI source and regresses later equipment presentation. Its README explicitly marks it not deployable wholesale. |

Relative to B229 equipment, B230 Baby changes **10 files**: `PetAibatt122.cpp/.h`, `MoverSkill.cpp`, `WndField.cpp`, plus `defineItem.h`, `defineObj.h`, `mdlDyna.inc`, `propItem.txt`, `propMover.txt`, `resdata.inc`. Relative to B230 typing it also differs in `WndMessenger.cpp/.h`. This is a narrow but real merge, not a directory replacement.

## Pinned copied-runtime evidence

- Copied `Client/Neuz.exe` SHA-256 `3D030A882C7C2837A4BDB94B800539B1D93C5425A2D22EB3B54557BFC4` matches the B230 typing candidate, whose earlier typing QA failed. It does **not** prove the source was accepted.
- Copied `Server/Resource/WorldServer.exe` SHA-256 `2FD5030716A9358F2A234A11E5E4C9B6B135E550AFBF221C2A2E3AFCBF602848` matches B226 pet crash diagnostics, not the B230 Baby World build (`5046A269...`).
- Copied client/server `mdlDyna.inc` match B229 pet motion fix SHA-256 prefix `DE99ADEF...`; B229 equipment source has an older `mdlDyna.inc` (`2D73C149...`), while B230 Baby has a newer candidate (`3130B8B8...`).
- Copied client `resdata.inc` matches B229 equipment source (`CBE783FA...`); B230 Baby `resdata.inc` differs (`4F6C530E...`). B229 final equipment asset `WndExInventoryEquipTopV5.tga` matches the copied client exactly (SHA-256 `8B6D012A...`).
- `B230TypingOnEquip/Stage-ClientOnly230.ps1` pins the older B229 client as its baseline and the B230 typing binary as the copied target. `B229EquipBorderUp/Stage-AssetOnly229.ps1` pins the passed bottom-row asset without changing Neuz or resdata. These scripts are evidence, not an instruction to stage now.

## Promotion base and merge order

1. Use **B229 equipment UI lineage** as the starting client source and UI resource layout because the user passed the complete frame. Keep its `WndField.cpp`, `resdata.inc`, and final inventory art. Do not overwrite them with B230 Baby's older UI files. Keep B230 typing changes isolated until the desired in-conversation typing/away text passes two-client QA.
2. Merge the Baby pet addition into that base at record/symbol level: the 12 new cage/mover IDs in `defineItem.h`/`defineObj.h`, corresponding `propItem.txt`/`propMover.txt` records, and `mdlDyna.inc` model/motion blocks. Preserve the B229 pet motion repair for the existing 57. Use exact client/server parity and model/animation reference checks; do not replace `resdata.inc` wholesale.
3. Review and merge the three pet code files separately. B230 Baby `PetAibatt122.cpp/.h` and `MoverSkill.cpp` include the cage-use dispatch and B226 model/stand checks; compare against the copied B226 World binary's source before treating them as current. B230 Baby World build succeeded in Release Win32, but that binary was not the copied-runtime World binary and the added 12 families are not gameplay-accepted.
4. Build all seven server targets and Neuz from a single promoted source/resource tree, then generate the matching CoreJson bundle. Run loader/startup checks, Basque and representative new Baby pet gameplay, equipment view, Messenger, ordinary save/rejoin and failure recovery before replacing the original `repair/Source` or uploading it as the final game source.

The current project uses Visual Studio `v143` project files and observed Release Win32 builds (`B230BabyPetFamilies/world-baby-build.log`, `B230TypingOnEquip/neuz-build.log`). `Program/Neurospace.sln` and `Program/Neuz/Neuz.sln` are the server/client solution entry points in the staged trees. A clean combined 9/9 build is **not** established by the two observed single-target logs.

## Release boundary

There is **no single current folder** that both matches the copied test binaries and contains every user-passed feature. The original `repair/Source` is older still. Promotion requires an explicit combined candidate and reviewable file manifest. In particular, the FVS2 ordinary-save activation gate remains false in `PENDING-WORK-2026-12-03.md`; the copied runtime is not a complete release. Keep the newly created Git `studio/foundation` branch limited to tooling until that combined source and its SQL/resource contracts pass their gates.
