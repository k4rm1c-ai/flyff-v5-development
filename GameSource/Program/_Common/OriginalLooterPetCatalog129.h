#ifndef ORIGINAL_LOOTER_PET_CATALOG129_H
#define ORIGINAL_LOOTER_PET_CATALOG129_H

#include "defineItem.h"
#include "defineObj.h"

static inline BOOL GetOriginalPetMover129(DWORD cageItemId,DWORD* moverId)
{
    if(!moverId) return FALSE;
    switch(cageItemId)
    {
    case II_PET_LAWOLF1: *moverId=MI_PET_LAWOLF; return TRUE;
    case II_PET_AIBATT1: *moverId=MI_PET_AIBATT; return TRUE;
    case II_PET_LEYENA1: *moverId=MI_PET_LEYENA; return TRUE;
    case II_PET_LUIA1: *moverId=MI_PET_LUIA; return TRUE;
    case II_PET_LOOT_ANTIQUERY: *moverId=MI_PET_LOOT_ANTIQUERY; return TRUE;
    case II_PET_LOOT_BOO: *moverId=MI_PET_LOOT_BOO; return TRUE;
    case II_PET_LOOT_DEMIAN: *moverId=MI_PET_LOOT_DEMIAN; return TRUE;
    case II_PET_LOOT_DRILLER: *moverId=MI_PET_LOOT_DRILLER; return TRUE;
    case II_PET_LOOT_BURUDENG: *moverId=MI_PET_LOOT_BURUDENG; return TRUE;
    case II_PET_LOOT_CARDPUPPET: *moverId=MI_PET_LOOT_CARDPUPPET; return TRUE;
    case II_PET_LOOT_DORIDOMA: *moverId=MI_PET_LOOT_DORIDOMA; return TRUE;
    case II_PET_LOOT_DUMP: *moverId=MI_PET_LOOT_DUMP; return TRUE;
    case II_PET_LOOT_FLYBAT: *moverId=MI_PET_LOOT_FLYBAT; return TRUE;
    case II_PET_LOOT_GIGGLEBOX: *moverId=MI_PET_LOOT_GIGGLEBOX; return TRUE;
    case II_PET_LOOT_GLAPHAN: *moverId=MI_PET_LOOT_GLAPHAN; return TRUE;
    case II_PET_LOOT_GONGURY: *moverId=MI_PET_LOOT_GONGURY; return TRUE;
    case II_PET_LOOT_GREEMONG: *moverId=MI_PET_LOOT_GREEMONG; return TRUE;
    case II_PET_LOOT_GRRR: *moverId=MI_PET_LOOT_GRRR; return TRUE;
    case II_PET_LOOT_HOBO: *moverId=MI_PET_LOOT_HOBO; return TRUE;
    case II_PET_LOOT_HOPPRE: *moverId=MI_PET_LOOT_HOPPRE; return TRUE;
    case II_PET_LOOT_IREN: *moverId=MI_PET_LOOT_IREN; return TRUE;
    case II_PET_LOOT_JACKTHEHAMMER: *moverId=MI_PET_LOOT_JACKTHEHAMMER; return TRUE;
    case II_PET_LOOT_KERN: *moverId=MI_PET_LOOT_KERN; return TRUE;
    case II_PET_LOOT_MIA: *moverId=MI_PET_LOOT_MIA; return TRUE;
    case II_PET_LOOT_MOTHBEE: *moverId=MI_PET_LOOT_MOTHBEE; return TRUE;
    case II_PET_LOOT_MRPUMPKIN: *moverId=MI_PET_LOOT_MRPUMPKIN; return TRUE;
    case II_PET_LOOT_MUFFRIN: *moverId=MI_PET_LOOT_MUFFRIN; return TRUE;
    case II_PET_LOOT_MUSHPANG: *moverId=MI_PET_LOOT_MUSHPANG; return TRUE;
    case II_PET_LOOT_MUSHPOIE: *moverId=MI_PET_LOOT_MUSHPOIE; return TRUE;
    case II_PET_LOOT_NAUTREPY: *moverId=MI_PET_LOOT_NAUTREPY; return TRUE;
    case II_PET_LOOT_NUTTYWHEEL: *moverId=MI_PET_LOOT_NUTTYWHEEL; return TRUE;
    case II_PET_LOOT_PEAKYTURTLE: *moverId=MI_PET_LOOT_PEAKYTURTLE; return TRUE;
    case II_PET_LOOT_PRANKSTER: *moverId=MI_PET_LOOT_PRANKSTER; return TRUE;
    case II_PET_LOOT_PUKEPUKE: *moverId=MI_PET_LOOT_PUKEPUKE; return TRUE;
    case II_PET_LOOT_RISEM: *moverId=MI_PET_LOOT_RISEM; return TRUE;
    case II_PET_LOOT_ROCKMUSCLE: *moverId=MI_PET_LOOT_ROCKMUSCLE; return TRUE;
    case II_PET_LOOT_SHUHAMMA: *moverId=MI_PET_LOOT_SHUHAMMA; return TRUE;
    case II_PET_LOOT_STEAMWALKER: *moverId=MI_PET_LOOT_STEAMWALKER; return TRUE;
    case II_PET_LOOT_STEELKNIGHT: *moverId=MI_PET_LOOT_STEELKNIGHT; return TRUE;
    case II_PET_LOOT_SYLIACA: *moverId=MI_PET_LOOT_SYLIACA; return TRUE;
    case II_PET_LOOT_TOTEMIA: *moverId=MI_PET_LOOT_TOTEMIA; return TRUE;
    case II_PET_LOOT_TRANGFOMA: *moverId=MI_PET_LOOT_TRANGFOMA; return TRUE;
    case II_PET_LOOT_VOLT: *moverId=MI_PET_LOOT_VOLT; return TRUE;
    case II_PET_LOOT_WATANGKA: *moverId=MI_PET_LOOT_WATANGKA; return TRUE;
    case II_PET_LOOT_WHEELEM: *moverId=MI_PET_LOOT_WHEELEM; return TRUE;
    case II_PET_LOOT_ZOMBIGER: *moverId=MI_PET_LOOT_ZOMBIGER; return TRUE;
    case II_PET_LOOT_BANG: *moverId=MI_PET_LOOT_BANG; return TRUE;
    case II_PET_LOOT_BUCROW: *moverId=MI_PET_LOOT_BUCROW; return TRUE;
    case II_PET_LOOT_FEFERN: *moverId=MI_PET_LOOT_FEFERN; return TRUE;
    case II_PET_LOOT_NYANGNYANG: *moverId=MI_PET_LOOT_NYANGNYANG; return TRUE;
    case II_PET_LOOT_WAGSAAC: *moverId=MI_PET_LOOT_WAGSAAC; return TRUE;
    case II_PET_LOOT_POPCRANK: *moverId=MI_PET_LOOT_POPCRANK; return TRUE;
    case II_PET_LOOT_BASQUE: *moverId=MI_PET_LOOT_BASQUE; return TRUE;
    case II_PET_LOOT_CRANEMACHINERY: *moverId=MI_PET_LOOT_CRANEMACHINERY; return TRUE;
    case II_PET_LOOT_DUMBBULL: *moverId=MI_PET_LOOT_DUMBBULL; return TRUE;
    case II_PET_LOOT_ELDERGUARD: *moverId=MI_PET_LOOT_ELDERGUARD; return TRUE;
    case II_PET_LOOT_GARBAGEPIDER: *moverId=MI_PET_LOOT_GARBAGEPIDER; return TRUE;
    case II_PET_LOOT_KEAKOON: *moverId=MI_PET_LOOT_KEAKOON; return TRUE;
    case II_PET_LOOT_REDMANTIS: *moverId=MI_PET_LOOT_REDMANTIS; return TRUE;
    case II_PET_LOOT_FLBYRIGEN: *moverId=MI_PET_LOOT_FLBYRIGEN; return TRUE;
    case II_PET_LOOT_SCOPICON: *moverId=MI_PET_LOOT_SCOPICON; return TRUE;
    case II_PET_LOOT_TOMBSTONEBEARER: *moverId=MI_PET_LOOT_TOMBSTONEBEARER; return TRUE;
    case II_PET_LOOT_ROCKEPELLER: *moverId=MI_PET_LOOT_ROCKEPELLER; return TRUE;
    case II_PET_LOOT_NUCTUVEHICLE: *moverId=MI_PET_LOOT_NUCTUVEHICLE; return TRUE;
    case II_PET_LOOT_CARRIERBOMB: *moverId=MI_PET_LOOT_CARRIERBOMB; return TRUE;
    case II_PET_LOOT_DU_DKKEAKOON: *moverId=MI_PET_LOOT_DU_DKKEAKOON; return TRUE;
    case II_PET_LOOT_DU_DKROACHFL: *moverId=MI_PET_LOOT_DU_DKROACHFL; return TRUE;
    case II_PET_LOOT_DU_DKTRILLIPY: *moverId=MI_PET_LOOT_DU_DKTRILLIPY; return TRUE;
    case II_PET_LOOT_DU_DKKIMERADON: *moverId=MI_PET_LOOT_DU_DKKIMERADON; return TRUE;

    default: return FALSE;
    }
}

#endif // ORIGINAL_LOOTER_PET_CATALOG129_H
