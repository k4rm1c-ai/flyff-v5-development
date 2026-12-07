#ifndef FV5_QUEST_OBJECTIVE_SOURCES_V2_H
#define FV5_QUEST_OBJECTIVE_SOURCES_V2_H
#include "QuestNpcNavigationV1.h"
#include <cmath>
namespace QuestObjectiveSourcesV2 {
using QuestNpcNavigationV1::Location;
struct Spawn {uint32_t kind,id;Location location;};
struct Drop {uint32_t quest,item,mover;};
struct NpcGrant {uint32_t quest,item;const char* key;};
struct ControlSpawn {uint32_t mover,requiredItem;Location location;};
struct CarryOver {uint32_t quest,item,producer;};
#include "QuestObjectiveSourceDataV2.inl"
enum Kind {None=0,Npc=1,Control=2,Monster=5,Ground=4};
struct Choice {const Location* location;uint32_t kind,id,requiredItem;};
inline uint32_t CarryFrom(uint32_t quest,uint32_t item){
 for(const auto& x:kCarryOver)if(x.quest==quest&&x.item==item)return x.producer;
 return 0;
}
inline uint32_t RewardFrom(uint32_t quest,uint32_t item){
 for(const auto& x:kRewardSources)if(x.quest==quest&&x.item==item)return x.producer;
 return 0;
}
inline double Distance(const Location& p,double x,double z){
 const double dx=p.x-x,dz=p.z-z;return dx*dx+dz*dz;
}
inline bool Better(const Location& loc,const Choice& best,uint32_t world,double x,double z){
 if(!best.location)return true;
 const bool a=loc.world==world,b=best.location->world==world;
 if(a!=b)return a;
 if(a&&std::isfinite(x)&&std::isfinite(z))return Distance(loc,x,z)<Distance(*best.location,x,z);
 // Deterministic order from verified native files for other worlds.
 return false;
}
inline Choice FindKill(uint32_t mover,uint32_t world,double x,double z){
 Choice out={nullptr,None,0,0};
 if(!mover)return out;
 for(const auto& s:kSpawns)if(s.kind==Monster&&s.id==mover&&Better(s.location,out,world,x,z))
  out={&s.location,Monster,mover,0};
 for(const auto& s:kControlSpawns)if(s.mover==mover&&Better(s.location,out,world,x,z))
  out={&s.location,Control,mover,s.requiredItem};
 return out;
}
inline Choice FindItem(uint32_t quest,uint32_t item,uint32_t world,double x,double z){
 Choice out={nullptr,None,0,0};
 if(!item||CarryFrom(quest,item))return out;
 // Explicitly verified script grants take priority over any generic drop.
 for(const auto& grant:kNpcGrants)if(grant.quest==quest&&grant.item==item)
  for(const auto* loc:QuestNpcNavigationV1::Find(grant.key))
   if(Better(*loc,out,world,x,z))out={loc,Npc,0,0};
 if(out.location)return out;
 bool specific=false;
 for(const auto& drop:kDrops)if(drop.quest==quest&&quest&&drop.item==item){specific=true;break;}
 for(const auto& s:kSpawns){
  bool match=s.kind==Ground&&s.id==item;
  if(s.kind==Monster)
   for(const auto& drop:kDrops)
    if(drop.mover==s.id&&drop.item==item&&drop.quest==(specific?quest:0)){match=true;break;}
  if(match&&Better(s.location,out,world,x,z))out={&s.location,s.kind,s.id,0};
 }
 for(const auto& s:kControlSpawns)
  for(const auto& drop:kDrops)
   if(drop.mover==s.mover&&drop.item==item&&drop.quest==(specific?quest:0)&&Better(s.location,out,world,x,z))
    out={&s.location,Control,s.mover,s.requiredItem};
 return out;
}
}
#endif
