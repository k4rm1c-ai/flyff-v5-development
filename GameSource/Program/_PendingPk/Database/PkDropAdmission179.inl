// Compiled in DPDatabaseSrvr.cpp. SQL and World activation remain closed.
#include "PkInventoryCloneV1.h"
#include "PkClaimTerminalV1.h"
#include "../../_Common/WorldPositionV1.h"
// The PK snapshot is server-internal and includes its own current world ID.
// Ordinary CMover serialization includes position but not the world ID.
static BOOL ReadPkSaveSnapshotV1(CAr& ar,CMover& target,u_long expectedId,const char* expectedName
#ifdef __SSVRBANK
    ,BYTE expectedSlot
#endif
    )
{
    DWORD world=0;ar>>world;
    if(ar.IsOverrun()||world==0||world==NULL_ID)return FALSE;
    if(!ReadSaveSnapshot(ar,target,expectedId,expectedName
#ifdef __SSVRBANK
        ,expectedSlot
#endif
        ))return FALSE;
    if(!WorldPositionV1::ValidSaveLocation(world,target.m_vPos.x,target.m_vPos.y,target.m_vPos.z))return FALSE;
    target.m_dwWorldID=world;
    return TRUE;
}
// Caller holds the native cache lock. Support both cache layouts, and
// reject ambiguous owners instead of selecting an arbitrary stale mover.
static CMover* FindPkOwner179(DWORD player)
{
    if(!player||g_DbManager.m_retiredPlayerIds.count(player))return NULL;
    CMover* found=NULL;
#ifdef __S0105_ACCOUNT_CACHE
    ULONG2STRING::iterator name=g_DbManager.m_2AccountPtr.find(player);
    if(name==g_DbManager.m_2AccountPtr.end())return NULL;
    map<string,ACCOUNT_CACHE*>::iterator account=g_DbManager.m_2Account.find(name->second);
    if(account==g_DbManager.m_2Account.end()||!account->second)return NULL;
    for(int slot=0;slot<3;++slot)
    {
        CMover* mover=account->second->pMover[slot];
        if(mover&&mover->m_idPlayer==player){if(found)return NULL;found=mover;}
    }
#else
#ifdef __MEM_RELEASE1209
    for(auto& row:g_DbManager.m_2Mover)
    {
        CMover* mover=row.second;
        if(mover&&mover->m_idPlayer==player){if(found)return NULL;found=mover;}
    }
#else
    for(CMoverBucket* bucket=g_DbManager.m_2Mover.GetFirstActive();bucket;bucket=bucket->pNext)
    {
        CMover* mover=bucket->m_value;
        if(mover&&mover->m_idPlayer==player){if(found)return NULL;found=mover;}
    }
#endif
#endif
    return found;
}

static BOOL SamePkInventory179(CMover& cached,CMover& pending,
    const PkGroundWire161::Drop& request,const char*& rejection)
{
    rejection="drop_inventory_shape";
    if(!PkInventoryCloneV1::ValidMapping(cached.m_Inventory) ||
       !PkInventoryCloneV1::ValidMapping(pending.m_Inventory) ||
       request.slot>=cached.m_Inventory.m_dwItemMax ||
       pending.m_Inventory.m_dwItemMax!=cached.m_Inventory.m_dwItemMax ||
       pending.m_nExp1<cached.m_nExp1 || pending.m_nExp1<0 ||
       (ULONGLONG)pending.m_nExp1!=request.expAfter)return FALSE;
    CItemElem* source=cached.m_Inventory.GetAtId(request.slot);
    if(!source) {
        // The same immutable packet may be retried after its journal was
        // published and the cache already accepted the projection.
        CAr current,proposed;
        cached.m_Inventory.Serialize(current);
        pending.m_Inventory.Serialize(proposed);
        int nCurrent=0,nProposed=0;
        LPBYTE a=current.GetBuffer(&nCurrent),b=proposed.GetBuffer(&nProposed);
        rejection="drop_retry_inventory_diff";
        return !current.IsOverrun()&&!proposed.IsOverrun()&&a&&b&&nCurrent==nProposed&&!memcmp(a,b,nCurrent);
    }
    rejection="drop_slot_identity";
    if(source->m_dwItemId!=request.itemId ||
       source->m_dwSerialNumber!=request.itemSerial ||
       pending.m_Inventory.GetAtId(request.slot)!=NULL)return FALSE;
    rejection="drop_item_payload";
    CItemElem ground=*source;ground.m_bEquip=FALSE;
    CAr itemOut;ground.Serialize(itemOut);
    int itemSize=0;LPBYTE itemBytes=itemOut.GetBuffer(&itemSize);
    if(itemOut.IsOverrun() || !itemBytes || itemSize!=(int)request.item.size() ||
       memcmp(itemBytes,&request.item[0],itemSize))return FALSE;
    rejection="drop_socket_payload";
#ifdef __PIERCING_SM_TIME
    if(ground.m_piercingInfo.nPiercedSize!=request.socketCount)return FALSE;
    for(int i=0;i<request.socketCount;++i)
        if(ground.m_piercingInfo.adwItemId[i]!=request.cards[i])return FALSE;
#else
    if(request.socketCount)return FALSE;
#endif
    // Native Copy requires preallocated matching storage; a default
    // container has no slots. Preserve reverse metadata for empty slots
    // too, as the V15 Copy implementation does.
    rejection="drop_inventory_clone";
    CItemContainer<CItemElem> expected;
    expected.SetItemContainer(cached.m_Inventory.m_dwItemType,
        cached.m_Inventory.m_dwIndexNum,
        cached.m_Inventory.m_dwItemMax-cached.m_Inventory.m_dwIndexNum);
    if(!PkInventoryCloneV1::CopyExact(cached.m_Inventory,expected))return FALSE;
    rejection="drop_inventory_remove";
    if(!PkInventoryCloneV1::RemoveExact(expected,request.slot,request.itemId,request.itemSerial,
                                      MAX_HUMAN_PARTS,PARTS_RWEAPON,PARTS_LWEAPON))return FALSE;
    rejection="drop_inventory_wire";
    CAr left,right;expected.Serialize(left);pending.m_Inventory.Serialize(right);
    if(left.IsOverrun()||right.IsOverrun())return FALSE;
    int leftSize=0,rightSize=0;
    LPBYTE leftBytes=left.GetBuffer(&leftSize),rightBytes=right.GetBuffer(&rightSize);
    rejection="drop_inventory_diff";
    return leftBytes && rightBytes && leftSize==rightSize &&
           !memcmp(leftBytes,rightBytes,leftSize);
}

static BOOL ExactCommittedPk179(const PkGroundWire161::Drop& request)
{
    char event[37];BYTE payloadHash[32];
    if(!PkFvs2StageSql179::Guid(request.eventId,event) ||
       !SavePair179::HashBytes(request.item,payloadHash))return FALSE;
    std::ostringstream sql;sql.imbue(std::locale::classic());
    sql<<"SELECT CASE WHEN EXISTS(SELECT 1 FROM dbo.SAVE_IDEMPOTENCY_V2 s "
       <<"JOIN dbo.PK_GROUND_FVS2_V1 g ON g.owner_player_id=s.owner_player_id "
       <<"JOIN dbo.EXP_BOX_STATE_V1 x ON x.owner_player_id=s.owner_player_id "
       <<"WHERE s.save_id=0x"<<PkFvs2StageSql179::Hex(request.saveId,16)
       <<" AND s.owner_player_id="<<request.ownerId
       <<" AND s.revision="<<request.expectedRevision
       <<" AND g.event_id='"<<event<<"'"
       <<" AND g.owner_revision_before="<<request.expectedRevision
       <<" AND g.item_id="<<request.itemId
       <<" AND g.item_serial="<<request.itemSerial
       <<" AND g.payload_sha256=0x"<<PkFvs2StageSql179::Hex(payloadHash,32)
       <<" AND g.item_payload=0x"<<PkFvs2StageSql179::Hex(&request.item[0],request.item.size())
       <<" AND g.state IN (1,2) AND x.revision>="<<(request.expectedRevision+1)
       <<") THEN 1 ELSE 0 END AS ExactPk";
    const std::string text=sql.str();
    if(text.size()>65535)return FALSE;
    CQuery query;
    if(!query.Connect(3,DSN_NAME_CHARACTER01,DB_ADMIN_ID_CHARACTER01,
                      DB_ADMIN_PASS_CHARACTER01) || !query.Exec(text.c_str()) ||
       !query.Fetch())return FALSE;
    const BOOL exact=query.GetInt("ExactPk")==1 && query.DrainResults();
    if(!exact)return FALSE;
    const std::string pattern=std::string("PendingSavesV2\\*-")+
        PkFvs2StageSql179::Hex(request.saveId,16)+".fvs2";
    WIN32_FIND_DATAA data;HANDLE scan=FindFirstFileA(pattern.c_str(),&data);
    if(scan!=INVALID_HANDLE_VALUE){FindClose(scan);return FALSE;}
    return GetLastError()==ERROR_FILE_NOT_FOUND ||
           GetLastError()==ERROR_PATH_NOT_FOUND;
}

void CDPDatabaseSrvr::OnPkGroundDrop179(CAr& ar,DPID dpid,DPID dpidCache,
    DPID dpidUser,LPBYTE,u_long)
{
    PkGroundWire161::Drop request={0};
    const BOOL parsed=PkGroundWire161::Read(ar,request);
    BYTE noClaim[16]={0};
    if(!parsed || !PKDeathDropLedger156Ready() ||
       CObj::GetMethod()!=METHOD_NONE) {
        if(parsed)SendPkGroundResultV1(dpid,dpidCache,dpidUser,request.eventId,
            noClaim,UnifiedJournal176::PK_DROP,5,~0ULL,FALSE,FALSE);
        return;
    }
    CMclAutoLock deliveryLock(g_DbManager.m_csSaveDelivery);
    const SaveDeliveryV1::Binding binding={request.ownerId,request.sessionId,{dpid,dpidCache,dpidUser}};
    if(!g_DbManager.m_saveDelivery.CanUsePkRoute(binding,request.expectedRevision))return;
    BOOL published=FALSE;
    BOOL duplicateCommitted=FALSE;
    const char* rejection="owner_not_ready";
    {
    CMclAutoLock cacheLock(g_DbManager.m_AddRemoveLock);
    CMover* cached=FindPkOwner179(request.ownerId);
    if(cached && !g_DbManager.m_retiredPlayerIds.count(request.ownerId)) {
        CMclAutoLock moverLock(cached->m_AccessLock);
        CMover projected;
        CAr snapshot(&request.ownerSnapshot[0],(u_int)request.ownerSnapshot.size());
        const BOOL cacheProjected=cached->m_Inventory.GetAtId(request.slot)==NULL;
        rejection="drop_snapshot_decode";
        const BOOL decoded=ReadPkSaveSnapshotV1(snapshot,projected,cached->m_idPlayer,cached->m_szName
#ifdef __SSVRBANK
            ,cached->m_nSlot
#endif
            );
        const BOOL inventoryExact=decoded&&SamePkInventory179(*cached,projected,request,rejection);
        const BOOL expExact=inventoryExact&&(cacheProjected?request.expAfter==(ULONGLONG)cached->m_nExp1:
            request.expBefore==(ULONGLONG)cached->m_nExp1);
        if(inventoryExact&&!expExact)rejection="drop_exp_baseline";
        const BOOL ready=expExact&&!g_DbManager.m_pendingExpBoxTags.count(request.ownerId);
        if(expExact&&!ready)rejection="drop_pending_death_tag";
        if(ready) {
            if(cacheProjected) {
                rejection="committed_receipt_pending";
                duplicateCommitted=ExactCommittedPk179(request);
            } else {
            ExpBox125::SaveEnvelope envelope={0};
            envelope.magic=ExpBox125::SAVE_ENVELOPE_MAGIC;
            envelope.version=5;envelope.bytes=(uint16_t)sizeof(envelope);
            envelope.owner=request.ownerId;
            envelope.revision=request.expectedRevision;
            envelope.expBefore=request.expBefore;envelope.expAfter=request.expAfter;
            envelope.sessionId=request.sessionId;
            memcpy(envelope.saveId,request.saveId,16);
            PLAYER_SAVE_JOB* job=new PLAYER_SAVE_JOB;
            char query[65536];std::string stage;
            // Ground site belongs only to the ledger, never the saved mover.
            WriteLog("PK_DROP_POSITION_V1 owner=%u characterWorld=%u groundWorld=%u",
                request.ownerId,projected.m_dwWorldID,request.worldId);
            rejection="build_fenced_save";
                if(PkFvs2StageSql179::Drop(request,stage) &&
               g_DbManager.BuildFencedSave(&projected,envelope,*job) &&
               !job->hasExpBoxTag && !job->statements.empty()) {
                job->statements[0]=stage;
                job->fvs2Kind=UnifiedJournal176::PK_DROP;
                memcpy(job->pkEventId,request.eventId,16);
                job->routeServer=dpid;job->routeCache=dpidCache;job->routeUser=dpidUser;
                rejection="journal_publication";
                    published=g_DbManager.TryPublishImmutableSave(job);
                if(published) {
                    CAr replay(&request.ownerSnapshot[0],(u_int)request.ownerSnapshot.size());
                    if(!ReadPkSaveSnapshotV1(replay,*cached,request.ownerId,cached->m_szName
#ifdef __SSVRBANK
                        ,cached->m_nSlot
#endif
                        ))WriteLog("PK durable snapshot accepted but cache replay failed: owner=%u",
                            request.ownerId);
                }
            }
            if(!published)delete job;
            }
        }
    }
    }
    if(duplicateCommitted)SendPkGroundResultV1(dpid,dpidCache,dpidUser,
        request.eventId,noClaim,UnifiedJournal176::PK_DROP,2,
        request.expectedRevision+1,TRUE,TRUE);
    else if(!published) {
        // No inventory payload or account identifiers in diagnostics.
        static DWORD lastLog=0;const DWORD now=GetTickCount();
        if(!lastLog || DWORD(now-lastLog)>=30000) {
            lastLog=now?now:1;WriteLog("PK_DROP_RETRY_V2 reason=%s",rejection);
        }
        SendPkGroundResultV1(dpid,dpidCache,dpidUser,request.eventId,
            noClaim,UnifiedJournal176::PK_DROP,5,~0ULL,FALSE,FALSE);
    }
}

static BOOL SamePkClaimInventory180(CMover& cached,CMover& pending,
    const PkGroundWire161::Claim& request)
{
    if(!PkInventoryCloneV1::ValidShape(cached.m_Inventory) ||
       !PkInventoryCloneV1::ValidShape(pending.m_Inventory) ||
       cached.m_idPlayer!=request.claimantId||
       cached.m_Inventory.m_dwItemMax!=pending.m_Inventory.m_dwItemMax||
       cached.m_nExp1!=pending.m_nExp1)return FALSE;
    BYTE digest[32];
    if(!SavePair179::HashBytes(request.item,digest)||
       memcmp(digest,request.payloadSha256,32))return FALSE;
    CAr itemAr(const_cast<BYTE*>(&request.item[0]),(u_int)request.item.size());
    CItemElem ground;ground.Serialize(itemAr);
    if(itemAr.IsOverrun()||itemAr.GetRemaining()!=0||ground.m_bEquip||
       ground.m_nItemNum<=0||!ground.m_dwItemId)return FALSE;
    DWORD freeSlot=NULL_ID,freeIndex=NULL_ID;
    for(DWORD i=0;i<cached.m_Inventory.m_dwIndexNum;++i) {
        DWORD slot=cached.m_Inventory.m_apIndex[i];
        if(slot<cached.m_Inventory.m_dwItemMax&&
           cached.m_Inventory.m_apItem[slot].IsEmpty()) {
            freeSlot=slot;freeIndex=i;break;
        }
    }
    if(freeSlot==NULL_ID||freeIndex==NULL_ID)return FALSE;
    // Native Copy requires preallocated matching storage; a default
    // container has no slots. Preserve reverse metadata for empty slots
    // too, as the V15 Copy implementation does.
    CItemContainer<CItemElem> expected;
    expected.SetItemContainer(cached.m_Inventory.m_dwItemType,
        cached.m_Inventory.m_dwIndexNum,
        cached.m_Inventory.m_dwItemMax-cached.m_Inventory.m_dwIndexNum);
    if(!PkInventoryCloneV1::CopyExact(cached.m_Inventory,expected))return FALSE;
    ground.m_dwObjIndex=freeIndex;
    expected.m_apItem[freeSlot]=ground;
    expected.m_apItem[freeSlot].m_dwObjId=freeSlot;
    if(!PkInventoryCloneV1::ValidMapping(expected))return FALSE;
    CAr left,right;expected.Serialize(left);pending.m_Inventory.Serialize(right);
    if(left.IsOverrun()||right.IsOverrun())return FALSE;
    int leftSize=0,rightSize=0;
    LPBYTE a=left.GetBuffer(&leftSize),b=right.GetBuffer(&rightSize);
    return a&&b&&leftSize==rightSize&&!memcmp(a,b,leftSize);
}

static BOOL ExactPkClaimRow180(const PkGroundWire161::Claim& request,
                              BOOL committed)
{
    char event[37],claim[37];
    if(!PkFvs2StageSql179::Guid(request.eventId,event)||
       !PkFvs2StageSql179::Guid(request.claimId,claim))return FALSE;
    BYTE snapshotHash[32]={0};
    if(committed&&!SavePair179::HashBytes(request.recipientSnapshot,snapshotHash))
        return FALSE;
    CAr itemAr(const_cast<BYTE*>(&request.item[0]),(u_int)request.item.size());
    CItemElem item;item.Serialize(itemAr);
    const ItemProp* itemProp=prj.GetItemProp(item.m_dwItemId);
    if(itemAr.IsOverrun()||itemAr.GetRemaining()!=0||!itemProp||item.m_bEquip)
        return FALSE;
    const bool ownerOnly=itemProp->dwItemKind3==IK3_QUEST;
    std::ostringstream sql;sql.imbue(std::locale::classic());
    sql<<"SELECT CASE WHEN EXISTS(SELECT 1 FROM dbo.PK_GROUND_FVS2_V1 g ";
    if(committed)
        sql<<"JOIN dbo.SAVE_IDEMPOTENCY_V2 s ON s.owner_player_id=g.claimant_player_id "
           <<"JOIN dbo.EXP_BOX_STATE_V1 x ON x.owner_player_id=s.owner_player_id ";
    sql
       <<"WHERE g.event_id='"<<event<<"' AND g.item_id="<<item.m_dwItemId
       <<" AND g.payload_sha256=0x"<<PkFvs2StageSql179::Hex(request.payloadSha256,32)
       <<" AND g.item_payload=0x"<<PkFvs2StageSql179::Hex(&request.item[0],request.item.size());
    if(ownerOnly)sql<<" AND g.owner_player_id="<<request.claimantId;
    if(committed)sql<<" AND g.state=2 AND g.claim_id='"<<claim<<"'"
                    <<" AND g.claimant_player_id="<<request.claimantId
                    <<" AND g.claimant_revision_before="<<request.expectedRevision
                    <<" AND g.claim_snapshot_sha256=0x"
                    <<PkFvs2StageSql179::Hex(snapshotHash,32)
                    <<" AND s.save_id=0x"
                    <<PkFvs2StageSql179::Hex(request.claimId,16)
                    <<" AND s.revision="<<request.expectedRevision
                    <<" AND x.revision>="<<(request.expectedRevision+1);
    else sql<<" AND g.state=1 AND g.expires_utc>SYSUTCDATETIME()"
            <<" AND EXISTS(SELECT 1 FROM dbo.EXP_BOX_STATE_V1 x WHERE x.owner_player_id="
            <<request.claimantId<<" AND x.revision="<<request.expectedRevision<<")";
    sql<<") THEN 1 ELSE 0 END AS ExactPkClaim";
    const std::string text=sql.str();if(text.size()>65535)return FALSE;
    CQuery query;
    if(!query.Connect(3,DSN_NAME_CHARACTER01,DB_ADMIN_ID_CHARACTER01,
                      DB_ADMIN_PASS_CHARACTER01)||!query.Exec(text.c_str())||
       !query.Fetch())return FALSE;
    const BOOL exact=query.GetInt("ExactPkClaim")==1;
    if(!query.DrainResults()||!exact)return FALSE;
    if(!committed)return TRUE;
    const std::string pattern=std::string("PendingSavesV2\\*-")+
        PkFvs2StageSql179::Hex(request.claimId,16)+".fvs2";
    WIN32_FIND_DATAA data;HANDLE scan=FindFirstFileA(pattern.c_str(),&data);
    if(scan!=INVALID_HANDLE_VALUE){FindClose(scan);return FALSE;}
    const DWORD error=GetLastError();
    return error==ERROR_FILE_NOT_FOUND||error==ERROR_PATH_NOT_FOUND;
}

// Caller holds the authenticated delivery lock. Journal publication and
// retirement share this lock with the file proof, so absence cannot race a
// pending rename. A committed, ambiguous, or preserved-rejected claim is
// never cancelled by a retry or a shutdown deadline.
static PkClaimTerminalV1::Book g_pkClaimDeniedV1;
static BOOL ProveAndDenyUnadmittedPkClaimV1(const PkGroundWire161::Claim& request)
{
    CMclAutoLock publicationLock(g_DbManager.m_csJournalPublish);
    const DWORD attr=GetFileAttributesA("PendingSavesV2");
    if(attr==INVALID_FILE_ATTRIBUTES||!(attr&FILE_ATTRIBUTE_DIRECTORY)||
       (attr&FILE_ATTRIBUTE_REPARSE_POINT))return FALSE;
    const std::string pattern=std::string("PendingSavesV2\\*-")+
        PkFvs2StageSql179::Hex(request.claimId,16)+".fvs2*";
    WIN32_FIND_DATAA data;HANDLE scan=FindFirstFileA(pattern.c_str(),&data);
    if(scan!=INVALID_HANDLE_VALUE){FindClose(scan);return FALSE;}
    if(GetLastError()!=ERROR_FILE_NOT_FOUND)return FALSE;
    char claim[37];
    if(!PkFvs2StageSql179::Guid(request.claimId,claim))return FALSE;
    std::ostringstream sql;sql.imbue(std::locale::classic());
    sql<<"SELECT CASE WHEN NOT EXISTS(SELECT 1 FROM dbo.SAVE_IDEMPOTENCY_V2 WHERE save_id=0x"
       <<PkFvs2StageSql179::Hex(request.claimId,16)
       <<") THEN 1 ELSE 0 END AS NoReceipt,"
       <<"CASE WHEN NOT EXISTS(SELECT 1 FROM dbo.PK_GROUND_FVS2_V1 WHERE claim_id='"
       <<claim<<"') THEN 1 ELSE 0 END AS NoLedgerClaim,"
       <<"CASE WHEN EXISTS(SELECT 1 FROM dbo.EXP_BOX_STATE_V1 WHERE owner_player_id="
       <<request.claimantId<<" AND revision="<<request.expectedRevision
       <<") THEN 1 ELSE 0 END AS ExactRevision";
    CQuery query;
    if(!query.Connect(3,DSN_NAME_CHARACTER01,DB_ADMIN_ID_CHARACTER01,
                      DB_ADMIN_PASS_CHARACTER01)||!query.Exec(sql.str().c_str())||
       !query.Fetch())return FALSE;
    const bool noReceipt=query.GetInt("NoReceipt")==1;
    const bool noLedgerClaim=query.GetInt("NoLedgerClaim")==1;
    const bool exactRevision=query.GetInt("ExactRevision")==1;
    const bool complete=query.DrainResults()!=FALSE;
    const PkClaimTerminalV1::Evidence proof={true,complete,noReceipt,noLedgerClaim,exactRevision};
    // Fence duplicate in-flight packets before replying with terminal denial.
    // If evidence is missing or the bounded registry is full, keep retrying.
    return g_pkClaimDeniedV1.Remember(request.claimId,request.claimantId,
                                     request.expectedRevision,proof)?TRUE:FALSE;
}

void CDPDatabaseSrvr::OnPkGroundClaim180(CAr& ar,DPID dpid,DPID dpidCache,
    DPID dpidUser,LPBYTE,u_long)
{
    PkGroundWire161::Claim request={0};
    const BOOL parsed=PkGroundWire161::Read(ar,request);
    if(!parsed||!PKDeathDropLedger156Ready()||
       CObj::GetMethod()!=METHOD_NONE)return;
    CMclAutoLock deliveryLock(g_DbManager.m_csSaveDelivery);
    const SaveDeliveryV1::Binding binding={request.claimantId,request.sessionId,{dpid,dpidCache,dpidUser}};
    if(!g_DbManager.m_saveDelivery.CanUsePkRoute(binding,request.expectedRevision)) {
        static DWORD lastRouteLog=0;const DWORD now=GetTickCount();
        if(!lastRouteLog||DWORD(now-lastRouteLog)>=30000) {
            lastRouteLog=now?now:1;WriteLog("PK_CLAIM_RETRY_V2 reason=route_not_ready owner=%u",request.claimantId);
        }
        return;
    }
    if(g_pkClaimDeniedV1.Denied(request.claimId)) {
        SendPkGroundResultV1(dpid,dpidCache,dpidUser,request.eventId,request.claimId,
            UnifiedJournal176::PK_CLAIM,3,request.expectedRevision,FALSE,FALSE);
        return;
    }
    BOOL published=FALSE,duplicate=FALSE;
    const char* rejection="claim_owner_not_ready";
    {
    CMclAutoLock cacheLock(g_DbManager.m_AddRemoveLock);
    CMover* cached=FindPkOwner179(request.claimantId);
    if(cached&&!g_DbManager.m_retiredPlayerIds.count(request.claimantId)) {
        CMclAutoLock moverLock(cached->m_AccessLock);
        CMover projected;
        CAr snapshot(&request.recipientSnapshot[0],(u_int)request.recipientSnapshot.size());
        rejection="claim_snapshot_decode_or_pending_tag";
        if(ReadPkSaveSnapshotV1(snapshot,projected,cached->m_idPlayer,cached->m_szName
#ifdef __SSVRBANK
            ,cached->m_nSlot
#endif
            )&&!g_DbManager.m_pendingExpBoxTags.count(request.claimantId)) {
            // The cached projection may already be applied after a lost reply.
            // A duplicate is accepted only when the exact SQL claim exists.
            CAr cachedInv,projectedInv;
            cached->m_Inventory.Serialize(cachedInv);
            projected.m_Inventory.Serialize(projectedInv);
            int cachedSize=0,projectedSize=0;
            LPBYTE cachedBytes=cachedInv.GetBuffer(&cachedSize);
            LPBYTE projectedBytes=projectedInv.GetBuffer(&projectedSize);
            duplicate=cachedBytes&&projectedBytes&&cachedSize==projectedSize&&
                !memcmp(cachedBytes,projectedBytes,cachedSize)&&
                ExactPkClaimRow180(request,TRUE);
            rejection="claim_inventory_projection";
            const BOOL exactInventory=!duplicate&&SamePkClaimInventory180(*cached,projected,request);
            if(exactInventory)rejection="claim_ledger_or_revision";
            if(exactInventory&&ExactPkClaimRow180(request,FALSE)) {
                rejection="claim_fenced_save";
                ExpBox125::SaveEnvelope envelope={0};
                envelope.magic=ExpBox125::SAVE_ENVELOPE_MAGIC;
                envelope.version=5;envelope.bytes=(uint16_t)sizeof(envelope);
                envelope.owner=request.claimantId;
                envelope.revision=request.expectedRevision;
                envelope.expBefore=(ULONGLONG)cached->m_nExp1;
                envelope.expAfter=(ULONGLONG)projected.m_nExp1;
                envelope.sessionId=request.sessionId;
                memcpy(envelope.saveId,request.claimId,16);
                PLAYER_SAVE_JOB* job=new PLAYER_SAVE_JOB;
                std::string stage;
                if(PkFvs2StageSql179::Claim(request,stage)&&
                   g_DbManager.BuildFencedSave(&projected,envelope,*job)&&
                   !job->hasExpBoxTag&&!job->statements.empty()) {
                    job->statements[0]=stage;
                    job->fvs2Kind=UnifiedJournal176::PK_CLAIM;
                    memcpy(job->pkEventId,request.eventId,16);
                    memcpy(job->pkClaimId,request.claimId,16);
                    job->routeServer=dpid;job->routeCache=dpidCache;
                    job->routeUser=dpidUser;
                    rejection="claim_journal_publication";
                    published=g_DbManager.TryPublishImmutableSave(job);
                    if(published) {
                        CAr replay(&request.recipientSnapshot[0],
                                   (u_int)request.recipientSnapshot.size());
                        if(!ReadPkSaveSnapshotV1(replay,*cached,request.claimantId,
                                             cached->m_szName
#ifdef __SSVRBANK
                            ,cached->m_nSlot
#endif
                            ))WriteLog("PK claim journal accepted but cache replay failed: owner=%u",
                                request.claimantId);
                    }
                }
                if(!published)delete job;
            }
        }
    }
    }
    if(duplicate)SendPkGroundResultV1(dpid,dpidCache,dpidUser,
        request.eventId,request.claimId,UnifiedJournal176::PK_CLAIM,2,
        request.expectedRevision+1,TRUE,TRUE);
    else if(!published) {
        if(ProveAndDenyUnadmittedPkClaimV1(request)) {
            WriteLog("PK_CLAIM_TERMINAL_UNADMITTED_V1 owner=%u revision=%I64u reason=%s",
                request.claimantId,request.expectedRevision,rejection);
            SendPkGroundResultV1(dpid,dpidCache,dpidUser,request.eventId,request.claimId,
                UnifiedJournal176::PK_CLAIM,3,request.expectedRevision,FALSE,FALSE);
        } else {
            static DWORD lastLog=0;const DWORD now=GetTickCount();
            if(!lastLog||DWORD(now-lastLog)>=30000) {
                lastLog=now?now:1;WriteLog("PK_CLAIM_RETRY_V2 owner=%u reason=%s",request.claimantId,rejection);
            }
            SendPkGroundResultV1(dpid,dpidCache,dpidUser,request.eventId,request.claimId,
                UnifiedJournal176::PK_CLAIM,5,~0ULL,FALSE,FALSE);
        }
    }
}
