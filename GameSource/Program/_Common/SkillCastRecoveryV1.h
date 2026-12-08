#pragma once
#include <stdint.h>
namespace SkillCastRecoveryV1 {
inline bool Recover(bool activeCast,bool livePlayerPair,bool supportTarget,int evildoing,
    uint32_t probability,uint32_t duration,int shots,unsigned hits){
    return activeCast&&livePlayerPair&&supportTarget&&evildoing>0&&
        (probability==UINT32_MAX||probability==100)&&duration>0&&duration<=0x7fffffffu&&
        shots<=1&&hits==0;
}
}
