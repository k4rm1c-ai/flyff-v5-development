#include "stdafx.h"
#include "CharacterHandoffV1.h"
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
    char account[MAX_ACCOUNT]={0},name[MAX_PLAYER]={0};
    DWORD key=0;u_long id=0;BYTE accepted=0;
    ar >> key;
    if(!LegacyLoginIngressV1::ReadField(ar,account,LegacyLoginIngressV1::SqlAccountBytes))return;
    ar >> id;
    if(!LegacyLoginIngressV1::ReadField(ar,name,16))return;
    ar >> accepted;
    if(ar.IsOverrun()||ar.GetRemaining()!=0||accepted>1)return;
    CMclAutoLock lock(g_UserMng.m_AddRemoveLock);
    CUser* user=g_UserMng.GetUser(account);
    if(!user||user->m_bIllegal||!SessionCleanupV1::Matches(user->m_dwAuthKey,key)||
       !CharacterHandoffV1::Selection(user->m_preJoinPlayer,id,user->m_preJoinName,name))
    {WriteLog("LOGIN_STALE_PREJOIN_IGNORED");return;}
    if(user->m_preJoinAccepted)return;
    if(accepted)
    {
        user->m_preJoinAccepted=TRUE;
        g_dpLoginSrvr.SendHdr(PACKETTYPE_PRE_JOIN,user->m_dpid);
    }
    else
    {
#ifdef __J0519
        user->m_idPlayer=0;
#else
        user->m_lpszPlayer[0]=0;
#endif
        g_dpLoginSrvr.DestroyPlayer(user->m_dpid);
    }
}

void CDPCoreClient::OnQueryRemovePlayer( CAr & ar )
{
    char account[MAX_ACCOUNT]={0};DWORD key=0;u_long id=0;
    if(!LegacyLoginIngressV1::ReadField(ar,account,LegacyLoginIngressV1::SqlAccountBytes))return;
    ar >> key >> id;
    if(ar.IsOverrun()||ar.GetRemaining()!=0||!id)return;
    CMclAutoLock lock(g_UserMng.m_AddRemoveLock);
    CUser* user=g_UserMng.GetUser(account);
    if(!user||!SessionCleanupV1::Matches(user->m_dwAuthKey,key)||user->m_preJoinPlayer!=id)
    {WriteLog("LOGIN_STALE_CORE_REMOVE_IGNORED");return;}
#ifdef __J0519
    user->m_idPlayer=0;
#else
    user->m_lpszPlayer[0]=0;
#endif
    g_dpLoginSrvr.DestroyPlayer(user->m_dpid);
}

#ifdef __J0519
void CDPCoreClient::SendLeave( u_long idPlayer,DWORD key )
#else	// __J0519
void CDPCoreClient::SendLeave( char* lpszPlayer,DWORD key )
#endif	// __J0519
{
	BEFORESEND( ar, PACKETTYPE_LEAVE );
#ifdef __J0519
	ar << idPlayer;
#else	// __J0519
	ar.WriteString( lpszPlayer );
#endif	// __J0519
    ar << key;
	SEND( ar, this, DPID_SERVERPLAYER );
}

CDPCoreClient	g_dpCoreClient;