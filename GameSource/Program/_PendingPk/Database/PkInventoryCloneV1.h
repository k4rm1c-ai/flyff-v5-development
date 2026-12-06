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
    }
    return ValidMapping(destination);
}
}
