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
{ m_idOwner=owner; m_idCage=cage; m_dwCageSerial=serial; m_dwCageItemId=cageItemId; m_dwPetMoverId=petMoverId; m_collectionPlayer=0; m_idLootItem=NULL_ID; m_dwLootStarted=0; m_dwNextLootTick=0; m_scanMisses=0; m_blockedDrops.Clear(); m_stall.Clear(); }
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
    // Movement speed is derived below from the current owner and pursuit state.
    const D3DXVECTOR3 ownerPos=owner->GetPos(),pos=pet->GetPos();
    const D3DXVECTOR3 delta=ownerPos-pos;
    const float dist2=D3DXVec3LengthSq(&delta);
    if(!LooterPetBehaviorV1::WithinLeash(dist2))
    { RetireOwnedPet129(pet,owner);return TRUE; }
    const DWORD now=GetTickCount();
    // Arrival stops the pet before the soft claim is queued. Keep it at
    // that spot while the owner baseline commits; never report loot credit
    // or blacklist the ground item merely because a save is outstanding.
    if(user->m_pkPickupIntent.Active()&&!user->m_pkPickupIntent.Expired(now)&&
       user->m_pkPickupIntent.pet==pet->GetId())return TRUE;
    if(owner->m_pActMover && owner->m_pActMover->m_fSpeed>0.0f)
        pet->m_pActMover->m_fSpeed=LooterPetBehaviorV1::FollowSpeed(
            owner->m_pActMover->m_fSpeed,dist2,m_idLootItem!=NULL_ID);

    // V15's pet searches nearby drops, retains the target and moves to it.
    // Keep owner credit and all existing pickup/party/PK ownership checks.
    auto eligible=[&](CItem* item)->bool {
        if(!IsValidObj(item)||item->IsDelete()||item->GetWorld()!=owner->GetWorld()||
           !item->m_pItemBase||!item->m_pItemBase->GetProp()||item->GetPosAttr()<0||
           (item->m_idHolder!=0 && item->m_idHolder!=owner->m_idPlayer)||
           !CanOwnerTakeGroundItem(owner,item))return false;
        const ItemProp* prop=item->GetProp();
        if(!LooterPetSettingsV1::Allowed(user->m_looterSettings,
            LooterPetSettingsV1::Classify(prop->dwItemKind1,prop->dwItemKind2,prop->dwItemKind3))||
           m_blockedDrops.Contains(item->GetId(),now))return false;
        const D3DXVECTOR3 ownerDistance=item->GetPos()-ownerPos;
        return LooterPetBehaviorV1::WithinLeash(D3DXVec3LengthSq(&ownerDistance));
    };
    auto move=[&](const D3DXVECTOR3& dest) {
        pet->SetDestPos(dest);pet->m_nCorr=-1;
        g_UserMng.AddSetDestPos(pet,dest,1);
    };
    auto stop=[&]() {
        m_stall.Clear();pet->ClearDest();pet->SendActMsg(OBJMSG_STOP);
        g_UserMng.AddMotion(pet,OBJMSG_STOP);
    };
    // Local recovery uses the real server height map. No object-mesh
    // pathfinder is available here; normal movement still owns collision.
    auto recoverStall=[&](const D3DXVECTOR3& goal)->bool {
        if(m_stall.detouring)
        {
            if(m_stall.Continue(now,pet->IsEmptyDest()))return true;
            m_stall.Finish(pos.x,pos.z,now);move(goal);return true;
        }
        if(!m_stall.Stalled(pos.x,pos.z,now))return false;
        CWorld* world=pet->GetWorld();
        if(!world)return false;
        for(unsigned side=0;side<2;++side)
        {
            D3DXVECTOR3 waypoint=pos;
            if(!LooterPetBehaviorV1::DetourPoint(pos.x,pos.z,goal.x,goal.z,m_stall.turn+side,waypoint.x,waypoint.z))continue;
            if(!world->VecInWorld(waypoint))continue;
            bool walkable=true;float previous=world->GetLandHeight(pos);
            for(unsigned step=1;step<=4;++step)
            {
                const float t=step*0.25f;
                D3DXVECTOR3 sample(pos.x+(waypoint.x-pos.x)*t,pos.y,pos.z+(waypoint.z-pos.z)*t);
                if(!world->VecInWorld(sample)){walkable=false;break;}
                const int attr=world->GetHeightAttribute((int)sample.x,(int)sample.z);
                sample.y=world->GetLandHeight(sample);
                const D3DXVECTOR3 leash=sample-ownerPos;
                if((attr!=HATTR_NONE&&attr!=HATTR_NOFLY)||!(fabsf(sample.y-previous)<=1.5f)||
                   !LooterPetBehaviorV1::WithinLeash(D3DXVec3LengthSq(&leash)))
                {walkable=false;break;}
                previous=sample.y;
            }
            if(!walkable)continue;
            waypoint.y=previous;
            m_stall.turn+=side;m_stall.Start(pos.x,pos.z,now);move(waypoint);return true;
        }
        m_stall.Finish(pos.x,pos.z,now);++m_stall.turn;
        return false;
    };
    if(m_idLootItem!=NULL_ID)
    {
        CItem* item=prj.GetItem(m_idLootItem);
        if(eligible(item) && !LooterPetBehaviorV1::Expired(m_dwLootStarted,now))
        {
            const D3DXVECTOR3 itemPos=item->GetPos(),toItem=itemPos-pos;
            if(LooterPetBehaviorV1::Arrived(D3DXVec3LengthSq(&toItem)))
            {
                const OBJID finished=m_idLootItem;
                m_idLootItem=NULL_ID;
                stop();
                int seq=0;bool credited=false;
                ProcessGroundItemPickup121(owner,item,seq,pet,&credited);
                const auto& intent=user->m_pkPickupIntent;
                const bool queued=intent.Active()&&intent.object==finished&&
                    intent.pet==pet->GetId()&&!intent.Expired(now);
                if(!credited&&!queued)m_blockedDrops.Add(finished,now);
                m_scanMisses=0;
                m_dwNextLootTick=now-LooterPetBehaviorV1::ScanInterval;
                return TRUE;
            }
            if(recoverStall(itemPos))return TRUE;
            if(pet->IsEmptyDest())move(itemPos);
            return TRUE;
        }
        // Vanished, protected, out-of-leash or unreachable target.
        m_blockedDrops.Add(m_idLootItem,now);
        m_idLootItem=NULL_ID;m_scanMisses=0;
        m_dwNextLootTick=now-LooterPetBehaviorV1::ScanInterval;stop();
    }
    if(!user->m_looterSettings.followOnly&&uint32_t(now-m_dwNextLootTick)>=LooterPetBehaviorV1::ScanDelay(m_scanMisses))
    {
        m_dwNextLootTick=now;
        CObj* pObj=NULL;
        OBJID nearest=NULL_ID;
        float best=LooterPetBehaviorV1::SearchRadiusSq;unsigned bestRank=0;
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
                    const ItemProp* prop=item->GetProp();
                    const unsigned rank=LooterPetSettingsV1::Rank(user->m_looterSettings,
                        LooterPetSettingsV1::Classify(prop->dwItemKind1,prop->dwItemKind2,prop->dwItemKind3));
                    if(LooterPetBehaviorV1::BetterRanked(distance,best,rank,bestRank,nearest!=NULL_ID)&&
                       CanLooterPetTake129(owner,item))
                    {best=distance;bestRank=rank;nearest=item->GetId();}
                }
            }
        }
        END_LINKMAP
        if(nearest!=NULL_ID)
        {
            CItem* item=prj.GetItem(nearest);
            if(eligible(item))
            {
                m_idLootItem=nearest;m_dwLootStarted=now;m_scanMisses=0;m_stall.Clear();
                move(item->GetPos());
                return TRUE; // credit only after a later physical arrival check
            }
        }
        if(m_scanMisses<2)++m_scanMisses;
    }
    if(dist2>1.5f*1.5f)
    {
        if(recoverStall(ownerPos))return TRUE;
        const D3DXVECTOR3 destDelta=ownerPos-pet->GetDestPos();
        if(pet->IsEmptyDest()||D3DXVec3LengthSq(&destDelta)>0.25f)move(ownerPos);
    }
    else {m_stall.Clear();if(!pet->IsEmptyDest())stop();}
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
    const OBJID prior=user->m_idLooterPet;
    CMover* old=prj.GetMover(prior);
    const bool owned=IsOwnedOriginalLooterPet129(old,owner->GetId())!=FALSE;
    if(owned)
    {
        CAIPet122* oldAI=static_cast<CAIPet122*>(old->m_pAIInterface);
        if(!oldAI->IsCollection()&&oldAI->CageItemId()==cage->m_dwItemId&&
           oldAI->CageSerial()==cage->m_dwSerialNumber)
        {user->m_idLooterPet=NULL_ID;user->m_looterResume.Clear();old->Delete();return TRUE;}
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
    { user->m_idLooterPet=owned?prior:NULL_ID; SAFE_DELETE(obj); return FALSE; }
    if(owned)old->Delete();
    user->m_looterResume={cage->m_dwItemId,cage->m_dwSerialNumber,false};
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
        if(user->m_looterResume.collection)user->m_looterResume.Clear();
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
    user->m_looterResume={0,0,true};
    WriteLog("MONSTER_COLLECTION_SUMMON owner=%u stage=%u pet=%u",user->m_idPlayer,
        (unsigned)family->stage,candidate);
    return TRUE;
}

// The desired pet is session-owned and revalidated on every automatic
// restoration. Explicit dismissal clears the intent; no client-supplied
// item ID or entitlement can create a pet.
BOOL DismissOwnedLooterPet129(CMover* owner)
{
    if(!IsValidObj(owner)||!owner->IsPlayer())return FALSE;
    CUser* user=static_cast<CUser*>(owner);
    CMover* pet=prj.GetMover(user->m_idLooterPet);
    if(!IsOwnedOriginalLooterPet129(pet,owner->GetId()))return FALSE;
    user->m_looterResume.Clear();user->m_idLooterPet=NULL_ID;pet->Delete();
    return TRUE;
}
void TickLooterPetResume129(CMover* owner,DWORD now)
{
    if(!IsValidObj(owner)||!owner->IsPlayer())return;
    CUser* user=static_cast<CUser*>(owner);
    if(!user->m_looterSettings.autoResume||!user->m_looterResume.Wanted()||
       !owner->GetWorld()||owner->IsDie()||owner->IsFly()||
       !user->m_expStateReady||user->m_expStaleDiscard||user->m_expLogoutPending||
       user->m_dpidCache==DPID_UNKNOWN||uint32_t(now-user->m_looterResumeTick)<2000)return;
    if(IsOwnedOriginalLooterPet129(prj.GetMover(user->m_idLooterPet),owner->GetId()))return;
    user->m_looterResumeTick=now;
    if(user->m_looterResume.collection)
    {
        if(!MonsterCollectionV1::CommittedPet(user->m_collectionCommitted,user->m_idPlayer))
            user->m_looterResume.Clear();
        else SetCollectionPetActive129(owner,TRUE);
        return;
    }
    for(int i=0;i<user->m_Inventory.GetSize();++i)
    {
        CItemElem* cage=user->m_Inventory.GetAt(i);
        if(cage&&!cage->IsEmpty()&&cage->m_dwItemId==user->m_looterResume.cage&&
           cage->m_dwSerialNumber==user->m_looterResume.serial&&cage->m_nItemNum>0&&
           !cage->m_nTrade&&!cage->m_nVend)
        {ToggleOriginalLooterPet129(owner,cage);return;}
    }
    user->m_looterResume.Clear();
}
