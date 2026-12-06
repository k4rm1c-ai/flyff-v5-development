# V15 stat compatibility inventory

> Donor provenance clarification (2026-12-06): the earlier source audited below has 146 destination definitions. The owner believes that donor was V19; its exact version is not verified. The restored donor explicitly defines __VER 15 and has 110 destinations, and the other restored donor defines __VER 21. Existing compatible stat implementations are retained; the table below describes the earlier audit, not the restored V15 tree.


Source: local V15 Resource/defineAttribute.h; main V5 resource header and audited combat consumers.
Status: applied source only, not compiled into game or live tested.

| Destination | V15 ID | V5 ID | Status |
|---|---:|---:|---|
| DST_NONE | 0 | 0 | Neutral identifier |
| DST_STR | 1 | 1 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_DEX | 2 | 2 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_INT | 3 | 3 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_STA | 4 | 4 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_YOY_DMG | 5 | 5 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_BOW_DMG | 6 | 6 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_CHR_RANGE | 7 | 7 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_BLOCK_RANGE | 8 | 8 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_CHR_CHANCECRITICAL | 9 | 9 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_CHR_BLEEDING | 10 | 10 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_SPEED | 11 | 11 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_ABILITY_MIN | 12 | 12 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_ABILITY_MAX | 13 | 13 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_BLOCK_MELEE | 14 | 14 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_MASTRY_EARTH | 15 | 15 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_STOP_MOVEMENT | 16 | 16 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_MASTRY_FIRE | 17 | 17 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_MASTRY_WATER | 18 | 18 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_MASTRY_ELECTRICITY | 19 | 19 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_MASTRY_WIND | 20 | 20 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_KNUCKLE_DMG | 21 | 21 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_PVP_DMG_RATE | 22 | 106 | New calculation integrated; build and live QA pending |
| DST_ATTACKSPEED | 24 | 24 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_SWD_DMG | 25 | 25 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_ADJDEF | 26 | 26 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_RESIST_MAGIC | 27 | 27 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_RESIST_ELECTRICITY | 28 | 28 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_REFLECT_DAMAGE | 29 | 29 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_RESIST_FIRE | 30 | 30 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_RESIST_WIND | 31 | 31 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_RESIST_WATER | 32 | 32 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_RESIST_EARTH | 33 | 33 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_AXE_DMG | 34 | 34 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_HP_MAX | 35 | 35 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_MP_MAX | 36 | 36 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_FP_MAX | 37 | 37 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_HP | 38 | 38 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_MP | 39 | 39 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_FP | 40 | 40 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_HP_RECOVERY | 41 | 41 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_MP_RECOVERY | 42 | 42 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_FP_RECOVERY | 43 | 43 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_KILL_HP | 44 | 44 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_KILL_MP | 45 | 45 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_KILL_FP | 46 | 46 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_ADJ_HITRATE | 47 | 47 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_CLEARBUFF | 49 | — | Deferred: dependent or missing donor runtime |
| DST_CHR_STEALHP_IMM | 50 | 50 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_ATTACKSPEED_RATE | 51 | 107 | New calculation integrated; build and live QA pending |
| DST_HP_MAX_RATE | 52 | 86 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_MP_MAX_RATE | 53 | 87 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_FP_MAX_RATE | 54 | 88 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_CHR_WEAEATKCHANGE | 55 | 55 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_CHR_STEALHP | 56 | 56 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_CHR_CHANCESTUN | 57 | 57 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_AUTOHP | 58 | 58 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_CHR_CHANCEDARK | 59 | 59 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_CHR_CHANCEPOISON | 60 | 60 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_IMMUNITY | 61 | 61 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_ADDMAGIC | 62 | 62 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_CHR_DMG | 63 | 63 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_CHRSTATE | 64 | 64 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_PARRY | 65 | 65 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_ATKPOWER_RATE | 66 | 66 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_EXPERIENCE | 67 | 108 | New calculation integrated; build and live QA pending |
| DST_JUMPING | 68 | 68 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_CHR_CHANCESTEALHP | 69 | 69 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_CHR_CHANCEBLEEDING | 70 | 70 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_RECOVERY_EXP | 71 | 71 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_ADJDEF_RATE | 72 | 72 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_MP_DEC_RATE | 73 | 73 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_FP_DEC_RATE | 74 | 74 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_SPELL_RATE | 75 | 75 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_CAST_CRITICAL_RATE | 76 | 76 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_CRITICAL_BONUS | 77 | 77 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_ATKPOWER_RATE_MAGIC | 78 | 109 | New calculation integrated; build and live QA pending |
| DST_MONSTER_DMG | 79 | 110 | New calculation integrated; build and live QA pending |
| DST_PVP_DMG | 80 | 111 | New calculation integrated; build and live QA pending |
| DST_MELEE_STEALHP | 81 | 112 | New calculation integrated; build and live QA pending |
| DST_HEAL | 82 | 113 | New calculation integrated; build and live QA pending |
| DST_ATKPOWER | 83 | 114 | New calculation integrated; build and live QA pending |
| DST_ONEHANDMASTER_DMG | 85 | 115 | New calculation integrated; build and live QA pending |
| DST_TWOHANDMASTER_DMG | 86 | 116 | New calculation integrated; build and live QA pending |
| DST_YOYOMASTER_DMG | 87 | 117 | New calculation integrated; build and live QA pending |
| DST_BOWMASTER_DMG | 88 | 118 | New calculation integrated; build and live QA pending |
| DST_KNUCKLEMASTER_DMG | 89 | 119 | New calculation integrated; build and live QA pending |
| DST_HAWKEYE_RATE | 90 | 120 | New calculation integrated; build and live QA pending |
| DST_RESIST_MAGIC_RATE | 91 | 121 | New calculation integrated; build and live QA pending |
| DST_GIFTBOX | 92 | 122 | New calculation integrated; build and live QA pending |
| DST_RESTPOINT_RATE | 93 | — | Deferred: dependent or missing donor runtime |
| DST_IGNORE_DMG_PVP | 94 | — | Deferred: dependent or missing donor runtime |
| DST_CHANCEDROP | 95 | 123 | New calculation integrated; build and live QA pending |
| DST_GOLDDROP | 96 | 124 | New calculation integrated; build and live QA pending |
| DST_STR_PERCENT | 97 | 125 | New calculation integrated; build and live QA pending |
| DST_DEX_PERCENT | 98 | 126 | New calculation integrated; build and live QA pending |
| DST_INT_PERCENT | 99 | 127 | New calculation integrated; build and live QA pending |
| DST_STA_PERCENT | 100 | 128 | New calculation integrated; build and live QA pending |
| DST_MONSTER_DMG_BOSS | 101 | 129 | New calculation integrated; build and live QA pending |
| DST_MONSTER_RESIST_BOSS | 102 | 130 | New calculation integrated; build and live QA pending |
| DST_TAKE_PVE_DMG_PHYSICAL_RATE | 103 | 131 | New calculation integrated; build and live QA pending |
| DST_TAKE_PVE_DMG_MAGIC_RATE | 104 | 132 | New calculation integrated; build and live QA pending |
| DST_HEALING_AMP | 105 | 105 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_COLLECTOR_TIME | 106 | — | Deferred: dependent or missing donor runtime |
| DST_CHANCEDROP_PIECE | 107 | — | Deferred: dependent or missing donor runtime |
| DST_TAKE_PVP_DMG_PHYSICAL_RATE | 108 | 133 | New calculation integrated; build and live QA pending |
| DST_TAKE_PVP_DMG_MAGIC_RATE | 109 | 134 | New calculation integrated; build and live QA pending |
| DST_DROP_ITEM_ALLGRADE_RATE | 110 | — | Deferred: dependent or missing donor runtime |
| DST_DROP_ITEM_ONEMORE_CHANCE | 111 | — | Deferred: dependent or missing donor runtime |
| DST_GIVE_PVE_DMG_ELEMENT_FIRE_RATE | 112 | 135 | New calculation integrated; build and live QA pending |
| DST_GIVE_PVE_DMG_ELEMENT_WATER_RATE | 113 | 136 | New calculation integrated; build and live QA pending |
| DST_GIVE_PVE_DMG_ELEMENT_ELECT_RATE | 114 | 137 | New calculation integrated; build and live QA pending |
| DST_GIVE_PVE_DMG_ELEMENT_WIND_RATE | 115 | 138 | New calculation integrated; build and live QA pending |
| DST_GIVE_PVE_DMG_ELEMENT_EARTH_RATE | 116 | 139 | New calculation integrated; build and live QA pending |
| DST_ADJ_ITEM_EQUIP_LEVEL | 117 | — | Deferred: dependent or missing donor runtime |
| DST_SKILL_LEVELUP_ALL | 118 | — | Deferred: dependent or missing donor runtime |
| DST_GIVE_DMG_RATE_ENEMY_STUN | 119 | 140 | New calculation integrated; build and live QA pending |
| DST_GIVE_DMG_RATE_ENEMY_DARK | 120 | 141 | New calculation integrated; build and live QA pending |
| DST_GIVE_DMG_RATE_ENEMY_POISON | 121 | 142 | New calculation integrated; build and live QA pending |
| DST_GIVE_DMG_RATE_ENEMY_SLOW | 122 | 143 | New calculation integrated; build and live QA pending |
| DST_GIVE_DMG_RATE_ENEMY_BLEEDING | 123 | 144 | New calculation integrated; build and live QA pending |
| DST_GIVE_DMG_RATE_ENEMY_SILENT | 124 | 145 | New calculation integrated; build and live QA pending |
| DST_GIVE_DMG_RATE_ENEMY_LOOT | 125 | 146 | New calculation integrated; build and live QA pending |
| DST_GIVE_DMG_RATE_ENEMY_SETSTONE | 126 | — | Deferred: dependent or missing donor runtime |
| DST_GIVE_DMG_RATE_ENEMY_SLEEPING | 127 | — | Deferred: dependent or missing donor runtime |
| DST_PET_EXPERIENCE | 128 | — | Deferred: dependent or missing donor runtime |
| DST_GOLD | 10000 | 79 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_PXP | 10001 | 80 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_RESIST_ALL | 10002 | 81 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_STAT_ALLUP | 10003 | 82 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_HPDMG_UP | 10004 | 83 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_DEFHITRATE_DOWN | 10005 | 84 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_CURECHR | 10006 | 85 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_HP_RECOVERY_RATE | 10007 | 89 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_MP_RECOVERY_RATE | 10008 | 90 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_FP_RECOVERY_RATE | 10009 | 91 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_LOCOMOTION | 10010 | 92 | Existing named parameter; original ID retained (not proof of full runtime parity) |
| DST_MASTRY_ALL | 10011 | 147 | New calculation integrated; build and live QA pending |
| DST_ALL_RECOVERY | 10012 | 148 | New calculation integrated; build and live QA pending |
| DST_ALL_RECOVERY_RATE | 10013 | 149 | New calculation integrated; build and live QA pending |
| DST_KILL_ALL | 10014 | 150 | New calculation integrated; build and live QA pending |
| DST_KILL_HP_RATE | 10015 | 151 | New calculation integrated; build and live QA pending |
| DST_KILL_MP_RATE | 10016 | 152 | New calculation integrated; build and live QA pending |
| DST_KILL_FP_RATE | 10017 | 153 | New calculation integrated; build and live QA pending |
| DST_KILL_ALL_RATE | 10018 | 154 | New calculation integrated; build and live QA pending |
| DST_ALL_DEC_RATE | 10019 | 155 | New calculation integrated; build and live QA pending |

## V5-only parameters retained

- DST_ABRASION = 51
- DST_ADJROLL = 52
- DST_ADJ_SPELLRATE = 48
- DST_AP = 53
- DST_ARM_RATE = 22
- DST_GROGGY = 54
- DST_LEG_RATE = 23
- DST_REATTACKDELAY = 67
- DST_SPEED_PENALTY = 49

## Port decisions

- V5 base class/level/PK formulas and existing item values retained. Magic-only attack applies to magic skills as in V15. Separate PvP/PvE and status bonuses exclude reflected/forced damage. Boss-only effects follow donor RANK_SUPER. Recovery percent effects evaluated dynamically to avoid equipment removal drift. Giftbox rolls capped at 16. Life steal limited to actual melee damage, kill recovery limited to confirmed monster deaths. V15 donor had an unreachable boss-resistance branch, corrected for the V5 port. V15 donor custom 5.5x monster scaling not imported. No new item bonuses assigned. New parameters compiled and live tests still required.
