#include "stdafx.h"
#include "PetAibatt122.h"
#include "GroundPickupRights120.h"
#include "User.h"
#include "defineItem.h"
#include "defineObj.h"
#include "OriginalLooterPetCatalog129.h"

extern CUserMng g_UserMng;

// These cage and mover IDs already exist on both sides of the v5 resource
// contract. Every other pet item remains outside this pickup implementation.
BOOL IsOriginalLooterPetCage129(DWORD cageItemId)
{
    DWORD moverId=0;
    return GetOriginalPetMover129(cageItemId,&moverId);
}
enum { PET122_IDLE=1 };
BEGIN_AISTATE_MAP(CAIPet122,CAIInterface)
    ON_STATE(PET122_IDLE,&CAIPet122::StateIdle)
END_AISTATE_MAP()

CAIPet122::CAIPet122(CObj* pObj) : CAIInterface(pObj,AII_PET),
    m_idOwner(NULL_ID),m_idCage(NULL_ID),m_dwCageSerial(0),m_dwNextLootTick(0),
    m_dwCageItemId(0),m_dwPetMoverId(0) {}
void CAIPet122::Bind(OBJID owner,OBJID cage,DWORD serial,DWORD cageItemId,DWORD petMoverId)
{ m_idOwner=owner; m_idCage=cage; m_dwCageSerial=serial; m_dwCageItemId=cageItemId; m_dwPetMoverId=petMoverId; }
void CAIPet122::InitAI() { PostAIMsg(AIMSG_SETSTATE,PET122_IDLE); }

BOOL IsOwnedOriginalLooterPet129(CMover* pet,OBJID owner)
{
    if(!IsValidObj(pet) || !pet->m_pAIInterface ||
       pet->m_pAIInterface->GetStateMap()!=&CAIPet122::stateMap)
        return FALSE;
    CAIPet122* ai=(CAIPet122*)pet->m_pAIInterface;
    DWORD mappedMover=0;
    return ai->Owner()==owner &&
           GetOriginalPetMover129(ai->CageItemId(),&mappedMover) &&
           mappedMover==ai->PetMoverId() && pet->GetIndex()==mappedMover;
}

#ifdef __POSTAIMSG1008
BOOL CAIPet122::StateIdle(const AIMSG& msg)
#else
BOOL CAIPet122::StateIdle()
#endif
{
#ifdef __POSTAIMSG1008
    if(msg.dwMessage!=AIMSG_PROCESS) return TRUE;
#else
    if(m_AIMsg.dwMessage!=AIMSG_PROCESS) return TRUE;
#endif
    CMover* pet=GetMover();
    CMover* owner=prj.GetMover(m_idOwner);
    if(!IsValidObj(pet) || pet->GetIndex()!=m_dwPetMoverId ||
       !IsValidObj(owner) || !owner->IsPlayer() ||
       owner->IsDie() || owner->IsFly() || owner->GetWorld()!=pet->GetWorld())
    { if(IsValidObj(owner) && owner->IsPlayer() && IsValidObj(pet)) { CUser* u=(CUser*)owner; if(u->m_idLooterPet==pet->GetId()) u->m_idLooterPet=NULL_ID; } if(IsValidObj(pet)) pet->Delete(); return TRUE; }
    CUser* user=(CUser*)owner;
    CItemElem* cage=user->m_Inventory.GetAtId(m_idCage);
    if(!cage || cage->m_dwItemId!=m_dwCageItemId || cage->m_nItemNum<1 || cage->m_dwSerialNumber!=m_dwCageSerial ||
       user->m_idLooterPet!=pet->GetId())
    { if(user->m_idLooterPet==pet->GetId()) user->m_idLooterPet=NULL_ID; pet->Delete(); return TRUE; }
    // Follow at the owner's current movement speed, including speed buffs.
    if (pet->m_pActMover && owner->m_pActMover)
        pet->m_pActMover->m_fSpeed = owner->m_pActMover->m_fSpeed;
    D3DXVECTOR3 delta=owner->GetPos()-pet->GetPos();
    float dist2=D3DXVec3LengthSq(&delta);
    if(dist2>30.0f*30.0f)
    { user->m_idLooterPet=NULL_ID; pet->Delete(); return TRUE; }
    if(dist2>1.5f*1.5f)
    { pet->SetDestPos(owner->GetPos()); g_UserMng.AddSetDestPos(pet,owner->GetPos(),1); return TRUE; }
    DWORD now=GetTickCount();
    if(now-m_dwNextLootTick<500) return TRUE;
    m_dwNextLootTick=now;
    CObj* pObj=NULL;
    OBJID lootId=NULL_ID;
    D3DXVECTOR3 pos=pet->GetPos();
    int range=0;
    FOR_LINKMAP(pet->GetWorld(),pos,pObj,range,CObj::linkDynamic)
    {
        if(pObj->GetType()==OT_ITEM)
        {
            CItem* item=(CItem*)pObj;
            D3DXVECTOR3 itemDelta=item->GetPos()-pos;
            if(!item->IsDelete() && item->GetWorld()==owner->GetWorld() &&
               D3DXVec3LengthSq(&itemDelta)<=4.0f*4.0f &&
               CanOwnerTakeGroundItem(owner,item))
                lootId=item->GetId();
        }
        if(lootId!=NULL_ID) break;
    }
    END_LINKMAP
    if(lootId!=NULL_ID)
    {
        CItem* item=prj.GetItem(lootId);
        if(IsValidObj(item) && item->GetWorld()==owner->GetWorld())
        {
            int seq=0;
            ProcessGroundItemPickup121(owner,item,seq);
        }
    }
    return TRUE;
}

BOOL ToggleOriginalLooterPet129(CMover* owner,CItemElem* cage)
{
    DWORD petMoverId=0;
    if(!owner || !owner->IsPlayer() || !cage || !owner->GetWorld() ||
       owner->IsDie() || owner->IsFly() ||
       !GetOriginalPetMover129(cage->m_dwItemId,&petMoverId) ||
       cage->m_nItemNum<1) return FALSE;
    CUser* user=(CUser*)owner;
    if(user->m_idLooterPet!=NULL_ID)
    {
        CMover* old=prj.GetMover(user->m_idLooterPet);
        user->m_idLooterPet=NULL_ID;
        if(IsOwnedOriginalLooterPet129(old,owner->GetId()))
        {
            CAIPet122* oldAI=(CAIPet122*)old->m_pAIInterface;
            BOOL sameCage=oldAI->CageItemId()==cage->m_dwItemId;
            old->Delete();
            if(sameCage) return TRUE;
        }
    }
    // Follow V15's CreateMover sequence: load the mover, verify its AI,
    // initialize the known stand motion, then admit it to the world.
    WriteLog("B226 pet spawn begin cage=%u mover=%u owner=%u", cage->m_dwItemId, petMoverId, owner->GetId());
    CObj* obj=CreateObj(D3DDEVICE,OT_MOVER,petMoverId);
    WriteLog("B226 pet CreateObj returned cage=%u mover=%u object=%p", cage->m_dwItemId, petMoverId, obj);
    if(!obj || !obj->m_pModel || !obj->m_pAIInterface ||
       obj->m_pAIInterface->GetStateMap()!=&CAIPet122::stateMap)
    { SAFE_DELETE(obj); return FALSE; }
    CAIPet122* ai=(CAIPet122*)obj->m_pAIInterface;
    ai->Bind(owner->GetId(),cage->m_dwObjId,cage->m_dwSerialNumber,cage->m_dwItemId,petMoverId);
    obj->SetPos(owner->GetPos());
    if(!obj->InitMotion(MTI_STAND)) { SAFE_DELETE(obj); return FALSE; }
    obj->UpdateLocalMatrix();
    WriteLog("B226 pet stand ready cage=%u mover=%u", cage->m_dwItemId, petMoverId);
    ((CCtrl*)obj)->AddItToGlobalId();
    user->m_idLooterPet=((CMover*)obj)->GetId();
    owner->GetWorld()->AddObj(obj,FALSE);
    WriteLog("B226 pet AddObj returned cage=%u mover=%u world=%p", cage->m_dwItemId, petMoverId, obj->GetWorld());
    if(obj->GetWorld()!=owner->GetWorld())
    { user->m_idLooterPet=NULL_ID; SAFE_DELETE(obj); return FALSE; }
    return TRUE;
}






