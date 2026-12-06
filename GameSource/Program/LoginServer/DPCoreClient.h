#ifndef __DPCORECLIENT_H__
#define __DPCORECLIENT_H__

#pragma once

#include "DPMng.h"

#undef	theClass
#define	theClass	CDPCoreClient
#undef theParameters
#define theParameters	CAr & ar

class CDPCoreClient : public CDPMng
{

public:
	CDPCoreClient();
	virtual	~CDPCoreClient();

	// Operations
	virtual	void SysMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID idFrom );
	virtual void UserMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID idFrom );

	void	SendToServer( LPVOID lpMsg, DWORD dwMsgSize )
		{	Send( lpMsg, dwMsgSize, DPID_SERVERPLAYER );	}

	void	SendPreJoin( DWORD dwAuthKey, const TCHAR* lpszAccount, u_long idPlayer, const TCHAR* lpszPlayer );
#ifdef __J0519
	void	SendLeave( u_long idPlayer,DWORD key );
#else	// __J0519
	void	SendLeave( char* lpszPlayer,DWORD key );
#endif	// __J0519

#ifdef __J1121
	void	QueryTickCount( void );
	void	OnQueryTickCount( CAr & ar );
#endif	// __J1121
	USES_PFNENTRIES;
	// Handlers
	void	OnPreJoin( CAr & ar );	// result
	void	OnQueryRemovePlayer( CAr & ar );
};

#endif	// __DPCORECLIENT_H__