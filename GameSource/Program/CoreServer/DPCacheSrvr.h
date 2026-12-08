#ifndef __DPCACHESRVR_H__
#define __DPCACHESRVR_H__

#pragma once

#include "DPMng.h"
#include "ServerDesc.h"
#include "Player.h"
#include "guild.h"

#undef	theClass
#define theClass	CDPCacheSrvr
#undef	theParameters
#define theParameters	CAr & ar, DPID, DPID, u_long

#ifdef __NEWGUILD
class CGuild;
#endif	// __NEWGUILD
class CDPCacheSrvr : public CDPMng
{
#ifdef __INSTANCE_DUNGEON
public:
#else	// __INSTANCE_DUNGEON
private:
#endif	// __INSTANCE_DUNGEON
	CServerDescArray	m_apServer;

public:
//	Constructions
	CDPCacheSrvr();
	virtual	~CDPCacheSrvr();
//	Overrides
	virtual void	SysMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID idFrom );
	virtual void	UserMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID idFrom );
//	Operations
	void	SendProcServerList( DPID dpid );
    void OnCommandWorldRoute(CAr& ar, DPID cache, DPID user, u_long);
    void OnGMCommandResult(CAr& ar, DPID cache, DPID user, u_long);
    void SendGMInfoResult(CPlayer* actor,DWORD packetType,CAr& payload);

	void	SendHdr( DWORD dwHdr, DPID dpidCache, DPID dpidUser );
    void SendSessionLeave(DPID cache,DPID user,DWORD key,__int64 generation);
	void	SendWhisper( const CHAR* sPlayerFrom, const CHAR* sPlayerTo, u_long idFrom, u_long idTo, const CHAR* lpString, CPlayer* pTo, int nSearch = 0 );
	void	SendMessengerTyping( const CHAR* sender, u_long senderId, BYTE active, CPlayer* target );
	void	SendSay( const CHAR* sPlayerFrom, const CHAR* sPlayerTo, u_long idFrom, u_long idTo, const CHAR* lpString, CPlayer* pTo, int nSearch = 0 );
	void	SendGMSay( const CHAR* sPlayerFrom, const CHAR* sPlayerTo, const CHAR* lpString, CPlayer* pTo );
	void	SendFriendState( CPlayer* pTo );
	void	SendFriendJoin( CPlayer* pTo, CPlayer* pFriend );
	void	SendFriendLogOut( CPlayer* pTo, u_long uidPlayer );
	void	SendSetFriendState( CPlayer* pTo );
#ifdef __NEWGUILD
    void PublishCommittedGuildNameV1(u_long guild,const char* name){SendGuildSetName(guild,name);}
    void RejectGuildNameV1(CPlayer* player){SendGuildError(player,1);}
#endif
	void	SendFriendNoIntercept( CPlayer* pTo, CPlayer* pFriend, int state );
	void	SendFriendIntercept( CPlayer* pPlayer, CPlayer* pFriend );
	void	SendFriendIntercept( CPlayer* pPlayer, u_long uFriendid );
	void	SendFriendNoIntercept( CPlayer* pTo, u_long uFriendid, int state );
	void	SendOneFriendState( CPlayer* pTo, u_long uidPlayer, DWORD dwState );
	void	SendModifyMode( DWORD dwMode, BYTE f, u_long idFrom, CPlayer* pTo );
#ifdef __MSVR
	void	SendSummonPlayer( u_long idOperator, u_long uIdofMulti, DWORD dwWorldID, const D3DXVECTOR3 & vPos, CPlayer* pPlayer );
#else	// __MSVR
	void	SendSummonPlayer( u_long idOperator, DWORD dwWorldID, const D3DXVECTOR3 & vPos, CPlayer* pPlayer );
#endif	// __MSVR
	void	SendTeleportPlayer( u_long idOperator, CPlayer* pPlayer );
	void	SendKillPlayer( CPlayer* pPlayer );
	void	SendGetPlayerAddr( const CHAR* lpszPlayer, const CHAR* lpAddr, CPlayer* pOperator );
	void	SendGetPlayerCount( u_short uCount, CPlayer* pOperator );
	void	SendGetCorePlayer( CPlayer* pOperator );
	void	SendSystem( const CHAR* lpString );
	void	SendDefinedText( int dwText, DPID dpidCache, DPID dpidUser, LPCSTR lpszFormat, ... );
	void	SendErrorParty( DWORD dwError, CPlayer* pPlayer );
	void	SendAddFriend( u_long uLeader, u_long uMember, LONG nLeaderJob, BYTE nLeaderSex, char * szLeaderName, CPlayer* pMember );
	void	SendAddFriendNotFound( char * szMemberName, CPlayer* pLeader );
	void	SendBlock( BYTE nGu, char *szName, CPlayer* pTo );
	void	SendTagResult( CPlayer* pPlayer, BYTE cbResult );

#ifdef __S1012_SHOPCOST
	void	SendGameRate( FLOAT fRate, BYTE nFlag );
#endif // __S1012_SHOPCOST

#ifdef __INSTANCE_DUNGEON
	BOOL	SendRuneq( DWORD dwWorldId, DWORD dwAddId, DPID dpid );
#endif	// __INSTANCE_DUNGEON

#ifdef __J0519
	void	SendSetPlayerName( u_long idPlayer, const char* lpszPlayer );
#endif	// __J0519
#ifdef __J0601
	void	SendSnoop( const char* lpszString, CPlayer* pSnoop );
#endif	// __J0601

	USES_PFNENTRIES;
//	Handlers
	void	OnAddConnection( DPID dpid );
	void	OnRemoveConnection( DPID dpid );

	void	OnAddPlayer( CAr & ar, DPID dpidCache, DPID dpidUser, u_long );
	void	OnQueryRemovePlayer( CAr & ar, DPID dpidCache, DPID dpidUser, u_long );

	void	OnAddPartyMember( CAr & ar, DPID dpidCache, DPID dpidUser, u_long );
	void	OnRemovePartyMember( CAr & ar, DPID dpidCache, DPID dpidUser, u_long );
	void	OnPartyChangeTroup( CAr & ar, DPID dpidCache, DPID dpidUser, u_long );
	void	OnPartyChangeName( CAr & ar, DPID dpidCache, DPID dpidUser, u_long );
	void	OnPartyChangeItemMode( CAr & ar, DPID dpidCache, DPID dpidUser, u_long );
	void	OnPartyChangeExpMode( CAr & ar, DPID dpidCache, DPID dpidUser, u_long );

	void	OnAddFriend( CAr & ar, DPID dpidCache, DPID dpidUser, u_long );
	void	OnGetFriendState( CAr & ar, DPID dpidCache, DPID dpidUser, u_long );
	void	OnSetFrinedState( CAr & ar, DPID dpidCache, DPID dpidUser, u_long );
	void	OnFriendInterceptState( CAr & ar, DPID dpidCache, DPID dpidUser, u_long );
	void	OnRemoveFriend( CAr & ar, DPID dpidCache, DPID dpidUser, u_long );

#ifdef __INSTANCE_DUNGEON
	void	OnRuneq( CAr & ar, DPID dpidCache, DPID dpidUser, u_long );
#endif	// __INSTANCE_DUNGEON

#if defined(__NEWGUILD) && defined(__H0621_GUILDRANK__)
public:
	void	SendUpdateGuildRank();
#endif
#ifdef __NEWGUILD
	void	OnDestroyGuild( CAr & ar, DPID dpidCache, DPID dpidUser, u_long );
	void	OnAddGuildMember( CAr & ar, DPID dpidCache, DPID dpidUser, u_long );
	void	OnRemoveGuildMember( CAr & ar, DPID dpidCache, DPID dpidUser, u_long );
	void	OnGuildMemberLv( CAr & ar, DPID dpidCache, DPID dpidUser, u_long );
	void	OnGuildAuthority( CAr & ar, DPID dpidCache, DPID dpidUser, u_long );
	void	OnGuildPenya( CAr & ar, DPID dpidCache, DPID dpidUser, u_long );
	void	OnGuildSetName( CAr & ar, DPID dpidCache, DPID dpidUser, u_long uBufSize );
	void	OnGuildRank( CAr & ar, DPID dpidCache, DPID dpidUser, u_long uBufSize );
#ifdef __ADDNEWGUILD
	void	OnGuildClass( CAr & ar, DPID dpidCache, DPID dpidUser, u_long uBufSize );
	void	OnGuildNickName( CAr & ar, DPID dpidCache, DPID dpidUser, u_long uBufSize );
#endif // __ADDNEWGUILD
//	void	SendAddGuildMember( u_long idPlayer, const char* lpszPlayer, u_long idGuild, CPlayer* pPlayer );
	void	SendAddGuildMember( const GUILD_MEMBER_INFO & info, const char* lpszPlayer, u_long idGuild, CPlayer* pPlayer );
public:
	void	SendRemoveGuildMember( u_long idPlayer, u_long idGuild, CPlayer* pPlayer );
private:
	void	SendGuildMemberLv( u_long idPlayer, int nMemberLv, CPlayer* pPlayer );
	void	SendGuildSetName( u_long idGuild, const char* szName );

#ifdef __ADDNEWGUILD
	void	SendGuildClass( u_long idPlayer, int nClass, CPlayer* pPlayer );
	void	SendGuildNickName( u_long idPlayer, LPCTSTR strNickName, CPlayer* pPlayer );
#endif // __ADDNEWGUILD
public:
	void	SendGuild( CGuild* pGuild, CPlayer* pPlayer );
#ifdef __YDIALOGBOX_COLOR0309
	void	SendGuildChat( const char* lpszPlayer, const char* sChat, CPlayer* pPlayer, OBJID objid );
#else // __YDIALOGBOX_COLOR0309
	void	SendGuildChat( const char* lpszPlayer, const char* sChat, CPlayer* pPlayer );
#endif // __YDIALOGBOX_COLOR0309
	void	SendGuildMemberLogin( CPlayer* pTo, BYTE nLogin, u_long uPlayerId, u_long uMultiNo );
	void	SendGuildMemberGameJoin( CPlayer * pTo, int nMaxLogin, u_long uLoginPlayerId[], u_long uLoginGuildMulti[] );
	void	SendGuildError( CPlayer * pTo, int nError );
	void	SendGuildRank( CPlayer * pTo );
	void	SendGuildMsgControl( GUILD_MSG_HEADER* pHeader, DWORD pPenya, BYTE cbCloak );
private:

// WAR
#ifdef __GUILDWAR
	void	SendDeclWar( u_long idDecl, const char* pszMaster, CPlayer* pPlayer );
	void	SendAcptWar( u_long idWar, u_long idDecl, u_long idAcpt );
	void	SendSurrender( u_long idWar, CGuild* pDecl, CGuild* pAcpt, u_long idPlayer, const char* sPlayer, BOOL bDecl );	// 1
	void	SendSurrender( u_long idWar, u_long idPlayer, const char* sPlayer, BOOL bDecl, CPlayer* pPlayer );	// 2
	void	OnDeclWar( CAr & ar, DPID dpidCache, DPID dpidUser, u_long );
	void	OnAcptWar( CAr & ar, DPID dpidCache, DPID dpidUser, u_long );
	void	OnSurrender( CAr & ar, DPID dpidCache, DPID dpidUser, u_long );
	void	OnQueryTruce( CAr & ar, DPID dpidCache, DPID dpidUser, u_long );
	void	OnAcptTruce( CAr & ar, DPID dpidCache, DPID dpidUser, u_long );
public:
	void	SendWarEnd( u_long idWar, int nWptDecl, int nWptAcpt, int nType );
	void	SendWarDead( u_long idWar, const char* lpszPlayer, BOOL bDecl, CPlayer* pPlayer );
	void	SendQueryTruce( CPlayer* pPlayer );
#ifdef __CHARGEDITEM0728
	void	SendBuyingInfo( PBUYING_INFO2 pbi2, CPlayer* pPlayer );
#endif	// __CHARGEDITEM0728
private:
#endif	// __GUILDWAR

	void	OnAddVote( CAr & ar, DPID dpidCache, DPID dpidUser, u_long uBufSize );
	void	OnRemoveVote( CAr & ar, DPID dpidCache, DPID dpidUser, u_long uBufSize );
	void	OnCloseVote( CAr & ar, DPID dpidCache, DPID dpidUser, u_long uBufSize );
	void	OnCastVote( CAr & ar, DPID dpidCache, DPID dpidUser, u_long uBufSize );
#endif	// __NEWGUILD

	void	OnPartyChangeLeader( CAr & ar, DPID dpidCache, DPID dpidUser, u_long uBufSize );
	void	OnSendTag( CAr & ar, DPID dpidCache, DPID dpidUser, u_long uBufSize );
};

inline void CDPCacheSrvr::SendHdr( DWORD dwHdr, DPID dpidCache, DPID dpidUser )
{
	BEFORESENDSOLE( ar, dwHdr, dpidUser );
	SEND( ar, this, dpidCache );
}

#endif	// __DPCACHESRVR_H__