# V5 gameplay and source retirement review ? 2026-12-07



## Scope

Canonical FlyffOriginalV5 tree metadata walk: 129,987 files, 13,677,465,267 bytes; eight reparse-directory links not followed. Scanned 1,324 native source/project text files; 498 C/C++ translation units, 316 directly listed in eight normal game projects, 182 not directly listed. Unlisted is not safe to delete: voice tools, tests, alternate configurations, network variants, third-party dependencies and textual inclusion still matter.



## Quest guide recommendation (not implemented)

CWndQuest::Update in _Interface/WndQuest.cpp builds its tree from active and completed arrays. QuestProp stores requirements; native __IsBeginQuestCondition in _Common/ScriptLib.cpp is used by NPC quest selection. Project.cpp links SetCharacter/SetMultiCharacter entries to NPC m_awSrcQuest. All five ordinary quest files are explicitly referenced by the three Masquerade.prj copies.



| Resource | Top-level blocks | NPC-bound blocks | Header-only |

| --- | ---: | ---: | ---: |

| PropQuest-DungeonandPK.inc | 52 | 50 | 2 |

| propQuest-RequestBox.inc | 54 | 53 | 1 |

| PropQuest-RequestBox2.inc | 4 | 3 | 1 |

| propQuest-Scenario.inc | 22 | 17 | 5 |

| propQuest.inc | 65 | 61 | 4 |



197 lexical blocks; 184 NPC-bound candidates; 13 heading-only blocks. RequestBox2 has four blank-English/title-test candidates. Not a validated playable quest count. Catalog only genuinely playable, public NPC-bound entries; omit placeholders, internal headings and hidden/event quests until appropriate.



Confirmed prerequisite defects: ScriptLib.cpp around 1441-1463 initializes party leader false without setting it; around 1493-1510 guild membership/leader/count logic is commented out. Do not uncomment the incorrect party-manager fragment as guild logic. Repair shared evaluator first. NPC begin selection around 2218-2231 uses a fixed 32-entry list without an evident bound on writes; fix before extending catalog.



Recommended UI: default Available and In progress; All quests toggle; separate Completed view. Available normal text/status; locked gray but selectable for required level/job/prerequisite/NPC details, never remotely accepted. Sort by level/category, search name, quest giver/region and validated map marker. Refresh on level/job/quest/party/guild/items/karma. Server remains authoritative; preserve normal NPC dialogue, reward, capacity and save rules. Test begin/end conditions, missing properties, repeatability, abandon, reconnect and duplicate reward protection.



## Other native gameplay opportunities

- WndField.cpp includes CWndInventory, CWndNavigator, CWndSkill, CWndCharacter. Add local inventory search/category filter and equipment comparison before physical sorting. Physical sort/stack requires a server-owned atomic mapping transaction and reservation protection.

- WndBank.cpp explicit tab validation: improve names, unavailable/empty state, quantity dialogs and transfer feedback; connected retest required.

- WndShop.cpp category item controls: local search/filter, owned quantities, purchase/repair confirmation; price/stock authority unchanged.

- Existing navigator: optional quest giver/objective markers with visibility restrictions.

- Pet filters/visibility passed Alpha; durable preferences, cross-login resume, names, preview, route finding and death/flight restoration remain open.

- Skill/stat UI: distinguish current, available, locked skills with actual prerequisites; preview stat changes while preserving native allocation.

- Normal trade/bank passed earlier Alpha; atomic paired trade and PK/EXP recovery remain unfinished. Reliability takes priority over cosmetic expansion.

- See GM-COMMAND-AUDIT-2026-12-07.md for all privileged commands.



## Candidate deployment boundary

PK source repair aligns both native container profiles, exact metadata/physical removal, death generations. Confirmed SQL error 1934; migration source and candidate repair prepared but live DDL and blocked clone regression not executed. Original pending FVS2 journal remains exact. Four new karma commands compiled and passed focused tests. All ten candidate outputs built; installed runtime still aab6b8c4, servers offline. Connected PK/EXP acceptance not achieved.



## Retirement policy

Only explicitly verified redundant copies/reproducible caches inside canonical tree may be deleted. Preserve nonidentical assets, source, scripts, symbols, rollback sets, pending save files, DB backups and unique recovery evidence. Retired QA profiles require dependency/restore proof before removal. No unrelated user directories or Git working-copy cleanup.



## Verified cleanup outcome

- 3,546 byte-identical assets (201673082 bytes) in three wholly duplicate retired QA asset directories were recycled, together with 26 disposable Python cache files (310525 bytes).

- 44,432 individual assets (2590577446 bytes) from mixed retired QA copies were permanently pruned only after exact SHA-256 comparison with canonical disk files and committed Git manifest; nonmatching and untracked files retained.

- Total removed: 48004 files, 2792561053 bytes. Recycled bytes may still occupy disk until the bin is emptied.

- Local exact-path reconstruction manifests: Build/Checks/consolidated-qa-01-71-repair-20261206/retired-duplicate-cleanup-20261207.json and retired-mixed-asset-prune-20261207.json. The latter also has an append-only completed-file audit. These are local evidence, not new release trees.

- After cleanup, 84/84 native resource checks, 10/10 installed binaries, 10/10 matched candidate outputs, four database backup hashes and the original pending journal hash were reverified. No live database changes. No source/project deletion.

- Latest candidate build fingerprint: 64847F17E2EA42B5B40FBAD160CFFFA6EBA8FDA7A1FC010238503EE2ADCF2FAC. Build timestamp: 2026-12-07T02:41:27.2055157Z. Installed binaries remain the previous commit because SQL procedure correction and journal recovery acceptance are outstanding.


## Quest catalog implementation follow-up
Owner explicitly requested the original V5 Quest UI, with no new layout or controls. Implemented in the existing CWndQuest tree: retain completed/active entries first, append unique loaded NPC-bound quests with a nonempty title and state zero; preserve category roots, existing tree selection/open state and text panels. Available uses native normal color; unavailable is gray; completed retains original gray. Recolor at 500 ms while the window draws, and refresh selected availability details. Catalog leaves are read-only; no remote acceptance, new rewards or new quest state. Normal NPC dialogue remains authoritative. The shared begin evaluator now uses actual party leadership and guild membership/master/count, checks malformed requirement bounds, and bounds the existing 32-entry NPC start-list array. This is a loaded-resource catalog, not a guarantee that every bound NPC is spawned in every channel. Three affected native Release Win32 translation units compiled, and 84/84 resource checks passed. No UI resource files changed. Full link/build and actual connected quest acceptance still pending; PK SQL/journal recovery blocker unchanged.

## Quest catalog validation and matched build
- Original V5 Quest window retained. Client, Server/Resource and Source/resource resdata.inc hashes remain identical to their Git preimages. No new tabs, windows, layout assets, acceptance packets, rewards or quest state.
- Shared native eligibility now rejects uninitialized quest storage, full active/completion capacity and unresolved party/guild membership. Ordinary NPC confirmation rechecks valid same-world giver, distance, alive/grounded state, NPC start binding and current begin conditions before legacy starter grants; scripted chain transitions unchanged. Journal tree rejects invalid property IDs and bounds active-description state lookup.
- Tests/QuestCatalogV1.py compiles actual native eligibility, catalog population/color/refresh and NPC confirmation bodies with isolated synthetic actors: client 30,055 checks per architecture, WorldServer 30,062 per architecture, 120,234 total across x86/x64. Covers level, job, prerequisite/exclusion, party/guild roles/count, item, skill, sex, karma, disguise, capacity, missing property, duplicate binding, category grouping, color refresh and rejected confirmation. The fixture does not execute real NPC dialogue, database writes or UI drawing. All three selected native units compile, and 84/84 resource checks pass.
- Coordinated canonical Release build of all eight game programs and both voice tools succeeded; ten Run executable hashes verified. Fingerprint: 6B8AF246EDB4C93BA213D5C62332C670D96FF7CD3B5D006C176D6EC941B49475. Connected quest acceptance remains open. The candidate is not installed because PK SQL metadata correction and preserved journal recovery have not been validated. Last installed build remains aab6b8c4; servers offline. No live SQL or journal mutations.

## PK admission-time recovery and connected cutover
- Confirmed the preserved native PK journal was durably admitted at 2026-12-07 01:44:23.473 UTC, 299.527 seconds before its original expiry (01:49:23 UTC). Old stage procedures used replay wall-clock time; the drop procedure also had QUOTED_IDENTIFIER OFF (SQL Server 1934). Replaying after expiry therefore needed a distinct admission-time contract, not a renewed ground lifetime.
- New PkJournalTimeV1 helper derives admission time from the canonical FVS2 filename and appends only the named SQL parameter at execution. Original immutable journal and exact receipt digest remain unchanged. Stage SQL preserves expiry, ownership, payload and revision guards. Startup/installer/launcher check the required procedure signatures and ANSI/QUOTED_IDENTIFIER metadata. WorldServer ground items use original absolute expiry, deny expired pickup, do not republish expired committed drops, and prune only expired unclaimed World mirrors, not uncertain claims.
- Actual SQL Server synthetic stage test passed 18 checks in a newly created, isolated disposable database using synthetic rows; test database removed. No preserved character journal was manually executed. Native time/expiry fixture passed 600,031 checks per architecture; actual worker terminal fixture 127 per architecture. All eight prior regression suites passed; selected native compilation 5/5; resource gate 84/84.
- Four pre-shutdown database backups and original recovery journal SHA-256 verified; SQL state unchanged before DDL; exact original procedure definition hashes verified. Applied PK_FVS2_ADMISSION_TIME_REPAIR_V1_ORIGINAL.sql in one transaction. Both procedure metadata/signatures verified (drop 26 parameters, claim 7); no live character/ledger data changed by migration.
- Canonical coordinated Release build and rollback-safe install passed all ten outputs. Build fingerprint: 4C1460BF4B8F5E4682A6401A474CA5E00A16E6AD97219FA9C230A04E42B6AD75. Backup set: Server/Backups/inventory88-install-20261207-113234.
- Normal DatabaseServer startup recovered the preserved journal: exact SHA-256 save receipt exists once, authoritative revision advanced 278 to 279, EXP baseline unchanged, exact PK ground row retains its original expired timestamp, zero active ground rows for that event, both pending journal directories empty. Original evidence backup retained. All three World channels registered and owned expected listeners. No fabricated receipt or manual journal discard. The earlier blocked clone-replay attempt was not retried; actual native recovery is now verified.
- Fresh connected PK item drops/claims and EXP Box visibility/collection still require gameplay acceptance. Quest catalog and four GM karma commands are now installed, but connected UI/command tests remain open. Live paired atomic trade remains disabled.
