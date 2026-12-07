#ifndef FV5_LOOTER_PET_BEHAVIOR_V1_H
#define FV5_LOOTER_PET_BEHAVIOR_V1_H
#include <stdint.h>
namespace LooterPetBehaviorV1 {
constexpr float SearchRadius=15.0f,SearchRadiusSq=SearchRadius*SearchRadius;
constexpr float LeashRadiusSq=30.0f*30.0f,ArrivalRadiusSq=2.0f*2.0f;
constexpr uint32_t ScanInterval=500,LootTimeout=8000,RetryCooldown=10000;
inline uint32_t ScanDelay(unsigned misses){return misses>=2?2000:misses?1000:ScanInterval;}
struct RetryBlock {
 uint32_t ids[4]={},ticks[4]={};
 unsigned next=0;
 void Clear(){for(unsigned i=0;i<4;++i)ids[i]=ticks[i]=0;next=0;}
 bool Contains(uint32_t id,uint32_t now)const{
  if(!id||id==UINT32_MAX)return true;
  for(unsigned i=0;i<4;++i)if(ids[i]==id&&uint32_t(now-ticks[i])<RetryCooldown)return true;
  return false;
 }
 void Add(uint32_t id,uint32_t now){
  if(!id||id==UINT32_MAX)return;
  ids[next]=id;ticks[next]=now;next=(next+1)%4;
 }
};
inline float FollowSpeed(float speed,float distance,bool chasing){
 if(!(speed>0&&speed<=1000))return speed;
 return !chasing&&distance>100.0f&&distance<=LeashRadiusSq?speed*1.20f:speed;
}
inline bool BetterRanked(float distance,float best,unsigned rank,unsigned bestRank,bool hasTarget){
 return distance>=0&&distance<=SearchRadiusSq&&(!hasTarget||rank<bestRank||(rank==bestRank&&distance<best));
}
inline bool WithinLeash(float d){return d>=0 && d<=LeashRadiusSq;}
inline bool Arrived(float d){return d>=0 && d<=ArrivalRadiusSq;}
inline bool BetterTarget(float d,float best,bool hasTarget){
 return d>=0 && d<=SearchRadiusSq && (!hasTarget || d<best);
}
inline bool ScanReady(uint32_t last,uint32_t now){return uint32_t(now-last)>=ScanInterval;}
inline bool Expired(uint32_t start,uint32_t now){return uint32_t(now-start)>=LootTimeout;}
}
#endif
