#include "StdAfx.h"
#include "defineText.h"
#include "ExpBoxExpiryV1.h"
#include "ExpBoxChannelV1.h"
#include "ExpBoxProtocol125.h"
#include "SaveId178.h"
#include "SaveDeliveryV1.h"
#include "ExpBoxJoin173.h"
#include "../_PendingPk/PKDeathDropGate156.h"
#include "DPSrvr.h"
#include "DPCoreClient.h"
#include "DPDatabaseClient.h"
#include "User.h"
#include "UpgradeInventoryV1.h"
#include "PetAibatt122.h"
#include "GroundPickupRights120.h"
#include "LooterPetBehaviorV1.h"
#include "../_PendingPk/World/PkWorldProjection179.h"
#include "../_PendingPk/World/PkWorldClaimProjection180.h"
#include "../_PendingPk/World/PkGroundRecovery164.h"
#include "WorldMng.h"
#include "MyTrace.h"
#include "misc.h"

#ifdef __SCHOOL0701
#include "eveschool.h"
#endif	// __SCHOOL0701

extern	CDPSrvr		g_DPSrvr;
extern	CUserMng	g_UserMng;
extern	CWorldMng	g_WorldMng;
extern	CMyTrace	g_MyTrace;
extern	CDPCoreClient	g_DPCoreClient;

#include "party.h"
extern	CPartyMng	g_PartyMng;
#ifdef __NEWGUILD
#include "guild.h"
extern	CGuildMng	g_GuildMng;
#endif	// __NEWGUILD


#ifdef __INFOCRITSECT_DEBUG__
#include "threadmng.h"
#endif	// __INFOCRITSECT_DEBUG__

extern	char	g_szDBAddr[16];

CDPDatabaseClient	g_dpDBClient;

#ifdef __DEADLOCK__
DWORD CDPDatabaseClient::m_dwCurrHdr	= 0;
#endif	// __DEADLOCK__

CDPDatabaseClient::CDPDatabaseClient()
{
	BEGIN_MSG;
	ON_MSG( PACKETTYPE_JOIN, &CDPDatabaseClient::OnJoin );
	ON_MSG( PACKETTYPE_SAVE_RECEIPT_V3, &CDPDatabaseClient::OnSaveReceiptV3 );
	ON_MSG( PACKETTYPE_SAVE_COMMIT_V3, &CDPDatabaseClient::OnSaveCommitV3 );
    ON_MSG(PACKETTYPE_SAVE_DELIVERY_RELEASE_V1,&CDPDatabaseClient::OnSaveDeliveryReleaseV1);
	ON_MSG( PACKETTYPE_EXP_BOX_CLAIM_RESULT_V1, &CDPDatabaseClient::OnExpBoxClaimResultV1 );
	ON_MSG( PACKETTYPE_PK_GROUND_DROP_RESULT_V1, &CDPDatabaseClient::OnPkGroundDropResult179 );
	ON_MSG( PACKETTYPE_PK_GROUND_CLAIM_RESULT_V1, &CDPDatabaseClient::OnPkGroundClaimResult180 );
	ON_MSG( PACKETTYPE_PK_GROUND_RECOVER_RESULT_V1, &CDPDatabaseClient::OnPkGroundRecoverResult180 );
	ON_MSG( PACKETTYPE_ALLPLAYERID, &CDPDatabaseClient::OnAllPlayerID );
	ON_MSG( PACKETTYPE_PLAYERID, &CDPDatabaseClient::OnPlayerID );
	ON_MSG( PACKETTYPE_REMOVEPLAYERID, &CDPDatabaseClient::OnRemovePlayerID );
#ifdef __NEWGUILD // SAI79
	ON_MSG( PACKETTYPE_GUILD_BANK, &CDPDatabaseClient::OnGuildBank );
#endif//__NEWGUILD
#if defined(__NEWGUILD) && defined(__H0621_GUILDRANK__)
	ON_MSG( PACKETTYPE_UPDATE_GUILD_RANKING_END, &CDPDatabaseClient::OnUpdateGuildRankingFinish );
#endif
#ifdef __GUILDQUEST0826
	ON_MSG( PACKETTYPE_QUERYGUILDQUEST, &CDPDatabaseClient::OnQueryGuildQuest );
#endif	// __GUILDQUEST0826
	ON_MSG( PACKETTYPE_BASEGAMESETTING, &CDPDatabaseClient::OnBaseGameSetting );
	ON_MSG( PACKETTYPE_MONSTERRESPAWNSETTING, &CDPDatabaseClient::OnMonsterRespawnSetting );
	ON_MSG( PACKETTYPE_MONSTERPROPGAMESETTING, &CDPDatabaseClient::OnMonsterPropSetting );
	ON_MSG( PACKETTYPE_GAMEMASTER_CHATTING, &CDPDatabaseClient::OnGMChat );
#ifdef __S0114_RELOADPRO
	ON_MSG( PACKETTYPE_RELOAD_PROJECT, &CDPDatabaseClient::OnReloadProject );
#endif // __S0114_RELOADPRO
}

CDPDatabaseClient::~CDPDatabaseClient()
{
}

void CDPDatabaseClient::SysMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID idFrom )
{
	switch( lpMsg->dwType )
	{
		case DPSYS_DESTROYPLAYERORGROUP:
			{
				break;
			}
		case DPSYS_SESSIONLOST:
			{
				break;
			}
	}
}

void CDPDatabaseClient::UserMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID idFrom )
{
    if(!lpMsg||dwMsgSize<sizeof(DPID)*2+sizeof(DWORD))return;
#ifdef __DEADLOCK__
	ADDERRORSEQ( 14, 0 );
#endif	// __DEADLOCK__

#ifdef __INFOCRITSECT_DEBUG__
	static	CThreadDesc	td( "CDPDatabaseClient" );
#endif	// __INFOCRITSECT_DEBUG__

	ADDERRORTICK( 2, false );

#ifdef __ALL_PROCESS_SERIALIZE041005
	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1 
#endif

#ifdef __DEADLOCK__
	ADDERRORSEQ( 14, -1 );
#endif	// __DEADLOCK__

#ifdef __EH
	DWORD dwHdr;
	try
	{
#endif	// __EH
	CAr ar( (LPBYTE)lpMsg + sizeof(DPID) + sizeof(DPID), dwMsgSize - ( sizeof(DPID) + sizeof(DPID) ) );
	GETTYPE( ar );
#ifdef __EH
	dwHdr	= dw;
#endif	// __EH

#ifdef __DEADLOCK__
	CDPDatabaseClient::m_dwCurrHdr	= dw;
	ADDERRORSEQ( 14, dw );
	ADDERRORSEQ( 11, dw );
#endif	// __DEADLOCK__

	void ( theClass::*pfn )( theParameters )	=	GetHandler( dw );
	
	if( pfn ) {
		( this->*( pfn ) )( ar, *(UNALIGNED LPDPID)lpMsg, *(UNALIGNED LPDPID)( (LPBYTE)lpMsg + sizeof(DPID) ) );
	}
	else {
//		TRACE( "Handler not found(%08x)\n",dw );
		Error( "Handler not found(%08x)\n",dw );
	}
#ifdef __EH
	}
	catch( ... )
	{
		WriteError( "%s %d, dw = %x", __FILE__, __LINE__, dwHdr );
	}
#endif	// __EH

#ifdef __DEADLOCK__
	CDPDatabaseClient::m_dwCurrHdr	= 0;
	ADDERRORSEQ( 14, -2 );
#endif	// __DEADLOCK__

#ifdef __ALL_PROCESS_SERIALIZE041005
	prj.m_AddRemoveLock.Leave( theLineFile );	// lock1 
#endif

#ifdef __DEADLOCK__
	ADDERRORSEQ( 14, -3 );
#endif	// __DEADLOCK__
	
	ADDERRORTICK( 2, true );
}

void CDPDatabaseClient::SaveConcurrentUserNumber( long nNum )
{
	BEFORESENDDUAL( ar, PACKETTYPE_SAVE_CONCURRENT_USER_NUMBER, DPID_UNKNOWN, DPID_UNKNOWN );
	WORD ServerNo = CCtrl::m_nPrjsCtrlID;
	ar << ServerNo << nNum;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPDatabaseClient::SaveConcurrentFieldUserNumber( char *szFieldName, long nNum )
{
	BEFORESENDDUAL( ar, PACKETTYPE_SAVE_CONCURRENT_FIELD_USER_NUMBER, DPID_UNKNOWN, DPID_UNKNOWN );
	ar.WriteString( szFieldName );
	ar << nNum;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPDatabaseClient::SavePlayer( CUser* pUser, DWORD dwWorldId, const D3DXVECTOR3 & vPos, BOOL bLogout,
    const ExpBox125::Tag* pExpBoxTag, const ExpBox125::SaveEnvelope* pSaveEnvelope, DWORD guildRejoinSlot, const GuildRenameTransactionV1::Intent* guildRename )
{
    chASSERT(IsValidObj(pUser));
    chASSERT(pUser->GetWorld());
    pUser->Lock(theLineFile);
    if(pUser->m_playerRenamePending){
        pUser->m_expDirty=TRUE;pUser->m_expDirtyWorld=dwWorldId;
        pUser->m_expDirtyPos=vPos;pUser->m_expDirtyLogout=bLogout||pUser->m_expLogoutPending;
        pUser->m_expRetryTick=GetTickCount()+1000;
        pUser->Unlock(theLineFile);return;
    }
    const bool explicitTag=pExpBoxTag!=NULL;
    const bool rejoin=guildRejoinSlot!=NULL_ID;
    const bool rename=guildRename!=NULL;
    GuildRenameTransactionV1::Request renameRequest={};
    GuildRenameTransactionV1::Inventory renameItem={};
    if(rejoin&&rename){pUser->Unlock(theLineFile);return;}
    if(rename){
        const auto& q=*guildRename;
        CItemElem* scroll=pUser->m_Inventory.GetAtId(q.slot);
        if(!GuildRenameTransactionV1::ItemRouteEnabled||explicitTag||pSaveEnvelope||bLogout||
            pUser->m_expDirtyLogout||pUser->m_expLogoutPending||!pUser->m_expStateReady||
            pUser->m_expStaleDiscard||pUser->m_expAwaitingReceipt||pUser->m_expAwaitingCommit||
            pUser->m_expFinalAckPending||pUser->m_expPendingClaim.active||
            pUser->m_expDeath.awaitingLoss||pUser->m_expDeath.resolved||
            pUser->m_expCommittedRevision!=pUser->m_expRevision||pUser->GuildScrollPending()||
            !q.guild||pUser->m_idGuild!=q.guild||pUser->IsDie()||pUser->IsFly()||pUser->m_pTrader||
            pUser->m_pVendor||pUser->m_fVending||pUser->m_bBank||pUser->m_bGuildBank||
            !pUser->m_pActMover||pUser->m_pActMover->IsActAttack()||
            HasPkReservation179(pUser->m_idPlayer)||HasPkClaim180(pUser->m_idPlayer)||
            !GuildRenameTransactionV1::OldName(q.previous)||!GuildRenameTransactionV1::NewName(q.desired)||
            GuildRenameTransactionV1::SameName(q.previous,q.desired)||
            !UpgradeInventoryV1::Usable(pUser->m_Inventory,scroll)||
            scroll->m_dwItemId!=GuildRenameTransactionV1::ScrollItem||scroll->m_dwSerialNumber!=q.serial){
            pUser->AddText("Guild Name Change requires an idle Guild Master and a usable scroll. No scroll consumed.");
            pUser->Unlock(theLineFile);return;
        }
        bool authorized=false;
        {
            CMclAutoLock guilds(g_GuildMng.m_AddRemoveLock);
            CGuild* guild=g_GuildMng.GetGuild(q.guild);
            CGuild* taken=g_GuildMng.GetGuild(q.desired);
            authorized=guild&&guild->IsMaster(pUser->m_idPlayer)&&!strcmp(guild->m_szGuild,q.previous)&&!taken;
        }
        if(!authorized){
            pUser->AddText("Guild name, authority or name availability changed. No scroll consumed.");
            pUser->Unlock(theLineFile);return;
        }
        renameRequest.owner=pUser->m_idPlayer;renameRequest.server=g_uKey%100;renameRequest.guild=q.guild;
        renameRequest.slot=q.slot;renameRequest.item=scroll->m_dwItemId;renameRequest.serial=q.serial;
        renameRequest.count=scroll->m_nItemNum;renameRequest.expectedRevision=pUser->m_expRevision;
        renameRequest.route={pUser->m_dwAuthKey,pUser->m_commandSession,pUser->m_commandRevision};
        memcpy(renameRequest.previous,q.previous,sizeof(q.previous));memcpy(renameRequest.desired,q.desired,sizeof(q.desired));
        renameItem={q.slot,scroll->m_dwItemId,scroll->m_dwSerialNumber,(DWORD)scroll->m_nItemNum,true,true,false};
    }
    GuildRejoinTransactionV1::Request rejoinRequest={};
    GuildRejoinTransactionV1::Inventory rejoinItem={};
    char rejoinNow[13]={};
    if(rejoin){
        CItemElem* scroll=pUser->m_Inventory.GetAtId(guildRejoinSlot);
        const CTime now=CTime::GetCurrentTime();
        if(!GuildRejoinTransactionV1::ItemRouteEnabled||explicitTag||pSaveEnvelope||bLogout||
            pUser->m_expDirtyLogout||pUser->m_expLogoutPending||!pUser->m_expStateReady||
            pUser->m_expStaleDiscard||pUser->m_expAwaitingReceipt||pUser->m_expAwaitingCommit||
            pUser->m_expFinalAckPending||pUser->m_expPendingClaim.active||
            pUser->m_expDeath.awaitingLoss||pUser->m_expDeath.resolved||
            pUser->m_expCommittedRevision!=pUser->m_expRevision||pUser->GuildScrollPending()||
            pUser->m_idGuild||pUser->IsDie()||pUser->IsFly()||pUser->m_pTrader||
            pUser->m_pVendor||pUser->m_fVending||pUser->m_bBank||pUser->m_bGuildBank||
            !pUser->m_pActMover||pUser->m_pActMover->IsActAttack()||
            HasPkReservation179(pUser->m_idPlayer)||HasPkClaim180(pUser->m_idPlayer)||
            pUser->m_tGuildMember<=now||!UpgradeInventoryV1::Usable(pUser->m_Inventory,scroll)||
            scroll->m_dwItemId!=GuildRejoinTransactionV1::ScrollItem){
            pUser->AddText("Guild Rejoin Scroll requires an active cooldown and an idle guildless character. No scroll consumed.");
            pUser->Unlock(theLineFile);return;
        }
        // Normal channels use keys 101/201/301: the final two digits
        // identify the realm. Database independently verifies its own index.
        rejoinRequest.server=g_uKey%100;
        rejoinRequest.owner=pUser->m_idPlayer;rejoinRequest.slot=guildRejoinSlot;
        rejoinRequest.item=scroll->m_dwItemId;rejoinRequest.serial=scroll->m_dwSerialNumber;
        rejoinRequest.count=scroll->m_nItemNum;
        rejoinRequest.expectedRevision=pUser->m_expRevision;
        rejoinRequest.saveNonce=pUser->m_expSaveNonce;
        rejoinRequest.route={pUser->m_dwAuthKey,pUser->m_commandSession,pUser->m_commandRevision};
        const CString expiry=pUser->m_tGuildMember.Format("%Y%m%d%H%M");
        const CString minute=now.Format("%Y%m%d%H%M");
        if(expiry.GetLength()!=12||minute.GetLength()!=12){pUser->Unlock(theLineFile);return;}
        memcpy(rejoinRequest.expiry,(LPCTSTR)expiry,12);memcpy(rejoinNow,(LPCTSTR)minute,12);
        rejoinItem={guildRejoinSlot,scroll->m_dwItemId,scroll->m_dwSerialNumber,
            (DWORD)scroll->m_nItemNum,true,true,false};
    }
    if(pUser->m_expFinalAckPending && !pUser->m_expDirty)
    {pUser->Unlock(theLineFile);return;}
    if((pUser->m_expDirty && pUser->m_expDirtyLogout)||pUser->m_expLogoutPending)bLogout=TRUE;
    if(bLogout)pUser->m_pkPickupIntent.Clear(); // no soft pickup may delay logout
    if(!explicitTag)
    {
        pUser->m_expDirty=TRUE;pUser->m_expDirtyWorld=dwWorldId;
        pUser->m_expDirtyPos=vPos;pUser->m_expDirtyLogout=bLogout;
        if(!pUser->m_expAwaitingReceipt&&!pUser->m_expAwaitingCommit&&!pUser->m_expFinalAckPending)
            pUser->m_expRetryTick=GetTickCount()+1000;
    }
    BOOL pkBlocksSave=FALSE;
    bool pkDeathBaseline=false;
    if(PKDeathDropLedger156Ready()) {
        pkDeathBaseline=!explicitTag&&HasPkReservation179(pUser->m_idPlayer)&&
            pUser->m_pkDeathBaseline.CanStage(pUser->m_expDeath.generation,
                pUser->m_expDeath.awaitingLoss,pUser->m_expDeath.resolved,pUser->IsDie()!=FALSE);
        const bool deathSaveAllowed=PkDeathDispatchV1::DeathSaveAllowed(pkDeathBaseline,
            pUser->m_expDeath.resolved,pUser->m_expDeathTaggedGeneration==pUser->m_expDeath.generation,
            explicitTag);
        {
            CMclAutoLock lock(m_pkReservationLock);
            pkBlocksSave=!m_pkReservations.AllowsSave(pUser->m_idPlayer,pUser->m_expSaveNonce,
                pUser->m_expDeath.generation,deathSaveAllowed);
        }
        if(HasPkClaim180(pUser->m_idPlayer))pkBlocksSave=TRUE;
    }
    if(pkBlocksSave) {
        pUser->m_expDirty=TRUE;pUser->m_expDirtyWorld=dwWorldId;
        pUser->m_expDirtyPos=vPos;pUser->m_expDirtyLogout=bLogout;
        pUser->Unlock(theLineFile);return;
    }
    pUser->m_dwTimeout4Save=SEC_SAVEPLAYER;
    if(!pUser->m_expStateReady)
    { pUser->Unlock(theLineFile); WriteLog("SavePlayerV3: EXP revision unavailable"); return; }
    if(pUser->m_expPendingClaim.active &&
       (!pExpBoxTag || pExpBoxTag->kind!=ExpBox125::CLAIM))
    {
        pUser->m_expDirty=TRUE; pUser->m_expDirtyWorld=dwWorldId;
        pUser->m_expDirtyPos=vPos; pUser->m_expDirtyLogout=bLogout;
        pUser->Unlock(theLineFile); return;
    }
    if(pUser->m_expAwaitingReceipt||pUser->m_expAwaitingCommit)
    {
        pUser->m_expDirty=TRUE;
        pUser->m_expDirtyWorld=dwWorldId;
        pUser->m_expDirtyPos=vPos;
        pUser->m_expDirtyLogout=bLogout;
        pUser->Unlock(theLineFile);
        return;
    }
    // Save unsaved earned EXP before the exact death loss, in journal order.
    const BOOL stageBeforeDeath=!pExpBoxTag && pUser->m_expDeath.resolved &&
        pUser->m_expDeathTaggedGeneration!=pUser->m_expDeath.generation &&
        pUser->m_expDeath.before!=pUser->m_expBaseline;
    const BOOL requestedLogout=bLogout;
    if(pExpBoxTag && pExpBoxTag->kind==ExpBox125::CLAIM)bLogout=FALSE;
    if(bLogout && PKDeathDropLedger156Ready() && HasPkReservation179(pUser->m_idPlayer))
        bLogout=FALSE;
    if(stageBeforeDeath)
    {
        const ExpBoxDeath170::Pending& death=pUser->m_expDeath;
        if(death.owner!=pUser->m_idPlayer || death.after!=(uint64_t)pUser->m_nExp1 ||
           death.before>0x7fffffffffffffffULL || death.levelAfter!=pUser->m_nLevel)
        { pUser->Unlock(theLineFile); WriteLog("SavePlayerV3: invalid pre-death EXP snapshot"); return; }
        bLogout=FALSE;
        WriteLog("EXP_BOX_SAVE_STAGE owner=%u rev=%I64u baseline=%I64u death_before=%I64u death_after=%I64u",
            pUser->m_idPlayer,pUser->m_expRevision,pUser->m_expBaseline,death.before,death.after);
    }
    ExpBox125::SaveEnvelope envelope;
    envelope.magic=ExpBox125::SAVE_ENVELOPE_MAGIC;
    envelope.version=5;
    envelope.bytes=(uint16_t)sizeof(envelope);
    envelope.owner=pUser->m_idPlayer;
    envelope.revision=pUser->m_expRevision;
    envelope.expBefore=pUser->m_expBaseline;
    envelope.expAfter=stageBeforeDeath ? pUser->m_expDeath.before : (uint64_t)pUser->m_nExp1;
    envelope.sessionId=(uint64_t)pUser->m_expSaveNonce;
    if(pUser->m_expFinalAckPending && pUser->m_expDirty)
    {memset(pUser->m_expSaveId,0,16);pUser->m_expFinalAckPending=FALSE;}
    if(!SaveId178::Has(pUser->m_expSaveId) && !SaveId178::Generate(pUser->m_expSaveId)) { pUser->Unlock(theLineFile); return; }
    memcpy(envelope.saveId,pUser->m_expSaveId,16);
    if(pUser->m_expCommitIds.size()>=64 && !pUser->m_expCommitIds.count(envelope.revision)) { pUser->Unlock(theLineFile); return; }
    SaveCommitId179 commitId; memcpy(commitId.bytes,envelope.saveId,16);
    if(pSaveEnvelope && memcmp(pSaveEnvelope,&envelope,sizeof(envelope))!=0)
    { pUser->Unlock(theLineFile); return; }
    if(!ExpBox125::Valid(envelope) ||
       !MonsterCollectionV1::Valid(pUser->m_collectionProgress,envelope.owner))
    {pUser->Unlock(theLineFile);return;}
    ExpBox125::Tag autoDeathTag;
    if(!stageBeforeDeath && !pExpBoxTag && pUser->m_expDeath.resolved &&
       pUser->m_expDeathTaggedGeneration!=pUser->m_expDeath.generation)
    {
        const ExpBoxDeath170::Pending& death=pUser->m_expDeath;
        uint64_t eventId=0;
        if(!ExpBoxDeath170::ReadyForSave(death,envelope.revision,eventId) ||
           death.owner!=envelope.owner || death.before!=envelope.expBefore ||
           death.after!=envelope.expAfter)
        {
            WriteLog("SavePlayerV3: death EXP snapshot mismatch for player %u; tagged save withheld",envelope.owner);
            pUser->Unlock(theLineFile); return;
        }
        autoDeathTag=ExpBox125::Make(ExpBox125::DEATH_LOSS,envelope.owner,eventId,envelope.revision,
            death.site.world,death.site.layer,death.site.x,death.site.y,death.site.z,
            death.amount,death.before,death.after,0,death.levelBefore,death.levelAfter,death.boundary,death.loss);
        pExpBoxTag=&autoDeathTag;
        WriteLog("EXP_BOX_SAVE_TAG owner=%u rev=%I64u event=%I64u amount=%I64u world=%u",
            envelope.owner,envelope.revision,eventId,death.amount,death.site.world);
    }
    ExpBox125::Tag expBoxCopy;
    if(pExpBoxTag)
    {
        expBoxCopy=*pExpBoxTag;
        if(!ExpBoxChannelV1::Valid(g_uKey) || !ExpBox125::Valid(expBoxCopy) || (expBoxCopy.kind!=ExpBox125::DEATH_LOSS && expBoxCopy.kind!=ExpBox125::CLAIM) ||
           expBoxCopy.owner!=envelope.owner || expBoxCopy.revision!=envelope.revision ||
           expBoxCopy.expBefore!=envelope.expBefore || expBoxCopy.expAfter!=envelope.expAfter)
        { pUser->Unlock(theLineFile); return; }
        if(expBoxCopy.kind==ExpBox125::CLAIM)
        {
            const ExpBoxJoin173::Row& box=pUser->m_expActiveBox;
            const ExpBoxClaim174::Pending& claim=pUser->m_expPendingClaim;
            if(!pUser->m_expSaveNonce || !claim.active || claim.sessionId!=pUser->m_expSaveNonce ||
               claim.revision!=envelope.revision || claim.event!=expBoxCopy.event ||
               !ExpBoxJoin173::Valid(box,envelope.owner,envelope.revision) || !box.hasBox ||
                !ExpBoxChannelV1::Same(pUser->m_expBoxChannelKey,g_uKey) ||
               box.event!=expBoxCopy.event || box.amount!=expBoxCopy.amount ||
               box.world!=expBoxCopy.world || box.layer!=expBoxCopy.layer ||
               box.x!=expBoxCopy.x || box.y!=expBoxCopy.y || box.z!=expBoxCopy.z ||
               expBoxCopy.levelBefore!=pUser->m_nLevel ||
               expBoxCopy.levelAfter!=pUser->m_nLevel)
            { pUser->Unlock(theLineFile); return; }
        }
    }
    if(rejoin){
        memcpy(rejoinRequest.operation,envelope.saveId,16);
        if(pExpBoxTag||bLogout||!GuildRejoinTransactionV1::CanPrepare(rejoinRequest,rejoinItem,
            rejoinRequest.route,true,!pUser->m_idGuild,true,true,false,rejoinRequest.expiry,rejoinNow)){
            pUser->AddText("Guild Rejoin Scroll could not be prepared. No scroll consumed.");
            pUser->Unlock(theLineFile);return;
        }
    }
    if(rename){
        memcpy(renameRequest.operation,envelope.saveId,16);
        if(pExpBoxTag||bLogout||!GuildRenameTransactionV1::CanPrepare(renameRequest,renameItem,
            renameRequest.route,true,true,true,true,false)){
            pUser->AddText("Guild Name Change could not be prepared. No scroll consumed.");
            pUser->Unlock(theLineFile);return;
        }
    }
    BEFORESENDDUAL(ar,(rename?PACKETTYPE_SAVE_PLAYER_GUILD_RENAME_V1:(rejoin?PACKETTYPE_SAVE_PLAYER_GUILD_REJOIN_V1:
        (pExpBoxTag ? PACKETTYPE_SAVE_PLAYER_EXPBOX_V3 : PACKETTYPE_SAVE_PLAYER_V3))),
        pUser->m_dpidCache,pUser->m_dpidUser);
#ifdef __NPP_050308
    ar << bLogout;
#endif
#ifdef __S0105_ACCOUNT_CACHE
    ar.WriteString(pUser->m_playAccount.lpszAccount);
    ar << ((CMover*)pUser)->m_nSlot;
#else
    ar.WriteString(pUser->GetName());
#endif
    ar << dwWorldId << vPos;
    CObj::LockMethod(METHOD_NONE,__LINE__,__FILE__);
    const EXPINTEGER liveExp=pUser->m_nExp1;
    const int liveLevel=pUser->m_nLevel;
    if(stageBeforeDeath) { pUser->m_nExp1=(EXPINTEGER)pUser->m_expDeath.before; pUser->m_nLevel=pUser->m_expDeath.levelBefore; }
    pUser->Serialize(ar);
    if(stageBeforeDeath) { pUser->m_nExp1=liveExp; pUser->m_nLevel=liveLevel; }
    pUser->m_playTaskBar.Serialize(ar);
    pUser->m_Messenger.Serialize(ar);
    pUser->m_Messenger.SetSave();
    if(pUser->m_pActMover->IsFly())
    {
        pUser->SetFlyTimeOff();
        ar << pUser->GetFlyTime();
        pUser->m_dwSaveFlyTime+=pUser->m_dwSendFlyTime;
        pUser->m_dwSendFlyTime=0;
        pUser->SetFlyTimeOn();
    }
    else
    {
        ar << pUser->GetFlyTime();
        pUser->m_dwSaveFlyTime+=pUser->m_dwSendFlyTime;
        pUser->m_dwSendFlyTime=0;
    }
    CObj::UnlockMethod(__LINE__,__FILE__);
    if(pExpBoxTag)
    {
        ar.Write(&expBoxCopy,sizeof(expBoxCopy));
        const DWORD channelKey=g_uKey;
        ar.Write(&channelKey,sizeof(channelKey));
    }
    if(rejoin){
        const auto tag=GuildRejoinTransactionV1::Tag(rejoinRequest);
        if(!GuildRejoinTransactionV1::Bound(tag,envelope,rejoinRequest.server)){
            pUser->Unlock(theLineFile);return;
        }
        ar.Write(&tag,sizeof(tag));
    }
    if(rename){
        const auto tag=GuildRenameTransactionV1::Tag(renameRequest,envelope.sessionId);
        if(!GuildRenameTransactionV1::Bound(tag,envelope,renameRequest.server)){
            pUser->Unlock(theLineFile);return;
        }
        ar.Write(&tag,sizeof(tag));
    }
    const MonsterCollectionV1::State collectionState=pUser->m_collectionProgress;
    ar.Write(&collectionState,sizeof(collectionState));
    ar.Write(&envelope,sizeof(envelope));
    LPBYTE raw=ar.GetBuffer(&nBufSize);
    if(pkDeathBaseline&&!pExpBoxTag&&!pUser->m_pkDeathBaseline.Arm(pUser->m_expDeath.generation,envelope.revision))
    {
        pUser->Unlock(theLineFile);return;
    }
    if(pkDeathBaseline&&!pExpBoxTag)
        WriteLog("PK_DEATH_BASELINE_SENT_V1 owner=%u generation=%I64u revision=%I64u",
            envelope.owner,pUser->m_expDeath.generation,envelope.revision);
    if(!rename&&!rejoin&&!bLogout&&!pExpBoxTag&&!stageBeforeDeath&&!pkDeathBaseline&&
       !pUser->m_expDeath.awaitingLoss&&!pUser->m_expDeath.resolved&&
       pUser->m_pkPickupIntent.Arm(pUser->m_expSaveNonce,envelope.revision,GetTickCount()))
        WriteLog("PK_PICKUP_BASELINE_SENT_V1 owner=%u revision=%I64u",envelope.owner,envelope.revision);
    if(rejoin){
        if(!raw||!nBufSize||ar.IsOverrun()||
            !pUser->m_guildRejoinReservation.Prepare(rejoinRequest,rejoinItem,rejoinRequest.route,
                true,!pUser->m_idGuild,true,true,false,rejoinRequest.expiry,rejoinNow)||
            !pUser->m_guildRejoinReservation.Submit()){
            pUser->m_guildRejoinReservation=GuildRejoinTransactionV1::Reservation();
            pUser->Unlock(theLineFile);return;
        }
        pUser->m_guildRejoinRequest=rejoinRequest;
        pUser->AddText("Processing Guild Rejoin Scroll...");
        WriteLog("GUILD_REJOIN_SAVE_SUBMITTED owner=%u revision=%I64u",envelope.owner,envelope.revision);
    }
    if(rename){
        if(!raw||!nBufSize||ar.IsOverrun()||
            !pUser->m_guildRenameReservation.Prepare(renameRequest,renameItem,renameRequest.route,
                true,true,true,true,false)||!pUser->m_guildRenameReservation.Submit()){
            pUser->m_guildRenameReservation=GuildRenameTransactionV1::Reservation();
            pUser->Unlock(theLineFile);return;
        }
        pUser->m_guildRenameRequest=renameRequest;
        pUser->AddText("Processing Guild Name Change...");
        WriteLog("GUILD_RENAME_SAVE_SUBMITTED owner=%u guild=%u revision=%I64u",envelope.owner,renameRequest.guild,envelope.revision);
    }
    pUser->m_expPendingPacket.assign(raw,raw+nBufSize);
    pUser->m_expFinalAckPending=FALSE;
    pUser->m_expPendingIsLogout=bLogout;
    if(!explicitTag)pUser->m_expDirty=FALSE;
    pUser->m_expCommitIds[envelope.revision]=commitId;
    pUser->m_collectionCommitStates[envelope.revision]=collectionState;
    pUser->m_expPendingRevision=envelope.revision;
    pUser->m_expPendingAfter=envelope.expAfter;
    pUser->m_expRetryTick=GetTickCount()+2000;
    pUser->m_expAwaitingReceipt=TRUE;
    if(stageBeforeDeath || (requestedLogout && !bLogout))
    {
        pUser->m_expDirty=TRUE;
        pUser->m_expDirtyWorld=dwWorldId;
        pUser->m_expDirtyPos=vPos;
        pUser->m_expDirtyLogout=requestedLogout;
    }
    if(pExpBoxTag && expBoxCopy.kind==ExpBox125::DEATH_LOSS)
    {
        pUser->m_expDeathTaggedGeneration=pUser->m_expDeath.generation;
        pUser->m_expDeathTaggedRevision=envelope.revision;
    }
    if(bLogout) pUser->m_expLogoutPending=TRUE;
    pUser->Unlock(theLineFile);
    if(pExpBoxTag && expBoxCopy.kind==ExpBox125::DEATH_LOSS)
        WriteLog("EXP_BOX_SAVE_SENT owner=%u rev=%I64u bytes=%u route=%u",envelope.owner,envelope.revision,nBufSize,(unsigned)DPID_SERVERPLAYER);
    Send(raw,nBufSize,DPID_SERVERPLAYER);
}

void CDPDatabaseClient::RetryPendingSave(CUser* pUser)
{
    if(!pUser) return;
    if(PKDeathDropLedger156Ready()) {
        std::vector<BYTE> claimPacket;
        m_pkGroundLock.Enter();
        m_pkGround.DueClaimPacket(pUser->m_idPlayer,GetTickCount(),claimPacket);
        m_pkGroundLock.Leave();
        if(!claimPacket.empty()) {
            Send(&claimPacket[0],(DWORD)claimPacket.size(),DPID_SERVERPLAYER);
            return;
        }
    }
    std::vector<BYTE> packet;
    pUser->Lock(theLineFile);
    const DWORD now=GetTickCount();
    if(pUser->m_expFinalAckPending&&!pUser->m_expDirty&&!pUser->m_expPendingClaim.active &&
       (LONG)(now-pUser->m_expRetryTick)>=0)
    {
        const DPID cache=pUser->m_expRetiredCache==DPID_UNKNOWN?pUser->m_dpidCache:pUser->m_expRetiredCache;
        const DPID route=pUser->m_expRetiredUser==DPID_UNKNOWN?pUser->m_dpidUser:pUser->m_expRetiredUser;
        // For a detached save, its original packet used UNKNOWN/UNKNOWN.
        // Release must carry the exact packet route, not a derived endpoint.
        DPID saveCache=cache,saveRoute=route;
        if(pUser->m_expPendingPacket.size()>=sizeof(DPID)*2)
        {
            memcpy(&saveCache,&pUser->m_expPendingPacket[0],sizeof(DPID));
            memcpy(&saveRoute,&pUser->m_expPendingPacket[sizeof(DPID)],sizeof(DPID));
        }
        pUser->m_expRetryTick=now+2000;
        pUser->Unlock(theLineFile);
        g_UserMng.TryRetireCommittedLogout(pUser,saveCache,saveRoute);return;
    }
    if(pUser->m_expStateReady && (pUser->m_expAwaitingReceipt||pUser->m_expAwaitingCommit||
       pUser->m_expPendingClaim.active) &&
       !pUser->m_expPendingPacket.empty() &&
       (LONG)(now-pUser->m_expRetryTick)>=0)
    {
        packet=pUser->m_expPendingPacket;
        pUser->m_expRetryTick=now+2000;
    }
    pUser->Unlock(theLineFile);
    if(!packet.empty()) { Send(&packet[0],(int)packet.size(),DPID_SERVERPLAYER); return; }
    if(PKDeathDropLedger156Ready()) {
        std::vector<BYTE> pkPacket;
        pUser->Lock(theLineFile);
        const bool early=pUser->m_pkDeathBaseline.CanStage(pUser->m_expDeath.generation,
            pUser->m_expDeath.awaitingLoss,pUser->m_expDeath.resolved,pUser->IsDie()!=FALSE);
        const bool deathSaveAllowed=PkDeathDispatchV1::DeathSaveAllowed(early,
            pUser->m_expDeath.resolved,pUser->m_expDeathTaggedGeneration==pUser->m_expDeath.generation,false);
        bool allowSave=false;
        {
            CMclAutoLock lock(m_pkReservationLock);
            m_pkReservations.DuePacket(pUser->m_idPlayer,GetTickCount(),pkPacket);
            allowSave=m_pkReservations.AllowsSave(pUser->m_idPlayer,pUser->m_expSaveNonce,
                pUser->m_expDeath.generation,deathSaveAllowed);
        }
        const BOOL claimHeld=HasPkClaim180(pUser->m_idPlayer);
        pUser->Unlock(theLineFile);
        if(!pkPacket.empty()) { Send(&pkPacket[0],(DWORD)pkPacket.size(),DPID_SERVERPLAYER);return; }
        if(!allowSave||claimHeld)return;
    }
    pUser->Lock(theLineFile);
    const BOOL flush=pUser->m_expStateReady&&pUser->m_expDirty&&!pUser->m_expAwaitingReceipt&&
        !pUser->m_expAwaitingCommit&&!pUser->m_expPendingClaim.active&&(LONG)(now-pUser->m_expRetryTick)>=0;
    const DWORD world=pUser->m_expDirtyWorld;const D3DXVECTOR3 pos=pUser->m_expDirtyPos;
    const BOOL logout=pUser->m_expDirtyLogout;
    pUser->Unlock(theLineFile);
    if(flush)SavePlayer(pUser,world,pos,logout);
}

BOOL CDPDatabaseClient::SendSaveDeliveryRelease(DPID cache,DPID route,DWORD owner,ULONGLONG session,
    ULONGLONG revision,ULONGLONG after,const BYTE* saveId,BYTE action)
{
    if(!owner||!session||action>1)return FALSE;
    BYTE id[16]={0};if(saveId)memcpy(id,saveId,16);
    BEFORESENDDUAL(out,PACKETTYPE_SAVE_DELIVERY_RELEASE_V1,cache,route);
    out << action << owner;
    out.Write(&session,sizeof(session));out.Write(&revision,sizeof(revision));out.Write(&after,sizeof(after));
    out.Write(id,16);
    LPBYTE buffer=out.GetBuffer(&nBufSize);return Send(buffer,nBufSize,DPID_SERVERPLAYER);
}

void CDPDatabaseClient::OnSaveDeliveryReleaseV1(CAr& ar,DPID cache,DPID user)
{
    BYTE action=0;DWORD owner=0;ULONGLONG session=0,revision=0,after=0;BYTE id[16]={0};
    ar >> action >> owner;ar.Read(&session,sizeof(session));ar.Read(&revision,sizeof(revision));
    ar.Read(&after,sizeof(after));ar.Read(id,16);
    if(ar.IsOverrun()||ar.GetRemaining()!=0||action!=1||!owner||!session||!SaveId178::Has(id))return;
    g_UserMng.ConfirmCommittedLogout(cache,user,owner,session,revision,after,id);
}

void CDPDatabaseClient::OnSaveReceiptV3(CAr& ar,DPID dpidCache,DPID dpidUser)
{
    DWORD owner=0; ULONGLONG revision=0,expAfter=0,sessionId=0; BOOL accepted=FALSE;
    ar >> owner;
    ar.Read(&revision,sizeof(revision)); ar.Read(&expAfter,sizeof(expAfter)); ar.Read(&sessionId,sizeof(sessionId)); ar >> accepted;
    BYTE saveId[16]={0}; ar.Read(saveId,sizeof(saveId));
    if(ar.IsOverrun() || ar.GetRemaining()!=0 || !owner || (accepted!=FALSE && accepted!=TRUE)) return;
    g_UserMng.HandleExpSaveReceipt(dpidCache,dpidUser,owner,revision,expAfter,sessionId,accepted,saveId);
}

static const BOOL g_expStaleDiscardEnabled172=FALSE; // paired session nonce and runtime QA pending
static const BOOL g_expClaimObjectEnabled174=TRUE; // owner-only object and session-bound claim path
void CDPDatabaseClient::OnExpBoxClaimResultV1(CAr& ar,DPID dpidCache,DPID dpidUser)
{
    ExpBoxClaim174::Result result;
    ar.Read(&result,sizeof(result));
    if(ar.IsOverrun() || ar.GetRemaining()!=0 || !ExpBoxClaim174::Valid(result))return;
    DPID kickCache=DPID_UNKNOWN,kickUser=DPID_UNKNOWN; DWORD kickAuth=0,kickAttachment=0;__int64 kickGeneration=0;
    {
    CMclAutoLock managerLock(g_UserMng.m_AddRemoveLock);
    if(!result.sessionId)return;
    CUser* user=g_UserMng.FindSaveResultUser(dpidCache,dpidUser,result.owner,result.sessionId);
    if(!user)return;
    user->Lock(theLineFile);
    const BOOL matching=!user->m_expAwaitingReceipt&&!user->m_expAwaitingCommit &&
        user->m_expCommittedRevision==result.committedRevision &&
        user->m_expRevision==result.committedRevision &&
        user->m_expPendingRevision==result.expectedRevision &&
        user->m_expPendingAfter==user->m_expClaimAfter &&
        !user->m_expPendingPacket.empty() && user->m_expPendingClaim.active &&
        user->m_expPendingClaim.event==result.event &&
        user->m_expPendingClaim.revision==result.expectedRevision &&
        user->m_expPendingClaim.sessionId==result.sessionId;
    const BOOL applied=g_expClaimObjectEnabled174 && matching &&
        ExpBoxClaim174::Apply(result,user->m_idPlayer,user->m_expSaveNonce,
                                  user->m_expPendingClaim,user->m_expActiveBox);
    BOOL syncBox=FALSE,flushDirty=FALSE; DWORD dirtyWorld=0;
    D3DXVECTOR3 dirtyPos(0,0,0); BOOL dirtyLogout=FALSE;
    if(applied && user->m_expStateReady && user->m_nExp1>=0 &&
       (uint64_t)user->m_nExp1==user->m_expClaimBefore &&
       user->m_expClaimAfter>=user->m_expClaimBefore)
    {
        const uint64_t recovered=user->m_expClaimAfter-user->m_expClaimBefore;
        user->m_nExp1=(EXPINTEGER)user->m_expClaimAfter;
        user->AddSetExperience(user->GetExp1(),user->GetExp2(),(WORD)user->m_nLevel);
        if(!user->m_expLogoutPending&&user->m_dpidCache!=DPID_UNKNOWN)
        {
            const EXPINTEGER levelMax=user->GetMaxExp1();
            CString notice;
            if(levelMax>0)
            {
                const double pct=100.0*(double)recovered/(double)levelMax;
                if(pct>0.0&&pct<0.01)notice="EXP Box recovered successfully! Restored <0.01% EXP.";
                else notice.Format("EXP Box recovered successfully! Restored %.2f%% EXP.",pct);
            }
            else notice="EXP Box recovered successfully!";
            // Exact credited amount remains in the authoritative audit log.
            user->AddText(notice);
            WriteLog("EXP_BOX_RECOVERY_NOTIFY_V1 owner=%u amount=%I64u revision=%I64u",
                result.owner,(ULONGLONG)recovered,result.committedRevision);
        }
        user->m_expCommittedRevision=result.committedRevision;
        user->m_expBoxDeadlineMs=0;
        user->m_expBoxChannelKey=0;
        syncBox=TRUE;
        flushDirty=user->m_expDirty; dirtyWorld=user->m_expDirtyWorld;
        dirtyPos=user->m_expDirtyPos; dirtyLogout=user->m_expDirtyLogout;
        user->m_expPendingPacket.clear();memset(user->m_expSaveId,0,16);
    }
    else if(matching && (applied || result.outcome==3))
    {
        // A stale or locally divergent claim must rejoin SQL without saving the projection.
        user->m_expStateReady=FALSE; user->m_expStaleDiscard=TRUE;
        kickCache=user->m_dpidCache;kickUser=user->m_dpidUser;kickAuth=user->m_dwAuthKey;kickGeneration=user->m_commandSession;kickAttachment=user->m_commandRevision;
    }
    if(matching) user->m_expClaimBefore=user->m_expClaimAfter=0;
    user->Unlock(theLineFile);
    if(syncBox){user->Lock(theLineFile);user->m_expBoxSyncPending=TRUE;user->Unlock(theLineFile);}
    if(flushDirty) g_dpDBClient.SavePlayer(user,dirtyWorld,dirtyPos,dirtyLogout);
    }
    if(kickCache!=DPID_UNKNOWN) g_DPSrvr.QueryDestroyPlayer(kickCache,kickUser,kickAuth,kickGeneration,kickAttachment);
}
void CDPDatabaseClient::OnSaveCommitV3(CAr& ar,DPID dpidCache,DPID dpidUser)
{
    DWORD owner=0,outcome=0; ULONGLONG revision=0,expAfter=0,sessionId=0;
    LONGLONG currentRevision=-1,currentExp=-1;
    ar >> owner; ar.Read(&revision,sizeof(revision)); ar.Read(&expAfter,sizeof(expAfter)); ar.Read(&sessionId,sizeof(sessionId)); ar >> outcome;
    ar.Read(&currentRevision,sizeof(currentRevision)); ar.Read(&currentExp,sizeof(currentExp));
    BYTE saveId[16]={0}; ar.Read(saveId,sizeof(saveId));
    ULONGLONG deathDeadline=0;ar.Read(&deathDeadline,sizeof(deathDeadline));
    BYTE guildRejoinOutcome=0;
    if(ar.GetRemaining()==sizeof(BYTE))ar >> guildRejoinOutcome;
    if(ar.IsOverrun() || ar.GetRemaining()!=0 || !owner || outcome<1 || outcome>3 ||
        (guildRejoinOutcome!=0&&guildRejoinOutcome!=1&&guildRejoinOutcome!=3)||
        (outcome==3&&guildRejoinOutcome)) return;
    DPID kickCache=DPID_UNKNOWN,kickUser=DPID_UNKNOWN;DWORD kickAuth=0,kickAttachment=0;__int64 kickGeneration=0;
    BOOL dispatchPkAfterDeath=FALSE,abortPkAfterStale=FALSE;
    {
    CMclAutoLock managerLock(g_UserMng.m_AddRemoveLock);
    if(!sessionId)return;
    CUser* user=g_UserMng.FindSaveResultUser(dpidCache,dpidUser,owner,sessionId);
    if(!user)return;
    user->Lock(theLineFile);
    BOOL syncExpBox=FALSE;
    const bool exact=user->m_expPendingRevision==revision&&user->m_expPendingAfter==expAfter&&
        !user->m_expPendingPacket.empty()&&!memcmp(user->m_expSaveId,saveId,16);
    const bool success=(outcome==1||outcome==2)&&revision<0x7fffffffffffffffULL&&
        currentRevision==(LONGLONG)(revision+1)&&currentExp==(LONGLONG)expAfter;
    if(exact&&success&&user->m_expFinalAckPending&&!user->m_expAwaitingReceipt&&!user->m_expAwaitingCommit&&
       user->m_expCommittedRevision==revision+1)
    {
        user->Unlock(theLineFile);
        g_UserMng.TryRetireCommittedLogout(user,dpidCache,dpidUser);return;
    }
    std::map<ULONGLONG,SaveCommitId179>::iterator commitId=user->m_expCommitIds.find(revision);
    if(!exact||(!user->m_expAwaitingReceipt&&!user->m_expAwaitingCommit)||
       commitId==user->m_expCommitIds.end()||memcmp(commitId->second.bytes,saveId,16)||(outcome!=3&&!success))
    {user->Unlock(theLineFile);return;}
    bool rejoinExact=false,rejoinDiverged=false;
    if((guildRejoinOutcome!=0)!= (success&&user->GuildScrollPending())){
        user->Unlock(theLineFile);return;
    }
    if(user->GuildRejoinPending()){
        const auto& q=user->m_guildRejoinRequest;
        rejoinExact=q.owner==owner&&q.saveNonce==sessionId&&q.expectedRevision==revision&&
            !memcmp(q.operation,saveId,16);
        if(!rejoinExact){
            user->Unlock(theLineFile);return;
        }
        const bool scrollCommitted=success&&guildRejoinOutcome==1;
        GuildRejoinTransactionV1::Receipt receipt={q,scrollCommitted?GuildRejoinTransactionV1::Committed:
            GuildRejoinTransactionV1::Rejected,scrollCommitted?revision+1:revision};
        auto& reservation=user->m_guildRejoinReservation;
        const WorldAttachmentV1::Identity route={user->m_dwAuthKey,user->m_commandSession,user->m_commandRevision};
        CItemElem* scroll=user->m_Inventory.GetAtId(q.slot);
        GuildRejoinTransactionV1::Inventory before={q.slot,scroll?scroll->m_dwItemId:0,
            scroll?scroll->m_dwSerialNumber:0,scroll?(DWORD)scroll->m_nItemNum:0,scroll!=NULL,
            UpgradeInventoryV1::Usable(user->m_Inventory,scroll),false};
        char expiry[13]={};CString current=user->m_tGuildMember.Format("%Y%m%d%H%M");
        if(current.GetLength()==12)memcpy(expiry,(LPCTSTR)current,12);
        if(!reservation.Accept(receipt,true))rejoinDiverged=true;
        else if(scrollCommitted){
            if(!reservation.CanApply(before,route,true,!user->m_idGuild,expiry))
                rejoinDiverged=true;
            else {
                user->UpdateItem(ITYPE_ITEM,(BYTE)q.slot,UI_NUM,q.count-1);
                scroll=user->m_Inventory.GetAtId(q.slot);
                GuildRejoinTransactionV1::Inventory after={q.slot,scroll?scroll->m_dwItemId:0,
                    scroll?scroll->m_dwSerialNumber:0,scroll?(DWORD)scroll->m_nItemNum:0,scroll!=NULL,
                    UpgradeInventoryV1::Usable(user->m_Inventory,scroll),false};
                user->m_tGuildMember=CTime(2000,1,1,0,0,0);
                if(!reservation.CompleteApplied(after,route,true,true))rejoinDiverged=true;
                else if(!user->m_expLogoutPending){
                    user->AddText("Guild rejoin cooldown removed. You can join or create a guild again.");
                    WriteLog("GUILD_REJOIN_WORLD_APPLIED owner=%u revision=%I64u",owner,revision+1);
                }
            }
        } else {
            if(!reservation.CompleteRejected(before,route,true))rejoinDiverged=true;
            if(!user->m_expLogoutPending)user->AddText(success?
                "Guild Rejoin Scroll not needed or cooldown changed. No scroll consumed.":
                "Guild Rejoin save conflict. Reconnect to reload your character safely.");
        }
        if(!rejoinDiverged&&!reservation.BlocksOwnerSave()){
            user->m_guildRejoinReservation=GuildRejoinTransactionV1::Reservation();
            user->m_guildRejoinRequest=GuildRejoinTransactionV1::Request();
        }
    }
    if(user->GuildRenamePending()){
        const auto& q=user->m_guildRenameRequest;
        rejoinExact=q.owner==owner&&q.expectedRevision==revision&&!memcmp(q.operation,saveId,16);
        if(!rejoinExact){user->Unlock(theLineFile);return;}
        const bool consumed=success&&guildRejoinOutcome==1;
        GuildRenameTransactionV1::Receipt receipt={q,consumed?GuildRenameTransactionV1::Committed:
            GuildRenameTransactionV1::Rejected,consumed?revision+1:revision};
        auto& reservation=user->m_guildRenameReservation;
        const WorldAttachmentV1::Identity route={user->m_dwAuthKey,user->m_commandSession,user->m_commandRevision};
        CItemElem* scroll=user->m_Inventory.GetAtId(q.slot);
        GuildRenameTransactionV1::Inventory before={q.slot,scroll?scroll->m_dwItemId:0,
            scroll?scroll->m_dwSerialNumber:0,scroll?(DWORD)scroll->m_nItemNum:0,scroll!=NULL,
            UpgradeInventoryV1::Usable(user->m_Inventory,scroll),false};
        if(!reservation.Accept(receipt,true))rejoinDiverged=true;
        else if(consumed){
            if(!reservation.CanApply(before,route,true))rejoinDiverged=true;
            else {
                user->UpdateItem(ITYPE_ITEM,(BYTE)q.slot,UI_NUM,q.count-1);
                scroll=user->m_Inventory.GetAtId(q.slot);
                GuildRenameTransactionV1::Inventory after={q.slot,scroll?scroll->m_dwItemId:0,
                    scroll?scroll->m_dwSerialNumber:0,scroll?(DWORD)scroll->m_nItemNum:0,scroll!=NULL,
                    UpgradeInventoryV1::Usable(user->m_Inventory,scroll),false};
                if(!reservation.CompleteApplied(after,route,true))rejoinDiverged=true;
                else if(!user->m_expLogoutPending){
                    user->AddText("Guild Name Change committed.");
                    WriteLog("GUILD_RENAME_WORLD_APPLIED owner=%u guild=%u revision=%I64u",owner,q.guild,revision+1);
                }
            }
        } else {
            if(!reservation.CompleteRejected(before,route,true))rejoinDiverged=true;
            if(!user->m_expLogoutPending)user->AddText(success?
                "Guild rename declined: name or authority changed. No scroll consumed.":
                "Guild rename save conflict. Reconnect to reload your character safely.");
        }
        if(!rejoinDiverged&&!reservation.BlocksOwnerSave()){
            user->m_guildRenameReservation=GuildRenameTransactionV1::Reservation();
            user->m_guildRenameRequest=GuildRenameTransactionV1::Request();
        }
    }
    const bool pkBaselineExact=user->m_pkDeathBaseline.Take(user->m_expDeath.generation,revision);
    if(user->m_pkPickupIntent.Finish(sessionId,revision,success,GetTickCount()))
        WriteLog("PK_PICKUP_BASELINE_READY_V1 owner=%u revision=%I64u",owner,revision+1);
    if(success)
    {
        user->m_expAwaitingReceipt=user->m_expAwaitingCommit=FALSE;
        user->m_expRevision=revision+1;user->m_expBaseline=expAfter;
        user->m_expCommittedRevision=revision+1;
        user->m_expFinalAckPending=user->m_expPendingIsLogout;
        if(!user->m_expPendingClaim.active&&!user->m_expFinalAckPending)
        {user->m_expPendingPacket.clear();memset(user->m_expSaveId,0,16);}
        user->m_expCommitIds.erase(commitId);
    }
    BOOL collectionUnlocked=FALSE,collectionChanged=FALSE;
    std::map<ULONGLONG,MonsterCollectionV1::State>::iterator collection=
        user->m_collectionCommitStates.find(revision);
    if(collection!=user->m_collectionCommitStates.end())
    {
        if((outcome==1 || outcome==2) &&
            MonsterCollectionV1::Monotonic(user->m_collectionCommitted,collection->second))
        {
            collectionUnlocked=!user->m_collectionCommitted.unlocked && collection->second.unlocked;
            collectionChanged=memcmp(&user->m_collectionCommitted,&collection->second,sizeof(collection->second))!=0;
            user->m_collectionCommitted=collection->second;
        }
        user->m_collectionCommitStates.erase(collection);
    }
    if((outcome==1 || outcome==2) && revision+1>user->m_expCommittedRevision)
        user->m_expCommittedRevision=revision+1;
    if((outcome==1 || outcome==2) && !user->m_expPendingClaim.active &&
       user->m_expActiveBox.hasBox && user->m_expActiveBox.stateRevision==revision &&
       ExpBoxJoin173::Valid(user->m_expActiveBox,owner,revision))
        user->m_expActiveBox.stateRevision=revision+1;
    if((outcome==1 || outcome==2) && user->m_expDeathTaggedGeneration &&
       user->m_expDeathTaggedGeneration==user->m_expDeath.generation &&
       user->m_expDeathTaggedRevision==revision)
    {
        const ExpBoxDeath170::Pending& death=user->m_expDeath;
        WriteLog("EXP_BOX_DEATH_COMMIT owner=%u event=%I64u amount=%I64u deadline=%I64u now=%I64u channel=%u site=%u current=%u",
            owner,revision+1,death.amount,deathDeadline,ExpBoxExpiryV1::UtcNowMs(),g_uKey,death.site.world,
            user->GetWorld()?user->GetWorld()->GetID():0);
        ExpBoxJoin173::Row row=ExpBoxJoin173::Empty(owner,revision+1);
        if(death.amount && ExpBoxChannelV1::Valid(g_uKey) && ExpBoxExpiryV1::Active(deathDeadline,ExpBoxExpiryV1::UtcNowMs()))
        {
            row.hasBox=1; row.event=revision+1; row.world=death.site.world;
            row.layer=death.site.layer; row.x=death.site.x; row.y=death.site.y;
            row.z=death.site.z; row.amount=death.amount;
        }
        if(ExpBoxJoin173::Valid(row,owner,revision+1))
        {
            user->m_expActiveBox=row;
            user->m_expBoxDeadlineMs=row.hasBox?deathDeadline:0;
            user->m_expBoxChannelKey=row.hasBox?g_uKey:0;
            syncExpBox=TRUE;
            user->m_expBoxSyncPending=TRUE;
        }
        dispatchPkAfterDeath=TRUE;
        ExpBoxDeath170::Retire(user->m_expDeath);
        user->m_expDeathTaggedGeneration=0; user->m_expDeathTaggedRevision=0;
    }
    else if(outcome==3)
    {
        // Equal EXP cannot rebase inventory/bank. A matching session nonce
        // must be echoed by DB before automatic discard is enabled.
        abortPkAfterStale=TRUE;
        user->m_expStateReady=FALSE;
        user->m_expAwaitingReceipt=user->m_expAwaitingCommit=FALSE;
        if(!user->m_expLogoutPending && !g_UserMng.m_expPendingDeletes.count(owner) &&
           (g_expStaleDiscardEnabled172 || rejoinExact || (user->m_expPendingClaim.active &&
            user->m_expPendingClaim.revision==revision)) && !user->m_expStaleDiscard){
            user->m_expStaleDiscard=TRUE;
            kickCache=user->m_dpidCache;kickUser=user->m_dpidUser;kickAuth=user->m_dwAuthKey;kickGeneration=user->m_commandSession;kickAttachment=user->m_commandRevision;
        }
        WriteLog("SavePlayerV3: player %u stale at requested revision %I64u; SQL revision %I64d EXP %I64d; saves halted",
            owner,revision,currentRevision,currentExp);
    }
    if(PkDeathDispatchV1::DispatchAfterBaseline(pkBaselineExact,success,
        user->m_expDeath.awaitingLoss,user->m_expDeath.resolved,user->IsDie()!=FALSE,
        user->m_expLogoutPending!=FALSE,user->m_nExp1>=0&&
        (ULONGLONG)user->m_nExp1==expAfter)&&HasPkReservation179(owner))
    {
        dispatchPkAfterDeath=TRUE;
        WriteLog("PK_DEATH_BASELINE_COMMITTED_V1 owner=%u revision=%I64u",owner,revision+1);
    }
    else if(pkBaselineExact&&success&&user->m_expDeath.awaitingLoss&&
            HasPkReservation179(owner))
        user->m_dwTimeout4Save=1;
    if(rejoinDiverged){
        // SQL is authoritative; do not save a conflicting local projection.
        user->m_expStateReady=FALSE;
        if(!user->m_expLogoutPending&&!g_UserMng.m_expPendingDeletes.count(owner)){
            user->m_expStaleDiscard=TRUE;
            kickCache=user->m_dpidCache;kickUser=user->m_dpidUser;kickAuth=user->m_dwAuthKey;
            kickGeneration=user->m_commandSession;kickAttachment=user->m_commandRevision;
        }
        WriteLog("GUILD_REJOIN_LOCAL_RELOAD_REQUIRED owner=%u",owner);
    }
    const BOOL flushDirty=success&&user->m_expStateReady&&!rejoinDiverged&&user->m_expDirty&&!user->m_expPendingClaim.active;
    const DWORD dirtyWorld=user->m_expDirtyWorld;const D3DXVECTOR3 dirtyPos=user->m_expDirtyPos;
    const BOOL dirtyLogout=user->m_expDirtyLogout;
    user->Unlock(theLineFile);
    const BOOL handlePkDeath=dispatchPkAfterDeath && PKDeathDropLedger156Ready() &&
        user->m_expStateReady && user->m_expRevision==revision+1 && user->m_expBaseline==expAfter;
    if(handlePkDeath)DispatchRemainingPkDrops179(user);
    if(abortPkAfterStale && PKDeathDropLedger156Ready()) {
        m_pkReservationLock.Enter();
        const BOOL held=m_pkReservations.CancelUnsent(owner)>0;
        m_pkReservationLock.Leave();
        if(held)ForcePkRejoin180(user);
    }
    // World object publication is deferred to the serialized notification tick.
    if(collectionChanged && g_UserMng.GetUser(dpidCache,dpidUser)==user)
        user->PublishCollectionStatus(TRUE);
    if(collectionUnlocked)
    {
        WriteLog("MONSTER_COLLECTION_AIBATT_UNLOCKED owner=%u revision=%I64u",owner,revision+1);
        if(g_UserMng.GetUser(dpidCache,dpidUser)==user)
            user->AddText("Baby Aibatt collection entitlement unlocked. Use /collection summon.");
    }
    if(flushDirty&&!handlePkDeath)SavePlayer(user,dirtyWorld,dirtyPos,dirtyLogout);
    if(success)g_UserMng.TryRetireCommittedLogout(user,dpidCache,dpidUser);
    }
    if(kickCache!=DPID_UNKNOWN)g_DPSrvr.QueryDestroyPlayer(kickCache,kickUser,kickAuth,kickGeneration,kickAttachment);
}
void CDPDatabaseClient::SendLogConnect( CUser* pUser )
{
	BEFORESENDDUAL( ar, PACKETTYPE_LOG_PLAY_CONNECT, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << pUser->GetWorld()->GetID();	// world id
	ar.Write( &pUser->m_playAccount.m_stLogin, sizeof(SYSTEMTIME) );
	ar.WriteString( pUser->m_playAccount.lpAddr );	// ip

#ifdef __SSVRBANK
	DWORD dwSeed = pUser->GetGold() + pUser->m_dwGoldBank[pUser->m_nSlot];
#else // __SSVRBANK
	DWORD dwSeed = pUser->GetGold() + pUser->m_dwGoldBank;
#endif // __SSVRBANK
	ar << dwSeed;	// seed
	ar << pUser->m_idPlayer;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPDatabaseClient::OnJoin( CAr & ar, DPID dpidCache, DPID dpidUser )
{
	u_long nth;
	DWORD dwWorldID, dwIndex;
	DWORD dwSavePlayerTime = 0;
	DWORD dwSaveFlyTime = 0;
	int nMaximumLevel = 0;

	OutputDebugString( "WORLDSERVER.EXE\t// PACKETTYPE_JOIN" );
//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
//	CMclAutoLock	Lock2( g_UserMng.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1
	g_UserMng.m_AddRemoveLock.Enter( theLineFile );	// lock2

    DWORD dwAuthKey=0,joinOwner=0;ULONGLONG saveNonce=0;
    ar >> dwAuthKey;ar.Read(&saveNonce,sizeof(saveNonce));ar >> joinOwner;
    CUser* pUser=g_UserMng.GetUser(dpidCache,dpidUser);
    if(ar.IsOverrun()||!joinOwner||!saveNonce||!pUser||
       pUser->m_dwAuthKey!=dwAuthKey||pUser->m_expSaveNonce!=saveNonce||pUser->m_expJoinOwner!=joinOwner)
    {
        if(!ar.IsOverrun()&&joinOwner&&saveNonce)
            SendSaveDeliveryRelease(dpidCache,dpidUser,joinOwner,saveNonce,0,0,NULL,0);
        g_UserMng.m_AddRemoveLock.Leave(theLineFile);
        prj.m_AddRemoveLock.Leave(theLineFile);return;
    }
    if(!pUser->GetWorld())
    {
		char lpAddrtmp[16];

#ifdef __ON_ERROR
		int nOnError	= 0;
		try
		{
#endif	// __ON_ERROR

		memcpy( lpAddrtmp, pUser->m_playAccount.lpAddr, 16 );
		ar >> pUser->m_playAccount;
		memcpy( pUser->m_playAccount.lpAddr, lpAddrtmp, 16 );
//		chASSERT( *pUser->m_playAccount.lpszAccount );

		ar >> dwWorldID;
		ar >> dwIndex;

#ifdef __ON_ERROR
		nOnError	= 1;
#endif	// __ON_ERROR

		pUser->SetIndex( NULL, dwIndex, FALSE );
		CObj::LockMethod( METHOD_NONE, __LINE__, __FILE__ );
		pUser->Serialize( ar );

#ifdef __11_MONTH_JOB_PRO
		if( pUser->GetLevel() > MAX_LEVEL )
		{
			WriteError( "MAX_LEVE//%s//%d", pUser->GetName(), pUser->GetLevel() );
			pUser->m_nLevel	= MAX_LEVEL;
			pUser->m_nMaximumLevel = MAX_LEVEL;
		}
#endif // __11_MONTH_JOB_PRO

#ifndef __X0823		
		// 일단 버프스킬 저장은 완성된게 아니므로 로딩해도 걍 다 클리어 시킨다,.
		memset( pUser->m_SkillState.m_aSkillInfluence, 0, sizeof(pUser->m_SkillState.m_aSkillInfluence) );
#endif // not x0823
		
		CObj::UnlockMethod( __LINE__, __FILE__);
		pUser->SetAngle( 0.0f );	// 각도 초기화, 임시 코드이므로 원인을 분석하여 수정하도록 하자.
        // Use the saved world's actual bounds, as in V15/V21. Change
        // world and coordinates together only when the location is invalid.
        {
            CWorld* savedWorld=g_WorldMng.GetWorld(dwWorldID);
            if(!savedWorld||!savedWorld->VecInWorld(pUser->GetPos()))
            {
                WriteLog("LOGIN_POSITION_FALLBACK_V1 owner=%u world=%u",pUser->m_idPlayer,dwWorldID);
                dwWorldID=1;
                pUser->SetPos(D3DXVECTOR3(6971.984f,100.0f,3336.884f));
            }
        }

#ifdef __GUILDQUEST0826
		CGuildQuestProcessor* pProcessor	= CGuildQuestProcessor::GetInstance();
		int nId	= pProcessor->PtInQuestRect( pUser->GetPos() );
		if( nId > -1 )
		{
			PGUILDQUESTELEM pElem	= pProcessor->GetGuildQuest( nId );
			if( !pElem || pElem->idGuild != pUser->m_idGuild )
			{
				CWorld* pWorld	= g_WorldMng.GetWorld( dwWorldID );
				if( pWorld )
				{
					PRegionElem pRgnElem	= NULL;
#ifdef __NPP_050308
					if( pUser->IsChaotic() )
						pRgnElem	= g_WorldMng.GetNearRevivalPosChao( pWorld->GetID(), pUser->GetPos() );
					else
#endif // __NPP_050308
					{

						if( pWorld->GetID() != pWorld->m_dwIdWorldRevival && pWorld->m_dwIdWorldRevival != 0 )
							pRgnElem	= g_WorldMng.GetRevivalPos( pWorld->m_dwIdWorldRevival, pWorld->m_szKeyRevival );
						if( !pRgnElem )	// Find near revival pos
							pRgnElem	= g_WorldMng.GetNearRevivalPos( pWorld->GetID(), pUser->GetPos() );
					}

					if( pRgnElem )
					{
                        CWorld* revivalWorld=g_WorldMng.GetWorld(pRgnElem->m_dwWorldId);
                        if(revivalWorld&&revivalWorld->VecInWorld(pRgnElem->m_vPos))
                        {
                            dwWorldID=pRgnElem->m_dwWorldId;
                            pUser->SetPos(pRgnElem->m_vPos);
                        }
					}
				}
			}
		}
#endif	// __GUILDQUEST0826
		
		pUser->m_nDuel = pUser->m_idDuelParty = 0;

#ifdef __ON_ERROR
		nOnError	= 2;
#endif	// __ON_ERROR

		pUser->m_playTaskBar.Serialize( ar );

#ifdef __ON_ERROR
		nOnError	= 3;
#endif	// __ON_ERROR

		pUser->m_Messenger.Serialize( ar );

#ifdef __ON_ERROR
		nOnError	= 4;
#endif	// __ON_ERROR
		ar.ReadString( pUser->m_szPartyName,sizeof(pUser->m_szPartyName) );
		ar.ReadString( pUser->m_szBankPass,sizeof(pUser->m_szBankPass) );
		ar >> dwSavePlayerTime;
		pUser->SetPlayerTime( dwSavePlayerTime );

		ar >> dwSaveFlyTime;
		pUser->SetSaveFlyTime( dwSaveFlyTime );

		ar >> nMaximumLevel;
		pUser->m_nMaximumLevel = nMaximumLevel;

		// 쪽지를 읽어들인다.
		short nTagCount;
		ar >> nTagCount;

		if(ar.IsOverrun() || nTagCount<0 || nTagCount>MAX_TAGS) {
#ifdef __BUGFIX_ROLLBACK1207
			g_DPSrvr.QueryDestroyPlayer(dpidCache,dpidUser,pUser->m_dwAuthKey,pUser->m_commandSession,pUser->m_commandRevision);
#endif
			g_UserMng.RemoveUser(dpidCache,dpidUser,FALSE);
			g_UserMng.m_AddRemoveLock.Leave(theLineFile);
			prj.m_AddRemoveLock.Leave(theLineFile);
			return;
		}
		TAG_ENTRY tags[MAX_TAGS];
		for( short i=0; i<nTagCount; ++i )
		{
			ar >> tags[i].idFrom;					// 누구에게서 
			ar >> tags[i].dwDate;					// 언제 
			ar.ReadString( tags[i].szString,sizeof(tags[i].szString) );		// 쪽지 내용 
		}

#ifdef __ADDNEWGUILD
		char GuildMemberTime[15] = {0,};
		ar.ReadString( GuildMemberTime );

		char cYear[5] = {0,};
		char cMonth[3] = {0,};
		char cDay[3] = {0,};
		char cHour[3] = {0,};
		char cMin[3] = {0,};
		
		strncpy(cYear, GuildMemberTime, 4);
		strncpy(cMonth, GuildMemberTime + 4, 2 );
		strncpy(cDay, GuildMemberTime + 6, 2 );
		strncpy(cHour, GuildMemberTime + 8, 2 );
		strncpy(cMin, GuildMemberTime + 10, 2 );
		
		CTime tGuildMember( atoi(cYear), atoi(cMonth), atoi(cDay), atoi(cHour), atoi(cMin), 0 );
		pUser->m_tGuildMember = tGuildMember;
#endif // __ADDNEWGUILD

        __int64 expRevision=0,expValue=0;
        ExpBoxJoin173::Row expJoinBox;
        ULONGLONG expJoinDeadline=0;
        DWORD expJoinChannel=0;
        MonsterCollectionV1::State collectionJoin=MonsterCollectionV1::Empty(0);
        if(ar.GetRemaining()!=sizeof(expRevision)+sizeof(expValue)+sizeof(expJoinBox)+sizeof(expJoinDeadline)+sizeof(expJoinChannel)+sizeof(collectionJoin))
        {
#ifdef __BUGFIX_ROLLBACK1207
            g_DPSrvr.QueryDestroyPlayer(dpidCache,dpidUser,pUser->m_dwAuthKey,pUser->m_commandSession,pUser->m_commandRevision);
#endif
            g_UserMng.RemoveUser(dpidCache,dpidUser,FALSE);
            g_UserMng.m_AddRemoveLock.Leave(theLineFile);
            prj.m_AddRemoveLock.Leave(theLineFile);
            return;
        }
        ar.Read(&expRevision,sizeof(expRevision)); ar.Read(&expValue,sizeof(expValue)); ar.Read(&expJoinBox,sizeof(expJoinBox)); ar.Read(&expJoinDeadline,sizeof(expJoinDeadline)); ar.Read(&expJoinChannel,sizeof(expJoinChannel)); ar.Read(&collectionJoin,sizeof(collectionJoin));
        if(ar.IsOverrun() || pUser->m_idPlayer!=joinOwner || expRevision<0 || expValue<0 || expValue!=(__int64)pUser->m_nExp1 || !ExpBoxJoin173::Valid(expJoinBox,pUser->m_idPlayer,(uint64_t)expRevision) ||
            (expJoinBox.hasBox ? (expJoinDeadline==0 || !ExpBoxChannelV1::Valid(expJoinChannel)) : (expJoinDeadline!=0 || expJoinChannel!=0)) ||
             !MonsterCollectionV1::Valid(collectionJoin,pUser->m_idPlayer))
        {
#ifdef __BUGFIX_ROLLBACK1207
            g_DPSrvr.QueryDestroyPlayer(dpidCache,dpidUser,pUser->m_dwAuthKey,pUser->m_commandSession,pUser->m_commandRevision);
#endif
            g_UserMng.RemoveUser(dpidCache,dpidUser,FALSE);
            g_UserMng.m_AddRemoveLock.Leave(theLineFile);
            prj.m_AddRemoveLock.Leave(theLineFile);
            return;
        }
        pUser->m_expRevision=(ULONGLONG)expRevision;
        pUser->m_expBaseline=(ULONGLONG)expValue;
        pUser->m_expCommittedRevision=(ULONGLONG)expRevision;
        pUser->m_expActiveBox=expJoinBox; // staging only; box object is not spawned
        pUser->m_expBoxDeadlineMs=expJoinDeadline;
        pUser->m_expBoxChannelKey=expJoinChannel;
        pUser->m_collectionProgress=pUser->m_collectionCommitted=collectionJoin;
        pUser->m_expStateReady=TRUE;

#ifdef __ON_ERROR
		nOnError	= 5;
#endif	// __ON_ERROR

		pUser->m_pActMover->ClearState();
//		pUser->m_pActMover->UpdateState();
		pUser->RedoEquip( FALSE );

		if( pUser->m_nHitPoint == 0 )
			pUser->m_nHitPoint	= pUser->GetMaxHitPoint();

#ifdef __NEWATTACK0922
		pUser->SetHitPoint( pUser->GetHitPoint() );			// max넘은 경우를 대비한다.
		pUser->SetManaPoint( pUser->GetManaPoint() );		// max넘은 경우를 대비한다.
		pUser->SetFatiguePoint( pUser->GetFatiguePoint() ); // max넘은 경우를 대비한다.
#endif // __NEWATTACK0922

		pUser->SetId( NULL_ID );

		if( prj.GetUserByID( pUser->m_idPlayer ) )
		{
			WriteLog( "OnJoin(): an ocular spectrum %d", pUser->m_idPlayer );
#ifdef __BUGFIX_ROLLBACK1207
            g_DPSrvr.QueryDestroyPlayer(dpidCache,dpidUser,pUser->m_dwAuthKey,pUser->m_commandSession,pUser->m_commandRevision);
#endif
            g_UserMng.RemoveUser(dpidCache,dpidUser,FALSE);
			g_UserMng.m_AddRemoveLock.Leave( theLineFile );	// unlock2
			prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
			return;
		}

#ifdef __ON_ERROR
		nOnError	= 6;
#endif	// __ON_ERROR

#ifdef __VERIFYITEMPROP1110
		int nSize	= pUser->m_Inventory.GetMax();
		CItemElem* pItemElem;
		ItemProp* pItemProp;
		int j = 0;
	for( j = 0; j < nSize; j++ )
		{
			pItemElem	= pUser->m_Inventory.GetAtId( j );
			if( pItemElem )
			{
				pItemProp	= pItemElem->GetProp();
				if( !pItemProp || pItemProp->dwItemKind3 == IK3_VIRTUAL )
				{
					WriteError( "ITEMPROP//0//%s//%d", pUser->GetName(), pItemElem->m_dwItemId );
					pUser->m_Inventory.RemoveAtId( j );
					continue;
				}
				if( pItemElem->m_nItemNum <= 0 )
				{
					WriteError( "ITEMNUM//0//%s//%d", pUser->GetName(), pItemElem->m_nItemNum );
					pUser->m_Inventory.RemoveAtId( j );
				}
			}
		}
#endif	// __VERIFYITEMPROP1110

#ifdef __ON_ERROR
		nOnError	= 7;
#endif	// __ON_ERROR

#ifdef __SCHOOL0701
		if( g_eLocal.GetState( EVE_SCHOOL ) )
		{
#ifndef __THAILAND__
			int i = 0;
for( i = 0 ; i < ( MAX_JOB_SKILL + MAX_EXPERT_SKILL ) ; ++i )
			{
				pUser->m_aJobSkill[ i ].dwLevel = 1;
				pUser->m_aJobSkill[ i ].dwExp = 0;
			}
#endif	// __THAILAND__

			CEveSchool* pEveSchool	= CEveSchool::GetInstance();

#ifdef __SE0722
			if( pUser->m_dwAuthorization < AUTH_GAMEMASTER )
				pUser->SetMode( ALL_MODE );
#endif	// __SE0722

			if( g_eLocal.GetState( EVE_SCHOOL_BATTLE ) == SBS_READY )
			{
				pEveSchool->m_pSchoolMng->m_AddRemoveLock.Enter( theLineFile );
				CGuild* pSchool	= pEveSchool->m_pSchoolMng->GetGuild( pUser->m_idGuild );
				if( pSchool )
				{
					pUser->SetPos( pEveSchool->GetPos( pSchool->m_idGuild ) );	// POS
					pUser->SetNotMode( OBSERVE_MODE );	// Not observe mode
				}
				else
				{
					if( pUser->m_dwAuthorization < AUTH_GAMEMASTER )
					{
#ifdef __SE0722
//						pUser->SetMode( OBSERVE_MODE );		// Observe mode
						pUser->SetPos( pEveSchool->GetPos() );	// POS
#else	// __SE0722
						pUser->SetMode( OBSERVE_MODE );		// Observe mode
						pUser->SetPos( pEveSchool->GetPos() );	// POS
#endif	// __SE0722
					}
				}
				pEveSchool->m_pSchoolMng->m_AddRemoveLock.Leave( theLineFile );
			}
			else
			{
				if( pUser->m_dwAuthorization < AUTH_GAMEMASTER )
				{
					pUser->SetMode( OBSERVE_MODE );		// Observe mode
					pUser->SetPos( pEveSchool->GetPos() );	// POS
				}
			}
		}
#endif	// __SCHOOL0701

		if(ar.IsOverrun() || !g_UserMng.AddPlayer(pUser,dwWorldID)) {
#ifdef __BUGFIX_ROLLBACK1207
			g_DPSrvr.QueryDestroyPlayer(dpidCache,dpidUser,pUser->m_dwAuthKey,pUser->m_commandSession,pUser->m_commandRevision);
#endif
			g_UserMng.RemoveUser(dpidCache,dpidUser,FALSE);
			g_UserMng.m_AddRemoveLock.Leave(theLineFile);
			prj.m_AddRemoveLock.Leave(theLineFile);
			return;
		}

		pUser->AddTag( nTagCount, tags );	// 클라이언트에게 쪽지를 보낸다.

#ifdef __ON_ERROR
		nOnError	= 8;
#endif	// __ON_ERROR

		if( pUser->m_dwAuthorization >= AUTH_GAMEMASTER )
			g_DPCoreClient.SendAddOperatorID( pUser->m_idPlayer );
		
#ifdef __NEWGUILD
		if( pUser->m_idGuild != 0 )
		{
			g_GuildMng.m_AddRemoveLock.Enter( theLineFile );
			CGuild* pGuild	= g_GuildMng.GetGuild( pUser->m_idGuild );
			if( !pGuild || !pGuild->IsMember( pUser->m_idPlayer ) )
				pUser->m_idGuild	= 0;
			g_GuildMng.m_AddRemoveLock.Leave( theLineFile );
		}
#endif	// __NEWGUILD

#ifdef __ON_ERROR
		nOnError	= 9;
#endif	// __ON_ERROR

//		CMclAutoLock	Lock2( g_PartyMng.m_AddRemoveLock );	// 12/23
		g_PartyMng.m_AddRemoveLock.Enter( theLineFile );

		CParty* pParty	= g_PartyMng.GetParty( pUser->m_idparty );
		if( pParty && pParty->IsMember( pUser->m_idPlayer ) )
		{
			pUser->AddPartyMember( pParty );
			if( pParty->m_idDuelParty )		// 듀얼중인 파티였다면.
			{
				pUser->m_nDuel = 2;			// 듀얼상태를 세팅
				pUser->m_idDuelParty = pParty->m_idDuelParty;
			}
		}
		else
		{
			pUser->m_idparty	= 0;
		}

		g_PartyMng.m_AddRemoveLock.Leave( theLineFile );
		
		pUser->AddSMModeAll();
		
		pUser->AddGameSetting();
#ifdef __S1108_BACK_END_SYSTEM
		pUser->AddMonsterProp();
#endif // __S1108_BACK_END_SYSTEM

#ifdef __ON_ERROR
		}
		catch( ... )
		{
			WriteLog( "OnJoin(): %s, %d", pUser->GetName(), nOnError );
		}
#endif	// __ON_ERROR
	}
	else {
//		User not found
	}

	// 카오면 막기 일단 클라에서만 
	// DestroyPlayer( CUser* pUser );

	g_UserMng.m_AddRemoveLock.Leave( theLineFile );	// unlock2
	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
    if(PKDeathDropLedger156Ready())
        RequestPkGroundRecovery180(g_UserMng.GetUser(dpidCache,dpidUser));
}

void CDPDatabaseClient::OnAllPlayerID( CAr & ar, DPID, DPID )
{
//	CHAR lpszPlayer[36]	= { 0, };
	CHAR lpszPlayer[256]	= { 0, };
	u_long uSize, idPlayer;

	DWORD dwTickCount	= GetTickCount();

	ar >> uSize; 
	for( u_long i = 0; i < uSize; i++ )
	{
		ar >> idPlayer;
		ar.ReadString( lpszPlayer );
		prj.SetPlayerID( idPlayer, lpszPlayer );
	}	
}

void CDPDatabaseClient::OnBaseGameSetting( CAr & ar, DPID, DPID )
{
#ifdef __S1108_BACK_END_SYSTEM
	BOOL bBaseGameSetting = FALSE;
	BOOL bFirst = FALSE;
	ar >> bFirst;
	ar >> bBaseGameSetting;
	if( bBaseGameSetting )
	{
		ar >> prj.m_fMonsterExpRate	>> prj.m_fGoldDropRate >> prj.m_fItemDropRate >> prj.m_fMonsterHitRate;
		ar >> prj.m_fShopCost >> prj.m_fMonsterRebirthRate >> prj.m_fMonsterHitpointRate >> prj.m_fMonsterAggressiveRate >> prj.m_fMonsterRespawnRate;
	}

	g_UserMng.AddGameRate( prj.m_fMonsterExpRate, GAME_RATE_MONSTEREXP );
	g_UserMng.AddGameRate( prj.m_fGoldDropRate, GAME_RATE_GOLDDROP );
	g_UserMng.AddGameRate( prj.m_fItemDropRate, GAME_RATE_ITEMDROP );	
	g_UserMng.AddGameRate( prj.m_fMonsterHitRate, GAME_RATE_MONSTERHIT );
	g_UserMng.AddGameRate( prj.m_fShopCost, GAME_RATE_SHOPCOST );
	g_UserMng.AddGameRate( prj.m_fMonsterRebirthRate, GAME_RATE_REBIRTH );
	g_UserMng.AddGameRate( prj.m_fMonsterHitpointRate, GAME_RATE_HITPOINT );
	g_UserMng.AddGameRate( prj.m_fMonsterAggressiveRate, GAME_RATE_AGGRESSIVE );
	g_UserMng.AddGameRate( prj.m_fMonsterRespawnRate, GAME_RATE_RESPAWN );	

	if( bFirst )
	{
		g_WorldMng.m_AddRemoveLock.Enter( theLineFile );	// lock1
		CWorld* pWorld;
		pWorld	= g_WorldMng.GetFirstActive();
		while( pWorld )
		{
			pWorld->LoadRegion();
			pWorld	= pWorld->nextptr;
		}
		g_WorldMng.m_AddRemoveLock.Leave( theLineFile );	// unlock1
	}
#endif // __S1108_BACK_END_SYSTEM
}

void CDPDatabaseClient::OnMonsterRespawnSetting( CAr & ar, DPID, DPID )
{
#ifdef __S1108_BACK_END_SYSTEM
	char szMonsterName[32];
	D3DXVECTOR3	vPos;
	int		nAddIndex;
	int		nQuantity;
	int		nAggressive;
	int		nRange;
	int		nTime;

	int nMonsterRespawnSize;
	ar >> nMonsterRespawnSize;
	int i = 0;
	for( i = 0 ; i < nMonsterRespawnSize ; ++i )
	{
		ar >> nAddIndex;
		ar.ReadString( szMonsterName );
		ar >> vPos;
		ar >> nQuantity;
		ar >> nAggressive;
		ar >> nRange;
		ar >> nTime;

		MoverProp* pMoverProp	= NULL;
		pMoverProp	= prj.GetMoverProp( szMonsterName );
		
		if( pMoverProp )
		{
			g_WorldMng.m_AddRemoveLock.Enter( theLineFile );	// lock1

			CWorld* pWorld	= g_WorldMng.GetWorld( WI_WORLD_MADRIGAL );
			
			if( pWorld == NULL )
			{
				g_WorldMng.m_AddRemoveLock.Leave( theLineFile );	// lock1
				return;
			}
			
			CRespawnInfo ri;
			ri.m_dwType = OT_MOVER;
			ri.m_dwIndex = pMoverProp->dwID;
			ri.m_nMaxcb = nQuantity;
			ri.m_nMaxAttackNum = nAggressive;
			if( pMoverProp->dwFlying != 0 )
				ri.m_vPos = vPos;
			ri.m_rect.left = vPos.x - nRange;
			ri.m_rect.right = vPos.x + nRange;
			ri.m_rect.top = vPos.z - nRange;
			ri.m_rect.bottom = vPos.z + nRange;
			ri.m_uTime = nTime;
			ri.m_nGMIndex = nAddIndex;
			
			pWorld->m_respawner.Add( ri, TRUE );
			g_WorldMng.m_AddRemoveLock.Leave( theLineFile );	// unlock1
		}
	} 

	int nRemoveSize;
	int nRemoveIndex;
	ar >> nRemoveSize;
	for( i = 0 ; i < nRemoveSize ; ++ i )
	{
		ar >> nRemoveIndex;
		g_WorldMng.m_AddRemoveLock.Enter( theLineFile );	// lock1
		
		CWorld* pWorld	= g_WorldMng.GetWorld( WI_WORLD_MADRIGAL );
		
		if( pWorld == NULL )
		{
			g_WorldMng.m_AddRemoveLock.Leave( theLineFile );	// lock1
			return;
		}
		pWorld->m_respawner.Remove( nRemoveIndex, TRUE );
		g_WorldMng.m_AddRemoveLock.Leave( theLineFile );	// unlock1
	}
#endif // __S1108_BACK_END_SYSTEM
}

void CDPDatabaseClient::OnMonsterPropSetting( CAr & ar, DPID, DPID )
{
#ifdef __S1108_BACK_END_SYSTEM
	char	szMonsterName[32];
	int		nHitPoint;
	int		nAttackPower;
	int		nDefence;
	int		nExp;
	int		nItemDrop;
	int		nPenya;

	int		nMonsterPropSize;

	prj.m_nAddMonsterPropSize = 0;
	prj.m_nRemoveMonsterPropSize = 0;

	ar >> nMonsterPropSize;
	int i = 0;
	for( i = 0 ; i < nMonsterPropSize ; ++i )
	{
		ar.ReadString( szMonsterName );
		ar >> nHitPoint;
		ar >> nAttackPower;
		ar >> nDefence;
		ar >> nExp;
		ar >> nItemDrop;
		ar >> nPenya;
		
		MoverProp* pMoverProp	= NULL;
		pMoverProp	= prj.GetMoverProp( szMonsterName );
		if( pMoverProp )
		{
			pMoverProp->m_fHitPoint_Rate = (float)nHitPoint / 100.0f;
			pMoverProp->m_fAttackPower_Rate = (float)nAttackPower / 100.0f;
			pMoverProp->m_fDefence_Rate = (float)nDefence / 100.0f;
			pMoverProp->m_fExp_Rate = (float)nExp / 100.0f;
			pMoverProp->m_fItemDrop_Rate = (float)nItemDrop / 100.0f;
			pMoverProp->m_fPenya_Rate = (float)nPenya / 100.0f;
			pMoverProp->m_bRate = TRUE;

			MONSTER_PROP MonsterProp;
			strcpy( MonsterProp.szMonsterName, szMonsterName );
			MonsterProp.nHitPoint = nHitPoint;
			MonsterProp.nAttackPower = nAttackPower;
			MonsterProp.nDefence = nDefence;
			MonsterProp.nExp = nExp;
			MonsterProp.nItemDrop = nItemDrop;
			MonsterProp.nPenya = nPenya;
			prj.AddMonsterProp( MonsterProp );
		}
	} 

	int	nRemovePropSize;
	ar >> nRemovePropSize;
	for( i = 0 ; i < nRemovePropSize ; ++i )
	{
		ar.ReadString( szMonsterName );
		MoverProp* pMoverProp	= NULL;
		pMoverProp	= prj.GetMoverProp( szMonsterName );
		if( pMoverProp )
		{
			pMoverProp->m_fHitPoint_Rate = 1.0f;
			pMoverProp->m_fAttackPower_Rate = 1.0f;
			pMoverProp->m_fDefence_Rate = 1.0f;
			pMoverProp->m_fExp_Rate = 1.0f;
			pMoverProp->m_fItemDrop_Rate = 1.0f;
			pMoverProp->m_fPenya_Rate = 1.0f;
			pMoverProp->m_bRate = FALSE;
			prj.RemoveMonsterProp( szMonsterName );
		}
	}
	
	g_UserMng.AddMonsterProp();
#endif // __S1108_BACK_END_SYSTEM
}

void CDPDatabaseClient::OnGMChat( CAr & ar, DPID, DPID )
{
#ifdef __S1108_BACK_END_SYSTEM
	int nSize;
	ar >> nSize;
	int i = 0;
for( i = 0 ; i < nSize ; ++i )
	{
		ar.ReadString( prj.m_chGMChat[i] );
	}
	if( 0 < nSize )
		g_UserMng.AddGMChat( nSize );
#endif // __S1108_BACK_END_SYSTEM
}

#ifdef __S0114_RELOADPRO
void CDPDatabaseClient::OnReloadProject( CAr & ar, DPID dpidCache, DPID dpidUser )
{
	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1
	g_UserMng.m_AddRemoveLock.Enter( theLineFile );	// lock2
	
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( pUser )
	{
		g_DPSrvr.SendReloadProject( dpidCache, dpidUser );
	}
	g_UserMng.m_AddRemoveLock.Leave( theLineFile );	// unlock2
	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
}
#endif // __S0114_RELOADPRO

void CDPDatabaseClient::OnPlayerID( CAr & ar, DPID, DPID )
{
	u_long idPlayer;
//	CHAR lpszPlayer[36]	= { 0, };
	CHAR lpszPlayer[256]	= { 0, };

	ar >> idPlayer;
	ar.ReadString( lpszPlayer );
	prj.SetPlayerID( idPlayer, lpszPlayer );
}

void CDPDatabaseClient::OnRemovePlayerID( CAr & ar, DPID, DPID )
{
	u_long idPlayer;

	ar >> idPlayer;
	prj.RemovePlayerID( idPlayer );
}

void CDPDatabaseClient::SendLogPlayDeath(CMover* pMover, CMover* pSender)
{
	BEFORESENDDUAL( ar, PACKETTYPE_LOG_PLAY_DEATH, DPID_UNKNOWN, DPID_UNKNOWN );

	ar.WriteString( pMover->GetName() );
	ar << pMover->GetWorld()->GetID();
	ar << pMover->GetPos();
	ar << pMover->GetLevel();
	ar << (int)0;	// MaxHitPower
	ar << pMover->GetMaxHitPoint();
	if( pSender )
		ar.WriteString( pSender->GetName() );
	else
		ar.WriteString( "" );
	ar << pMover->m_idPlayer;

	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPDatabaseClient::SendLogLevelUp( CMover* pSender, int Action )
{
	BEFORESENDDUAL( ar, PACKETTYPE_LOG_LEVELUP, DPID_UNKNOWN, DPID_UNKNOWN );

	ar << pSender->GetExp1();
	ar << pSender->GetFlightLevel();
	ar << pSender->GetLevel();
	ar << pSender->GetJob();
	ar << pSender->GetJobLevel();
	ar << pSender->GetStr();
	ar << pSender->GetDex();
	ar << pSender->GetInt();
	ar << pSender->GetSta();
	ar << pSender->m_nRemainGP;
	ar << pSender->m_nRemainLP;
	ar << pSender->GetGold();
	ar << ( (CUser*)pSender )->GetPlayerTime();
	ar << Action;
	ar << pSender->m_idPlayer;
	
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPDatabaseClient::SendLogGamemaChat( CUser* pUser, LPCTSTR lpszString )
{
	BEFORESENDDUAL( ar, PACKETTYPE_LOG_GAMEMASTER_CHAT, DPID_UNKNOWN, DPID_UNKNOWN );
	
	ar << pUser->m_idPlayer;
	ar.WriteString( lpszString );
	
	SEND( ar, this, DPID_SERVERPLAYER );

}

void CDPDatabaseClient::SendLogItem( CUser* pUser, CMover* pSender )
{
}

#ifdef __SM_CODE_0729
void CDPDatabaseClient::SendLogSMItemUse( const char *Action, CUser* pUser, CItemElem* pItemElem, ItemProp* pItemProp )
{
	BEFORESENDDUAL( ar, PACKETTYPE_LOG_ALLITEM, DPID_UNKNOWN, DPID_UNKNOWN );
	ar.WriteString( Action );
	ar.WriteString( pUser->GetName() );
	ar.WriteString( pUser->GetName() );
	ar << pUser->GetWorld()->GetID();
	ar << pUser->GetGold();
	ar << pUser->GetGold();
	

	if( pItemElem == NULL )
	{
		ar << (DWORD)0;
		ar << (DWORD)0;
		ar.WriteString( pItemProp->szName );
		ar << (DWORD)1;
		ar << (DWORD)0;
#ifdef __SSVRBANK
		ar << pUser->m_dwGoldBank[pUser->m_nSlot];
#else // __SSVRBANK
		ar << pUser->m_dwGoldBank;
#endif // __SSVRBANK
#ifdef __S0910_NEWITEM_LOG
		ar << (int)0;
		ar << (int)0;
		ar << (int)0;
		ar << (int)0;
#endif // __S0910_NEWITEM_LOG
	}
	else
	{
		ar << pItemElem->m_dwSerialNumber;
		ar << (DWORD)( (float)pItemElem->m_nHitPoint * 100.0f / (float)pItemElem->GetProp()->dwEndurance );
		ar.WriteString( (char*)pItemElem->GetProp()->szName );
		ar << (DWORD)pItemElem->m_nItemNum;
		ar << pItemElem->GetAbilityOption();
#ifdef __SSVRBANK
		ar << pUser->m_dwGoldBank[pUser->m_nSlot];
#else // __SSVRBANK
		ar << pUser->m_dwGoldBank;
#endif // __SSVRBANK
#ifdef __S0910_NEWITEM_LOG
		ar << (int)0;
		ar << (int)0;
		ar << (int)pItemElem->m_bItemResist;
		ar << (int)pItemElem->m_nResistAbilityOption;
#endif // __S0910_NEWITEM_LOG
	}
	SEND( ar, this, DPID_SERVERPLAYER );
}
#endif // __SM_CODE_0729

BOOL CDPDatabaseClient::SendChangeBankPass( const char* szName, const char *szNewPass, u_long uidPlayer )
{
	BEFORESENDDUAL( ar, PACKETTYPE_CHANGEBANKPASS, DPID_UNKNOWN, DPID_UNKNOWN );
	
	ar.WriteString( szName );
	ar.WriteString( szNewPass );
	ar << uidPlayer;

	LPBYTE buf=ar.GetBuffer(&nBufSize);
	return buf && nBufSize>0 && Send((LPVOID)buf,nBufSize,DPID_SERVERPLAYER);
}

void CDPDatabaseClient::SendLogUniqueItem(CMover* pMover, CItem* pItem, int nOption )
{
#ifdef __NEWDROPITEM
	SendLogUniqueItem2( pMover, pItem->GetProp(), nOption );
#else	// __NEWDROPITEM
	BEFORESENDDUAL( ar, PACKETTYPE_LOG_UNIQUEITEM, DPID_UNKNOWN, DPID_UNKNOWN );

	ar.WriteString( pMover->GetName() );
	ar << pMover->GetWorld()->GetID();
	ar << pMover->GetPos();
	char szItemName[128] = {0,};
//	if( ( (CItemElem*) pItem->m_pItemBase )->m_szItemText[0] == '\0' )		// 이름
		ar.WriteString( pItem->m_pItemBase->GetProp()->szName );
//	else
//		ar.WriteString( ( (CItemElem*)pItem->m_pItemBase)->m_szItemText );
	ar << nOption;
	ar << pMover->m_idPlayer;

	SEND( ar, this, DPID_SERVERPLAYER );
#endif	// __NEWDROPITEM
}

#ifdef __NEWDROPITEM
void CDPDatabaseClient::SendLogUniqueItem2( CMover* pMover, ItemProp* pItemProp, int nOption )
{
	BEFORESENDDUAL( ar, PACKETTYPE_LOG_UNIQUEITEM, DPID_UNKNOWN, DPID_UNKNOWN );
	ar.WriteString( pMover->GetName() );
	ar << pMover->GetWorld()->GetID();
	ar << pMover->GetPos();
//	if( rItemElem.m_szItemText[0] == '\0' )
		ar.WriteString( pItemProp->szName );
//	else
//		ar.WriteString( rItemElem.m_szItemText );
	ar << nOption;
	ar << pMover->m_idPlayer;
	SEND( ar, this, DPID_SERVERPLAYER );
}
#endif	// __NEWDROPITEM

#ifdef __SCHOOL0701
void CDPDatabaseClient::SendSchoolReport( PSCHOOL_ENTRY pSchool )
{
	BEFORESENDDUAL( ar, PACKETTYPE_SCHOOL_REPORT, DPID_UNKNOWN, DPID_UNKNOWN );
	ar.Write( pSchool, sizeof(SCHOOL_ENTRY) * MAX_SCHOOL );
	SEND( ar, this, DPID_SERVERPLAYER );
}
#endif	// __SCHOOL0701

#ifdef __CHARGEDITEM0728
void CDPDatabaseClient::SendBuyingInfo( PBUYING_INFO2 pbi2, DWORD sn )
{
	BEFORESENDDUAL( ar, PACKETTYPE_BUYING_INFO, DPID_UNKNOWN, DPID_UNKNOWN );
	ar.Write( (void*)pbi2, sizeof(BUYING_INFO2) );
	ar << sn;
	SEND( ar, this, DPID_SERVERPLAYER );
}
#endif	// __CHARGEDITEM0728

void CDPDatabaseClient::SendLogQuest( CUser* pUser, int Action, int nQuest )
{
//  이벤트종류/캐릭터레벨/시작시간/종료시간/수행시간/취득아이템
//	이벤트 종류는 일반 퀘스트는 인덱스, 이벤트 퀘스트는 5000대 이상 인덱스
	BEFORESENDDUAL( ar, PACKETTYPE_LOG_QUEST, DPID_UNKNOWN, DPID_UNKNOWN );

	ar << Action;
	ar.WriteString( pUser->GetName() );
	ar << nQuest;
	ar << pUser->m_idPlayer;

	SEND( ar, this, DPID_SERVERPLAYER );
}

#ifdef __J0315
void CDPDatabaseClient::AddRespawnFrequencyLog( DWORD dwId, long lFrequency )
{
//	CMclAutoLock( m_mfRespawn.m_AccessLock );
	m_mfRespawn.m_AccessLock.Enter( theLineFile );	// lock1

	CMapFrequency::iterator i	= m_mfRespawn.find( dwId );
	if( i != m_mfRespawn.end() )
		i->second	+= lFrequency;
	else
		m_mfRespawn.insert( CMapFrequency::value_type( dwId, lFrequency ) );

	m_mfRespawn.m_AccessLock.Leave( theLineFile );	// unlock1
}

void CDPDatabaseClient::AddSkillFrequencyLog( DWORD dwSkill )
{
//	CMclAutoLock( m_mfSkill.m_AccessLock );
	m_mfSkill.m_AccessLock.Enter( theLineFile );	// lock1

	CMapFrequency::iterator i	= m_mfSkill.find( dwSkill );
	if( i != m_mfSkill.end() )
		i->second++;
	else
		m_mfSkill.insert( CMapFrequency::value_type( dwSkill, 1 ) );

	m_mfSkill.m_AccessLock.Leave( theLineFile );	// unlock1
}

void CDPDatabaseClient::SendRespawnFrequencyLog( void )
{
	static	FREQUENCY aFrequency[1024];
	int cb	= 0;

	m_mfRespawn.m_AccessLock.Enter( theLineFile );	// lock1

	for( CMapFrequency::iterator i = m_mfRespawn.begin(); i != m_mfRespawn.end(); ++i )
	{
		aFrequency[cb].dwId		= i->first;
		aFrequency[cb++].lFrequency		= i->second;
	}
	m_mfRespawn.clear();

	m_mfRespawn.m_AccessLock.Leave( theLineFile );	// unlock1
	// sort
	int j = 0;
	for( j = 0; j < cb - 1; j++ )
	{
		for( int k = j + 1; k < cb; k++ )
		{
			if( aFrequency[j].lFrequency < aFrequency[k].lFrequency )
			{
				FREQUENCY tmp;
				memcpy( &tmp, &aFrequency[j], sizeof(FREQUENCY) );
				memcpy( &aFrequency[j], &aFrequency[k], sizeof(FREQUENCY) );
				memcpy( &aFrequency[k], &tmp, sizeof(FREQUENCY) );
			}
		}
	}
	// send
	BEFORESENDDUAL( ar, PACKETTYPE_FREQUENCY_LOG, DPID_UNKNOWN, DPID_UNKNOWN );
	if( cb > 10 )	cb	= 10;
	ar << (BYTE)'R' << cb;
	ar.Write( aFrequency, sizeof(FREQUENCY)*cb );
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPDatabaseClient::SendSkillFrequencyLog( void )
{
	static	FREQUENCY aFrequency[1024];
	long cb		= 0;

	m_mfSkill.m_AccessLock.Enter( theLineFile );

	for( CMapFrequency::iterator i = m_mfSkill.begin(); i != m_mfSkill.end(); ++i )
	{
		aFrequency[cb].dwId		= i->first;
		aFrequency[cb++].lFrequency		= i->second;
	}
	m_mfSkill.clear();
	m_mfSkill.m_AccessLock.Leave( theLineFile );
	// sort
	int j = 0;
	for( j = 0; j < cb - 1; j++ )
	{
		for( int k = j + 1; k < cb; k++ )
		{
			if( aFrequency[j].lFrequency < aFrequency[k].lFrequency )
			{
				FREQUENCY tmp;
				memcpy( &tmp, &aFrequency[j], sizeof(FREQUENCY) );
				memcpy( &aFrequency[j], &aFrequency[k], sizeof(FREQUENCY) );
				memcpy( &aFrequency[k], &tmp, sizeof(FREQUENCY) );
			}
		}
	}
	// send
	BEFORESENDDUAL( ar, PACKETTYPE_FREQUENCY_LOG, DPID_UNKNOWN, DPID_UNKNOWN );
	if( cb > 10 )	cb	= 10;
	ar << (BYTE)'S' << cb;
	ar.Write( aFrequency, sizeof(FREQUENCY)*cb );
	SEND( ar, this, DPID_SERVERPLAYER );
}
#endif	// __J0315

void CDPDatabaseClient::SendLogPkPvp( CMover* pUser, CMover* pLose, int nPoint, char chState )
{
	BEFORESENDDUAL( ar, PACKETTYPE_LOG_PK_PVP, DPID_UNKNOWN, DPID_UNKNOWN );

	int nSendBuf = 0;

	if( pUser == NULL || pLose == NULL )
	{
		if( pUser == NULL )
		{
			nSendBuf = 1;
		}
		else
		{
			nSendBuf = 2;
		}
	}
	else
	{
		nSendBuf = 3;
	}
	
	ar << nSendBuf;
	ar << nPoint;
	ar << chState;

	if( nSendBuf == 1 || nSendBuf == 3 )
	{
		ar << pLose->m_idPlayer;
		ar << pLose->GetWorld()->GetID();
		ar << pLose->GetLevel();
		ar << pLose->GetPos();
		ar << pLose->m_nSlaughter;
		ar << pLose->m_nFame;
		ar << pLose->m_nNumKill;
	}

	if( nSendBuf == 2 || nSendBuf == 3 )
	{
		ar << pUser->m_idPlayer;
		ar << pUser->GetWorld()->GetID();
		ar << pUser->GetLevel();
		ar << pUser->GetPos();
		ar << pUser->m_nSlaughter;
		ar << pUser->m_nFame;
		ar << pUser->m_nNumKill;
	}

	SEND( ar, this, DPID_SERVERPLAYER );		
}

#ifdef __SCHOOL0701
void CDPDatabaseClient::SendLogSchool( u_long idPlayer, LPCTSTR szName )
{
	BEFORESENDDUAL( ar, PACKETTYPE_LOG_SCHOOL, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << idPlayer;
	ar.WriteString( szName );
	SEND( ar, this, DPID_SERVERPLAYER );
}
#endif // __SCHOOL0701

#ifdef __NEWGUILD

void CDPDatabaseClient::SendGuildGetPay( u_long idGuild, DWORD nGoldGuild, DWORD dwPay )
{
	BEFORESENDDUAL( ar, PACKETTYPE_GUILD_DB_REALPENYA, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << idGuild << nGoldGuild << dwPay;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPDatabaseClient::SendGuildContribution( CONTRIBUTION_CHANGED_INFO & info, BYTE nLevelUp, LONG nMemberLevel )
{
	BEFORESENDDUAL( ar, PACKETTYPE_WD_GUILD_CONTRIBUTION, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << info; 
	ar << nLevelUp;	// 레벨업 1 : 0( 했으면 1 )
	ar << nMemberLevel;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPDatabaseClient::SendQueryGuildBank()
{
	BEFORESENDDUAL( ar, PACKETTYPE_GUILD_BANK_QUERY, DPID_UNKNOWN, DPID_UNKNOWN );
	SEND( ar, this, DPID_SERVERPLAYER );
}

#ifdef __H0621_GUILDRANK__
void CDPDatabaseClient::UpdateGuildRanking()
{
	BEFORESENDDUAL( ar, PACKETTYPE_UPDATE_GUILD_RANKING, DPID_UNKNOWN, DPID_UNKNOWN );
	
	ar << static_cast<int>(1); // 월드 서버에서 요청
	SEND( ar, this, DPID_SERVERPLAYER );
}

#ifdef __H0809_GUILDRANK__
void CDPDatabaseClient::UpdateGuildRankingUpdate()
{
	BEFORESENDDUAL( ar, PACKETTYPE_UPDATE_GUILD_RANKING_DB, DPID_UNKNOWN, DPID_UNKNOWN );
	
	ar << static_cast<int>(1); // 월드 서버에서 요청
	SEND( ar, this, DPID_SERVERPLAYER );
}
#endif//__H0809_GUILDRANK__

#endif//__H0621_GUILDRANK__

/*
void CDPDatabaseClient::UpdateGuildRankingUpdate()
{
	BEFORESENDDUAL( ar, PACKETTYPE_UPDATE_GUILD_RANKING, DPID_UNKNOWN, DPID_UNKNOWN );
	
	ar << static_cast<int>(1); // 월드 서버에서 요청
	SEND( ar, this, DPID_SERVERPLAYER );
}
//*/
void CDPDatabaseClient::OnGuildBank( CAr & ar, DPID, DPID )
{
	int nCount;

	// 1. 몇개의 길드 뱅크 정보가 들어왔는지 Serialize한다.
	ar >> nCount;

	// 2. 루프를 돌며 길드창고 정보를 Serialize한다.
	for (int i=0; i<nCount; ++i)
	{
		int nGuildId = 0, nGoldGuild = 0;

		// 2-1 길드 핸들값을 받는다.
		ar >> nGuildId;
		ar >> nGoldGuild;

		// 2-2 핸들값으로 길드매니져에서 길드 정보를 포인트하여 창고정보를 Serialize한다.
		g_GuildMng.m_AddRemoveLock.Enter( theLineFile );	// lock2
		CGuild* pGuild = g_GuildMng.GetGuild( nGuildId );
		if( pGuild )
		{
			pGuild->m_nGoldGuild = nGoldGuild;
			pGuild->m_GuildBank.Serialize( ar );
		}
		else
		{
			// 임시로 템프변수 만들어서 받기 banktmp
			CGuild tempGuild;

			tempGuild.m_GuildBank.Serialize( ar );

		//	banktmp.Serialize( ar );
		//	AfxMessageBox("Guild Find Failed!!!");
		//	ASSERT(0);
		}

		g_GuildMng.m_AddRemoveLock.Leave( theLineFile ); // unlock
	}
}

#if defined(__NEWGUILD) && defined(__H0621_GUILDRANK__)
void CDPDatabaseClient::OnUpdateGuildRankingFinish( CAr & ar, DPID, DPID )
{
	CGuildRank::Instance()->Serialize( ar );
}
#endif

#ifdef __GUILDQUEST0826
void CDPDatabaseClient::SendQueryGuildQuest( void )
{
	BEFORESENDDUAL( ar, PACKETTYPE_QUERYGUILDQUEST, DPID_UNKNOWN, DPID_UNKNOWN );
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPDatabaseClient::SendInsertGuildQuest( u_long idGuild, int nId )
{
	BEFORESENDDUAL( ar, PACKETTYPE_INSERTGUILDQUEST, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << idGuild << nId;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPDatabaseClient::SendUpdateGuildQuest( u_long idGuild, int nId, int nState )
{
	BEFORESENDDUAL( ar, PACKETTYPE_UPDATEGUILDQUEST, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << idGuild << nId << nState;	
	SEND( ar, this, DPID_SERVERPLAYER );
}

#ifdef __REMOVEGUILDQUEST0302
void CDPDatabaseClient::SendDeleteGuildQuest( u_long idGuild, int nId )
{
	BEFORESENDDUAL( ar, PACKETTYPE_DELETEGUILDQUEST, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << idGuild << nId;
	SEND( ar, this, DPID_SERVERPLAYER );
}
#endif	// __REMOVEGUILDQUEST0302

void CDPDatabaseClient::OnQueryGuildQuest( CAr & ar, DPID, DPID )
{
	int nCount, nQuestSize;
	u_long idGuild;
	CGuild* pGuild;

	ar >> nCount;

	g_GuildMng.m_AddRemoveLock.Enter( theLineFile );
	int i = 0;
for( i = 0; i < nCount; i++ )
	{
		ar >> idGuild;
		pGuild	= g_GuildMng.GetGuild( idGuild );	
		if( pGuild )
		{
			ar >> pGuild->m_nQuestSize;
			ar.Read( (void*)pGuild->m_aQuest, sizeof(GUILDQUEST) * pGuild->m_nQuestSize );
		}
		else
		{
			CGuild waste;
			ar >> waste.m_nQuestSize;
			ar.Read( (void*)waste.m_aQuest, sizeof(GUILDQUEST) * waste.m_nQuestSize );
		}
	}
	g_GuildMng.m_AddRemoveLock.Leave( theLineFile );
}
#endif	// __GUILDQUEST0826

#endif // __NEWGUILD

#ifdef __J0519
void CDPDatabaseClient::SendQuerySetPlayerName( u_long idPlayer, const char* lpszPlayer, DWORD dwData )
{
    if(!GameNamePolicyV1::Valid(lpszPlayer))return;
    CUser* user=g_UserMng.GetUserByPlayerID(idPlayer);
    if(!IsValidObj(user))return;
    user->Lock(theLineFile);
    if(!user->GetWorld()||user->IsDie()||user->IsFly()||user->m_playerRenamePending||
       !user->m_expStateReady||user->m_expStaleDiscard||user->m_expLogoutPending||
       user->m_expAwaitingReceipt||user->m_expAwaitingCommit||user->m_expFinalAckPending||
       user->m_expPendingClaim.active||user->GuildScrollPending()||
       user->m_expDeath.awaitingLoss||user->m_expDeath.resolved||
       user->m_expCommittedRevision!=user->m_expRevision||HasPkReservation179(idPlayer)||HasPkClaim180(idPlayer)||
       GameNamePolicyV1::Equal(user->GetName(),lpszPlayer)){
        user->AddText("Enter a different name or retry when your character is ready. No scroll consumed.");
        user->Unlock(theLineFile);return;
    }
    const WORD slot=LOWORD(dwData);DWORD serial=0;
    if(slot!=0xffff){
        CItemElem* item=user->m_Inventory.GetAtId(slot);
        if(!UpgradeInventoryV1::Usable(user->m_Inventory,item)||
           item->m_dwItemId!=II_SYS_SYS_SCR_CHANAM||!item->m_dwSerialNumber||item->m_bOnQuerying){
            user->AddText("A usable Character Name Change scroll is required.");
            user->Unlock(theLineFile);return;
        }
        item->m_bOnQuerying=TRUE;serial=item->m_dwSerialNumber;
    }
    user->m_playerRenamePending=true;user->m_playerRenameData=dwData;
    user->m_playerRenameSerial=serial;user->m_playerRenameDesired=lpszPlayer;
    user->Unlock(theLineFile);
    BEFORESENDDUAL( ar, PACKETTYPE_QUERYSETPLAYERNAME, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << idPlayer;
	ar.WriteString( lpszPlayer );
	ar << dwData;
	SEND( ar, this, DPID_SERVERPLAYER );
}
#endif	// __J0519
#include "../_PendingPk/World/PkWorldStage179.inl"
