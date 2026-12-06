#ifndef V5_SOCKET_POLICY_172_H
#define V5_SOCKET_POLICY_172_H
// Dormant policy. Both client and World must call the same classifier once
// the paired v2 item/SQL migration and card-family handler are installed.
namespace SocketPolicy172 {
inline int Capacity(DWORD kind3,DWORD handed,DWORD parts) {
    if(kind3==IK3_SUIT) return 4;
    if(kind3==IK3_SHIELD && parts==PARTS_SHIELD) return 5;
    if(parts!=PARTS_RWEAPON && parts!=PARTS_LWEAPON) return 0;
    if(handed==HD_ONE) return 5;
    if(handed==HD_TWO && parts==PARTS_RWEAPON) return 10;
    return 0;
}
// Existing eight V5 rates retained exactly. Late slots use the explicit
// V15 donor baseline in the separate precise-rate path below.
static const int kDice8[8]={80,50,20,5,3,2,1,1};
static const int kDice10[8]={85,55,25,10,6,4,2,1};
inline bool Chance(int dice,int capacity,int existing,int& percent) {
    if(capacity!=4 && capacity!=5 && capacity!=10 && capacity!=8) return false;
    if(existing<0 || existing>=capacity || existing>=8) return false;
    if(dice==8) percent=kDice8[existing];
    else if(dice==10) percent=kDice10[existing];
    else return false;
    return true;
}
// Basis points: one unit = 0.01 percentage point. The V15 donor
// ItemUpgrade.lua tWeaponProb entries 9/10 are 33 and 26.
// Both dice use those late-stage rates because the donor does not
// distinguish dice; the V5 first eight rates remain unchanged.
inline bool ProposedChanceBasisPoints(int dice,int capacity,int existing,int& points) {
    points=0;
    if(dice!=8&&dice!=10)return false;
    if(existing<8) {
        int percent=0;if(!Chance(dice,capacity,existing,percent))return false;
        points=percent*100;return true;
    }
    if(capacity!=10||existing<8||existing>=10)return false;
    points=existing==8?33:26;return true;
}
// Owner's explicit gate: storage/GM QA may exercise ten sockets,
 // but natural slot 9/10 attempts remain disabled until rates are approved.
static constexpr bool LateSlotsApproved=false;
inline bool ChanceBasisPoints(int dice,int capacity,int existing,int& points) {
    points=0;
    if(existing>=8&&!LateSlotsApproved)return false;
    return ProposedChanceBasisPoints(dice,capacity,existing,points);
}
// Exact 25% relative premium adjustment, including fractional basis points.
inline int ProtectedUnits(int points,bool premium) {
    if(points<1||points>10000)return -1;
    const int units=points*(premium?5:4);
    return units>40000?40000:units;
}
inline bool Success(unsigned roll,int units) {
    return units>0&&units<=40000&&roll<40000&&roll<(unsigned)units;
}
}
#endif
