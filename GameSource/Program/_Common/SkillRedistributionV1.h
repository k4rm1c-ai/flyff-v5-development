#ifndef FV5_SKILL_REDISTRIBUTION_V1_H
#define FV5_SKILL_REDISTRIBUTION_V1_H
#include <stdint.h>
namespace SkillRedistributionV1 {
// Reuse the existing DoUseSkillPoint request/snapshot field count.
// Nonnegative nActiveCount values retain the native first-job dialog.
static const int Incremental=-1;
inline bool Cost(uint32_t current,uint32_t maxLevel,uint32_t expTableSize,
    uint32_t units,uint32_t progress,uint32_t weight,uint32_t pool,uint32_t& cost) {
    cost=0;
    if(expTableSize<2 || !current || current>=maxLevel || current>=expTableSize-1 ||
       !weight || weight==UINT32_MAX || pool>INT32_MAX)return false;
    if(!units)units=1; // exact Change Class refund unit fallback
    if(progress>=units)return false;
    const uint64_t needed=static_cast<uint64_t>(units-progress)*weight;
    if(!needed || needed>pool || needed>INT32_MAX)return false;
    cost=static_cast<uint32_t>(needed);return true;
}
template<class Skill>
inline int ChangedSlot(const Skill* current,const Skill* requested,int first,int count,uint32_t selected) {
    if(!current || !requested || first<0 || count<=first || selected==UINT32_MAX)return -1;
    int changed=-1;
    for(int i=first;i<count;++i) {
        if(current[i].dwSkill!=requested[i].dwSkill)return -1;
        if(current[i].dwLevel==requested[i].dwLevel)continue;
        if(changed!=-1 || current[i].dwSkill!=selected || !current[i].dwLevel ||
           current[i].dwLevel==UINT32_MAX ||
           requested[i].dwLevel!=current[i].dwLevel+1)return -1;
        changed=i;
    }
    return changed;
}
}
#endif
