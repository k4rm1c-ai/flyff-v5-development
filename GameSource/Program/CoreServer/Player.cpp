#include "StdAfx.h"
#include "Player.h"
#include "CMclAutoLock.h"
#include "dpcoresrvr.h"
extern CDPCoreSrvr g_dpCoreSrvr;
#include "msghdr.h"

#include "dpcachesrvr.h"
extern	CDPCacheSrvr	g_DPCacheSrvr;

#include "dploginsrvr.h"
extern	CDPLoginSrvr	g_dpLoginSrvr;

#include "party.h"
extern	CPartyMng	g_PartyMng;
#ifdef __NEWGUILD
#include "guild.h"
extern	CGuildMng	g_GuildMng;
#endif	// __NEWGUILD

#include "dpdatabaseclient.h"
extern	CDPDatabaseClient g_dpDatabaseClient;

MemPooler<CPlayer>*	CPlayer::m_pPool		= new MemPooler<CPlayer>( 512 );

CPlayer::CPlayer( u_long idPlayer, const CHAR* pszPlayer, const CHAR* pszAccount )
{
	dpid	= dpidCache		= dpidUser	= DPID_UNKNOWN;
	uKey	= idPlayer;		// o
    m_loginAuthKey=0;
	lstrcpy( lpszPlayer, pszPlayer );	// o
	lstrcpy( lpszAccount, pszAccount );	// o
	*lpAddr		= '\0';
	m_dwWorldPresenceState = FRS_ONLINE;
    m_nWorldLevel = 0;
    m_nWorldJob = -1;
    m_batchSummonIndex = 0;
    m_batchSummonCurrent = 0;
    m_batchSummonSucceeded = 0;
    m_batchSummonWorld = 0;
    m_batchSummonMulti = 0;
    m_batchSummonPosition = D3DXVECTOR3(0,0,0);
    m_batchSummonSession = 0;
    m_batchSummonActive = FALSE;
    m_batchSummonDispatching = FALSE;
	m_uPartyId	= 0;
#ifdef __NEWGUILD
	m_idGuild	= 0;
#ifdef __GUILDWAR
	m_idWar	= 0;
#endif	// __GUILDWAR
#endif	// __NEWGUILD
	m_uIdofMulti	= 0;
	
#ifdef __ADDNEWGUILD
	m_tGuildMember = CTime::GetCurrentTime();
#endif // __ADDNEWGUILD

#ifdef __J0601
	m_idSnoop		= 0;
#endif	// __J0601
}

CPlayer::~CPlayer()
{

}

void CPlayer::RefreshAutoAFK( DWORD now )
{
    DWORD visible = m_dwWorldPresenceState == FRS_AUTOABSENT ? FRS_ONLINE : m_dwWorldPresenceState;
    if( m_dwWorldPresenceState == FRS_AUTOABSENT )
        for( map<u_long, DWORD>::const_iterator it = m_mapPendingMessengerReplies.begin(); it != m_mapPendingMessengerReplies.end(); ++it )
            if( now - it->second >= 60000 ) { visible = FRS_AUTOABSENT; break; }
    if( visible == m_Messenger.m_dwMyState ) return;
    m_Messenger.m_dwMyState = visible;
    g_DPCacheSrvr.SendSetFriendState( this );
    g_dpCoreSrvr.SendSetFriendState( uKey, visible );
}

void CPlayer::SetWorldPresence( DWORD state )
{
    m_dwWorldPresenceState = state;
    RefreshAutoAFK( GetTickCount() );
}

void CPlayer::TrackMessengerMessage( u_long idFrom, DWORD now )
{
    if( idFrom == uKey ) return;
    if( m_mapPendingMessengerReplies.size() >= 32 && m_mapPendingMessengerReplies.find( idFrom ) == m_mapPendingMessengerReplies.end() )
    {
        map<u_long, DWORD>::iterator oldest = m_mapPendingMessengerReplies.begin();
        for( map<u_long, DWORD>::iterator it = oldest; it != m_mapPendingMessengerReplies.end(); ++it )
            if( now - it->second > now - oldest->second ) oldest = it;
        m_mapPendingMessengerReplies.erase( oldest );
    }
    if( m_mapPendingMessengerReplies.find( idFrom ) == m_mapPendingMessengerReplies.end() )
        m_mapPendingMessengerReplies[idFrom] = now;
}

void CPlayer::AnswerMessengerMessage( u_long idTo )
{
    m_mapPendingMessengerReplies.erase( idTo );
    RefreshAutoAFK( GetTickCount() );
}

TAG_RESULT CPlayer::IsTagSendable( u_long idTo )
{
	LPFRIEND lpFriend = m_Messenger.GetFriend( idTo );
	if( lpFriend == NULL )
		return TAG_NOTFRIEND;

	if( lpFriend->dwState == FRS_BLOCK || lpFriend->dwState == FRS_OFFLINEBLOCK)
		return TAG_BLOCKED;

	return TAG_OK;
}


/*------------------------------------------------------------------------------------------------------------------------------------------------------------*/
CPlayerMng::CPlayerMng()
{
	m_mapCache.SetSize( MAX_CACHE_SERVER, MAX_CACHE_SERVER );
	int i = 0;
for( i = 0; i < MAX_CACHE_SERVER; i++ )
		m_mapPlayer[i].SetSize( 1024, 1024, 1024 );
	m_uCount	= 0;
}

CPlayerMng::~CPlayerMng()
{
	Free();
}

void CPlayerMng::Free()
{
    CMclAutoLock lock(m_AddRemoveLock);
    // The ID map owns both pending prejoins and registered players.
    for(ULONG2PTR::iterator i=m_ulong2.begin();i!=m_ulong2.end();++i)
        delete i->second;
    for(int i=0;i<MAX_CACHE_SERVER;++i)m_mapPlayer[i].RemoveAll();
    m_uCount=0;m_str2.clear();m_ulong2.clear();
}

BOOL CPlayerMng::AddCache( DPID dpidCache )
{
    CMclAutoLock lock(m_AddRemoveLock);
    if(GetCache(dpidCache)!=INVALID_CACHE_SERVER)return FALSE;
    bool used[MAX_CACHE_SERVER]={};
    for(CMyBucket<u_long>* b=m_mapCache.GetFirstActive();b;b=b->pNext)
    {
        if(b->m_value>=MAX_CACHE_SERVER)return FALSE;
        used[b->m_value]=true;
    }
    for(u_long i=0;i<MAX_CACHE_SERVER;++i)
        if(!used[i] && m_mapPlayer[i].GetCount()==0)
        {m_mapCache.SetAt(dpidCache,i);return TRUE;}
    return FALSE;
}

BOOL CPlayerMng::RemoveCache( DPID dpidCache )
{
    CMclAutoLock lock(m_AddRemoveLock);
    const u_long index=GetCache(dpidCache);
    if(index==INVALID_CACHE_SERVER||index>=MAX_CACHE_SERVER)return FALSE;
    while(CMyBucket<CPlayer*>* b=m_mapPlayer[index].GetFirstActive())
    {
        CPlayer* player=b->m_value;
        if(!player || player->dpidCache!=dpidCache ||
           GetPlayer(player->dpidCache,player->dpidUser)!=player)
        {WriteError("CORE_CACHE_ROUTE_INVARIANT");return FALSE;}
        g_dpLoginSrvr.SendQueryRemovePlayer(player->lpszAccount,player->m_loginAuthKey,player->uKey);
        RemovePlayer(player,FALSE);
    }
    m_mapCache.RemoveKey(dpidCache);
    return TRUE;
}

u_long CPlayerMng::GetCache( DPID dpidCache )
{
	u_long uIndex;

	if( !m_mapCache.Lookup( dpidCache, uIndex ) )
		return INVALID_CACHE_SERVER;
	return uIndex;
}

BOOL CPlayerMng::AddPlayer( u_long idPlayer, const CHAR* lpszPlayer, const CHAR* lpszAccount,DWORD key )
{
//	CMclAutoLock	Lock( m_AddRemoveLock );

	// redundency
	CPlayer* pPlayer	= GetPlayer( idPlayer );
	if( pPlayer )
		return FALSE;
	pPlayer		= GetPlayer( lpszPlayer );
	if( pPlayer )
		return FALSE;
// 
	pPlayer		= new CPlayer( idPlayer, lpszPlayer, lpszAccount );	// o
    pPlayer->m_loginAuthKey=key;
	m_ulong2.insert( map<u_long, CPlayer*>::value_type( idPlayer, pPlayer ) );
	m_str2.insert( map<string, CPlayer*>::value_type( lpszPlayer, pPlayer ) );
	return TRUE;
}

BOOL CPlayerMng::UnregisterPlayerInfo( CPlayer* pPlayer, BOOL bGraceful )
{
	if( pPlayer == GetPlayer( pPlayer->dpidCache, pPlayer->dpidUser ) )
	{
//		party
		g_PartyMng.RemoveConnection( pPlayer );

#ifdef __NEWGUILD
		g_GuildMng.RemoveConnection( pPlayer );
#endif // __NEWGUILD
//		messenger
		pPlayer->m_Messenger.m_dwMyState	= FRS_OFFLINE;
        pPlayer->m_dwWorldPresenceState = FRS_ONLINE;
        pPlayer->m_mapPendingMessengerReplies.clear();
		pPlayer->Lock();
		for( C2FriendPtr::iterator i = pPlayer->m_Messenger.m_adifferntFriend.begin() ; i != pPlayer->m_Messenger.m_adifferntFriend.end() ; ++i )
		{
			LPFRIEND lpFriend = (LPFRIEND)i->second;
			if( lpFriend )
			{
				CPlayer *pPlayertmp		= GetPlayer( lpFriend->dwUserId );
				if( pPlayertmp )
					g_DPCacheSrvr.SendFriendLogOut( pPlayertmp, pPlayer->uKey );
			}
		}
		pPlayer->Unlock();
//
		u_long uIndex	= GetCache( pPlayer->dpidCache );
		m_mapPlayer[uIndex].RemoveKey( pPlayer->dpidUser );
		m_uCount--;
//
		if( bGraceful )
			g_DPCacheSrvr.SendSessionLeave(pPlayer->dpidCache,pPlayer->dpidUser,pPlayer->m_loginAuthKey,pPlayer->m_commandRoute.session);

		g_dpCoreSrvr.OnGMPlayerLeaving(pPlayer->uKey);
		pPlayer->dpidCache	= pPlayer->dpidUser		= DPID_UNKNOWN;	//
        pPlayer->m_commandRoute.BeginSession(0,0);

		return TRUE;
	}
	else
	{
		if( FALSE == bGraceful )
			WriteLog( "UnregisterPlayerInfo(): return 0, %s", pPlayer->lpszPlayer );

		return FALSE;
	}
}

BOOL CPlayerMng::RegisterPlayerInfo( CPlayer* pPlayer )
{
	// dpid 
	u_long uIndex;
	DPID dpidCache	= pPlayer->dpidCache, dpidUser	= pPlayer->dpidUser;

	if( ( uIndex = GetCache( dpidCache ) ) == INVALID_CACHE_SERVER )
		return FALSE;
	if( m_mapPlayer[uIndex].Lookup( dpidUser, pPlayer ) )
		return FALSE;
	// o
	m_mapPlayer[uIndex].SetAt( dpidUser, pPlayer );
	m_uCount++;
	g_PartyMng.AddConnection( pPlayer );
#ifdef __NEWGUILD
	g_GuildMng.AddConnection( pPlayer );
#endif	// __NEWGUILD
	u_long uFriendId[ MAX_FRIEND ];
	DWORD dwState[MAX_FRIEND];
	ZeroMemory( dwState, sizeof(dwState) );
	int nFriendCount	= 0;
	// 여기 루틴은 나를 등록한 사람에게 내가 들어왔다는 메세지를 날려주는 것임
	pPlayer->Lock();
	
 	for( C2FriendPtr::iterator i = pPlayer->m_Messenger.m_adifferntFriend.begin() ; i != pPlayer->m_Messenger.m_adifferntFriend.end() ; i++ )
	{
		LPFRIEND lpFriend	= (LPFRIEND)i->second;
		if( !lpFriend )
			continue;
		CPlayer *pPlayertmp		= GetPlayer( lpFriend->dwUserId );
		if( pPlayertmp )
		{
#ifdef __S1008_BUG_MESSENGER
			LPFRIEND lpFriendBuf = pPlayer->m_Messenger.GetFriend( lpFriend->dwUserId );
			if( lpFriendBuf != NULL && lpFriendBuf->dwState == FRS_BLOCK )
			{
				dwState[nFriendCount] = FRS_BLOCK;
			}
#endif // __S1008_BUG_MESSENGER
			
			uFriendId[nFriendCount] = lpFriend->dwUserId;
			nFriendCount++;		
		}
	}
	pPlayer->Unlock();
	int j = 0;
	for( j = 0 ; j < nFriendCount ; j++ )
	{
		CPlayer *pFriendPlayer = GetPlayer( uFriendId[j] );
		if( pFriendPlayer )
		{
			pFriendPlayer->Lock();
			LPFRIEND lpFriend = pFriendPlayer->m_Messenger.GetFriend( pPlayer->uKey );
			if( lpFriend )
			{
#ifdef __S1008_BUG_MESSENGER
				if( lpFriend->dwState != FRS_BLOCK && dwState[j] != FRS_BLOCK )
				{
					g_DPCacheSrvr.SendFriendJoin( pFriendPlayer, pPlayer );				
				}
				else
				{
					if( dwState[j] == FRS_BLOCK )
						g_DPCacheSrvr.SendFriendIntercept( pPlayer, pFriendPlayer );
					else
						g_DPCacheSrvr.SendFriendIntercept( pFriendPlayer, pPlayer );
				}
#else // __S1008_BUG_MESSENGER
				if( lpFriend->dwState != FRS_BLOCK )
				{
					g_DPCacheSrvr.SendFriendJoin( pFriendPlayer, pPlayer );				
				}
				else
				{
					g_DPCacheSrvr.SendFriendIntercept( pFriendPlayer, pPlayer );
				}
#endif // __S1008_BUG_MESSENGER
			}
			pFriendPlayer->Unlock();
		}
	}
	
	return TRUE;
}

void CPlayerMng::RemovePlayer( CPlayer* pPlayer,BOOL graceful )
{
/*
	if( pPlayer == GetPlayer( pPlayer->dpidCache, pPlayer->dpidUser ) )
	{
//		party
		g_PartyMng.RemoveConnection( pPlayer );
//		messenger
		pPlayer->m_Messenger.m_dwMyState	= FRS_OFFLINE;
        pPlayer->m_dwWorldPresenceState = FRS_ONLINE;
        pPlayer->m_mapPendingMessengerReplies.clear();
		pPlayer->Lock();
		for( C2FriendPtr::iterator i = pPlayer->m_Messenger.m_adifferntFriend.begin() ; i != pPlayer->m_Messenger.m_adifferntFriend.end() ; ++i )
		{
			LPFRIEND lpFriend = (LPFRIEND)i->second;
			if( !lpFriend )
				continue;
			CPlayer *pPlayertmp		= GetPlayer( lpFriend->dwUserId );
			if( pPlayertmp )
				g_DPCacheSrvr.SendFriendLogOut( pPlayertmp, pPlayer->uKey );
		}
		pPlayer->Unlock();
//
		u_long uIndex	= GetCache( pPlayer->dpidCache );
		m_mapPlayer[uIndex].RemoveKey( pPlayer->dpidUser );
		m_uCount--;
//
		g_DPCacheSrvr.SendHdr( PACKETTYPE_LEAVE, pPlayer->dpidCache, pPlayer->dpidUser );
	}
//
*/
	UnregisterPlayerInfo( pPlayer, graceful );

	if( pPlayer == GetPlayer( pPlayer->lpszPlayer ) )
		m_str2.erase( pPlayer->lpszPlayer );
	else
		WriteLog( "RemovePlayer(): %s", pPlayer->lpszPlayer );
//
	if( pPlayer == GetPlayer( pPlayer->uKey ) )
		m_ulong2.erase( pPlayer->uKey );
	else
		WriteLog( "RemovePlayer(): %d", pPlayer->uKey );
//
	RemoveItFromSetofOperator( pPlayer->uKey );
	SAFE_DELETE( pPlayer );
}

CPlayer* CPlayerMng::GetPlayer( DPID dpidCache, DPID dpidUser )
{
	u_long uIndex;
	CPlayer* pPlayer;
	
	if( ( uIndex = GetCache( dpidCache ) ) != INVALID_CACHE_SERVER && m_mapPlayer[uIndex].Lookup( dpidUser, pPlayer ) )
		return pPlayer;
	return NULL;
}

CPlayer* CPlayerMng::GetPlayer( u_long uKey )
{
	ULONG2PTR::iterator i	= m_ulong2.find( uKey );
	if( i != m_ulong2.end() )
		return i->second;
	return NULL;
}

CPlayer* CPlayerMng::GetPlayer( const CHAR* lpszPlayer )
{
	STR2PTR::iterator i	= m_str2.find( lpszPlayer );
	if( i != m_str2.end() )
		return i->second;
	return NULL;
}

void CPlayerMng::PackName( CAr & ar )
{
	CMyBucket<CPlayer*>* pBucket;
	CPlayer* pPlayer;
	CMclAutoLock Lock( m_AddRemoveLock );

	ar << m_uCount;

	int i = 0;
for( i = 0; i < MAX_CACHE_SERVER; i++ )
	{
		pBucket		= m_mapPlayer[i].GetFirstActive();
		while( pBucket )
		{
			pPlayer		= pBucket->m_value;
			ar.WriteString( pPlayer->lpszPlayer );
			pBucket		= pBucket->pNext;
		}
	}
}

void CPlayerMng::AddItToSetofOperator( u_long uPlayerId )
{
	CMclAutoLock	Lock( m_AddRemoveLock );

	set<u_long>::iterator i	= m_set.find( uPlayerId );
	if( i == m_set.end() )	// not found
		m_set.insert( uPlayerId );
}

void CPlayerMng::RemoveItFromSetofOperator( u_long uPlayerId )
{
	set<u_long>::iterator i	= m_set.find( uPlayerId );
	if( i != m_set.end() )
		m_set.erase( i );
}

CPlayerMng	g_PlayerMng;


