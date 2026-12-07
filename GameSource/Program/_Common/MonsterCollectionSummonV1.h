#ifndef FV5_MONSTER_COLLECTION_SUMMON_V1_H
#define FV5_MONSTER_COLLECTION_SUMMON_V1_H
#include "MonsterCollectionStateV1.h"
namespace MonsterCollectionV1 {
static const unsigned MaxPetAllStatBonus=15;
inline unsigned ClampPetAllStatBonus(unsigned bonus){return bonus>MaxPetAllStatBonus?MaxPetAllStatBonus:bonus;}
// A paid/traded/GM-issued cage does not establish collection entitlement.
// Only the committed owner-bound progress selects the collection identity.
inline const Family* CommittedPet(const State& committed,uint32_t owner) {
 return Valid(committed,owner)&&committed.unlocked==1?GetFamily(1):0;
}
inline bool ObjectIdValid(uint32_t id) {return id!=0&&id!=UINT32_MAX;}
inline bool BindingMatches(const State& committed,uint32_t owner,uint32_t ownerObject,
 uint32_t boundPlayer,uint32_t boundObject,uint32_t cage,uint32_t mover) {
 const Family* f=CommittedPet(committed,owner);
 return f&&owner==boundPlayer&&ObjectIdValid(ownerObject)&&ownerObject==boundObject&&
    f->cage==cage&&f->mover==mover;
}
inline unsigned ActiveBonus(const State& committed,uint32_t owner,uint32_t ownerObject,
 uint32_t boundPlayer,uint32_t boundObject,uint32_t cage,uint32_t mover,
 uint32_t activePet,uint32_t actualPet,bool usableOwner,bool sameWorld,bool inRange,bool livePet) {
 if(!usableOwner||!sameWorld||!inRange||!livePet||!ObjectIdValid(activePet)||activePet!=actualPet||
    !BindingMatches(committed,owner,ownerObject,boundPlayer,boundObject,cage,mover))return 0;
 return ClampPetAllStatBonus(1); // Explicit Aibatt milestone. No later percentage denominator assumed.
}
#pragma pack(push,1)
struct PetStatusV1 { State committed;uint32_t petObject,bonus; };
#pragma pack(pop)
static_assert(sizeof(PetStatusV1)==44,"Collection status wire size");
inline PetStatusV1 MakeStatus(const State& committed,uint32_t object,unsigned bonus) {
 PetStatusV1 result={committed,bonus==1?object:0,bonus==1?1u:0u};return result;
}
inline bool ValidStatus(const PetStatusV1& status,uint32_t owner) {
 return Valid(status.committed,owner)&&
  (status.bonus==0?status.petObject==0:
   status.bonus==1&&ObjectIdValid(status.petObject)&&CommittedPet(status.committed,owner)!=0);
}
// Accept only valid same-owner non-regressing committed snapshots. The
// active object/bonus may legitimately change with summon/dismiss.
inline bool AcceptStatus(const PetStatusV1& current,const PetStatusV1& next,uint32_t owner) {
 return ValidStatus(next,owner)&&(!ValidStatus(current,owner)||Monotonic(current.committed,next.committed));
}
// A short summon-only throttle bounds object churn. Dismissal is immediate.
inline bool SummonReady(uint32_t last,uint32_t now) {return !last||uint32_t(now-last)>=500u;}
}
#endif
