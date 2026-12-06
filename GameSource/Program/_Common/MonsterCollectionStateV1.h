#ifndef FV5_MONSTER_COLLECTION_STATE_V1_H
#define FV5_MONSTER_COLLECTION_STATE_V1_H
#include <stdint.h>
#include "MonsterCollectionRosterV1.h"
namespace MonsterCollectionV1 {
// Only Aibatt has an explicitly approved hunt requirement. Other families
// are cataloged, not assigned guessed quotas. The per-stage SQL rows and
// engine support a later, versioned rule extension without replacing cages.
static const uint32_t Magic=0x31434F4Du;
static const uint32_t Version=1;
struct Rule { uint32_t smallCount,normalCount,captainCount,giantCount; };
static const Rule Aibatt={50,30,20,25};
#pragma pack(push,1)
struct State {
 uint32_t magic,version,owner,stage,smallCount,normalCount,captainCount,giantCount,unlocked;
};
#pragma pack(pop)
static_assert(sizeof(State)==36,"Collection state wire size");
inline State Empty(uint32_t owner) {
 State s={Magic,Version,owner,1,0,0,0,0,0};return s;
}
inline bool Complete(const State& s,const Rule& r) {
 const bool regular=r.smallCount&&r.normalCount&&r.captainCount&&
   s.smallCount>=r.smallCount&&s.normalCount>=r.normalCount&&s.captainCount>=r.captainCount;
 const bool giantCount=r.giantCount&&s.giantCount>=r.giantCount;
 return regular||giantCount;
}
inline bool Valid(const State& s,uint32_t owner) {
 return owner&&s.magic==Magic&&s.version==Version&&s.owner==owner&&s.stage==1&&
  s.smallCount<=Aibatt.smallCount&&s.normalCount<=Aibatt.normalCount&&s.captainCount<=Aibatt.captainCount&&
  s.giantCount<=Aibatt.giantCount&&s.unlocked==(Complete(s,Aibatt)?1u:0u);
}
inline bool Monotonic(const State& before,const State& after) {
 return Valid(before,before.owner)&&Valid(after,before.owner)&&before.stage==after.stage&&
  after.smallCount>=before.smallCount&&after.normalCount>=before.normalCount&&after.captainCount>=before.captainCount&&
  after.giantCount>=before.giantCount&&after.unlocked>=before.unlocked&&
  (!before.unlocked || (after.smallCount==before.smallCount&&after.normalCount==before.normalCount&&
   after.captainCount==before.captainCount&&after.giantCount==before.giantCount));
}
enum Credit { Ignored=0,Counted=1,Unlocked=2 };
inline Credit Count(State& s,uint32_t owner,uint32_t mover,uint32_t world,unsigned spawn) {
 if(!Valid(s,owner)||s.unlocked||spawn!=NaturalRegion)return Ignored;
 const Variant* v=FindVariant(mover,world,spawn);
 if(!v||v->stage!=s.stage)return Ignored;
 uint32_t* value=0;uint32_t cap=0;
 switch(v->rank) {
 case 1:value=&s.smallCount;cap=Aibatt.smallCount;break;
 case 2:value=&s.normalCount;cap=Aibatt.normalCount;break;
 case 3:value=&s.captainCount;cap=Aibatt.captainCount;break;
 case 4:value=&s.giantCount;cap=Aibatt.giantCount;break;
 default:return Ignored;
 }
 if(*value>=cap)return Ignored;
 ++*value;
 if(Complete(s,Aibatt)){s.unlocked=1;return Unlocked;}
 return Counted;
}
// Bonus calculation is pure; callers must prove an entitled collection
// pet is actually summoned. Denominator is explicit, not invented here.
// Boss completion is legal only after all prior stages.
inline unsigned Bonus(unsigned completed,unsigned total,bool preBossComplete,
 unsigned bossCompleted,bool entitledSummoned) {
 if(!entitledSummoned||!total||!completed||completed>total||bossCompleted>2||
    (bossCompleted&&!preBossComplete))return 0;
 if(bossCompleted==2)return 15;
 if(bossCompleted==1)return 12;
 if(preBossComplete)return 10;
 const uint64_t ratio=static_cast<uint64_t>(completed)*100;
 if(ratio>=static_cast<uint64_t>(total)*75)return 8;
 if(ratio>=static_cast<uint64_t>(total)*50)return 6;
 if(ratio>=static_cast<uint64_t>(total)*25)return 4;
 if(ratio>=static_cast<uint64_t>(total)*10)return 2;
 return 1;
}
}
#endif
