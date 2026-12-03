// Compiled in DPDatabaseClient.cpp.
#include "PkGroundVisual181.h"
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

BOOL CDPDatabaseClient::StagePkDeathDrop179(CUser* owner,const CItemElem* item,DWORD killerId)
{
    if(!PKDeathDropLedger156Ready() || !owner || !item || !owner->GetWorld() ||
       !owner->m_expStateReady || owner->m_expAwaitingReceipt ||
       !owner->m_expSaveNonce || !killerId ||
       owner->m_idMurderer!=killerId ||
       owner->m_expRevision>=0x7ffffffffffffffeULL ||
       owner->m_nExp1<0 || owner->m_expBaseline>(ULONGLONG)owner->m_nExp1)return FALSE;
    const DWORD slot=item->m_dwObjId,itemId=item->m_dwItemId,serial=item->m_dwSerialNumber;
    if(slot>=owner->m_Inventory.m_dwItemMax ||
       owner->m_Inventory.GetAtId(slot)!=item)return FALSE;
    std::vector<BYTE> payload,snapshot;BYTE sockets=0;DWORD cards[8]={0};
    if(!PkWorldProjection179::GroundPayload(item,payload,sockets,cards) ||
       !PkWorldProjection179::OwnerWithoutItem(owner,slot,itemId,serial,snapshot))return FALSE;
    BYTE eventId[16]={0};if(!SaveId178::Generate(eventId))return FALSE;
    PkItemReservation161::Entry entry;
    entry.owner=owner->m_idPlayer;entry.slot=slot;entry.itemId=itemId;entry.serial=serial;
    entry.expectedRevision=owner->m_expRevision;
    const ExpBoxDeath170::Site& deathSite=owner->m_expDeath.site;
    if(owner->m_expDeath.owner!=entry.owner ||
       !ExpBoxDeath170::Finite(deathSite))return FALSE;
    entry.worldId=deathSite.world;entry.layer=deathSite.layer;
    entry.x=deathSite.x;entry.y=deathSite.y;entry.z=deathSite.z;
    memcpy(entry.eventId,eventId,16);
    entry.itemPayload=payload;entry.projectedOwnerSnapshot=snapshot;
    m_pkReservationLock.Enter();
    const BOOL reserved=!m_pkReservations.HasOwner(entry.owner) &&
        m_pkReservations.Reserve(entry);
    m_pkReservationLock.Leave();
    return reserved;
}

BOOL CDPDatabaseClient::DispatchPkDeathDrop179(CUser* owner)
{
    // Run only after the revival EXP save has committed and retired. Rebuild
    // the projection here; the reservation's death snapshot is never sent.
    if(!PKDeathDropLedger156Ready() || !owner || !owner->GetWorld() ||
       !owner->m_expStateReady ||
       owner->m_expAwaitingReceipt || !owner->m_expSaveNonce ||
       owner->m_nExp1<0 || owner->m_expBaseline>(ULONGLONG)owner->m_nExp1)return FALSE;
    PkItemReservation161::Entry entry;
    m_pkReservationLock.Enter();
    const BOOL found=m_pkReservations.FindOwnerCopy(owner->m_idPlayer,entry)?TRUE:FALSE;
    m_pkReservationLock.Leave();
    if(!found || owner->m_expRevision!=entry.expectedRevision)return FALSE;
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
    BYTE sockets=0;DWORD cards[8]={0};std::vector<BYTE> payload;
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
    drop.payloadVersion=2;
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
    m_pkReservationLock.Enter();
    const BOOL dispatched=m_pkReservations.SetLocation(entry.eventId,drop.worldId,
        drop.layer,drop.x,drop.y,drop.z) &&
        m_pkReservations.Dispatch(entry.eventId,entry.owner,entry.slot,entry.serial);
    m_pkReservationLock.Leave();
    if(!dispatched)return FALSE;
    BEFORESENDDUAL(ar,PACKETTYPE_PK_GROUND_DROP_V1,owner->m_dpidCache,owner->m_dpidUser);
    if(!PkGroundWire160::WriteDrop(ar,drop))return FALSE;
    LPBYTE bytes=ar.GetBuffer(&nBufSize);
    m_pkReservationLock.Enter();
    const BOOL retained=m_pkReservations.SetPacket(entry.eventId,bytes,nBufSize,
        GetTickCount()+2000);
    m_pkReservationLock.Leave();
    if(!retained)return FALSE;
    if(!Send(bytes,nBufSize,DPID_SERVERPLAYER)) {
        m_pkReservationLock.Enter();m_pkReservations.ReleaseRejected(entry.eventId);
        m_pkReservationLock.Leave();return FALSE;
    }
    return TRUE;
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
    CUser* owner=g_UserMng.GetUser(dpidCache,dpidUser);
    if(outcome==3 && !committed && !retired) {
        m_pkReservationLock.Enter();m_pkReservations.ReleaseRejected(eventId);
        m_pkReservationLock.Leave();
        if(owner&&owner->m_idPlayer==entry.owner)FlushDeferredPkSave180(owner);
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
        m_pkReservationLock.Leave();
        CUser* current=g_UserMng.GetUserByPlayerID(entry.owner);
        if(current)ForcePkRejoin180(current);
        return;
    }
    const auto reconcile=[&]() {
        m_pkReservationLock.Enter();
        m_pkReservations.MarkApplied(eventId,entry.owner,revision);
        m_pkReservationLock.Leave();
        ForcePkRejoin180(owner);
    };
    // The database has committed the projected owner snapshot and retired its
    // journal. Never remove the live item or show a ground object before this.
    // If the owner changed after the projection, leave World unchanged and
    // force reconciliation from SQL on rejoin rather than dropping a new item.
    CWorld* deathWorld=g_WorldMng.GetWorld(entry.worldId);
    if(!deathWorld || entry.slot>255 || entry.itemPayload.empty()) {reconcile();return;}
    owner->Lock(theLineFile);
    CItemElem* live=owner->m_Inventory.GetAtId(entry.slot);
    BYTE sockets=0;DWORD cards[8]={0};std::vector<BYTE> payload;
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
    m_pkGroundLock.Enter();
    const BOOL reserved=m_pkGround.ReservePublication(eventId,entry.owner)?TRUE:FALSE;
    m_pkGroundLock.Leave();
    if(!reserved) {owner->Unlock(theLineFile);reconcile();return;}
    CItem* ground=new CItem;
    ground->m_pItemBase=new CItemElem;
    *(CItemElem*)ground->m_pItemBase=*live;
    ((CItemElem*)ground->m_pItemBase)->m_bEquip=FALSE;
    if(!ground->SetPkLedgerGroundEvent(eventId)) {
        m_pkGroundLock.Enter();m_pkGround.CancelUnpublished(eventId);m_pkGroundLock.Leave();
        delete ground;owner->Unlock(theLineFile);reconcile();return;
    }
    ground->m_idHolder=entry.owner;
    const DWORD visual=PkGroundVisualItem181(entry.itemId);
    if(!ground->SetIndex(D3DDEVICE,visual) || !ground->m_pModel)
        ground->SetIndex(D3DDEVICE,II_ARM_M_VAG_SUIT01);
    if(!ground->m_pModel) {
        m_pkGroundLock.Enter();m_pkGround.CancelUnpublished(eventId);m_pkGroundLock.Leave();
        delete ground;owner->Unlock(theLineFile);reconcile();return;
    }
    const D3DXVECTOR3 site(entry.x,entry.y,entry.z);
    ground->SetPos(site);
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
    // UpdateItem removes equipped items through DoEquip and emits the normal
    // inventory snapshot to the owner. SQL already owns this exact removal.
    owner->UpdateItem(ITYPE_ITEM,(BYTE)entry.slot,UI_NUM,0);
    owner->m_expRevision=revision;
    owner->m_expBaseline=(ULONGLONG)owner->m_nExp1;
    owner->Unlock(theLineFile);
    m_pkReservationLock.Enter();
    m_pkReservations.MarkApplied(eventId,entry.owner,revision);
    m_pkReservationLock.Leave();
    FlushDeferredPkSave180(owner);
    // AddObj assigns GetId on its world tick. The pickup bridge binds that
    // delayed ID before it can begin any durable claim.
}

BOOL CDPDatabaseClient::BeginPkGroundClaim180(CUser* owner,CItem* ground)
{
    if(!PKDeathDropLedger156Ready()||!owner||!ground||!ground->IsPkLedgerGround()||
       !owner->GetWorld()||owner->GetWorld()!=ground->GetWorld()||
       ground->m_idHolder!=owner->m_idPlayer||!ground->GetId()||
       !ground->m_pItemBase||!owner->m_expStateReady||
       owner->m_expAwaitingReceipt||!owner->m_expSaveNonce||
       owner->m_expBaseline!=(ULONGLONG)owner->m_nExp1)return FALSE;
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
        owner->m_idPlayer,claimId);
    const BOOL admitted=begun&&m_pkGround.SetClaimItem(claim.eventId,claimId,
        &item[0],item.size(),slot,index);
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
        owner->m_expDirty=FALSE;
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
    const DPID cache=owner->m_dpidCache,user=owner->m_dpidUser;
    const DWORD auth=owner->m_dwAuthKey;
    owner->Unlock(theLineFile);
#ifdef __BUGFIX_ROLLBACK1207
    g_DPSrvr.QueryDestroyPlayer(cache,user,auth);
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
    CUser* owner=g_UserMng.GetUser(dpidCache,dpidUser);
    if(outcome==3&&!committed&&!retired) {
        m_pkGroundLock.Enter();m_pkGround.RejectClaim(eventId,claimId);m_pkGroundLock.Leave();
        if(owner&&owner->m_idPlayer==entry.ownerId)FlushDeferredPkSave180(owner);
        return;
    }
    if((outcome!=1&&outcome!=2)||!committed||!retired)return;
    if(!owner||owner->m_idPlayer!=entry.ownerId||
       owner->m_idPlayer!=entry.claimantId) {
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
       ground->m_idHolder!=owner->m_idPlayer||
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
    owner->m_expRevision=revision;
    owner->m_expBaseline=(ULONGLONG)owner->m_nExp1;
    owner->Unlock(theLineFile);
    ground->GetWorld()->DeleteObj(ground);
    m_pkGroundLock.Enter();m_pkGround.Retire(eventId,entry.objectId);m_pkGroundLock.Leave();
    FlushDeferredPkSave180(owner);
}

void CDPDatabaseClient::RequestPkGroundRecovery180(CUser* owner,const BYTE* cursor)
{
    if(!PKDeathDropLedger156Ready()||!owner||!owner->GetWorld()||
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
    if(!PKDeathDropLedger156Ready()||!owner||
       owner->m_idPlayer!=ownerId||!owner->GetWorld())return;
    std::vector<PkGroundRecovery164::Row> rows;
    const __int64 now=(__int64)time(NULL)*1000;
    if(!PkGroundRecovery164::Read(ar,rows,now))return;
    for(size_t i=0;i<rows.size();++i) {
        const PkGroundRecovery164::Row& row=rows[i];
        if(row.ownerId!=ownerId||row.item.empty())continue;
        CWorld* world=g_WorldMng.GetWorld(row.worldId);
        if(!world)continue;
        m_pkGroundLock.Enter();
        PkGroundRegistry178::Entry existing;
        const BOOL reserved=!m_pkGround.Find(row.eventId,existing)&&
            m_pkGround.ReservePublication(row.eventId,row.ownerId);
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
        *(CItemElem*)ground->m_pItemBase=item;
        if(!ground->SetPkLedgerGroundEvent(row.eventId)) {
            delete ground;m_pkGroundLock.Enter();
            m_pkGround.CancelUnpublished(row.eventId);m_pkGroundLock.Leave();continue;
        }
        ground->m_idHolder=row.ownerId;
        const DWORD visual=PkGroundVisualItem181(row.itemId);
        if(!ground->SetIndex(D3DDEVICE,visual) || !ground->m_pModel)
            ground->SetIndex(D3DDEVICE,II_ARM_M_VAG_SUIT01);
        ground->SetPos(D3DXVECTOR3(row.x,row.y,row.z));
        ground->m_dwDropTime=timeGetTime();
        if(!ground->m_pModel) {
            delete ground;m_pkGroundLock.Enter();
            m_pkGround.CancelUnpublished(row.eventId);m_pkGroundLock.Leave();continue;
        }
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
