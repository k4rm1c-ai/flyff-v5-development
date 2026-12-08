#include "StdAfx.h"
#include "GameNamePolicyV1.h"
#include "PartyGuildLifecycleV1.h"
#include "CharacterHandoffV1.h"
#include "dpcoresrvr.h"
#include "dpdatabaseclient.h"
#include "dploginsrvr.h"
extern	CDPLoginSrvr	g_dpLoginSrvr;
#include "dpcachesrvr.h"
#include "msghdr.h"
#include "mytrace.h"
#include "player.h"
#include "misc.h"
#include "party.h"
#include "definetext.h"

extern	CPlayerMng	g_PlayerMng;
extern	CDPCoreSrvr	g_dpCoreSrvr;
extern	CDPDatabaseClient	g_dpDatabaseClient;
extern	CMyTrace	g_MyTrace;
extern	CPartyMng	g_PartyMng;

#ifdef __NEWGUILD
#include "guild.h"
#include "guildwar.h"
extern	CGuildMng	g_GuildMng;
extern	CGuildWarMng	g_GuildWarMng;
#endif	// __NEWGUILD

// %Y%m%d%H%M%S

CDPCacheSrvr::CDPCacheSrvr() 
{
	BEGIN_MSG;
	ON_MSG( PACKETTYPE_JOIN, &CDPCacheSrvr::OnAddPlayer );
    ON_MSG(PACKETTYPE_COMMAND_WORLD_ROUTE, &CDPCacheSrvr::OnCommandWorldRoute);
    ON_MSG(PACKETTYPE_GM_COMMAND_RESULT, &CDPCacheSrvr::OnGMCommandResult);
	ON_MSG( PACKETTYPE_DESTROY_PLAYER, &CDPCacheSrvr::OnQueryRemovePlayer );
	ON_MSG( PACKETTYPE_ADDPARTYMEMBER, &CDPCacheSrvr::OnAddPartyMember );
	ON_MSG( PACKETTYPE_REMOVEPARTYMEMBER, &CDPCacheSrvr::OnRemovePartyMember );
	ON_MSG( PACKETTYPE_CHANGETROUP, &CDPCacheSrvr::OnPartyChangeTroup );
	ON_MSG( PACKETTYPE_CHANPARTYNAME, &CDPCacheSrvr::OnPartyChangeName );
	ON_MSG( PACKETTYPE_PARTYCHANGEITEMMODE, &CDPCacheSrvr::OnPartyChangeItemMode );
	ON_MSG( PACKETTYPE_PARTYCHANGEEXPMODE, &CDPCacheSrvr::OnPartyChangeExpMode );
	ON_MSG( PACKETTYPE_ADDFRIEND, &CDPCacheSrvr::OnAddFriend );
	ON_MSG( PACKETTYPE_GETFRIENDSTATE, &CDPCacheSrvr::OnGetFriendState );
	ON_MSG( PACKETTYPE_SETFRIENDSTATE, &CDPCacheSrvr::OnSetFrinedState );
	ON_MSG( PACKETTYPE_FRIENDINTERCEPTSTATE, &CDPCacheSrvr::OnFriendInterceptState );
	ON_MSG( PACKETTYPE_REMOVEFRIEND, &CDPCacheSrvr::OnRemoveFriend );
#ifdef __NEWGUILD
	ON_MSG( PACKETTYPE_GUILD_SETNAME, &CDPCacheSrvr::OnGuildSetName );
	ON_MSG( PACKETTYPE_GUILD_PENYA, &CDPCacheSrvr::OnGuildPenya );
	ON_MSG( PACKETTYPE_GUILD_AUTHORITY, &CDPCacheSrvr::OnGuildAuthority );
	ON_MSG( PACKETTYPE_DESTROY_GUILD, &CDPCacheSrvr::OnDestroyGuild );
	ON_MSG( PACKETTYPE_ADD_GUILD_MEMBER, &CDPCacheSrvr::OnAddGuildMember );
	ON_MSG( PACKETTYPE_REMOVE_GUILD_MEMBER, &CDPCacheSrvr::OnRemoveGuildMember );
	ON_MSG( PACKETTYPE_GUILD_MEMBER_LEVEL, &CDPCacheSrvr::OnGuildMemberLv );
	ON_MSG( PACKETTYPE_UPDATE_GUILD_RANKING, &CDPCacheSrvr::OnGuildRank );
#ifdef __ADDNEWGUILD
	ON_MSG( PACKETTYPE_GUILD_CLASS, &CDPCacheSrvr::OnGuildClass );
	ON_MSG( PACKETTYPE_GUILD_NICKNAME, &CDPCacheSrvr::OnGuildNickName );
#endif // __ADDNEWGUILD
	// WAR
#ifdef __GUILDWAR
	ON_MSG( PACKETTYPE_DECL_GUILD_WAR, &CDPCacheSrvr::OnDeclWar );
	ON_MSG( PACKETTYPE_ACPT_GUILD_WAR, &CDPCacheSrvr::OnAcptWar );
	ON_MSG( PACKETTYPE_SURRENDER, &CDPCacheSrvr::OnSurrender );
	ON_MSG( PACKETTYPE_QUERY_TRUCE, &CDPCacheSrvr::OnQueryTruce );
	ON_MSG( PACKETTYPE_ACPT_TRUCE, &CDPCacheSrvr::OnAcptTruce );
#endif	// __GUILDWAR
	ON_MSG( PACKETTYPE_NC_ADDVOTE, &CDPCacheSrvr::OnAddVote );
	ON_MSG( PACKETTYPE_NC_REMOVEVOTE, &CDPCacheSrvr::OnRemoveVote );
	ON_MSG( PACKETTYPE_NC_CLOSEVOTE, &CDPCacheSrvr::OnCloseVote );
	ON_MSG( PACKETTYPE_NC_CASTVOTE, &CDPCacheSrvr::OnCastVote );

#endif	// __NEWGUILD
	ON_MSG( PACKETTYPE_PARTYCHANGELEADER, &CDPCacheSrvr::OnPartyChangeLeader );
	ON_MSG( PACKETTYPE_SENDTAG, &CDPCacheSrvr::OnSendTag );
#ifdef __INSTANCE_DUNGEON
	ON_MSG( PACKETTYPE_RUNEQ, &CDPCacheSrvr::OnRuneq );
#endif	// __INSTANCE_DUNGEON

}

CDPCacheSrvr::~CDPCacheSrvr()
{

}

void CDPCacheSrvr::SysMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID idFrom )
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

void CDPCacheSrvr::UserMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID idFrom )
{
    if(!lpMsg||dwMsgSize<sizeof(DPID)+sizeof(DWORD))return;
	CAr ar( (LPBYTE)lpMsg + sizeof(DPID), dwMsgSize - sizeof(DPID) );
	GETTYPE( ar );
	void ( theClass::*pfn )( theParameters )	=	GetHandler( dw );
	
	if( pfn ) {
		( this->*( pfn ) )( ar, idFrom, *(UNALIGNED LPDPID)lpMsg, dwMsgSize - sizeof(DPID) - sizeof(DWORD) );
	}
	else {
		TRACE( "Handler not found(%08x)\n", lpMsg->dwType );
	}
}

void CDPCacheSrvr::SendProcServerList( DPID dpid )
{
	BEFORESENDSOLE( ar, PACKETTYPE_PROCSERVER_LIST, DPID_UNKNOWN );

	ar << (short)g_dpCoreSrvr.m_apServer.GetCount();

	CMyBucket<CServerDesc*>* pBucket;
	pBucket		= g_dpCoreSrvr.m_apServer.GetFirstActive();
	while( pBucket )
	{
		pBucket->m_value->Serialize( ar );
		pBucket		= pBucket->pNext;
	}

	SEND( ar, this, dpid );
}


void CDPCacheSrvr::OnAddConnection( DPID dpid )
{
    if(!g_PlayerMng.AddCache(dpid)){DestroyPlayer(dpid);return;}
	SendProcServerList( dpid );

	CServerDesc* pServer	= new CServerDesc;
	GetPlayerAddr( dpid, pServer->m_szAddr );
	m_apServer.SetAt( dpid, pServer );
	g_MyTrace.Add( CMyTrace::Key( pServer->m_szAddr ), FALSE, "%s", pServer->m_szAddr );

//	CHAR lpAddr[16];
//	GetPlayerAddr( dpid, lpAddr );
}

void CDPCacheSrvr::OnRemoveConnection( DPID dpid )
{
	CServerDesc* pServer	= m_apServer.GetAt( dpid );
    if(!pServer)return;
	m_apServer.RemoveKey( dpid );
	g_MyTrace.Add( CMyTrace::Key( pServer->m_szAddr ), TRUE, "%s", pServer->m_szAddr );
	SAFE_DELETE( pServer );
	g_PlayerMng.RemoveCache( dpid );
}

void CDPCacheSrvr::OnAddPlayer( CAr & ar, DPID dpidCache, DPID dpidUser, u_long uBufSize )
{
    DWORD key=0;u_long id=0,party=0,multi=0;
    char name[MAX_PLAYER]={0},address[16]={0},account[MAX_ACCOUNT]={0};
    CMessenger messenger;
    ar >> key >> id >> party;
#ifdef __NEWGUILD
    u_long guild=0;ar >> guild;
#ifdef __GUILDWAR
    u_long war=0;ar >> war;
#endif
#endif
    ar >> multi;messenger.Serialize(ar);
    if(!LegacyLoginIngressV1::ReadField(ar,name,16)||
       !LegacyLoginIngressV1::ReadField(ar,address,15)||
       !LegacyLoginIngressV1::ReadField(ar,account,LegacyLoginIngressV1::SqlAccountBytes)||
       ar.IsOverrun()||ar.GetRemaining()!=0||!id||
       !LegacyLoginIngressV1::ValidKey(key))return;
    CMclAutoLock lock(g_PlayerMng.m_AddRemoveLock);
    CPlayer* player=g_PlayerMng.GetPlayer(id);
    BOOL accepted=FALSE;__int64 generation=0;
    static __int64 nextCommandSession=0;
    if(player && SessionCleanupV1::Recipient(player->m_loginAuthKey,key,player->lpszAccount,account) &&
       !strcmp(player->lpszPlayer,name) && g_PlayerMng.GetCache(dpidCache)!=INVALID_CACHE_SERVER)
    {
        if(player->dpidCache==dpidCache && player->dpidUser==dpidUser &&
           g_PlayerMng.GetPlayer(dpidCache,dpidUser)==player &&
           CharacterHandoffV1::Route(player->m_loginAuthKey,key,player->m_commandRoute.session,player->m_commandRoute.session))
        {
            accepted=TRUE;generation=player->m_commandRoute.session;
        }
        else if(player->dpidCache==DPID_UNKNOWN && player->dpidUser==DPID_UNKNOWN &&
                !g_PlayerMng.GetPlayer(dpidCache,dpidUser) &&
                nextCommandSession<0x7fffffffffffffffI64)
        {
            player->dpidCache=dpidCache;player->dpidUser=dpidUser;
            player->m_uPartyId=party;
#ifdef __NEWGUILD
            {
                CMclAutoLock guildLock(g_GuildMng.m_AddRemoveLock);
                player->m_idGuild=g_GuildMng.GetGuild(guild)?guild:0;
#ifdef __GUILDWAR
                player->m_idWar=g_GuildWarMng.GetWar(war)?war:0;
#endif
            }
#endif
            player->m_uIdofMulti=multi;
            player->m_Messenger.m_aFriend.swap(messenger.m_aFriend);
            player->m_Messenger.m_adifferntFriend.swap(messenger.m_adifferntFriend);
            player->m_Messenger.m_dwMyState=FRS_ONLINE;
            strcpy_s(player->lpAddr,sizeof(player->lpAddr),address);
            accepted=g_PlayerMng.RegisterPlayerInfo(player);
            if(accepted)
            {
                generation=++nextCommandSession;
                player->m_commandRoute.BeginSession(key,generation);
            }
            else player->dpidCache=player->dpidUser=DPID_UNKNOWN;
        }
    }
    if(!accepted)WriteLog("CORE_CACHE_JOIN_REJECTED");
    BEFORESENDSOLE(ar1,PACKETTYPE_JOIN,dpidUser);
    ar1 << key << (BYTE)accepted << generation;
    SEND(ar1,this,dpidCache);
}

void CDPCacheSrvr::OnQueryRemovePlayer( CAr & ar, DPID dpidCache, DPID dpidUser, u_long uBufSize )
{
    DWORD key=0;__int64 generation=0;ar >> key >> generation;
    if(ar.IsOverrun()||ar.GetRemaining()!=0)return;
    CMclAutoLock lock(g_PlayerMng.m_AddRemoveLock);
    CPlayer* player=g_PlayerMng.GetPlayer(dpidCache,dpidUser);
    if(!player || !CharacterHandoffV1::CacheRelease(player->m_loginAuthKey,key,player->m_commandRoute.session,generation))
    {WriteLog("CORE_STALE_CACHE_REMOVE_IGNORED");return;}
    g_dpLoginSrvr.SendQueryRemovePlayer(player->lpszAccount,key,player->uKey);
    g_PlayerMng.RemovePlayer(player);
}

void CDPCacheSrvr::SendSessionLeave(DPID cache,DPID user,DWORD key,__int64 generation)
{
    if(!LegacyLoginIngressV1::ValidKey(key)||generation<=0)return;
    BEFORESENDSOLE(ar,PACKETTYPE_LEAVE,user);
    ar << key << generation;
    SEND(ar,this,cache);
}

void CDPCacheSrvr::SendMessengerTyping( const CHAR* sender, u_long senderId, BYTE active, CPlayer* target )
{
    if( !target ) return;
    BEFORESENDSOLE( ar, PACKETTYPE_MESSENGER_TYPING, target->dpidUser );
    ar.WriteString( sender );
    ar << senderId << active;
    SEND( ar, this, target->dpidCache );
}

void CDPCacheSrvr::SendWhisper( const CHAR* sPlayerFrom, const CHAR* sPlayerTo, u_long idFrom, u_long idTo, const CHAR* lpString, CPlayer* pTo, int nSearch )
{
	if( !pTo )
		return;
//	ASSERT( pTo );

	BEFORESENDSOLE( ar, PACKETTYPE_WHISPER, pTo->dpidUser );
	ar.WriteString( sPlayerFrom );
	ar.WriteString( sPlayerTo );
	ar.WriteString( lpString );
	ar << idFrom << idTo;
	ar << nSearch;
	SEND( ar, this, pTo->dpidCache );
}

void CDPCacheSrvr::SendSay( const CHAR* sPlayerFrom, const CHAR* sPlayerTo, u_long idFrom, u_long idTo, const CHAR* lpString, CPlayer* pTo, int nSearch )
{
	if( !pTo )
		return;
//	ASSERT( pTo );

	BEFORESENDSOLE( ar, PACKETTYPE_SAY, pTo->dpidUser );
	ar.WriteString( sPlayerFrom );
	ar.WriteString( sPlayerTo );
	ar.WriteString( lpString );
	ar << idFrom << idTo;
	ar << nSearch;
	SEND( ar, this, pTo->dpidCache );
}

void CDPCacheSrvr::SendGMSay( const CHAR* sPlayerFrom, const CHAR* sPlayerTo, const CHAR* lpString, CPlayer* pTo )
{
	if( !pTo )
		return;
//	ASSERT( pTo );
	
	BEFORESENDSOLE( ar, PACKETTYPE_GMSAY, pTo->dpidUser );
	ar.WriteString( sPlayerFrom );
	ar.WriteString( sPlayerTo );
	ar.WriteString( lpString );
	SEND( ar, this, pTo->dpidCache );
}

void CDPCacheSrvr::SendFriendState( CPlayer* pTo )
{
	u_long uidFriend[512];
	u_long uidBlock[512];
	int nCountBlock = 0;
	DWORD dwState;
	u_long uIdofMulti;
	BEFORESENDSOLE( ar, PACKETTYPE_GETFRIENDSTATE, pTo->dpidUser );
	int nCount	= 0;
	
	pTo->Lock();
	for( C2FriendPtr::iterator i = pTo->m_Messenger.m_aFriend.begin(); i != pTo->m_Messenger.m_aFriend.end() ; ++i )
	{
		LPFRIEND lpFriend	= (LPFRIEND)i->second;
		if( !lpFriend )
			continue;

		if( lpFriend->dwState != FRS_BLOCK )
		{
			uidFriend[nCount] = lpFriend->dwUserId;
			++nCount;
		}
		else 
		{
			uidBlock[nCountBlock] = lpFriend->dwUserId;
			++nCountBlock;
		}
	}
	pTo->Unlock();

	ar << nCount;
	ar << nCountBlock;

	int j = 0;
	for( j = 0 ; j < nCount ; j++ )
	{
		CPlayer* pPlayer	= g_PlayerMng.GetPlayer( uidFriend[j] );
		if( pPlayer )
		{
			pPlayer->Lock();
			LPFRIEND lpFriend = pPlayer->m_Messenger.GetFriend( pTo->uKey );
			if( lpFriend )
			{
				if( lpFriend->dwState == FRS_BLOCK )
				{
					dwState = FRS_OFFLINE;
				}
				else
				{
					dwState = pPlayer->m_Messenger.GetState();
				}
			}
			else
			{
				dwState = FRS_OFFLINE;
			}
			pPlayer->Unlock();
		}
		else
		{
			dwState = FRS_OFFLINE;
		}
		
		ar << uidFriend[j] << dwState;
		uIdofMulti	= ( pPlayer? pPlayer->m_uIdofMulti : 100 );
		ar << uIdofMulti;
	}

	for( int k = 0 ; k < nCountBlock ; k++ )
	{
		CPlayer* pPlayer	= g_PlayerMng.GetPlayer( uidBlock[k] );
		if( pPlayer )
		{
			pPlayer->Lock();
			LPFRIEND lpFriend = pPlayer->m_Messenger.GetFriend( pTo->uKey );
			if( lpFriend )
			{
				if( lpFriend->dwState == FRS_BLOCK )
					dwState = FRS_OFFLINEBLOCK;
				else
					dwState = FRS_BLOCK;
			}
			else
			{
				dwState = FRS_OFFLINE;
			}
			pPlayer->Unlock();
		}
		else
		{
#ifdef __S1008_BUG_MESSENGER
			dwState = FRS_OFFLINEBLOCK;
#else // __S1008_BUG_MESSENGER
			dwState = FRS_OFFLINE;
#endif // __S1008_BUG_MESSENGER
		}

		ar << uidBlock[k] << dwState;
		uIdofMulti	= ( pPlayer? pPlayer->m_uIdofMulti : 100 );
		ar << uIdofMulti;
	}
	
	SEND( ar, this, pTo->dpidCache );
}

void CDPCacheSrvr::SendSetFriendState( CPlayer* pTo )
{
	u_long uFriendid[512];
	int nCountFriend = 0;
	pTo->Lock();
	u_long uIdPlayer = pTo->uKey;
	DWORD  dwStae = pTo->m_Messenger.m_dwMyState;
	for( C2FriendPtr::iterator i = pTo->m_Messenger.m_adifferntFriend.begin() ; i != pTo->m_Messenger.m_adifferntFriend.end() ; i++ )
	{
		LPFRIEND lpFriend	= (LPFRIEND)i->second;
		if( !lpFriend )
			continue;
		// locked
		
		if( lpFriend->dwState != FRS_BLOCK )// && lpFriend->dwState != FRS_OFFLINE )
		{
			uFriendid[nCountFriend] = lpFriend->dwUserId;
			nCountFriend++;
			lpFriend->dwState = dwStae;
		}
	}
	BEFORESENDSOLE( ar, PACKETTYPE_SETFRIENDSTATE, pTo->dpidUser );
	ar << uIdPlayer;
	ar << dwStae;
	SEND( ar, this, pTo->dpidCache );
	
	pTo->Unlock();

	int j = 0;
	for( j = 0 ; j < nCountFriend ; j++ )
	{
		CPlayer* pPlayer = g_PlayerMng.GetPlayer( uFriendid[j] );
		if( pPlayer )
		{
			pPlayer->Lock();
			LPFRIEND pFriendbuf = pPlayer->m_Messenger.GetFriend( uIdPlayer );
			if( pFriendbuf )
			{
				if( pFriendbuf->dwState != FRS_BLOCK )
				{
					BEFORESENDSOLE( ar, PACKETTYPE_SETFRIENDSTATE, pPlayer->dpidUser );
					ar << uIdPlayer; 
					ar << dwStae;
					SEND( ar, this, pPlayer->dpidCache );
				}
			}
			pPlayer->Unlock();
		}
	}
}

void CDPCacheSrvr::SendFriendJoin( CPlayer* pTo, CPlayer* pFriend )
{
	BEFORESENDSOLE( ar, PACKETTYPE_ADDFRIENDJOIN, pTo->dpidUser );

	ar << pFriend->uKey;
	ar << pFriend->m_Messenger.m_dwMyState;
	ar << pFriend->m_uIdofMulti;

	SEND( ar, this, pTo->dpidCache );
}

void CDPCacheSrvr::SendFriendLogOut( CPlayer* pTo, u_long uidPlayer )
{
	BEFORESENDSOLE( ar, PACKETTYPE_ADDFRIENDLOGOUT, pTo->dpidUser );
	ar << uidPlayer;
	SEND( ar, this, pTo->dpidCache );
}

void CDPCacheSrvr::SendFriendNoIntercept( CPlayer* pTo, CPlayer* pFriend, int state )
{
	BEFORESENDSOLE( ar, PACKETTYPE_FRIENDNOINTERCEPT, pTo->dpidUser );
	ar << pFriend->uKey;
	ar << state;
	SEND( ar, this, pTo->dpidCache );

	SendFriendJoin( pFriend, pTo );
}

void CDPCacheSrvr::SendFriendNoIntercept( CPlayer* pTo, u_long uFriendid, int state )
{
	BEFORESENDSOLE( ar, PACKETTYPE_FRIENDNOINTERCEPT, pTo->dpidUser );
	ar << uFriendid;
	ar << state;
	SEND( ar, this, pTo->dpidCache );
}

void CDPCacheSrvr::SendFriendIntercept( CPlayer* pPlayer, CPlayer* pFriend )
{
	{
		BEFORESENDSOLE( ar, PACKETTYPE_FRIENDINTERCEPTSTATE, pPlayer->dpidUser );
		ar << pPlayer->uKey << pFriend->uKey;
		SEND( ar, this, pPlayer->dpidCache );
	}
	{
		BEFORESENDSOLE( ar, PACKETTYPE_FRIENDINTERCEPTSTATE, pFriend->dpidUser );
		ar << pPlayer->uKey << pFriend->uKey;
		SEND( ar, this, pFriend->dpidCache );
	}
}

void CDPCacheSrvr::SendFriendIntercept( CPlayer* pPlayer, u_long uFriendid )
{
	BEFORESENDSOLE( ar, PACKETTYPE_FRIENDINTERCEPTSTATE, pPlayer->dpidUser );
	ar << pPlayer->uKey << uFriendid;
	SEND( ar, this, pPlayer->dpidCache );
}

void CDPCacheSrvr::SendOneFriendState( CPlayer* pTo, u_long uidPlayer, DWORD dwState )
{
	BEFORESENDSOLE( ar, PACKETTYPE_ONEFRIEMDSTATE, pTo->dpidUser );
	ar << uidPlayer << dwState;
	SEND( ar, this, pTo->dpidCache );		
}

void CDPCacheSrvr::SendModifyMode( DWORD dwMode, BYTE f, u_long idFrom, CPlayer* pTo )
{
	if( !pTo )
		return;
//	ASSERT( pTo );

	BEFORESENDSOLE( ar, PACKETTYPE_MODIFYMODE, pTo->dpidUser );
	ar << dwMode << f << idFrom;
	SEND( ar, this, pTo->dpidCache );
}

#ifdef __MSVR
void CDPCacheSrvr::SendSummonPlayer( u_long idOperator, u_long uIdofMulti, DWORD dwWorldID, const D3DXVECTOR3 & vPos, CPlayer* pPlayer )
#else	// __MSVR
void CDPCacheSrvr::SendSummonPlayer( u_long idOperator, DWORD dwWorldID, const D3DXVECTOR3 & vPos, CPlayer* pPlayer )
#endif	// __MSVR
{
	ASSERT( pPlayer );

	BEFORESENDSOLE( ar, PACKETTYPE_SUMMONPLAYER, pPlayer->dpidUser );
	ar << idOperator;
	ar << dwWorldID;
	ar << vPos;
#ifdef __MSVR
	ar << uIdofMulti;
#endif	// __MSVR
	SEND( ar, this, pPlayer->dpidCache );
}

void CDPCacheSrvr::SendTeleportPlayer( u_long idOperator, CPlayer* pPlayer )
{
	BEFORESENDSOLE( ar, PACKETTYPE_TELEPORTPLAYER, pPlayer->dpidUser );
	ar << idOperator;
	SEND( ar, this, pPlayer->dpidCache );
}

void CDPCacheSrvr::SendKillPlayer( CPlayer* pPlayer )
{
	SendHdr( PACKETTYPE_KILLPLAYER, pPlayer->dpidCache, pPlayer->dpidUser );
}

void CDPCacheSrvr::SendGetPlayerAddr(const CHAR* name,const CHAR* address,CPlayer* actor)
{
    CAr payload; payload.WriteString(name); payload.WriteString(address);
    SendGMInfoResult(actor,PACKETTYPE_GETPLAYERADDR,payload);
}

void CDPCacheSrvr::SendGetPlayerCount(u_short count,CPlayer* actor)
{
    CAr payload; payload << count;
    SendGMInfoResult(actor,PACKETTYPE_GETPLAYERCOUNT,payload);
}

void CDPCacheSrvr::SendGetCorePlayer(CPlayer* actor)
{
    CAr payload; g_PlayerMng.PackName(payload);
    SendGMInfoResult(actor,PACKETTYPE_GETCOREPLAYER,payload);
}

void CDPCacheSrvr::SendSystem( const CHAR* lpString )
{
	BEFORESENDSOLE( ar, PACKETTYPE_SYSTEM, DPID_ALLPLAYERS );
	ar.WriteString( lpString );
	SEND( ar, this, DPID_ALLPLAYERS );
}

#ifdef __S1012_SHOPCOST
void CDPCacheSrvr::SendGameRate( FLOAT fRate, BYTE nFlag )
{
	BEFORESENDSOLE( ar, PACKETTYPE_GAMERATE, DPID_ALLPLAYERS );
	ar << fRate;
	ar << nFlag;
	SEND( ar, this, DPID_ALLPLAYERS );
}
#endif // __S1012_SHOPCOST

void CDPCacheSrvr::SendDefinedText( int dwText, DPID dpidCache, DPID dpidUser, LPCSTR lpszFormat, ... )
{
	va_list args;
	va_start( args, lpszFormat );
	int nBuf;
	TCHAR szBuffer[128];
	nBuf	= _vsntprintf( szBuffer, 128, lpszFormat, args );
	va_end( args );

	BEFORESENDSOLE( ar, PACKETTYPE_DEFINEDTEXT, dpidUser );
	ar << dwText;
	ar.WriteString( szBuffer );
	SEND( ar, this, dpidCache );
}

void CDPCacheSrvr::OnSendTag( CAr & ar, DPID dpidCache, DPID dpidUser, u_long uBufSize )
{
	u_long idTo;
	char szString[256];

	ar >> idTo;						// 쪽지를 받을 캐릭터 
	ar.ReadString( szString, sizeof( szString ) );		// 쪽지내용 
	szString[255] = '\0';

	TRACE( "CDPCacheSrvr::OnSendTag - %d %s\n", idTo, szString );
	
	CMclAutoLock	Lock( g_PlayerMng.m_AddRemoveLock );

	CPlayer* pFrom	=  g_PlayerMng.GetPlayer( dpidCache, dpidUser );
	if( pFrom == NULL)
		return;		// 보내는자 없으면 무시

	pFrom->Lock();

	TAG_RESULT result = pFrom->IsTagSendable( idTo );  // db에 쪽지를 넣는다.
	switch( result )
	{
	case TAG_BLOCKED:
		SendTagResult( pFrom, 0 );		// 상대방이 blocked시킨 상태이면 full(0의 의미)되어서 보내지 못했다고 알려준다.
		break;

	case TAG_OK:
		if( g_PlayerMng.GetPlayer( idTo ) )
		{
			pFrom->Unlock();
			return;					// 받는자 online이면 무시 
		}

		g_dpDatabaseClient.SendTag( pFrom->uKey, idTo, szString );
		break;
	}

	pFrom->Unlock();
}

// cbResult -  결과: 0 - 실패(20개 초과의 경우), 1 - 성공 
void CDPCacheSrvr::SendTagResult( CPlayer* pPlayer, BYTE cbResult )
{
	BEFORESENDSOLE( ar, PACKETTYPE_INSERTTAG_RESULT, pPlayer->dpidUser );
	ar << cbResult;		
	SEND( ar, this, pPlayer->dpidCache );
}

void CDPCacheSrvr::OnPartyChangeLeader( CAr & ar, DPID dpidCache, DPID dpidUser, u_long uBufSize )
{
	u_long idLeader, idChangeLeader;
	ar >> idLeader >> idChangeLeader;
    if(ar.IsOverrun()||ar.GetRemaining()!=0||!idLeader||!idChangeLeader)return;
	
	CPlayer* pLeader;
	CPlayer* pChangeLeader;
	
	CMclAutoLock	Lock( g_PlayerMng.m_AddRemoveLock );
	
	pLeader = g_PlayerMng.GetPlayer( idLeader );
	pChangeLeader = g_PlayerMng.GetPlayer( idChangeLeader );
	
	if(!pLeader||g_PlayerMng.GetPlayer(dpidCache,dpidUser)!=pLeader)
	{
		//		player not found
		return;
	}
	
	CParty* pParty;
	CMclAutoLock	Lock2( g_PartyMng.m_AddRemoveLock );
	
	pParty	= g_PartyMng.GetParty( pLeader->m_uPartyId );
	if( !pParty || !pParty->IsMember( pLeader->uKey ) )
	{
		// leader's party not found
		// OR is not party member
		pLeader->m_uPartyId		= 0;
		return;
	}
	if( idLeader != idChangeLeader )
	{
		if( FALSE == pParty->IsLeader( pLeader->uKey ) )
		{
			// is not leader
			return;
		}
		if( !pParty->IsMember( idChangeLeader ) )
		{
			// pMember is not pLeader's party member
			SendErrorParty( ERROR_NOTMAMBER, pLeader );
			return;
		}
	}
	else
	{
		SendErrorParty( ERROR_SAMLEADER, pLeader );
		return;
	}

    const int index=pParty->FindMember(idChangeLeader);
    if(!pChangeLeader||index<0||pParty->m_aMember[index].m_bRemove||pChangeLeader->m_uPartyId!=pParty->m_uPartyId)return;
    pParty->ClearLeaderModes();
	pParty->ChangeLeader( idChangeLeader );
	g_dpCoreSrvr.SendChangeLeader( pParty->m_uPartyId, idChangeLeader );
	if( pParty->IsLeader( idChangeLeader ) )
	{
		int adfasdfa = 0;
		if( pParty->IsMember( idLeader ) )
		{
			int assdfadf = 0;
		}
	}
	
}

void CDPCacheSrvr::OnAddPartyMember( CAr & ar, DPID dpidCache, DPID dpidUser, u_long uBufSize )
{
	u_long idLeader, idMember;
	LONG nLeaderLevel, nMemberLevel, nLeaderJob, nMemberJob;
	DWORD dwLSex, dwMSex;
	ar >> idLeader >> nLeaderLevel >> nLeaderJob >> dwLSex;
	ar >> idMember >> nMemberLevel >> nMemberJob >> dwMSex;
    if(ar.IsOverrun() || ar.GetRemaining()!=0 || !idLeader || !idMember || idLeader==idMember)return;
	CPlayer* pLeader;
	CPlayer* pMember;

	CMclAutoLock	Lock( g_PlayerMng.m_AddRemoveLock );
	
	pLeader = g_PlayerMng.GetPlayer( idLeader );
	pMember = g_PlayerMng.GetPlayer( idMember );

	if( !pLeader || !pMember || g_PlayerMng.GetPlayer(dpidCache,dpidUser)!=pMember )
	{
//		player not found
		return;
	}

	CMclAutoLock	Lock1( g_PartyMng.m_AddRemoveLock );

	CParty* pParty	= g_PartyMng.GetParty( pMember->m_uPartyId );	// member's party
	if( pParty && pParty->IsMember( pMember->uKey ) )
	{
		SendErrorParty( ERROR_DIFFRENTPARTY, pLeader );
		return;
	}

	pMember->m_uPartyId	= 0;
	pParty	= g_PartyMng.GetParty( pLeader->m_uPartyId );	// leader's party
	if( pParty && pParty->IsMember( pLeader->uKey ) )	// add
	{
		if( FALSE == pParty->IsLeader( pLeader->uKey ) )	// is not leader
		{
			SendErrorParty( ERROR_NOLEADER, pLeader );
			return;
		}
		int nMax = MAX_PTMEMBER_SIZE_SPECIAL;
		if( pParty->m_nSizeofMember >= nMax )
		{
			SendErrorParty( ERROR_FULLPARTY, pLeader );
			return;
		}
#ifdef __NPP_050308 
		if( pParty->m_idDuelParty > 0 )
		{
			//
			return;
		}
#endif	// __NPP_050308 
		if( FALSE == pParty->NewMember( idMember, nMemberLevel, nMemberJob, dwMSex, pMember->lpszPlayer ) )
		{
//			error
		}
		else	// ok
		{
			pMember->m_uPartyId		= pParty->m_uPartyId;
			g_dpCoreSrvr.SendAddPartyMember( pParty->m_uPartyId, idLeader, nLeaderLevel, nLeaderJob, dwLSex, idMember, nMemberLevel, nMemberJob, dwMSex );
		}
	}
	else	// new
	{
		u_long uPartyId		=
			g_PartyMng.NewParty( idLeader, nLeaderLevel, nLeaderJob, dwLSex, pLeader->lpszPlayer,
			idMember, nMemberLevel, nMemberJob, dwMSex, pMember->lpszPlayer );
		if( uPartyId != 0 )
		{
			pLeader->m_uPartyId		= pMember->m_uPartyId	= uPartyId;
			g_dpCoreSrvr.SendAddPartyMember( uPartyId, idLeader, nLeaderLevel, nLeaderJob, dwLSex, idMember, nMemberLevel, nMemberJob, dwMSex );
		}
		else
		{
//			error
		}
	}
}

void CDPCacheSrvr::OnRemovePartyMember( CAr & ar, DPID dpidCache, DPID dpidUser, u_long uBufSize )
{
	u_long idLeader, idMember;
	ar >> idLeader >> idMember;
    if(ar.IsOverrun()||ar.GetRemaining()!=0||!idLeader||!idMember)return;

	CPlayer* pLeader;
	CPlayer* pMember;

	CMclAutoLock	Lock( g_PlayerMng.m_AddRemoveLock );

	pLeader = g_PlayerMng.GetPlayer( idLeader );
	pMember = g_PlayerMng.GetPlayer( idMember );

	if(!pLeader||g_PlayerMng.GetPlayer(dpidCache,dpidUser)!=pLeader)
	{
//		player not found
		return;
	}
	
	CParty* pParty;
	CMclAutoLock	Lock2( g_PartyMng.m_AddRemoveLock );
	
	pParty	= g_PartyMng.GetParty( pLeader->m_uPartyId );
	if( !pParty || !pParty->IsMember( pLeader->uKey ) )
	{
		// leader's party not found
		// OR is not party member
		pLeader->m_uPartyId		= 0;
		return;
	}

#ifdef __NPP_050308 
	if( pParty->m_idDuelParty > 0 )
	{
		//
		return;
	}
#endif	// __NPP_050308 


	if( idLeader != idMember )
	{
		if( FALSE == pParty->IsLeader( pLeader->uKey ) )
		{
			// is not leader
			return;
		}
		if( !pParty->IsMember( idMember ) )
		{
			// pMember is not pLeader's party member
			SendErrorParty( ERROR_DIFFRENTPARTY, pLeader );
			return;
		}
	}
    if(pParty->IsLeader(idMember))pParty->ClearLeaderModes();
	if( pParty->DeleteMember( idMember ) )
	{
		if( pMember )
			pMember->m_uPartyId		= 0;
		g_dpCoreSrvr.SendRemoveParty( pParty->m_uPartyId, idLeader, idMember );
		if( pParty->GetSizeofMember() < 2 )
		{
			CPlayer* pLeadertmp	= g_PlayerMng.GetPlayer( pParty->GetPlayerId( 0 ) );
			if( pLeadertmp )
				pLeadertmp->m_uPartyId	= 0;
			g_PartyMng.DeleteParty( pParty->m_uPartyId );
		}
	}
}

void CDPCacheSrvr::OnPartyChangeName( CAr & ar, DPID dpidCache, DPID dpidUser, u_long uBufSize )
{
	if( uBufSize > 40 )	return;		// 4 + 4 + 32

	u_long uidPlayer;
	TCHAR	sParty[33];	// 32
	ar >> uidPlayer;	// 4
	ar.ReadString( sParty, sizeof( sParty ) );
    if(ar.IsOverrun()||ar.GetRemaining()!=0||!uidPlayer||!GameNamePolicyV1::Valid(sParty))return;

	CPlayer* pPlayer;
		
	CMclAutoLock	Lock( g_PlayerMng.m_AddRemoveLock );
	
	pPlayer = g_PlayerMng.GetPlayer( uidPlayer );
	
	if(!pPlayer||g_PlayerMng.GetPlayer(dpidCache,dpidUser)!=pPlayer)
	{
		// player not found
		return;
	}
	
	CParty* pParty;
	CMclAutoLock	Lock2( g_PartyMng.m_AddRemoveLock );
	
	pParty	= g_PartyMng.GetParty( pPlayer->m_uPartyId );
	if( !pParty || FALSE == pParty->IsMember( pPlayer->uKey ) )
	{
		// party not found
		SendErrorParty( ERROR_NOPARTY, pPlayer );
		return;
	}
	
	if( pParty->IsLeader( uidPlayer ) )
	{	
		if( pParty->m_nKindTroup == 1 )
		{
			{
                if(!g_PartyMng.CanReservePartyName(sParty,pParty->m_uPartyId)){
                    SendErrorParty(ERROR_DIFFERNTUSERNAME,pPlayer);return;
                }
                strcpy( pParty->m_sParty, sParty );
				g_PartyMng.AddPartyName( uidPlayer, sParty );
				g_dpDatabaseClient.SendAddPartyName( uidPlayer, sParty );
				g_dpCoreSrvr.SendPartyChangeName( pParty->m_uPartyId, sParty );
			}
			
		}
		else
		{
			// 이미 순회극단이 아니므로 이름을 설정할수 없따~
		}
	}
	else
	{
		// 단장이 아니다 그러므로 할수가 없따~
	}
}



void CDPCacheSrvr::OnPartyChangeItemMode( CAr & ar, DPID dpidCache, DPID dpidUser, u_long uBufSize )
{
	u_long uidPlayer;
	int nItemMode;
	ar >> uidPlayer >> nItemMode;
    if(ar.IsOverrun()||ar.GetRemaining()!=0||!uidPlayer||!PartyGuildLifecycleV1::ItemMode(nItemMode))return;

	CPlayer* pPlayer;
	
	CMclAutoLock	Lock( g_PlayerMng.m_AddRemoveLock );
	
	pPlayer = g_PlayerMng.GetPlayer( uidPlayer );
	
	if(!pPlayer||g_PlayerMng.GetPlayer(dpidCache,dpidUser)!=pPlayer)
	{
		// 사용자 찾기 실패
		return;
	}
	
	CParty* pParty;
	CMclAutoLock	Lock2( g_PartyMng.m_AddRemoveLock );
	
	pParty	= g_PartyMng.GetParty( pPlayer->m_uPartyId );
	if( NULL == pParty )
	{
		// 파티 찾기 실패
		SendErrorParty( ERROR_NOPARTY, pPlayer );
		return;
	}

	if( pParty->IsLeader( uidPlayer ) )
	{	
		pParty->m_nTroupeShareItem = nItemMode;
		g_dpCoreSrvr.SendPartyChangeItemMode( pPlayer->m_uPartyId, nItemMode );
	}
	else
	{
		// 단장이 아니다 그러므로 할수가 없따~
	}
}

void CDPCacheSrvr::OnPartyChangeExpMode( CAr & ar, DPID dpidCache, DPID dpidUser, u_long uBufSize )
{
	u_long uidPlayer;
	int nExpMode;
	ar >> uidPlayer >> nExpMode;
    if(ar.IsOverrun()||ar.GetRemaining()!=0||!uidPlayer||!PartyGuildLifecycleV1::ExpMode(nExpMode))return;

	CPlayer* pPlayer;
	
	CMclAutoLock	Lock( g_PlayerMng.m_AddRemoveLock );
	
	pPlayer = g_PlayerMng.GetPlayer( uidPlayer );
	
	if(!pPlayer||g_PlayerMng.GetPlayer(dpidCache,dpidUser)!=pPlayer)
	{
		// 사용자 찾기 실패
		return;
	}
	
	CParty* pParty;
	CMclAutoLock	Lock2( g_PartyMng.m_AddRemoveLock );
	
	pParty	= g_PartyMng.GetParty( pPlayer->m_uPartyId );
	if( NULL == pParty )
	{
		// 파티 찾기 실패
		SendErrorParty( ERROR_NOPARTY, pPlayer );
		return;
	}

	if( pParty->IsLeader( uidPlayer ) )
	{	
		if( pParty->m_nKindTroup == 1 )
		{
			pParty->m_nTroupsShareExp = nExpMode;
			g_dpCoreSrvr.SendPartyChangeExpMode( pPlayer->m_uPartyId, nExpMode );
		}
		else
		{
			// 이미 순회극단이 아니므로 이름을 설정할수 없따~
		}
	}
	else
	{
		// 단장이 아니다 그러므로 할수가 없따~
	}
}

void CDPCacheSrvr::OnPartyChangeTroup( CAr & ar, DPID dpidCache, DPID dpidUser, u_long uBufSize )
{
	u_long uidPlayer;
	BOOL   bSendName;
	char szPartyName[33]={0};
	ar >> uidPlayer;
	ar >> bSendName;
	if( bSendName )
		ar.ReadString( szPartyName, sizeof( szPartyName ) );
    if(ar.IsOverrun()||ar.GetRemaining()!=0||!uidPlayer||(bSendName!=TRUE&&bSendName!=FALSE)||(bSendName&&!GameNamePolicyV1::Valid(szPartyName)))return;

	CPlayer* pPlayer;
		
	CMclAutoLock	Lock( g_PlayerMng.m_AddRemoveLock );
	
	pPlayer = g_PlayerMng.GetPlayer( uidPlayer );
	
	if(!pPlayer||g_PlayerMng.GetPlayer(dpidCache,dpidUser)!=pPlayer)
	{
		// 사용자 찾기 실패
		return;
	}
	
	CParty* pParty;
	CMclAutoLock	Lock2( g_PartyMng.m_AddRemoveLock );
	
	pParty	= g_PartyMng.GetParty( pPlayer->m_uPartyId );
	if( NULL == pParty )
	{
		// 파티 찾기 실패
		SendErrorParty( ERROR_NOPARTY, pPlayer );
		return;
	}
	
	if( pParty->IsLeader( uidPlayer ) )
	{	
		if(PartyGuildLifecycleV1::AdvancedAllowed(pParty->m_nKindTroup,pParty->GetLevel()))
		{
			LPCSTR lpszPlayer = g_PartyMng.GetPartyString( uidPlayer );
            if(!bSendName){if(!GameNamePolicyV1::Valid(lpszPlayer))return;lstrcpyn(szPartyName,lpszPlayer,sizeof(szPartyName));}
            if(!g_PartyMng.CanReservePartyName(szPartyName,pParty->m_uPartyId)){
                SendErrorParty(ERROR_DIFFERNTUSERNAME,pPlayer);return;
            }
			if( lpszPlayer != NULL && 0 == strcmp( lpszPlayer, szPartyName ) )
			{
				lstrcpyn(pParty->m_sParty,lpszPlayer,sizeof(pParty->m_sParty));
				pParty->m_nKindTroup = 1;
				g_dpCoreSrvr.SendPartyChangeTroup( pParty->m_uPartyId, pParty->m_sParty );
			}
			else
			{
				{
					lstrcpyn(pParty->m_sParty,szPartyName,sizeof(pParty->m_sParty));
					pParty->m_nKindTroup = 1;
					g_dpCoreSrvr.SendPartyChangeTroup( pParty->m_uPartyId, pParty->m_sParty );						
					
					if( lpszPlayer != NULL )
					{
						g_PartyMng.RemovePartyName( uidPlayer, lpszPlayer );
					}

					g_PartyMng.AddPartyName( uidPlayer, szPartyName );
					g_dpDatabaseClient.SendAddPartyName( uidPlayer, szPartyName );
					g_dpCoreSrvr.SendPartyChangeName( pParty->m_uPartyId, szPartyName );
					lstrcpyn(pParty->m_sParty,szPartyName,sizeof(pParty->m_sParty));
				}
			}
		}
		else
		{
			// 이미 순회극단이다
		}
	}
	else
	{
		// 단장이 아니다 그러므로 할수가 없따~
	}
}

#ifdef __NEWGUILD
void CDPCacheSrvr::OnDestroyGuild( CAr & ar, DPID dpidCache, DPID dpidUser, u_long uBufSize )
{
	u_long idMaster;
	ar >> idMaster;
    if(ar.IsOverrun()||ar.GetRemaining()!=0||!idMaster)return;

	CPlayer* pMaster;
	CMclAutoLock	Lock( g_PlayerMng.m_AddRemoveLock );
//	0
	pMaster	= g_PlayerMng.GetPlayer( idMaster );
	if(!pMaster||g_PlayerMng.GetPlayer(dpidCache,dpidUser)!=pMaster)
	{
		// player not found
		return;
	}
	CGuild* pGuild;
	CMclAutoLock	Lock2( g_GuildMng.m_AddRemoveLock );
	pGuild	= g_GuildMng.GetGuild( pMaster->m_idGuild );
	if( !pGuild || FALSE == pGuild->IsMember( pMaster->uKey ) )
	{
		// guild not found
		// OR is not member
		SendDefinedText( TID_GAME_COMNOHAVECOM, pMaster->dpidCache, pMaster->dpidUser, "" );
		pMaster->m_idGuild	= 0;
		return;
	}

	if( FALSE == pGuild->IsMaster( pMaster->uKey ) )
	{
		// is not leader
		SendDefinedText( TID_GAME_COMDELNOTKINGPIN, pMaster->dpidCache, pMaster->dpidUser, "" );
		return;
	}

#ifdef __GUILDWAR
	if( pGuild->GetWar() )
	{
		SendDefinedText( TID_GAME_GUILDWARNODISMISS, pMaster->dpidCache, pMaster->dpidUser, "" );
		return;
	}
#endif	// __GUILDWAR

	CGuildMember* pMember;
	CPlayer* pPlayer;
	for( map<u_long, CGuildMember*>::iterator i = pGuild->m_mapPMember.begin();
		i != pGuild->m_mapPMember.end(); ++i )
	{
		pMember		= i->second;
		pPlayer	= g_PlayerMng.GetPlayer( pMember->m_idPlayer );
		if( pPlayer )
		{
			pPlayer->m_idGuild	= 0;
#ifdef __ADDNEWGUILD
			pPlayer->m_tGuildMember = CTime::GetCurrentTime();
			pPlayer->m_tGuildMember += CTimeSpan( 2, 0, 0, 0 );
#endif // __ADDNEWGUILD
		}
		
	}
	u_long idGuild	= pGuild->m_idGuild;
	g_GuildMng.RemoveGuild( idGuild );
	g_dpDatabaseClient.SendDestroyGuild( idGuild, idMaster );	// databaseserver
	g_dpCoreSrvr.SendDestroyGuild( idGuild );	// worldserver
}

void CDPCacheSrvr::OnAddGuildMember( CAr & ar, DPID dpidCache, DPID dpidUser, u_long uBufSize )
{
	u_long idMaster;//, idPlayer;
	GUILD_MEMBER_INFO	info;
	ar >> idMaster;// >> idPlayer;
	memset( &info, 0, sizeof(info) );
	ar.Read( &info, sizeof(GUILD_MEMBER_INFO) );
	if(ar.IsOverrun()||ar.GetRemaining()!=0||!idMaster||!info.idPlayer||idMaster==info.idPlayer)return;
	CPlayer* pMaster, *pPlayer;

	CMclAutoLock	Lock( g_PlayerMng.m_AddRemoveLock );

	pMaster	= g_PlayerMng.GetPlayer( idMaster );
	pPlayer	= g_PlayerMng.GetPlayer( info.idPlayer );
	if(!pPlayer||g_PlayerMng.GetPlayer(dpidCache,dpidUser)!=pPlayer)
		return;
	if( !pMaster )
	{
		SendDefinedText( TID_GAME_GUILDCHROFFLINE, pPlayer->dpidCache, pPlayer->dpidUser, "" );
		return;
	}

#ifdef __ADDNEWGUILD
	CTime tCurrent = CTime::GetCurrentTime();
//	tCurrent += CTimeSpan( 2, 0, 0, 0 );
	if( tCurrent < pPlayer->m_tGuildMember )
	{
		SendDefinedText( TID_GAME_GUILDNOTINCLUDE, pMaster->dpidCache, pMaster->dpidUser, "" );
		SendDefinedText( TID_GAME_GUILDNOTINCLUDE, pPlayer->dpidCache, pPlayer->dpidUser, "" );
		return;
	}
#endif // __ADDNEWGUILD
		

	CMclAutoLock	Lock2( g_GuildMng.m_AddRemoveLock );
//	1
	CGuild* pGuild	= g_GuildMng.GetGuild( pMaster->m_idGuild );
	if( !pGuild || !pGuild->IsMember( pMaster->uKey ) )
	{
		// guild not found
		SendDefinedText( TID_GAME_COMNOEXCOM, pPlayer->dpidCache, pPlayer->dpidUser, "" );
		return;
	}
/*
	if( !pGuild->IsMaster( pMaster->uKey ) )
	{
		// is not leader
		SendDefinedText( TID_GAME_COMINVATENOKINGPIN, pPlayer->dpidCache, pPlayer->dpidUser, "" );
		return;
	}
*/
#ifdef __GUILDWAR
	if( pGuild->GetWar() )
	{
		SendDefinedText( TID_GAME_GUILDWARNOINVATE, pPlayer->dpidCache, pPlayer->dpidUser, "" );
		return;
	}
#endif	// __GUILDWAR

//	2
	CGuild* pGuildtmp	= g_GuildMng.GetGuild( pPlayer->m_idGuild );
	if( pGuildtmp && pGuildtmp->IsMember( pPlayer->uKey ) )
	{
		// guild exists
		SendDefinedText( TID_GAME_COMHAVECOM, pPlayer->dpidCache, pPlayer->dpidUser, "" );
		return;
	}
	pPlayer->m_idGuild	= 0;
//	3
//	if( pGuild->GetSize() >= MAX_GM_SIZE )
	if( pGuild->GetSize() >= pGuild->GetMaxMemberSize() )
	{
		// is full
		SendDefinedText( TID_GAME_COMOVERMEMBER, pPlayer->dpidCache, pPlayer->dpidUser, "" );
		return;
	}
//
	CGuildMember* pMember	= new CGuildMember;
	pMember->m_idPlayer	= pPlayer->uKey;
	pMember->m_nMemberLv	= GUD_ROOKIE;
	pMember->m_nLevel	= info.nLevel;
	pMember->m_nJob	= info.nJob;
	pMember->m_dwSex	= info.dwSex;
	pMember->m_nMultiNo		= info.nMultiNo		= pPlayer->m_uIdofMulti;
	pMember->m_nLogin	= 1;
	if( pGuild->AddMember( pMember ) )
	{
		pPlayer->m_idGuild	= pGuild->m_idGuild;
//		g_dpCoreSrvr.SendAddGuildMember( pPlayer->uKey, pGuild->m_idGuild );
		g_dpCoreSrvr.SendAddGuildMember( info, pGuild->m_idGuild );
		g_dpDatabaseClient.SendAddGuildMember( pPlayer->uKey, pGuild->m_idGuild, pMaster->uKey );
		CPlayer* pPlayertmp;
		for( map<u_long, CGuildMember*>::iterator i = pGuild->m_mapPMember.begin();
			i != pGuild->m_mapPMember.end(); ++i )
		{
			pPlayertmp	= g_PlayerMng.GetPlayer( i->second->m_idPlayer );
			if( pPlayertmp )
			{
				if( pPlayertmp == pPlayer )
					SendGuild( pGuild, pPlayer );
				else
//					SendAddGuildMember( pPlayer->uKey, pPlayer->lpszPlayer, pGuild->m_idGuild, pPlayertmp );
					SendAddGuildMember( info, pPlayer->lpszPlayer, pGuild->m_idGuild, pPlayertmp );
			}
		}
	}
	else
	{
		SAFE_DELETE( pMember );
	}
}

void CDPCacheSrvr::OnRemoveGuildMember( CAr & ar, DPID dpidCache, DPID dpidUser, u_long uBufSize )
{
	u_long idMaster, idPlayer;
	ar >> idMaster >> idPlayer;
    if(ar.IsOverrun()||ar.GetRemaining()!=0||!idMaster||!idPlayer)return;

	CMclAutoLock	Lock( g_PlayerMng.m_AddRemoveLock );

	CPlayer* pMaster	= g_PlayerMng.GetPlayer( idMaster );
	CPlayer* pPlayer	= g_PlayerMng.GetPlayer( idPlayer );

	if(!pMaster||g_PlayerMng.GetPlayer(dpidCache,dpidUser)!=pMaster)
	{
		// player not found
		return;
	}

	CGuild* pGuild;
	CMclAutoLock	Lock2( g_GuildMng.m_AddRemoveLock );
//	1
	pGuild	= g_GuildMng.GetGuild( pMaster->m_idGuild );
	if( !pGuild || FALSE == pGuild->IsMember( pMaster->uKey ) )
	{
		// guild not found
		// OR is not member
		SendDefinedText( TID_GAME_COMLEAVENOCOM, pMaster->dpidCache, pMaster->dpidUser, "" );
		pMaster->m_idGuild		= 0;
		return;
	}

#ifdef __GUILDWAR
	if( pGuild->GetWar() )
	{
		SendDefinedText( TID_GAME_GUILDWARNOMEMBER, pMaster->dpidCache, pMaster->dpidUser, "" );
		return;
	}
#endif	// __GUILDWAR
	
	if( idMaster != idPlayer )
	{
//		2
		if( FALSE == pGuild->IsMember( idPlayer ) )
		{
			// is not member
			SendDefinedText( TID_GAME_GUILDNOTMEMBER, pMaster->dpidCache, pMaster->dpidUser, "%s", pGuild->m_szGuild );
			return;
		}
//		3
		if( FALSE == pGuild->IsMaster( idMaster ) )
		{
			// is not leader
			SendDefinedText( TID_GAME_COMLEAVENOKINGPIN, pMaster->dpidCache, pMaster->dpidUser, "" );
			return;
		}
	}
	else
	{
//		4
		if( pGuild->IsMaster( idMaster ) )
		{
			// do not remove leader
			SendDefinedText( TID_GAME_COMLEAVEKINGPIN, pMaster->dpidCache, pMaster->dpidUser, "" );
			return;
		}
	}
//
	if( pGuild->RemoveMember( idPlayer ) )
	{
		if( pPlayer )
		{
#ifdef __ADDNEWGUILD
			pPlayer->m_tGuildMember = CTime::GetCurrentTime();
			pPlayer->m_tGuildMember += CTimeSpan( 2, 0, 0, 0 );
#endif // __ADDNEWGUILD
			pPlayer->m_idGuild	= 0;
			SendRemoveGuildMember( idPlayer, pGuild->m_idGuild, pPlayer );
		}
//		
		CPlayer* pPlayertmp;
		for( map<u_long, CGuildMember*>::iterator i = pGuild->m_mapPMember.begin();
			i != pGuild->m_mapPMember.end(); ++i )
		{
			pPlayertmp	= g_PlayerMng.GetPlayer( i->second->m_idPlayer );
			if( pPlayertmp )
				SendRemoveGuildMember( idPlayer, pGuild->m_idGuild, pPlayertmp );
		}
//
		g_dpCoreSrvr.SendRemoveGuildMember( idPlayer, pGuild->m_idGuild );
		g_dpDatabaseClient.SendRemoveGuildMember( idPlayer, pGuild->m_idGuild, idMaster );
	}
}

void CDPCacheSrvr::OnGuildMemberLv( CAr & ar, DPID dpidCache, DPID dpidUser, u_long uBufSize )
{
	u_long idMaster, idPlayer;
	int nMemberLv;
	ar >> idMaster >> idPlayer >> nMemberLv;
    if(ar.IsOverrun()||ar.GetRemaining()!=0||!idMaster||!idPlayer||!PartyGuildLifecycleV1::GuildRank(nMemberLv))return;

	CMclAutoLock	Lock( g_PlayerMng.m_AddRemoveLock );

	CPlayer* pMaster	= g_PlayerMng.GetPlayer( idMaster );
	CPlayer* pPlayer	= g_PlayerMng.GetPlayer( idPlayer );

	if(!pMaster||g_PlayerMng.GetPlayer(dpidCache,dpidUser)!=pMaster)
	{
		// player not found
		return;
	}

	CMclAutoLock	Lock2( g_GuildMng.m_AddRemoveLock );
	
	CGuild* pGuild	= g_GuildMng.GetGuild( pMaster->m_idGuild );
	if( !pGuild || FALSE == pGuild->IsMember( pMaster->uKey ) )
	{
		// guild not found
		// OR is not member
		SendDefinedText( TID_GAME_COMLEAVENOCOM, pMaster->dpidCache, pMaster->dpidUser, "" );
		pMaster->m_idGuild		= 0;
		return;
	}

#ifdef __GUILDWAR
	if( pGuild->GetWar() )
	{
		SendDefinedText( TID_GAME_GUILDWARNOMEMBER, pMaster->dpidCache, pMaster->dpidUser, "" );
		return;
	}
#endif	// __GUILDWAR

//	if( FALSE == pGuild->IsMaster( idMaster ) )
//	{
//		return;
//	}
	if( FALSE == pGuild->IsMember( idPlayer ) )
	{
		// is not member
		SendDefinedText( TID_GAME_GUILDNOTMEMBER, pMaster->dpidCache, pMaster->dpidUser, "%s", pGuild->m_szGuild );
		return;
	}
	CGuildMember* pMember1	= pGuild->GetMember( idMaster );
	CGuildMember* pMember2	= pGuild->GetMember( idPlayer );
	if( pMember1->m_nMemberLv >= pMember2->m_nMemberLv )
	{
		SendDefinedText( TID_GAME_GUILDAPPOVER, pMaster->dpidCache, pMaster->dpidUser, "" );
		return;
	}
	if( pMember1->m_nMemberLv >= nMemberLv )
	{
		SendDefinedText( TID_GAME_GUILDWARRANTREGOVER, pMaster->dpidCache, pMaster->dpidUser, "" );
		return;
	}
	if( !pGuild->IsCmdCap( pMember1->m_nMemberLv, PF_MEMBERLEVEL ) )
	{
		SendDefinedText( TID_GAME_GUILDAPPNOTWARRANT, pMaster->dpidCache, pMaster->dpidUser, "" );
		return;
	}

	if( nMemberLv < 0 || nMemberLv >= 5 )
	{
		SendDefinedText( TID_GAME_GUILDWARRANTREGOVER, pMaster->dpidCache, pMaster->dpidUser, "" );
		return;
	}

	if( ( pGuild->GetMemberLvSize( nMemberLv ) + 1 ) > pGuild->GetMaxMemberLvSize( nMemberLv ) )
	{
		SendDefinedText( TID_GAME_GUILDAPPNUMOVER, pMaster->dpidCache, pMaster->dpidUser, "" );
		return;
	}

	pMember2->m_nMemberLv	= nMemberLv;
#ifdef __ADDNEWGUILD
	pMember2->m_nClass = 0;
#endif // __ADDNEWGUILD

	g_dpCoreSrvr.SendGuildMemberLv( idPlayer, nMemberLv, pGuild->m_idGuild );
	g_dpDatabaseClient.SendGuildMemberLv( idPlayer, nMemberLv );

	CGuildMember* pMember;
	CPlayer* pPlayertmp;
	for( map<u_long, CGuildMember*>::iterator i = pGuild->m_mapPMember.begin();
		i != pGuild->m_mapPMember.end(); ++i )
	{
		pMember		= i->second;
		pPlayertmp	= g_PlayerMng.GetPlayer( pMember->m_idPlayer );
		if( pPlayertmp )
			SendGuildMemberLv( idPlayer, nMemberLv, pPlayertmp );
	}
}

void CDPCacheSrvr::OnGuildAuthority( CAr & ar, DPID dpidCache, DPID dpidUser, u_long uBufSize )
{
	u_long uidPlayer, uGuildId;
	DWORD dwAuthority[MAX_GM_LEVEL];
	
	ar >> uidPlayer >> uGuildId;
	
	ar.Read( dwAuthority, sizeof(dwAuthority) );
    if(ar.IsOverrun()||ar.GetRemaining()!=0||!uidPlayer||!uGuildId)return;
	
	CMclAutoLock	Lock( g_PlayerMng.m_AddRemoveLock );
	CMclAutoLock	Lock2( g_GuildMng.m_AddRemoveLock );	
	
    CPlayer* actor=g_PlayerMng.GetPlayer(dpidCache,dpidUser);
    if(!actor||actor->uKey!=uidPlayer||actor->m_idGuild!=uGuildId)return;
	CGuild* pGuild = g_GuildMng.GetGuild( uGuildId );
	if( pGuild && pGuild->IsMaster( uidPlayer ) )
	{
#ifdef __GUILDWAR
		if( pGuild->GetWar() )
		{
			CPlayer* pPlayer	= g_PlayerMng.GetPlayer( uidPlayer );
			if( pPlayer )
				SendDefinedText( TID_GAME_GUILDWARNOMEMBER, pPlayer->dpidCache, pPlayer->dpidUser, "" );
			return;
		}
#endif	// __GUILDWAR
		memcpy( pGuild->m_adwPower, dwAuthority, sizeof(dwAuthority) );
		g_dpCoreSrvr.SendGuildAuthority( uGuildId, dwAuthority );

		// GUILD DB AUTHORITY UPDATE
		g_dpDatabaseClient.SendGuildAuthority( uGuildId, pGuild->m_adwPower );
	}
}

void CDPCacheSrvr::OnGuildSetName( CAr & ar, DPID dpidCache, DPID dpidUser, u_long uBufSize )
{
	u_long uidPlayer, uGuildId;
	char szName[MAX_G_NAME];
	
	ar >> uidPlayer >> uGuildId;
	ar.ReadString( szName, sizeof( szName ) );
    if(ar.IsOverrun()||ar.GetRemaining()!=0||!uidPlayer||!uGuildId||!GameNamePolicyV1::Valid(szName))return;

	CMclAutoLock	Lock( g_PlayerMng.m_AddRemoveLock );
	CMclAutoLock	Lock2( g_GuildMng.m_AddRemoveLock );	
	
	CPlayer* pPlayer = g_PlayerMng.GetPlayer( uidPlayer );
	if(!pPlayer||pPlayer->m_idGuild!=uGuildId||g_PlayerMng.GetPlayer(dpidCache,dpidUser)!=pPlayer)
		return;

	CGuild* pGuild = g_GuildMng.GetGuild( uGuildId );
	if( pGuild && pGuild->IsMaster( uidPlayer ) )
	{
		CString str1, str2;
		str1 = pGuild->m_szGuild;
		str2	= "";
//		str2 = pPlayer->lpszPlayer;
		if( str1 == str2 )
		{
			if( !g_GuildMng.GetGuild(szName) )
			{
                // Publish only the durable SQL result, never an optimistic name.
                g_dpDatabaseClient.SendGuildSetName(uGuildId,szName,uidPlayer);
			}
			else
			{
				// duplicated
				SendGuildError( pPlayer, 1 );
			}
		}
		else
		{
			//
		}
	}
	else
	{
		// is not master
		SendDefinedText( TID_GAME_COMDELNOTKINGPIN, pPlayer->dpidCache, pPlayer->dpidUser, "" );
	}
}

void CDPCacheSrvr::OnGuildPenya( CAr & ar, DPID dpidCache, DPID dpidUser, u_long uBufSize )
{
	u_long uidPlayer, uGuildId;
	DWORD dwType, dwPenya;

	ar >> uidPlayer >> uGuildId;
	ar >> dwType >> dwPenya;
    if(ar.IsOverrun()||ar.GetRemaining()!=0||!uidPlayer||!uGuildId||!PartyGuildLifecycleV1::GuildSalary(dwType,dwPenya))return;

	CMclAutoLock	Lock( g_PlayerMng.m_AddRemoveLock );
	CMclAutoLock	Lock2( g_GuildMng.m_AddRemoveLock );	

	CPlayer* pPlayer = g_PlayerMng.GetPlayer( uidPlayer );
	if(!pPlayer||g_PlayerMng.GetPlayer(dpidCache,dpidUser)!=pPlayer)
		return;
	
	CGuild* pGuild = g_GuildMng.GetGuild( uGuildId );
	if( pGuild && pGuild->IsMaster( uidPlayer ) )
	{
		if( 0 <= dwPenya && dwPenya < 1000000 )
		{
			pGuild->m_adwPenya[dwType] = dwPenya;
			g_dpCoreSrvr.SendGuildPenya( uGuildId, dwType, dwPenya );
			
			// GUILD DB AUTHORITY UPDATE
			g_dpDatabaseClient.SendGuildPenya( uGuildId, pGuild->m_adwPenya );
		}
		else
		{
			SendGuildError( pPlayer, 2 );
		}
	}
}

void CDPCacheSrvr::OnGuildRank( CAr & ar, DPID dpidCache, DPID dpidUser, u_long uBufSize )
{
	u_long uidPlayer;
	DWORD dwVer;
	
	ar >> uidPlayer >> dwVer;

	CMclAutoLock	Lock( g_PlayerMng.m_AddRemoveLock );

	CPlayer* pPlayer = g_PlayerMng.GetPlayer( uidPlayer );
	if( pPlayer == NULL )
		return;

	// 길드 랭크 보전 검사
	if( 0 )
	{
		SendGuildRank( pPlayer );
	}
	
}

#ifdef __ADDNEWGUILD
void CDPCacheSrvr::OnGuildClass( CAr & ar, DPID dpidCache, DPID dpidUser, u_long uBufSize )
{
	BYTE nFlag;
	u_long idMaster, idPlayer;
	ar >> nFlag >> idMaster >> idPlayer;
    if(ar.IsOverrun()||ar.GetRemaining()!=0||!idMaster||!idPlayer||idMaster==idPlayer||nFlag>1)return;

	CMclAutoLock	Lock( g_PlayerMng.m_AddRemoveLock );
	
	CPlayer* pMaster	= g_PlayerMng.GetPlayer( idMaster );
	CPlayer* pPlayer	= g_PlayerMng.GetPlayer( idPlayer );
	
	if(!pMaster||g_PlayerMng.GetPlayer(dpidCache,dpidUser)!=pMaster)
	{
		// player not found
		return;
	}
	
	CMclAutoLock	Lock2( g_GuildMng.m_AddRemoveLock );
	
	CGuild* pGuild	= g_GuildMng.GetGuild( pMaster->m_idGuild );
	if( !pGuild || FALSE == pGuild->IsMember( pMaster->uKey ) )
	{
		// guild not found
		// OR is not member
		SendDefinedText( TID_GAME_COMLEAVENOCOM, pMaster->dpidCache, pMaster->dpidUser, "" );
		pMaster->m_idGuild		= 0;
		return;
	}
	
#ifdef __GUILDWAR
	if( pGuild->GetWar() )
	{
		SendDefinedText( TID_GAME_GUILDWARNOMEMBER, pMaster->dpidCache, pMaster->dpidUser, "" );
		return;
	}
#endif	// __GUILDWAR
	
	//	if( FALSE == pGuild->IsMaster( idMaster ) )
	//	{
	//		return;
	//	}
	if( FALSE == pGuild->IsMember( idPlayer ) )
	{
		// is not member
		SendDefinedText( TID_GAME_GUILDNOTMEMBER, pMaster->dpidCache, pMaster->dpidUser, "%s", pGuild->m_szGuild );
		return;
	}
	
	CGuildMember* pMember1	= pGuild->GetMember( idMaster );
	CGuildMember* pMember2	= pGuild->GetMember( idPlayer );

	if(!pMember1||!pMember2||pMember1->m_nMemberLv>=pMember2->m_nMemberLv||!pGuild->IsCmdCap(pMember1->m_nMemberLv,PF_MEMBERLEVEL))	
	{
		SendDefinedText( TID_GAME_GUILDAPPNOTWARRANT, pMaster->dpidCache, pMaster->dpidUser, "" );
		return;
	}
	int nClass = pMember2->m_nClass;
	if( nFlag == 1 ) // UP
	{
		++nClass;
	}
	else	// DOWN
	{
		--nClass;
	}
	
	if( nClass < 0 || nClass > 2 )
	{
		return;
	}
	
	pMember2->m_nClass	= nClass;
	
	g_dpCoreSrvr.SendGuildClass( idPlayer, nClass, pGuild->m_idGuild );
	g_dpDatabaseClient.SendGuildClass( idPlayer, nClass );
	
	CGuildMember* pMember;
	CPlayer* pPlayertmp;
	for( map<u_long, CGuildMember*>::iterator i = pGuild->m_mapPMember.begin();
	i != pGuild->m_mapPMember.end(); ++i )
	{
		pMember		= i->second;
		pPlayertmp	= g_PlayerMng.GetPlayer( pMember->m_idPlayer );
		if( pPlayertmp )
			SendGuildClass( idPlayer, nClass, pPlayertmp );
	}
}

void CDPCacheSrvr::OnGuildNickName( CAr & ar, DPID dpidCache, DPID dpidUser, u_long uBufSize )
{
	u_long idMaster, idPlayer;
	char strNickName[MAX_GM_ALIAS] = {0,};
	ar >> idMaster >> idPlayer;
	ar.ReadString( strNickName, sizeof( strNickName ) );
    if(ar.IsOverrun()||ar.GetRemaining()!=0||!idMaster||!idPlayer)return;

	CMclAutoLock	Lock( g_PlayerMng.m_AddRemoveLock );
	
	CPlayer* pMaster	= g_PlayerMng.GetPlayer( idMaster );
	CPlayer* pPlayer	= g_PlayerMng.GetPlayer( idPlayer );
	
	if(!pMaster||g_PlayerMng.GetPlayer(dpidCache,dpidUser)!=pMaster)
	{
		// player not found
		return;
	}
	
	CMclAutoLock	Lock2( g_GuildMng.m_AddRemoveLock );
	
	CGuild* pGuild	= g_GuildMng.GetGuild( pMaster->m_idGuild );
	if( !pGuild || FALSE == pGuild->IsMember( pMaster->uKey ) )
	{
		// guild not found
		// OR is not member
		SendDefinedText( TID_GAME_COMLEAVENOCOM, pMaster->dpidCache, pMaster->dpidUser, "" );
		pMaster->m_idGuild		= 0;
		return;
	}
	
	if( pGuild->m_nLevel < 10 )
	{
		SendDefinedText( TID_GAME_GUILDNOTLEVEL, pMaster->dpidCache, pMaster->dpidUser, "" );
		return;
	}
	
#ifdef __GUILDWAR
	if( pGuild->GetWar() )
	{
		SendDefinedText( TID_GAME_GUILDWARNOMEMBER, pMaster->dpidCache, pMaster->dpidUser, "" );
		return;
	}
#endif	// __GUILDWAR

	if( pGuild->IsMaster( idMaster ) )
	{
		if( strlen( strNickName ) < 3 || strlen( strNickName ) >= 12 )
		{
			SendDefinedText( TID_DIAG_0011, pMaster->dpidCache, pMaster->dpidUser, "" );
			//				g_WndMng.OpenMessageBox( _T( "명칭에 3글자 이상, 16글자 이하로 입력 입력하십시오." ) );
			return;
		}
		
		CGuildMember* pMember2	= pGuild->GetMember( idPlayer );
        if(!pMember2)return;
		
		strcpy( pMember2->m_szAlias, strNickName );
		
		g_dpCoreSrvr.SendGuildNickName( idPlayer, pMember2->m_szAlias, pGuild->m_idGuild );
		g_dpDatabaseClient.SendGuildNickName( idPlayer, pMember2->m_szAlias );
		
		CGuildMember* pMember;
		CPlayer* pPlayertmp;
		for( map<u_long, CGuildMember*>::iterator i = pGuild->m_mapPMember.begin();
		i != pGuild->m_mapPMember.end(); ++i )
		{
			pMember		= i->second;
			pPlayertmp	= g_PlayerMng.GetPlayer( pMember->m_idPlayer );
			if( pPlayertmp )
				SendGuildNickName( idPlayer, pMember2->m_szAlias, pPlayertmp );
		}
	}
}
#endif // __ADDNEWGUILD

void CDPCacheSrvr::SendGuild( CGuild* pGuild, CPlayer* pPlayer )
{
	if( !pPlayer )
		return;
	BEFORESENDSOLE( ar, PACKETTYPE_GUILD, pPlayer->dpidUser );
	ar << pGuild->m_idGuild;
	pGuild->Serialize( ar, FALSE );
	SEND( ar, this, pPlayer->dpidCache );
}

void CDPCacheSrvr::SendAddGuildMember( const GUILD_MEMBER_INFO & info, const char* lpszPlayer, u_long idGuild, CPlayer* pPlayer )
{
	if( !pPlayer )
		return;

	BEFORESENDSOLE( ar, PACKETTYPE_ADD_GUILD_MEMBER, pPlayer->dpidUser );
//	ar << idPlayer << idGuild;
	ar.Write( &info, sizeof(GUILD_MEMBER_INFO) );
	ar << idGuild;
	ar.WriteString( lpszPlayer );
	SEND( ar, this, pPlayer->dpidCache );
}

void CDPCacheSrvr::SendRemoveGuildMember( u_long idPlayer, u_long idGuild, CPlayer* pPlayer )
{
	if( !pPlayer )
		return;

	BEFORESENDSOLE( ar, PACKETTYPE_REMOVE_GUILD_MEMBER, pPlayer->dpidUser );
	ar << idPlayer << idGuild;
	SEND( ar, this, pPlayer->dpidCache );
}

void CDPCacheSrvr::SendGuildMemberLv( u_long idPlayer, int nMemberLv, CPlayer* pPlayer )
{
	BEFORESENDSOLE( ar, PACKETTYPE_GUILD_MEMBER_LEVEL, pPlayer->dpidUser );
	ar << idPlayer << nMemberLv;
	SEND( ar, this, pPlayer->dpidCache );
}

#ifdef __ADDNEWGUILD
void CDPCacheSrvr::SendGuildClass( u_long idPlayer, int nClass, CPlayer* pPlayer )
{
	BEFORESENDSOLE( ar, PACKETTYPE_GUILD_CLASS, pPlayer->dpidUser );
	ar << idPlayer << nClass;
	SEND( ar, this, pPlayer->dpidCache );
}

void CDPCacheSrvr::SendGuildNickName( u_long idPlayer, LPCTSTR strNickName, CPlayer* pPlayer )
{
	BEFORESENDSOLE( ar, PACKETTYPE_GUILD_NICKNAME, pPlayer->dpidUser );
	ar << idPlayer;
	ar.WriteString( strNickName );
	SEND( ar, this, pPlayer->dpidCache );
}

#endif // __ADDNEWGUILD

void CDPCacheSrvr::SendGuildSetName( u_long idGuild, const char* szName )
{
	BEFORESENDSOLE( ar, PACKETTYPE_GUILD_SETNAME, DPID_ALLPLAYERS );
	ar << idGuild;
	ar.WriteString( szName );
	SEND( ar, this, DPID_ALLPLAYERS );
}

void CDPCacheSrvr::SendGuildMsgControl( GUILD_MSG_HEADER* pHeader, DWORD pPenya, BYTE cbCloak )
{
	BEFORESENDSOLE( ar, PACKETTYPE_GUILD_MSG_CONTROL, DPID_ALLPLAYERS );

	ar.Write( pHeader, sizeof(GUILD_MSG_HEADER) );
	ar << pPenya;
	ar << cbCloak;
	SEND( ar, this, DPID_ALLPLAYERS );
}

#ifdef __YDIALOGBOX_COLOR0309
void CDPCacheSrvr::SendGuildChat( const char* lpszPlayer, const char* sChat, CPlayer* pPlayer, OBJID objid )
#else // __YDIALOGBOX_COLOR0309
void CDPCacheSrvr::SendGuildChat( const char* lpszPlayer, const char* sChat, CPlayer* pPlayer )
#endif // __YDIALOGBOX_COLOR0309
{
	BEFORESENDSOLE( ar, PACKETTYPE_GUILD_CHAT, pPlayer->dpidUser );
#ifdef __YDIALOGBOX_COLOR0309
	ar << objid;
#endif // __YDIALOGBOX_COLOR0309
	ar.WriteString( lpszPlayer );
	ar.WriteString( sChat );
	SEND( ar, this, pPlayer->dpidCache );
}

void CDPCacheSrvr::SendGuildMemberLogin( CPlayer* pTo, BYTE nLogin, u_long uPlayerId, u_long uMultiNo )
{
	BEFORESENDSOLE( ar, PACKETTYPE_GUILD_GAMELOGIN, pTo->dpidUser );
	ar << nLogin << uPlayerId << uMultiNo;
	SEND( ar, this, pTo->dpidCache );
}

void CDPCacheSrvr::SendGuildMemberGameJoin( CPlayer * pTo, int nMaxLogin, u_long uLoginPlayerId[], u_long uLoginGuildMulti[] )
{
	BEFORESENDSOLE( ar, PACKETTYPE_GUILD_GAMEJOIN, pTo->dpidUser );
	ar << nMaxLogin;
	ar.Write( uLoginPlayerId, sizeof( u_long ) * nMaxLogin );
	ar.Write( uLoginGuildMulti, sizeof( u_long) * nMaxLogin );
	SEND( ar, this, pTo->dpidCache );
}

void CDPCacheSrvr::SendGuildError( CPlayer * pTo, int nError )
{
	BEFORESENDSOLE( ar, PACKETTYPE_GUILD_ERROR, pTo->dpidUser );
	ar << nError;
	SEND( ar, this, pTo->dpidCache );
}

void CDPCacheSrvr::SendGuildRank( CPlayer * pTo )
{
	BEFORESENDSOLE( ar, PACKETTYPE_UPDATE_GUILD_RANKING, pTo->dpidUser );
	SEND( ar, this, pTo->dpidCache );
}

#endif	// __NEWGUILD

void CDPCacheSrvr::OnAddFriend( CAr & ar, DPID dpidCache, DPID dpidUser, u_long uBufSize )
{
	u_long uidSend, uidFriend;
	BYTE nSendSex, nFriendSex;
	LONG nSendJob, nFriendJob;
	ar >> uidSend >> uidFriend;
	ar >> nSendSex >> nFriendSex;
	ar >> nSendJob >> nFriendJob;

	CPlayer* pSender;
	CPlayer* pFriend;
	
	CMclAutoLock	Lock( g_PlayerMng.m_AddRemoveLock );
	
	pSender = g_PlayerMng.GetPlayer( uidSend );
	pFriend = g_PlayerMng.GetPlayer( uidFriend );	

	BOOL	bSendFriend = FALSE;
	if( pSender )
	{
		pSender->Lock();	// lock
		
#ifdef __S0528
		if( MAX_FRIEND <= pSender->m_Messenger.GetSize() )
		{
			// 메세지 처리는 월드 서버에서 함
//			return;
			pSender->Unlock();	// unlock
		}
		else
		{
#endif // __S0528
			if( pSender->m_Messenger.AddFriend( uidFriend, nFriendJob, nFriendSex ) )
			{
				bSendFriend = TRUE;
				pSender->m_Messenger.AddDefferntFriend( uidFriend );
				pSender->Unlock();	// unlock
			}
			else
			{
				if( pFriend )
				{
					SendOneFriendState( pSender, pFriend->uKey, pFriend->m_Messenger.m_dwMyState );
				}
				// 이미 등록되어 있음.
				pSender->Unlock();	// unlock
			}
#ifdef __S0528
		}
#endif // __S0528
	}
	
	if( pFriend )
	{
		pFriend->Lock();	// lock2
#ifdef __S0528
		if( MAX_FRIEND <= pFriend->m_Messenger.GetSize() )
		{
			// 메세지 처리는 월드 서버에서 함
//			return;
			pFriend->Unlock();	// unlock2
		}
		else
		{
#endif // __S0528
			if( pFriend->m_Messenger.AddFriend( uidSend, nSendJob, nSendSex ) )
			{
				bSendFriend = TRUE;
				pFriend->m_Messenger.AddDefferntFriend( uidSend );
				pFriend->Unlock();	// unlock2
			}
			else
			{
				// 여기서 메세지를 보내줘야 함( 상태를 보내줌 )
				if( pSender )
				{
					SendOneFriendState( pFriend, pSender->uKey, pSender->m_Messenger.m_dwMyState );
				}			
				// 이미 등록되어 있음.
				pFriend->Unlock();	// unlock2
			}
#ifdef __S0528
		}
#endif // __S0528
	}

	if( bSendFriend )
	{
		g_dpCoreSrvr.SendAddFriend( uidSend, uidFriend, nSendSex, nFriendSex, nSendJob, nFriendJob );
	}
}

void CDPCacheSrvr::OnGetFriendState( CAr & ar, DPID dpidCache, DPID dpidUser, u_long uBufSize )
{
	u_long uidPlayer;
	ar >> uidPlayer;

	CPlayer* pPlayer;
	CMclAutoLock	Lock( g_PlayerMng.m_AddRemoveLock );
	pPlayer = g_PlayerMng.GetPlayer( uidPlayer );

	if( pPlayer )
		SendFriendState( pPlayer );
}

void CDPCacheSrvr::OnSetFrinedState( CAr & ar, DPID dpidCache, DPID dpidUser, u_long uBufSize )
{
	u_long uidPlayer;
	ar >> uidPlayer;

	CPlayer* pPlayer;
	CMclAutoLock	Lock( g_PlayerMng.m_AddRemoveLock );
	pPlayer		= g_PlayerMng.GetPlayer( dpidCache, dpidUser );
	if( !pPlayer || pPlayer->uKey != uidPlayer ) return;
	
	if( pPlayer )
	{
		int state;
		ar >> state;
		if( ar.IsOverrun() || ar.GetRemaining() != 0 || state < FRS_ONLINE || state >= MAX_FRIENDSTAT ) return;
		// Presence is published only from authenticated WorldServer observations.
		return;
		pPlayer->m_Messenger.m_dwMyState	= state;
		SendSetFriendState( pPlayer );
		if( pPlayer->m_Messenger.m_dwMyState != FRS_AUTOABSENT )
			g_dpCoreSrvr.SendSetFriendState( pPlayer->uKey, pPlayer->m_Messenger.m_dwMyState );
	}
}

void CDPCacheSrvr::OnFriendInterceptState( CAr & ar, DPID dpidCache, DPID dpidUser, u_long uBufSize )
{
	u_long uidPlayer, uidFriend;
	ar >> uidPlayer >> uidFriend;

	CPlayer* pPlayer, *pFriendUser;
	CMclAutoLock	Lock( g_PlayerMng.m_AddRemoveLock );

	pPlayer		= g_PlayerMng.GetPlayer( uidPlayer );
	pFriendUser		= g_PlayerMng.GetPlayer( uidFriend );

	if( !pPlayer )
		return;

	pPlayer->Lock();
	LPFRIEND pFriend	= pPlayer->m_Messenger.GetFriend( uidFriend );
	if( pFriend )
	{
		if( pFriend->dwState == FRS_BLOCK ) // 차단상태
		{
			// 차단해제를 하려고함 :: 차단해제를 하면 그넘의 상태를 가지고 와서 나에게만 보내면 됨 : 나한테만 보내줌
			if( pFriendUser )
			{
				pFriend->dwState	= pFriendUser->m_Messenger.m_dwMyState;
				SendFriendNoIntercept( pPlayer, pFriendUser, pFriend->dwState );
			}
			else
			{
				pFriend->dwState	= FRS_OFFLINE;
				SendFriendNoIntercept( pPlayer, uidFriend, pFriend->dwState );
			}

			LPFRIEND pDFriend = pPlayer->m_Messenger.GetDefferntFriend( uidFriend );
			if( pDFriend )
			{
				pDFriend->dwState = 0;
			}
		}
		else	// 차단해제 상태
		{
			// 차단을 하려고함 :: 나는 그넘을 블럭상태라고 나에게 보내주고 그넘에게는 나를 로그아웃이라고 함 : 나에게 보내주고 그넘한태두 보내줌
			pFriend->dwState	= FRS_BLOCK;
			if( pFriendUser )
			{
				SendFriendIntercept( pPlayer, pFriendUser );	
			}
			else
			{
				SendFriendIntercept( pPlayer, uidFriend );
			}
			LPFRIEND pDFriend = pPlayer->m_Messenger.GetDefferntFriend( uidFriend );
			if( pDFriend )
			{
				pDFriend->dwState = FRS_BLOCK;
			}
		}
	}
	pPlayer->Unlock();
	
#ifdef __S1008_BUG_MESSENGER
	g_dpCoreSrvr.SendFriendInterceptState( uidPlayer, uidFriend );
#endif // __S1008_BUG_MESSENGER
	
}



void CDPCacheSrvr::OnRemoveFriend( CAr & ar, DPID dpidCache, DPID dpidUser, u_long uBufSize )
{
	u_long uidPlayer, uidFriend;
	ar >> uidPlayer >> uidFriend;

	CPlayer* pPlayer, *pFriendUser;
	CMclAutoLock	Lock( g_PlayerMng.m_AddRemoveLock );
	
	pPlayer = g_PlayerMng.GetPlayer( uidPlayer );
	if( pPlayer )
	{
		pPlayer->Lock();	// lock
		if( pPlayer->m_Messenger.RemoveFriend( uidFriend ) )	// 내가 삭제 했으므로 지움
		{
			pPlayer->Unlock();	// unlock
			g_dpCoreSrvr.SendRemoveFriend( uidPlayer, uidFriend );
			g_dpDatabaseClient.SendRemoveFriend( uidPlayer, uidFriend );

			pFriendUser		= g_PlayerMng.GetPlayer( uidFriend );
			if( !pFriendUser )
				return;
			pFriendUser->Lock();	// lock2
			pFriendUser->m_Messenger.RemoveDifferntFriend( uidPlayer ); // 나를 등록했으므로 삭제 해줌(나에게 메세지를 안보내게)
			BEFORESENDSOLE( ar, PACKETTYPE_REMOVEFRIENDSTATE, pFriendUser->dpidUser );
			ar << uidPlayer;
			SEND( ar, this, pFriendUser->dpidCache );
			pFriendUser->Unlock();	// unlock2
		}
		else
		{
			pPlayer->Unlock();	// unlock
		}
	}
}

void CDPCacheSrvr::SendErrorParty( DWORD dwError, CPlayer* pPlayer )
{
	BEFORESENDSOLE( ar, PACKETTYPE_ERRORPARTY, pPlayer->dpidUser );
	ar << dwError;
	SEND( ar, this, pPlayer->dpidCache );
}

void CDPCacheSrvr::SendAddFriend( u_long uLeader, u_long uMember, LONG nLeaderJob, BYTE nLeaderSex, char * szLeaderName, CPlayer* pMember )
{
	BEFORESENDSOLE( ar, PACKETTYPE_ADDFRIENDNAMEREQEST, pMember->dpidUser );
	ar << uLeader << uMember;
	ar << nLeaderJob << nLeaderSex;
	ar.WriteString( szLeaderName );
	SEND( ar, this, pMember->dpidCache );
}

void CDPCacheSrvr::SendAddFriendNotFound( char * szMemberName, CPlayer* pLeader )
{
	BEFORESENDSOLE( ar, PACKETTYPE_ADDFRIENDNAMENOTFOUND, pLeader->dpidUser );
	ar.WriteString( szMemberName );
	SEND( ar, this, pLeader->dpidCache );
}

void CDPCacheSrvr::SendBlock( BYTE nGu, char *szName, CPlayer* pTo )
{
	BEFORESENDSOLE( ar, PACKETTYPE_BLOCK, pTo->dpidUser );
	ar << nGu;
	ar.WriteString( szName );
	SEND( ar, this, pTo->dpidCache );
}

#ifdef __NEWGUILD
// WAR
#ifdef __GUILDWAR
void CDPCacheSrvr::OnSurrender( CAr & ar, DPID dpidCache, DPID dpidUser, u_long uBufSize )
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
	{
//		not in war
		SendDefinedText( TID_GAME_GUILDWARNOETC, pPlayer->dpidCache, pPlayer->dpidUser, "" );
		return;
	}
	
	CGuild* pDecl	= g_GuildMng.GetGuild( pWar->m_Decl.idGuild );
	CGuild* pAcpt	= g_GuildMng.GetGuild( pWar->m_Acpt.idGuild );
	if( !pDecl || !pAcpt )
		return;

	if( pDecl->m_idGuild == pPlayer->m_idGuild )
	{
		CGuildMember* pMember	= pDecl->GetMember( pPlayer->uKey );
		if( pMember )
		{
			pMember->m_nSurrender++;
			pWar->m_Decl.nSurrender++;

			g_dpCoreSrvr.SendSurrender( pWar->m_idWar, idPlayer, TRUE/*bDecl*/ );	// worldserver
			g_dpDatabaseClient.SendSurrender( pWar->m_idWar, idPlayer, pDecl->m_idGuild );	// trans
			SendSurrender( pWar->m_idWar, pDecl, pAcpt, pPlayer->uKey, pPlayer->lpszPlayer, TRUE/*bDecl*/ );	// neuz

			if( pDecl->IsMaster( pPlayer->uKey ) || ( ( pWar->m_Decl.nSurrender * 100 ) / pWar->m_Decl.nSize ) > 70 )
				g_GuildWarMng.Result( pWar, pDecl, pAcpt, WR_ACPT_SR );
		}
	}
	else if( pAcpt->m_idGuild == pPlayer->m_idGuild )
	{
		CGuildMember* pMember	= pAcpt->GetMember( pPlayer->uKey );
		if( pMember )
		{
			pMember->m_nSurrender++;
			pWar->m_Acpt.nSurrender++;

			g_dpCoreSrvr.SendSurrender( pWar->m_idWar, idPlayer, FALSE/*bDecl*/ );	// world
			g_dpDatabaseClient.SendSurrender( pWar->m_idWar, idPlayer, pAcpt->m_idGuild );	// trans
			SendSurrender( pWar->m_idWar, pDecl, pAcpt, pPlayer->uKey, pPlayer->lpszPlayer, FALSE/*bDecl*/ );	// neuz

			if( pAcpt->IsMaster( pPlayer->uKey ) ||	( ( pWar->m_Acpt.nSurrender * 100 ) / pWar->m_Acpt.nSize ) > 70 )
				g_GuildWarMng.Result( pWar, pDecl, pAcpt, WR_DECL_SR );
		}
	}
	pPlayer->m_idWar	= 0;
}

void CDPCacheSrvr::SendSurrender( u_long idWar, CGuild* pDecl, CGuild* pAcpt, u_long idPlayer, const char* sPlayer, BOOL bDecl )
{
	map<u_long, CGuildMember*>::iterator i;
	for( i = pDecl->m_mapPMember.begin();	// neuz
		i != pDecl->m_mapPMember.end(); ++i )
	{
		CPlayer* pPlayer	= g_PlayerMng.GetPlayer( i->second->m_idPlayer );
		if( pPlayer )
			SendSurrender( idWar, idPlayer, sPlayer, bDecl, pPlayer );
	}
	for( i	= pAcpt->m_mapPMember.begin(); i != pAcpt->m_mapPMember.end(); ++i )
	{
		CPlayer* pPlayer	= g_PlayerMng.GetPlayer( i->second->m_idPlayer );
		if( pPlayer )
			SendSurrender( idWar, idPlayer, sPlayer, bDecl, pPlayer );
	}
}

void CDPCacheSrvr::SendSurrender( u_long idWar, u_long idPlayer, const char* sPlayer, BOOL bDecl, CPlayer* pPlayer )
{
	BEFORESENDSOLE( ar, PACKETTYPE_SURRENDER, pPlayer->dpidUser );
	ar << idWar << idPlayer;
	ar.WriteString( sPlayer );
	ar << bDecl;
	SEND( ar, this, pPlayer->dpidCache );
}

void CDPCacheSrvr::OnQueryTruce( CAr & ar, DPID dpidCache, DPID dpidUser, u_long uBufSize )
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

	CGuild* pGuild	= g_GuildMng.GetGuild( pPlayer->m_idGuild );
	if( !pGuild )
		return;

	if( !pGuild->IsMaster( pPlayer->uKey ) )
	{
		// is not master
		return;
	}

	CGuild* pGuild2	= NULL;
	if( pWar->IsDecl( pGuild->m_idGuild ) )
		pGuild2		= g_GuildMng.GetGuild( pWar->m_Acpt.idGuild );
	else
		pGuild2		= g_GuildMng.GetGuild( pWar->m_Decl.idGuild );
	if( !pGuild2 )
		return;
	CPlayer* pMaster	= g_PlayerMng.GetPlayer( pGuild2->m_idMaster );
	if( !pMaster )
	{
		// master not found
		return;
	}
	SendQueryTruce( pMaster );
}

void CDPCacheSrvr::OnAcptTruce( CAr & ar, DPID dpidCache, DPID dpidUser, u_long uBufSize )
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

	g_GuildWarMng.Result( pWar, pDecl, pAcpt, WR_TRUCE );
}

void CDPCacheSrvr::OnDeclWar( CAr & ar, DPID dpidCache, DPID dpidUser, u_long uBufSize )
{
	u_long idMaster;
	char szGuild[MAX_G_NAME];
	ar >> idMaster;
	ar.ReadString( szGuild, sizeof( szGuild ) );

	CMclAutoLock	Lock( g_PlayerMng.m_AddRemoveLock );
	
	CPlayer* pMaster	= g_PlayerMng.GetPlayer( idMaster );
	if( !pMaster )
		return;
	
	CMclAutoLock	Lock2( g_GuildMng.m_AddRemoveLock );
	CGuild* pDecl	= g_GuildMng.GetGuild( pMaster->m_idGuild );
	if( !pDecl )
	{
		SendDefinedText( TID_GAME_COMNOHAVECOM, pMaster->dpidCache, pMaster->dpidUser, "" );
		return;
	}
	if( !pDecl->IsMaster( pMaster->uKey ) )
	{
		SendDefinedText( TID_GAME_COMDELNOTKINGPIN, pMaster->dpidCache, pMaster->dpidUser, "" );
		return;
	}
#ifndef __DEV
	if( pDecl->m_nLevel < 6 )
	{
		SendDefinedText( TID_GAME_GUILDWARREQLV6, pMaster->dpidCache, pMaster->dpidUser, "" );
		return;
	}
#endif	// __DEV

	if( pDecl->GetWar() )
	{
		SendDefinedText( TID_GAME_GUILDWARSTILLNOWAR, pMaster->dpidCache, pMaster->dpidUser, "" );
		return;
	}

	CGuild* pAcpt	= g_GuildMng.GetGuild( szGuild );
	if( !pAcpt )
	{
		SendDefinedText( TID_GAME_GUILDWARNOTHINGGUILD, pMaster->dpidCache, pMaster->dpidUser, "" );
		return;
	}
#ifndef __DEV
	if( pAcpt->m_nLevel < 6 )
	{
		SendDefinedText( TID_GAME_GUILDWAROHTERLV6, pMaster->dpidCache, pMaster->dpidUser, "" );
		return;
	}
#endif	// __DEV
	CPlayer* pPlayer	= g_PlayerMng.GetPlayer( pAcpt->m_idMaster );
	if( !pPlayer )
	{
		SendDefinedText( TID_GAME_GUILDWARMASTEROFF, pMaster->dpidCache, pMaster->dpidUser, "" );
		return;
	}
#ifndef __DEV
	if( pAcpt->GetSize() < 10 )
	{
		SendDefinedText( TID_GAME_GUILDWARMEMBER10, pMaster->dpidCache, pMaster->dpidUser, "" );
		return;
	}
#endif	// __DEV
	if( pAcpt->GetWar() )
	{
		SendDefinedText( TID_GAME_GUILDWAROTHERWAR, pMaster->dpidCache, pMaster->dpidUser, "" );
		return;
	}
	if( pDecl == pAcpt )
		return;

	SendDeclWar( pDecl->m_idGuild, pMaster->lpszPlayer, pPlayer );
}

void CDPCacheSrvr::OnAcptWar( CAr & ar, DPID dpidCache, DPID dpidUser, u_long uBufSize )
{
	u_long idMaster, idDecl;
	ar >> idMaster >> idDecl;

	CMclAutoLock	Lock( g_PlayerMng.m_AddRemoveLock );
	
	CPlayer* pMaster	= g_PlayerMng.GetPlayer( idMaster );
	if( !pMaster )
		return;
	
	CMclAutoLock	Lock2( g_GuildMng.m_AddRemoveLock );
	CGuild* pAcpt	= g_GuildMng.GetGuild( pMaster->m_idGuild );
	if( !pAcpt )
	{
		SendDefinedText( TID_GAME_COMNOHAVECOM, pMaster->dpidCache, pMaster->dpidUser, "" );
		return;
	}
	if( !pAcpt->IsMaster( pMaster->uKey ) )
	{
		SendDefinedText( TID_GAME_COMDELNOTKINGPIN, pMaster->dpidCache, pMaster->dpidUser, "" );
		return;
	}
	if( pAcpt->GetWar() )
	{
		SendDefinedText( TID_GAME_GUILDWARNOREQUEST, pMaster->dpidCache, pMaster->dpidUser, "" );
		return;
	}

	CGuild* pDecl	= g_GuildMng.GetGuild( idDecl );
	if( !pDecl )
	{
		SendDefinedText( TID_GAME_GUILDWARNOFINDGUILD, pMaster->dpidCache, pMaster->dpidUser, "" );
		return;
	}

	if( pDecl == pAcpt )
	{
		return;
	}

	CPlayer* pPlayer	= g_PlayerMng.GetPlayer( pDecl->m_idMaster );
	if( !pPlayer )
	{
		// master is absent
		SendDefinedText( TID_GAME_GUILDWARMASTEROFF, pMaster->dpidCache, pMaster->dpidUser, "" );
		return;
	}
	if( pDecl->GetWar() )
	{
		SendDefinedText( TID_GAME_GUILDWAROTHERWAR, pMaster->dpidCache, pMaster->dpidUser, "" );
		return;
	}
	
	CGuildWar* pWar		= new CGuildWar;
	pWar->m_Decl.idGuild	= pDecl->m_idGuild;
	pWar->m_Decl.nSize	= pDecl->GetSize();
	pWar->m_Acpt.idGuild	= pAcpt->m_idGuild;
	pWar->m_Acpt.nSize	= pAcpt->GetSize();
	pWar->m_nFlag	= WF_WARTIME;
	pWar->m_time	= CTime::GetCurrentTime();

	u_long idWar	= g_GuildWarMng.AddWar( pWar );
	if( idWar > 0 )
	{
		pDecl->m_idWar	= idWar;
		pDecl->m_idEnemyGuild	= pAcpt->m_idGuild;
		pAcpt->m_idWar	= idWar;
		pAcpt->m_idEnemyGuild	= pDecl->m_idGuild;

		map<u_long, CGuildMember*>::iterator i;
		for( i = pDecl->m_mapPMember.begin();
				i != pDecl->m_mapPMember.end(); ++i )
		{
			CPlayer* pPlayer	= g_PlayerMng.GetPlayer( i->second->m_idPlayer );
			if( pPlayer )
				pPlayer->m_idWar	= idWar;
		}
		for( i	= pAcpt->m_mapPMember.begin(); i != pAcpt->m_mapPMember.end(); ++i )
		{
			CPlayer* pPlayer	= g_PlayerMng.GetPlayer( i->second->m_idPlayer );
			if( pPlayer )
				pPlayer->m_idWar	= idWar;
		}
		g_dpDatabaseClient.SendAcptWar( idWar, idDecl, pAcpt->m_idGuild );
		g_dpCoreSrvr.SendAcptWar( idWar, idDecl, pAcpt->m_idGuild );
		SendAcptWar( idWar, idDecl, pAcpt->m_idGuild );
	}
	else
	{
		SAFE_DELETE( pWar );
	}
}

void CDPCacheSrvr::SendDeclWar( u_long idDecl, const char* pszMaster, CPlayer* pPlayer )
{
	BEFORESENDSOLE( ar, PACKETTYPE_DECL_GUILD_WAR, pPlayer->dpidUser );
	ar << idDecl;
	ar.WriteString( pszMaster );
	SEND( ar, this, pPlayer->dpidCache );
}

void CDPCacheSrvr::SendAcptWar( u_long idWar, u_long idDecl, u_long idAcpt )
{
	BEFORESENDSOLE( ar, PACKETTYPE_ACPT_GUILD_WAR, DPID_ALLPLAYERS );
	ar << idWar << idDecl << idAcpt;
	SEND( ar, this, DPID_ALLPLAYERS );
}

void CDPCacheSrvr::SendWarEnd( u_long idWar, int nWptDecl, int nWptAcpt, int nType )
{
	BEFORESENDSOLE( ar, PACKETTYPE_WAR_END, DPID_ALLPLAYERS );
	ar << idWar << nWptDecl << nWptAcpt << nType;
	SEND( ar, this, DPID_ALLPLAYERS );
}

void CDPCacheSrvr::SendWarDead( u_long idWar, const char* lpszPlayer, BOOL bDecl, CPlayer* pPlayer )
{
	BEFORESENDSOLE( ar, PACKETTYPE_WAR_DEAD, pPlayer->dpidUser );
	ar << idWar;
	ar.WriteString( lpszPlayer );
	ar << bDecl;
	SEND( ar, this, pPlayer->dpidCache );
}

void CDPCacheSrvr::SendQueryTruce( CPlayer* pPlayer )
{
	BEFORESENDSOLE( ar, PACKETTYPE_QUERY_TRUCE, pPlayer->dpidUser );
	SEND( ar, this, pPlayer->dpidCache );
}
#endif	// __GUILDWAR

void CDPCacheSrvr::OnAddVote( CAr & ar, DPID dpidCache, DPID dpidUser, u_long uBufSize )
{
	char szTitle[MAX_BYTE_VOTETITLE];
	char szQuestion[MAX_BYTE_VOTEQUESTION];
	char szSelections[4][MAX_BYTE_VOTESELECT];

	u_long idGuild, idPlayer;

	ar >> idGuild;
	ar >> idPlayer;
	ar.ReadString( szTitle, sizeof( szTitle ) );
	ar.ReadString( szQuestion, sizeof( szQuestion ) );
	for( int i=0; i<4; ++i )
	{
		ar.ReadString( szSelections[i], sizeof( szSelections[i] ) );
	}

	TRACE("PACKETTYPE_NC_ADDVOTE guild:%d idPlayer:%d\n", idGuild, idPlayer);
	TRACE("title:%s question:%s %s %s %s %s ", szTitle, szQuestion, 
		szSelections[0], szSelections[1], szSelections[2], szSelections[3]);

	////////////////////////////////////////////////////////////////////

	CMclAutoLock	Lock2( g_GuildMng.m_AddRemoveLock );	
	
	CGuild* pGuild = g_GuildMng.GetGuild( idGuild );
	if( pGuild && pGuild->IsMaster( idPlayer ) )
	{
		g_dpDatabaseClient.SendAddVote( idGuild, szTitle, szQuestion, szSelections );
		// 디비의 응답을 받아서 처리한다. CDPDatabaseClient::OnAddVoteResult()
	}	
}

void CDPCacheSrvr::OnRemoveVote( CAr & ar, DPID dpidCache, DPID dpidUser, u_long uBufSize )
{
	u_long idVote;
	u_long idGuild, idPlayer;

	ar >> idGuild;
	ar >> idPlayer;
	ar >> idVote;
	
	TRACE("PACKETTYPE_NC_REMOVEVOTE guild:%d idPlayer:%d idVote:%d\n", idGuild, idPlayer, idVote);

	////////////////////////////////////////////////////////////////////

	CMclAutoLock	Lock2( g_GuildMng.m_AddRemoveLock );	
	
	CGuild* pGuild = g_GuildMng.GetGuild( idGuild );
	if( pGuild && pGuild->IsMaster( idPlayer ) && pGuild->FindVote( idVote ) )
	{
		g_dpDatabaseClient.SendRemoveVote( idVote );
		pGuild->ModifyVote( idVote, REMOVE_VOTE, 0 );
		
		g_dpCoreSrvr.SendAddRemoveVote( idGuild, idVote );		// 모든 월드서버에 알린다.
	}	
}

void CDPCacheSrvr::OnCloseVote( CAr & ar, DPID dpidCache, DPID dpidUser, u_long uBufSize )
{
	u_long idGuild, idPlayer;
	u_long idVote;

	ar >> idGuild;
	ar >> idPlayer;
	ar >> idVote;

	TRACE("PACKETTYPE_NC_CLOSEVOTE guild:%d idPlayer:%d idVote:%d\n", idGuild, idPlayer, idVote);

	////////////////////////////////////////////////////////////////////

	CMclAutoLock	Lock2( g_GuildMng.m_AddRemoveLock );	
	
	CGuild* pGuild = g_GuildMng.GetGuild( idGuild );
	CGuildVote* pVote = pGuild->FindVote( idVote );
	if( pGuild && pGuild->IsMaster( idPlayer ) && pVote )
	{
		if( pVote->IsCompleted() )	// 완료된 상태인가?
			return;

		g_dpDatabaseClient.SendCloseVote( idVote );
		pVote->SetComplete();

		g_dpCoreSrvr.SendAddCloseVote( idGuild, idVote );		// 모든 월드서버에 알린다.
	}	
}

void CDPCacheSrvr::OnCastVote( CAr & ar, DPID dpidCache, DPID dpidUser, u_long uBufSize )
{
	u_long idGuild, idPlayer;
	u_long idVote;
	BYTE cbSelection;

	ar >> idGuild;
	ar >> idPlayer;
	ar >> idVote;
	ar >> cbSelection;

	TRACE("PACKETTYPE_NC_CASTVOTE guild:%d idPlayer:%d idVote:%d selection:%d\n", idGuild, idPlayer, idVote, cbSelection);
	if( cbSelection > 3 )
		return;

	////////////////////////////////////////////////////////////////////

	CMclAutoLock	Lock( g_PlayerMng.m_AddRemoveLock );
	CMclAutoLock	Lock2( g_GuildMng.m_AddRemoveLock );	
	
	CGuild* pGuild = g_GuildMng.GetGuild( idGuild );
	CGuildVote* pVote = pGuild->FindVote( idVote );
	CGuildMember* pMember = pGuild->GetMember( idPlayer );

	if( pGuild && pMember && pVote )
	{
		if( pVote->IsCompleted() )					// 완료된 상태인가?
			return;

		if( pMember->m_idSelectedVote == idVote )	// 이미 투표했던가?
			return;

		GUILD_VOTE_SELECT& select = pVote->GetVoteSelect( cbSelection );
		if( select.szString == '\0' )				// 빈문자열은 투표불가 		
			return;

		g_dpDatabaseClient.SendCastVote( idVote, cbSelection );
		
		pMember->m_idSelectedVote = idVote;

		g_dpCoreSrvr.SendAddCastVote( idGuild, idVote, cbSelection );		// 모든 월드서버에 알린다.
	}	
}

#endif	// __NEWGUILD

#if defined(__NEWGUILD) && defined(__H0621_GUILDRANK__)
void CDPCacheSrvr::SendUpdateGuildRank()
{
	BEFORESENDSOLE( ar, PACKETTYPE_UPDATE_GUILD_RANKING, DPID_ALLPLAYERS );

	CGuildRank::Instance()->Serialize( ar );

	SEND( ar, this, DPID_ALLPLAYERS );
}
#endif

#ifdef __CHARGEDITEM0728
void CDPCacheSrvr::SendBuyingInfo( PBUYING_INFO2 pbi2, CPlayer* pPlayer )
{
	BEFORESENDSOLE( ar, PACKETTYPE_BUYING_INFO, pPlayer->dpidUser );
	ar.Write( (void*)pbi2, sizeof(BUYING_INFO2) );
	SEND( ar, this, pPlayer->dpidCache );
}
#endif	// __CHARGEDITEM0728

#ifdef __INSTANCE_DUNGEON
void CDPCacheSrvr::OnRuneq( CAr & ar, DPID dpidCache, DPID dpidUser, u_long uBufSize )
{
	DWORD dwWorldId, dwAddId;
	ar >> dwWorldId >> dwAddId;

	m_apServer.m_AddRemoveLock.Enter();	// lock1

	CServerDesc* pServer	= m_apServer.GetAt( dpidCache );
	if( pServer )
	{
		if( !SendRuneq( dwWorldId, dwAddId, dpidCache ) )
		{
			m_apServer.m_AddRemoveLock.Leave();		// unlock1

			CMclAutoLock	Lock( g_dpCoreSrvr.m_apServer.m_AddRemoveLock );	// lock2

			DPID dpid	= g_dpCoreSrvr.GetWorldSrvrDPID( EQ_KEY );
//			ASSERT( dpid != 0xffffffff );
			if( dpid == DPID_UNKNOWN )
			{
				// error
				return;
			}
			g_dpCoreSrvr.SendRuneq( dwWorldId, dwAddId, dpid );
		}
		else
		{
			m_apServer.m_AddRemoveLock.Leave();		// unlock1
		}
	}
	else
	{
		m_apServer.m_AddRemoveLock.Leave();		// unlock1
	}
}

BOOL CDPCacheSrvr::SendRuneq( DWORD dwWorldId, DWORD dwAddId, DPID dpid )
{
	BOOL bFind	= ( dpid == DPID_UNKNOWN );
	CMyBucket<CServerDesc*>* pFind	= NULL;
	CMyBucket<CServerDesc*>* pBucket	= m_apServer.GetFirstActive();
	while( pBucket )
	{
		if( bFind )
		{
			pFind	= pBucket;
			break;
		}
		else
		{
			if( pBucket->m_dwKey == dpid )
				bFind	= TRUE;
		}
		pBucket		= pBucket->pNext;
	}
	if( pBucket )
	{
		BEFORESENDSOLE( ar, PACKETTYPE_RUNEQ, DPID_UNKNOWN );
		ar << dwWorldId << dwAddId;
		SEND( ar, this, pBucket->m_dwKey );
		return TRUE;
	}
	return FALSE;
}
#endif	// __INSTANCE_DUNGEON

#ifdef __J0519
void CDPCacheSrvr::SendSetPlayerName( u_long idPlayer, const char* lpszPlayer )
{
	BEFORESENDSOLE( ar, PACKETTYPE_QUERYSETPLAYERNAME, DPID_ALLPLAYERS );
	ar << idPlayer;
	ar.WriteString( lpszPlayer );
	SEND( ar, this, DPID_ALLPLAYERS );
}
#endif	// __J0519

#ifdef __J0601
void CDPCacheSrvr::SendSnoop( const char* lpszString, CPlayer* pSnoop )
{
	BEFORESENDSOLE( ar, PACKETTYPE_SNOOP, pSnoop->dpidUser );
	ar.WriteString( lpszString );
	SEND( ar, this, pSnoop->dpidCache );
}
#endif	// __J0601

CDPCacheSrvr	g_DPCacheSrvr;
void CDPCacheSrvr::OnCommandWorldRoute(CAr& ar, DPID cache, DPID user, u_long)
{
    u_long id, worldKey; DWORD auth, revision; __int64 session;
    ar >> id >> auth >> session >> revision >> worldKey;
    if (ar.IsOverrun() || ar.GetRemaining()!=0) return;
    CMclAutoLock players(g_PlayerMng.m_AddRemoveLock);
    CPlayer* player=g_PlayerMng.GetPlayer(cache,user);
    if (!player || player->uKey!=id || g_PlayerMng.GetPlayer(id)!=player) return;
#ifdef __INSTANCE_DUNGEON
    CMclAutoLock worlds(g_dpCoreSrvr.m_apServer.m_AddRemoveLock);
#else
    CMclAutoLock worlds(g_dpCoreSrvr.m_AccessLock);
#endif
    DPID owner=worldKey ? g_dpCoreSrvr.GetWorldSrvrDPID(worldKey) : DPID_UNKNOWN;
    if (worldKey && owner==DPID_UNKNOWN) return;
    if (player->m_commandRoute.Bind(auth,session,revision,owner))
        g_dpCoreSrvr.RetryGMCommandResults();
}

void CDPCacheSrvr::OnGMCommandResult(CAr& ar,DPID cache,DPID,u_long)
{
    g_dpCoreSrvr.HandleGMCommandResult(ar,cache,TRUE);
}

void CDPCacheSrvr::SendGMInfoResult(CPlayer* actor,DWORD packetType,CAr& payload)
{
    if(!actor || actor->m_commandRoute.session<=0 || actor->m_commandRoute.revision<=1 ||
        actor->m_commandRoute.owner==DPID_UNKNOWN ||
        g_PlayerMng.GetPlayer(actor->dpidCache,actor->dpidUser)!=actor) return;
    if(packetType!=PACKETTYPE_GETPLAYERADDR && packetType!=PACKETTYPE_GETPLAYERCOUNT &&
        packetType!=PACKETTYPE_GETCOREPLAYER && packetType!=PACKETTYPE_GMSAY) return;
    int bytes=0; LPBYTE buffer=payload.GetBuffer(&bytes);
    if(bytes<0 || bytes>1024*1024) return;
    BEFORESENDSOLE(out,PACKETTYPE_GM_INFO_RESULT,actor->dpidUser);
    out << actor->uKey << actor->m_commandRoute.authKey << actor->m_commandRoute.session
        << (actor->m_commandRoute.revision-1) << packetType << (DWORD)bytes;
    out.Write(buffer,bytes); SEND(out,this,actor->dpidCache);
}
