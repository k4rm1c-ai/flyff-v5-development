#ifndef __DPCORESRVR_H__
#define __DPCORESRVR_H__

#pragma once

#include "DPMng.h"
#include "MsgHdr.h"

#ifdef __NEWGUILD
#include "guild.h"
#endif

#undef	theClass
#define theClass	CDPCoreSrvr
#undef	theParameters
#define theParameters	CAr & ar, LPBYTE lpBuf, u_long uBufSize

class CDPCoreSrvr : public CDPMng
{
public:
//	Constructions
	CDPCoreSrvr();
	virtual	~CDPCoreSrvr();
	
//	Operations
	virtual void	SysMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID dpid );
	virtual void	UserMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID dpid );

	void	SendPartyName( DPID dpid );
	void	SendTagResult( u_long idFrom, BYTE cbResult );

	void	OnAddConnection( DPID dpid );
	void	OnRemoveConnection( DPID dpid );

#ifdef __NEWGUILD
	void	SendAddVoteResult( VOTE_INSERTED_INFO & info );
#endif

	
#ifdef __GUILD0712
	void	SendDelPlayer( u_long idPlayer, u_long idGuild );
#endif	// __GUILD0712
	
#ifdef __ADDNEWGUILD
	void	SendMemberTime( u_long idPlayer, LPCTSTR tGuildMember );
    void SendGuildRejoinResetV1(DWORD owner,const char (&expiry)[13]);
    void SendGuildRenameCommittedV1(DWORD guild,ULONGLONG publication,const char* previous,const char* desired);
    void SendGuildInitialNameResultV1(DWORD guild,DWORD owner,DWORD outcome,const char* name);
#endif // __ADDNEWGUILD

#ifdef __CHARGEDITEM0728
	void	SendBuyingInfo( PBUYING_INFO2 pbi2 );	// 3
#endif	// __CHARGEDITEM0728

#ifdef __J0519
	void	SendSetPlayerName( u_long idPlayer, const char* lpszPlayer, DWORD dwData, BOOL f );
#endif	// __J0519

//	Handlers	
	USES_PFNENTRIES;
#ifdef __NEWGUILD
	void	OnCreateGuild( CAr & ar, LPBYTE lpBuf, u_long uBufSize );
	void	OnDestroyGuild( CAr & ar, LPBYTE lpBuf, u_long uBufSize );
	void	OnAddGuildMember( CAr & ar, LPBYTE lpBuf, u_long uBufSize );
	void	OnRemoveGuildMember( CAr & ar, LPBYTE lpBuf, u_long uBufSize );
	void	OnGuildMemberLv( CAr & ar, LPBYTE lpBuf, u_long uBufSize );
#ifdef __ADDNEWGUILD
	void	OnGuildClass( CAr & ar, LPBYTE lpBuf, u_long uBufSize );
	void	OnGuildNickName( CAr & ar, LPBYTE lpBuf, u_long uBufSize );
#endif // __ADDNEWGUILD
	void	OnGuildLogo( CAr & ar, LPBYTE lpBuf, u_long uBufSize );
	void	OnGuildNotice( CAr & ar, LPBYTE lpBuf, u_long uBufSize );
	void	OnAddVote( CAr & ar, LPBYTE lpBuf, u_long uBufSize );
	void	OnRemoveVote( CAr & ar, LPBYTE lpBuf, u_long uBufSize );
	void	OnCloseVote( CAr & ar, LPBYTE lpBuf, u_long uBufSize );
	void	OnCastVote( CAr & ar, LPBYTE lpBuf, u_long uBufSize );
	void	OnGuildPenya( CAr & ar, LPBYTE lpBuf, u_long uBufSize );
	void	OnGuildAuthority( CAr & ar, LPBYTE lpBuf, u_long uBufSize );
	void	OnGuildSetName( CAr & ar, LPBYTE lpBuf, u_long uBufSize );
#ifdef __GUILDWAR
	void	OnAcptWar( CAr & ar, LPBYTE lpBuf, u_long uBufSize );
	void	OnWarEnd( CAr & ar, LPBYTE lpBuf, u_long uBufSize );
	void	OnSurrender( CAr & ar, LPBYTE lpBuf, u_long uBufSize );
	void	OnWarDead( CAr & ar, LPBYTE lpBuf, u_long uBufSize );
	void	OnWarMasterAbsent( CAr & ar, LPBYTE lpBuf, u_long uBufSize );
#endif	// __GUILDWAR
#endif	// __NEWGUILD
	void	OnRemoveFriend( CAr & ar, LPBYTE lpBuf, u_long uBufSize );
	void	OnAddPartyName( CAr & ar, LPBYTE lpBuf, u_long uBufSize );
	void	OnTag( CAr & ar, LPBYTE lpBuf, u_long uBufSize );
	void	OnWanted( CAr & ar, LPBYTE lpBuf, u_long uBufSize );	

#ifdef __J0601
	void	OnSnoopGuild( CAr & ar, LPBYTE lpBuf, u_long uBufSize );	
#endif	// __J0601
};

#endif	// __DPLOGINSRVR_H__