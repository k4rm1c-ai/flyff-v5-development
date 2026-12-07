#ifndef __PET_AIBATT_122_H__
#define __PET_AIBATT_122_H__
#include "AIInterface.h"
#include "LooterPetBehaviorV1.h"
class CItemElem;
class CAIPet122 : public CAIInterface {
    OBJID m_idOwner;
    OBJID m_idCage;
    DWORD m_dwCageSerial;
    DWORD m_dwNextLootTick;
    OBJID m_idLootItem;
    DWORD m_dwLootStarted;
    unsigned m_scanMisses=0;
    LooterPetBehaviorV1::RetryBlock m_blockedDrops;
    LooterPetBehaviorV1::StallWatch m_stall;
    DWORD m_dwCageItemId;
    DWORD m_dwPetMoverId;
    DWORD m_collectionPlayer; // zero for an ordinary inventory cage
public:
    CAIPet122(CObj* pObj);
    void Bind(OBJID owner,OBJID cage,DWORD serial,DWORD cageItemId,DWORD petMoverId);
    void BindCollection(OBJID owner,DWORD player,DWORD cageItemId,DWORD petMoverId);
    DWORD CollectionPlayer() const { return m_collectionPlayer; }
    bool IsCollection() const { return m_collectionPlayer!=0; }
    OBJID Owner() const { return m_idOwner; }
    DWORD CageItemId() const { return m_dwCageItemId; }
    DWORD CageSerial() const { return m_dwCageSerial; }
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
BOOL SetCollectionPetActive129(CMover* owner,BOOL active);
unsigned GetActiveCollectionBonus129(CMover* owner);
void TickLooterPetResume129(CMover* owner,DWORD now);
BOOL DismissOwnedLooterPet129(CMover* owner);
#endif


