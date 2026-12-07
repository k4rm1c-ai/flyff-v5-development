#ifndef V5_EXP_BOX_DEATH_170_H
#define V5_EXP_BOX_DEATH_170_H
#include <stdint.h>
#include <math.h>
namespace ExpBoxDeath170 {
struct Site { uint32_t world,layer;float x,y,z; };
struct Pending {
 uint64_t generation;uint32_t owner;Site site;bool awaitingLoss,resolved;
 uint64_t before,after,amount,boundary,loss;uint32_t levelBefore,levelAfter;
 Pending():generation(0),owner(0),awaitingLoss(false),resolved(false),before(0),after(0),amount(0),boundary(0),loss(0),levelBefore(0),levelAfter(0){}
};
inline bool Finite(const Site& s){return s.world!=0 && _finite(s.x)&&_finite(s.y)&&_finite(s.z);}
inline bool Begin(Pending& p,uint32_t owner,const Site& site){
 if(!owner || !Finite(site) || p.generation==UINT64_MAX)return false;
 ++p.generation;p.owner=owner;p.site=site;p.awaitingLoss=true;p.resolved=false;
 p.before=p.after=p.amount=p.boundary=p.loss=0;p.levelBefore=p.levelAfter=0;return true;
}
inline bool Resolve(Pending& p,uint64_t generation,uint64_t before,uint64_t after,
 uint32_t levelBefore,uint32_t levelAfter,uint64_t boundary){
 if(!p.awaitingLoss || p.resolved || p.generation!=generation || before>INT64_MAX || after>INT64_MAX ||
    !levelBefore || !levelAfter)return false;
 uint64_t lost=0;
 if(levelBefore==levelAfter){if(after>before)return false;lost=before-after;boundary=0;}
 else if(levelBefore==levelAfter+1){
  if(!boundary || before>=boundary || after>=boundary || before>INT64_MAX-boundary ||
     after>before+boundary)return false;
  lost=before+boundary-after;
 } else return false;
 p.before=before;p.after=after;p.boundary=boundary;p.loss=lost;
 p.levelBefore=levelBefore;p.levelAfter=levelAfter;
 p.amount=lost/2; // 50% of the actual EXP lost; round down.
 p.resolved=true;p.awaitingLoss=false;return true;
}
// A completed death must not recycle its generation while PK reservations
// created by that death can still be in flight.
inline void Retire(Pending& p){
 const uint64_t generation=p.generation;
 p=Pending();p.generation=generation;
}
inline bool ReadyForSave(const Pending& p,uint64_t expectedRevision,uint64_t& eventId){
 if(!p.resolved || !p.owner || !Finite(p.site) || expectedRevision>=INT64_MAX)return false;
 eventId=expectedRevision+1;return eventId!=0;
}
}
#endif
