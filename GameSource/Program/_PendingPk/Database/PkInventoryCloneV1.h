#pragma once
// PK-only clone of the already-validated native inventory. The donor V15
// Copy preserves physical ID and reverse index for EMPTY entries too.
// Do not change general CItemContainer::Copy or PK gameplay eligibility.
namespace PkInventoryCloneV1 {
template<class Container>
bool ValidShape(const Container& c) {
    return c.m_apItem && c.m_apIndex &&
           c.m_dwItemMax>0 && c.m_dwItemMax<=128 &&
           c.m_dwIndexNum<=c.m_dwItemMax;
}
template<class Container>
bool ValidMapping(const Container& c) {
    if(!ValidShape(c))return false;
    bool mapped[255]={};
    for(unsigned long index=0;index<c.m_dwItemMax;++index) {
        const auto slot=c.m_apIndex[index];
        if(slot==NULL_ID)continue;
        if(slot>=c.m_dwItemMax || mapped[slot] ||
           c.m_apItem[slot].m_dwObjIndex!=index)return false;
        mapped[slot]=true;
    }
    for(unsigned long slot=0;slot<c.m_dwItemMax;++slot) {
        auto& item=c.m_apItem[slot];
        if(item.m_dwObjIndex!=NULL_ID && item.m_dwObjIndex>=c.m_dwItemMax)return false;
        if(!item.IsEmpty() && (!mapped[slot] || item.m_dwObjId!=slot))return false;
    }
    return true;
}
template<class Container>
bool CopyExact(Container& source,Container& destination) {
    if(!ValidMapping(source) || !ValidShape(destination) ||
       destination.m_dwItemMax!=source.m_dwItemMax ||
       destination.m_dwIndexNum!=source.m_dwIndexNum ||
       destination.m_dwItemType!=source.m_dwItemType)return false;
    destination.Copy(source);
    for(unsigned long slot=0;slot<source.m_dwItemMax;++slot) {
        destination.m_apItem[slot].m_dwObjId=source.m_apItem[slot].m_dwObjId;
        destination.m_apItem[slot].m_dwObjIndex=source.m_apItem[slot].m_dwObjIndex;
        // Legacy assignment intentionally omits the transient trade field.
        // The PK wire comparison must retain every serialized field.
        destination.m_apItem[slot].m_nTrade=source.m_apItem[slot].IsEmpty()?0:source.m_apItem[slot].m_nTrade;
    }
    return ValidMapping(destination);
}
// One exact physical removal rule for World projection and DB verification.
// A projected bag is detached; callers must never pass the live bag here.
template<class Container>
bool RemoveExact(Container& projected,unsigned long slot,unsigned long itemId,
                 unsigned long serial,unsigned parts,unsigned right,unsigned left)
{
    if(!ValidMapping(projected)||slot>=projected.m_dwItemMax)return false;
    auto* item=projected.GetAtId(slot);
    if(!item||item->m_dwItemId!=itemId||item->m_dwSerialNumber!=serial||
       item->m_dwObjId!=slot||item->m_dwObjIndex>=projected.m_dwItemMax||
       projected.m_apIndex[item->m_dwObjIndex]!=slot)return false;
    // The DatabaseServer network container exposes RemoveAt(index),
    // whereas the World container exposes RemoveAtId(slot). Their
    // dual-weapon compile flags also differ. Perform the same validated
    // physical mapping transformation in both profiles, without merging.
    const unsigned long index=item->m_dwObjIndex;
    const unsigned long bagSize=projected.m_dwIndexNum;
    if(parts>projected.m_dwItemMax-bagSize||right>=parts||left>=parts||right==left)return false;
    const unsigned long rightIndex=bagSize+right,leftIndex=bagSize+left;
    const auto leftSlot=projected.m_apIndex[leftIndex];
    const bool shift=index==rightIndex&&leftSlot!=NULL_ID&&
        !projected.m_apItem[leftSlot].IsEmpty();
    item->Empty();
    if(index>=bagSize)
    {
        projected.m_apIndex[index]=NULL_ID;
        item->m_dwObjIndex=NULL_ID;
    }
    else item->m_dwObjIndex=index;
    if(shift)
    {
        projected.m_apIndex[rightIndex]=leftSlot;
        projected.m_apIndex[leftIndex]=NULL_ID;
        projected.m_apItem[leftSlot].m_dwObjIndex=rightIndex;
    }
    if(projected.GetAtId(slot)!=NULL)return false;
    return ValidMapping(projected);
}
}
