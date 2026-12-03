#ifndef V5_EXP_BOX_JOIN_173_H
#define V5_EXP_BOX_JOIN_173_H
#include <stdint.h>
#include <string.h>
#include <float.h>
namespace ExpBoxJoin173 {
static const uint32_t MAGIC=0x314a4258u; // XBJ1
#pragma pack(push,1)
struct Row {uint32_t magic;uint16_t version,bytes;uint32_t owner;uint64_t stateRevision;
 uint8_t hasBox;uint64_t event;uint32_t world,layer;float x,y,z;uint64_t amount;};
#pragma pack(pop)
inline Row Empty(uint32_t owner,uint64_t revision){Row r;memset(&r,0,sizeof(r));r.magic=MAGIC;r.version=1;r.bytes=(uint16_t)sizeof(r);r.owner=owner;r.stateRevision=revision;return r;}
inline bool Valid(const Row& r,uint32_t expectedOwner,uint64_t expectedRevision){
 if(r.magic!=MAGIC||r.version!=1||r.bytes!=sizeof(r)||r.owner!=expectedOwner||!r.owner||r.stateRevision!=expectedRevision||r.hasBox>1)return false;
 if(!r.hasBox)return r.event==0&&r.world==0&&r.layer==0&&r.x==0&&r.y==0&&r.z==0&&r.amount==0;
 return r.event>0&&r.event<=0x7fffffffffffffffULL&&r.world>0&&r.amount>0&&r.amount<=0x7fffffffffffffffULL&&_finite(r.x)&&_finite(r.y)&&_finite(r.z);
}
}
#endif
