#ifndef __USER_H__
#define	__USER_H__

#include <dplay.h>
#include <map>
#include <string>
#include "dpmng.h"

using	namespace	std;

class CUser
{
public:
	DPID	m_dpid;
	char	m_pszAccount[MAX_ACCOUNT];
	DWORD	m_dwTick;
#ifdef __KEEP_ALIVE1116
	BOOL	m_bValid;
#endif	// __KEEP_ALIVE1116
public:
	CUser( DPID dpid );
	virtual	~CUser()	{}
};

class CUserMng : public map<DPID, CUser*>
{
public:
	CMclCritSec		m_AddRemoveLock;
	map<string, CUser*>	m_map;
public:
	CUserMng();
	virtual	~CUserMng();

	BOOL	AddUser( DPID dpid );
	BOOL	RemoveUser( DPID dpid );
	CUser*	GetUser( DPID dpid );
	void	ClearDum( CDPMng* pdp );

	static	CUserMng*	GetInstance( void );
};
#endif	// __USER_H__