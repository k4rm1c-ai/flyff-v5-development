# Minimal starter profile: source-derived vital points

For the newly requested profile, use level 1, JOB_VAGRANT (0), STR/STA/DEX/INT 15, and full current points **HP 230, MP 63, FP 32**. These values assume no equipment, buff, karma penalty, adjustment, or replacement parameter changes to the base stats or maximum points. They describe the requested new profile; they are not a claim about historical retail character seeds.

## Active formula and resource selection

Paths below are relative to `repair/`.

- `Source/resource/defineJob.h:27` defines `JOB_VAGRANT` as 0. A later historical definition is inside a commented section; do not use that occurrence.
- `Source/Program/_Common/VersionCommon.h` enables `__NEWATTACK0922` in the client section at line 354, world server section at line 661, and database server section at line 838. Section starts are 221, 530, and 790 respectively. These builds use the job-coefficient formulas, not the older fallback formulas after the conditional blocks.
- `Source/Program/_Common/Project.cpp:448` loads `propJob.inc` through `LoadPropJob`.
- `Source/Program/_Common/ProjectCmn.cpp:591` selects the job property record, then lines 592–595 read attack speed, maximum HP coefficient, maximum MP coefficient, maximum FP coefficient, in that order.
- Both `Run/Server/Resource/propJob.inc:3` and `Run/Client/propJob.inc:3` contain the same vagrant row beginning `JOB_VAGRANT 75.0 0.9 0.3 0.3`. Thus 75 is attack speed, and the HP/MP/FP coefficients are **0.9 / 0.3 / 0.3**.

## Calculations

`Source/Program/_Common/MoverParam.cpp:2525`–2542 implement the public maximum-point getters. Each uses the corresponding origin maximum through `GetParam(DST_*_MAX, originMaximum)`. Under the requested zero-modifier conditions, `GetParam` returns its base argument (lines 2488–2501).

| Vital | Active origin calculation | Level 1, stat 15 result | Integer maximum |
|---|---|---|---:|
| HP | `a=(HPfactor*level)/2; b=a*((level+1)/4)*(1+STA/50)+STA*10; HP=b+80` | `a=0.45; HP=0.45*0.5*1.3+150+80=230.2925` | 230 |
| MP | `((level*2+INT*8)*MPfactor+22)+(INT*MPfactor)` | `(2+120)*0.3+22+15*0.3=63.1` | 63 |
| FP | `((level*2+STA*6)*FPfactor)+(STA*FPfactor)` | `(2+90)*0.3+15*0.3=32.1` | 32 |

The HP formula is at `MoverParam.cpp:2582`–2585; MP at 2619–2620; FP at 2649–2650. Expressions use floating-point intermediate values and return/store into `int`, truncating the positive fractional part. Binary floating-point rounding does not put any result near a different integer boundary.

The non-original paths use `GetSta()`/`GetStr()` (HP), `GetInt()` (MP), and `GetSta()`/`GetStr()`/`GetDex()` (FP). Getter definitions at 2913, 2930, 2947, 2964 add the relevant `GetParam(DST_STAT,0)` and may apply karma penalties. With zero stat modifiers and no penalty mode, these remain 15. STR and DEX are read by some functions but do not enter the active job-coefficient formulas above.

## Source defaults that support the new profile

`Source/Program/_Common/Mover.cpp`, `CMover::Init`:

| Field group | Initialization | Evidence lines |
|---|---|---|
| Base STR/STA/DEX/INT | 15 each | 177–180 |
| Level | 1 | 181 |
| Experience/death experience/death level | 0 | 182–185 |
| Remaining GP / LP | 0 / 0 | 169–170 |
| Flight level / FXP / TXP | 0 / 0 / 0 | 191–193 |
| Adjustment parameters | 0 | 198 |
| Replacement parameters | `0x7FFFFFFF` sentinel under active `__XSKILL1206` | 199 |
| Authorization | `AUTH_GENERAL` | 216, 224 |
| Mode | 0 | 225 |
| Party ID | 0 | 252 |
| Death/crime/slaughter/fame/duel values | 0 | 276–292 |
| Guild ID | 0 | 318 |
| Additional maximum-HP field | 0 | 327 |

Important distinctions: `CMover::Init` sets current HP/MP/FP to **100/100/100** (154–156 and 164–166), sets job to **-1** (173), and sets player flag false (150). Those are generic object-construction placeholders, not a complete new-player profile. The requested full-health player profile must explicitly use job 0, the player semantics, and the calculated current points 230/63/32. In the full-reset behavior at `MoverParam.cpp:1340`–1342 and 1740–1742, the code assigns each current vital from its maximum getter.

This evidence does not require running a game service or a database. No Source or SQL file was modified for this tracing task. The values must be revisited if the new profile later equips items with stat or maximum-point bonuses or if `propJob.inc` changes.

## Confirmed base starter equipment

The requested practice sword plus sex-matched first vagrant suit, gauntlets, and boots preserve the above vitals. In `Run/Server/Resource/propItem.txt`, all seven applicable records have `=` for `dwDestParam1`, `dwDestParam2`, `nAdjParamVal1`, `nAdjParamVal2`, `dwChgParamVal1`, `dwChgParamVal2`, and `dwSetItem`. `scanner.cpp:1109`–1111 maps `=` to `NULL_ID`, and `ProjectCmn.cpp:1261`–1266 reads the destination and adjustment columns. These records provide neither a stat/vital destination bonus nor an item-set identifier.

| Item | Source ID | Runtime row | Full item endurance |
|---|---:|---:|---:|
| `II_WEA_SWO_PRACTICE` | 20 | 13 | 7200000 |
| `II_ARM_M_VAG_SUIT01` / `II_ARM_F_VAG_SUIT01` | 502 / 504 | 411 / 414 | 9000000 |
| `II_ARM_M_VAG_GAUNTLET01` / `II_ARM_F_VAG_GAUNTLET01` | 506 / 508 | 417 / 420 | 5850000 |
| `II_ARM_M_VAG_BOOTS01` / `II_ARM_F_VAG_BOOTS01` | 510 / 512 | 423 / 426 | 4500000 |

IDs are from `Source/resource/defineItem.h:16` and 416–426. Endurance is the runtime `dwEndurance` column (loaded by `ProjectCmn.cpp:1179`), not player HP. `CItemElem` initializes item HP to -1 at `Item.cpp:127`; `CMover::CreateItem` resolves that sentinel to the item's `dwEndurance` at `Mover.cpp:1627`–1631. Initializing generated starter items explicitly to the table's full endurance follows that normal creation behavior.

## Database/network model scalar defaults

The database/network representation has its own CMover constructor in `Source/Program/_Network/Objects/Obj.cpp:124`–268. It initializes gold 0 (176), stats 15 (180), level 1 (181), experience/death fields 0 (182–183), marking world `NULL_ID` (185), authorization `AUTH_GENERAL` (187), mode 0 (188), state mode/use item 0 (190–191), remaining GP/LP 0 (193), party and guild IDs 0 (212,214), kill/slaughter/fame/murderer values 0 (220–223), duel values 0 (230–232), skill points 0 (258). Its current-vital placeholders are 0 (131), again distinct from formula-derived full starting health.

- `m_dwExpertLv` is declared in `_Network/Objects/Obj.h:1073` and loaded from SQL in `_Database/DbManagerFun.cpp:729`, but has no assignment anywhere in the complete network constructor. A chosen new-profile value of 0 is a deliberate profile default, not evidence of a constructor default.
- Marking-world's constructor default is the null sentinel, represented as -1 in signed SQL fields. `WorldServer/DPSrvr.cpp:4286` treats either `NULL_ID` or 0 as unmarked, but this does not change which value the constructor sets.
- The network model constructs `m_pActMover` at `Obj.cpp:132`. `CActionMover`'s empty constructors at `Obj.h:953`–954 invoke its base `CAction` constructor, which sets `m_dwState=0` and `m_dwStateFlag=0` at 937–940.
- `CUserTaskBar` constructor (`_Interface/UserTaskBar.cpp:12`–15) calls `InitTaskBar`; lines 24–26 zero the applet, item, and queue shortcut arrays, and line 27 sets `m_nActionPoint=0`.
- `CMessenger` constructor (`_Common/messenger.cpp:11`–14) sets `m_dwMyState=FRS_ONLINE`; `messenger.h:8` defines that as 0. Its `std::map` friend collections begin empty. Per-friend offline/block state is separate from this owner's initial state.

`m_SkillBar` is the SQL name for the taskbar action-point value: `_Database/DbManagerFun.cpp:559` assigns `qry->GetInt("m_SkillBar")` to `m_UserTaskBar.m_nActionPoint` (also legacy `NewDbManager.cpp:1541`). Therefore its source-derived empty-taskbar default is 0. No character C++ field named `m_dwBlock`/`m_bBlock` was found in the source header scan; block-related SQL fields require tracing their actual account/character behavior or recording a deliberate new-profile default.

The database `isblock` column is a **character state**, not a numeric boolean. `Database/2.CHARACTER_STR.sql:233`, 246, 818, and 839 filter enabled characters using `isblock='F'`. Therefore a new enabled starter must use `'F'`. A historical soft-delete assigning `'D'` at 1180 is inside a block comment; active D1 physically deletes the character row at 1184. The `@iblockby` parameter defaults to an empty string at 122. `DbManager.cpp:748`–757 reads `BlockTime` and marks the transient `nBlock=1` after the recorded time has passed; existing I1 creation gives a past BlockTime. That transient packet value must not be confused with the persistent `isblock` character-state code.
