#include "stdafx.h"
#include "user.h"
extern	CUserMng	g_UserMng;
#include "dploginsrvr.h"
extern	CDPLoginSrvr	g_dpLoginSrvr;
#include "dpcoreclient.h"
#include "msghdr.h"

CDPCoreClient::CDPCoreClient()
{
	BEGIN_MSG;
#ifdef __J1121
	ON_MSG( PACKETTYPE_QUERYTICKCOUNT, &CDPCoreClient::OnQueryTickCount );
#endif	// __J1121
	ON_MSG( PACKETTYPE_PRE_JOIN, &CDPCoreClient::OnPreJoin );
	ON_MSG( PACKETTYPE_DESTROY_PLAYER, &CDPCoreClient::OnQueryRemovePlayer );
}

CDPCoreClient::~CDPCoreClient()
{

}

void CDPCoreClient::SysMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID idFrom )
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

void CDPCoreClient::UserMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID idFrom )
{
	CAr ar( (LPBYTE)lpMsg, dwMsgSize );
	GETTYPE( ar );
	void ( theClass::*pfn )( theParameters )	=	GetHandler( dw );
	
	if( pfn ) {
		( this->*( pfn ) )( ar );
	}
	else {
	}
}

#ifdef __J1121
HANDLE	hWait;
void CDPCoreClient::QueryTickCount( void )
{
	hWait	= CreateEvent( NULL, FALSE, FALSE, NULL );

	BEFORESEND( ar, PACKETTYPE_QUERYTICKCOUNT );
	ar << (DWORD)timeGetTime();
	SEND( ar, this, DPID_SERVERPLAYER );

	WaitForSingleObject( hWait, INFINITE );
	CloseHandle( hWait );
}

void CDPCoreClient::OnQueryTickCount( CAr & ar )
{
	DWORD dwTime;
	__int64 nTickCount;
	ar >> dwTime >> nTickCount;

	dwTime	= timeGetTime() - dwTime;
	nTickCount	+= ( dwTime * 5000 );	// ( dwTime / 2 ) * 10000

	g_TickCount.Start( nTickCount );

	SetEvent( hWait );
}
#endif	// __J1121

void CDPCoreClient::SendPreJoin( DWORD dwAuthKey, const TCHAR* lpszAccount, u_long idPlayer, const TCHAR* lpszPlayer )
{
	BEFORESEND( ar, PACKETTYPE_PRE_JOIN );
	ar << dwAuthKey;
	ar.WriteString( lpszAccount );
	ar << idPlayer;
	ar.WriteString( lpszPlayer );
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPCoreClient::OnPreJoin( CAr & ar )
{
static	\
CHAR lpszAccount[MAX_ACCOUNT], lpszPlayer[MAX_PLAYER];
	DWORD dwAuthKey;
	u_long idPlayer;
	BYTE f;
	ar >> dwAuthKey;
	ar.ReadString( lpszAccount );
	ar >> idPlayer;
	ar.ReadString( lpszPlayer );
	ar >> f;

	CMclAutoLock	Lock( g_UserMng.m_AddRemoveLock );

	CUser* pUser	= g_UserMng.GetUser( lpszAccount );
	if( pUser )
	{
		if( pUser->m_dwAuthKey == dwAuthKey )
		{
			if( f )	// o
				g_dpLoginSrvr.SendHdr( PACKETTYPE_PRE_JOIN, pUser->m_dpid );
			else
			{
				WriteLog( "OnPreJoin(): recv 0 from CORE, %s", lpszAccount );
#ifdef __J0519
				pUser->m_idPlayer	= 0;
#else	// __J0519
				*pUser->m_lpszPlayer	= '\0';
#endif	// __J0519
				g_dpLoginSrvr.DestroyPlayer( pUser->m_dpid );
			}
		}
		else
		{
			WriteLog( "OnPreJoin(): Different dwAuthKey" );
			g_dpLoginSrvr.DestroyPlayer( pUser->m_dpid );
		}
	}
	else
	{
		WriteLog( "OnPreJoin(): Account not found, %s", lpszAccount );
		//
	}
}

void CDPCoreClient::OnQueryRemovePlayer( CAr & ar )
{
static	\
char lpszAccount[MAX_ACCOUNT]	= { 0, };
	ar.ReadString( lpszAccount );

	CMclAutoLock	Lock( g_UserMng.m_AddRemoveLock );
	CUser* pUser	= g_UserMng.GetUser( lpszAccount );
	if( pUser )
	{
#ifdef __J0519
		pUser->m_idPlayer	= 0;
#else	// __J0519
		*pUser->m_lpszPlayer	= '\0';
#endif	// __J0519
		g_dpLoginSrvr.DestroyPlayer( pUser->m_dpid );
	}
	else
	{
		WriteLog( "OnQueryRemovePlayer(): lpszAccount not found, %s", lpszAccount );
	}
}

#ifdef __J0519
void CDPCoreClient::SendLeave( u_long idPlayer )
#else	// __J0519
void CDPCoreClient::SendLeave( char* lpszPlayer )
#endif	// __J0519
{
	BEFORESEND( ar, PACKETTYPE_LEAVE );
#ifdef __J0519
	ar << idPlayer;
#else	// __J0519
	ar.WriteString( lpszPlayer );
#endif	// __J0519
	SEND( ar, this, DPID_SERVERPLAYER );
}

CDPCoreClient	g_dpCoreClient;