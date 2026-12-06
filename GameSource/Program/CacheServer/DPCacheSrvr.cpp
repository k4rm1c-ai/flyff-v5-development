#include "StdAfx.h"
#include "WorldAttachmentV1.h"
#include "CharacterHandoffV1.h"
#include "DPClient.h"
#include "DPCoreClient.h"
#include "DPCacheSrvr.h"
#include "Player.h"
#ifdef __TRACE1027
#include "..\_UnhandledException\exceptionhandler.h"
#endif	// __TRACE1027

#ifdef __DISPLAY_PLAYER1115
#include "mytrace.h"
extern	CMyTrace	g_MyTrace;
#endif	// __DISPLAY_PLAYER1115

extern	CDPClientArray	g_DPClientArray;
extern	CDPCoreClient	g_DPCoreClient;
extern	CPlayerMng	g_PlayerMng;

#include "messenger.h"

CDPCacheSrvr::CDPCacheSrvr()
{
	BEGIN_MSG;
#ifdef __J0723
	ON_MSG( PACKETTYPE_GET_CLOCK, &CDPCacheSrvr::OnGetClock );
#endif	// __J0723
	ON_MSG( PACKETTYPE_JOIN, &CDPCacheSrvr::OnAddConnection );
#ifdef __KEEP_ALIVE1116
	ON_MSG( PACKETTYPE_KEEP_ALIVE, &CDPCacheSrvr::OnKeepAlive );
#endif	// __KEEP_ALIVE1116
}

CDPCacheSrvr::~CDPCacheSrvr()
{

}

void CDPCacheSrvr::SysMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID idFrom )
{
#ifdef __DISPLAY_PLAYER1115
	static	int	cbPlayer	= 0;
#endif	// __DISPLAY_PLAYERNUM1115

	switch( lpMsg->dwType )
	{
		case DPSYS_CREATEPLAYERORGROUP:
			{
				LPDPMSG_CREATEPLAYERORGROUP lpCreatePlayer	= (LPDPMSG_CREATEPLAYERORGROUP)lpMsg;
#ifdef __DISPLAY_PLAYER1115
				g_MyTrace.Add( CMyTrace::Key( "so" ), FALSE, "//%04d//", ++cbPlayer );
#endif	// __DISPLAY_PLAYERNUM1115
				g_PlayerMng.AddPlayer( lpCreatePlayer->dpId );
				break;
			}
		case DPSYS_DESTROYPLAYERORGROUP:
			{
#ifdef __DISPLAY_PLAYER1115
				g_MyTrace.Add( CMyTrace::Key( "so" ), FALSE, "//%04d//", --cbPlayer );
#endif	// __DISPLAY_PLAYERNUM1115
				LPDPMSG_DESTROYPLAYERORGROUP lpDestroyPlayer	= (LPDPMSG_DESTROYPLAYERORGROUP)lpMsg;
				OnRemoveConnection( lpDestroyPlayer->dpId );
				break;
			}
	}
}


void CDPCacheSrvr::UserMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID idFrom )
{
	static size_t	nSize	= sizeof(DPID);
	if( dwMsgSize < nSize + sizeof(DWORD) )
	{
		WriteError( "PACKET//0" );
		return;
	}

	CAr ar( (LPBYTE)lpMsg + nSize, dwMsgSize - nSize );
	GETTYPE( ar );
	if( ar.IsOverrun() ) return;
    // These are internal server lifecycle messages, not Neuz requests.
    switch(dw){
    case PACKETTYPE_LEAVE:case PACKETTYPE_REPLACE:
    case PACKETTYPE_QUERY_DESTROY_PLAYER:case PACKETTYPE_DESTROY_PLAYER:
    case PACKETTYPE_COMMAND_WORLD_READY:case PACKETTYPE_COMMAND_WORLD_ROUTE:
        return;
    }

#ifdef __TRACE1027
	ADDERRORSEQ( 0, dw );
#endif	// __TRACE1027

	void ( theClass::*pfn )( theParameters )	=	GetHandler( dw );
	
	if( pfn ) {
		( this->*( pfn ) )( ar, idFrom, (BYTE*)lpMsg + sizeof(DPID), dwMsgSize - sizeof(DPID) );
	}
	else {
		switch( dw )
		{
			case PACKETTYPE_ADDPARTYMEMBER:
			case PACKETTYPE_REMOVEPARTYMEMBER:
			case PACKETTYPE_CHANGETROUP:
			case PACKETTYPE_CHANPARTYNAME:
			case PACKETTYPE_PARTYCHANGEITEMMODE:
			case PACKETTYPE_PARTYCHANGEEXPMODE:
			case PACKETTYPE_ADDFRIEND:
			case PACKETTYPE_GETFRIENDSTATE:
			case PACKETTYPE_SETFRIENDSTATE:
			case PACKETTYPE_FRIENDINTERCEPTSTATE:
			case PACKETTYPE_REMOVEFRIEND:
			case PACKETTYPE_PARTYCHANGELEADER:
#ifdef __NEWGUILD
			case PACKETTYPE_DESTROY_GUILD:
			case PACKETTYPE_ADD_GUILD_MEMBER:
			case PACKETTYPE_REMOVE_GUILD_MEMBER:
			case PACKETTYPE_GUILD_MEMBER_LEVEL:
			case PACKETTYPE_GUILD_AUTHORITY:	
			case PACKETTYPE_GUILD_PENYA:
			case PACKETTYPE_GUILD_SETNAME:
				
#ifdef __ADDNEWGUILD
			case PACKETTYPE_GUILD_CLASS:
			case PACKETTYPE_GUILD_NICKNAME:
#endif // __ADDNEWGUILD
			// WAR
#ifdef __GUILDWAR
			case PACKETTYPE_DECL_GUILD_WAR:		// 선전 포고
			case PACKETTYPE_ACPT_GUILD_WAR:		// 개전
			case PACKETTYPE_SURRENDER:	// 항복
			case PACKETTYPE_QUERY_TRUCE:	// 휴전
			case PACKETTYPE_ACPT_TRUCE:		// 휴전
#endif	// __GUILDWAR
#ifdef __GUILDVOTE
			case PACKETTYPE_NC_ADDVOTE:	   // 투표 입력 
			case PACKETTYPE_NC_REMOVEVOTE: // 투표 취소 
			case PACKETTYPE_NC_CLOSEVOTE:  // 투표 종료 
			case PACKETTYPE_NC_CASTVOTE:   // 투표하기 
#endif  // __GUILDVOTE
#endif	// __NEWGUILD
			case PACKETTYPE_SENDTAG:
				g_DPCoreClient.SendToServer( idFrom, lpMsg, dwMsgSize );
				break;
			default:
				g_DPClientArray.SendToServer( idFrom, lpMsg, dwMsgSize );
				break;
		}
	}
}


void CDPCacheSrvr::OnAddConnection( CAr & ar, DPID dpid, LPBYTE lpBuf, u_long uBufSize )
{
    // Validate the entire join payload before registering an ID or mutating CPlayer.
    CAr check(ar);
    DWORD checkedWorld = 0, checkedAuth = 0;
    D3DXVECTOR3 checkedPos;
    u_long checkedId = 0, checkedParty = 0, checkedGuild = 0, checkedWar = 0, checkedMulti = 0;
    BYTE checkedSlot = 0;
    char checkedPlayer[MAX_PLAYER]={0},checkedAccount[MAX_ACCOUNT]={0},checkedPassword[MAX_PASSWORD]={0};
    struct Scrub {char* p;~Scrub(){SecureZeroMemory(p,MAX_PASSWORD);}} scrub={checkedPassword};
    CMessenger checkedMessenger;
    check >> checkedWorld >> checkedPos >> checkedId >> checkedAuth >> checkedParty;
#ifdef __NEWGUILD
    check >> checkedGuild;
#ifdef __GUILDWAR
    check >> checkedWar;
#endif
#endif
#ifdef __MSVR
    check >> checkedMulti;
#endif
    checkedMessenger.Serialize(check);
    if( check.IsOverrun() || !LegacyLoginIngressV1::ReadField(check,checkedPlayer,16) || !LegacyLoginIngressV1::ReadField(check,checkedAccount,32)
        || !LegacyLoginIngressV1::ReadField(check,checkedPassword,32) )
    { ar.OnOverrun(NULL, 0); DestroyPlayer(dpid); return; }
    check >> checkedSlot;
    if( check.IsOverrun() || check.GetRemaining()!=0 || !LegacyLoginIngressV1::ValidKey(checkedAuth) || checkedSlot >= 3 || checkedWorld == 0 || checkedWorld == NULL_ID
        || checkedId == 0 || !_finite(checkedPos.x) || !_finite(checkedPos.y) || !_finite(checkedPos.z) )
    { ar.OnOverrun(NULL, 0); DestroyPlayer(dpid); return; }

CMessenger	messenger;
	D3DXVECTOR3	vPos;
	DWORD dwWorldID;
	u_long idPlayer;

	ar >> dwWorldID;
	ar >> vPos;
	ar >> idPlayer;
    CMclAutoLock sessionLock(g_PlayerMng.m_AddRemoveLock);
	CPlayer* pPlayer	= g_PlayerMng.GetPlayer( dpid );
	if( pPlayer )
	{
        if(pPlayer->m_idPlayer || pPlayer->m_dwAuthKey)return;
#ifdef __BUGFIX_CACHE_0125
		DPID dpid2	= g_PlayerMng.Join( idPlayer, dpid );
		if( dpid2 == DPID_UNKNOWN )	//
		{
#endif	// __BUGFIX_CACHE_0125
			GetPlayerAddr( dpid, pPlayer->m_lpAddr );
			pPlayer->m_dwWorldID	= dwWorldID;
#if !defined(__BUGFIX_POS0519)
			pPlayer->m_vPos		= vPos;
#endif
			pPlayer->m_idPlayer		= idPlayer;
			ar >> pPlayer->m_dwAuthKey;
			ar >> pPlayer->m_idParty;
#ifdef __NEWGUILD
			ar >> pPlayer->m_idGuild;
#ifdef __GUILDWAR
			ar >> pPlayer->m_idWar;
#endif	// __GUILDWAR
#endif	// __NEWGUILD
#	ifdef __MSVR
			ar >> pPlayer->m_uIdofMulti;
#	endif	// __MSVR
			messenger.Serialize( ar );
			ar.ReadString( pPlayer->m_lpszPlayer, sizeof( pPlayer->m_lpszPlayer ) );
			ar.ReadString( pPlayer->m_lpszAccount, sizeof( pPlayer->m_lpszAccount ) );
			ar.ReadString( pPlayer->m_lpszpw, sizeof( pPlayer->m_lpszpw ) );
			ar >> pPlayer->m_nSlot;
			g_DPCoreClient.SendAddPlayer( dpid, pPlayer, messenger );
#ifdef __BUGFIX_CACHE_0125
		}
		else
		{
			DestroyPlayer( dpid );
#ifdef __THAILAND__
			g_PlayerMng.Leave( idPlayer );
#endif	// __THAILAND__
			WriteError( "PACKETTYPE_JOIN//0//%d", idPlayer );
		}
#endif	// __BUGFIX_CACHE_0125
	}
#ifdef __BUGFIX_CACHE_0125
	else
	{
		WriteError( "PACKETTYPE_JOIN//1" );
		DestroyPlayer( dpid );
	}
#endif	// __BUGFIX_CACHE_0125
}

void CDPCacheSrvr::OnRemoveConnection( DPID dpidUser )
{
    CMclAutoLock lock(g_PlayerMng.m_AddRemoveLock);
    CPlayer* player=g_PlayerMng.GetPlayer(dpidUser);
    if(!player)return;
    const WorldAttachmentV1::Identity identity={player->m_dwAuthKey,
        player->m_commandSession,player->m_worldAttachment};
    if(player->m_pClient && WorldAttachmentV1::Valid(identity))
    {
        BEFORESENDSOLE(ar,PACKETTYPE_LEAVE,dpidUser);
        ar << player->m_dwAuthKey << player->m_commandSession << player->m_worldAttachment;
        SEND(ar,player->m_pClient,DPID_SERVERPLAYER);
    }
    g_PlayerMng.RemovePlayer(dpidUser);
}

#ifdef __J0723
void CDPCacheSrvr::OnGetClock( CAr & ar, DPID dpid, LPBYTE, u_long )
{
	CPlayer* pPlayer;
	CMclAutoLock	Lock( g_PlayerMng.m_AddRemoveLock );
	pPlayer	= g_PlayerMng.GetPlayer( dpid );
	
	BYTE fsETbaseOfClient;
//	time_t tClient;
	DWORD tClient;
	ar >> fsETbaseOfClient >> tClient;

	if( pPlayer ) {
		if( fsETbaseOfClient ) {
			pPlayer->m_speedHackChecker.sETbaseOfClient( tClient );
		}
		else {
			if( TRUE == pPlayer->m_speedHackChecker.CheckClock( tClient, this, dpid ) )
			{
				pPlayer->m_speedHackChecker.Kill();
				CTime time	= CTime::GetCurrentTime();
				CString strTime	= time.Format( "%Y/%m/%d %H:%M:%S" );
				FILEOUT( "error.log", "%s - %d", (LPCTSTR)strTime, pPlayer->m_idPlayer );
			}
		}
	}
}
#endif	// __J0723

#ifdef __KEEP_ALIVE1116
void CDPCacheSrvr::OnKeepAlive( CAr & ar, DPID dpid, LPBYTE, u_long )
{
	CMclAutoLock	Lock( g_PlayerMng.m_AddRemoveLock );
	CPlayer* pPlayer	= g_PlayerMng.GetPlayer( dpid );
	if( pPlayer )
		pPlayer->m_bValid	= TRUE;
}
#endif	// __KEEP_ALIVE1116

CDPCacheSrvr	g_DPCacheSrvr;