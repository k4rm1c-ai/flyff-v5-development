#include "stdafx.h"
#include "SessionCleanupV1.h"
#include "dpsrvr.h"
#ifdef __CHARGEDITEM0728
#include "dpadbill.h"
#endif	// __CHARGEDITEM0728
#include "dpdbsrvr.h"
#include "account.h"
#include "misc.h"

#include "dbmanager.h"
extern	CDbManager	g_DbManager;

extern	CDPSrvr		g_dpSrvr;
extern	CAccountMng		g_AccountMng;

#ifdef __S0114_RELOADPRO
void ReloadLog( LPCTSTR lpszFormat, ... )
{
	TCHAR szBuffer[4096];
	
	va_list args;
	va_start( args, lpszFormat );
	_vsntprintf( szBuffer, 4095, lpszFormat, args );
	va_end( args );
	
	TRACE( szBuffer );
	
	FILE *fp = fopen( "ReloadLog.txt", "a" );
	if( fp )
	{
		SYSTEMTIME	time;
		GetLocalTime( &time );
		fprintf( fp, "%02d/%02d-%02d:%02d:%02d\t%s\n", 
			time.wMonth, time.wDay, time.wHour, time.wMinute, time.wSecond,
			szBuffer );
		fclose( fp );
	}
}
#endif // __S0114_RELOADPRO

CDPDBSrvr::CDPDBSrvr()
{
	BEGIN_MSG;
	ON_MSG( PACKETTYPE_MYREG, &CDPDBSrvr::OnAddConnection );
	ON_MSG( PACKETTYPE_REMOVE_ACCOUNT, &CDPDBSrvr::OnRemoveAccount );
	ON_MSG( PACKETTYPE_GETPLAYERLIST, &CDPDBSrvr::OnGetPlayerList );
	ON_MSG( PACKETTYPE_JOIN, &CDPDBSrvr::OnJoin );
	ON_MSG( PACKETTYPE_REMOVE_ALLACCOUNTS, &CDPDBSrvr::OnRemoveAllAccounts );
#ifdef __CHARGEDITEM0728
	ON_MSG( PACKETTYPE_BUYING_INFO, &CDPDBSrvr::OnBuyingInfo );
#endif	// __CHARGEDITEM0728
#ifdef __SERVERBATTLE0828
	ON_MSG( PACKETTYPE_OPEN_BATTLESERVER, &CDPDBSrvr::OnOpenBattleServer );
	ON_MSG( PACKETTYPE_CLOSE_BATTLESERVER, &CDPDBSrvr::OnCloseBattleServer );
#endif	// __SERVERBATTLE0828

#ifdef __S0114_RELOADPRO
	ON_MSG( PACKETTYPE_RELOAD_PROJECT, &CDPDBSrvr::OnCompleteReloadProject );
#endif // __S0114_RELOADPRO
}

CDPDBSrvr::~CDPDBSrvr()
{

}

void CDPDBSrvr::SysMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID dpId )
{
	switch( lpMsg->dwType )
	{
		case DPSYS_CREATEPLAYERORGROUP:
//			{
//				LPDPMSG_CREATEPLAYERORGROUP lpCreatePlayer	= (LPDPMSG_CREATEPLAYERORGROUP)lpMsg;
				break;
//			}
		case DPSYS_DESTROYPLAYERORGROUP:
			{
				LPDPMSG_DESTROYPLAYERORGROUP lpDestroyPlayer	= (LPDPMSG_DESTROYPLAYERORGROUP)lpMsg;
				OnRemoveConnection( lpDestroyPlayer->dpId );
				break;
			}
	}
}

void CDPDBSrvr::UserMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID dpId )
{
	if( dwMsgSize < sizeof(DWORD) ) return;
	CAr ar( (LPBYTE)lpMsg, dwMsgSize );
	GETTYPE( ar );
	if( ar.IsOverrun() ) return;
	void ( theClass::*pfn )( theParameters )
		=	GetHandler( dw );
	if( !pfn ) return;
	( this->*( pfn ) )( ar, dpId, (LPBYTE)lpMsg, (u_long)dwMsgSize );
}

void CDPDBSrvr::OnAddConnection( CAr & ar, DPID dpid, LPBYTE, u_long )
{
	DWORD dwIdofServer;
	ar >> dwIdofServer;
	g_AccountMng.AddIdofServer( dpid, dwIdofServer );
}

void CDPDBSrvr::OnRemoveConnection( DPID dpid )
{
	g_AccountMng.RemoveIdofServer( dpid );
}

void CDPDBSrvr::OnRemoveAccount( CAr & ar, DPID dpid, LPBYTE, u_long )
{
    char account[MAX_ACCOUNT]={0};DWORD key=0;
    if(!LegacyLoginIngressV1::ReadField(ar,account,LegacyLoginIngressV1::SqlAccountBytes))return;
    ar >> key;
    if(ar.IsOverrun()||ar.GetRemaining()!=0)return;
    CMclAutoLock lock(g_AccountMng.m_AddRemoveLock);
    CAccount* current=g_AccountMng.GetAccount(account);
    if(!current || !SessionCleanupV1::Routed(current->m_dwAuthKey,key,current->m_fRoute!=FALSE,
       current->m_dwIdofServer,g_AccountMng.GetIdofServer(dpid)))
    {WriteLog("ACCOUNT_STALE_RELEASE_IGNORED");return;}
    g_AccountMng.RemoveAccount(account);
}

void CDPDBSrvr::OnGetPlayerList( CAr & ar, DPID dpid, LPBYTE lpBuf, u_long uBufSize )
{
    DWORD dwAuthKey=0;
    char lpszAccount[MAX_ACCOUNT]={0}, password[MAX_PASSWORD]={0};
    struct Scrub {char* p;~Scrub(){SecureZeroMemory(p,MAX_PASSWORD);}} scrub={password};
    ar >> dwAuthKey;
#ifdef __MSVR
    u_long uIdofMulti=0;ar >> uIdofMulti;
#endif
    if(!LegacyLoginIngressV1::ReadField(ar,lpszAccount,LegacyLoginIngressV1::SqlAccountBytes) ||
       !LegacyLoginIngressV1::ReadField(ar,password,LegacyLoginIngressV1::SqlPasswordBytes))return;
    DPID client=0;ar >> client;
    if(ar.IsOverrun()||ar.GetRemaining()!=0||!LegacyLoginIngressV1::ValidKey(dwAuthKey) ||
       !LegacyLoginIngressV1::ValidKey(client))return;

	CMclAutoLock	Lock( g_AccountMng.m_AddRemoveLock );

	CAccount* pAccount	= g_AccountMng.GetAccount( lpszAccount );
	if(pAccount && SessionCleanupV1::Matches(pAccount->m_dwAuthKey,dwAuthKey) && pAccount->m_cbRef==0 && g_AccountMng.GetIdofServer(dpid)>=0)
	{
		pAccount->m_cbRef++;
		Send( (LPVOID)lpBuf, (DWORD)uBufSize, dpid );
#ifdef __MSVR
		pAccount->m_fRoute	= TRUE;
		pAccount->m_dwIdofServer	= g_AccountMng.GetIdofServer( dpid );
		pAccount->m_uIdofMulti	= uIdofMulti;
		u_long uId	= pAccount->m_dwIdofServer * 100 + uIdofMulti;
		map<u_long, LPSERVER_DESC>::iterator i	= g_dpSrvr.m_2ServersetPtr.find( uId );
		long lCount	= 0;
		if( i != g_dpSrvr.m_2ServersetPtr.end() )
		{
			lCount	= InterlockedIncrement( &i->second->lCount );
			g_dpSrvr.SendPlayerCount( uId, lCount );
			g_dpSrvr.DestroyPlayer( pAccount->m_dpid1, pAccount->m_dpid2 );
		}
#endif	// __MSVR
	}
	else
	{
		WriteLog( "^OnGetPlayerList(), %s", lpszAccount );
		SendFail( ERROR_FLYFF_ACCOUNT, lpszAccount, dpid,dwAuthKey,client );		// ^
	}
}

void CDPDBSrvr::OnJoin( CAr & ar, DPID dpid, LPBYTE lpBuf, u_long uBufSize )
{
    if(!lpBuf || uBufSize>512)return;
    DWORD dwAuthKey=0;char lpszAccount[MAX_ACCOUNT]={0},password[MAX_PASSWORD]={0};
    struct Scrub {char* p;~Scrub(){SecureZeroMemory(p,MAX_PASSWORD);}} scrub={password};
    BYTE slot=0;u_long owner=0;ULONGLONG nonce=0;
    DPID world=0,cache=0,user=0;
    ar>>dwAuthKey;
    if(!LegacyLoginIngressV1::ReadField(ar,lpszAccount,32) ||
       !LegacyLoginIngressV1::ReadField(ar,password,32))return;
    ar>>slot>>owner;ar.Read(&nonce,sizeof(nonce));ar>>world>>cache>>user;
#ifdef __BILLING0712
    DWORD billing=0;ar>>billing;
#endif
    if(ar.IsOverrun()||ar.GetRemaining()!=0||!LegacyLoginIngressV1::ValidKey(dwAuthKey)||
       slot>=3||!LegacyLoginIngressV1::ValidKey(owner)||!nonce||
       !LegacyLoginIngressV1::ValidKey(world)||!LegacyLoginIngressV1::ValidKey(cache)||
       !LegacyLoginIngressV1::ValidKey(user))return;

	CMclAutoLock	Lock( g_AccountMng.m_AddRemoveLock );
	CAccount* pAccount	= g_AccountMng.GetAccount( lpszAccount );
	if( pAccount && pAccount->m_dwAuthKey == dwAuthKey && pAccount->m_cbRef == 1 )
	{
		pAccount->m_cbRef++;
#ifdef __BILLING0712
		*(UNALIGNED DWORD*)( lpBuf + uBufSize - sizeof(DWORD) )	= pAccount->m_dwBillingClass;
#endif	// __BILLING0712
		Send( (LPVOID)lpBuf, (DWORD)uBufSize, dpid );
		OutputDebugString( "ACCOUNTSERVER.EXE\t// PACKETTYPE_JOIN" );
	}
}

void CDPDBSrvr::SendCloseExistingConnection( const char* lpszAccount, LONG lError,DWORD authKey )
{
	BEFORESEND( ar, PACKETTYPE_CLOSE_EXISTING_CONNECTION );
	ar.WriteString( lpszAccount );
#if defined( __BILLING0712 ) || defined( __S0114_RELOADPRO )
	ar << lError;
#endif // defined( __BILLING0712 ) || defined( __S0114_RELOADPRO )

    ar << authKey;
	SEND( ar, this, DPID_ALLPLAYERS );
}

void CDPDBSrvr::SendPlayerCount( void )
{
	DWORD dwParent	= NULL_ID;
	int cbSize = 0;
	int anCount[64];
	DPID adpid[64];

    // Validate every group before sending any count update.
    const DWORD descriptorCapacity = sizeof(g_dpSrvr.m_aServerset) / sizeof(g_dpSrvr.m_aServerset[0]);
    if( g_dpSrvr.m_dwSizeofServerset > descriptorCapacity )
    {
        WriteLog("SendPlayerCount: descriptor count exceeds capacity (%lu)", g_dpSrvr.m_dwSizeofServerset);
        return;
    }
    BOOL haveParent = FALSE;
    int childCount = 0;
    for( DWORD entry = 0; entry < g_dpSrvr.m_dwSizeofServerset; ++entry )
    {
        const SERVER_DESC& descriptor = g_dpSrvr.m_aServerset[entry];
        if( descriptor.dwParent == NULL_ID )
        {
            haveParent = TRUE;
            childCount = 0;
        }
        else if( !haveParent || ++childCount > (int)(sizeof(anCount) / sizeof(anCount[0])) )
        {
            WriteLog("SendPlayerCount: invalid group at descriptor %lu (missing parent or too many children)", entry);
            return;
        }
    }

	memset( (void*)adpid, 0xff, sizeof(DPID) * 64 );
	DWORD dwIdofServer;
	g_AccountMng.m_AddRemoveLock.Enter();
	for( map<DWORD, DWORD>::iterator i2 = g_AccountMng.m_2IdofServer.begin(); i2 != g_AccountMng.m_2IdofServer.end(); ++i2 )
	{
		dwIdofServer	= i2->second;
		if( dwIdofServer >= 0 && dwIdofServer < 64 )
			adpid[dwIdofServer]		= i2->first;
	}
	g_AccountMng.m_AddRemoveLock.Leave();

	LPSERVER_DESC pServer;
	int i = 0;
for( i = 0; i < g_dpSrvr.m_dwSizeofServerset; i++ )
	{
		pServer		= &g_dpSrvr.m_aServerset[i];
		if( pServer->dwParent == NULL_ID )
		{
//			if( dwParent != NULL_ID )
			if( dwParent >= 0 && dwParent < 64 && adpid[dwParent] != DPID_UNKNOWN )
			{
				BEFORESEND( ar, PACKETTYPE_PLAYER_COUNT );
				ar <<cbSize;
				ar.Write( (void*)anCount, sizeof(int) * cbSize );
				SEND( ar, this, adpid[dwParent] );
			}
			dwParent	= pServer->dwID;
			cbSize	= 0;
		}
		else
		{
			anCount[cbSize++]		= pServer->lCount;
		}
	}
//	if( dwParent != NULL_ID )
	if( dwParent >= 0 && dwParent < 64 && adpid[dwParent] != DPID_UNKNOWN )
	{
		BEFORESEND( ar, PACKETTYPE_PLAYER_COUNT );
		ar << cbSize;
		ar.Write( (void*)anCount, sizeof(int) * cbSize );
		SEND( ar, this, adpid[dwParent] );
	}
}

void CDPDBSrvr::OnRemoveAllAccounts( CAr & ar, DPID dpid, LPBYTE, u_long )
{
	g_AccountMng.RemoveIdofServer( dpid, FALSE );
}


void CDPDBSrvr::SendFail( long lError, const char* lpszAccount, DPID dpid,DWORD authKey,DPID client )
{
	BEFORESEND( ar, PACKETTYPE_FAIL );
	ar << lError;
	ar.WriteString( lpszAccount );
    ar << authKey << client;
	SEND( ar, this, dpid );
}




void CDPDBSrvr::SendOneHourNotify( CAccount* pAccount )
{
	BEFORESEND( ar, PACKETTYPE_ONE_HOUR_NOTIFY );
	ar.WriteString( pAccount->m_lpszAccount );
	
	SEND( ar, this, DPID_ALLPLAYERS );
}

void CDPDBSrvr::SendBuyingInfo( PBUYING_INFO2 pbi2 )
{
	BEFORESEND( ar, PACKETTYPE_BUYING_INFO );
	ar.Write( pbi2, sizeof(BUYING_INFO2) );
	SEND( ar, this, DPID_ALLPLAYERS );
}

#ifdef __CHARGEDITEM0728

void CDPDBSrvr::OnBuyingInfo( CAr & ar, DPID dpid, LPBYTE lpBuf, u_long uBufSize )
{
	BUYING_INFO2	bi2;
	memset( &bi2, 0, sizeof(bi2) );
	DWORD sn;
	ar.Read( (void*)&bi2, sizeof(BUYING_INFO2) );
	ar >> sn;
	if( ar.IsOverrun() ) return;

	CBuyingInfoMng::GetInstance()->m_AddRemoveLock.Enter();
	PBUYING_INFO3 pbi3	= CBuyingInfoMng::GetInstance()->Get( bi2.dwKey );
	if( pbi3 )
	{
		static char lpOutputString[260]	= { 0, };
		sprintf( lpOutputString, "ACCOUNTSERVER.EXE\t// Recv from trans\t// dwRetVal = %d", pbi3->dwRetVal );
		OutputDebugString( lpOutputString );

		CDPAdbill::GetInstance()->Send( &bi2, sizeof(BUYING_INFO), bi2.dpid );
		CBuyingInfoMng::GetInstance()->Remove( bi2.dwKey );
		delete pbi3;
		/*
		bi2.szBxaid		// 구매 번호
		bi2.dwItemId	// 아이템 인덱스
		bi2.dwItemNum	// 아이템 개수
		bi2.dwServerIndex	// 서버 인덱스
		bi2.dwPlayerId		// 플레이어 식별자
		bi2.dwRetVal	// 지급 성공 여부, 성공 : 1, 실패 : 0
		sn		// 시리얼 번호
		*/

		LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus		= g_DbManager.m_pDbIOData->Alloc();
		// Copy only the validated fixed-size payload, not unchecked trailing data.
        const u_long payloadSize = sizeof(BUYING_INFO2) + sizeof(DWORD);
        if( payloadSize > sizeof(lpDbOverlappedPlus->lpBuf) )
        {
            g_DbManager.m_pDbIOData->Free(lpDbOverlappedPlus);
            CBuyingInfoMng::GetInstance()->m_AddRemoveLock.Leave();
            return;
        }
        memcpy( lpDbOverlappedPlus->lpBuf, (LPBYTE)lpBuf + sizeof(DWORD), payloadSize );
        lpDbOverlappedPlus->uBufSize = payloadSize;
		lpDbOverlappedPlus->nQueryMode	= LOG_SM_ITEM;
		PostQueuedCompletionStatus( g_DbManager.m_hDbCompletionPort, 1, NULL, &lpDbOverlappedPlus->Overlapped );
	}
	else
	{
		// 치명적 오류 : 어카운트 서버에는 지급 명령에 대한 정보가 없다.
	}
	CBuyingInfoMng::GetInstance()->m_AddRemoveLock.Leave();
	TRACE( "RECV PACKETTYPE_BUYING_INFO FROM TRANS\n" );
}
#endif	// __CHARGEDITEM0728

#ifdef __SERVERBATTLE0828
void CDPDBSrvr::OnOpenBattleServer( CAr & ar, DPID dpid, LPBYTE lpBuf, u_long uBufSize )
{
	g_dpSrvr.EnableServer( (DWORD)-1, (DWORD)0, 1L );
	TRACE( "PACKETTYPE_OPEN_BATTLESERVER\n" );
}

void CDPDBSrvr::OnCloseBattleServer( CAr & ar, DPID dpid, LPBYTE lpBuf, u_long uBufSize )
{
	g_dpSrvr.EnableServer( (DWORD)-1, (DWORD)0, 0L );
	TRACE( "PACKETTYPE_CLOSE_BATTLESERVER\n" );
}
#endif	// __SERVERBATTLE0828

void CDPDBSrvr::SendLogSMItem()
{
/*	ar.WriteString( Action );
	ar.WriteString( pUser->GetName() );
	ar.WriteString( pUser->GetName() );
	ar << pUser->GetWorld()->GetID();
	ar << pUser->GetGold();
	ar << pUser->GetGold();
	ar << pItemElem->m_dwSerialNumber;
	ar << (DWORD)0;
	ar.WriteString( (char*)pItemElem->GetProp()->szName );
	ar << (DWORD)1;
	ar << pItemElem->m_nAbilityOption;
	ar << pUser->m_dwGoldBank[pUser->m_nSlot];	
	*/
}

#ifdef __S0114_RELOADPRO
void CDPDBSrvr::SendReloadAccount()
{
	BEFORESEND( ar, PACKETTYPE_RELOAD_PROJECT );
	ar << g_DbManager.m_OutAccount_List.size();
	SET_STRING::iterator i;
	for( i = g_DbManager.m_OutAccount_List.begin() ; i != g_DbManager.m_OutAccount_List.end() ; ++i )
	{
		ar.WriteString( i->data() );
	}	
	SEND( ar, this, DPID_ALLPLAYERS );

	for( i = g_DbManager.m_OutAccount_List.begin() ; i != g_DbManager.m_OutAccount_List.end() ; ++i )
	{
		g_dpSrvr.CloseExistingConnection( i->data(), ERROR_FLYFF_DB_JOB_ING );
	}	
	
}

void CDPDBSrvr::OnCompleteReloadProject( CAr & ar, DPID dpid, LPBYTE lpBuf, u_long uBufSize )
{
	DWORD dwDBServer;
	ar >> dwDBServer;
	char szMessage[1024];
	sprintf( szMessage, "CompleteReloadProject -> %d ", dwDBServer );
	ReloadLog( szMessage );
}
#endif // __S0114_RELOADPRO

CDPDBSrvr	g_dpDbSrvr;