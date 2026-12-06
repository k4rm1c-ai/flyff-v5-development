#ifndef __DPDATABASECLIENT_H__
#define __DPDATABASECLIENT_H__

#pragma once

#include "DPMng.h"

#undef	theClass
#define	theClass	CDPDatabaseClient
#undef theParameters
#define theParameters	CAr & ar, DPID, LPBYTE, u_long

class CDPDatabaseClient : public CDPMng
{
public:
//	Constructions
	CDPDatabaseClient();
	virtual	~CDPDatabaseClient();
//	Overrides
	virtual	void SysMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID idFrom );
	virtual void UserMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID idFrom );
//	Operations	
	void	SendToServer( DPID idFrom, LPVOID lpMsg, DWORD dwMsgSize );
#ifdef __J0519
	void	SendLeave( const char* lpszAccount, u_long idPlayer, DWORD dwPlayTime,DWORD authKey );
#else	// __J0519
	void	SendLeave( const char* lpszAccount, const char* lpszPlayer, DWORD dwPlayTime,DWORD authKey );
#endif	// __J0519
	void	SendCloseError( const char* lpszAccount,DWORD authKey );

#ifdef __MSVR
	void	SendGetPlayerList( DPID idFrom, const char* lpszAccount, const char* lpszPassword, DWORD dwAuthKey, u_long uIdofMulti );
#endif	// __MSVR

	USES_PFNENTRIES;
//	Handlers
	void	OnPlayerList( CAr & ar, DPID dpid, LPBYTE lpBuf, u_long uBufSize );
	void	OnCloseExistingConnection( CAr & ar, DPID dpid, LPBYTE lpBuf, u_long uBufSize );
	void	OnFail( CAr & ar, DPID dpid, LPBYTE lpBuf, u_long uBufSize );
    void OnError(CAr& ar,DPID dpid,LPBYTE lpBuf,u_long bytes);
	void	OnOneHourNotify( CAr & ar, DPID dpid, LPBYTE lpBuf, u_long uBufSize );
};

inline void CDPDatabaseClient::SendToServer( DPID idFrom, LPVOID lpMsg, DWORD dwMsgSize )
	{	*(UNALIGNED DPID*)lpMsg		= idFrom;	Send( lpMsg, dwMsgSize, DPID_SERVERPLAYER );	}

#endif	// __DPDATABASECLIENT_H__