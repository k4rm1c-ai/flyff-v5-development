#pragma once
#include <stdint.h>
#include <string.h>
namespace FashionV5SlotMigration {
enum { Bag=88,Parts=31,Capacity=119 };
static const uint32_t Missing=0xffffffffu;
struct Rule {uint32_t item;unsigned oldPart,newPart;};
static const Rule Rules[]={
 {4401,6,26}, // II_ARM_S_CLO_HAT_STATHAT
 {4404,6,26}, // II_ARM_S_CLO_HAT_MUSHROOM
 {4405,5,29}, // II_ARM_S_CLO_SHO_WARMSLEEPER
 {4406,4,28}, // II_ARM_M_CLO_SANTA01GLOVES
 {4407,6,26}, // II_ARM_M_CLO_SANTA01HAT
 {4408,5,29}, // II_ARM_M_CLO_SANTA01SHOES
 {4409,2,27}, // II_ARM_M_CLO_SANTA01SUIT
 {4410,4,28}, // II_ARM_F_CLO_SANTA01GLOVES
 {4411,6,26}, // II_ARM_F_CLO_SANTA01HAT
 {4412,5,29}, // II_ARM_F_CLO_SANTA01SHOES
 {4413,2,27}, // II_ARM_F_CLO_SANTA01SUIT
 {4414,4,28}, // II_ARM_M_CLO_RUDOLF01GLOVES
 {4415,6,26}, // II_ARM_M_CLO_RUDOLF01HAT
 {4416,5,29}, // II_ARM_M_CLO_RUDOLF01SHOES
 {4417,2,27}, // II_ARM_M_CLO_RUDOLF01SUIT
 {4418,4,28}, // II_ARM_F_CLO_RUDOLF01GLOVES
 {4419,6,26}, // II_ARM_F_CLO_RUDOLF01HAT
 {4420,5,29}, // II_ARM_F_CLO_RUDOLF01SHOES
 {4421,2,27}, // II_ARM_F_CLO_RUDOLF01SUIT
 {6321,2,27}, // II_ARM_M_CLO_ISHO01SUIT
 {6322,5,29}, // II_ARM_M_CLO_ISHO01SHOES
 {6324,2,27}, // II_ARM_F_CLO_CHINA01SUIT
 {6325,4,28}, // II_ARM_F_CLO_CHINA01GLOVES
 {6326,5,29}, // II_ARM_F_CLO_CHINA01SHOES
 {6345,2,27}, // II_ARM_M_CLO_YUKATA01SUIT
 {6346,5,29}, // II_ARM_M_CLO_YUKATA01SHOES
 {6347,2,27}, // II_ARM_F_CLO_YUKATA01SUIT
 {6348,5,29}, // II_ARM_F_CLO_YUKATA01SHOES
 {10299,6,26}, // II_ARM_M_CLO_SAILOR01HAT
 {10300,2,27}, // II_ARM_M_CLO_SAILOR01SUIT
 {10301,5,29}, // II_ARM_M_CLO_SAILOR01SHOES
 {10302,6,26}, // II_ARM_M_CLO_SAILOR02HAT
 {10303,2,27}, // II_ARM_M_CLO_SAILOR02SUIT
 {10304,5,29}, // II_ARM_M_CLO_SAILOR02SHOES
 {10305,6,26}, // II_ARM_M_CLO_SAILOR03HAT
 {10306,2,27}, // II_ARM_M_CLO_SAILOR03SUIT
 {10307,5,29}, // II_ARM_M_CLO_SAILOR03SHOES
 {10308,6,26}, // II_ARM_M_CLO_SAILOR04HAT
 {10309,2,27}, // II_ARM_M_CLO_SAILOR04SUIT
 {10310,5,29}, // II_ARM_M_CLO_SAILOR04SHOES
 {10311,2,27}, // II_ARM_F_CLO_SAILOR01SUIT
 {10312,5,29}, // II_ARM_F_CLO_SAILOR01SHOES
 {10313,2,27}, // II_ARM_F_CLO_SAILOR02SUIT
 {10314,5,29}, // II_ARM_F_CLO_SAILOR02SHOES
 {10315,2,27}, // II_ARM_F_CLO_SAILOR03SUIT
 {10316,5,29}, // II_ARM_F_CLO_SAILOR03SHOES
 {10317,2,27}, // II_ARM_F_CLO_SAILOR04SUIT
 {10318,5,29}, // II_ARM_F_CLO_SAILOR04SHOES
 {10319,6,26}, // II_ARM_M_CLO_KAKURAN01HAT
 {10320,2,27}, // II_ARM_M_CLO_KAKURAN01SUIT
 {10321,4,28}, // II_ARM_M_CLO_KAKURAN01GLOVES
 {10322,5,29}, // II_ARM_M_CLO_KAKURAN01SHOES
 {10323,6,26}, // II_ARM_F_CLO_NURSE01HAT
 {10324,2,27}, // II_ARM_F_CLO_NURSE01SUIT
 {10325,4,28}, // II_ARM_F_CLO_NURSE01GLOVES
 {10326,5,29}, // II_ARM_F_CLO_NURSE01SHOES
 {10327,6,26}, // II_ARM_F_CLO_NURSE02HAT
 {10328,2,27}, // II_ARM_F_CLO_NURSE02SUIT
 {10329,4,28}, // II_ARM_F_CLO_NURSE02GLOVES
 {10330,5,29}, // II_ARM_F_CLO_NURSE02SHOES
 {10331,6,26}, // II_ARM_M_CLO_CAT01HAT
 {10332,2,27}, // II_ARM_M_CLO_CAT01SUIT
 {10333,4,28}, // II_ARM_M_CLO_CAT01GLOVES
 {10334,5,29}, // II_ARM_M_CLO_CAT01SHOES
 {10335,6,26}, // II_ARM_F_CLO_CAT01HAT
 {10336,2,27}, // II_ARM_F_CLO_CAT01SUIT
 {10337,4,28}, // II_ARM_F_CLO_CAT01GLOVES
 {10338,5,29}, // II_ARM_F_CLO_CAT01SHOES
 {10339,6,26}, // II_ARM_F_CLO_BUNNY01HAT
 {10340,2,27}, // II_ARM_F_CLO_BUNNY01SUIT
 {10341,4,28}, // II_ARM_F_CLO_BUNNY01GLOVES
 {10342,5,29}, // II_ARM_F_CLO_BUNNY01SHOES
 {10343,2,27}, // II_ARM_M_CLO_KOREAN01SUIT
 {10344,5,29}, // II_ARM_M_CLO_KOREAN01SHOES
 {10345,6,26}, // II_ARM_F_CLO_KOREAN01HAT
 {10346,2,27}, // II_ARM_F_CLO_KOREAN01SUIT
 {10347,5,29}, // II_ARM_F_CLO_KOREAN01SHOES
};
enum Result {Unchanged,Converted,NoBagSpace,Invalid};
inline const Rule* Find(uint32_t item){
    unsigned lo=0,hi=sizeof(Rules)/sizeof(Rules[0]);
    while(lo<hi){unsigned m=(lo+hi)/2;if(Rules[m].item<item)lo=m+1;else hi=m;}
    return lo<sizeof(Rules)/sizeof(Rules[0])&&Rules[lo].item==item?&Rules[lo]:0;
}
// This changes only positional metadata, never item payloads. The same
// native inventory representation is used by list previews and real joins.
// PartLookup must return the CURRENT pinned resource's primary part.
template<class Container,class Index,class PartLookup>
Result Apply(Container& bag,Index (&equipment)[Parts],PartLookup lookup){
    if(bag.m_dwIndexNum!=Bag||bag.m_dwItemMax!=Capacity||!bag.m_apIndex||!bag.m_apItem)return Invalid;
    bool needs=false;
    for(unsigned part=0;part<Parts;++part){
        const uint32_t id=bag.m_apIndex[Bag+part];
        if(id==Missing)continue;
        if(id>=Capacity)return Invalid;
        auto& item=bag.m_apItem[id];
        if(item.IsEmpty())continue;
        const Rule* rule=Find(item.m_dwItemId);
        if(rule&&rule->oldPart==part){
            const uint32_t actual=lookup(item.m_dwItemId);
            if(actual==rule->newPart)needs=true;
            else if(actual!=rule->oldPart)return Invalid;
        }
    }
    if(!needs)return Unchanged;
    uint32_t forward[Capacity],reverse[Capacity],equip[Parts];
    bool seen[Capacity]={};
    for(unsigned i=0;i<Capacity;++i){
        forward[i]=bag.m_apIndex[i];reverse[i]=bag.m_apItem[i].m_dwObjIndex;
    }
    for(unsigned i=0;i<Parts;++i)equip[i]=equipment[i];
    // Refuse ambiguous or corrupt input. Never guess which item to retain.
    for(unsigned pos=0;pos<Capacity;++pos){
        const uint32_t id=forward[pos];
        if(id==Missing){if(pos<Bag)return Invalid;continue;}
        if(id>=Capacity||seen[id]||reverse[id]!=pos)return Invalid;
        if(pos>=Bag&&bag.m_apItem[id].IsEmpty())return Invalid;
        if(!bag.m_apItem[id].IsEmpty()&&bag.m_apItem[id].m_dwObjId!=id)return Invalid;
        seen[id]=true;
    }
    for(unsigned i=0;i<Capacity;++i)
        if((reverse[i]==Missing)!=(!seen[i])||(!seen[i]&&!bag.m_apItem[i].IsEmpty()))return Invalid;
    for(unsigned p=0;p<Parts;++p)if(equip[p]!=forward[Bag+p])return Invalid;
    // Match native UnEquip semantics if a V15/V21 fashion piece already
    // occupies the correct destination. Preserve that equipped item.
    for(unsigned part=0;part<Parts;++part){
        const unsigned from=Bag+part;
        const uint32_t id=forward[from];if(id==Missing)continue;
        const Rule* rule=Find(bag.m_apItem[id].m_dwItemId);
        if(!rule||rule->oldPart!=part||lookup(rule->item)!=rule->newPart)continue;
        const unsigned to=Bag+rule->newPart;
        if(forward[to]==Missing){
            forward[to]=id;reverse[id]=to;equip[rule->newPart]=id;
        }else{
            unsigned pos=0;
            for(;pos<Bag;++pos){
                const uint32_t empty=forward[pos];
                if(empty<Capacity&&bag.m_apItem[empty].IsEmpty())break;
            }
            if(pos==Bag)return NoBagSpace; // whole plan discarded, no writes
            reverse[forward[pos]]=Missing;
            forward[pos]=id;reverse[id]=pos;
        }
        forward[from]=Missing;equip[part]=Missing;
    }
    // Commit only the fully planned layout. Item identifiers, options,
    // serials, counts, durability and socket payloads are unchanged.
    for(unsigned i=0;i<Capacity;++i){
        bag.m_apIndex[i]=forward[i];bag.m_apItem[i].m_dwObjIndex=reverse[i];
    }
    for(unsigned p=0;p<Parts;++p)equipment[p]=equip[p];
    return Converted;
}
}
