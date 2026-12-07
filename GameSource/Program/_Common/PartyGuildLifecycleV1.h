#ifndef FV5_PARTY_GUILD_LIFECYCLE_V1_H
#define FV5_PARTY_GUILD_LIFECYCLE_V1_H
#include <stdint.h>
#include <limits.h>
namespace PartyGuildLifecycleV1 {
inline bool MemberId(uint32_t id){return id!=0&&id!=UINT32_MAX;}
inline bool Index(int index,int count,int cap){return count>=0&&count<=cap&&index>=0&&index<count;}
inline bool ItemMode(int mode){return mode>=0&&mode<=3;}
inline bool ExpMode(int mode){return mode>=0&&mode<=1;}
inline bool SnapshotExpMode(int mode){return mode>=0&&mode<=2;}
inline bool AdvancedAllowed(int kind,int level){return kind==0&&level>=10;}
inline bool Expired(int64_t now,int64_t then){return then>=0&&now>=then&&uint64_t(now-then)>600;}
inline bool GuildRank(int rank){return rank>=0&&rank<5;}
inline bool GuildLevel(int level,int cap){return level>=1&&level<=cap&&cap<=50;}
inline bool GuildSalary(uint32_t rank,uint32_t amount){return rank<5&&amount<1000000;}
inline bool SignedDonation(int32_t current,uint32_t amount){
 return current>=0&&uint64_t(current)+amount<=INT32_MAX;
}
}
#endif
