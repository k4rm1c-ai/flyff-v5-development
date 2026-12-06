#ifndef FV5_SOCKET_PAYLOAD_V3_H
#define FV5_SOCKET_PAYLOAD_V3_H
#include <stdint.h>
namespace SocketPayloadV3 {
static const int Physical=10;
inline int Capacity(int version) {
    return version==1?4:version==2?8:version==3?10:0;
}
// V1/V2 retained eight card fields in their envelope, even for suit4.
inline int WireCards(int version) {
    return version==1||version==2?8:version==3?10:0;
}
template<class T> inline bool Valid(int version,int count,const T* cards,int physical) {
    const int cap=Capacity(version);
    if(!cards || !cap || count<0 || count>cap || count>physical || physical<WireCards(version))return false;
    for(int i=0;i<physical;++i)
        if(cards[i]>65535 || (i>=count && cards[i]!=0))return false;
    return true;
}
inline int VersionForCount(int count) {return count>=0&&count<=8?2:count<=10&&count>8?3:0;}
}
#endif
