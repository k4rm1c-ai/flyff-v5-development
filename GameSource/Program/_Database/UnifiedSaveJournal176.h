#ifndef V5_UNIFIED_SAVE_JOURNAL_176_H
#define V5_UNIFIED_SAVE_JOURNAL_176_H
#include <stdint.h>
#include <string.h>
#include <string>
#include <vector>
namespace UnifiedJournal176 {
static const uint32_t MAGIC=0x32535646u; // FVS2
static const uint32_t VERSION=2;
static const size_t MAX_BYTES=1024*1024,MAX_STATEMENTS=512,MAX_SQL=65535,MAX_LOG_BYTES_176=4096;
enum Kind {EXP_ORDINARY=1,PK_SAVE=2,PK_DROP=3,PK_CLAIM=4,EXP_DEATH=5,EXP_CLAIM=6};
struct Record {
 uint32_t kind,player,server;uint64_t revision,expBefore,expAfter,session;
 uint8_t saveId[16],eventId[16],claimId[16],snapshotHash[32];
 uint64_t expEvent,amount;uint32_t world,layer;float x,y,z;
 uint32_t levelBefore,levelAfter;uint64_t boundary,loss;
 std::vector<std::string> statements;std::string log;
 Record():kind(0),player(0),server(0),revision(0),expBefore(0),expAfter(0),session(0),expEvent(0),amount(0),world(0),layer(0),x(0),y(0),z(0),levelBefore(0),levelAfter(0),boundary(0),loss(0)
 {memset(saveId,0,16);memset(eventId,0,16);memset(claimId,0,16);memset(snapshotHash,0,32);}
};
inline bool Has(const uint8_t* p,size_t n){for(size_t i=0;i<n;++i)if(p[i])return true;return false;}
inline bool Zero(const uint8_t* p,size_t n){return !Has(p,n);}
inline bool Finite(float f){return f==f && f<=3.402823466e38f && f>=-3.402823466e38f;}
inline bool Valid(const Record& r){
 if(r.kind<EXP_ORDINARY||r.kind>EXP_CLAIM||!r.player||!r.server||r.revision>0x7fffffffffffffffULL||!Has(r.saveId,16)||
    r.statements.empty()||r.statements.size()>MAX_STATEMENTS||r.log.size()>MAX_LOG_BYTES_176||r.log.find('\0')!=std::string::npos)return false;
 for(size_t i=0;i<r.statements.size();++i)if(r.statements[i].empty()||r.statements[i].size()>MAX_SQL||r.statements[i].find('\0')!=std::string::npos)return false;
 if(r.kind==PK_SAVE||r.kind==PK_DROP||r.kind==PK_CLAIM) {
  if(!Has(r.eventId,16)||(r.kind==PK_SAVE&&!Has(r.snapshotHash,32))||
     (r.kind==PK_CLAIM&&!Has(r.claimId,16))||
     (r.kind!=PK_CLAIM&&!Zero(r.claimId,16))||
     (r.kind!=PK_SAVE&&!Zero(r.snapshotHash,32))||
     r.expBefore>0x7fffffffffffffffULL||r.expAfter>0x7fffffffffffffffULL)return false;
  if(r.kind==PK_DROP && r.expEvent) {
   uint64_t lost=0;
   if(r.levelBefore==r.levelAfter){if(r.boundary||r.expAfter>r.expBefore)return false;lost=r.expBefore-r.expAfter;}
   else if(r.levelBefore==r.levelAfter+1){if(!r.boundary||r.expBefore>=r.boundary||r.expAfter>=r.boundary||
      r.expBefore>INT64_MAX-r.boundary||r.expAfter>r.expBefore+r.boundary)return false;
    lost=r.expBefore+r.boundary-r.expAfter;
   }else return false;
   return r.session&&r.world&&Finite(r.x)&&Finite(r.y)&&Finite(r.z)&&
      r.loss==lost&&r.amount==(lost/10)*3+((lost%10)*3)/10;
  }
  return !r.expEvent&&!r.amount&&
         (r.kind==PK_DROP ? r.expAfter>=r.expBefore : r.expBefore==r.expAfter)&&
         !r.world&&!r.layer&&r.x==0&&r.y==0&&r.z==0;
 }
 if(!Zero(r.eventId,16)||!Zero(r.claimId,16)||!Zero(r.snapshotHash,32)||!r.session||
    r.expBefore>0x7fffffffffffffffULL||r.expAfter>0x7fffffffffffffffULL)return false;
 if(r.kind==EXP_ORDINARY)return !r.expEvent&&!r.amount&&!r.world&&!r.layer&&r.x==0&&r.y==0&&r.z==0&&
    !r.levelBefore&&!r.levelAfter&&!r.boundary&&!r.loss;
 if(!r.expEvent||!r.world||(r.kind==EXP_CLAIM&&!r.amount)||!Finite(r.x)||!Finite(r.y)||!Finite(r.z))return false;
 if(r.kind==EXP_DEATH){
  uint64_t lost=0;
  if(r.levelBefore==r.levelAfter){if(r.expAfter>r.expBefore||r.boundary)return false;lost=r.expBefore-r.expAfter;}
  else if(r.levelBefore==r.levelAfter+1){if(!r.boundary||r.expBefore>=r.boundary||r.expAfter>=r.boundary||
      r.expBefore>INT64_MAX-r.boundary||r.expAfter>r.expBefore+r.boundary)return false;
   lost=r.expBefore+r.boundary-r.expAfter;
  }else return false;
  return r.loss==lost && r.amount==(lost/10)*3+((lost%10)*3)/10;
 }
 if(r.levelBefore==r.levelAfter)return !r.boundary&&!r.loss&&r.expAfter>=r.expBefore&&r.expAfter-r.expBefore==r.amount;
 return r.levelAfter==r.levelBefore+1&&r.boundary&&r.expBefore<r.boundary&&!r.loss&&
    r.expBefore<=INT64_MAX-r.amount&&r.expAfter==r.expBefore+r.amount-r.boundary;
}
inline uint32_t Checksum(const uint8_t* p,size_t n){uint32_t h=2166136261u;for(size_t i=0;i<n;++i)h=(h^p[i])*16777619u;return h;}
inline void Put32(std::vector<uint8_t>& b,uint32_t v){for(int i=0;i<4;++i)b.push_back((uint8_t)(v>>(8*i)));}
inline void Put64(std::vector<uint8_t>& b,uint64_t v){for(int i=0;i<8;++i)b.push_back((uint8_t)(v>>(8*i)));}
inline bool Get32(const std::vector<uint8_t>& b,size_t& o,uint32_t& v){if(o>b.size()||b.size()-o<4)return false;v=0;for(int i=0;i<4;++i)v|=((uint32_t)b[o++])<<(8*i);return true;}
inline bool Get64(const std::vector<uint8_t>& b,size_t& o,uint64_t& v){if(o>b.size()||b.size()-o<8)return false;v=0;for(int i=0;i<8;++i)v|=((uint64_t)b[o++])<<(8*i);return true;}
inline void PutRaw(std::vector<uint8_t>& b,const void* p,size_t n){const uint8_t* q=(const uint8_t*)p;b.insert(b.end(),q,q+n);}
inline bool GetRaw(const std::vector<uint8_t>& b,size_t& o,void* p,size_t n){if(o>b.size()||b.size()-o<n)return false;memcpy(p,&b[o],n);o+=n;return true;}
inline bool Encode(const Record& r,std::vector<uint8_t>& b){
 if(!Valid(r))return false;b.clear();
 Put32(b,MAGIC);Put32(b,VERSION);Put32(b,0);Put32(b,r.kind);Put32(b,r.player);Put32(b,r.server);
 Put32(b,(uint32_t)r.statements.size());Put32(b,(uint32_t)r.log.size());
 Put64(b,r.revision);Put64(b,r.expBefore);Put64(b,r.expAfter);Put64(b,r.session);
 PutRaw(b,r.saveId,16);PutRaw(b,r.eventId,16);PutRaw(b,r.claimId,16);PutRaw(b,r.snapshotHash,32);
 Put64(b,r.expEvent);Put64(b,r.amount);Put32(b,r.world);Put32(b,r.layer);
 uint32_t f;memcpy(&f,&r.x,4);Put32(b,f);memcpy(&f,&r.y,4);Put32(b,f);memcpy(&f,&r.z,4);Put32(b,f);
 Put32(b,r.levelBefore);Put32(b,r.levelAfter);Put64(b,r.boundary);Put64(b,r.loss);
 for(size_t i=0;i<r.statements.size();++i){Put32(b,(uint32_t)r.statements[i].size());PutRaw(b,r.statements[i].data(),r.statements[i].size());if(b.size()>MAX_BYTES-MAX_LOG_BYTES_176-4)return false;}
 PutRaw(b,r.log.data(),r.log.size());if(b.size()>MAX_BYTES-4)return false;
 const uint32_t total=(uint32_t)b.size()+4;for(int i=0;i<4;++i)b[8+i]=(uint8_t)(total>>(8*i));
 Put32(b,Checksum(&b[0],b.size()));return true;
}
inline bool Decode(const std::vector<uint8_t>& b,Record& out){
 if(b.size()<160||b.size()>MAX_BYTES)return false;
 size_t o=0;uint32_t magic,version,total,count,logLen,f,checksum;Record r;
 if(!Get32(b,o,magic)||!Get32(b,o,version)||magic!=MAGIC||(version!=1&&version!=VERSION)||
    !Get32(b,o,total)||total!=b.size()||!Get32(b,o,r.kind)||!Get32(b,o,r.player)||!Get32(b,o,r.server)||!Get32(b,o,count)||!Get32(b,o,logLen)||
    count<1||count>MAX_STATEMENTS||logLen>MAX_LOG_BYTES_176||
    !Get64(b,o,r.revision)||!Get64(b,o,r.expBefore)||!Get64(b,o,r.expAfter)||!Get64(b,o,r.session)||
    !GetRaw(b,o,r.saveId,16)||!GetRaw(b,o,r.eventId,16)||!GetRaw(b,o,r.claimId,16)||!GetRaw(b,o,r.snapshotHash,32)||
    !Get64(b,o,r.expEvent)||!Get64(b,o,r.amount)||!Get32(b,o,r.world)||!Get32(b,o,r.layer)||
    !Get32(b,o,f))return false;memcpy(&r.x,&f,4);
 if(!Get32(b,o,f))return false;memcpy(&r.y,&f,4);
 if(!Get32(b,o,f))return false;memcpy(&r.z,&f,4);
 if(version>=2 && (!Get32(b,o,r.levelBefore)||!Get32(b,o,r.levelAfter)||!Get64(b,o,r.boundary)||!Get64(b,o,r.loss)))return false;
 if(version==1 && (r.kind==EXP_DEATH || (r.kind==PK_DROP && r.expEvent)) &&
    r.expBefore>=r.expAfter)r.loss=r.expBefore-r.expAfter;
 for(uint32_t i=0;i<count;++i){uint32_t n;if(!Get32(b,o,n)||!n||n>MAX_SQL||o>b.size()||b.size()-o<n)return false;
  r.statements.push_back(std::string((const char*)&b[o],n));o+=n;}
 if(o>b.size()||b.size()-o!=(size_t)logLen+4)return false;
 r.log.assign((const char*)&b[o],logLen);o+=logLen;
 if(!Get32(b,o,checksum)||o!=b.size()||checksum!=Checksum(&b[0],b.size()-4)||!Valid(r))return false;
 out=r;return true;
}
}
#endif
