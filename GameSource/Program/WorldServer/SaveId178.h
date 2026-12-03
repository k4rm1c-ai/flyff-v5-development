#ifndef V5_SAVE_ID_178_H
#define V5_SAVE_ID_178_H

#include <windows.h>
#include <bcrypt.h>
#include <string.h>

namespace SaveId178 {
inline bool Has(const unsigned char id[16]) {
    if (!id) return false;
    for (unsigned i=0;i<16;++i) if (id[i]) return true;
    return false;
}
inline bool Generate(unsigned char id[16]) {
    if (!id) return false;
    memset(id,0,16);
    if (BCryptGenRandom(NULL,id,16,BCRYPT_USE_SYSTEM_PREFERRED_RNG) < 0) {
        memset(id,0,16);
        return false;
    }
    id[6] = static_cast<unsigned char>((id[6]&0x0f)|0x40); // v4
    id[8] = static_cast<unsigned char>((id[8]&0x3f)|0x80); // RFC variant
    return true;
}
}
#endif
