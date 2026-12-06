#ifndef FV5_UPGRADE_INVENTORY_V1_H
#define FV5_UPGRADE_INVENTORY_V1_H
#include "UpgradeRecipeV1.h"
namespace UpgradeInventoryV1 {
inline bool Usable(CItemContainer<CItemElem>& bag,CItemElem* item,bool allowReserved=false){
 if(!bag.m_apItem||!bag.m_apIndex||!item||item->m_dwObjId>=(DWORD)bag.GetMax()||
    bag.GetAtId(item->m_dwObjId)!=item||item->m_dwObjIndex>=(DWORD)bag.GetSize()||
    bag.GetAt(item->m_dwObjIndex)!=item||item->IsEmpty()||item->m_nItemNum<=0||!item->GetProp()||bag.IsEquip(item->m_dwObjId)||
    item->m_nVend||(!allowReserved&&item->m_nTrade))return false;
#ifdef __CLIENT
 if(item->m_bRepair)return false;
#endif
 return true;
}
inline void CollectSupports(CItemContainer<CItemElem>& bag,const UpgradeRecipeV1::Recipe& recipe,
 std::vector<UpgradeRecipeV1::Stack>& stacks,int available[2]){
 stacks.clear();available[0]=available[1]=0;
 if(!bag.m_apItem)return;
 for(int i=0;i<bag.GetMax();++i){
  CItemElem* item=bag.GetAtId((DWORD)i);
  if(!Usable(bag,item)||item->m_dwObjId!=(DWORD)i||item->GetProp()->dwItemKind3!=IK3_SUPSTONE)continue;
  const int f=item->m_dwItemId==recipe.support[0]?0:item->m_dwItemId==recipe.support[1]?1:-1;
  if(f<0)continue;
  UpgradeRecipeV1::Stack st={(DWORD)i,item->m_dwItemId,item->m_nItemNum};
  stacks.push_back(st);available[f]+=item->m_nItemNum;
 }
}
}
#endif
