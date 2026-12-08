#include "stdafx.h"
#include "GuildRejoinTransactionV1.h"
#include "../_Database/GuildRejoinSaveSqlV1.h"
#include "../_Database/GuildRenameSaveSqlV1.h"
#include "../_Database/GuildRejoinDbInventoryV1.h"
#include "DPCoreSrvr.h"
extern CDPCoreSrvr g_dpCoreSrvr;
#include "ExpBoxChannelV1.h"
#include "MonsterCollectionStateV1.h"
#include "ExpBoxProtocol125.h"
#include "SaveRetryOwnership187.h"
#include "SavePair179Fvs2.h"
#include "SaveDeliveryV1.h"
#include "LegacyLoginIngressV1.h"
#include "../_Database/UnifiedSaveJournal176.h"
#include "../_PendingPk/PKDeathDropGate156.h"
#include "../_PendingPk/Database/PkFvs2StageSql179.h"
#include "../_PendingPk/Database/PkGroundRecovery180.h"
#include <float.h>
#include "dpaccountclient.h"
extern	CDPAccountClient	g_dpAccountClient;
#include "dpdatabasesrvr.h"
#include "..\_network\objects\Obj.h"

#ifdef __NEWGUILD
#include "guild.h"
#endif

extern	APP_INFO	g_appInfo;

CDPDatabaseSrvr::CDPDatabaseSrvr()
{
	BEGIN_MSG;
	ON_MSG( PACKETTYPE_JOIN, &CDPDatabaseSrvr::OnJoin );
	ON_MSG( PACKETTYPE_SAVE_PLAYER, &CDPDatabaseSrvr::OnSavePlayer );
	ON_MSG( PACKETTYPE_SAVE_PLAYER_EXPBOX, &CDPDatabaseSrvr::OnSavePlayerTagged );
	ON_MSG( PACKETTYPE_SAVE_PLAYER_V3, &CDPDatabaseSrvr::OnSavePlayerV3 );
    ON_MSG(PACKETTYPE_SAVE_PLAYER_GUILD_REJOIN_V1,&CDPDatabaseSrvr::OnSavePlayerGuildRejoinV1);
    ON_MSG(PACKETTYPE_SAVE_PLAYER_GUILD_RENAME_V1,&CDPDatabaseSrvr::OnSavePlayerGuildRenameV1);
	ON_MSG( PACKETTYPE_SAVE_PLAYER_EXPBOX_V3, &CDPDatabaseSrvr::OnSavePlayerTaggedV3 );
    ON_MSG(PACKETTYPE_SAVE_DELIVERY_RELEASE_V1,&CDPDatabaseSrvr::OnSaveDeliveryRelease);
	ON_MSG( PACKETTYPE_PK_GROUND_DROP_V1, &CDPDatabaseSrvr::OnPkGroundDrop179 );
	ON_MSG( PACKETTYPE_PK_GROUND_CLAIM_V1, &CDPDatabaseSrvr::OnPkGroundClaim180 );
	ON_MSG( PACKETTYPE_PK_GROUND_RECOVER_V1, &CDPDatabaseSrvr::OnPkGroundRecover180 );
	ON_MSG( PACKETTYPE_SAVE_CONCURRENT_USER_NUMBER, &CDPDatabaseSrvr::OnSaveConcurrentUserNumber );
	ON_MSG( PACKETTYPE_LOG_PLAY_CONNECT, &CDPDatabaseSrvr::OnLogPlayConnect );
	ON_MSG( PACKETTYPE_LOG_PLAY_DEATH, &CDPDatabaseSrvr::OnLogPlayDeath );
	ON_MSG( PACKETTYPE_LOG_LEVELUP, &CDPDatabaseSrvr::OnLogLevelUp );
	ON_MSG( PACKETTYPE_LOG_SERVER_DEATH, &CDPDatabaseSrvr::OnLogServerDeath );
	ON_MSG( PACKETTYPE_LOG_UNIQUEITEM, &CDPDatabaseSrvr::OnLogUniqueItem );
	ON_MSG( PACKETTYPE_LOG_ALLITEM, &CDPDatabaseSrvr::OnLogItem );
	ON_MSG( PACKETTYPE_LOG_QUEST, &CDPDatabaseSrvr::OnLogQuest );
	ON_MSG( PACKETTYPE_CHANGEBANKPASS, &CDPDatabaseSrvr::OnChangeBankPass );
	ON_MSG( PACKETTYPE_LOG_GAMEMASTER_CHAT, &CDPDatabaseSrvr::OnGammaChat );
//#ifdef __J0315
//	ON_MSG( PACKETTYPE_FREQUENCY_LOG, &CDPDatabaseSrvr::OnFrequency );
//#endif	// __J0315
	ON_MSG( PACKETTYPE_LOG_PK_PVP, &CDPDatabaseSrvr::OnLogPkPvp );

#ifdef __SCHOOL0701
	ON_MSG( PACKETTYPE_LOG_SCHOOL, &CDPDatabaseSrvr::OnLogSchool );
#endif // __SCHOOL0701

#ifdef __NEWGUILD
	ON_MSG( PACKETTYPE_GUILD_BANK_QUERY, &CDPDatabaseSrvr::OnQueryGuildBank);
	ON_MSG( PACKETTYPE_GUILD_BANK_UPDATE, &CDPDatabaseSrvr::OnGuildBankUpdate);
	ON_MSG( PACKETTYPE_GUILD_DB_REALPENYA, &CDPDatabaseSrvr::OnGuildRealPay );
	ON_MSG( PACKETTYPE_WD_GUILD_CONTRIBUTION, &CDPDatabaseSrvr::OnGuildContribution );
#endif	// NEWGUILD

#if defined(__NEWGUILD) && defined(__H0621_GUILDRANK__)
	ON_MSG( PACKETTYPE_UPDATE_GUILD_RANKING, &CDPDatabaseSrvr::OnUpdateGuildRanking );
#ifdef __H0809_GUILDRANK__
	ON_MSG( PACKETTYPE_UPDATE_GUILD_RANKING_DB, &CDPDatabaseSrvr::OnUpdateGuildRankingDB );
#endif // __H0809_GUILDRANK__
#endif	// NEWGUILD	// __H0621_GUILDRANK__

#ifdef __SCHOOL0701
	ON_MSG( PACKETTYPE_SCHOOL_REPORT, &CDPDatabaseSrvr::OnSchoolReport );
#endif	// __SCHOOL0701

#ifdef __CHARGEDITEM0728
	ON_MSG( PACKETTYPE_BUYING_INFO, &CDPDatabaseSrvr::OnBuyingInfo );
#endif	// __CHARGEDITEM0728

#ifdef __SERVERBATTLE0828
	ON_MSG( PACKETTYPE_OPEN_BATTLESERVER, &CDPDatabaseSrvr::OnOpenBattleServer );
	ON_MSG( PACKETTYPE_CLOSE_BATTLESERVER, &CDPDatabaseSrvr::OnCloseBattleServer );
//	ON_MSG( PACKETTYPE_JOIN_BATTLESERVER, &CDPDatabaseSrvr::OnJoinBattleServer );
#endif	// __SERVERBATTLE0828
#ifdef __GUILDQUEST0826
	ON_MSG( PACKETTYPE_QUERYGUILDQUEST, &CDPDatabaseSrvr::OnQueryGuildQuest );
	ON_MSG( PACKETTYPE_INSERTGUILDQUEST, &CDPDatabaseSrvr::OnInsertGuildQuest );
	ON_MSG( PACKETTYPE_UPDATEGUILDQUEST, &CDPDatabaseSrvr::OnUpdateGuildQuest );
#ifdef __REMOVEGUILDQUEST0302
	ON_MSG( PACKETTYPE_DELETEGUILDQUEST, &CDPDatabaseSrvr::OnDeleteGuildQuest );
#endif	// __REMOVEGUILDQUEST0302
#endif	// __GUILDQUEST0826

#ifdef __J0519
	ON_MSG( PACKETTYPE_QUERYSETPLAYERNAME, &CDPDatabaseSrvr::OnQuerySetPlayerName );
#endif	// __J0519
}

CDPDatabaseSrvr::~CDPDatabaseSrvr()
{

}

void CDPDatabaseSrvr::SysMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID idFrom )
{
//	SYSTEMTIME st;

	switch( lpMsg->dwType )
	{
		case DPSYS_CREATEPLAYERORGROUP:
			{
				LPDPMSG_CREATEPLAYERORGROUP lpCreatePlayer	= (LPDPMSG_CREATEPLAYERORGROUP)lpMsg;
                {
                    CMclAutoLock deliveryLock(g_DbManager.m_csSaveDelivery);
                    g_DbManager.m_saveDelivery.Connect(lpCreatePlayer->dpId);
                }
				SendAllPlayerID( lpCreatePlayer->dpId );

#ifdef __S1108_BACK_END_SYSTEM
				SendBaseGameSetting( TRUE, lpCreatePlayer->dpId );
				SendMonsterRespawnSetting( 0, NULL, lpCreatePlayer->dpId );
				SendMonsterPropSetting( TRUE, lpCreatePlayer->dpId );
#endif // __S1108_BACK_END_SYSTEM
				break;
			}
		case DPSYS_DESTROYPLAYERORGROUP:
			{
				LPDPMSG_DESTROYPLAYERORGROUP lpDestroyPlayer	= (LPDPMSG_DESTROYPLAYERORGROUP)lpMsg;
				OnRemoveConnection( lpDestroyPlayer->dpId );
				break;
			}
	}
}

void CDPDatabaseSrvr::UserMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID idFrom )
{
    if(!lpMsg||dwMsgSize<sizeof(DPID)*2+sizeof(DWORD))return;
	static size_t	nSize	= sizeof(DPID);

	CAr ar( (LPBYTE)lpMsg + ( nSize + nSize ), dwMsgSize - ( nSize + nSize ) );
	GETTYPE( ar );
	void ( theClass::*pfn )( theParameters )	=	GetHandler( dw );
	
	if( pfn ) {
		( this->*( pfn ) )( ar, idFrom, *(UNALIGNED LPDPID)lpMsg, *(UNALIGNED LPDPID)( (LPBYTE)lpMsg + nSize ), (LPBYTE)lpMsg + nSize + nSize + nSize, dwMsgSize - ( nSize + nSize + nSize ) );
	}
	else {

	}
}

void CDPDatabaseSrvr::OnRemoveConnection( DPID dpid )
{
    CMclAutoLock deliveryLock(g_DbManager.m_csSaveDelivery);
    g_DbManager.m_saveDelivery.Disconnect(dpid);
}

void CDPDatabaseSrvr::SendAllPlayerID( DPID dpId )
{
	BEFORESENDDUAL( ar, PACKETTYPE_ALLPLAYERID, DPID_UNKNOWN, DPID_UNKNOWN );
	g_DbManager.SerializePlayerID( ar );
	SEND( ar, this, dpId );
}

void CDPDatabaseSrvr::SendPlayerID( u_long idPlayer, const CHAR* lpszPlayer )
{
	BEFORESENDDUAL( ar, PACKETTYPE_PLAYERID, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << idPlayer;
	ar.WriteString( lpszPlayer );
	SEND( ar, this, DPID_ALLPLAYERS );
}

void CDPDatabaseSrvr::SendRemovePlayerID( u_long idPlayer )
{
	BEFORESENDDUAL( ar, PACKETTYPE_REMOVEPLAYERID, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << idPlayer;
	SEND( ar, this, DPID_ALLPLAYERS );
}

void CDPDatabaseSrvr::SendHdr( DWORD dwHdr, DPID dpid )
{
	BEFORESENDDUAL( ar, dwHdr, DPID_UNKNOWN, DPID_UNKNOWN );
	SEND( ar, this, dpid );
}

#if defined(__NEWGUILD) && defined(__H0621_GUILDRANK__)
void CDPDatabaseSrvr::SendUpdateGuildRankFinish()
{
	BEFORESENDDUAL( ar, PACKETTYPE_UPDATE_GUILD_RANKING_END, DPID_UNKNOWN, DPID_UNKNOWN );
	CGuildRank::Instance()->Serialize( ar );
	SEND( ar, this, DPID_ALLPLAYERS );
}
#endif	// __NEWGUILD, __H0621_GUILDRANK__

void CDPDatabaseSrvr::SendBaseGameSetting( BOOL bFirst, DPID dpid )
{
#ifdef __S1108_BACK_END_SYSTEM
	BEFORESENDDUAL( ar, PACKETTYPE_BASEGAMESETTING, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << bFirst;
	ar << prj.m_bBaseGameSetting;
	if( prj.m_bBaseGameSetting )
	{
		ar << prj.m_fMonsterExpRate	<< prj.m_fGoldDropRate << prj.m_fItemDropRate << prj.m_fMonsterHitRate;
		ar << prj.m_fShopCost << prj.m_fMonsterRebirthRate << prj.m_fMonsterHitpointRate << prj.m_fMonsterAggressiveRate << prj.m_fMonsterRespawnRate;
	}
//	SEND( ar, this, DPID_ALLPLAYERS );
	SEND( ar, this, dpid );
#endif // __S1108_BACK_END_SYSTEM
}

void CDPDatabaseSrvr::SendMonsterRespawnSetting( int nRemoveSize, int nRemoveRespawn[], DPID dpid )
{
#ifdef __S1108_BACK_END_SYSTEM
	BEFORESENDDUAL( ar, PACKETTYPE_MONSTERRESPAWNSETTING, DPID_UNKNOWN, DPID_UNKNOWN );
	if( nRemoveRespawn == NULL )
	{
		ar << prj.m_nMonsterRespawnSize;
		int i = 0;
for( i = 0 ; i < prj.m_nMonsterRespawnSize ; ++i )
		{
			ar << prj.m_aMonsterRespawn[ i ].nRespawnIndex;
			ar.WriteString( prj.m_aMonsterRespawn[ i ].szMonsterName );
			ar << prj.m_aMonsterRespawn[ i ].vPos;
			ar << prj.m_aMonsterRespawn[ i ].nQuantity;
			ar << prj.m_aMonsterRespawn[ i ].nAggressive;
			ar << prj.m_aMonsterRespawn[ i ].nRange;
			ar << prj.m_aMonsterRespawn[ i ].nTime;
		}
	}
	else
	{
		ar << prj.m_nAddMonsterRespawnSize;
		int i = 0;
for( i = 0 ; i < prj.m_nAddMonsterRespawnSize ; ++i )
		{
			ar << prj.n_aAddRespawn[ i ].nRespawnIndex;
			ar.WriteString( prj.n_aAddRespawn[ i ].szMonsterName );
			ar << prj.n_aAddRespawn[ i ].vPos;
			ar << prj.n_aAddRespawn[ i ].nQuantity;
			ar << prj.n_aAddRespawn[ i ].nAggressive;
			ar << prj.n_aAddRespawn[ i ].nRange;
			ar << prj.n_aAddRespawn[ i ].nTime;
		}
	}
	
	ar << nRemoveSize;
	int i = 0;
for( i = 0 ; i < nRemoveSize ; ++i )
	{
		ar << nRemoveRespawn[i];
	}
//	SEND( ar, this, DPID_ALLPLAYERS );
	SEND( ar, this, dpid );
#endif // __S1108_BACK_END_SYSTEM
}

void CDPDatabaseSrvr::SendMonsterPropSetting( BOOL bFirst, DPID dpid )
{
#ifdef __S1108_BACK_END_SYSTEM
	BEFORESENDDUAL( ar, PACKETTYPE_MONSTERPROPGAMESETTING, DPID_UNKNOWN, DPID_UNKNOWN );
	if( bFirst == TRUE )
	{
		ar << prj.m_nMonsterPropSize;
		int i = 0;
for( i = 0 ; i < prj.m_nMonsterPropSize ; ++i )
		{
			ar.WriteString( prj.m_aMonsterProp[ i ].szMonsterName );
			ar << prj.m_aMonsterProp[ i ].nHitPoint;
			ar << prj.m_aMonsterProp[ i ].nAttackPower;
			ar << prj.m_aMonsterProp[ i ].nDefence;
			ar << prj.m_aMonsterProp[ i ].nExp;
			ar << prj.m_aMonsterProp[ i ].nItemDrop;
			ar << prj.m_aMonsterProp[ i ].nPenya;
		}
	}
	else
	{
		ar << prj.m_nAddMonsterPropSize;
		int i = 0;
for( i = 0 ; i < prj.m_nAddMonsterPropSize ; ++i )
		{
			ar.WriteString( prj.m_aAddProp[ i ].szMonsterName );
			ar << prj.m_aAddProp[ i ].nHitPoint;
			ar << prj.m_aAddProp[ i ].nAttackPower;
			ar << prj.m_aAddProp[ i ].nDefence;
			ar << prj.m_aAddProp[ i ].nExp;
			ar << prj.m_aAddProp[ i ].nItemDrop;
			ar << prj.m_aAddProp[ i ].nPenya;
		}
	}
	
	ar << prj.m_nRemoveMonsterPropSize;
	int i = 0;
for( i = 0 ; i < prj.m_nRemoveMonsterPropSize ; ++i )
	{
		ar.WriteString( prj.m_aRemoveProp[i] );
	}
//	SEND( ar, this, DPID_ALLPLAYERS );
	SEND( ar, this, dpid );
#endif // __S1108_BACK_END_SYSTEM
}

void CDPDatabaseSrvr::SendGMChat( int nCount )
{
#ifdef __S1108_BACK_END_SYSTEM
	BEFORESENDDUAL( ar, PACKETTYPE_GAMEMASTER_CHATTING, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << nCount;
	int i = 0;
for( i = 0 ; i < nCount ; ++i )
	{
		ar.WriteString( prj.m_chGMChat[i] );
	}
	SEND( ar, this, DPID_ALLPLAYERS );
#endif // __S1108_BACK_END_SYSTEM
}

void CDPDatabaseSrvr::OnJoin( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
    if(!lpBuf || !uBufSize || uBufSize>512)return;
    DWORD auth=0;u_long owner=0;BYTE slot=0;ULONGLONG nonce=0;
    char account[MAX_ACCOUNT]={0},password[MAX_PASSWORD]={0};
    struct Scrub { char* p;~Scrub(){SecureZeroMemory(p,MAX_PASSWORD);} } scrub={password};
    ar>>auth;
    if(!LegacyLoginIngressV1::ReadField(ar,account,32) ||
       !LegacyLoginIngressV1::ReadField(ar,password,32))return;
    ar>>slot>>owner;ar.Read(&nonce,sizeof(nonce));
    if(ar.IsOverrun()||ar.GetRemaining()!=0)return;
    const SaveDeliveryV1::Binding binding={owner,nonce,{dpid,dpidCache,dpidUser}};
    {
        CMclAutoLock deliveryLock(g_DbManager.m_csSaveDelivery);
        if(!g_DbManager.m_saveDelivery.BeginJoin(binding,auth,slot,account,GetTickCount()))return;
    }
	CAr ar1;
	ar1 << PACKETTYPE_JOIN;
	ar1.Write( lpBuf, uBufSize );
	ar1 << dpid << dpidCache << dpidUser;
#ifdef __BILLING0712
	ar1 << (DWORD)0;	// retrieve dwBilling;
#endif	// __BILLING0712

	int nBlockSize;
	LPBYTE pBlock	= ar1.GetBuffer( &nBlockSize );
	if(!g_dpAccountClient.Send(pBlock,nBlockSize,DPID_SERVERPLAYER))
    {
        CMclAutoLock deliveryLock(g_DbManager.m_csSaveDelivery);
        g_DbManager.m_saveDelivery.CancelJoin(binding);
    }
}

static BOOL ReadSaveSnapshot(CAr& ar,CMover& target,u_long expectedId,const char* expectedName
#ifdef __SSVRBANK
	,BYTE expectedSlot
#endif
	)
{
	target.Serialize(ar);
	if(ar.IsOverrun() || !target.m_bPlayer || target.m_dwType!=OT_MOVER || target.m_idPlayer!=expectedId ||
		strcmp(target.m_szName,expectedName)!=0 || target.m_nJob<0 || target.m_nJob>=MAX_JOB) return FALSE;
#ifdef __SSVRBANK
	if(target.m_nSlot!=expectedSlot || target.m_nSlot>=MAX_CHARACTER_LIST) return FALSE;
#endif
	target.m_UserTaskBar.Serialize(ar); if(ar.IsOverrun()) return FALSE;
	target.m_Messenger.Serialize(ar); if(ar.IsOverrun()) return FALSE;
	ar>>target.m_dwFlyTime;
	return !ar.IsOverrun() && ar.GetRemaining()==0;
}

void CDPDatabaseSrvr::OnSavePlayer( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
    HandleSavePlayer(ar,dpid,dpidCache,dpidUser,lpBuf,uBufSize,FALSE,FALSE);
}
void CDPDatabaseSrvr::OnSavePlayerTagged( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
    HandleSavePlayer(ar,dpid,dpidCache,dpidUser,lpBuf,uBufSize,TRUE,FALSE);
}
void CDPDatabaseSrvr::OnSavePlayerGuildRejoinV1(CAr& ar,DPID dpid,DPID dpidCache,DPID dpidUser,LPBYTE lpBuf,u_long uBufSize)
{
    if(!GuildRejoinTransactionV1::ItemRouteEnabled)return;
    HandleSavePlayer(ar,dpid,dpidCache,dpidUser,lpBuf,uBufSize,FALSE,TRUE,TRUE);
}
void CDPDatabaseSrvr::OnSavePlayerGuildRenameV1(CAr& ar,DPID dpid,DPID dpidCache,DPID dpidUser,LPBYTE lpBuf,u_long uBufSize)
{
    if(!GuildRenameTransactionV1::ItemRouteEnabled)return;
    HandleSavePlayer(ar,dpid,dpidCache,dpidUser,lpBuf,uBufSize,FALSE,TRUE,FALSE,TRUE);
}
void CDPDatabaseSrvr::OnSavePlayerV3( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
    HandleSavePlayer(ar,dpid,dpidCache,dpidUser,lpBuf,uBufSize,FALSE,TRUE);
}
void CDPDatabaseSrvr::OnSavePlayerTaggedV3( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
    HandleSavePlayer(ar,dpid,dpidCache,dpidUser,lpBuf,uBufSize,TRUE,TRUE);
}
void CDPDatabaseSrvr::SendSaveReceiptV3(DPID dpid,DPID dpidCache,DPID dpidUser,
    DWORD owner,ULONGLONG revision,ULONGLONG expAfter,ULONGLONG sessionId,BOOL accepted,const BYTE saveId[16])
{
    BEFORESENDDUAL(ar,PACKETTYPE_SAVE_RECEIPT_V3,dpidCache,dpidUser);
    ar << owner; ar.Write(&revision,sizeof(revision)); ar.Write(&expAfter,sizeof(expAfter)); ar.Write(&sessionId,sizeof(sessionId)); ar << accepted; ar.Write(saveId,16);
    SEND(ar,this,dpid);
}
void CDPDatabaseSrvr::SendSaveCommitV3(DPID dpid,DPID dpidCache,DPID dpidUser,
    DWORD owner,ULONGLONG revision,ULONGLONG expAfter,ULONGLONG sessionId,DWORD outcome,LONGLONG currentRevision,LONGLONG currentExp,const BYTE saveId[16],ULONGLONG deathDeadline,BYTE guildRejoinOutcome)
{
    BEFORESENDDUAL(ar,PACKETTYPE_SAVE_COMMIT_V3,dpidCache,dpidUser);
    ar << owner; ar.Write(&revision,sizeof(revision)); ar.Write(&expAfter,sizeof(expAfter)); ar.Write(&sessionId,sizeof(sessionId)); ar << outcome; ar.Write(&currentRevision,sizeof(currentRevision)); ar.Write(&currentExp,sizeof(currentExp)); ar.Write(saveId,16); ar.Write(&deathDeadline,sizeof(deathDeadline));
    if(guildRejoinOutcome)ar << guildRejoinOutcome;
    SEND(ar,this,dpid);
}
void CDPDatabaseSrvr::SendExpBoxClaimResultV1(DPID dpid,DPID dpidCache,DPID dpidUser,const ExpBoxClaim174::Result& result)
{
    if(!ExpBoxClaim174::Valid(result))return;
    BEFORESENDDUAL(ar,PACKETTYPE_EXP_BOX_CLAIM_RESULT_V1,dpidCache,dpidUser);
    ar.Write(&result,sizeof(result));
    SEND(ar,this,dpid);
}
void CDPDatabaseSrvr::SendPkGroundResultV1(DPID route,DPID cache,DPID user,
    const BYTE eventId[16],const BYTE claimId[16],DWORD kind,DWORD outcome,
    ULONGLONG revision,BOOL committed,BOOL retired)
{
    if(!route || !eventId || (kind!=UnifiedJournal176::PK_DROP && kind!=UnifiedJournal176::PK_CLAIM))return;
    if(kind==UnifiedJournal176::PK_DROP) {
        BEFORESENDDUAL(reply,PACKETTYPE_PK_GROUND_DROP_RESULT_V1,cache,user);
        reply.Write(eventId,16);reply<<outcome;
        reply.Write(&revision,sizeof(revision));reply<<committed<<retired;
        SEND(reply,this,route);
    } else {
        if(!claimId)return;
        BEFORESENDDUAL(reply,PACKETTYPE_PK_GROUND_CLAIM_RESULT_V1,cache,user);
        reply.Write(eventId,16);reply.Write(claimId,16);reply<<outcome;
        reply.Write(&revision,sizeof(revision));reply<<committed<<retired;
        SEND(reply,this,route);
    }
}
// Called under m_csSaveDelivery. Retry the exact prepared job or reply;
// never rebuild SQL or reapply a cached mover for the same save identity.
static void DeliverSaveV1(CDPDatabaseSrvr& server,SaveDeliveryV1::Entry<PLAYER_SAVE_JOB>& e)
{
    const auto& i=e.request.identity;const auto& binding=i.binding;const auto& route=binding.route;
    if(!g_DbManager.m_saveDelivery.CanNotify(e))return;
    if(e.phase==SaveDeliveryV1::Prepared)
    {
        if(!g_DbManager.m_saveDelivery.PublishPrepared(e,[](PLAYER_SAVE_JOB*& job,bool notify){
            return g_DbManager.TryPublishImmutableSave(job,notify?TRUE:FALSE)!=FALSE;
        }) && g_DbManager.m_saveDelivery.CanNotify(e))
            server.SendSaveReceiptV3(route.server,route.cache,route.user,binding.owner,i.revision,i.after,binding.session,FALSE,i.id.data());
        return;
    }
    server.SendSaveReceiptV3(route.server,route.cache,route.user,binding.owner,i.revision,i.after,binding.session,TRUE,i.id.data());
    if(e.phase!=SaveDeliveryV1::Terminal)return;
    const auto& result=e.result;
    if(SaveDeliveryV1::Success(result)&&result.guildRejoinOutcome==1&&GuildRejoinTransactionV1::Minute(e.request.guildRejoinExpiry))
        g_dpCoreSrvr.SendGuildRejoinResetV1(binding.owner,e.request.guildRejoinExpiry);
    if(SaveDeliveryV1::Success(result)&&result.guildRejoinOutcome==1&&e.request.guildRenameId&&result.guildRenamePublication)
        g_dpCoreSrvr.SendGuildRenameCommittedV1(e.request.guildRenameId,result.guildRenamePublication,e.request.guildPrevious,e.request.guildDesired);
    server.SendSaveCommitV3(route.server,route.cache,route.user,binding.owner,i.revision,i.after,binding.session,
        result.outcome,result.revision,result.exp,i.id.data(),result.deadline,(BYTE)result.guildRejoinOutcome);
    if(result.claimEvent && SaveDeliveryV1::Success(result))
    {
        ExpBoxClaim174::Result claim={ExpBoxClaim174::MAGIC,1,(uint16_t)sizeof(ExpBoxClaim174::Result),
            binding.owner,result.claimEvent,i.revision,binding.session,result.outcome,i.revision+1};
        server.SendExpBoxClaimResultV1(route.server,route.cache,route.user,claim);
    }
}

void CDPDatabaseSrvr::OnSaveDeliveryRelease(CAr& ar,DPID dpid,DPID cache,DPID user,LPBYTE,u_long)
{
    BYTE action=0;DWORD owner=0;ULONGLONG session=0,revision=0,after=0;
    SaveDeliveryV1::SaveId id={};
    ar >> action >> owner;ar.Read(&session,sizeof(session));ar.Read(&revision,sizeof(revision));
    ar.Read(&after,sizeof(after));ar.Read(id.data(),16);
    if(ar.IsOverrun()||ar.GetRemaining()!=0||action>1||!session||!owner)return;
    const SaveDeliveryV1::Binding binding={owner,session,{dpid,cache,user}};
    CMclAutoLock deliveryLock(g_DbManager.m_csSaveDelivery);
    if(action==0 && !revision && !after && !SaveDeliveryV1::HasId(id))
    {
        g_DbManager.m_saveDelivery.CancelJoin(binding);
        g_DbManager.m_saveDelivery.CancelIdle(binding);
    }
    else if(action==1 && g_DbManager.m_saveDelivery.ReleaseLogout({binding,revision,after,id}))
    {
        // Return the exact terminal release identity. Duplicate requests
        // use the bounded completed-release history, never a newer entry.
        BEFORESENDDUAL(out,PACKETTYPE_SAVE_DELIVERY_RELEASE_V1,cache,user);
        out << (BYTE)1 << owner;out.Write(&session,sizeof(session));
        out.Write(&revision,sizeof(revision));out.Write(&after,sizeof(after));
        out.Write(id.data(),16);SEND(out,this,dpid);
    }
}

void CDPDatabaseSrvr::HandleSavePlayer( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize, BOOL tagged, BOOL fenced, BOOL guildRejoin, BOOL guildRename )
{
#ifdef __FV5_FINAL_FVS2
    if(!fenced)return;
#endif
	if(tagged && fenced) WriteLog("EXP_BOX_DB_RECEIVED bytes=%lu",(unsigned long)uBufSize);
	CHAR sPlayer[36]	= { 0, };
	DWORD dwWorldID;
	D3DXVECTOR3 vPos;
	BOOL bLogout = FALSE;

#ifdef __NPP_050308
	ar >> bLogout;
#endif

	ar.ReadString(sPlayer,sizeof(sPlayer));
#ifdef __S0105_ACCOUNT_CACHE
	BYTE nSlot;
	ar >> nSlot;
#endif // __S0105_ACCOUNT_CACHE
	ar >> dwWorldID >> vPos;
    if(ar.IsOverrun() || !sPlayer[0] || (bLogout!=FALSE && bLogout!=TRUE) ||
		!_finite(vPos.x)||!_finite(vPos.y)||!_finite(vPos.z)) { if(tagged && fenced) WriteLog("EXP_BOX_DB_REJECT header"); return; }
#ifdef __S0105_ACCOUNT_CACHE
    if( nSlot >= MAX_CHARACTER_LIST ) return;
#endif

	CMover* pMover = NULL;
	BOOL bFound;
    PLAYER_SAVE_JOB* directJob=NULL;
    ExpBox125::SaveEnvelope saveEnvelope;
    MonsterCollectionV1::State collectionState=MonsterCollectionV1::Empty(0);
    SaveDeliveryV1::Request request={};
    GuildRejoinTransactionV1::SaveTag rejoinTag={};
    GuildRenameTransactionV1::SaveTag renameTag={};
    if(guildRename&&guildRejoin)return;
    SaveDeliveryV1::Entry<PLAYER_SAVE_JOB>* delivery=NULL;
    CMclAutoLock deliveryLock(g_DbManager.m_csSaveDelivery);
    if(fenced)
    {
        if(!lpBuf||uBufSize<=sizeof(saveEnvelope)||uBufSize>UnifiedJournal176::MAX_BYTES){WriteLog("SAVE_ADMISSION_REJECT envelope_bounds");return;}
        memcpy(&saveEnvelope,lpBuf+uBufSize-sizeof(saveEnvelope),sizeof(saveEnvelope));
        if(!ExpBox125::Valid(saveEnvelope)){WriteLog("SAVE_ADMISSION_REJECT envelope");return;}
        request.identity={{saveEnvelope.owner,saveEnvelope.sessionId,{dpid,dpidCache,dpidUser}},
            saveEnvelope.revision,saveEnvelope.expAfter,{}};
        memcpy(request.identity.id.data(),saveEnvelope.saveId,16);
        request.tagged=tagged!=FALSE;request.logout=bLogout!=FALSE;
        if(guildRejoin){
            if(tagged||bLogout||uBufSize<=sizeof(saveEnvelope)+sizeof(collectionState)+sizeof(rejoinTag))return;
            memcpy(&rejoinTag,lpBuf+uBufSize-sizeof(saveEnvelope)-sizeof(collectionState)-sizeof(rejoinTag),sizeof(rejoinTag));
            if(!GuildRejoinTransactionV1::Bound(rejoinTag,saveEnvelope,g_appInfo.dwSys))return;
            memcpy(request.guildRejoinExpiry,rejoinTag.expiry,13);
        }
        if(guildRename){
            if(tagged||bLogout||uBufSize<=sizeof(saveEnvelope)+sizeof(collectionState)+sizeof(renameTag))return;
            memcpy(&renameTag,lpBuf+uBufSize-sizeof(saveEnvelope)-sizeof(collectionState)-sizeof(renameTag),sizeof(renameTag));
            if(!GuildRenameTransactionV1::Bound(renameTag,saveEnvelope,g_appInfo.dwSys))return;
            request.guildRenameId=renameTag.guild;
            memcpy(request.guildPrevious,renameTag.previous,48);memcpy(request.guildDesired,renameTag.desired,48);
        }
        const std::vector<uint8_t> wire(lpBuf,lpBuf+uBufSize);
        if(!SavePair179::HashBytes(wire,request.digest.data()))return;
        const auto probe=g_DbManager.m_saveDelivery.Probe(request,delivery);
#ifdef __S0105_ACCOUNT_CACHE
        if(delivery&&!g_DbManager.m_saveDelivery.AccountMatches(*delivery,sPlayer))return;
#endif
        if(probe==SaveDeliveryV1::RetryPrepared||probe==SaveDeliveryV1::RetryAdmitted||
           probe==SaveDeliveryV1::RetryTerminal)
        {DeliverSaveV1(*this,*delivery);return;}
        if(probe!=SaveDeliveryV1::Fresh)
        {
            SendSaveReceiptV3(dpid,dpidCache,dpidUser,saveEnvelope.owner,saveEnvelope.revision,
                saveEnvelope.expAfter,saveEnvelope.sessionId,FALSE,saveEnvelope.saveId);
            WriteLog("SAVE_DELIVERY_REJECT owner=%u reason=%u",saveEnvelope.owner,(unsigned)probe);return;
        }
    }
    {
	CMclAutoLock cacheLock(g_DbManager.m_AddRemoveLock);
#ifdef __MEM_RELEASE1209
	map<string, CMover*>::iterator it	= g_DbManager.m_2Mover.find( sPlayer );
	if( bFound = ( it != g_DbManager.m_2Mover.end() ) )
	{
		pMover	= it->second;
		
	}
#else	// __MEM_RELEASE1209
#ifdef __S0105_ACCOUNT_CACHE
	ACCOUNT_CACHE* AccountCache;
	map<string, ACCOUNT_CACHE*>::iterator it	= g_DbManager.m_2Account.find( sPlayer );
	if( bFound = ( it != g_DbManager.m_2Account.end() ) )
	{
		AccountCache	= it->second;
		pMover = AccountCache->pMover[nSlot];
	}
#else // __S0105_ACCOUNT_CACHE
	bFound	= g_DbManager.m_2Mover.Lookup( sPlayer, pMover );
#endif // __S0105_ACCOUNT_CACHE
#endif	// __MEM_RELEASE1209

    if( !bFound || !pMover || g_DbManager.m_retiredPlayerIds.count(pMover->m_idPlayer) ) { if(tagged && fenced) WriteLog("EXP_BOX_DB_REJECT cache_lookup account=%s",sPlayer); return; }

	if(!lpBuf || CObj::GetMethod()!=METHOD_NONE || !ar.GetRemaining() || ar.GetRemaining()>uBufSize) { if(tagged && fenced) WriteLog("EXP_BOX_DB_REJECT packet_bounds"); return; }
	const u_int remaining=ar.GetRemaining();
    LPBYTE snapshot=lpBuf+(uBufSize-remaining);
    size_t snapshotBytes=remaining;
    ExpBox125::Tag expBoxTag;
    DWORD expChannelKey=0;
    BOOL hasExpBoxTag=FALSE;
    if(fenced)
    {
        if(snapshotBytes<=sizeof(saveEnvelope)) { if(tagged) WriteLog("EXP_BOX_DB_REJECT envelope_bounds"); return; }
        memcpy(&saveEnvelope,snapshot+snapshotBytes-sizeof(saveEnvelope),sizeof(saveEnvelope));
        if(!ExpBox125::Valid(saveEnvelope)) { if(tagged) WriteLog("EXP_BOX_DB_REJECT envelope"); return; }
        snapshotBytes-=sizeof(saveEnvelope);
        if(snapshotBytes<=sizeof(collectionState))return;
        snapshotBytes-=sizeof(collectionState);
        memcpy(&collectionState,snapshot+snapshotBytes,sizeof(collectionState));
        if(!MonsterCollectionV1::Valid(collectionState,saveEnvelope.owner))
        {WriteLog("MONSTER_COLLECTION_DB_REJECT owner=%u",saveEnvelope.owner);return;}
        if(guildRejoin){
            if(snapshotBytes<=sizeof(rejoinTag))return;
            snapshotBytes-=sizeof(rejoinTag);
            if(memcmp(snapshot+snapshotBytes,&rejoinTag,sizeof(rejoinTag)))return;
        }
        if(guildRename){
            if(snapshotBytes<=sizeof(renameTag))return;
            snapshotBytes-=sizeof(renameTag);
            if(memcmp(snapshot+snapshotBytes,&renameTag,sizeof(renameTag)))return;
        }
    }
    if(tagged)
    {
        // Matched internal World/DB extension; server-provided channel.
        if(!fenced || snapshotBytes<=sizeof(expBoxTag)+sizeof(expChannelKey))return;
        snapshotBytes-=sizeof(expChannelKey);
        memcpy(&expChannelKey,snapshot+snapshotBytes,sizeof(expChannelKey));
        if(!ExpBoxChannelV1::Valid(expChannelKey))
        { WriteLog("EXP_BOX_DB_REJECT channel_key");return; }
        if(snapshotBytes<=sizeof(expBoxTag) ||
           !ExpBox125::Decode(snapshot+snapshotBytes-sizeof(expBoxTag),sizeof(expBoxTag),expBoxTag) ||
           (expBoxTag.kind!=ExpBox125::DEATH_LOSS && expBoxTag.kind!=ExpBox125::CLAIM)) { WriteLog("EXP_BOX_DB_REJECT tag_decode"); return; }
        snapshotBytes-=sizeof(expBoxTag);
        hasExpBoxTag=TRUE;
        WriteLog("EXP_BOX_DB_TAG owner=%u rev=%I64u event=%I64u amount=%I64u",expBoxTag.owner,expBoxTag.revision,expBoxTag.event,expBoxTag.amount);
    }
    CMclAutoLock moverLock(pMover->m_AccessLock);
	const u_long expectedId=pMover->m_idPlayer;
	char expectedName[sizeof(pMover->m_szName)]={0};
	if(strnlen(pMover->m_szName,sizeof(expectedName))>=sizeof(expectedName)) return;
	strcpy_s(expectedName,pMover->m_szName);
#ifdef __SSVRBANK
	const BYTE expectedSlot=pMover->m_nSlot;
#ifdef __S0105_ACCOUNT_CACHE
	if(expectedSlot!=nSlot) return;
#endif
#endif
	// Decode into an unattached DB-only mover first. No cache publication on malformed input.
	CMover pending;
	CAr preflight(snapshot,(u_int)snapshotBytes);
	if(!ReadSaveSnapshot(preflight,pending,expectedId,expectedName
#ifdef __SSVRBANK
		,expectedSlot
#endif
		)) { WriteLog("OnSavePlayer: rejected malformed snapshot"); return; }
    if(fenced && (saveEnvelope.owner!=expectedId || saveEnvelope.expAfter!=(uint64_t)pending.m_nExp1)) { if(tagged) WriteLog("EXP_BOX_DB_REJECT envelope_snapshot owner=%u expected=%u after=%I64u snapshot=%I64d",saveEnvelope.owner,expectedId,saveEnvelope.expAfter,(LONGLONG)pending.m_nExp1); return; }
    if(guildRejoin){
        if(!GuildRejoinTransactionV1::ExactBefore(rejoinTag,GuildRejoinDbInventoryV1::Inspect(pending.m_Inventory,rejoinTag.slot))||
            !prj.GetItemProp(rejoinTag.item))return;
    }
    if(guildRename&&(!GuildRenameTransactionV1::ExactBefore(renameTag,
        GuildRejoinDbInventoryV1::InspectRename(pending.m_Inventory,renameTag.slot))||
        !prj.GetItemProp(renameTag.item)))return;
    if(fenced && hasExpBoxTag && (expBoxTag.revision!=saveEnvelope.revision ||
        expBoxTag.expBefore!=saveEnvelope.expBefore || expBoxTag.expAfter!=saveEnvelope.expAfter)) { WriteLog("EXP_BOX_DB_REJECT tag_envelope"); return; }
    if(hasExpBoxTag)
    {
        if(expBoxTag.owner!=expectedId || expBoxTag.expAfter!=(uint64_t)pending.m_nExp1 ||
           !expBoxTag.world || (expBoxTag.kind==ExpBox125::CLAIM &&
           (expBoxTag.amount==0 || expBoxTag.expAfter<expBoxTag.expBefore ||
            expBoxTag.expAfter-expBoxTag.expBefore!=expBoxTag.amount))) { WriteLog("EXP_BOX_DB_REJECT tag_snapshot"); return; }
        map<DWORD, ExpBox125::Tag>::const_iterator oldTag=g_DbManager.m_pendingExpBoxTags.find(expectedId);
        if(oldTag!=g_DbManager.m_pendingExpBoxTags.end() && oldTag->second.event!=expBoxTag.event) { WriteLog("EXP_BOX_DB_REJECT prior_tag owner=%u",expectedId); return; }
    }
    // Replay the same checked wire bytes to preserve existing cache object identity and non-wire fields.
    char bankPass[sizeof(pMover->m_szBankPass)]; memcpy(bankPass,pMover->m_szBankPass,sizeof(bankPass));
	CAr replay(snapshot,(u_int)snapshotBytes);
	const BOOL applied=ReadSaveSnapshot(replay,*pMover,expectedId,expectedName
#ifdef __SSVRBANK
		,expectedSlot
#endif
		);
	memcpy(pMover->m_szBankPass,bankPass,sizeof(bankPass));
	if(!applied) { WriteLog("OnSavePlayer: validated replay failed; dirty publication suppressed"); return; }
	 pMover->m_fAngle=0.0f;
#ifdef __MEM_RELEASE1209
	pMover->Access();
#endif
#ifdef __S0105_ACCOUNT_CACHE
	if(bLogout) AccountCache->SetState(ACSTATE_INITIAL);
#endif
	pMover->m_dwWorldID		= dwWorldID;
	pMover->m_vPos	= vPos;
	
	// 여기서 MODE 변경-ATA2K
	pMover->m_dwMode &= ~FRESH_MODE;
	if(hasExpBoxTag) g_DbManager.m_pendingExpBoxTags[expectedId]=expBoxTag;

#ifdef __S0105_ACCOUNT_CACHE
	for( int k = 0 ; k < 3 ; ++k )
	{
//		AccountCache->m_Bank[k] = pMover->m_Bank[k];
		AccountCache->m_Bank[k].Copy( pMover->m_Bank[k] );
		AccountCache->m_idPlayerBank[k] = pMover->m_idPlayerBank[k];
		AccountCache->m_dwGoldBank[k] = pMover->m_dwGoldBank[k];
	}
#endif // __S0105_ACCOUNT_CACHE

#ifdef __PERIODIC_0513
	if( bLogout )
		pMover->m_dwPeriodicTick	= 0;
#endif	// __PERIODIC_0513
	

    if(fenced)
    {
        if(!hasExpBoxTag && g_DbManager.m_pendingExpBoxTags.count(expectedId)){WriteLog("SAVE_ADMISSION_REJECT prior_tag owner=%u",expectedId);return;}
        if(guildRejoin&&!GuildRejoinTransactionV1::ExactBefore(rejoinTag,
            GuildRejoinDbInventoryV1::Inspect(pMover->m_Inventory,rejoinTag.slot)))return;
        if(guildRename&&!GuildRenameTransactionV1::ExactBefore(renameTag,
            GuildRejoinDbInventoryV1::InspectRename(pMover->m_Inventory,renameTag.slot)))return;
        directJob=new PLAYER_SAVE_JOB;
        directJob->routeServer=dpid; directJob->routeCache=dpidCache; directJob->routeUser=dpidUser;
        if(!g_DbManager.BuildFencedSave(pMover,saveEnvelope,*directJob))
        { WriteLog("SAVE_ADMISSION_REJECT build_fenced_save owner=%u",expectedId); delete directJob; return; }
        if(hasExpBoxTag)
        {
            // Include the origin in immutable SQL before FVS2 hashing.
            const char* prefix="EXEC dbo.EXP_BOX_APPLY_V2 ";
            if(directJob->statements.empty() ||
               directJob->statements.back().compare(0,strlen(prefix),prefix)!=0)
            {delete directJob;return;}
            char parameter[64];
            sprintf_s(parameter,sizeof(parameter),",@channel_key=%u",expChannelKey);
            directJob->statements.back()+=parameter;
        }
        // Insert before the original final EXP advance. The resulting
        // SQL is part of the existing immutable save identity and replay.
        char collectionSql[256];
        if(directJob->statements.size()>=SaveJournal::MAX_STATEMENTS ||
           sprintf_s(collectionSql,sizeof(collectionSql),
             "EXEC dbo.MONSTER_COLLECTION_SAVE_V1 %u,%I64u,%u,%u,%u,%u,%u",
             collectionState.owner,saveEnvelope.revision,collectionState.smallCount,
             collectionState.normalCount,collectionState.captainCount,collectionState.giantCount,
             collectionState.unlocked)<0)
        {delete directJob;return;}
        directJob->statements.insert(directJob->statements.end()-1,collectionSql);
        if(guildRejoin||guildRename){
            // Freeze both native U1 alternatives in one immutable save.
            GuildRejoinSaveSqlV1::Reset reset={};GuildRenameSaveSqlV1::Rename change={};
            char sql[384]={};
            const bool decision=guildRename?
                (GuildRenameSaveSqlV1::FromTag(renameTag,change)&&GuildRenameSaveSqlV1::Format(change,sql,sizeof(sql))):
                (GuildRejoinSaveSqlV1::FromTag(rejoinTag,reset)&&GuildRejoinSaveSqlV1::Format(reset,sql,sizeof(sql)));
            if(directJob->statements.size()+2>SaveJournal::MAX_STATEMENTS||!decision){
                delete directJob;return;
            }
            const DWORD slot=guildRename?change.slot:reset.slot;
            const DWORD serial=guildRename?change.serial:reset.serial;
            const DWORD count=guildRename?change.count:reset.count;
            const DWORD itemId=guildRename?GuildRenameTransactionV1::ScrollItem:GuildRejoinTransactionV1::ScrollItem;
            CItemContainer<CItemElem> original;
            original.SetItemContainer(pMover->m_Inventory.m_dwItemType,pMover->m_Inventory.m_dwIndexNum,
                pMover->m_Inventory.m_dwItemMax-pMover->m_Inventory.m_dwIndexNum);
            if(!PkInventoryCloneV1::CopyExact(pMover->m_Inventory,original)){
                delete directJob;return;
            }
            PLAYER_SAVE_JOB projected;
            const bool removed=GuildRejoinDbInventoryV1::Consume(pMover->m_Inventory,slot,serial,count,itemId);
            const bool built=removed&&g_DbManager.BuildFencedSave(pMover,saveEnvelope,projected);
            const bool restored=PkInventoryCloneV1::CopyExact(original,pMover->m_Inventory);
            if(!restored){WriteError("GUILD_REJOIN_DB_PROJECTION_RESTORE_FAILED owner=%u",expectedId);ExitProcess(ERROR_INVALID_DATA);}
            // Collection SQL was appended to directJob only. Require all
            // other native statements, apart from the one U1, to be identical.
            if(!built||projected.statements.size()+1!=directJob->statements.size()||
                projected.statements.size()<2||!GuildRejoinSaveSqlV1::U1(projected.statements[1])||
                !GuildRejoinSaveSqlV1::U1(directJob->statements[1])){
                delete directJob;return;
            }
            for(size_t i=0;i<projected.statements.size();++i){
                const size_t k=i+1==projected.statements.size()?i+1:i;
                if(i!=1&&projected.statements[i]!=directJob->statements[k]){
                    delete directJob;return;
                }
            }
            const std::string consumed=projected.statements[1];
            directJob->statements.insert(directJob->statements.begin()+1,sql);
            directJob->statements.insert(directJob->statements.begin()+3,consumed);
        }
    }
    else
    {
#ifdef __S0105_ACCOUNT_CACHE
        g_DbManager.PostSavePlayer(sPlayer,nSlot);
#else
        g_DbManager.PostSavePlayer(sPlayer);
#endif
    }
    } // Drop cache and mover locks before durable disk I/O.
    if(fenced)
    {
        const BOOL hasTag=directJob->hasExpBoxTag;
        const ULONGLONG event=hasTag?directJob->expBoxTag.event:0;
        if(!g_DbManager.m_saveDelivery.Prepare(request,std::unique_ptr<PLAYER_SAVE_JOB>(directJob),delivery))
        {WriteError("SAVE_DELIVERY_PREPARE_INVARIANT owner=%u",saveEnvelope.owner);return;}
        if(hasTag)
        {
            CMclAutoLock cacheLock(g_DbManager.m_AddRemoveLock);
            auto oldTag=g_DbManager.m_pendingExpBoxTags.find(saveEnvelope.owner);
            if(oldTag!=g_DbManager.m_pendingExpBoxTags.end() && oldTag->second.event==event)
                g_DbManager.m_pendingExpBoxTags.erase(oldTag);
        }
        DeliverSaveV1(*this,*delivery);
    }
}

void CDPDatabaseSrvr::OnSaveConcurrentUserNumber( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
#ifdef __TOOMANY_PENDINGLOG1115
	if( CDbManager::IsTooManyPending() )
		return;
#endif	// __TOOMANY_PENDINGLOG1115
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus = g_DbManager.m_pDbIOData->Alloc();
	DB_COPY_PACKET( lpDbOverlappedPlus, lpBuf, uBufSize );
	lpDbOverlappedPlus->uBufSize	= uBufSize;

	CAr arRead( lpBuf, uBufSize );
	lpDbOverlappedPlus->dpid	= dpid;
	lpDbOverlappedPlus->dpidCache	= dpidCache;
	lpDbOverlappedPlus->dpidUser	= dpidUser;
	lpDbOverlappedPlus->nQueryMode	= SAVECONCURRENTUSERNUMBER;
	PostQueuedCompletionStatus( g_DbManager.m_hIOCPPut, 1, NULL, &lpDbOverlappedPlus->Overlapped );
}

void CDPDatabaseSrvr::OnLogPlayConnect( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
#ifdef __TOOMANY_PENDINGLOG1115
	if( CDbManager::IsTooManyPending() )
		return;
#endif	// __TOOMANY_PENDINGLOG1115
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus = g_DbManager.m_pDbIOData->Alloc();
	DB_COPY_PACKET( lpDbOverlappedPlus, lpBuf, uBufSize );
	lpDbOverlappedPlus->uBufSize	= uBufSize;
	lpDbOverlappedPlus->dpid	= dpid;
	lpDbOverlappedPlus->dpidCache	= dpidCache;
	lpDbOverlappedPlus->dpidUser	= dpidUser;
	lpDbOverlappedPlus->nQueryMode	= LOG_PLAY_CONNECT;
	PostQueuedCompletionStatus( g_DbManager.m_hIOCPPut, 1, NULL, &lpDbOverlappedPlus->Overlapped );
}

void CDPDatabaseSrvr::OnLogPlayDeath( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
#ifdef __TOOMANY_PENDINGLOG1115
	if( CDbManager::IsTooManyPending() )
		return;
#endif	// __TOOMANY_PENDINGLOG1115
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus = g_DbManager.m_pDbIOData->Alloc();
	DB_COPY_PACKET( lpDbOverlappedPlus, lpBuf, uBufSize );
	lpDbOverlappedPlus->uBufSize	= uBufSize;
	lpDbOverlappedPlus->dpid	= dpid;
	lpDbOverlappedPlus->dpidCache	= dpidCache;
	lpDbOverlappedPlus->dpidUser	= dpidUser;
	lpDbOverlappedPlus->nQueryMode	= LOG_PLAY_DEATH;
	PostQueuedCompletionStatus( g_DbManager.m_hIOCPPut, 1, NULL, &lpDbOverlappedPlus->Overlapped );
}

void CDPDatabaseSrvr::OnLogLevelUp( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
#ifdef __TOOMANY_PENDINGLOG1115
	if( CDbManager::IsTooManyPending() )
		return;
#endif	// __TOOMANY_PENDINGLOG1115
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus = g_DbManager.m_pDbIOData->Alloc();
	DB_COPY_PACKET( lpDbOverlappedPlus, lpBuf, uBufSize );
	lpDbOverlappedPlus->uBufSize	= uBufSize;
	lpDbOverlappedPlus->dpid	= dpid;
	lpDbOverlappedPlus->dpidCache	= dpidCache;
	lpDbOverlappedPlus->dpidUser	= dpidUser;
	lpDbOverlappedPlus->nQueryMode	= LOG_LEVELUP;
	PostQueuedCompletionStatus( g_DbManager.m_hIOCPPut, 1, NULL, &lpDbOverlappedPlus->Overlapped );
}

void CDPDatabaseSrvr::OnLogServerDeath( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
#ifdef __TOOMANY_PENDINGLOG1115
	if( CDbManager::IsTooManyPending() )
		return;
#endif	// __TOOMANY_PENDINGLOG1115
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus = g_DbManager.m_pDbIOData->Alloc();
	DB_COPY_PACKET( lpDbOverlappedPlus, lpBuf, uBufSize );
	lpDbOverlappedPlus->uBufSize	= uBufSize;
	lpDbOverlappedPlus->dpid	= dpid;
	lpDbOverlappedPlus->dpidCache	= dpidCache;
	lpDbOverlappedPlus->dpidUser	= dpidUser;
	lpDbOverlappedPlus->nQueryMode	= LOG_SERVER_DEATH;
	PostQueuedCompletionStatus( g_DbManager.m_hIOCPPut, 1, NULL, &lpDbOverlappedPlus->Overlapped );
}

void CDPDatabaseSrvr::OnLogUniqueItem( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
#ifdef __TOOMANY_PENDINGLOG1115
	if( CDbManager::IsTooManyPending() )
		return;
#endif	// __TOOMANY_PENDINGLOG1115
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus = g_DbManager.m_pDbIOData->Alloc();
	DB_COPY_PACKET( lpDbOverlappedPlus, lpBuf, uBufSize );
	lpDbOverlappedPlus->uBufSize	= uBufSize;
	lpDbOverlappedPlus->dpid	= dpid;
	lpDbOverlappedPlus->dpidCache	= dpidCache;
	lpDbOverlappedPlus->dpidUser	= dpidUser;
	lpDbOverlappedPlus->nQueryMode	= LOG_UNIQUEITEM;
	PostQueuedCompletionStatus( g_DbManager.m_hIOCPPut, 1, NULL, &lpDbOverlappedPlus->Overlapped );
}

void CDPDatabaseSrvr::OnLogItem( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
#ifdef __TOOMANY_PENDINGLOG1115
	if( CDbManager::IsTooManyPending() )
		return;
#endif	// __TOOMANY_PENDINGLOG1115
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus = g_DbManager.m_pDbIOData->Alloc();
	DB_COPY_PACKET( lpDbOverlappedPlus, lpBuf, uBufSize );
	lpDbOverlappedPlus->uBufSize	= uBufSize;
	lpDbOverlappedPlus->dpid	= dpid;
	lpDbOverlappedPlus->dpidCache	= dpidCache;
	lpDbOverlappedPlus->dpidUser	= dpidUser;
	lpDbOverlappedPlus->nQueryMode	= LOG_ITEM;
	PostQueuedCompletionStatus( g_DbManager.m_hIOCPPut, 1, NULL, &lpDbOverlappedPlus->Overlapped );
}

void CDPDatabaseSrvr::OnLogQuest( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
#ifdef __TOOMANY_PENDINGLOG1115
	if( CDbManager::IsTooManyPending() )
		return;
#endif	// __TOOMANY_PENDINGLOG1115
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus = g_DbManager.m_pDbIOData->Alloc();
	DB_COPY_PACKET( lpDbOverlappedPlus, lpBuf, uBufSize );
	lpDbOverlappedPlus->uBufSize	= uBufSize;
	lpDbOverlappedPlus->dpid	= dpid;
	lpDbOverlappedPlus->dpidCache	= dpidCache;
	lpDbOverlappedPlus->dpidUser	= dpidUser;
	lpDbOverlappedPlus->nQueryMode	= LOG_QUEST;
	PostQueuedCompletionStatus( g_DbManager.m_hIOCPPut, 1, NULL, &lpDbOverlappedPlus->Overlapped );	
}

void CDPDatabaseSrvr::OnChangeBankPass( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	if(!lpBuf || !uBufSize) return;
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus = g_DbManager.m_pDbIOData->Alloc();
	if(!lpDbOverlappedPlus) { WriteLog("Bank password request allocation failed"); return; }
	DB_COPY_PACKET( lpDbOverlappedPlus, lpBuf, uBufSize );
	lpDbOverlappedPlus->uBufSize	= uBufSize;
	lpDbOverlappedPlus->dpid	= dpid;
	lpDbOverlappedPlus->dpidCache	= dpidCache;
	lpDbOverlappedPlus->dpidUser	= dpidUser;
	lpDbOverlappedPlus->nQueryMode	= CHANGE_BANKPASS;
	if(!PostQueuedCompletionStatus(g_DbManager.m_hIOCPPut,1,0,&lpDbOverlappedPlus->Overlapped))
	{
		WriteLog("Bank password request queue rejected");
		g_DbManager.m_pDbIOData->Free(lpDbOverlappedPlus);
	}	
}

void CDPDatabaseSrvr::OnGammaChat( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
#ifdef __TOOMANY_PENDINGLOG1115
	if( CDbManager::IsTooManyPending() )
		return;
#endif	// __TOOMANY_PENDINGLOG1115
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus = g_DbManager.m_pDbIOData->Alloc();
	DB_COPY_PACKET( lpDbOverlappedPlus, lpBuf, uBufSize );
	lpDbOverlappedPlus->uBufSize	= uBufSize;
	lpDbOverlappedPlus->dpid	= dpid;
	lpDbOverlappedPlus->dpidCache	= dpidCache;
	lpDbOverlappedPlus->dpidUser	= dpidUser;
	lpDbOverlappedPlus->nQueryMode	= GAMEMA_CHAT;
	PostQueuedCompletionStatus( g_DbManager.m_hIOCPPut, 1, NULL, &lpDbOverlappedPlus->Overlapped );		
}
/*
#ifdef __J0315
void CDPDatabaseSrvr::OnFrequency( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus = g_DbManager.m_pDbIOData->Alloc();
	DB_COPY_PACKET( lpDbOverlappedPlus, lpBuf, uBufSize );
	lpDbOverlappedPlus->uBufSize	= uBufSize;
	lpDbOverlappedPlus->dpid	= dpid;
	lpDbOverlappedPlus->dpidCache	= dpidCache;
	lpDbOverlappedPlus->dpidUser	= dpidUser;
	lpDbOverlappedPlus->nQueryMode	= INSERT_FREQUENCY;
	PostQueuedCompletionStatus( g_DbManager.m_hIOCPPut, 1, NULL, &lpDbOverlappedPlus->Overlapped );		
}
#endif	// __J0315
*/
void CDPDatabaseSrvr::OnLogPkPvp( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
#ifdef __TOOMANY_PENDINGLOG1115
	if( CDbManager::IsTooManyPending() )
		return;
#endif	// __TOOMANY_PENDINGLOG1115
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus = g_DbManager.m_pDbIOData->Alloc();
	DB_COPY_PACKET( lpDbOverlappedPlus, lpBuf, uBufSize );
	lpDbOverlappedPlus->uBufSize = uBufSize;
	lpDbOverlappedPlus->dpid	= dpid;
	lpDbOverlappedPlus->dpidCache	= dpidCache;
	lpDbOverlappedPlus->dpidUser	= dpidUser;
	lpDbOverlappedPlus->nQueryMode	= LOG_PK_PVP;
	PostQueuedCompletionStatus( g_DbManager.m_hIOCPPut, 1, NULL, &lpDbOverlappedPlus->Overlapped );
}

#ifdef __SCHOOL0701
void CDPDatabaseSrvr::OnLogSchool( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
#ifdef __TOOMANY_PENDINGLOG1115
	if( CDbManager::IsTooManyPending() )
		return;
#endif	// __TOOMANY_PENDINGLOG1115
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus = g_DbManager.m_pDbIOData->Alloc();
	DB_COPY_PACKET( lpDbOverlappedPlus, lpBuf, uBufSize );
	lpDbOverlappedPlus->uBufSize = uBufSize;
	lpDbOverlappedPlus->dpid	= dpid;
	lpDbOverlappedPlus->dpidCache	= dpidCache;
	lpDbOverlappedPlus->dpidUser	= dpidUser;
	lpDbOverlappedPlus->nQueryMode	= LOG_SCHOOL;
	PostQueuedCompletionStatus( g_DbManager.m_hIOCPPut, 1, NULL, &lpDbOverlappedPlus->Overlapped );
}
#endif // __SCHOOL0701

#ifdef __NEWGUILD
void CDPDatabaseSrvr::OnQueryGuildBank( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus = g_DbManager.m_pDbIOData->Alloc();
	DB_COPY_PACKET( lpDbOverlappedPlus, lpBuf, uBufSize );
	lpDbOverlappedPlus->uBufSize	= uBufSize;
	lpDbOverlappedPlus->dpid		= dpid;
	lpDbOverlappedPlus->dpidCache	= dpidCache;
	lpDbOverlappedPlus->dpidUser	= dpidUser;
	lpDbOverlappedPlus->nQueryMode	= GUILD_BANK_QUERY;
	PostQueuedCompletionStatus( g_DbManager.m_hIOCPGuild, 1, NULL, &lpDbOverlappedPlus->Overlapped );

	// 길드창고를 쿼리한다.
//	g_DbManager.OpenGuildBank(dpid);
}

//*
#ifdef __H0621_GUILDRANK__
void CDPDatabaseSrvr::OnUpdateGuildRanking( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus = g_DbManager.m_pDbIOData->Alloc();
	DB_COPY_PACKET( lpDbOverlappedPlus, lpBuf, uBufSize );
	lpDbOverlappedPlus->uBufSize	= uBufSize;
	lpDbOverlappedPlus->dpid		= dpid;
	lpDbOverlappedPlus->dpidCache	= dpidCache;
	lpDbOverlappedPlus->dpidUser	= dpidUser;
	lpDbOverlappedPlus->nQueryMode	= GUILD_RANKING_UPDATE;
	PostQueuedCompletionStatus( g_DbManager.m_hIOCPGuild, 1, NULL, &lpDbOverlappedPlus->Overlapped );
}

#ifdef __H0809_GUILDRANK__
void CDPDatabaseSrvr::OnUpdateGuildRankingDB( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus = g_DbManager.m_pDbIOData->Alloc();
	DB_COPY_PACKET( lpDbOverlappedPlus, lpBuf, uBufSize );
	lpDbOverlappedPlus->uBufSize	= uBufSize;
	lpDbOverlappedPlus->dpid		= dpid;
	lpDbOverlappedPlus->dpidCache	= dpidCache;
	lpDbOverlappedPlus->dpidUser	= dpidUser;
	lpDbOverlappedPlus->nQueryMode	= GUILD_RANKING_UPDATE_DB;
	PostQueuedCompletionStatus( g_DbManager.m_hIOCPGuild, 1, NULL, &lpDbOverlappedPlus->Overlapped );
}
#endif//__H0809_GUILDRANK__
#endif	// __H0621_GUILDRANK__
//*/

void CDPDatabaseSrvr::OnGuildBankUpdate( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus = g_DbManager.m_pDbIOData->Alloc();
	DB_COPY_PACKET( lpDbOverlappedPlus, lpBuf, uBufSize );
	lpDbOverlappedPlus->uBufSize	= uBufSize;
	lpDbOverlappedPlus->dpid		= dpid;
	lpDbOverlappedPlus->dpidCache	= dpidCache;
	lpDbOverlappedPlus->dpidUser	= dpidUser;
	lpDbOverlappedPlus->nQueryMode	= GUILD_BANK_UPDAATE;
	PostQueuedCompletionStatus( g_DbManager.m_hIOCPGuild, 1, NULL, &lpDbOverlappedPlus->Overlapped );
}

void CDPDatabaseSrvr::OnGuildRealPay( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	TRACE( "D CDPCoreSrvr::OnGuildRealPay\n" );
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus		= g_DbManager.m_pDbIOData->Alloc();
	DB_COPY_PACKET( lpDbOverlappedPlus, lpBuf, uBufSize );
	lpDbOverlappedPlus->uBufSize	= uBufSize;
	lpDbOverlappedPlus->dpid		= dpid;
	lpDbOverlappedPlus->dpidCache	= dpidCache;
	lpDbOverlappedPlus->dpidUser	= dpidUser;
	lpDbOverlappedPlus->nQueryMode	= UPDATE_GUILD_REALPAY;
	PostQueuedCompletionStatus( g_DbManager.m_hIOCPGuild, 1, NULL, &lpDbOverlappedPlus->Overlapped );
}
void CDPDatabaseSrvr::OnGuildContribution( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus		= g_DbManager.m_pDbIOData->Alloc();
	DB_COPY_PACKET( lpDbOverlappedPlus, lpBuf, uBufSize );
	lpDbOverlappedPlus->uBufSize	= uBufSize;
	lpDbOverlappedPlus->dpid		= dpid;
	lpDbOverlappedPlus->dpidCache	= dpidCache;
	lpDbOverlappedPlus->dpidUser	= dpidUser;
	lpDbOverlappedPlus->nQueryMode	= UPDATE_GUILD_CONTRIBUTION;
	PostQueuedCompletionStatus( g_DbManager.m_hIOCPGuild, 1, NULL, &lpDbOverlappedPlus->Overlapped );
}
#endif	// __NEWGUILD

#ifdef __SCHOOL0701
void CDPDatabaseSrvr::OnSchoolReport( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
#ifdef __TOOMANY_PENDINGLOG1115
	if( CDbManager::IsTooManyPending() )
		return;
#endif	// __TOOMANY_PENDINGLOG1115
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus		= g_DbManager.m_pDbIOData->Alloc();
	DB_COPY_PACKET( lpDbOverlappedPlus, lpBuf, uBufSize );
	lpDbOverlappedPlus->uBufSize	= uBufSize;
//	lpDbOverlappedPlus->dpid	= dpid;
//	lpDbOverlappedPlus->dpidCache	= dpidCache;
//	lpDbOverlappedPlus->dpidUser	= dpidUser;
	lpDbOverlappedPlus->nQueryMode	= SCHOOL_REPORT;
	PostQueuedCompletionStatus(  g_DbManager.m_hIOCPPut, 1, NULL, &lpDbOverlappedPlus->Overlapped );
}
#endif	// __SCHOOL0701

#ifdef __CHARGEDITEM0728
void CDPDatabaseSrvr::OnBuyingInfo( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	OutputDebugString( "DATABASESERVER.EXE\t// recv from world" );

	BUYING_INFO2 bi2;
	memset( &bi2, 0, sizeof(bi2) );
	DWORD sn;
	ar.Read( (void*)&bi2, sizeof(BUYING_INFO2) );
	ar >> sn;
	if( ar.IsOverrun() ) return;
	g_dpAccountClient.SendBuyingInfo( &bi2, sn );
}

#endif	// __CHARGEDITEM0728

#ifdef __SERVERBATTLE0828
void CDPDatabaseSrvr::OnOpenBattleServer( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	{
		BEFORESEND( ar, PACKETTYPE_OPEN_BATTLESERVER );
		SEND( ar, &g_dpAccountClient, DPID_SERVERPLAYER );
	}
}

void CDPDatabaseSrvr::OnCloseBattleServer( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	{
		BEFORESEND( ar, PACKETTYPE_CLOSE_BATTLESERVER );
		SEND( ar, &g_dpAccountClient, DPID_SERVERPLAYER );
	}
}
/*
void CDPDatabaseSrvr::OnJoinBattleServer( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus = g_DbManager.m_pDbIOData->Alloc();
	DB_COPY_PACKET( lpDbOverlappedPlus, lpBuf, uBufSize );
	lpDbOverlappedPlus->uBufSize	= uBufSize;

//	CAr arRead( lpBuf, uBufSize );
	lpDbOverlappedPlus->dpid	= dpid;
	lpDbOverlappedPlus->dpidCache	= dpidCache;
	lpDbOverlappedPlus->dpidUser	= dpidUser;
	lpDbOverlappedPlus->nQueryMode	= JOIN_BATTLESERVER;
	PostQueuedCompletionStatus( g_DbManager.m_hIOCPPut, 1, NULL, &lpDbOverlappedPlus->Overlapped );
}
*/
#endif	// __SERVERBATTLE0828

#ifdef __GUILDQUEST0826
void CDPDatabaseSrvr::OnQueryGuildQuest( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus = g_DbManager.m_pDbIOData->Alloc();
	DB_COPY_PACKET( lpDbOverlappedPlus, lpBuf, uBufSize );
	lpDbOverlappedPlus->uBufSize	= uBufSize;
	lpDbOverlappedPlus->dpid		= dpid;
	lpDbOverlappedPlus->nQueryMode	= QM_QUERYGUILDQUEST;
	PostQueuedCompletionStatus( g_DbManager.m_hIOCPGuild, 1, NULL, &lpDbOverlappedPlus->Overlapped );
}

void CDPDatabaseSrvr::OnInsertGuildQuest( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus		= g_DbManager.m_pDbIOData->Alloc();
	DB_COPY_PACKET( lpDbOverlappedPlus, lpBuf, uBufSize );
	lpDbOverlappedPlus->uBufSize	= uBufSize;
	lpDbOverlappedPlus->nQueryMode	= QM_INSERTGUILDQUEST;
	PostQueuedCompletionStatus( g_DbManager.m_hIOCPGuild, 1, NULL, &lpDbOverlappedPlus->Overlapped );
}

void CDPDatabaseSrvr::OnUpdateGuildQuest( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus		= g_DbManager.m_pDbIOData->Alloc();
	DB_COPY_PACKET( lpDbOverlappedPlus, lpBuf, uBufSize );
	lpDbOverlappedPlus->uBufSize	= uBufSize;
	lpDbOverlappedPlus->nQueryMode	= QM_UPDATEGUILDQUEST;
	PostQueuedCompletionStatus( g_DbManager.m_hIOCPGuild, 1, NULL, &lpDbOverlappedPlus->Overlapped );
}

#ifdef __REMOVEGUILDQUEST0302
void CDPDatabaseSrvr::OnDeleteGuildQuest( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus		= g_DbManager.m_pDbIOData->Alloc();
	DB_COPY_PACKET( lpDbOverlappedPlus, lpBuf, uBufSize );
	lpDbOverlappedPlus->uBufSize	= uBufSize;
	lpDbOverlappedPlus->nQueryMode	= QM_DELETEGUILDQUEST;
	PostQueuedCompletionStatus( g_DbManager.m_hIOCPGuild, 1, NULL, &lpDbOverlappedPlus->Overlapped );
}
#endif	// __REMOVEGUILDQUEST0302

#endif	// __GUILDQUEST0826

#ifdef __J0519
void CDPDatabaseSrvr::OnQuerySetPlayerName( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	OutputDebugString( "DATABASESERVER.EXE\t// PACKETTYPE_QUERYSETPLAYERNAME" );
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus		= g_DbManager.m_pDbIOData->Alloc();
	DB_COPY_PACKET( lpDbOverlappedPlus, lpBuf, uBufSize );
	lpDbOverlappedPlus->uBufSize	= uBufSize;
	lpDbOverlappedPlus->nQueryMode	= QM_SET_PLAYER_NAME;
	PostQueuedCompletionStatus( g_DbManager.m_hIOCPPut, 1, NULL, &lpDbOverlappedPlus->Overlapped );
}
#endif	// __J0519


CDPDatabaseSrvr	g_DPDBSrvr;
#include "../_PendingPk/Database/PkDropAdmission179.inl"
void CDPDatabaseSrvr::ApplyGuildRejoinCacheV1(DWORD owner,DWORD slot,DWORD serial,DWORD count,DWORD itemId)
{
    CMclAutoLock cacheLock(g_DbManager.m_AddRemoveLock);
    CMover* mover=FindPkOwner179(owner);
    if(!mover)return; // Disconnected: next authenticated join loads SQL.
    CMclAutoLock moverLock(mover->m_AccessLock);
    if(!GuildRejoinDbInventoryV1::Consume(mover->m_Inventory,slot,serial,count,itemId))
        WriteError("GUILD_REJOIN_DB_CACHE_PROJECTION_MISMATCH owner=%u slot=%u",owner,slot);
}
#include "../_PendingPk/Database/PkRecoveryAdmission180.inl"
