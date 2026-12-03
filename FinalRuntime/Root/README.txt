FlyFF V5 - original game (repaired build), local test server
=============================================================

Double-click:
  Start Servers and Game.bat   start the 7 servers (about 1 minute), then the game
  Start Servers.bat            servers only
  Start Game.bat               game only (servers must be running)
  Stop Servers.bat             close the game and all servers

Logging in:
  Accounts are in C:\Users\jenca\FlyffKit\data\test-accounts.txt
  (v5test1 = game master, v5test2 = normal player).
  After logging in, pick "Iblis" and press Next straight away:
  the login server drops an idle connection after a few seconds.

Folders:
  Client\    the game (Neuz.exe)
  Server\    Program\  Account, Cache, Certifier, Core, Login servers
             Resource\ World and Database servers + game data
             script\   server settings (WorldServer.ini is also in Resource\,
                       which is the copy the world server reads)
  scripts\   the PowerShell scripts behind the .bat files

Database: SQL Server instance .\CIFRAPORTDEV, ODBC entries v5orig_login,
v5orig_log01 and v5orig_character01.

Source of these files: the repair folder
  C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\Run
Local configuration difference: the server .ini files use the ODBC names v5orig_* (the repair uses login / log01 / character01). The owner-approved DatabaseServer save fix is now synchronized in the owning source, repair Run bundle and this runtime; see the dated note below. Other historical repair/deployment notes remain applicable.
Removed for launching (in the Recycle Bin on 26 Nov 2026): debug symbols
(.pdb), old logs, uninstaller, updater, developer ResourceTool.







Approved original save-transaction fix - 27 Nov 2026

===================================================

The sections above describe historical cumulative-v3 work and its validation limits. This dated follow-up records a separately approved source/runtime correction; it does not rewrite those historical build claims or certify unrelated gameplay.



The defect was in CQuery::BeginTransaction: after selecting ODBC SQL_AUTOCOMMIT_OFF, it also issued explicit BEGIN TRANSACTION. ODBC manual-commit mode already starts the transaction on its first statement. With ODBC Driver 17 the extra BEGIN produced @@TRANCOUNT=2; SQLEndTran(SQL_COMMIT) could report success while the update was subsequently rolled back. The narrow fix removes only that redundant explicit-BEGIN block and documents the driver-owned transaction. Existing failed-batch, rollback and ambiguous-commit protections are retained.



The owner approved original-server backup, installation and restart, then explicitly requested that the fixes be applied directly to the game source files. The owning source is:



C:/Users/jenca/Documents/Codex/2026-11-25/new-chat-24/repair/Source/Program/_Database/Query.cpp



SHA256: 19f0db0dcfcfe902d5ad69909f88747cd15f7a68d5e11620bde024f19ec329c4.



The isolated Release/Win32 DatabaseServer build was reviewed before installation. Both the bundled reference executable repair/Run/Server/Resource/DatabaseServer.exe and original runtime executable C:/Users/jenca/FlyffOriginalV5/Server/Resource/DatabaseServer.exe now match that reviewed candidate, SHA256 d35b652881887f3f855b1116c5745f228d8f0a303c44c164c57211d7d7b2f1e8.



The old runtime executable is retained at C:/Users/jenca/FlyffKit-source/parity/m4-skills/original-save-backups/20261127-101844/DatabaseServer-before-savefix.exe; the old bundled executable is retained alongside it as Reference-Run-DatabaseServer-before-savefix.exe. Both retained files were rehashed for this note and match pre-fix SHA256 473736ed080f0f471482229cf71b0582ae9defaa0056b9963a4f12b649a9b8a9. The earlier application record also preserves the four pre-install SQL backup paths and their successful RESTORE VERIFYONLY results.



Evidence: actual original and patched CQuery implementations against session-local SQL #temp tables reproduced the faulty commit (value 1 after reported commit) and proved the correction (value 10 retained). The post-edit native fault suite passed 306 actual CQuery checks with 257/257 handles balanced and no SQL connections; compiling those tests against the backed-up old wrapper failed the new explicit-BEGIN regression as expected. These focused checks do not claim comprehensive live-game coverage.



Application and regression records are in C:/Users/jenca/Documents/Codex/2026-11-27/files-pasted-by-the-user-you/outputs/original-savefix-application.json, outputs/original-save-fix-source-regression-20261127/, and outputs/original-databaseserver-save-fix-20261127-101426/. See the dated follow-up in Docs/followup-persistence-results.md and REPAIR_VALIDATION.md. The separate browser M4.5 work was not deployed. This ledger/README update performs no restart or runtime binary change.



2026-11-27 owner-approved unlimited original client instances

The owner requested removal of the second-instance restriction directly in the game source. The active __SMUTEX / __MASTER startup block created the named mutex neuz and refused startup with ERROR_ALREADY_EXISTS. The owning file is repair/Source/Program/Neuz/NeuzMsgProc.cpp. That block is removed; the legacy g_hMutex symbol is explicitly NULL because the guarded exception cleanup still references it. Authentication, account-session policy, game rules, and server code are unchanged. There is no replacement instance-count limit.

Source SHA256: 9e13ff242a79df873f926006e203663900efae8c428cfd24249d1f0372b98733.
Release/Win32 build passed. Both repair/Run/Client/Neuz.exe and C:/Users/jenca/FlyffOriginalV5/Client/Neuz.exe now match the verified executable SHA256 5cbe218c06ac96643bafc0d1c89afa4a5fe47ee2570e213d236ee98fe96ad803. The embedded execution manifest is asInvoker / uiAccess=false; no administrator rights are required. Original servers and browser-kit deployment were not changed.

Old runtime and bundled client executables are retained in C:\Users\jenca\FlyffKit-source\parity\m4-skills\original-client-backups\20261127-135953 as Neuz-before-unlimited.exe and Reference-Run-Neuz-before-unlimited.exe, each SHA256 a6e253f2ec5182ee12b875d8a510604582414d846d1dcc5eacc4919caf2385a2. Pre-edit ledger/README copies are also retained. The owning source backup and patch are in C:\Users\jenca\Documents\Codex\2026-11-27\files-pasted-by-the-user-you\outputs\M4.6-unlimited-client-review. The superseded renamed-mutex experiment was never installed.

Build, hash, source-difference, and subsequent live multiple-instance evidence: C:\Users\jenca\Documents\Codex\2026-11-27\files-pasted-by-the-user-you/outputs/M4.6-unlimited-client-review and outputs/M4.6-unlimited-client-application.json. Live verification results are recorded separately after installation; no unlimited hardware-capacity claim is implied.





## 2026-11-27 owner-approved teleport and summon SOURCE correction



The owner explicitly requested both teleport and summon be fixed directly in the source. Core's CPlayer.dpid was initialized to DPID_UNKNOWN and never populated, but the repaired command handlers compared their sender against it and routed through it. Named teleport also fell through into numeric parsing.



The owning source now uses dedicated Cache-authenticated session/World routing, Core-issued session generations and exact transfer revisions. Transfers unbind before handoff and bind only after the destination World confirms a successful authenticated join. Named teleport uses a one-use, session-bound response; stale/replayed/unsolicited replies are rejected. Named self-targeting reports locally without movement. Existing GM authority rules, numeric teleport and legacy ModifyMode behavior are retained.



Nineteen owning source files are updated and backed up. Full paths and before/after hashes: C:\Users\jenca\Documents\Codex\2026-11-27\files-pasted-by-the-user-you\outputs\Original-teleport-summon-fix/source-manifest.json (SHA256 3c7c696df642e88dc87eb5e6aab55a880707ec637927da7d572b3345368e607b); exact patch, before/after source snapshots and test evidence are beside it. The original constructor failure is documented separately in this chat outputs/Original-summon-code-review.



Validation: 320 focused native assertions plus identical-output replay; independent source review; actual Release/Win32 Cache, Core and World builds; legacy native suites39+39 and lifecycle29, with unsafe-pointer rejection in both archive variants. All three manifests are asInvoker/uiAccess=false, with no Windows administrator requirement.



Verified candidate executable SHA256:

CacheServer 43967f5c97c370c66048aa0aa94e41533f018e112980e00e7a5b320a8213494b

CoreServer 984dde109512698ff09e28d585fcdc41dba5e50ff632cfcbec10b9540b2542bf

WorldServer 9a2a34d3caee785f744010b0268041d25950ff63b74cddea5fb617c580aa8d5a



STATUS: SOURCE APPLIED, VERIFIED CANDIDATES READY, RUNTIME ACTIVATION NOT YET APPROVED. Original and repair-bundle executables are unchanged; no server restart, SQL edit, schema change or browser-kit deployment has occurred for this correction. The earlier DatabaseServer save fix and unlimited Neuz client remain installed. Source backups are retained; the old running server EXEs remain in place. Runtime application will require separately approved backups and restart.



The native harness uses declared transport/player/map/lock/scanner fixtures. New command metadata and fixed transfer prefix are checked before allocation; the inherited opaque serialized player body is outside this fix. A successful build/harness is not a live-game success claim.





## 2026-11-27 approved teleport/summon runtime activation



After the concrete four-original-database/binary backup, verified-package installation and original-server restart request, the owner replied Please continue. The source correction is now installed in both FlyffOriginalV5 and repair/Run for CacheServer, CoreServer and WorldServer. Both clients had logged out/saved and quit normally before backup and restart. No direct SQL character/job/skill/inventory/authority edits were used.



Verified ZIP SHA256: 62345c44dc806fa7166fdeb638f4bf70c360810abe4188870f156493f8d0d271. All101 internal hashes and ZIP CRC were checked before extracting to a fresh FlyffKit-source temp folder. Only the verified extracted candidates were used.



Installed executable SHA256:

CacheServer: 43967f5c97c370c66048aa0aa94e41533f018e112980e00e7a5b320a8213494b

CoreServer: 984dde109512698ff09e28d585fcdc41dba5e50ff632cfcbec10b9540b2542bf

WorldServer: 9a2a34d3caee785f744010b0268041d25950ff63b74cddea5fb617c580aa8d5a



All six old original/reference executables are retained and hash-verified under:

C:/Users/jenca/FlyffKit-source/parity/m4-skills/original-command-backups/20261127-150837

The directory also retains the pre-activation README and fix ledger. Source backups remain in this chat outputs/Original-teleport-summon-fix/backups.



Database backups:

ACCOUNT_DBF: C:\Program Files\Microsoft SQL Server\MSSQL16.CIFRAPORTDEV\MSSQL\Backup\FlyffOriginalV5-commandfix-before-ACCOUNT_DBF-20261127-150837.bak (COPY_ONLY/CHECKSUM; RESTORE VERIFYONLY passed)

CHARACTER_01_DBF: C:\Program Files\Microsoft SQL Server\MSSQL16.CIFRAPORTDEV\MSSQL\Backup\FlyffOriginalV5-commandfix-before-CHARACTER_01_DBF-20261127-150837.bak (COPY_ONLY/CHECKSUM; RESTORE VERIFYONLY passed)

LOGGING_01_DBF: C:\Program Files\Microsoft SQL Server\MSSQL16.CIFRAPORTDEV\MSSQL\Backup\FlyffOriginalV5-commandfix-before-LOGGING_01_DBF-20261127-150837.bak (COPY_ONLY/CHECKSUM; RESTORE VERIFYONLY passed)

RANKING_DBF: C:\Program Files\Microsoft SQL Server\MSSQL16.CIFRAPORTDEV\MSSQL\Backup\FlyffOriginalV5-commandfix-before-RANKING_DBF-20261127-150837.bak (COPY_ONLY/CHECKSUM; RESTORE VERIFYONLY passed)



All seven original servers were restarted from FlyffOriginalV5 in order and remain running; all twelve expected original TCP listeners were observed. The earlier DatabaseServer save fix and unlimited-instance Neuz binary are unchanged. Candidate manifests are asInvoker/uiAccess=false; no new Windows administrator rights, configuration/security changes or downloads were needed. The browser kit and its two server processes were not deployed or restarted.



STATUS: RUNTIME INSTALLED; in-game teleport/summon and original Resurrection checks are being recorded separately. See this chat outputs/original-command-activation.json and Original-command-activation-report.md for the current application/live evidence. The immutable review ZIP's source-only/pre-install status is historical; this dated entry supersedes it for the running installation.


Approved original GM/client v2 activation - 2026-11-27 16:50 Manila
==================================================================
Owner approved the concrete backup/install/restart/live-check request with "Please proceed." The immutable Original-GM-client-v2.zip was rehashed before extraction and installation:
C:\Users\jenca\Documents\Codex\2026-11-27\files-pasted-by-the-user-you\outputs\Original-GM-client-v2.zip
SHA256 cfcb76c3dac765698c6e43cd5fb55ad5a414bf782a0616f0e63e7844353b019f
All 311 internal hashes/CRC/safe paths and 47 owning source inputs were verified. Both test characters logged out normally; saved SQL state was confirmed before stopping the original servers.
Four SQL COPY_ONLY/CHECKSUM backups passed RESTORE VERIFYONLY. Rollback copies of all seven server executables, Neuz and resdata.inc in both runtime/reference were hashed before replacement.
Retained rollback file directory: C:\Users\jenca\FlyffKit-source\parity\m4-skills\original-gm-v2-backups\20261127-164547
SQL backup files:
C:\Program Files\Microsoft SQL Server\MSSQL16.CIFRAPORTDEV\MSSQL\Backup\FlyffOriginalV5-GMv2-before-ACCOUNT_DBF-20261127-164547.bak
C:\Program Files\Microsoft SQL Server\MSSQL16.CIFRAPORTDEV\MSSQL\Backup\FlyffOriginalV5-GMv2-before-CHARACTER_01_DBF-20261127-164547.bak
C:\Program Files\Microsoft SQL Server\MSSQL16.CIFRAPORTDEV\MSSQL\Backup\FlyffOriginalV5-GMv2-before-LOGGING_01_DBF-20261127-164547.bak
C:\Program Files\Microsoft SQL Server\MSSQL16.CIFRAPORTDEV\MSSQL\Backup\FlyffOriginalV5-GMv2-before-RANKING_DBF-20261127-164547.bak
Installed files (both original runtime and owning repair Run bundle):
Server/Program/CacheServer/CacheServer.exe SHA256 27e2e7d6e5ccda4d6645e450cd1b3c43dc1b19e4c1d031b6192413250e5b9b34
Server/Program/CoreServer/CoreServer.exe SHA256 b58f539e8103acd3b9bcb1b4d03cee29049730d5cb9e5a7f1837e9ba5e2805d3
Server/Resource/WorldServer.exe SHA256 3b019f31fb69bcae1960eeba7e8927ce9936339812f0a98a24de3fe838e44ff7
Client/Neuz.exe SHA256 2510b2d0deefd79fab13bf4b4fce83bca914df8b3177b63695b40dd1963d0147
Client/resdata.inc SHA256 b0127682a39c2ae4faea7d674a2ed2d875142678489b27023fc94ba49b1ee078
Source changes include current-session World lookup and actual-commit GM feedback; GM routing/handler/backend repairs; V15-compatible equipment-inspection handlers using V5 item/wire data; nine labelled Game groups; Etc. pointer-array bounds; IGN beside level; 600ms native death/alive world fade; and bounded item piercing loads.
The full Source tree holds the reviewed changes directly. Two production integration corrections were tested: public cross-component Core declarations and a distinct RESULT_SUCCESS0 identifier preserving the existing V5 SUCCESS1 macro.
All seven original servers restarted; all 12 expected listeners were independently verified. Live gameplay/UI acceptance is in progress; successful startup alone is not a live command/fade/Resurrection claim.
The previous DatabaseServer save fix and its old backups remain intact. The unlimited-instance source remains included. Browser kit/server processes/configs were not changed or restarted; no new Windows administrator rights were used.
Evidence: C:\Users\jenca\Documents\Codex\2026-11-27\files-pasted-by-the-user-you\outputs\original-gm-v2-activation.json and C:\Users\jenca\Documents\Codex\2026-11-27\files-pasted-by-the-user-you\outputs\Original-GM-v2-activation-independent-after.json


Approved 90 percent original death-fade client activation - 2026-11-27 18:17 Manila
====================================================================
Owner approved this client-only update with Please proceed. Only Source/Program/_Interface/DeathFade.h changed from the installed v2 source: MaxAlpha230 replaces the opaque255 endpoint. Duration remains600ms with smoothstep; HUD/revival controls remain above the overlay. Approximately9.8percent of the world remains visible. Native death/alive state and gameplay rules are unchanged.
Owning DeathFade.h SHA256 98aade4f29417b54afe70a12d617219a290366415d301e6fa6bbfb6b1e1c0348
Verified immutable ZIP: C:\Users\jenca\Documents\Codex\2026-11-27\files-pasted-by-the-user-you\outputs\Original-fade-90pct-client.zip
SHA256 0a2a04c2e95b5a3e2f9e0a2a21582e18a332fd668bd2e75751e48e9687f55899
All21 internal hashes, CRC and safe paths passed. The actual Release/Win32 client build and1613 native checks passed; embedded manifest remains asInvoker/uiAccess=false.
Installed only runtime Client/Neuz.exe and repair Run/Client/Neuz.exe; SHA256 bd06f3f81c70dbf71a040b6a9cb2b26adf183152ad2a77a634b3cecf0fa2f72d
Both preceding Neuz.exe copies remain as verified rollback backups: C:\Users\jenca\FlyffKit-source\parity\m4-skills\original-fade-backups\20261127-181140
Previous client SHA256 2510b2d0deefd79fab13bf4b4fce83bca914df8b3177b63695b40dd1963d0147
No server executable, resource, database or browser-kit deployment was changed; no server restart or new administrator rights. Existing v2 database/executable backups remain retained.
Live acceptance and independently verified process/health results are recorded separately in this chat outputs; package/build success alone does not certify live fade timing.
Activation evidence: C:\Users\jenca\Documents\Codex\2026-11-27\files-pasted-by-the-user-you\outputs\original-fade-90pct-activation.json


V15 follow-up source candidate - Resurrection text and Navigator decimals
==========================================================================
Prepared 2026-11-27 18:52 Manila. SOURCE CANDIDATE ONLY; no new EXE installation or original server restart. The owner accepted the installed90percent fade before reporting these two issues.
WndField.cpp:9362 fills blank/whitespace Resurrection title and prompt captions with Resurrection / A player offers resurrection. / Accept?. Existing translations and Yes/No handler are preserved. V15 also loads resource captions; V5 English entries were blank. No resource or gameplay rule changed.
FuncTextCmd.cpp:1905/1955 accepts strictly validated positive decimal x/z from the unchanged V5/V15 Navigator and truncates the fraction using original atoi/GetNumber semantics. Integer world ID, authority, bounds, named/revival-region routes and committed result feedback remain. Extra numeric arguments reject.
Source/Program/_Interface/FuncTextCmd.cpp SHA256 638ea7c9746ab1d4021eb2002977cba5cd2bf7612846b744807d42b27c9f3190
Source/Program/_Interface/WndField.cpp SHA256 3c3d0bc0728c9afaf3bb2c1cf38df9dbd3def95c9779ac0e067cca920616494a
Both actual Release/Win32 builds pass: PE32/I386/asInvoker/uiAccess=false. Native Navigator681, dialog51 plus12 GDI width contexts, legacy39+39 and lifecycle29 pass. GDI18pixel vertical clipping remains a known existing layout limit; live prompt/updated Navigator checks require approved activation.
Candidate Neuz SHA256 01a111f65aa299082021a4f1f7c9b9c82a62c48b7aabdbabb14cd4381c22c5f7
Candidate WorldServer SHA256 33eb1b64b5163eb7e70c29e1aba6395c6da9d1de9d05ed743cf99dd758eb3c8b
Immutable reviewed ZIP C:\Users\jenca\Documents\Codex\2026-11-27\files-pasted-by-the-user-you\outputs\Original-V15-followup-client-server.zip
ZIP SHA256 5c742537c7efacf7b8daf8e1a9135ee788df0224da148dd0cded9d7191b4fd7e
All69 internal file hashes, CRC and safe/unique paths verified. Source/client/server builds share the same frozen1443 production inputs and unchanged resource.
Source before-bytes/patches are retained under outputs/Resurrection-text-review/backups and outputs/Original-Navigator-teleport-fix/backups; combined copies are in the ZIP. Existing installed client/server/database backups remain retained. Accepted fade, unlimited instances and DatabaseServer save fix remain intact.
Activation is awaiting separate owner approval: four original SQL backups with COPY_ONLY/CHECKSUM/VERIFYONLY, four current EXE rollback copies, install only runtime/reference Neuz and WorldServer from the verified ZIP, restart only original WorldServer and clients, then health and owner live checks. No browser deployment, SQL state edit, authority change or new administrator rights. Owner retains UI control.

Approved original V15 follow-up activation - 2026-11-29 22:42 Manila
==================================================================
The owner approved installation and original server restart after the renewed Navigator failure. This section supersedes the pending-activation status above. V15 WndNavigator.cpp:889-910 and V5 WndField.cpp:6450-6470 both send decimal coordinates on a GM double-click. The source fix in FuncTextCmd.cpp:1905/1955 accepts those decimals; the client text fix in WndField.cpp:9362 fills only blank English Resurrection captions.
Immutable reviewed ZIP SHA256 5c742537c7efacf7b8daf8e1a9135ee788df0224da148dd0cded9d7191b4fd7e was rechecked; CRC, safe unique paths and all69 internal payload hashes passed. The four old executable target hashes matched the activation review. The owner closed the client normally, and no pending save journals were present.
All four original SQL databases were backed up with COPY_ONLY/CHECKSUM and each passed RESTORE VERIFYONLY. SHA256 and exact paths are in C:\Users\jenca\Documents\Codex\2026-11-27\files-pasted-by-the-user-you\outputs\Original-V15-followup-backups-20261129-224145.json. Four hash-verified old runtime/reference Neuz/WorldServer rollback executables and prior README/ledger copies are retained at C:\Users\jenca\FlyffKit-source\parity\m4-skills\original-followup-backups\20261129-224145.
Installed both runtime and repair Run Neuz.exe SHA256 01a111f65aa299082021a4f1f7c9b9c82a62c48b7aabdbabb14cd4381c22c5f7 and WorldServer.exe SHA256 33eb1b64b5163eb7e70c29e1aba6395c6da9d1de9d05ed743cf99dd758eb3c8b. The old WorldServer exited through WM_CLOSE; only it was restarted, and the original client reopened. The other six original server processes were preserved. All12 expected original TCP listeners were observed afterward. The separately installed browser kit on8080/8081 was not touched; it was not answering during this check. Owner live Navigator/Resurrection acceptance is recorded separately and is pending at this point.
After re-entering Karmic with Authorization=P, the owner double-clicked the Navigator and reported "It's working now." This certifies live Navigator teleport movement with the new server. The exact success-message wording was not separately captured. Resurrection dialog text and Yes/No remain the only live check for this activation; the earlier owner-accepted death fade need not be repeated. Activation evidence: C:\Users\jenca\Documents\Codex\2026-11-27\files-pasted-by-the-user-you\outputs\Original-V15-followup-backups-20261129-224145.json.

Approved original V5 UI, Messenger, and GM activation - 2026-11-29 23:42 Manila
====================================================================
The owner approved the reviewed combined candidate with "Proceed." The ZIP was rehashed before extraction: C:\Users\jenca\Documents\Codex\2026-11-27\files-pasted-by-the-user-you\outputs\Original-combined-candidate\Original-UI-messenger-GM-candidate.zip SHA256 1423d207fc40d186808ebb140cdc00b4a2236a59a3dacabbe27c0f251131334e. CRC, unique safe paths, and all five internal SHA256 payloads passed. The client manifest remains asInvoker; no new Windows administrator rights were used.
All four original SQL databases received COPY_ONLY/CHECKSUM backups; each passed RESTORE VERIFYONLY. Current runtime/reference Neuz, WorldServer, CoreServer and resdata.inc files, plus README and ledger, were hash-verified into C:\Users\jenca\FlyffKit-source\parity\m4-skills\original-ui-messenger-backups\20261129-233850. Database backup paths and every SHA256 are in C:\Users\jenca\Documents\Codex\2026-11-27\files-pasted-by-the-user-you\outputs\Original-combined-candidate\activation-20261129-233850.json. The old rollback files remain retained.
Installed runtime/reference Neuz SHA256 509d64476982d9212db4c3de20a4103cfb91ce0663b91a7070cc4ae3c8a54e0a; WorldServer bf17b975c3e9d08526b0f8db973d337b262f8bfb8fed72cd8cd6b42ba58f39f2; CoreServer 9a7d9732480ae078510789f1b0dd93406c843086c28379384e687b9728c1c378; resdata.inc f62e81f71f336e5f974667f1557e5d278eb207bdcff9e385a2441841f8cbda68; V15 System button BMP aa42c2ad983caf42729fa16f6db16d539dbe2ad755c04bca07b2160e00f481c7. Only WorldServer and CoreServer were restarted. The other five original server PIDs remained. All 12 expected listeners and all nine installed target hashes passed; two updated Neuz instances launched and were responding. CacheServer's existing relay requires no binary change. Browser kit was untouched.
Changes: centered Resurrection prompt and hidden ghost revival text; GM /skilllevelAll; private Messenger typing and Minimize/Maximize with unread count; main chat Lock/Filter placement, System log, and Minimize. Two-character gameplay acceptance remains pending owner testing; compile, file hashes, processes and listeners do not certify the in-game behavior.

Rollback of original V5 UI/Messenger/GM candidate - 2026-11-30
=========================================================
The installed candidate failed live world entry. Karmic sent Join, then the unchanged DatabaseServer exited during character load. Restarting CacheServer and then all seven original servers did not solve it. The new client resource also had a V5 parsing defect: the APP_CHAT_LOG tooltip block lacked language entries, and the reviewed ZIP omitted the matching runtime Client/ResData.h. Do not reinstall ZIP SHA256 1423d207fc40d186808ebb140cdc00b4a2236a59a3dacabbe27c0f251131334e.
After both Neuz clients closed and no pending saves remained, eight hash-verified pre-install runtime/reference Neuz, WorldServer, CoreServer, and resdata.inc files were restored from C:\Users\jenca\FlyffKit-source\parity\m4-skills\original-ui-messenger-backups\20261129-233850. The new ButtChatSystem.bmp remains in the live theme folder but is inert under the restored resource. All seven original servers restarted and Core/Cache/World links reestablished. The four SQL backups remain untouched; no database restore or character data edit occurred. Full evidence and rollback hashes: C:\Users\jenca\Documents\Codex\2026-11-27\files-pasted-by-the-user-you\outputs\Original-combined-candidate\activation-20261129-233850.json.
Karmic join still failed under the restored client/server binaries, so the DatabaseServer failure is not solely attributable to the new candidate. OriginF reached OnJoin finish with the restored binaries, then Neuz crashed in Direct3D. A different-character control check and root-cause diagnosis remain open. The repair source now contains a corrected chat resource, validated by an isolated client parser run, but no new runtime package has been installed.
Correction and v2 candidate - 2026-11-30
=========================================
M46Body1, like OriginF, reached OnJoin finish with restored old binaries, then the client crashed in d3d9.dll before a usable world was visible. The prior note must not be read as a successful M46Body1 world-entry check. Karmic instead failed earlier during DatabaseServer character loading, again with restored old binaries.
The chat resource parsing defect was fixed in repair/Run/Client/resdata.inc; the matching client ResData.h is also required. An isolated client launch with corrected resource/header had no parser errors. A new v2 ZIP is prepared but NOT INSTALLED: C:\Users\jenca\Documents\Codex\2026-11-27\files-pasted-by-the-user-you\outputs\Original-combined-candidate\Original-UI-messenger-GM-candidate-v2.zip SHA256 56e32eea3fd1289b07e9733bad55342d5a9325d272da30413da1604d669044f4. It has the same three code binaries, corrected resdata.inc, ResData.h, and V15 System BMP. The old runtime rollback remains installed; the user intentionally shut down the original client/server stack. No v2 deployment or SQL edit occurred.

Original V5 Karmic taskbar load fix - 2026-11-30
============================================
Karmic's saved TASKBAR_ITEM_TBL.m_aSlotItem contains two SHORTCUT_CHAT entries (the control characters' taskbars are empty). The original GetStrFromDBFormat in Source/Program/_Database/DbManagerFun.cpp used sscanf("%2X", &ch) with a one-byte char; %X writes an unsigned int and corrupts the stack. The parallel NewDbManager.cpp implementation had the same defect. Both source functions now decode into unsigned int, validate hex pairs, cap output at MAX_SHORTCUT_STRING-1, and stop safely at '/' or '$'. Source before/after hashes and preserved source copies: C:\Users\jenca\Documents\Codex\2026-11-27\files-pasted-by-the-user-you\outputs\Original-db-join-diagnostic\taskbar-source-fix.json.
The isolated Release|Win32 DatabaseServer build passed. Candidate SHA256 352ccab60a9798d80fdf7335b466ac7e5cfe97db7f5e2739b593d170f3085399. All four original SQL databases received fresh COPY_ONLY/CHECKSUM backups with successful RESTORE VERIFYONLY; the prior live and reference DatabaseServer.exe copies were retained. Exact paths and hashes: C:\Users\jenca\Documents\Codex\2026-11-27\files-pasted-by-the-user-you\outputs\Original-db-join-diagnostic\taskbar-live-backup.json. No SQL row was edited.
The fixed DatabaseServer.exe was installed in the live runtime and repair Run folder. All seven servers started and all 12 expected ports listened. At 11:27:29, Karmic's Join passed taskbar and skill loading, and DatabaseServer stayed running. The client reported OnJoin finish at 11:27:32, and the owner briefly saw the world, but Neuz then crashed in d3d9.dll at 11:27:33. The separate client graphics crash remains open; do not mark world entry as stable. The combined UI/Messenger v2 ZIP remains uninstalled.

Original V5 saved Skill-window join crash - 2026-11-30
=================================================
The owner reported the client crash began around the Messenger/chatbox update. A full content comparison found that live Neuz.exe, live resdata.inc, WorldServer.exe, and CoreServer.exe exactly match their pre-install rollback backups; no other live resource file differs from the repair Run copy except generated logs/settings/regInfo.dat and the intentionally unreleased reference resdata.inc. The live saved regInfo.dat contained 19 window records; older reference had 16. Read-only source mapping identified window ID1005 as APP_SKILL. In the crash layout it was open at world entry; in the stable layout it was closed. An exact one-flag trial, changing only APP_SKILL bOpen 1 to 0, produced stable world entry. Opening Skill manually after entry was also stable. This isolates the remaining client fault to automatic Skill-window creation during OnJoin, not to the Messenger UI code itself. The user's original regInfo.dat is preserved at C:\Users\jenca\Documents\Codex\2026-11-27\files-pasted-by-the-user-you\outputs\Original-db-join-diagnostic\regInfo.dat-before-window-state-check. The live saved layout currently preserves all original bytes except that Skill starts closed, so the old live client can be used until the binary fix is approved.
Source/Program/_Interface/WndManager.cpp and WndManager.h now defer reopening a saved Skill window by one second after world entry through the normal Process path, preserving its stored open state and position. Source-before copies and before/after hashes are in outputs\Original-db-join-diagnostic\skill-window-source-fix.json. Isolated Release|Win32 Neuz build passed: SHA256 8d67c3457a1250550328bddbbe40d8f1849c3bfd224854773ef2378d7c7062fd. In a separate full client copy with the original crash-triggering saved layout and corrected v2 resource/header, the owner entered the world and reported "stable and Skill open." The live Neuz.exe remains the restored pre-update binary; this new client has not been deployed.
V3 combined candidate ZIP (7 payloads including the already installed DatabaseServer fix) is prepared but NOT DEPLOYED: C:\Users\jenca\Documents\Codex\2026-11-27\files-pasted-by-the-user-you\outputs\Original-combined-candidate\Original-UI-messenger-GM-candidate-v3.zip SHA256 51f7b7ced1ce4e71cefac008212ba585ef777a9582d0b41bec584d9836157949. CRC, safe unique paths, manifest, and every internal payload hash passed. Original runtime Neuz/World/Core/resource activation and broader Messenger/GM live checks remain pending owner deployment approval. The browser kit was not touched.
The isolated TrialClient directory (1.1 GB) was moved to the Windows Recycle Bin after the owner closed it. Final check: all seven original servers and 12 ports are active; no Neuz client remains; live Neuz.exe is still the pre-update SHA256 01a111f65aa299082021a4f1f7c9b9c82a62c48b7aabdbabb14cd4381c22c5f7; live DatabaseServer.exe is the repaired SHA256 352ccab60a9798d80fdf7335b466ac7e5cfe97db7f5e2739b593d170f3085399. The live regInfo.dat has only the saved Skill-open flag cleared (SHA256 0a16a6d15f0e9e315a8bb7be3fc995bbed9b224a858054af53008b6707cb1984); original layout backup retained. Verified v3 ZIP SHA256 51f7b7ced1ce4e71cefac008212ba585ef777a9582d0b41bec584d9836157949 remains undeployed.

Original V5 V4/V5 chat-control update - 2026-11-30
================================================
V4 combined client/server update installed after four verified SQL backups; all seven servers and 12 expected ports passed. V4 backup paths/hashes: C:\Users\jenca\Documents\Codex\2026-11-27\files-pasted-by-the-user-you\outputs\Original-combined-candidate\v4-activation.json.
V5 displays title-case System in the main chat button and aligns Minimize vertically with Help/Close. Installed resdata.inc SHA256 f06c23e9c857439b705c18aa070cdde984c7ca169bc7967b24016776b7622216; ButtChatSystem.bmp SHA256 7acb2745edb821b8d42b50a6e429a3ef77252eaf5ea7921776bb6b4b372ce0e5. ZIP SHA256 479652272e2ef98639cf064ef201d691ce1ba39e56c584a29b8c01796ff2c144. Previous V4 client resources are backed up at C:\Users\jenca\FlyffKit-source\parity\m4-skills\original-ui-messenger-backups\v5-20261130-213419; exact paths and hashes: C:\Users\jenca\Documents\Codex\2026-11-27\files-pasted-by-the-user-you\outputs\Original-combined-candidate\v5-activation.json. No V5 server restart or database edit. In-game visual check pending owner.

Original V5 main-chat V6 visual correction - 2026-11-30
=================================================
V5 lettering was replaced with the original V15 button art, with its final letters corrected to System. The runtime chat layout code now aligns Minimize, Help and Close at the same y. Neuz SHA256 689db531afe4a2cf8368b4d69ebf6ef7ab429efb86af1744638baee788bc9c06; ButtChatSystem.bmp SHA256 b81214cc6adaa3ac2e1011caa77bc889eb5b5d13f4a74cc69e8062cff5838f7a; ZIP SHA256 4b4e2056bc1994f6452a4e04f5cd46c7c6169aaef41a2fa34b0ed3bf849aaba6. Previous files: C:\Users\jenca\FlyffKit-source\parity\m4-skills\original-ui-messenger-backups\v6-20261130-214219. Exact backup/install hashes: C:\Users\jenca\Documents\Codex\2026-11-27\files-pasted-by-the-user-you\outputs\Original-combined-candidate\v6-activation.json. Servers remain healthy; owner visual acceptance pending.

Original V5 System label correction V7 - 2026-11-30
=================================================
V6 sprite read Systeem. V7 uses the original V15 six-letter System glyphs and removes the extra final e. Installed ButtChatSystem.bmp SHA256 0839647b621497f83e8ce14fb37db198727659fcf7e335b5618fbfa01c58f6e7; ZIP SHA256 1f0d4671737794574dbac4ddeb85da6908c498240b2deab1715cf8616372f86c. Previous sprites are at C:\Users\jenca\FlyffKit-source\parity\m4-skills\original-ui-messenger-backups\v7-20261130-214828; activation record C:\Users\jenca\Documents\Codex\2026-11-27\files-pasted-by-the-user-you\outputs\Original-combined-candidate\v7-activation.json. Client executable, Minimize code, databases and servers were not changed in V7. Owner visual check pending.
