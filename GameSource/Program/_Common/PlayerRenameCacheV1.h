#pragma once
#include "GameNamePolicyV1.h"
#include <stdint.h>
#include <string>
namespace PlayerRenameCacheV1 {
struct Match {
    uint32_t owner;const char* desired;
    unsigned matches=0;bool collision=false;
    std::string oldKey;
    Match(uint32_t id,const char* name):owner(id),desired(name){}
    void Observe(uint32_t id,const char* key){
        if(!key||!*key||!id)return;
        if(id==owner){++matches;oldKey=key;}
        else if(GameNamePolicyV1::Equal(key,desired))collision=true;
    }
    bool Ready() const{
        return owner&&GameNamePolicyV1::Valid(desired)&&matches==1&&!collision&&
            !oldKey.empty()&&!GameNamePolicyV1::Equal(oldKey.c_str(),desired);
    }
};
}
