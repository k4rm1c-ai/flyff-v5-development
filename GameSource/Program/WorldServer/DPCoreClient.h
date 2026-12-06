#ifndef __DPCORECLIENT_H__
#define __DPCORECLIENT_H__

#include "DPMng.h"
#include "GMCommand.h"
#include "MsgHdr.h"
#include "WorldServer.h"
#include "misc.h"

#ifdef __NEWGUILD
#include "guild.h"
#endif	// __NEWGUILD

#define BEFOREPASS( ar, dw, wWorldSrvr, wCacheSrvr, dpid, objid )	\
	BEFORESENDDUAL( ar, PACKETTYPE_PASSAGE, MAKELONG( wWorldSrvr, wCacheSrvr ), dpid );	\
	ar << objid << dw;

#define PASS( ar )	\
	SEND( ar, this, DPID_SERVERPLAYER );

#define	BEFOREBROADCAST( ar, dw )	\
	BEFORESENDDUAL( ar, PACKETTYPE_BROADCAST, DPID_UNKNOWN, DPID_UNKNOWN );	\
	ar << dw;

#define	BROADCAST( ar )	\
	SEND( ar, this, DPID_SERVERPLAYER );

#define NEARBY( pCtrl, nWorldSrvr )	\
	short nWorldSrvr	= pCtrl->GetPosAttr();	\
	nWorldSrvr	= ( nWorldSrvr < 0 && nWorldSrvr != NULL_POS_ATTR? -nWorldSrvr: nWorldSrvr );

#undef	theClass
#define theClass	CDPCoreClient
#undef theParameters
#define theParameters CAr & ar, DPID, DPID, OBJID objid

class CDPCoreClient : public CDPMng
{
private:
	WSAEVENT	m_hWait;
	u_long	m_uRecharge;

private:
	void	MyRegister( u_long uKey );
	void	Recharge( u_long uBlockSize );
#ifdef __NEWGUILD
	BOOL	Contribute( CUser* pUser, DWORD dwPxpCount, DWORD dwPenya );
#endif

public:
#ifdef __DEADLOCK__
	static	DWORD	m_dwCurrHdr;
#endif	// __DEADLOCK__

public:
//	Constructions
	CDPCoreClient();
	virtual	~CDPCoreClient();
//	Override
	virtual	void	SysMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID idFrom );
	virtual	void	UserMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID idFrom );
//	Operations
	BOOL	Run( LPSTR lpszAddr, USHORT uPort, u_long uKey );
	BOOL	CheckIdStack( void );
/*	
	void	SendAddObj(
		CCtrl* pCtrl,
		DWORD dwWorldID, const D3DXVECTOR3 & vPos,	// for getting world
		BYTE bControl,
		WORD wWorldSrvr,
		WORD wCacheSrvr = 0,
		DPID dpidUser = DPID_UNKNOWN	// if is not 0xFFFFFFFF, player
	);
	void	SendRemoveObj(
		OBJID objid, WORD wWorldSrvr
	);
	void	SendControl(
		CCtrl* pCtrl,
		DWORD dwWorldID, const D3DXVECTOR3 & vPos,	// for getting world
		WORD wWorldSrvr,
		WORD wCacheSrvr = 0,
		DPID dpidUser = DPID_UNKNOWN	// if is not 0xFFFFFFFF, player
	);

	void	SendDamage( CMover* pMover, OBJID idAttacker, DWORD dwHit, DWORD dwAtkFlags );
	void	SendMoverDeath( CMover* pMover, CMover* pAttacker, DWORD dwMsg );
	void	SendMoverSetDestPos( CMover* pMover, D3DXVECTOR3 & vPos, BYTE fForward );
	void	SendMoverSetDestObj( CMover* pMover, OBJID objid, float fRange );


	void	SendCreateItem( OBJID objid, CItemBase* pItemBase, BYTE* pnId, BYTE* pnNum, BYTE nCount, WORD wWorldSrvr );
	void	SendCreateItem( CItemBase* pItemBase, DWORD dwWorldID, const D3DXVECTOR3 & vPos, WORD wWorldSrvr );
	void	SendRemoveItem( OBJID objid, BYTE nItemType, BYTE nId, BYTE nNum, WORD wWorldSrvr );
	void	SendRemoveAllItem( OBJID objid, DWORD dwItemId, WORD wWorldSrvr );
	void	SendSyncItem( CMover* pMover, WORD wWorldSrvr );
	void	SendRemoveVendorItem( OBJID objid, CHAR cTab, BYTE nId, BYTE nNum, WORD wWorldSrvr );
	void	SendSetExperience( CMover* pMover, DWORD dwExp1, DWORD dwExp2, WORD wLevel );
	void	SendSetFxp( CMover* pMover, int nFxp, WORD wFlightLv );
	void	SendSetGrowthLearningPoint( CMover* pMover, long nRemainGP, long nRemainLP );
	void	SendDoEquip( CMover* pMover, BYTE nId );
	void	SendTradeCancel( CUser* pUser );
	void	SendTradeOk( CUser* pUser, CUser* pTrader );
	void	SendMeleeAttack( CMover* pMover, DWORD dwAtkMsg, OBJID objid, int nParam2, int nParam3 );
	void	SendMeleeAttack2( CMover* pMover, DWORD dwAtkMsg, OBJID objid, int nParam2, int nParam3 );
	void	SendMagicAttack( CMover* pMover, DWORD dwAtkMsg, OBJID objid, int nParam2, int nParam3, int nMagicPower, int idSfxHit );
	void	SendUseSkill( CMover* pMover, WORD wType, WORD wId, OBJID objid, int nUseType );
	void	SendRevivalLodestar( CUser* pUser );

	void	Deliver( OBJID objid, LPBYTE lpBuffer, u_long uBufSize, WORD wWorldSrvr );
*/
	void	SendAddOperatorID( u_long uPlayerId );
	void	SendSystemMessage( LPCTSTR lpsz );
//	Operator commands
	void	SendWhisper( u_long idFrom, u_long idTo, const CHAR* lpString );
	void	SendMessengerTyping( u_long idFrom, u_long idTo, BYTE active );
	void	SendMessengerPresence( CUser* pUser, DWORD state );

	void	SendSay( u_long idFrom, u_long idTo, const CHAR* lpString );
	void	SendModifyMode( DWORD dwMode, BYTE fAdd, u_long idFrom, u_long idTo );
	void	SendShout( CUser* pUser, const CHAR* lpString );
	void	SendPartyChat( CUser* pUser, const CHAR* lpString );

	void	SendUserPartySkill( u_long uidPlayer, int nMode, DWORD dwSkillTime, int nRemovePoint,BOOL stack=FALSE );
	void	SendGMSay( u_long idPlayer, DWORD dwWorldID, const CHAR* lpString );
	void	SendPlayMusic( DWORD dwWorldID, u_long idmusic );
	void	SendPlaySound( DWORD dwWorldID, u_long idsound );
	void	SendSummonPlayer( u_long idOperator, DWORD dwWorldID, const D3DXVECTOR3 & vPos, u_long idPlayer );
    void SendBatchSummon(CUser* actor,int level,int job);
    void SendGMRemoveBuff(CUser* actor,u_long targetId,BOOL rebuff=FALSE);
    void OnGMRemoveBuff(CAr& ar,DPID,DPID,OBJID);
	void	SendTeleportPlayer( u_long idOperator, u_long idPlayer );
    void SendGMCommandResult(const GMCommand::Context&,BYTE status,DWORD committingHandoff=0);
    void OnGMCommandFeedback(CAr&,DPID,DPID,OBJID);
	void	SendKillPlayer( u_long idOperator, u_long idPlayer );
	void	SendGetPlayerAddr( u_long idOperator, u_long idPlayer );
	void	SendGetPlayerCount( u_long idOperator );
	void	SendGetCorePlayer( u_long idOperator );
	void	SendSystem( const CHAR* lpString );
	void	SendToServer( LPBYTE lpBuffer, u_long uBufSize, DPID dpidCache, DPID dpidUser );
#ifdef __S0420
	void	SendEventRealItem( u_long uIdPlayer, int nRealItemIndex, int nRealItemCount );
#endif // __S0420
	void	SendPartyMemberLevel( CUser* pUser );
	void	SendPartyLevel( CUser* pUser, DWORD dwLevel, DWORD dwPoint );


	void	SendPartyMemberFlightLevel( CUser* pUser );
	void	SendPartyMemberJob( CUser* pUser );
	void	SendAddPartyExp( u_long uPartyId, int nMonLv,DWORD flags=0 );
	void	SendRemovePartyPoint( u_long uPartyId, int nRemovePoint );
	void	SendAddPartyMemberSkill( u_long idLeader, LONG nLeaderLevel, LONG nLeaderJob, BYTE nLeaderSex, u_long idMember, LONG nMemberLevel, LONG nMemberJob, BYTE nMemberSex, DWORD dwPoint );
	void	SendFriendChangeJob( CUser* pUser );
#ifdef __S1012_SHOPCOST
	void	SendGameRate( FLOAT fRate, BYTE nFlag );
	void	SendSetMonsterRespawn( u_long uidPlayer, DWORD dwMonsterID, DWORD dwRespawnNum, DWORD dwAttackNum, DWORD dwRect, DWORD dwRespawnTime, BOOL bFlying );
#endif // __S1012_SHOPCOST
	void	SendSetItemEvent( u_long uidPlayer, int nStartYear, int nStartMonth, int nStartDay, int nStartHour, int nEndYear, int nEndMonth, int nEndDay, int nEndHour );
	void	SendFallSnow();
	void	SendFallRain();
    void SendWeatherOverrideV1(int action);
	void	SendStopSnow();
	void	SendStopRain();
//	void	SendSetPointParam( CMover* pMover, int nParam, int nVal );
#ifdef __J0103
	void	SendScriptTransPenya( u_long idCompany, u_long idPlayer, int nPenya );
	void	SendScriptTransPxp( u_long idCompany, u_long idPlayer, int nPxp );
#endif	// __J0103

#ifdef __INSTANCE_DUNGEON
	void	SendRuneq( DWORD dwWorldId, DWORD dwAddId = NULL_ID );
	void	OnRuneq( CAr & ar, DPID, DPID, OBJID );
#endif	// __INSTANCE_DUNGEON

#ifdef __NPP_050308
	void	OnCWWantedList( CAr & ar, DPID, DPID, DPID );
	void	OnCWWantedReward( CAr & ar, DPID, DPID, DPID );
	void	SendSetPartyDuel( u_long idParty1, u_long idParty2, BOOL bDuel );
#endif // __NPP_050308

#ifdef __NEWGUILD
//	void	SendCreateGuild( u_long idPlayer, const char* szGuild );
	void	SendCreateGuild( GUILD_MEMBER_INFO* info, int nSize, const char* szGuild );
	void	SendGuildChat( CUser* pUser, const char* sChat );
	BOOL	SendGuildStat(  CUser* pUser, GUILD_STAT stat, DWORD data );
	void	SendGuildGetPay( u_long uGuildId, DWORD nGoldGuild );
	void	SendGuildChangeJobLevel( CUser * pUser );
	void	SendGuildMsgControl_Bank_Item( CUser* pUser, CItemElem* pItemElem, BYTE p_Mode );
	void	SendGuildMsgControl_Bank_Penya( CUser* pUser, DWORD p_Penya, BYTE p_Mode, BYTE cbCloak );
#ifdef __GUILDWAR
	void	SendWarDead( u_long idPlayer );
	void	SendWarMasterAbsent( u_long idWar, BOOL bDecl );
	void	SendWarTimeout( u_long idWar );
	void	OnWarDead( CAr & ar, DPID, DPID, OBJID );
	void	OnWarEnd( CAr & ar, DPID, DPID, OBJID );
#endif	// __GUILDWAR
#endif	// __NEWGUILD

	void	SendAddFriendNameReqest( u_long uLeaderid, LONG nLeaderJob, BYTE nLeaderSex, u_long uMember, const char * szLeaderName, const char * szMemberName );
	void	SendBlock( BYTE nGu, u_long uidPlayerTo, char *szNameTo, u_long uidPlayerFrom );
	void	SendWCWantedGold( LPCTSTR szPlayer, u_long idPlayer, int nGold, LPCTSTR szMsg, LPCTSTR szPoster );
	void	SendWCWantedReward( u_long idPlayer, u_long idAttacker, LPCTSTR szAttacker, DWORD dwWorldID, const D3DXVECTOR3& vPos );

#ifdef __J0524
	void	SendQuerySetGuildName( u_long idPlayer, u_long idGuild, const char* lpszGuild, BYTE nId );
#endif	// __J0524

#ifdef __J0601
	void	SendSetSnoop( u_long idPlayer, u_long idSnoop, BOOL bRelease  );
	void	OnSetSnoop( CAr & ar, DPID, DPID, OBJID );
	void	SendSetSnoopGuild( u_long idGuild, BOOL bRelease, u_long operatorId );
	void	SendChat( u_long idPlayer1, u_long idPlayer2, const char* lpszChat );
#endif	// __J0601

protected:
	// Handlers
	USES_PFNENTRIES;

	void	OnLoadWorld( CAr & ar, DPID, DPID, OBJID );
#ifdef __J1121
	void	OnQueryTickCount( CAr & ar, DPID, DPID, OBJID );
#endif	// __J1121
	void	OnRecharge( CAr & ar, DPID, DPID, OBJID );
/*
	void	OnAddObj( CAr & ar, DPID dw, DPID dpidUser, OBJID objid );
	void	OnRemoveObj( CAr & ar, DPID, DPID, OBJID objid );
	void	OnControl( CAr & ar, DPID dw, DPID dpidUser, OBJID objid );
	void	OnDamage( CAr & ar, DPID, DPID, OBJID objid );
	void	OnMoverDeath( CAr & ar, DPID, DPID, OBJID objid );
	void	OnChat( CAr & ar, DPID, DPID, OBJID objid );
	void	OnDuplicate( CAr & ar, DPID, DPID uAttr, OBJID );
	void	OnUnify( CAr & ar, DPID, DPID uAttr, OBJID );
	void	OnCreateItem( CAr & ar, DPID, DPID, OBJID objid );
	void	OnRemoveItem( CAr & ar, DPID, DPID, OBJID objid );
	void	OnRemoveAllItem( CAr & ar, DPID, DPID, OBJID objid );
	void	OnRemoveVendorItem( CAr & ar, DPID, DPID, OBJID objid );
	void	OnDoEquip( CAr & ar, DPID, DPID, OBJID objid );
	void	OnMoveItem( CAr & ar, DPID, DPID, OBJID objid );
	void	OnSyncItem( CAr & ar, DPID, DPID, OBJID objid );
	void	OnTrade( CAr & ar, DPID, DPID, OBJID objid );
	void	OnTradeCancel( CAr & ar, DPID, DPID, OBJID objid );
	void	OnTradeOk( CAr & ar, DPID, DPID, OBJID objid );
	void	OnSetExperience( CAr & ar, DPID, DPID, OBJID objid );
	void	OnSetFxp( CAr & ar, DPID, DPID, OBJID objid );
	void	OnSetGrowthLearningPoint( CAr & ar, DPID, DPID, OBJID objid );
	void	OnIncStatLevel( CAr & ar, DPID, DPID, OBJID objid );
	void	OnIncJobLevel( CAr & ar, DPID, DPID, OBJID objid );
	void	OnChangeJob( CAr & ar, DPID, DPID, OBJID objid );
	void	OnSetQuest( CAr & ar, DPID, DPID, OBJID objid );
	void	OnScriptRemoveQuest( CAr & ar, DPID, DPID, OBJID objid );
*/
	void	OnModifyMode( CAr & ar, DPID, DPID, OBJID objid );
    void OnTrustedSummonPlayer(CAr& ar, DPID cache, DPID user, OBJID);
    void OnTrustedTeleportPlayer(CAr& ar, DPID cache, DPID user, OBJID);

/*
	void	OnOpenShopWnd( CAr & ar, DPID, DPID, OBJID objid );
	void	OnCloseShopWnd( CAr & ar, DPID, DPID, OBJID objid );
	void	OnPlayerMoved( CAr & ar, DPID, DPID, OBJID objid );
	void	OnPlayerBehavior( CAr & ar, DPID, DPID, OBJID objid );
	void	OnPlayerMoved2( CAr & ar, DPID, DPID, OBJID objid );
	void	OnPlayerBehavior2( CAr & ar, DPID, DPID, OBJID objid );
#ifdef __J0703
	void	OnPlayerCorr( CAr & ar, DPID, DPID, OBJID objid );
	void	OnPlayerCorr2( CAr & ar, DPID, DPID, OBJID objid );
#endif	// __J0703
	void	OnPlayerSetDestObj( CAr & ar, DPID, DPID, OBJID objid );
	void	OnMoverSetDestPos( CAr & ar, DPID, DPID, OBJID objid );

	void	OnMeleeAttack( CAr & ar, DPID, DPID, OBJID objid );
	void	OnMeleeAttack2( CAr & ar, DPID, DPID, OBJID objid );
	void	OnMagicAttack( CAr & ar, DPID, DPID, OBJID objid );
	void	OnRangeAttack( CAr & ar, DPID, DPID, OBJID objid );
	void	OnUseSkill( CAr & ar, DPID, DPID, OBJID objid );
	void	OnDoUseItem( CAr & ar, DPID, DPID, OBJID objid );

	void	OnSkillTaskBar( CAr & ar, DPID, DPID, OBJID objid );
	void	OnAddAppletTaskBar( CAr & ar, DPID, DPID, OBJID objid );
	void	OnRemoveAppletTaskBar( CAr & ar, DPID, DPID, OBJID objid );
	void	OnAddItemTaskBar( CAr & ar, DPID, DPID, OBJID objid );
	void	OnRemoveItemTaskBar( CAr & ar, DPID, DPID, OBJID objid );
*/
	void	OnSetPartyExp( CAr & ar, DPID, DPID, OBJID objid );
	void	OnRemovePartyPoint( CAr & ar, DPID, DPID, OBJID objid );
	void	OnPartyChangeTroup( CAr & ar, DPID, DPID, OBJID );
	void	OnPartyChangeName( CAr & ar, DPID, DPID, OBJID );
	void	OnAddFriend( CAr & ar, DPID, DPID, OBJID );
	void	OnRemovefriend( CAr & ar, DPID, DPID, OBJID );
//	Snapshot
//	void	OnSnapshot( CAr & ar, DPID, DPID, OBJID objid );
//	void	OnPlayerPos( CAr & ar, CUser* pUser );
//	void	OnPlayerDestPos( CAr & ar, CUser* pUser );
//	Operator commands
	void	OnShout( CAr & ar, DPID, DPID, OBJID );
	void	OnPlayMusic( CAr & ar, DPID, DPID, OBJID );
	void	OnPlaySound( CAr & ar, DPID, DPID, OBJID );

//	void	OnRevival( CAr & ar, DPID, DPID, OBJID objid );	// loadstar, loadlight
//	void	OnRevivalLodestar( CAr & ar, DPID, DPID, OBJID objid );
//	void	OnRevivalLodelight( CAr & ar, DPID, DPID, OBJID objid );
//	void	OnSetLodelight( CAr & ar, DPID, DPID, OBJID objid );

//	Broadcast

//  Party
	void	OnErrorParty( CAr & ar, DPID, DPID, OBJID );
	void	OnAddPartyMember( CAr & ar, DPID, DPID, OBJID );
	void	OnRemovePartyMember( CAr & ar, DPID, DPID, OBJID );
	void	OnAddPlayerParty( CAr & ar, DPID, DPID, OBJID );
	void	OnRemovePlayerParty( CAr & ar, DPID, DPID, OBJID );
	void	OnPartyMemberLevel( CAr & ar, DPID, DPID, OBJID );
	void	OnPartyMemberJob( CAr & ar, DPID, DPID, OBJID );
	void	OnSetPartyMode( CAr & ar, DPID, DPID, OBJID );
	void	OnPartyChangeItemMode( CAr & ar, DPID, DPID, OBJID );
	void	OnPartyChangeExpMode( CAr & ar, DPID, DPID, OBJID );
	void	OnEnvironmentSnow( CAr & ar, DPID, DPID, OBJID );
	void	OnEnvironmentRain( CAr & ar, DPID, DPID, OBJID );
	void	OnEnvironmentAll( CAr & ar, DPID, DPID, OBJID );
	void	OnPartyChat( CAr & ar , DPID, DPID, OBJID );
#ifdef __NEWGUILD
	void	OnCreateGuild( CAr & ar, DPID, DPID, OBJID );
	void	OnDestroyGuild( CAr & ar, DPID, DPID, OBJID );
	void	OnAddGuildMember( CAr & ar, DPID, DPID, OBJID );
	void	OnRemoveGuildMember( CAr & ar, DPID, DPID, OBJID );
	void	OnGuildMemberLv( CAr & ar, DPID, DPID, OBJID );
#ifdef __ADDNEWGUILD
	void	OnGuildClass( CAr & ar, DPID, DPID, OBJID );
	void	OnGuildNickName( CAr & ar, DPID, DPID, OBJID );
	void	OnGuildMemberLogOut( CAr & ar, DPID, DPID, OBJID );
#endif // __ADDNEWGUILD
	void	OnGuildLogoACK( CAr & ar, DPID, DPID, OBJID );
	void	OnGuildContributionACK( CAr & ar, DPID, DPID, OBJID );
	void	OnGuildNoticeACk( CAr & ar, DPID, DPID, OBJID );
	void	OnAddVoteResultACk( CAr & ar, DPID, DPID, OBJID );
	void	OnModifyVote( CAr & ar, DPID, DPID, OBJID );

	void	OnGuildAuthority( CAr & ar, DPID, DPID, OBJID );
	void	OnGuildPenya( CAr & ar, DPID, DPID, OBJID );
	void	OnGuildRealPenya( CAr & ar, DPID, DPID, OBJID );
	void	OnChangeGuildJobLevel( CAr & ar, DPID, DPID, OBJID );
	void	OnGuildSetName( CAr & ar, DPID, DPID, OBJID );
	void	OnGuildMsgControl( CAr & ar, DPID, DPID, OBJID );
	//	WAR
#ifdef __GUILDWAR
	void	OnAcptWar( CAr & ar, DPID, DPID, OBJID );
	void	OnSurrender( CAr & ar, DPID, DPID, OBJID );
#endif	// __GUILDWAR
	
#endif	// __NEWGUILD

	void	OnSetPointParam( CAr & ar, DPID, DPID, OBJID );
#ifdef __S1008_BUG_MESSENGER
	void	OnFriendInterceptState( CAr & ar, DPID, DPID, OBJID );
#endif // __S1008_BUG_MESSENGER
	void	OnSetFriendState( CAr & ar, DPID, DPID, OBJID );
	void	OnFriendChangeJob( CAr & ar, DPID, DPID, OBJID );
	void	OnPartyChangeLeader( CAr & ar, DPID, DPID, OBJID );

#ifdef __S0420
	void	OnReNewEvent( CAr & ar, DPID, DPID, OBJID );
#endif // __S0420

#ifdef __S1012_SHOPCOST
	void	OnGameRate( CAr & ar, DPID, DPID, OBJID );
	void	OnSetMonsterRespawn( CAr & ar, DPID, DPID, OBJID );
#endif // __S1012_SHOPCOST
	void	OnSetItemEvent( CAr & ar, DPID, DPID, OBJID );

#ifdef __J0519
	void	OnSetPlayerName( CAr & ar, DPID, DPID, OBJID );
#endif	// __J0519
};

#endif	// __DPCORECLIENT_H__
