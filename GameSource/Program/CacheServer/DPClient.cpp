#include "stdafx.h"
#include "WorldAttachmentV1.h"

#include "DPCacheSrvr.h"
#include "DPCoreClient.h"
#include "DPClient.h"
#include "Player.h"
extern CDPCoreClient g_DPCoreClient;
#include "ServerDesc.h"
#include "MyTrace.h"
#ifdef __TRACE1027
#include "..\_UnhandledException\exceptionhandler.h"
#endif	// __TRACE1027

extern	CPlayerMng	g_PlayerMng;
extern	CDPCacheSrvr		g_DPCacheSrvr;
extern	CMyTrace	g_MyTrace;

CDPClientArray	g_DPClientArray;

CDPClient::CDPClient()
{
	BEGIN_MSG;
//	ON_MSG( PACKETTYPE_CONTROL, &CDPClient::OnControl );
	ON_MSG( PACKETTYPE_REPLACE, &CDPClient::OnReplace );
    ON_MSG(PACKETTYPE_COMMAND_WORLD_READY, &CDPClient::OnCommandWorldReady);
#ifdef __BUGFIX_ROLLBACK1207
	ON_MSG( PACKETTYPE_QUERY_DESTROY_PLAYER, &CDPClient::OnQueryDestroyPlayer );
#endif	// __BUGFIX_ROLLBACK1207

	m_pServer	= NULL;
	pNext		= NULL;
}

CDPClient::~CDPClient()
{

}

void CDPClient::SysMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID idFrom )
{
	switch( lpMsg->dwType )
	{
		case DPSYS_DESTROYPLAYERORGROUP:
			{
				LPDPMSG_DESTROYPLAYERORGROUP lpDestroyPlayer	= (LPDPMSG_DESTROYPLAYERORGROUP)lpMsg;
				g_DPClientArray.Remove( this );
				break;
			}
//		case DPSYS_SESSIONLOST:
//			{
//				LPDPMSG_SESSIONLOST lpSessionLost	= (LPDPMSG_SESSIONLOST)lpMsg;
//				break;
//			}
	}
}

void CDPClient::UserMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID idFrom )
{
    if(!lpMsg||dwMsgSize<sizeof(DPID)+sizeof(DWORD))return;
	static size_t	nSize	= sizeof(DPID);

	LPBYTE lpBuf	= (LPBYTE)lpMsg + nSize;
	ULONG	uBufSize	= dwMsgSize - nSize;
	DPID dpidUser	= *(UNALIGNED LPDPID)lpMsg;

	CAr ar( lpBuf, uBufSize );
	GETTYPE( ar );

#ifdef __TRACE1027
	ADDERRORSEQ( 1, dw );
#endif	// __TRACE1027

	void ( theClass::*pfn )( theParameters )	=	GetHandler( dw );
	
	if( pfn ) {
		( this->*( pfn ) )( ar, dpidUser, lpMsg, dwMsgSize );
	}
	else {
		g_DPCacheSrvr.Send( lpBuf, uBufSize, dpidUser );
	}
}
/*
void CDPClient::OnControl( CAr & ar, DPID dpidUser, LPVOID lpBuffer, u_long uBufSize )	
{
	CMclAutoLock Lock( g_PlayerMng.m_AddRemoveLock );

	CPlayer* pPlayer	= g_PlayerMng.GetPlayer( dpidUser );
	if( pPlayer )
	{
		CDPClient* pClienttmp	= pPlayer->m_pClient;
		pPlayer->m_pClient	= this;
		ASSERT( pClienttmp );
		pClienttmp->Send( lpBuffer, uBufSize, DPID_SERVERPLAYER );
	}
}
*/

void CDPClient::OnReplace( CAr & ar, DPID dpidUser, LPVOID lpBuffer, u_long uBufSize )
{
	DWORD dwWorldID;
	D3DXVECTOR3 vPos;

	ar >> dwWorldID;
	ar >> vPos;
#ifdef __MSVR
	u_long uIdofMulti;
	ar >> uIdofMulti;
#endif	// __MSVR
    if (ar.IsOverrun()) return;

	if( dpidUser != 0xFFFFFFFF )	// pc
	{
		CMclAutoLock Lock( g_PlayerMng.m_AddRemoveLock );

		CPlayer* pPlayer	= g_PlayerMng.GetPlayer( dpidUser );
		if( pPlayer && pPlayer->m_pClient == this )
		{
            // Do not bless an old same-World GM transfer after reconnect.
            CAr metadata=ar; DWORD index; BYTE hasCommand;
            metadata >> index >> hasCommand;
            if (metadata.IsOverrun() || hasCommand>1) return;
            if (hasCommand)
            {
                GMCommand::Context context;
                if (!GMCommand::Read(metadata,context,TRUE) ||
                    (context.kind!=GMCommand::SUMMON && context.kind!=GMCommand::TELEPORT)) return;
                BOOL selfMove=context.kind==GMCommand::TELEPORT;
                u_long moverId=selfMove?context.operatorId:context.subjectId;
                DWORD auth=selfMove?context.operatorAuth:context.subjectAuth;
                __int64 session=selfMove?context.operatorSession:context.subjectSession;
                DWORD handoff=selfMove?context.operatorHandoff:context.subjectHandoff;
                if (pPlayer->m_idPlayer!=moverId || pPlayer->m_dwAuthKey!=auth ||
                    pPlayer->m_commandSession!=session || handoff==0xffffffff ||
                    pPlayer->m_commandRevision!=handoff+1) return;
            }
#ifdef __MSVR
			CDPClient* pClient	= g_DPClientArray.GetClient( uIdofMulti, dwWorldID, vPos );
#else	// __MSVR
			CDPClient* pClient	= g_DPClientArray.GetClient( dwWorldID, vPos );
#endif	// __MSVR
			if( pClient )
			{
				BEFORESEND( arReplace, PACKETTYPE_REPLACE );
				arReplace << dwWorldID;
				arReplace << vPos;
				SEND( arReplace, &g_DPCacheSrvr, dpidUser );

#ifdef __REPLACE1021
				if( pClient != this )
#endif	// __REPLACE1021
				{
					pPlayer->m_pClient	= pClient;
                    g_DPCoreClient.SendCommandWorldRoute(pPlayer,FALSE);
                    // Prefix Cache-owned metadata after the fixed user/type header,
                    // before the old World's opaque serialized user payload.
                    CAr forward;
                    forward.Write(lpBuffer,sizeof(DPID)+sizeof(DWORD));
                    forward << pPlayer->m_dwAuthKey << pPlayer->m_commandSession
                        << pPlayer->m_commandRevision;
                    forward.Write((LPBYTE)lpBuffer+sizeof(DPID)+sizeof(DWORD),
                        uBufSize-sizeof(DPID)-sizeof(DWORD));
                    int bytes=0; LPBYTE buffer=forward.GetBuffer(&bytes);
                    pClient->SendToServer(dpidUser,buffer,bytes);
				}
				return;
			}
		}
	}
	else	// npc
	{
#ifdef __MSVR
		CDPClient* pClient	= g_DPClientArray.GetClient( uIdofMulti, dwWorldID, vPos );
#else	// __MSVR
		CDPClient* pClient	= g_DPClientArray.GetClient( dwWorldID, vPos );
#endif	// __MSVR
		if( pClient )
		{
#ifdef __REPLACE1021
			if( pClient != this )
#endif	// __REPLACE1021
			{
				pClient->SendToServer( dpidUser, lpBuffer, uBufSize );
			}
			return;
		}
	}
//error:
}

void CDPClient::SendJoin( const CPlayer* pPlayer )
{
	BEFORESENDSOLE( ar, PACKETTYPE_JOIN, pPlayer->m_dpid );
	ar << pPlayer->m_dwAuthKey << pPlayer->m_idPlayer << pPlayer->m_nSlot;
	ar.WriteString( pPlayer->m_lpszAccount );
	ar.WriteString( pPlayer->m_lpszpw );
	ar.WriteString( pPlayer->m_lpAddr );
    ar << pPlayer->m_commandSession << pPlayer->m_commandRevision;
	SEND( ar, this, DPID_SERVERPLAYER );
}

#ifdef __BUGFIX_ROLLBACK1207
#include "WorldReconnectCleanupV1.h"
void CDPClient::OnQueryDestroyPlayer( CAr & ar, DPID dpid, LPVOID, u_long )
{
    WorldAttachmentV1::Identity incoming={};
    if(!WorldAttachmentV1::Read(ar,incoming))return;
    CMclAutoLock lock(g_PlayerMng.m_AddRemoveLock);
    CPlayer* player=g_PlayerMng.GetPlayer(dpid);
    const WorldAttachmentV1::Identity current=player?
        WorldAttachmentV1::Identity{player->m_dwAuthKey,player->m_commandSession,
            player->m_worldAttachment}:WorldAttachmentV1::Identity{};
    const WorldReconnectCleanupV1::CacheAction action=
        WorldReconnectCleanupV1::Teardown(incoming,current,player!=NULL,
            player && player->m_pClient==this);
    if(action==WorldReconnectCleanupV1::DestroyExact)
    {
        g_DPCacheSrvr.DestroyPlayer(dpid);
        return;
    }
    if(action!=WorldReconnectCleanupV1::EchoExactOld)return;
    if(player)WriteLog("CACHE_STALE_WORLD_KICK_IGNORED; ECHO_OLD_ATTACHMENT");
    // A missing or recycled endpoint is not the requested old attachment.
    // Echo only its full identity; never disconnect the current Cache player.
    BEFORESENDSOLE(reply,PACKETTYPE_LEAVE,dpid);
    reply << incoming.auth << incoming.generation << incoming.attachment;
    SEND(reply,this,DPID_SERVERPLAYER);
}
#endif	// __BUGFIX_ROLLBACK1207

/*------------------------------------------------------------------------------------------------------------------------------------------------------------*/
CDPClientArray::CDPClientArray()
{
	m_pFirstActive	= NULL;
	m_pFirstFree	= NULL;
}

CDPClientArray::~CDPClientArray()
{
	Free();	
}

void CDPClientArray::Free( void )
{
	CDPClient* pClient, *pRemove;
	CMclAutoLock Lock( m_AddRemoveLock );

	pClient		= m_pFirstActive;
	while( ( pRemove = pClient ) )
	{
		pClient->DeleteDPObject();
		pClient		= pClient->pNext;
		delete pRemove;
	}

	m_pFirstActive	= NULL;

	pClient		= m_pFirstFree;
	while( ( pRemove = pClient ) )
	{
		pClient->DeleteDPObject();
		pClient		= pClient->pNext;
		delete pRemove;
	}

	m_pFirstFree	= NULL;
}

BOOL CDPClientArray::Connect( CServerDesc *pServer )
{
	CServerDesc* pTemp;

	CMclAutoLock Lock( m_AddRemoveLock );

#ifdef __MSVR
	if( m_apServer.Lookup( pServer->GetKey(), pTemp ) == FALSE )
#else	// __MSVR
	if( m_apServer.Lookup( pServer->m_uKey, pTemp ) == FALSE )
#endif	// __MSVR
	{
		CDPClient* pClient;
		if( m_pFirstFree == NULL ) {
			pClient		= new CDPClient;
		}
		else {
			pClient		= m_pFirstFree;
			m_pFirstFree	= m_pFirstFree->pNext;
		}

		pClient->m_pServer	= pServer;
#ifdef __MSVR
		g_MyTrace.Add( pServer->GetKey(), TRUE, "%04d", pServer->GetKey() );
		if( pClient->CreateDPObject( FALSE ) && pClient->InitConnection( (LPVOID)pServer->m_szAddr, PN_WORLDSRVR + (u_short)pServer->GetKey() ) && pClient->JoinSession( NULL ) )
		{
			m_apServer.SetAt( pServer->GetKey(), pServer );
			Add( pClient );
			g_MyTrace.Add( pServer->GetKey(), FALSE, "%04d", pServer->GetKey() );
			return TRUE;
		}
#else	// __MSVR
		g_MyTrace.Add( pServer->m_uKey, TRUE, "%02d", pServer->m_uKey );
		if( pClient->CreateDPObject( FALSE ) && pClient->InitConnection( (LPVOID)pServer->m_szAddr, PN_WORLDSRVR + (u_short)pServer->m_uKey ) && pClient->JoinSession( NULL ) )
		{
			m_apServer.SetAt( pServer->m_uKey, pServer );
			Add( pClient );
			g_MyTrace.Add( pServer->m_uKey, FALSE, "%02d", pServer->m_uKey );
			return TRUE;
		}
#endif	// __MSVR
		SAFE_DELETE( pClient );
	}

	return FALSE;
}


void CDPClientArray::Add( CDPClient* pClient )
{
	pClient->pNext	= m_pFirstActive;
	m_pFirstActive	= pClient;
}

BOOL CDPClientArray::Remove( CDPClient* pClient )
{
	/**/
	g_PlayerMng.DestroyPlayer( pClient );
	/**/
	CDPClient *pCur, *pPrev		= NULL;
	CMclAutoLock Lock( m_AddRemoveLock );

	pCur	= m_pFirstActive;
	while( pCur )
		{
		if( pCur == pClient )
		{
			if( pPrev ) {
				pPrev->pNext	= pCur->pNext;
			}
			else {
				m_pFirstActive	= m_pFirstActive->pNext;
			}

			CServerDesc* pTemp;
#ifdef __MSVR
			if( m_apServer.Lookup( pClient->m_pServer->GetKey(), pTemp ) )
			{
				m_apServer.RemoveKey( pClient->m_pServer->GetKey() );
				g_MyTrace.Add( pClient->m_pServer->GetKey(), TRUE, "%04d", pClient->m_pServer->GetKey() );
				SAFE_DELETE( pClient->m_pServer );
			}
#else	// __MSVR
			if( m_apServer.Lookup( pClient->m_pServer->m_uKey, pTemp ) )
			{
				m_apServer.RemoveKey( pClient->m_pServer->m_uKey );
				g_MyTrace.Add( pClient->m_pServer->m_uKey, TRUE, "%02d", pClient->m_pServer->m_uKey );
				SAFE_DELETE( pClient->m_pServer );
			}
#endif	// __MSVR
			pClient->pNext	= m_pFirstFree;
			m_pFirstFree	= pClient;

			return TRUE;
		}
		pPrev	= pCur;
		pCur		= pCur->pNext;
	}
	return FALSE;
}

#ifdef __INSTANCE_DUNGEON
CDPClient* CDPClientArray::GetClient( u_long uKey )
{
	CDPClient* pClient	= m_pFirstActive;
	while( pClient )
	{
		if( pClient->m_pServer->GetKey() == uKey )
			return pClient;
		pClient		= pClient->pNext;
	}
	return NULL;
}
#endif	// __INSTANCE_DUNGEON

#ifdef __MSVR
CDPClient* CDPClientArray::GetClient( u_long uIdofMulti, DWORD dwWorldID, const D3DXVECTOR3 & vPos )
{
	if( uIdofMulti == NULL_ID )
		return NULL;

	CDPClient* pClient;
	CMclAutoLock Lock( m_AddRemoveLock );

	pClient		= m_pFirstActive;
	while( pClient )
	{
		if( pClient->m_pServer->GetIdofMulti() == uIdofMulti &&
			pClient->m_pServer->IsUnderJurisdiction( dwWorldID, vPos ) == TRUE )
			return pClient;
		pClient		= pClient->pNext;
	}
	return NULL;
}
#else	// __MSVR
CDPClient* CDPClientArray::GetClient( DWORD dwWorldID, const D3DXVECTOR3 & vPos )
{
	CDPClient* pClient;
	CMclAutoLock Lock( m_AddRemoveLock );

	pClient		= m_pFirstActive;
	while( pClient )
	{
		if( pClient->m_pServer->IsUnderJurisdiction( dwWorldID, vPos ) == TRUE )
			return pClient;
		pClient		= pClient->pNext;
	}
	return NULL;
}
#endif	// __MSVR

void CDPClientArray::SendToServer( DPID dpidUser, LPVOID lpMsg, DWORD dwMsgSize )
{
	CMclAutoLock Lock( m_AddRemoveLock );

	CDPClient* pClient	= g_PlayerMng.GetClient( dpidUser );
	if( pClient != NULL )
		pClient->SendToServer( dpidUser, lpMsg, dwMsgSize );
}

void CDPClient::OnCommandWorldReady(CAr& ar, DPID user, LPVOID, u_long)
{
    u_long id; DWORD auth,revision; __int64 session;
    ar >> id >> auth >> session >> revision;
    if (ar.IsOverrun() || ar.GetRemaining()!=0) return;
    CMclAutoLock lock(g_PlayerMng.m_AddRemoveLock);
    CPlayer* player=g_PlayerMng.GetPlayer(user);
    if (!player || player->m_pClient!=this || player->m_idPlayer!=id ||
        player->m_dwAuthKey!=auth || player->m_commandSession!=session ||
        player->m_commandRevision!=revision ||
        !WorldAttachmentV1::ReadyRevision({auth,session,player->m_worldAttachment},revision)) return;
    g_DPCoreClient.SendCommandWorldRoute(player);
}
