#ifndef __DPLOGINSRVR_H__
#define __DPLOGINSRVR_H__

#pragma once

#include "DPMng.h"

#undef	theClass
#define theClass	CDPLoginSrvr
#undef	theParameters
#define theParameters	CAr & ar

class CDPLoginSrvr : public CDPMng
{
public:
//	Constructions
	CDPLoginSrvr();
	virtual	~CDPLoginSrvr();
//	Overrides
	virtual void	SysMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID idFrom );
	virtual void	UserMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID idFrom );
//	Operations

	void	SendQueryRemovePlayer( const CHAR* lpszAccount,DWORD key,u_long id );
//	Handlers
	USES_PFNENTRIES;

	void	OnAddConnection( DPID dpid );
	void	OnRemoveConnection( DPID dpid );

#ifdef __J1121
	void	OnQueryTickCount( CAr & ar );
#endif	// __J1121
	void	OnPreJoin( CAr & ar );
	void	OnLeave( CAr & ar );
};

#endif	// __DPLOGINSRVR_H__