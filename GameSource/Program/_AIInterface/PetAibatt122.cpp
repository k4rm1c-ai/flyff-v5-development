#include "stdafx.h"
#include "PetAibatt122.h"
#include "GroundPickupRights120.h"
#include "LooterPetBehaviorV1.h"
#include "User.h"
#include "defineItem.h"
#include "defineObj.h"
#include "OriginalLooterPetCatalog129.h"
#include "MonsterCollectionSummonV1.h"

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
    m_idOwner(NULL_ID),m_idCage(NULL_ID),m_dwCageSerial(0),m_dwNextLootTick(0),m_idLootItem(NULL_ID),m_dwLootStarted(0),
    m_dwCageItemId(0),m_dwPetMoverId(0),m_collectionPlayer(0) {}
void CAIPet122::Bind(OBJID owner,OBJID cage,DWORD serial,DWORD cageItemId,DWORD petMoverId)
{ m_idOwner=owner; m_idCage=cage; m_dwCageSerial=serial; m_dwCageItemId=cageItemId; m_dwPetMoverId=petMoverId; m_collectionPlayer=0; m_idLootItem=NULL_ID; m_dwLootStarted=0; m_dwNextLootTick=0; }
void CAIPet122::BindCollection(OBJID owner,DWORD player,DWORD cageItemId,DWORD petMoverId)
{
    Bind(owner,NULL_ID,0,cageItemId,petMoverId);
    m_collectionPlayer=player;
}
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

// This function derives an absolute bonus from the actual active server
// object and committed entitlement. It never mutates base or buff stats.
unsigned GetActiveCollectionBonus129(CMover* owner)
{
    if(!IsValidObj(owner) || !owner->IsPlayer() || !owner->GetWorld() ||
       owner->IsDie() || owner->IsFly())return 0;
    CUser* user=(CUser*)owner;
    if(!user->m_expStateReady || user->m_expStaleDiscard || user->m_expLogoutPending ||
       user->m_dpidCache==DPID_UNKNOWN)return 0;
    CMover* pet=prj.GetMover(user->m_idLooterPet);
    if(!IsOwnedOriginalLooterPet129(pet,owner->GetId()) || pet->IsDie() ||
       pet->GetWorld()!=owner->GetWorld())return 0;
    CAIPet122* ai=(CAIPet122*)pet->m_pAIInterface;
    const D3DXVECTOR3 delta=owner->GetPos()-pet->GetPos();
    const float distance=D3DXVec3LengthSq(&delta);
    return MonsterCollectionV1::ActiveBonus(user->m_collectionCommitted,user->m_idPlayer,
        owner->GetId(),ai->CollectionPlayer(),ai->Owner(),ai->CageItemId(),ai->PetMoverId(),
        user->m_idLooterPet,pet->GetId(),true,true,distance<=900.0f,true);
}

static void RetireOwnedPet129(CMover* pet,CMover* owner)
{
    if(IsValidObj(owner) && owner->IsPlayer() && IsValidObj(pet))
    {
        CUser* user=(CUser*)owner;
        CMclAutoLock lock(user->m_AccessLock);
        if(user->m_idLooterPet==pet->GetId())user->m_idLooterPet=NULL_ID;
    }
    if(IsValidObj(pet))pet->Delete();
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
    { RetireOwnedPet129(pet,owner);return TRUE; }
    CUser* user=(CUser*)owner;
    if(IsCollection())
    {
        if(!GetActiveCollectionBonus129(owner) || user->m_idLooterPet!=pet->GetId())
        { RetireOwnedPet129(pet,owner);return TRUE; }
    }
    else
    {
        CItemElem* cage=user->m_Inventory.GetAtId(m_idCage);
        if(!cage || cage->m_dwItemId!=m_dwCageItemId || cage->m_nItemNum<1 ||
           cage->m_dwSerialNumber!=m_dwCageSerial || user->m_idLooterPet!=pet->GetId())
        { RetireOwnedPet129(pet,owner);return TRUE; }
    }
    if(!user->m_expStateReady || user->m_expStaleDiscard || user->m_expLogoutPending ||
       user->m_dpidCache==DPID_UNKNOWN)
    { RetireOwnedPet129(pet,owner);return TRUE; }
    if(pet->IsDie() || !pet->m_pActMover ||
       (pet->m_pActMover->GetState()&OBJSTA_DMG_FLY_ALL))return TRUE;
    // Retain the existing owner-speed follow behavior, but don't replace
    // an in-progress loot destination with the owner's position every tick.
    if(owner->m_pActMover && owner->m_pActMover->m_fSpeed>0.0f)
        pet->m_pActMover->m_fSpeed=owner->m_pActMover->m_fSpeed;
    const D3DXVECTOR3 ownerPos=owner->GetPos(),pos=pet->GetPos();
    const D3DXVECTOR3 delta=ownerPos-pos;
    const float dist2=D3DXVec3LengthSq(&delta);
    if(!LooterPetBehaviorV1::WithinLeash(dist2))
    { RetireOwnedPet129(pet,owner);return TRUE; }
    const DWORD now=GetTickCount();

    // V15's pet searches nearby drops, retains the target and moves to it.
    // Keep owner credit and all existing pickup/party/PK ownership checks.
    auto eligible=[&](CItem* item)->bool {
        if(!IsValidObj(item)||item->IsDelete()||item->GetWorld()!=owner->GetWorld()||
           !item->m_pItemBase||!item->m_pItemBase->GetProp()||item->GetPosAttr()<0||
           (item->m_idHolder!=0 && item->m_idHolder!=owner->m_idPlayer)||
           !CanOwnerTakeGroundItem(owner,item))return false;
        const D3DXVECTOR3 ownerDistance=item->GetPos()-ownerPos;
        return LooterPetBehaviorV1::WithinLeash(D3DXVec3LengthSq(&ownerDistance));
    };
    auto move=[&](const D3DXVECTOR3& dest) {
        pet->SetDestPos(dest);pet->m_nCorr=-1;
        g_UserMng.AddSetDestPos(pet,dest,1);
    };
    auto stop=[&]() {
        pet->ClearDest();pet->SendActMsg(OBJMSG_STOP);
        g_UserMng.AddMotion(pet,OBJMSG_STOP);
    };
    if(m_idLootItem!=NULL_ID)
    {
        CItem* item=prj.GetItem(m_idLootItem);
        if(eligible(item) && !LooterPetBehaviorV1::Expired(m_dwLootStarted,now))
        {
            const D3DXVECTOR3 itemPos=item->GetPos(),toItem=itemPos-pos;
            if(LooterPetBehaviorV1::Arrived(D3DXVec3LengthSq(&toItem)))
            {
                m_idLootItem=NULL_ID;m_dwNextLootTick=now;
                stop();
                int seq=0;
                ProcessGroundItemPickup121(owner,item,seq,pet);
                return TRUE;
            }
            if(pet->IsEmptyDest())move(itemPos);
            return TRUE;
        }
        // Vanished, protected, out-of-leash or unreachable target.
        m_idLootItem=NULL_ID;m_dwNextLootTick=now;stop();
    }
    if(LooterPetBehaviorV1::ScanReady(m_dwNextLootTick,now))
    {
        m_dwNextLootTick=now;
        CObj* pObj=NULL;
        OBJID nearest=NULL_ID;
        float best=LooterPetBehaviorV1::SearchRadiusSq;
        int range=(int)(LooterPetBehaviorV1::SearchRadius/MPU)+1;
        FOR_LINKMAP(pet->GetWorld(),pos,pObj,range,CObj::linkDynamic)
        {
            if(pObj && pObj->GetType()==OT_ITEM)
            {
                CItem* item=(CItem*)pObj;
                if(eligible(item))
                {
                    const D3DXVECTOR3 toItem=item->GetPos()-pos;
                    const float distance=D3DXVec3LengthSq(&toItem);
                    if(LooterPetBehaviorV1::BetterTarget(distance,best,nearest!=NULL_ID))
                    {best=distance;nearest=item->GetId();}
                }
            }
        }
        END_LINKMAP
        if(nearest!=NULL_ID)
        {
            CItem* item=prj.GetItem(nearest);
            if(eligible(item))
            {
                m_idLootItem=nearest;m_dwLootStarted=now;
                move(item->GetPos());
                return TRUE; // credit only after a later physical arrival check
            }
        }
    }
    if(dist2>1.5f*1.5f)
    {
        const D3DXVECTOR3 destDelta=ownerPos-pet->GetDestPos();
        if(pet->IsEmptyDest()||D3DXVec3LengthSq(&destDelta)>0.25f)move(ownerPos);
    }
    else if(!pet->IsEmptyDest())stop();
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
            BOOL sameCage=!oldAI->IsCollection() && oldAI->CageItemId()==cage->m_dwItemId;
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







// Entitlement activation is idempotent. It uses the existing one-pet slot
// and preserves a previous cage pet if the new model cannot be admitted.
BOOL SetCollectionPetActive129(CMover* owner,BOOL active)
{
    if(!IsValidObj(owner)||!owner->IsPlayer())return FALSE;
    CUser* user=(CUser*)owner;
    CMclAutoLock lock(user->m_AccessLock);
    CMover* old=prj.GetMover(user->m_idLooterPet);
    const BOOL owned=IsOwnedOriginalLooterPet129(old,owner->GetId());
    if(!active)
    {
        if(owned && ((CAIPet122*)old->m_pAIInterface)->IsCollection())
        {user->m_idLooterPet=NULL_ID;old->Delete();}
        return TRUE;
    }
    if(!owner->GetWorld() || owner->IsDie() || owner->IsFly() ||
       !user->m_expStateReady || user->m_expStaleDiscard || user->m_expLogoutPending ||
       user->m_dpidCache==DPID_UNKNOWN)return FALSE;
    const MonsterCollectionV1::Family* family=
        MonsterCollectionV1::CommittedPet(user->m_collectionCommitted,user->m_idPlayer);
    if(!family)return FALSE;
    if(GetActiveCollectionBonus129(owner))return TRUE;
    const DWORD now=GetTickCount();
    if(!MonsterCollectionV1::SummonReady(user->m_collectionSummonTick,now))return FALSE;
    user->m_collectionSummonTick=now?now:1;
    const OBJID prior=user->m_idLooterPet;
    CWorld* world=owner->GetWorld();
    CObj* obj=CreateObj(D3DDEVICE,OT_MOVER,family->mover);
    if(!obj || !obj->m_pModel || !obj->m_pAIInterface ||
       obj->m_pAIInterface->GetStateMap()!=&CAIPet122::stateMap)
    {SAFE_DELETE(obj);return FALSE;}
    CAIPet122* ai=(CAIPet122*)obj->m_pAIInterface;
    ai->BindCollection(owner->GetId(),user->m_idPlayer,family->cage,family->mover);
    obj->SetPos(owner->GetPos());
    if(!obj->InitMotion(MTI_STAND)){SAFE_DELETE(obj);return FALSE;}
    obj->UpdateLocalMatrix();
    ((CCtrl*)obj)->AddItToGlobalId();
    const OBJID candidate=((CMover*)obj)->GetId();
    if(!MonsterCollectionV1::ObjectIdValid(candidate))
    {SAFE_DELETE(obj);return FALSE;}
    user->m_idLooterPet=candidate;
    world->AddObj(obj,FALSE);
    if(obj->GetWorld()!=world)
    {user->m_idLooterPet=prior;SAFE_DELETE(obj);return FALSE;}
    if(owned)old->Delete();
    WriteLog("MONSTER_COLLECTION_SUMMON owner=%u stage=%u pet=%u",user->m_idPlayer,
        (unsigned)family->stage,candidate);
    return TRUE;
}
