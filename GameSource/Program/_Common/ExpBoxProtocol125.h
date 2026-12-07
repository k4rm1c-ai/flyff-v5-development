#ifndef V5_EXP_BOX_PROTOCOL_125_H
#define V5_EXP_BOX_PROTOCOL_125_H
#include <stdint.h>
#include <math.h>
#include <float.h>
#include <string.h>
namespace ExpBox125 {
static const uint32_t MAGIC=0x31425845u; // EXB1, independent new packet payload
static const uint32_t SAVE_FRAME_MARKER=0x32465845u; // EXF2 trailing save frame
static const uint32_t SAVE_ENVELOPE_MAGIC=0x33535645u; // EVS3
// Version 1 was an undeployed prototype. Version 2 carries actual EXP bounds.
static const uint16_t VERSION=3;
enum Kind { DEATH_LOSS=1, CLAIM=2, CLAIM_RESULT=3 };
#pragma pack(push,1)
struct Tag {
 uint32_t magic; uint16_t version; uint16_t bytes;
 uint32_t kind; uint32_t owner; uint64_t event; uint64_t revision;
 uint32_t world; uint32_t layer; float x,y,z; uint64_t amount;
 uint64_t expBefore; uint64_t expAfter;
 uint32_t outcome;
 uint32_t levelBefore,levelAfter; uint64_t boundary,loss;
};
struct SaveEnvelope {
 uint32_t magic; uint16_t version; uint16_t bytes;
 uint32_t owner; uint64_t revision; uint64_t expBefore; uint64_t expAfter; uint64_t sessionId;
#ifdef __FV5_SAVE_PAIR179
 unsigned char saveId[16]; // immutable across retries of this revision
#endif
};
#pragma pack(pop)
inline bool Valid(const SaveEnvelope& e) {
#ifdef __FV5_SAVE_PAIR179
 bool hasId=false; for(unsigned i=0;i<16;++i) hasId=hasId || e.saveId[i]!=0;
 if(!hasId) return false;
 const unsigned version=5;
#else
 const unsigned version=4;
#endif
 return e.magic==SAVE_ENVELOPE_MAGIC && e.version==version && e.bytes==sizeof(SaveEnvelope) && e.sessionId!=0 &&
        e.owner!=0 && e.revision<=0x7fffffffffffffffULL &&
        e.expBefore<=0x7fffffffffffffffULL && e.expAfter<=0x7fffffffffffffffULL;
}
inline bool Valid(const Tag& t) {
 if(t.magic!=MAGIC || t.version!=VERSION || t.bytes!=sizeof(Tag) || !t.owner || !t.event ||
    t.kind<DEATH_LOSS || t.kind>CLAIM_RESULT || !_finite(t.x) || !_finite(t.y) || !_finite(t.z)) return false;
 if(t.expBefore>INT64_MAX || t.expAfter>INT64_MAX || t.boundary>INT64_MAX || t.loss>INT64_MAX)return false;
 if(t.kind==DEATH_LOSS) {
  if(t.outcome!=0 || t.levelBefore!=t.levelAfter && t.levelBefore!=t.levelAfter+1)return false;
  uint64_t lost=0;
  if(t.levelBefore==t.levelAfter){
   if(t.expAfter>t.expBefore || t.boundary)return false;
   lost=t.expBefore-t.expAfter;
  } else {
   if(!t.boundary || t.expBefore>=t.boundary || t.expAfter>=t.boundary ||
      t.expBefore>INT64_MAX-t.boundary || t.expAfter>t.expBefore+t.boundary)return false;
   lost=t.expBefore+t.boundary-t.expAfter;
  }
  if(t.loss!=lost || t.amount!=lost/2)return false;
 }
 if(t.kind==CLAIM) {
  if(t.amount==0 || t.outcome!=0 || t.loss)return false;
  if(t.levelBefore==t.levelAfter){
   if(t.expAfter<t.expBefore || t.expAfter-t.expBefore!=t.amount || t.boundary)return false;
  } else if(t.levelAfter==t.levelBefore+1){
   if(!t.boundary || t.expBefore>=t.boundary || t.expBefore>INT64_MAX-t.amount ||
      t.expAfter!=t.expBefore+t.amount-t.boundary)return false;
  } else return false;
 }
 if(t.kind==CLAIM_RESULT && t.outcome>2) return false;
 return true;
}
inline bool Decode(const void* data,size_t n,Tag& out) {
 if(!data || n!=sizeof(Tag)) return false;
 Tag t; memcpy(&t,data,sizeof t);
 if(!Valid(t)) return false;
 out=t; return true;
}
inline Tag Make(uint32_t kind,uint32_t owner,uint64_t event,uint64_t revision,
 uint32_t world,uint32_t layer,float x,float y,float z,uint64_t amount,
 uint64_t expBefore,uint64_t expAfter,uint32_t outcome=0,
 uint32_t levelBefore=0,uint32_t levelAfter=0,uint64_t boundary=0,uint64_t loss=0) {
 if(kind==DEATH_LOSS && !levelBefore && !levelAfter && expBefore>=expAfter) loss=expBefore-expAfter;
 Tag t={MAGIC,VERSION,(uint16_t)sizeof(Tag),kind,owner,event,revision,world,layer,x,y,z,amount,expBefore,expAfter,outcome,levelBefore,levelAfter,boundary,loss};return t;
}
}
#endif

