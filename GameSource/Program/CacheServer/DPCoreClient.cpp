#include "StdAfx.h"
#include "WorldAttachmentV1.h"
#include "CharacterHandoffV1.h"
#include <vector>
#include "DPCacheSrvr.h"
#include "DPClient.h"
#include "DPCoreClient.h"
#include "ServerDesc.h"
#include "MyTrace.h"
#include "Player.h"

#ifdef __TRACE1027
#include "..\_UnhandledException\exceptionhandler.h"
#endif	// __TRACE1027

extern CDPCacheSrvr		g_DPCacheSrvr;
extern	CDPClientArray	g_DPClientArray;
extern	CPlayerMng	g_PlayerMng;
extern	CMyTrace	g_MyTrace;

CDPCoreClient::CDPCoreClient()
{
	BEGIN_MSG;
	ON_MSG( PACKETTYPE_PROCSERVER_LIST, &CDPCoreClient::OnProcServerList );
	ON_MSG( PACKETTYPE_LOAD_WORLD, &CDPCoreClient::OnProcServer );
	ON_MSG( PACKETTYPE_JOIN, &CDPCoreClient::OnJoin );
	ON_MSG( PACKETTYPE_LEAVE, &CDPCoreClient::OnLeave );
	ON_MSG( PACKETTYPE_DESTROY_ALLPLAYERS, &CDPCoreClient::OnDestroyAllPlayers );
	ON_MSG( PACKETTYPE_KILLPLAYER, &CDPCoreClient::OnKillPlayer );
    ON_MSG(PACKETTYPE_GM_INFO_RESULT,&CDPCoreClient::OnGMInfoResult);
#ifdef __INSTANCE_DUNGEON
	ON_MSG( PACKETTYPE_RUNEQ, &CDPCoreClient::OnRuneq );
#endif	// __INSTANCE_DUNGEON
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
				g_MyTrace.Add( CMyTrace::Key( "main" ), TRUE, "destroy player or group." );
				break;
			}
		case DPSYS_SESSIONLOST:
			{
				g_MyTrace.Add( CMyTrace::Key( "main" ), TRUE, "session lost." );
				break;
			}
	}
}

void CDPCoreClient::UserMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID idFrom )
{
	static size_t	nSize	= sizeof(DPID);

	LPBYTE lpBuf	= (LPBYTE)lpMsg + nSize;
	ULONG	uBufSize	= dwMsgSize - nSize;
	DPID dpidUser	= *(UNALIGNED LPDPID)lpMsg;

	CAr ar( lpBuf, uBufSize );
	GETTYPE( ar );

#ifdef __TRACE1027
	ADDERRORSEQ( 2, dw );
#endif	// __TRACE1027

	void ( theClass::*pfn )( theParameters )	=	GetHandler( dw );
	
	if( pfn )
		( this->*( pfn ) )( ar, dpidUser );
	else
	{
		switch( dw )
		{
			case PACKETTYPE_SUMMONPLAYER:
			case PACKETTYPE_TELEPORTPLAYER:
			case PACKETTYPE_MODIFYMODE:
#ifdef __CHARGEDITEM0728
			case PACKETTYPE_BUYING_INFO:
#endif	// __CHARGEDITEM0728
				{
					CMclAutoLock	Lock( g_PlayerMng.m_AddRemoveLock );
					CDPClient* pClient	= g_PlayerMng.GetClient( dpidUser );
					if( pClient )
						pClient->SendToServer( dpidUser, lpMsg, dwMsgSize );
					break;
				}
			default:
				g_DPCacheSrvr.Send( lpBuf, uBufSize, dpidUser );
				break;
		}
	}
}

void CDPCoreClient::SendHdr( DPID dpid, DWORD dwHdr )
{
	BEFORESENDSOLE( ar, dwHdr, dpid );
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPCoreClient::SendAddPlayer( DPID dpid, const CPlayer* pPlayer, CMessenger & messenger )
{
	BEFORESENDSOLE( ar, PACKETTYPE_JOIN, dpid );
	
	ar << pPlayer->m_dwAuthKey;
	ar << pPlayer->m_idPlayer;
	ar << pPlayer->m_idParty;
#ifdef __NEWGUILD
	ar << pPlayer->m_idGuild;
#ifdef __GUILDWAR
	ar << pPlayer->m_idWar;
#endif	// __GUILDWAR
#endif	// __NEWGUILD
	ar << pPlayer->m_uIdofMulti;
	messenger.Serialize( ar );
	ar.WriteString( pPlayer->m_lpszPlayer );
	ar.WriteString( pPlayer->m_lpAddr );
    ar.WriteString(pPlayer->m_lpszAccount);

	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPCoreClient::SendRemovePlayer( DPID dpidUser,DWORD key,__int64 generation )
{
	BEFORESENDSOLE( ar, PACKETTYPE_DESTROY_PLAYER, dpidUser );
    ar << key << generation;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPCoreClient::OnProcServerList( CAr & ar, DPID )
{
	CServerDesc *pServer;
	short nSize;

	ar >> nSize;
	int i = 0;
for( i = 0; i < nSize; i++ )
	{
		pServer		= new CServerDesc;
		pServer->Serialize( ar );

		if( !g_DPClientArray.Connect( pServer ) ) {
			SAFE_DELETE( pServer );
		}
	}
	g_MyTrace.AddLine( '-' );
}

void CDPCoreClient::OnProcServer( CAr & ar, DPID )
{
	CServerDesc* pServer	= new CServerDesc;
	pServer->Serialize( ar );
	if( !g_DPClientArray.Connect( pServer ) ) {
		SAFE_DELETE( pServer );
	}
}

void CDPCoreClient::OnJoin( CAr & ar, DPID dpid )
{
	CMclAutoLock	Lock( g_PlayerMng.m_AddRemoveLock );
	CPlayer* pPlayer	= g_PlayerMng.GetPlayer( dpid );
	if( pPlayer )
	{
		DWORD dwAuthKey;
		BYTE f;
		ar >> dwAuthKey;
		ar >> f;
        __int64 commandSession=0;
        ar >> commandSession;
        if(ar.IsOverrun() || ar.GetRemaining()!=0 || f>1 || (f && commandSession<=0) || (!f && commandSession!=0))return;
        if(pPlayer->m_commandSession>0)return; // already joined; duplicate reply
		if( pPlayer->m_dwAuthKey == dwAuthKey )
		{
			if( f )
			{
			#if !defined(__BUGFIX_POS0519)
				if( pPlayer->m_vPos.x < 100.0f || pPlayer->m_vPos.x > 15260.0f || pPlayer->m_vPos.z < 100.0f || pPlayer->m_vPos.z > 15260.0f )
					pPlayer->m_vPos	= D3DXVECTOR3( 6971.984f, 100.0f, 3336.884f );
			#endif

			#ifdef __MSVR
				#if !defined(__BUGFIX_POS0519)
				CDPClient* pClient	= g_DPClientArray.GetClient( pPlayer->m_uIdofMulti, pPlayer->m_dwWorldID, pPlayer->m_vPos );
				#else
				CDPClient* pClient	= g_DPClientArray.GetClient( pPlayer->m_uIdofMulti, pPlayer->m_dwWorldID, D3DXVECTOR3(0.0f, 0.0f, 0.0f) );
				#endif
			#else	// __MSVR
				CDPClient* pClient	= g_DPClientArray.GetClient( pPlayer->m_dwWorldID, pPlayer->m_vPos );
			#endif	// __MSVR
				if( pClient )
				{
					pPlayer->m_pClient	= pClient;
                    pPlayer->m_commandSession=commandSession;
                    pPlayer->m_commandRevision=0;
                    SendCommandWorldRoute(pPlayer,FALSE);
					pClient->SendJoin( pPlayer );
#ifdef __DOS1101
					pPlayer->m_dwTick	= 0xffffffff;	//
#endif	// __DOS1101
				}
				else
				{
					DestroyPlayer( dpid );

					#if !defined(__BUGFIX_POS0519)
						WriteLog( "OnJoin(): pClient not found, %d, %s, %d, %f, %f, %f",
							pPlayer->m_idPlayer, pPlayer->m_lpszPlayer,
							pPlayer->m_dwWorldID,
							pPlayer->m_vPos.x, pPlayer->m_vPos.y, pPlayer->m_vPos.z );
					#else
						WriteLog( "OnJoin(): pClient not found id:%d name:%s, world:%d",
							pPlayer->m_idPlayer, pPlayer->m_lpszPlayer,	pPlayer->m_dwWorldID );
					#endif
				}
			}
			else
			{
				WriteLog( "OnJoin(): recv 0 from CORE, %d, %s", pPlayer->m_idPlayer, pPlayer->m_lpszPlayer );
				DestroyPlayer( dpid );
			}
		}
		else
		{
			WriteLog( "OnJoin(): Different dwAuthKey" );
		}
	}
	else
	{
		WriteLog( "OnJoin(): player not found" );
	}
}

void CDPCoreClient::OnLeave( CAr & ar, DPID dpid )
{
    DWORD key=0;__int64 generation=0;ar >> key >> generation;
    if(ar.IsOverrun()||ar.GetRemaining()!=0||generation<=0)return;
    CMclAutoLock lock(g_PlayerMng.m_AddRemoveLock);
    CPlayer* player=g_PlayerMng.GetPlayer(dpid);
    if(player && SessionCleanupV1::Matches(player->m_dwAuthKey,key) &&
       (!player->m_commandSession || CharacterHandoffV1::Route(player->m_dwAuthKey,key,player->m_commandSession,generation)))
        g_DPCacheSrvr.DestroyPlayer(dpid);
    else WriteLog("CACHE_STALE_CORE_LEAVE_IGNORED");
}

void CDPCoreClient::OnDestroyAllPlayers( CAr & ar, DPID dpid )
{
	g_PlayerMng.DestroyPlayer( NULL );
}

void CDPCoreClient::OnKillPlayer(CAr& ar,DPID dpid)
{
    GMCommand::Context context;
    if (!GMCommand::Read(ar,context) || ar.GetRemaining()!=0 || context.kind!=GMCommand::KICK) return;
    CMclAutoLock lock(g_PlayerMng.m_AddRemoveLock);
    CPlayer* player=g_PlayerMng.GetPlayer(dpid);
    if (!player || player->m_idPlayer!=context.subjectId || player->m_dwAuthKey!=context.subjectAuth ||
        player->m_commandSession!=context.subjectSession ||
        context.subjectHandoff==0xffffffff || player->m_commandRevision!=context.subjectHandoff+1)
    { SendGMCommandResult(context,GMCommand::STALE); return; }
    BOOL requested=g_DPCacheSrvr.DestroyPlayer(dpid);
    SendGMCommandResult(context,requested?GMCommand::REQUESTED:GMCommand::FAILED);
}

#ifdef __INSTANCE_DUNGEON
void CDPCoreClient::OnRuneq( CAr & ar, DPID )
{
	DWORD dwWorldId, dwAddId;
	ar >> dwWorldId >> dwAddId;

	CMclAutoLock Lock1( g_DPClientArray.m_AddRemoveLock );	// lock1

	CDPClient* pClient	= g_DPClientArray.GetClient( EQ_KEY );
	if( pClient )
	{
		CMclAutoLock	Lock2( pClient->m_pServer->m_AddRemoveLock );	// lock2
		CJurisdiction* pSrc		= pClient->m_pServer->GetJurisdiction( dwWorldId );
		CJurisdiction* pReplica		= new CJurisdiction( pSrc, dwAddId );
		pClient->m_pServer->m_lspJurisdiction.push_back( pReplica );
		SendRuneq( dwWorldId, dwAddId );
	}
	else
	{
		// error
	}
}

void CDPCoreClient::SendRuneq( DWORD dwWorldId, DWORD dwAddId )
{
	BEFORESENDSOLE( ar, PACKETTYPE_RUNEQ, DPID_UNKNOWN );
	ar << dwWorldId << dwAddId;
	SEND( ar, this, DPID_SERVERPLAYER );
}
#endif	// __INSTANCE_DUNGEON

CDPCoreClient	g_DPCoreClient;
void CDPCoreClient::SendCommandWorldRoute(CPlayer* player, BOOL ready)
{
    if (!player || !player->m_pClient || !player->m_pClient->m_pServer ||
        !player->m_commandSession || player->m_commandRevision==0xffffffff) return;
#ifdef __MSVR
    u_long key=player->m_pClient->m_pServer->GetKey();
#else
    u_long key=player->m_pClient->m_pServer->m_uKey;
#endif
    if (!ready) key=0; // zero is the explicit handoff/unbound message.
    BEFORESENDSOLE(out, PACKETTYPE_COMMAND_WORLD_ROUTE, player->m_dpid);
    ++player->m_commandRevision;
    if(!ready)player->m_worldAttachment=player->m_commandRevision;
    out << player->m_idPlayer << player->m_dwAuthKey << player->m_commandSession
        << player->m_commandRevision << key;
    SEND(out, this, DPID_SERVERPLAYER);
}

void CDPCoreClient::SendGMCommandResult(const GMCommand::Context& context,BYTE status)
{
    if (!GMCommand::Valid(context) || status>GMCommand::REQUESTED) return;
    BEFORESENDSOLE(out,PACKETTYPE_GM_COMMAND_RESULT,DPID_UNKNOWN);
    GMCommand::Write(out,context);
    out << status << (DWORD)0 << (u_long)0;
    SEND(out,this,DPID_SERVERPLAYER);
}

void CDPCoreClient::OnGMInfoResult(CAr& ar,DPID userId)
{
    u_long operatorId; DWORD auth,handoff,inner,size; __int64 session;
    ar >> operatorId >> auth >> session >> handoff >> inner >> size;
    if (ar.IsOverrun() || size>1024*1024 || size!=ar.GetRemaining() ||
        (inner!=PACKETTYPE_GETPLAYERADDR && inner!=PACKETTYPE_GETPLAYERCOUNT &&
         inner!=PACKETTYPE_GETCOREPLAYER && inner!=PACKETTYPE_GMSAY)) return;
    CMclAutoLock lock(g_PlayerMng.m_AddRemoveLock);
    CPlayer* player=g_PlayerMng.GetPlayer(userId);
    if (!player || player->m_idPlayer!=operatorId || player->m_dwAuthKey!=auth ||
        player->m_commandSession!=session || handoff==0xffffffff ||
        player->m_commandRevision!=handoff+1) return;
    std::vector<BYTE> payload(size);
    if (size) ar.Read(&payload[0],size);
    if (ar.IsOverrun()) return;
    BEFORESEND(out,inner);
    if (size) out.Write(&payload[0],size);
    SEND(out,&g_DPCacheSrvr,userId);
}
