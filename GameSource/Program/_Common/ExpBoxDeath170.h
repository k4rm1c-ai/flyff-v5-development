#ifndef V5_EXP_BOX_DEATH_170_H
#define V5_EXP_BOX_DEATH_170_H
#include <stdint.h>
#include <math.h>
namespace ExpBoxDeath170 {
struct Site { uint32_t world,layer;float x,y,z; };
struct Pending {
 uint64_t generation;uint32_t owner;Site site;bool awaitingLoss,resolved;
 uint64_t before,after,amount;
 Pending():generation(0),owner(0),awaitingLoss(false),resolved(false),before(0),after(0),amount(0){}
};
inline bool Finite(const Site& s){return s.world!=0 && _finite(s.x)&&_finite(s.y)&&_finite(s.z);}
inline bool Begin(Pending& p,uint32_t owner,const Site& site){
 if(!owner || !Finite(site) || p.generation==UINT64_MAX)return false;
 ++p.generation;p.owner=owner;p.site=site;p.awaitingLoss=true;p.resolved=false;
 p.before=p.after=p.amount=0;return true;
}
inline bool Resolve(Pending& p,uint64_t generation,uint64_t before,uint64_t after){
 if(!p.awaitingLoss || p.resolved || p.generation!=generation || before>INT64_MAX || after>before)return false;
 const uint64_t lost=before-after;
 p.before=before;p.after=after;p.amount=(lost/10)*3+((lost%10)*3)/10;
 p.resolved=true;p.awaitingLoss=false;return true;
}
inline bool ReadyForSave(const Pending& p,uint64_t expectedRevision,uint64_t& eventId){
 if(!p.resolved || !p.owner || !Finite(p.site) || expectedRevision>=INT64_MAX)return false;
 eventId=expectedRevision+1;return eventId!=0;
}
}
#endif
