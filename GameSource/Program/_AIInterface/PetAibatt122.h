#ifndef __PET_AIBATT_122_H__
#define __PET_AIBATT_122_H__
#include "AIInterface.h"
class CItemElem;
class CAIPet122 : public CAIInterface {
    OBJID m_idOwner;
    OBJID m_idCage;
    DWORD m_dwCageSerial;
    DWORD m_dwNextLootTick;
    DWORD m_dwCageItemId;
    DWORD m_dwPetMoverId;
public:
    CAIPet122(CObj* pObj);
    void Bind(OBJID owner,OBJID cage,DWORD serial,DWORD cageItemId,DWORD petMoverId);
    OBJID Owner() const { return m_idOwner; }
    DWORD CageItemId() const { return m_dwCageItemId; }
    DWORD PetMoverId() const { return m_dwPetMoverId; }
    virtual void InitAI();
#ifdef __POSTAIMSG1008
    BOOL StateIdle(const AIMSG& msg);
#else
    BOOL StateIdle();
#endif
    DECLARE_AISTATE()
};
BOOL ToggleOriginalLooterPet129(CMover* pOwner,CItemElem* pCage);
BOOL IsOriginalLooterPetCage129(DWORD cageItemId);
BOOL IsOwnedOriginalLooterPet129(CMover* pet,OBJID owner);
#endif


