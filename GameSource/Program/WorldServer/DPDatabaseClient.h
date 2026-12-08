#ifndef __DPDATABASECLIENT_H__
#define __DPDATABASECLIENT_H__

#include "DPMng.h"
#include "MsgHdr.h"
#include "ExpBoxProtocol125.h"
#include "GuildRenameTransactionV1.h"
#include "../_PendingPk/World/PkItemReservation161.h"
#include "../_PendingPk/World/PkGroundWire160.h"
#include "../_PendingPk/World/PkGroundRegistry178.h"
#ifdef __NEWGUILD
#include "guild.h"
#endif	// __NEWGUILD

#ifdef __SCHOOL0701
#include "eveschool.h"
#endif	// __SCHOOL0701

#undef	theClass
#define theClass	CDPDatabaseClient
#undef theParameters
#define theParameters CAr & ar, DPID, DPID

#ifdef __J0315
class CMapFrequency : public map<DWORD, long>
{
public:
	CMapFrequency()
#ifdef __INFOCRITSECT_DEBUG__
		: m_AccessLock( "CMapFrequency::m_AccessLock" )
#endif	// __INFOCRITSECT_DEBUG__
		{
		}
	~CMapFrequency()	{}
	CRIT_SEC	m_AccessLock;
};
#endif	// __J0315

class CUser;
class CDPDatabaseClient : public CDPMng
{
private:
    CMclCritSec m_pkReservationLock;
    PkItemReservation161::Book m_pkReservations;
    CMclCritSec m_pkGroundLock;
    PkGroundRegistry178::Book m_pkGround;

public:
//	Constructions
	CDPDatabaseClient();
	virtual	~CDPDatabaseClient();

//	Operations
	virtual	void	SysMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID idFrom );
	virtual	void	UserMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID idFrom );

#ifdef __DEADLOCK__
	static	DWORD	m_dwCurrHdr;
#endif	// __DEADLOCK__

	void	SavePlayer( CUser* pUser, DWORD dwWorldId, const D3DXVECTOR3 & vPos, BOOL bLogout = FALSE, const ExpBox125::Tag* pExpBoxTag = NULL, const ExpBox125::SaveEnvelope* pSaveEnvelope = NULL, DWORD guildRejoinSlot=NULL_ID, const GuildRenameTransactionV1::Intent* guildRename=NULL );
    void RetryPendingSave(CUser* pUser);
    BOOL SendSaveDeliveryRelease(DPID cache,DPID route,DWORD owner,ULONGLONG session,
        ULONGLONG revision,ULONGLONG after,const BYTE* saveId,BYTE action);
    void OnSaveReceiptV3(CAr& ar,DPID dpidCache,DPID dpidUser);
    void OnSaveCommitV3(CAr& ar,DPID dpidCache,DPID dpidUser);
    void OnSaveDeliveryReleaseV1(CAr& ar,DPID cache,DPID user);
    void OnExpBoxClaimResultV1(CAr& ar,DPID dpidCache,DPID dpidUser);
    BOOL StagePkDeathDrop179(CUser* owner,const CItemElem* item,DWORD killerId);
    BOOL DispatchPkDeathDrop179(CUser* owner);
    BOOL HasPkReservation179(DWORD owner);
    BOOL IsPkItemReserved179(DWORD owner,DWORD slot,DWORD serial);
    void DispatchRemainingPkDrops179(CUser* owner);
    void OnPkGroundDropResult179(CAr& ar,DPID dpidCache,DPID dpidUser);
    BOOL QueuePkGroundPickup181(CUser* owner,CItem* ground,CMover* pet=NULL);
    void TickPkGroundPickup181(CUser* owner,DWORD now);
    BOOL BeginPkGroundClaim180(CUser* owner,CItem* ground);
    BOOL HasPkClaim180(DWORD owner);
    void ForcePkRejoin180(CUser* owner);
    void FlushDeferredPkSave180(CUser* owner);
    void OnPkGroundClaimResult180(CAr& ar,DPID dpidCache,DPID dpidUser);
    void RequestPkGroundRecovery180(CUser* owner,const BYTE* cursor=NULL);
    void OnPkGroundRecoverResult180(CAr& ar,DPID dpidCache,DPID dpidUser);

	void	SaveConcurrentUserNumber( long nNum ); // 시각마다 총 접속 유저 수 저장
	void	SaveConcurrentFieldUserNumber( char *szFieldName, long nNum ); // 특정 시각마다 총 필드 유저 수 저장
	void	SendLogConnect( CUser* pUser );
	void	SendLogPlayDeath( CMover* pMover, CMover* pSender );
	void	SendLogLevelUp( CMover* pSender, int Action );
//	void	SendLogLevelUp( CUser* pUser, int Action );
	void	SendLogItem( CUser* pUser, CMover* pSender );
#ifdef __SM_CODE_0729
	void	SendLogSMItemUse( const char *Action, CUser* pUser, CItemElem* pItemElem, ItemProp* pItemProp );
#endif // __SM_CODE_0729
	void	SendLogGamemaChat( CUser* pUser, LPCTSTR lpszString );
	void	SendLogUniqueItem(CMover* pMover, CItem* pItem, int nOption );
#ifdef __NEWDROPITEM
	void	SendLogUniqueItem2( CMover* pMover, ItemProp* pItemProp, int nOption );
#endif	// __NEWDROPITEM
	void	SendLogQuest( CUser* pUser, int Action, int nQuest );
	BOOL	SendChangeBankPass( const char* szName, const char *szNewPass, u_long uidPlayer );
	void	SendLogPkPvp( CMover* pUser, CMover* pLose, int nPoint, char chState );
#ifdef __SCHOOL0701
	void	SendLogSchool( u_long idPlayer, LPCTSTR szName );
#endif // __SCHOOL0701
	
#ifdef __NEWGUILD

#ifdef __H0621_GUILDRANK__
	void	UpdateGuildRanking(); // TRANS서버에게 길드랭킹을 업데잇하라는 패킷을 보내는 함수
#ifdef __H0809_GUILDRANK__
	void	UpdateGuildRankingUpdate();
#endif//__H0809_GUILDRANK__
#endif//__H0621_GUILDRANK__

#ifdef __GUILDQUEST0826
	void	SendQueryGuildQuest( void );
	void	SendInsertGuildQuest( u_long idGuild, int nId );
	void	SendUpdateGuildQuest( u_long idGuild, int nId, int nState );
#ifdef __REMOVEGUILDQUEST0302
	void	SendDeleteGuildQuest( u_long idGuild, int nId );
#endif	// __REMOVEGUILDQUEST0302
#endif	// __GUILDQUEST0826

	void	SendQueryGuildBank(); // TRANS서버에게 길드창고를 쿼리하라는 패킷을 보내는 함수
	void	SendGuildContribution( CONTRIBUTION_CHANGED_INFO & info, BYTE nLevelUp, LONG nMemberLevel );
	void	SendGuildGetPay( u_long uGuildId, DWORD nGoldGuild, DWORD dwPay );
#endif	// __NEWGUILD

#ifdef __J0519
	void	SendQuerySetPlayerName( u_long idPlayer, const char* lpszPlayer, DWORD dwData );
#endif	// __J0519

public:
	USES_PFNENTRIES;

//	Handlers
	void	OnJoin( CAr & ar, DPID dpidCache, DPID dpidUser );
	void	OnAllPlayerID( CAr & ar, DPID, DPID );
	void	OnPlayerID( CAr & ar, DPID, DPID );
	void	OnRemovePlayerID( CAr & ar, DPID, DPID );
	
	void	OnBaseGameSetting( CAr & ar, DPID, DPID );
	void	OnMonsterRespawnSetting( CAr & ar, DPID, DPID );
	void	OnMonsterPropSetting( CAr & ar, DPID, DPID );
	void	OnGMChat( CAr & ar, DPID, DPID );
#ifdef __S0114_RELOADPRO
	void	OnReloadProject( CAr & ar, DPID dpidCache, DPID dpidUser );
#endif // __S0114_RELOADPRO

#ifdef __NEWGUILD // SAI79
	void	OnGuildBank( CAr & ar, DPID, DPID );
#endif// __NEWGUILD

#if defined(__NEWGUILD) && defined(__H0621_GUILDRANK__)
	void	OnUpdateGuildRankingFinish( CAr & ar, DPID, DPID );
#endif

#ifdef __CHARGEDITEM0728
public: 
	void	SendBuyingInfo( PBUYING_INFO2 pbi2, DWORD sn );
private:
#endif	// __CHARGEDITEM0728

#ifdef __SCHOOL0701
public:
	void	SendSchoolReport( PSCHOOL_ENTRY pSchool );
private:
#endif	// __SCHOOL0701

#ifdef __GUILDQUEST0826
	void	OnQueryGuildQuest( CAr & ar, DPID, DPID );
#endif	// __GUILDQUEST0826

#ifdef __J0315
private:
	CMapFrequency	m_mfRespawn;
	CMapFrequency	m_mfSkill;
public:
	void	AddRespawnFrequencyLog( DWORD dwId, long lFrequency );
	void	AddSkillFrequencyLog( DWORD dwSkill );
	void	SendRespawnFrequencyLog( void );
	void	SendSkillFrequencyLog( void );
#endif	// __J0315


};

#endif	// __DPDATABASECLIENT_H__