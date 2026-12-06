#include "stdafx.h"
#include "CharacterHandoffV1.h"
#include "dpcachesrvr.h"
#include "dploginsrvr.h"
#include "msghdr.h"
#include "player.h"

extern	CDPCacheSrvr	g_DPCacheSrvr;
extern	CPlayerMng	g_PlayerMng;

// %Y%m%d%H%M%S

CDPLoginSrvr::CDPLoginSrvr() 
{
	BEGIN_MSG;
#ifdef __J1121
	ON_MSG( PACKETTYPE_QUERYTICKCOUNT, &CDPLoginSrvr::OnQueryTickCount );
#endif	// __J1121
	ON_MSG( PACKETTYPE_PRE_JOIN, &CDPLoginSrvr::OnPreJoin );
	ON_MSG( PACKETTYPE_LEAVE, &CDPLoginSrvr::OnLeave );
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
				OnAddConnection( lpCreatePlayer->dpId );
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
	CAr ar( (LPBYTE)lpMsg, dwMsgSize );
	GETTYPE( ar );
	void ( theClass::*pfn )( theParameters )
		=	GetHandler( dw );
	
	if( pfn ) {
		( this->*( pfn ) )( ar );
	}
	else {
		ASSERT( 0 );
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
		g_DPCacheSrvr.SendHdr( PACKETTYPE_DESTROY_ALLPLAYERS, DPID_ALLPLAYERS, DPID_ALLPLAYERS );
		s_dpid	= 0xFFFFFFFF;
		g_PlayerMng.Free();
	}
}

#ifdef __J1121
void CDPLoginSrvr::OnQueryTickCount( CAr & ar )
{
	DWORD dwTime;
	ar >> dwTime;

	BEFORESEND( ar1, PACKETTYPE_QUERYTICKCOUNT );
	ar1 << dwTime << g_TickCount.GetTickCount();
	SEND( ar1, this, DPID_ALLPLAYERS );
}
#endif	// __J1121

void CDPLoginSrvr::OnPreJoin( CAr & ar )
{
    char account[MAX_ACCOUNT]={0},name[MAX_PLAYER]={0};DWORD key=0;u_long id=0;
    ar >> key;
    if(!LegacyLoginIngressV1::ReadField(ar,account,LegacyLoginIngressV1::SqlAccountBytes))return;
    ar >> id;
    if(!LegacyLoginIngressV1::ReadField(ar,name,16)||ar.IsOverrun()||ar.GetRemaining()!=0||
       !id||!LegacyLoginIngressV1::ValidKey(key))return;
    CMclAutoLock lock(g_PlayerMng.m_AddRemoveLock);
    CPlayer* existing=g_PlayerMng.GetPlayer(id);
    BOOL accepted=FALSE;
    if(existing)
        accepted=SessionCleanupV1::Recipient(existing->m_loginAuthKey,key,existing->lpszAccount,account) &&
            !strcmp(existing->lpszPlayer,name);
    else if(!g_PlayerMng.GetPlayer(name))
        accepted=g_PlayerMng.AddPlayer(id,name,account,key);
    if(!accepted)WriteLog("CORE_DUPLICATE_PREJOIN_REJECTED");
    BEFORESEND(ar1,PACKETTYPE_PRE_JOIN);
    ar1 << key;ar1.WriteString(account);ar1 << id;ar1.WriteString(name);ar1 << (BYTE)accepted;
    SEND(ar1,this,DPID_ALLPLAYERS);
}

void CDPLoginSrvr::OnLeave( CAr & ar )
{
    DWORD key=0;
#ifdef __J0519
    u_long id=0;ar >> id;
#else
    char name[MAX_PLAYER]={0};
    if(!LegacyLoginIngressV1::ReadField(ar,name,16))return;
#endif
    ar >> key;
    if(ar.IsOverrun()||ar.GetRemaining()!=0||!LegacyLoginIngressV1::ValidKey(key))return;
    CMclAutoLock lock(g_PlayerMng.m_AddRemoveLock);
#ifdef __J0519
    CPlayer* player=g_PlayerMng.GetPlayer(id);
#else
    CPlayer* player=g_PlayerMng.GetPlayer(name);
#endif
    if(player&&SessionCleanupV1::Matches(player->m_loginAuthKey,key))
        g_PlayerMng.RemovePlayer(player);
    else WriteLog("CORE_STALE_LOGIN_LEAVE_IGNORED");
}

void CDPLoginSrvr::SendQueryRemovePlayer( const CHAR* lpszAccount,DWORD key,u_long id )
{
	BEFORESEND( ar, PACKETTYPE_DESTROY_PLAYER );
	ar.WriteString( lpszAccount );
    ar << key << id;
	SEND( ar, this, DPID_ALLPLAYERS );
}

CDPLoginSrvr	g_dpLoginSrvr;