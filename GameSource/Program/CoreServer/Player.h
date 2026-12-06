#ifndef __PLAYER_H__
#define __PLAYER_H__

#pragma once

#include <DPlay.h>
#include "mempooler.h"
#include "MyMap.h"
#include "CMclCritSec.h"
#include "Ar.h"

#include <set>
#include <map>
#include <vector>
using	namespace	std;

#include "messenger.h"
#include "PlayerCommandRoute.h"

enum TAG_RESULT {TAG_NOTFRIEND, TAG_BLOCKED, TAG_OK};

class CPlayer
{
public:
	CMclCritSec		m_AccessLock;

	DPID	dpid;
	DPID	dpidCache;
	DPID	dpidUser;
    CPlayerCommandRoute m_commandRoute;
    DWORD m_loginAuthKey;
	u_long	uKey;	// uPlayerId
	CHAR	lpszPlayer[MAX_PLAYER];	// name
	CHAR	lpAddr[16];		// ip
	CHAR	lpszAccount[MAX_ACCOUNT];	// account
	
	CMessenger m_Messenger;
	DWORD m_dwWorldPresenceState;
    int m_nWorldLevel;
    int m_nWorldJob;
    std::vector<u_long> m_batchSummonTargets;
    size_t m_batchSummonIndex;
    u_long m_batchSummonCurrent;
    u_long m_batchSummonSucceeded;
    DWORD m_batchSummonWorld;
    u_long m_batchSummonMulti;
    D3DXVECTOR3 m_batchSummonPosition;
    __int64 m_batchSummonSession;
    BOOL m_batchSummonActive;
    BOOL m_batchSummonDispatching;
	map<u_long, DWORD> m_mapPendingMessengerReplies;

	u_long	m_uPartyId;	
#ifdef __NEWGUILD
	u_long	m_idGuild;
#ifdef __GUILDWAR
	u_long	m_idWar;
#endif	// __GUILDWAR
#endif	// __NEWGUILD
	u_long	m_uIdofMulti;
	
#ifdef __ADDNEWGUILD
	CTime	m_tGuildMember;
#endif // __ADDNEWGUILD

#ifdef __J0601
	u_long	m_idSnoop;
#endif	// __J0601

public:
//	Constructions
	CPlayer( u_long idPlayer, const CHAR* pszPlayer, const CHAR* pszAccount );
	virtual	~CPlayer();

	void	Lock( void )	{	m_AccessLock.Enter();	}
	void	Unlock( void )	{	m_AccessLock.Leave();	}
	TAG_RESULT	IsTagSendable( u_long idTo );
	void SetWorldPresence( DWORD state );
	void TrackMessengerMessage( u_long idFrom, DWORD now );
	void AnswerMessengerMessage( u_long idTo );
	void RefreshAutoAFK( DWORD now );

public:
	static	MemPooler<CPlayer>*	m_pPool;
	void*	operator new( size_t nSize )	{	return CPlayer::m_pPool->Alloc();	}
	void*	operator new( size_t nSize, LPCSTR lpszFileName, int nLine )	{	return CPlayer::m_pPool->Alloc();	}
	void	operator delete( void* lpMem )	{	CPlayer::m_pPool->Free( (CPlayer*)lpMem );	}
	void	operator delete( void* lpMem, LPCSTR lpszFileName, int nLine )	{	CPlayer::m_pPool->Free( (CPlayer*)lpMem );	}
};

#include <map>
#include <string>

using namespace std;

typedef	map< string, CPlayer* >		STR2PTR;
typedef map< u_long, CPlayer* >		ULONG2PTR;

class CPlayerMng
{
public:
	CMyMap<u_long>	m_mapCache;
	CMyMap<CPlayer*>	m_mapPlayer[MAX_CACHE_SERVER];
	STR2PTR		m_str2;
	ULONG2PTR	m_ulong2;
	CMclCritSec		m_AddRemoveLock;
	u_long	m_uCount;
	set<u_long>		m_set;	// set of operators
public:
//	Constructions
	CPlayerMng();
	virtual	~CPlayerMng();
	void	Free( void );
//	Operations
	BOOL	AddCache( DPID dpidCache );
	BOOL	RemoveCache( DPID dpidCache );
	u_long	GetCache( DPID dpidCache );
	BOOL	AddPlayer( u_long idPlayer, const CHAR* lpszPlayer, const CHAR* lpszAccount,DWORD key );
	void	RemovePlayer( CPlayer* pPlayer,BOOL graceful=TRUE );
	BOOL	RegisterPlayerInfo( CPlayer* pPlayer );
	BOOL	UnregisterPlayerInfo( CPlayer* pPlayer, BOOL bGraceful );
	CPlayer*	GetPlayer( DPID dpidCache, DPID dpidUser );
	CPlayer*	GetPlayer( u_long uKey );
	CPlayer*	GetPlayer( const CHAR* lpszPlayer );
	u_long	GetCount( void );
	void	PackName( CAr & ar );

	void	AddItToSetofOperator( u_long uPlayerId );
	void	RemoveItFromSetofOperator( u_long uPlayerId );
};
inline u_long CPlayerMng::GetCount( void )
	{	return( m_uCount );	}

#endif	// __PLAYER_H__
