#ifndef __SNAPSHOT_H__
#define	__SNAPSHOT_H__

#pragma once

#include "Ar.h"
//#include "BLQueue.h"
#include "mempooler.h"
#include <DPlay.h>
//#include <winsock.h>

class CSnapshot
{
public:
//	static CMemPool<CSnapshot>*	m_pPool;

public:
	DPID	dpidCache;
	DPID	dpidUser;
	CAr		ar;
	short	cb;

private:
	CRIT_SEC	m_AccessLock;
	
public:
	// Constructions
	CSnapshot();
	CSnapshot( DPID idCache, DPID idUser, OBJID objid, DWORD dwHdr );
	virtual	~CSnapshot();

	// Operations
	void	SetSnapshot( DPID idCache, DPID idUser, OBJID objid, DWORD dwHdr );

#ifdef __INFOCRITSECT_DEBUG__
	void	Lock( unsigned int uiLine/*=0*/, const char* rostrFileName/*=""*/ )	{	m_AccessLock.Enter( uiLine, rostrFileName );	}
	void	Unlock( unsigned int uiLine/*=0*/, const char* rostrFileName/*=""*/ )	{	m_AccessLock.Leave( uiLine, rostrFileName );	}
#else	// __INFOCRITSECT_DEBUG__
	void	Lock( void )	{	m_AccessLock.Enter();	}
	void	Unlock( void )	{	m_AccessLock.Leave();	}
#endif	// __INFOCRITSECT_DEBUG__

	void	Flush( void )
		{
//			CMclAutoLock Lock( m_AccessLock );
			m_AccessLock.Enter( theLineFile );	// lock1
			dpidCache	= dpidUser	= DPID_UNKNOWN;
			ar.Flush();
			cb	= 0;
			m_AccessLock.Leave( theLineFile );	// unlock1
		}
};
#endif	// __SNAPSHOT_H__