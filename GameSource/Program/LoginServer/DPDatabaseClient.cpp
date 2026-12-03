#include "stdafx.h"
#include "dploginsrvr.h"
#include "dpdatabaseclient.h"
#include "mytrace.h"
#include "user.h"

extern	CDPLoginSrvr	g_dpLoginSrvr;
extern	CMyTrace	g_MyTrace;
extern	char	g_lpDBAddr[16];

extern	CUserMng	g_UserMng;

CDPDatabaseClient::CDPDatabaseClient()
{
	BEGIN_MSG;
	ON_MSG( PACKETTYPE_CLOSE_EXISTING_CONNECTION, &CDPDatabaseClient::OnCloseExistingConnection );
	ON_MSG( PACKETTYPE_ONE_HOUR_NOTIFY, &CDPDatabaseClient::OnOneHourNotify );
	ON_MSG( PACKETTYPE_PLAYER_LIST, &CDPDatabaseClient::OnPlayerList );
	ON_MSG( PACKETTYPE_FAIL, &CDPDatabaseClient::OnFail );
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
	static size_t	nSize	= sizeof(DPID);

	LPBYTE lpBuf	= (LPBYTE)lpMsg + nSize;
	ULONG	uBufSize	= dwMsgSize - nSize;
	DPID dpidUser	= *(UNALIGNED LPDPID)lpMsg;

	CAr ar( lpBuf, uBufSize );
	GETTYPE( ar );
	void ( theClass::*pfn )( theParameters )	=	GetHandler( dw );
	
	if( pfn ) {
		( this->*( pfn ) )( ar, dpidUser, lpBuf, uBufSize );
	}
	else {
		g_dpLoginSrvr.Send( lpBuf, uBufSize, dpidUser );
	}
}

#ifdef __J0519
void CDPDatabaseClient::SendLeave( const char* lpszAccount, u_long idPlayer, DWORD dwPlayTime )
#else	// __J0519
void CDPDatabaseClient::SendLeave( const char* lpszAccount, const char* lpszPlayer, DWORD dwPlayTime )
#endif	// __J0519
{
#ifdef __INTERNALSERVER
	time_t cur = time(NULL);
	WriteLog( "Login CDPDatabaseClient::SendLeave (%s) - %s\n", lpszAccount, ctime( &cur ) );
#endif
			
	BEFORESENDSOLE( ar, PACKETTYPE_LEAVE, DPID_UNKNOWN );
	ar.WriteString( lpszAccount );
#ifdef __J0519
	ar << idPlayer;
#else	// __J0519
	ar.WriteString( lpszPlayer );
#endif	// __J0519
	ar << dwPlayTime;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPDatabaseClient::SendCloseError( const char* lpszAccount )
{
	BEFORESENDSOLE( ar, PACKETTYPE_CLOSE_ERROR, DPID_UNKNOWN );
	ar.WriteString( lpszAccount );
	SEND( ar, this, DPID_SERVERPLAYER );
}
/*
void CDPDatabaseClient::OnDisconnCertifier( CAr & ar, DPID dpid, LPBYTE lpBuf, u_long uBufSize )
{
static	\
	TCHAR	lpszAccount[MAX_ACCOUNT];

	ar.ReadString( lpszAccount );

	CUser* pUser;
	CMclAutoLock	Lock( g_UserMng.m_AddRemoveLock );

	pUser	= g_UserMng.GetUser( lpszAccount );
	if( pUser )
		g_dpLoginSrvr.Send( lpBuf, uBufSize, pUser->m_dpid );
}
*/
void CDPDatabaseClient::OnCloseExistingConnection( CAr & ar, DPID dpid, LPBYTE lpBuf, u_long uBufSize )
{
	char lpszAccount[MAX_ACCOUNT]	= { 0, };
	LONG lError = 0;

	ar.ReadString( lpszAccount );
#if defined( __BILLING0712 ) || defined( __S0114_RELOADPRO )
	ar >> lError;
#endif // defined( __BILLING0712 ) || defined( __S0114_RELOADPRO )

	CMclAutoLock	Lock( g_UserMng.m_AddRemoveLock );
	CUser* pUser	= g_UserMng.GetUser( lpszAccount );
	if( pUser )
	{
		if( lError )
			g_dpLoginSrvr.SendError( lError, pUser->m_dpid );

		g_dpLoginSrvr.DestroyPlayer( pUser->m_dpid );
	}
	else
	{
		SendCloseError( lpszAccount );	// not found
		WriteLog( "OnCloseExistingConnection(): pUser is NULL, %s", lpszAccount );
	}
}

void CDPDatabaseClient::OnOneHourNotify( CAr & ar, DPID dpid, LPBYTE lpBuf, u_long uBufSize )
{
	char lpszAccount[MAX_ACCOUNT]	= { 0, };
	ar.ReadString( lpszAccount );
	
	CMclAutoLock	Lock( g_UserMng.m_AddRemoveLock );
	CUser* pUser	= g_UserMng.GetUser( lpszAccount );
	if( pUser )
	{
		g_dpLoginSrvr.SendHdr( PACKETTYPE_ONE_HOUR_NOTIFY, pUser->m_dpid );
	}
}


#ifdef __MSVR
void CDPDatabaseClient::SendGetPlayerList( DPID idFrom, const char* lpszAccount, const char* lpszPassword, DWORD dwAuthKey, u_long uIdofMulti )
{
	BEFORESENDSOLE( ar, PACKETTYPE_GETPLAYERLIST, idFrom );
	ar << dwAuthKey;
	ar << uIdofMulti;

	ar.WriteString( lpszAccount );
	ar.WriteString( lpszPassword );
	SEND( ar, this, DPID_SERVERPLAYER );
}
#endif	// __MSVR

void CDPDatabaseClient::OnPlayerList( CAr & ar, DPID dpid, LPBYTE lpBuf, u_long uBufSize )
{
	DWORD dwAuthKey;
	ar >> dwAuthKey;

	CUser* pUser;
	CMclAutoLock	Lock( g_UserMng.m_AddRemoveLock );

	pUser	= g_UserMng.GetUser( dpid );
	if( pUser && pUser->m_dwAuthKey == dwAuthKey )
		g_dpLoginSrvr.Send( lpBuf, uBufSize, dpid );
}

void CDPDatabaseClient::OnFail( CAr & ar, DPID dpid, LPBYTE lpBuf, u_long uBufSize )
{
	long lError;
	char lpszAccount[MAX_ACCOUNT]	= { 0, };
	ar >> lError;
	ar.ReadString( lpszAccount );
	switch( lError )
	{
		case ERROR_FLYFF_ACCOUNT:
			{
				CMclAutoLock	Lock( g_UserMng.m_AddRemoveLock );
				CUser* pUser	= g_UserMng.GetUser( lpszAccount );
				if( pUser )
				{
					pUser->m_bIllegal	= TRUE;
					g_dpLoginSrvr.DestroyPlayer( pUser->m_dpid );
					WriteLog( "OnFail(): ERROR_FLYFF_ACCOUNT, %s", lpszAccount );
				}
				else
				{
					WriteLog( "OnFail(): pUser is NULL, %s", lpszAccount );
				}
				break;
			}
	}
}


CDPDatabaseClient	g_dpDBClient;
