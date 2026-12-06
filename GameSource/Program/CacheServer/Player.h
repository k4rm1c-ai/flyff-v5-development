#ifndef __PLAYER_H__
#define __PLAYER_H__

#pragma once

#include <dplay.h>
#include "mymap.h"
#include "speedhackchecker.h"

class CDPClient;
class CPlayer
{
public:
	DPID	m_dpid;
	u_long	m_idPlayer;
	CDPClient*	m_pClient;
	CMclCritSec		m_AccessLock;
#ifdef __J0723
public:
	CSpeedHackChecker	m_speedHackChecker;
#endif	// __J0723
#ifdef __DOS1101
	DWORD	m_dwTick;
#endif	// __DOS1101

	DWORD	m_dwWorldID;
#if !defined(__BUGFIX_POS0519)
	D3DXVECTOR3		m_vPos;
#endif

	DWORD	m_dwAuthKey;
    __int64 m_commandSession;
    DWORD m_commandRevision;
    DWORD m_worldAttachment; // fixed until the next World handoff
	char	m_lpszPlayer[MAX_PLAYER];
	char	m_lpszAccount[MAX_ACCOUNT];
	char	m_lpszpw[MAX_PASSWORD];
	BYTE	m_nSlot;
	char	m_lpAddr[16];
	u_long	m_uIdofMulti;
	u_long	m_idParty;
#ifdef __NEWGUILD
	u_long	m_idGuild;
#ifdef __GUILDWAR
	u_long	m_idWar;
#endif	// __GUILDWAR
#endif	// __NEWGUILD

#ifdef __KEEP_ALIVE1116
	BOOL	m_bValid;
#endif	// __KEEP_ALIVE1116

public:
//	Constructions
	CPlayer( DPID dpidUser );
	virtual	~CPlayer();
//	Operations
	void	Lock( void )	{	m_AccessLock.Enter();	}
	void	Unlock( void )	{	m_AccessLock.Leave();	}
};

#include <map>
using	namespace	std;

class CPlayerMng : public CMyMap<CPlayer*>
{
public:
	CMclCritSec		m_AddRemoveLock;

public:
	// Constructions
	CPlayerMng();
	virtual	~CPlayerMng();

	void	Free( void );
	// Operation
	BOOL	AddPlayer( ULONG uKey );
	BOOL	RemovePlayer( ULONG uKey );
	CPlayer*	GetPlayer( ULONG uKey );
	CDPClient*	GetClient( DPID dpidUser )
		{	/*CMclAutoLock Lock( m_AddRemoveLock );*/	CPlayer* pPlayer	= GetPlayer( dpidUser );	return ( pPlayer ? pPlayer->m_pClient : NULL );		}
	void	DestroyPlayer( CDPClient* pClient );
#ifdef __J0723
	void	rEQoffsetOfClient( void );
#endif	// __J0723
#ifdef __DOS1101
	void	ClearDum( void );
#endif	// __DOS1101
#ifdef __BUGFIX_CACHE_0125
	map<u_long, DPID>	m_mapJoin;
	DPID	Join( u_long idPlayer, DPID dpid );
	void	Leave( u_long idPlayer );
#endif	// __BUGFIX_CACHE_0125
};

#endif	// __PLAYER_H__