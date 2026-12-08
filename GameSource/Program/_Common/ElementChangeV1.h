#pragma once
#include "ScrollPortV1.h"
#include "UpgradeInventoryV1.h"
namespace ElementChangeV1 {
inline bool Part(int p){return p==PARTS_RWEAPON||p==PARTS_LWEAPON||p==PARTS_SHIELD||p==PARTS_UPPER_BODY;}
inline bool TargetPart(int p){return p==-1||Part(p);}
inline bool EligibleKind(const ItemProp* prop){
    return prop&&(prop->dwItemKind3==IK3_SHIELD||UpgradeRecipeV1::TargetKind(prop->dwItemKind2,prop->dwItemKind3,UpgradeRecipeV1::ELEMENT));
}
inline bool Eligible(CMover* mover,CItemElem* item,int part,int desired) {
    if(!mover||!item||!TargetPart(part)||!mover->m_Inventory.m_apItem||item->m_dwObjId>255||
       item->m_dwObjId>=(DWORD)mover->m_Inventory.GetMax()||
       mover->m_Inventory.GetAtId(item->m_dwObjId)!=item||
       item->IsEmpty()||item->m_nItemNum!=1||item->m_nTrade||item->m_nVend)return false;
    if(part==-1){if(!UpgradeInventoryV1::Usable(mover->m_Inventory,item))return false;}
    else if(mover->GetEquipItem(part)!=item||!mover->m_Inventory.IsEquip(item->m_dwObjId))return false;
#ifdef __CLIENT
    if(item->m_bRepair)return false;
#endif
    bool temporary=false;
#ifdef __S1201_NEW_SM_CODE
    temporary=item->m_nResistSMItemId!=0;
#endif
    return ScrollPortV1::CanChange(item->m_bItemResist,desired,item->m_nResistAbilityOption,
        true,EligibleKind(item->GetProp()),temporary);
}
}
