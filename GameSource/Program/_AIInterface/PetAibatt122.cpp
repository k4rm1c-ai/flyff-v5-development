#include "stdafx.h"
#include "PetAibatt122.h"
#include "GroundPickupRights120.h"
#include "User.h"
#include "defineItem.h"
#include "defineObj.h"

extern CUserMng g_UserMng;

// These cage and mover IDs already exist on both sides of the v5 resource
// contract. Every other pet item remains outside this pickup implementation.
static BOOL GetOriginalPetMover129(DWORD cageItemId,DWORD* moverId)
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






