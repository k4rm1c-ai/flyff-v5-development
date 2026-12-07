#ifndef FV5_LOOTER_PET_BEHAVIOR_V1_H
#define FV5_LOOTER_PET_BEHAVIOR_V1_H
#include <stdint.h>
#include <math.h>
namespace LooterPetBehaviorV1 {
constexpr float SearchRadius=15.0f,SearchRadiusSq=SearchRadius*SearchRadius;
constexpr float LeashRadiusSq=30.0f*30.0f,ArrivalRadiusSq=2.0f*2.0f;
constexpr uint32_t ScanInterval=500,LootTimeout=8000,RetryCooldown=10000;
inline uint32_t ScanDelay(unsigned misses){return misses>=2?2000:misses?1000:ScanInterval;}
// Small local recovery only. Never teleport a pet or change its loot target.
struct StallWatch {
 bool tracking=false,detouring=false;
 uint32_t since=0,detourStart=0;
 float x=0,z=0;unsigned turn=0;
 void Clear(){tracking=detouring=false;since=detourStart=0;turn=0;}
 void Anchor(float px,float pz,uint32_t now){x=px;z=pz;since=now;tracking=true;}
 bool Stalled(float px,float pz,uint32_t now){
  const float dx=px-x,dz=pz-z;
  if(!tracking||dx*dx+dz*dz>=0.0625f){Anchor(px,pz,now);return false;}
  return uint32_t(now-since)>=1200;
 }
 void Start(float px,float pz,uint32_t now){Anchor(px,pz,now);detouring=true;detourStart=now;++turn;}
 bool Continue(uint32_t now,bool empty)const{return detouring&&!empty&&uint32_t(now-detourStart)<1200;}
 void Finish(float px,float pz,uint32_t now){detouring=false;Anchor(px,pz,now);}
};
inline bool DetourPoint(float x,float z,float gx,float gz,unsigned side,float& ox,float& oz){
 const float dx=gx-x,dz=gz-z,d=dx*dx+dz*dz;
 if(!(d>0.0625f&&d<=LeashRadiusSq*4.0f))return false;
 const float inv=1.0f/sqrtf(d),sign=(side&1)?-1.0f:1.0f;
 ox=x+dx*inv*0.75f-dz*inv*2.0f*sign;
 oz=z+dz*inv*0.75f+dx*inv*2.0f*sign;
 return true;
}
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
