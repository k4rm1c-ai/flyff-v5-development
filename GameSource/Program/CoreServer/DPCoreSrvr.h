#ifndef __DPCORESRVR_H__
#define __DPCORESRVR_H__

#include "DPMng.h"
#include "msghdr.h"
#include "ServerDesc.h"
#include "ObjMap.h"
#ifdef __NEWGUILD
#include "guild.h"
#endif

#undef	theClass
#define theClass	CDPCoreSrvr
#undef	theParameters
#define theParameters	CAr & ar, DPID, DPID, DPID, u_long
	
class CPlayer;
class CDPCoreSrvr : public CDPMng
{
#ifdef __S0420
public:
	RENEWEVENTITEM m_aReNewEventItem[ MAX_EVENTREALITEM ];
	int			   m_nMaxReNewEventItem;
#endif // __S0420
	
public:
	CServerDescArray	m_apSleepServer;
	CServerDescArray	m_apServer;	// active
	CMyMap<DPID>	m_toHandle;	// key to dpid
#ifndef __INSTANCE_DUNGEON
	CMclCritSec		m_AccessLock;
#endif	// __INSTANCE_DUNGEON
	CObjMap		m_objmap;
public:
	// Constructions
	CDPCoreSrvr();
	virtual	~CDPCoreSrvr();
	
	// Operations
	virtual void	SysMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID idFrom );
	virtual void	UserMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID idFrom );

	void	SendRecharge( u_long uBlockSize, DPID dpid );
	void	SendDuplicate( u_long uWorldSrvr );
	void	SendUnify( u_long uWorldSrvr );
#ifdef __J1121
	void	SendQueryTickCount( DWORD dwTime, DPID dpid, double dCurrentTime );
#endif	// __J1121
//	Operator commands
	void	SendShout( u_long idPlayer, DWORD dwWorldID, const D3DXVECTOR3 & vPos, const CHAR* lpString, DPID dpid );
	void	SendPlayMusic( u_long idmusic, DWORD dwWorldID, DPID dpid );
	void	SendPlaySound( u_long idsound, DWORD dwWorldID, DPID dpid );
	
	void	SendSetPartyMode( u_long idParty, int nMode, BOOL bOnOff, LONG nPoint = 0,DWORD duration=0 );
	void	SendRemoveParty( u_long idParty, u_long idLeader, u_long idMember );
	void	SendPartyChangeTroup( u_long idParty, const char * szPartyName );
	void	SendPartyChangeName( u_long idParty, const char * szPartyName );
	void	SendPartyChangeItemMode( u_long idParty, int nItemMode );
	void	SendPartyChangeExpMode( u_long idParty, int nExpMode );

	void	SendAddPartyMember( u_long uPartyId, u_long idLeader, long nLeaderLevel, long nLeaderJob, BYTE nLeaderSex, u_long idMember, long nMemberLevel, long nMemberJob, BYTE nMemberSex );
	void	SendAddFriend( u_long uidSender, u_long uidFriend, BYTE nSenderSex, BYTE nFriendSex, LONG nSendJob, LONG nFriendJob );
	void	SendRemoveFriend( u_long uidSender, u_long uidFriend );
	void	SendEnvironmentSnow( BOOL bSnow );
	void	SendEnvironmentRain( BOOL bRain );
	void	SendEnvironment( BOOL bRain, BOOL bSnow );
#ifdef __YDIALOGBOX_COLOR0309
	void	SendPartyChat( u_long idParty, const CHAR* lpName, const CHAR* lpString, OBJID objid );
#else // __YDIALOGBOX_COLOR0309
	void	SendPartyChat( u_long idParty, const CHAR* lpName, const CHAR* lpString );
#endif // __YDIALOGBOX_COLOR0309

#ifdef __J0519
	void	SendSetPlayerName( u_long idPlayer, const char* lpszPlayer, DWORD dwData, BOOL f );
#endif	// __J0519

#ifdef __J0601
	void	SendSetSnoop( u_long idPlayer, u_long idSnoop, BOOL bRelease );
#endif	// __J0601
	// Cross-component lifecycle/result callbacks must stay above the private handler map.
    void HandleGMCommandResult(CAr& ar, DPID source, BOOL fromCache);
    void RetryGMCommandResults();
    void StartNextBatchSummon(CPlayer* actor);
    void OnBatchSummon(CAr& ar, DPID, DPID, DPID, u_long);
    void OnGMRemoveBuff(CAr& ar, DPID, DPID, DPID, u_long);
    void OnGMPlayerLeaving(u_long id);
	// Handlers
	USES_PFNENTRIES;

	void	OnAddConnection( CAr & ar, DPID dpid, DPID, DPID, u_long );
	void	OnRemoveConnection( DPID dpid );
	void	OnRecharge( CAr & ar, DPID dpid, DPID, DPID, u_long );
	void	OnAddOperatorID( CAr & ar, DPID dpid, DPID, DPID, u_long );		// uPlayerId

//	Operator commands
	void	OnWhisper( CAr & ar, DPID dpidFrom, DPID dpidCache, DPID dpidUser, u_long );
	void	OnMessengerTyping( CAr & ar, DPID dpidFrom, DPID dpidCache, DPID dpidUser, u_long );
	void	OnSay( CAr & ar, DPID dpidFrom, DPID dpidCache, DPID dpidUser, u_long );
	void	OnModifyMode( CAr & ar, DPID dpidFrom, DPID dpidCache, DPID dpidUser, u_long );
	void	OnShout( CAr & ar, DPID, DPID, DPID, u_long );
	void	OnGMSay( CAr & ar, DPID, DPID, DPID, u_long );
	void	OnPlayMusic( CAr & ar, DPID, DPID, DPID, u_long );
	void	OnPlaySound( CAr & ar, DPID, DPID, DPID, u_long );
	void	OnSummonPlayer( CAr & ar, DPID, DPID, DPID, u_long );
	void	OnTeleportPlayer( CAr & ar, DPID, DPID, DPID, u_long );
    void OnTeleportResponse(CAr& ar, DPID, DPID, DPID, u_long);
    void OnGMCommandResult(CAr& ar, DPID, DPID, DPID, u_long);
    void OnGMWorldUnavailable(DPID world);
    BOOL CompleteGMCommandResult(u_long actorId, BYTE status, DWORD handoff,
                                 u_long worldKey, DPID source, BOOL fromCache);
	void	OnKillPlayer( CAr & ar, DPID, DPID, DPID, u_long );
	void	OnGetPlayerAddr( CAr & ar, DPID, DPID, DPID, u_long );
	void	OnGetPlayerCount( CAr & ar, DPID, DPID, DPID, u_long );
	void	OnGetCorePlayer( CAr & ar, DPID, DPID, DPID, u_long );
	void	OnSystem( CAr & ar, DPID, DPID, DPID, u_long );
	void	OnAddPartyExp( CAr & ar, DPID, DPID, DPID, u_long );
	void	OnRemovePartyPoint( CAr & ar, DPID, DPID, DPID, u_long );
	void	OnAddPartyMemberSkill( CAr & ar, DPID, DPID, DPID, u_long );
	void	OnMemberLevel( CAr & ar, DPID, DPID, DPID, u_long );
	void	OnMemberJob( CAr & ar, DPID, DPID, DPID, u_long );
	void	OnFriendChangeJob( CAr & ar, DPID, DPID, DPID, u_long );
	void	OnFallSnow( CAr & ar, DPID, DPID, DPID, u_long );
	void	OnFallRain( CAr & ar, DPID, DPID, DPID, u_long );
    void OnWeatherOverrideV1(CAr&,DPID,DPID,DPID,u_long);
	void	OnStopSnow( CAr & ar, DPID, DPID, DPID, u_long );
	void	OnStopRain( CAr & ar, DPID, DPID, DPID, u_long );
	void	OnPartySkillUse( CAr & ar, DPID, DPID, DPID, u_long uBufSize );
	void	OnPartyChat( CAr & ar, DPID, DPID, DPID, u_long );
	void	OnPartyLevel( CAr & ar, DPID, DPID, DPID, u_long );
#ifdef __S1012_SHOPCOST
	void	OnGameRate( CAr & ar, DPID, DPID, DPID, u_long );
	void	OnSetMonsterRespawn( CAr & ar, DPID, DPID, DPID, u_long );
#endif // __S1012_SHOPCOST
	void	OnSetItemEvent( CAr & ar, DPID, DPID, DPID, u_long );

	void    OnGuildLogo( CAr & ar, DPID, DPID, DPID, u_long );
	void    OnGuildContribution( CAr & ar, DPID, DPID, DPID, u_long );
	void    OnGuildNotice( CAr & ar, DPID, DPID, DPID, u_long );
	void	OnGuildRealPenya( CAr & ar, DPID, DPID, DPID, u_long );
	void	OnChangeGuildJobLevel( CAr & ar, DPID, DPID, DPID, u_long );

#ifdef __J0601
	void	OnSetSnoop( CAr & ar, DPID, DPID, DPID, u_long );
	void	OnSetSnoopGuild( CAr & ar, DPID, DPID, DPID, u_long );
	void	OnChat( CAr & ar, DPID, DPID, DPID, u_long );
#endif	// __J0601
	
#ifdef __INSTANCE_DUNGEON
public:
#else	// __INSTANCE_DUNGEON
private:
#endif	// __EQEUST1117
	DPID	GetWorldSrvrDPID( u_long uWorldSrvr );
private:
#ifdef __MSVR
	DPID	GetWorldSrvrDPID( u_long uIdofMulti, DWORD dwWorldID, const D3DXVECTOR3 & vPos );
#else	// __MSVR
	DPID	GetWorldSrvrDPID( DWORD dwWorldID, const D3DXVECTOR3 & vPos );
#endif	// __MSVR
	u_long	GetIdofMulti( DPID dpid );
#ifdef __NEWGUILD
public:
	void	OnGuildMsgControl( CAr & ar, DPID, DPID, DPID, u_long );
	void	OnCreateGuild( CAr & ar, DPID, DPID, DPID, u_long );
	void	OnGuildChat( CAr & ar, DPID, DPID, DPID, u_long );
//	void	SendCreateGuild( u_long idPlayer, u_long idGuild, const char* szGuild );
	void	SendCreateGuild( GUILD_MEMBER_INFO* pInfo, int nSize, u_long idGuild, const char* szGuild );
	void	SendDestroyGuild( u_long idGuild );
//	void	SendAddGuildMember( u_long idPlayer, u_long idGuild );
	void	SendAddGuildMember( const GUILD_MEMBER_INFO & info, u_long idGuild );
	void	SendRemoveGuildMember( u_long idMember, u_long idGuild );
	void	SendGuildMemberLv( u_long idPlayer, int nMemberLv, u_long idGuild );
	
#ifdef __ADDNEWGUILD
	void	SendGuildClass( u_long idPlayer, int nClass, u_long idGuild );
	void	SendGuildNickName( u_long idPlayer, LPCTSTR strNickName, u_long idGuild );
	void	SendGuildMemberLogOut( u_long idGuild, u_long idPlayer );
#endif // __ADDNEWGUILD
	void	SendGuildAuthority( u_long uGuildId, DWORD dwAuthority[] );
	void	SendGuildPenya( u_long uGuildId, DWORD dwType, DWORD dwPenya );
#ifdef __J0524
	void	SendGuildSetName( u_long idGuild, const char * lpszGuild , u_long idPlayer = 0, BYTE nId = 0xff, BYTE nError = 0 );
#else	// __J0524
	void	SendGuildSetName( u_long idGuild, const char * lpszGuild );
#endif	// __J0524

	void	SendAddVoteResult( VOTE_INSERTED_INFO& info );
	void	SendAddRemoveVote( u_long idGuild, u_long idVote );		
	void	SendAddCloseVote( u_long idGuild, u_long idVote );
	void	SendAddCastVote( u_long idGuild, u_long idVote, BYTE cbSelection );

	// WAR
#ifdef __GUILDWAR
	void	SendAcptWar( u_long idWar, u_long idDecl, u_long idAcpt );
	void	SendWarDead( u_long idWar, BOOL bDecl );
	void	SendWarEnd( u_long idWar, int nWptDecl, int nWptAcpt, int nType );
	void	SendSurrender( u_long idWar, u_long idPlayer, BOOL bDecl );
	void	SendWarMasterAbsent( u_long idWar, BOOL bDecl );
	void	OnWarDead( CAr & ar, DPID, DPID, DPID, u_long );
	void	OnWarMasterAbsent( CAr & ar, DPID, DPID, DPID, u_long );
	void	OnWarTimeout( CAr & ar, DPID, DPID, DPID, u_long );
#endif	// __GUILDWAR
#endif	// __NEWGUILD

public:
	void	SendSetFriendState( u_long uidPlayer, DWORD dwState );
	void	SendChangeLeader( u_long uPartyId, u_long uidChangeLeader );
#ifdef __S1008_BUG_MESSENGER
	void	SendFriendInterceptState( u_long uIdPlayer, u_long uIdFriend );
#endif // __S1008_BUG_MESSENGER
		
#ifdef __J0103
	void	OnScriptTransPxp( CAr & ar, DPID, DPID, DPID, u_long );
	void	OnScriptTransPenya( CAr & ar, DPID, DPID, DPID, u_long );
#endif	// __J0103
	void	OnAddFriendNameReqest( CAr & ar, DPID, DPID, DPID, u_long );
	void	OnMessengerPresence( CAr & ar, DPID, DPID, DPID, u_long );
	void	OnBlock( CAr & ar, DPID, DPID, DPID, u_long );
#ifdef __S0420
	void	OnReNewEvent( CAr & ar, DPID, DPID, DPID, u_long );
#endif // __S0420

#ifdef __INSTANCE_DUNGEON
	u_long		m_ideq;
	void	SendRuneq( DWORD dwWorldId, DWORD dwAddId, DPID dpid );
	void	OnRuneq( CAr & ar, DPID, DPID, DPID, u_long );
#endif	// __INSTANCE_DUNGEON

	void	UpdateWantedList();
	void	SendCWWantedList( DPID dpid = DPID_ALLPLAYERS );
	void	OnWCWantedGold( CAr & ar, DPID, DPID, DPID, u_long );
	void	OnWCWantedReward( CAr & ar, DPID, DPID, DPID, u_long );

#ifdef __NPP_050308
	void	OnSetPartyDuel( CAr & ar, DPID, DPID, DPID, u_long );
#endif	// __NPP_050308

#ifdef __J0524
	void	OnQuerySetGuildName( CAr & ar, DPID, DPID, DPID, u_long );
#endif	// __J0524
};

inline DPID CDPCoreSrvr::GetWorldSrvrDPID( u_long uWorldSrvr )
{
	DPID dpid;
	if( m_toHandle.Lookup( uWorldSrvr, dpid ) )
		return dpid;
	return DPID_UNKNOWN;
}
#ifdef __MSVR
inline DPID CDPCoreSrvr::GetWorldSrvrDPID( u_long uIdofMulti, DWORD dwWorldID, const D3DXVECTOR3 & vPos )
{
	if( uIdofMulti == NULL_ID )
		return DPID_UNKNOWN;
	CMyBucket<CServerDesc*> *pBucket	= m_apServer.GetFirstActive();
	while( pBucket )
	{
		CServerDesc* pServer	= pBucket->m_value;
		if( pServer->GetIdofMulti() == uIdofMulti && pServer->IsUnderJurisdiction( dwWorldID, vPos ) )
			return (DPID)pBucket->m_dwKey;
		pBucket		= pBucket->pNext;
	}
	return DPID_UNKNOWN;
}
#else	// __MSVR
inline DPID CDPCoreSrvr::GetWorldSrvrDPID( DWORD dwWorldID, const D3DXVECTOR3 & vPos )
{
	CMyBucket<CServerDesc*> *pBucket	= m_apServer.GetFirstActive();
	while( pBucket )
	{
		CServerDesc* pServer	= pBucket->m_value;
		if( pServer->IsUnderJurisdiction( dwWorldID, vPos ) )
			return (DPID)pBucket->m_dwKey;
		pBucket		= pBucket->pNext;
	}
	return DPID_UNKNOWN;
}
#endif	// __MSVR

inline u_long CDPCoreSrvr::GetIdofMulti( DPID dpid )
{
	CServerDesc* pServerDesc;
	if( m_apServer.Lookup( dpid, pServerDesc ) )
		return pServerDesc->GetIdofMulti();
	return NULL_ID;
}
#endif	// __DPCORESRVR_H__