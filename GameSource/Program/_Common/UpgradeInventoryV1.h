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
// Resolve a trade pointer through owned storage before dereferencing it.
inline CItemElem* OwnedTradeItem(CItemContainer<CItemElem>& bag,const CItemBase* offered)
{
    if(!offered || !bag.m_apItem || bag.GetMax()<=0 || bag.GetMax()>256)return NULL;
    for(int i=0;i<bag.GetMax();++i)
        if(static_cast<CItemBase*>(&bag.m_apItem[i])==offered)
            return &bag.m_apItem[i];
    return NULL;
}

// Validate physical slots (including empty ones) and each reserved offer.
// Keep the original conservative empty-slot rule, not the later donor economy.
inline bool TradeOfferSet(CItemContainer<CItemElem>& bag,CItemBase* const* offers,
                          int slots,int& offeredCount,int& freeCount)
{
    if(!offers || slots<0 || slots>256 || !bag.m_apItem || !bag.m_apIndex ||
       bag.GetMax()<=0 || bag.GetMax()>256 || bag.GetSize()<=0 || bag.GetSize()>bag.GetMax())
        return false;
    bool mapped[256]={false},used[256]={false};
    int freeSlots=0,count=0;
    for(int slot=0;slot<bag.GetSize();++slot)
    {
        const DWORD id=bag.m_apIndex[slot];
        if(id>=(DWORD)bag.GetMax() || mapped[id])return false;
        mapped[id]=true;
        CItemElem& item=bag.m_apItem[id];
        if(item.m_dwObjId!=id || item.m_dwObjIndex!=(DWORD)slot)return false;
        if(item.IsEmpty()){++freeSlots;continue;}
        ItemProp* prop=item.GetProp();
        if(!prop || item.m_dwItemType!=ITYPE_ITEM || prop->dwPackMax<1 || prop->dwPackMax>32767 ||
           item.m_nItemNum<=0 || item.m_nItemNum>(int)prop->dwPackMax)return false;
    }
    // The native GetCount/IsFull and Add routines must agree on the physical bag.
    for(int id=0;id<bag.GetMax();++id)
        if(bag.m_apItem[id].m_dwObjIndex<(DWORD)bag.GetSize() && !mapped[id])return false;
    for(int i=0;i<slots;++i)
    {
        if(!offers[i])continue;
        CItemElem* item=OwnedTradeItem(bag,offers[i]);
        if(!item || !Usable(bag,item,true) || item->m_nTrade<=0 ||
           item->m_nTrade>item->m_nItemNum || used[item->m_dwObjId])return false;
        used[item->m_dwObjId]=true;
        ++count;
    }
    // Reject orphan reservations that would otherwise survive settlement.
    for(int id=0;id<bag.GetMax();++id)
        if(mapped[id] && !bag.m_apItem[id].IsEmpty() &&
           bag.m_apItem[id].m_nTrade && !used[id])return false;
    offeredCount=count;freeCount=freeSlots;return true;
}

inline void ClearTradeOffers(CItemContainer<CItemElem>& bag,CItemBase** offers,int slots)
{
    if(!offers || slots<0 || slots>256)return;
    for(int i=0;i<slots;++i)
    {
        CItemElem* item=OwnedTradeItem(bag,offers[i]);
        if(item)item->m_nTrade=0;
        offers[i]=NULL;
    }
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
