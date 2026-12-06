#include "StdAfx.h"
#include "SessionCleanupV1.h"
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
    if(!lpMsg || dwMsgSize<sizeof(DPID)+sizeof(DWORD))return;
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

void CDPLoginSrvr::SendError( LONG lError, DPID dpid,DWORD authKey )
{
	BEFORESENDSOLE( ar, PACKETTYPE_ERROR, dpid );
	ar << lError;
    if(LegacyLoginIngressV1::ValidKey(authKey))ar << authKey;
	SEND( ar, this, DPID_ALLPLAYERS );
}

void CDPLoginSrvr::SendFail( long lError, const char* lpszAccount,DWORD authKey,DPID client )
{
	BEFORESENDSOLE( ar, PACKETTYPE_FAIL, client );
	ar << lError;
	ar.WriteString( lpszAccount );
    ar << authKey;
	SEND( ar, this, DPID_ALLPLAYERS );
}

void CDPLoginSrvr::SendCloseExistingConnection( const char* lpszAccount, LONG lError,DWORD authKey )
{
	BEFORESENDSOLE( ar, PACKETTYPE_CLOSE_EXISTING_CONNECTION, DPID_UNKNOWN );
	ar.WriteString( lpszAccount );
#if defined( __BILLING0712 ) || defined( __S0114_RELOADPRO )
	ar << lError;
#endif // defined( __BILLING0712 ) || defined( __S0114_RELOADPRO )
    ar << authKey;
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
    char account[MAX_ACCOUNT]={0};DWORD time=0,key=0;
    if(!LegacyLoginIngressV1::ReadField(ar,account,LegacyLoginIngressV1::SqlAccountBytes))return;
#ifdef __J0519
    u_long player=0;ar >> player;
#else
    char player[MAX_PLAYER]={0};
    if(!LegacyLoginIngressV1::ReadField(ar,player,16,false))return;
#endif
    ar >> time >> key;
    if(ar.IsOverrun()||ar.GetRemaining()!=0||uBufSize<sizeof(DWORD)||
       !LegacyLoginIngressV1::ValidKey(key))return;
    if(!g_dpAccountClient.SendRemoveAccount(account,key))
    {WriteLog("DB_STALE_LOGIN_LEAVE_IGNORED");return;}
    const u_long originalBytes=uBufSize-sizeof(DWORD);
    LPDB_OVERLAPPED_PLUS job=g_DbManager.m_pDbIOData->Alloc();
    if(!job)return;
    ZeroMemory(&job->Overlapped,sizeof(job->Overlapped));
    DB_COPY_PACKET(job,lpBuf,originalBytes);
    job->uBufSize=originalBytes;job->dpid=dpid;job->nQueryMode=SAVE_PLAY_TIME;
    if(!PostQueuedCompletionStatus(g_DbManager.m_hIOCPPut,1,NULL,&job->Overlapped))
    {g_DbManager.m_pDbIOData->Free(job);WriteError("LOGIN_PLAYTIME_QUEUE_POST_FAILED");}
}

void CDPLoginSrvr::OnCloseError( CAr & ar, DPID, LPBYTE, u_long )
{
    char account[MAX_ACCOUNT]={0};DWORD key=0;
    if(!LegacyLoginIngressV1::ReadField(ar,account,LegacyLoginIngressV1::SqlAccountBytes))return;
    ar >> key;
    if(ar.IsOverrun()||ar.GetRemaining()!=0||!LegacyLoginIngressV1::ValidKey(key))return;
    g_dpAccountClient.SendRemoveAccount(account,key);
}

CDPLoginSrvr	g_dpLoginSrvr;