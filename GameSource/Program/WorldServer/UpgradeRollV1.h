#ifndef FV5_UPGRADE_ROLL_V1_H
#define FV5_UPGRADE_ROLL_V1_H
#include <stdint.h>
#include <windows.h>
#include <bcrypt.h>
#pragma comment(lib,"bcrypt.lib")

namespace UpgradeRollV1 {
    // Reject the partial range instead of introducing modulo bias.
    inline bool MapUniform(uint32_t sample,unsigned int bound,unsigned int& out) {
        if(!bound)return false;
        const uint64_t range=uint64_t(1)<<32;
        const uint64_t limit=range-range%bound;
        if(uint64_t(sample)>=limit)return false;
        out=(unsigned int)(sample%bound);
        return true;
    }
    // The legacy global xRand state is shared by other game systems.
    // Upgrade attempts use independent Windows system RNG draws.
    inline bool Uniform(unsigned int bound,unsigned int& out) {
        if(!bound)return false;
        for(unsigned int retry=0;retry<16;++retry) {
            uint32_t sample=0;
            if(BCryptGenRandom(NULL,(PUCHAR)&sample,sizeof(sample),BCRYPT_USE_SYSTEM_PREFERRED_RNG)<0)
                return false;
            if(MapUniform(sample,bound,out))return true;
        }
        return false;
    }
    inline bool SucceedsQuarter(unsigned int roll,int quarterUnits) {
        return quarterUnits>=0&&quarterUnits<=400&&roll<400&&roll<(unsigned int)quarterUnits;
    }
    // Exactly chance successful values among the 100 rolls 0..99.
    inline bool Succeeds(unsigned int roll,int chance) {
        return chance>=0&&chance<=100&&roll<100&&roll<(unsigned int)chance;
    }
}
#endif
