# V5 native GM command audit ? 2026-12-07

Actual Win32 Release preprocessed FuncTextCmd.cpp for WorldServer and Neuz: 128 server registrations, 141 client registrations, 114 unique privileged registrations (98 GM, 15 administrator, 1 operator), including the four new karma commands. 23 additional privileged registrations are compiled out. Static source review, not connected execution of every command.
No existing command removed. Preserve useful aliases, server authority and confirmed gameplay behavior.

## New karma syntax

/addkarma 1000; /addkarma Karmic 1000; /deckarma 1000; /deckarma Karmic 1000; /setkarma 5000; /setkarma Karmic 5000; /showkarma; /showkarma Karmic.
GM-only, same-channel online target or self; signed absolute value -50,000..50,000; positive add/decrease; no higher-authority target; pending transactions reject mutation. Native karma update and save scheduling. Handler fixture: 200,027 checks per architecture; both native sources compiled.

## Each active privileged registration

| # | Command / alias | Role | Route | Recommendation | Source-based review |
|---:|---|---|---|---|---|
| 1 | /addkarma | GAMEMASTER | Server | Keep / new | Increase own or named online player karma by a positive amount. (TextCmd_AddKarma, line 4168) |
| 2 | /deckarma | GAMEMASTER | Server | Keep / new | Decrease own or named online player karma by a positive amount. (TextCmd_DecKarma, line 4169) |
| 3 | /setkarma | GAMEMASTER | Server | Keep / new | Set absolute signed karma through native update. (TextCmd_SetKarma, line 4170) |
| 4 | /showkarma | GAMEMASTER | Server | Keep / new | Read-only own or named online player karma. (TextCmd_ShowKarma, line 4171) |
| 5 | /open | GAMEMASTER | Client | Dev-only | Applet ID open/close; useful UI QA, validate allowed applets. (TextCmd_Open, line 4181) |
| 6 | /close | GAMEMASTER | Client | Dev-only | Applet ID open/close; useful UI QA, validate allowed applets. (TextCmd_Close, line 4182) |
| 7 | /music /mu | GAMEMASTER | Server | Harden | World audio through Core; validate resource, scope and frequency. (TextCmd_Music, line 4213) |
| 8 | /sound /so | GAMEMASTER | Server | Harden | World audio through Core; validate resource, scope and frequency. (TextCmd_Sound, line 4214) |
| 9 | /summon /su | GAMEMASTER | Server | Keep | Named online-player summon; preserve session and authority checks. (TextCmd_Summon, line 4215) |
| 10 | /removebuff /rmb | GAMEMASTER | Server | Keep | Single target/self buff testing; preserve lifecycle and result feedback. (TextCmd_RemoveBuff, line 4216) |
| 11 | /removebuffall /rmba | GAMEMASTER | Server | Harden | Mass buff operations; require suitable authority, recipient checks and scope. (TextCmd_RemoveBuffAll, line 4217) |
| 12 | /rebuff /rb | GAMEMASTER | Server | Keep | Single target/self buff testing; preserve lifecycle and result feedback. (TextCmd_Rebuff, line 4218) |
| 13 | /rebuffall /rball | GAMEMASTER | Server | Harden | Mass buff operations; require suitable authority, recipient checks and scope. (TextCmd_RebuffAll, line 4219) |
| 14 | /upgrade | GAMEMASTER | Server | Keep | First-slot native item adjustment; preserve exact item identity, socket/element limits and reservations. (TextCmd_GMUpgrade, line 4220) |
| 15 | /piercing | GAMEMASTER | Server | Keep | First-slot native item adjustment; preserve exact item identity, socket/element limits and reservations. (TextCmd_GMPiercing, line 4221) |
| 16 | /element | GAMEMASTER | Server | Keep | First-slot native item adjustment; preserve exact item identity, socket/element limits and reservations. (TextCmd_GMElement, line 4222) |
| 17 | /sulvl | GAMEMASTER | Server | Consolidate | Batch summon filters; unify implementation, retain aliases. (TextCmd_SummonLevel, line 4223) |
| 18 | /sujob | GAMEMASTER | Server | Consolidate | Batch summon filters; unify implementation, retain aliases. (TextCmd_SummonJob, line 4224) |
| 19 | /sujoblvl | GAMEMASTER | Server | Consolidate | Batch summon filters; unify implementation, retain aliases. (TextCmd_SummonJobLevel, line 4225) |
| 20 | /teleport /te | GAMEMASTER | Server | Keep | Named player or world coordinates; retain world/coordinate and authority validation. (TextCmd_Teleport, line 4226) |
| 21 | /out | GAMEMASTER | Server | Harden | Player disconnect request; clearer kick alias, target authority and audit. (TextCmd_Out, line 4227) |
| 22 | /rmvnpc /rn | GAMEMASTER | Both | Harden | Client sends its own NPC removal command then returns true to TCM_BOTH dispatcher. Eliminate duplicate request; check target world/type. (TextCmd_RemoveNpc, line 4228) |
| 23 | /hit | GAMEMASTER | Server | Keep | Set own HP/MP/FP with bounded native resource primitive; normal revival required. (TextCmd_Hit, line 4229) |
| 24 | /mana | GAMEMASTER | Server | Keep | Set own HP/MP/FP with bounded native resource primitive; normal revival required. (TextCmd_Mana, line 4230) |
| 25 | /fatigue /fat | GAMEMASTER | Server | Keep | Set own HP/MP/FP with bounded native resource primitive; normal revival required. (TextCmd_Fatigue, line 4231) |
| 26 | /createitem /ci | ADMINISTRATOR | Both | Harden | Admin-only grant and selector; validate item, quantity, serial, capacity and reservation. (TextCmd_CreateItem, line 4232) |
| 27 | /createnpc /cn | GAMEMASTER | Both | Harden | Native spawn and selector; validate mover type, count, world and admission. (TextCmd_CreateNPC, line 4233) |
| 28 | /createctrl /ct | GAMEMASTER | Server | Dev-only | Allow only specific safe testing control types, not arbitrary quest/EXP controls. (TextCmd_CreateCtrl, line 4235) |
| 29 | /localevent /le | GAMEMASTER | Server | Replace | Raw numeric event toggle; replace with named allowlisted events and explicit scope. (TextCmd_LocalEvent, line 4238) |
| 30 | /StartSunny | GAMEMASTER | Server | Keep | Weather override; retain Core acknowledgment and automatic scheduling. (TextCmd_StartSunny, line 4240) |
| 31 | /StopSunny | GAMEMASTER | Server | Keep | Weather override; retain Core acknowledgment and automatic scheduling. (TextCmd_StopSunny, line 4241) |
| 32 | /StartCloudy | GAMEMASTER | Server | Keep | Weather override; retain Core acknowledgment and automatic scheduling. (TextCmd_StartCloudy, line 4242) |
| 33 | /StopCloudy | GAMEMASTER | Server | Keep | Weather override; retain Core acknowledgment and automatic scheduling. (TextCmd_StopCloudy, line 4243) |
| 34 | /StartWindy | GAMEMASTER | Server | Keep | Weather override; retain Core acknowledgment and automatic scheduling. (TextCmd_StartWindy, line 4244) |
| 35 | /StopWindy | GAMEMASTER | Server | Keep | Weather override; retain Core acknowledgment and automatic scheduling. (TextCmd_StopWindy, line 4245) |
| 36 | /StartStormy | GAMEMASTER | Server | Keep | Weather override; retain Core acknowledgment and automatic scheduling. (TextCmd_StartStormy, line 4246) |
| 37 | /StopStormy | GAMEMASTER | Server | Keep | Weather override; retain Core acknowledgment and automatic scheduling. (TextCmd_StopStormy, line 4247) |
| 38 | /StartFoggy | GAMEMASTER | Server | Keep | Weather override; retain Core acknowledgment and automatic scheduling. (TextCmd_StartFoggy, line 4248) |
| 39 | /StopFoggy | GAMEMASTER | Server | Keep | Weather override; retain Core acknowledgment and automatic scheduling. (TextCmd_StopFoggy, line 4249) |
| 40 | /StartRainy | GAMEMASTER | Server | Keep | Weather override; retain Core acknowledgment and automatic scheduling. (TextCmd_FallRain, line 4250) |
| 41 | /StopRainy | GAMEMASTER | Server | Keep | Weather override; retain Core acknowledgment and automatic scheduling. (TextCmd_StopRain, line 4251) |
| 42 | /StartRain | GAMEMASTER | Server | Consolidate | Duplicate weather handler registrations; canonical Rainy/Snow commands already exist. Retain aliases until approved. (TextCmd_FallRain, line 4252) |
| 43 | /StartSnow | GAMEMASTER | Server | Keep | Weather override; retain Core acknowledgment and automatic scheduling. (TextCmd_FallSnow, line 4253) |
| 44 | /FallSnow /fs | GAMEMASTER | Server | Consolidate | Duplicate weather handler registrations; canonical Rainy/Snow commands already exist. Retain aliases until approved. (TextCmd_FallSnow, line 4254) |
| 45 | /FallRain /frain | GAMEMASTER | Server | Consolidate | Duplicate weather handler registrations; canonical Rainy/Snow commands already exist. Retain aliases until approved. (TextCmd_FallRain, line 4255) |
| 46 | /StopSnow /ss | GAMEMASTER | Server | Keep | Weather override; retain Core acknowledgment and automatic scheduling. (TextCmd_StopSnow, line 4256) |
| 47 | /StopRain /sr | GAMEMASTER | Server | Consolidate | Duplicate weather handler registrations; canonical Rainy/Snow commands already exist. Retain aliases until approved. (TextCmd_StopRain, line 4257) |
| 48 | /checkinventory /chi | GAMEMASTER | Server | Keep | Read-only diagnostics; expand to exact save and PK state. (TextCmd_CheckInventory, line 4262) |
| 49 | /checkstate /chs | GAMEMASTER | Server | Keep | Read-only diagnostics; expand to exact save and PK state. (TextCmd_CheckState, line 4263) |
| 50 | /invisible /inv | GAMEMASTER | Server | Keep | Staff visibility toggles; preserve paired enable/disable and feedback. (TextCmd_Invisible, line 4264) |
| 51 | /noinvisible /noinv | GAMEMASTER | Server | Keep | Staff visibility toggles; preserve paired enable/disable and feedback. (TextCmd_NoInvisible, line 4265) |
| 52 | /undying /ud | GAMEMASTER | Both | Dev-only | Combat testing toggles; expose current mode and explicit reset. (TextCmd_Undying, line 4266) |
| 53 | /undying2 /ud2 | GAMEMASTER | Both | Dev-only | Combat testing toggles; expose current mode and explicit reset. (TextCmd_Undying2, line 4267) |
| 54 | /noundying /noud | GAMEMASTER | Both | Dev-only | Combat testing toggles; expose current mode and explicit reset. (TextCmd_NoUndying, line 4268) |
| 55 | /save | GAMEMASTER | Server | Harden | GM /save all duplicates administrator /saveall. Preserve self save; enforce same mass-save authority and distinguish request vs commit. (TextCmd_Save, line 4270) |
| 56 | /saveall | ADMINISTRATOR | Server | Keep | Administrator mass save; report requested/admitted/committed/pending separately. (TextCmd_SaveAll, line 4271) |
| 57 | /createchar /cc | GAMEMASTER | Server | Retire candidate | Actually creates scripted NPCs; raw strcpy of character key, overlaps /cn. Retire or replace with bounded scripted NPC creation. (TextCmd_CreateChar, line 4273) |
| 58 | /disguise /dis | GAMEMASTER | Server | Keep | Generic disguise/reset; validate model and native transformation. (TextCmd_Disguise, line 4275) |
| 59 | /dwarpet /dwar | GAMEMASTER | Server | Consolidate | Fixed-model disguise shortcuts use DoDisguise; merge implementation, retain useful event aliases. (TextCmd_Dwarpet, line 4276) |
| 60 | /iblis /ibl | GAMEMASTER | Server | Consolidate | Fixed-model disguise shortcuts use DoDisguise; merge implementation, retain useful event aliases. (TextCmd_Iblis, line 4277) |
| 61 | /shade /sha | GAMEMASTER | Server | Consolidate | Fixed-model disguise shortcuts use DoDisguise; merge implementation, retain useful event aliases. (TextCmd_Shade, line 4278) |
| 62 | /bubble /bub | GAMEMASTER | Server | Consolidate | Fixed-model disguise shortcuts use DoDisguise; merge implementation, retain useful event aliases. (TextCmd_Bubble, line 4279) |
| 63 | /noDisguise /nodis | GAMEMASTER | Server | Keep | Generic disguise/reset; validate model and native transformation. (TextCmd_NoDisguise, line 4281) |
| 64 | /freeze /fr | GAMEMASTER | Server | Harden | Target restriction/release; authority, reason, duration and audit. (TextCmd_Freeze, line 4282) |
| 65 | /nofreeze /nofr | GAMEMASTER | Server | Harden | Target restriction/release; authority, reason, duration and audit. (TextCmd_NoFreeze, line 4283) |
| 66 | /notalk /nt | GAMEMASTER | Server | Harden | Target restriction/release; authority, reason, duration and audit. (TextCmd_NoTalk, line 4284) |
| 67 | /talk /nota | GAMEMASTER | Server | Harden | Target restriction/release; authority, reason, duration and audit. (TextCmd_Talk, line 4285) |
| 68 | /getgold /gg | ADMINISTRATOR | Server | Replace | Legacy administrator AddGold; replace with bounded add/dec/set/show Penya, preserve 32-bit cap. (TextCmd_GetGold, line 4286) |
| 69 | /indirect /id | GAMEMASTER | Both | Dev-only | Remote NPC dialogue route; controlled QA only, preserve interaction authority. (TextCmd_indirect, line 4287) |
| 70 | /onekill /ok | GAMEMASTER | Both | Dev-only | One-hit testing modes; keep separate from normal gameplay acceptance. (TextCmd_Onekill, line 4288) |
| 71 | /noonekill /nook | GAMEMASTER | Both | Dev-only | One-hit testing modes; keep separate from normal gameplay acceptance. (TextCmd_NoOnekill, line 4289) |
| 72 | /ip | OPERATOR | Both | Restrict / retire candidate | Operator address lookup; not ordinary gameplay tooling. Exceptional audited use or remove. (TextCmd_ip, line 4290) |
| 73 | /userlist /ul | ADMINISTRATOR | Server | Keep | Read-only operational population diagnostics; return necessary fields only. (TextCmd_userlist, line 4291) |
| 74 | /count /cnt | GAMEMASTER | Server | Keep | Read-only operational population diagnostics; return necessary fields only. (TextCmd_count, line 4292) |
| 75 | /system /sys | GAMEMASTER | Server | Keep | Announcements; validate bounded text and scope. (TextCmd_System, line 4293) |
| 76 | /loadscript /loscr | GAMEMASTER | Both | Dev-only | World dialogue hot reload; controlled maintenance, avoid in-flight sessions. (TextCmd_LoadScript, line 4295) |
| 77 | /level /lv | GAMEMASTER | Server | Keep | Self or named job/level setting; retain native progression and persistence. (TextCmd_Level, line 4299) |
| 78 | /stat | GAMEMASTER | Server | Harden | Bound allocation and native stat recalculation. (TextCmd_stat, line 4300) |
| 79 | /skilllevelAll /slvall | GAMEMASTER | Server | Keep | Current-job skill maximum for Alpha; preserve eligibility. (TextCmd_SkillLevelAll, line 4301) |
| 80 | /skilllevel /slv | GAMEMASTER | Both | Harden | Individual skill level; validate learned skill, job and cap. (TextCmd_SkillLevel, line 4302) |
| 81 | /ResistItem /ritem | ADMINISTRATOR | Both | Harden | Administrator item resistance adjustment; unify checked slot identity and element/socket policy. (TextCmd_ResistItem, line 4303) |
| 82 | /InitSkillExp /InitSE | GAMEMASTER | Server | Keep | Skill EXP reset; clarify scope and confirm destructive reset. (TextCmd_InitSkillExp, line 4305) |
| 83 | /ItemEvent /ie | ADMINISTRATOR | Server | Harden | Timed event; validate item, count, schedule and scope. (TextCmd_ItemEvent, line 4308) |
| 84 | /ex /EX | ADMINISTRATOR | Server | Replace | Combined rate override; named finite bounded rates and reset, coordinate moon modifiers. (TextCmd_X3, line 4314) |
| 85 | /supermoon /sm | GAMEMASTER | Server | Keep | Manual moon commands; retain authoritative schedule and modifier reset. (TextCmd_SuperMoon, line 4315) |
| 86 | /bluemoon /bm | GAMEMASTER | Server | Keep | Manual moon commands; retain authoritative schedule and modifier reset. (TextCmd_BlueMoon, line 4316) |
| 87 | /kill /kp | ADMINISTRATOR | Server | Dev-only | Administrator defeats lower-authority target; not genuine player PK. (TextCmd_KillPlayerV15, line 4317) |
| 88 | /pushpower /pp | ADMINISTRATOR | Server | Keep | Knockback test; retain target/world validation. (TextCmd_PushPowerV15, line 4318) |
| 89 | /aroundkill /ak | GAMEMASTER | Server | Harden | Radius monster damage; bounded scope and report affected count. (TextCmd_AroundKill, line 4319) |
| 90 | /PartyLevel /plv | GAMEMASTER | Server | Harden | Validate party and V15 progression bounds. (TextCmd_PartyLevel, line 4321) |
| 91 | /SetPlayerName /spn | GAMEMASTER | Server | Harden | Name change; unique validated name, session, authority and durable receipt. (TextCmd_QuerySetPlayerName, line 4325) |
| 92 | /SetGuildName /sgn | GAMEMASTER | Server | Hold / review | Master rename request; transactional guild rename acceptance incomplete. (TextCmd_QuerySetGuildName, line 4328) |
| 93 | /Snoop /snoop | GAMEMASTER | Server | Restrict / retire candidate | Legacy chat monitoring; remove from routine staff gameplay tools or keep exceptional audited administrator use. (TextCmd_SetSnoop, line 4332) |
| 94 | /SnoopGuild /sg | GAMEMASTER | Server | Restrict / retire candidate | Legacy chat monitoring; remove from routine staff gameplay tools or keep exceptional audited administrator use. (TextCmd_SetSnoopGuild, line 4333) |
| 95 | /runeq | GAMEMASTER | Server | Dev-only | Legacy world event request; review semantics and allowlist. (TextCmd_Runeq, line 4337) |
| 96 | /GuildStat /gstat | GAMEMASTER | Server | Harden | Guild metadata/quest changes; validate progression, target and durable transition. (TextCmd_GuildStat, line 4341) |
| 97 | /SetGuildQuest /sgq | GAMEMASTER | Server | Harden | Guild metadata/quest changes; validate progression, target and durable transition. (TextCmd_SetGuildQuest, line 4342) |
| 98 | /DeclWar /declwar | GAMEMASTER | Client | Review | Client native guild war request; preserve server leader authority. (TextCmd_DeclWar, line 4346) |
| 99 | /createguild /cg | GAMEMASTER | Server | Harden | Guild creation; native prerequisites, naming and durable ownership. (TextCmd_CreateGuild, line 4348) |
| 100 | /destroyguild /dg | GAMEMASTER | Client | Review | Client guild destruction request; confirm and preserve master/server authority. (TextCmd_DestroyGuild, line 4349) |
| 101 | /rgm | GAMEMASTER | Client | Review | Client guild-member removal; preserve server rank/authority. (TextCmd_RemoveGuildMember, line 4350) |
| 102 | /GuildRanking /ranking | GAMEMASTER | Server | Harden | Triggers DB ranking update; throttle and restrict maintenance. (TextCmd_GuildRanking, line 4353) |
| 103 | /respawnsetting /rs | GAMEMASTER | Server | Keep | Read-only current-world respawn diagnostic. (TextCmd_RespawnMonster, line 4389) |
| 104 | /monstersetting /ms | GAMEMASTER | Client | Consolidate | Client modifier display; clearer monster-info alias. (TextCmd_PropMonster, line 4391) |
| 105 | /gamesetting /gs | GAMEMASTER | Server | Keep | Native settings snapshot; improve effective-rate reporting. (TextCmd_GameSetting, line 4393) |
| 106 | /PvpParam /p_Param | GAMEMASTER | Server | Replace | Combined fame and karma setter; new karma commands cover one half. Replace only after checked fame commands. (TextCmd_PvpParam, line 4409) |
| 107 | /RecoverMode /r_mode | GAMEMASTER | Client | Review | Client chaos recovery request; verify native gameplay eligibility. (TextCmd_RecoverMode, line 4410) |
| 108 | /QuestState /qs | ADMINISTRATOR | Server | Harden | Admin quest mutations; validate ID, state, capacity and reward idempotence. (TextCmd_QuestState, line 4414) |
| 109 | /EndQuest /eq | ADMINISTRATOR | Server | Harden | Admin quest mutations; validate ID, state, capacity and reward idempotence. (TextCmd_EndQuest, line 4415) |
| 110 | /BeginQuest /bq | ADMINISTRATOR | Server | Harden | Admin quest mutations; validate ID, state, capacity and reward idempotence. (TextCmd_BeginQuest, line 4416) |
| 111 | /RemoveQuest /rq | ADMINISTRATOR | Server | Harden | Admin quest mutations; validate ID, state, capacity and reward idempotence. (TextCmd_RemoveQuest, line 4417) |
| 112 | /RemoveAllQuest /raq | ADMINISTRATOR | Server | Dev-only | Destructive quest/history resets; Alpha-only explicit target, confirmation and audit. (TextCmd_RemoveAllQuest, line 4418) |
| 113 | /RemoveCompleteQuest /rcq | ADMINISTRATOR | Server | Dev-only | Destructive quest/history resets; Alpha-only explicit target, confirmation and audit. (TextCmd_RemoveCompleteQuest, line 4419) |
| 114 | /jobname /jn | GAMEMASTER | Client | Consolidate | Client job reference; merge into structured GM help while retaining alias. (TextCmd_JobName, line 4385) |

## Inactive privileged source registrations

Absent from current preprocessed maps. Not proof of useless source. Review flags and dependencies before retirement.

| Command | Role | Source line | Disposition |
|---|---|---:|---|
| /GuildRankingUpdate | GAMEMASTER | 4355 | Compiled out; review subsystem before removal |
| /sbready | GAMEMASTER | 4362 | Compiled out; review subsystem before removal |
| /sbstart | GAMEMASTER | 4363 | Compiled out; review subsystem before removal |
| /sbstart2 | GAMEMASTER | 4364 | Compiled out; review subsystem before removal |
| /sbend | GAMEMASTER | 4365 | Compiled out; review subsystem before removal |
| /sbreport | GAMEMASTER | 4366 | Compiled out; review subsystem before removal |
| /gmitem | GAMEMASTER | 4367 | Compiled out; review subsystem before removal |
| /gmnotitem | GAMEMASTER | 4368 | Compiled out; review subsystem before removal |
| /gmattck | GAMEMASTER | 4369 | Compiled out; review subsystem before removal |
| /gmnotattck | GAMEMASTER | 4370 | Compiled out; review subsystem before removal |
| /gmcommunity | GAMEMASTER | 4371 | Compiled out; review subsystem before removal |
| /gmnotcommunity | GAMEMASTER | 4372 | Compiled out; review subsystem before removal |
| /gmobserve | GAMEMASTER | 4373 | Compiled out; review subsystem before removal |
| /gmnotobserve | GAMEMASTER | 4374 | Compiled out; review subsystem before removal |
| /EscapeReset | GAMEMASTER | 4375 | Compiled out; review subsystem before removal |
| /bsopen | GAMEMASTER | 4378 | Compiled out; review subsystem before removal |
| /bsclose | GAMEMASTER | 4379 | Compiled out; review subsystem before removal |
| /changeshopcost | ADMINISTRATOR | 4396 | Compiled out; review subsystem before removal |
| /setmonsterrespawn | ADMINISTRATOR | 4397 | Compiled out; review subsystem before removal |
| /ItemDropRate | ADMINISTRATOR | 4402 | Compiled out; review subsystem before removal |
| /GoldDropRate | ADMINISTRATOR | 4403 | Compiled out; review subsystem before removal |
| /MonsterExpRate | ADMINISTRATOR | 4404 | Compiled out; review subsystem before removal |
| /MonsterHitRate | ADMINISTRATOR | 4405 | Compiled out; review subsystem before removal |

## Proposed additions (not implemented)

- /gmhelp [category]: permission-filtered syntax and examples.
- /pkstatus [player], /expboxstatus [player], /savestatus [player]: read-only transaction diagnostics, never bypass or fabricate receipts.
- /heal [player], /revive [player]: native resource/revival lifecycle, refuse unresolved state.
- /addpenya, /decpenya, /setpenya, /showpenya: checked current 32-bit wallet.
- /weather status, /moonstatus, /rates: actual active modifiers and timer.
- /questinfo <id>, /queststatus [player]: actual prerequisites and progress.
- Checked fame commands before retirement of /PvpParam.

Review priorities: fix GM /save all authority, /rmvnpc duplicate dispatch and unsafe /createchar copy; unify useful aliases; restrict destructive/mass/privacy-sensitive commands; connected positive/negative authority and persistence tests for retained commands.

Disposition counts: Keep / new: 4, Dev-only: 14, Harden: 28, Keep: 42, Consolidate: 13, Replace: 4, Retire candidate: 1, Restrict / retire candidate: 3, Hold / review: 1, Review: 4.
