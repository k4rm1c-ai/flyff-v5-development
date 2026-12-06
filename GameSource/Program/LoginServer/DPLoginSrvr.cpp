#include "StdAfx.h"
#include "DPDatabaseClient.h"
#include "dpcoreclient.h"
extern	CDPCoreClient	g_dpCoreClient;
#include "DPLoginSrvr.h"
#include "User.h"
#include "LegacyLoginIngressV1.h"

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
    if(!lpMsg || dwMsgSize<sizeof(DPID)+sizeof(DWORD))
    {WriteError("LOGIN_SHORT_PACKET");return;}
    static const size_t nSize=sizeof(DPID);
    CAr ar((LPBYTE)lpMsg+nSize,dwMsgSize-nSize);
	GETTYPE( ar );
	void ( theClass::*pfn )( theParameters )	=	GetHandler( dw );
	
	if( pfn )
	{
		( this->*( pfn ) )( ar, idFrom );
	}
    else
    {
        // Internal DB messages are never accepted from game clients.
        if(dw!=PACKETTYPE_CREATE_PLAYER && dw!=PACKETTYPE_DEL_PLAYER)return;
        CMclAutoLock lock(g_UserMng.m_AddRemoveLock);
        CUser* user=g_UserMng.GetUser(idFrom);
        if(!user || user->m_bIllegal || user->m_preJoinPlayer ||
           !LegacyLoginIngressV1::Mutation((LPBYTE)lpMsg+nSize+sizeof(DWORD),
              dwMsgSize-nSize-sizeof(DWORD),dw==PACKETTYPE_CREATE_PLAYER,
              user->m_pKey,user->m_dwAuthKey,user->m_bPlayerListReady!=FALSE))
        {SendError(ERROR_ILLEGAL_ACCESS,idFrom);return;}
        user->m_bPlayerListReady=FALSE;
        user->m_ownedRoster=CharacterHandoffV1::Empty();
        g_dpDBClient.SendToServer(idFrom,lpMsg,dwMsgSize);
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
char lpszAddress[16]={0}, lpszAccount[MAX_ACCOUNT]={0}, lpszPassword[MAX_PASSWORD]={0}, lpVer[32]={0};
    struct ClearPassword {char* value;~ClearPassword(){SecureZeroMemory(value,MAX_PASSWORD);}} clear={lpszPassword};
	DWORD dwAuthKey;

	// .masq//: SEC-03. Bounded reads; a bad length drops the socket before login.
	if(!LegacyLoginIngressV1::ReadField(ar,lpVer,LegacyLoginIngressV1::VersionBytes))
	{
		DestroyPlayer( dpid );
		return;
	}
	ar >> dwAuthKey;
	if(!LegacyLoginIngressV1::ReadField(ar,lpszAccount,LegacyLoginIngressV1::SqlAccountBytes) || !LegacyLoginIngressV1::ReadField(ar,lpszPassword,LegacyLoginIngressV1::SqlPasswordBytes))
	{
		DestroyPlayer( dpid );
		return;
	}
	DWORD dwID;
	ar >> dwID;
	if(ar.IsOverrun()||ar.GetRemaining()!=0||!LegacyLoginIngressV1::ValidKey(dwAuthKey)) { DestroyPlayer(dpid); return; }
	if(strcmp(lpVer,g_szMSG_VER)!=0) { SendError(ERROR_ILLEGAL_VER,dpid); return; }

	GetPlayerAddr( dpid, lpszAddress );

    CMclAutoLock lock(g_UserMng.m_AddRemoveLock);
    if(g_UserMng.GetUser(dpid))return;
    if(g_UserMng.AddUser(lpszAccount,dpid,dwAuthKey))
    {
#ifdef __MSVR
        g_dpDBClient.SendGetPlayerList(dpid,lpszAccount,lpszPassword,dwAuthKey,(u_long)dwID);
#endif
    }
    else
    {
        WriteLog("LOGIN_DUPLICATE_NEW_CONNECTION_REJECTED");
        SendError(ERROR_FLYFF_ACCOUNT,dpid);
        DestroyPlayer(dpid);
    }
}

void CDPLoginSrvr::OnRemoveConnection( DPID dpid )
{
	g_UserMng.RemoveUser( dpid );
}

void CDPLoginSrvr::OnPreJoin( CAr & ar, DPID dpid )
{
    char account[MAX_ACCOUNT]={0}, name[MAX_PLAYER]={0};u_long id=0;
    if(!LegacyLoginIngressV1::ReadField(ar,account,LegacyLoginIngressV1::SqlAccountBytes))
    {DestroyPlayer(dpid);return;}
    ar >> id;
    if(!LegacyLoginIngressV1::ReadField(ar,name,16)||ar.IsOverrun()||ar.GetRemaining()!=0||!id)
    {DestroyPlayer(dpid);return;}
    CMclAutoLock lock(g_UserMng.m_AddRemoveLock);
    CUser* user=g_UserMng.GetUser(dpid);
    if(!user||user->m_bIllegal||!user->m_bPlayerListReady||
       strcmp(account,user->m_pKey)||!CharacterHandoffV1::Owns(user->m_ownedRoster,id,name))
    {SendError(ERROR_ILLEGAL_ACCESS,dpid);return;}
    if(user->m_preJoinPlayer)return; // one selection per connection
    user->m_preJoinPlayer=id;
    strcpy_s(user->m_preJoinName,sizeof(user->m_preJoinName),name);
#ifdef __J0519
    user->m_idPlayer=id;
#else
    strcpy_s(user->m_lpszPlayer,sizeof(user->m_lpszPlayer),name);
#endif
    g_dpCoreClient.SendPreJoin(user->m_dwAuthKey,account,id,name);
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