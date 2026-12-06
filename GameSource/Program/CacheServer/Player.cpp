#include "StdAfx.h"
#include "Player.h"
//#include "CMclAutoLock.h"
#include "dpcachesrvr.h"
#include "dpcoreclient.h"
extern	CDPCoreClient	g_DPCoreClient;
extern	CDPCacheSrvr	g_DPCacheSrvr;

CPlayer::CPlayer(  DPID dpidUser )
{
	m_dpid	= dpidUser;
	m_idPlayer	= 0;	//
	m_pClient		= NULL;
	m_dwWorldID		= 0;

#if !defined(__BUGFIX_POS0519)
	m_vPos	= D3DXVECTOR3( 0.0f, 0.0f, 0.0f );
#endif
	m_dwAuthKey		= 0;
    m_commandSession=0;
    m_commandRevision=0;
    m_worldAttachment=0;
	*m_lpszPlayer	= '\0';
	*m_lpszAccount	= '\0';
	*m_lpszpw	= '\0';
	m_nSlot		= 0;
	*m_lpAddr	= '\0';
	m_uIdofMulti	= 0;
	m_idParty	= 0;
#ifdef __NEWGUILD
	m_idGuild	= 0;
#ifdef __GUILDWAR
	m_idWar	= 0;
#endif	// __GUILDWAR
#endif	// __NEWGUILD
#ifdef __DOS1101
	m_dwTick	= GetTickCount();
#endif	// __DOS1101
#ifdef __KEEP_ALIVE1116
	m_bValid	= TRUE;
#endif	// __KEEP_ALIVE1116
}

CPlayer::~CPlayer()
{
    SecureZeroMemory(m_lpszpw,sizeof(m_lpszpw));
}

CPlayerMng::CPlayerMng()
{
	SetSize( 4096, 4096, 4096 );
}

CPlayerMng::~CPlayerMng()
{
	Free();
}

void CPlayerMng::Free( void )
{
	CMclAutoLock Lock( m_AddRemoveLock );

	CMyBucket<CPlayer*>* pBucket	= GetFirstActive();
	while( pBucket )
	{
		delete pBucket->m_value;
		pBucket		= pBucket->pNext;
	}

	ClearActiveList();
}

BOOL CPlayerMng::AddPlayer( ULONG uKey )
{
	CMclAutoLock Lock( m_AddRemoveLock );
	CPlayer* pPlayer;	//GetPlayer( uKey );
    if(Lookup(uKey,pPlayer))return FALSE;
//	ASSERT( pPlayer == NULL );
	pPlayer	= new CPlayer( uKey );

	SetAt( uKey, pPlayer );

#ifdef __J0723
	pPlayer->m_speedHackChecker.sETbaseOfServer( &g_DPCacheSrvr, pPlayer->m_dpid );
#endif	// __J0723
	return TRUE;
}

CPlayer* CPlayerMng::GetPlayer( ULONG uKey )
{
	CPlayer* pPlayer;

	if( Lookup( uKey, pPlayer ) )
		return pPlayer;
	return NULL;
}

BOOL CPlayerMng::RemovePlayer( ULONG uKey )
{
	CPlayer* pPlayer;

	CMclAutoLock Lock( m_AddRemoveLock );

	if( Lookup( uKey, pPlayer ) ) {
#ifdef __BUGFIX_CACHE_0125
		Leave( pPlayer->m_idPlayer );	// if 0 then return
#endif	// __BUGFIX_CACHE_0125
		RemoveKey( uKey );
		SAFE_DELETE( pPlayer );
		return TRUE;
	}

	return FALSE;
}

void CPlayerMng::DestroyPlayer( CDPClient* pClient )
{
	CPlayer* pPlayer;
	CMclAutoLock Lock( m_AddRemoveLock );

	if( pClient )
	{
		CMyBucket<CPlayer*>* pBucket	= GetFirstActive();
		while( pBucket )
		{
			pPlayer		= pBucket->m_value;
			if( pPlayer->m_pClient == pClient )
			{
				g_DPCoreClient.SendRemovePlayer(pPlayer->m_dpid,pPlayer->m_dwAuthKey,pPlayer->m_commandSession);	// SendQueryRemovePlayer()
				g_DPCacheSrvr.DestroyPlayer( pPlayer->m_dpid );
			}
			pBucket		= pBucket->pNext;
		}
	}
	else
	{
		CMyBucket<CPlayer*>* pBucket	= GetFirstActive();
		while( pBucket )
		{
			pPlayer		= pBucket->m_value;
			g_DPCacheSrvr.DestroyPlayer( pPlayer->m_dpid );
			pBucket		= pBucket->pNext;
		}
	}
}

#ifdef __J0723
void CPlayerMng::rEQoffsetOfClient( void )
{
	CPlayer* pPlayer;
	CMclAutoLock	Lock( m_AddRemoveLock );
	CMyBucket<CPlayer*>* pBucket	= GetFirstActive();
	while( pBucket )
	{
		pPlayer		= pBucket->m_value;
		if( pPlayer->m_speedHackChecker.fsETbaseOfClient() )
			pPlayer->m_speedHackChecker.rEQoffsetOfClient( &g_DPCacheSrvr, pPlayer->m_dpid );
		pBucket		= pBucket->pNext;
	}
}

#endif	// __J0723

#ifdef __DOS1101
void CPlayerMng::ClearDum( void )
{
#if !defined(_DEBUG) && defined(__KEEP_ALIVE1116)
	BEFORESEND( ar, PACKETTYPE_KEEP_ALIVE );
#endif	// __KEEP_ALIVE1116

	CPlayer* pPlayer;
	DWORD dwTick	= GetTickCount() - SEC( 10 );
	CMclAutoLock	Lock( m_AddRemoveLock );
	CMyBucket<CPlayer*>* pBucket	= GetFirstActive();
	while( pBucket )
	{
		pPlayer		= pBucket->m_value;
		if( pPlayer->m_dwTick < dwTick )
		{
			g_DPCacheSrvr.DestroyPlayer( pPlayer->m_dpid );
//			WriteError( "DUM//0" );
		}
	#if !defined(_DEBUG) && defined(__KEEP_ALIVE1116)
		else if( pPlayer->m_bValid == FALSE )
		{
			pPlayer->m_bValid	= TRUE;
			g_DPCacheSrvr.DestroyPlayer( pPlayer->m_dpid );
//			WriteError( "DUM//1" );
		}
		else
		{
			pPlayer->m_bValid	= FALSE;
			SEND( ar, &g_DPCacheSrvr, pPlayer->m_dpid );
		}
	#endif	
		pBucket		= pBucket->pNext;
	}
}
#endif	// __DOS1101
 
#ifdef __BUGFIX_CACHE_0125
DPID CPlayerMng::Join( u_long idPlayer, DPID dpid )
{
	CMclAutoLock	Lock( m_AddRemoveLock );
	map<u_long, DPID>::iterator i		= m_mapJoin.find( idPlayer );
	if( i != m_mapJoin.end() )
		return i->second;
	m_mapJoin.insert( map<u_long, u_long>::value_type( idPlayer, dpid ) );
	return DPID_UNKNOWN;
}

void CPlayerMng::Leave( u_long idPlayer )
{
	if( idPlayer == 0 )		return;
	map<u_long, DPID>::iterator i		= m_mapJoin.find( idPlayer );
	if( i != m_mapJoin.end() )
		m_mapJoin.erase( i );
}
#endif	// __BUGFIX_CACHE_0125

CPlayerMng	g_PlayerMng;