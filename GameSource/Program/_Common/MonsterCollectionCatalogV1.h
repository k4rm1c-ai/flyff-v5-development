#pragma once
#include "MonsterCollectionRosterV1.h"
namespace MonsterCollectionV1 {
struct CatalogEvidence {
    unsigned naturalMask,dungeonMask,placedMask;
    unsigned naturalEntries,dungeonEntries,placedEntries;
};
inline unsigned RankBit(unsigned rank){return rank<=4?1u<<rank:0u;}
inline CatalogEvidence Evidence(unsigned stage) {
    CatalogEvidence out={};
    if(!GetFamily(stage))return out;
    for(const auto& v:Variants) {
        if(v.stage!=stage)continue;
        const unsigned bit=RankBit(v.rank);
        if(v.spawn==NaturalRegion){out.naturalMask|=bit;++out.naturalEntries;}
        else if(v.spawn==DungeonControl){out.dungeonMask|=bit;++out.dungeonEntries;}
        else if(v.spawn==PlacedMap){out.placedMask|=bit;++out.placedEntries;}
    }
    return out;
}
inline const char* RankLabel(unsigned rank) {
    static const char* const labels[]={"Catcher","Small","Normal","Captain","Giant"};
    return rank<=4?labels[rank]:"Unknown";
}
// Catalog evidence is informational only. It cannot grant hunt credit,
// alter Aibatt's approved routes or authorize any later-stage summon.
}
