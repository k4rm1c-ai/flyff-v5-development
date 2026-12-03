#include "StdAfx.h"
#include "dpaccountclient.h"
#include "DPLoginSrvr.h"
#include "MyTrace.h"
#include "..\_Network\Objects\Obj.h"
#include "misc.h"
#include <mmsystem.h>

extern	CMyTrace	g_MyTrace;
extern	CProject	prj;
extern	APP_INFO	g_appInfo;
extern	CDPAccountClient	g_dpAccountClient;

CDPLoginSrvr::CDPLoginSrvr()
{
	BEGIN_MSG;
	ON_MSG( PACKETTYPE_GETPLAYERLIST, &CDPLoginSrvr::OnGetPlayerList );
	ON_MSG( PACKETTYPE_CREATE_PLAYER, &CDPLoginSrvr::OnCreatePlayer );
	ON_MSG( PACKETTYPE_DEL_PLAYER, &CDPLoginSrvr::OnRemovePlayer );
	ON_MSG( PACKETTYPE_LEAVE, &CDPLoginSrvr::OnLeave );
	ON_MSG( PACKETTYPE_CLOSE_ERROR, &CDPLoginSrvr::OnCloseError );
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
				LPDPMSG_CREATEPLAYERORGROUP lpCreatePlayer	= (LPDPMSG_CREATEPLAYERORGROUP)lpMsg;
//				g_MyTrace.Add( CMyTrace::Key("Login" ), FALSE, "" );
				OnAddConnection( lpCreatePlayer->dpId );
				break;
			}
		case DPSYS_DESTROYPLAYERORGROUP:
			{
				LPDPMSG_DESTROYPLAYERORGROUP lpDestroyPlayer	= (LPDPMSG_DESTROYPLAYERORGROUP)lpMsg;
//				g_MyTrace.Add( CMyTrace::Key("Login" ), TRUE, "" );
				OnRemoveConnection( lpDestroyPlayer->dpId );
				break;
			}
	}
}

void CDPLoginSrvr::UserMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID idFrom )
{
	static size_t	nSize	= sizeof(DPID);
	
	CAr ar( (LPBYTE)lpMsg + nSize, dwMsgSize - nSize );
	GETTYPE( ar );
	void ( theClass::*pfn )( theParameters )	=	GetHandler( dw );
	
	if( pfn ) {
		( this->*( pfn ) )( ar, *(UNALIGNED LPDPID)lpMsg, (LPBYTE)lpMsg + nSize + nSize, dwMsgSize - nSize - nSize );
	}
	else {
		TRACE( "Handler not found(%08x)\n", dw );
	}
}

DPID	s_dpid	= 0xFFFFFFFF;
void CDPLoginSrvr::OnAddConnection( DPID dpid )
{
	if( s_dpid == 0xFFFFFFFF )
		s_dpid	= dpid;
}

void CDPLoginSrvr::OnRemoveConnection( DPID dpid )
{
	if( s_dpid == dpid )
	{
		g_dpAccountClient.SendRemoveAllAccounts();
		s_dpid	= 0xFFFFFFFF;
	}
}

void CDPLoginSrvr::SendError( LONG lError, DPID dpid )
{
	BEFORESENDSOLE( ar, PACKETTYPE_ERROR, dpid );
	ar << lError;
	SEND( ar, this, DPID_ALLPLAYERS );
}

void CDPLoginSrvr::SendFail( long lError, const char* lpszAccount )
{
	BEFORESENDSOLE( ar, PACKETTYPE_FAIL, DPID_UNKNOWN );
	ar << lError;
	ar.WriteString( lpszAccount );
	SEND( ar, this, DPID_ALLPLAYERS );
}

void CDPLoginSrvr::SendCloseExistingConnection( const char* lpszAccount, LONG lError )
{
	BEFORESENDSOLE( ar, PACKETTYPE_CLOSE_EXISTING_CONNECTION, DPID_UNKNOWN );
	ar.WriteString( lpszAccount );
#if defined( __BILLING0712 ) || defined( __S0114_RELOADPRO )
	ar << lError;
#endif // defined( __BILLING0712 ) || defined( __S0114_RELOADPRO )
	SEND( ar, this, DPID_ALLPLAYERS );
}

void CDPLoginSrvr::SendOneHourNotify( const char* lpszAccount)
{
	BEFORESENDSOLE( ar, PACKETTYPE_ONE_HOUR_NOTIFY, DPID_UNKNOWN );
	ar.WriteString( lpszAccount );
	SEND( ar, this, DPID_ALLPLAYERS );
}

void CDPLoginSrvr::SendPlayerList( const char* lpszAccount, const char* lpszPassword, DPID dpid, DWORD dwAuthKey )
{
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus	= g_DbManager.m_pDbIOData->Alloc();
	lpDbOverlappedPlus->dpid	= dpid;
	lpDbOverlappedPlus->nQueryMode	= SENDPLAYERLIST;
	lpDbOverlappedPlus->dwAuthKey	= dwAuthKey;
	strcpy( lpDbOverlappedPlus->AccountInfo.szAccount, lpszAccount );
	strcpy( lpDbOverlappedPlus->AccountInfo.szPassword, lpszPassword );
	PostQueuedCompletionStatus( g_DbManager.m_hIOCPGet, 1, NULL, &lpDbOverlappedPlus->Overlapped );
}

void CDPLoginSrvr::OnCreatePlayer( CAr & ar, DPID dpid, LPBYTE lpBuf, u_long uBufSize )
{
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus = g_DbManager.m_pDbIOData->Alloc();
	DB_COPY_PACKET( lpDbOverlappedPlus, lpBuf, uBufSize );
	lpDbOverlappedPlus->uBufSize	= uBufSize;
	lpDbOverlappedPlus->dpid = dpid;
	lpDbOverlappedPlus->nQueryMode = CREATEPLAYER;
	PostQueuedCompletionStatus( g_DbManager.m_hIOCPGet, 1, NULL, &lpDbOverlappedPlus->Overlapped );
}

void CDPLoginSrvr::OnRemovePlayer( CAr & ar, DPID dpid, LPBYTE lpBuf, u_long uBufSize )
{
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus = g_DbManager.m_pDbIOData->Alloc();
	DB_COPY_PACKET( lpDbOverlappedPlus, lpBuf, uBufSize );
	lpDbOverlappedPlus->uBufSize	= uBufSize;
	lpDbOverlappedPlus->dpid = dpid;
	lpDbOverlappedPlus->nQueryMode = REMOVEPLAYER;
	PostQueuedCompletionStatus( g_DbManager.m_hIOCPGet, 1, NULL, &lpDbOverlappedPlus->Overlapped );
}

void CDPLoginSrvr::OnGetPlayerList( CAr & ar, DPID dpid, LPBYTE lpBuf, u_long uBufSize )
{
	CAr ar1;
	ar1 << PACKETTYPE_GETPLAYERLIST;
	ar1.Write( lpBuf, uBufSize );
	ar1 << dpid;
	int nBlockSize;
	LPBYTE pBlock	= ar1.GetBuffer( &nBlockSize );
	g_dpAccountClient.Send( pBlock, nBlockSize, DPID_SERVERPLAYER );
}

void CDPLoginSrvr::OnLeave( CAr & ar, DPID dpid, LPBYTE lpBuf, u_long uBufSize )
{
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus		= g_DbManager.m_pDbIOData->Alloc();
	DB_COPY_PACKET( lpDbOverlappedPlus, lpBuf, uBufSize );
	lpDbOverlappedPlus->uBufSize	= uBufSize;
	lpDbOverlappedPlus->dpid	= dpid;
	lpDbOverlappedPlus->nQueryMode = SAVE_PLAY_TIME;
	PostQueuedCompletionStatus( g_DbManager.m_hIOCPPut, 1, NULL, &lpDbOverlappedPlus->Overlapped );

	char lpszAccount[MAX_ACCOUNT] = { 0, };
	ar.ReadString( lpszAccount );
	g_dpAccountClient.SendRemoveAccount( lpszAccount );

#ifdef __INTERNALSERVER
	time_t cur = time(NULL);
	WriteLog( "CDPLoginSrvr::OnLeave(%s) - %s\n", lpszAccount, ctime( &cur ));
#endif
}

void CDPLoginSrvr::OnCloseError( CAr & ar, DPID dpid, LPBYTE lpBuf, u_long uBufSize )
{
	char lpszAccount[MAX_ACCOUNT]	= { 0, };
	ar.ReadString( lpszAccount );
	g_dpAccountClient.SendRemoveAccount( lpszAccount );

#ifdef __INTERNALSERVER
	time_t cur = time(NULL);
	WriteLog( "CDPLoginSrvr::OnCloseError(%s) - %s\n", lpszAccount, ctime( &cur ));
#endif
}

CDPLoginSrvr	g_dpLoginSrvr;