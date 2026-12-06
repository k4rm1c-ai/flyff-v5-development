#ifndef __USER_H__
#define __USER_H__

#pragma once

#include <DPlay.h>
#ifdef __REMOVE_MYMAP21209
#include <map>
#include <string>
using	namespace	std;
#endif	// __REMOVE_MYMAP21209
#include "MyMap.h"
#include "mempooler.h"
#include "CharacterHandoffV1.h"
#ifdef __CSAUTH2
#include "ggsrv.h"
#include "dpmng.h"
#endif	// __CSAUTH2

class CUser
{
public:
	DPID	m_dpid;
	DWORD	m_dwTime;
	int		m_nIndexOfCache;
	char	m_pKey[36];
#ifdef __J0519
	DWORD	m_idPlayer;
#else	// __J0519
	char	m_lpszPlayer[36];
#endif	// __J0519
//	time_t	m_tPingRecvd;
	DWORD	m_tPingRecvd;
	DWORD	m_dwAuthKey;
	BOOL	m_bIllegal;
    BOOL m_bPlayerListReady;
    CharacterHandoffV1::Roster m_ownedRoster;
    DWORD m_preJoinPlayer;
    char m_preJoinName[17];
    BOOL m_preJoinAccepted;
#ifdef __CSAUTH2
	CCSAuth2	m_csa;
	int		m_nWrite;
	int		m_nRead;
#endif	// __CSAUTH2
public:
	// Constructions
	CUser( const char* pKey, DPID dpid, DWORD dwAuthKey );
	virtual	~CUser();

public:
	static MemPooler<CUser>*	m_pPool;
	void*	operator new( size_t nSize )	{	return CUser::m_pPool->Alloc();	}
	void*	operator new( size_t nSize, LPCSTR lpszFileName, int nLine )	{	return CUser::m_pPool->Alloc();	}
	void	operator delete( void* lpMem )	{	CUser::m_pPool->Free( (CUser*)lpMem );	}
	void	operator delete( void* lpMem, LPCSTR lpszFileName, int nLine )	{	CUser::m_pPool->Free( (CUser*)lpMem );	}
};

typedef	CMyMap<CUser*>	C2User;
typedef	CMyBucket<CUser*>	CUserBucket;
#ifndef __REMOVE_MYMAP21209
typedef	CMyMap2<CUser*>	CAc2User;
typedef	CMyBucket2<CUser*>	CAcUserBucket;
#endif	// __REMOVE_MYMAP21209

class CUserMng
{
private:
	C2User	m_dpid2User;
#ifdef __REMOVE_MYMAP21209
	map<string, CUser*>	m_ac2User;
#else	// __REMOVE_MYMAP21209
	CAc2User	m_ac2User;
#endif	// __REMOVE_MYMAP21209
	u_long	m_uCount;

public:
	CMclCritSec		m_AddRemoveLock;
	
public:
//	Constructions
	CUserMng();
	virtual	~CUserMng();
//	Operations
	void	Free( void );
	BOOL	AddUser( const char* pKey, DPID dpid, DWORD dwAuthKey );
	BOOL	RemoveUser( DPID dpid );
	CUser*	GetUser( const char* pKey );
	CUser*	GetUser( DPID dpid );
	u_long	GetCount( void );

	void	DestroyAbnormalPlayer( void );
#ifdef __CSAUTH2
	void	GetAuthQuery( CDPMng* pdp );
#endif	// __CSAUTH2
};

inline u_long CUserMng::GetCount( void )
{	
	CMclAutoLock	Lock( m_AddRemoveLock );
	return m_uCount;
}

#endif	// __USER_H__