#ifndef FV5_PIERCING_UI_SELECTION_V1_H
#define FV5_PIERCING_UI_SELECTION_V1_H
namespace PiercingUiSelectionV1 {
enum Slot { INVALID=-1, ITEM=0, MATERIAL=1, PROTECTION=2 };
inline int Classify(bool piercingDice,bool socketCard,bool protection,int capacity,bool cardOnly=false)
{
    if(cardOnly)
    {
        if(piercingDice || protection)return INVALID;
        if(socketCard)return MATERIAL;
        return capacity>0 ? ITEM : INVALID;
    }
    if(protection) return PROTECTION;
    if(piercingDice || socketCard) return MATERIAL;
    return capacity>0 ? ITEM : INVALID;
}
inline int ReserveCount(int slot,int inventoryCount)
{
    if(inventoryCount<=0 || slot<ITEM || slot>PROTECTION) return 0;
    return slot==ITEM ? 1 : inventoryCount;
}
}
#endif
