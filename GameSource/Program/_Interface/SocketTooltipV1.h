#pragma once
namespace SocketTooltipV1 {
struct Effect { const char* name; bool rate; double divisor; };
inline Effect Describe(int dst) {
 switch(dst) {
 case DST_STR:return {"STR",false,1};
 case DST_STA:return {"STA",false,1};
 case DST_DEX:return {"DEX",false,1};
 case DST_INT:return {"INT",false,1};
 case DST_HP_MAX_RATE:return {"Max HP",true,1};
 case DST_MP_MAX_RATE:return {"Max MP",true,1};
 case DST_FP_MAX_RATE:return {"Max FP",true,1};
 case DST_ATKPOWER_RATE:return {"Attack power",true,1};
 case DST_ADJDEF_RATE:return {"Defense",true,1};
 case DST_SPEED:return {"Movement speed",true,1};
 // The native V5 attack-speed factor ranges from 0 to 2; the donor
 // V15 tooltip uses one displayed percent for twenty parameter units.
 case DST_ATTACKSPEED:return {"Attack speed",true,20};
 case DST_CRITICAL_BONUS:return {"Additional critical damage",true,1};
 case DST_SPELL_RATE:return {"Casting speed",true,1};
 case DST_HEALING_AMP:return {"Healing power",true,0.5};
  case DST_PVP_DMG_RATE:return {"PvP damage reduction",true,1};
 case DST_ATTACKSPEED_RATE:return {"Attack speed multiplier",true,1};
 case DST_EXPERIENCE:return {"Monster EXP bonus",true,1};
 case DST_ATKPOWER_RATE_MAGIC:return {"Magic attack power",true,1};
 case DST_MONSTER_DMG:return {"Damage to monsters",true,1};
 case DST_PVP_DMG:return {"PvP damage",true,1};
 case DST_MELEE_STEALHP:return {"Melee life steal",true,1};
 case DST_HEAL:return {"Healing every 2 seconds",false,1};
 case DST_ATKPOWER:return {"Attack power",false,1};
 case DST_ONEHANDMASTER_DMG:return {"Dual-weapon mastery",false,1};
 case DST_TWOHANDMASTER_DMG:return {"Two-handed weapon mastery",false,1};
 case DST_YOYOMASTER_DMG:return {"Yoyo mastery",false,1};
 case DST_BOWMASTER_DMG:return {"Bow mastery",false,1};
 case DST_KNUCKLEMASTER_DMG:return {"Knuckle mastery",false,1};
 case DST_HAWKEYE_RATE:return {"Bow attack range",true,1};
 case DST_RESIST_MAGIC_RATE:return {"Magic skill damage reduction",true,1};
 case DST_GIFTBOX:return {"Additional drop rolls",false,1};
 case DST_CHANCEDROP:return {"Monster item drop chance",true,1};
 case DST_GOLDDROP:return {"Monster Penya drop",true,1};
 case DST_MONSTER_DMG_BOSS:return {"Damage to super bosses",true,1};
 case DST_MONSTER_RESIST_BOSS:return {"Super boss damage reduction",true,1};
 case DST_MASTRY_ALL:return {"All elemental mastery",true,1};
 case DST_ALL_RECOVERY:return {"All resource recovery",false,1};
 case DST_ALL_RECOVERY_RATE:return {"All recovery (maximum resource)",true,1};
 case DST_KILL_ALL:return {"All resources on kill",false,1};
 case DST_KILL_ALL_RATE:return {"All resources on kill (maximum)",true,1};
 case DST_ALL_DEC_RATE:return {"MP and FP cost reduction",true,1};
 case DST_STR_PERCENT:return {"STR",true,1};
 case DST_DEX_PERCENT:return {"DEX",true,1};
 case DST_INT_PERCENT:return {"INT",true,1};
 case DST_STA_PERCENT:return {"STA",true,1};
 case DST_KILL_HP_RATE:return {"HP recovery on kill (maximum)",true,1};
 case DST_KILL_MP_RATE:return {"MP recovery on kill (maximum)",true,1};
 case DST_KILL_FP_RATE:return {"FP recovery on kill (maximum)",true,1};
 case DST_TAKE_PVE_DMG_PHYSICAL_RATE:return {"PVE incoming physical damage",true,1};
 case DST_TAKE_PVE_DMG_MAGIC_RATE:return {"PVE incoming magic damage",true,1};
 case DST_TAKE_PVP_DMG_PHYSICAL_RATE:return {"PVP incoming physical damage",true,1};
 case DST_TAKE_PVP_DMG_MAGIC_RATE:return {"PVP incoming magic damage",true,1};
 case DST_GIVE_PVE_DMG_ELEMENT_FIRE_RATE:return {"Damage to fire monsters",true,1};
 case DST_GIVE_PVE_DMG_ELEMENT_WATER_RATE:return {"Damage to water monsters",true,1};
 case DST_GIVE_PVE_DMG_ELEMENT_ELECT_RATE:return {"Damage to electric monsters",true,1};
 case DST_GIVE_PVE_DMG_ELEMENT_WIND_RATE:return {"Damage to wind monsters",true,1};
 case DST_GIVE_PVE_DMG_ELEMENT_EARTH_RATE:return {"Damage to earth monsters",true,1};
 case DST_GIVE_DMG_RATE_ENEMY_STUN:return {"Damage to enemies with stun",true,1};
 case DST_GIVE_DMG_RATE_ENEMY_DARK:return {"Damage to enemies with dark",true,1};
 case DST_GIVE_DMG_RATE_ENEMY_POISON:return {"Damage to enemies with poison",true,1};
 case DST_GIVE_DMG_RATE_ENEMY_SLOW:return {"Damage to enemies with slow",true,1};
 case DST_GIVE_DMG_RATE_ENEMY_BLEEDING:return {"Damage to enemies with bleeding",true,1};
 case DST_GIVE_DMG_RATE_ENEMY_SILENT:return {"Damage to enemies with silent",true,1};
 case DST_GIVE_DMG_RATE_ENEMY_LOOT:return {"Damage to enemies with loot",true,1};
 default:return {nullptr,false,1};
 }
}
}
