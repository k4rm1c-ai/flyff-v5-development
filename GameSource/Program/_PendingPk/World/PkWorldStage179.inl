// Compiled in DPDatabaseClient.cpp.
#include "PkGroundVisual181.h"
#include "../../_Common/PkJournalTimeV1.h"
static DWORD PkGroundVisualItem181(DWORD actualItemId)
{
    // Some real inventory items, including the built-in Hand, have no
    // mdlDyna item entry. Keep their exact payload and item ID for SQL/claim;
    // use the existing v5 item-box model only as the ground visual.
    return PkGroundVisual181::Choose(actualItemId,II_ARM_M_VAG_SUIT01,
        [](DWORD id) { return prj.m_modelMng.GetModelElem(OT_ITEM,id)!=NULL; });
}
BOOL CDPDatabaseClient::HasPkReservation179(DWORD owner)
{
    if(!owner)return FALSE;
    m_pkReservationLock.Enter();
    const BOOL held=m_pkReservations.HasOwner(owner)?TRUE:FALSE;
    m_pkReservationLock.Leave();
    return held;
}

BOOL CDPDatabaseClient::IsPkItemReserved179(DWORD owner,DWORD slot,DWORD serial)
{
    CMclAutoLock lock(m_pkReservationLock);
    return m_pkReservations.Contains(owner,slot,serial)?TRUE:FALSE;
}

BOOL CDPDatabaseClient::StagePkDeathDrop179(CUser* owner,const CItemElem* item,DWORD killerId)
{
    if(!g_eLocal.GetState(EVE_PK) || !PKDeathDropLedger156Ready() || !owner || !item || !owner->GetWorld())return FALSE;
    // Reservations may be queued during an ordinary save. The exact new
    // death-time baseline must commit before any reserved item is dispatched.
    if(!owner->m_expStateReady || owner->m_expLogoutPending || owner->m_expFinalAckPending ||
       owner->m_expPendingClaim.active || HasPkClaim180(owner->m_idPlayer) ||
       !owner->m_expSaveNonce || !killerId ||
       owner->m_idMurderer!=killerId ||
       owner->m_expRevision>=0x7ffffffffffffffeULL ||
       owner->m_nExp1<0 || owner->m_expBaseline>(ULONGLONG)owner->m_nExp1){
        WriteLog("PK_RESERVE_V1 owner=%u rejected=save_or_killer_state ready=%u awaiting=%u",
            owner->m_idPlayer,owner->m_expStateReady?1u:0u,owner->m_expAwaitingReceipt?1u:0u);
        return FALSE;
    }
    if(owner->m_expDeath.owner!=owner->m_idPlayer || !owner->m_expDeath.awaitingLoss ||
       !ExpBoxDeath170::Finite(owner->m_expDeath.site)){
        WriteLog("PK_RESERVE_V1 owner=%u rejected=death_record",owner->m_idPlayer);
        return FALSE;
    }
    const DWORD slot=item->m_dwObjId,itemId=item->m_dwItemId,serial=item->m_dwSerialNumber;
    if(slot>=owner->m_Inventory.m_dwItemMax ||
       owner->m_Inventory.GetAtId(slot)!=item){
        WriteLog("PK_RESERVE_V1 owner=%u rejected=slot",owner->m_idPlayer);
        return FALSE;
    }
    std::vector<BYTE> payload,snapshot;BYTE sockets=0;DWORD cards[SocketPayloadV3::Physical]={0};
    if(!PkWorldProjection179::GroundPayload(item,payload,sockets,cards) ||
       !PkWorldProjection179::OwnerWithoutItem(owner,slot,itemId,serial,snapshot)){
        WriteLog("PK_RESERVE_V1 owner=%u rejected=projection",owner->m_idPlayer);
        return FALSE;
    }
    BYTE eventId[16]={0};if(!SaveId178::Generate(eventId))return FALSE;
    PkItemReservation161::Entry entry;
    entry.owner=owner->m_idPlayer;entry.slot=slot;entry.itemId=itemId;entry.serial=serial;
    entry.expectedRevision=owner->m_expRevision;
    entry.session=owner->m_expSaveNonce;
    entry.generation=owner->m_expDeath.generation;
    const ExpBoxDeath170::Site& deathSite=owner->m_expDeath.site;
    if(owner->m_expDeath.owner!=entry.owner ||
       !ExpBoxDeath170::Finite(deathSite))return FALSE;
    entry.worldId=deathSite.world;entry.layer=deathSite.layer;
    entry.x=deathSite.x;entry.y=deathSite.y;entry.z=deathSite.z;
    memcpy(entry.eventId,eventId,16);
    entry.itemPayload=payload;entry.projectedOwnerSnapshot=snapshot;
    m_pkReservationLock.Enter();
    const BOOL reserved=m_pkReservations.Reserve(entry);
    m_pkReservationLock.Leave();
    WriteLog("PK_RESERVE_V1 owner=%u gen=%I64u item=%lu serial=%lu reserved=%u",
        owner->m_idPlayer,owner->m_expDeath.generation,(unsigned long)itemId,(unsigned long)serial,reserved?1u:0u);
    return reserved;
}

BOOL CDPDatabaseClient::DispatchPkDeathDrop179(CUser* owner)
{
    // Run after the exact committed death-time inventory baseline (or the
    // revival EXP save if revival raced it). Rebuild the projection here.
    if(!g_eLocal.GetState(EVE_PK) || !PKDeathDropLedger156Ready() || !owner || !owner->GetWorld() ||
       !owner->m_expStateReady ||
       owner->m_expAwaitingReceipt || owner->m_expAwaitingCommit || !owner->m_expSaveNonce ||
       owner->m_nExp1<0 || owner->m_expBaseline>(ULONGLONG)owner->m_nExp1)return FALSE;
    PkItemReservation161::Entry entry;
    m_pkReservationLock.Enter();
    const BOOL found=m_pkReservations.FindOwnerCopy(owner->m_idPlayer,entry)?TRUE:FALSE;
    m_pkReservationLock.Leave();
    if(!found || owner->m_expRevision!=entry.expectedRevision ||
        owner->m_expCommittedRevision!=owner->m_expRevision ||
        owner->m_expSaveNonce!=entry.session)return FALSE;
    CItemElem* live=owner->m_Inventory.GetAtId(entry.slot);
    if(!live || live->m_dwItemId!=entry.itemId ||
       live->m_dwSerialNumber!=entry.serial)return FALSE;
    std::vector<BYTE> snapshot;
    if(!PkWorldProjection179::OwnerWithoutItem(owner,entry.slot,entry.itemId,
                                               entry.serial,snapshot))return FALSE;
    m_pkReservationLock.Enter();
    const BOOL updated=m_pkReservations.ReplaceProjection(entry.eventId,snapshot);
    m_pkReservationLock.Leave();
    if(!updated)return FALSE;
    BYTE sockets=0;DWORD cards[SocketPayloadV3::Physical]={0};std::vector<BYTE> payload;
    if(!PkWorldProjection179::GroundPayload(live,payload,sockets,cards) ||
       payload!=entry.itemPayload)return FALSE;
    const __int64 created=(__int64)time(NULL)*1000;
    PkGroundWire160::Drop drop={0};
    memcpy(drop.eventId,entry.eventId,16);
    memcpy(drop.saveId,entry.eventId,16);drop.ownerId=entry.owner;
    drop.expectedRevision=entry.expectedRevision;
    drop.sessionId=owner->m_expSaveNonce;
    drop.expBefore=owner->m_expBaseline;
    drop.expAfter=(ULONGLONG)owner->m_nExp1;
    drop.itemId=entry.itemId;drop.itemSerial=entry.serial;drop.slot=entry.slot;
#ifdef __SOCKET_V2_LAYOUT
    drop.payloadVersion=(BYTE)SocketPayloadV3::VersionForCount(sockets);
#else
    drop.payloadVersion=1;
#endif
    drop.itemPayload=&payload[0];drop.itemPayloadLen=(DWORD)payload.size();
    drop.socketCount=sockets;memcpy(drop.cards,cards,sizeof(cards));
    drop.worldId=entry.worldId;drop.layer=entry.layer;
    drop.x=entry.x;drop.y=entry.y;drop.z=entry.z;
    drop.createdUnixMs=created;drop.expiresUnixMs=created+300000;
    drop.ownerSnapshot=&snapshot[0];drop.ownerSnapshotLen=(DWORD)snapshot.size();
    if(!PkGroundWire160::Validate(drop)) {
        m_pkReservationLock.Enter();m_pkReservations.ReleaseRejected(entry.eventId);
        m_pkReservationLock.Leave();return FALSE;
    }
    BEFORESENDDUAL(ar,PACKETTYPE_PK_GROUND_DROP_V1,owner->m_dpidCache,owner->m_dpidUser);
    if(!PkGroundWire160::WriteDrop(ar,drop))return FALSE;
    LPBYTE bytes=ar.GetBuffer(&nBufSize);
    m_pkReservationLock.Enter();
    const BOOL dispatched=m_pkReservations.Dispatch(entry.eventId,entry.owner,entry.slot,entry.serial);
    const BOOL retained=dispatched && m_pkReservations.SetPacket(entry.eventId,bytes,nBufSize,
        GetTickCount()+2000,drop.expAfter,drop.expiresUnixMs);
    if(dispatched && !retained)m_pkReservations.ReleaseRejected(entry.eventId);
    m_pkReservationLock.Leave();
    if(!retained)return FALSE;
    WriteLog("PK_DISPATCH_V1 owner=%u revision=%I64u item=%u",entry.owner,entry.expectedRevision,entry.itemId);
    // Even if the connection reports failure, retain the exact packet and
    // retry it: never release a possibly admitted transaction.
    Send(bytes,nBufSize,DPID_SERVERPLAYER);
    return TRUE;
}

void CDPDatabaseClient::DispatchRemainingPkDrops179(CUser* owner)
{
    if(!owner)return;
    owner->Lock(theLineFile);
    if(!HasPkReservation179(owner->m_idPlayer))
    {
        owner->Unlock(theLineFile);
        FlushDeferredPkSave180(owner);return;
    }
    // A quick revival or a dead-character logout may resolve EXP while a
    // drop is in flight. Finish its tagged save before dispatching another
    // item; never cancel the remaining unsent reservations on that race.
    if(PkDeathDispatchV1::DeferForRevival(owner->m_expDeath.resolved,
        owner->m_expAwaitingReceipt!=FALSE,owner->m_expAwaitingCommit!=FALSE,
        owner->m_expPendingClaim.active,owner->m_expFinalAckPending!=FALSE))
    {
        owner->m_dwTimeout4Save=1;
        owner->Unlock(theLineFile);
        FlushDeferredPkSave180(owner);return;
    }
    if(owner->m_expDeath.awaitingLoss&&
       (!owner->m_pkDeathBaseline.CanStage(owner->m_expDeath.generation,
            true,false,owner->IsDie()!=FALSE)||owner->m_nExp1<0||
            owner->m_expBaseline!=(ULONGLONG)owner->m_nExp1))
    {
        owner->m_dwTimeout4Save=1;
        owner->Unlock(theLineFile);return;
    }
    BOOL pending=FALSE;
    {
        CMclAutoLock lock(m_pkReservationLock);
        pending=m_pkReservations.RebasePending(owner->m_idPlayer,owner->m_expRevision);
    }
    if(pending)
    {
        if(DispatchPkDeathDrop179(owner)){owner->Unlock(theLineFile);return;}
        CMclAutoLock lock(m_pkReservationLock);
        const size_t cancelled=m_pkReservations.CancelUnsent(owner->m_idPlayer);
        WriteLog("PK undispatched reservations cancelled owner=%u count=%u",
            owner->m_idPlayer,(unsigned)cancelled);
    }
    owner->Unlock(theLineFile);
    if(!HasPkReservation179(owner->m_idPlayer))FlushDeferredPkSave180(owner);
}

void CDPDatabaseClient::OnPkGroundDropResult179(CAr& ar,DPID dpidCache,DPID dpidUser)
{
    BYTE eventId[16]={0};DWORD outcome=0;ULONGLONG revision=0;
    BOOL committed=FALSE,retired=FALSE;
    ar.Read(eventId,16);ar>>outcome;ar.Read(&revision,sizeof(revision));
    ar>>committed>>retired;
    if(ar.IsOverrun() || ar.GetRemaining()!=0 || !PKDeathDropLedger156Ready() ||
       (committed!=FALSE&&committed!=TRUE) || (retired!=FALSE&&retired!=TRUE))return;
    PkItemReservation161::Entry entry;
    m_pkReservationLock.Enter();
    const BOOL found=m_pkReservations.FindCopy(eventId,entry)?TRUE:FALSE;
    m_pkReservationLock.Leave();
    if(!found)return;
    CMclAutoLock managerLock(g_UserMng.m_AddRemoveLock);
    CUser* owner=g_UserMng.FindSaveResultUser(dpidCache,dpidUser,entry.owner,entry.session);
    if(outcome==3 && !committed && retired) {
        if(revision!=entry.expectedRevision+1)return;
        m_pkReservationLock.Enter();
        m_pkReservations.ReleaseRejected(eventId);
        m_pkReservations.CancelUnsent(entry.owner);
        m_pkReservationLock.Leave();
        WriteLog("PK drop SQL rejection owner=%u revision=%I64u",entry.owner,revision);
        if(owner && g_UserMng.GetUser(dpidCache,dpidUser)==owner)ForcePkRejoin180(owner);
        else if(owner) {
            owner->Lock(theLineFile);owner->m_expStateReady=FALSE;owner->Unlock(theLineFile);
            WriteLog("PK drop SQL rejection during logout: preserve owner=%u for reconciliation",entry.owner);
        }
        return;
    }
    if(outcome==3 && !committed && !retired) {
        m_pkReservationLock.Enter();m_pkReservations.ReleaseRejected(eventId);
        m_pkReservationLock.Leave();
        if(owner&&owner->m_idPlayer==entry.owner)DispatchRemainingPkDrops179(owner);
        return;
    }
    if((outcome!=1 && outcome!=2) || !committed || !retired ||
       revision!=entry.expectedRevision+1)return;
    m_pkReservationLock.Enter();
    const BOOL exact=m_pkReservations.Commit(eventId,entry.owner,entry.slot,
        entry.serial,revision)?TRUE:FALSE;
    m_pkReservationLock.Leave();
    if(!exact)return;
    if(!owner||owner->m_idPlayer!=entry.owner) {
        // SQL owns the projected removal. The old route is gone, so retire
        // its in-memory reservation and let owner rejoin recover the object.
        m_pkReservationLock.Enter();
        m_pkReservations.MarkApplied(eventId,entry.owner,revision);
        m_pkReservations.CancelUnsent(entry.owner);
        m_pkReservationLock.Leave();
        CUser* current=g_UserMng.GetUserByPlayerID(entry.owner);
        if(current)ForcePkRejoin180(current);
        return;
    }
    const auto reconcile=[&]() {
        m_pkReservationLock.Enter();
        m_pkReservations.MarkApplied(eventId,entry.owner,revision);
        m_pkReservations.CancelUnsent(entry.owner);
        m_pkReservationLock.Leave();
        ForcePkRejoin180(owner);
    };
    // The database has committed the projected owner snapshot and retired its
    // journal. Never remove the live item or show a ground object before this.
    // If the owner changed after the projection, leave World unchanged and
    // force reconciliation from SQL on rejoin rather than dropping a new item.
    CWorld* deathWorld=g_WorldMng.GetWorld(entry.worldId);
    if(entry.slot>255||entry.itemPayload.empty()){reconcile();return;}
    owner->Lock(theLineFile);
    CItemElem* live=owner->m_Inventory.GetAtId(entry.slot);
    BYTE sockets=0;DWORD cards[SocketPayloadV3::Physical]={0};std::vector<BYTE> payload;
    const BOOL stillExact=live && live->m_dwItemId==entry.itemId &&
        live->m_dwSerialNumber==entry.serial &&
        PkWorldProjection179::GroundPayload(live,payload,sockets,cards) &&
        payload==entry.itemPayload;
    if(!stillExact) {
        owner->Unlock(theLineFile);
        WriteLog("PK committed drop requires owner SQL reconciliation: owner=%u slot=%u",
            entry.owner,entry.slot);
        reconcile();return;
    }
    const uint64_t nowMs=ExpBoxExpiryV1::UtcNowMs();
    const bool active=PkJournalTimeV1::Active(entry.expiresUnixMs,nowMs);
    if(active)
    {
    if(!deathWorld){owner->Unlock(theLineFile);reconcile();return;}
    m_pkGroundLock.Enter();
    if(nowMs>=PkJournalTimeV1::UnixEpochMs)
        m_pkGround.PruneExpired((int64_t)(nowMs-PkJournalTimeV1::UnixEpochMs));
    const bool ownerOnly=live->GetProp() && live->GetProp()->dwItemKind3==IK3_QUEST;
    const BOOL reserved=m_pkGround.ReservePublication(eventId,entry.owner,ownerOnly,entry.expiresUnixMs)?TRUE:FALSE;
    m_pkGroundLock.Leave();
    if(!reserved) {owner->Unlock(theLineFile);reconcile();return;}
    CItem* ground=new CItem;
    ground->m_pItemBase=new CItemElem;
    if(!PkWorldProjection179::ReadCommittedGround(entry.itemPayload,
        *(CItemElem*)ground->m_pItemBase,entry.itemId,entry.serial))
    {
        m_pkGroundLock.Enter();m_pkGround.CancelUnpublished(eventId);m_pkGroundLock.Leave();
        delete ground;owner->Unlock(theLineFile);reconcile();return;
    }
    if(!ground->SetPkLedgerGroundEvent(eventId,entry.expiresUnixMs)) {
        m_pkGroundLock.Enter();m_pkGround.CancelUnpublished(eventId);m_pkGroundLock.Leave();
        delete ground;owner->Unlock(theLineFile);reconcile();return;
    }
    ground->m_idHolder=ownerOnly?entry.owner:0;
    const DWORD visual=PkGroundVisualItem181(entry.itemId);
    if(!ground->SetIndex(D3DDEVICE,visual) || !ground->m_pModel)
        ground->SetIndex(D3DDEVICE,II_ARM_M_VAG_SUIT01);
    if(!ground->m_pModel) {
        m_pkGroundLock.Enter();m_pkGround.CancelUnpublished(eventId);m_pkGroundLock.Leave();
        delete ground;owner->Unlock(theLineFile);reconcile();return;
    }
    D3DXVECTOR3 site(entry.x,entry.y,entry.z);
    // Match the original V5 native drop placement above the floor.
    site.y+=(ground->m_pModel->m_vMax.y-ground->m_pModel->m_vMin.y)*0.5f;
    ground->SetPos(site);
    ground->SetAngle(xRandom(360));
    ground->m_dwDropTime=timeGetTime();
    CWorld* world=deathWorld;
    world->AddObj(ground,TRUE);
    if(ground->GetWorld()!=world) {
        m_pkGroundLock.Enter();m_pkGround.CancelUnpublished(eventId);m_pkGroundLock.Leave();
        delete ground;owner->Unlock(theLineFile);
        WriteLog("PK committed drop publication deferred: owner=%u slot=%u",
            entry.owner,entry.slot);
        reconcile();return;
    }
    }
    else
    {
        // The admitted penalty is committed in SQL, but its original drop
        // window is over. Reconcile removal without creating fresh loot.
        WriteLog("PK_DROP_EXPIRED_BEFORE_PUBLICATION owner=%u revision=%I64u",entry.owner,revision);
    }
    // UpdateItem removes equipped items through DoEquip and emits the normal
    // inventory snapshot to the owner. SQL already owns this exact removal.
    owner->UpdateItem(ITYPE_ITEM,(BYTE)entry.slot,UI_NUM,0);
    if(ExpBoxJoin173::Valid(owner->m_expActiveBox,owner->m_idPlayer,owner->m_expRevision))
        owner->m_expActiveBox.stateRevision=revision;
    owner->m_expRevision=revision;
    owner->m_expCommittedRevision=revision;
    // Use the dispatched snapshot, not EXP earned/lost during the round trip.
    owner->m_expBaseline=entry.dispatchedExpAfter;
    owner->Unlock(theLineFile);
    m_pkReservationLock.Enter();
    m_pkReservations.MarkApplied(eventId,entry.owner,revision);
    m_pkReservationLock.Leave();
    WriteLog("PK_DROP_COMMITTED_V1 owner=%u revision=%I64u item=%u",entry.owner,revision,entry.itemId);
    DispatchRemainingPkDrops179(owner);
    // AddObj assigns GetId on its world tick. The pickup bridge binds that
    // delayed ID before it can begin any durable claim.
}

// Reuse the native ownership policy; do not create a remote auto-loot path.
extern BOOL CanOwnerTakeGroundItem(CMover* pOwner,CItem* pItem);
static BOOL PkPickupEligible181(CUser* owner,CItem* ground,OBJID petId)
{
    if(!IsValidObj(owner)||!IsValidObj(ground)||!owner->GetWorld()||
       owner->GetWorld()!=ground->GetWorld()||owner->IsDie()||
       !owner->m_expStateReady||owner->m_expStaleDiscard||owner->m_expLogoutPending||
       owner->m_dpidCache==DPID_UNKNOWN||!owner->m_expSaveNonce||
       !ground->IsPkLedgerGroundActive()||!ground->m_pItemBase||
       !ground->GetProp()||!ground->GetId()||!owner->m_pModel||!ground->m_pModel||
       (ground->m_idHolder&&ground->m_idHolder!=owner->m_idPlayer)||
       !owner->GetWorld()->VecInWorld(owner->GetPos())||
       !ground->GetWorld()->VecInWorld(ground->GetPos()))return FALSE;
#ifdef __SCHOOL0701
    if(owner->IsMode(ITEM_MODE))return FALSE;
#endif
    if(ground->GetPosAttr()<0||!CanOwnerTakeGroundItem(owner,ground))return FALSE;
    if(!petId)return ground->IsRangeObj(owner,owner->IsFly()?20.0f:0.0f);
    CMover* pet=prj.GetMover(petId);
    if(owner->IsFly()||owner->m_idLooterPet!=petId||
       !IsOwnedOriginalLooterPet129(pet,owner->GetId())||pet->IsDie()||
       pet->GetWorld()!=owner->GetWorld()||
       !owner->GetWorld()->VecInWorld(pet->GetPos()))return FALSE;
    const ItemProp* prop=ground->GetProp();
    if(!LooterPetSettingsV1::Allowed(owner->m_looterSettings,
        LooterPetSettingsV1::Classify(prop->dwItemKind1,prop->dwItemKind2,prop->dwItemKind3))||
       !CanLooterPetTake129(owner,ground))return FALSE;
    const D3DXVECTOR3 petDistance=ground->GetPos()-pet->GetPos();
    const D3DXVECTOR3 ownerDistance=ground->GetPos()-owner->GetPos();
    const D3DXVECTOR3 leashDistance=pet->GetPos()-owner->GetPos();
    return LooterPetBehaviorV1::Arrived(D3DXVec3LengthSq(&petDistance))&&
        LooterPetBehaviorV1::WithinLeash(D3DXVec3LengthSq(&ownerDistance))&&
        LooterPetBehaviorV1::WithinLeash(D3DXVec3LengthSq(&leashDistance));
}

BOOL CDPDatabaseClient::QueuePkGroundPickup181(CUser* owner,CItem* ground,CMover* pet)
{
    // Native arrival already holds the ground lock. Take the user lock
    // after it, and keep only IDs (never an asynchronous object pointer).
    if(!owner||!ground||!g_eLocal.GetState(EVE_PK)||!PKDeathDropLedger156Ready())return FALSE;
    CMclAutoLock userLock(owner->m_AccessLock);
    const OBJID petId=pet?pet->GetId():0;
    if(pet&&(!IsValidObj(pet)||!petId||petId==NULL_ID))return FALSE;
    if(!PkPickupEligible181(owner,ground,petId))return FALSE;
    const DWORD now=GetTickCount();
    const BOOL queued=owner->m_pkPickupIntent.Queue(ground->GetId(),
        owner->GetWorld()->GetID(),owner->m_expSaveNonce,ground->m_pkGroundEventId,
        owner->IsFly()!=FALSE,now,petId)?TRUE:FALSE;
    if(queued&&owner->m_pkPickupIntent.phase==PkPickupIntentV1::NeedBaseline)
    {
        owner->m_dwTimeout4Save=1;
        WriteLog("PK_PICKUP_INTENT_V1 owner=%u object=%u pet=%u",owner->m_idPlayer,ground->GetId(),petId);
    }
    return queued;
}

void CDPDatabaseClient::TickPkGroundPickup181(CUser* owner,DWORD now)
{
    if(!owner)return;
    // Notify runs under the native serialized project/user-manager locks.
    // The same lock order as pickup arrival is used for object revalidation.
    PkPickupIntentV1::Intent wanted;
    {
        CMclAutoLock userLock(owner->m_AccessLock);
        auto& intent=owner->m_pkPickupIntent;
        if(!intent.Active())return;
        if(intent.Expired(now)||!owner->GetWorld()||owner->IsDie()||
           owner->m_expLogoutPending||owner->m_expStaleDiscard||
           !owner->m_expStateReady||owner->m_expSaveNonce!=intent.session||
           owner->GetWorld()->GetID()!=intent.world||
           (owner->IsFly()!=FALSE)!=intent.flying)
        {intent.Clear();return;}
        if(intent.phase==PkPickupIntentV1::Claiming)return;
        wanted=intent;
    }
    CItem* ground=prj.GetItem(wanted.object);
    if(!IsValidObj(ground))
    {
        CMclAutoLock userLock(owner->m_AccessLock);
        if(owner->m_pkPickupIntent.Matches(wanted.object,wanted.world,wanted.session,wanted.eventId))
            owner->m_pkPickupIntent.Clear();
        return;
    }
    CMclAutoLock groundLock(ground->m_AccessLock);
    CMclAutoLock userLock(owner->m_AccessLock);
    auto& intent=owner->m_pkPickupIntent;
    if(!intent.Matches(wanted.object,wanted.world,wanted.session,wanted.eventId))return;
    if(intent.pet!=wanted.pet||intent.Expired(now)||!PkPickupEligible181(owner,ground,intent.pet)||
       memcmp(ground->m_pkGroundEventId,intent.eventId,16))
    {intent.Clear();return;}
    if(intent.phase==PkPickupIntentV1::Saving||intent.phase==PkPickupIntentV1::Claiming||
       owner->m_expAwaitingReceipt||owner->m_expAwaitingCommit||
       owner->m_expPendingClaim.active||owner->m_expFinalAckPending||
       owner->m_expDeath.awaitingLoss||owner->m_expDeath.resolved||
       HasPkReservation179(owner->m_idPlayer)||HasPkClaim180(owner->m_idPlayer))return;
    if(intent.phase==PkPickupIntentV1::Ready&&
       (intent.revision!=owner->m_expRevision||owner->m_nExp1<0||
        owner->m_expBaseline!=(ULONGLONG)owner->m_nExp1))
        intent.Refresh(now);
    if(intent.phase==PkPickupIntentV1::NeedBaseline)
    {
        owner->m_dwTimeout4Save=1;return;
    }
    if(intent.phase!=PkPickupIntentV1::Ready)return;
    if(!BeginPkGroundClaim180(owner,ground))
        intent.Clear(); // no packet was admitted; never keep a stale request
}

BOOL CDPDatabaseClient::BeginPkGroundClaim180(CUser* owner,CItem* ground)
{
    if(!owner||!ground)return FALSE;
    CMclAutoLock userLock(owner->m_AccessLock);
    const auto& intent=owner->m_pkPickupIntent;
    if(intent.phase!=PkPickupIntentV1::Ready||intent.revision!=owner->m_expRevision||
       !owner->GetWorld()||!intent.Matches(ground->GetId(),owner->GetWorld()->GetID(),
           owner->m_expSaveNonce,ground->m_pkGroundEventId)||
       !PkPickupEligible181(owner,ground,intent.pet))return FALSE;

    if(!g_eLocal.GetState(EVE_PK)||!PKDeathDropLedger156Ready()||!owner||!ground||!ground->IsPkLedgerGroundActive()||
       !owner->GetWorld()||owner->GetWorld()!=ground->GetWorld()||
       (ground->m_idHolder && ground->m_idHolder!=owner->m_idPlayer)||!ground->GetId()||
       !ground->m_pItemBase||!owner->m_expStateReady||owner->m_expPendingClaim.active||
        HasPkReservation179(owner->m_idPlayer)||HasPkClaim180(owner->m_idPlayer)||
       owner->m_expAwaitingReceipt||owner->m_expAwaitingCommit||!owner->m_expSaveNonce||
        owner->m_expCommittedRevision!=owner->m_expRevision)return FALSE;
    if(owner->m_nExp1<0||owner->m_expBaseline!=(ULONGLONG)owner->m_nExp1)
    {
        // Ask the ordinary save scheduler to establish the exact baseline.
        // Never grant loot against an uncommitted EXP snapshot.
        owner->m_dwTimeout4Save=1;
        return FALSE;
    }
    CItemElem* source=(CItemElem*)ground->m_pItemBase;
    if(source->m_dwItemType!=ITYPE_ITEM||source->m_bEquip)return FALSE;
    CAr itemOut;source->Serialize(itemOut);
    int itemSize=0;LPBYTE itemBytes=itemOut.GetBuffer(&itemSize);
    if(!itemBytes||itemSize<=0||itemSize>(int)PkGroundWire160::kMaxItemPayload)
        return FALSE;
    std::vector<BYTE> item(itemBytes,itemBytes+itemSize),snapshot;
    DWORD slot=0,index=0;
    if(!PkWorldClaimProjection180::RecipientWithGround(owner,source,snapshot,slot,index))
        return FALSE;
    BYTE claimId[16]={0},digest[32]={0};
    if(!SaveId178::Generate(claimId)||
       !PkWorldClaimProjection180::Hash(item,digest))return FALSE;
    PkGroundWire160::Claim claim={0};
    memcpy(claim.eventId,ground->m_pkGroundEventId,16);
    memcpy(claim.claimId,claimId,16);claim.claimantId=owner->m_idPlayer;
    claim.expectedRevision=owner->m_expRevision;
    claim.sessionId=owner->m_expSaveNonce;
    memcpy(claim.payloadSha256,digest,32);
    claim.groundItemPayload=&item[0];claim.groundItemPayloadLen=(DWORD)item.size();
    claim.recipientSnapshot=&snapshot[0];claim.recipientSnapshotLen=(DWORD)snapshot.size();
    if(!PkGroundWire160::Validate(claim))return FALSE;
    m_pkGroundLock.Enter();
    const BOOL bound=m_pkGround.BindPublishedObject(claim.eventId,ground->GetId());
    const BOOL begun=bound&&m_pkGround.BeginClaim(claim.eventId,ground->GetId(),
        owner->m_idPlayer,claimId,owner->m_expSaveNonce);
    const BOOL admitted=begun&&m_pkGround.SetClaimItem(claim.eventId,claimId,
        &item[0],item.size(),slot,index,intent.pet!=0);
    if(begun&&!admitted)m_pkGround.RejectClaim(claim.eventId,claimId);
    m_pkGroundLock.Leave();
    if(!admitted)return FALSE;
    BEFORESENDDUAL(ar,PACKETTYPE_PK_GROUND_CLAIM_V1,owner->m_dpidCache,owner->m_dpidUser);
    if(!PkGroundWire160::WriteClaim(ar,claim)) {
        m_pkGroundLock.Enter();m_pkGround.RejectClaim(claim.eventId,claimId);
        m_pkGroundLock.Leave();return FALSE;
    }
    LPBYTE bytes=ar.GetBuffer(&nBufSize);
    m_pkGroundLock.Enter();
    const BOOL retained=m_pkGround.SetClaimPacket(claim.eventId,claimId,
        bytes,nBufSize,GetTickCount()+2000);
    m_pkGroundLock.Leave();
    if(!retained) {
        m_pkGroundLock.Enter();m_pkGround.RejectClaim(claim.eventId,claimId);
        m_pkGroundLock.Leave();return FALSE;
    }
    if(!owner->m_pkPickupIntent.StartClaim(claim.expectedRevision,claimId,GetTickCount()))
    {
        // No packet has been sent: this local reservation may be released.
        CMclAutoLock groundBookLock(m_pkGroundLock);
        m_pkGround.RejectClaim(claim.eventId,claimId);return FALSE;
    }
    WriteLog("PK_CLAIM_DISPATCH_V1 owner=%u item=%u slot=%u revision=%I64u pet=%u",
        owner->m_idPlayer,source->m_dwItemId,slot,claim.expectedRevision,intent.pet);
    Send(bytes,nBufSize,DPID_SERVERPLAYER);
    return TRUE;
}

BOOL CDPDatabaseClient::HasPkClaim180(DWORD owner)
{
    if(!owner)return FALSE;
    m_pkGroundLock.Enter();
    const BOOL held=m_pkGround.HasClaimant(owner)?TRUE:FALSE;
    m_pkGroundLock.Leave();return held;
}

void CDPDatabaseClient::FlushDeferredPkSave180(CUser* owner)
{
    if(!owner)return;
    DWORD world=0;D3DXVECTOR3 pos(0,0,0);BOOL logout=FALSE,dirty=FALSE;
    owner->Lock(theLineFile);
    if(owner->m_expDirty&&owner->m_expStateReady&&!owner->m_expStaleDiscard) {
        dirty=TRUE;world=owner->m_expDirtyWorld;
        pos=owner->m_expDirtyPos;logout=owner->m_expDirtyLogout;
    }
    owner->Unlock(theLineFile);
    if(dirty)SavePlayer(owner,world,pos,logout);
}

void CDPDatabaseClient::ForcePkRejoin180(CUser* owner)
{
    if(!owner)return;
    owner->Lock(theLineFile);
    owner->m_expStateReady=FALSE;
    owner->m_expStaleDiscard=TRUE; // never save a divergent live projection.
    owner->m_pkPickupIntent.Clear();
    const DPID cache=owner->m_dpidCache,user=owner->m_dpidUser;
    const DWORD auth=owner->m_dwAuthKey;
    const __int64 generation=owner->m_commandSession;const DWORD attachment=owner->m_commandRevision;
    owner->Unlock(theLineFile);
#ifdef __BUGFIX_ROLLBACK1207
    g_DPSrvr.QueryDestroyPlayer(cache,user,auth,generation,attachment);
#endif
}

void CDPDatabaseClient::OnPkGroundClaimResult180(CAr& ar,DPID dpidCache,DPID dpidUser)
{
    BYTE eventId[16]={0},claimId[16]={0};DWORD outcome=0;
    ULONGLONG revision=0;BOOL committed=FALSE,retired=FALSE;
    ar.Read(eventId,16);ar.Read(claimId,16);ar>>outcome;
    ar.Read(&revision,sizeof(revision));ar>>committed>>retired;
    if(ar.IsOverrun()||ar.GetRemaining()!=0||!PKDeathDropLedger156Ready()||
       (committed!=FALSE&&committed!=TRUE)||(retired!=FALSE&&retired!=TRUE))return;
    PkGroundRegistry178::Entry entry;
    m_pkGroundLock.Enter();
    const BOOL found=m_pkGround.Find(eventId,entry)?TRUE:FALSE;
    m_pkGroundLock.Leave();
    if(!found||entry.phase!=PkGroundRegistry178::CLAIMING||
       memcmp(entry.claimId,claimId,16))return;
    CMclAutoLock managerLock(g_UserMng.m_AddRemoveLock);
    CUser* owner=g_UserMng.FindSaveResultUser(dpidCache,dpidUser,entry.claimantId,entry.claimSession);
    if(outcome==3&&!committed&&retired) {
        m_pkGroundLock.Enter();m_pkGround.RejectClaim(eventId,claimId);m_pkGroundLock.Leave();
        WriteLog("PK claim SQL rejection owner=%u revision=%I64u",entry.claimantId,revision);
        if(owner && g_UserMng.GetUser(dpidCache,dpidUser)==owner)ForcePkRejoin180(owner);
        else if(owner) {
            owner->Lock(theLineFile);owner->m_expStateReady=FALSE;owner->Unlock(theLineFile);
            WriteLog("PK claim SQL rejection during logout: preserve owner=%u for reconciliation",entry.claimantId);
        }
        return;
    }
    if(outcome==3&&!committed&&!retired) {
        m_pkGroundLock.Enter();
        const BOOL released=m_pkGround.RejectClaim(eventId,claimId)?TRUE:FALSE;
        m_pkGroundLock.Leave();
        if(released&&owner&&owner->m_idPlayer==entry.claimantId) {
            WriteLog("PK_CLAIM_UNADMITTED_RELEASE_V1 owner=%u revision=%I64u logout=%u",
                entry.claimantId,revision,(unsigned)owner->m_expLogoutPending);
            // An active claimant may have inventory changes newer than the
            // DB cache. Refresh the ordinary save before a new attempt.
            {
                CMclAutoLock userLock(owner->m_AccessLock);
                if(!owner->m_expLogoutPending&&
                   owner->m_pkPickupIntent.RetryRejected(eventId,claimId,revision,GetTickCount()))
                    WriteLog("PK_PICKUP_AUTO_RETRY_V1 owner=%u revision=%I64u",entry.claimantId,revision);
                else if(owner->m_pkPickupIntent.ClaimMatches(eventId,claimId))
                    owner->m_pkPickupIntent.Clear();
                owner->m_dwTimeout4Save=1;
            }
            FlushDeferredPkSave180(owner);
        }
        return;
    }
    if((outcome!=1&&outcome!=2)||!committed||!retired)return;
    if(!owner||owner->m_idPlayer!=entry.claimantId) {
        CItem* stale=prj.GetItem(entry.objectId);
        if(stale&&stale->IsPkLedgerGround()&&
           !memcmp(stale->m_pkGroundEventId,eventId,16)&&stale->GetWorld())
            stale->GetWorld()->DeleteObj(stale);
        m_pkGroundLock.Enter();
        if(m_pkGround.ClaimRetired(eventId,entry.objectId,
            entry.claimantId,claimId,TRUE,TRUE))
            m_pkGround.Retire(eventId,entry.objectId);
        m_pkGroundLock.Leave();
        CUser* current=g_UserMng.GetUserByPlayerID(entry.claimantId);
        if(current)ForcePkRejoin180(current);
        return;
    }
    const auto reconcileClaim=[&]() {
        CItem* stale=prj.GetItem(entry.objectId);
        if(stale&&stale->IsPkLedgerGround()&&
           !memcmp(stale->m_pkGroundEventId,eventId,16)&&stale->GetWorld())
            stale->GetWorld()->DeleteObj(stale);
        m_pkGroundLock.Enter();
        if(m_pkGround.ClaimRetired(eventId,entry.objectId,
            owner->m_idPlayer,claimId,TRUE,TRUE))
            m_pkGround.Retire(eventId,entry.objectId);
        m_pkGroundLock.Leave();
        ForcePkRejoin180(owner);
    };
    if(revision!=owner->m_expRevision+1) {reconcileClaim();return;}
    CItem* ground=prj.GetItem(entry.objectId);
    if(!ground||!ground->IsPkLedgerGround()||
       memcmp(ground->m_pkGroundEventId,eventId,16)||
       (ground->m_idHolder && ground->m_idHolder!=owner->m_idPlayer)||
       !ground->GetWorld()||ground->GetWorld()!=owner->GetWorld()||
       entry.itemPayload.empty()||entry.claimSlot>255||entry.claimIndex>=owner->m_Inventory.m_dwIndexNum)
        {reconcileClaim();return;}
    owner->Lock(theLineFile);
    if(owner->m_Inventory.GetAtId(entry.claimSlot)!=NULL||
       owner->m_Inventory.m_apIndex[entry.claimIndex]!=entry.claimSlot) {
        owner->Unlock(theLineFile);reconcileClaim();return;
    }
    CAr itemAr(&entry.itemPayload[0],(u_int)entry.itemPayload.size());
    CItemElem item;item.Serialize(itemAr);
    if(itemAr.IsOverrun()||itemAr.GetRemaining()!=0||item.m_bEquip||
       !item.GetProp()) {owner->Unlock(theLineFile);reconcileClaim();return;}
    item.m_dwObjIndex=entry.claimIndex;
    m_pkGroundLock.Enter();
    const BOOL exact=m_pkGround.ClaimRetired(eventId,entry.objectId,
        owner->m_idPlayer,claimId,TRUE,TRUE)?TRUE:FALSE;
    m_pkGroundLock.Leave();
    if(!exact){owner->Unlock(theLineFile);return;}
    BYTE slot=(BYTE)entry.claimSlot;short count=item.m_nItemNum;
    const BOOL applied=owner->CreateItem(&item,&slot,&count,1);
    if(!applied) {
        owner->Unlock(theLineFile);
        reconcileClaim();
        return;
    }
    if(ExpBoxJoin173::Valid(owner->m_expActiveBox,owner->m_idPlayer,owner->m_expRevision))
        owner->m_expActiveBox.stateRevision=revision;
    owner->m_expRevision=revision;
    owner->m_expCommittedRevision=revision;
    owner->m_expBaseline=(ULONGLONG)owner->m_nExp1;
    // The durable PK path bypasses legacy ProcessGroundItemPickup121.
    // Restore the same localized pickup text after exact successful apply.
    if(count>0&&!owner->m_expLogoutPending&&owner->m_dpidCache!=DPID_UNKNOWN)
    {
        owner->AddDefinedText(TID_GAME_REAPITEM,"\"%s\"",item.GetProp()->szName);
        WriteLog("PK_PICKUP_NOTIFY_V1 owner=%u item=%u count=%d viaPet=%u revision=%I64u",
            owner->m_idPlayer,item.m_dwItemId,(int)count,(unsigned)entry.viaPet,revision);
    }
    if(entry.viaPet&&count>0)
    {
        owner->m_looterStats.Record(false,(uint32_t)count);
        WriteLog("PK_PET_PICKUP_COMMITTED_V1 owner=%u item=%u count=%d revision=%I64u",
            owner->m_idPlayer,item.m_dwItemId,(int)count,revision);
    }
    if(owner->m_pkPickupIntent.ClaimMatches(eventId,claimId))
        owner->m_pkPickupIntent.Clear();
    owner->Unlock(theLineFile);
    ground->GetWorld()->DeleteObj(ground);
    m_pkGroundLock.Enter();m_pkGround.Retire(eventId,entry.objectId);m_pkGroundLock.Leave();
    FlushDeferredPkSave180(owner);
}

void CDPDatabaseClient::RequestPkGroundRecovery180(CUser* owner,const BYTE* cursor)
{
    if(!g_eLocal.GetState(EVE_PK)||!PKDeathDropLedger156Ready()||!owner||!owner->GetWorld()||
       !owner->m_expStateReady)return;
    BEFORESENDDUAL(ar,PACKETTYPE_PK_GROUND_RECOVER_V1,
                   owner->m_dpidCache,owner->m_dpidUser);
    ar<<owner->m_idPlayer;
    BYTE start[16]={0};
    ar.Write(cursor?cursor:start,16);
    SEND(ar,this,DPID_SERVERPLAYER);
}

void CDPDatabaseClient::OnPkGroundRecoverResult180(CAr& ar,
    DPID dpidCache,DPID dpidUser)
{
    DWORD ownerId=0;ar>>ownerId;
    CUser* owner=g_UserMng.GetUser(dpidCache,dpidUser);
    if(!g_eLocal.GetState(EVE_PK)||!PKDeathDropLedger156Ready()||!owner||
       owner->m_idPlayer!=ownerId||!owner->GetWorld())return;
    std::vector<PkGroundRecovery164::Row> rows;
    const uint64_t utc=ExpBoxExpiryV1::UtcNowMs();
    if(utc<PkJournalTimeV1::UnixEpochMs)return;
    const __int64 now=(__int64)(utc-PkJournalTimeV1::UnixEpochMs);
    if(!PkGroundRecovery164::Read(ar,rows,now))return;
    for(size_t i=0;i<rows.size();++i) {
        const PkGroundRecovery164::Row& row=rows[i];
        if(row.ownerId!=ownerId||row.item.empty())continue;
        CWorld* world=g_WorldMng.GetWorld(row.worldId);
        if(!world)continue;
        m_pkGroundLock.Enter();
        m_pkGround.PruneExpired(now);
        PkGroundRegistry178::Entry existing;
        const BOOL reserved=!m_pkGround.Find(row.eventId,existing)&&
            m_pkGround.ReservePublication(row.eventId,row.ownerId,
                !prj.GetItemProp(row.itemId) || prj.GetItemProp(row.itemId)->dwItemKind3==IK3_QUEST,row.expiresUnixMs);
        m_pkGroundLock.Leave();
        if(!reserved)continue;
        CAr itemAr(const_cast<BYTE*>(&row.item[0]),(u_int)row.item.size());
        CItemElem item;item.Serialize(itemAr);
        if(itemAr.IsOverrun()||itemAr.GetRemaining()!=0||
           item.m_dwItemId!=row.itemId||
           item.m_dwSerialNumber!=row.serial||item.m_bEquip||
           item.m_nItemNum<=0||!item.GetProp()) {
            m_pkGroundLock.Enter();m_pkGround.CancelUnpublished(row.eventId);
            m_pkGroundLock.Leave();continue;
        }
        CItem* ground=new CItem;
        ground->m_pItemBase=new CItemElem;
        if(!PkWorldProjection179::ReadCommittedGround(row.item,
            *(CItemElem*)ground->m_pItemBase,row.itemId,row.serial))
        {
            delete ground;m_pkGroundLock.Enter();m_pkGround.CancelUnpublished(row.eventId);m_pkGroundLock.Leave();continue;
        }
        if(!ground->SetPkLedgerGroundEvent(row.eventId,row.expiresUnixMs)) {
            delete ground;m_pkGroundLock.Enter();
            m_pkGround.CancelUnpublished(row.eventId);m_pkGroundLock.Leave();continue;
        }
        ground->m_idHolder=item.GetProp()->dwItemKind3==IK3_QUEST?row.ownerId:0;
        const DWORD visual=PkGroundVisualItem181(row.itemId);
        if(!ground->SetIndex(D3DDEVICE,visual) || !ground->m_pModel)
            ground->SetIndex(D3DDEVICE,II_ARM_M_VAG_SUIT01);
        ground->m_dwDropTime=timeGetTime();
        if(!ground->m_pModel) {
            delete ground;m_pkGroundLock.Enter();
            m_pkGround.CancelUnpublished(row.eventId);m_pkGroundLock.Leave();continue;
        }
        D3DXVECTOR3 site(row.x,row.y,row.z);
        site.y+=(ground->m_pModel->m_vMax.y-ground->m_pModel->m_vMin.y)*0.5f;
        ground->SetPos(site);ground->SetAngle(xRandom(360));
        world->AddObj(ground,TRUE);
        if(ground->GetWorld()!=world) {
            delete ground;m_pkGroundLock.Enter();
            m_pkGround.CancelUnpublished(row.eventId);m_pkGroundLock.Leave();
        }
    }
    // The database orders by uniqueidentifier and returns at most eight rows.
    // Request the next page using the last validated event ID. An empty page
    // ends the walk; this bounds every packet without capping active drops.
    if(rows.size()==PkGroundRecovery164::kMaxRows)
        RequestPkGroundRecovery180(owner,rows.back().eventId);
}
