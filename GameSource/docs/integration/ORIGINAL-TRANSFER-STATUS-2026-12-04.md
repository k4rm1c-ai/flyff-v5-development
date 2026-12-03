# Original game transfer status — 2026-12-04

`C:\Users\jenca\FlyffOriginalV5` is the canonical game tree. Normal builds write to its `Run` directory; installed client and server binaries live in its `Client` and `Server` directories. No copied game tree is needed for the next build or test.

## Installed in the Original runtime

The coordinated 10-binary Original build was installed and checked against `inventory88-final-build-manifest.json`. It includes 88-slot inventory, Socket V2 (1H 4, 2H 8, shield 4), EXP Box and navigator marker, PK item drops and claim/recovery, party/nearby voice, looter-pet menu, moon events, NPC upgrade routing, and the accepted client/social/UI work. The live character database has the matching inventory, socket, EXP Box, and PK migrations. The Original relay and seven servers started with their expected listeners; Neuz is open for user gameplay testing.

Paired Original resources contain 28 imported V21 rides and 161 V15/V21 fashion boxes with 644 parts. The 11 grouped JSON domains generate paired native resources, and the Studio has Resource, Client, Server, Database, and Source centers. These are transfer/build facts, not a claim that every gameplay path or editor has been accepted.

The Studio now also has native O3D model preview, a safe motion-description draft editor, searchable C++/packet/SQL source symbols, dated Phase 00-to-End evidence, and read-only database health. The safe all-text export is byte-exact for 508/508 eligible files. Binary images/models/world/audio remain native files with JSON metadata and specialized previews; a full semantic editor for every format is not yet complete.

DatabaseServer writes bounded, rotating `SaveAudit.jsonl` records after save work, including SQL retry and journal retirement events. This is a JSON event log for tracking saves; the authoritative player data remains in SQL and the recovery journal.

Voice is currently configured for local two-client QA through a loopback TLS relay and a short-lived localhost test certificate. Its party/nearby code is installed, but audible in-game QA and a separately provisioned public endpoint/certificate are still required before remote players can use it.

## Coordinated Original update installed at 04:34

At 2026-12-04 04:15 Manila time, a fresh normal Original eight-program and two-voice-tool `BuildOnly` run passed. The 10-binary manifest has source fingerprint `B2CFE7313DA1C3392B0C0487B233D136406184B892824A51B9C3F1E0D09FF37F`. At 04:20, Neuz closed normally at login, all seven servers closed normally, and the matched set was installed with a previous-binary backup at `Server/Backups/inventory88-install-20261204-042009`. All ten installed hashes match that manifest. The seven servers and relay then restarted from Original and all expected listeners were present; Neuz reopened from Original. Client and World CoreJson readiness hashes and row counts match. Connected gameplay on this new build remains in progress.

At 04:30 the eight native-model Baby pet icons were applied to the three Original `propItem.txt` copies and Client item assets, with paired grouped JSON and CoreJson regeneration. Backup: `ResourceStudio/Backups/native-baby-icons-20261204-043003`. A second normal Original 10-binary build passed and was installed at 04:34; previous binaries are backed up at `Server/Backups/inventory88-install-20261204-043356`. Current source fingerprint is `11725A16C8F5821CB452C55399717F016EB5FD70DF509064519C46C0080F08E4`, and all ten installed hashes match. The seven servers and relay restarted with every expected listener; Client and World report matching CoreJson READY manifest `916bdbbb...`. No new ranking/error entry appeared. This is the current live QA build.

`Stop Servers.bat` now calls `scripts/Stop-OriginalGracefully.ps1`: it refuses shutdown while Neuz is open, closes Original server windows in reverse dependency order, waits for each exit, and never force-kills a game server by default. Its read-only preflight correctly refused the current open client.

- DatabaseServer: the final profile now selects `RANKING_DBF` instead of an old copied ranking database name. The updated binary is installed; the previous 03:49 ranking error did not recur on the 04:20 startup.
- CoreServer and WorldServer: `/rb self|name` and `/rball` now apply the V15 Assist/RM buff set through an authenticated route. Explicit removal remains `/removebuff` and `/removebuffall`. The matched binaries are installed; gameplay and authority checks are still open.
- CoreServer and WorldServer also validate `/sulvl`, `/sujob`, and `/sujoblvl` level/job bounds and argument counts. The job-change scroll and level-down floor of 15 were already in Original source.
- Neuz: the normal Original Release build passed with the shared command aliases and source-only renderer forwarding changes, and the matched binary is installed. The renderer changes still use Direct3D 9 and do not constitute a Direct3D 12 or Vulkan port.

## Acceptance still needed

1. World entry, saved level/items/taskbar, 88-slot boundaries, save and re-entry on the installed Original runtime.
2. Two-client Messenger and voice; pet Hide menu; moon GM/timer/rates; imported ride and fashion; job-change, Forgive, protection, level-down floor, and NPC upgrade outcomes.
3. EXP Box after a level-11-or-higher monster death with actual EXP loss: box, owner marker, claim, save/re-entry, and restart recovery.
4. PK item drops and claims including equipped, virtual, quest/protected, and eight-card items; socket insertion/effects/persistence.
5. Confirm the ranking startup error stays absent and test `/rb`/`/rball` gameplay and authority.
6. Freeze and push the final Original tree to Git, then prove a fresh restore before historical build cleanup. Current cleanup candidates are in `Docs/cleanup/REPAIR-POST-TRANSFER-DELETION-LIST.md`; none were deleted by this audit.

## Data-limited and long-range work

The donor audit blocks 116 additional rides and 35 fashion groups because complete compatible rows/assets are unavailable or v5 lacks the ride kind. These are not silently fabricated. Full 64-bit client, Direct3D 12/Vulkan rendering, native Linux servers, and Docker deployment remain platform projects, described in `platform-modernization-feasibility-2026-12-04.md`; compile-only seams do not make those ports runnable.

The 65 Baby pet families and eight newly rendered 32×32 DDS model portraits are installed in the Original resources. Original Resource Studio previews the exact O3D meshes and can rotate them. In-game icon appearance and pet behavior on this matched build remain to be checked.

Earlier notes such as `pending-feature-transfer.md` and the opening of `exp-box-transfer-2026-12-03.md` describe earlier states. Use this checkpoint with the current source, installed manifest, SQL postchecks, and live logs for release decisions.
