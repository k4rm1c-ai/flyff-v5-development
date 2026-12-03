#ifndef V5_EXP_BOX_CLAIM_174_H
#define V5_EXP_BOX_CLAIM_174_H
#include "ExpBoxJoin173.h"
#include <stdint.h>
namespace ExpBoxClaim174 {
static const uint32_t MAGIC=0x31434258u; // XBC1
#pragma pack(push,1)
struct Result {uint32_t magic;uint16_t version,bytes;uint32_t owner;uint64_t event;
 uint64_t expectedRevision;uint64_t sessionId;uint32_t outcome;uint64_t committedRevision;};
#pragma pack(pop)
inline bool Valid(const Result& r){return r.magic==MAGIC&&r.version==1&&r.bytes==sizeof(r)&&r.owner&&r.event&&r.sessionId&&r.expectedRevision<0x7fffffffffffffffULL&&r.outcome>=1&&r.outcome<=3&&
 ((r.outcome==1||r.outcome==2)?r.committedRevision==r.expectedRevision+1:true);}
struct Pending {uint64_t event,revision,sessionId;bool active;Pending():event(0),revision(0),sessionId(0),active(false){}};
inline bool Begin(const ExpBoxJoin173::Row& row,uint64_t revision,uint64_t sessionId,Pending& p){
 if(!row.hasBox||!ExpBoxJoin173::Valid(row,row.owner,row.stateRevision)||row.stateRevision!=revision||!sessionId||p.active)return false;
 p.event=row.event;p.revision=revision;p.sessionId=sessionId;p.active=true;return true;
}
// Called only for the result emitted after SQL commit and journal retirement.
// Stale/failed claims retain the visible box for authoritative reload.
inline bool Apply(const Result& r,uint32_t owner,uint64_t sessionId,Pending& p,ExpBoxJoin173::Row& row){
 if(!Valid(r)||r.owner!=owner||r.sessionId!=sessionId||!p.active||p.event!=r.event||p.revision!=r.expectedRevision||p.sessionId!=r.sessionId||
    !ExpBoxJoin173::Valid(row,owner,r.expectedRevision)||!row.hasBox||row.event!=r.event)return false;
 p=Pending();
 if(r.outcome==3)return false;
 row=ExpBoxJoin173::Empty(owner,r.committedRevision);return true;
}
}
#endif
