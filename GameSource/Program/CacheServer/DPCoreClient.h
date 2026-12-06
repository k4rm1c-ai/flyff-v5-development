#ifndef __DPCORECLIENT_H__
#define __DPCORECLIENT_H__

#pragma once

#include "DPMng.h"
#include "GMCommand.h"

#include "messenger.h"

#undef	theClass
#define	theClass	CDPCoreClient
#undef theParameters
#define theParameters	CAr & ar, DPID dpidUser

class CPlayer;
class CDPCoreClient : public CDPMng
{
public:
//	Constructions
	CDPCoreClient();
	virtual	~CDPCoreClient();
//	Overrides
	virtual	void SysMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID idFrom );
	virtual void UserMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID idFrom );
//	Operations
	void	SendToServer( DPID dpidUser, LPVOID lpMsg, DWORD dwMsgSize );
	void	SendAddPlayer( DPID dpid, const CPlayer* pPlayer, CMessenger & messenger );
	void	SendHdr( DPID dpid/*player*/, DWORD dwHdr );
	void	SendRemovePlayer( DPID dpidUser,DWORD key,__int64 generation );
    void SendCommandWorldRoute(CPlayer* player, BOOL ready=TRUE);
    void SendGMCommandResult(const GMCommand::Context&,BYTE status);
    void OnGMInfoResult(CAr&,DPID);
// Handlers
	USES_PFNENTRIES;
protected:
	void	OnProcServerList( CAr & ar, DPID );
	void	OnProcServer( CAr & ar, DPID );
	void	OnLeave( CAr & ar, DPID dpid );
	void	OnDestroyAllPlayers( CAr & ar, DPID dpid );
	void	OnJoin( CAr & ar, DPID dpid );
//	Operator commands
	void	OnSay( CAr & ar, DPID dpid );
	void	OnKillPlayer( CAr & ar, DPID dpid );
#ifdef __INSTANCE_DUNGEON
	void	OnRuneq( CAr & ar, DPID dpid );
	void	SendRuneq( DWORD dwWorldId, DWORD dwAddId );
#endif	// __INSTANCE_DUNGEON
};

inline void CDPCoreClient::SendToServer( DPID dpidUser, LPVOID lpMsg, DWORD dwMsgSize )
{
	*(UNALIGNED DPID*)lpMsg		= dpidUser;
	Send( lpMsg, dwMsgSize, DPID_SERVERPLAYER );
}

#endif	// __DPCORECLIENT_H__