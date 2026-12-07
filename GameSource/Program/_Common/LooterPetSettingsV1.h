#ifndef FV5_LOOTER_PET_SETTINGS_V1_H
#define FV5_LOOTER_PET_SETTINGS_V1_H
#include <stdint.h>
#include <limits.h>
#include "defineItemkind.h"
namespace LooterPetSettingsV1 {
enum Category { Penya, Weapon, Armor, Shield, Jewelry, Upgrade, CardDice, FoodPotion, Quest, Scroll, Other, Count };
enum Priority { Nearest, PenyaFirst, EquipmentFirst, QuestFirst };
enum Action { ToggleCategory=1, SetPriority, ToggleFollow, ToggleResume, Reset, ShowStats, Dismiss, ToggleFeedback };
constexpr uint32_t All=(1u<<Count)-1u;
struct Settings {
 uint32_t mask=All;
 uint8_t priority=Nearest;
 bool followOnly=false,autoResume=true,feedback=false;
};
struct Resume {
 uint32_t cage=0,serial=0;
 bool collection=false;
 void Clear(){cage=serial=0;collection=false;}
 bool Wanted()const{return collection||(cage&&serial);}
};
struct Stats {
 uint64_t items=0,penya=0;
 static void Add(uint64_t& n,uint64_t v){n=UINT64_MAX-n<v?UINT64_MAX:n+v;}
 void Record(bool gold,uint32_t quantity){if(gold)Add(penya,quantity);else Add(items,quantity);}
};
// Fixed-width owner-only client snapshot; settings and totals are display
// state, never accepted from the client as loot or ownership authority.
struct Status {
 uint32_t owner=0,pet=0,mask=All;
 uint8_t priority=Nearest,flags=2;
 uint16_t reserved=0;
 uint64_t items=0,penya=0;
};
static_assert(sizeof(Status)==32,"Looter status wire size");
inline Status MakeStatus(uint32_t owner,uint32_t pet,const Settings& s,const Stats& stats){
 return {owner,pet,s.mask,s.priority,(uint8_t)((s.followOnly?1:0)|(s.autoResume?2:0)|(s.feedback?4:0)),0,stats.items,stats.penya};
}
inline bool ValidStatus(const Status& s,uint32_t owner){
 return owner&&s.owner==owner&&s.pet!=UINT32_MAX&&!(s.mask&~All)&&s.priority<=QuestFirst&&s.flags<=7&&!s.reserved;
}
inline Category Classify(uint32_t k1,uint32_t k2,uint32_t k3){
 if(k1==IK1_GOLD)return Penya;
 if(k3==IK3_SHIELD)return Shield;
 if(k2==IK2_JEWELRY)return Jewelry;
 if(k1==IK1_WEAPON)return Weapon;
 if(k1==IK1_ARMOR)return Armor;
 if(k3==IK3_ELECARD||k3==IK3_DICE||k3==IK3_PIERDICE||k3==IK3_SOCKETCARD||k3==IK3_SOCKETCARD2)return CardDice;
 if(k3==IK3_QUEST||k3==IK3_MAP)return Quest;
 if(k3==IK3_SCROLL||k3==IK3_TEXT_SCROLL)return Scroll;
 if(k3==IK3_SUPSTONE||k2==IK2_GEM||k2==IK2_MATERIAL)return Upgrade;
 if(k2==IK2_FOOD||k2==IK2_REFRESHER||k2==IK2_POTION)return FoodPotion;
 return Other;
}
inline bool ValidAction(uint32_t action,uint32_t value){
 if(action==ToggleCategory)return value<Count;
 if(action==SetPriority)return value<=QuestFirst;
 return action>=ToggleFollow&&action<=ToggleFeedback&&value==0;
}
inline bool Allowed(const Settings& s,Category c){
 return !s.followOnly&&c>=Penya&&c<Count&&(s.mask&(1u<<c));
}
inline unsigned Rank(const Settings& s,Category c){
 if(s.priority==PenyaFirst)return c==Penya?0:1;
 if(s.priority==EquipmentFirst)return c==Weapon||c==Armor||c==Shield||c==Jewelry?0:1;
 if(s.priority==QuestFirst)return c==Quest?0:1;
 return 0;
}
inline bool Apply(Settings& s,uint32_t action,uint32_t value){
 if(!ValidAction(action,value))return false;
 switch(action){
 case ToggleCategory:s.mask^=1u<<value;break;
 case SetPriority:s.priority=(uint8_t)value;break;
 case ToggleFollow:s.followOnly=!s.followOnly;break;
 case ToggleResume:s.autoResume=!s.autoResume;break;
 case ToggleFeedback:s.feedback=!s.feedback;break;
 case Reset:s=Settings{};break;
 default:return false;
 }
 return true;
}
inline const char* CategoryName(unsigned c){
 static const char* const names[]={"Penya","Weapons","Armor","Shields","Jewelry","Upgrade materials","Cards/dice","Food/potions","Quest items","Scrolls","Other items"};
 return c<Count?names[c]:"Unknown";
}
inline const char* PriorityName(unsigned p){
 static const char* const names[]={"Nearest","Penya first","Equipment first","Quest first"};
 return p<=QuestFirst?names[p]:"Nearest";
}
inline bool CanCreditGold(int wallet,int quantity){
 return wallet>=0&&quantity>0&&quantity<=INT_MAX-wallet;
}
}
#endif
