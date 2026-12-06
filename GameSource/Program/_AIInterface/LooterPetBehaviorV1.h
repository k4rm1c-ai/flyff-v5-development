#ifndef FV5_LOOTER_PET_BEHAVIOR_V1_H
#define FV5_LOOTER_PET_BEHAVIOR_V1_H
#include <stdint.h>
namespace LooterPetBehaviorV1 {
constexpr float SearchRadius=15.0f,SearchRadiusSq=SearchRadius*SearchRadius;
constexpr float LeashRadiusSq=30.0f*30.0f,ArrivalRadiusSq=2.0f*2.0f;
constexpr uint32_t ScanInterval=500,LootTimeout=8000;
inline bool WithinLeash(float d){return d>=0 && d<=LeashRadiusSq;}
inline bool Arrived(float d){return d>=0 && d<=ArrivalRadiusSq;}
inline bool BetterTarget(float d,float best,bool hasTarget){
 return d>=0 && d<=SearchRadiusSq && (!hasTarget || d<best);
}
inline bool ScanReady(uint32_t last,uint32_t now){return uint32_t(now-last)>=ScanInterval;}
inline bool Expired(uint32_t start,uint32_t now){return uint32_t(now-start)>=LootTimeout;}
}
#endif
