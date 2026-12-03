#include "StdAfx.h"
#include "DPDatabaseClient.h"
#include "dpcoreclient.h"
extern	CDPCoreClient	g_dpCoreClient;
#include "DPLoginSrvr.h"
#include "User.h"

extern	CDPDatabaseClient	g_dpDBClient;
extern	CUserMng			g_UserMng;
extern  char				g_szMSG_VER[];

CDPLoginSrvr::CDPLoginSrvr()
{
	BEGIN_MSG;
	ON_MSG( PACKETTYPE_PRE_JOIN, &CDPLoginSrvr::OnPreJoin );
	ON_MSG( PACKETTYPE_PING, &CDPLoginSrvr::OnPing );
#ifdef __J1121
	ON_MSG( PACKETTYPE_QUERYTICKCOUNT, &CDPLoginSrvr::OnQueryTickCount );
#endif	// __J1121
	ON_MSG( PACKETTYPE_GETPLAYERLIST, &CDPLoginSrvr::OnAddConnection );
#ifdef __CSAUTH2
	ON_MSG( PACKETTYPE_AUTHQUERY, &CDPLoginSrvr::OnAuthQuery );
#endif	// __CSAUTH2

	memset( m_aCache, 0, sizeof(CACHESTRUCT) * MAX_CACHE_SIZE );
	m_nSizeOfCache	= 0;
}

CDPLoginSrvr::~CDPLoginSrvr()
{

}


void CDPLoginSrvr::SysMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID idFrom )
{
	switch( lpMsg->dwType )
	{
		case DPSYS_CREATEPLAYERORGROUP:
			{
#ifdef __TEST_CSAUTH2
				LPDPMSG_CREATEPLAYERORGROUP lpCreatePlayer	= (LPDPMSG_CREATEPLAYERORGROUP)lpMsg;
				CMclAutoLock Lock( g_UserMng.m_AddRemoveLock );
				g_UserMng.AddUser( "", lpCreatePlayer->dpId, 0 );
#endif	// __TEST_CSAUTH2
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


void CDPLoginSrvr::UserMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID idFrom )
{
	static size_t	nSize	= sizeof(DPID);
	CAr ar( (LPBYTE)lpMsg + nSize, dwMsgSize - nSize );		// Skip dpid

	if( dwMsgSize < 8 )		// INVALID PACKET
	{
		WriteError( "PACKET//0" );
		return;
	}

	GETTYPE( ar );
	void ( theClass::*pfn )( theParameters )	=	GetHandler( dw );
	
	if( pfn )
	{
		( this->*( pfn ) )( ar, idFrom );
	}
	else
	{
		g_dpDBClient.SendToServer( idFrom, lpMsg, dwMsgSize );
	}
}

void CDPLoginSrvr::AddCahce( const char* lpCacheAddr )
{
	strcpy( m_aCache[m_nSizeOfCache++].lpAddr, lpCacheAddr );
}

int CDPLoginSrvr::CacheIn( void )
{
	int nIndexOfCache	= 0;
	int nCount	= m_aCache[0].uCount;
	int i = 0;
for( i = 1; i < m_nSizeOfCache; i++ )
	{
		if( m_aCache[i].uCount < nCount ) {
			nIndexOfCache	= i;
			nCount	= m_aCache[i].uCount;
		}
	}
	m_aCache[nIndexOfCache].uCount++;
	return nIndexOfCache;
}

void CDPLoginSrvr::CacheOut( int nIndexOfCache )
{
	m_aCache[nIndexOfCache].uCount--;
}

void CDPLoginSrvr::SendCacheAddr( int nIndexOfCache, DPID dpid )
{
	BEFORESEND( ar, PACKETTYPE_CACHE_ADDR );
	ar.WriteString( m_aCache[nIndexOfCache].lpAddr );
	SEND( ar, this, dpid );
}

void CDPLoginSrvr::SendError( LONG lError, DPID dpid )
{
	BEFORESEND( ar, PACKETTYPE_ERROR );
	ar << lError;
	SEND( ar, this, dpid );
}

void CDPLoginSrvr::SendHdr( DWORD dwHdr, DPID dpid )
{
	BEFORESEND( ar, dwHdr );
	SEND( ar, this, dpid );
}

void CDPLoginSrvr::OnAddConnection( CAr & ar, DPID dpid )
{
char lpszAddress[16], lpszAccount[MAX_ACCOUNT], lpszPassword[MAX_PASSWORD], lpVer[32];
	DWORD dwAuthKey;

	// .masq//: SEC-03. Bounded reads; a bad length drops the socket before login.
	if( !ar.ReadString( lpVer, sizeof(lpVer) ) )
	{
		DestroyPlayer( dpid );
		return;
	}
	ar >> dwAuthKey;
	if( !ar.ReadString( lpszAccount, sizeof(lpszAccount) ) || !ar.ReadString( lpszPassword, sizeof(lpszPassword) ) )
	{
		DestroyPlayer( dpid );
		return;
	}
	DWORD dwID;
	ar >> dwID;
	if(ar.IsOverrun()||ar.GetRemaining()!=0||!lpszAccount[0]) { DestroyPlayer(dpid); return; }
	if(strcmp(lpVer,g_szMSG_VER)!=0) { SendError(ERROR_ILLEGAL_VER,dpid); return; }

	GetPlayerAddr( dpid, lpszAddress );

	CMclAutoLock Lock( g_UserMng.m_AddRemoveLock );
//	CUser* pUser	= g_UserMng.GetUser( lpszAccount );
/*
	if( pUser )
	{
		DestroyPlayer( pUser->m_dpid );
		g_UserMng.RemoveUser( pUser->m_dpid );
		TRACE( "^%s\n", lpszAccount );
	}
*/
//	if( NULL == pUser )
//	{
		if( g_UserMng.AddUser( lpszAccount, dpid, dwAuthKey ) )
		{
#ifdef __MSVR
			g_dpDBClient.SendGetPlayerList( dpid, lpszAccount, lpszPassword, dwAuthKey, (u_long)dwID );
#endif	// __MSVR
		}
		else
		{
			WriteError( "OnAddUser(): AddUser() return 0, %s", lpszAccount );
			CUser* pUser	= g_UserMng.GetUser( lpszAccount );
			if( pUser )
				DestroyPlayer( pUser->m_dpid );	// disconnect existing player
			else
//			{
				WriteLog( "OnAddUser(): pUser is NULL, %s", lpszAccount );	// ^
//				g_dpDBClient.SendCloseError( lpszAccount );
//			}
			DestroyPlayer( dpid );
		}
//	}
}

void CDPLoginSrvr::OnRemoveConnection( DPID dpid )
{
	g_UserMng.RemoveUser( dpid );
}

void CDPLoginSrvr::OnPreJoin( CAr & ar, DPID dpid )
{
static	\
char	lpszAccount[MAX_ACCOUNT], lpszPlayer[MAX_PLAYER];
	u_long idPlayer;

	CMclAutoLock	Lock( g_UserMng.m_AddRemoveLock );
	// .masq//: SEC-03. Bounded reads.
	if( !ar.ReadString( lpszAccount, sizeof(lpszAccount) ) )
	{
		DestroyPlayer( dpid );
		return;
	}
	ar >> idPlayer;
	if( !ar.ReadString( lpszPlayer, sizeof(lpszPlayer) ) )
	{
		DestroyPlayer( dpid );
		return;
	}
	CUser* pUser	= g_UserMng.GetUser( dpid );
	if( pUser )
	{
		if( lstrcmp( lpszAccount, pUser->m_pKey ) == 0 )	// ^
		{
#ifdef __J0519
			pUser->m_idPlayer	= idPlayer;
#else	// __J0519
			lstrcpy( pUser->m_lpszPlayer, lpszPlayer );	// o
#endif	// __J0519
			g_dpCoreClient.SendPreJoin( pUser->m_dwAuthKey, lpszAccount, idPlayer, lpszPlayer );	// o
		}
		else
		{
			WriteLog( "OnPreJoin(): Different lpszAccount, %s", lpszAccount );
		}
	}
	else
	{
		WriteLog( "OnPreJoin(): dpid not found, %s", lpszAccount );
	}
}

void CDPLoginSrvr::OnPing( CAr & ar, DPID dpid )
{
	CMclAutoLock	Lock( g_UserMng.m_AddRemoveLock );
	CUser* pUser	= g_UserMng.GetUser( dpid );
	if( pUser )
	{
		pUser->m_tPingRecvd		= timeGetTime();

#ifdef __S1011_PING
		DWORD dwPingTime;
		ar >> dwPingTime;
		
		BEFORESEND( ar1, PACKETTYPE_PING );
		ar1 << dwPingTime;
		SEND( ar1, this, dpid );
#endif // __S1011_PING
	}
}

#ifdef __CSAUTH2
void CDPLoginSrvr::OnAuthQuery( CAr & ar, DPID dpid )
{
	CMclAutoLock	Lock( g_UserMng.m_AddRemoveLock );
	CUser* pUser	= g_UserMng.GetUser( dpid );
	if( pUser )
	{
		ar.Read( (void*)&pUser->m_csa.m_AuthAnswer, sizeof(GG_AUTH_DATA) );
		DWORD dwError	= pUser->m_csa.CheckAuthAnswer();
		if( dwError != ERROR_SUCCESS )
		{
			TRACE( "CSAUTH//1//%d//%d, %d", dwError, pUser->m_nWrite, pUser->m_nRead );
			DestroyPlayer( pUser->m_dpid );
		}
	}
}
#endif	// __CSAUTH2

#ifdef __J1121
void CDPLoginSrvr::OnQueryTickCount( CAr & ar, DPID dpid )
{
	DWORD dwTime;
	ar >> dwTime;

	BEFORESEND( ar1, PACKETTYPE_QUERYTICKCOUNT );
	ar1 << dwTime << g_TickCount.GetTickCount();
	SEND( ar1, this, dpid );
}
#endif	// __J1121

CDPLoginSrvr	g_dpLoginSrvr;