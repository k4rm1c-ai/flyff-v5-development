#pragma once
#include <stdint.h>
namespace DurationCancelV1 {
inline uint32_t Remaining(uint32_t stored,bool absolute,uint64_t now){
    if(!stored)return 0;
    if(!absolute)return stored;
    return uint64_t(stored)>now?uint32_t(uint64_t(stored)-now):0;
}
inline bool Matches(uint32_t observed,uint32_t current,uint32_t tolerance=5){
    return observed&&current&&current<=observed+uint64_t(1)&&
        uint64_t(current)+tolerance>=observed;
}
inline bool ParseUnsigned(const char* text,uint32_t& value){
    value=0;if(!text||!*text)return false;
    unsigned n=0;
    for(;*text;++text){
        if(++n>10||*text<'0'||*text>'9')return false;
        const unsigned d=unsigned(*text-'0');
        if(value>(UINT32_MAX-d)/10)return false;
        value=value*10+d;
    }
    return true;
}
#ifdef __SM_CODE_0729
inline bool Cancellable(int slot){
    if((slot>=SM_AMP_ES_S_1&&slot<=SM_AMP_ES_S_5)||(slot>=SM_AMP_EM_1&&slot<=SM_AMP_EM_5))return true;
    switch(slot){
    case SM_BANK15:case SM_BANK30:case SM_PARTYSKILL15:case SM_PARTYSKILL30:
    case SM_SHOUT15:case SM_SHOUT30:case SM_MAINTAIN_MP:case SM_MAINTAIN_FP:
    case SM_MAX_HP:case SM_MAX_HP50:case SM_ACTPOINT:
    case SM_ATTACK_UP:case SM_VELOCIJUMP:case SM_PARTYSKILL1:
    case SM_PARTYEXP1:case SM_PARTYEXP7:case SM_PARTYEXP15:
    case SM_PARTYEXTEND1:case SM_PARTYEXTEND7:case SM_PARTYEXTEND15:return true;
    default:return false;
    }
}
#endif
}
