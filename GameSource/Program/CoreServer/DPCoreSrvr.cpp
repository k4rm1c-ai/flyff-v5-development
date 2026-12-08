#include "stdafx.h"
#include "dpcachesrvr.h"
#include "dpdatabaseclient.h"
#include "dpcoresrvr.h"
#include "msghdr.h"
#include "player.h"
#include "mytrace.h"
#include "misc.h"
#include "definetext.h"
#include "../WorldServer/RequestValidation.h"

extern	CPlayerMng	g_PlayerMng;
extern	CDPCacheSrvr	g_DPCacheSrvr;
extern	CDPDatabaseClient	g_dpDatabaseClient;
extern	CMyTrace	g_MyTrace;
#include "party.h"
#include "PartyScrollPortV1.h"
extern	CPartyMng	g_PartyMng;
#ifdef __NEWGUILD
#include "guild.h"
extern	CGuildMng	g_GuildMng;
#ifdef __GUILDWAR
#include "guildwar.h"
extern	CGuildWarMng	g_GuildWarMng;
#endif	// __GUILDWAR
#endif	// __NEWGUILD

#ifdef __NPP_050308 
#include "WantedList.h"
#endif	// __NPP_050308 

#include "Environment.h"
extern	CEnvironment	g_Environment;

CDPCoreSrvr		g_dpCoreSrvr;

#define VERIFYBUFFERSIZE( uRecvd, uBufSize )	\
		if( uRecvd >= ( uBufSize ) )	{	WriteLog( "%s, %d", __FILE__, __LINE__ );	return;		}

		
CDPCoreSrvr::CDPCoreSrvr()
{
	BEGIN_MSG;
	ON_MSG( PACKETTYPE_MYREG, &CDPCoreSrvr::OnAddConnection )
	ON_MSG( PACKETTYPE_RECHARGE_IDSTACK, &CDPCoreSrvr::OnRecharge )
	ON_MSG( PACKETTYPE_ADD_OPERATORID, &CDPCoreSrvr::OnAddOperatorID )

	ON_MSG( PACKETTYPE_WHISPER, &CDPCoreSrvr::OnWhisper );
	ON_MSG( PACKETTYPE_MESSENGER_TYPING, &CDPCoreSrvr::OnMessengerTyping );
	ON_MSG( PACKETTYPE_SAY, &CDPCoreSrvr::OnSay );
	ON_MSG( PACKETTYPE_MODIFYMODE, &CDPCoreSrvr::OnModifyMode );
	ON_MSG( PACKETTYPE_SHOUT, &CDPCoreSrvr::OnShout );
	ON_MSG( PACKETTYPE_GMSAY, &CDPCoreSrvr::OnGMSay );
	ON_MSG( PACKETTYPE_PLAYMUSIC, &CDPCoreSrvr::OnPlayMusic );
	ON_MSG( PACKETTYPE_PLAYSOUND, &CDPCoreSrvr::OnPlaySound );
	ON_MSG( PACKETTYPE_SUMMONPLAYER, &CDPCoreSrvr::OnSummonPlayer );
    ON_MSG(PACKETTYPE_GM_BATCH_SUMMON, &CDPCoreSrvr::OnBatchSummon);
    ON_MSG(PACKETTYPE_GM_REMOVE_BUFF, &CDPCoreSrvr::OnGMRemoveBuff);
	ON_MSG( PACKETTYPE_TELEPORTPLAYER, &CDPCoreSrvr::OnTeleportPlayer );
    ON_MSG(PACKETTYPE_TELEPORT_RESPONSE, &CDPCoreSrvr::OnTeleportResponse);
    ON_MSG(PACKETTYPE_GM_COMMAND_RESULT, &CDPCoreSrvr::OnGMCommandResult);
	ON_MSG( PACKETTYPE_KILLPLAYER, &CDPCoreSrvr::OnKillPlayer );
	ON_MSG( PACKETTYPE_GETPLAYERADDR, &CDPCoreSrvr::OnGetPlayerAddr );
	ON_MSG( PACKETTYPE_GETPLAYERCOUNT, &CDPCoreSrvr::OnGetPlayerCount );
	ON_MSG( PACKETTYPE_GETCOREPLAYER, &CDPCoreSrvr::OnGetCorePlayer );
	ON_MSG( PACKETTYPE_SYSTEM, &CDPCoreSrvr::OnSystem );
	ON_MSG( PACKETTYPE_ADDPARTYEXP, &CDPCoreSrvr::OnAddPartyExp );
	ON_MSG( PACKETTYPE_REMOVEPARTYPOINT, &CDPCoreSrvr::OnRemovePartyPoint );

	ON_MSG( PACKETTYPE_ADDPARTYMEMBERSKILL, &CDPCoreSrvr::OnAddPartyMemberSkill );
	ON_MSG( PACKETTYPE_MEMBERLEVEL, &CDPCoreSrvr::OnMemberLevel );
	ON_MSG( PACKETTYPE_MEMBERJOB, &CDPCoreSrvr::OnMemberJob );
	ON_MSG( PACKETTYPE_CHANGEJOB, &CDPCoreSrvr::OnFriendChangeJob );
	ON_MSG( PACKETTYPE_WEATHER_OVERRIDE_V1, &CDPCoreSrvr::OnWeatherOverrideV1 );
	ON_MSG( PACKETTYPE_FALLSNOW, &CDPCoreSrvr::OnFallSnow );
	ON_MSG( PACKETTYPE_FALLRAIN, &CDPCoreSrvr::OnFallRain );
	ON_MSG( PACKETTYPE_STOPSNOW, &CDPCoreSrvr::OnStopSnow );
	ON_MSG( PACKETTYPE_STOPRAIN, &CDPCoreSrvr::OnStopRain );
	ON_MSG( PACKETTYPE_PARTYCHAT, &CDPCoreSrvr::OnPartyChat );
	ON_MSG( PACKETTYPE_PARTYSKILLUSE, &CDPCoreSrvr::OnPartySkillUse );
	ON_MSG( PACKETTYPE_PARTYLEVEL, &CDPCoreSrvr::OnPartyLevel );

#ifdef __S1012_SHOPCOST
	ON_MSG( PACKETTYPE_GAMERATE, &CDPCoreSrvr::OnGameRate );
	ON_MSG( PACKETTYPE_SETMONSTERRESPAWN, &CDPCoreSrvr::OnSetMonsterRespawn );
#endif // __S1012_SHOPCOST
	ON_MSG( PACKETTYPE_SETITEMEVENT, &CDPCoreSrvr::OnSetItemEvent );

#ifdef __NEWGUILD
	ON_MSG( PACKETTYPE_CREATE_GUILD, &CDPCoreSrvr::OnCreateGuild );
	ON_MSG( PACKETTYPE_GUILD_CHAT, &CDPCoreSrvr::OnGuildChat );
	ON_MSG( PACKETTYPE_GUILD_MSG_CONTROL, &CDPCoreSrvr::OnGuildMsgControl );
#endif	// __NEWGUILD

#ifdef __J0103
	ON_MSG( PACKETTYPE_SCRIPT_TRANS_PXP, &CDPCoreSrvr::OnScriptTransPxp );
	ON_MSG( PACKETTYPE_SCRIPT_TRANS_PENYA, &CDPCoreSrvr::OnScriptTransPenya );
#endif	// __J0103
	ON_MSG( PACKETTYPE_ADDFRIENDNAMEREQEST, &CDPCoreSrvr::OnAddFriendNameReqest );
	ON_MSG( PACKETTYPE_MESSENGER_PRESENCE, &CDPCoreSrvr::OnMessengerPresence );
	ON_MSG( PACKETTYPE_BLOCK, &CDPCoreSrvr::OnBlock );

#ifdef __S0420
	ON_MSG( PACKETTYPE_RENEWEVNET, &CDPCoreSrvr::OnReNewEvent );
#endif // __S0420

#ifdef __NEWGUILD
	ON_MSG( PACKETTYPE_WC_GUILDLOGO, &CDPCoreSrvr::OnGuildLogo );				// 로고 변경 
	ON_MSG( PACKETTYPE_WC_GUILDCONTRIBUTION, &CDPCoreSrvr::OnGuildContribution );	// 공헌도 
	ON_MSG( PACKETTYPE_WC_GUILDNOTICE, &CDPCoreSrvr::OnGuildNotice );			// 공지사항  
	ON_MSG( PACKETTYPE_GUILD_DB_REALPENYA, &CDPCoreSrvr::OnGuildRealPenya );	// 월급을 주었다는것을 코어와 유저에게 알려줌
	ON_MSG( PACKETTYPE_CHANGEGUILDJOBLEVEL, &CDPCoreSrvr::OnChangeGuildJobLevel ); // 길드원이 레벨이나 직업이 바뀌었음
#ifdef __GUILDWAR
	ON_MSG( PACKETTYPE_WAR_DEAD, &CDPCoreSrvr::OnWarDead );
	ON_MSG( PACKETTYPE_WAR_MASTER_ABSENT, &CDPCoreSrvr::OnWarMasterAbsent );
	ON_MSG( PACKETTYPE_WAR_TIMEOUT, &CDPCoreSrvr::OnWarTimeout );
#endif	// __GUILDWAR
#endif	// __NEWGUILD

#ifdef __INSTANCE_DUNGEON
	ON_MSG( PACKETTYPE_RUNEQ, &CDPCoreSrvr::OnRuneq );
#endif	// __INSTANCE_DUNGEON

#ifdef __NPP_050308
	ON_MSG( PACKETTYPE_WC_WANTED_GOLD, &CDPCoreSrvr::OnWCWantedGold );
	ON_MSG( PACKETTYPE_WC_WANTED_REWARD, &CDPCoreSrvr::OnWCWantedReward );
	ON_MSG( PACKETTYPE_SETPARTYDUEL, &CDPCoreSrvr::OnSetPartyDuel );
#endif	// __NPP_050308

#ifdef __J0524
	ON_MSG( PACKETTYPE_QUERYSETGUILDNAME, &CDPCoreSrvr::OnQuerySetGuildName );
#endif	// __J0524

#ifdef __J0601
	ON_MSG( PACKETTYPE_SETSNOOP, &CDPCoreSrvr::OnSetSnoop );
	ON_MSG( PACKETTYPE_SETSNOOPGUILD, &CDPCoreSrvr::OnSetSnoopGuild );
	ON_MSG( PACKETTYPE_CHAT, &CDPCoreSrvr::OnChat );
#endif	// __J0601

#ifdef __INSTANCE_DUNGEON
	m_ideq	= 0;
#endif	// __INSTANCE_DUNGEON

	m_toHandle.SetSize( 16, 16, 8 );
}

CDPCoreSrvr::~CDPCoreSrvr()
{

}

void CDPCoreSrvr::SysMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID idFrom )
{
	switch( lpMsg->dwType )
	{
		case DPSYS_CREATEPLAYERORGROUP:
			{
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

void CDPCoreSrvr::UserMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID idFrom )
{
static	\
DPID	dpid;
static	\
DWORD	dwWorldID;
static	\
D3DXVECTOR3		vPos;
static	\
BYTE	lptmp[8];
static	\
size_t	nSize	= sizeof(DPID);
	
	CAr ar( (LPBYTE)lpMsg + nSize + nSize, dwMsgSize - ( nSize + nSize ) );
	GETTYPE( ar );	// dw
	void ( theClass::*pfn )( theParameters )	=	GetHandler( dw );
	
	if( pfn ) {
		( this->*( pfn ) )( ar, idFrom, *(UNALIGNED LPDPID)lpMsg, *(UNALIGNED LPDPID)( (LPBYTE)lpMsg + nSize ), ( dwMsgSize - nSize - nSize ) );
	}
	else {
		switch( dw )
		{
			case PACKETTYPE_PASSAGE:
				{
					WORD wWorldSrvr		= LOWORD( *(UNALIGNED DWORD*)lpMsg );
//					ASSERT( wWorldSrvr >= 0 );

					if( wWorldSrvr > 0 ) {	// explicit
						dpid	= GetWorldSrvrDPID( (u_long)wWorldSrvr );
					}
					else if( wWorldSrvr == 0 ) {
						ar.Read( lptmp, 8 );	// skip
						ar >> dwWorldID;
						ar >> vPos;
#ifdef __MSVR
						u_long uIdofMulti	= GetIdofMulti( idFrom );
						if( uIdofMulti == NULL_ID )		break;
						dpid	= GetWorldSrvrDPID( uIdofMulti, dwWorldID, vPos );
#else	// __MSVR
						dpid	= GetWorldSrvrDPID( dwWorldID, vPos );
#endif	// __MSVR
					}
					else {
						dpid	= DPID_UNKNOWN;
						ASSERT( 0 );
					}

					if( DPID_UNKNOWN != dpid )
						Send( lpMsg, dwMsgSize, dpid );
					break;
				}
			case PACKETTYPE_BROADCAST:
				{
					Send( lpMsg, dwMsgSize, DPID_ALLPLAYERS );
					break;
				}
			default:
				TRACE( "Handler not found(%08x)\n", dw );
				break;
		}
	}
}

void CDPCoreSrvr::OnAddConnection( CAr & ar, DPID dpid, DPID, DPID, u_long )
{
	CServerDesc* pServerDesc;

	ULONG uWorldSrvr;
	ar >> uWorldSrvr;

#ifdef __J1121
	DWORD dwTime;
	ar >> dwTime;
	SendQueryTickCount( dwTime, dpid, g_GameTimer.GetCurrentTime() );
#endif	// __J1121

#ifdef __INSTANCE_DUNGEON
	CMclAutoLock Lock( m_apServer.m_AddRemoveLock );
#else	// __INSTANCE_DUNGEON
	CMclAutoLock Lock( m_AccessLock );
#endif	// __INSTANCE_DUNGEON

	if( m_apSleepServer.Lookup( uWorldSrvr, pServerDesc ) )
	{
		/* */
		m_apSleepServer.RemoveKey( uWorldSrvr );
#ifdef __MSVR
		pServerDesc->SetKey( uWorldSrvr );
#else	// __MSVR
		pServerDesc->m_uKey		= uWorldSrvr;
#endif	// __MSVR
		GetPlayerAddr( dpid, pServerDesc->m_szAddr );
		m_apServer.SetAt( dpid, pServerDesc );
		m_toHandle.SetAt( uWorldSrvr, dpid );
		WriteLog("CHANNEL_REGISTER_V1 key=%lu",(unsigned long)uWorldSrvr);
		/* objid */
		SendRecharge( (u_long)10240, dpid );
		/* */
		BEFORESENDDUAL( ar, PACKETTYPE_LOAD_WORLD, DPID_UNKNOWN, DPID_UNKNOWN );
		pServerDesc->Serialize( ar );
		g_PartyMng.Serialize( ar );
#ifdef __NEWGUILD
		g_GuildMng.m_AddRemoveLock.Enter( theLineFile );
		g_GuildMng.Serialize( ar, FALSE );
#ifdef __GUILDWAR
		g_GuildWarMng.Serialize( ar );
#endif	// __GUILDWAR
		g_GuildMng.m_AddRemoveLock.Leave( theLineFile );
#endif	// __NEWGUILD
		g_Environment.Serialize( ar );

#ifdef __S0420
//		ar.Write( m_aReNewEventTime, sizeof( m_aReNewEventTime ) );
#endif // __S0420

		SEND( ar, this, dpid );
		g_DPCacheSrvr.Send( lpBuf + sizeof(DPID), nBufSize - sizeof(DPID), DPID_ALLPLAYERS );
		/* */
//		SendDuplicate( uWorldSrvr );
#ifdef __MSVR
		g_MyTrace.Add( uWorldSrvr, FALSE, "%04d", uWorldSrvr );
#else	// __MSVR
		g_MyTrace.Add( uWorldSrvr, FALSE, "%02d", uWorldSrvr );
#endif	// __MSVR

	#ifdef __NPP_050308
		SendCWWantedList( dpid );
	#endif
	}
	else
	{
//		ASSERT( 0 );
	}
	
	CHAR lpAddr[16];
	GetPlayerAddr( dpid, lpAddr );
}

void CDPCoreSrvr::OnRemoveConnection( DPID dpid )
{
    CMclAutoLock players(g_PlayerMng.m_AddRemoveLock);
    for (ULONG2PTR::iterator it=g_PlayerMng.m_ulong2.begin();it!=g_PlayerMng.m_ulong2.end();++it)
    {
        CPlayerCommandRoute& route=it->second->m_commandRoute;
        if (route.owner==dpid) route.BeginSession(0,0);
        else if (route.pendingOwner==dpid) route.CancelTeleport();
    }
	CServerDesc* pServerDesc;

#ifdef __INSTANCE_DUNGEON
	CMclAutoLock Lock( m_apServer.m_AddRemoveLock );
#else	// __INSTANCE_DUNGEON
	CMclAutoLock Lock( m_AccessLock );
#endif	// __INSTANCE_DUNGEON
	
	if( m_apServer.Lookup( dpid, pServerDesc ) )
	{
#ifdef __INSTANCE_DUNGEON
		pServerDesc->Cleareq();
#endif	// __INSTANCE_DUNGEON

#ifdef __MSVR
		ULONG uWorldSrvr	= pServerDesc->GetKey();
#else	// __MSVR
		ULONG uWorldSrvr	= pServerDesc->m_uKey;
#endif	// __MSVR
		m_apServer.RemoveKey( dpid );
		m_apSleepServer.SetAt( uWorldSrvr, pServerDesc );
		m_toHandle.RemoveKey( uWorldSrvr );
//		SendUnify( (u_short)uWorldSrvr );
#ifdef __MSVR
		g_MyTrace.Add( uWorldSrvr, TRUE, "%04d", uWorldSrvr );
#else	// __MSVR
		g_MyTrace.Add( uWorldSrvr, TRUE, "%02d", uWorldSrvr );
#endif	// __MSVR
	}
	else
	{
//		ASSERT( 0 );
	}
    OnGMWorldUnavailable(dpid);
}

#ifdef __J1121
void CDPCoreSrvr::SendQueryTickCount( DWORD dwTime, DPID dpid, double dCurrentTime )
{
	BEFORESENDDUAL( ar, PACKETTYPE_QUERYTICKCOUNT, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << dwTime << g_TickCount.GetTickCount() << dCurrentTime;
	SEND( ar, this, dpid );
}
#endif	// __J1121

void CDPCoreSrvr::SendRecharge( u_long uBlockSize, DPID dpid )
{
	BEFORESENDDUAL( ar, PACKETTYPE_RECHARGE_IDSTACK, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << m_objmap.m_idStack.GetIdBlock( uBlockSize );	// idBase
	ar << uBlockSize;
	SEND( ar, this, dpid );
}

void CDPCoreSrvr::OnRecharge( CAr & ar, DPID dpid, DPID, DPID, u_long )
{
	u_long uBlockSize;
	ar >> uBlockSize;
	SendRecharge( uBlockSize, dpid );
}

void CDPCoreSrvr::OnAddOperatorID( CAr & ar, DPID dpid, DPID, DPID, u_long )
{
	u_long uPlayerId;
	ar >> uPlayerId;
	g_PlayerMng.AddItToSetofOperator( uPlayerId );
}

void CDPCoreSrvr::SendDuplicate( u_long uWorldSrvr )
{
	BEFORESENDDUAL( ar, PACKETTYPE_DUPLICATE, DPID_UNKNOWN, (DPID)uWorldSrvr );
	SEND( ar, this, DPID_ALLPLAYERS );
}

void CDPCoreSrvr::SendUnify( u_long uWorldSrvr )
{
	BEFORESENDDUAL( ar, PACKETTYPE_UNIFY, DPID_UNKNOWN, (DPID)uWorldSrvr );
	SEND( ar, this, DPID_ALLPLAYERS );
}

// Character IDs cross World/Core connections; Cache DPIDs do not. Bind every
// Messenger event to the Core-issued session and current World handoff.
static CPlayer* MessengerActor(u_long id,DWORD auth,__int64 session,DWORD handoff,DPID source)
{
    CPlayer* actor=g_PlayerMng.GetPlayer(id);
    if (!actor || actor->dpidCache==DPID_UNKNOWN || actor->dpidUser==DPID_UNKNOWN ||
        g_PlayerMng.GetPlayer(actor->dpidCache,actor->dpidUser)!=actor ||
        actor->m_commandRoute.owner!=source || actor->m_commandRoute.authKey!=auth ||
        actor->m_commandRoute.session!=session || !handoff ||
        actor->m_commandRoute.revision!=handoff+1) {
        static LONG rejected=0;
        if (InterlockedIncrement(&rejected)<=8) WriteLog("Messenger session rejected");
        return NULL;
    }
    return actor;
}

void CDPCoreSrvr::OnMessengerTyping( CAr & ar, DPID source, DPID, DPID, u_long size )
{
    if( !m_apServer.GetAt(source) || size > 36 ) return;
    u_long idFrom = 0, idTo = 0; BYTE active = 0;
    DWORD auth = 0, handoff = 0; __int64 session = 0;
    ar >> idFrom >> idTo >> active >> auth >> session >> handoff;
    if( ar.IsOverrun() || ar.GetRemaining() != 0 || active > 1 || idFrom == idTo ) return;
    CMclAutoLock lock( g_PlayerMng.m_AddRemoveLock );
    CPlayer* sender = MessengerActor(idFrom,auth,session,handoff,source);
    if (!sender) return;
    CPlayer* target = g_PlayerMng.GetPlayer( idTo );
    if( target && target->dpidCache != DPID_UNKNOWN && target->dpidUser != DPID_UNKNOWN )
        g_DPCacheSrvr.SendMessengerTyping( sender->lpszPlayer, idFrom, active, target );
}

void CDPCoreSrvr::OnWhisper( CAr & ar, DPID dpidFrom, DPID, DPID, u_long uBufSize )
{
    if( !m_apServer.GetAt( dpidFrom ) ) return;
static	\
CHAR	lpString[260], lpSnoopString[512];
	u_long idFrom, idTo;
    DWORD auth = 0, handoff = 0; __int64 session = 0;

	VERIFYBUFFERSIZE( uBufSize, 288 );

	ar >> idFrom >> idTo >> auth >> session >> handoff;
	ar.ReadString( lpString );
    if( ar.IsOverrun() || ar.GetRemaining()!=0 ) return;

	CPlayer* pFrom, *pTo;
	CMclAutoLock	Lock( g_PlayerMng.m_AddRemoveLock );
    pFrom = MessengerActor(idFrom,auth,session,handoff,dpidFrom);
    if( !pFrom ) return;
    pTo = g_PlayerMng.GetPlayer( idTo );

    if( pFrom && pTo )
	{
        if( pTo->dpidCache != DPID_UNKNOWN && pTo->dpidUser != DPID_UNKNOWN && *lpString )
        {
            pFrom->AnswerMessengerMessage( idTo );
            pTo->TrackMessengerMessage( idFrom, GetTickCount() );
        }
		g_DPCacheSrvr.SendWhisper( pFrom->lpszPlayer, pTo->lpszPlayer, idFrom, idTo, lpString, pTo );		// 상대방에게 귓말 보내기
		g_DPCacheSrvr.SendWhisper( pFrom->lpszPlayer, pTo->lpszPlayer, idFrom, idTo, lpString, pFrom );	// 나에게 보냄
#ifdef __J0601
		CPlayer* pSnoop;
		if( pFrom->m_idSnoop > 0 )
		{
			pSnoop	= g_PlayerMng.GetPlayer( pFrom->m_idSnoop );
			if( pSnoop )
			{
				sprintf( lpSnoopString, "[w][%s->%s] %s", pFrom->lpszPlayer, pTo->lpszPlayer, lpString );
				g_DPCacheSrvr.SendSnoop( lpSnoopString, pSnoop );
			}
		}
		if( pTo->m_idSnoop > 0 )
		{
			pSnoop	= g_PlayerMng.GetPlayer( pTo->m_idSnoop );
			if( pSnoop )
			{
				sprintf( lpSnoopString, "[w][%s->%s] %s", pFrom->lpszPlayer, pTo->lpszPlayer, lpString );
				g_DPCacheSrvr.SendSnoop( lpSnoopString, pSnoop );
			}
		}
#endif	// __J0601
	}
	else
	{
		g_DPCacheSrvr.SendSay( "", "", idFrom, idTo, "", pFrom, 1 ); // 플레이어가 접속중이지 않습니다. 
		// player not found
	}
}

// Operator commands
void CDPCoreSrvr::OnSay( CAr & ar, DPID dpidFrom, DPID, DPID, u_long uBufSize )
{
    if( !m_apServer.GetAt( dpidFrom ) ) return;
static	\
CHAR	lpString[260];
	u_long idFrom, idTo;
    DWORD auth = 0, handoff = 0; __int64 session = 0;

	VERIFYBUFFERSIZE( uBufSize, 288 );

	ar >> idFrom >> idTo >> auth >> session >> handoff;
	ar.ReadString( lpString );
    if( ar.IsOverrun() || ar.GetRemaining()!=0 ) return;

	CPlayer* pFrom, *pTo;
	CMclAutoLock	Lock( g_PlayerMng.m_AddRemoveLock );
    pFrom = MessengerActor(idFrom,auth,session,handoff,dpidFrom);
    if( !pFrom ) return;
    pTo = g_PlayerMng.GetPlayer( idTo );

    if( pFrom && pTo )
	{
        if( pTo->dpidCache != DPID_UNKNOWN && pTo->dpidUser != DPID_UNKNOWN && *lpString )
        {
            pFrom->AnswerMessengerMessage( idTo );
            pTo->TrackMessengerMessage( idFrom, GetTickCount() );
        }
		g_DPCacheSrvr.SendSay( pFrom->lpszPlayer, pTo->lpszPlayer, idFrom, idTo, lpString, pTo );		// 상대방에게 귓말 보내기
		g_DPCacheSrvr.SendSay( pFrom->lpszPlayer, pTo->lpszPlayer, idFrom, idTo, lpString, pFrom );	// 나에게 보냄
	}
	else
	{
		g_DPCacheSrvr.SendSay( "", "", idFrom, idTo, "", pFrom, 1 ); // 플레이어가 접속중이지 않습니다. 
		// player not found
	}
}


// All helpers below require player then World-map locks, in that order.
static BOOL HasCommandSession(CPlayer* player)
{
    return player && player->dpidCache!=DPID_UNKNOWN &&
        player->dpidUser!=DPID_UNKNOWN && player->m_commandRoute.session>0 &&
        player->m_commandRoute.owner!=DPID_UNKNOWN && player->m_commandRoute.revision>1 &&
        g_PlayerMng.GetPlayer(player->dpidCache,player->dpidUser)==player;
}
static CPlayer* GMActor(CDPCoreSrvr* core,u_long id,DWORD auth,__int64 session,
                        DWORD handoff,DPID source)
{
    CPlayer* actor=g_PlayerMng.GetPlayer(id);
    if (!HasCommandSession(actor) || !handoff || !core->m_apServer.GetAt(source) ||
        actor->m_commandRoute.owner!=source || actor->m_commandRoute.authKey!=auth ||
        actor->m_commandRoute.session!=session || actor->m_commandRoute.revision-1!=handoff) return NULL;
    return actor;
}
static void GMFeedback(CDPCoreSrvr* core,CPlayer* actor,const GMCommand::Context& context,BYTE status)
{
    GMCommand::Context c=context;
    if (actor && actor->m_batchSummonActive && c.kind==GMCommand::SUMMON &&
        c.subjectId==actor->m_batchSummonCurrent) {
        if (status==GMCommand::RESULT_SUCCESS) ++actor->m_batchSummonSucceeded;
        actor->m_batchSummonCurrent=0;
    }
    if (actor && c.request<=0) c.request=actor->m_commandRoute.NextGMRequest();
    if (c.request<=0) return;
    if (!HasCommandSession(actor) || actor->uKey!=c.operatorId ||
        actor->m_commandRoute.authKey!=c.operatorAuth || actor->m_commandRoute.session!=c.operatorSession ||
        !core->m_apServer.GetAt(actor->m_commandRoute.owner)) return;
    BEFORESENDDUAL(out,PACKETTYPE_GM_COMMAND_FEEDBACK,DPID_UNKNOWN,actor->dpidUser);
    out << c.kind << status << c.request << c.operatorId << c.operatorAuth
        << c.operatorSession << (actor->m_commandRoute.revision-1) << c.subjectId;
    SEND(out,core,actor->m_commandRoute.owner);
}
static GMCommand::Context GMContext(CPlayer* actor,CPlayer* subject,BYTE kind)
{
    GMCommand::Context c; c.kind=kind; c.operatorId=actor->uKey;
    c.operatorAuth=actor->m_commandRoute.authKey; c.operatorSession=actor->m_commandRoute.session;
    c.operatorHandoff=actor->m_commandRoute.revision-1;
    if (subject) { c.subjectId=subject->uKey; c.subjectAuth=subject->m_commandRoute.authKey;
        c.subjectSession=subject->m_commandRoute.session; c.subjectHandoff=subject->m_commandRoute.revision-1; }
    return c;
}
static BOOL GMBegin(CDPCoreSrvr* core,CPlayer* actor,GMCommand::Context& c,
                    BYTE stage,DPID expected,DPID recipient,DPID cache)
{
    if (actor->m_batchSummonActive && !actor->m_batchSummonDispatching) {
        actor->m_batchSummonActive=FALSE;
        actor->m_batchSummonTargets.clear();
        actor->m_batchSummonCurrent=0;
    }
    if (actor->m_commandRoute.gmStage)
        GMFeedback(core,actor,actor->m_commandRoute.gmPending,GMCommand::SUPERSEDED);
    c.request=actor->m_commandRoute.NextGMRequest();
    if (!c.request) { GMFeedback(core,actor,c,GMCommand::UNAVAILABLE); return FALSE; }
    actor->m_commandRoute.BeginGM(c,stage,expected,recipient,cache); return TRUE;
}
static BOOL GMSubject(CDPCoreSrvr* core,CPlayer* actor,CPlayer* target,u_long targetId,BYTE kind)
{
    if (HasCommandSession(target) && core->m_apServer.GetAt(target->m_commandRoute.owner)) return TRUE;
    GMCommand::Context c=GMContext(actor,target,kind); c.subjectId=targetId;
    GMFeedback(core,actor,c,target?GMCommand::OFFLINE:GMCommand::NOT_FOUND); return FALSE;
}
static BOOL GMExactSession(CPlayer* player,DWORD auth,__int64 session)
{
    return player && player->m_commandRoute.session==session &&
        player->m_commandRoute.authKey==auth && player->dpidCache!=DPID_UNKNOWN &&
        player->dpidUser!=DPID_UNKNOWN && g_PlayerMng.GetPlayer(player->dpidCache,player->dpidUser)==player;
}

static void GMInfoText(CPlayer* actor,const char* text)
{
    CAr payload; payload.WriteString("GM"); payload.WriteString(actor->lpszPlayer); payload.WriteString(text);
    g_DPCacheSrvr.SendGMInfoResult(actor,PACKETTYPE_GMSAY,payload);
}

void CDPCoreSrvr::OnModifyMode(CAr& ar,DPID source,DPID,DPID,u_long)
{
    DWORD mode,auth,handoff; BYTE add; u_long actorId,targetId; __int64 session;
    ar >> mode >> add >> actorId >> targetId >> auth >> session >> handoff;
    if (ar.IsOverrun() || ar.GetRemaining()!=0 || add>1 ||
        (mode!=DONMOVE_MODE && mode!=DONTALK_MODE)) return;

    CMclAutoLock players(g_PlayerMng.m_AddRemoveLock);
#ifdef __INSTANCE_DUNGEON
    CMclAutoLock worlds(m_apServer.m_AddRemoveLock);
#else
    CMclAutoLock worlds(m_AccessLock);
#endif

    CPlayer* actor=GMActor(this,actorId,auth,session,handoff,source);
    if (!actor) return;
    CPlayer* target=g_PlayerMng.GetPlayer(targetId);
    if (!GMSubject(this,actor,target,targetId,GMCommand::MODE)) return;
    GMCommand::Context c=GMContext(actor,target,GMCommand::MODE);
    if (!GMBegin(this,actor,c,2,target->m_commandRoute.owner,target->m_commandRoute.owner,target->dpidCache)) return;
    BEFORESENDDUAL(out,PACKETTYPE_MODIFYMODE,DPID_UNKNOWN,target->dpidUser);
    GMCommand::Write(out,c); out << mode << add;
    SEND(out,this,target->m_commandRoute.owner);
}


void CDPCoreSrvr::OnShout( CAr & ar, DPID, DPID, DPID, u_long uBufSize )
{
static	\
CHAR	lpString[260];

#ifdef __MSVR
	VERIFYBUFFERSIZE( uBufSize, 288 );
#else	// __MSVR
	VERIFYBUFFERSIZE( uBufSize, 284 );
#endif	// __MSVR

	DWORD	dwWorldID;
	u_long idPlayer;

#ifdef __YDIALOGBOX_COLOR0309
	OBJID objid;
	ar >> objid;
#endif // __YDIALOGBOX_COLOR0309
	ar >> idPlayer;
#ifdef __MSVR
	u_long uIdofMulti;
	ar >> uIdofMulti;
#endif	// __MSVR
	ar >> dwWorldID;
	D3DXVECTOR3 vPos;
	ar >> vPos;
	ar.ReadString( lpString );

	CServerDesc* pServer;
	
	CMyBucket<CServerDesc*>* pBucket;
#ifdef __INSTANCE_DUNGEON
	CMclAutoLock	Lock( m_apServer.m_AddRemoveLock );
#else	// __INSTANCE_DUNGEON
	CMclAutoLock	Lock( m_AccessLock );
#endif	// __INSTANCE_DUNGEON
	pBucket		= m_apServer.GetFirstActive();
	while( pBucket )
	{
		pServer		= pBucket->m_value;
		ASSERT( pServer );
#ifdef __MSVR
		if( pServer->GetIdofMulti() == uIdofMulti && pServer->IsIntersected( dwWorldID ) )
#else	// __MSVR
		if( pServer->IsIntersected( dwWorldID ) )
#endif	// __MSVR
		{
#ifdef __MSVR
			SendShout( idPlayer, dwWorldID, vPos, lpString, GetWorldSrvrDPID( pServer->GetKey() ) );
#else	// __MSVR
			SendShout( idPlayer, dwWorldID, vPos, lpString, GetWorldSrvrDPID( pServer->m_uKey ) );
#endif	// __MSVR
		}
		pBucket		= pBucket->pNext;
	}
}

void CDPCoreSrvr::OnGMSay( CAr& ar, DPID, DPID, DPID, u_long uBufSize )
{
static	\
CHAR	lpString[260];

	VERIFYBUFFERSIZE( uBufSize, 272 );
	
	DWORD	dwWorldID;
	u_long idPlayer;
	
	ar >> idPlayer;
	ar >> dwWorldID;
	ar.ReadString( lpString );

	CPlayer* pFrom, *pTo	= NULL;
	CMclAutoLock Lock( g_PlayerMng.m_AddRemoveLock );
	pFrom	= g_PlayerMng.GetPlayer( idPlayer );

	for( set<u_long>::iterator i = g_PlayerMng.m_set.begin(); i != g_PlayerMng.m_set.end(); ++i )
	{
		pTo	= g_PlayerMng.GetPlayer( u_long(*i) );
		
		if( pFrom && pTo )
		{
			g_DPCacheSrvr.SendGMSay( pFrom->lpszPlayer, pTo->lpszPlayer, lpString, pTo );
		}
	}
	if( pFrom && pTo )
		g_DPCacheSrvr.SendGMSay( "건의", pTo->lpszPlayer, lpString, pFrom );	// 나에게 보냄
}

void CDPCoreSrvr::OnPlayMusic( CAr & ar, DPID, DPID, DPID, u_long )
{
	DWORD dwWorldID;
	u_long idmusic;
#ifdef __MSVR
	u_long uIdofMulti;
	ar >> uIdofMulti;
#endif	// __MSVR
	ar >> dwWorldID;
	ar >> idmusic;

	CServerDesc* pServer;
	CMyBucket<CServerDesc*>* pBucket;
#ifdef __INSTANCE_DUNGEON
	CMclAutoLock	Lock( m_apServer.m_AddRemoveLock );
#else	// __INSTANCE_DUNGEON
	CMclAutoLock	Lock( m_AccessLock );
#endif	// __INSTANCE_DUNGEON
	pBucket		= m_apServer.GetFirstActive();
	while( pBucket )
	{
		pServer		= pBucket->m_value;
		ASSERT( pServer );
		if( pServer->GetIdofMulti() == uIdofMulti && pServer->IsIntersected( dwWorldID ) )
		{
#ifdef __MSVR
			SendPlayMusic( idmusic, dwWorldID, GetWorldSrvrDPID( pServer->GetKey() ) );
#else	// __MSVR
			SendPlayMusic( idmusic, dwWorldID, GetWorldSrvrDPID( pServer->m_uKey ) );
#endif	// __MSVR
		}
		pBucket		= pBucket->pNext;
	}
}

void CDPCoreSrvr::OnPlaySound( CAr & ar, DPID, DPID, DPID, u_long )
{
	DWORD dwWorldID;
	u_long idsound;
#ifdef __MSVR
	u_long uIdofMulti;
	ar >> uIdofMulti;
#endif	// __MSVR
	ar >> dwWorldID;
	ar >> idsound;

	CServerDesc* pServer;
	CMyBucket<CServerDesc*>* pBucket;
#ifdef __INSTANCE_DUNGEON
	CMclAutoLock	Lock( m_apServer.m_AddRemoveLock );
#else	// __INSTANCE_DUNGEON
	CMclAutoLock	Lock( m_AccessLock );
#endif	// __INSTANCE_DUNGEON
	pBucket		= m_apServer.GetFirstActive();
	while( pBucket )
	{
		pServer		= pBucket->m_value;
		ASSERT( pServer );
#ifdef __MSVR
		if( pServer->GetIdofMulti() == uIdofMulti && pServer->IsIntersected( dwWorldID ) )
#else	// __MSVR
		if( pServer->IsIntersected( dwWorldID ) )
#endif	// __MSVR
		{
#ifdef __MSVR
			SendPlaySound( idsound, dwWorldID, GetWorldSrvrDPID( pServer->GetKey() ) );
#else	// __MSVR
			SendPlaySound( idsound, dwWorldID, GetWorldSrvrDPID( pServer->m_uKey ) );
#endif	// __MSVR
		}
		pBucket		= pBucket->pNext;
	}
}

// Called with Player lock and World-map lock held, in that order.


void CDPCoreSrvr::StartNextBatchSummon(CPlayer* actor)
{
    if (!actor || !actor->m_batchSummonActive || actor->m_batchSummonCurrent ||
        actor->m_commandRoute.gmStage) return;
    if (!HasCommandSession(actor) || actor->m_commandRoute.session!=actor->m_batchSummonSession) {
        actor->m_batchSummonActive=FALSE; actor->m_batchSummonTargets.clear(); return;
    }
    while (actor->m_batchSummonIndex < actor->m_batchSummonTargets.size()) {
        u_long targetId=actor->m_batchSummonTargets[actor->m_batchSummonIndex++];
        CPlayer* target=g_PlayerMng.GetPlayer(targetId);
        if (!HasCommandSession(target) || !m_apServer.GetAt(target->m_commandRoute.owner)) continue;
#ifdef __MSVR
        DPID destination=GetWorldSrvrDPID(actor->m_batchSummonMulti,actor->m_batchSummonWorld,actor->m_batchSummonPosition);
#else
        DPID destination=GetWorldSrvrDPID(actor->m_batchSummonWorld,actor->m_batchSummonPosition);
#endif
        if (destination==DPID_UNKNOWN || !m_apServer.GetAt(destination)) break;
        GMCommand::Context c=GMContext(actor,target,GMCommand::SUMMON);
        c.world=actor->m_batchSummonWorld; c.multi=actor->m_batchSummonMulti;
        c.destination=actor->m_batchSummonPosition;
        actor->m_batchSummonDispatching=TRUE;
        BOOL started=GMBegin(this,actor,c,2,destination,target->m_commandRoute.owner,target->dpidCache);
        actor->m_batchSummonDispatching=FALSE;
        if (!started) continue;
        actor->m_batchSummonCurrent=targetId;
        BEFORESENDDUAL(out,PACKETTYPE_SUMMONPLAYER,DPID_UNKNOWN,target->dpidUser);
        GMCommand::Write(out,c); SEND(out,this,target->m_commandRoute.owner);
        return;
    }
    char text[128];
    _snprintf(text,sizeof(text)-1,"Batch summon: %u matched, %u succeeded.",
        (unsigned)actor->m_batchSummonTargets.size(),(unsigned)actor->m_batchSummonSucceeded);
    text[sizeof(text)-1]=0;
    GMInfoText(actor,text);
    actor->m_batchSummonActive=FALSE;
    actor->m_batchSummonTargets.clear();
    actor->m_batchSummonCurrent=0;
}

void CDPCoreSrvr::OnGMRemoveBuff(CAr& ar,DPID source,DPID,DPID,u_long)
{
    u_long actorId,targetId; DWORD auth,handoff; __int64 session; BYTE rebuff;
    ar >> actorId >> targetId >> auth >> session >> handoff >> rebuff;
    if (ar.IsOverrun() || ar.GetRemaining()!=0 || rebuff>1) return;
    CMclAutoLock players(g_PlayerMng.m_AddRemoveLock);
#ifdef __INSTANCE_DUNGEON
    CMclAutoLock worlds(m_apServer.m_AddRemoveLock);
#else
    CMclAutoLock worlds(m_AccessLock);
#endif
    CPlayer* actor=GMActor(this,actorId,auth,session,handoff,source);
    if (!actor) return;
    u_long count=0;
    for (ULONG2PTR::iterator it=g_PlayerMng.m_ulong2.begin();it!=g_PlayerMng.m_ulong2.end();++it) {
        CPlayer* target=it->second;
        if (targetId && target->uKey!=targetId) continue;
        if (!HasCommandSession(target) || !m_apServer.GetAt(target->m_commandRoute.owner)) continue;
        BEFORESENDDUAL(out,PACKETTYPE_GM_REMOVE_BUFF,DPID_UNKNOWN,target->dpidUser);
        out << target->uKey << target->m_commandRoute.authKey
            << target->m_commandRoute.session << (target->m_commandRoute.revision-1) << rebuff;
        SEND(out,this,target->m_commandRoute.owner);
        ++count;
        if (targetId) break;
    }
    char text[128];
    _snprintf(text,sizeof(text)-1,"%s: %u online player(s) requested.",rebuff?"Rebuff":"Remove buffs",(unsigned)count);
    text[sizeof(text)-1]=0; GMInfoText(actor,text);
}

void CDPCoreSrvr::OnBatchSummon(CAr& ar,DPID source,DPID,DPID,u_long)
{
    u_long actorId,multi; int level,job; DWORD world,auth,handoff;
    __int64 session; D3DXVECTOR3 position;
    ar >> actorId >> level >> job >> world >> position >> multi >> auth >> session >> handoff;
    if (ar.IsOverrun() || ar.GetRemaining()!=0 || (level<0 || level>MAX_LEVEL) ||
        (job<-1 || job>=MAX_JOB) || (level==0 && job==-1) || !world || world==NULL_ID ||
        !GMCommand::Finite(position.x) || !GMCommand::Finite(position.y) ||
        !GMCommand::Finite(position.z)) return;
    CMclAutoLock players(g_PlayerMng.m_AddRemoveLock);
#ifdef __INSTANCE_DUNGEON
    CMclAutoLock worlds(m_apServer.m_AddRemoveLock);
#else
    CMclAutoLock worlds(m_AccessLock);
#endif
    CPlayer* actor=GMActor(this,actorId,auth,session,handoff,source);
    if (!actor || actor->m_batchSummonActive || actor->m_commandRoute.gmStage) return;
    actor->m_batchSummonTargets.clear();
    for (ULONG2PTR::iterator it=g_PlayerMng.m_ulong2.begin();it!=g_PlayerMng.m_ulong2.end();++it) {
        CPlayer* target=it->second;
        if (target==actor || !HasCommandSession(target) ||
            !m_apServer.GetAt(target->m_commandRoute.owner) ||
            target->m_nWorldLevel<=0 || (level && target->m_nWorldLevel!=level) ||
            (job>=0 && target->m_nWorldJob!=job)) continue;
        actor->m_batchSummonTargets.push_back(target->uKey);
    }
    actor->m_batchSummonIndex=0;
    actor->m_batchSummonCurrent=0;
    actor->m_batchSummonSucceeded=0;
    actor->m_batchSummonWorld=world;
    actor->m_batchSummonMulti=multi;
    actor->m_batchSummonPosition=position;
    actor->m_batchSummonSession=session;
    actor->m_batchSummonActive=TRUE;
    StartNextBatchSummon(actor);
}

void CDPCoreSrvr::OnSummonPlayer(CAr& ar,DPID source,DPID,DPID,u_long)
{
    u_long actorId,targetId; DWORD world,auth,handoff; __int64 session; D3DXVECTOR3 position;
    ar >> actorId;
#ifdef __MSVR
    u_long multi; ar >> multi;
#else
    u_long multi=0;
#endif
    ar >> world >> position >> targetId >> auth >> session >> handoff;
    if (ar.IsOverrun() || ar.GetRemaining()!=0 || !world || world==NULL_ID ||
        !GMCommand::Finite(position.x) || !GMCommand::Finite(position.y) || !GMCommand::Finite(position.z)) return;

    CMclAutoLock players(g_PlayerMng.m_AddRemoveLock);
#ifdef __INSTANCE_DUNGEON
    CMclAutoLock worlds(m_apServer.m_AddRemoveLock);
#else
    CMclAutoLock worlds(m_AccessLock);
#endif

    CPlayer* actor=GMActor(this,actorId,auth,session,handoff,source);
    if (!actor) return;
    CPlayer* target=g_PlayerMng.GetPlayer(targetId);
    if (!GMSubject(this,actor,target,targetId,GMCommand::SUMMON)) return;
    GMCommand::Context c=GMContext(actor,target,GMCommand::SUMMON);
    c.world=world; c.multi=multi; c.destination=position;
#ifdef __MSVR
    DPID destination=GetWorldSrvrDPID(multi,world,position);
#else
    DPID destination=GetWorldSrvrDPID(world,position);
#endif
    if (destination==DPID_UNKNOWN || !m_apServer.GetAt(destination)) {
        GMFeedback(this,actor,c,GMCommand::UNAVAILABLE); return; }
    if (!GMBegin(this,actor,c,2,destination,target->m_commandRoute.owner,target->dpidCache)) return;
    BEFORESENDDUAL(out,PACKETTYPE_SUMMONPLAYER,DPID_UNKNOWN,target->dpidUser);
    GMCommand::Write(out,c); SEND(out,this,target->m_commandRoute.owner);
}


void CDPCoreSrvr::OnTeleportPlayer(CAr& ar,DPID source,DPID,DPID,u_long)
{
    u_long actorId,targetId; DWORD auth,handoff; __int64 session;
    ar >> actorId >> targetId >> auth >> session >> handoff;
    if (ar.IsOverrun() || ar.GetRemaining()!=0) return;

    CMclAutoLock players(g_PlayerMng.m_AddRemoveLock);
#ifdef __INSTANCE_DUNGEON
    CMclAutoLock worlds(m_apServer.m_AddRemoveLock);
#else
    CMclAutoLock worlds(m_AccessLock);
#endif

    CPlayer* actor=GMActor(this,actorId,auth,session,handoff,source);
    if (!actor) return;
    CPlayer* target=g_PlayerMng.GetPlayer(targetId);
    if (!GMSubject(this,actor,target,targetId,GMCommand::TELEPORT)) return;
    GMCommand::Context c=GMContext(actor,target,GMCommand::TELEPORT);
    if (!GMBegin(this,actor,c,1,target->m_commandRoute.owner,actor->m_commandRoute.owner,target->dpidCache)) return;
    BEFORESENDDUAL(out,PACKETTYPE_TELEPORTPLAYER,DPID_UNKNOWN,target->dpidUser);
    out << actorId << targetId << c.subjectAuth << c.subjectSession << c.subjectHandoff << c.request << c.operatorSession;
    SEND(out,this,target->m_commandRoute.owner);
}


void CDPCoreSrvr::OnKillPlayer(CAr& ar,DPID source,DPID,DPID,u_long)
{
    u_long actorId,targetId; DWORD auth,handoff; __int64 session;
    ar >> actorId >> targetId >> auth >> session >> handoff;
    if (ar.IsOverrun() || ar.GetRemaining()!=0) return;

    CMclAutoLock players(g_PlayerMng.m_AddRemoveLock);
#ifdef __INSTANCE_DUNGEON
    CMclAutoLock worlds(m_apServer.m_AddRemoveLock);
#else
    CMclAutoLock worlds(m_AccessLock);
#endif

    CPlayer* actor=GMActor(this,actorId,auth,session,handoff,source);
    if (!actor) return;
    CPlayer* target=g_PlayerMng.GetPlayer(targetId);
    if (!GMSubject(this,actor,target,targetId,GMCommand::KICK)) return;
    GMCommand::Context c=GMContext(actor,target,GMCommand::KICK);
    if (!GMBegin(this,actor,c,2,target->m_commandRoute.owner,target->m_commandRoute.owner,target->dpidCache)) return;
    BEFORESENDSOLE(out,PACKETTYPE_KILLPLAYER,target->dpidUser);
    GMCommand::Write(out,c); SEND(out,&g_DPCacheSrvr,target->dpidCache);
}

void CDPCoreSrvr::OnGetPlayerAddr(CAr& ar,DPID source,DPID,DPID,u_long)
{
    u_long actorId,targetId; DWORD auth,handoff; __int64 session;
    ar >> actorId >> targetId >> auth >> session >> handoff;
    if(ar.IsOverrun() || ar.GetRemaining()!=0) return;

    CMclAutoLock players(g_PlayerMng.m_AddRemoveLock);
#ifdef __INSTANCE_DUNGEON
    CMclAutoLock worlds(m_apServer.m_AddRemoveLock);
#else
    CMclAutoLock worlds(m_AccessLock);
#endif

    CPlayer* actor=GMActor(this,actorId,auth,session,handoff,source);
    if(!actor) return;
    CPlayer* target=g_PlayerMng.GetPlayer(targetId);
    if(!HasCommandSession(target) || !m_apServer.GetAt(target->m_commandRoute.owner)) {
        GMInfoText(actor,target?"ERROR: player is offline.":"ERROR: player was not found."); return;
    }
    g_DPCacheSrvr.SendGetPlayerAddr(target->lpszPlayer,target->lpAddr,actor);
}

void CDPCoreSrvr::OnGetPlayerCount(CAr& ar,DPID source,DPID,DPID,u_long)
{
    u_long actorId; DWORD auth,handoff; __int64 session;
    ar >> actorId >> auth >> session >> handoff;
    if(ar.IsOverrun() || ar.GetRemaining()!=0) return;

    CMclAutoLock players(g_PlayerMng.m_AddRemoveLock);
#ifdef __INSTANCE_DUNGEON
    CMclAutoLock worlds(m_apServer.m_AddRemoveLock);
#else
    CMclAutoLock worlds(m_AccessLock);
#endif

    CPlayer* actor=GMActor(this,actorId,auth,session,handoff,source);
    if(actor) g_DPCacheSrvr.SendGetPlayerCount((u_short)g_PlayerMng.GetCount(),actor);
}

void CDPCoreSrvr::OnSystem( CAr & ar, DPID, DPID, DPID, u_long uBufSize )
{
static	\
CHAR	lpString[1024];
	
	VERIFYBUFFERSIZE( uBufSize, 264 );

	ar.ReadString( lpString );

	g_DPCacheSrvr.SendSystem( lpString );
}

void CDPCoreSrvr::OnGetCorePlayer(CAr& ar,DPID source,DPID,DPID,u_long)
{
    u_long actorId; DWORD auth,handoff; __int64 session;
    ar >> actorId >> auth >> session >> handoff;
    if(ar.IsOverrun() || ar.GetRemaining()!=0) return;

    CMclAutoLock players(g_PlayerMng.m_AddRemoveLock);
#ifdef __INSTANCE_DUNGEON
    CMclAutoLock worlds(m_apServer.m_AddRemoveLock);
#else
    CMclAutoLock worlds(m_AccessLock);
#endif

    CPlayer* actor=GMActor(this,actorId,auth,session,handoff,source);
    if(actor) g_DPCacheSrvr.SendGetCorePlayer(actor);
}

void CDPCoreSrvr::OnAddPartyExp( CAr & ar, DPID, DPID, DPID, u_long )
{
	u_long uPartyId;
	int nMonLv;
	ar >> uPartyId;
	ar >> nMonLv;
    DWORD flags=0;ar >> flags;
    if(ar.IsOverrun()||ar.GetRemaining()!=0||!PartyScrollPortV1::ValidFlags(flags)||nMonLv<=0||nMonLv>65535)return;
	
	CMclAutoLock	Lock( g_PartyMng.m_AddRemoveLock );
	CParty* pParty	= g_PartyMng.GetParty( uPartyId );
	if( pParty )
	{
		if( pParty->m_nKindTroup == 0 )
		{
			if( pParty->m_nLevel < MAX_PARTYLEVEL )
			{
#ifndef __PARTYDEBUG
				int nAddExp	= (int)( (nMonLv / 25 + 1) * 10 );
#	ifdef __DBL_PARTYEXP
				if( s_bDblPartyExp )
					nAddExp		*= 2;
#	endif	// __DBL_PARTYEXP
				pParty->m_nExp=PartyScrollPortV1::AddExp(pParty->m_nExp,PartyScrollPortV1::ScaleExp(nAddExp,flags));
#else // __PARTYDEBUG
				pParty->m_nExp = g_PartyMng.m_aExpParty[pParty->m_nLevel].Exp;
#endif // __PARTYDEBUG

				if( pParty->m_nExp >= g_PartyMng.m_aExpParty[pParty->m_nLevel].Exp )
				{
					pParty->m_nExp	-= g_PartyMng.m_aExpParty[pParty->m_nLevel].Exp;
					pParty->m_nPoint	+= g_PartyMng.m_aExpParty[pParty->m_nLevel].Point;
					pParty->m_nLevel++;
				}
			}
		}
		else
		{
#ifndef __PARTYDEBUG
			int nAddExp		= (int)( (nMonLv / 25 + 1 ) * 10 );
#	ifdef __DBL_PARTYEXP
			if( s_bDblPartyExp )
				nAddExp		*= 2;
#	endif	// __DBL_PARTYEXP
			pParty->m_nExp=PartyScrollPortV1::AddExp(pParty->m_nExp,PartyScrollPortV1::ScaleExp(nAddExp,flags));
#else // __PARTYDEBUG
			pParty->m_nExp = int( ( ( 50 + pParty->GetLevel() ) * pParty->GetLevel() / 13 ) * 10 );
#endif // __PARTYDEBUG
			
			if( pParty->m_nExp >= int( ( ( 50 + pParty->GetLevel() ) * pParty->GetLevel() / 13 ) * 10 ) )
			{
				pParty->m_nExp	-= int( ( ( 50 + pParty->GetLevel() ) * pParty->GetLevel() / 13 ) * 10 );
				pParty->m_nLevel++;
				if( 11 <= pParty->m_nLevel && pParty->m_nLevel <= 40 )
				{
					pParty->m_nPoint	+= 15;//2;//g_PartyMng.m_aExpParty[nIndex].Point;
				}
				else
				if( 40 < pParty->m_nLevel )
				{
					pParty->m_nPoint	+= 10;//g_PartyMng.m_aExpParty[nIndex].Point;
				}

			}
		}
//		send
		BEFORESENDDUAL( ar, PACKETTYPE_SETPARTYEXP, DPID_UNKNOWN, DPID_UNKNOWN );
		ar << uPartyId << pParty->m_nExp << pParty->m_nPoint << pParty->m_nLevel;
		SEND( ar, this, DPID_ALLPLAYERS );
	}
	else
	{
		// error
	}
}

void CDPCoreSrvr::OnRemovePartyPoint( CAr & ar, DPID, DPID, DPID, u_long )
{
	u_long uPartyId;
	int nRemovePoint;
	ar >> uPartyId;
	ar >> nRemovePoint;
	
	CMclAutoLock	Lock( g_PartyMng.m_AddRemoveLock );
	CParty* pParty = g_PartyMng.GetParty( uPartyId );
	if( pParty )
	{
		pParty->m_nPoint -= nRemovePoint;
		BEFORESENDDUAL( ar, PACKETTYPE_REMOVEPARTYPOINT, DPID_UNKNOWN, DPID_UNKNOWN );
		ar << uPartyId << pParty->m_nPoint;
		SEND( ar, this, DPID_ALLPLAYERS );
	}
	else
	{
//		error
	}
}

void CDPCoreSrvr::OnAddPartyMemberSkill( CAr & ar, DPID, DPID, DPID, u_long )
{
	u_long idLeader, idMember;
	LONG	nLeaderLevel, nMemberLevel;
	LONG	nLeaderJob, nMemberJob;
	DWORD	dwPoint;
	
	BYTE nLSex, nMSex;
	ar >> idLeader >> nLeaderLevel >> nLeaderJob >> nLSex;
	ar >> idMember >> nMemberLevel >> nMemberJob >> nMSex;
	ar >> dwPoint;
	CPlayer* pLeader;
	CPlayer* pMember;
	
	CMclAutoLock	Lock( g_PlayerMng.m_AddRemoveLock );
	
	pLeader = g_PlayerMng.GetPlayer( idLeader );
	pMember = g_PlayerMng.GetPlayer( idMember );
	
	if( !pLeader || !pMember )
	{
//		player not found
		return;
	}

	CParty* pParty	= g_PartyMng.GetParty( pMember->m_uPartyId );	// member's party
	if( pParty && pParty->IsMember( pMember->uKey ) )
	{
		g_DPCacheSrvr.SendErrorParty( ERROR_DIFFRENTPARTY, pLeader );
		return;
	}

	pMember->m_uPartyId		= 0;
	pParty	= g_PartyMng.GetParty( pLeader->m_uPartyId );	// leader's party
	if( !pParty || !pParty->IsMember( pLeader->uKey ) )
	{
//		error
		pLeader->m_uPartyId		= 0;
		return;
	}

	if( pParty->m_nKindTroup != 1 )
	{
//			error
		return;
	}
	if( FALSE == pParty->IsLeader( pLeader->uKey ) )	// is not leader
	{
		g_DPCacheSrvr.SendErrorParty( ERROR_NOLEADER, pLeader );
		return;
	}
	if( pParty->m_nPoint < (int)dwPoint )
	{
		// error
		return;
	}

	if( FALSE == pParty->NewMember( idMember, nMemberLevel, nMemberJob, nMSex, pMember->lpszPlayer ) )	// x
	{
		g_DPCacheSrvr.SendErrorParty( ERROR_FULLPARTY, pLeader );
	}
	else	// o
	{
		pParty->m_nPoint	-= dwPoint;
		pMember->m_uPartyId		= pParty->m_uPartyId;
		SendAddPartyMember( pParty->m_uPartyId, idLeader, nLeaderLevel, nLeaderJob, nLSex, idMember, nMemberLevel, nMemberJob, nMSex );
	}
}

void CDPCoreSrvr::OnMemberLevel( CAr & ar, DPID, DPID, DPID, u_long )
{
	CMclAutoLock	Lock( g_PlayerMng.m_AddRemoveLock );
	CMclAutoLock	Lock2( g_PartyMng.m_AddRemoveLock );

	u_long idParty, idPlayer;
	int nLevel;
	ar >> idParty >> idPlayer >> nLevel;
	CParty* pParty = g_PartyMng.GetParty( idParty );
	if( pParty )
	{
		int Member = pParty->FindMember( idPlayer );
		if( Member > -1 )
		{
			pParty->m_aMember[Member].m_nLevel = nLevel;
			BEFORESENDDUAL( ar, PACKETTYPE_MEMBERLEVEL, DPID_UNKNOWN, DPID_UNKNOWN );
			ar << idParty << idPlayer << nLevel;
			SEND( ar, this, DPID_ALLPLAYERS );
		}
	}
	
}

void CDPCoreSrvr::OnPartyLevel( CAr & ar, DPID, DPID, DPID, u_long )
{
	CMclAutoLock	Lock( g_PlayerMng.m_AddRemoveLock );
	CMclAutoLock	Lock2( g_PartyMng.m_AddRemoveLock );

	u_long idParty, idPlayer;
	DWORD dwLevel, dwPoint;
	ar >> idParty >> idPlayer >> dwLevel >> dwPoint;

	CParty* pParty = g_PartyMng.GetParty( idParty );
	if( pParty )
	{
		pParty->m_nLevel = dwLevel;
		pParty->m_nPoint = dwPoint;				// 극단 레벨, 경험치, 포인트
		if( g_PartyMng.m_aExpParty[pParty->m_nLevel].Exp <= pParty->m_nExp )
		{
			pParty->m_nExp   = g_PartyMng.m_aExpParty[pParty->m_nLevel].Exp - 1;
		}
		

		BEFORESENDDUAL( ar, PACKETTYPE_SETPARTYEXP, DPID_UNKNOWN, DPID_UNKNOWN );
		ar << idParty << pParty->m_nExp << pParty->m_nPoint << pParty->m_nLevel;
		SEND( ar, this, DPID_ALLPLAYERS );
	}
}

#ifdef __S1012_SHOPCOST
void CDPCoreSrvr::OnGameRate( CAr & ar, DPID, DPID, DPID, u_long )
{
	FLOAT fRate;
	BYTE nFlag;
	ar >> fRate;
	ar >> nFlag;

	{
		BEFORESENDDUAL( ar, PACKETTYPE_GAMERATE, DPID_UNKNOWN, DPID_UNKNOWN );
		ar << fRate;
		ar << nFlag;
		SEND( ar, this, DPID_ALLPLAYERS );
	}

	g_DPCacheSrvr.SendGameRate( fRate, nFlag );	
}

void CDPCoreSrvr::OnSetMonsterRespawn( CAr & ar, DPID, DPID, DPID, u_long )
{
	u_long uidPlayer;
	DWORD dwMonsterID;
	DWORD dwRespawnNum;
	DWORD dwAttackNum;
	DWORD dwRect;
	DWORD dwRespawnTime;
	BOOL  bFlying;
	ar >> uidPlayer;
	ar >> dwMonsterID >> dwRespawnNum >> dwAttackNum >> dwRect >> dwRespawnTime;
	ar >> bFlying;
	
	{
		BEFORESENDDUAL( ar, PACKETTYPE_SETMONSTERRESPAWN, DPID_UNKNOWN, DPID_UNKNOWN );
		ar << uidPlayer;
		ar << dwMonsterID << dwRespawnNum << dwAttackNum << dwRect << dwRespawnTime;
		ar << bFlying;
		SEND( ar, this, DPID_ALLPLAYERS );
	}
}
#endif // __S1012_SHOPCOST

void CDPCoreSrvr::OnSetItemEvent( CAr & ar, DPID, DPID, DPID, u_long )
{
	u_long uidPlayer;
	int nStartYear, nStartMonth, nStartDay, nStartHour, nEndYear, nEndMonth, nEndDay, nEndHour;
	ar >> uidPlayer;
	ar >> nStartYear >> nStartMonth >> nStartDay >> nStartHour >> nEndYear >> nEndMonth >> nEndDay >> nEndHour;
	
	{
		BEFORESENDDUAL( ar, PACKETTYPE_SETITEMEVENT, DPID_UNKNOWN, DPID_UNKNOWN );
		ar << uidPlayer;
		ar << nStartYear << nStartMonth << nStartDay << nStartHour << nEndYear << nEndMonth << nEndDay << nEndHour;
		SEND( ar, this, DPID_ALLPLAYERS );
	}
}

void CDPCoreSrvr::OnMemberJob( CAr & ar, DPID, DPID, DPID, u_long )
{
	CMclAutoLock	Lock( g_PlayerMng.m_AddRemoveLock );
	CMclAutoLock	Lock2( g_PartyMng.m_AddRemoveLock );

	u_long idParty, idPlayer;
	int nJob;
	ar >> idParty >> idPlayer >> nJob;

	CParty* pParty = g_PartyMng.GetParty( idParty );
	if( pParty )
	{
		int Member = pParty->FindMember( idPlayer );
		if( Member > -1 )
		{
			pParty->m_aMember[Member].m_nJob = nJob;
			BEFORESENDDUAL( ar, PACKETTYPE_MEMBERJOB, DPID_UNKNOWN, DPID_UNKNOWN );
			ar << idParty << idPlayer << nJob;
			SEND( ar, this, DPID_ALLPLAYERS );
		}
	}
}

void CDPCoreSrvr::OnFriendChangeJob( CAr & ar, DPID, DPID, DPID, u_long )
{
	u_long uFriendid[1024];
	int nCountFriend = 0;
	u_long uidPlayer;
	int nJob;
	ar >> uidPlayer >> nJob;

	CMclAutoLock	Lock( g_PlayerMng.m_AddRemoveLock );
	CPlayer* pPlayer = g_PlayerMng.GetPlayer( uidPlayer );
	if( pPlayer )
	{
		pPlayer->Lock();
		for( C2FriendPtr::iterator i = pPlayer->m_Messenger.m_adifferntFriend.begin() ; i != pPlayer->m_Messenger.m_adifferntFriend.end() ; i++ )
		{
			LPFRIEND pFriend = (LPFRIEND)i->second;
			if( !pFriend )
				continue;

			uFriendid[nCountFriend] = pFriend->dwUserId;
			nCountFriend++;
		}
		pPlayer->Unlock();

		int j = 0;
	for( j = 0 ; j < nCountFriend ; j++ )
		{
			CPlayer* pPlayFriend = g_PlayerMng.GetPlayer( uFriendid[j] );
			if( pPlayFriend )
			{
				pPlayFriend->Lock();
				LPFRIEND pFriendbuf = pPlayFriend->m_Messenger.GetFriend( uidPlayer );
				if( pFriendbuf )
				{
					pFriendbuf->nJob = nJob;
				}
				pPlayFriend->Unlock();
			}
		}

		BEFORESENDDUAL( ar, PACKETTYPE_CHANGEJOB, DPID_UNKNOWN, DPID_UNKNOWN );
		ar << uidPlayer << nJob;
		SEND( ar, this, DPID_ALLPLAYERS );
	}
}

void CDPCoreSrvr::OnPartySkillUse( CAr & ar, DPID source, DPID, DPID, u_long uBufSize )
{
    u_long uidPlayer=0,partyId=0;
    int nMode=-1,nRemovePoint=0;
    DWORD dwSkillTime=0,auth=0,handoff=0;
    BOOL stack=FALSE;
    __int64 session=0;
    ar>>uidPlayer>>nMode>>dwSkillTime>>nRemovePoint>>stack>>partyId>>auth>>session>>handoff;
    if(ar.IsOverrun()||ar.GetRemaining()!=0||!m_apServer.GetAt(source)||
       !PartyScrollPortV1::ValidModeDuration(nMode,dwSkillTime)||nRemovePoint<0||
       (stack!=TRUE&&stack!=FALSE)||!partyId)return;
    CMclAutoLock Lock(g_PlayerMng.m_AddRemoveLock);
    CPlayer* actor=MessengerActor(uidPlayer,auth,session,handoff,source);
    if(!actor||actor->m_uPartyId!=partyId)return;
    CMclAutoLock partyLock(g_PartyMng.m_AddRemoveLock);
    CParty* party=g_PartyMng.GetParty(partyId);
    if(!party||!party->IsLeader(uidPlayer)||party->m_nKindTroup!=1||party->m_aMember[0].m_bRemove)return;
    if(nMode==PARTY_PARSKILL_MODE)
    {
        if(!PartyScrollPortV1::RangeReport(dwSkillTime,nRemovePoint,stack!=FALSE))return;
        const bool wasActive=party->m_nModeTime[nMode]!=0;
        party->SetPartyMode(nMode,dwSkillTime);
        if(dwSkillTime||wasActive)SendSetPartyMode(partyId,nMode,dwSkillTime?TRUE:FALSE,party->m_nPoint,dwSkillTime);
        return;
    }
    int next=0;
    if(party->m_nPoint<nRemovePoint||
       !PartyScrollPortV1::ExtendMode(party->m_nModeTime[nMode],dwSkillTime,stack!=FALSE,next))return;
    party->m_nPoint-=nRemovePoint;
    party->SetPartyMode(nMode,(DWORD)next);
    SendSetPartyMode(partyId,nMode,TRUE,party->m_nPoint,(DWORD)next);
}

void CDPCoreSrvr::OnPartyChat( CAr & ar, DPID, DPID, DPID, u_long uBufSize )
{
static	\
	CHAR	lpString[260];

	VERIFYBUFFERSIZE( uBufSize, 268 );
		
	u_long idPlayer;
		
#ifdef __YDIALOGBOX_COLOR0309
	OBJID objid;
	ar >> objid;
#endif // __YDIALOGBOX_COLOR0309
	ar >> idPlayer;
	ar.ReadString( lpString );

	CPlayer* pSender;

	CMclAutoLock	Lock( g_PlayerMng.m_AddRemoveLock );
	pSender = g_PlayerMng.GetPlayer( idPlayer );

	if( !pSender )
	{
		// 사용자 찾기 실패
		return;		
	}

	if( pSender->m_uPartyId != 0 )
	{
		CParty* pParty;
		
		CMclAutoLock	Lock1( g_PartyMng.m_AddRemoveLock );
		pParty	= g_PartyMng.GetParty( pSender->m_uPartyId );
		
		if( pParty && pParty->IsMember( idPlayer ) )
		{
#ifdef __YDIALOGBOX_COLOR0309
			SendPartyChat( pParty->m_uPartyId, pSender->lpszPlayer, lpString, objid );
#else // __YDIALOGBOX_COLOR0309
			SendPartyChat( pParty->m_uPartyId, pSender->lpszPlayer, lpString );
#endif // __YDIALOGBOX_COLOR0309
		}
		else
		{
			// 극단이 없거나 극단에 소속되어 있지 않다.
		}
	}
	else
	{
		//극단에 소속되어 있지 않다
	}
}

void CDPCoreSrvr::OnWeatherOverrideV1(CAr& ar,DPID source,DPID,DPID,u_long)
{
    int action=0;ar>>action;
    if(ar.IsOverrun()||ar.GetRemaining()!=0||!m_apServer.GetAt(source))return;
    g_Environment.QueueWeather(action);
}
void CDPCoreSrvr::OnFallSnow(CAr& ar,DPID source,DPID,DPID,u_long)
{
    if(!ar.IsOverrun()&&ar.GetRemaining()==0&&m_apServer.GetAt(source))
        g_Environment.QueueWeather(WeatherClimateV1::Snowy+1);
}
void CDPCoreSrvr::OnFallRain(CAr& ar,DPID source,DPID,DPID,u_long)
{
    if(!ar.IsOverrun()&&ar.GetRemaining()==0&&m_apServer.GetAt(source))
        g_Environment.QueueWeather(WeatherClimateV1::Rainy+1);
}
void CDPCoreSrvr::OnStopSnow(CAr& ar,DPID source,DPID,DPID,u_long)
{
    if(!ar.IsOverrun()&&ar.GetRemaining()==0&&m_apServer.GetAt(source))
        g_Environment.QueueWeather(-(WeatherClimateV1::Snowy+1));
}
void CDPCoreSrvr::OnStopRain(CAr& ar,DPID source,DPID,DPID,u_long)
{
    if(!ar.IsOverrun()&&ar.GetRemaining()==0&&m_apServer.GetAt(source))
        g_Environment.QueueWeather(-(WeatherClimateV1::Rainy+1));
}
void CDPCoreSrvr::SendShout( u_long idPlayer, DWORD dwWorldID, const D3DXVECTOR3 & vPos, const CHAR* lpString, DPID dpid )
{
	BEFORESENDDUAL( ar, PACKETTYPE_SHOUT, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << idPlayer;
	ar << dwWorldID;
	ar << vPos;
	ar.WriteString( lpString );
	SEND( ar, this, dpid );
}

#ifdef __YDIALOGBOX_COLOR0309
void CDPCoreSrvr::SendPartyChat( u_long idParty, const CHAR* lpName, const CHAR* lpString, OBJID objid )
#else // __YDIALOGBOX_COLOR0309
void CDPCoreSrvr::SendPartyChat( u_long idParty, const CHAR* lpName, const CHAR* lpString )
#endif // __YDIALOGBOX_COLOR0309
{
	BEFORESENDDUAL( ar, PACKETTYPE_PARTYCHAT, DPID_UNKNOWN, DPID_UNKNOWN );
#ifdef __YDIALOGBOX_COLOR0309
	ar << objid;
#endif // __YDIALOGBOX_COLOR0309
	ar << idParty;
	ar.WriteString( lpName );
	ar.WriteString( lpString );
	SEND( ar, this, DPID_ALLPLAYERS );
}

void CDPCoreSrvr::SendPlayMusic( u_long idmusic, DWORD dwWorldID, DPID dpid )
{
	BEFORESENDDUAL( ar, PACKETTYPE_PLAYMUSIC, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << idmusic;
	ar << dwWorldID;
	SEND( ar, this, dpid );
}

void CDPCoreSrvr::SendPlaySound( u_long idsound, DWORD dwWorldID, DPID dpid )
{
	BEFORESENDDUAL( ar, PACKETTYPE_PLAYSOUND, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << idsound;
	ar << dwWorldID;
	SEND( ar, this, dpid );
}

void CDPCoreSrvr::SendSetPartyMode( u_long idParty, int nMode, BOOL bOnOff, LONG nPoint,DWORD duration )
{
	BEFORESENDDUAL( ar, PACKETTYPE_SETPARTYMODE, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << idParty << nMode << bOnOff << duration;
	if( bOnOff == TRUE )
	{
		ar << nPoint;
	}
	SEND( ar, this, DPID_ALLPLAYERS );
}
void CDPCoreSrvr::SendRemoveParty( u_long idParty, u_long idLeader, u_long idMember )
{
	BEFORESENDDUAL( ar, PACKETTYPE_REMOVEPARTYMEMBER, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << idParty << idLeader << idMember;
	SEND( ar, this, DPID_ALLPLAYERS );
}

void CDPCoreSrvr::SendPartyChangeTroup( u_long idParty, const char * szPartyName )
{
	BEFORESENDDUAL( ar, PACKETTYPE_CHANGETROUP, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << idParty;
	ar.WriteString( szPartyName );
	SEND( ar, this, DPID_ALLPLAYERS );
}

void CDPCoreSrvr::SendPartyChangeName( u_long idParty, const char * szPartyName )
{
	BEFORESENDDUAL( ar, PACKETTYPE_CHANPARTYNAME, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << idParty;
	ar.WriteString( szPartyName );
	SEND( ar, this, DPID_ALLPLAYERS );
}

void CDPCoreSrvr::SendPartyChangeExpMode( u_long idParty, int nExpMode )
{
	BEFORESENDDUAL( ar, PACKETTYPE_PARTYCHANGEEXPMODE, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << idParty << nExpMode;
	SEND( ar, this, DPID_ALLPLAYERS );
}

void CDPCoreSrvr::SendPartyChangeItemMode( u_long idParty, int nItemMode )
{
	BEFORESENDDUAL( ar, PACKETTYPE_PARTYCHANGEITEMMODE, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << idParty << nItemMode;
	SEND( ar, this, DPID_ALLPLAYERS );
}

void CDPCoreSrvr::SendAddPartyMember( u_long uPartyId, u_long idLeader, long nLeaderLevel, long nLeaderJob, BYTE nLeaderSex, u_long idMember, long nMemberLevel, long nMemberJob, BYTE nMemberSex )
{
	BEFORESENDDUAL( ar, PACKETTYPE_ADDPARTYMEMBER, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << uPartyId;
	ar << idLeader << nLeaderLevel << nLeaderJob << nLeaderSex;
	ar << idMember << nMemberLevel << nMemberJob << nMemberSex;
	SEND( ar, this, DPID_ALLPLAYERS );
}

void CDPCoreSrvr::SendAddFriend( u_long uidSender, u_long uidFriend, BYTE nSenderSex, BYTE nFriendSex, LONG nSendJob, LONG nFriendJob )
{
	BEFORESENDDUAL( ar, PACKETTYPE_ADDFRIEND, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << uidSender << uidFriend;
	ar << nSenderSex << nFriendSex;
	ar << nSendJob << nFriendJob;
	SEND( ar, this, DPID_ALLPLAYERS );
}


void CDPCoreSrvr::SendRemoveFriend( u_long uidSender, u_long uidFriend )
{
	BEFORESENDDUAL( ar, PACKETTYPE_REMOVEFRIEND, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << uidSender << uidFriend;
	SEND( ar, this, DPID_ALLPLAYERS );
}

void CDPCoreSrvr::SendEnvironmentSnow( BOOL bSnow )
{
	BEFORESENDDUAL( ar, PACKETTYPE_ENVIRONMENTSNOW, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << bSnow;
	SEND( ar, this, DPID_ALLPLAYERS );
}

void CDPCoreSrvr::SendEnvironmentRain( BOOL bRain )
{
	BEFORESENDDUAL( ar, PACKETTYPE_ENVIRONMENTRAIN, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << bRain;
	SEND( ar, this, DPID_ALLPLAYERS );
}

void CDPCoreSrvr::SendEnvironment( BOOL bRain, BOOL bSnow )
{
	BEFORESENDDUAL( ar, PACKETTYPE_ENVIRONMENTALL, DPID_UNKNOWN, DPID_UNKNOWN );
	UNUSED_ALWAYS(bRain);UNUSED_ALWAYS(bSnow);
    g_Environment.Serialize(ar);
	SEND( ar, this, DPID_ALLPLAYERS );
}

#ifdef __NEWGUILD
void CDPCoreSrvr::OnGuildMsgControl( CAr & ar, DPID, DPID, DPID, u_long )
{//*
	GUILD_MSG_HEADER	Header;

	memset( &Header, 0, sizeof(Header) );
		ar.Read(&Header, sizeof(GUILD_MSG_HEADER));
		if( ar.IsOverrun() ) return;

	if ( Header.HeadBMain == GUILD_MSG_HEADER::GUILD_BANK )
	{
		DWORD		dwPenya = 0;
		BYTE		cbCloak;
		CItemElem	ItemElem;

		if ( Header.HeadBSub & GUILD_MSG_HEADER::PENYA )
		{
			ar >> dwPenya;
			ar >> cbCloak;
			if( ar.IsOverrun() ) return;
			g_DPCacheSrvr.SendGuildMsgControl( &Header, dwPenya, cbCloak );
		}
	}//*/
}

void CDPCoreSrvr::OnCreateGuild( CAr & ar, DPID, DPID, DPID, u_long )
{
//	u_long idPlayer;
	int nSize;
	GUILD_MEMBER_INFO	info[MAX_PTMEMBER_SIZE];
	char szGuild[MAX_G_NAME];

//	int cb	= 0;
//	CPlayer* apPlayer[MAX_PTMEMBER_SIZE];

//	ar >> idPlayer;
	ar >> nSize;
	if( ar.IsOverrun() || nSize <= 0 || nSize > MAX_PTMEMBER_SIZE
        || (u_int)nSize > ar.GetRemaining() / sizeof(GUILD_MEMBER_INFO) )
        { ar.OnOverrun(NULL, 0); return; }
	ar.Read( info, sizeof(GUILD_MEMBER_INFO)*nSize );
    if(!ar.ReadString(szGuild,sizeof(szGuild))||ar.IsOverrun()||ar.GetRemaining()!=0||szGuild[0])return;

	CPlayer* pPlayer;
	CMclAutoLock	Lock( g_PlayerMng.m_AddRemoveLock );
	pPlayer		= g_PlayerMng.GetPlayer( info[0].idPlayer );	// master
	if( !pPlayer )	// Player X
		return;

	CMclAutoLock	Lock2( g_GuildMng.m_AddRemoveLock );

	CGuild* pGuild	= g_GuildMng.GetGuild( pPlayer->m_idGuild );
	if( pGuild && pGuild->IsMember( pPlayer->uKey ) )
	{
		// guild exists
		g_DPCacheSrvr.SendDefinedText( TID_GAME_COMCREATECOM, pPlayer->dpidCache, pPlayer->dpidUser, "" );
		return;
	}
	pPlayer->m_idGuild	= 0;

	pGuild	= g_GuildMng.GetGuild( szGuild );
	if( pGuild )
	{
		// guild name exists
		g_DPCacheSrvr.SendDefinedText( TID_GAME_COMOVERLAPNAME, pPlayer->dpidCache, pPlayer->dpidUser, "" );
		return;
	}

	pGuild	= new CGuild;
	lstrcpy( pGuild->m_szGuild, szGuild );
	pGuild->m_idMaster		= pPlayer->uKey;
	pGuild->m_adwPower[ GUD_MASTER ] = 0x000000FF;
	u_long idGuild	= g_GuildMng.AddGuild( pGuild );
	if( idGuild > 0 )
	{
		CGuildMember* pMember	= new CGuildMember;
		pMember->m_idPlayer	= pPlayer->uKey;
		pMember->m_nMemberLv	= GUD_MASTER;
		pMember->m_nLevel	= info[0].nLevel;
		pMember->m_nJob	= info[0].nJob;
		pMember->m_dwSex	= info[0].dwSex;
		pMember->m_nMultiNo		= info[0].nMultiNo	= pPlayer->m_uIdofMulti;
		pMember->m_nLogin	= 1;

		if( pGuild->AddMember( pMember ) )	// master
		{
			pPlayer->m_idGuild	= idGuild;
//			apPlayer[cb++]	= pPlayer;
			// member
			int i = 0;
for( i = 1; i < nSize; i++ )
			{
				pMember		= new CGuildMember;
				pMember->m_idPlayer		= info[i].idPlayer;
				pMember->m_nMemberLv	= GUD_ROOKIE;
				pMember->m_nLevel	= info[i].nLevel;
				pMember->m_nJob	= info[i].nJob;
				pMember->m_dwSex	= info[i].dwSex;
				if( pGuild->AddMember( pMember ) )
				{
					CPlayer* pPlayertmp		= g_PlayerMng.GetPlayer( pMember->m_idPlayer );
					if( pPlayertmp )
					{
						pPlayertmp->m_idGuild	= idGuild;
						pMember->m_nMultiNo		= info[i].nMultiNo	= pPlayertmp->m_uIdofMulti;
						pMember->m_nLogin	= 1;
//						apPlayer[cb++]	= pPlayertmp;
					}
				}
				else
				{
					info[i].idPlayer	= 0;
					SAFE_DELETE( pMember );
				}
			}
			SendCreateGuild( info, nSize, idGuild, szGuild );
			g_dpDatabaseClient.SendCreateGuild( info, nSize, idGuild, szGuild );
		}
		else
		{
			SAFE_DELETE( pMember );
			g_GuildMng.RemoveGuild( idGuild );
		}
	}
	else
	{
		SAFE_DELETE( pGuild );
	}
//	int i = 0;
//for( i = 0; i < cb; i++ )
//		g_DPCacheSrvr.SendGuild( pGuild, apPlayer[i] );
}

void CDPCoreSrvr::OnGuildChat( CAr & ar, DPID, DPID, DPID, u_long )
{
static	char	lpSnoopString[2048];

	u_long idPlayer;
#ifdef __YDIALOGBOX_COLOR0309
	OBJID objid;
	ar >> objid;
#endif // __YDIALOGBOX_COLOR0309
	ar >> idPlayer;
	char sChat[1024]	= { 0, };

	CMclAutoLock	Lock( g_PlayerMng.m_AddRemoveLock );
	CMclAutoLock	Lock2( g_GuildMng.m_AddRemoveLock );

	CPlayer* pPlayer	= g_PlayerMng.GetPlayer( idPlayer );
	if( pPlayer )
	{
		CGuild* pGuild	= g_GuildMng.GetGuild( pPlayer->m_idGuild );
		if( pGuild && pGuild->IsMember( pPlayer->uKey ) )
		{
			ar.ReadString( sChat );

			CGuildMember* pMember;
			CPlayer* pPlayertmp;
			for( map<u_long, CGuildMember*>::iterator i = pGuild->m_mapPMember.begin();
				i != pGuild->m_mapPMember.end(); ++i )
			{
				pMember		= i->second;
				pPlayertmp	= g_PlayerMng.GetPlayer( pMember->m_idPlayer );
				if( pPlayertmp )
				{
#ifdef __YDIALOGBOX_COLOR0309
					g_DPCacheSrvr.SendGuildChat( pPlayer->lpszPlayer, sChat, pPlayertmp, objid );
#else // __YDIALOGBOX_COLOR0309
					g_DPCacheSrvr.SendGuildChat( pPlayer->lpszPlayer, sChat, pPlayertmp );
#endif // __YDIALOGBOX_COLOR0309

#ifdef __J0601
					if( pPlayertmp->m_idSnoop > 0 )
					{
						CPlayer* pSnoop		= g_PlayerMng.GetPlayer( pPlayertmp->m_idSnoop );
						if( pSnoop )
						{
							sprintf( lpSnoopString, "[g][%s-%s] %s", pPlayer->lpszPlayer, pPlayertmp->lpszPlayer, sChat );
							g_DPCacheSrvr.SendSnoop( lpSnoopString, pSnoop );
						}
					}
#endif	// __J0601
				}
			}
#ifdef __J0601
			if( pGuild->m_bLog )
				g_dpDatabaseClient.SendSnoopGuild( pGuild->m_idGuild, idPlayer, sChat );
#endif	// __J0601
		}
	}
}

void CDPCoreSrvr::SendGuildAuthority( u_long uGuildId, DWORD dwAuthority[] )
{
	//SendGuildAuthority
	BEFORESENDDUAL( ar, PACKETTYPE_GUILD_AUTHORITY, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << uGuildId;
	
	ar.Write( dwAuthority, sizeof(DWORD) * MAX_GM_LEVEL );

	SEND( ar, this, DPID_ALLPLAYERS );
}

void CDPCoreSrvr::SendGuildPenya( u_long uGuildId, DWORD dwType, DWORD dwPenya )
{
	BEFORESENDDUAL( ar, PACKETTYPE_GUILD_PENYA, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << uGuildId;
	ar << dwType << dwPenya;	
	SEND( ar, this, DPID_ALLPLAYERS );
}

#ifdef __J0524
void CDPCoreSrvr::SendGuildSetName( u_long idGuild, const char* lpszGuild, u_long idPlayer, BYTE nId, BYTE nError )
#else	// __J0524
void CDPCoreSrvr::SendGuildSetName( u_long idGuild, const char* lpszGuild )
#endif	// __J0524
{
	BEFORESENDDUAL( ar, PACKETTYPE_GUILD_SETNAME, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << idGuild;
	ar.WriteString( lpszGuild );
#ifdef __J0524
	ar << idPlayer << nId << nError;
#endif	// __J0524
	SEND( ar, this, DPID_ALLPLAYERS );
}

//void CDPCoreSrvr::SendCreateGuild( u_long idPlayer, u_long idGuild, const char* szGuild )
void CDPCoreSrvr::SendCreateGuild( GUILD_MEMBER_INFO* info, int nSize, u_long idGuild, const char* szGuild )
{
	BEFORESENDDUAL( ar, PACKETTYPE_CREATE_GUILD, DPID_UNKNOWN, DPID_UNKNOWN );
//	ar << idPlayer << idGuild;
	ar << nSize;
	ar.Write( info, sizeof(GUILD_MEMBER_INFO)*nSize );
	ar << idGuild;
	ar.WriteString( szGuild );
	SEND( ar, this, DPID_ALLPLAYERS );
}

void CDPCoreSrvr::SendDestroyGuild( u_long idGuild )
{
	BEFORESENDDUAL( ar, PACKETTYPE_DESTROY_GUILD, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << idGuild;
	SEND( ar, this, DPID_ALLPLAYERS );
}

//void CDPCoreSrvr::SendAddGuildMember( u_long idPlayer, u_long idGuild )
void CDPCoreSrvr::SendAddGuildMember( const GUILD_MEMBER_INFO & info, u_long idGuild )
{
	BEFORESENDDUAL( ar, PACKETTYPE_ADD_GUILD_MEMBER, DPID_UNKNOWN, DPID_UNKNOWN );
//	ar << idPlayer << idGuild;
	ar.Write( &info, sizeof(GUILD_MEMBER_INFO) );
	ar << idGuild;
	SEND( ar, this, DPID_ALLPLAYERS );
}

void CDPCoreSrvr::SendRemoveGuildMember( u_long idPlayer, u_long idGuild )
{
	BEFORESENDDUAL( ar, PACKETTYPE_REMOVE_GUILD_MEMBER, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << idPlayer << idGuild;
	SEND( ar, this, DPID_ALLPLAYERS );
}

void CDPCoreSrvr::SendGuildMemberLv( u_long idPlayer, int nMemberLv, u_long idGuild )
{
	BEFORESENDDUAL( ar, PACKETTYPE_GUILD_MEMBER_LEVEL, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << idPlayer << nMemberLv << idGuild;
	SEND( ar, this, DPID_ALLPLAYERS );
}

#ifdef __ADDNEWGUILD
void CDPCoreSrvr::SendGuildClass( u_long idPlayer, int nClass, u_long idGuild )
{
	BEFORESENDDUAL( ar, PACKETTYPE_GUILD_CLASS, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << idPlayer << nClass << idGuild;
	SEND( ar, this, DPID_ALLPLAYERS );
}

void CDPCoreSrvr::SendGuildNickName( u_long idPlayer, LPCTSTR strNickName, u_long idGuild )
{
	BEFORESENDDUAL( ar, PACKETTYPE_GUILD_NICKNAME, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << idPlayer << idGuild;
	ar.WriteString( strNickName );
	SEND( ar, this, DPID_ALLPLAYERS );
}

void CDPCoreSrvr::SendGuildMemberLogOut( u_long idGuild, u_long idPlayer )
{
	BEFORESENDDUAL( ar, PACKETTYPE_GUILD_MEMBERLOGOUT, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << idGuild << idPlayer;
	SEND( ar, this, DPID_ALLPLAYERS );	
}
#endif // __ADDNEWGUILD

#ifdef __GUILDWAR
void CDPCoreSrvr::SendAcptWar( u_long idWar, u_long idDecl, u_long idAcpt )
{
	BEFORESENDDUAL( ar, PACKETTYPE_ACPT_GUILD_WAR, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << idWar << idDecl << idAcpt;
	SEND( ar, this, DPID_ALLPLAYERS );
}

void CDPCoreSrvr::SendWarDead( u_long idWar, BOOL bDecl )
{
	BEFORESENDDUAL( ar, PACKETTYPE_WAR_DEAD, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << idWar << bDecl;
	SEND( ar, this, DPID_ALLPLAYERS );
}

void CDPCoreSrvr::SendWarEnd( u_long idWar, int nWptDecl, int nWptAcpt, int nType )
{
	BEFORESENDDUAL( ar, PACKETTYPE_WAR_END, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << idWar << nWptDecl << nWptAcpt << nType;
	SEND( ar, this, DPID_ALLPLAYERS );
}

void CDPCoreSrvr::SendSurrender( u_long idWar, u_long idPlayer, BOOL bDecl )
{
	BEFORESENDDUAL( ar, PACKETTYPE_SURRENDER, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << idWar << idPlayer << bDecl;
	SEND( ar, this, DPID_ALLPLAYERS );
}

void CDPCoreSrvr::OnWarDead( CAr & ar, DPID, DPID, DPID, u_long )
{
	u_long idPlayer;
	ar >> idPlayer;

	CMclAutoLock	Lock( g_PlayerMng.m_AddRemoveLock );
	CMclAutoLock	Lock2( g_GuildMng.m_AddRemoveLock );
	
	CPlayer* pPlayer	= g_PlayerMng.GetPlayer( idPlayer );
	if( !pPlayer )
		return;
	
	CGuildWar* pWar	= g_GuildWarMng.GetWar( pPlayer->m_idWar );
	if( !pWar )
		return;

	CGuild* pDecl	= g_GuildMng.GetGuild( pWar->m_Decl.idGuild );
	CGuild* pAcpt	= g_GuildMng.GetGuild( pWar->m_Acpt.idGuild );
	if( !pDecl || !pAcpt )
		return;

	BOOL bDecl	= pWar->IsDecl( pPlayer->m_idGuild );
	if( pDecl->IsMaster( pPlayer->uKey ) || pAcpt->IsMaster( pPlayer->uKey ) )
	{
		g_GuildWarMng.Result( pWar, pDecl, pAcpt, (int)bDecl/*nType*/ );
	}
	else
	{
		if( bDecl )
		{
			pWar->m_Decl.nDead++;
			g_dpDatabaseClient.SendWarDead( pWar->m_idWar, pDecl->m_idGuild );	// trans
		}
		else
		{
			pWar->m_Acpt.nDead++;
			g_dpDatabaseClient.SendWarDead( pWar->m_idWar, pAcpt->m_idGuild );	// trans
		}

		SendWarDead( pWar->m_idWar, bDecl );	// worldserver
		map<u_long, CGuildMember*>::iterator i;
		for(  i = pDecl->m_mapPMember.begin();
			i != pDecl->m_mapPMember.end(); ++i )
		{
			CPlayer* pPlayertmp	= g_PlayerMng.GetPlayer( i->second->m_idPlayer );
			if( pPlayertmp )
				g_DPCacheSrvr.SendWarDead( pWar->m_idWar, pPlayer->lpszPlayer, bDecl, pPlayertmp );
		}
		for( i	= pAcpt->m_mapPMember.begin(); i != pAcpt->m_mapPMember.end(); ++i )
		{
			CPlayer* pPlayertmp	= g_PlayerMng.GetPlayer( i->second->m_idPlayer );
			if( pPlayertmp )
				g_DPCacheSrvr.SendWarDead( pWar->m_idWar, pPlayer->lpszPlayer, bDecl, pPlayertmp );
		}
	}
}

void CDPCoreSrvr::OnWarMasterAbsent( CAr & ar, DPID, DPID, DPID, u_long )
{
	u_long idWar;
	BOOL bDecl;
	ar >> idWar >> bDecl;
	
	CMclAutoLock	Lock( g_GuildMng.m_AddRemoveLock );
	CGuildWar* pWar	= g_GuildWarMng.GetWar( idWar );
	if( pWar )
	{
		if( bDecl )
		{
			pWar->m_Decl.nAbsent++;
			g_dpDatabaseClient.SendWarMasterAbsent( idWar, pWar->m_Decl.idGuild );
		}
		else
		{
			pWar->m_Acpt.nAbsent++;
			g_dpDatabaseClient.SendWarMasterAbsent( idWar, pWar->m_Acpt.idGuild );
		}
//		SendWarMasterAbsent( idWar, bDecl );
	}
}

void CDPCoreSrvr::OnWarTimeout( CAr & ar, DPID, DPID, DPID, u_long )
{
	u_long idWar;
	ar >> idWar;

	TRACE( "OnWarTimeout, %d\n", idWar );

	CMclAutoLock	Lock( g_PlayerMng.m_AddRemoveLock );
	CMclAutoLock	Lock2( g_GuildMng.m_AddRemoveLock );

	CGuildWar* pWar	= g_GuildWarMng.GetWar( idWar );
	if( !pWar )
		return;

	CGuild* pDecl	= g_GuildMng.GetGuild( pWar->m_Decl.idGuild );
	CGuild* pAcpt	= g_GuildMng.GetGuild( pWar->m_Acpt.idGuild );
	if( !pDecl || !pAcpt )
		return;

//	if( pWar )
	{
		if( pWar->m_Decl.nAbsent > pWar->m_Acpt.nAbsent )
		{
			g_GuildWarMng.Result( pWar, pDecl, pAcpt, WR_ACPT_AB );
//			g_GuildWarMng.Result( pWar, pDecl, pAcpt, WR_ACPT_GN );
		}
		else if( pWar->m_Decl.nAbsent < pWar->m_Acpt.nAbsent )
		{
			g_GuildWarMng.Result( pWar, pDecl, pAcpt, WR_DECL_AB );
//			g_GuildWarMng.Result( pWar, pDecl, pAcpt, WR_DECL_GN );
		}
		else
		{
			if( pWar->m_Decl.nDead > pWar->m_Acpt.nDead )
			{
				g_GuildWarMng.Result( pWar, pDecl, pAcpt, WR_ACPT_DD );
//				g_GuildWarMng.Result( pWar, pDecl, pAcpt, WR_ACPT_GN );
			}
			else if( pWar->m_Decl.nDead < pWar->m_Acpt.nDead )
			{
				g_GuildWarMng.Result( pWar, pDecl, pAcpt, WR_DECL_DD );
//				g_GuildWarMng.Result( pWar, pDecl, pAcpt, WR_DECL_GN );
			}
			else
			{
				g_GuildWarMng.Result( pWar, pDecl, pAcpt, WR_DRAW );
			}
		}
	}
}

void CDPCoreSrvr::SendWarMasterAbsent( u_long idWar, BOOL bDecl )
{
	BEFORESENDDUAL( ar, PACKETTYPE_WAR_MASTER_ABSENT, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << idWar << bDecl;
	SEND( ar, this, DPID_ALLPLAYERS );
}
#endif	// __GUILDWAR
#endif	// __NEWGUILD

void CDPCoreSrvr::SendSetFriendState( u_long uidPlayer, DWORD dwState )
{
	BEFORESENDDUAL( ar, PACKETTYPE_SETFRIENDSTATE, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << uidPlayer << dwState;
	SEND( ar, this, DPID_ALLPLAYERS );
}

#ifdef __S1008_BUG_MESSENGER
void CDPCoreSrvr::SendFriendInterceptState( u_long uIdPlayer, u_long uIdFriend )
{
	BEFORESENDDUAL( ar, PACKETTYPE_FRIENDINTERCEPTSTATE, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << uIdPlayer << uIdFriend;
	SEND( ar , this, DPID_ALLPLAYERS );
}
#endif // __S1008_BUG_MESSENGER

void CDPCoreSrvr::SendChangeLeader( u_long uPartyId, u_long uidChangeLeader )
{
	BEFORESENDDUAL( ar, PACKETTYPE_PARTYCHANGELEADER, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << uPartyId << uidChangeLeader;
	SEND( ar, this, DPID_ALLPLAYERS );
}

#ifdef __J0103
void CDPCoreSrvr::OnScriptTransPxp( CAr & ar, DPID, DPID, DPID, u_long )
{

}

void CDPCoreSrvr::OnScriptTransPenya( CAr & ar, DPID, DPID, DPID, u_long )
{

}
#endif	// __J0103

void CDPCoreSrvr::OnMessengerPresence( CAr & ar, DPID idFrom, DPID, DPID, u_long uBufSize )
{
	if( !m_apServer.GetAt( idFrom ) || uBufSize > 64 ) return;
	u_long uidPlayer = 0;
	DWORD state = FRS_ONLINE, auth = 0, handoff = 0;
    int level = 0, job = -1;
    __int64 session = 0;
	ar >> uidPlayer >> state >> level >> job >> auth >> session >> handoff;
	if( ar.IsOverrun() || ar.GetRemaining() != 0 || level < 1 || level > 200 ||
        job < 0 || job > 255 || ( state != FRS_ONLINE && state != FRS_AUTOABSENT && state != FRS_MOVE &&
		  state != FRS_VENDING && state != FRS_UPGRADING && state != FRS_LEVELING &&
		  state != FRS_DIE && state != FRS_TRADING && state != FRS_FLYING ) ) return;
	CMclAutoLock Lock( g_PlayerMng.m_AddRemoveLock );
	CPlayer* pPlayer = MessengerActor(uidPlayer,auth,session,handoff,idFrom);
	if( !pPlayer ) return;
	pPlayer->m_nWorldLevel = level;
    pPlayer->m_nWorldJob = job;
    pPlayer->SetWorldPresence( state );
}

void CDPCoreSrvr::OnAddFriendNameReqest( CAr & ar, DPID, DPID, DPID, u_long )
{
	u_long uLeader, uMember;
	LONG nLeaderJob;
	BYTE nLeaderSex;
	char szLeaderName[64] = {0,};
	char szMemberName[64] = {0,};
	ar >> uLeader >> uMember;
	ar >> nLeaderJob >> nLeaderSex;
	ar.ReadString( szLeaderName );
	ar.ReadString( szMemberName );

	CMclAutoLock	Lock( g_PlayerMng.m_AddRemoveLock );

	CPlayer* pLeader = g_PlayerMng.GetPlayer( uLeader );
	CPlayer* pMember = g_PlayerMng.GetPlayer( uMember );
	if( pLeader && pMember )
	{
		// 물어봄 친구등록을 할껀지
		g_DPCacheSrvr.SendAddFriend( uLeader, uMember, nLeaderJob, nLeaderSex, szLeaderName, pMember );
	}
	else
	{
		// 접속되어 있지 않습니다.
		if( pLeader )
			g_DPCacheSrvr.SendAddFriendNotFound( szMemberName, pLeader );
	}
}

void CDPCoreSrvr::OnBlock( CAr & ar, DPID, DPID, DPID, u_long )
{
	BYTE nGu;
	u_long uidPlayerTo, uidPlayerFrom;
	char szNameTo[32] = {0,};
	ar >> nGu;
	ar >> uidPlayerTo >> uidPlayerFrom;
	ar.ReadString( szNameTo );

	CMclAutoLock	Lock( g_PlayerMng.m_AddRemoveLock );
	
	CPlayer* pTo = g_PlayerMng.GetPlayer( uidPlayerFrom );
	if( pTo )
	{
		g_DPCacheSrvr.SendBlock( nGu, szNameTo, pTo );
	}
}

#ifdef __S0420
void CDPCoreSrvr::OnReNewEvent( CAr & ar, DPID, DPID, DPID, u_long )
{
	u_long uIdPlayer;
	int nRealItemIndex, nRealItemCount;
	ar >> uIdPlayer;
	ar >> nRealItemIndex;
	ar >> nRealItemCount;
	CTime tCurr	= CTime::GetCurrentTime();
//	CString	strTime	= tCurr.Format( "%Y%m%d" );
	BOOL bEevent = FALSE;

	if( m_aReNewEventItem[ nRealItemIndex ].nSendRealitemCount[ nRealItemCount ] < m_aReNewEventItem[ nRealItemIndex ].nRealitemCount[ nRealItemCount ] )
	{
		CFile Filebuf;
		TCHAR strWrite[64] = {0,};
		Filebuf.Open( "complete.txt", CFile::modeWrite | CFile::shareDenyWrite );
		Filebuf.SeekToEnd();
		sprintf( strWrite, "\r\n%s %d %d %s", m_aReNewEventItem[ nRealItemIndex ].strTime, nRealItemIndex, nRealItemCount, tCurr.Format("%H%M%S") );
		Filebuf.Write( strWrite, strlen( strWrite ) );
		Filebuf.Close();
		++m_aReNewEventItem[ nRealItemIndex ].nSendRealitemCount[ nRealItemCount ];
		bEevent = TRUE;				
	}
	
/*	if( 0 == strTime.Compare( m_aReNewEventTime[i].strTime ) )
		{
			if( m_aReNewEventTime[ i ].nRealitemCount[ nRealItemIndex ] < m_aReNewEventTime[ i ].nRealitem[ nRealItemIndex ] )
			{
				CFile Filebuf;
				TCHAR strWrite[64] = {0,};
				Filebuf.Open( "complete.txt", CFile::modeWrite | CFile::shareDenyWrite );
				Filebuf.SeekToEnd();
				sprintf( strWrite, "\r\n%s %d %d %s", strTime, i, nRealItemIndex, tCurr.Format("%H%M%S") );
				Filebuf.Write( strWrite, strlen( strWrite ) );
				Filebuf.Close();
				++m_aReNewEventTime[ i ].nRealitemCount[ nRealItemIndex ];
				bEevent = TRUE;				
				break;
			}
		}
	}

*/	{	
		BEFORESENDDUAL( ar, PACKETTYPE_RENEWEVNET, DPID_UNKNOWN, DPID_UNKNOWN );
		ar << bEevent << uIdPlayer << nRealItemIndex << nRealItemCount;
		SEND( ar, this, DPID_ALLPLAYERS );
	}
}
#endif // __S4020

#ifdef __NEWGUILD

void CDPCoreSrvr::SendAddVoteResult( VOTE_INSERTED_INFO& info )
{
	BEFORESENDDUAL( ar, PACKETTYPE_CW_ADDVOTERESULT, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << info;
	SEND( ar, this, DPID_ALLPLAYERS );
}

void CDPCoreSrvr::SendAddRemoveVote( u_long idGuild, u_long idVote )		
{
	BEFORESENDDUAL( ar, PACKETTYPE_CW_MODIFYVOTE, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << idGuild;
	ar << idVote;
	ar << REMOVE_VOTE;
	ar << (BYTE)0;
	SEND( ar, this, DPID_ALLPLAYERS );
}

void CDPCoreSrvr::SendAddCloseVote( u_long idGuild, u_long idVote )		
{
	BEFORESENDDUAL( ar, PACKETTYPE_CW_MODIFYVOTE, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << idGuild;
	ar << idVote;
	ar << CLOSE_VOTE;
	ar << (BYTE)0;
	SEND( ar, this, DPID_ALLPLAYERS );
}

void CDPCoreSrvr::SendAddCastVote( u_long idGuild, u_long idVote, BYTE cbSelection )
{
	BEFORESENDDUAL( ar, PACKETTYPE_CW_MODIFYVOTE, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << idGuild;
	ar << idVote;
	ar << CAST_VOTE;
	ar << (BYTE)cbSelection;
	SEND( ar, this, DPID_ALLPLAYERS );
}

// 길드로고 변경 
void CDPCoreSrvr::OnGuildLogo( CAr & ar, DPID, DPID, DPID, u_long )
{
	CMclAutoLock	Lock( g_PlayerMng.m_AddRemoveLock );
	CMclAutoLock	Lock2( g_GuildMng.m_AddRemoveLock );

	u_long idGuild, idPlayer;
	DWORD dwLogo;

	ar >> idGuild >> idPlayer;
	ar >> dwLogo;
	
	CGuild* pGuild = g_GuildMng.GetGuild( idGuild );
	if( pGuild == NULL )
		return;

	if( pGuild->m_nLevel < 2 )						// 2미만?
		return;

	if( pGuild->IsMaster( idPlayer ) == FALSE )		// 길마?
		return;

#ifdef __GUILDWAR
	if( pGuild->GetWar() )
	{
		CPlayer* pPlayer	= g_PlayerMng.GetPlayer( idPlayer );
		if( pPlayer )
			g_DPCacheSrvr.SendDefinedText( TID_GAME_GUILDWARNOLOGO, pPlayer->dpidCache, pPlayer->dpidUser, "" );
		return;
	}
#endif	// __GUILDWAR

	if( pGuild->SetLogo( dwLogo ) == FALSE )
		return;

	g_dpDatabaseClient.SendGuildLogo( idGuild, dwLogo );

	{
		BEFORESENDDUAL( ar, PACKETTYPE_CW_GUILDLOGO, DPID_UNKNOWN, DPID_UNKNOWN );
		ar << idGuild << dwLogo;
		SEND( ar, this, DPID_ALLPLAYERS );
	}
}

// 길드공헌도
void CDPCoreSrvr::OnGuildContribution( CAr & ar, DPID, DPID, DPID, u_long )
{
	CMclAutoLock	Lock( g_PlayerMng.m_AddRemoveLock );
	CMclAutoLock	Lock2( g_GuildMng.m_AddRemoveLock );

	ULONG uServerID;
	CONTRIBUTION_CHANGED_INFO info;

	ar >> uServerID;
	ar >> info;

	CGuild* pGuild = g_GuildMng.GetGuild( info.idGuild );
	if( pGuild == NULL )
		return;

	if( pGuild->m_szGuild[0] == '\0' )	// 이름이 없으면 공헌할 수 없다.
		return;
	
	pGuild->SetContribution( info );

	{
		BEFORESENDDUAL( ar, PACKETTYPE_CW_GUILDCONTRIBUTION, DPID_UNKNOWN, DPID_UNKNOWN );
		ar << uServerID;
		ar << info;
		SEND( ar, this, DPID_ALLPLAYERS );
	}
}

// 길드 공지사항 변경 
void CDPCoreSrvr::OnGuildNotice( CAr & ar, DPID, DPID, DPID, u_long )
{
	CMclAutoLock	Lock( g_PlayerMng.m_AddRemoveLock );
	CMclAutoLock	Lock2( g_GuildMng.m_AddRemoveLock );

	u_long idGuild, idPlayer;
	char szNotice[MAX_BYTE_NOTICE];
	ar >> idGuild >> idPlayer;
	ar.ReadString(szNotice);
	
	g_dpDatabaseClient.SendGuildNotice( idGuild, szNotice );

	{
		BEFORESENDDUAL( ar, PACKETTYPE_CW_GUILDNOTICE, DPID_UNKNOWN, DPID_UNKNOWN );
		ar << idGuild;
		ar.WriteString(szNotice);
		SEND( ar, this, DPID_ALLPLAYERS );
	}
}

void CDPCoreSrvr::OnGuildRealPenya( CAr & ar, DPID, DPID, DPID, u_long )
{
	u_long idGuild;
	int nGoldGuild;
	ar >> idGuild >> nGoldGuild;


	CMclAutoLock	Lock( g_PlayerMng.m_AddRemoveLock );
	CMclAutoLock	Lock2( g_GuildMng.m_AddRemoveLock );

	CGuild* pGuild = g_GuildMng.GetGuild( idGuild );
	if( pGuild )
	{
		pGuild->m_nGoldGuild = nGoldGuild;
	}
	
	{
		BEFORESENDDUAL( ar, PACKETTYPE_GUILD_DB_REALPENYA, DPID_UNKNOWN, DPID_UNKNOWN );
		ar << idGuild << nGoldGuild;
		SEND( ar, this, DPID_ALLPLAYERS );
	}
}

void CDPCoreSrvr::OnChangeGuildJobLevel( CAr & ar, DPID, DPID, DPID, u_long )
{
	u_long uidGuild, uidPlayer;
	LONG nJob, nLevel;
	ar >> uidGuild >> uidPlayer >> nJob >> nLevel;
	
	CMclAutoLock	Lock( g_PlayerMng.m_AddRemoveLock );
	CMclAutoLock	Lock2( g_GuildMng.m_AddRemoveLock );
	
	CGuild* pGuild = g_GuildMng.GetGuild( uidGuild );
	if( pGuild && pGuild->IsMember( uidPlayer ) )
	{
		CGuildMember* pGuildMember = pGuild->GetMember( uidPlayer );
		if( pGuildMember )
		{
			pGuildMember->m_nJob = nJob;
			pGuildMember->m_nLevel = nLevel;

			BEFORESENDDUAL( ar, PACKETTYPE_CHANGEGUILDJOBLEVEL, DPID_UNKNOWN, DPID_UNKNOWN );
			ar << uidGuild << uidPlayer << nJob << nLevel;
			SEND( ar, this, DPID_ALLPLAYERS );
		}
	}
}
#endif // __NEWGUILD

#ifdef __INSTANCE_DUNGEON
void CDPCoreSrvr::OnRuneq( CAr & ar, DPID, DPID, DPID, u_long )
{
	DWORD dwWorldId, dwAddId;
	ar >> dwWorldId >> dwAddId;

	if( dwAddId == 0xffffffff )
	{
		m_ideq++;
		dwAddId		= dwWorldId * 1000 + m_ideq;

		m_apServer.m_AddRemoveLock.Enter();	// lock1

		DPID dpid	= GetWorldSrvrDPID( EQ_KEY );
//		ASSERT( dpid != DPID_UNKNOWN );
		if( dpid == DPID_UNKNOWN )
		{
			// send error
			m_apServer.m_AddRemoveLock.Leave();	// unlock1
			return;
		}
		CServerDesc* pServer	= m_apServer.GetAt( dpid );
//		ASSERT( pServer );
		if( !pServer )
		{
			// send error
			m_apServer.m_AddRemoveLock.Leave();	// unlock1
			return;
		}
		CJurisdiction* pSrc		= pServer->GetJurisdiction( dwWorldId );
		CJurisdiction* pReplica		= new CJurisdiction( pSrc, dwAddId );
		pServer->m_lspJurisdiction.push_back( pReplica );

		m_apServer.m_AddRemoveLock.Leave();	// unlock1

		CMclAutoLock	Lock( g_DPCacheSrvr.m_apServer.m_AddRemoveLock );	// lock2
		if( !g_DPCacheSrvr.SendRuneq( dwWorldId, dwAddId, DPID_UNKNOWN ) )
			SendRuneq( dwWorldId, dwAddId, dpid );
	}
	else
	{
		// send
	}
}

void CDPCoreSrvr::SendRuneq( DWORD dwWorldId, DWORD dwAddId, DPID dpid )
{
	BEFORESENDDUAL( ar, PACKETTYPE_RUNEQ, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << dwWorldId << dwAddId;
	SEND( ar, this, dpid );
}
#endif	// __INSTANCE_DUNGEON

#ifdef __NPP_050308 

void CDPCoreSrvr::UpdateWantedList()
{
    SendCWWantedList();
}

// 현상금을 누적 요청
void CDPCoreSrvr::OnWCWantedGold( CAr & ar, DPID, DPID, DPID, u_long )
{
	u_long	idPlayer;
	int		nGold;
	char    szPlayer[64];
	char    szMsg[WANTED_MSG_MAX + 1];
    char    szPoster[MAX_PLAYER]={0};

    if(!ar.ReadString(szPlayer,sizeof(szPlayer)))return;
    ar>>idPlayer>>nGold;
    if(!ar.ReadString(szMsg,sizeof(szMsg)) ||
       !ar.ReadString(szPoster,sizeof(szPoster)))return;
    if(ar.IsOverrun() || ar.GetRemaining()!=0 || !idPlayer || idPlayer==NULL_ID ||
       !szPlayer[0] || !szMsg[0] || !szPoster[0] ||
       nGold<MIN_INPUT_REWARD || nGold>MAX_INPUT_REWARD)return;

	CWantedList& wantedList = CWantedList::GetInstance();
    wantedList.SetEntry(idPlayer,szPlayer,nGold,szMsg);
    UpdateWantedList();
    char amount[64];
    sprintf_s(amount,sizeof(amount),"%d",nGold);
    CString formatted=GetNumberFormatEx(amount);
    CString notice;
    notice.Format("[Bounty] %s placed %s bounty for %s. Good luck all!",
        szPoster,(LPCTSTR)formatted,szPlayer);
    g_DPCacheSrvr.SendSystem((LPCTSTR)notice);
    WriteLog("BOUNTY_POST_V1 target=%lu amount=%d",(unsigned long)idPlayer,nGold);
}

// 코어서버에 (현상금얻기 & 현상금 clear) 요청  
void CDPCoreSrvr::OnWCWantedReward( CAr & ar, DPID dpid, DPID, DPID, u_long )
{
	u_long	idPlayer, idAttacker;
	DWORD	dwWorldID;		// 월드아이디 
	D3DXVECTOR3 vPos;		// 아이템을 떨굴 위치  
    char szAttacker[MAX_PLAYER]={0};
	char szReward[64]={0};

	ar >> idPlayer >> idAttacker >> dwWorldID >> vPos;
    if(!ar.ReadString(szAttacker,sizeof(szAttacker)) || ar.IsOverrun() ||
       ar.GetRemaining()!=0 || !szAttacker[0] || !idPlayer ||
       idPlayer==NULL_ID || !idAttacker || idAttacker==NULL_ID)return;

	CWantedList& wantedList = CWantedList::GetInstance();
	BOOL bUpdatable;
	__int64 nGold = wantedList.GetReward( idPlayer, szReward, bUpdatable );
	
	if( nGold > 0 )
	{
		BEFORESENDDUAL( out, PACKETTYPE_CW_WANTED_REWARD, DPID_UNKNOWN, DPID_UNKNOWN );
		out << idPlayer << idAttacker << nGold << dwWorldID << vPos;
		SEND( out, this, dpid );		

        char szGold[64];
        sprintf_s(szGold,sizeof(szGold),"%I64d",nGold);
        CString strGold=GetNumberFormatEx(szGold);
        CString notice;
        notice.Format("[Bounty] %s killed %s for %s. Congratulations!",
            szAttacker,szReward,(LPCTSTR)strGold);
        g_DPCacheSrvr.SendSystem((LPCTSTR)notice);

        UpdateWantedList();
        WriteLog("BOUNTY_REWARD_V1 target=%lu hunter=%lu amount=%I64d",(unsigned long)idPlayer,(unsigned long)idAttacker,nGold);
	}
}

// 현상금 리스트를 월드서버들에 보낸다.
void CDPCoreSrvr::SendCWWantedList( DPID dpid )
{
	BEFORESENDDUAL( ar, PACKETTYPE_CW_WANTED_LIST, DPID_UNKNOWN, DPID_UNKNOWN );
	
	CWantedList& wantedList = CWantedList::GetInstance();
	wantedList.Write( ar );

	SEND( ar, this, dpid );		
}

void CDPCoreSrvr::OnSetPartyDuel( CAr & ar, DPID, DPID, DPID, u_long )
{
	u_long idParty1, idParty2;
	BOOL bDuel;
	ar >> idParty1 >> idParty2 >> bDuel;
	
	CMclAutoLock	Lock( g_PartyMng.m_AddRemoveLock );

	CParty* pParty	= g_PartyMng.GetParty( idParty1 );
	if( pParty )
		pParty->m_idDuelParty	= ( bDuel? idParty2: 0 );
	pParty	= g_PartyMng.GetParty( idParty2 );
	if( pParty )
		pParty->m_idDuelParty	= ( bDuel? idParty1: 0 );
}

#endif //__NPP_050308 

#ifdef __J0519
void CDPCoreSrvr::SendSetPlayerName( u_long idPlayer, const char* lpszPlayer, DWORD dwObjId, BOOL f )
{
	BEFORESENDDUAL( ar, PACKETTYPE_QUERYSETPLAYERNAME, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << idPlayer;
	ar.WriteString( lpszPlayer );
	ar << dwObjId << f;
	SEND( ar, this, DPID_ALLPLAYERS );
}
#endif	// __J0519

#ifdef __J0524
void CDPCoreSrvr::OnQuerySetGuildName( CAr &, DPID, DPID, DPID, u_long )
{
    // Optional guild rename is deliberately excluded from this QA candidate.
    // Keep initial guild creation/naming on the existing Cache route.
    // Do not consume an item or publish a non-durable guild name here.
    return;
}

#endif	// __J0524


#ifdef __J0601
void CDPCoreSrvr::OnSetSnoop(CAr& ar,DPID source,DPID,DPID,u_long)
{
    u_long targetId,actorId; BOOL release; DWORD auth,handoff; __int64 session;
    ar >> targetId >> actorId >> release >> auth >> session >> handoff;
    if(ar.IsOverrun() || ar.GetRemaining()!=0 || (release!=FALSE && release!=TRUE)) return;

    CMclAutoLock players(g_PlayerMng.m_AddRemoveLock);
#ifdef __INSTANCE_DUNGEON
    CMclAutoLock worlds(m_apServer.m_AddRemoveLock);
#else
    CMclAutoLock worlds(m_AccessLock);
#endif

    CPlayer* actor=GMActor(this,actorId,auth,session,handoff,source);
    if(!actor) return;
    CPlayer* target=g_PlayerMng.GetPlayer(targetId);
    if(!HasCommandSession(target) || !m_apServer.GetAt(target->m_commandRoute.owner)) {
        GMInfoText(actor,target?"ERROR: player is offline.":"ERROR: player was not found."); return;
    }
    target->m_idSnoop=release?0:actorId;
    SendSetSnoop(targetId,actorId,release);
    GMInfoText(actor,release?"Snoop disable requested.":"Snoop enable requested.");
}

void CDPCoreSrvr::OnChat( CAr & ar, DPID, DPID, DPID, u_long )
{
	static	char lpSnoopString[2048];

	u_long idPlayer1, idPlayer2;
	char lpszChat[1024]		= {  0, };
	
	ar >> idPlayer1 >> idPlayer2;
	ar.ReadString( lpszChat );

	CMclAutoLock	Lock( g_PlayerMng.m_AddRemoveLock );
	CPlayer* pPlayer1	= g_PlayerMng.GetPlayer( idPlayer1 );
	CPlayer* pPlayer2	= g_PlayerMng.GetPlayer( idPlayer2 );
	if( pPlayer1 && pPlayer2 && pPlayer2->m_idSnoop > 0 )
	{
		CPlayer* pSnoop	= g_PlayerMng.GetPlayer( pPlayer2->m_idSnoop );
		if( pSnoop )
		{
			sprintf( lpSnoopString, "[c][%s->%s] %s", pPlayer1->lpszPlayer, pPlayer2->lpszPlayer, lpszChat );
			g_DPCacheSrvr.SendSnoop( lpSnoopString, pSnoop );
		}
	}
}

void CDPCoreSrvr::SendSetSnoop(u_long targetId,u_long actorId,BOOL release)
{
    CPlayer* target=g_PlayerMng.GetPlayer(targetId);
    if(!HasCommandSession(target) || !m_apServer.GetAt(target->m_commandRoute.owner)) return;
    BEFORESENDDUAL(out,PACKETTYPE_SETSNOOP,DPID_UNKNOWN,target->dpidUser);
    out << targetId << actorId << release << target->m_commandRoute.authKey
        << target->m_commandRoute.session << (target->m_commandRoute.revision-1);
    SEND(out,this,target->m_commandRoute.owner);
}

void CDPCoreSrvr::OnSetSnoopGuild(CAr& ar,DPID source,DPID,DPID,u_long)
{
    u_long guildId,actorId; BOOL release; DWORD auth,handoff; __int64 session;
    ar >> guildId >> release >> actorId >> auth >> session >> handoff;
    if(ar.IsOverrun() || ar.GetRemaining()!=0 || (release!=FALSE && release!=TRUE)) return;

    CMclAutoLock players(g_PlayerMng.m_AddRemoveLock);
#ifdef __INSTANCE_DUNGEON
    CMclAutoLock worlds(m_apServer.m_AddRemoveLock);
#else
    CMclAutoLock worlds(m_AccessLock);
#endif

    CPlayer* actor=GMActor(this,actorId,auth,session,handoff,source);
    if(!actor) return;
    CMclAutoLock guilds(g_GuildMng.m_AddRemoveLock);
    CGuild* guild=g_GuildMng.GetGuild(guildId);
    if(guild) { guild->m_bLog=!release; GMInfoText(actor,release?"Guild logging disabled.":"Guild logging enabled."); }
    else GMInfoText(actor,"ERROR: guild was not found.");
}
#endif	// __J0601
void CDPCoreSrvr::OnTeleportResponse(CAr& ar,DPID source,DPID,DPID,u_long)
{
    u_long actorId,targetId; __int64 token,session; BYTE status; DWORD world; D3DXVECTOR3 position;
    ar >> actorId >> targetId >> token >> session >> status >> world >> position;
#ifdef __MSVR
    u_long multi; ar >> multi;
#else
    u_long multi=0;
#endif
    if (ar.IsOverrun() || ar.GetRemaining()!=0 || status>GMCommand::STALE) return;

    CMclAutoLock players(g_PlayerMng.m_AddRemoveLock);
#ifdef __INSTANCE_DUNGEON
    CMclAutoLock worlds(m_apServer.m_AddRemoveLock);
#else
    CMclAutoLock worlds(m_AccessLock);
#endif

    CPlayer* actor=g_PlayerMng.GetPlayer(actorId);
    CPlayer* target=g_PlayerMng.GetPlayer(targetId);
    if (!HasCommandSession(actor) || !HasCommandSession(target)) return;
    CPlayerCommandRoute& route=actor->m_commandRoute;
    GMCommand::Context c=route.gmPending;
    if (route.gmStage!=1 || c.kind!=GMCommand::TELEPORT || c.request!=token ||
        c.operatorSession!=session || c.subjectId!=targetId || route.gmExpectedOwner!=source ||
        !m_apServer.GetAt(source) || target->m_commandRoute.owner!=source ||
        !GMExactSession(actor,c.operatorAuth,c.operatorSession) || actor->m_commandRoute.revision!=c.operatorHandoff+1 ||
        !GMExactSession(target,c.subjectAuth,c.subjectSession) || target->m_commandRoute.revision!=c.subjectHandoff+1) return;
    if (status!=GMCommand::RESULT_SUCCESS) { GMFeedback(this,actor,c,status); route.CancelGM(); return; }
    c.world=world; c.multi=multi; c.destination=position;
    if (!GMCommand::Valid(c)) { GMFeedback(this,actor,c,GMCommand::FAILED); route.CancelGM(); return; }
    route.gmPending=c; route.gmStage=2; route.gmExpectedOwner=source;
    BEFORESENDDUAL(out,PACKETTYPE_SUMMONPLAYER,DPID_UNKNOWN,actor->dpidUser);
    GMCommand::Write(out,c); SEND(out,this,actor->m_commandRoute.owner);
}


void CDPCoreSrvr::OnGMCommandResult(CAr& ar,DPID source,DPID,DPID,u_long)
{
    HandleGMCommandResult(ar,source,FALSE);
}
void CDPCoreSrvr::HandleGMCommandResult(CAr& ar,DPID source,BOOL fromCache)
{
    GMCommand::Context c; BYTE status; DWORD handoff; u_long worldKey;
    if (!GMCommand::Read(ar,c)) return;
    ar >> status >> handoff >> worldKey;
    if (ar.IsOverrun() || ar.GetRemaining()!=0 || status>GMCommand::REQUESTED) return;

    CMclAutoLock players(g_PlayerMng.m_AddRemoveLock);
#ifdef __INSTANCE_DUNGEON
    CMclAutoLock worlds(m_apServer.m_AddRemoveLock);
#else
    CMclAutoLock worlds(m_AccessLock);
#endif

    CPlayer* actor=g_PlayerMng.GetPlayer(c.operatorId);
    if (!actor || actor->m_commandRoute.gmStage!=2 || !GMCommand::Same(actor->m_commandRoute.gmPending,c)) return;
    if (fromCache) { if(c.kind!=GMCommand::KICK || actor->m_commandRoute.gmExpectedCache!=source) return; }
    else if(c.kind==GMCommand::KICK || !m_apServer.GetAt(source) ||
        (source!=actor->m_commandRoute.gmExpectedOwner && source!=actor->m_commandRoute.gmRecipientOwner)) return;
    CompleteGMCommandResult(c.operatorId,status,handoff,worldKey,source,fromCache);
    StartNextBatchSummon(actor);
}
BOOL CDPCoreSrvr::CompleteGMCommandResult(u_long actorId,BYTE status,DWORD handoff,
                                          u_long worldKey,DPID source,BOOL fromCache)
{
    CPlayer* actor=g_PlayerMng.GetPlayer(actorId);
    if (!actor || !actor->m_commandRoute.gmStage) return FALSE;
    CPlayerCommandRoute& route=actor->m_commandRoute;
    const GMCommand::Context c=route.gmPending;
    if (!GMExactSession(actor,c.operatorAuth,c.operatorSession)) { route.CancelGM(); return FALSE; }
    const BOOL movingOperator=c.kind==GMCommand::TELEPORT;
    if (!movingOperator && (!HasCommandSession(actor) || route.revision!=c.operatorHandoff+1)) {
        route.CancelGM(); return FALSE; }
    if (fromCache) {
        // Cache already checked the exact intended session. Its disconnect can
        // race the Core leave notification, so do not resolve a replacement user.
        if(c.kind!=GMCommand::KICK || source!=route.gmExpectedCache ||
            (status!=GMCommand::REQUESTED && status!=GMCommand::FAILED && status!=GMCommand::STALE)) return FALSE;
        GMFeedback(this,actor,c,status); route.CancelGM(); return TRUE;
    }
    if (status!=GMCommand::RESULT_SUCCESS) {
        if(status==GMCommand::REQUESTED || (source!=route.gmRecipientOwner && source!=route.gmExpectedOwner)) return FALSE;
        GMFeedback(this,actor,c,status); route.CancelGM(); return TRUE;
    }
    if(source!=route.gmExpectedOwner || GetWorldSrvrDPID(worldKey)!=source || !m_apServer.GetAt(source)) return FALSE;
    CPlayer* recipient=movingOperator?actor:g_PlayerMng.GetPlayer(c.subjectId);
    DWORD original=movingOperator?c.operatorHandoff:c.subjectHandoff;
    DWORD auth=movingOperator?c.operatorAuth:c.subjectAuth;
    __int64 session=movingOperator?c.operatorSession:c.subjectSession;
    if(!GMExactSession(recipient,auth,session) || !handoff ||
        (handoff!=original && (original>0xfffffffc || handoff!=original+2))) return FALSE;
    if(movingOperator) {
        CPlayer* named=g_PlayerMng.GetPlayer(c.subjectId);
        if(!GMExactSession(named,c.subjectAuth,c.subjectSession) ||
            named->m_commandRoute.revision!=c.subjectHandoff+1) return FALSE;
    }
    if(recipient->m_commandRoute.revision==handoff+1 && recipient->m_commandRoute.owner==source) {
        GMFeedback(this,actor,c,GMCommand::RESULT_SUCCESS); route.CancelGM(); return TRUE;
    }
    // A commit may outrun the independent Cache->Core ready publication. Keep
    // just this one result; publication retries it under the same lock order.
    if(recipient->m_commandRoute.revision<=handoff+1) {
        route.gmStage=3; route.gmResult=status; route.gmCommitHandoff=handoff;
        route.gmFinalWorldKey=worldKey; route.gmResultSource=source; route.gmResultFromCache=FALSE;
    } else { GMFeedback(this,actor,c,GMCommand::STALE); route.CancelGM(); }
    return FALSE;
}
static BOOL GMRouteExpected(CPlayer* player,DWORD auth,__int64 session,DWORD original,
                             BOOL moving,DPID destination)
{
    if(!GMExactSession(player,auth,session)) return FALSE;
    CPlayerCommandRoute& route=player->m_commandRoute;
    if(route.revision==original+1 && route.owner!=DPID_UNKNOWN) return TRUE;
    if(!moving || original>0xfffffffc) return FALSE;
    return (route.revision==original+2 && route.owner==DPID_UNKNOWN) ||
        (route.revision==original+3 && route.owner==destination);
}
void CDPCoreSrvr::RetryGMCommandResults()
{
    for(ULONG2PTR::iterator it=g_PlayerMng.m_ulong2.begin();it!=g_PlayerMng.m_ulong2.end();++it) {
        CPlayer* actor=it->second; CPlayerCommandRoute& route=actor->m_commandRoute;
        if(!route.gmStage) continue;
        const GMCommand::Context c=route.gmPending;
        if(!GMExactSession(actor,c.operatorAuth,c.operatorSession)) { route.CancelGM(); continue; }
        if(route.gmStage!=4) {
            BOOL applying=route.gmStage==2 || route.gmStage==3;
            BOOL actorOK=GMRouteExpected(actor,c.operatorAuth,c.operatorSession,c.operatorHandoff,
                applying && c.kind==GMCommand::TELEPORT,route.gmExpectedOwner);
            CPlayer* subject=g_PlayerMng.GetPlayer(c.subjectId);
            BOOL subjectOK=c.kind==GMCommand::KICK || GMRouteExpected(subject,c.subjectAuth,c.subjectSession,
                c.subjectHandoff,applying && c.kind==GMCommand::SUMMON,route.gmExpectedOwner);
            if(!actorOK || !subjectOK) route.gmStage=4;
        }
        if(route.gmStage==4) {
            if(HasCommandSession(actor)) { GMFeedback(this,actor,c,GMCommand::STALE); route.CancelGM(); }
        } else if(route.gmStage==3) CompleteGMCommandResult(it->first,route.gmResult,route.gmCommitHandoff,
            route.gmFinalWorldKey,route.gmResultSource,route.gmResultFromCache);
    }
    for(ULONG2PTR::iterator it=g_PlayerMng.m_ulong2.begin();it!=g_PlayerMng.m_ulong2.end();++it)
        StartNextBatchSummon(it->second);
}

void CDPCoreSrvr::OnGMPlayerLeaving(u_long id)
{
    // The caller already holds the player lock; acquire World-map second.
#ifdef __INSTANCE_DUNGEON
    CMclAutoLock worlds(m_apServer.m_AddRemoveLock);
#else
    CMclAutoLock worlds(m_AccessLock);
#endif
    for(ULONG2PTR::iterator it=g_PlayerMng.m_ulong2.begin();it!=g_PlayerMng.m_ulong2.end();++it) {
        CPlayerCommandRoute& route=it->second->m_commandRoute;
        if(it->first!=id && route.gmStage && route.gmPending.subjectId==id && route.gmPending.kind!=GMCommand::KICK) {
            GMFeedback(this,it->second,route.gmPending,GMCommand::OFFLINE); route.CancelGM();
        }
    }
    for(ULONG2PTR::iterator it=g_PlayerMng.m_ulong2.begin();it!=g_PlayerMng.m_ulong2.end();++it)
        StartNextBatchSummon(it->second);
}
void CDPCoreSrvr::OnGMWorldUnavailable(DPID world)
{
    // Player and World-map locks are held by OnRemoveConnection.
    for(ULONG2PTR::iterator it=g_PlayerMng.m_ulong2.begin();it!=g_PlayerMng.m_ulong2.end();++it) {
        CPlayerCommandRoute& route=it->second->m_commandRoute;
        if(route.gmStage && (route.gmExpectedOwner==world || route.gmRecipientOwner==world)) {
            GMFeedback(this,it->second,route.gmPending,GMCommand::UNAVAILABLE); route.CancelGM();
        }
    }
    for(ULONG2PTR::iterator it=g_PlayerMng.m_ulong2.begin();it!=g_PlayerMng.m_ulong2.end();++it)
        StartNextBatchSummon(it->second);
}
