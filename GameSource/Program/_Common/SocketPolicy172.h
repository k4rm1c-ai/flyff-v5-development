#ifndef V5_SOCKET_POLICY_172_H
#define V5_SOCKET_POLICY_172_H
// Dormant policy. Both client and World must call the same classifier once
// the paired v2 item/SQL migration and card-family handler are installed.
namespace SocketPolicy172 {
inline int Capacity(DWORD kind3,DWORD handed,DWORD parts) {
    if(kind3==IK3_SUIT) return 4;
    if(kind3==IK3_SHIELD && parts==PARTS_SHIELD) return 4;
    if(parts!=PARTS_RWEAPON && parts!=PARTS_LWEAPON) return 0;
    if(handed==HD_ONE) return 4;
    if(handed==HD_TWO && parts==PARTS_RWEAPON) return 8;
    return 0;
}
// Provisional rates, indexed only after Capacity bounds checks. Dice 8/10.
static const int kDice8[8]={80,50,20,5,3,2,1,1};
static const int kDice10[8]={85,55,25,10,6,4,2,1};
inline bool Chance(int dice,int capacity,int existing,int& percent) {
    if(capacity!=4 && capacity!=8) return false;
    if(existing<0 || existing>=capacity) return false;
    if(dice==8) percent=kDice8[existing];
    else if(dice==10) percent=kDice10[existing];
    else return false;
    return true;
}
}
#endif
