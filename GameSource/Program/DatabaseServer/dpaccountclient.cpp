#include "StdAfx.h"
#include "SessionCleanupV1.h"
#include "dploginsrvr.h"
extern	CDPLoginSrvr	g_dpLoginSrvr;

#ifdef __CHARGEDITEM0728
#include "dpcoresrvr.h"
extern	CDPCoreSrvr		g_dpCoreSrvr;
#endif	// __CHARGEDITEM0728

extern	APP_INFO	g_appInfo;

#include "dpaccountclient.h"

CDPAccountClient::CDPAccountClient()
{
#ifdef __S0114_RELOADPRO
	m_OutAccount_List.clear();
	m_tMemDelete = CTime::GetCurrentTime();
	m_bMemDelete = FALSE;
#endif // __S0114_RELOADPRO

	BEGIN_MSG;
	ON_MSG( PACKETTYPE_GETPLAYERLIST, &CDPAccountClient::OnGetPlayerList );
	ON_MSG( PACKETTYPE_JOIN, &CDPAccountClient::OnJoin );
	ON_MSG( PACKETTYPE_PLAYER_COUNT, &CDPAccountClient::OnPlayerCount );
	ON_MSG( PACKETTYPE_CLOSE_EXISTING_CONNECTION, &CDPAccountClient::OnCloseExistingConnection );
	ON_MSG( PACKETTYPE_ONE_HOUR_NOTIFY, &CDPAccountClient::OnOneHourNotify )
	ON_MSG( PACKETTYPE_FAIL, &CDPAccountClient::OnFail );
#ifdef __CHARGEDITEM0728
	ON_MSG( PACKETTYPE_BUYING_INFO, &CDPAccountClient::OnBuyingInfo );
#endif	// __CHARGEDITEM0728
#ifdef __S0114_RELOADPRO
	ON_MSG( PACKETTYPE_RELOAD_PROJECT, &CDPAccountClient::OnReloadProject );
#endif // __S0114_RELOADPRO
}

CDPAccountClient::~CDPAccountClient()
{
}

void CDPAccountClient::SysMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID idFrom )
{
	switch( lpMsg->dwType )
	{
		case DPSYS_DESTROYPLAYERORGROUP:
		case DPSYS_SESSIONLOST:
				break;
	}
}

void CDPAccountClient::UserMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID idFrom )
{
	CAr ar( (LPBYTE)lpMsg, dwMsgSize );
	GETTYPE( ar );
	void ( theClass::*pfn )( theParameters )
		=	GetHandler( dw );
	ASSERT( pfn );
	( this->*( pfn ) )( ar, (LPBYTE)lpMsg + sizeof(DWORD), dwMsgSize - sizeof(DWORD) );
}

void CDPAccountClient::SendAddIdofServer( DWORD dwIdofServer )
{
	BEFORESEND( ar, PACKETTYPE_MYREG );
	ar << dwIdofServer;
	SEND( ar, this, DPID_SERVERPLAYER );
}

BOOL CDPAccountClient::SendRemoveAccount( char* lpszAccount,DWORD authKey )
{
    // A stale leave must not transition a newly loaded account cache.
    if(!lpszAccount||!*lpszAccount||!LegacyLoginIngressV1::ValidKey(authKey)||
       !g_DbManager.SetLogoutState(lpszAccount,authKey))return FALSE;
    BEFORESEND(ar,PACKETTYPE_REMOVE_ACCOUNT);
    ar.WriteString(lpszAccount);ar << authKey;
    SEND(ar,this,DPID_SERVERPLAYER);
    return TRUE;
}

void CDPAccountClient::SendRemoveAllAccounts( void )
{
	g_DbManager.SetLogoutState( NULL );		//모든 계정을 로그아웃 상태로 설정 

	BEFORESEND( ar, PACKETTYPE_REMOVE_ALLACCOUNTS );
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPAccountClient::OnGetPlayerList( CAr & ar, LPBYTE, u_long )
{
	DWORD dwAuthKey;
	ar >> dwAuthKey;
	u_long uIdofMulti;
	ar >> uIdofMulti;
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus		= g_DbManager.m_pDbIOData->Alloc();
	ar.ReadString( lpDbOverlappedPlus->AccountInfo.szAccount );
	ar.ReadString( lpDbOverlappedPlus->AccountInfo.szPassword );
	ar >> lpDbOverlappedPlus->dpid;
	lpDbOverlappedPlus->nQueryMode	= SENDPLAYERLIST;
	lpDbOverlappedPlus->dwAuthKey	= dwAuthKey;
	PostQueuedCompletionStatus( g_DbManager.m_hIOCPGet, 1, NULL, &lpDbOverlappedPlus->Overlapped );
}

void CDPAccountClient::OnJoin( CAr & ar, LPBYTE lpBuf, u_long uBufSize )
{
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus = g_DbManager.m_pDbIOData->Alloc();
	DB_COPY_PACKET( lpDbOverlappedPlus, lpBuf, uBufSize );
	lpDbOverlappedPlus->uBufSize	= uBufSize;
	lpDbOverlappedPlus->nQueryMode	= JOIN;
	PostQueuedCompletionStatus( g_DbManager.m_hIOCPGet, 1, NULL, &lpDbOverlappedPlus->Overlapped );
}

void CDPAccountClient::OnPlayerCount( CAr & ar, LPBYTE lpBuf, u_long uBufSize )
{
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus		= g_DbManager.m_pDbIOData->Alloc();
	DB_COPY_PACKET( lpDbOverlappedPlus, lpBuf, uBufSize );
	lpDbOverlappedPlus->uBufSize	= uBufSize;
	lpDbOverlappedPlus->nQueryMode	= SAVECONCURRENTUSERNUMBER;
	PostQueuedCompletionStatus( g_DbManager.m_hIOCPPut, 1, NULL, &lpDbOverlappedPlus->Overlapped );
}

void CDPAccountClient::OnCloseExistingConnection( CAr & ar, LPBYTE, u_long )
{
    char account[MAX_ACCOUNT]={0};LONG error=0;DWORD key=0;
    if(!LegacyLoginIngressV1::ReadField(ar,account,LegacyLoginIngressV1::SqlAccountBytes))return;
#if defined(__BILLING0712) || defined(__S0114_RELOADPRO)
    ar >> error;
#endif
    ar >> key;
    if(ar.IsOverrun()||ar.GetRemaining()!=0||!LegacyLoginIngressV1::ValidKey(key))return;
    g_dpLoginSrvr.SendCloseExistingConnection(account,error,key);
}

void CDPAccountClient::OnOneHourNotify( CAr & ar, LPBYTE lpBuf, u_long uBufSize )
{
	char lpszAccount[MAX_ACCOUNT]	= { 0, };
	ar.ReadString( lpszAccount );
	g_dpLoginSrvr.SendOneHourNotify( lpszAccount );
}

void CDPAccountClient::OnFail( CAr & ar, LPBYTE, u_long )
{
    LONG error=0;char account[MAX_ACCOUNT]={0};DWORD key=0;DPID client=0;
    ar >> error;
    if(!LegacyLoginIngressV1::ReadField(ar,account,LegacyLoginIngressV1::SqlAccountBytes))return;
    ar >> key >> client;
    if(ar.IsOverrun()||ar.GetRemaining()!=0||!LegacyLoginIngressV1::ValidKey(key)||
       !LegacyLoginIngressV1::ValidKey(client)||error!=ERROR_FLYFF_ACCOUNT)return;
    g_dpLoginSrvr.SendFail(error,account,key,client);
}

#ifdef __CHARGEDITEM0728
void CDPAccountClient::OnBuyingInfo( CAr & ar, LPBYTE lpBuf, u_long uBufSize )	// 2
{
	OutputDebugString( "DATABASESERVER.EXE\t// recv from account" );

	BUYING_INFO2 bi2;
	memset( &bi2, 0, sizeof(bi2) );
	ar.Read( &bi2, sizeof(BUYING_INFO2) );
	if( ar.IsOverrun() ) return;
	if( bi2.dwServerIndex == g_appInfo.dwSys )
		g_dpCoreSrvr.SendBuyingInfo( &bi2 );
}

void CDPAccountClient::SendBuyingInfo( PBUYING_INFO2 pbi2, DWORD sn )
{
	BEFORESEND( ar, PACKETTYPE_BUYING_INFO );
	ar.Write( (void*)pbi2, sizeof(BUYING_INFO2) );
	ar << sn;
	SEND( ar, this, DPID_SERVERPLAYER );
}

#endif	// __CHARGEDITEM0728

#ifdef __S0114_RELOADPRO
void CDPAccountClient::OnReloadProject( CAr& ar, LPBYTE lpBuf, u_long uBufSize )
{
	g_DbManager.m_AddRemoveLock.Enter();
	SET_STRING::iterator it;
	char szAccount[MAX_ACCOUNT];
	int nCount;
	ar >> nCount;
	int i = 0;
for( i = 0 ; i < nCount ; ++i )
	{
		ZeroMemory( szAccount, sizeof( szAccount ) );
		ar.ReadString( szAccount );
		it = m_OutAccount_List.find( szAccount );
		if( it == m_OutAccount_List.end() )
		{
			m_OutAccount_List.insert( szAccount );
			CTimeSpan timeSpan( 0, 0, 1, 0 );
			m_tMemDelete = CTime::GetCurrentTime() + timeSpan;
			m_bMemDelete = TRUE;
		}
	}
	g_DbManager.m_AddRemoveLock.Leave();
}

void CDPAccountClient::SendCompleteReloadProject()
{
	BEFORESEND( ar, PACKETTYPE_RELOAD_PROJECT );
	ar << g_appInfo.dwSys;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPAccountClient::ReloadProject( )
{
	SET_STRING::iterator it;
	if( m_bMemDelete && m_tMemDelete < CTime::GetCurrentTime() )
	{
#ifdef __S0105_ACCOUNT_CACH
		g_DbManager.m_AddRemoveLock.Enter();
		// 여기서 메모리 삭제
		m_bMemDelete = FALSE;
E
		ACCOUNT_CACHE* AccountCache;
		map<string, ACCOUNT_CACHE*>::iterator ia;
		for( it = m_OutAccount_List.begin() ; it != m_OutAccount_List.end() ; ++it )
		{
			ia = g_DbManager.m_2Account.find( it->data() );
			if( ia != g_DbManager.m_2Account.end() )
			{
				AccountCache = ia->second;
				AccountCache->Clear();
				g_DbManager.m_pAccountMemPooler->Free( AccountCache );
			}
		}

		g_DbManager.m_AddRemoveLock.Leave();
		m_OutAccount_List.clear();
#else

		m_bMemDelete = FALSE;
#endif 
		SendCompleteReloadProject();
	}
}
#endif // __S0114_RELOADPRO

CDPAccountClient	g_dpAccountClient;