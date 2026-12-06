#pragma once
#include "SocketCombatV1.h"
#ifdef __PIERCING_SM_TIME
#include "SocketPolicy172.h"
namespace SocketEquippedRatesV1 {
inline bool IsDynamic(int dst) {
    return dst==DST_HP_MAX_RATE || dst==DST_MP_MAX_RATE ||
        dst==DST_FP_MAX_RATE || dst==DST_ADJDEF_RATE;
}
inline int Rate(CMover* mover,int dst) {
    if(!mover || !mover->IsPlayer() || !mover->m_Inventory.m_apItem)return 0;
    const int parts[]={PARTS_RWEAPON,PARTS_LWEAPON,PARTS_SHIELD,PARTS_UPPER_BODY};
    CItemElem* seen[4]={};int seenCount=0;long long total=0;
    for(int i=0;i<4;++i) {
        CItemElem* item=mover->GetEquipItem(parts[i]);
        if(!item || !item->GetProp())continue;
        bool duplicate=false;for(int j=0;j<seenCount;++j)if(seen[j]==item)duplicate=true;
        if(duplicate)continue;
        seen[seenCount++]=item;
        const ItemProp* prop=item->GetProp();
        const int cap=SocketPolicy172::Capacity(prop->dwItemKind3,prop->dwHanded,prop->dwParts);
        if(cap<=0 || item->m_piercingInfo.nPiercedSize<0 ||
            item->m_piercingInfo.nPiercedSize>cap)continue;
        PIERCINGAVAIL pa={};item->GetPiercingAvail(&pa);
        if(pa.nSize<0 || pa.nSize>MAX_PIERCING_DSTPARAM)continue;
        for(int j=0;j<pa.nSize;++j)if(pa.anDstParam[j]==dst)total+=pa.anAdjParam[j];
    }
    return total>INT_MAX?INT_MAX:total<INT_MIN?INT_MIN:(int)total;
}
}
#endif
