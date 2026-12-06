#ifndef FV5_SOCKET_REMOVAL_V1_H
#define FV5_SOCKET_REMOVAL_V1_H
#include <stdint.h>
#include <string.h>
namespace SocketRemovalV1 {
// Native V15 CItemUpgrade::OnPiercingRemove destroys only the selected
// card, keeps the socket, and charges one million penya on success.
static const int Fee=1000000;
static const unsigned NpcMode=4;
inline bool IsBoboko(const char* key) {
    if(!key)return false;
    const char expected[]="mafl_boboko";
    for(unsigned i=0;i<sizeof(expected);++i){
        char c=key[i];
        if(c>='A' && c<='Z')c=(char)(c-'A'+'a');
        if(c!=expected[i])return false;
        if(!c)return true;
    }
    return false;
}
inline bool CanRemove(int capacity,int physical,int opened,int slot,
    uint32_t actualCard,uint32_t expectedCard,int64_t gold) {
    return capacity>0 && capacity<=physical && opened>0 && opened<=capacity &&
        slot>=0 && slot<opened && actualCard!=0 && actualCard==expectedCard && gold>=Fee;
}
}
#endif
