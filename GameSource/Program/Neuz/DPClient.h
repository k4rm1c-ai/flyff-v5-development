#ifndef __DPCLIENT_H__
#define __DPCLIENT_H__

#include "DPMng.h"
#include "Ar.h"
//#include "MsgHdr.h"		// 이거 include 시키지 말것. 빌드 느려짐.
#include "Obj.h"
#include "ExpBoxCollectionV1.h"
#include "MonsterCollectionSummonV1.h"
#include "LooterPetSettingsV1.h"
#ifdef __VOICE_CONTROL_V1
#include "..\VoiceRelay\VoiceNeuzRelayWorker.h"
#endif

#undef	theClass
#define	theClass	CDPClient
#undef theParameters
#define theParameters	CAr & ar
   
typedef	struct	tagPLAYERPOS
{
	D3DXVECTOR3 vPos;
	D3DXVECTOR3	vDelta;
	BOOL fValid;
}
PLAYERPOS, *LPPLAYERPOS;

typedef	struct	tagPLAYERDESTPOS
{
	D3DXVECTOR3 vPos;
	BYTE	fForward;
	BOOL	fValid;
#ifdef __BUGFIX_BOT0415
	FLOAT	d;
#endif	// __BUGFIX_BOT0415
}
PLAYERDESTPOS, *LPPLAYERDESTPOS;

typedef	struct	tagPLAYERDESTANGLE
{
	float	fAngle;
	BOOL	fValid;
	BYTE	fLeft;
}
PLAYERDESTANGLE, *LPPLAYERDESTANGLE;

typedef	struct	tagPLAYERMOVINGACTMSG
{
	D3DXVECTOR3 vPos;
	BYTE	fMoving;
	BYTE	fForward;
	DWORD	dwMsg;
	int		nParam1;
	int		nParam2;
	float	fAngle;
	BOOL	fValid;
}
PLAYERMOVINGACTMSG, *LPPLAYERMOVINGACTMSG;

#ifdef __J0518
typedef	struct	tagPLAYERANGLE
{
	BOOL	fValid;
	int		nCounter;
}
PLAYERANGLE, *PPLAYERANGLE;
#endif	// __J0518

typedef struct tagSNAPSHOT
{
	PLAYERPOS	playerpos;
	PLAYERDESTPOS	playerdestpos;
	PLAYERDESTANGLE		playerdestangle;
	PLAYERMOVINGACTMSG	playermovingactmsg;
	u_long	uFrameMove;
}
SNAPSHOT, *LPSNAPSHOT;

class CWndGuildVote;
class CDPClient : public CDPMng
{
private:
	SNAPSHOT	m_ss;
#ifdef __J0518
	PLAYERANGLE		m_pa;
#endif	// __J0518

//#ifdef __V050322_CACHEQUEST
//	void UpdateQuestItemText( CMover* pMover, int nItemIdx, BOOL bRemove );
//#endif

public:
	BOOL	m_fConn;
	BOOL m_expBoxMarkerActive;
	DWORD m_expBoxMarkerWorld;
	DWORD m_expBoxMarkerOwner;
	D3DXVECTOR3 m_expBoxMarkerPos;
    ExpBoxCollectionV1::State m_expBoxCollection;
    MonsterCollectionV1::PetStatusV1 m_collectionStatus;
    LooterPetSettingsV1::Status m_looterStatus;
    bool m_looterHidden=false;
    bool IsOwnLooterPet(CMover* pet) const;
    bool IsHiddenLooterPet(CMover* pet) const;
    void SetLooterPetHidden(bool hidden);
    void SendExpBoxCollectionCancel();
#ifdef __VOICE_CONTROL_V1
    BYTE m_voiceBindToken[16];
    DWORD m_voiceBindLifetimeMs;
    BOOL m_voiceBindAvailable;
    VoiceNeuzRelayWorker m_voiceRelay;
#endif

#ifdef __NEWGUILD
	int		m_nMaxLoginGuild;
	u_long  m_uLoginPlayerIdGuild[ 200 ];
	u_long  m_uLoginGuildMulti[ 200 ];
#endif // __NEWGUILD
public:
//	Constructions
	CDPClient();
	virtual	~CDPClient();
//	Override
	virtual	void SysMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID idFrom );
	virtual void UserMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID idFrom );
//	Operations
	BOOL	Connect( LPSTR lpszAddr, USHORT uPort );
//	Writes
	void	SendHdr( DWORD dwHdr );

#ifdef __DUMP0920
	BYTE	*m_pDump;
	int		m_nDumpSize;
#endif	// __DUMP0920

#ifdef __EVE_NEWYEAR
	int		m_nCountdown;
#endif	// __EVE_NEWYEAR

#ifdef __MSVR
	void	SendJoin( BYTE nSlot, DWORD dwWorldID, CMover* pMover, CMessenger* pMessenger, u_long uIdofMulti );
#else	// __MSVR
	void	SendJoin( BYTE nSlot, DWORD dwWorldID, const D3DXVECTOR3 & vPos, u_long uKey, LPCTSTR lpszPlayer, u_long idParty );
#endif	// __MSVR

#ifdef __J0518
	void	PostPlayerAngle( BOOL f );
	void	FlushPlayerAngle( void );
#endif	// __J0518
	
	void	SendBlock( BYTE Gu, const char *szName, const char *szFrom );
	void	SendSkillFlag( int nSkill );
	void	SendChat( LPCSTR lpszChat );
	void	SendMessengerTyping( LPCSTR target, BOOL active );
#ifdef __VOICE_CONTROL_V1
    void SendVoiceOptIn(BOOL enabled);
    void SetVoicePartyMode(BOOL party);
    void SetVoicePushToTalk(BOOL held);
    void SetVoiceMuted(DWORD character,BOOL mute);
    VoiceNeuzRelayWorker::State GetVoiceState() const;
    BOOL IsVoicePartyMode() const;
#endif
	void	SendActMsg( CMover* pMover, DWORD dwMsg, int nParam1 = 0, int nParam2 = 0 );
	void	SendDoEquip( CItemElem* pItemElem, int nPart = -1, BOOL bResult = TRUE );
	void	SendError( int nCode, int nData );
	void	SendShipActMsg( CShip *pShip, DWORD dwMsg, int nParam1, int nParam2 );
		
	void	SendMoveItem( BYTE nItemType, BYTE nSrcIndex, BYTE nDestIndex );
#ifdef __ITEMNUM1025
	void	SendDropItem( DWORD dwItemType, DWORD dwItemId, short nITemNum, const D3DXVECTOR3 & vPos );
#else	// __ITEMNUM1025
	void	SendDropItem( DWORD dwItemType, DWORD dwItemId, BYTE nITemNum, const D3DXVECTOR3 & vPos );
#endif	// __ITEMNUM1025
	void SendDeleteUndroppableItem( DWORD dwObjId, DWORD dwItemId, DWORD dwCount );
	void	SendDropGold( DWORD dwGold, const D3DXVECTOR3 & vPlayerPos, const D3DXVECTOR3 & vPos );
//	void	SendGetItem( CItem* pItem );
#ifdef __NPP_050308
	void	SendConfirmPKPVP( u_long uidPlayer );
	void	OnSetDuel( OBJID objid, CAr & ar );
	void	OnUpdatePlayerEnemy( OBJID objid, CAr & ar );
#endif // __NPP_050308
	
	void	SendConfirmTrade( CMover* pTrader );
	void	SendConfirmTradeCancel( OBJID objid );
	void	SendTrade( CMover* pTrader );
#ifdef __ITEMNUM1025
	void	SendTradePut( BYTE i, BYTE ItemType, BYTE nId, short ItemNum = 1 );
#else	// __ITEMNUM1025
	void	SendTradePut( BYTE i, BYTE ItemType, BYTE nId, BYTE ItemNum = 1 );
#endif	// __ITEMNUM1025
	void	SendTradePull( int i );
	void	SendTradeOk( void );//	{	SendHdr( PACKETTYPE_TRADEOK );	}
	void	SendTradeCancel( int nMode = 0 );
	void	SendTradeConfirm( void );
	void	SendMessageNote( u_long uidTo, LPSTR strMessage );
	void	SendTradePutGold( DWORD dwGold );
	void	SendTradeClearGold( void );//	{	SendHdr( PACKETTYPE_TRADECLEARGOLD );	}

	void	SendPVendorOpen( const char* szVendor );
	void	SendPVendorClose( OBJID objidVendor );
	void	SendRegisterPVendorItem( BYTE iIndex, BYTE nType, BYTE nId, short nNum, int nCost );
	void	SendUnregisterPVendorItem( BYTE iIndex );
	void	SendQueryPVendorItem( OBJID objidVendor );
	void	SendBuyPVendorItem( OBJID objidVendor, BYTE nItem, DWORD dwItemId, short nNum );
#ifdef __J0323
	void	SendRepairItem( DWORD* pdwIdRepair );
#endif	// __J0323
#ifdef __J0324
	void	SendMotion( DWORD dwMsg );
	void	OnMotion( OBJID objid, CAr & ar );
#endif	// __J0324
	void	SendSetHair( BYTE nHair, float r, float g, float b );	//, int nCost );
	void	SendPartySkillUse( int nSkill );
	void	SendPartyMemberCancle( u_long uLeader, u_long uMember, int nMode = 0 );
	void	SendPartyMemberRequest( CMover* pLeader, u_long uMemberId, BOOL bTroup );
	void	SendAddPartyMemberSkill( u_long uLeader, LONG nLLevel, LONG nLJob, DWORD dwLSex, u_long uMember, LONG nMLevel, LONG nMJob, DWORD dwMSex );
	void	SendAddPartyMember( u_long uLeader, LONG nLLevel, LONG nLJob, DWORD dwLSex, u_long uMember, LONG nMLevel, LONG nMJob, DWORD dwMSex );
	void	SendRemovePartyMember( u_long LeaderId, u_long MemberId );
	void	SendChangeShareItem( int nItemMode );
	void	SendChangeShareExp( int nExpMode );
	void	SendChangeTroup( BOOL bSendName, const char * szPartyName = "" );
	void	SendChangePartyName( const char * szPartyName );
	void	SendDuelRequest( CMover* pSrc, CMover* pDst );
	void	SendDuelYes( CMover* pSrc, CMover* pDst );
	void	SendDuelNo( CMover* pSrc );
	void	SendDuelPartyRequest( CMover* pSrc, CMover* pDst );
	void	SendDuelPartyYes( CMover* pSrc, CMover* pDst );
	void	SendDuelPartyNo( CMover* pSrc );
	void	SendPartyChangeLeader( u_long uLeaderId, u_long uChangerLeaderid );
	void	SendMoverFocus( u_long uidPlayer );
		
	void	SendScriptDialogReq( OBJID objid, LPCTSTR lpKey, int nGlobal1, int nGlobal2, int nGlobal3, int nGlobal4 );
	void	SendOpenShopWnd( OBJID objid );
	void	SendCloseShopWnd( void );
#ifdef __ITEMNUM1025
	void	SendBuyItem( CHAR cTab, BYTE nId, short nNum, DWORD dwItemId );
	void	SendSellItem( BYTE nId, short nNum );
#else	// __ITEMNUM1025
	void	SendBuyItem( CHAR cTab, BYTE nId, BYTE nNum, DWORD dwItemId );
	void	SendSellItem( BYTE nId, BYTE nNum );
#endif	// __ITEMNUM1025
	void	SendMeleeAttack( OBJMSG dwAtkMsg, OBJID objid, int nParam2, int nParam3 );
	void	SendMeleeAttack2( OBJMSG dwAtkMsg, OBJID objid, int nParam2, int nParam3 );
	void	SendMagicAttack( OBJMSG dwAtkMsg, OBJID objid, int nParam2, int nParam3, int nMagicPower, int idSfxHit );
	void	SendRangeAttack( OBJMSG dwAtkMsg, OBJID objid, DWORD dwItemID, int idSfxHit );

	void	SendUseSkill( WORD wType, WORD wId, OBJID objid, int nUseType = 0 );
	void	SendSfxID( OBJID idTarget, int idSfxHit, DWORD dwType, DWORD dwSkill = NULL_ID, int nMaxDmgCnt = 1 );
	void	SendSetTarget( OBJID idTarget, BYTE bClear );
	void SendQueryEquip( OBJID objid );
	void OnQueryEquip( OBJID objid, CAr& ar );
	void	SendTeleSkill( OBJID objid, D3DXVECTOR3 vPos );
		
	void	SendIncStatLevel( CHAR chID );
	void	SendIncJobLevel( CHAR chID );
	void	SendExp( EXPINTEGER nExp );
	void	SendChangeJob( int nJob, BOOL bGama = TRUE );
	void	SendOpenBnakWnd( void );
#ifdef __NEWGUILD
	void	SendOpenGuildBankWnd();
	void	SendCloseGuildBankWnd();
#endif
	void	SendCloseBankWnd( void );
	void	SendDoUseSkillPoint( SKILL aJobSkill[], LPSKILL pSkillBonus, int nActiveCount );

#ifdef __S0920_CHATTING
	void	SendEnterChattingRoom( u_long uidChatting );
	void	SendChatting( char * pszChat );
#ifdef __S0113_CLOSECHATTINGROOM
	void	SendOpenChattingRoom( void );
	void	SendCloseChattingRoom( void );
#endif // __S0113_CLOSECHATTINGROOM
#endif // __S0920_CHATTING

#ifdef __NEWGUILD
	void	SendPutItemGuildBank( BYTE nId, DWORD ItemNum, BYTE p_Mode );
	void	SendGetItemGuildBank( BYTE nId, DWORD ItemNum, BYTE p_Mode );
#endif	// __NEWGUILD
#ifdef __SSVRBANK
#	ifdef __ITEMNUM1025
		void	SendPutItemBank( BYTE nSlot, BYTE nId, short ItemNum );
		void	SendGetItemBank( BYTE nSlot, BYTE nId, short ItemNum );
		void	SendPutItemBankToBank( BYTE nPutSlot, BYTE nSlot, BYTE nId, short ItemNum );
#	else	// __ITEMNUM1025
		void	SendPutItemBank( BYTE nSlot, BYTE nId, BYTE ItemNum );
		void	SendGetItemBank( BYTE nSlot, BYTE nId, BYTE ItemNum );
		void	SendPutItemBankToBank( BYTE nPutSlot, BYTE nSlot, BYTE nId, BYTE ItemNum );
#	endif	// __ITEMNUM1025
	void	SendPutGoldBank( BYTE nSlot, DWORD dwGold );
	void	SendGetGoldBank( BYTE nSlot, DWORD dwGold );
	void	SendPutGoldBankToBank( BYTE nPutSlot, BYTE nSlot, DWORD dwGold );
#else // __SSVRBANK
#	ifdef __ITEMNUM1025
		void	SendPutItemBank( BYTE nId, short ItemNum );
		void	SendGetItemBank( BYTE nId, short ItemNum );
#	else	// __ITEMNUM1025
		void	SendPutItemBank( BYTE nId, BYTE ItemNum );
		void	SendGetItemBank( BYTE nId, BYTE ItemNum );
#	endif	// __ITEMNUM1025
	void	SendPutGoldBank( DWORD dwGold );
	void	SendGetGoldBank( DWORD dwGold );
#endif // __SSVRBANK

#ifdef __S0504_FLY
	void	SendStateModeCancel( DWORD dwStateMode, BYTE nFlag );
#endif // __S0504_FLY

	
	void	SendMoveBankItem( BYTE nSrcIndex, BYTE nDestIndex );
	void	SendChangeBankPass( const char *szLastPass, const char *szNewPass );
	void	SendConfirmBank( const char *szPass );

	void	SendCorrReq( CObj *pObj );
	void	SendCorrReq( OBJID idObj );
	void	SendCommandPlace( BYTE nType );
//{{AFX		
	void	SendScriptRemoveAllItem( DWORD dwItemId );
	void	SendScriptEquipItem( DWORD dwItemId, int nOption );
	void	SendScriptCreateItem( BYTE nItemType, DWORD dwItemId, short nNum, int nOption );
	void	SendScriptAddGold( int nGold );
	void	SendScriptRemoveQuest( int nQuestId );
	void	SendSetQuest( int nQuestIdx, int nQuest );		
	void	SendScriptReplace( DWORD dwWorld, D3DXVECTOR3 vPos );
	void	SendScriptReplaceKey( DWORD dwWorld, LPCSTR lpszKey );
	void    SendScriptAddExp( int nExp );
	void	SendCreateGuildCloak( void );
#ifdef __J0103
	void	SendScriptRemoveGold( int nGold );
	void	SendScriptTransPxp( int nRate );
	void	SendScriptTransPenya( int nGold );
#endif	// __J0103
//}}AFX
//________________________________________________________________________________
	void	SendPlayerMoved( void );
	void	SendPlayerBehavior( void );
	void	SendPlayerMoved2( BYTE nFrame = MAX_CORR_SIZE_150 );
	void	SendPlayerBehavior2( void );
	void	SendPlayerAngle( void );
		
#ifdef __J0703
	void	SendPlayerCorr( void );
	void	SendPlayerCorr2( void );
#endif	// __J0703
	void	SendPlayerDestObj( OBJID objid, float fRange = 0.0f );
	void	SendQueryGetPos( CMover* pMover );
	void	SendGetPos( const D3DXVECTOR3 & vPos, float fAngle, OBJID objid );
#ifdef __J0309
	void	SendQueryGetDestObj( CMover* pMover );
	void	SendGetDestObj( OBJID objid, OBJID objidDest );
#endif	// __J0309
	void	SendSkillTaskBar( void );
	void	SendRemoveAppletTaskBar( BYTE nIndex );
	void	SendAddAppletTaskBar( BYTE nIndex, LPSHORTCUT pAppletShortcut );
	void	SendRemoveItemTaskBar( BYTE nSlotIndex, BYTE nIndex );
	void	SendAddItemTaskBar( BYTE nSlotIndex, BYTE nIndex, LPSHORTCUT pItemShortcut );
	void	SendAddFriend( u_long uidPlayer, LONG nJob, BYTE nSex );
	void	SendAddFriendReqest( u_long uidPlayer );
	void	SendAddFriendNameReqest( const char * szName );
	void	SendMessengerSearch( const char* szName );
	void	SendFriendCancel( u_long uidLeader, u_long uidMember );
	void	SendGetFriendName();
	void	SendGetFriendState();
	void	SendSetState( int state );
	void	SendFriendInterceptState( u_long uidPlayer );
	void	SendRemoveFriend( u_long uidPlayer );
	void	SendQueryPlayerString( u_long idPlayer, BYTE nQuery );
#ifdef __UPGRADEBASE
	//void    SendUpgradeBase( DWORD dwItemId0, DWORD dwItemId1, DWORD dwItemId2, DWORD dwItemId3 );
	void	SendUpgradeBase( DWORD dwItemId0, DWORD dwItemId1, 
							DWORD dwItemId2, DWORD dwItemCount2, 
							DWORD dwItemId3, DWORD dwItemCount3, 
							DWORD dwItemId4, DWORD dwItemCount4,
							DWORD dwItemId5, DWORD dwItemCount5, DWORD dwProtectId, DWORD request );
#endif // __UPGRADEBASE

	void	SendEnchant( OBJID objid, OBJID objMaterialId );
	void	SendPiercingSize( OBJID objid1, OBJID objid2, OBJID objid3, DWORD request=0 );
	void	SendPiercing( OBJID objid1, OBJID objid2, DWORD request=0 );
    void SendPartySummonReplyV1(ULONGLONG token,bool accepted);
    void SendLooterPetControlV1(OBJID pet,BYTE action,BYTE value=0);
    void SendElementChangeV1(DWORD scroll,DWORD scrollSerial,DWORD target,DWORD targetItem,DWORD targetSerial,int part,int oldElement,int oldLevel,int desired);
    void SendGuildRenameV1(DWORD slot,DWORD serial,DWORD guild,const char* previous,const char* desired);
    void SendPiercingRemoveV1(OBJID item,DWORD itemId,DWORD serial,int slot,DWORD card,DWORD request);
	void SendUpgradeNpcOpen(OBJID npcId,BYTE mode);
	

#ifdef __S1201_NEW_SM_CODE
	void	SendCommercialElem( DWORD dwItemId, DWORD dwItemId1 );
#endif // __S1201_NEW_SM_CODE

#ifdef __N_NAVIMARKING_050105
	void	SendSetNaviPoint( const D3DXVECTOR3 & Pos/*, BOOL On*/, OBJID objidTarget );
	void	OnSetNaviPoint( OBJID objid, CAr & ar );
#endif	// __N_NAVIMARKING_050105

#ifdef __NEWGUILD
	void	SendGuildInvite( OBJID objid );
	void	SendIgnoreGuildInvite( u_long idPlayer );
	void	SendCreateGuild( const char* szGuild );
	void	SendDestroyGuild( u_long idMaster );
//	void	SendAddGuildMember( u_long idMaster, u_long idPlayer );
	void	SendAddGuildMember( u_long idMaster, const GUILD_MEMBER_INFO & info );
	void	SendRemoveGuildMember( u_long idMaster, u_long idPlayer );
	void	SendGuildLogo( DWORD dwLogo );
//	void	SendGuildContribution( BYTE cbPxpCount, int nGold, BYTE cbItemID = 0, BYTE cbItemNum = 0);
	void	SendGuildContribution( BYTE cbPxpCount, int nGold, BYTE cbItemFlag = 0);
	void    SendGuildNotice( const char* szNotice );
	void	SendGuildAuthority( u_long uGuildId, DWORD dwAuthority[] );
	void	SendGuilPenya( u_long uGuildId, DWORD dwType, DWORD dwPenty );
	void	SendGuildSetName( LPCTSTR szName );
	void	SendGuildRank( DWORD nVer );
	void	SendGuildMemberLv( u_long idMaster, u_long idPlayer, int nMemberLv );
	void	SendAddVote( const char* szTitle, const char* szQuestion, const char* szSelections[] );
	void	SendRemoveVote( u_long idVote );
	void	SendCloseVote( u_long idVote );
	void	SendCastVote( u_long idVote, BYTE cbSelection );
	void	UpdateGuildWnd();
	
#ifdef __ADDNEWGUILD
	void	SendGuildClass( u_long idMaster, u_long idPlayer, BYTE nFlag );
	void	SendGuildNickName( u_long idPlayer, LPCTSTR strNickName );
#endif // __ADDNEWGUILD

	// war
#ifdef __GUILDWAR
	void	OnSetWar( OBJID objid, CAr & ar );
	void	SendDeclWar( u_long idMaster, const char* szGuild );
	void	SendAcptWar( u_long idMaster, u_long idDecl );
	
	void	SendSurrender( u_long idPlayer );	// 항복
	void	SendQueryTruce( u_long idPlayer );	// 정전 요청
	void	SendAcptTruce( u_long idPlayer );	// 정전 수락
	void	OnSurrender( CAr & ar );	// 항복
	void	OnQueryTruce( CAr & ar );

	void	OnDeclWar( CAr & ar );
	void	OnAcptWar( CAr & ar );
	void	OnWar( CAr & ar );
	void	OnWarDead( CAr & ar );
	void	OnWarEnd( CAr & ar );
#endif	// __GULIDWAR
#endif	// __NEWGUILD

#ifdef __YIMPOWER_WEAPON
	void	OnRemoveSkillInfluence( OBJID objid, CAr & ar );
#endif //__YIMPOWER_WEAPON
	void	OnRemoveAllSkillInfluence( OBJID objid, CAr & ar );
	
#if defined(__NEWGUILD) && defined(__H0621_GUILDRANK__)
	void	OnRequestGuildRank( CAr & ar );
#endif
	void	SendActionPoint( int nAP );
		
//________________________________________________________________________________

	void	SendDoUseItem( DWORD dwItemId, OBJID objid, int nPart = -1 , BOOL bResult = TRUE );

	void	SendSnapshot( BOOL fUnconditional = FALSE );
	void	PutPlayerDestPos( CONST D3DXVECTOR3 & vPos, bool bForward, BYTE f = 0 );
	void	PutPlayerDestAngle( float fAnlge, BYTE fLeft, BYTE f = 0 );
	void	ClearPlayerDestPos( void );
	
	void	SendSfxHit( int idSfxHit, int nMagicPower, DWORD dwSkill = NULL_ID, OBJID idAttacker = NULL_ID, int nDmgCnt = 0, float fDmgAngle = 0, float fDmgPower = 0 );
	void	SendSfxClear( int idSfxHit, OBJID idMover = NULL_ID );

#ifdef __J0519
	void	SendQuerySetPlayerName( DWORD dwData, const char* lpszPlayer );
#endif	// __J0519

#ifdef __V050322_CACHEQUEST
	void	SendRemoveQuest( DWORD dwQuest );
#else // __V050322_CACHEQUEST
//{{AFX
	void	SendQuestCancel( DWORD dwQuestCancel );
//}}AFX
#endif // __V050322_CACHEQUEST
	void	SendRecoverChaoMode();
	void	SendWantedGold( int nGold, LPCTSTR szMsg );
	void	SendWantedList();
	void	SendWantedName();

	void	SendWantedInfo( LPCTSTR szPlayer );
	void	SendReqLeave();	
	void	SendResurrectionOK();
	void	SendResurrectionCancel();
	void	SendChangePKPVPMode( DWORD dwMode, int nFlag );
	void	SendDoEscape( void );
		

	// Handlers
	USES_PFNENTRIES;
	void	OnGetClock( CAr & ar );
#ifdef __KEEP_ALIVE1116
	void	OnKeepAlive( CAr & ar );
#endif	// __KEEP_ALIVE1116
	void	OnError( CAr & ar );
	void	OnSnapshot( CAr & ar );
	void	OnJoin( CAr & ar );
	void	OnReplace( CAr & ar );
	void	OnWhisper( CAr & ar );
	void	OnMessengerTyping( CAr & ar );
#ifdef __VOICE_CONTROL_V1
    void OnVoiceBindGrant(CAr& ar);
#endif

	void	OnSay( CAr & ar );
	void	OnGMSay( CAr & ar );
//	Snapshot handlers
	void	OnAddObj( OBJID objid, CAr & ar );
	void	OnRemoveObj( OBJID objid );
	void	OnChat( OBJID objid, CAr & ar );
#ifdef __S0420
	void	OnEventMessage( OBJID objid, CAr & ar );
#endif // __S0420
	void	OnActMsg( OBJID objid, CAr & ar );
	void	OnDamage( OBJID objid, CAr & ar );
	void	OnMoverDeath( OBJID objid, CAr & ar );
	void	OnCreateItem( OBJID objid, CAr & ar );
	void	OnMoveItem( CAr & ar );
	void	OnSyncItem( OBJID objid, CAr & ar );
	void	OnDoEquip( OBJID objid, CAr & ar );
	void	OnShipActMsg( OBJID objid, CAr & ar );
		
	void	OnTrade( OBJID objid, CAr & ar );
	void	OnConfirmTrade( OBJID objid, CAr & ar );
	void	OnConfirmTradeCancel( OBJID objid, CAr & ar );
	void	OnTradePut( OBJID objid, CAr & ar );
	void	OnTradePutError( OBJID objid, CAr & ar );
	void	OnTradePull( OBJID objid, CAr & ar );
	void	OnTradePutGold( OBJID objid, CAr & ar );
	void	OnTradeClearGold( OBJID objid );
	void	OnTradeCancel( OBJID objid, CAr & ar );
	void	OnTradeOk( OBJID objid, CAr & ar );
	void	OnTradeConsent( void );
	void	OnTradelastConfirm( void );
	void	OnTradelastConfirmOk( OBJID objid, CAr & ar );

	void	OnOpenShopWnd( OBJID objid, CAr & ar );
	void	OnPutItemBank( OBJID objid, CAr & ar );
	void	OnGetItemBank( OBJID objid, CAr & ar );
	void	OnPutGoldBank( OBJID objid, CAr & ar );
	void	OnMoveBankItem( OBJID objid, CAr & ar );
	void	OnUpdateBankItem( OBJID objid, CAr & ar );
	void	OnErrorBankIsFull( OBJID objid, CAr & ar );
	void	OnBankWindow( OBJID objid, CAr & ar );
#ifdef __NEWGUILD
	void	OnGuildBankWindow( OBJID objid, CAr & ar );
	void	OnPutItemGuildBank( OBJID objid, CAr & ar );
	void	OnGetItemGuildBank( OBJID objid, CAr & ar );
#endif
	void	OnChangeBankPass( OBJID objid, CAr & ar );
	void	OnConfirmBankPass( OBJID objid, CAr & ar );
	void	OnVendor( OBJID objid, CAr & ar );
	void	OnUpdateVendor( OBJID objid, CAr & ar );
	void	OnUpdateItem( OBJID objid, CAr & ar );
	void	OnSetDestParam( OBJID objid, CAr & ar );
	void	OnResetDestParam( OBJID objid, CAr & ar );
	void	OnSetPointParam( OBJID objid, CAr & ar );
	void	OnSetScale( OBJID objid, CAr & ar );
		
	void	OnSetPos( OBJID objid, CAr & ar );
	void	OnSetPosAngle( OBJID objid, CAr & ar );
	void	OnSetLevel( OBJID objid, CAr & ar );
	void	OnSetFlightLevel( OBJID objid, CAr & ar );
	void	OnSetExperience( OBJID objid, CAr & ar );
	void	OnSetFxp( OBJID objid, CAr & ar );
	void	OnSetSkillLevel( OBJID objid, CAr & ar );
	void	OnSetSkillExp( OBJID objid, CAr & ar );
	void	OnText( CAr & ar );
	
	void	OnRevival( OBJID objid );
	void	OnRevivalLodestar( OBJID objid );
	void	OnRevivalLodelight( OBJID objid );

	void	OnSetGrowthLearningPoint( OBJID objid, CAr & ar );
	void	OnSetStatLevel( OBJID objid, CAr & ar );
	void	OnSetJobLevel( OBJID objid, CAr & ar );

	void	OnSetDestPos( OBJID objid, CAr & ar );
	void	OnSetDestAngle( OBJID objid, CAr & ar );
	void	OnSetMovePattern( OBJID objid, CAr & ar );
	void	OnMovingActMsg( OBJID objid, CAr & ar );
	void	OnMeleeAttack( OBJID objid, CAr & ar );
	void	OnMeleeAttack2( OBJID objid, CAr & ar );
	void	OnMagicAttack( OBJID objid, CAr & ar );
	void	OnRangeAttack( OBJID objid, CAr & ar );
	void	OnAttackSP( OBJID objid, CAr & ar );
	void	OnMoverSetDestObj( OBJID objid, CAr & ar );
	void	OnUseSkill( OBJID objid, CAr & ar );
	void	OnCreateSfxObj( OBJID objid, CAr & ar );
	void	OnCreateSfxAllow( OBJID objid, CAr & ar );				
	void	OnDefinedText( CAr & ar );
	void	OnDefinedText1( CAr & ar );
	void	OnGameTimer( CAr & ar );
	void	OnGameJoin( CAr & ar );
	void	OnResurrection( OBJID objid );
	void	OnTaskBar( CAr & ar );
	void	OnErrorParty( CAr & ar );
	void	OnAddPartyMember( CAr & ar );
	void	OnPartyRequest( CAr & ar );
	void	OnPartyRequestCancel( CAr & ar );
	void	OnPartyExpLevel( CAr & ar );
	void	OnPartyMemberJob( CAr & ar );
	void	OnPartyMemberLevel( CAr & ar );
	void	OnPartyChangeTroup( CAr & ar );
	void	OnPartyChangeName( CAr & ar );
	void	OnPartySkillCall( OBJID objid, CAr & ar );
	void	OnPartySkillBlitz( CAr & ar );
	void	OnPartySkillRetreat( OBJID objid );
	void	OnPartySkillSphereCircle( OBJID objid );
	void	OnSetPartyMode( CAr & ar );
	void	OnPartyChangeItemMode( CAr & ar );
	void	OnPartyChangeExpMode( CAr & ar );

	void	OnSetPartyMemberParam( CAr & ar );
	void	OnEnvironment( CAr & ar );
	void	OnEnvironmentSnow( CAr & ar );
	void	OnEnvironmentRain( CAr & ar );
	void	OnEnvironmentAll( CAr & ar );
	void	OnPartyChat( CAr & ar );
	void	OnMyPartyName( CAr & ar );
	void	OnPartyChangeLeader( CAr  & ar );

#ifdef __SM_CODE_0729
	void	OnSMMode( CAr & ar );
	void	OnSMModeAll( CAr & ar );
#ifdef __S1201_NEW_SM_CODE
	void	OnResistSMMode( CAr & ar );
	void	OnCommercialElem( CAr & ar );
#endif // __S1201_NEW_SM_CODE
#endif // __SM_CODE_0729

	void	OnMoverFocus( CAr & ar );
	void	OnPartyMapInfo( CAr & ar );

#ifdef __S0920_CHATTING
	void	OnChatting( OBJID objid, CAr & ar );
#endif // __S0920_CHATTING
	
#ifdef __DUNGEON_1118
	void	OnCommonPlace( OBJID objid, CAr & ar );
	void	OnDoApplySkill( OBJID objid, CAr & ar );
	void	OnCommonSkill( OBJID objid, CAr & ar );
#endif //__DUNGEON_1118

#ifdef __J0204
	void	OnFlyffEvent( CAr & ar );
	void	OnSetLocalEvent( CAr & ar );
#endif	// __J0204
#ifdef __S1012_SHOPCOST
	void	OnGameRate( CAr & ar );
#endif // __S1012_SHOPCOST
#ifdef __S1108_BACK_END_SYSTEM
	void	OnMonsterProp( CAr & ar );
	void	OnGMChat( CAr & ar );
#endif // __S1108_BACK_END_SYSTEM

#ifdef __S1020_CHANGEFACE
	void	OnChangeFace( CAr & ar );
#endif // __S1020_CHANGEFACE

#ifdef __S0114_RELOADPRO
	void	OnReloadProject( CAr & ar );
#endif // __S0114_RELOADPRO

	void	OnFriendGameJoin( CAr & ar );
	void	OnAddFriend( CAr & ar );
	void	OnRemoveFriend( CAr & ar );
	void	OnAddFriendReqest( CAr & ar );
	void	OnAddFriendCancel( CAr & ar );
	void	OnFriendJoin( CAr & ar );
	void	OnGetFriendName( CAr & ar );
	void	OnFriendLogOut( CAr & ar );
	void	OnFriendNoIntercept( CAr & ar );
	void	OnFriendIntercept( CAr & ar );
	void	OnGetFriendState( CAr & ar );
	void	OnSetFriendState( CAr & ar );
	void	OnAddFriendError( CAr & ar );
	void	OnAddFriendNameReqest( CAr & ar );
	void	OnAddFriendNotConnect( CAr & ar );
	void	OnOneFriendState( CAr & ar );
	void	OnRemoveFriendState( CAr & ar );
	void	OnFriendChangeJob( CAr & ar );
	void	OnBlock( CAr & ar );
#ifdef __NPP_050308
	void	OnDuelCount( CAr & ar );
#endif // __NPP_050308
	void	OnDuelRequest( CAr & ar );
	void	OnDuelStart( CAr & ar );
	void	OnDuelNo( CAr & ar );
	void	OnDuelCancel( CAr & ar );
	void	OnDuelPartyRequest( CAr & ar );
	void	OnDuelPartyStart( CAr & ar );
	void	OnDuelPartyNo( CAr & ar );
	void	OnDuelPartyCancel( CAr & ar );
	void	OnDuelPartyResult( CAr & ar );
	void	OnSkillFlag( CAr & ar );
	void	OnSetSkillState( CAr & ar );
	void	OnTagResult( CAr & ar );
#ifdef __S1012_SHOPCOST
	void	OnChangeShopCost( CAr & ar );
	void	OnItemDropRate( CAr & ar );
#endif // __S1012_SHOPCOST
#ifdef __GUILDQUEST0826
	void	OnSetGuildQuest( CAr & ar );
	void	OnRemoveGuildQuest( CAr & ar );
#endif	// __GUILDQUEST0826

	void	OnSetQuest( OBJID objid, CAr & ar );
	void	OnScriptRemoveQuest( OBJID objid, CAr & ar );
	void	OnSetChangeJob( OBJID objid, CAr & ar );
	void	OnSetNearChangeJob( OBJID objid, CAr & ar );
	void	OnModifyMode( OBJID objid, CAr & ar );
#ifdef __S0504_FLY
	void	OnStateMode( OBJID objid, CAr & ar );
#endif // __S0504_FLY
	void	OnReturnSay( OBJID objid, CAr & ar );
	void	OnClearUseSkill( OBJID objid );
	void	OnCrime( OBJID objid );
	void	OnSetSlaughterPoint( OBJID objid, CAr & ar );
	void	OnSetFame( OBJID objid, CAr & ar );
	void	OnSetFuel( OBJID objid, CAr & ar );
		
		//________________________________________________________________________________
	void	OnMoverMoved( OBJID objid, CAr & ar );
	void	OnMoverBehavior( OBJID objid, CAr & ar );
	void	OnMoverMoved2( OBJID objid, CAr & ar );
	void	OnMoverBehavior2( OBJID objid, CAr & ar );
	void	OnMoverAngle( OBJID objid, CAr & ar );
					
#ifdef __J0703
	void	OnMoverCorr( OBJID objid, CAr & ar );
	void	OnMoverCorr2( OBJID objid, CAr & ar );
#endif	// __J0703
		
	void	OnQueryGetPos( CAr & ar );
	void	OnGetPos( OBJID objid, CAr & ar );

#ifdef __J0309
	void	OnQueryGetDestObj( CAr & ar );
	void	OnGetDestObj( OBJID objid, CAr & ar );
#endif	// __J0309

	void	OnQueryPlayerString( CAr & ar );
#ifdef __NEWGUILD
	void	OnCreateGuild( CAr & ar );
	void	OnDestroyGuild( CAr & ar );
	void	OnGuild( CAr & ar );
	void	OnSetGuild( OBJID objid, CAr & ar );
	void	OnAddGuildMember( CAr & ar );
	void	OnRemoveGuildMember( CAr & ar );
	void	OnGuildInvite( CAr & ar );
	void	OnAllGuilds( CAr & ar );
	void	OnGuildChat( CAr & ar );
	void	OnGuildMemberLv( CAr & ar );

#ifdef __ADDNEWGUILD
	void	OnGuildClass( CAr & ar );
	void	OnGuildNickName( CAr & ar );
#endif // __ADDNEWGUILD
	
	void	OnGuildMemberLogin( CAr & ar );
	void	OnGuldMyGameJoin( CAr & ar );
	void	OnGuildError( CAr & ar );
	
//	void	OnGuildLogo( OBJID objid, CAr & ar );
	void	OnGuildLogo( CAr & ar );
	void	OnGuildContribution( CAr & ar );
	void	OnGuildNotice( CAr & ar );
	void	OnGuildAuthority( CAr & ar );
	void	OnGuildPenya( CAr & ar );
	void	OnGuildRealPenya( CAr & ar );
	void	OnGuildChangeJobLevel( CAr & ar );
	void	OnGuildSetName( CAr & ar );
	void	OnGuildAddVote( CAr & ar );
	void	OnGuildModifyVote( CAr & ar );
#endif	// __NEWGUILD

#if defined(__NEWGUILD) && defined(__H0621_GUILDRANK__)
	void	OnGuildRank( CAr & ar );
#endif

	void	OnCorrReq( OBJID objid, CAr & ar );

	void	OnPVendorOpen( OBJID objid, CAr & ar );
	void	OnPVendorClose( OBJID objid, CAr & ar );
	void	OnRegisterPVendorItem( OBJID objid, CAr & ar );
	void	OnUnregisterPVendorItem( OBJID objid, CAr & ar );
	void	OnPVendorItem( OBJID objid, CAr & ar );
	void	OnPVendorItemNum( OBJID objid, CAr & ar );

	void	OnSetHair( OBJID objid, CAr & ar );
	void	OnSetState( CAr & ar );
	void	OnCmdSetSkillLevel( CAr & ar );
	void	OnCreateSkillEffect( OBJID objid, CAr & ar );
	void	OnSetStun( OBJID objid, CAr & ar );
	void	OnSendActMsg( OBJID objid, CAr & ar );
	void	OnPushPower( OBJID objid, CAr & ar );
		
#ifdef __XCOLLECT0705	
public:
	void	SendDoCollect( CObj *pObj );
private:
	void	OnDoCollect( OBJID objid, CAr & ar );
	void	OnStopCollect( OBJID objid, CAr & ar );
#endif

	void	OnTag( OBJID objid, CAr & ar );
	void	OnRunScriptFunc( OBJID objid, CAr & ar );

#ifdef __SCHOOL0701
	void	OnSchoolReport( CAr & ar );
#endif	// __SCHOOL0701

#ifdef __CHARGEDITEM0728
	void	OnSexChange( OBJID objid, CAr & ar );
#endif	// __CHARGEDITEM0728
	
#ifdef __V050322_CACHEQUEST
	void	OnRemoveQuest( CAr & ar );
#else // __V050322_CACHEQUEST
//{{AFX
#ifdef __S1001_QUESTCANCEL
	void	OnQuestCancel( CAr & ar );
#endif // __S1001_QUESTCANCEL
//}}AFX
#endif // __V050322_CACHEQUEST
	void	OnInitSkillPoint( CAr & ar );
	void	OnDoUseSkillPoint( CAr & ar );

#ifdef __EVE_NEWYEAR
	void	OnNewYear( CAr & ar )	{	m_nCountdown	= 60;	}
#endif	// __EVE_NEWYEAR
	void	OnResetBuffSkill( OBJID objid, CAr & ar );
	void	OnEndRecoverMode( OBJID objid, CAr & ar );
	void	OnWantedInfo( CAr & ar );
	void	OnWantedList( CAr & ar );
	void	OnWantedName( CAr & ar );		
	void	OnResurrectionMessage();
#ifdef __V050322_CACHEQUEST
	void	OnWorldMsg( OBJID objid, CAr & ar );
#endif	

#ifdef __J0519
	void	OnSetPlayerName( CAr & ar );
#endif	// __J0519
	void	OnEscape( OBJID objid, CAr & ar );

#ifdef __J0601
	void	OnSnoop( CAr & ar );
#endif	// __J0601

//________________________________________________________________________________
//	Operator commands
	void	OnShout( CAr & ar );
	void	OnPlayMusic( CAr & ar );
	void	OnPlaySound( CAr & ar );
	void	OnGetPlayerAddr( CAr & ar );
	void	OnGetPlayerCount( CAr & ar );
	void	OnGetCorePlayer( CAr & ar );
	void	OnSystem( CAr & ar );
	void OnExpBoxMarker(CAr & ar);
    void OnExpBoxCollection(CAr& ar);

	void    OnDisguise( OBJID objid, CAr & ar );
	void    OnNoDisguise( OBJID objid, CAr & ar );
};

#endif	// __DPCLIENT_H__