#include "stdafx.h"
#include "SessionCleanupV1.h"
#include "dploginsrvr.h"
#include "dpdatabaseclient.h"
#include "mytrace.h"
#include "user.h"
#include "LegacyLoginIngressV1.h"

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
    ON_MSG(PACKETTYPE_ERROR,&CDPDatabaseClient::OnError);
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
    if(!lpMsg || dwMsgSize<sizeof(DPID)+sizeof(DWORD))return;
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
void CDPDatabaseClient::SendLeave( const char* lpszAccount, u_long idPlayer, DWORD dwPlayTime,DWORD authKey )
#else	// __J0519
void CDPDatabaseClient::SendLeave( const char* lpszAccount, const char* lpszPlayer, DWORD dwPlayTime,DWORD authKey )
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
	ar << dwPlayTime << authKey;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPDatabaseClient::SendCloseError( const char* lpszAccount,DWORD authKey )
{
	BEFORESENDSOLE( ar, PACKETTYPE_CLOSE_ERROR, DPID_UNKNOWN );
	ar.WriteString( lpszAccount );
    ar << authKey;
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
void CDPDatabaseClient::OnCloseExistingConnection( CAr & ar, DPID, LPBYTE, u_long )
{
    char account[MAX_ACCOUNT]={0};LONG error=0;DWORD key=0;
    if(!LegacyLoginIngressV1::ReadField(ar,account,LegacyLoginIngressV1::SqlAccountBytes))return;
#if defined(__BILLING0712) || defined(__S0114_RELOADPRO)
    ar >> error;
#endif
    ar >> key;
    if(ar.IsOverrun()||ar.GetRemaining()!=0||!LegacyLoginIngressV1::ValidKey(key))return;
    CMclAutoLock lock(g_UserMng.m_AddRemoveLock);
    CUser* user=g_UserMng.GetUser(account);
    if(user && SessionCleanupV1::Matches(user->m_dwAuthKey,key))
    {
        if(error)g_dpLoginSrvr.SendError(error,user->m_dpid);
        g_dpLoginSrvr.DestroyPlayer(user->m_dpid);
    }
    else
    {
        // A delayed close can acknowledge only the original key, never
        // disconnect the replacement login.
        SendCloseError(account,key);
        WriteLog("LOGIN_STALE_CLOSE_IGNORED");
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
    DWORD key=0;int count=0;ar >> key >> count;
    CharacterHandoffV1::Roster roster={};
    if(ar.IsOverrun()||count<0||count>3||
       !lpBuf||uBufSize<sizeof(DWORD)*3+sizeof(roster))return;
    memcpy(&roster,lpBuf+uBufSize-sizeof(roster),sizeof(roster));
    if(!CharacterHandoffV1::Valid(roster)||roster.count!=(uint32_t)count)return;
    CMclAutoLock lock(g_UserMng.m_AddRemoveLock);
    CUser* user=g_UserMng.GetUser(dpid);
    if(!user||user->m_bIllegal||user->m_preJoinPlayer||
       !SessionCleanupV1::Matches(user->m_dwAuthKey,key))return;
    user->m_ownedRoster=roster;
    user->m_bPlayerListReady=TRUE;
    g_dpLoginSrvr.Send(lpBuf,uBufSize-sizeof(roster),dpid);
}

void CDPDatabaseClient::OnError(CAr& ar,DPID dpid,LPBYTE lpBuf,u_long bytes)
{
    LONG error=0;ar >> error;
    if(ar.IsOverrun())return;
    if(ar.GetRemaining()==0){g_dpLoginSrvr.Send(lpBuf,bytes,dpid);return;}
    DWORD key=0;ar >> key;
    if(ar.IsOverrun()||ar.GetRemaining()!=0)return;
    CMclAutoLock lock(g_UserMng.m_AddRemoveLock);
    CUser* user=g_UserMng.GetUser(dpid);
    if(!user||!SessionCleanupV1::Matches(user->m_dwAuthKey,key))return;
    // Refresh is queued by DatabaseServer. Do not authorize a selection
    // from a roster whose mutation result has not been reloaded.
    g_dpLoginSrvr.SendError(error,dpid);
}

void CDPDatabaseClient::OnFail( CAr & ar, DPID dpid, LPBYTE, u_long )
{
    LONG error=0;char account[MAX_ACCOUNT]={0};DWORD key=0;
    ar >> error;
    if(!LegacyLoginIngressV1::ReadField(ar,account,LegacyLoginIngressV1::SqlAccountBytes))return;
    ar >> key;
    if(ar.IsOverrun()||ar.GetRemaining()!=0||error!=ERROR_FLYFF_ACCOUNT||
       !LegacyLoginIngressV1::ValidKey(key))return;
    CMclAutoLock lock(g_UserMng.m_AddRemoveLock);
    CUser* user=g_UserMng.GetUser(dpid);
    if(!user || user->m_bPlayerListReady ||
       !SessionCleanupV1::Recipient(user->m_dwAuthKey,key,user->m_pKey,account))
    {WriteLog("LOGIN_STALE_FAILURE_IGNORED");return;}
    user->m_bIllegal=TRUE;
    g_dpLoginSrvr.SendError(error,dpid);
    g_dpLoginSrvr.DestroyPlayer(dpid);
}

CDPDatabaseClient	g_dpDBClient;
