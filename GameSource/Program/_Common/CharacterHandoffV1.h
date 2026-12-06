#ifndef FV5_CHARACTER_HANDOFF_V1_H
#define FV5_CHARACTER_HANDOFF_V1_H
#include "SessionCleanupV1.h"
namespace CharacterHandoffV1 {
static const uint32_t Magic=0x31525343u; // CSR1
#pragma pack(push,1)
struct Entry {uint32_t player;char name[17];};
struct Roster {uint32_t magic,count;Entry rows[3];};
#pragma pack(pop)
static_assert(sizeof(Roster)==71,"DB/Login internal roster trailer");
inline Roster Empty(){Roster r={};r.magic=Magic;return r;}
inline bool Name(const char* p){
 return p&&*p&&std::memchr(p,0,17)!=nullptr;
}
inline bool Valid(const Roster& r){
 if(r.magic!=Magic||r.count>3)return false;
 for(unsigned i=0;i<3;++i){
  const Entry& e=r.rows[i];
  if(i>=r.count){
   if(e.player)return false;
   for(char c:e.name)if(c)return false;
   continue;
  }
  if(!e.player||e.player==UINT32_MAX||!Name(e.name))return false;
  const size_t n=std::strlen(e.name);
  for(size_t k=n+1;k<sizeof(e.name);++k)if(e.name[k])return false;
  for(unsigned j=0;j<i;++j)
   if(r.rows[j].player==e.player||!std::strcmp(r.rows[j].name,e.name))return false;
 }
 return true;
}
inline bool Add(Roster& r,uint32_t id,const char* name){
 if(!Valid(r)||r.count>=3||!id||id==UINT32_MAX||!name)return false;
 const size_t n=std::strlen(name);
 if(!n||n>16)return false;
 Roster next=r;Entry& e=next.rows[next.count++];
 e.player=id;std::memcpy(e.name,name,n+1);
 if(!Valid(next))return false;
 r=next;return true;
}
inline bool Owns(const Roster& r,uint32_t id,const char* name){
 if(!Valid(r)||!id||!name)return false;
 for(unsigned i=0;i<r.count;++i)
  if(r.rows[i].player==id&&!std::strcmp(r.rows[i].name,name))return true;
 return false;
}
inline bool Selection(uint32_t current,uint32_t requested,const char* selected,const char* name){
 return current&&current==requested&&selected&&name&&*selected&&!std::strcmp(selected,name);
}
inline bool Route(uint32_t current,uint32_t key,int64_t generation,int64_t supplied){
 return SessionCleanupV1::Matches(current,key)&&generation>0&&supplied==generation;
}
// A pending Cache may disconnect before it receives the Core join reply.
// Zero is accepted only with the same key and exact transport endpoint,
// which callers must establish under the player-manager lock.
inline bool CacheRelease(uint32_t current,uint32_t key,int64_t generation,int64_t supplied){
 return SessionCleanupV1::Matches(current,key)&&generation>0&&(supplied==0||supplied==generation);
}
}
#endif
