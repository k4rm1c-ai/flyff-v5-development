#include "stdafx.h"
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
	CAr ar1;
	ar1 << PACKETTYPE_JOIN;
	ar1.Write( lpBuf, uBufSize );
	ar1 << dpid << dpidCache << dpidUser;
#ifdef __BILLING0712
	ar1 << (DWORD)0;	// retrieve dwBilling;
#endif	// __BILLING0712

	int nBlockSize;
	LPBYTE pBlock	= ar1.GetBuffer( &nBlockSize );
	g_dpAccountClient.Send( pBlock, nBlockSize, DPID_SERVERPLAYER );
}

void CDPDatabaseSrvr::OnSavePlayer( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CHAR sPlayer[36]	= { 0, };
	DWORD dwWorldID;
	D3DXVECTOR3 vPos;
	BOOL bLogout = FALSE;

#ifdef __NPP_050308
	ar >> bLogout;
#endif

	ar.ReadString( sPlayer );
#ifdef __S0105_ACCOUNT_CACHE
	BYTE nSlot;
	ar >> nSlot;
#endif // __S0105_ACCOUNT_CACHE
	ar >> dwWorldID >> vPos;
    if( ar.IsOverrun() ) return;
#ifdef __S0105_ACCOUNT_CACHE
    if( nSlot >= MAX_CHARACTER_LIST ) return;
#endif

	CMover* pMover = NULL;
	BOOL bFound;
	CMclAutoLock cacheLock(g_DbManager.m_AddRemoveLock);
#ifdef __MEM_RELEASE1209
	map<string, CMover*>::iterator it	= g_DbManager.m_2Mover.find( sPlayer );
	if( bFound = ( it != g_DbManager.m_2Mover.end() ) )
	{
		pMover	= it->second;
		pMover->Access();
	}
#else	// __MEM_RELEASE1209
#ifdef __S0105_ACCOUNT_CACHE
	ACCOUNT_CACHE* AccountCache;
	map<string, ACCOUNT_CACHE*>::iterator it	= g_DbManager.m_2Account.find( sPlayer );
	if( bFound = ( it != g_DbManager.m_2Account.end() ) )
	{
		AccountCache	= it->second;
		if( bLogout )	// 로그아웃할 경우에 save하는 경우에만 ACSTATE_INITIAL로 변경 한다.
		{
			ASSERT( AccountCache->m_state == ACSTATE_LOADED || AccountCache->m_state == ACSTATE_LOGOUT );
			AccountCache->SetState( ACSTATE_INITIAL );
		}
		pMover = AccountCache->pMover[nSlot];
	}
#else // __S0105_ACCOUNT_CACHE
	bFound	= g_DbManager.m_2Mover.Lookup( sPlayer, pMover );
#endif // __S0105_ACCOUNT_CACHE
#endif	// __MEM_RELEASE1209

    if( !bFound || !pMover || g_DbManager.m_retiredPlayerIds.count(pMover->m_idPlayer) ) return;

	ASSERT( bFound );

	pMover->Lock();
	pMover->Serialize( ar );
	pMover->m_fAngle	= 0.0f;	// 각도 초기화, 임시코드이므로 원인을 찾아내어 수정하도록 하자.
	pMover->m_UserTaskBar.Serialize( ar );
	pMover->m_Messenger.Serialize( ar );
	ar >> pMover->m_dwFlyTime;
	pMover->m_dwWorldID		= dwWorldID;
	pMover->m_vPos	= vPos;
	
	// 여기서 MODE 변경-ATA2K
	pMover->m_dwMode &= ~FRESH_MODE;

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
	
	pMover->Unlock();

#ifdef __S0105_ACCOUNT_CACHE
	g_DbManager.PostSavePlayer( sPlayer, nSlot );
#else // __S0105_ACCOUNT_CACHE
	g_DbManager.PostSavePlayer( sPlayer );
#endif // __S0105_ACCOUNT_CACHE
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
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus = g_DbManager.m_pDbIOData->Alloc();
	DB_COPY_PACKET( lpDbOverlappedPlus, lpBuf, uBufSize );
	lpDbOverlappedPlus->uBufSize	= uBufSize;
	lpDbOverlappedPlus->dpid	= dpid;
	lpDbOverlappedPlus->dpidCache	= dpidCache;
	lpDbOverlappedPlus->dpidUser	= dpidUser;
	lpDbOverlappedPlus->nQueryMode	= CHANGE_BANKPASS;
	PostQueuedCompletionStatus( g_DbManager.m_hIOCPPut, 1, NULL, &lpDbOverlappedPlus->Overlapped );	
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