#ifndef __USER_H__
#define __USER_H__

#pragma once

#include <DPlay.h>
#include <vector>
#include <map>
struct SaveCommitId179 { BYTE bytes[16]; };
#include "MsgHdr.h"
#include "Snapshot.h"
#include "UserTaskBar.h"
#include "Party.h"
#include "messenger.h"
#include "misc.h"
#include "GMCommand.h"
#include "ExpBoxJoin173.h"
#include "ExpBoxClaim174.h"
#include "ExpBoxDeath170.h"
#include "PkDeathDispatchV1.h"
#include "PkPickupIntentV1.h"
#include "ExpBoxCollectionV1.h"
#include "MonsterCollectionSummonV1.h"
#include "LooterPetSettingsV1.h"
#include "GuildRejoinTransactionV1.h"
#include "GuildRenameTransactionV1.h"
class CCommonCtrl;
#ifdef __NEWGUILD
#include "guild.h"
#endif
#ifdef __SCHOOL0701
#include "eveschool.h"
#endif	// __SCHOOL0701

#ifdef __S0920_CHATTING
#include "Chatting.h"
#endif // __S0920_CHATTING

#include "CooltimeMgr.h"

#define GETID( pCtrl )		( (pCtrl) ? (pCtrl)->GetId() : NULL_ID )
typedef	MemPooler<CUser>	CUserPool;

class	CShip;
 
class CUser : public CMover
{
public:
	CUser();
	CUser( DPID dpidCache, DPID dpidUser );
	virtual	~CUser();

public:
	DPID			m_dpidCache;
	DPID			m_dpidUser;
	CSnapshot		m_Snapshot;
	C2Ctrl			m_2npc;
	OBJID m_upgradeNpcId;
	BYTE m_upgradeNpcMode;
	DWORD m_upgradeNpcOpenedAt;
    DWORD m_lastNpcUpgradeRequest;
	DWORD			m_dwAuthKey;
    __int64 m_commandSession;
    DWORD m_commandRevision;
#ifdef __VOICE_CONTROL_V1
    bool m_voiceOptIn;
    ULONGLONG m_voiceLastPublishedTick;
    DWORD m_voiceLastPublishedParty;
#endif
    void SendCommandWorldReady();
    BOOL m_hasPendingGMCommand;
    GMCommand::Context m_pendingGMCommand;
    __int64 m_lastGMFeedbackRequest;
    BOOL m_hasLastGMCommand;
    GMCommand::Context m_lastGMCommand;
    void AddQueryEquip(CUser* target);
    BOOL QueueGMCommandMove(const GMCommand::Context& context);
    void CompleteGMCommandMove(BOOL applied);
    void NotifyGMCommandResult(BYTE kind,BYTE status,u_long subjectId);
    // Server-owned, short-lived authorizations; never serialized from the client.
    OBJID m_idLooterPet;
    LooterPetSettingsV1::Settings m_looterSettings;
    LooterPetSettingsV1::Resume m_looterResume;
    LooterPetSettingsV1::Stats m_looterStats;
    DWORD m_looterResumeTick,m_looterControlTick;
    LooterPetSettingsV1::Status m_looterPublished;
    void PublishLooterPetStatus();
    MonsterCollectionV1::State m_collectionProgress,m_collectionCommitted;
    std::map<ULONGLONG,MonsterCollectionV1::State> m_collectionCommitStates;
    void RecordCollectionKill(CMover* victim);
    MonsterCollectionV1::PetStatusV1 m_collectionPublished;
    DWORD m_collectionSummonTick;
    void PublishCollectionStatus(BOOL force=FALSE);
    void ShowCollectionStatus();
    // Transient invitation, bound to the current leader and this login.
    ULONGLONG m_partySummonToken, m_partySummonLeaderNonce, m_partySummonActiveToken;
    DWORD m_partySummonTick, m_partySummonActiveTick, m_partySummonLeader;
    DWORD m_partySummonParty, m_partySummonWorld;
    DWORD m_partyRangeReportTick,m_partyRangeReportedParty;
    void TickPartyRangeScroll(DWORD now);
    OBJID m_idPendingTradeFrom;
    DWORD m_dwPendingTradeTick;
    DWORD m_dwLastMessengerSearchTick;
    DWORD m_dwMessengerActivityTick;
    DWORD m_dwMessengerPositionTick;
    DWORD m_dwMessengerMovingTick;
    DWORD m_dwMessengerPublishedState;
    DWORD m_dwMessengerPresenceSentTick;
    int m_nMessengerPublishedLevel;
    int m_nMessengerPublishedJob;
    DWORD m_dwMessengerUpgradeTick;
    DWORD m_dwMessengerLevelingTick;
    EXPINTEGER m_nMessengerLastExp;
    int m_nMessengerLastLevel;
    D3DXVECTOR3 m_vMessengerPosition;
    BOOL m_bBlinkPermit;
    BOOL m_bPendingBlink;
    DWORD m_dwPendingBlinkTick;
    D3DXVECTOR3 m_vPendingBlink;

    DWORD m_dwBlinkPermitTick;
    DWORD m_dwBlinkPermitWorld;
    D3DXVECTOR3 m_vBlinkPermitOrigin;
    float m_fBlinkPermitRange;
    void AuthorizeBlink(float range);
    BOOL ConsumeBlinkPermit(const D3DXVECTOR3& destination);
    BOOL TryAuthorizedBlink(const D3DXVECTOR3& destination);
    void QueueBlinkIfCasting(const D3DXVECTOR3& destination);

	PLAY_ACCOUNT	m_playAccount;
	CUserTaskBar	m_playTaskBar;
	OBJID			m_idSetTarget;		// 이 유저가 잡고있는 타겟.
	CMessenger		m_Messenger;
	char			m_szPartyName[32];
	char			m_szBankPass[5];
    ULONGLONG m_expRevision;
    ULONGLONG m_expBaseline;
    ULONGLONG m_expCommittedRevision;
    BOOL m_expStateReady;
    BOOL m_expStaleDiscard; // B172: discard old World state without a save
    ULONGLONG m_expSaveNonce; // per-CUser CSPRNG nonce, echoed by DB
    DPID m_expRetiredCache,m_expRetiredUser; // DB results only, never gameplay routing
    DWORD m_expJoinOwner; // expected owner of authenticated DB join
    BOOL m_expAwaitingCommit,m_expPendingIsLogout,m_expFinalAckPending;
    BYTE m_expSaveId[16]; // one random ID per immutable ordinary-save revision
    std::map<ULONGLONG,SaveCommitId179> m_expCommitIds; // multiple durable saves may await SQL commit
    ExpBoxJoin173::Row m_expActiveBox; // SQL-authoritative row; no spawned object yet
    ULONGLONG m_expBoxDeadlineMs; // absolute SQL death-save UTC deadline
    DWORD m_expBoxChannelKey; // durable native origin channel
    BOOL ExpireExpBoxIfDue();
    ExpBoxClaim174::Pending m_expPendingClaim; // dormant until claim producer is paired
    PkPickupIntentV1::Intent m_pkPickupIntent; // soft manual pickup, never a logout fence
    PkDeathDispatchV1::Baseline m_pkDeathBaseline; // exact death-time inventory save
    ExpBoxDeath170::Pending m_expDeath; // death site and actual revival loss; no published box yet
    ULONGLONG m_expDeathTaggedGeneration, m_expDeathTaggedRevision; // exact in-flight death event
    CCommonCtrl* m_expBoxObject; // world object visible only to this owner
    DWORD m_expBoxSyncTick;
    BOOL m_expBoxSyncPending;
    void TickExpBoxSync(DWORD now);
    void SyncExpBoxObject();
    void SendExpBoxMarker();
    ExpBoxCollectionV1::State m_expCollection;
    BOOL CanCollectExpBox(CCommonCtrl* box);
    BOOL BeginExpBoxCollection(CCommonCtrl* box);
    BOOL IsExpBoxCollecting(OBJID id);
    void TickExpBoxCollection(DWORD now);
    void SendExpBoxCollection(DWORD remaining);
    void ClearExpBoxCollection(); // caller holds user lock
    void CancelExpBoxCollection(OBJID id=0,ULONGLONG event=0);
    BOOL TryClaimExpBox(CCommonCtrl* box);
    ULONGLONG m_expClaimBefore, m_expClaimAfter;
    BOOL m_expAwaitingReceipt, m_expDirty, m_expLogoutPending;
    ULONGLONG m_expPendingRevision, m_expPendingAfter;
    DWORD m_expRetryTick, m_expDirtyWorld;
    D3DXVECTOR3 m_expDirtyPos;
    BOOL m_expDirtyLogout;
    std::vector<BYTE> m_expPendingPacket;
    GuildRejoinTransactionV1::Request m_guildRejoinRequest{};
    GuildRejoinTransactionV1::Reservation m_guildRejoinReservation;
    GuildRenameTransactionV1::Request m_guildRenameRequest{};
    GuildRenameTransactionV1::Reservation m_guildRenameReservation;
    bool m_playerRenamePending=false;
    DWORD m_playerRenameData=0,m_playerRenameSerial=0;
    std::string m_playerRenameDesired;
    bool GuildRejoinPending() const{return m_guildRejoinReservation.BlocksOwnerSave();}
    bool GuildRenamePending() const{return m_guildRenameReservation.BlocksOwnerSave();}
    bool GuildScrollPending() const{return GuildRejoinPending()||GuildRenamePending();}
    bool GuildRejoinReservedItem(DWORD slot,DWORD serial) const{
        return (m_playerRenamePending&&LOWORD(m_playerRenameData)==slot&&m_playerRenameSerial==serial)||
               (GuildRejoinPending()&&m_guildRejoinRequest.slot==slot&&m_guildRejoinRequest.serial==serial)||
               (GuildRenamePending()&&m_guildRenameRequest.slot==slot&&m_guildRenameRequest.serial==serial);
    }
	DWORD			m_dwTimeout4Save;
	DWORD			m_dwPlayerTime;
	DWORD			m_dwSavePlayerTime;
	DWORD			m_dwSaveFlyTime;
	DWORD			m_dwFlyTime;
	DWORD			m_dwSendFlyTime;
	int				m_nMaximumLevel;
	int				m_nOverHeal;						// 오버힐 한 어시에게는 이 카운트가 붙는다.	
#ifdef __XSKILL1216
	CObj			*m_pWall[2];						// 사이킥 월을 생성하면 여기에 저장.
#endif

#ifdef __SCHOOL0701
	BOOL			m_bSchool;
#endif	// __SCHOOL0701

	// Collecter 측
	OBJID			m_idTargetCollect;					// 채집대상. - 채집중에 타겟을 바꿀 수도 있기때문.
	int				m_nCollect;							// 현재 채집량.
	DWORD			m_tmCollect;						// 채집 타이머 - 1초에 한번씩
	
#ifdef __S0920_CHATTING
	u_long			m_idChatting;
#endif // __S0920_CHATTING

#ifdef __J0601
	u_long		m_idSnoop;
#endif	// __J0601

	DWORD			m_dwLeavePenatyTime;				// 종료요청 시각 	
	DWORD			m_dwDestroyTime;					// Destory예약 시각 

	CCooltimeMgr	m_cooltimeMgr;
	DWORD			m_tmEscape;							// 탈출 인터페이스 시작시간 스탬프

public:
	void			SetPlayerTime( DWORD dwSaveTime ) { m_dwPlayerTime = timeGetTime(); m_dwSavePlayerTime = dwSaveTime; };
	DWORD			GetPlayerTime() { return (((timeGetTime() - m_dwPlayerTime) / 1000) + m_dwSavePlayerTime ); };
	void			SetSaveFlyTime( DWORD dwFlyTime ) { m_dwFlyTime = m_dwSendFlyTime = 0; m_dwSaveFlyTime = dwFlyTime; };
	void			SetFlyTimeOn() { m_dwFlyTime = timeGetTime(); };
	void			SetFlyTimeOff() { m_dwSendFlyTime += (timeGetTime() - m_dwFlyTime ) / 1000; m_dwFlyTime = 0; };
	DWORD			GetFlyTime() { return m_dwSendFlyTime; };
	DWORD			GetTotalFlyTime() { return m_dwSendFlyTime + m_dwSaveFlyTime; };

	void			NPCSetAt( OBJID objid, CCtrl* pCtrl )	{	m_2npc.Lock();	m_2npc.SetAt( objid, pCtrl );	m_2npc.Unlock();	}
	BOOL			NPCRemoveKey( OBJID objid )		{	CMclAutoLock Lock( m_2npc.m_AddRemoveLock );	return m_2npc.RemoveKey( objid );	}
	void			RemoveItFromView2( BOOL bRemoveall = FALSE );
	void			Open();
	void			Notify();
	void			Flush()	{	Notify();	m_Snapshot.Flush();		}

	void			ADDGameJoin();
	void			AddHdr( OBJID objid, BYTE nHdr );
	void			AddBlock( LPBYTE lpBlock, u_long uBlockSize );
	void			AddAddObj( CCtrl* pCtrl );
	void			AddRemoveObj( OBJID objid )		{ AddHdr( objid, SNAPSHOTTYPE_DEL_OBJ );	}
	void			AddText( LPCSTR lpszText );
	void			AddReplace( DWORD dwWorldID, D3DXVECTOR3 & vPos );
#ifdef __ITEMNUM1025
	void			AddCreateItem( CItemBase* pItemBase, BYTE* pnId, short* pnNum, BYTE nCount );
#else	// __ITEMNUM1025
	void			AddCreateItem( CItemBase* pItemBase, BYTE* pnId, BYTE* pnNum, BYTE nCount );
#endif	// __ITEMNUM1025
	void			AddMoveItem( BYTE nItemType, BYTE nSrcIndex, BYTE nDestIndex );
	void			AddSyncItem( CMover* pMover );
	void			AddTrade( CUser* pTrader, u_long uidPlayer );
	void			AddComfirmTrade( OBJID objid );
	void			AddComfirmTradeCancel( OBJID objid );
#ifdef __ITEMNUM1025
	void			AddTradePut( OBJID objid, BYTE i, BYTE nItemType, BYTE nId, short nItemNum = 1 );
#else	// __ITEMNUM1025
	void			AddTradePut( OBJID objid, BYTE i, BYTE nItemType, BYTE nId, BYTE nItemNum = 1 );
#endif	// __ITEMNUM1025
	void			AddTradePutError();
	void			AddTradePull( OBJID objid, BYTE i );
	void			AddTradePutGold( OBJID objid, DWORD dwGold );
	void			AddTradeClearGold( OBJID objid );
	void			AddTradeCancel( OBJID objid, u_long uidPlayer, int nMode = 0 );
	void			AddTradeOk( OBJID objid )	{	AddHdr( objid, SNAPSHOTTYPE_TRADEOK );	}
	void			AddTradeConsent()		{	AddHdr( NULL_ID, SNAPSHOTTYPE_TRADECONSENT );	}
	void			AddTradelastConfirm()	{	AddHdr( NULL_ID, SNAPSHOTTYPE_TRADELASTCONFIRM );	}
	void			AddTradelastConfirmOk( OBJID objid )	{	AddHdr( objid, SNAPSHOTTYPE_TRADELASTCONFIRMOK );	}
	void			AddOpenShopWnd( CMover* pVendor );
	void			AddUpdateItem( CHAR cType, BYTE nId, CHAR cParam, DWORD dwValue );
	void			AddSetExperience( EXPINTEGER nExp1, EXPINTEGER nExp2, WORD wLevel, EXPINTEGER nDeathExp = (EXPINTEGER)-1, WORD wDeathLevel = 0xffff );
	void			AddSetSkillExp(	int nType, int nId, EXPINTEGER nExp2, DWORD dwExp );
	void			AddSetFxp( int nFxp, int nFlightLv );
	void			AddSetGrowthLearningPoint( long nRemainGP, long nRemainLP );
	void			AddSetStatLevel( CHAR chID, long nValue, long nRemainGP );
	void			AddSetJobLevel( CHAR chID, long nValue, long nRemainLP );
	void			AddDefinedText( int dwText, LPCSTR lpszFormat, ... );
	void			AddDefinedText( int dwText );
	void			AddGoldText( int nPlus );

#ifdef __V050322_CACHEQUEST
	void			AddSetQuest( LPQUEST lpQuest );
#else //  __V050322_CACHEQUEST
//{{AFX
	void			AddSetQuest( int nQuestIdx, int nQuest );
//}}AFX
#endif //  __V050322_CACHEQUEST
#ifdef __GUILDQUEST0826
	void			AddSetGuildQuest( int nQuestId, int nState );
	void			AddRemoveGuildQuest( int nQuestId );
#endif	// __GUILDQUEST0826
	void			AddSetChangeJob( int nJob );
	void			AddReturnSay( int ReturnFlag, const CHAR* lpszPlayer );
	void			AddGameTimer( double dCurrentTime );
	void			AddDoEquip( BYTE nId, DWORD dwItemId, BYTE fEquip );
	void			AddPartyChangeLeader( u_long uidChangeLeader );
	
	void			AddRemoveQuest( DWORD dwQuestCancelID );
#ifdef __V050322_CACHEQUEST
	void			AddRemoveAllQuest();
	void			AddRemoveCompleteQuest();
#else
//{{AFX
	void			AddScriptRemoveQuest( int nQuestId );
//}}AFX
#endif
	void			AddGetItemBank( CItemElem* pItemElem );	
	void			AddMoveBankItem( BYTE nSrcIndex, BYTE nDestIndex );
	void			AddBankIsFull();
	void			AddChangeBankPass( int nMode );
	void			AddBankWindow( int nMode );

	void			AddconfirmBankPass( int nMode );
	void			AddTaskBar();
	void			AddSendErrorParty( DWORD dw, DWORD dwSkill = 0 );
	void			AddPartyMember( CParty *pParty, u_long uPlayerId = 0 );
	void			AddPartyRequest( CUser * pLeader, CUser * pMember, BOOL bTroup );
	void			AddPartyRequestCancel( u_long uLeaderid, u_long uMemberid, int nMode = 0 );
	void			AddPartyExpLevel( int Exp, int Level, int nPoint );
	void			AddPartyMemberJob( int nMemberIndex, int nJob);
	void			AddPartyMemberLevel( int nMemberIndex, int nLevel);
	void			AddPartyMemberFlightLevel( int nMemberIndex, int nLevel);
	void			AddPartyChangeTroup( const char * szPartyName );
	void			AddPartyChangeName( const char * szPartyName );
	void			AddSetPartyMode( int nMode, BOOL bOnOff, LONG nPoint,DWORD duration );
	void			AddPartyChangeItemMode( int nItemMode );
	void			AddPartyChangeExpMode( int nExpMode );
	void			AddSetPartyMemberParam( u_long idPlayer, BYTE nParam, int nVal );
	void			AddPartyName();
	void			AddPartySkillCall( const D3DXVECTOR3 &vLeader );
    void AddPartySummonInvite(DWORD leader,DWORD party,ULONGLONG token);
	void			AddPartySkillBlitz( OBJID idTarget );
	void			AddFriendChangeJob( u_long uidPlayer, int nJob );
	void			AddFriendGameJoin();
	void			AddFriendReqest( u_long uLeader, LONG nJob, BYTE nSex, const char * szName );
	void			AddFriendCancel();
	void			AddFriendError( BYTE nError, const char * szName );
	void			AddGetFriendName( int nCount, FRIEND* aFriend );
	void			AddEnvironment();
	void			AddSkillFlag( int nSkill, BOOL bFlag );
#ifdef __YDIALOGBOX_COLOR0309
	void			AddPartyChat( const CHAR* lpName, const CHAR* lpString, OBJID objid );
#else // __YDIALOGBOX_COLOR0309
	void			AddPartyChat( const CHAR* lpName, const CHAR* lpString );
#endif // __YDIALOGBOX_COLOR0309
	void			AddAddFriend( u_long idPlayer, LONG nJob, DWORD dwSex, const char* lpszPlayer );
	void			AddRemoveFriend( u_long uidSender );
#ifdef __NPP_050308
	void			AddDuelCount( int nCount );
#endif	// __NPP_050308
	void			AddDuelRequest( u_long uidSrc, u_long uidDst );
	void			AddDuelStart( u_long uidTarget, int bStart = 0 );
	void			AddDuelNo( OBJID idTarget );
	void			AddDuelCancel( OBJID idTarget );	// 듀얼중 취소시킴
	void			AddDuelPartyRequest( u_long uidSrc, u_long uidDst );
	void			AddDuelPartyStart( LPCTSTR szPartyName, int nMax, OBJID *pMembers, u_long idParty, int bFlag = 0 );
	void			AddDuelPartyNo( OBJID idTarget );
#ifdef __NPP_050308
	void			AddDuelPartyCancel( CParty *pDuelOther );	// 듀얼중 취소시킴
#else // __NPP_050308
	void			AddDuelPartyCancel( u_long idDstParty );	// 듀얼중 취소시킴
#endif // __NPP_050308
	void			AddDuelPartyResult( CParty *pDuelOther, BOOL bWin );		// 듀얼결과 통보.
	void			AddQueryPlayerString( u_long idPlayer, LPCSTR lpszPlayer, BYTE nQuery );
	void			AddSetState( LONG nStr, LONG nSta, LONG nDex, LONG nInt, LONG nLP, LONG nGP );	
	void			AddSetSkill( DWORD dwSkill, DWORD dwSkillLevel );
	void			AddQueryGetPos( OBJID objid );
	void			AddGetPos( OBJID objid, const D3DXVECTOR3 & vPos, float fAngle );
	void			AddResurrectionMessage();
	void			AddCorrReq( CMover *pMover );
	void			AddSetFuel( int nFuel, DWORD tmAccFuel );
	void			AddTag( short nTagCount, const TAG_ENTRY* tags );
	void			AddSetSkillState( CMover *pMover, DWORD dwSkill, DWORD dwLevel, DWORD dwTime );
	void			AddPlaySound( u_long idSound );
	void			AddMoverFocus( CMover *pMover );
	
#ifdef __S1005_PARTY_MAP
	void			AddPartyMapInfo( int nIndex, D3DXVECTOR3 vPos );
#endif // __S1005_PARTY_MAP
#ifdef __SCRIPTFUNC0917
	void			AddPlayMusic( u_long idMusic );
#endif	// __SCRIPTFUNC0917
	void			AddRegisterPVendorItem( BYTE iIndex, BYTE nType, BYTE nId, short nNum, int nCost );
	void			AddUnregisterPVendorItem( BYTE iIndex );
#ifdef __S0113_CLOSECHATTINGROOM
	void			AddPVendorItem( CUser* pUser, BOOL bState );	// locked
#else // __S0113_CLOSECHATTINGROOM
	void			AddPVendorItem( CUser* pUser );	// locked
#endif // __S0113_CLOSECHATTINGROOM
	void			AddPVendorClose( OBJID objidVendor );
	void			AddMotionError();

#ifdef __SSVRBANK
	void			AddPutItemBank( BYTE nSlot, CItemElem* pItemElem );
	void			AddPutGoldBank( BYTE nSlot, DWORD dwGold, DWORD dwGoldBank );
	void			AddUpdateBankItem( BYTE nSlot, BYTE nId, CHAR cParam, DWORD dwValue );
#else // __SSVRBANK
	void			AddPutItemBank( CItemElem* pItemElem );
	void			AddPutGoldBank( DWORD dwGold, DWORD dwGoldBank );
	void			AddUpdateBankItem( BYTE nId, CHAR cParam, DWORD dwValue );
#endif // __SSVRBANK

#ifdef __NEWGUILD
	void			AddGuildBankWindow(int nMode);
	void			AddPutItemGuildBank(CItemElem* pItemElem);
	void			AddGetItemGuildBank( CItemElem* pItemElem );
	void			AddGetGoldGuildBank( DWORD p_Gold, BYTE p_Mode, u_long playerID, BYTE cbCloak );
	void			AddContribution( CONTRIBUTION_CHANGED_INFO& info );
	void			AddSetNotice( u_long idGuild, const char* szNotice );
	void			AddInsertedVote( VOTE_INSERTED_INFO& info );
	void			AddModifyVote( u_long idVote, BYTE cbOperation, BYTE cbExtra );
	void			AddSetGuildAuthority( DWORD dwAuthority[] );
	void			AddSetGuildPenya( DWORD dwType, DWORD dwPenya );
	void			AddGuildRealPenya( int nGoldGuild, int nType );
	void			AddChangeGuildJobLevel( u_long uidPlayer, LONG nJob, LONG nLevel );
	void			AddAllGuilds();
	void			AddMyGuild();

  #ifdef __GUILD0712
	void			AddGuildInvite( u_long idGuild, u_long idMaster );
  #else	// __GUILD0712
	void			AddGuildInvite( u_long idGuild );
  #endif	// __GUILD0712

  #ifdef __GUILDWAR
	void			AddMyGuildWar();
  #endif

  #ifdef __H0621_GUILDRANK__
	void			SendGuildRank();
  #endif
#endif	// __NEWGUILD


#ifdef __SM_CODE_0729
	void			AddSMMode( int nType, DWORD dwTime );
	void			AddSMModeAll();
#ifdef __S1201_NEW_SM_CODE
	void			AddResistSMMode( BYTE nAttackResistLeft, BYTE nAttackResistRight, BYTE nDefenceResist );
	void			AddCommercialElem( DWORD dwItemId, int nResistSMItemId );
#endif // __S1201_NEW_SM_CODE
#endif // __SM_CODE_0729
	
#ifdef __J0204
	void			AddFlyffEvent();
#endif	// __J0204

#ifdef __J0309
	void			AddQueryGetDestObj( OBJID objid );
	void			AddGetDestObj( OBJID objid, OBJID objidDest, FLOAT fRange );
#endif	// __J0309

#ifdef __XCOLLECT0705
	BOOL			DoCollect( CMover *pTarget );		// 채집시작.
	int				OnActCollecting();					// 채집중 계속 호출.
#endif // __XCOLLECT0705
	
#ifdef __DUNGEON_1118
	void			AddCommonSkill( DWORD dwSkill, DWORD dwLevel );
#endif //__DUNGEON_1118
	

	void			AddPlaySound2( const char* szSound );
	void			AddRunScriptFunc( const RunScriptFunc & runScriptFunc );
#ifdef __XITEMBUFF
	void			AddRemoveSkillInfluence( WORD wType, WORD wID );
#else
	void			AddRemoveSkillInfluence( DWORD dwSkillInflunce );
#endif

#ifdef __S0920_CHATTING
	void			AddEnterChatting( CUser* pUser );
	void			AddNewChatting( CChatting* pChatting );
	void			AddRemoveChatting( u_long uidPlayer );
	void			AddDeleteChatting( void );
	void			AddChatting( u_long uidPlayer, char* pszChat );
#ifdef __S0113_CLOSECHATTINGROOM
	void			AddChttingRoomState( BOOL bState );
#endif // __S0113_CLOSECHATTINGROOM
#endif // __S0920_CHATTING

#ifdef __S1012_SHOPCOST
	void			AddGameRate( FLOAT fRate, BYTE nFlag );
#endif // __S1012_SHOPCOST
	void			AddGameSetting();
	void AddBlueMoonState( BOOL active, DWORD remainingSeconds );
#ifdef __S1108_BACK_END_SYSTEM
	void			AddMonsterProp();
#endif // __S1108_BACK_END_SYSTEM
	void			AddInitSkillExp();	
	void			AddDoUseSkillPoint( SKILL aJobSkill[], LPSKILL pSkillBonus, int nActiveCount );
//	void			AddCommonPlace( BYTE nType, OBJID Objid );
#ifdef __N_NAVIMARKING_050105
	void			AddSetNaviPoint( const NaviPoint & nv, OBJID objid, const char* Name );
#endif	// __N_NAVIMARKING_050105
	void		AddEscape( DWORD tmMaxEscape );
		

	void			AddSetDuel( CMover* pMover );
	void			UpdatePlayerEnemy( BYTE byType, OBJID objid );
	void			ScheduleDestory( DWORD dwDestoryTime  );
	void			AddWantedInfo( const D3DXVECTOR3& vPos, BYTE byOnline, DWORD dwWorldID, LPCTSTR lpszWorld );

#ifdef __J0601
	void	AddSnoop( const char* lpString );
#endif	// __J0601

public:
	static CUserPool*	m_pPool;
	void*	operator new( size_t nSize )	{	return CUser::m_pPool->Alloc();	}
	void*	operator new( size_t nSize, LPCSTR lpszFileName, int nLine )	{	return CUser::m_pPool->Alloc();	}
	void	operator delete( void* lpMem )	{	CUser::m_pPool->Free( (CUser*)lpMem );	}
	void	operator delete( void* lpMem, LPCSTR lpszFileName, int nLine )	{	CUser::m_pPool->Free( (CUser*)lpMem );	}

private:
	void			Init( DPID dpidCache = DPID_UNKNOWN, DPID dpidUser = DPID_UNKNOWN );
};


#define	SEC_SAVEPLAYER	180

class CDPSrvr;
	
class CUserMng
{
public:
	CUserMng();
	virtual	~CUserMng();

private:
	LONG			m_lCount;
	CMyMap<UINT>	m_mapCache;
	CMyMap<CUser*>	m_mapUser[MAX_CACHE_SERVER];

public:
	CRIT_SEC		m_AddRemoveLock;

private:
	UINT			GetCache( DPID dpidCache );

#ifdef __INFOCRITSECT_DEBUG__
	void			Lock( unsigned int uiLine/*=0*/, const char* rostrFileName/*=""*/ )	{	m_AddRemoveLock.Enter( uiLine, rostrFileName );	}
	void			Unlock( unsigned int uiLine/*=0*/, const char* rostrFileName/*=""*/ )	{	m_AddRemoveLock.Leave( uiLine, rostrFileName );	}
#else	// __INFOCRITSECT_DEBUG__
	void			Lock()		{ m_AddRemoveLock.Enter(); }
	void			Unlock()	{ m_AddRemoveLock.Leave(); }
#endif	// __INFOCRITSECT_DEBUG__

public:
    std::map<DWORD,CUser*> m_expPendingDeletes;
    // Database results only; caller holds m_AddRemoveLock.
    CUser* FindSaveResultUser(DPID cache,DPID route,DWORD owner,ULONGLONG session);
    BOOL HandleExpSaveReceipt(DPID dpidCache,DPID dpidUser,DWORD owner,ULONGLONG revision,ULONGLONG expAfter,ULONGLONG sessionId,BOOL accepted,const BYTE saveId[16]);
    void WaitForExpSaveAcceptance();
    void TryRetireCommittedLogout(CUser* user,DPID cache,DPID route);
    void ConfirmCommittedLogout(DPID cache,DPID route,DWORD owner,ULONGLONG session,
        ULONGLONG revision,ULONGLONG after,const BYTE* saveId);
	void			DestroyPlayer( CUser* pUser );
	LONG			GetCount()	{	return m_lCount;	}
	BOOL			AddCache( DPID dpidCache );
	BOOL			RemoveCache( DPID dpidCache );
	CUser*			AddUser( DPID dpidCache, DPID dpidUser );
	BOOL			RemoveUser( DPID dpidCache, DPID dpidUser, BOOL bFromCache = FALSE );
//	BOOL			AddUser2( CUser* pUser );	// preserve
//	BOOL			RemoveUser2( CUser* pUser );	// preserve
	CUser*			GetUser( OBJID objid );
	CUser*			GetUser( DPID dpidCache, DPID dpidUser );
	CUser*			GetUserByPlayerID( u_long idPlayer );
	CUser*			GetUserByPlayerName( const TCHAR* lpszPlayer );
	void			Notify();
	BOOL			AddPlayer( CUser* pUser, DWORD dwWorldID );
	void			AddDisguise( CMover* pMover, DWORD dwMoverIdx );
	void			AddNoDisguise( CMover* pMover );
	void			SaveAllPlayers();
	void			SavePlayerSeparately();
	void			AddHdr( CCtrl* pCtrl, BYTE nHdr );
	void			AddChat( CCtrl* pCtrl, const TCHAR* szChat );
	void			AddDlgEmoticon( CCtrl* pCtrl, int nIdx );
	void			AddDamage( CMover* pMover, OBJID objidAttacker, DWORD dwHit, DWORD dwAtkFlags );
	void			AddDoEquip( CMover* pMover, int nPart, BYTE nId, DWORD dwItemId, int nOption, BYTE fEquip );
    void AddElementChangedV1(CMover* pMover,int part,DWORD item,int option);
	void			AddDoEquip( CMover* pMover, int nPart, CItemElem *pItemElem, BYTE fEquip );	// 간단 파라메터 버전.
	void			AddVendor( CMover* pVendor );
#ifdef __ITEMNUM1025
	void			AddUpdateVendor( CMover* pVendor, CHAR cTab, BYTE nId, short nNum );
#else	// __ITEMNUM1025
	void			AddUpdateVendor( CMover* pVendor, CHAR cTab, BYTE nId, BYTE nNum );
#endif	// __ITEMNUM1025
	void			AddSetDestParam( CMover* pMover, int nDstParameter, int nAdjParameterValue, int nChgParameterValue );
	void			AddResetDestParam( CMover* pMover, int nDstParamter, int nAdjParameterValue );
	void			AddSetPointParam( CMover* pMover, int nDstParameter, int nValue );
	void			AddSetPos( CCtrl* pCtrl, D3DXVECTOR3 & vPos );
	void			AddSetPosAngle( CCtrl* pCtrl, const D3DXVECTOR3 &vPos, FLOAT fAngle );
	void			AddSetLevel( CMover* pMover, WORD wLevel );
	void			AddSetFlightLevel( CMover* pMover, int nFlightLv );
	void			AddSetSkillLevel( CMover* pMover, DWORD dwSkill, DWORD dwLevel );
	void			AddSetScale( CMover* pMover, float fScalePercent );
#ifdef __XITEMBUFF
	void			AddSetSkillState( CMover* pCenter, CMover *pTarget, WORD wType, WORD wID, DWORD dwLevel, DWORD dwTime  );
#else
	void			AddSetSkillState( CMover* pCenter, CMover *pTarget, DWORD dwSkill, DWORD dwLevel, DWORD dwTime  );
#endif
	void			AddShipActMsg( CMover* pMover, CShip *pShip, DWORD dwMsg, int nParam1, int nParam2 );		
	void			AddMeleeAttack( CMover* pMover, DWORD dwAtkMsg, OBJID objid, int nParam2, int nParam3 );
	void			AddMeleeAttack2( CMover* pMover, DWORD dwAtkMsg, OBJID objid, int nParam2, int nParam3 );
	void			AddMagicAttack( CMover* pMover, DWORD dwAtkMsg, OBJID objid, int nParam2, int nParam3, int nMagicPower, int idSfxHit );
	void			AddRangeAttack( CMover* pMover, DWORD dwAtkMsg, OBJID objid, int nParam2, int nParam3, int idSfxHit );
	void			AddAttackSP( CMover* pMover, DWORD dwAtkMsg, OBJID objid, int nParam2, int nParam3 );		
	void			AddSetDestAngle( CMover* pMover, float fAngle, BYTE fLeft );
	void			AddMoverSetDestObj( CMover* pMover, OBJID objid, float fRange = 0.0f );
	void			AddMoverDeath( CMover* pMover, CMover* pAttacker, DWORD dwMsg );
	void			AddSetDestPos( CMover* pMover, CONST D3DXVECTOR3 & vPos, BYTE fForward );
	void			AddSetMovePattern( CMover* pMover, int nPattern, const D3DXVECTOR3 &vPos, FLOAT fAngle, FLOAT fAngleX );
		
	void			AddMoverBehavior2( CMover* pMover, D3DXVECTOR3 & v, D3DXVECTOR3 &vd, float f,
										float fAngleX, float fAccPower, float fTurnAngle,
										DWORD dwState, DWORD dwStateFlag, DWORD dwMotion, int nMotionEx,
										int nLoop, DWORD dwMotionOption, __int64 nTickCount, BOOL fTransferToMe = FALSE );

	void			AddCreateSfxAllow( CMover *pMover, DWORD dwSfxObjArrow, DWORD dwSfxObjHit, D3DXVECTOR3 vPosDest, int idTarget );
	void			AddCreateSfxObj( CCtrl* pCtrl, DWORD dwSfxObj, float x = 0, float y = 0, float z = 0 );
	void			AddNearSetChangeJob( CMover* pMover, int nJob, LPSKILL lpSkill );
	void			AddModifyMode( CUser* pUser );
#ifdef __S0504_FLY
	void			AddStateMode( CUser* pUser, BYTE nFlag );
#endif // __S0504_FLY
	void			AddSetSlaughterPoint( CMover* pMover, int nVal, int nNumKill );
	void			AddSetFame( CMover* pMover, int nFame );

	void			AddBlock( LPBYTE lpBlock, u_long uBlockSize );
	void			AddBlock( LPBYTE lpBlock, u_long uBlockSize, CWorld* pWorld );
	void			AddBlock( CWorld* pWorkd, const D3DXVECTOR3 & vPos, int nRange, LPBYTE lpBlock, u_long uBlockSize );

	void			AddPVendorOpen( CUser* pUser );
	void			AddPVendorClose( CUser* pUser );
	void			AddPVendorItemNum( CUser* pUser, BYTE nItem, short nVend );
	void			AddSetHair( CUser* pUser, BYTE nHair, BYTE r, BYTE g, BYTE b );
	void			AddDoCollect( CUser* pUser, OBJID idTarget );
	void			AddCreateSkillEffect( CMover *pAttacker, OBJID idTarget, DWORD dwSkill, DWORD dwLevel );
	void			AddSetStun( CMover *pMover, int nMaxTime );
	void			AddSendActMsg( CMover *pMover, OBJMSG dwMsg, int nParam1 = 0, int nParam2 = 0, int nParam3 = 0 );
	void			AddPushPower( CMover *pMover, D3DXVECTOR3 vPos, FLOAT fAngle, FLOAT fPushAngle, FLOAT fPower );
	void			AddRemoveSkillInfluence( CMover *pMover, WORD wType, WORD wID );
		
#ifdef __DUNGEON_1118
	void			AddDoApplySkill( CCtrl *pCtrl, OBJID idTarget, DWORD dwSkill, DWORD dwLevel );
#endif //__DUNGEON_1118
	
		
#ifdef __J0520
	void			AddMoverMoved( CMover* pMover, VECTOR & v1, VECTOR & v2, float f,
								DWORD dwState, DWORD dwStateFlag, DWORD dwMotion, int nMotionEx,
								int nLoop, DWORD dwMotionOption, __int64 nTickCount );
	void			AddMoverBehavior( CMover* pMover, VECTOR & v1, VECTOR &v2, float f,
									DWORD dwState, DWORD dwStateFlag, DWORD dwMotion, int nMotionEx,
									int nLoop, DWORD dwMotionOption, __int64 nTickCount );
	void			AddMoverMoved2( CMover* pMover, VECTOR & v1, VECTOR &v2, FVPACK & fvp,
									DWORD dwState, DWORD dwStateFlag, DWORD dwMotion, int nMotionEx,
									int nLoop, DWORD dwMotionOption, __int64 nTickCount, BYTE nFrame = MAX_CORR_SIZE_150 );
	void			AddSetDestPos( CMover* pMover, const VECTOR & v1 );
#else	// __J0520
	void			AddMoverMoved( CMover* pMover, D3DXVECTOR3 & v, D3DXVECTOR3 &vd, float f,
									DWORD dwState, DWORD dwStateFlag, DWORD dwMotion, int nMotionEx,
									int nLoop, DWORD dwMotionOption, __int64 nTickCount );
	void			AddMoverBehavior( CMover* pMover, D3DXVECTOR3 & v, D3DXVECTOR3 &vd, float f,
									DWORD dwState, DWORD dwStateFlag, DWORD dwMotion, int nMotionEx,
									int nLoop, DWORD dwMotionOption, __int64 nTickCount );
	void			AddMoverMoved2( CMover* pMover, D3DXVECTOR3 & v, D3DXVECTOR3 &vd, float f,
									float fAngleX, float fAccPower, float fTurnAngle,
									DWORD dwState, DWORD dwStateFlag, DWORD dwMotion, int nMotionEx,
									int nLoop, DWORD dwMotionOption, __int64 nTickCount, BYTE nFrame = MAX_CORR_SIZE_150 );
#endif	// __J0520

#ifdef __OPTIMIZETHAI0805
	void			AddUseSkill( CMover* pMover, DWORD dwSkill, DWORD dwLevel, OBJID objid, int nUseType, int nCastingTime );
#else	// __OPTIMIZETHAI0805
	void			AddUseSkill( CMover* pMover, WORD wType, WORD wIdx, OBJID objid, int nUseType, int nCastingTime );
#endif	// __OPTIMIZETHAI0805


#ifdef __S0420
	void			AddEventMessage( CCtrl* pCtrl, const TCHAR* szChat, int nFlag, DWORD dwItemId = 0);
#endif // __S0420
	

#ifdef __J0324
	void			AddMotion( CMover* pMover, DWORD dwMsg );
#endif	// __J0324

	void			AddRemoveAllSkillInfluence( CMover* pMover );

#ifndef __JREM
	void			AddActMsg( CMover* pMover, DWORD dwMsg, int nParam1, int nParam2, BOOL f );
	void			AddMovingActMsg( CMover* pMover, CONST D3DXVECTOR3 & vPos, float fAngle, BYTE fMoving, BYTE fForward,
									 DWORD dwMsg, int nParam1, int nParam2 );
#endif	// __JREM

#ifdef __J0518
#	ifdef __J0520
	void			AddMoverAngle( CMover* pMover, VECTOR & v1, VECTOR & v2, FVPACK & fvp, __int64 nTickCount );
#	else	// __J0520
	void			AddMoverAngle( CMover* pMover, D3DXVECTOR3 & v, D3DXVECTOR3 & vd,
									float f, float fAngleX, float fAccPower, float fTurnAngle, __int64 nTickCount );
#	endif	// __J0520
#else	// __J0518
	void			AddMoverAngle( CMover* pMover, float f, float fAngleX );
#endif	// __J0518
		
#ifdef __J0703
#ifdef __J0520
	void			AddMoverCorr( CMover* pMover, VECTOR & v1, VECTOR & v2, float f,
									DWORD dwState, DWORD dwStateFlag, DWORD dwMotion, int nMotionEx,
									int nLoop, DWORD dwMotionOption, __int64 nTickCount );
	void			AddMoverCorr2( CMover* pMover, VECTOR & v1, VECTOR & v2, FVPACK & fvp,
									DWORD dwState, DWORD dwStateFlag, DWORD dwMotion, int nMotionEx,
									int nLoop, DWORD dwMotionOption, __int64 nTickCount );
#endif	// __J0520
	void			AddMoverCorr( CMover* pMover, D3DXVECTOR3 & v, D3DXVECTOR3 &vd, float f,
									DWORD dwState, DWORD dwStateFlag, DWORD dwMotion, int nMotionEx,
									int nLoop, DWORD dwMotionOption, __int64 nTickCount );
	void			AddMoverCorr2( CMover* pMover, D3DXVECTOR3 & v, D3DXVECTOR3 &vd, float f,
									float fAngleX, float fAccPower, float fTurnAngle,
									DWORD dwState, DWORD dwStateFlag, DWORD dwMotion, int nMotionEx,
									int nLoop, DWORD dwMotionOption, __int64 nTickCount );
#endif	// __J0703

#ifdef __NEWGUILD
	void			AddCreateGuild( u_long idPlayer, const char* lpszPlayer, u_long idGuild, const char* szGuild );
	void			AddDestroyGuild( const char* lpszPlayer, u_long idGuild );
	void			AddSetGuild( CUser* pUser, u_long idGuild );
	void			AddSetLogo( u_long idGuild, DWORD dwLogo );
	void			AddGetItemElem( CUser* pUser, CItemElem* pItemElem );
	void			AddPutItemElem( CUser* pUser, CItemElem* pItemElem );
  #ifdef __GUILDWAR
	void			AddSetWar( CUser* pUser, u_long idWar );
  #endif	// __GUILDWAR
#endif	// __NEWGUILD

#ifdef __SCHOOL0701
	void			ModifyMode( DWORD dwMode );
  #ifdef __SCHOOL0719
	void			AddSchoolReport( PSCHOOL_ENTRY pSchool, short nElapse = 0 );
  #else	 
	void			AddSchoolReport( PSCHOOL_ENTRY pSchool );
  #endif	// __SCHOOL0719
#endif	// __SCHOOL0701

#ifdef __CHARGEDITEM0728
	void			AddSexChange( CMover* pMover );
#endif	// __CHARGEDITEM0728

#ifdef __J0204
	void			AddSetLocalEvent( short id, BYTE nState );
#endif	// __J0204

#ifdef __S1012_SHOPCOST
	void			AddGameRate( FLOAT fRate, BYTE nFlag );
#endif // __S1012_SHOPCOST
	
#ifdef __S1020_CHANGEFACE
	void			AddChangeFace( u_long uidPlayer, DWORD dwFace );
#endif // __S1020_CHANGEFACE

#ifdef __SM_SHOUT_0728
	void			AddShout( const D3DXVECTOR3 & vPos, int nRange, LPBYTE lpBlock, u_long uBlockSize );
#endif // __SM_SHOUT_0728

#ifdef	__V050322_CACHEQUEST
	void AddBlueMoonState( BOOL active, DWORD remainingSeconds );
	void	AddWorldMsg( const CRect* pRect, LPCTSTR lpszString );
#endif

#ifdef __S1108_BACK_END_SYSTEM
	void			AddMonsterProp( );
	void			AddGMChat( int nSize );
#endif // __S1108_BACK_END_SYSTEM
	void	AddCommonPlace( CCtrl* pCtrl, BYTE nType );
};


#endif	// __USER_H__