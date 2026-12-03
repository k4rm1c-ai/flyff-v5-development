#ifndef V5_SOCKET_INSERTION_174_H
#define V5_SOCKET_INSERTION_174_H
#include "SocketPolicy172.h"
namespace SocketInsertion174 {
inline bool Accept(DWORD targetKind,DWORD handed,DWORD part,DWORD cardKind,int opened,int physicalMax){
 const int capacity=SocketPolicy172::Capacity(targetKind,handed,part);
 if(capacity==0 || opened<=0 || opened>capacity || opened>physicalMax)return false;
 if(targetKind==IK3_SUIT)return cardKind==IK3_SOCKETCARD;
 return cardKind==IK3_SOCKETCARD2;
}
}
#endif
