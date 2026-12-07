#ifndef FV5_MONSTER_COLLECTION_VIEW_V1_H
#define FV5_MONSTER_COLLECTION_VIEW_V1_H
#include "MonsterCollectionSummonV1.h"
namespace MonsterCollectionV1 {
enum ViewState { Waiting, Hunting, UnlockedStage, Summoned, RulePending, EncounterPending };
inline unsigned Step(unsigned current,int direction) {
 if(current<1 || current>TotalStages)return 1;
 if(direction<0 && current>1)return current-1;
 if(direction>0 && current<TotalStages)return current+1;
 return current;
}
inline unsigned PageFirst(unsigned current){return current>=1&&current<=TotalStages?((current-1)/24)*24+1:1;}
inline unsigned PageStep(unsigned current,int direction){const unsigned first=PageFirst(current);return direction<0?(first>24?first-24:first):(direction>0&&first+24<=TotalStages?first+24:first);}
inline unsigned Fill(uint32_t count,uint32_t goal,unsigned width) {
 if(!goal)return 0;
 return (unsigned)(uint64_t(count>goal?goal:count)*width/goal);
}
struct View {
 ViewState state; uint32_t count[4];bool canSummon,canDismiss;
};
inline View Project(const PetStatusV1& status,uint32_t owner,unsigned selected,bool connected) {
 View v={Waiting,{0,0,0,0},false,false};
 if(!connected || !ValidStatus(status,owner))return v;
 const Family* f=GetFamily(selected);
 if(!f)return v;
 v.canDismiss=status.committed.unlocked&&status.bonus==1;
 if(selected!=1){v.state=f->encounter?RulePending:EncounterPending;return v;}
 const State& c=status.committed;
 v.count[0]=c.smallCount;v.count[1]=c.normalCount;
 v.count[2]=c.captainCount;v.count[3]=c.giantCount;
 v.state=c.unlocked?(status.bonus?Summoned:UnlockedStage):Hunting;
 v.canSummon=c.unlocked&&!status.bonus;v.canDismiss=c.unlocked&&status.bonus==1;
 return v;
}
}
#endif
