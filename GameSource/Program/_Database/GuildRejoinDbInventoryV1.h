#pragma once
#include "../_Common/GuildRejoinTransactionV1.h"
#include "../_Common/GuildRenameTransactionV1.h"
#include "../_PendingPk/Database/PkInventoryCloneV1.h"
namespace GuildRejoinDbInventoryV1 {
template<class Container>
GuildRejoinTransactionV1::Inventory Inspect(Container& bag,unsigned slot){
    GuildRejoinTransactionV1::Inventory state={slot,0,0,0,false,false,false};
    if(!PkInventoryCloneV1::ValidMapping(bag)||slot>=bag.m_dwItemMax)return state;
    auto* item=bag.GetAtId(slot);
    if(!item)return state;
    state.present=true;state.item=item->m_dwItemId;state.serial=item->m_dwSerialNumber;
    state.count=item->m_nItemNum>0?(unsigned)item->m_nItemNum:0;
    state.equipped=item->m_bEquip||item->m_dwObjIndex>=bag.m_dwIndexNum;
    state.usable=!state.equipped&&item->m_dwObjId==slot&&
        bag.m_apIndex[item->m_dwObjIndex]==slot&&!item->m_nTrade&&state.count>0;
#ifdef __PIERCING_SM_TIME
    state.usable=state.usable&&item->m_piercingInfo.nPiercedSize==0;
#endif
    return state;
}
template<class Container>
GuildRenameTransactionV1::Inventory InspectRename(Container& bag,unsigned slot){
    const auto i=Inspect(bag,slot);
    return {i.slot,i.item,i.serial,i.count,i.present,i.usable,i.equipped};
}
template<class Container>
bool Consume(Container& bag,unsigned slot,unsigned serial,unsigned count,unsigned itemId=GuildRejoinTransactionV1::ScrollItem){
    const auto state=Inspect(bag,slot);
    if(!state.usable||state.item!=itemId||
       state.serial!=serial||state.count!=count||!count)return false;
    auto* item=bag.GetAtId(slot);
    if(count==1){
        const unsigned index=item->m_dwObjIndex;
        item->Empty();item->m_dwObjId=slot;item->m_dwObjIndex=index;
    }else item->m_nItemNum=(short)(count-1);
    const auto after=Inspect(bag,slot);
    return PkInventoryCloneV1::ValidMapping(bag)&&(count==1?!after.present:
        after.present&&after.usable&&after.item==state.item&&after.serial==serial&&after.count==count-1);
}
}
