#include "stdafx.h"
#include "defineText.h"
#include "defineItem.h"
#include "defineSkill.h"
#include "dpcoreclient.h"
#include "dpdatabaseclient.h"
#include "dpsrvr.h"
#include "definesound.h"
#include "defineObj.h"
#include "user.h"
#include "RequestValidation.h"
#include "worldmng.h"
#include "misc.h"
#include "lang.h"

#ifdef __NEWGUILD
#include "guild.h"
extern	CGuildMng	g_GuildMng;
#endif	// __NEWGUILD

#ifdef __INFOCRITSECT_DEBUG__
#include "threadmng.h"
#endif	// __INFOCRITSECT_DEBUG__

#include "..\_Common\Ship.h"

#include "Party.h"
extern	CPartyMng			g_PartyMng;
extern	CUserMng			g_UserMng;
extern	CDPDatabaseClient	g_dpDBClient;
extern	CDPCoreClient		g_DPCoreClient;
extern	CWorldMng			g_WorldMng;

#ifdef __S0920_CHATTING
#include "Chatting.h"
extern	CChattingMng	g_ChattingMng;
#endif // __S0920_CHATTING

#include "..\_Network\ErrorCode.h"

#ifdef __NPP_050308
#include "WantedListSnapshot.h"
#endif

#ifndef GETBLOCK
#define	GETBLOCK( ar, lpBuf, nBufSize )	\
										int nBufSize;	\
										LPBYTE lpBuf	= ar.GetBuffer( &nBufSize );
#endif	// __GETBLOCK

#ifdef __INFOCRITSECT_DEBUG__

unsigned int CInfoCritSect::sm_iCount[1024];// = 0;
map<unsigned int, SData> CInfoCritSect::sm_oMap[1024];
CMclCritSec	CInfoCritSect::sm_oCritSect[1024];

#endif	// __INFOCRITSECT_DEBUG__

CDPSrvr		g_DPSrvr;

#ifdef __DEADLOCK__
DWORD CDPSrvr::m_dwCurrHdr	= 0;
#endif	// __DEADLOCK__

// dwGold과 nPlus을 더 할 수 있는가?
BOOL CanAdd( DWORD dwGold, int nPlus )
{
	if( nPlus <= 0 )		// 더하려는 값이 0이하이면 넌센스 
		return FALSE;

	int nGold = dwGold;
	ASSERT( nGold >= 0 );
	return ( (nGold + nPlus) > nGold );		// 더한 값이 overflow이면 막아야한다.
}


CDPSrvr::CDPSrvr()
#ifdef __INFOCRITSECT_DEBUG__
: m_AccessLock( "CDPSrvr::m_AccessLock" )
#endif	// __INFOCRITSECT_DEBUG__
{
	BEGIN_MSG;
/*________________________________________________________________________________*/
	ON_MSG( PACKETTYPE_JOIN, &CDPSrvr::OnAddUser );
    ON_MSG(PACKETTYPE_QUERYEQUIP,&CDPSrvr::OnQueryEquip);
    ON_MSG(PACKETTYPE_QUERYEQUIPSETTING,&CDPSrvr::OnQueryEquipSetting);
	ON_MSG( PACKETTYPE_LEAVE, &CDPSrvr::OnRemoveUser );
	ON_MSG( PACKETTYPE_REPLACE, &CDPSrvr::OnReplace );
	ON_MSG( PACKETTYPE_SUMMONPLAYER, &CDPSrvr::OnSummonPlayer );
	ON_MSG( PACKETTYPE_TELEPORTPLAYER, &CDPSrvr::OnTeleportPlayer );
	ON_MSG( PACKETTYPE_CORR_REQ, &CDPSrvr::OnCorrReq );
	ON_MSG( PACKETTYPE_SCRIPTDLG, &CDPSrvr::OnScriptDialogReq );
	ON_MSG( PACKETTYPE_TRADEPUT, &CDPSrvr::OnTradePut );
	ON_MSG( PACKETTYPE_TRADEPULL, &CDPSrvr::OnTradePull );
	ON_MSG( PACKETTYPE_TRADEPUTGOLD, &CDPSrvr::OnTradePutGold );
	ON_MSG( PACKETTYPE_TRADECLEARGOLD, &CDPSrvr::OnTradeClearGold );
	ON_MSG( PACKETTYPE_SFX_ID, &CDPSrvr::OnSfxID );
	ON_MSG( PACKETTYPE_SFX_CLEAR, &CDPSrvr::OnSfxClear );
	ON_MSG( PACKETTYPE_CREATE_GUILDCLOAK, &CDPSrvr::OnCreateGuildCloak );
	/*________________________________________________________________________________*/
	ON_MSG( PACKETTYPE_CHAT, &CDPSrvr::OnChat );
	ON_MSG( PACKETTYPE_MESSENGER_TYPING, &CDPSrvr::OnMessengerTyping );
	ON_MSG( PACKETTYPE_DOEQUIP, &CDPSrvr::OnDoEquip );
	ON_MSG( PACKETTYPE_MOVEITEM, &CDPSrvr::OnMoveItem );
	ON_MSG( PACKETTYPE_SNAPSHOT, &CDPSrvr::OnSnapshot );
	ON_MSG( PACKETTYPE_INC_STAT_LEVEL, &CDPSrvr::OnIncStatLevel );
	ON_MSG( PACKETTYPE_INC_JOB_LEVEL, &CDPSrvr::OnIncJobLevel );
	ON_MSG( PACKETTYPE_SEND_TO_SERVER_CHANGEJOB, &CDPSrvr::OnChangeJob );
	ON_MSG( PACKETTYPE_SETLODELIGHT, &CDPSrvr::OnSetLodelight );
	ON_MSG( PACKETTYPE_MODIFYMODE, &CDPSrvr::OnModifyMode );
	ON_MSG( PACKETTYPE_REVIVAL, &CDPSrvr::OnRevival );
	ON_MSG( PACKETTYPE_REVIVAL_TO_LODESTAR, &CDPSrvr::OnRevivalLodestar );
	ON_MSG( PACKETTYPE_REVIVAL_TO_LODELIGHT, &CDPSrvr::OnRevivalLodelight );
	ON_MSG( PACKETTYPE_OPENSHOPWND, &CDPSrvr::OnOpenShopWnd );
	ON_MSG( PACKETTYPE_CLOSESHOPWND, &CDPSrvr::OnCloseShopWnd );
	ON_MSG( PACKETTYPE_SEND_TO_SERVER_EXP, &CDPSrvr::OnExpUp );
	ON_MSG( PACKETTYPE_OPENBANKWND, &CDPSrvr::OnOpenBankWnd );
#ifdef __NEWGUILD
	ON_MSG( PACKETTYPE_GUILD_BANK_WND, &CDPSrvr::OnOpenGuildBankWnd );
	ON_MSG( PACKETTYPE_PUTITEMGUILDBANK, &CDPSrvr::OnPutItemGuildBank );
	ON_MSG( PACKETTYPE_GETITEMGUILDBANK, &CDPSrvr::OnGetItemGuildBank );
	ON_MSG( PACKETTYPE_GUILD_BANK_WND_CLOSE, &CDPSrvr::OnCloseGuildBankWnd );
	ON_MSG( PACKETTYPE_GUILD_BANK_MOVEITEM, &CDPSrvr::OnGuildBankMoveItem );
#endif
	ON_MSG( PACKETTYPE_CLOSEBANKWND, &CDPSrvr::OnCloseBankWnd );
	ON_MSG( PACKETTYPE_PUTITEMBACK, &CDPSrvr::OnPutItemBank );
#ifdef __11_MONTH_JOB_PRO
	ON_MSG( PACKETTYPE_DOUSESKILLPOINT, &CDPSrvr::OnDoUseSkillPoint );
#endif // __11_MONTH_JOB_PRO
#ifdef __SSVRBANK
	ON_MSG( PACKETTYPE_PUTBACKTOBANK, &CDPSrvr::OnBankToBank );
#endif // __SSVRBANK
	ON_MSG( PACKETTYPE_GETITEMBACK, &CDPSrvr::OnGetItemBank );
	ON_MSG( PACKETTYPE_PUTGOLDBACK, &CDPSrvr::OnPutGoldBank );
	ON_MSG( PACKETTYPE_GETGOLDBACK, &CDPSrvr::OnGetGoldBank );
	ON_MSG( PACKETTYPE_MOVEBANKITEM, &CDPSrvr::OnMoveBankItem );
	ON_MSG( PACKETTYPE_CHANGEBANKPASS, &CDPSrvr::OnChangeBankPass );
	ON_MSG( PACKETTYPE_CONFIRMBANK, &CDPSrvr::OnConfirmBank );
	ON_MSG( PACKETTYPE_PLAYERMOVED, &CDPSrvr::OnPlayerMoved );
	ON_MSG( PACKETTYPE_PLAYERBEHAVIOR, &CDPSrvr::OnPlayerBehavior );
	ON_MSG( PACKETTYPE_PLAYERMOVED2, &CDPSrvr::OnPlayerMoved2 );
	ON_MSG( PACKETTYPE_PLAYERBEHAVIOR2, &CDPSrvr::OnPlayerBehavior2 );
	ON_MSG( PACKETTYPE_PLAYERANGLE, &CDPSrvr::OnPlayerAngle );
#ifdef __J0703
	ON_MSG( PACKETTYPE_PLAYERCORR, &CDPSrvr::OnPlayerCorr );
	ON_MSG( PACKETTYPE_PLAYERCORR2, &CDPSrvr::OnPlayerCorr2 );
#endif	// __J0703
	ON_MSG( PACKETTYPE_PLAYERSETDESTOBJ, &CDPSrvr::OnPlayerSetDestObj );
	ON_MSG( PACKETTYPE_TRADE, &CDPSrvr::OnTrade );
	ON_MSG( PACKETTYPE_CONFIRMTRADE, &CDPSrvr::OnConfirmTrade );
	ON_MSG( PACKETTYPE_CONFIRMTRADECANCEL, &CDPSrvr::OnConfirmTradeCancel )
	ON_MSG( PACKETTYPE_TRADECANCEL, &CDPSrvr::OnTradeCancel );
	ON_MSG( PACKETTYPE_DOUSEITEM, &CDPSrvr::OnDoUseItem );
	ON_MSG( PACKETTYPE_TRADECONFIRM, &CDPSrvr::OnTradelastConfrim );
	ON_MSG( PACKETTYPE_MOVERFOCOUS, &CDPSrvr::OnMoverFocus );

/*________________________________________________________________________________*/
	ON_MSG( PACKETTYPE_DROPITEM, &CDPSrvr::OnDropItem );
	ON_MSG( PACKETTYPE_DROPGOLD, &CDPSrvr::OnDropGold );
	ON_MSG( PACKETTYPE_BUYITEM, &CDPSrvr::OnBuyItem );
	ON_MSG( PACKETTYPE_SELLITEM, &CDPSrvr::OnSellItem );
	ON_MSG( PACKETTYPE_TRADEOK, &CDPSrvr::OnTradeOk );
	ON_MSG( PACKETTYPE_MELEE_ATTACK, &CDPSrvr::OnMeleeAttack );
	ON_MSG( PACKETTYPE_MELEE_ATTACK2, &CDPSrvr::OnMeleeAttack2 );
	ON_MSG( PACKETTYPE_MAGIC_ATTACK, &CDPSrvr::OnMagicAttack );
	ON_MSG( PACKETTYPE_RANGE_ATTACK, &CDPSrvr::OnRangeAttack );
	ON_MSG( PACKETTYPE_SFX_HIT, &CDPSrvr::OnSfxHit );
	ON_MSG( PACKETTYPE_USESKILL, &CDPSrvr::OnUseSkill );
	ON_MSG( PACKETTYPE_SETTARGET, &CDPSrvr::OnSetTarget );	// Core에 보내야 하는지 확인해 줄것.
	ON_MSG( PACKETTYPE_TELESKILL, &CDPSrvr::OnTeleSkill );
	
	ON_MSG( PACKETTYPE_SKILLTASKBAR, &CDPSrvr::OnSkillTaskBar );
	ON_MSG( PACKETTYPE_ADDAPPLETTASKBAR, &CDPSrvr::OnAddAppletTaskBar );
	ON_MSG( PACKETTYPE_REMOVEAPPLETTASKBAR, &CDPSrvr::OnRemoveAppletTaskBar );
	ON_MSG( PACKETTYPE_ADDITEMTASKBAR, &CDPSrvr::OnAddItemTaskBar );
	ON_MSG( PACKETTYPE_REMOVEITEMTASKBAR, &CDPSrvr::OnRemoveItemTaskBar );
/*________________________________________________________________________________*/
//
	ON_MSG( PACKETTYPE_CONTROL, &CDPSrvr::OnControl );
//
	ON_MSG( PACKETTYPE_QUERYGETPOS, &CDPSrvr::OnQueryGetPos );
	ON_MSG( PACKETTYPE_GETPOS, &CDPSrvr::OnGetPos );
#ifdef __J0309
	ON_MSG( PACKETTYPE_QUERYGETDESTOBJ, &CDPSrvr::OnQueryGetDestObj );
	ON_MSG( PACKETTYPE_GETDESTOBJ, &CDPSrvr::OnGetDestObj );
#endif	// __J0309

	ON_MSG( PACKETTYPE_ADDPARTYMEMBERSKILL, &CDPSrvr::OnAddPartyMemberSkill );
	ON_MSG( PACKETTYPE_MEMBERREQUEST, &CDPSrvr::OnPartyRequest );
	ON_MSG( PACKETTYPE_MEMBERREQUESTCANCLE, &CDPSrvr::OnPartyRequestCancle );
	ON_MSG( PACKETTYPE_PARTYSKILLUSE, &CDPSrvr::OnPartySkillUse );

	ON_MSG( PACKETTYPE_ADDFRIENDREQEST, &CDPSrvr::OnAddFriendReqest );
	ON_MSG( PACKETTYPE_ADDFRIENDNAMEREQEST, &CDPSrvr::OnAddFriendNameReqest );
	ON_MSG( PACKETTYPE_ADDFRIENDCANCEL, &CDPSrvr::OnAddFriendCancel );
	ON_MSG( PACKETTYPE_GETFRIENDNAME, &CDPSrvr::OnGetFriendName );

	ON_MSG( PACKETTYPE_DUELREQUEST, &CDPSrvr::OnDuelRequest );
	ON_MSG( PACKETTYPE_DUELYES, &CDPSrvr::OnDuelYes );
	ON_MSG( PACKETTYPE_DUELNO, &CDPSrvr::OnDuelNo );
	ON_MSG( PACKETTYPE_DUELPARTYREQUEST, &CDPSrvr::OnDuelPartyRequest );
	ON_MSG( PACKETTYPE_DUELPARTYYES, &CDPSrvr::OnDuelPartyYes );
	ON_MSG( PACKETTYPE_DUELPARTYNO, &CDPSrvr::OnDuelPartyNo );
	ON_MSG( PACKETTYPE_SEND_TO_SERVER_AP, &CDPSrvr::OnActionPoint );
	

#ifdef __V050322_CACHEQUEST
	ON_MSG( PACKETTYPE_REMOVEQUEST, &CDPSrvr::OnRemoveQuest );
#else // __V050322_CACHEQUEST
//{{AFX
#ifdef __S1001_QUESTCANCEL
	ON_MSG( PACKETTYPE_QUESTCANCEL, &CDPSrvr::OnQuestCancel );
#endif // __S1001_QUESTCANCEL
//}}AFX
#endif // __V050322_CACHEQUEST
	
	ON_MSG( PACKETTYPE_QUERYPLAYERSTRING, &CDPSrvr::OnQueryPlayerString );
#ifdef __NEWGUILD
	ON_MSG( PACKETTYPE_GUILD_INVITE, &CDPSrvr::OnGuildInvite );
	ON_MSG( PACKETTYPE_IGNORE_GUILD_INVITE, &CDPSrvr::OnIgnoreGuildInvite );
//	ON_MSG( PACKETTYPE_CREATE_GUILD, &CDPSrvr::OnCreateGuild );
	ON_MSG( PACKETTYPE_NW_GUILDLOGO, &CDPSrvr::OnGuildLogo );			// 로고 변경 
	ON_MSG( PACKETTYPE_NW_GUILDCONTRIBUTION, &CDPSrvr::OnGuildContribution );		// 공헌도 
	ON_MSG( PACKETTYPE_NW_GUILDNOTICE, &CDPSrvr::OnGuildNotice );		// 공지사항  
#endif	// __NEWGUILD
	
#if defined(__NEWGUILD) && defined(__H0621_GUILDRANK__)
	ON_MSG( PACKETTYPE_REQUEST_GUILD_RANKING, &CDPSrvr::OnRequestGuildRank );
#endif

	ON_MSG( PACKETTYPE_PVENDOR_OPEN, &CDPSrvr::OnPVendorOpen );
	ON_MSG( PACKETTYPE_PVENDOR_CLOSE, &CDPSrvr::OnPVendorClose );
	ON_MSG( PACKETTYPE_REGISTER_PVENDOR_ITEM, &CDPSrvr::OnRegisterPVendorItem );
	ON_MSG( PACKETTYPE_UNREGISTER_PVENDOR_ITEM, &CDPSrvr::OnUnregisterPVendorItem );
	ON_MSG( PACKETTYPE_QUERY_PVENDOR_ITEM, &CDPSrvr::OnQueryPVendorItem );
	ON_MSG( PACKETTYPE_BUY_PVENDOR_ITEM, &CDPSrvr::OnBuyPVendorItem );

#ifdef __J0323
	ON_MSG( PACKETTYPE_REPAIRITEM, &CDPSrvr::OnRepairItem );
#endif	// __J0323
	ON_MSG( PACKETTYPE_SET_HAIR, &CDPSrvr::OnSetHair );
	ON_MSG( PACKETTYPE_BLOCK, &CDPSrvr::OnBlock );
	ON_MSG( PACKETTYPE_SKILLFLAG, &CDPSrvr::OnSkillFlag );
#ifdef __J0324
	ON_MSG( PACKETTYPE_MOTION, &CDPSrvr::OnMotion );
#endif	// __J0324
	ON_MSG( PACKETTYPE_ERRORCODE, &CDPSrvr::OnError );
	ON_MSG( PACKETTYPE_SHIP_ACTMSG, &CDPSrvr::OnShipActMsg );
#ifdef __UPGRADEBASE
	ON_MSG( PACKETTYPE_UPGRADEBASE, &CDPSrvr::OnUpgradeBase );
#endif // __UPGRADEBASE
	ON_MSG( PACKETTYPE_ENCHANT, &CDPSrvr::OnEnchant );
	ON_MSG( PACKETTYPE_PIERCING_SIZE, &CDPSrvr::OnPiercingSize );
	ON_MSG( PACKETTYPE_PIERCING, &CDPSrvr::OnPiercing );
#ifdef __S1201_NEW_SM_CODE
	ON_MSG( PACKETTYPE_COMMERCIALELEM, &CDPSrvr::OnCommercialElem );
#endif // __S1201_NEW_SM_CODE
#ifdef __XCOLLECT0705
	ON_MSG( PACKETTYPE_DO_COLLECT, &CDPSrvr::OnDoCollect );
#endif
#ifdef __CHARGEDITEM0728
	ON_MSG( PACKETTYPE_BUYING_INFO, &CDPSrvr::OnBuyingInfo );
#endif	// __CHARGEDITEM0728

#ifdef __S0920_CHATTING
	ON_MSG( PACKETTYPE_ENTERCHTTING, &CDPSrvr::OnEnterChattingRoom );
	ON_MSG( PACKETTYPE_CHATTING, &CDPSrvr::OnChatting );
#ifdef __S0113_CLOSECHATTINGROOM
	ON_MSG( PACKETTYPE_OPENCHATTINGROOM, &CDPSrvr::OnOpenChattingRoom );
	ON_MSG( PACKETTYPE_CLOSECHATTINGROOM, &CDPSrvr::OnCloseChattingRoom );
#endif // __S0113_CLOSECHATTINGROOM
#endif // __S0920_CHATTING
	ON_MSG( PACKETTYPE_COMMONPLACE, &CDPSrvr::OnCommonPlace );

#ifdef __N_NAVIMARKING_050105
	ON_MSG( PACKETTYPE_SETNAVIPOINT, &CDPSrvr::OnSetNaviPoint );
#endif	// __N_NAVIMARKING_050105

#ifdef __NPP_050308 
	ON_MSG( PACKETTYPE_NW_RECOVERCHAO_MODE, &CDPSrvr::OnRecoverChaoMode );
	ON_MSG( PACKETTYPE_NW_WANTED_GOLD, &CDPSrvr::OnNWWantedGold );
	ON_MSG( PACKETTYPE_NW_WANTED_LIST, &CDPSrvr::OnNWWantedList );
	ON_MSG( PACKETTYPE_NW_WANTED_INFO, &CDPSrvr::OnNWWantedInfo );
	ON_MSG( PACKETTYPE_NW_WANTED_NAME, &CDPSrvr::OnNWWantedName );
	ON_MSG( PACKETTYPE_REQ_LEAVE, &CDPSrvr::OnReqLeave );
	ON_MSG( PACKETTYPE_RESURRECTION_OK, &CDPSrvr::OnResurrectionOK );
	ON_MSG( PACKETTYPE_RESURRECTION_CANCEL, &CDPSrvr::OnResurrectionCancel );
	ON_MSG( PACKETTYPE_MODE, &CDPSrvr::OnChangeMode );
#endif // __NPP_050308 
#ifdef __S0504_FLY
	ON_MSG( PACKETTYPE_STATEMODE, &CDPSrvr::OnStateMode );
#endif // __S0504_FLY
	
	ON_MSG( PACKETTYPE_LOG_GAMEMASTER_CHAT, &CDPSrvr::OnGameMasterWhisper );

#ifdef __J0519
	ON_MSG( PACKETTYPE_QUERYSETPLAYERNAME, &CDPSrvr::OnQuerySetPlayerName );
#endif	// __J0519
#ifdef __J0524
	ON_MSG( PACKETTYPE_QUERYSETGUILDNAME, &CDPSrvr::OnQuerySetGuildName );
#endif	// __J0524

	ON_MSG( PACKETTYPE_DO_ESCAPE, &CDPSrvr::OnDoEscape );
	

	////////////////////////////////////////////////////////////////////////
	m_toHandle.SetSize( 16, 16, 8 );
}

CDPSrvr::~CDPSrvr()
{

}

void CDPSrvr::SysMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID idFrom )
{
#ifdef __ALL_PROCESS_SERIALIZE041005
	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1 
#endif

	switch( lpMsg->dwType )
	{
		case DPSYS_CREATEPLAYERORGROUP:
			{
				LPDPMSG_CREATEPLAYERORGROUP lpCreatePlayer	= (LPDPMSG_CREATEPLAYERORGROUP)lpMsg;
				OnAddConnection( lpCreatePlayer->dpId );
				break;
			}
		case DPSYS_DESTROYPLAYERORGROUP:
			{
				LPDPMSG_DESTROYPLAYERORGROUP lpDestroyPlayer	= (LPDPMSG_DESTROYPLAYERORGROUP)lpMsg;
				OnRemoveConnection( lpDestroyPlayer->dpId );
				break;
			}
	}

#ifdef __ALL_PROCESS_SERIALIZE041005
	prj.m_AddRemoveLock.Leave( theLineFile );	// lock1 
#endif
}

void CDPSrvr::UserMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID idFrom )
{
    if (!lpMsg || dwMsgSize < sizeof(DPID) + sizeof(DWORD)) return;

#ifdef __INFOCRITSECT_DEBUG__
	static	CThreadDesc	td( "CDPSrvr" );
#endif	// __INFOCRITSECT_DEBUG__

#ifdef __DEADLOCK__
	ADDERRORSEQ( 13, 0 );
#endif	// __DEADLOCK__

	ADDERRORTICK( 3, false );
#ifdef __ALL_PROCESS_SERIALIZE041005
	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1 
#endif
#ifdef __DEADLOCK__
	ADDERRORSEQ( 13, -1 );
#endif	// __DEADLOCK__

#ifdef __EH
	DWORD dwHdr;
	try
	{
#endif	// __EH
	LPBYTE lpBuffer		= (LPBYTE)lpMsg + sizeof(DPID);
	u_long uBufSize		= dwMsgSize - sizeof(DPID);

	CAr ar( lpBuffer, uBufSize );
	GETTYPE( ar )

#ifdef __EH
	dwHdr	= dw;
#endif	// __EH
#ifdef __DEADLOCK__
	CDPSrvr::m_dwCurrHdr	= dw;
	ADDERRORSEQ( 13, dw );
	ADDERRORSEQ( 10, dw );
#endif	// __DEADLOCK__

	void ( theClass::*pfn )( theParameters )	=	GetHandler( dw );

	if( pfn ) {
		( this->*( pfn ) )( ar, idFrom, *(UNALIGNED LPDPID)lpMsg, lpBuffer, uBufSize );
	}
	else {
	}

#ifdef __DEADLOCK__
	CDPSrvr::m_dwCurrHdr	= 0;
	ADDERRORSEQ( 13, -2 );
#endif	// __DEADLOCK__

#ifdef __EH
	}
	catch( ... )
	{
		WriteError( "%s %d, dw = %x", __FILE__, __LINE__, dwHdr );
		exit( 0 );
	}
#endif	// __EH

#ifdef __ALL_PROCESS_SERIALIZE041005
	prj.m_AddRemoveLock.Leave( theLineFile );	// lock1 
#endif
#ifdef __DEADLOCK__
	ADDERRORSEQ( 13, -3 );
#endif	// __DEADLOCK__

	ADDERRORTICK( 3, true );
}

void CDPSrvr::OnAddConnection( DPID dpid )
{
	Add( dpid );
	g_UserMng.AddCache( dpid );
}

void CDPSrvr::OnRemoveConnection( DPID dpid )
{
	Remove( dpid  );
	prj.m_AddRemoveLock.Enter( theLineFile );	//
	g_UserMng.RemoveCache( dpid );	//	CUserMng::DestroyPlayer()	// SAFE_DELETE( pUser )
	prj.m_AddRemoveLock.Leave( theLineFile );
}
/*
void CDPSrvr::SendControl( DPID dpidCache, DPID dpidUser )
{
	BEFORESENDSOLE( ar, PACKETTYPE_CONTROL, dpidUser );
	ar << CCtrl::m_nPrjsCtrlID;	// Id
	SEND( ar, this, dpidCache );
}
*/

#ifdef __MSVR
void CDPSrvr::SendReplace( CMover* pMover, u_long uIdofMulti, DWORD dwWorldID, D3DXVECTOR3 & vPos, DPID dpid )
#else	// __MSVR
void CDPSrvr::SendReplace( CMover* pMover, DWORD dwWorldID, D3DXVECTOR3 & vPos, DPID dpid )
#endif	// __MSVR
{
	if( pMover->IsPlayer() )
	{
		CUser* pUser	= (CUser*)pMover;
		BEFORESENDSOLE( ar, PACKETTYPE_REPLACE, pUser->m_dpidUser );
		ar << dwWorldID;
		ar << vPos;
#ifdef __MSVR
		ar << uIdofMulti;
#endif	// __MSVR
		ar << pUser->GetIndex();
        ar << (BYTE)(pUser->m_hasPendingGMCommand?1:0);
        if (pUser->m_hasPendingGMCommand) GMCommand::Write(ar,pUser->m_pendingGMCommand);
		ar << pUser->m_playAccount;
		pUser->m_playTaskBar.Serialize( ar );	// 2003/10/07
		pUser->m_Messenger.Serialize( ar );
		ar.WriteString( pUser->m_szPartyName );
		ar.WriteString( pUser->m_szBankPass );
		CObj::LockMethod( METHOD_NONE, __LINE__, __FILE__ );
		pUser->Serialize( ar );
		CObj::UnlockMethod( __LINE__, __FILE__ );
		SEND( ar, this, pUser->m_dpidCache );
	}
	else
	{
		BEFORESENDSOLE( ar, PACKETTYPE_REPLACE, 0xFFFFFFFF );
		ar << dwWorldID;
		ar << vPos;
#ifdef __MSVR
		ar << uIdofMulti;
#endif	// __MSVR
		ar << pMover->GetIndex();
		CObj::LockMethod( METHOD_NONE, __LINE__, __FILE__  );
		pMover->Serialize( ar );
		CObj::UnlockMethod( __LINE__, __FILE__ );
		SEND( ar, this, dpid );
	}
}

void CDPSrvr::OnAddUser( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE, u_long )
{
static	\
TCHAR lpszAccount[MAX_ACCOUNT], lpszpw[MAX_PLAYER];

    DWORD dwAuthKey,commandRevision; u_long idPlayer; BYTE nSlot;
    __int64 commandSession; char address[16];
    ar >> dwAuthKey >> idPlayer >> nSlot;
    ar.ReadString(lpszAccount,sizeof(lpszAccount));
    ar.ReadString(lpszpw,sizeof(lpszpw));
    ar.ReadString(address,sizeof(address));
    ar >> commandSession >> commandRevision;
    if (ar.IsOverrun() || ar.GetRemaining()!=0 || commandSession<=0 || !commandRevision) return;
	CUser* pUser;
	if( ( pUser = g_UserMng.AddUser( dpidCache, dpidUser ) ) )
	{
#ifdef __BUGFIX_ROLLBACK1207
		prj.m_AddRemoveLock.Enter( theLineFile );
		CUser* ptr	= (CUser*)prj.GetUserByID( idPlayer );
		if( ptr )
		{
			WriteLog( "PACKETTYPE_JOIN//an ocular spectrum %d", idPlayer );
			QueryDestroyPlayer( ptr->m_dpidCache, ptr->m_dpidUser, ptr->m_dwAuthKey );
			QueryDestroyPlayer( dpidCache, dpidUser, dwAuthKey );
			prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
			return;
		}
		prj.m_AddRemoveLock.Leave( theLineFile );
#endif	// __BUGFIX_ROLLBACK1207
		pUser->m_dwAuthKey	= dwAuthKey;
        lstrcpy(pUser->m_playAccount.lpAddr,address);
        pUser->m_commandSession=commandSession;
        pUser->m_commandRevision=commandRevision;
		// send
		BEFORESENDDUAL( ar1, PACKETTYPE_JOIN, dpidCache, dpidUser );
		ar1 << dwAuthKey;
		ar1.WriteString( lpszAccount );
		ar1.WriteString( lpszpw );
		ar1 << nSlot << idPlayer;
		SEND( ar1, &g_dpDBClient, DPID_SERVERPLAYER );
	}
	else
	{
		WriteLog( "//>>OnAddUser()" );
	}
}


void CDPSrvr::OnRemoveUser( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE, u_long )
{
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( pUser ) 
	{
		pUser->OnTradeRemoveUser();
		prj.m_AddRemoveLock.Enter( theLineFile );	
		g_UserMng.RemoveUser( dpidCache, dpidUser, TRUE );	//	CUserMng::DestroyPlayer() -> SAFE_DELETE( pUser )
		prj.m_AddRemoveLock.Leave( theLineFile );
	}
	else 
	{
		WriteError( "PACKETTYPE_LEAVE//PLAYER NOT FOUND" );
	}
}

void CDPSrvr::OnControl( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE, u_long )
{
/*
	CUser* pUser;
	if( ( pUser = g_UserMng.GetUser( dpidCache, dpidUser ) ) && ( pUser->IsCopy() ) )
	{
		TRACE( "-\n" );
		g_UserMng.RemoveUser2( pUser );
	}
	else
	{
		TRACE( "/\n" );
	}
*/
}

void CDPSrvr::OnMessengerTyping( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE, u_long uBufSize )
{
    if( uBufSize > MAX_NAME + 8 ) return;
    CUser* sender = g_UserMng.GetUser( dpidCache, dpidUser );
    if( !IsValidObj( (CObj*)sender ) ) return;
    char target[MAX_NAME] = {0}; BYTE active = 0;
    ar.ReadString( target, sizeof(target) );
    ar >> active;
    if( ar.IsOverrun() || ar.GetRemaining() != 0 || active > 1 || !target[0] ) return;
    u_long targetId = prj.GetPlayerID( target );
    if( targetId > 0 && targetId != sender->m_idPlayer )
        g_DPCoreClient.SendMessengerTyping( sender->m_idPlayer, targetId, active );
}

void CDPSrvr::OnChat( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
// don't use lock
	static	TCHAR	sChat[1024];

	if( uBufSize > 1031 )	// 4 + 4 + 1024 - 1		= 1031
		return;

	CUser* pUser	=	g_UserMng.GetUser( dpidCache, dpidUser );

	if( IsValidObj( (CObj*)pUser ) ) {
		ar.ReadString( sChat, sizeof( sChat ) );
		if( pUser->m_dwAuthorization >= AUTH_LOGCHATTING )		// 일반유저가 아니면 로그남김 모든 로그남김
		{
			g_dpDBClient.SendLogGamemaChat( pUser, sChat );
		}

		if( sChat[0] == '/'  && ParsingCommand( sChat, (CMover*)pUser ) )
			return;
#ifdef __SE0722
		if( pUser->IsMode( TALK_MODE ) )
			return;
#else // __SE0722
		if( pUser->m_dwMode & DONTALK_MODE )
			return;
#endif // __SE0722
//		DeliverBuffer( (CCtrl*)pUser, lpBuf, uBufSize );
		g_UserMng.AddChat( pUser, sChat );
	}
}

void CDPSrvr::OnDoEquip( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	DWORD nId;
	BYTE f;
	int nPart = 0;
	
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( (CObj*)pUser ) )
	{
		ar >> nId;
#ifdef __XDUALEQUIP
		ar >> nPart;		// 클라에서 더블클릭해서 벗기면 해당파츠번호가 같이 날아온다.
#endif
//		CMclAutoLock	Lock( pUser->m_AccessLock );
		pUser->Lock( theLineFile );	// lock1

		if( pUser->IsDie() )
		{
			pUser->Unlock( theLineFile );	// unlock1
			return;	//
		}
		CItemElem* pItemElem	= pUser->m_Inventory.GetAtId( nId );
		if( pItemElem )
		{
			if( pItemElem->m_nVend != 0 )
			{
				// #
				pUser->Unlock( theLineFile );	// unlock1
				return;
			}
			
			f	= !pUser->m_Inventory.IsEquip( (DWORD)nId );

#ifdef __WORLDSERVER
#ifdef __S0504_FLY
			if( f && pUser->IsItemRedyTime( pItemElem->GetProp(), pItemElem->m_dwObjId, TRUE ) == FALSE )
			{
				pUser->Unlock( theLineFile );	// unlock1
				return;
			}
#endif // __S0504_FLY
#endif // __WORLDSERVER

			if( TRUE == pUser->DoEquip( pItemElem, f, nPart ) )
			{
//				DeliverBuffer( (CCtrl*)pUser, lpBuf, uBufSize );
				g_UserMng.AddDoEquip( (CMover*)pUser, nPart, nId, pItemElem->m_dwItemId, pItemElem->GetAttrOption(), f );
#ifdef __EVE_FLY0621
#ifdef __ITEMNUM1025
				if( ( pItemElem->m_dwItemId == II_RID_RID_BOR_EVEINSHOVER || pItemElem->m_dwItemId == II_RID_RID_BOR_LADOLF ) && !f )
					pUser->RemoveItem( pItemElem->m_dwItemType, pItemElem->m_dwObjId, pItemElem->m_nItemNum );
#else	// __ITEMNUM1025
				if( ( pItemElem->m_dwItemId == II_RID_RID_BOR_EVEINSHOVER || pItemElem->m_dwItemId == II_RID_RID_BOR_LADOLF ) && !f )
					pUser->RemoveItem( pItemElem->m_dwItemType, pItemElem->m_dwObjId, pItemElem->m_nItemNum, FALSE );
#endif	// __ITEMNUM1025
#endif	// __EVE_FLY0621
			}
		}

		pUser->Unlock( theLineFile );	// unlock1
	}
}

void CDPSrvr::OnMoveItem( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize)
{
	BYTE nItemType, nSrcIndex, nDestIndex;

	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( (CObj*)pUser ) )
	{
		ar >> nItemType >> nSrcIndex >> nDestIndex;

		if( nDestIndex >= MAX_INVENTORY )
			return;

		pUser->SwapItem( nItemType, nSrcIndex, nDestIndex );
//		DeliverBuffer( (CCtrl*)pUser, lpBuf, uBufSize );
		pUser->AddMoveItem( nItemType, nSrcIndex, nDestIndex );
	}
}

void CDPSrvr::OnDropItem( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	DWORD dwItemType;
	DWORD dwItemId;
#ifdef __ITEMNUM1025
	short nDropNum;
#else	// __ITEMNUM1025
	BYTE nDropNum;
#endif	// __ITEMNUM1025
	D3DXVECTOR3 vPos;

	ar >> dwItemType >> dwItemId >> nDropNum >> vPos;

	CUser* pUser = g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj(pUser) )
		pUser->DropItem( (DWORD)dwItemType, (DWORD)dwItemId, nDropNum, vPos );
}

void CDPSrvr::OnDropGold( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	DWORD dwGold;
	D3DXVECTOR3 vPos;
	ar >> dwGold >> vPos;

	BOOL bLimit = FALSE;
	if( dwGold > 30000 )	// 3만 페냐 이상은 땅에 떨어뜨릴 수 없습니다. 
	{
		dwGold = 30000;
		bLimit = TRUE;
	}

	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj(pUser) )
	{
		if( pUser->DropGold( dwGold, vPos ) != NULL && bLimit )
			pUser->AddDefinedText( TID_GAME_LIMITMONEY, "" );
	}
}

static BOOL CanBeginTrade(CUser* user, CMover* other)
{
    if (!IsValidObj(user) || !IsValidObj(other) || !other->IsPlayer() ||
        user == other || !user->GetWorld() || other->GetWorld() != user->GetWorld() ||
        user->IsDie() || other->IsDie() || user->m_pTrader || other->m_pTrader ||
        user->m_pVendor || other->m_pVendor || user->m_bBank || other->m_bBank ||
        user->m_bGuildBank || other->m_bGuildBank || user->m_fVending || other->m_fVending)
        return FALSE;
    const D3DXVECTOR3 a = user->GetPos(), b = other->GetPos();
    return FlyffRequestValidation::InRange(a.x, a.y, a.z, b.x, b.y, b.z, 10.0f);
}

void CDPSrvr::OnTrade(CAr& ar, DPID dpidCache, DPID dpidUser, LPBYTE, u_long)
{
    OBJID id;
    ar >> id;
    if (ar.IsOverrun()) return;
    CMclAutoLock lock(prj.m_AddRemoveLock);
    CUser* user = g_UserMng.GetUser(dpidCache, dpidUser);
    CMover* mover = prj.GetMover(id);
    if (!CanBeginTrade(user, mover)) return;
    CUser* other = static_cast<CUser*>(mover);
    if (user->m_idPendingTradeFrom != other->GetId() ||
        !FlyffRequestValidation::Fresh(GetTickCount(), user->m_dwPendingTradeTick, 30000))
    {
        // The existing taskbar shortcut sends TRADE directly: treat it as a
        // request, not consent on behalf of the other player.
        other->m_idPendingTradeFrom = user->GetId();
        other->m_dwPendingTradeTick = GetTickCount();
        other->AddComfirmTrade(user->GetId());
        return;
    }
    user->m_idPendingTradeFrom = other->m_idPendingTradeFrom = NULL_ID;
    user->m_pTrader = other;
    other->m_pTrader = user;
    user->m_bTradeOk = other->m_bTradeOk = FALSE;
    user->m_bTradeOkConfirm = other->m_bTradeOkConfirm = FALSE;
    user->AddTrade(other, user->m_idPlayer);
    other->AddTrade(user, user->m_idPlayer);
}


void CDPSrvr::OnConfirmTrade(CAr& ar, DPID dpidCache, DPID dpidUser, LPBYTE, u_long)
{
    OBJID id;
    ar >> id;
    if (ar.IsOverrun()) return;
    CMclAutoLock lock(prj.m_AddRemoveLock);
    CUser* user = g_UserMng.GetUser(dpidCache, dpidUser);
    CMover* mover = prj.GetMover(id);
    if (!CanBeginTrade(user, mover)) return;
    CUser* other = static_cast<CUser*>(mover);
#ifdef __X0909
    if (other->m_nAtkCnt && other->m_nAtkCnt < SEC1 * 5)
    {
        user->AddDefinedText(TID_GAME_BATTLE_NOTTRADE, "");
        return;
    }
#endif
    other->m_idPendingTradeFrom = user->GetId();
    other->m_dwPendingTradeTick = GetTickCount();
    other->AddComfirmTrade(user->GetId());
#ifdef __XSKILL0806
    CMclAutoLock userLock(user->m_AccessLock);
    user->RemoveInvisible();
#endif
}


void CDPSrvr::OnConfirmTradeCancel(CAr& ar, DPID dpidCache, DPID dpidUser, LPBYTE, u_long)
{
    OBJID id;
    ar >> id;
    if (ar.IsOverrun()) return;
    CMclAutoLock lock(prj.m_AddRemoveLock);
    CUser* user = g_UserMng.GetUser(dpidCache, dpidUser);
    CMover* mover = prj.GetMover(id);
    if (!IsValidObj(user) || !IsValidObj(mover) || !mover->IsPlayer() || user == mover ||
        !user->GetWorld() || mover->GetWorld() != user->GetWorld()) return;
    CUser* other = static_cast<CUser*>(mover);
    const DWORD now = GetTickCount();
    if (user->m_idPendingTradeFrom == other->GetId() &&
        FlyffRequestValidation::Fresh(now, user->m_dwPendingTradeTick, 30000))
        user->m_idPendingTradeFrom = NULL_ID;
    else if (other->m_idPendingTradeFrom == user->GetId() &&
             FlyffRequestValidation::Fresh(now, other->m_dwPendingTradeTick, 30000))
        other->m_idPendingTradeFrom = NULL_ID;
    else return;
    other->AddComfirmTradeCancel(user->GetId());
}




void CDPSrvr::OnTradePut( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	BYTE i, nItemType, nId;
#ifdef __ITEMNUM1025
	short nItemNum;
#else	// __ITEMNUM1025
	BYTE nItemNum;
#endif	// __ITEMNUM1025

	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	CMover* pTrader	= ( pUser ? pUser->m_pTrader : NULL );
	CWorld* pWorld;

	if( IsValidObj( (CObj*)pUser ) && ( pWorld = pUser->GetWorld() ) && 
		IsValidObj( (CObj*)pTrader ) && pTrader->GetWorld() == pWorld && pTrader->m_pTrader == pUser )
	{
        // Recheck after invitation: either participant may have died.
        if (pUser->IsDie() || pTrader->IsDie()) return;

		chASSERT( pUser == pTrader->m_pTrader );

		if( pUser->m_bTradeOk == FALSE && pTrader->m_bTradeOk == FALSE )
		{
			ar >> i >> nItemType >> nId >> nItemNum;
            if (ar.IsOverrun() || nItemNum < 1) return;
			if( i >= MAX_TRADE )	// .masq//: SEC-05
				return;
			CItemBase* pItemBase	= pUser->GetItemId( nItemType, nId );
			if( pItemBase == NULL || pItemBase->m_nTrade > 0 || pUser->m_apTrade[i] != NULL ) {
				//
				return;
			}
			if( ITYPE_ITEM == pItemBase->m_dwItemType &&
				pUser->m_Inventory.IsEquip( pItemBase->m_dwObjId ) ) {
				//
				return;
			}
			
			if( pItemBase->GetProp()->dwItemKind3 == IK3_QUEST )
			{
#ifdef __JAPAN__
				if( pItemBase->GetProp()->dwID != II_SYS_SYS_QUE_REDSOCKS )
					return;
#else //__JAPAN__
				return;
#endif //__JAPAN__
			}

			if( pItemBase->GetProp()->dwItemKind3 == IK3_EVENTMAIN )
				return;

#ifdef __S0701
			if( pItemBase->GetProp()->dwItemKind3 == IK3_CLOAK && ( (CItemElem*)pItemBase )->m_idGuild != 0 )
				return;
#endif // __S0701
			
#ifdef __EVE_FLY0621
			if( pItemBase->m_dwItemId == II_RID_RID_BOR_EVEINSHOVER || pItemBase->m_dwItemId == II_RID_RID_BOR_LADOLF )
			{
				return;
			}
#endif // __EVE_FLY0621
			

			
			if( nItemNum > ( (CItemElem*)pItemBase )->m_nItemNum )
			{
				nItemNum = ( (CItemElem*)pItemBase )->m_nItemNum;
			}
			
			pUser->m_apTrade[i]		= pItemBase;
			pItemBase->m_nTrade		= nItemNum;
			
			pUser->AddTradePut( pUser->GetId(), i, nItemType, nId, nItemNum );
			( (CUser*)pTrader )->AddTradePut( pUser->GetId(), i, nItemType, nId, nItemNum );
		}
		else
		{
			pUser->AddTradePutError();
		}
	}
}

void CDPSrvr::OnTradePull( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	BYTE i;

	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	CMover* pTrader	= ( pUser ? pUser->m_pTrader : NULL );
	CWorld* pWorld;

	if( IsValidObj( (CObj*)pUser ) && ( pWorld = pUser->GetWorld() ) && pUser->m_bTradeOk == FALSE &&
		IsValidObj( (CObj*)pTrader ) && pTrader->GetWorld() == pWorld && pTrader->m_bTradeOk == FALSE && pTrader->m_pTrader == pUser )
	{
        // Recheck after invitation: either participant may have died.
        if (pUser->IsDie() || pTrader->IsDie()) return;

		ar >> i;
            if (ar.IsOverrun()) return;
		if( i >= MAX_TRADE )	// .masq//: SEC-05
			return;

		CItemBase* pItemBase	= pUser->m_apTrade[i];
		if( pItemBase == NULL || pItemBase->m_nTrade == 0 ) {
			//
			return;
		}
//		if( pUser->IsPosAttrDif( pTrader ) ) {
//			//
//			return;
//		}

		pItemBase->m_nTrade		= 0;
		pUser->m_apTrade[i]		= NULL;

		pUser->AddTradePull( pUser->GetId(), i );
		( (CUser*)pUser->m_pTrader )->AddTradePull( pUser->GetId(), i );
	}
}

void CDPSrvr::OnTradePutGold( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	DWORD dwGold;
	ar >> dwGold;
            if (ar.IsOverrun()) return;
	
	int nGold = dwGold;
	if( nGold <= 0 )
		return;

	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	CMover* pTrader	= ( pUser ? pUser->m_pTrader : NULL );
	CWorld* pWorld;

	if( IsValidObj( (CObj*)pUser ) && ( pWorld = pUser->GetWorld() ) && pUser->m_bTradeOk == FALSE &&
		IsValidObj( (CObj*)pTrader ) && pTrader->GetWorld() == pWorld && pTrader->m_bTradeOk == FALSE && pTrader->m_pTrader == pUser )
	{
        // Recheck after invitation: either participant may have died.
        if (pUser->IsDie() || pTrader->IsDie()) return;

		if( nGold > pUser->GetGold() )
			nGold = pUser->GetGold();
		
		pUser->m_dwTradeGold = nGold;

		pUser->AddTradePutGold( pUser->GetId(), nGold );
		( (CUser*)pTrader )->AddTradePutGold( pUser->GetId(), nGold );
	}
}

void CDPSrvr::OnTradeClearGold( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	CMover* pTrader	= ( pUser ? pUser->m_pTrader : NULL );
	CWorld* pWorld;

	if( IsValidObj( (CObj*)pUser ) && ( pWorld = pUser->GetWorld() ) && pUser->m_bTradeOk == FALSE &&
		IsValidObj( (CObj*)pTrader ) && pTrader->GetWorld() == pWorld && pTrader->m_bTradeOk == FALSE && pTrader->m_pTrader == pUser )
	{
        // Recheck after invitation: either participant may have died.
        if (pUser->IsDie() || pTrader->IsDie()) return;

		pUser->m_dwTradeGold	= 0;

		pUser->AddTradeClearGold( pUser->GetId() );
		( (CUser*)pTrader )->AddTradeClearGold( pUser->GetId() );
	}
}

void CDPSrvr::OnTradeCancel( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	CMover* pTrader		= ( pUser ? pUser->m_pTrader : NULL );
	CWorld* pWorld;
	if( IsValidObj( (CObj*)pUser ) && ( pWorld = pUser->GetWorld() ) &&
		IsValidObj( (CObj*)pTrader ) && pTrader->GetWorld() == pWorld && pTrader->m_pTrader == pUser )
	{
		int nMode;
		ar >> nMode;
            if (ar.IsOverrun()) return;
		
		int i = 0;
for( i = 0; i < MAX_TRADE; i++ )
		{
			if( pUser->m_apTrade[i] != NULL )
			{
				pUser->m_apTrade[i]->m_nTrade	= 0;
				pUser->m_apTrade[i]		= NULL;
			}
			if( pTrader->m_apTrade[i] != NULL )
			{
				pTrader->m_apTrade[i]->m_nTrade		= 0;
				pTrader->m_apTrade[i]	= NULL;
			}
		}
		pUser->m_dwTradeGold	= pTrader->m_dwTradeGold	= 0;
		pUser->m_pTrader	= pTrader->m_pTrader	= NULL;
		pUser->m_bTradeOk	= pTrader->m_bTradeOk	= FALSE;
		pUser->m_bTradeOkConfirm	= pTrader->m_bTradeOkConfirm	= FALSE;

//		DeliverBuffer( (CCtrl*)pUser, lpBuf, uBufSize );
		pUser->AddTradeCancel( pUser->GetId(), pUser->m_idPlayer, nMode );
		( (CUser*)pTrader )->AddTradeCancel( pUser->GetId(), pUser->m_idPlayer, nMode );
	}
}

void CDPSrvr::OnTradelastConfrim( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	CMover* pTrader		= ( pUser ? pUser->m_pTrader : NULL );	
	CWorld* pWorld;


	if( IsValidObj( (CObj*)pUser ) && ( pWorld = pUser->GetWorld() ) && pUser->m_bTradeOk == TRUE && 
		IsValidObj( (CObj*)pTrader ) && pTrader->GetWorld() == pWorld && pTrader->m_pTrader == pUser && pTrader->m_bTradeOk == TRUE )
	{
        // Recheck after invitation: either participant may have died.
        if (pUser->IsDie() || pTrader->IsDie()) return;

		BOOL bGoldOK = FALSE;

		int nTraderGold = pTrader->m_dwTradeGold;
		int nUserGold   = pUser->m_dwTradeGold;

		if( nUserGold >= 0 && nTraderGold >= 0 )
		{
			if( pUser->GetGold() >= nUserGold && pTrader->GetGold() >= nTraderGold )
			{
				if( pUser->GetGold() + nTraderGold >= pUser->GetGold() )
				{
					if( pTrader->GetGold() + nUserGold >= pTrader->GetGold() )
					{
						bGoldOK = TRUE;
					}
				}
			}
		}

		
		if( pTrader->m_bTradeOkConfirm == TRUE )	// consent	// 다른 사용자가 먼저 ok를 눌러서 교환이 성립되는 경우
		{
			// pPlayer는 지금 ok를 누른 사용자이고 pTrdaer는 먼저 ok를 누른 사용자이다.	

			// anPlayer[3]은 player가  trader에게 줄 아이템의 슬롯의 개수이다. [0]은 아이템, [1]은 카드, [2]는 큐브이다.
			// anTrader[3]은 trader가 player에게 줄 아이템의 슬롯의 개수이다.	"	"
#ifdef __OPTIMIZEMOVERITEM1203
			int nPlayers	= 0, nTraders	= 0;
#else	// __OPTIMIZEMOVERITEM1203
			int anPlayer[3], anTrader[3];
			memset( anPlayer, 0, sizeof(anPlayer) );	// 0으로 초기화
			memset( anTrader, 0, sizeof(anTrader) );
#endif	// __OPTIMIZEMOVERITEM1203

#ifdef __VERIFYITEMPROP1110
			ItemProp* pItemProp	= NULL;
#endif	// __VERIFYITEMPROP1110
			int i = 0;
for( i = 0; i < MAX_TRADE; i++ )
			{
				if( pUser->m_apTrade[i] )
				{
#ifdef __VERIFYITEMPROP1110
					pItemProp	=pUser->m_apTrade[i]->GetProp();
					if( !pItemProp )
					{
						WriteError( "ITEMPROP//%s//%d", pUser->GetName(), pUser->m_apTrade[i]->m_dwItemId );
						pUser->m_apTrade[i]	= NULL;
					}
					else
#endif	// __VERIFYITEMPROP1110
#ifdef __OPTIMIZEMOVERITEM1203
						nPlayers++;
#else	// __OPTIMIZEMOVERITEM1203
						anPlayer[pUser->m_apTrade[i]->m_dwItemType]++;
#endif	// __OPTIMIZEMOVERITEM1203
				}
				if( pTrader->m_apTrade[i] )
				{
#ifdef __VERIFYITEMPROP1110
					pItemProp	=pTrader->m_apTrade[i]->GetProp();
					if( !pItemProp )
					{
						WriteError( "ITEMPROP//%s//%d", pTrader->GetName(), pTrader->m_apTrade[i]->m_dwItemId );
						pTrader->m_apTrade[i]	= NULL;
					}
					else
#endif	// __VERIFYITEMPROP1110
#ifdef __OPTIMIZEMOVERITEM1203
						nTraders++;
#else	// __OPTIMIZEMOVERITEM1203
						anTrader[pTrader->m_apTrade[i]->m_dwItemType]++;
#endif	// __OPTIMIZEMOVERITEM1203
				}
			}

			// 교환 할 만큼 양쪽의 인벤토리 슬롯이 여유가 있는 지를 검사한다. 모자르면 교환 불가 이므로 원 상태로 복구한다.
			BOOL fSuccess	= TRUE;	// slow,

#ifdef __OPTIMIZEMOVERITEM1203
			if( bGoldOK == FALSE )
				fSuccess	= FALSE;
			else if( ( pTrader->m_Inventory.GetSize() - pTrader->m_Inventory.GetCount() ) < nPlayers )
				fSuccess	= FALSE;
			else if( ( pUser->m_Inventory.GetSize() - pUser->m_Inventory.GetCount() ) < nTraders )
				fSuccess	= FALSE;
#else	// __OPTIMIZEMOVERITEM1203
			if( ( pTrader->m_Inventory.GetSize() - pTrader->m_Inventory.GetCount() < anPlayer[ITYPE_ITEM] ) ||
				( pTrader->m_Card.GetSize() - pTrader->m_Card.GetCount() < anPlayer[ITYPE_CARD] ) ||
				( pTrader->m_Cube.GetSize() - pTrader->m_Cube.GetCount() < anPlayer[ITYPE_CUBE] ) )
			{
				fSuccess	= FALSE;	// 불가
			}
			else if( ( pUser->m_Inventory.GetSize() - pUser->m_Inventory.GetCount() < anTrader[ITYPE_ITEM] ) ||
				( pUser->m_Card.GetSize() - pUser->m_Card.GetCount() < anTrader[ITYPE_CARD] ) ||
				( pUser->m_Cube.GetSize() - pUser->m_Cube.GetCount() < anTrader[ITYPE_CUBE] ) )
			{
				fSuccess	= FALSE;	// 불가
			}
#endif	// __OPTIMIZEMOVERITEM1203
			else
			{
				// 가능
#ifdef __OPTIMIZEMOVERITEM1203
				CItemContainer<CItemElem> u( ITYPE_ITEM, MAX_TRADE );
#else	// __OPTIMIZEMOVERITEM1203
				CItemContainer<CItemElem> u( ITYPE_ITEM, MAX_TRADE );
				CItemContainer<CCardElem> v( ITYPE_CARD, MAX_TRADE );
				CItemContainer<CCubeElem> w( ITYPE_CUBE, MAX_TRADE );
#endif	// __OPTIMIZEMOVERITEM1203
/*
				<트레이드 로그 - 사용자 간>
				pUser->m_szName		= 사용자 1
				pTrader->m_szName	= 사용자 2
				pUser->GetWorld()->GetID()	= 장소
				pItemBase->GetProp()	= 아이템 정보,

	ACTION + 캐릭터1 + 캐릭터2 + 장소 + 시드1 + 시드2 + 잔액1 + 잔액2 +
	아이템개수1 + 아이템개수2 + ( 아이템고유번호 + 아이템이름 + 개수 )1 + .... + ( 아이템고유번호 + 아이템이름 + 개수 )2 + .....

*/
				// 트레이드 로그를 남김
				BEFORESENDDUAL( ar, PACKETTYPE_LOG_ALLITEM, DPID_UNKNOWN, DPID_UNKNOWN );
				ar.WriteString( "T" );
				ar.WriteString( pTrader->GetName() );
				ar.WriteString( pUser->GetName() );
				ar << pUser->GetWorld()->GetID();

				// 돈의 트레이드
				pUser->AddGold( pTrader->m_dwTradeGold, FALSE );
				pUser->AddGold( -pUser->m_dwTradeGold, FALSE );
				pTrader->AddGold( pUser->m_dwTradeGold, FALSE );
				pTrader->AddGold( -pTrader->m_dwTradeGold, FALSE ) ;

				ar << pTrader->m_dwTradeGold << pUser->m_dwTradeGold;
				ar << pTrader->GetGold() << pUser->GetGold();
				
				u_long uSize1	= 0;
				u_long uOffset1	= ar.GetOffset();
				ar << (DWORD)0;
				u_long uSize2	= 0;
				u_long uOffset2	= ar.GetOffset();
				ar << (DWORD)0;

				// 임시로 아이템을 넣을 수 있는 CItemContainer버퍼 u, v, w에 pUser의 트레이드  시 줄 아이템을 넣어 놓고, pUser로 부터 해당 아이템을 제거한다.
				CItemBase* pItemBase;
				int i = 0;
				for( i = 0; i < MAX_TRADE; i++ )
				{
					if( pItemBase = pUser->m_apTrade[i] )
					{
						pUser->m_apTrade[i]		= NULL;
						if( pItemBase->m_dwItemType == ITYPE_ITEM )
						{
							CItemElem* pItemElem = ( CItemElem* )pItemBase;
							if( pItemElem->GetProp()->dwPackMax > 1 )
							{
								int nTradeNum = pItemElem->m_nItemNum - pItemBase->m_nTrade;
								pItemElem->m_nItemNum = (short)pItemBase->m_nTrade;
								u.Add( pItemElem );
								pItemElem->m_nItemNum = (short)nTradeNum;
								pItemElem->m_nTrade	= 0;
								if( nTradeNum == 0 )
									pUser->m_Inventory.RemoveAtId( pItemBase->m_dwObjId );	// 제거
							}
							else
							{
								// !! 아이템은 슬롯의 아이템의 일부 (예: 빵10 중 빵4개만 트레이드)일 수 있으므로 부가 코드가 필요하다. 지금은 통째로만 가능함.
								u.Add( pItemElem );	// 임시 버퍼에 추가
								pUser->m_Inventory.RemoveAtId( pItemBase->m_dwObjId );	// 제거
							}
						}
#					ifndef __OPTIMIZEMOVERITEM1203
						// 카드나 큐브는 개수가 없으므로 아래의 처리만으로 충분하다.
						else if( pItemBase->m_dwItemType == ITYPE_CARD )
						{
							v.Add( (CCardElem*)pItemBase );
							pUser->m_Card.RemoveAtId( pItemBase->m_dwObjId );
						}
						else if( pItemBase->m_dwItemType == ITYPE_CUBE )
						{
							w.Add( (CCubeElem*)pItemBase );
							pUser->m_Cube.RemoveAtId( pItemBase->m_dwObjId );
						}
#					endif	// __OPTIMIZEMOVERITEM1203
					}
				}
				
//				pTrader가 pUser에게 준 아이템들,
				for( i = 0; i < MAX_TRADE; i++ )
				{
					if( pItemBase = pTrader->m_apTrade[i] )
					{
						pTrader->m_apTrade[i]	= NULL;
						if( pItemBase->m_dwItemType == ITYPE_ITEM )
						{
							uSize1++;
							ar << (DWORD)pItemBase->m_dwSerialNumber;
//							ar.WriteString( pItemBase->GetItemText() );
							ar.WriteString( pItemBase->GetProp()->szName );

							CItemElem* pItemElem = ( CItemElem* )pItemBase;
							if( pItemElem->GetProp()->dwPackMax > 1 )
							{
								int nTradeNum = pItemElem->m_nItemNum - pItemBase->m_nTrade;
								pItemElem->m_nItemNum = (short)pItemBase->m_nTrade;
								pUser->m_Inventory.Add( pItemElem );
								pItemElem->m_nItemNum = (short)nTradeNum;

								ar << ( (CItemElem*)pItemBase )->m_nItemNum;
								ar << ( (CItemElem*)pItemBase )->GetAbilityOption();
#ifdef __S0910_NEWITEM_LOG
								ar << int(( (CItemElem*)pItemBase )->m_bItemResist);
								ar << int(( (CItemElem*)pItemBase )->m_nResistAbilityOption);
								ar << int((float)( (CItemElem*)pItemBase )->m_nHitPoint * 100 / (float)( (CItemElem*)pItemBase )->GetProp()->dwEndurance );
#endif // __S0910_NEWITEM_LOG
								
								pItemElem->m_nTrade	= 0;
								if( nTradeNum == 0 )
									pTrader->m_Inventory.RemoveAtId( pItemBase->m_dwObjId );	// 제거
							}
							else
							{
								ar << ( (CItemElem*)pItemBase )->m_nItemNum;
								ar << ( (CItemElem*)pItemBase )->GetAbilityOption();
#ifdef __S0910_NEWITEM_LOG
								ar << int(( (CItemElem*)pItemBase )->m_bItemResist);
								ar << int(( (CItemElem*)pItemBase )->m_nResistAbilityOption);
								ar << int((float)( (CItemElem*)pItemBase )->m_nHitPoint * 100 / (float)( (CItemElem*)pItemBase )->GetProp()->dwEndurance );
#endif // __S0910_NEWITEM_LOG
								
								pUser->m_Inventory.Add( pItemElem );	// pUser에 pTrader가 준 아이템을 추가
								pTrader->m_Inventory.RemoveAtId( pItemBase->m_dwObjId );	// pTrader의 아이템 제거
							}
/*
//							( (CItemElem*)pItemBase )->m_nItemNum	= 개수
							uSize1++;
							ar << (DWORD)0;		// 아이템 고유 번호
							ar.WriteString( pItemBase->GetItemText() );
							ar << ( (CItemElem*)pItemBase )->m_nItemNum;
							// !! 위와 마찬가지로 아이템 개수에 대한 고려가 필요하다. 현재는 통째로만 가능하다.
							pUser->m_Inventory.Add( (CItemElem*)pItemBase );	// pUser에 pTrader가 준 아이템을 추가
							pTrader->m_Inventory.RemoveAtId( pItemBase->m_dwObjId );	// pTrader의 아이템 제거
*/						}
#					ifndef __OPTIMIZEMOVERITEM1203
						// 역시 위와 같이 카드 큐브는 개수가 없으므로 아래의 처리로 충분하다.
						else if( pItemBase->m_dwItemType == ITYPE_CARD )
						{
//							카드, 큐브는 개수가 없다.
							uSize1++;
							ar << (DWORD)0;
//							ar.WriteString( pItemBase->GetItemText() );
							ar.WriteString( pItemBase->GetProp()->szName );
							ar << (short)1;
							ar << (int)0;

#ifdef __S0910_NEWITEM_LOG
							ar << (int)0;
							ar << (int)0;
							ar << (int)0;
#endif // __S0910_NEWITEM_LOG
							pUser->m_Card.Add( (CCardElem*)pItemBase );
							pTrader->m_Card.RemoveAtId( pItemBase->m_dwObjId );
						}
						else if( pItemBase->m_dwItemType == ITYPE_CUBE )
						{
							uSize1++;
							ar << (DWORD)0;
//							ar.WriteString( pItemBase->GetItemText() );
							ar.WriteString( pItemBase->GetProp()->szName );
							ar << (short)1;
							ar << (int)0;
#ifdef __S0910_NEWITEM_LOG
							ar << (int)0;
							ar << (int)0;
							ar << (int)0;
#endif // __S0910_NEWITEM_LOG
							pUser->m_Cube.Add( (CCubeElem*)pItemBase );
							pTrader->m_Cube.RemoveAtId( pItemBase->m_dwObjId );
						}
#					endif	// __OPTIMIZEMOVERITEM1203
					}
				}

				// 여기의 anPlayer의 값은 위에서 구한 anPlayer값과 다를 수 있다. 왜냐하면, u.Add()를 통한 추가는 겹치는 아이템이 있으면 합쳐지기 때문이다.
#			ifdef __OPTIMIZEMOVERITEM1203
				nPlayers	= u.GetCount();
#			else	// __OPTIMIZEMOVERITEM1203
				anPlayer[ITYPE_ITEM]	= u.GetCount();
				anPlayer[ITYPE_CARD]	= v.GetCount();
				anPlayer[ITYPE_CUBE]	= w.GetCount();
#			endif	// __OPTIMIZEMOVERITEM1203

//				pUser가 pTrader에게 준 아이템들,
				// 위에서 개수에 대한 고려가 처리 되었다면, 이하 처리는 특별히 손 볼 필요 없을 듯 하다.
#ifdef __OPTIMIZEMOVERITEM1203
				for( i = 0; i < nPlayers; i++ )
#else	// __OPTIMIZEMOVERITEM1203
				for( i = 0; i < anPlayer[ITYPE_ITEM]; i++ )
#endif	// __OPTIMIZEMOVERITEM1203
				{
					pItemBase	= u.GetAtId( i );
					pTrader->m_Inventory.Add( (CItemElem*)pItemBase );
					uSize2++;
					ar << (DWORD)pItemBase->m_dwSerialNumber;
//					ar.WriteString( pItemBase->GetItemText() );
					ar.WriteString( pItemBase->GetProp()->szName );
					ar << ( (CItemElem*)pItemBase )->m_nItemNum;
					ar << ( (CItemElem*)pItemBase )->GetAbilityOption();
#ifdef __S0910_NEWITEM_LOG
					ar << int(( (CItemElem*)pItemBase )->m_bItemResist);
					ar << int(( (CItemElem*)pItemBase )->m_nResistAbilityOption);
					ar << int((float)( (CItemElem*)pItemBase )->m_nHitPoint * 100 / (float)( (CItemElem*)pItemBase )->GetProp()->dwEndurance );
#endif // __S0910_NEWITEM_LOG
				}

#			ifndef __OPTIMIZEMOVERITEM1203
				for( i = 0; i < anPlayer[ITYPE_CARD]; i++ )
				{
					pItemBase	= v.GetAtId( i );
					pTrader->m_Card.Add( (CCardElem*)pItemBase );
					uSize2++;
					ar << (DWORD)0;
//					if( pItemBase->m_szItemText[0] == '\0' )
						ar.WriteString( pItemBase->GetProp()->szName );
//					else
//						ar.WriteString( pItemBase->m_szItemText );
					ar << (short)1;
					ar << (int)0;
#ifdef __S0910_NEWITEM_LOG
					ar << (int)0;
					ar << (int)0;
					ar << (int)0;
#endif // __S0910_NEWITEM_LOG
				}
				for( i = 0; i < anPlayer[ITYPE_CUBE]; i++ )
				{
					pItemBase	= w.GetAtId( i );
					pTrader->m_Cube.Add( (CCubeElem*)pItemBase );
					uSize2++;
					ar << (DWORD)0;
//					if( pItemBase->m_szItemText[0] == '\0' )
						ar.WriteString( pItemBase->GetProp()->szName );
//					else
//						ar.WriteString( pItemBase->m_szItemText );
					ar << (short)1;
					ar << (int)0;
#ifdef __S0910_NEWITEM_LOG
					ar << (int)0;
					ar << (int)0;
					ar << (int)0;
#endif // __S0910_NEWITEM_LOG
				}
#			endif	// __OPTIMIZEMOVERITEM1203

//				돈 트레이드,
//				pUser->m_dwTradeGold	= pUser가 준 돈,
//				pTrader->m_dwTradeGold	= pTrader가 준돈,

				GETBLOCK( ar, lpBlock, nBlockSize );
				*(UNALIGNED u_long*)( lpBlock + uOffset1 )	= uSize1;
				*(UNALIGNED u_long*)( lpBlock + uOffset2 )	= uSize2;
				
				g_dpDBClient.Send( lpBlock, nBlockSize, DPID_SERVERPLAYER );
				
				pUser->AddTradeConsent();	// !! 클라이언트에 교환 성립 되었음을 알린다. 이를 받은 Neuz의 CDPClient::OnTradeConsent에서도 위에서 언급된 개수에 대한 처리가 있어야 한다.
				( (CUser*)pTrader )->AddTradeConsent();

//				g_DPCoreClient.SendTradeOk( pUser, (CUser*)pTrader );
			}

			if( !fSuccess )		// 인벤토리에 여유가 없어서 실패한 경우 원복 시킨다.
			{
				// cancel
				int i = 0;
for( i = 0; i < MAX_TRADE; i++ )
				{
					// !! 이곳에서 주의할 것은 아마도 개수에 대한 처리를 위해 pUser->m_apTrade[i]->m_????(트레이드중인 개수를 나타내는 변수)도 같이 0(초기화) 해주어야 한다는 것이다.
					if( pUser->m_apTrade[i] != NULL )
					{
						pUser->m_apTrade[i]->m_nTrade	= 0;
						pUser->m_apTrade[i]		= NULL;
					}
					if( pTrader->m_apTrade[i] != NULL )
					{
						pTrader->m_apTrade[i]->m_nTrade		= 0;
						pTrader->m_apTrade[i]	= NULL;
					}
				}
				
//				g_DPCoreClient.SendTradeCancel( pUser );

				pUser->AddTradeCancel( NULL_ID, pUser->m_idPlayer );	// !! 교환이 취소 되었음을 클라이언트에 알리고 이를 받는 CDPClient::OnTradeCancel()에서도 위와 같이 트레이드 중인 아이템 개수도 초기화 해야 한다.
				( (CUser*)pTrader )->AddTradeCancel( NULL_ID, pUser->m_idPlayer );
			}

			pUser->m_dwTradeGold	= pTrader->m_dwTradeGold	= 0;	// 트레이드 중인 돈 초기화
			pUser->m_pTrader	= pTrader->m_pTrader	= NULL;		// 트레이드 상대에 대한 초기화
			pUser->m_bTradeOkConfirm =  pTrader->m_bTradeOkConfirm = pUser->m_bTradeOk	= pTrader->m_bTradeOk	= FALSE;
		}
		else	// Ok	// 내가 먼저 ok 버튼을 누른 경우
		{
			pUser->m_bTradeOkConfirm	= TRUE;		// 내가 ok를 눌렀음을 표시
			pUser->AddTradelastConfirmOk( pUser->GetId() );	// 클라에 전송해 ok를 눌렀음을 표시하게 한다.
			( (CUser*)pTrader )->AddTradelastConfirmOk( pUser->GetId() );	// 클라에 전송해 ok를 눌렀음을 표시하게 한다.
		}	}		
}

// 사용자가 ok 버튼을 눌렀을 때
void CDPSrvr::OnTradeOk( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	CMover* pTrader		= ( pUser ? pUser->m_pTrader : NULL );
	CWorld* pWorld;
	if( IsValidObj( (CObj*)pUser ) && ( pWorld = pUser->GetWorld() ) && pUser->m_bTradeOk == FALSE &&
		IsValidObj( (CObj*)pTrader ) && pTrader->GetWorld() == pWorld && pTrader->m_pTrader == pUser )
	{
        // Recheck after invitation: either participant may have died.
        if (pUser->IsDie() || pTrader->IsDie()) return;

//		if( pUser->IsPosAttrDif( pTrader ) ) {
//			//
//			return;
//		}
		if( pTrader->m_bTradeOk == TRUE )	// consent	// 다른 사용자가 먼저 ok를 눌러서 교환이 성립되는 경우
		{
			pUser->m_bTradeOk = TRUE;
			( (CUser*)pUser )->AddTradelastConfirm();
			( (CUser*)pTrader )->AddTradelastConfirm();
		}
		else	// Ok	// 내가 먼저 ok 버튼을 누른 경우
		{
			pUser->m_bTradeOk	= TRUE;		// 내가 ok를 눌렀음을 표시
			pUser->AddTradeOk( pUser->GetId() );	// 클라에 전송해 ok를 눌렀음을 표시하게 한다.
			( (CUser*)pTrader )->AddTradeOk( pUser->GetId() );	// 클라에 전송해 ok를 눌렀음을 표시하게 한다.
		}
	}
}

void CDPSrvr::OnReplace( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE, u_long )
{
#ifdef __DEADLOCK__
//	WriteError( "PACKETTYPE_REPLACE" );
#endif	// __DEADLOCK__

    DWORD commandAuth=0,commandRevision=0; __int64 commandSession=0;
    if (dpidUser!=DPID_UNKNOWN)
    {
        ar >> commandAuth >> commandSession >> commandRevision;
        if (ar.IsOverrun() || commandSession<=0 || !commandRevision) return;
    }
	D3DXVECTOR3 vPos;
	DWORD dwWorldID, dwIndex;
	ar >> dwWorldID;
	ar >> vPos;
#ifdef __MSVR
	u_long uIdofMulti;
	ar >> uIdofMulti;
    if (ar.IsOverrun()) return;
	chASSERT( uIdofMulti == g_uIdofMulti );
#endif	// __MSVR
	ar >> dwIndex;
    if (ar.IsOverrun()) return;
    BYTE hasGMCommand=0; GMCommand::Context gmContext;
    if (dpidUser!=DPID_UNKNOWN)
    {
        ar >> hasGMCommand;
        if (ar.IsOverrun() || hasGMCommand>1 ||
            (hasGMCommand && !GMCommand::Read(ar,gmContext,TRUE))) return;
        if (hasGMCommand)
        {
            if (gmContext.kind!=GMCommand::SUMMON && gmContext.kind!=GMCommand::TELEPORT) return;
            BOOL selfMove=gmContext.kind==GMCommand::TELEPORT;
            DWORD auth=selfMove?gmContext.operatorAuth:gmContext.subjectAuth;
            __int64 session=selfMove?gmContext.operatorSession:gmContext.subjectSession;
            if (auth!=commandAuth || session!=commandSession) return;
        }
    }

	if( dpidUser != DPID_UNKNOWN )	// pc
	{
		if( g_UserMng.AddUser( dpidCache, dpidUser ) )
		{
//			CMclAutoLock	Lock( prj.m_AddRemoveLock );
			prj.m_AddRemoveLock.Enter( theLineFile );	// lock1

//			CMclAutoLock	Lock2( g_UserMng.m_AddRemoveLock );		// 2003/11/29
			CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
			pUser->SetIndex( D3DDEVICE, dwIndex, FALSE );
			ar >> pUser->m_playAccount;
			pUser->m_playTaskBar.Serialize( ar );	// 2003/10/07
			pUser->m_Messenger.Serialize( ar );
			ar.ReadString( pUser->m_szPartyName, sizeof( pUser->m_szPartyName ) );
			ar.ReadString( pUser->m_szBankPass, sizeof( pUser->m_szBankPass ) );
			CObj::LockMethod( METHOD_NONE, __LINE__, __FILE__  );
			pUser->Serialize( ar );
			CObj::UnlockMethod( __LINE__, __FILE__ );
            pUser->m_dwAuthKey=commandAuth;
            pUser->m_commandSession=commandSession;
            pUser->m_commandRevision=commandRevision;
            pUser->m_hasPendingGMCommand=hasGMCommand!=0;
            if (hasGMCommand) pUser->m_pendingGMCommand=gmContext;
			pUser->SetId( NULL_ID );
			pUser->SetPos( vPos );
//			pUser->m_pActMover->UpdateState();
			pUser->RedoEquip( FALSE );
			if( g_UserMng.AddPlayer( pUser, dwWorldID ) == FALSE )
			{
#ifdef __DEADLOCK__
//				WriteError( "PACKETTYPE_REPLACE\\2" );
#endif	// __DEADLOCK__
			}
			prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
		}
		else
		{
#ifdef __DEADLOCK__
//				WriteError( "PACKETTYPE_REPLACE\\1" );
#endif	// __DEADLOCK__
		}
	}
	else
	{
		CMover* pMover	= (CMover*)CreateObj( D3DDEVICE, OT_MOVER, dwIndex, FALSE );
		chASSERT( pMover );

		CObj::LockMethod( METHOD_NONE, __LINE__, __FILE__  );
		pMover->Serialize( ar );
		CObj::UnlockMethod( __LINE__, __FILE__ );
		pMover->SetId( NULL_ID );
		pMover->SetPos( vPos );
//		pMover->m_pActMover->UpdateState();
		if( g_WorldMng.AddObj( (CObj*)pMover, dwWorldID, TRUE ) == FALSE ) {
			ASSERT( 0 );
		}
	}
}
void CDPSrvr::OnScriptDialogReq( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	static TCHAR lpKey[256];
	OBJID objid;
	int nGlobal1, nGlobal2, nGlobal3, nGlobal4;

	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( (CObj*)pUser ) )
	{
		ar >> objid;
		ar.ReadString( lpKey, sizeof( lpKey ) );

		ar >> nGlobal1 >> nGlobal2 >> nGlobal3 >> nGlobal4;
		prj.m_AddRemoveLock.Enter( theLineFile );	// lock1 

		CMover* pMover	= prj.GetMover( objid );
		if( IsValidObj( pMover ) )
		{
			pMover->Lock( theLineFile );			// lock2
			if( pMover->m_pNpcProperty &&
				pMover->m_pNpcProperty->IsDialogLoaded() )
			{
				if( lstrlen( lpKey ) == 0 )
					lstrcpy( lpKey, _T( "#init" ) );
				if( nGlobal3 == 0 )	
					nGlobal3 = (int)pMover->GetId();
				if( nGlobal4 == 0 )	
					nGlobal4	= (int)pUser->GetId();
				//pMover->m_pDialog->Run( lpKey, NULL, nGlobal1, (int)pMover->GetId(), (int)pUser->GetId() );
				//pMover->m_pNpcProperty->SetQuest( nGlobal2 );
				pUser->m_dwCurQuest = nGlobal2;
				pMover->m_pNpcProperty->RunDialog( lpKey, NULL, nGlobal1, (int)pMover->GetId(), (int)pUser->GetId(), nGlobal2 );
#ifdef __V050322_CACHEQUEST
				// 퀘스트 조건 대화에 맞는 키일 경우는 대화 성공 플렉을 세팅하고 퀘스트 정보를 클라이언트에 보내준다.
				int i = 0;
for( i = 0; i < pUser->m_nQuestSize; i++ )
				{
					LPQUEST lpQuest = &pUser->m_aQuest[ i ];
					QuestProp* pQuestProp = pUser->m_aQuest[ i ].GetProp();
					if( pQuestProp )
					{
						if( strcmp( pQuestProp->m_szEndCondDlgCharKey, pMover->m_szCharacterKey ) == 0 )
						{
							if( strcmp( pQuestProp->m_szEndCondDlgAddKey, lpKey ) == 0 )
							{
								lpQuest->m_bDialog = TRUE;
								pUser->AddSetQuest( lpQuest );
								break;
							}
						}
					}
				}
#endif
			}
			pMover->Unlock( theLineFile );			// unlock2
		}

		prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
	}
}

void CDPSrvr::OnRevival( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
#ifdef	__S050524_SM_ITEM
	CWorld* pWorld;
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( TRUE == IsValidObj( (CObj*)pUser ) && ( pWorld = pUser->GetWorld() ) )
	{
		if( pUser->m_pActMover->IsDie() == FALSE )		// 혹시나 연속으로 두번들어오는 일이 있는것 같아 박아둠.
			return;
		
		pUser->Lock( theLineFile );	// lock1
		CItemElem* pItemElem = pUser->m_Inventory.GetAtItemId( II_SYS_SYS_SCR_RESURRECTION );
		if( pItemElem != NULL )
		{
			pUser->m_nDead = PROCESS_COUNT * 5;		// 죽은 후 5초간은 무적
			float fRate = pUser->SubDieDecExp();		// 죽어서 부활하면 겸치 깎임,.
			pUser->m_pActMover->ClearState();
			
			pUser->SetHitPoint( (int)(pUser->GetMaxHitPoint() * fRate) );	// hp 회복
			
			int nVal	= (int)(pUser->GetMaxManaPoint() * fRate);			// mp 회복
			if( pUser->GetManaPoint() < nVal )
				pUser->SetManaPoint( nVal );
			
			nVal	= (int)(pUser->GetMaxFatiguePoint() * fRate);			// fp 회복
			if( pUser->GetFatiguePoint() < nVal )
				pUser->SetFatiguePoint( nVal );

			g_UserMng.AddHdr( pUser, SNAPSHOTTYPE_REVIVAL );
	#ifdef __MSVR
			pUser->Replace( g_uIdofMulti, pWorld->GetID(), pUser->GetPos() );
	#else	// __MSVR
			pUser->Replace( pWorld->GetID(), pUser->GetPos() );
	#endif	// __MSVR
			ItemProp* pItemProp = pItemElem->GetProp();
			if( pItemProp && pItemProp->dwSfxObj3 != -1 )
				g_UserMng.AddCreateSfxObj((CMover *)pUser, pItemElem->GetProp()->dwSfxObj3, pUser->GetPos().x, pUser->GetPos().y, pUser->GetPos().z);
			
			// 상용화 아이템 사용 로그 삽입
#ifdef __CHARGEDITEM0728
			g_dpDBClient.SendLogSMItemUse( "1", pUser, pItemElem, pItemProp );
#endif // __CHARGEDITEM0728

			pUser->RemoveItem( (BYTE)pItemElem->m_dwItemType, (BYTE)pItemElem->m_dwObjId, 1 );
		}
		else
		{
			Error( "Error CMover::OnRevival Not Inventory RevivalItem" );
		}
		pUser->Unlock( theLineFile );	// unlock1
	}
#endif // __S050524_SM_ITEM
}

void CDPSrvr::OnRevivalLodestar( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CWorld* pWorld;
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( TRUE == IsValidObj( (CObj*)pUser ) && ( pWorld = pUser->GetWorld() ) )
	{
		if( pUser->m_pActMover->IsDie() == FALSE )		// 혹시나 연속으로 두번들어오는 일이 있는것 같아 박아둠.
		{
			//Message( "RevivalLodeStar : %s 죽지 않았는데 들어옴 Lv=%d Exp=%d", pUser->GetName(), pUser->GetLevel(), pUser->GetExp1() );
			// 이리로 들어오는 경우가 생긴다. 생각엔 이미 한번 여길 들어왔다가 렉 걸린동안 로드스타를 또 누르면 들어오는게 아닌가 싶다.
			return;
		}

		pUser->Lock( theLineFile );	// lock1
		
		g_dpDBClient.SendLogLevelUp( (CMover*)pUser, 9 );	// 로드스타로 부활 로그

		pUser->m_nDead = PROCESS_COUNT * 5;		// 죽은 후 5초간은 무적
		float fRate = pUser->SubDieDecExp();		// 죽어서 부활하면 겸치 깎임,.
		pUser->m_pActMover->ClearState();

		pUser->SetHitPoint( (int)(pUser->GetMaxHitPoint() * fRate) );	// hp 회복
		
		int nVal	= (int)(pUser->GetMaxManaPoint() * fRate);			// mp 회복
		if( pUser->GetManaPoint() < nVal )
			pUser->SetManaPoint( nVal );
		
		nVal	= (int)(pUser->GetMaxFatiguePoint() * fRate);			// fp 회복
		if( pUser->GetFatiguePoint() < nVal )
			pUser->SetFatiguePoint( nVal );

		pUser->Unlock( theLineFile );	// unlock1
		
//		DeliverBuffer( (CCtrl*)pUser, lpBuf, uBufSize );
		g_UserMng.AddHdr( pUser, SNAPSHOTTYPE_REVIVAL_TO_LODESTAR );

//		D3DXVECTOR3 vPos( xRandom( 16 ) + 4351, 100, xRandom( 16 ) + 3068 );		// 1336, 100, 1322
		PRegionElem	pRgnElem	= NULL;
#ifdef __NPP_050308
		if( pUser->IsChaotic() )
			pRgnElem	= g_WorldMng.GetNearRevivalPosChao( pWorld->GetID(), pUser->GetPos() );
		else
#endif // __NPP_050308
		{
			if( pWorld->GetID() != pWorld->m_dwIdWorldRevival && pWorld->m_dwIdWorldRevival != 0 )
				pRgnElem	= g_WorldMng.GetRevivalPos( pWorld->m_dwIdWorldRevival, pWorld->m_szKeyRevival );
			
			if( NULL == pRgnElem )	// Find near revival pos
				pRgnElem	= g_WorldMng.GetNearRevivalPos( pWorld->GetID(), pUser->GetPos() );	
		}
		if( NULL != pRgnElem ) {
#ifdef __MSVR
			pUser->Replace( g_uIdofMulti, pRgnElem->m_dwWorldId, pRgnElem->m_vPos );
#else	// __MSVR
			pUser->Replace( pRgnElem->m_dwWorldId, pRgnElem->m_vPos );
#endif	// __MSVR
		}
		else {
#ifdef __MSVR
			pUser->Replace( g_uIdofMulti, pWorld->GetID(), pUser->GetPos() );
#else	// __MSVR
			pUser->Replace( pWorld->GetID(), pUser->GetPos() );
#endif	// __MSVR
		}
	}
}

void CDPSrvr::OnSetLodelight( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( TRUE == IsValidObj( (CObj*)pUser ) )
	{
		pUser->Lock( theLineFile );	// lock
		pUser->SetMarkingPos();
		pUser->Unlock( theLineFile );	// unlock
//		DeliverBuffer( (CCtrl*)pUser, lpBuf, uBufSize );
		pUser->AddDefinedText( TID_GAME_LODELIGHT, "" );
	}
}

void CDPSrvr::OnIncStatLevel( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );

	if( TRUE == IsValidObj( (CObj*)pUser ) )
	{
		CHAR chID;
		ar >> chID;
		long nValue;
		
		pUser->Lock( theLineFile );	// lock

		switch( chID )
		{
			case 100:	
				pUser->IncStrLevel();
				nValue	= pUser->m_nStr;
				break;
			case 101:
				pUser->IncStaLevel();
				nValue	= pUser->m_nSta;
				break;
			case 102:
				pUser->IncDexLevel();
				nValue	= pUser->m_nDex;
				break;
			case 103:
				pUser->IncIntLevel();
				nValue	= pUser->m_nInt;
				break;
			default:
				pUser->Unlock( theLineFile );	// unlock
				return;			
		}
		pUser->AddSetStatLevel( chID, nValue, pUser->m_nRemainGP );

		pUser->Unlock( theLineFile );	// unlock

		g_dpDBClient.SendLogLevelUp( pUser, 2 );
	}
}

void CDPSrvr::OnIncJobLevel( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( TRUE == IsValidObj( (CObj*)pUser ) )
	{
		CHAR chID;
		ar >> chID;

		pUser->Lock( theLineFile );	// lock
		pUser->IncJobLevel( chID );
		pUser->AddSetJobLevel( chID, pUser->GetJobLevel( chID ), pUser->m_nRemainLP );
		pUser->Unlock( theLineFile );	// unlock

//		DeliverBuffer( pUser, lpBuf, uBufSize );
		g_dpDBClient.SendLogLevelUp( pUser, 3 );	// 잡(직업)레벨 업(로그_레벨업 DB)
	}
}

void CDPSrvr::OnCorrReq( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );		// 어느유저로부터 날아온거냐.
	if( TRUE == IsValidObj( (CObj*)pUser ) )
	{
		OBJID idObj;
		ar >> idObj;

		prj.m_AddRemoveLock.Enter( theLineFile );
		CMover *pMover = prj.GetMover( idObj );	// 선택된 오브젝트의 포인터
		if( IsValidObj(pMover) )
		{
			pUser->AddCorrReq( pMover );	// 요청한 클라에게 선택된 오브젝트의 정보를 보냄.
		}
		prj.m_AddRemoveLock.Leave( theLineFile );
			
//		g_UserMng.AddSetPos( pUser, pUser->GetPos() );
	}
}

void CDPSrvr::OnCreateGuildCloak( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );		// 어느유저로부터 날아온거냐.
	if( TRUE == IsValidObj( (CObj*)pUser ) )
	{
#ifdef __NEWGUILD
		prj.m_AddRemoveLock.Enter( theLineFile );

		// 1. User Lock을 건다.
		pUser->Lock( theLineFile );


		// 2. Guild Lock을 건다. (순서 보장 되어야 함 : 먼저 GuildLock풀고 UserLock 풀어야함)
		g_GuildMng.m_AddRemoveLock.Enter( theLineFile );

		CGuild *pGuild = pUser->GetGuild();
		if( pGuild == NULL )
		{
			g_GuildMng.m_AddRemoveLock.Leave( theLineFile );
			pUser->Unlock( theLineFile );
			prj.m_AddRemoveLock.Leave( theLineFile );
			return;
		}
		
		
		if( pGuild->m_dwLogo == 0 ||							//  로고가 지정되어 있지 않거나
			pGuild->IsMaster( pUser->m_idPlayer ) == FALSE )	// 마스터가 아니거나
		{
			if( pGuild->m_dwLogo == 0 )
			{
				// 로그가 지정되지 않아서 못만듬
				pUser->AddDefinedText( TID_GAME_GUILDSETTINGLOGO, "" );
			}
			else
			{
				// 마스터가 아니므로 만들수가 없음.
				pUser->AddDefinedText( TID_GAME_GUILDONLYMASTERLOGO, "" );
			}
			// 3. 생성 실패므로 모든 Lock을 해제하고 리턴해야 한다. (순서 보장)
			g_GuildMng.m_AddRemoveLock.Leave( theLineFile );
			pUser->Unlock( theLineFile );
			prj.m_AddRemoveLock.Leave( theLineFile );
			return;
		}

		// 길드창고가 망토를 넣을 공간이 충분한지 체크한다. 물론 길드 망토를 길드 창고에 넣을때이다. 아니라면 주석처리 해주세용
		if ( MAX_BANK <= pGuild->m_GuildBank.GetCount() )
		{
			// 3. 생성 실패므로 모든 Lock을 해제하고 리턴해야 한다. (순서 보장)
			g_GuildMng.m_AddRemoveLock.Leave( theLineFile );
			pUser->Unlock( theLineFile );
			prj.m_AddRemoveLock.Leave( theLineFile );
			pUser->AddDefinedText( TID_GAME_GUILDBANKFULL, "" );		// 길드창고가 꽉찼시유~
			return;
		}

		// 인벤토리에 망토를 넣을 공간이 충분한지 체크한다. 물론 길드 망토를 자신의 인벤토리에 넣을 때이다. 아니라면 주석처리 해주세용
		/*
		if ( MAX_BANK <= pUser->m_Inventory.GetCount() )
		{
			// 3. 생성 실패므로 모든 Lock을 해제하고 리턴해야 한다. (순서 보장)
			g_GuildMng.m_AddRemoveLock.Leave( theLineFile );
			pUser->Unlock( theLineFile );
			// 로고가 지정되지 않았습니다. 메시지 보낼것 .
			return;
		}//*/
		

//		if( 길드창고에 돈이 충분하냐? )
		if ( pGuild->m_nGoldGuild >= 10000 )	 // 일단 시간이 없으므로 값으로 넣음 
		{
			pGuild->m_nGoldGuild -= 10000;


			// 길드창고에서 돈 지불하고		- 황치환
			// 길드 망토를 길드창고에 생성시킴.
			// 일단 창고가 없으니 인벤에 생성.
			BYTE nId;
			CItemElem itemElem;
			if( pGuild->m_dwLogo == 999 )	// 커스텀 로고로 설정되어 있을때.
				itemElem.m_dwItemId	= II_ARM_S_CLO_CLO_BLANK;		// 커스텀용 민짜 망토생성.
			else
				itemElem.m_dwItemId	= II_ARM_S_CLO_CLO_SYSCLOAK01 + (pGuild->m_dwLogo - 1);
			itemElem.m_nItemNum		= 1;
			// 길드 아이디를 망토에 박음. 클라에선 숫자를 기반으로 커스텀 망토를 읽는다.
			// 커스텀 망토가 아닌경우는 이번호로 길드이름을 보여준다.
			itemElem.m_idGuild	= pGuild->m_idGuild;			
			
		
			// 이 부분은 인벤토리에 망토 아이템을 추가하는 부분임돠.....
			// 인벤토리에 추가하고 싶으시다면 이 부분의 주석을 해제하여 주십시요...
			/*
			BOOL bRet = pUser->CreateItem( &itemElem, &nId );
			if( bRet == TRUE )
			{
				// 망토가 만들어 졌슴다 메시지 클라로 보낼것 ..
				pUser->AddDefinedText( TID_GAME_GUILDCREATECLOAK, "" );		// 길드창고에 돈이 엄떵!
			}
			//*/

			// 이 부분은 길드 창고에 망토 아이템을 추가하는 부분임돠....

			// a. 요청한 클라에게 길드창고 페냐가 소모되었음을 알린다.
			// b. 현재 같은 서버에 있는 같은 길드원인 클라이언트에게 페냐가 소모되었음을 알린다.
			// c. 다른 멀티서버셋에 있는 같은 길드원인 클라이언트에게 페냐가 소모되었을을 알린다.
#ifdef __SL0722
			DWORD dwSerialNumber	= xRand();
			itemElem.m_dwSerialNumber = dwSerialNumber;
#endif // __SL0722
			pUser->AddPutItemGuildBank( &itemElem );
			pGuild->m_GuildBank.Add( &itemElem );
			g_UserMng.AddPutItemElem( pUser, &itemElem );
			
			
			// 자신의 길드원들의 루프를 돌면서 길드망토를 사서 10000페냐가 소모되었다고 알려준다.
			// 물론 루프에서 요청한 클라이언트에게도 메시지를 함께 보낸다.
			CGuildMember*	pMember;
			CUser*			pUsertmp;
			CGuild*			pGuild = pUser->GetGuild();
			for( map<u_long, CGuildMember*>::iterator i = pGuild->m_mapPMember.begin();
			i != pGuild->m_mapPMember.end(); ++i )
			{
				pMember		= i->second;
				pUsertmp	= (CUser*)prj.GetUserByID( pMember->m_idPlayer );
				if( IsValidObj( pUsertmp ) )
				{
					pUsertmp->AddGetGoldGuildBank( 10000, 2, pMember->m_idPlayer, 1 );	// 2는 업데이트 해야할 클라이게
				}
			}
			
			// 현 멀티셋 서버에는 위 루틴이 모두 10000페냐가 소모됨을 알렸으므로 DPCoreClient로 캐시서버에 요청하여 
			// 모든 멀티셋에 10000페냐가 소모되었다고 알린다. 물론 보내는 이 멀티셋 서버는 이 메시지를 무시해야 한다. ( 무시하게 해놨지만 잘 될런지 -_- )
			g_DPCoreClient.SendGuildMsgControl_Bank_Penya( pUser, 10000, 2, 1 ); 	// 2는 업데이트 해야할 다른 월드서버의 클라이언트
			
#ifdef __SL0722
			UpdateGuildBank(pGuild, GUILD_CLOAK, 0, pUser->m_idPlayer, &itemElem, 10000, 1 ); // 0은 길드 페냐를 업데이트 한다는 것이다.(실은 모든것을 업데이트하지만 -_-)
#else // __SL0722
			UpdateGuildBank(pGuild, GUILD_CLOAK, 0, pUser->m_idPlayer, itemElem.m_dwItemId, 10000 ); // 0은 길드 페냐를 업데이트 한다는 것이다.(실은 모든것을 업데이트하지만 -_-)
#endif // __SL0722
			
			pUser->AddDefinedText( TID_GAME_GUILDCREATECLOAK, "" );
		} 
		else
			pUser->AddDefinedText( TID_GAME_GUILDNEEDGOLD, "" );		// 길드창고에 돈이 엄떵!


		// 망토 생성이 성공하였으므로 모든 Lock을 해제하고 작업을 끝낸다. (순서 보장)
		g_GuildMng.m_AddRemoveLock.Leave( theLineFile );
		pUser->Unlock( theLineFile );
		
		prj.m_AddRemoveLock.Leave( theLineFile );
#endif // NEWGUILD
	}
}

#ifdef __J0309
void CDPSrvr::OnQueryGetDestObj( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( TRUE == IsValidObj( (CObj*)pUser ) )
	{
		OBJID objid;
		ar >> objid;

//		CMclAutoLock	Lock( prj.m_AddRemoveLock );
		prj.m_AddRemoveLock.Enter( theLineFile );	// lock1

		CMover* pMover	= prj.GetMover( objid );
		if( TRUE == IsValidObj( (CObj*)pMover ) )
		{
			if( FALSE == pMover->IsPlayer() )
			{
				if( !pMover->IsEmptyDestObj() )	// if null, nop
					pUser->AddGetDestObj( objid, pMover->GetDestId(), pMover->m_fArrivalRange );
			}
			else
			{
				( (CUser*)pMover )->AddQueryGetDestObj( pUser->GetId() );
			}
		}

		prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
	}
}

void CDPSrvr::OnGetDestObj( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( TRUE == IsValidObj( (CObj*)pUser ) )
	{
		OBJID objid, objidDest;
		ar >> objid >> objidDest;

		if( NULL_ID == objid )
		{
			pUser->Lock( theLineFile );
			pUser->SetDestObj( objidDest );
			pUser->Unlock( theLineFile );
		}
		else
		{
//			CMclAutoLock	Lock( prj.m_AddRemoveLock );
			prj.m_AddRemoveLock.Enter( theLineFile );	// lock1

			CUser* ptr	= prj.GetUser( objid );
			if( TRUE == IsValidObj( (CObj*)ptr ) )
				ptr->AddGetDestObj( pUser->GetId(), objidDest, ptr->m_fArrivalRange );

			prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
		}
	}
}
#endif	// __J0309

void CDPSrvr::OnQueryGetPos( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( TRUE == IsValidObj( (CObj*)pUser ) )
	{
		OBJID objid;
		ar >> objid;

//		CMclAutoLock	Lock( prj.m_AddRemoveLock );
		prj.m_AddRemoveLock.Enter( theLineFile );	// lock1

		CMover* pMover	= prj.GetMover( objid );
		if( TRUE == IsValidObj( (CObj*)pMover ) )
		{
			if( FALSE == pMover->IsPlayer() )
			{
				pMover->Lock( theLineFile );	// lock2
				pUser->AddGetPos( objid, pMover->GetPos(), pMover->GetAngle() );
				pMover->Unlock( theLineFile );	// unlock2
			}
			else
			{
				( (CUser*)pMover )->AddQueryGetPos( pUser->GetId() );
			}
		}

		prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
	}
}

void CDPSrvr::OnGetPos( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( TRUE == IsValidObj( (CObj*)pUser ) )
	{
		D3DXVECTOR3 vPos;
		float fAngle;
		OBJID objid;
		ar >> vPos >> fAngle >> objid;

		if( NULL_ID == objid )
		{
			pUser->Lock( theLineFile );	// lock2
			
			pUser->SetPos( vPos );
			pUser->SetAngle( fAngle );
			
			pUser->m_fWaitQueryGetPos	= FALSE;
			
			if( FALSE == pUser->IsEmptyDestPos() )
				pUser->SetDestPos( pUser->GetDestPos(), pUser->m_bForward, FALSE );

			pUser->Unlock( theLineFile );	// unlock2
		}
		else
		{
//			CMclAutoLock	Lock( prj.m_AddRemoveLock );
			prj.m_AddRemoveLock.Enter( theLineFile );	// lock1

			CUser* ptr	= prj.GetUser( objid );
			if( TRUE == IsValidObj( (CObj*)ptr ) )
				ptr->AddGetPos( pUser->GetId(), vPos, fAngle );

			prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
		}
	}
}

void CDPSrvr::OnAddPartyMemberSkill( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	u_long idLeader, idMember;
	LONG	nLeaderLevel, nMemberLevel;
	LONG	nLeaderJob, nMemberJob;

	DWORD	dwLSex, dwMSex;
	ar >> idLeader >> nLeaderLevel >> nLeaderJob >> dwLSex;
	ar >> idMember >> nMemberLevel >> nMemberJob >> dwMSex;
	
	CMover* pLeader;

	CParty* pParty;
//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
//	CMclAutoLock	Lock2( g_PartyMng.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1
	g_PartyMng.m_AddRemoveLock.Enter( theLineFile );	// lock2
	
	pLeader = prj.GetUserByID( idLeader );
	if( FALSE == IsValidObj( (CObj*)pLeader ) )
	{
		g_PartyMng.m_AddRemoveLock.Leave( theLineFile );	// unlock2
		prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
		return;	//
	}
	
	pParty	= g_PartyMng.GetParty( pLeader->GetPartyId() );
	if( pParty )
	{
		if( pParty->IsLeader( idLeader ) && pParty->m_nKindTroup == 1 )
		{
			ItemProp* pItemProp =  prj.GetPartySkill( ST_SCOUT );
			if( pItemProp )
			{
#ifndef __PARTYDEBUG				
				if( int( pParty->GetLevel() - pItemProp->dwReqDisLV ) >= 0 )
				{
					if( ( pParty->GetPoint() - pItemProp->dwExp) >= 0 )
					{
#endif // __PARTYDEBUG
						g_DPCoreClient.SendAddPartyMemberSkill( idLeader, nLeaderLevel, nLeaderJob, dwLSex, idMember, nMemberLevel, nMemberJob, (BYTE)dwMSex, pItemProp->dwExp );												
#ifndef __PARTYDEBUG
					}
					else
					{
						//포인트가 모자라 스킬을사용할수 없습니다.
					}
				}
				else
				{
					//이 스킬은 배우지를 못했습니다.
				}
#endif // __PARTYDEBUG
			}
		}
		else
		{
			// 단장이 아니거나 순회극단이 아니다.
		}
	}
	else
	{
		// 파티가 이 없따~ 있을수가 없는것
	}

	g_PartyMng.m_AddRemoveLock.Leave( theLineFile );	// unlock2
	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock2
}
void CDPSrvr::OnPartyRequest( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	u_long uLeaderid, uMemberid;
	BOOL bTroup;
	ar >> uLeaderid >> uMemberid;
	ar >> bTroup;

//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1

	CUser* pUser = g_UserMng.GetUserByPlayerID( uMemberid );
	CUser* pLeaderUser = g_UserMng.GetUserByPlayerID( uLeaderid );
					
	if( IsValidObj( (CObj*)pLeaderUser ) && IsValidObj( (CObj*)pUser ) )
	{
#ifdef __XDUELPARTY0531
		if( pLeaderUser->m_nDuel == 2 )
		{
			// 극단 듀얼중엔 초청 못함다.
			pLeaderUser->AddDefinedText( TID_GAME_PPVP_ADDPARTY, "" );
		} else
#endif
		{
			if( 0 < (CMover*)pUser->GetPartyId() )	// 이미 파티가 있을때
			{
				pLeaderUser->AddPartyRequestCancel( uLeaderid, uMemberid, 1 );
			}
			else
			{
#ifdef __X0909
				if( pUser->m_nAtkCnt && pUser->m_nAtkCnt < (SEC1 * 5) )
				{
					pLeaderUser->AddDefinedText( TID_GAME_BATTLE_NOTPARTY, "" );
				} else
#endif // x0909
					pUser->AddPartyRequest( pLeaderUser, pUser, bTroup );
			}
		}
	}
	else
	{
		if( IsValidObj( (CObj*)pLeaderUser ) )
			pLeaderUser->AddPartyRequestCancel( uLeaderid, uMemberid, 4 );
	}

	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
}
void CDPSrvr::OnPartyRequestCancle( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	u_long uLeaderid, uMemberid;
	int nMode;
	ar >> uLeaderid >> uMemberid >> nMode;

//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1

	CUser* pUser = g_UserMng.GetUserByPlayerID( uLeaderid );
	if( IsValidObj( pUser ) )
		pUser->AddPartyRequestCancel( uLeaderid, uMemberid, nMode );

	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
}

void CDPSrvr::OnPartySkillUse( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	u_long uLeaderid;
	int nSkill;
	ar >> uLeaderid >> nSkill;	// uLeaderid	( x )

	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsInvalidObj( pUser ) )		return;
	
	CParty* pParty;
//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
//	CMclAutoLock	Lock2( g_PartyMng.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1
	g_PartyMng.m_AddRemoveLock.Enter( theLineFile );	// lock2
	
	pParty	= g_PartyMng.GetParty( pUser->m_idparty );
	if( pParty )
	{
		if( pParty->IsLeader( pUser->m_idPlayer ) )
			pParty->DoUsePartySkill( pUser->m_idparty, pUser->m_idPlayer, nSkill );
	}
	else
	{
		// not found
	}

	g_PartyMng.m_AddRemoveLock.Leave( theLineFile );	// unlock2
	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
}

void CDPSrvr::OnAddFriendReqest( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	u_long uLeaderid, uMemberid;
	BYTE nLeaderSex;
	ar >> uLeaderid >> uMemberid;
	
//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1

	CUser* pLeader	= g_UserMng.GetUserByPlayerID( uLeaderid );
	CUser* pMember	= g_UserMng.GetUserByPlayerID( uMemberid );
	if( IsValidObj( (CObj*)pMember ) && IsValidObj( (CObj*)pLeader ) )
	{
//		CMclAutoLock	Lock( pLeader->m_AccessLock );
		pLeader->Lock( theLineFile );	// lock2
		if( FALSE == pLeader->m_Messenger.IsFriend( uMemberid ) )
		{
#ifdef __X0909
			if( pMember->m_nAtkCnt && pMember->m_nAtkCnt < (SEC1 * 5) )
			{
				pLeader->AddDefinedText( TID_GAME_BATTLE_NOTFRIEND, "" );
			} else
#endif // x0909
			{
				// 친구등록 할껀지 물어봄
				pMember->AddFriendReqest( uLeaderid, pLeader->m_nJob, (BYTE)pLeader->GetSex(), pLeader->GetName() );
			}
		}
		else
		{
			// 이미 친구로 등록되어 있음
		}
		pLeader->Unlock( theLineFile );	// unlock2
	}

	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
}

void CDPSrvr::OnAddFriendNameReqest( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	// 다른 멀티서버에 있는 캐릭을 추가 시키려면 코어로 보내야 한다.
	// 이름으로 오므로 월드에서 idPlayer로 바꿔서 보냄
	u_long uLeaderid, uMember;
//	char szLeaderName[64] = {0,};
	char szMemberName[64] = {0,};
//	BYTE nLeaderSex;
	ar >> uLeaderid;
//	ar.ReadString(szLeaderName);
	ar.ReadString( szMemberName, sizeof( szMemberName ) );
//	ar >> nLeaderSex;
	
//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1
	
	uMember = prj.GetPlayerID( szMemberName );
	CUser* pLeader	= g_UserMng.GetUserByPlayerID( uLeaderid );	

	if( IsValidObj( (CObj*)pLeader ) )
	{
		if( uMember > 0 )
		{
//			CMclAutoLock	Lock( pLeader->m_AccessLock );
			pLeader->Lock( theLineFile );	// lock2

			if( pLeader->m_Messenger.IsFriend( uMember ) == FALSE )
				g_DPCoreClient.SendAddFriendNameReqest( uLeaderid, pLeader->m_nJob, (BYTE)pLeader->GetSex(), uMember, pLeader->GetName(), szMemberName );
			else
				pLeader->AddFriendError( 1, szMemberName );

			pLeader->Unlock( theLineFile );	// unlock2
		}
		else
		{
			// 이 이름을 가지고 잇는 캐릭은 없음.
			pLeader->AddFriendError( 2, szMemberName );
		}
	}
/*	CUser* pLeader	= g_UserMng.GetUserByPlayerID( uLeaderid );
	CUser* pMember	= g_UserMng.GetUserByPlayerName( szName );;
	if( IsValidObj( (CObj*)pMember ) && IsValidObj( (CObj*)pLeader ) )
	{
		pLeader->Lock();	// lock
		if( FALSE == pLeader->m_Messenger.IsFriend( pMember->m_idPlayer ) )
		{
			pLeader->Unlock();	// unlock
			// 친구등록 할껀지 물어봄
			pMember->AddFriendReqest( uLeaderid, nLeaderSex );
		}
		else
		{
			pLeader->Unlock();	// unlock
			// 이미 친구로 등록되어 있음
		}
	}
*/
	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
}


void CDPSrvr::OnAddFriendCancel( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	u_long uLeaderid, uMemberid;
	ar >> uLeaderid >> uMemberid;

//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1

	CUser* pLeader = g_UserMng.GetUserByPlayerID( uLeaderid );
	if( IsValidObj( (CObj*)pLeader ) )
		pLeader->AddFriendCancel();	// uMemberid

	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
}

void CDPSrvr::OnGetFriendName( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	int nCount = 0;
	FRIEND aFriend[MAX_FRIEND];

	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( (CObj*)pUser ) )
	{
		ar >> nCount;
		
		if( nCount != 0 )
		{
			int i = 0;
for( i = 0 ; i < nCount ; i++ )
			{
				ar >> aFriend[i].dwUserId;
				LPCSTR lpszPlayer	= prj.GetPlayerString( aFriend[i].dwUserId );
				strcpy( aFriend[i].szName, lpszPlayer? lpszPlayer: "" );
			}
			pUser->AddGetFriendName( nCount, aFriend );
		}
	}
	// 여기서 파일이름을 찾아서 다시 보내줌
	// 문제점 어떻게 하면 로그인도 안한 유저의 이름을 알아낼수 있는지와
	// 다시보낼때~ 편하구 빨리 보내야지~
}

void CDPSrvr::OnActionPoint( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( (CObj*)pUser ) )
	{
		int nAP;
		ar >> nAP;
		pUser->m_playTaskBar.m_nActionPoint = nAP;
	}
}
#ifdef __V050322_CACHEQUEST
void CDPSrvr::OnRemoveQuest( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	DWORD dwQuestCancelID;
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( (CObj*)pUser ) )
	{
		ar >> dwQuestCancelID;
		LPQUEST lpQuest = pUser->GetQuest( dwQuestCancelID );
		if( lpQuest )
		{
			
			if( lpQuest->m_nState != QS_END )
			{
				QuestProp* pQuestProp	= prj.m_aPropQuest.GetAt( lpQuest->m_wId );
				if( pQuestProp && pQuestProp->m_bNoRemove == FALSE )
				{
					pUser->RemoveQuest( dwQuestCancelID );
					pUser->AddRemoveQuest( dwQuestCancelID );
					g_dpDBClient.SendLogQuest( pUser, 3, dwQuestCancelID );
					// 시작시 변신을 했으면 퀘스트 삭제시 변신 해제시킨다.
					if( pQuestProp->m_nBeginSetDisguiseMoverIndex )
					{
						pUser->Lock( theLineFile );
						pUser->NoDisguise();
						pUser->Unlock( theLineFile );
						g_UserMng.AddNoDisguise( pUser );
					}
				}
			}
		}
	}
}
#else // __V050322_CACHEQUEST
//{{AFX
#ifdef __S1001_QUESTCANCEL
void CDPSrvr::OnQuestCancel( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	DWORD dwQuestCancelID;
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( (CObj*)pUser ) )
	{
		ar >> dwQuestCancelID;
		LPQUEST lpQuest = pUser->GetQuest( dwQuestCancelID );
		if( lpQuest )
		{
			
			if( lpQuest->m_nState != QS_END )
			{
				QuestProp* pQuestProp	= prj.m_aPropQuest.GetAt( lpQuest->m_wId );
				if( pQuestProp && pQuestProp->m_bNoRemove == FALSE )
				{
					pUser->RemoveQuest( dwQuestCancelID );
					pUser->AddRemoveQuest( dwQuestCancelID );
					g_dpDBClient.SendLogQuest( pUser, 3, dwQuestCancelID );
				}
			}
		}
	}
}
#endif // __S100_QUESTCANCEL
//}}AFX
#endif // __V050322_CACHEQUEST
void CDPSrvr::OnQueryPlayerString( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( (CObj*)pUser ) )
	{
		u_long idPlayer;
		BYTE nQuery;
		ar >> idPlayer >> nQuery;
		LPCSTR lpszPlayer	= prj.GetPlayerString( idPlayer );
		if( lpszPlayer )
		{
			pUser->AddQueryPlayerString( idPlayer, lpszPlayer, nQuery );
		}
	}
}

#ifdef __NEWGUILD
void CDPSrvr::OnGuildInvite( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( (CObj*)pUser ) )
	{
		OBJID objid;
		ar >> objid;

//		CMclAutoLock	Lock( prj.m_AddRemoveLock );
		prj.m_AddRemoveLock.Enter( theLineFile );	// lock1
		
		CUser* pUsertmp	= prj.GetUser( objid );
		if( IsValidObj( (CObj*)pUsertmp ) )
		{
			g_GuildMng.m_AddRemoveLock.Enter( theLineFile );	// lock2
			CGuild* pGuild	= g_GuildMng.GetGuild( pUser->m_idGuild );
			if( pGuild )
			{
//				if( pGuild->IsMaster( pUser->m_idPlayer ) )
				CGuildMember* pMember	= pGuild->GetMember( pUser->m_idPlayer );
				if( !pMember )
				{
					// is not member
					g_GuildMng.m_AddRemoveLock.Leave( theLineFile );
					prj.m_AddRemoveLock.Leave( theLineFile );
					return;
				}
				if( !pGuild->IsCmdCap( pMember->m_nMemberLv, PF_INVITATION ) )
				{
					// have no power
					pUser->AddDefinedText( TID_GAME_GUILDINVAITNOTWARR );
					g_GuildMng.m_AddRemoveLock.Leave( theLineFile );
					prj.m_AddRemoveLock.Leave( theLineFile );
					return;
				}
				
				CGuild* pGuildtmp	= g_GuildMng.GetGuild( pUsertmp->m_idGuild );
				if( pGuildtmp && pGuildtmp->IsMember( pUsertmp->m_idPlayer ) )
				{
					// is already guild member
					pUser->AddDefinedText( TID_GAME_COMACCEPTHAVECOM, "%s", pUsertmp->GetName( TRUE ) );
				}
				else
				{
#ifdef __GUILDWAR
					if( !pGuild->GetWar() )
#endif	// __GUILDWAR
					{
#ifdef __X0909
						if( pUsertmp->m_nAtkCnt && pUsertmp->m_nAtkCnt < (SEC1 * 5) )
						{
							pUser->AddDefinedText( TID_GAME_BATTLE_NOTGUILD, "" );
						} else
#endif // x0909
						{

							pUsertmp->m_idGuild	= 0;
	#ifdef __GUILD0712
							pUsertmp->AddGuildInvite( pGuild->m_idGuild, pUser->m_idPlayer );
	#else	// __GUILD0712
							pUsertmp->AddGuildInvite( pGuild->m_idGuild );
	#endif	// __GUILD0712
							pUser->AddDefinedText( TID_GAME_COMACCEPTKINGPIN, "%s", pUsertmp->GetName( TRUE ) );
						}
					}
#ifdef __GUILDWAR
					else
					{
						pUser->AddDefinedText( TID_GAME_GUILDWARNOMEMBER );
					}
#endif	// __GUILDWAR
				}
			}
			else
			{
				// guild not found
			}

			g_GuildMng.m_AddRemoveLock.Leave( theLineFile );	// unlock2
		}
		else
		{
			// player not found
		}
		prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
	}	
}

void CDPSrvr::OnIgnoreGuildInvite( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( (CObj*)pUser ) )
	{
		u_long idPlayer;
		ar >> idPlayer;
//		CMclAutoLock	Lock( prj.m_AddRemoveLock );
		prj.m_AddRemoveLock.Enter( theLineFile );	// lock1

		CUser* pPlayer	= g_UserMng.GetUserByPlayerID( idPlayer );		// kingpin
		if( IsValidObj( (CObj*)pPlayer ) )
		{
			pPlayer->AddDefinedText( TID_GAME_COMACCEPTDENY, "%s", pUser->GetName( TRUE ) );
		}

		prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
	}
}
/*
void CDPSrvr::OnCreateGuild( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( (CObj*)pUser ) )
	{
		char szGuild[MAX_G_NAME];

		if( uBufSize - sizeof(DWORD) > MAX_SQL_G_NAME )	//
			return;

		ar.ReadString( szGuild, sizeof( szGuild ) );
		g_DPCoreClient.SendCreateGuild( pUser->m_idPlayer, szGuild );
	}
}
*/
// 로고 변경 
void CDPSrvr::OnGuildLogo( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	DWORD dwLogo;
	ar >> dwLogo;

	TRACE("PACKETTYPE_NW_GUILDLOGO logo:%d\n", dwLogo);

	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( pUser ) == FALSE )
		return;

	pUser->Lock( theLineFile );	
	g_DPCoreClient.SendGuildStat( pUser, GUILD_STAT_LOGO, dwLogo );
	pUser->Unlock( theLineFile );
}

// 공헌도 
void CDPSrvr::OnGuildContribution( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	BYTE cbPxpCount, cbItemFlag;
	int nGold;

	cbItemFlag = 0;
	ar >> cbPxpCount >> nGold;
#ifdef __GUILD_CONTRIBUTEITEM
	ar >> cbItemFlag;
#endif

	if( g_eLocal.GetState( ENABLE_GUILD_INVENTORY ) == FALSE )
		return;

	TRACE( "PACKETTYPE_NW_GUILDCONTRIBUTION dwPxpCount:%d nGold:%d\n", cbPxpCount, nGold );

	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( pUser ) == FALSE ) 
		return;

	pUser->Lock( theLineFile );	
	if( cbPxpCount == 1 )
	{
		if( pUser->GetExp2() >= pUser->GetMaxExp2() )
		{
			if( g_DPCoreClient.SendGuildStat( pUser, GUILD_STAT_PXPCOUNT, 1 ) )
				pUser->SetPointParam( DST_PXP, 0 );
		}
	}
	else if( nGold > 0 )
	{
		if( pUser->GetGold() >= nGold ) 
		{
			if( g_DPCoreClient.SendGuildStat( pUser, GUILD_STAT_PENYA, nGold ) )
			{
				//pUser->SetPointParam( DST_GOLD, pUser->GetGold() - nGold );
				pUser->AddGold( -nGold );

				LogItemInfo aLogItem;
				aLogItem.Action = "W";
				aLogItem.SendName = pUser->GetName();
				aLogItem.RecvName = "GUILDBANK";
				aLogItem.WorldId = pUser->GetWorld()->GetID();
				aLogItem.Gold = pUser->GetGold() + nGold;
				aLogItem.Gold2 = pUser->GetGold();
				aLogItem.ItemName = "SEED";
				aLogItem.itemNumber = nGold;
				OnLogItem( aLogItem );
			}
		} else
			pUser->AddDefinedText( TID_GAME_GUILDNOTENGGOLD, "" );	// 인벤에 돈이부족
	}
	else if( cbItemFlag )
	{
		int i = 0;
for( i=0; i< pUser->m_Inventory.GetMax(); ++i )
		{
			CItemElem* pItemElem = pUser->m_Inventory.GetAtId( i );
			if( pItemElem )
			{
				if( pItemElem->GetProp()->dwItemKind3 == IK3_GEM )
				{
					if( pItemElem->m_nItemNum > 0 )
					{
						if( g_DPCoreClient.SendGuildStat( pUser, GUILD_STAT_PXPCOUNT, pItemElem->m_nItemNum ) )
						{
							LogItemInfo aLogItem;
							aLogItem.Action = "V";
							aLogItem.SendName = pUser->GetName();
							aLogItem.RecvName = "GUILDBANK";
							aLogItem.WorldId = pUser->GetWorld()->GetID();
							aLogItem.Gold = pUser->GetGold();
							aLogItem.Gold2 = pUser->GetGold();
							aLogItem.ItemNo = pItemElem->m_dwSerialNumber;
							aLogItem.ItemName = pItemElem->GetProp()->szName;
							aLogItem.itemNumber = pItemElem->m_nItemNum;
							aLogItem.nAbilityOption = pItemElem->GetAbilityOption();
#ifdef __S0910_NEWITEM_LOG
							aLogItem.nItemResist = pItemElem->m_bItemResist;
							aLogItem.nResistAbilityOption = pItemElem->m_nResistAbilityOption;
							aLogItem.Negudo = int((float)pItemElem->m_nHitPoint * 100 / (float)pItemElem->GetProp()->dwEndurance );
#endif // __S0910_NEWITEM_LOG
							OnLogItem( aLogItem );

#ifdef __ITEMNUM1025
							pUser->RemoveItem( ITYPE_ITEM, (BYTE)i, pItemElem->m_nItemNum );
#else	// __ITEMNUM1025
							pUser->RemoveItem( ITYPE_ITEM, (BYTE)i, (BYTE)pItemElem->m_nItemNum, TRUE );
#endif	// __ITEMNUM1025
						}
					}
				}
			}
		}
	}

	pUser->Unlock( theLineFile );	
}

// 공지사항
void CDPSrvr::OnGuildNotice( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	char szNotice[MAX_BYTE_NOTICE];
	ar.ReadString( szNotice, sizeof( szNotice ) );
	szNotice[MAX_BYTE_NOTICE-1] = '\0';

	TRACE("PACKETTYPE_NW_GUILDNOTICE szNotice:%s\n", szNotice );

	if( strlen( szNotice ) == 0 )
		return;

	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( pUser ) == FALSE )
		return;

	pUser->Lock( theLineFile );		
	g_DPCoreClient.SendGuildStat( pUser, GUILD_STAT_NOTICE, (DWORD)szNotice );
	pUser->Unlock( theLineFile );	
}
#endif	// __NEWGUILD

void CDPSrvr::OnDuelRequest( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	u_long uidSrc, uidDst;
	ar >> uidSrc >> uidDst;

//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1

	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	CUser* pDstUser = g_UserMng.GetUserByPlayerID( uidDst );
	if( IsValidObj( pUser ) && IsValidObj( pDstUser ) )
	{
#ifdef __NPP_050308
		if( 0 < pUser->m_idparty && pUser->m_idparty == pDstUser->m_idparty )
		{
			pUser->AddDefinedText( TID_PK_PARTY_LIMIT, "" );	// 같은파티원
			prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
			return;
		}

		if( pUser->IsPVPInspection( pDstUser, 1 ) )
		{
			if( pDstUser->IsMode( PVPCONFIRM_MODE ) )
			{
				pUser->AddDefinedText( TID_PK_MODE_REJECT, "" );	// PVP거절 모드입니다
			}
			else
			{
				pDstUser->AddDuelRequest( uidSrc, uidDst );
			}
		}
#else // __NPP_050308
//{{AFX
#ifdef __GUILDWAR
		if( pUser->m_idWar || pDstUser->m_idWar )	// 전쟁중엔 듀얼 못함.
		{
			if( g_eLocal.GetState( EVE_GUILDWAR ) )
				pUser->AddDefinedText( TID_GAME_GUILDWARERRORDUEL, "" );	// 전쟁중엔 듀얼 못함다.
		} 
		else
#endif // GUILDWAR
		{
			if( pDstUser->m_nDuel == 0 )	// 듀얼중이 아닐때만 신청을 보냄.
			{
#ifndef __NPP_050308
#ifdef __BUGFIX_DUEL050407
				if( pUser->IsFly() || pDstUser->IsFly() )
					pUser->AddText( "비행중이면 듀얼을 할수 없습니다" );
				else
#endif	// __BUGFIX_DUEL050407
#endif	// __NPP_050308
					pDstUser->AddDuelRequest( uidSrc, uidDst );		// 듀얼상대에게 idSrc가 신청한것을 알림.
			}
			else
			{
				pUser->AddDefinedText( TID_GAME_ALREADYDUEL, "" );	// 그넘은 이미 듀얼중
			}
		}
//}}AFX
#endif // __NPP_050308
	}
	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
}

// 듀얼승락을 받음.  두캐릭터에게 시작하라고 보내줘야 함.
void CDPSrvr::OnDuelYes( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	u_long uidSrc, uidDst;
	ar >> uidSrc >> uidDst;

//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1

	CUser* pSrc = g_UserMng.GetUserByPlayerID( uidSrc );
	CUser* pDst = g_UserMng.GetUserByPlayerID( uidDst );
	if( IsValidObj(pSrc) && IsValidObj(pDst) )
	{
#ifdef __NPP_050308
		if( 0 < pSrc->m_idparty && pSrc->m_idparty == pDst->m_idparty )
		{
			pSrc->AddDefinedText( TID_PK_PARTY_LIMIT, "" );	// 같은파티원
			pDst->AddDefinedText( TID_PK_PARTY_LIMIT, "" );	// 같은파티원
			prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
			return;
		}

		if( pSrc->IsPVPInspection( pDst, 1 ) )
		{
			pSrc->m_nDuel = 1;
			pSrc->m_nDuelState = 104;
			pSrc->m_idDuelOther = pDst->GetId();
			pDst->m_nDuel = 1;
			pDst->m_nDuelState = 104;
			pDst->m_idDuelOther = pSrc->GetId();
			pSrc->AddDuelStart( uidDst );	// 서로 상대방에 대한 아이디만 보내주면 된다.
			pDst->AddDuelStart( uidSrc );
			pSrc->m_timerEndDuel.Reset();
			pDst->m_timerEndDuel.Reset();
			pSrc->SetPosChanged( TRUE );
			pDst->SetPosChanged( TRUE );
		}
#else // __NPP_050308
//{{AFX
		if( pSrc->m_nDuel )		// pSrc가 이미 듀얼중이라면
		{
			pDst->AddDefinedText( TID_GAME_ALREADYDUEL, "" );
		} else
		if( pDst->m_nDuel )
		{
			pSrc->AddDefinedText( TID_GAME_ALREADYDUEL, "" );
		}
#ifdef __BUGFIX_DUEL050407
		else if( pSrc->IsFly() || pDst->IsFly() )
		{
			pDst->AddText( "비행중이면 듀얼을 할수 없습니다" );
		}
#endif	// __BUGFIX_DUEL050407
		else
		{
			pSrc->m_nDuel = 1;
			pSrc->m_idDuelOther = pDst->GetId();
			pDst->m_nDuel = 1;
			pDst->m_idDuelOther = pSrc->GetId();
			pSrc->AddDuelStart( uidDst );	// 서로 상대방에 대한 아이디만 보내주면 된다.
			pDst->AddDuelStart( uidSrc );
		}
//}}AFX
#endif // __NPP_050308
	}

	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
}

// pUser가 듀얼 신청을 거부했다. pSrc에게 알려야 한다.
void CDPSrvr::OnDuelNo( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj(pUser) )
	{
		u_long uidSrc, uidDst;
		ar >> uidSrc;
		
//		CMclAutoLock	Lock( prj.m_AddRemoveLock );
		prj.m_AddRemoveLock.Enter( theLineFile );	// lock1

		CUser* pSrc = g_UserMng.GetUserByPlayerID( uidSrc );
		if( IsValidObj(pSrc) )
			pSrc->AddDuelNo( pUser->GetId() );	// pSrc에게 pUser가 거부했다는걸 알림.

		prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
	}
}

// 파티듀얼 ----------------------------------------------------------------
// Src가 Dst에게 한판 붙자고 신청해왔다.
void CDPSrvr::OnDuelPartyRequest( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	u_long uidSrc, uidDst;
	ar >> uidSrc >> uidDst;
	
//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1
	
	CUser* pSrcUser	= g_UserMng.GetUser( dpidCache, dpidUser );	// 신청자 유저.
	CUser* pDstUser	= g_UserMng.GetUserByPlayerID( uidDst );	// 상대 유저
	if( IsValidObj( pDstUser ) && IsValidObj( pSrcUser ) )
	{
#ifdef __NPP_050308
		if( pDstUser->IsMode( PVPCONFIRM_MODE ) )
		{
			pSrcUser->AddDefinedText( TID_PK_MODE_REJECT, "" );	// PVP거절 모드입니다
		}
		else
		{
			if( pSrcUser->IsPVPInspection( pDstUser, 2 ) )
			{
				g_PartyMng.Lock( theLineFile );	// lock2
				CParty* pSrcParty = g_PartyMng.GetParty( pSrcUser->m_idparty );		// 신청자의 파티꺼냄
				if( pSrcParty == NULL || pSrcParty->IsLeader( pSrcUser->m_idPlayer ) == FALSE )
				{
					pSrcUser->AddDefinedText( TID_PK_NO_IPARTYLEADER, "" );	// 파티장이 아닙니다
					g_PartyMng.Unlock( theLineFile );	// unlock2
					prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
					return;
				}
				CParty *pDstParty = g_PartyMng.GetParty( pDstUser->m_idparty );		// 도전받는자의 파티꺼냄.
				if( pDstParty == NULL || pDstParty->IsLeader( pDstUser->m_idPlayer ) == FALSE )
				{
					pSrcUser->AddDefinedText( TID_PK_NO_UPARTYLEADER, "" );		// 상대방이 파티장이 아닙니다
					g_PartyMng.Unlock( theLineFile );	// unlock2
					prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
					return;
				}
				g_PartyMng.Unlock( theLineFile );	// lock2
				pDstUser->AddDuelPartyRequest( uidSrc, uidDst );
			}
		}
#else // __NPP_050308
//{{AFX
#ifdef __GUILDWAR
		if( pSrcUser->m_idWar || pDstUser->m_idWar )	// 전쟁중엔 듀얼 못함.
		{
			if( g_eLocal.GetState( EVE_GUILDWAR ) )
				pSrcUser->AddDefinedText( TID_GAME_GUILDWARERRORDUEL, "" );	// 전쟁중엔 듀얼 못함다.
		} 
		else
#endif // GUILDWAR
			
		if( pSrcUser->m_idparty )
		{
			g_PartyMng.Lock( theLineFile );	// lock2
			CParty* pSrcParty = g_PartyMng.GetParty( pSrcUser->m_idparty );		// 상대의 파티 꺼냄.
			if( !pSrcParty->IsLeader( pSrcUser->m_idPlayer ) )	// 신청자가 극단장 아니면
			{
				pSrcUser->AddDefinedText( TID_PARTY_PVPERROR, "" );	// 당신은 극단장이 아니여.
				g_PartyMng.Unlock( theLineFile );	// unlock2
				prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
				return;
			}
			g_PartyMng.Unlock( theLineFile );	// unlock2
			
			if( pDstUser->m_nDuel == 0 )
			{
				if( pDstUser->m_idparty )	// 일단 상대가 극단이 있는가.
				{
					if( pDstUser->m_idparty != pSrcUser->m_idparty )
					{
						g_PartyMng.Lock( theLineFile );	// lock2
						CParty* pParty = g_PartyMng.GetParty( pDstUser->m_idparty );		// 상대의 파티 꺼냄.
						if( pParty && pParty->IsMember( pDstUser->m_idPlayer ) )
						{
							if( pParty->IsLeader( pDstUser->m_idPlayer ) )	// 상대가 리더인지 확인.
							{
								// 상대에게 보냄.
								pDstUser->AddDuelPartyRequest( uidSrc, uidDst );

							} else
								pSrcUser->AddDefinedText( TID_GAME_NOTPARTYLEADER, "" );	// 그넘은 극단장이 아니여.
						} else
							Error( "CDPSrvr::OnDuelPartyRequest : 파티 읽기 실패 %d %s", pDstUser->m_idparty, pDstUser->GetName() );
						g_PartyMng.Unlock( theLineFile );	// unlock2
					} else
						pSrcUser->AddDefinedText( TID_GAME_SAMEPARTY, "" );	// 그넘은 너랑 같은 파티여.
				} else
					pSrcUser->AddDefinedText( TID_GAME_HAVENOTPARTY, "" );	// 그넘은 파티중이 아니여.
			} else
				pSrcUser->AddDefinedText( TID_GAME_ALREADYDUEL, "" );	// 그넘은 듀얼중이여.
		} else
			pSrcUser->AddDefinedText( TID_GAME_NOPARTY, "" );	// 당신은 파티가 없다.
//}}AFX
#endif // __NPP_050308
	}

	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
}

// 파티듀얼승락을 받음.  모든 양측 파티원들에게 듀얼이 시작됨을 알림.
void CDPSrvr::OnDuelPartyYes( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	u_long uidSrc, uidDst;
	ar >> uidSrc >> uidDst;
	
//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1
	
	CUser* pSrc = g_UserMng.GetUserByPlayerID( uidSrc );	
	CUser* pDst = g_UserMng.GetUserByPlayerID( uidDst );
	if( IsValidObj(pSrc) && IsValidObj(pDst) )
	{
#ifdef __NPP_050308
		if( pSrc->IsPVPInspection( pDst, 2 ) )
		{
			g_PartyMng.Lock( theLineFile );	// lock2
			CParty* pSrcParty = g_PartyMng.GetParty( pSrc->m_idparty );		// 신청자의 파티꺼냄
			if( pSrcParty == NULL || pSrcParty->IsLeader( pSrc->m_idPlayer ) == FALSE )
			{
				Error( "CDPSrvr::OnDuelPartyYes : 신청자 파티 읽기 실패 %d %s", pSrc->m_idparty, pSrc->GetName() );
				g_PartyMng.Unlock( theLineFile );	// unlock2
				prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
				return;
			}
			CParty *pDstParty = g_PartyMng.GetParty( pDst->m_idparty );		// 도전받는자의 파티꺼냄.
			//			if( pDstParty == NULL || pDstParty->IsMember( pDst->m_idPlayer ) == FALSE )
			if( pDstParty == NULL || pDstParty->IsLeader( pDst->m_idPlayer ) == FALSE )
			{
				Error( "CDPSrvr::OnDuelPartyYes : 상대 파티 읽기 실패 %d %s", pDst->m_idparty, pDst->GetName() );
				g_PartyMng.Unlock( theLineFile );	// unlock2
				prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
				return;
			}

			pSrc->m_timerEndDuel.Reset();
			pDst->m_timerEndDuel.Reset();
			pSrc->SetPosChanged( TRUE );	// UpdateRegionAttr
			pDst->SetPosChanged( TRUE );

			g_DPCoreClient.SendSetPartyDuel( pSrcParty->m_uPartyId, pDstParty->m_uPartyId, TRUE );

			pSrcParty->DoDuelPartyStart( pDstParty );		// 상대파티와 결투가 시작됐다는걸 세팅.
			pDstParty->DoDuelPartyStart( pSrcParty );		// 상대파티와 결투가 시작됐다는걸 세팅.
			
			g_PartyMng.Unlock( theLineFile );	// unlock2
		}
#else // __NPP_050308
//{{AFX
		if( pSrc->m_nDuel )		// pSrc가 이미 듀얼중이라면
		{
			pDst->AddDefinedText( TID_GAME_ALREADYDUEL, "" );
		} else
		if( pDst->m_nDuel )
		{
			pSrc->AddDefinedText( TID_GAME_ALREADYDUEL, "" );
		} else
		{
			g_PartyMng.Lock( theLineFile );	// lock2
			CParty* pSrcParty = g_PartyMng.GetParty( pSrc->m_idparty );		// 신청자의 파티꺼냄.
//			if( pSrcParty == NULL || pSrcParty->IsMember( pSrc->m_idPlayer ) == FALSE )
			if( pSrcParty == NULL || pSrcParty->IsLeader( pSrc->m_idPlayer ) == FALSE )
			{
				Error( "CDPSrvr::OnDuelPartyYes : 신청자 파티 읽기 실패 %d %s", pSrc->m_idparty, pSrc->GetName() );
				g_PartyMng.Unlock( theLineFile );	// unlock2
				prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
				return;
			}
#ifdef	__XDUELPARTY0531
			int		i, nSize = pSrcParty->GetSizeofMember();
			CUser	*pMember;
			for( i = 0; i < nSize; i ++ )	
			{
				pMember	= g_UserMng.GetUserByPlayerID( pSrcParty->m_aMember[i].m_uPlayerId );
				if( IsValidObj(pMember) )
				{
					if( pMember->GetLevel() <= 14 )		// 멤버들중 레벨14이하가 있는지 검사.
					{
						pSrc->AddDefinedText( TID_GAME_PPVP_OWNLOWLVPARTY, "" );	// 당신의 극단에 14레벨미만이 있다.
						g_PartyMng.Unlock( theLineFile );	// unlock2
						prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
						return;		// 걍 리턴.
					}
				}
			}

#endif	//__XDUELPARTY0531
			CParty *pDstParty = g_PartyMng.GetParty( pDst->m_idparty );		// 도전받는자의 파티꺼냄.
//			if( pDstParty == NULL || pDstParty->IsMember( pDst->m_idPlayer ) == FALSE )
			if( pDstParty == NULL || pDstParty->IsLeader( pDst->m_idPlayer ) == FALSE )
			{
				Error( "CDPSrvr::OnDuelPartyYes : 상대 파티 읽기 실패 %d %s", pDst->m_idparty, pDst->GetName() );
				g_PartyMng.Unlock( theLineFile );	// unlock2
				prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
				return;
			}
#ifdef	__XDUELPARTY0531
			nSize = pDstParty->GetSizeofMember();
			for( i = 0; i < nSize; i ++ )	
			{
				pMember	= g_UserMng.GetUserByPlayerID( pDstParty->m_aMember[i].m_uPlayerId );
				if( IsValidObj(pMember) )
				{
					if( pMember->GetLevel() <= 14 )		// 상대멤버들중 레벨14이하가 있는지 검사.
					{
						pSrc->AddDefinedText( TID_GAME_PPVP_THERELOWLVPARTY, "" );	// 상대 극단에 14레벨미만이 있다.
						g_PartyMng.Unlock( theLineFile );	// unlock2
						prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
						return;		// 걍 리턴.
					}
				}
			}
			
#endif	//__XDUELPARTY0531
			
			pSrcParty->DoDuelPartyStart( pDstParty );		// 상대파티와 결투가 시작됐다는걸 세팅.
			pDstParty->DoDuelPartyStart( pSrcParty );		// 상대파티와 결투가 시작됐다는걸 세팅.

			g_PartyMng.Unlock( theLineFile );	// unlock2
		}
//}}AFX
#endif // __NPP_050308
	}

	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
}

// pUser가 듀얼 신청을 거부했다. pSrc에게 알려야 한다.
void CDPSrvr::OnDuelPartyNo( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj(pUser) )
	{
		u_long uidSrc, uidDst;
		ar >> uidSrc;
		
//		CMclAutoLock	Lock( prj.m_AddRemoveLock );
		prj.m_AddRemoveLock.Enter( theLineFile );	// lock1
		
		CUser* pSrc = g_UserMng.GetUserByPlayerID( uidSrc );
		if( IsValidObj(pSrc) )
			pSrc->AddDuelPartyNo( pUser->GetId() );		// pSrc에게 pUser가 거부했다는걸 알림.

		prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
	}
}

void CDPSrvr::OnMoverFocus( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj(pUser) )
	{
		u_long uidPlayer;
		ar >> uidPlayer;
		
		//		CMclAutoLock	Lock( prj.m_AddRemoveLock );
		prj.m_AddRemoveLock.Enter( theLineFile );	// lock1
		
		CUser* pFocus = g_UserMng.GetUserByPlayerID( uidPlayer );
		if( IsValidObj(pFocus) )
			pUser->AddMoverFocus( pFocus );
		
		prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
	}
}

void CDPSrvr::OnSkillTaskBar( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( TRUE == IsValidObj( (CObj*)pUser ) )
	{
		int nCount = 0;
		BYTE nIndex;
		ar >> nCount;
		if( ar.IsOverrun() || nCount < 0 || nCount > MAX_SLOT_QUEUE )	// .masq//: SEC-04 bound the loop
			return;
		pUser->Lock( theLineFile );
        CUserTaskBar pending = pUser->m_playTaskBar;	// lock
		int i = 0;
for( i = 0 ; i < nCount ; i++)
		{
			ar >> nIndex;
			if( ar.IsOverrun() || nIndex >= MAX_SLOT_QUEUE )	// .masq//: SEC-04
			{ ar.OnOverrun(NULL, 0); break; }
			ar >> pending.m_aSlotQueue[nIndex].m_dwShortcut >> pending.m_aSlotQueue[nIndex].m_dwId >> pending.m_aSlotQueue[nIndex].m_dwType;
			ar >> pending.m_aSlotQueue[nIndex].m_dwIndex >> pending.m_aSlotQueue[nIndex].m_dwUserId >> pending.m_aSlotQueue[nIndex].m_dwData;
		}
		if (!ar.IsOverrun()) pUser->m_playTaskBar = pending;
        pUser->Unlock( theLineFile );	// unlock
		
//		DeliverBuffer( pUser, lpBuf, uBufSize );
	}
}
void CDPSrvr::OnAddAppletTaskBar( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( TRUE == IsValidObj( (CObj*)pUser ) )
	{
		BYTE nIndex;
		ar >> nIndex;
		if( ar.IsOverrun() || nIndex >= MAX_SLOT_APPLET )	// .masq//: SEC-04
			return;
		pUser->Lock( theLineFile );
        CUserTaskBar pending = pUser->m_playTaskBar;	// lock
		ar >> pending.m_aSlotApplet[nIndex].m_dwShortcut >> pending.m_aSlotApplet[nIndex].m_dwId >> pending.m_aSlotApplet[nIndex].m_dwType;
		ar >> pending.m_aSlotApplet[nIndex].m_dwIndex >> pending.m_aSlotApplet[nIndex].m_dwUserId >> pending.m_aSlotApplet[nIndex].m_dwData;
		if( pending.m_aSlotApplet[nIndex].m_dwShortcut == SHORTCUT_CHAT )
		{
			ar.ReadString( pending.m_aSlotApplet[nIndex].m_szString, sizeof( pending.m_aSlotApplet[nIndex].m_szString ) );
			pending.m_aSlotApplet[nIndex].m_szString[MAX_SHORTCUT_STRING-1] = '\0';
		}
		if (!ar.IsOverrun()) pUser->m_playTaskBar = pending;
        pUser->Unlock( theLineFile );	// unlock

//		DeliverBuffer( pUser, lpBuf, uBufSize );
	}
}
void CDPSrvr::OnRemoveAppletTaskBar( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( TRUE == IsValidObj( (CObj*)pUser ) )
	{
		BYTE nIndex;
		ar >> nIndex;
		if( ar.IsOverrun() || nIndex >= MAX_SLOT_APPLET )	// .masq//: SEC-04
			return;
		pUser->Lock( theLineFile );
        CUserTaskBar pending = pUser->m_playTaskBar;	// lock
		if( pending.m_aSlotApplet[nIndex].m_dwShortcut == SHORTCUT_CHAT )
		{
			memset( pending.m_aSlotApplet[nIndex].m_szString, 0, sizeof( pending.m_aSlotApplet[nIndex].m_szString ) );
		}
		pending.m_aSlotApplet[nIndex].m_dwShortcut = SHORTCUT_NONE;
		if (!ar.IsOverrun()) pUser->m_playTaskBar = pending;
        pUser->Unlock( theLineFile );	// unlock

//		DeliverBuffer( pUser, lpBuf, uBufSize );
	}
}
void CDPSrvr::OnAddItemTaskBar( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( TRUE == IsValidObj( (CObj*)pUser ) )
	{
		BYTE nSlotIndex, nIndex;
		ar >> nSlotIndex >> nIndex;
		if( ar.IsOverrun() || nSlotIndex >= MAX_SLOT_ITEM_COUNT || nIndex >= MAX_SLOT_ITEM )	// .masq//: SEC-04
			return;
		pUser->Lock( theLineFile );
        CUserTaskBar pending = pUser->m_playTaskBar;	// lock
		ar >> pending.m_aSlotItem[nSlotIndex][nIndex].m_dwShortcut >> pending.m_aSlotItem[nSlotIndex][nIndex].m_dwId >> pending.m_aSlotItem[nSlotIndex][nIndex].m_dwType;
		ar >> pending.m_aSlotItem[nSlotIndex][nIndex].m_dwIndex >> pending.m_aSlotItem[nSlotIndex][nIndex].m_dwUserId >> pending.m_aSlotItem[nSlotIndex][nIndex].m_dwData;
		if( pending.m_aSlotItem[nSlotIndex][nIndex].m_dwShortcut == SHORTCUT_CHAT )
		{
			ar.ReadString( pending.m_aSlotItem[nSlotIndex][nIndex].m_szString, sizeof( pending.m_aSlotItem[nSlotIndex][nIndex].m_szString ) );
			pending.m_aSlotItem[nSlotIndex][nIndex].m_szString[MAX_SHORTCUT_STRING-1] = '\0';
		}
		if (!ar.IsOverrun()) pUser->m_playTaskBar = pending;
        pUser->Unlock( theLineFile );	// unlock

//		DeliverBuffer( pUser, lpBuf, uBufSize );
	}
}
void CDPSrvr::OnRemoveItemTaskBar( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( TRUE == IsValidObj( (CObj*)pUser ) )
	{
		BYTE nSlotIndex, nIndex;
		ar >> nSlotIndex >> nIndex;
		if( ar.IsOverrun() || nSlotIndex >= MAX_SLOT_ITEM_COUNT || nIndex >= MAX_SLOT_ITEM )	// .masq//: SEC-04
			return;
		pUser->Lock( theLineFile );
        CUserTaskBar pending = pUser->m_playTaskBar;	// lock
		if( pending.m_aSlotItem[nSlotIndex][nIndex].m_dwShortcut == SHORTCUT_CHAT )
		{
			memset( pending.m_aSlotItem[nSlotIndex][nIndex].m_szString, 0, sizeof( pending.m_aSlotItem[nSlotIndex][nIndex].m_szString ) );
		}
		pending.m_aSlotItem[nSlotIndex][nIndex].m_dwShortcut = SHORTCUT_NONE;
		if (!ar.IsOverrun()) pUser->m_playTaskBar = pending;
        pUser->Unlock( theLineFile );	// unlock

//		DeliverBuffer( pUser, lpBuf, uBufSize );
	}
}


void CDPSrvr::OnPlayerMoved( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
//	TRACE( "OnPlayerMoved()\n" );
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );

	if( IsInvalidObj( pUser ) )
		return;
#ifdef __DEADLOCK__
	if( pUser->GetIndex() == 0 )
	{
		WriteError( "PACKETTYPE_PLAYERMOVED" );
		return;
	}
#endif	// __DEADLOCK__

	if( pUser->m_pActMover->IsDie() )
			return;

	D3DXVECTOR3 v(0, 0, 0), vd(0, 0, 0);
	float f;
	DWORD dwState, dwStateFlag, dwMotion	= 0;
	int nMotionEx	= 0, nLoop;
	DWORD dwMotionOption;
	__int64 nTickCount;

#ifdef __J0520
	VECTOR v1 = {}, v2 = {};
	ar.Read( &v1, sizeof(VECTOR) );
	ar.Read( &v2, sizeof(VECTOR) );
    if (ar.IsOverrun()) return;
	v.x		= (float)v1.x / 100.0f;	v.y		= (float)v1.y / 100.0f;		v.z		= (float)v1.z / 100.0f;
	vd.x	= (float)v2.x / 100.0f;	vd.y	= (float)v2.y / 100.0f;		vd.z	= (float)v2.z / 100.0f;
	short nf;
	ar >> nf;
	f	= (float)nf;
	ar >> dwState >> dwStateFlag;
	short i1, i2;
	ar >> i1 >> i2;
	dwMotion	= (DWORD)i1;	nMotionEx	= (int)i2;
	ar >> nLoop >> dwMotionOption;
	ar >> nTickCount;
    if (ar.IsOverrun()) return;
#else	// __J0520
	ar >> v >> vd >> f;
	ar >> dwState >> dwStateFlag;
	ar >> dwMotion >> nMotionEx;
	ar >> nLoop >> dwMotionOption;
	ar >> nTickCount;
    if (ar.IsOverrun()) return;
#endif	// __J0520
        if (ar.IsOverrun() || !pUser->GetWorld() ||
            !FlyffRequestValidation::Finite(v.x) || !FlyffRequestValidation::Finite(v.y) ||
            !FlyffRequestValidation::Finite(v.z) || !FlyffRequestValidation::Finite(vd.x) ||
            !FlyffRequestValidation::Finite(vd.y) || !FlyffRequestValidation::Finite(vd.z) ||
            !FlyffRequestValidation::Finite(f) || !pUser->GetWorld()->VecInWorld(v)) return;

#ifdef __BUGFIX_BOT0415
	FLOAT d;
	ar >> d;
    if (ar.IsOverrun()) return;
	D3DXVECTOR3 vOut	= pUser->GetPos() - v;
	FLOAT d1	= D3DXVec3LengthSq( &vOut );
	if( fabs( (double)d1-d ) > 100 )
	{
		pUser->ClearDest();
		pUser->ClearDestAngle();
		memset( &pUser->m_CorrAction, 0, sizeof(CORR_ACTION) );
		g_UserMng.AddSetPos( pUser, pUser->GetPos() );
		return;
	}
#endif	// __BUGFIX_BOT0415

	if( pUser->m_pActMover->IsFly() )	return;		// 비행상태인데 일로 들어왔다면 취소시키자.

	int delay	= (int)( (float)g_TickCount.GetOffset( nTickCount ) / 66.6667f );

//	TRACE( "d = %d\n", delay );
	
//	TRACE( "OnPlayerMoved, %f, %f, %f -> %f, %f, %f\n", pUser->GetPos().x, pUser->GetPos().z, pUser->GetPos().y, v.x, v.y, v.z );

	pUser->Lock( theLineFile );	// lock

	if( delay >= MAX_CORR_SIZE_45 ) {
		pUser->ActionForceSet( v, vd, f, dwState, dwStateFlag, dwMotion, nMotionEx, nLoop, dwMotionOption );
	}
	else 	
	{
		if( pUser->m_pActMover->IsStateFlag( OBJSTAF_FLY ) || dwStateFlag & OBJSTAF_FLY ) 
		{
			pUser->ActionForceSet( v, vd, f, dwState, dwStateFlag, dwMotion, nMotionEx, nLoop, dwMotionOption );
		}
		else 
		{
			pUser->m_pActMover->DefaultSet();

			int nRemnant	= (int)( MAX_CORR_SIZE_45 - delay );
			D3DXVECTOR3 d	= v - pUser->GetPos();
			float fLength	= D3DXVec3Length( &d );
			float fSpeed	= ( fLength / (float)nRemnant ) / 4 + 0.020f;
			
//			pUser->SetDestParam( DST_SPEED, 0, (int)( pUser->m_pActMover->IsStateFlag( OBJSTAF_WALK )? fSpeed*4.0f: fSpeed ) * 10000, FALSE );
			pUser->m_fCrrSpd	= pUser->m_pActMover->IsStateFlag( OBJSTAF_WALK )? fSpeed*4.0f: fSpeed;

#ifdef __XUZHU
			if( pUser->m_pActMover->m_fSpeed > 3.0f )
			{
				int a = 0;
			}
#endif	// __XUZHU

			pUser->m_CorrAction.v	= v;
			pUser->m_CorrAction.vd		= vd;
			pUser->m_CorrAction.f	= f;
			pUser->m_CorrAction.dwState	= dwState;
			pUser->m_CorrAction.dwStateFlag	= dwStateFlag;
			pUser->m_CorrAction.dwMotion	= dwMotion;
			pUser->m_CorrAction.nMotionEx	= nMotionEx;
			pUser->m_CorrAction.nLoop	= nLoop;
			pUser->m_CorrAction.dwMotionOption	= dwMotionOption;
			pUser->m_CorrAction.fValid	= TRUE;

			pUser->SetDestPos( v, ( dwState & OBJSTA_MOVE_ALL ) != OBJSTA_BMOVE );
		}
	}

	pUser->Unlock( theLineFile );	// unlock
	// 4
//	DeliverBuffer( pUser, lpBuf, uBufSize );

#ifdef __J0520
	g_UserMng.AddMoverMoved
		( pUser, v1, v2, f, dwState, dwStateFlag, dwMotion,  nMotionEx, nLoop, dwMotionOption, nTickCount );
#else	// __J0520
	g_UserMng.AddMoverMoved
		( pUser, v, vd, f, dwState, dwStateFlag, dwMotion,  nMotionEx, nLoop, dwMotionOption, nTickCount );
#endif	// __J0520
}

void CDPSrvr::OnPlayerBehavior( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	TRACE( "OnPlayerBehavior()\n" );
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );

	if( IsInvalidObj( pUser ) )
		return;
#ifdef __DEADLOCK__
	if( pUser->GetIndex() == 0 )
	{
		WriteError( "PACKETTYPE_PLAYERBEHAVIOR" );
		return;
	}
#endif	// __DEADLOCK__

	if( pUser->m_pActMover->IsDie() )
			return;

	D3DXVECTOR3 v(0, 0, 0), vd(0, 0, 0);
	float f;
	DWORD dwState, dwStateFlag, dwMotion	= 0;
	int nMotionEx	= 0, nLoop;
	DWORD dwMotionOption;
	__int64 nTickCount;

#ifdef __J0520
	VECTOR v1 = {}, v2 = {};
	FVPACK fvp = {};
	ar.Read( &v1, sizeof(VECTOR) );
	ar.Read( &v2, sizeof(VECTOR) );
    if (ar.IsOverrun()) return;
	v.x		= (float)v1.x / 100.0f;	v.y		= (float)v1.y / 100.0f;		v.z		= (float)v1.z / 100.0f;
	vd.x	= (float)v2.x / 100.0f;	vd.y	= (float)v2.y / 100.0f;		vd.z	= (float)v2.z / 100.0f;
	short nf;
	ar >> nf;
	f	= (float)nf;
	ar >> dwState >> dwStateFlag;
	short i1, i2;
	ar >> i1 >> i2;
	dwMotion	= (DWORD)i1;	nMotionEx	= (int)i2;
#else	// __J0520
	ar >> v >> vd >> f;
	ar >> dwState >> dwStateFlag;
	ar >> dwMotion >> nMotionEx;
#endif	// __J0520
        if (ar.IsOverrun() || !pUser->GetWorld() ||
            !FlyffRequestValidation::Finite(v.x) || !FlyffRequestValidation::Finite(v.y) ||
            !FlyffRequestValidation::Finite(v.z) || !FlyffRequestValidation::Finite(vd.x) ||
            !FlyffRequestValidation::Finite(vd.y) || !FlyffRequestValidation::Finite(vd.z) ||
            !FlyffRequestValidation::Finite(f) || !pUser->GetWorld()->VecInWorld(v)) return;

	ar >> nLoop >> dwMotionOption;
	ar >> nTickCount;
    if (ar.IsOverrun()) return;

	if( pUser->m_pActMover->IsFly() )
		return;
	
	int delay	= (int)( (float)g_TickCount.GetOffset( nTickCount ) / 66.6667f );

	TRACE( "d = %d\n", delay );

	pUser->Lock( theLineFile );	// lock

//		if( delay >= MAX_CORR_SIZE_45 ) {
		if( !pUser->IsEmptyDest() && pUser->m_CorrAction.fValid == FALSE ) {
//				D3DXVECTOR3 vTmp	= pUser->GetDestPos();
			pUser->ActionForceSet( v, vd, f, dwState, dwStateFlag, dwMotion, nMotionEx, nLoop, dwMotionOption );
//				pUser->SetDestPos( vTmp );
		}
		else {
			pUser->ActionForceSet( v, vd, f, dwState, dwStateFlag, dwMotion, nMotionEx, nLoop, dwMotionOption );
		}
/*
	}
	else {
		pUser->m_pActMover->DefaultSet();

		pUser->m_CorrAction.v	= v;
		pUser->m_CorrAction.vd		= vd;
		pUser->m_CorrAction.f	= f;
		pUser->m_CorrAction.dwState	= dwState;
		pUser->m_CorrAction.dwStateFlag	= dwStateFlag;
		pUser->m_CorrAction.dwMotion	= dwMotion;
		pUser->m_CorrAction.nMotionEx	= nMotionEx;
		pUser->m_CorrAction.nLoop	= nLoop;
		pUser->m_CorrAction.dwMotionOption	= dwMotionOption;
		pUser->m_CorrAction.fValid	= TRUE;
		pUser->SetDestPos( v );
	}
*/
	pUser->Unlock( theLineFile );	// unlock
	// 4
//	DeliverBuffer( pUser, lpBuf, uBufSize );

#ifdef __J0520
	g_UserMng.AddMoverBehavior
		( pUser, v1, v2, f, dwState, dwStateFlag, dwMotion,  nMotionEx, nLoop, dwMotionOption, nTickCount );
#else	// __J0520
	g_UserMng.AddMoverBehavior
		( pUser, v, vd, f, dwState, dwStateFlag, dwMotion,  nMotionEx, nLoop, dwMotionOption, nTickCount );
#endif	// __J0520
}

void CDPSrvr::OnPlayerMoved2( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
//	TRACE( "OnPlayerMoved2()\n" );
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( TRUE == IsValidObj( (CObj*)pUser ) ) {
#ifdef __DEADLOCK__
		if( pUser->GetIndex() == 0 )
		{
			WriteError( "PACKETTYPE_PLAYERMOVED2" );
			return;
		}
#endif	// __DEADLOCK__

		if( pUser->m_pActMover->IsDie() )
			return;

		D3DXVECTOR3 v(0, 0, 0), vd(0, 0, 0);
		float f, fAngleX, fAccPower, fTurnAngle;
		DWORD dwState, dwStateFlag, dwMotion	= 0;
		int nMotionEx	= 0, nLoop;
		DWORD dwMotionOption;
		__int64 nTickCount;
		BYTE nFrame;

#ifdef __J0520
		VECTOR v1 = {}, v2 = {};
		FVPACK fvp = {};
		ar.Read( &v1, sizeof(VECTOR) );
		ar.Read( &v2, sizeof(VECTOR) );
    if (ar.IsOverrun()) return;
		v.x		= (float)v1.x / 100.0f;	v.y		= (float)v1.y / 100.0f;		v.z		= (float)v1.z / 100.0f;
		vd.x	= (float)v2.x / 100.0f;	vd.y	= (float)v2.y / 100.0f;		vd.z	= (float)v2.z / 100.0f;
		ar.Read( &fvp, sizeof(FVPACK) );
        if (ar.IsOverrun()) return;
		f	= (float)fvp.f;		fAngleX		= (float)fvp.fAngleX;	fAccPower	= (float)fvp.fAccPower / 100.0f;	fTurnAngle	= (float)fvp.fTurnAngle / 1000000.0f;
		ar >> dwState >> dwStateFlag;
		short i1, i2;
		ar >> i1 >> i2;
		dwMotion	= (DWORD)i1;	nMotionEx	= (int)i2;
#else	// __J0520
		ar >> v >> vd >> f >> fAngleX >> fAccPower >> fTurnAngle;
		ar >> dwState >> dwStateFlag;
		ar >> dwMotion >> nMotionEx;
#endif	// __J0520
        if (ar.IsOverrun() || !pUser->GetWorld() ||
            !FlyffRequestValidation::Finite(v.x) || !FlyffRequestValidation::Finite(v.y) ||
            !FlyffRequestValidation::Finite(v.z) || !FlyffRequestValidation::Finite(vd.x) ||
            !FlyffRequestValidation::Finite(vd.y) || !FlyffRequestValidation::Finite(vd.z) ||
            !FlyffRequestValidation::Finite(f) || !pUser->GetWorld()->VecInWorld(v)) return;

		ar >> nLoop >> dwMotionOption;
		ar >> nTickCount;
    if (ar.IsOverrun()) return;
		ar >> nFrame;
        if (ar.IsOverrun()) return;
#ifdef __BUGFIX_BOT0415
		FLOAT d;
		ar >> d;
    if (ar.IsOverrun()) return;
		D3DXVECTOR3 vOut	= pUser->GetPos() - v;
		FLOAT d1	= D3DXVec3LengthSq( &vOut );
		if( fabs( (double)d1-d ) > 100 )
		{
			pUser->ClearDest();
			pUser->ClearDestAngle();
			memset( &pUser->m_CorrAction, 0, sizeof(CORR_ACTION) );
			g_UserMng.AddSetPos( pUser, pUser->GetPos() );
			return;
		}
#endif	// __BUGFIX_BOT0415

		int delay	= (int)( (float)g_TickCount.GetOffset( nTickCount ) / 66.6667f );

		if( pUser->m_pActMover->IsFly() )
		{
			pUser->Lock( theLineFile );	// lock
			// 1
			// 2
			// 3
	//		pUser->ActionForceSet2( v, vd, f, fAngleX, fAccPower, fTurnAngle, dwState, dwStateFlag, dwMotion, nMotionEx, nLoop, dwMotionOption );
//			if( false/*nTickCount < 0*/ ) {
			if( delay >= nFrame ) {
				pUser->ActionForceSet2( v, vd, f, fAngleX, fAccPower, fTurnAngle, dwState, dwStateFlag, dwMotion, nMotionEx, nLoop, dwMotionOption );
			}
			else {
				pUser->m_pActMover->DefaultSet();

				pUser->m_CorrAction.v	= v;
				pUser->m_CorrAction.vd		= vd;
				pUser->m_CorrAction.f	= f;
				pUser->m_CorrAction.dwState	= dwState;
				pUser->m_CorrAction.dwStateFlag	= dwStateFlag;
				pUser->m_CorrAction.dwMotion	= dwMotion;
				pUser->m_CorrAction.nMotionEx	= nMotionEx;
				pUser->m_CorrAction.nLoop	= nLoop;
				pUser->m_CorrAction.dwMotionOption	= dwMotionOption;
				pUser->m_CorrAction.fAngleX	= fAngleX;
				pUser->m_CorrAction.fAccPower	= fAccPower;
				pUser->m_CorrAction.fTurnAngle	= fTurnAngle;
				pUser->m_CorrAction.fValid	= TRUE;

				int nRemnant	= (int)nFrame - delay;
				pUser->m_uRemnantCorrFrm	= nRemnant;
				pUser->SetDestPos( v );
			}

			pUser->Unlock( theLineFile );	// unlock
			// 4
//			DeliverBuffer( pUser, lpBuf, uBufSize );

#ifdef __J0520
			g_UserMng.AddMoverMoved2
				( pUser, v1, v2, fvp, dwState, dwStateFlag, dwMotion,  nMotionEx, nLoop, dwMotionOption, nTickCount, nFrame );
#else	// __J0520
			g_UserMng.AddMoverMoved2
				( pUser, v, vd, f, fAngleX, fAccPower, fTurnAngle, dwState, dwStateFlag, dwMotion,  nMotionEx, nLoop, dwMotionOption, nTickCount, nFrame );
#endif	// __J0520
		} 
	}
}

void CDPSrvr::OnPlayerBehavior2( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( TRUE == IsValidObj( (CObj*)pUser ) )
	{
#ifdef __DEADLOCK__
		if( pUser->GetIndex() == 0 )
		{
			WriteError( "PACKETTYPE_PLAYERBEHAVIOR2" );
			return;
		}
#endif	// __DEADLOCK__

		if( pUser->m_pActMover->IsDie() )
			return;

		D3DXVECTOR3 v(0, 0, 0), vd(0, 0, 0);
		float f, fAngleX, fAccPower, fTurnAngle;
		DWORD dwState, dwStateFlag, dwMotion;
		int nMotionEx, nLoop;
		DWORD dwMotionOption;
		__int64 nTickCount;

		ar >> v >> vd >> f >> fAngleX >> fAccPower >> fTurnAngle;
		ar >> dwState >> dwStateFlag;
		ar >> dwMotion >> nMotionEx;
		ar >> nLoop >> dwMotionOption;
		ar >> nTickCount;
        if (ar.IsOverrun() || !pUser->GetWorld() ||
            !FlyffRequestValidation::Finite(v.x) || !FlyffRequestValidation::Finite(v.y) ||
            !FlyffRequestValidation::Finite(v.z) || !FlyffRequestValidation::Finite(vd.x) ||
            !FlyffRequestValidation::Finite(vd.y) || !FlyffRequestValidation::Finite(vd.z) ||
            !FlyffRequestValidation::Finite(f) || !pUser->GetWorld()->VecInWorld(v)) return;

    if (ar.IsOverrun()) return;
#ifdef _DEBUG
		if( dwStateFlag & OBJSTAF_ACC )	
		{
			int a = 0;
		}
#endif

		if( pUser->m_pActMover->IsFly() == FALSE )	return;	// 비행상태가 아닌데 이리로 들어왔다면 취소.

		pUser->Lock( theLineFile );	// lock
		// 1
		// 2
		// 3
		pUser->ActionForceSet2( v, vd, f, fAngleX, fAccPower, fTurnAngle, dwState, dwStateFlag, dwMotion, nMotionEx, nLoop, dwMotionOption );
		pUser->Unlock( theLineFile );	// unlock
		// 4
//		DeliverBuffer( pUser, lpBuf, uBufSize );
		g_UserMng.AddMoverBehavior2
			( pUser, v, vd, f, fAngleX, fAccPower, fTurnAngle, dwState, dwStateFlag, dwMotion,  nMotionEx, nLoop, dwMotionOption, nTickCount );
	}
}

// 클라로부터 올라온 각도를 세팅.
// 보통 비행중 사용.
void CDPSrvr::OnPlayerAngle( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );

	if( IsValidObj( pUser ) )
	{
#ifdef __DEADLOCK__
		if( pUser->GetIndex() == 0 )
		{
			WriteError( "PACKETTYPE_PLAYERANGLE" );
			return;
		}
#endif	// __DEADLOCK__
#ifdef __J0518
		D3DXVECTOR3 v, vd;
		float f, fAngleX, fAccPower, fTurnAngle;
		__int64 nTickCount;

 #ifdef __J0520
		VECTOR v1, v2;
		FVPACK fvp;
		ar.Read( &v1, sizeof(VECTOR) );
		ar.Read( &v2, sizeof(VECTOR) );
		v.x		= (float)v1.x / 100.0f;	v.y		= (float)v1.y / 100.0f;		v.z		= (float)v1.z / 100.0f;
		vd.x	= (float)v2.x / 100.0f;	vd.y	= (float)v2.y / 100.0f;		vd.z	= (float)v2.z / 100.0f;
		ar.Read( &fvp, sizeof(FVPACK) );
		f	= (float)fvp.f;		fAngleX		= (float)fvp.fAngleX;	fAccPower	= (float)fvp.fAccPower / 100.0f;	fTurnAngle	= (float)fvp.fTurnAngle / 1000000.0f;
 #else	// __J0520
		ar >> v >> vd >> f >> fAngleX >> fAccPower >> fTurnAngle;
 #endif	// __J0520
		ar >> nTickCount;

#ifdef __BUGFIX_BOT0415
		FLOAT d;
		ar >> d;
		D3DXVECTOR3 vOut	= pUser->GetPos() - v;
		FLOAT d1	= D3DXVec3LengthSq( &vOut );
		if( fabs( (double)d1-d ) > 100 )
		{
			pUser->ClearDest();
			pUser->ClearDestAngle();
			memset( &pUser->m_CorrAction, 0, sizeof(CORR_ACTION) );
			g_UserMng.AddSetPos( pUser, pUser->GetPos() );
			return;
		}
#endif	// __BUGFIX_BOT0415

		int delay	= (int)( (float)g_TickCount.GetOffset( nTickCount ) / 66.6667f );

		if( pUser->m_pActMover->IsFly() )
		{
			pUser->Lock( theLineFile );	// lock
			if( delay >= MAX_CORR_SIZE_150 )
			{
				pUser->HalfForceSet( v, vd, f, fAngleX, fAccPower, fTurnAngle );
			}
			else
			{
				pUser->m_pActMover->DefaultSet();

				pUser->m_CorrAction.v	= v;
				pUser->m_CorrAction.vd		= vd;
				pUser->m_CorrAction.f	= f;
				pUser->m_CorrAction.fAngleX	= fAngleX;
				pUser->m_CorrAction.fAccPower	= fAccPower;
				pUser->m_CorrAction.fTurnAngle	= fTurnAngle;
				pUser->m_CorrAction.fValid	= TRUE;
				pUser->m_CorrAction.fHalf	= TRUE;
				
				int nRemnant	= MAX_CORR_SIZE_150 - delay;
				pUser->m_uRemnantCorrFrm	= nRemnant;
				pUser->SetDestPos( v );
			}
			pUser->Unlock( theLineFile );	// unlock
//			DeliverBuffer( pUser, lpBuf, uBufSize );

 #ifdef __J0520
			g_UserMng.AddMoverAngle( pUser, v1, v2, fvp, nTickCount );
 #else	// __J0520
			g_UserMng.AddMoverAngle( pUser, v, vd, f, fAngleX, fAccPower, fTurnAngle, nTickCount );
 #endif	// __J0520
		}
#else	// __J0518
		float f, fAngleX;

		ar >> f >> fAngleX;

		pUser->Lock( theLineFile );	// lock
		pUser->SetAngle( f );
		pUser->SetAngleX( fAngleX );
		pUser->Unlock( theLineFile );	// unlock

		g_UserMng.AddMoverAngle( pUser, f, fAngleX );
#endif	// not __J0518
	}
}

void CDPSrvr::OnPlayerSetDestObj( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( TRUE == IsValidObj( (CObj*)pUser ) )
	{
		OBJID objid;
		float fRange;
		ar >> objid >> fRange;
#ifdef __BUGFIX_BOT0415
		FLOAT d;
		ar >> d;
#endif	// __BUGFIX_BOT0415

		CCtrl* pCtrl;
//		CMclAutoLock	Lock( prj.m_AddRemoveLock );
		prj.m_AddRemoveLock.Enter( theLineFile );	// lock1

		pCtrl	= prj.GetCtrl( objid );
		if( IsValidObj( (CObj*)pCtrl ) )
		{
#ifdef __BUGFIX_BOT0415
			D3DXVECTOR3 vOut	= pUser->GetPos() - pCtrl->GetPos();
			FLOAT d1	= D3DXVec3LengthSq( &vOut );
			if( fabs( (double)d1-d ) > 100 )
			{
				pUser->ClearDest();
				pUser->ClearDestAngle();
				memset( &pUser->m_CorrAction, 0, sizeof(CORR_ACTION) );
				g_UserMng.AddSetPos( pUser, pUser->GetPos() );
				return;
			}
#endif	// __BUGFIX_BOT0415

			pUser->Lock( theLineFile );	// lock2
			pUser->m_pActMover->DefaultSet();
			pUser->BehaviorActionForceSet();
			pUser->SetDestObj( objid, fRange );
			pUser->Unlock( theLineFile );	// unlock2

//			DeliverBuffer( pUser, lpBuf, uBufSize );
			g_UserMng.AddMoverSetDestObj( (CMover*)pUser, objid, fRange );
		}

		prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
	}
}

void CDPSrvr::OnDoUseItem( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( TRUE == IsValidObj( (CObj*)pUser ) )
	{
#ifdef __VERIFY_ITEMCONTAINER1123
		if( !pUser->m_Inventory.m_apItem )
		{
			WriteError( "ITEMCONTAINER//1" );
			return;
		}
#endif	// __VERIFY_ITEMCONTAINER1123
		DWORD dwItemId;
		OBJID objid;
		int		nPart = -1;
		ar >> dwItemId >> objid;
#ifdef __XDUALEQUIP
		ar >> nPart;
#endif
        if (ar.IsOverrun()) return;

//		WORD dwType = LOWORD( dwItemId );
		WORD dwId = HIWORD( dwItemId );
		if( !pUser->m_Inventory.IsEquip( dwId ) )
		{
			if( NULL != pUser->m_pVendor )
			{
				pUser->AddDefinedText( TID_GAME_TRADELIMITUSING, "" );
				return;
			}
			if( NULL != pUser->m_pTrader )
			{
				pUser->AddDefinedText( TID_GAME_TRADELIMITUSING, "" );
				return;
			}
			if( pUser->m_fVending )
			{
				// #
				return;
			}
		}

		CItemElem* pItemElem	= pUser->m_Inventory.GetAtId( dwId );
        if (!pItemElem || pItemElem->m_nItemNum < 1 || pItemElem->m_nTrade > 0 ||
            pItemElem->m_nVend > 0) return;
        const DWORD dwID = pItemElem->m_dwItemId;

		pUser->Lock( theLineFile );	// lock
#ifdef __J0524
        PPACKITEMELEM pack = CPackItem::GetInstance()->Open(dwID);
        if (pack)
        {
            if (pack->nDurationMinutes > 0)
            {
                // This V5 format does not persist generic per-item expiry.
                // Preserve the pack rather than turn trial rewards permanent.
                pUser->AddText("This timed item pack is temporarily unavailable. Your pack has not been used.");
                WriteError("Timed pack unavailable: item=%lu durationMinutes=%d", dwID, pack->nDurationMinutes);
                pUser->Unlock(theLineFile);
                return;
            }
            CItemContainer<CItemElem> before(ITYPE_ITEM, pUser->m_Inventory.m_dwIndexNum,
                pUser->m_Inventory.m_dwItemMax - pUser->m_Inventory.m_dwIndexNum);
            before.Copy(pUser->m_Inventory);
            CItemContainer<CItemElem> trial(ITYPE_ITEM, pUser->m_Inventory.m_dwIndexNum,
                pUser->m_Inventory.m_dwItemMax - pUser->m_Inventory.m_dwIndexNum);
            trial.Copy(before);
            std::vector<CItemElem> rewards(pack->nSize);
            BOOL valid = pack->nSize > 0;
            for (int i = 0; valid && i < pack->nSize; ++i)
            {
                CItemElem& reward = rewards[i];
                reward.m_dwItemId = pack->adwItem[i];
                reward.SetAbilityOption(pack->anAbilityOption[i]);
                reward.m_nItemNum = pack->anNum[i];
                ItemProp* prop = reward.GetProp();
                if (!prop || reward.m_nItemNum < 1) { valid = FALSE; break; }
                reward.m_nHitPoint = prop->dwEndurance;
                reward.m_dwSerialNumber = xRand();
                valid = trial.Add(&reward);
            }
            if (!valid)
            {
                pUser->AddDefinedText(TID_GAME_LACKSPACE, "");
                pUser->Unlock(theLineFile);
                return;
            }
            for (int i = 0; i < pack->nSize; ++i)
            {
                if (!pUser->CreateItem(&rewards[i]))
                {
                    // Preflight used identical inventory state under this lock.
                    // Roll back any unexpected creation failure, then resync.
                    pUser->m_Inventory.Copy(before);
                    pUser->AddSyncItem(pUser);
                    WriteError("Pack creation rolled back: item=%lu", dwID);
                    pUser->Unlock(theLineFile);
                    return;
                }
            }
            pUser->UpdateItem((CHAR)ITYPE_ITEM, pItemElem->m_dwObjId, UI_NUM, pItemElem->m_nItemNum - 1);
            for (int i = 0; i < pack->nSize; ++i)
            {
                CItemElem& reward = rewards[i];
                ItemProp* prop = reward.GetProp();
                pUser->AddDefinedText(TID_GAME_REAPITEM, "\"%s\"", prop->szName);
                PutCreateItemLog(pUser, &reward, "E", "PACK");
                if (prop->dwSfxObj3 != NULL_ID)
                    g_UserMng.AddCreateSfxObj(pUser, prop->dwSfxObj3,
                        pUser->GetPos().x, pUser->GetPos().y, pUser->GetPos().z);
            }
            pUser->Unlock(theLineFile);
            return;
        }
#endif // __J0524

		pUser->DoUseItem( dwItemId, objid, nPart );

#ifdef __GIFTBOX050323
		DWORD dwItem;
		int nNum;
		if( CGiftboxMan::GetInstance()->Open( dwID, &dwItem, &nNum ) )
		{
			CItemElem itemElem;
			itemElem.m_dwItemId	= dwItem;
			itemElem.m_nItemNum	= nNum;
			if( pUser->CreateItem( &itemElem ) )
			{
				pUser->AddDefinedText( TID_GAME_REAPITEM, "\"%s\"", itemElem.GetProp()->szName );						
				LogItemInfo aLogItem;
				aLogItem.Action = "E";
				aLogItem.SendName = pUser->GetName();
				aLogItem.RecvName = "GIFTBOX";
				aLogItem.WorldId = pUser->GetWorld()->GetID();
				aLogItem.Gold = pUser->GetGold();
				aLogItem.Gold2 = 0;
				aLogItem.ItemNo = itemElem.m_dwSerialNumber;
				aLogItem.ItemName = itemElem.GetProp()->szName;
				aLogItem.itemNumber = nNum;
				aLogItem.nAbilityOption = 0;
				aLogItem.Gold_1 = 0;
#ifdef __S0910_NEWITEM_LOG
				aLogItem.nItemResist = itemElem.m_bItemResist;
				aLogItem.nResistAbilityOption = itemElem.m_nResistAbilityOption;
				aLogItem.Negudo = 100;
#endif // __S0910_NEWITEM_LOG
				OnLogItem( aLogItem );
			}
		}
#endif	// __GIFTBOX050323

#ifdef __GIFTBOX0127
		DWORD dwIdx;
		if( dwID == II_SYS_SYS_EVE_FBOX )
		{
#ifdef __TAIWAN__
			int nRand	= xRandom( 1, 1000 );
			if( nRand > 490 )	// 51%
				dwIdx	= II_GEN_FOO_INS_CHOCOLATE;
			else if( nRand > 290 )	// 20%
				dwIdx	= II_CHR_MAG_TRI_HEARTBOMB;
			else if( nRand > 280 )	// 1%
				dwIdx	= II_ARM_S_CLO_SHO_WARMSLEEPER;
			else if( nRand > 270 )	// 1%
				dwIdx	= II_ARM_S_CLO_HAT_MUSHROOM;
			else if( nRand > 260 )	// 1%
				dwIdx	= II_ARM_S_CLO_HAT_STATHAT;
			else if( nRand > 240 )	// 2%
				dwIdx	= II_WEA_SWO_HARTBONG;
			else if( nRand > 235 )	// 0.5%
				dwIdx	= II_ARM_M_CLO_ISHO01SUIT;
			else if( nRand > 225 )	// 1%
				dwIdx	= II_ARM_M_CLO_ISHO01SHOES;
			else if( nRand > 215 )	// 1%
				dwIdx	= II_ARM_F_CLO_CHINA01SUIT;
			else if( nRand > 210 )	// 0.5%
				dwIdx	= II_ARM_F_CLO_CHINA01SHOES;
			else if( nRand > 10 )	// 20%
				dwIdx	= II_SYS_SYS_EVE_WINGS;
			else if( nRand > 5 )	// 0.5%
				dwIdx	= II_WEA_KNU_ISHOFIST;
			else	// 0.5%
				dwIdx	= II_ARM_F_CLO_CHINA01GLOVES;
#else	// __TAIWAN__
			int nRand	= xRandom( 1, 1000 );
			if( nRand > 470 )   // 53%
				dwIdx    = II_GEN_FOO_INS_CHOCOLATE;
			else if( nRand > 130 )         // 34%
				dwIdx    = II_CHR_MAG_TRI_HEARTBOMB;
			else if( nRand > 108 )         // 2.2%
				dwIdx    = II_ARM_S_CLO_SHO_WARMSLEEPER;
			else if( nRand > 86 )         // 2.2%
				dwIdx    = II_ARM_S_CLO_HAT_MUSHROOM;
			else if( nRand > 71 )         // 1.5%
				dwIdx    = II_ARM_S_CLO_HAT_STATHAT;
			else if( nRand > 66 )   // 0.5%
				dwIdx    = II_WEA_SWO_HARTBONG;
			else if( nRand > 56 )         // 1%
				dwIdx    = II_ARM_M_CLO_KOREAN01SUIT;
			else if( nRand > 41 )          // 1.5%
				dwIdx    = II_ARM_M_CLO_KOREAN01SHOES;
			else if( nRand > 31 )          // 1%
				dwIdx    = II_ARM_F_CLO_KOREAN01SUIT;
			else if( nRand > 16 )          // 1.5%
				dwIdx    = II_ARM_F_CLO_KOREAN01SHOES;
			else if( nRand > 6 )          // 1%
				dwIdx    = II_SYS_SYS_EVE_WINGS;
			else if( nRand > 5 )          // 0.1%
				dwIdx    = II_WEA_KNU_ISHOFIST;
			else	// 0.5%
				dwIdx    = II_ARM_F_CLO_KOREAN01HAT;
#endif	// __TAIWAN__
			CItemElem itemElem;
			itemElem.m_dwItemId	= dwIdx;
			itemElem.m_nItemNum	= 1;
			if( pUser->CreateItem( &itemElem ) )
			{
				LogItemInfo aLogItem;
				aLogItem.Action = "E";
				aLogItem.SendName = pUser->GetName();
				aLogItem.RecvName = "GIFTBOX";
				aLogItem.WorldId = pUser->GetWorld()->GetID();
				aLogItem.Gold = pUser->GetGold();
				aLogItem.Gold2 = 0;
				aLogItem.ItemNo = itemElem.m_dwSerialNumber;
				aLogItem.ItemName = itemElem.GetProp()->szName;
				aLogItem.itemNumber = 1;
				aLogItem.nAbilityOption = 0;
				aLogItem.Gold_1 = 0;
	#ifdef __S0910_NEWITEM_LOG
				aLogItem.nItemResist = itemElem.m_bItemResist;
				aLogItem.nResistAbilityOption = itemElem.m_nResistAbilityOption;
				aLogItem.Negudo = 100;
	#endif // __S0910_NEWITEM_LOG
				OnLogItem( aLogItem );
			}
			else
			{
				WriteError( "GIFTBOX//0//%s", pUser->GetName() );
			}
		}
		else if( dwID == II_SYS_SYS_EVE_WHITEGIFTBOX )
		{
			int nRand	= xRandom( 1, 1000 );
			if( nRand > 500 )   // 50%
				dwIdx    = II_GEN_FOO_INS_STARCANDY;
			else if( nRand > 181 )         // 31.9%
				dwIdx    = II_CHR_MAG_TRI_HEARTBOMB;
			else if( nRand > 151 )         // 3%
				dwIdx    = II_ARM_S_CLO_SHO_WARMSLEEPER;
			else if( nRand > 121 )         // 3%
				dwIdx    = II_ARM_S_CLO_HAT_STATHAT;
			else if( nRand > 91 )         // 3%
				dwIdx    = II_ARM_S_CLO_MAS_GOGLE;
			else if( nRand > 73 )   // 1.8%
				dwIdx    = II_ARM_F_CLO_SAILOR01SHOES;
			else if( nRand > 55 )         // 1.8%
				dwIdx    = II_ARM_F_CLO_SAILOR01SUIT;
			else if( nRand > 37 )          // 1.8%
				dwIdx    = II_ARM_M_CLO_SAILOR01SHOES;
			else if( nRand > 19 )          // 1.8%
				dwIdx    = II_ARM_M_CLO_SAILOR01SUIT;
			else if( nRand > 1 )          // 1.8%
				dwIdx    = II_ARM_M_CLO_SAILOR01HAT;
			else	// 0.1%
				dwIdx    = II_RID_RID_BOR_FLYSWORD;

			CItemElem itemElem;
			itemElem.m_dwItemId	= dwIdx;
			itemElem.m_nItemNum	= 1;
			if( pUser->CreateItem( &itemElem ) )
			{
				LogItemInfo aLogItem;
				aLogItem.Action = "E";
				aLogItem.SendName = pUser->GetName();
				aLogItem.RecvName = "WGBOX";
				aLogItem.WorldId = pUser->GetWorld()->GetID();
				aLogItem.Gold = pUser->GetGold();
				aLogItem.Gold2 = 0;
				aLogItem.ItemNo = itemElem.m_dwSerialNumber;
				aLogItem.ItemName = itemElem.GetProp()->szName;
				aLogItem.itemNumber = 1;
				aLogItem.nAbilityOption = 0;
				aLogItem.Gold_1 = 0;
	#ifdef __S0910_NEWITEM_LOG
				aLogItem.nItemResist = itemElem.m_bItemResist;
				aLogItem.nResistAbilityOption = itemElem.m_nResistAbilityOption;
				aLogItem.Negudo = 100;
	#endif // __S0910_NEWITEM_LOG
				OnLogItem( aLogItem );
			}
			else
			{
				WriteError( "WHITEGIFTBOX//0//%s", pUser->GetName() );
			}
		}
#endif	// __GIFTBOX0127

		pUser->Unlock( theLineFile );	// unlock

//		DeliverBuffer( pUser, lpBuf, uBufSize );
	}
}

#ifdef __J0703
void CDPSrvr::OnPlayerCorr( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	TRACE( "OnPlayerCorr\n" );
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( TRUE == IsValidObj( (CObj*)pUser ) )
	{
#ifdef __DEADLOCK__
		if( pUser->GetIndex() == 0 )
		{
			WriteError( "PACKETTYPE_PLAYERCORR" );
			return;
		}
#endif	// __DEADLOCK__
		D3DXVECTOR3 v, vd;
		float f;
		DWORD dwState, dwStateFlag, dwMotion;
		int nMotionEx, nLoop;
		DWORD dwMotionOption;
		__int64 nTickCount;

#ifdef __J0520
		VECTOR v1, v2;
		ar.Read( &v1, sizeof(VECTOR) );
		ar.Read( &v2, sizeof(VECTOR) );
		v.x		= (float)v1.x / 100.0f;	v.y		= (float)v1.y / 100.0f;		v.z		= (float)v1.z / 100.0f;
		vd.x	= (float)v2.x / 100.0f;	vd.y	= (float)v2.y / 100.0f;		vd.z	= (float)v2.z / 100.0f;
		short nf;
		ar >> nf;
		f	= (float)nf;
		ar >> dwState >> dwStateFlag;
		short i1, i2;
		ar >> i1 >> i2;
		dwMotion	= (DWORD)i1;	nMotionEx	= (int)i2;
#else	// __J0520
		ar >> v >> vd >> f;
		ar >> dwState >> dwStateFlag;
		ar >> dwMotion >> nMotionEx;
#endif	// __J0520
		ar >> nLoop >> dwMotionOption;
		ar >> nTickCount;

		if( pUser->m_pActMover->IsFly() == FALSE )
		{
				
			pUser->Lock( theLineFile );	// lock
			// 1
			// 2
			// 3
			pUser->ClearDest();
			pUser->ClearDestAngle();
			memset( &pUser->m_CorrAction, 0, sizeof(CORR_ACTION) );

			pUser->ActionForceSet( v, vd, f, dwState, dwStateFlag, dwMotion, nMotionEx, nLoop, dwMotionOption );

			pUser->Unlock( theLineFile );	// unlock
			// 4
//			DeliverBuffer( pUser, lpBuf, uBufSize );
#ifdef __J0520
			g_UserMng.AddMoverCorr
				( pUser, v1, v2, f, dwState, dwStateFlag, dwMotion,  nMotionEx, nLoop, dwMotionOption, nTickCount );
#else	// __J0520
			g_UserMng.AddMoverCorr
				( pUser, v, vd, f, dwState, dwStateFlag, dwMotion,  nMotionEx, nLoop, dwMotionOption, nTickCount );
#endif	// __J0520
		}
	}
}

void CDPSrvr::OnPlayerCorr2( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	TRACE( "OnPlayerCorr2()\n" );
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( TRUE == IsValidObj( (CObj*)pUser ) )
	{
#ifdef __DEADLOCK__
		if( pUser->GetIndex() == 0 )
		{
			WriteError( "PACKETTYPE_PLAYERCORR2" );
			return;
		}
#endif	// __DEADLOCK__
		D3DXVECTOR3 v, vd;
		float f, fAngleX, fAccPower, fTurnAngle;
		DWORD dwState, dwStateFlag, dwMotion;
		int nMotionEx, nLoop;
		DWORD dwMotionOption;
		__int64 nTickCount;

#ifdef __J0520
		VECTOR v1, v2;
		FVPACK fvp;
		ar.Read( &v1, sizeof(VECTOR) );
		ar.Read( &v2, sizeof(VECTOR) );
		v.x		= (float)v1.x / 100.0f;	v.y		= (float)v1.y / 100.0f;		v.z		= (float)v1.z / 100.0f;
		vd.x	= (float)v2.x / 100.0f;	vd.y	= (float)v2.y / 100.0f;		vd.z	= (float)v2.z / 100.0f;
		ar.Read( &fvp, sizeof(FVPACK) );
		f	= (float)fvp.f;		fAngleX		= (float)fvp.fAngleX;	fAccPower	= (float)fvp.fAccPower / 100.0f;	fTurnAngle	= (float)fvp.fTurnAngle / 1000000.0f;
		ar >> dwState >> dwStateFlag;
		short i1, i2;
		ar >> i1 >> i2;
		dwMotion	= (DWORD)i1;	nMotionEx	= (int)i2;
#else	// __J0520
		ar >> v >> vd >> f >> fAngleX >> fAccPower >> fTurnAngle;
		ar >> dwState >> dwStateFlag;
		ar >> dwMotion >> nMotionEx;
#endif	// __J0520
		ar >> nLoop >> dwMotionOption;
		ar >> nTickCount;

		if( pUser->m_pActMover->IsFly() )
		{
			pUser->Lock( theLineFile );	// lock
			// 1
			// 2
			// 3
			pUser->ClearDest();
			pUser->ClearDestAngle();
			memset( &pUser->m_CorrAction, 0, sizeof(CORR_ACTION) );

			pUser->ActionForceSet2( v, vd, f, fAngleX, fAccPower, fTurnAngle, dwState, dwStateFlag, dwMotion, nMotionEx, nLoop, dwMotionOption );

			pUser->Unlock( theLineFile );	// unlock
			// 4
//			DeliverBuffer( pUser, lpBuf, uBufSize );
#ifdef __J0520
			g_UserMng.AddMoverCorr2
				( pUser, v1, v2, fvp, dwState, dwStateFlag, dwMotion,  nMotionEx, nLoop, dwMotionOption, nTickCount );
#else	// __J0520
			g_UserMng.AddMoverCorr2
				( pUser, v, vd, f, fAngleX, fAccPower, fTurnAngle, dwState, dwStateFlag, dwMotion,  nMotionEx, nLoop, dwMotionOption, nTickCount );
#endif	// __J0520
		}
	}
}
#endif	// __J0703

void CDPSrvr::OnRevivalLodelight( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CWorld* pWorld;
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( TRUE == IsValidObj( (CObj*)pUser ) && ( pWorld = pUser->GetWorld() ) )
	{
		if( pUser->m_pActMover->IsDie() == FALSE )		// 혹시나 연속으로 두번들어오는 일이 있는것 같아 박아둠.
		{
//			Message( "RevivalLodelight : %s 죽지 않았는데 들어옴 Lv=%d Exp=%d", pUser->GetName(), pUser->GetLevel(), pUser->GetExp1() );
			// 이리로 들어오는 경우가 생긴다. 생각엔 이미 한번 여길 들어왔다가 렉 걸린동안 로드스타를 또 누르면 들어오는게 아닌가 싶다.
			return;
		}
		
		DWORD dwWorldId;
		D3DXVECTOR3 vPos;

		if( pUser->m_idMarkingWorld == NULL_ID || pUser->m_idMarkingWorld == 0 )
		{
//			loadstar
			pUser->Lock( theLineFile );	// lock

			g_dpDBClient.SendLogLevelUp( (CMover*)pUser, 9 );		// 로드스타로 부활 로그

			pUser->m_nDead = PROCESS_COUNT * 5;		// 죽은 후 5초간은 무적
			float fRate		= pUser->SubDieDecExp();	// 죽어서 부활하면 경험치 깎음.
			pUser->m_pActMover->ClearState();
			pUser->SetHitPoint( (int)(pUser->GetMaxHitPoint() * fRate) );	// hp 회복
			
			int nVal	= (int)(pUser->GetMaxManaPoint() * fRate);			// mp 회복
			if( pUser->GetManaPoint() < nVal )
				pUser->SetManaPoint( nVal );

			nVal	= (int)(pUser->GetMaxFatiguePoint() * fRate);			// fp 회복
			if( pUser->GetFatiguePoint() < nVal )
				pUser->SetFatiguePoint( nVal );
			pUser->Unlock( theLineFile );	// unlock

//			DeliverBuffer( (CCtrl*)pUser, lpBuf, uBufSize );
//			g_DPCoreClient.SendRevivalLodestar( pUser );
			g_UserMng.AddHdr( pUser, SNAPSHOTTYPE_REVIVAL_TO_LODESTAR );

			PRegionElem	pRgnElem	= NULL;
#ifdef __NPP_050308
			if( pUser->IsChaotic() )
				pRgnElem	= g_WorldMng.GetNearRevivalPosChao( pWorld->GetID(), pUser->GetPos() );
			else
#endif // __NPP_050308
			{
				if( pWorld->GetID() != pWorld->m_dwIdWorldRevival && pWorld->m_dwIdWorldRevival != 0 )
					pRgnElem	= g_WorldMng.GetRevivalPos( pWorld->m_dwIdWorldRevival, pWorld->m_szKeyRevival );
				
				if( NULL == pRgnElem )	// Find near revival pos
					pRgnElem	= g_WorldMng.GetNearRevivalPos( pWorld->GetID(), pUser->GetPos() );	
			}
			
			if( NULL != pRgnElem )
#ifdef __MSVR
				pUser->Replace( g_uIdofMulti, pRgnElem->m_dwWorldId, pRgnElem->m_vPos );
#else	// __MSVR
				pUser->Replace( pRgnElem->m_dwWorldId, pRgnElem->m_vPos );
#endif	// __MSVR
			else
#ifdef __MSVR
				pUser->Replace( g_uIdofMulti, pWorld->GetID(), pUser->GetPos() );
#else	// __MSVR
				pUser->Replace( pWorld->GetID(), pUser->GetPos() );
#endif	// __MSVR
		}
		else
		{
//			lodelight
			pUser->Lock( theLineFile );	// lock

			g_dpDBClient.SendLogLevelUp( (CMover*)pUser, 8 ); // 로드라이트로 부활 로그

			pUser->m_nDead = PROCESS_COUNT * 5;		// 죽은 후 5초간은 무적
			pUser->SubDieDecExp();	// 죽어서 부활하면 경험치 깎음.
			pUser->m_pActMover->ClearState();
			pUser->SetHitPoint( pUser->GetMaxHitPoint() / 5 );
			pUser->Unlock( theLineFile );	// unlock
//			DeliverBuffer( (CCtrl*)pUser, lpBuf, uBufSize );
			g_UserMng.AddHdr( pUser, SNAPSHOTTYPE_REVIVAL_TO_LODELIGHT );
#ifdef __MSVR
			pUser->Replace( g_uIdofMulti, pUser->m_idMarkingWorld, pUser->m_vMarkingPos );
#else	// __MSVR
			pUser->Replace( pUser->m_idMarkingWorld, pUser->m_vMarkingPos );
#endif	// __MSVR
		}		
	}
}
void CDPSrvr::OnOpenShopWnd( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( (CObj*)pUser ) )
	{
		OBJID objid;
		ar >> objid;
		
//		CMclAutoLock	Lock( prj.m_AddRemoveLock );
		prj.m_AddRemoveLock.Enter( theLineFile );	// lock1

		CMover* pVendor		= prj.GetMover( objid );
		if( IsValidObj( (CObj*)pVendor ) && pUser->m_pVendor == NULL )
		{
#ifdef __SHOPINVENTORY1201	
			if( !pVendor->IsVendor() )
			{
				WriteError( "VENDOR//%s", pVendor->GetName() );
				prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
				return;
			}
#endif	// __SHOPINVENTORY1201

//			if( pUser->IsPosAttrDif( pVendor ) )
//			{
//				//
//				prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
//				return;
//			}
			if( NULL != pUser->m_pTrader )
			{
				pUser->AddDefinedText( TID_GAME_TRADELIMITNPC, "" );
				prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
				return;
			}

			if( pUser->m_bBank )
			{
				pUser->AddDefinedText( TID_GAME_TRADELIMITNPC, "" );
				prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
				return;
			}
			if( pUser->m_fVending == TRUE )
			{
				// #
				prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
				return;
			}
			pUser->m_pVendor	= pVendor;

//			DeliverBuffer( (CCtrl*)pUser, lpBuf, uBufSize );
			pUser->AddOpenShopWnd( pVendor );
		}

		prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
	}
}

void CDPSrvr::OnCloseShopWnd( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( (CObj*)pUser ) ) {
/*
		if( pUser->IsPosAttrDif( pVendor ) ) {
			//
			return;
		}
*/
//		pUser->Lock();
		pUser->m_pVendor	= NULL;
//		pUser->Unlock();

		//DeliverBuffer( (CCtrl*)pUser, lpBuf, uBufSize );
	}
}

void CDPSrvr::OnBuyItem( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CHAR cTab;
	BYTE nId;
#ifdef __ITEMNUM1025
	short nNum;
#else	// __ITEMNUM1025
	BYTE nNum;
#endif	// __ITEMNUM1025
	DWORD dwItemId;

	ar >> cTab >> nId >> nNum >> dwItemId;
	if( nNum < 1 )
		return;
	if( cTab < 0 || cTab >= MAX_VENDOR_INVENTORY_TAB )	// .masq//: SEC-07
		return;

	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( (CObj*)pUser ) &&
		IsValidObj( (CObj*)pUser->m_pVendor ) )
	{
//		CMclAutoLock	Lock( pUser->m_AccessLock );
		pUser->Lock( theLineFile );	// lock1

		CMover* pVendor	= pUser->m_pVendor;		
		if( pVendor->m_ShopInventory[cTab] == NULL )	// .masq//: SEC-07
		{
			pUser->Unlock( theLineFile );
			return;
		}
		CItemElem* pItemElem = pVendor->m_ShopInventory[cTab]->GetAtId( nId );

		if( NULL == pItemElem )
		{
			pUser->Unlock( theLineFile );	// unlock1
			return;
		}

		if( dwItemId != pItemElem->m_dwItemId )
		{
			pUser->Unlock( theLineFile );	// unlock1
			return;
		}

#ifdef __ITEMNUM1025
		if( nNum > pItemElem->m_nItemNum )
			nNum = pItemElem->m_nItemNum;
#else	// __ITEMNUM1025
		if( nNum > pItemElem->m_nItemNum )
			nNum = (BYTE)pItemElem->m_nItemNum;
#endif	// __ITEMNUM1025

		int nCost = (int)pItemElem->GetCost();

#ifdef __S1012_SHOPCOST
		nCost = (int)( prj.m_fShopCost * nCost );
#endif // __S1012_SHOPCOST
		
#ifdef __NPP_050308
		// 직위에 따른 상점가격 변동
		KarmaProp* pProp = prj.GetKarmaProp( pUser->m_nSlaughter );
		if( pProp )
		{
			if( pProp->nGrade == -6 )
			{
				Error( "Shop Buy 사신" );
				pUser->Unlock( theLineFile );	// unlock1
				return;
			}

			if( pProp->fDiscountRate != 0 )
			{
				nCost = (int)( nCost * pProp->fDiscountRate );
			}
		}
#else // __NPP_050308
		if( pUser->IsChaotic() )		// 레드 플레이어는 가격이 더 비쌈.
			nCost = (int)(nCost * 1.8f);
#endif // __NPP_050308

		if( nCost <= 0 )
			nCost = 1;
		
		int nGold	     = pUser->GetGold();
		int nPracticable = nGold / nCost;

#ifdef __ITEMNUM1025
		if( nNum > nPracticable )
			nNum = (short)nPracticable;
#else	// __ITEMNUM1025
		if( nNum > nPracticable )
			nNum = (BYTE)nPracticable;
#endif	// __ITEMNUM1025

		if( nNum == 0 )
		{
			pUser->AddDefinedText( TID_GAME_LACKMONEY, "" );
			pUser->Unlock( theLineFile );	// unlock1
			return;
		}
		/*________________________________________*/

		DWORD dwSerialNumber	= xRand();

		CItemElem itemElem	= *pItemElem;
		itemElem.m_nItemNum		= nNum;
		itemElem.m_dwSerialNumber	= dwSerialNumber;
		if( pUser->CreateItem( &itemElem ) )
		{
			LogItemInfo aLogItem;
			aLogItem.Action = "B";
			aLogItem.SendName = pUser->GetName();
			aLogItem.RecvName = pVendor->GetName();
			aLogItem.WorldId = pUser->GetWorld()->GetID();
			aLogItem.Gold = pUser->GetGold();
			aLogItem.Gold2 = pUser->GetGold() - ( nCost * nNum );
			aLogItem.ItemNo = dwSerialNumber;
			aLogItem.ItemName = pItemElem->GetProp()->szName;
			aLogItem.itemNumber = nNum;
			aLogItem.nAbilityOption = pItemElem->GetAbilityOption();
			aLogItem.Gold_1 = pVendor->GetGold();
#ifdef __S0910_NEWITEM_LOG
			aLogItem.nItemResist = pItemElem->m_bItemResist;
			aLogItem.nResistAbilityOption = pItemElem->m_nResistAbilityOption;
			aLogItem.Negudo = int((float)pItemElem->m_nHitPoint * 100 / (float)pItemElem->GetProp()->dwEndurance );
#endif // __S0910_NEWITEM_LOG
			OnLogItem( aLogItem );
			pUser->AddGold( -( nCost * nNum ) );	
		}
		else
			pUser->AddDefinedText( TID_GAME_LACKSPACE, "" );

		pUser->Unlock( theLineFile );	// unlock1
	}
}

void CDPSrvr::OnSellItem( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	BYTE nId;
#ifdef __ITEMNUM1025
	short nNum;
#else	// __ITEMNUM1025
	BYTE nNum;
#endif	// __ITEMNUM1025

	ar >> nId >> nNum;
	if( nNum < 1 )
		return;

	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( (CObj*)pUser ) &&
		IsValidObj( (CObj*)pUser->m_pVendor ) )
	{

//		CMclAutoLock Lock( pUser->m_AccessLock );
		pUser->Lock( theLineFile );	// lock1

		CItemElem* pItemElem = pUser->m_Inventory.GetAtId( nId );		
		if( NULL == pItemElem )
		{
			pUser->Unlock( theLineFile );	// unlock1
			return;
		}

		if( pItemElem->GetProp()->dwItemKind3 == IK3_EVENTMAIN )
		{
			pUser->Unlock( theLineFile );	// unlock1
			return;
		}
		
#ifdef __S050504_QUESTITEM
		if( pItemElem->GetProp()->dwItemKind3 == IK3_QUEST )
		{
			pUser->Unlock( theLineFile );	// unlock1
			return;
		}
#endif // __S050504_QUESTITEM

		if( pUser->m_Inventory.IsEquip( nId ) )
		{
			pUser->AddDefinedText( TID_GAME_EQUIPTRADE, "" );
			pUser->Unlock( theLineFile );	// unlock1
			return;
		}
		
#ifdef __SM_CODE_0729
#ifdef __PIERCING_SM_TIME
	#ifdef __S1201_NEW_SM_CODE
			if( pItemElem->m_bCharged == 1 || pItemElem->m_nResistSMItemId != 0 )
	#else // __S1201_NEW_SM_CODE
			if( pItemElem->m_bCharged == 1 )
	#endif // __S1201_NEW_SM_CODE
#else // __PIERCING_SM_TIME
	#ifdef __S1201_NEW_SM_CODE
			if( pItemElem->GetProp()->bCharged == 1 || pItemElem->m_nResistSMItemId != 0 )
	#else // __S1201_NEW_SM_CODE
			if( pItemElem->GetProp()->dwItemKind1 == IK1_CHARGED )
	#endif // __S1201_NEW_SM_CODE
#endif // __PIERCING_SM_TIME
		{
			pUser->Unlock( theLineFile );	// unlock1
			return;
		}
#endif // __SM_CODE_0729


#ifdef __EVE_FLY0621
		if( pItemElem->m_dwItemId == II_RID_RID_BOR_EVEINSHOVER || pItemElem->m_dwItemId == II_RID_RID_BOR_LADOLF )
		{
			pUser->Unlock( theLineFile );	// unlock1
			return;
		}
#endif // __EVE_FLY0621

#ifdef __ITEMNUM1025
		if( nNum > pItemElem->m_nItemNum )
			nNum	= pItemElem->m_nItemNum;
#else	// __ITEMNUM1025
		if( nNum > pItemElem->m_nItemNum )
			nNum	= (BYTE)pItemElem->m_nItemNum;
#endif	// __ITEMNUM1025
		if( nNum < 1 )
			nNum	= 1;

		LogItemInfo aLogItem;
		aLogItem.Action = "S";
		aLogItem.SendName = pUser->GetName();
		aLogItem.RecvName = pUser->m_pVendor->GetName();
		aLogItem.WorldId = pUser->GetWorld()->GetID();
		aLogItem.Gold = pUser->GetGold();
		aLogItem.Gold2 = pUser->GetGold() + ( pItemElem->GetCost() / 4 ) * nNum;
		aLogItem.ItemNo = pItemElem->m_dwSerialNumber;
		aLogItem.ItemName = pItemElem->GetProp()->szName;
		aLogItem.itemNumber = nNum;
		aLogItem.nAbilityOption = pItemElem->GetAbilityOption();
#ifdef __S0910_NEWITEM_LOG
		aLogItem.nItemResist = pItemElem->m_bItemResist;
		aLogItem.nResistAbilityOption = pItemElem->m_nResistAbilityOption;
		aLogItem.Negudo = int((float)pItemElem->m_nHitPoint * 100 / (float)pItemElem->GetProp()->dwEndurance );
#endif // __S0910_NEWITEM_LOG
		OnLogItem( aLogItem );
//		OnLogItem( "S", pUser->GetName(), pUser->m_pVendor->GetName(), pUser->GetWorld()->GetID(), pUser->GetGold(), pUser->GetGold() + ( pItemElem->GetCost() / 4 ) * nNum, (DWORD)pItemElem->m_dwSerialNumber, (DWORD)0, (char*)pItemElem->GetProp()->szName, nNum, pItemElem->m_nAbilityOption, 0 );
		int nCost	= (int)pItemElem->GetCost() / 4;

#ifdef __NPP_050308
		KarmaProp* pProp = prj.GetKarmaProp( pUser->m_nSlaughter );
		if( pProp )
		{
			if( pProp->nGrade == -6 )
			{
				Error( "Shop Sell 사신" );
				pUser->Unlock( theLineFile );	// unlock1
				return;
			}

			if( pProp->fSellPenaltyRate != 0.0f )
			{
				nCost = (int)( nCost * pProp->fSellPenaltyRate );
			}
		}
#endif // __NPP_050308
		if( nCost < 1 )	
			nCost = 1;

		pUser->AddGold( nCost * nNum );

#ifdef __ITEMNUM1025
		pUser->RemoveItem( ITYPE_ITEM, nId, nNum );
#else	// __ITEMNUM1025
		pUser->RemoveItem( ITYPE_ITEM, nId, nNum, TRUE );
#endif	// __ITEMNUM1025

		pUser->Unlock( theLineFile );	// unlock1
	}
}

void CDPSrvr::OnOpenBankWnd( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	// 패스워드 변경창을 띄울것인지 패스워드 확인창을 띄을것인지를 알려준다
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	
	if( IsValidObj( (CObj*)pUser ) )
	{
//		CMclAutoLock	Lock( pUser->m_AccessLock );
		pUser->Lock( theLineFile );	// lock1
		if( 0 == strcmp( pUser->m_szBankPass, "0000") )
		{
			// 변경창을 띄우라고 함
			pUser->AddBankWindow( 0 );
		}
		else
		{
			// 확인창을 띄우라고 함
			pUser->AddBankWindow( 1 );
		}
		pUser->Unlock( theLineFile );	// unlock1
	}
/*	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	
	if( IsValidObj( (CObj*)pUser ) )
	{
		CMclAutoLock	Lock( pUser->m_AccessLock );

		pUser->m_bBank = TRUE;
	}
*/
}

#ifdef __NEWGUILD
void CDPSrvr::OnOpenGuildBankWnd(CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	
	if( IsValidObj( (CObj*)pUser ) )
	{
		if( pUser->m_pVendor )
			return;
		if( pUser->m_pTrader )
			return;
		if( pUser->m_fVending )
			return;
		if( pUser->m_bBank )
			return;

		pUser->Lock( theLineFile );	// lock1

		pUser->AddGuildBankWindow( 0 );
		pUser->m_bGuildBank = TRUE;

		pUser->Unlock( theLineFile );	// unlock1
	}
}
#endif

void CDPSrvr::OnCloseBankWnd( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	
	if( IsValidObj( (CObj*)pUser ) )
	{
//		CMclAutoLock	Lock( pUser->m_AccessLock );
//		pUser->Lock();	// lock1
		pUser->m_bBank = FALSE;
//		pUser->Unlock();	// unlock1
	}
}

#ifdef __11_MONTH_JOB_PRO
void CDPSrvr::OnDoUseSkillPoint( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	
	if( IsValidObj( (CObj*)pUser ) )
	{
		int nActiveCount = 0;
		SKILL aJobSkill [ MAX_SKILL_JOB ] = { 0 };
		SKILL aJobSkillBonus;
		memset( &aJobSkillBonus, 0, sizeof(SKILL) );
		aJobSkillBonus.dwExp = -1;
		
		int i = 0;
		for( i = MAX_JOB_SKILL; i < MAX_SKILL_JOB; i++ ) 
			ar >> aJobSkill[i].dwSkill >> aJobSkill[i].dwLevel;

		ar >> aJobSkillBonus.dwSkill >> aJobSkillBonus.dwExp >> aJobSkillBonus.dwLevel >> nActiveCount;
		
		ItemProp*     pSkillProp;
		int			  nSkillPxp = 0;
		
		nSkillPxp     = 0;

		for( i = MAX_JOB_SKILL; i < MAX_SKILL_JOB; i++ ) 
		{		
			if( aJobSkill[i].dwSkill != NULL_ID )
			{
				pSkillProp    = prj.GetSkillProp( aJobSkill[i].dwSkill );
			
				if( pSkillProp )
				{
					int nBackupLevel = aJobSkill[i].dwLevel;

					if( nBackupLevel <= 1 )
						continue;

					int j = 0;
	for( j = nBackupLevel; j>0; j-- )
					{
						AddSkillProp*     pAddSkillProp  = prj.GetAddSkillProp( pSkillProp->dwSubDefine, j - 1 );

						if( pAddSkillProp )
							nSkillPxp += ( prj.m_aExpSkill[j] * pAddSkillProp->dwSkillExp );
					}
				}
			}
		}

		// 스킬별 재분배 하기
		if( (pUser->m_dwSkillPoint) == (nSkillPxp+aJobSkillBonus.dwExp) )
		{
			pUser->Lock( theLineFile );

			// 스킬 레벨 셋팅
			for( i = MAX_JOB_SKILL; i < MAX_SKILL_JOB; i++ ) 
			{		
				LPSKILL lpSkill;
				
				lpSkill = &(pUser->m_aJobSkill[i]);

				if( lpSkill->dwSkill != NULL_ID )
				{
					if( lpSkill->dwSkill == aJobSkill[i].dwSkill )
						lpSkill->dwLevel = aJobSkill[i].dwLevel;

					//보너스 스킬 검사하여 셋팅
					if( aJobSkillBonus.dwSkill != -1 )
					{
						//if( nActiveCount > 1 )
						{
							if( aJobSkillBonus.dwExp != NULL_ID )
							{
								if( lpSkill->dwSkill == aJobSkillBonus.dwSkill && pUser->m_dwSkillPoint > 0 )
								{
									lpSkill->dwLevel++;
								}
							}
						}
					}
				}
			}	
			
			pUser->m_dwSkillPoint = 0;

			pUser->AddDoUseSkillPoint( &aJobSkill[0], &aJobSkillBonus, nActiveCount );
			pUser->Unlock( theLineFile );	// unlock1
		}
		else
		{
			pUser->AddDefinedText(TID_RESKILLPOINT_ERROR);
		}
	}
}
#endif // __11_MONTH_JOB_PRO

#ifdef __NEWGUILD
void CDPSrvr::OnCloseGuildBankWnd( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	
	if( IsValidObj( (CObj*)pUser ) )
	{
		//		CMclAutoLock	Lock( pUser->m_AccessLock );
		//		pUser->Lock();	// lock1
		pUser->m_bGuildBank = FALSE;
		//		pUser->Unlock();	// unlock1
	}
}
#endif

#ifdef __SSVRBANK
void CDPSrvr::OnBankToBank( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	BYTE nFlag, nPutSlot, nSlot, nId;
#ifdef __ITEMNUM1025
	short nItemNum;
#else	// __ITEMNUM1025
	BYTE nItemNum;
#endif	// __ITEMNUM1025
	DWORD dwGold;
	ar >> nFlag >> nPutSlot >> nSlot;
	if( nPutSlot >= 3 || nSlot >= 3 )	// .masq//: SEC-06
		return;

	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( (CObj*)pUser ) )
	{
		pUser->Lock( theLineFile ); // lock1
		
	#ifdef __S1105_BANKOPEN
		if( pUser->m_idPlayerBank[nPutSlot] != 0 && pUser->m_idPlayerBank[nSlot] != 0 )
	#else // __S1105_BANKOPEN
		if( pUser->m_idPlayerBank[nPutSlot] != 0 && pUser->m_idPlayerBank[nSlot] != 0 && ( pUser->IsSMMode( SM_BANK15 ) || pUser->IsSMMode( SM_BANK30 ) ) )
	#endif // __S1105_BANKOPEN
		{
			if( nFlag == 1 )	// Item
			{
				ar >> nId >> nItemNum;
				CItemElem* pItemElem	= pUser->m_Bank[nPutSlot].GetAtId( nId );
				if( pItemElem == NULL )
				{
					pUser->Unlock( theLineFile );	// unlock1
					return;
				}

			#ifdef __S050504_QUESTITEM
				if( pItemElem->GetProp()->dwItemKind3 == IK3_QUEST )
				{
					pUser->Unlock( theLineFile );	// unlock1
					return;
				}
			#endif // __S050504_QUESTITEM
			#ifdef __ITEMNUM1025
				if( nItemNum > pItemElem->m_nItemNum )
					nItemNum	= pItemElem->m_nItemNum;
			#else	// __ITEMNUM1025
				if( nItemNum > pItemElem->m_nItemNum )
					nItemNum	= (BYTE)pItemElem->m_nItemNum;
			#endif	// __ITEMNUM1025
				if( nItemNum < 1 )
					nItemNum	= 1;

				if( MAX_BANK > pUser->m_Bank[nSlot].GetCount() )
				{
					CItemElem itemElem	= *pItemElem;
					itemElem.m_nItemNum		= nItemNum;
					pUser->AddPutItemBank( nSlot, &itemElem );
					pUser->m_Bank[nSlot].Add( &itemElem );
					pUser->UpdateItemBank( nPutSlot, nId, UI_NUM, pItemElem->m_nItemNum - nItemNum );		// 은행에 빼기및 전송

					LogItemInfo aLogItem;
					aLogItem.Action = "A";
					aLogItem.SendName = pUser->GetName();
					aLogItem.RecvName = "BANK";
					aLogItem.WorldId = pUser->GetWorld()->GetID();
					aLogItem.Gold = pUser->GetGold();
					aLogItem.Gold2 = pUser->GetGold();
					aLogItem.ItemNo = itemElem.m_dwSerialNumber;
					aLogItem.ItemName = itemElem.GetProp()->szName;
					aLogItem.itemNumber = itemElem.m_nItemNum;
					aLogItem.nAbilityOption = itemElem.GetAbilityOption();
					aLogItem.Gold_1 = pUser->m_dwGoldBank[pUser->m_nSlot];
				#ifdef __S0910_NEWITEM_LOG
					aLogItem.nSlot = nSlot;
					aLogItem.nSlot1 = nPutSlot;
					aLogItem.nItemResist = itemElem.m_bItemResist;
					aLogItem.nResistAbilityOption = itemElem.m_nResistAbilityOption;
					aLogItem.Negudo = int((float)itemElem.m_nHitPoint * 100 / (float)itemElem.GetProp()->dwEndurance );
				#endif // __S0910_NEWITEM_LOG
					g_DPSrvr.OnLogItem( aLogItem );
				}
				else
				{
					// 꽉차서 넣을수 가 없음. 메세지 처리
					pUser->AddBankIsFull();
				}
			}
			else		// Gold
			{
				 ar >> dwGold;
				
				 if( dwGold > pUser->m_dwGoldBank[nPutSlot] )
					 dwGold = pUser->m_dwGoldBank[nPutSlot];
				 
				 int nGold = dwGold;
				 if( CanAdd( pUser->m_dwGoldBank[nSlot], nGold ) )
				 {
					 pUser->m_dwGoldBank[nSlot]	+= nGold;
					 pUser->m_dwGoldBank[nPutSlot] -= nGold;
					 
					 pUser->AddPutGoldBank( nSlot, pUser->GetGold(), pUser->m_dwGoldBank[nSlot] );
					 pUser->AddPutGoldBank( nPutSlot, pUser->GetGold(), pUser->m_dwGoldBank[nPutSlot] );

					 LogItemInfo aLogItem;
					 aLogItem.Action = "A";
					 aLogItem.SendName = pUser->GetName();
					 aLogItem.RecvName = "BANK";
					 aLogItem.WorldId = pUser->GetWorld()->GetID();
					 aLogItem.Gold = pUser->GetGold();
					 aLogItem.Gold2 = pUser->GetGold();
					 aLogItem.ItemName = "SEED";
					 aLogItem.itemNumber = nGold;
					 aLogItem.Gold_1 = pUser->m_dwGoldBank[pUser->m_nSlot];
				#ifdef __S0910_NEWITEM_LOG
					 aLogItem.nSlot = nSlot;
					 aLogItem.nSlot1 = nPutSlot;
				#endif // __S0910_NEWITEM_LOG
					 g_DPSrvr.OnLogItem( aLogItem );
				 }	
			}
		}
		pUser->Unlock( theLineFile );	// unlock1
	}
}
void CDPSrvr::OnPutItemBank( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	BYTE nSlot, nId;
#ifdef __ITEMNUM1025
	short nItemNum;
#else	// __ITEMNUM1025
	BYTE nItemNum;
#endif	// __ITEMNUM1025

	ar >> nSlot >> nId >> nItemNum;
	if( nSlot >= 3 )	// .masq//: SEC-06
		return;

	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( (CObj*)pUser ) )
	{
		pUser->Lock( theLineFile ); // lock1

#ifdef __S1105_BANKOPEN
		if( pUser->m_idPlayerBank[nSlot] != 0 )
#else // __S1105_BANKOPEN
		if( pUser->m_nSlot == nSlot || ( pUser->m_idPlayerBank[nSlot] != 0 && ( pUser->IsSMMode( SM_BANK15 ) || pUser->IsSMMode( SM_BANK30 ) ) ) )
#endif // __S1105_BANKOPEN
		{
			CItemElem* pItemElem	= pUser->m_Inventory.GetAtId( nId );

			if( pItemElem == NULL )
			{
				pUser->Unlock( theLineFile );	// unlock1
				return;
			}

#ifdef __S050504_QUESTITEM
			if( nSlot != pUser->m_nSlot && pItemElem->GetProp()->dwItemKind3 == IK3_QUEST )
#else // __S050504_QUESTITEM
			if( nSlot != pUser->m_nSlot && pItemElem->GetProp()->dwItemKind3 == IK3_QUEST )
#endif // __S050504_QUESTITEM
			{
#ifdef __JAPAN__
				if( pItemElem->GetProp()->dwID != II_SYS_SYS_QUE_REDSOCKS )
				{
					pUser->Unlock( theLineFile );	// unlock1
					return;
				}
#else //__JAPAN__
				pUser->Unlock( theLineFile );	// unlock1
				return;
#endif //__JAPAN__
			}

				
			if( pItemElem->GetProp()->dwItemKind3 == IK3_EVENTMAIN || ( pItemElem->GetProp()->dwItemKind3 == IK3_CLOAK && pItemElem->m_idGuild != 0 ) )
			{
				pUser->Unlock( theLineFile );	// unlock1
				return;
			}

#ifdef __EVE_FLY0621
			if( pItemElem->m_dwItemId == II_RID_RID_BOR_EVEINSHOVER || pItemElem->m_dwItemId == II_RID_RID_BOR_LADOLF )
			{
				pUser->Unlock( theLineFile );	// unlock1
				return;
			}
#endif // __EVE_FLY0621

			if( pUser->m_Inventory.IsEquip( nId ) )
			{
				pUser->AddDefinedText( TID_GAME_EQUIPTRADE, "" );
				pUser->Unlock( theLineFile );	// unlock1
				return;
			}
			
#ifdef __ITEMNUM1025
			if( nItemNum > pItemElem->m_nItemNum )
				nItemNum	= pItemElem->m_nItemNum;
#else	// __ITEMNUM1025
			if( nItemNum > pItemElem->m_nItemNum )
				nItemNum	= (BYTE)pItemElem->m_nItemNum;
#endif	// __ITEMNUM1025
			if( nItemNum < 1 )
				nItemNum	= 1;

			if( MAX_BANK > pUser->m_Bank[nSlot].GetCount() )
			{
				CItemElem itemElem	= *pItemElem;
				itemElem.m_nItemNum		= nItemNum;
				pUser->AddPutItemBank( nSlot, &itemElem );
				pUser->m_Bank[nSlot].Add( &itemElem );

				LogItemInfo aLogItem;
				aLogItem.Action = "P";
				aLogItem.SendName = pUser->GetName();
				aLogItem.RecvName = "BANK";
				aLogItem.WorldId = pUser->GetWorld()->GetID();
				aLogItem.Gold = pUser->GetGold();
				aLogItem.Gold2 = pUser->GetGold();
				aLogItem.ItemNo = pItemElem->m_dwSerialNumber;
				aLogItem.Negudo = 0;
				aLogItem.ItemName = pItemElem->GetProp()->szName;
				aLogItem.itemNumber = nItemNum;
				aLogItem.nAbilityOption = pItemElem->GetAbilityOption();
				aLogItem.Gold_1 = pUser->m_dwGoldBank[pUser->m_nSlot];
#ifdef __S0910_NEWITEM_LOG
				aLogItem.nSlot1 = nSlot;
				aLogItem.nItemResist = pItemElem->m_bItemResist;
				aLogItem.nResistAbilityOption = pItemElem->m_nResistAbilityOption;
				aLogItem.Negudo = int((float)pItemElem->m_nHitPoint * 100 / (float)pItemElem->GetProp()->dwEndurance );
#endif // __S0910_NEWITEM_LOG
				OnLogItem( aLogItem );

#ifdef __ITEMNUM1025
				pUser->RemoveItem( ITYPE_ITEM, nId, nItemNum );
#else	// __ITEMNUM1025
				pUser->RemoveItem( ITYPE_ITEM, nId, nItemNum, TRUE );
#endif	// __ITEMNUM1025
			}
			else
			{
				// 꽉차서 넣을수 가 없음. 메세지 처리
				pUser->AddBankIsFull();
			}
		}
		pUser->Unlock( theLineFile );	// unlock1
		
	}
}
#else // __SSVRBANK
void CDPSrvr::OnPutItemBank( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	BYTE nId;
#ifdef __ITEMNUM1025
	short nItemNum;
#else	// __ITEMNUM1025
	BYTE nItemNum;
#endif	// __ITEMNUM1025
	
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	
	if( IsValidObj( (CObj*)pUser ) )
	{
//		CMclAutoLock	Lock( pUser->m_AccessLock );
		pUser->Lock( theLineFile );	// lock1
		
		ar >> nId >> nItemNum;
		CItemElem* pItemElem	= pUser->m_Inventory.GetAtId( nId );

		if( NULL == pItemElem )
		{
			pUser->Unlock( theLineFile );	// unlock1
			return;
		}
		
		if( pItemElem->GetProp()->dwItemKind3 == IK3_QUEST )
		{
#ifdef __JAPAN__
			if( pItemElem->GetProp()->dwID != II_SYS_SYS_QUE_REDSOCKS )
			{
				pUser->Unlock( theLineFile );	// unlock1
				return;
			}
#else //__JAPAN__
			pUser->Unlock( theLineFile );	// unlock1
			return;
#endif //__JAPAN__
		}

		if( pItemElem->GetProp()->dwItemKind3 == IK3_EVENTMAIN )
		{
			pUser->Unlock( theLineFile );	// unlock1
			return;
		}

#ifdef __EVE_FLY0621
		if( pItemElem->m_dwItemId == II_RID_RID_BOR_EVEINSHOVER || pItemElem->m_dwItemId == II_RID_RID_BOR_LADOLF )
		{
			pUser->Unlock( theLineFile );	// unlock1
			return;
		}
#endif // __EVE_FLY0621
		
#ifdef __S0701
		if( pItemElem->GetProp()->dwItemKind3 == IK3_CLOAK  && pItemElem->m_idGuild != 0 )
		{
			pUser->Unlock( theLineFile );
			return;
		}
#endif // __S0701
		
		if( pUser->m_Inventory.IsEquip( nId ) )
		{
			pUser->AddDefinedText( TID_GAME_EQUIPTRADE, "" );
			pUser->Unlock( theLineFile );	// unlock1
			return;
		}

		if( nItemNum > pItemElem->m_nItemNum )
			nItemNum	= pItemElem->m_nItemNum;
		if( nItemNum < 1 )
			nItemNum	= 1;
		
		if( MAX_BANK > pUser->m_Bank.GetCount() )
		{
			DWORD dwItemId = pItemElem->m_dwItemId;

			CItemElem itemElem	= *pItemElem;
			itemElem.m_nItemNum		= nItemNum;
			pUser->AddPutItemBank( &itemElem );
			pUser->m_Bank.Add( &itemElem );

			LogItemInfo aLogItem;
			aLogItem.Action = "P";
			aLogItem.SendName = pUser->GetName();
			aLogItem.RecvName = "BANK";
			aLogItem.WorldId = pUser->GetWorld()->GetID();
			aLogItem.Gold = pUser->GetGold();
			aLogItem.Gold2 = pUser->GetGold();
			aLogItem.ItemNo = pItemElem->m_dwSerialNumber;
			aLogItem.ItemName = pItemElem->GetProp()->szName;
			aLogItem.itemNumber = nItemNum;
			aLogItem.nAbilityOption = pItemElem->GetAbilityOption();
			aLogItem.Gold_1 = pUser->m_dwGoldBank;
#ifdef __S0910_NEWITEM_LOG
			aLogItem.nItemResist = pItemElem->m_bItemResist;
			aLogItem.nResistAbilityOption = pItemElem->m_nResistAbilityOption;
			aLogItem.Negudo = int((float)pItemElem->m_nHitPoint * 100 / (float)pItemElem->GetProp()->dwEndurance );
#endif // __S0910_NEWITEM_LOG
			OnLogItem( aLogItem );

#ifdef __ITEMNUM1025
			pUser->RemoveItem( ITYPE_ITEM, nId, nItemNum );
#else	// __ITEMNUM1025
			pUser->RemoveItem( ITYPE_ITEM, nId, nItemNum, TRUE );
#endif	// __ITEMNUM1025
		}
		else
		{
			// 꽉차서 넣을수 가 없음. 메세지 처리
			pUser->AddBankIsFull();
		}

		pUser->Unlock( theLineFile );	// unlock1
	}
}
#endif // __SSVRBANK

#ifdef __NEWGUILD
void CDPSrvr::OnPutItemGuildBank( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	BYTE nId, mode;
//#ifdef __ITEMNUM1025
//	short nItemNum;
//#else	// __ITEMNUM1025
	DWORD nItemNum;
//#endif	// __ITEMNUM1025
	
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	
	if( IsValidObj( (CObj*)pUser ) )
	{
		//		CMclAutoLock	Lock( pUser->m_AccessLock );
		pUser->Lock( theLineFile );	// lock1
		
		ar >> nId >> nItemNum >> mode;
		if (mode == 0) // 길드창고에는 Gold를 넣을수 없습니다.
		{
			pUser->Unlock( theLineFile );	// unlock1
			return;
		}

		CItemElem* pItemElem	= pUser->m_Inventory.GetAtId( nId );
		
		if( NULL == pItemElem )
		{
			pUser->Unlock( theLineFile );	// unlock1
			return;
		}

		if( pItemElem->GetProp()->dwItemKind3 == IK3_QUEST )
		{
#ifdef __JAPAN__
			if( pItemElem->GetProp()->dwID != II_SYS_SYS_QUE_REDSOCKS )
			{
				pUser->Unlock( theLineFile );	// unlock1
				return;
			}
#else //__JAPAN__
			pUser->Unlock( theLineFile );	// unlock1
			return;
#endif //__JAPAN__
		}
		
		if( pItemElem->GetProp()->dwItemKind3 == IK3_EVENTMAIN )
		{
			pUser->Unlock( theLineFile );	// unlock1
			return;
		}

#ifdef __EVE_FLY0621
		if( pItemElem->m_dwItemId == II_RID_RID_BOR_EVEINSHOVER || pItemElem->m_dwItemId == II_RID_RID_BOR_LADOLF )
		{
			pUser->Unlock( theLineFile );	// unlock1
			return;
		}
#endif // __EVE_FLY0621
		
		if( pUser->m_Inventory.IsEquip( nId ) )
		{
			pUser->AddDefinedText( TID_GAME_EQUIPTRADE, "" );
			pUser->Unlock( theLineFile );	// unlock1
			return;
		}

#ifdef __SM_CODE_0729
#ifdef __PIERCING_SM_TIME
	#ifdef __S1201_NEW_SM_CODE
			if( pItemElem->m_bCharged == 1 || pItemElem->m_nResistSMItemId != 0 )
	#else // __S1201_NEW_SM_CODE
			if( pItemElem->m_bCharged == 1 )
	#endif // __S1201_NEW_SM_CODE
#else // __PIERCING_SM_TIME
	#ifdef __S1201_NEW_SM_CODE
			if( pItemElem->GetProp()->bCharged == 1 || pItemElem->m_nResistSMItemId != 0 )
	#else // __S1201_NEW_SM_CODE
			if( pItemElem->GetProp()->dwItemKind1 == IK1_CHARGED )
	#endif // __S1201_NEW_SM_CODE
#endif // __PIERCING_SM_TIME
		{
			pUser->Unlock( theLineFile );
			return;
		}
#endif // __SM_CODE_0729
		
		if( nItemNum > pItemElem->m_nItemNum )
			nItemNum	= pItemElem->m_nItemNum;
		if( nItemNum < 1 )
			nItemNum	= 1;
		
	//	GUILD_BANK_STR 'S1','000000','01' 
	//	GUILD BANK 전체 불러오기 ex ) GUILD_BANK_STR 'S1',@im_idGuild,@iserverindex GUILD_BANK_STR 'S1','000000','01'  
	//	GUILD BANK 저장하기 ex ) GUILD_BANK_STR 'U1',@im_idGuild,@iserverindex,@im_nGoldGuild,@im_apIndex,@im_dwObjIndex,@im_GuildBank GUILD_BANK_STR 'U1','000001','01',0,'$','$','$' 
			


		g_GuildMng.m_AddRemoveLock.Enter( theLineFile );

		CGuild*			pGuild = pUser->GetGuild();
		if( pGuild )
		{
			CItemElem itemElem	= *pItemElem;
			itemElem.m_nItemNum		= (short)nItemNum;
			if ( pGuild->m_GuildBank.Add( &itemElem ) )
			{
				LogItemInfo aLogItem;
				aLogItem.Action = "W";
				aLogItem.SendName = pUser->GetName();
				aLogItem.RecvName = "GUILDBANK";
				aLogItem.WorldId = pUser->GetWorld()->GetID();
				aLogItem.Gold = pUser->GetGold();
				aLogItem.Gold2 = pUser->GetGold();
				aLogItem.ItemNo = itemElem.m_dwSerialNumber;
				aLogItem.ItemName = itemElem.GetProp()->szName;
				aLogItem.itemNumber = nItemNum;
				aLogItem.nAbilityOption = itemElem.GetAbilityOption();
#ifdef __S0910_NEWITEM_LOG
				aLogItem.nItemResist = itemElem.m_bItemResist;
				aLogItem.nResistAbilityOption = itemElem.m_nResistAbilityOption;
				aLogItem.Negudo = int((float)itemElem.m_nHitPoint * 100 / (float)itemElem.GetProp()->dwEndurance );
#endif // __S0910_NEWITEM_LOG
				OnLogItem( aLogItem );
//				OnLogItem( "W", pUser->GetName(), "GUILDBANK", pUser->GetWorld()->GetID(), pUser->GetGold(), pUser->GetGold(),  itemElem.m_dwSerialNumber, (DWORD)0, (char*)itemElem.GetProp()->szName, nItemNum, itemElem.m_nAbilityOption, 0 );
#ifdef __ITEMNUM1025
				pUser->RemoveItem( ITYPE_ITEM, nId, nItemNum );
#else	// __ITEMNUM1025
				pUser->RemoveItem( ITYPE_ITEM, nId, (BYTE)nItemNum, TRUE );
#endif	// __ITEMNUM1025

				//	TRANS서버에 Item Update명령을 보낸다.
				//	To do..
#ifdef __SL0722
				UpdateGuildBank( pGuild, GUILD_PUT_ITEM, 0, pUser->m_idPlayer, &itemElem, 0, nItemNum );
#else // __SL0722
				UpdateGuildBank( pGuild, GUILD_PUT_ITEM, 0, pUser->m_idPlayer, itemElem.m_dwItemId );
#endif // __SL0722

				pUser->AddPutItemGuildBank( &itemElem );
				g_UserMng.AddPutItemElem( pUser, &itemElem );
			}
			else
			{
				pUser->AddDefinedText( TID_GAME_GUILDBANKFULL, "" );		// 길드창고가 꽉찼시유~
			}
		}

		g_GuildMng.m_AddRemoveLock.Leave( theLineFile );

		pUser->Unlock( theLineFile );	// unlock1
	}
}

void CDPSrvr::OnGetItemGuildBank( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	BYTE nId, mode;
	DWORD dwItemNum;
	
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	
	if( IsValidObj( (CObj*)pUser ) )
	{
		prj.m_AddRemoveLock.Enter( theLineFile );
		pUser->Lock( theLineFile );	// lock1
		
		ar >> nId >> dwItemNum >> mode;
		if (mode == 0) // Gold를 길드창고에서 빼낼때
		{
			int nGold = (int)dwItemNum;
			if( nGold <= 0 || CanAdd( pUser->GetGold(), nGold) == FALSE )
			{
				pUser->Unlock( theLineFile );	// unlock1
				prj.m_AddRemoveLock.Leave( theLineFile );
				return;
			}

			g_GuildMng.m_AddRemoveLock.Enter( theLineFile );
			
			CGuild*	pGuild = pUser->GetGuild();
			if (pGuild && pGuild->IsGetPenya(pUser->m_idPlayer))
			{
				if( nGold > pGuild->m_nGoldGuild )
				{
					g_GuildMng.m_AddRemoveLock.Leave( theLineFile );
					pUser->Unlock( theLineFile );	// unlock1
					prj.m_AddRemoveLock.Leave( theLineFile );
					return;
				}

				//pUser->m_dwGold += nGold;
				pUser->AddGold( nGold, FALSE );
				pGuild->m_nGoldGuild -= nGold;
				pUser->AddGetGoldGuildBank( nGold, 0, pUser->m_idPlayer, 0 );	// 0은 업데이트 시킨 클라에게 
				pGuild->DecrementMemberContribution( pUser->m_idPlayer, nGold, 0 );
				UpdateGuildBank(pGuild, GUILD_GET_PENYA, 1, pUser->m_idPlayer, NULL, nGold );

				LogItemInfo aLogItem;
				aLogItem.Action = "Y";
				aLogItem.SendName = "GUILDBANK";
				aLogItem.RecvName = pUser->GetName();
				aLogItem.WorldId = pUser->GetWorld()->GetID();
				aLogItem.Gold = pUser->GetGold() - nGold;
				aLogItem.Gold2 = pUser->GetGold();
				aLogItem.ItemName = "SEED";
				aLogItem.itemNumber = nGold;
				OnLogItem( aLogItem );

				CGuildMember*	pMember;
				CUser*			pUsertmp;
				map<u_long, CGuildMember*>::iterator i = pGuild->m_mapPMember.begin();
				for( ; i != pGuild->m_mapPMember.end(); ++i )
				{
					pMember		= i->second;
					pUsertmp	= (CUser*)prj.GetUserByID( pMember->m_idPlayer );
					if( IsValidObj( pUsertmp ) && pUsertmp != pUser )
					{
						pUsertmp->AddGetGoldGuildBank( nGold, 2, pUser->m_idPlayer, 0 );	// 2는 업데이트 해야할 클라이게
					}
				}

				g_DPCoreClient.SendGuildMsgControl_Bank_Penya( pUser, nGold, 2, 0 ); 	// 2는 업데이트 해야할 다른 월드서버의 클라이언트
			}
			//	Core 서버에 전 서버에 업데이트 되야함을 알린다.
			g_GuildMng.m_AddRemoveLock.Leave( theLineFile );
		}
		else if (mode == 1) // 아이템을 길드창고에서 빼낼때
		{
			g_GuildMng.m_AddRemoveLock.Enter( theLineFile );

			CGuild*			pGuild = pUser->GetGuild();
			if (pGuild && pGuild->IsGetItem(pUser->m_idPlayer))
			{
				CItemElem* pItemElem	= pGuild->m_GuildBank.GetAtId( nId );
				
				if( NULL == pItemElem )
				{
					g_GuildMng.m_AddRemoveLock.Leave( theLineFile );
					pUser->Unlock( theLineFile );	// unlock1
					prj.m_AddRemoveLock.Leave( theLineFile );
					return;
				}
				
				if( dwItemNum > pItemElem->m_nItemNum )
					dwItemNum = pItemElem->m_nItemNum;
				if( dwItemNum < 1 )
					dwItemNum	= 1;
				
				CItemElem itemElem		= *pItemElem;
				itemElem.m_nItemNum		= dwItemNum;

				if( pUser->m_Inventory.Add( &itemElem ) )
				{
				
					if (pItemElem->m_nItemNum > dwItemNum)
						pItemElem->m_nItemNum -= dwItemNum;
					else 
						pGuild->m_GuildBank.RemoveAtId( nId );
				
#ifdef __SL0722
					UpdateGuildBank(pGuild, GUILD_GET_ITEM, 0, pUser->m_idPlayer, &itemElem, 0, dwItemNum );
#else // __SL0722
					UpdateGuildBank(pGuild, GUILD_GET_ITEM, pUser->m_idPlayer, itemElem.m_dwItemId );
#endif // __SL0722
					LogItemInfo aLogItem;
					aLogItem.Action = "Y";
					aLogItem.SendName = "GUILDBANK";
					aLogItem.RecvName = pUser->GetName();
					aLogItem.WorldId = pUser->GetWorld()->GetID();
					aLogItem.Gold = pUser->GetGold();
					aLogItem.Gold2 = pUser->GetGold();
					aLogItem.ItemNo = itemElem.m_dwSerialNumber;
					aLogItem.ItemName = itemElem.GetProp()->szName;
					aLogItem.itemNumber = dwItemNum;
					aLogItem.nAbilityOption = itemElem.GetAbilityOption();
#ifdef __S0910_NEWITEM_LOG
					aLogItem.nItemResist = itemElem.m_bItemResist;
					aLogItem.nResistAbilityOption = itemElem.m_nResistAbilityOption;
					aLogItem.Negudo = int((float)itemElem.m_nHitPoint * 100 / (float)itemElem.GetProp()->dwEndurance );
#endif // __S0910_NEWITEM_LOG
					
					OnLogItem( aLogItem );
				
					// 클라이언트에게 아이템이 인벤토리에 추가됨을 알린다.
					pUser->AddGetItemGuildBank( &itemElem );
					// 자신을 제외한 모든 클라이언트에게 알려준다.
					g_UserMng.AddGetItemElem( pUser, &itemElem );
				}
				else
				{
					// 꽉차서 넣을수 가 없음. 메세지 처리
					pUser->AddBankIsFull();
				}
			}
			g_GuildMng.m_AddRemoveLock.Leave( theLineFile );
		}
		
		
		pUser->Unlock( theLineFile );	// unlock1

		prj.m_AddRemoveLock.Leave( theLineFile );
	}
}


void CDPSrvr::OnGuildBankMoveItem( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize)
{
	BYTE nSrcIndex, nDestIndex;
	
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( (CObj*)pUser ) )
	{
		ar >> nSrcIndex >> nDestIndex;
		
		//		CMclAutoLock	Lock( pUser->m_AccessLock );
		pUser->Lock( theLineFile );	// lock1
		g_GuildMng.m_AddRemoveLock.Enter( theLineFile );
		
		// 길드 창고의 아이템을 스왑한다.
		CGuild* pGuild = pUser->GetGuild();
		if ( pGuild )
		{
			pGuild->m_GuildBank.Swap( nSrcIndex, nDestIndex );

			// 모든 클라이언트에게 길드창고에서 아이템이 이동했음을 알려준다.

			// 길드창고를 업데이트한다.
			UpdateGuildBank(pGuild, 4); // 4번은 아이템이 스왑된것임
		}
		
		g_GuildMng.m_AddRemoveLock.Leave( theLineFile );
		pUser->Unlock( theLineFile );	// unlock1
	}
}

#ifdef __SL0722
#ifdef __ITEMNUM1025
void CDPSrvr::UpdateGuildBank(CGuild* p_GuildBank, int p_Mode, BYTE cbUpdate, u_long idPlayer, CItemElem* pItemElem, DWORD dwPenya, short nItemCount )
#else	// __ITEMNUM1025
void CDPSrvr::UpdateGuildBank(CGuild* p_GuildBank, int p_Mode, BYTE cbUpdate, u_long idPlayer, CItemElem* pItemElem, DWORD dwPenya, int nItemCount )
#endif	// __ITEMNUM1025
#else // __SL0722
void CDPSrvr::UpdateGuildBank(CGuild* p_GuildBank, int p_Mode, BYTE cbUpdate, u_long idPlayer, DWORD dwItemId, DWORD dwPenya )
#endif // __SL0722
{
	BEFORESENDDUAL( ar, PACKETTYPE_GUILD_BANK_UPDATE, DPID_UNKNOWN, DPID_UNKNOWN );

	if (p_GuildBank)
	{
		ar << p_GuildBank->m_idGuild;
		ar << p_GuildBank->m_nGoldGuild;
		p_GuildBank->m_GuildBank.Serialize(ar);
		ar << cbUpdate;	// 멤버의 공헌페냐를 업뎃해야하는가? 
		ar << idPlayer;
		ar << p_Mode;
#ifdef __SL0722
		if( pItemElem == NULL )
		{
			ar << (DWORD)0;
			ar << (int)0;
			ar << (DWORD)0;
		}
		else
		{
			ar << pItemElem->m_dwItemId;
			ar << pItemElem->GetAbilityOption();
			ar << pItemElem->m_dwSerialNumber;
		}		
		ar << nItemCount;
#else __SL0722
		ar << dwItemId;
#endif // __SL0722
		ar << dwPenya;

		SEND( ar, &g_dpDBClient, DPID_SERVERPLAYER );
		
	//	g_DPCoreClient.
	}
	else
	{
		
	}
}

#endif

#ifdef __SSVRBANK
void CDPSrvr::OnGetItemBank( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	BYTE nSlot, nId;
#ifdef __ITEMNUM1025
	short nItemNum;
#else	// __ITEMNUM1025
	BYTE nItemNum;
#endif	// __ITEMNUM1025
	
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	
	if( IsValidObj( (CObj*)pUser ) )
	{
		//		CMclAutoLock	Lock( pUser->m_AccessLock );
		pUser->Lock( theLineFile );	// lock1

		ar >> nSlot >> nId >> nItemNum;
		if( nSlot >= 3 )	// .masq//: SEC-06
		{
			pUser->Unlock( theLineFile );
			return;
		}
#ifdef __S1105_BANKOPEN
		if( pUser->m_idPlayerBank[nSlot] != 0 )
#else // __S1105_BANKOPEN
		if( pUser->m_nSlot == nSlot || ( pUser->m_idPlayerBank[nSlot] != 0 && ( pUser->IsSMMode( SM_BANK15 ) || pUser->IsSMMode( SM_BANK30 ) ) ) )
#endif // __S1105_BANKOPEN
		{
			CItemElem* pItemElem	= pUser->m_Bank[nSlot].GetAtId( nId );
			
			if( NULL == pItemElem )
			{
				pUser->Unlock( theLineFile );	// unlock1
				return;
			}

#ifdef __S050504_QUESTITEM
			if( pUser->m_nSlot != nSlot && pItemElem->GetProp()->dwItemKind3 == IK3_QUEST )
			{
				pUser->Unlock( theLineFile );	// unlock1
				return;
			}
#endif // __S050504_QUESTITEM
			
			if( nItemNum > pItemElem->m_nItemNum )
				nItemNum = pItemElem->m_nItemNum;
			if( nItemNum < 1 )
				nItemNum	= 1;
			
			if( MAX_INVENTORY > pUser->m_Inventory.GetCount() )
			{
				CItemElem itemElem	= *pItemElem;
				itemElem.m_nItemNum		= nItemNum;
				pUser->AddGetItemBank( &itemElem );			// 유저에게 전송
				pUser->m_Inventory.Add( &itemElem );		// 인벤에 넣기

				LogItemInfo aLogItem;
				aLogItem.Action = "G";
				aLogItem.SendName = "BANK";
				aLogItem.RecvName = pUser->GetName();
				aLogItem.WorldId = pUser->GetWorld()->GetID();
				aLogItem.Gold = pUser->GetGold();
				aLogItem.Gold2 = pUser->GetGold();
				aLogItem.ItemNo = pItemElem->m_dwSerialNumber;
				aLogItem.Negudo = 0;
				aLogItem.ItemName = pItemElem->GetProp()->szName;
				aLogItem.itemNumber = nItemNum;
				aLogItem.nAbilityOption = pItemElem->GetAbilityOption();
				aLogItem.Gold_1 = pUser->m_dwGoldBank[pUser->m_nSlot];
#ifdef __S0910_NEWITEM_LOG
				aLogItem.nSlot = nSlot;
				aLogItem.nItemResist = pItemElem->m_bItemResist;
				aLogItem.nResistAbilityOption = pItemElem->m_nResistAbilityOption;
				aLogItem.Negudo = int((float)pItemElem->m_nHitPoint * 100 / (float)pItemElem->GetProp()->dwEndurance );
#endif // __S0910_NEWITEM_LOG
				OnLogItem( aLogItem );
				pUser->UpdateItemBank( nSlot, nId, UI_NUM, pItemElem->m_nItemNum - nItemNum );		// 은행에 빼기및 전송
			}
			else
			{
				// 꽉차서 넣을수 가 없음. 메세지 처리
				pUser->AddBankIsFull();
			}
		}		
		pUser->Unlock( theLineFile );	// unlock1
	}
}

void CDPSrvr::OnPutGoldBank( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpbuf, u_long uBufSize )
{
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	DWORD dwGold;
	BYTE nSlot;
	ar >> nSlot >> dwGold;
	if( nSlot >= 3 )	// .masq//: SEC-06
		return;
	
	int nGold = dwGold;
	if( nGold <= 0 )
		return;

	if( IsValidObj( (CObj*)pUser ) )
	{
		//		CMclAutoLock	Lock( pUser->m_AccessLock );
		pUser->Lock( theLineFile );	// lock1
		
	#ifdef __S1105_BANKOPEN
		if( pUser->m_idPlayerBank[nSlot] != 0 )
	#else // __S1105_BANKOPEN
		if( pUser->m_nSlot == nSlot || ( pUser->m_idPlayerBank[nSlot] != 0 && ( pUser->IsSMMode( SM_BANK15 ) || pUser->IsSMMode( SM_BANK30 ) ) ) )
	#endif // __S1105_BANKOPEN
		{
			if( nGold > pUser->GetGold() )
				nGold = pUser->GetGold();
			
			// 은행돈이 overflow되지 않게 한다.
			if( CanAdd(pUser->m_dwGoldBank[nSlot], nGold) )
			{
				LogItemInfo aLogItem;
				aLogItem.Action = "P";
				aLogItem.SendName = pUser->GetName();
				aLogItem.RecvName = "BANK";
				aLogItem.WorldId = pUser->GetWorld()->GetID();
				aLogItem.Gold = pUser->GetGold();
				aLogItem.Gold2 = pUser->GetGold() - nGold;
				aLogItem.ItemName = "SEED";
				aLogItem.itemNumber = nGold;
				aLogItem.Gold_1 = pUser->m_dwGoldBank[pUser->m_nSlot];
			#ifdef __S0910_NEWITEM_LOG
				aLogItem.nSlot1 = nSlot;
			#endif // __S0910_NEWITEM_LOG
				OnLogItem( aLogItem );
				
				//pUser->m_dwGoldBank[nSlot]	+= nGold;
				//pUser->m_dwGold -= nGold;
				
				pUser->m_dwGoldBank[nSlot] += nGold;
				pUser->AddGold( -nGold, FALSE );
				
				pUser->AddPutGoldBank( nSlot, pUser->GetGold(), pUser->m_dwGoldBank[nSlot] );
			}
		}		
		pUser->Unlock( theLineFile );	// unlock1
	}
}

void CDPSrvr::OnGetGoldBank( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpbuf, u_long uBufSize )
{
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );

	DWORD dwGold;
	BYTE nSlot;
	ar >> nSlot >> dwGold;
	if( nSlot >= 3 )	// .masq//: SEC-06
		return;

	int nGold = dwGold;		
	if( nGold <= 0 )
		return;

	if( IsValidObj( (CObj*)pUser ) )
	{
		//		CMclAutoLock	Lock( pUser->m_AccessLock );
		pUser->Lock( theLineFile );	// lock1
		
	#ifdef __S1105_BANKOPEN
		if( pUser->m_idPlayerBank[nSlot] != 0 )
	#else // __S1105_BANKOPEN
		if( pUser->m_nSlot == nSlot || ( pUser->m_idPlayerBank[nSlot] != 0 && ( pUser->IsSMMode( SM_BANK15 ) || pUser->IsSMMode( SM_BANK30 ) ) ) )
	#endif // __S1105_BANKOPEN
		{
			if( nGold > pUser->m_dwGoldBank[nSlot] )
				nGold = pUser->m_dwGoldBank[nSlot];

			if( CanAdd(pUser->GetGold(), nGold) )
			{
				LogItemInfo aLogItem;
				aLogItem.Action = "G";
				aLogItem.SendName = "BANK";
				aLogItem.RecvName = pUser->GetName();
				aLogItem.WorldId = pUser->GetWorld()->GetID();
				aLogItem.Gold = pUser->GetGold();
				aLogItem.Gold2 = pUser->GetGold() + nGold;
				aLogItem.ItemName = "SEED";
				aLogItem.itemNumber = nGold;
				aLogItem.Gold_1 = pUser->m_dwGoldBank[pUser->m_nSlot];
			#ifdef __S0910_NEWITEM_LOG
				aLogItem.nSlot = nSlot;
			#endif // __S0910_NEWITEM_LOG
				OnLogItem( aLogItem );
				
//				pUser->m_dwGold += nGold;
//				pUser->m_dwGoldBank[nSlot]	-= nGold;
				pUser->AddGold( nGold, FALSE );
				pUser->m_dwGoldBank[nSlot] -= nGold;
				
				pUser->AddPutGoldBank( nSlot, pUser->GetGold(), pUser->m_dwGoldBank[nSlot] );		
			}
		}		
		pUser->Unlock( theLineFile );	// unlock1
	}
}

void CDPSrvr::OnMoveBankItem( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize)
{
}

#else // __SSVRBANK
void CDPSrvr::OnGetItemBank( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	BYTE nId;
#ifdef __ITEMNUM1025
	short nItemNum;
#else	// __ITEMNUM1025
	BYTE nItemNum;
#endif	// __ITEMNUM1025
	
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	
	if( IsValidObj( (CObj*)pUser ) )
	{
//		CMclAutoLock	Lock( pUser->m_AccessLock );
		pUser->Lock( theLineFile );	// lock1
		
		ar >> nId >> nItemNum;
		CItemElem* pItemElem	= pUser->m_Bank.GetAtId( nId );
		
		if( NULL == pItemElem )
		{
			pUser->Unlock( theLineFile );	// unlock1
			return;
		}
 		
		if( nItemNum > pItemElem->m_nItemNum )
			nItemNum = pItemElem->m_nItemNum;
		if( nItemNum < 1 )
			nItemNum	= 1;

		if( MAX_INVENTORY > pUser->m_Inventory.GetCount() )
		{
			DWORD dwItemId = pItemElem->m_dwItemId;

			CItemElem itemElem	= *pItemElem;
			itemElem.m_nItemNum		= nItemNum;
			pUser->AddGetItemBank( &itemElem );
			pUser->m_Inventory.Add( &itemElem );

			LogItemInfo aLogItem;
			aLogItem.Action = "G";
			aLogItem.SendName = "BANK";
			aLogItem.RecvName = pUser->GetName();
			aLogItem.WorldId = pUser->GetWorld()->GetID();
			aLogItem.Gold = pUser->GetGold();
			aLogItem.Gold2 = pUser->GetGold();
			aLogItem.ItemNo = pItemElem->m_dwSerialNumber;
			aLogItem.ItemName = pItemElem->GetProp()->szName;
			aLogItem.itemNumber = nItemNum;
			aLogItem.nAbilityOption = pItemElem->GetAbilityOption();
			aLogItem.Gold_1 = pUser->m_dwGoldBank;
#ifdef __S0910_NEWITEM_LOG
			aLogItem.nItemResist = itemElem.m_bItemResist;
			aLogItem.nResistAbilityOption = itemElem.m_nResistAbilityOption;
#endif // __S0910_NEWITEM_LOG
			OnLogItem( aLogItem );
//			OnLogItem( "G", "BANK", pUser->GetName(), pUser->GetWorld()->GetID(), pUser->GetGold(), pUser->GetGold(),  pItemElem->m_dwSerialNumber, (DWORD)0, (char*)pItemElem->GetProp()->szName, (short)nItemNum, pItemElem->m_nAbilityOption, pUser->m_dwGoldBank );
			pUser->UpdateItemBank( nId, UI_NUM, pItemElem->m_nItemNum - nItemNum );
		}
		else
		{
			// 꽉차서 넣을수 가 없음. 메세지 처리
			pUser->AddBankIsFull();
		}

		pUser->Unlock( theLineFile );	// unlock1
	}
}

void CDPSrvr::OnPutGoldBank( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpbuf, u_long uBufSize )
{
	DWORD dwGold;
	ar >> dwGold;
	int nGold = dwGold;
	if( nGold <= 0 )
		return;

	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );	
	if( IsValidObj( (CObj*)pUser ) )
	{
//		CMclAutoLock	Lock( pUser->m_AccessLock );
		pUser->Lock( theLineFile );	// lock1
		
		if( nGold > pUser->GetGold() )
			nGold = pUser->GetGold();

		if( nGold > 0 )
		{
			LogItemInfo aLogItem;
			aLogItem.Action = "P";
			aLogItem.SendName = pUser->GetName();
			aLogItem.RecvName = "BANK";
			aLogItem.WorldId = pUser->GetWorld()->GetID();
			aLogItem.Gold = pUser->GetGold();
			aLogItem.Gold2 = pUser->GetGold() - nGold;
			aLogItem.ItemName = "SEED";
			aLogItem.itemNumber = nGold;
			aLogItem.Gold_1 = pUser->m_dwGoldBank;
			OnLogItem( aLogItem );
			
//			pUser->m_dwGoldBank	+= nGold;
//			pUser->m_dwGold -= nGold;
			pUser->m_dwGoldBank	+= nGold;
			pUser->AddGold( -nGold, FALSE );
			
			pUser->AddPutGoldBank( pUser->GetGold(), pUser->m_dwGoldBank );
		}
		pUser->Unlock( theLineFile );	// unlock1
	}
}

void CDPSrvr::OnGetGoldBank( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpbuf, u_long uBufSize )
{
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	
	if( IsValidObj( (CObj*)pUser ) )
	{
		DWORD dwGold;
		ar >> dwGold;
		int nGold = dwGold;		
//		CMclAutoLock	Lock( pUser->m_AccessLock );
		pUser->Lock( theLineFile );	// lock1

		if( nGold > pUser->m_dwGoldBank )
			nGold = pUser->m_dwGoldBank;

		if( nGold > 0 )
		{
			LogItemInfo aLogItem;
			aLogItem.Action = "G";
			aLogItem.SendName = "BANK";
			aLogItem.RecvName = pUser->GetName();
			aLogItem.WorldId = pUser->GetWorld()->GetID();
			aLogItem.Gold = pUser->GetGold();
			aLogItem.Gold2 = pUser->GetGold() + nGold;
			aLogItem.ItemName = "SEED";
			aLogItem.itemNumber = nGold;
			aLogItem.Gold_1 = pUser->m_dwGoldBank;
			OnLogItem( aLogItem );

//			pUser->m_dwGold += dwGold;
//			pUser->m_dwGoldBank	-= dwGold;
			pUser->AddGold( nGold, FALSE );
			pUser->m_dwGoldBank	-= nGold;
			
			pUser->AddPutGoldBank( pUser->GetGold(), pUser->m_dwGoldBank );		
		}

		pUser->Unlock( theLineFile );	// unlock1
	}
}


void CDPSrvr::OnMoveBankItem( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize)
{
/*	BYTE nSrcIndex, nDestIndex;
	
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( (CObj*)pUser ) )
	{
		ar >> nSrcIndex >> nDestIndex;

//		CMclAutoLock	Lock( pUser->m_AccessLock );
		pUser->Lock( theLineFile );	// lock1
		pUser->SwapItemBank( nSrcIndex, nDestIndex );
		pUser->Unlock( theLineFile );	// unlock1
		pUser->AddMoveBankItem( nSrcIndex, nDestIndex );
	}
*/
}

#endif // __SSVRBANK

void CDPSrvr::OnChangeBankPass( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	char szLastPass[10] ={0,};
	char szNewPass[10] ={0,};
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( (CObj*)pUser ) )
	{
		ar.ReadString( szLastPass, sizeof( szLastPass ) );
		ar.ReadString( szNewPass, sizeof( szNewPass ) );

		if( strlen( szLastPass ) > 4 || strlen( szNewPass ) != 4 ||	// .masq//: SEC-09 new password is exactly 4 digits
			szNewPass[0] < '0' || szNewPass[0] > '9' || szNewPass[1] < '0' || szNewPass[1] > '9' || szNewPass[2] < '0' || szNewPass[2] > '9' || szNewPass[3] < '0' || szNewPass[3] > '9' )
		{
			WriteError( "%s %d, %s, %s", __FILE__, __LINE__, szLastPass, szNewPass );
			return;
		}

//		CMclAutoLock	Lock( pUser->m_AccessLock );
		pUser->Lock( theLineFile );	// lock1
		// 여기서 비밀번호 확인작업
		if( 0 == strcmp( szLastPass, pUser->m_szBankPass ) )
		{
			// 패스워드가 바꿨으므로 DB와 클라이언트에 게 바뀠다고 보내줌
//			strncpy( pUser->m_szBankPass, szNewPass, 4 );
			strcpy( pUser->m_szBankPass, szNewPass );
			g_dpDBClient.SendChangeBankPass( pUser->GetName(), szNewPass, pUser->m_idPlayer );
			pUser->AddChangeBankPass( 1 );
		}
		else
		{
			// 다시 입력하라고 알려줌
			// 패스워드가 틀렸음
			pUser->AddChangeBankPass( 0 );
		}
		pUser->Unlock( theLineFile );	// unlock1
	}
}

void CDPSrvr::OnConfirmBank( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	char szPass[10] ={0,};
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( (CObj*)pUser ) )
	{
		if( pUser->m_pVendor )
			return;
		if( pUser->m_pTrader )
			return;
		if( pUser->m_fVending )
			return;
		if( pUser->m_bGuildBank )
			return;

//		CMclAutoLock	Lock( pUser->m_AccessLock );
		// 여기서 비밀번호 확인작업
		ar.ReadString( szPass, sizeof( szPass ) );

		pUser->Lock( theLineFile );	// lock1
		if( 0 == strcmp( szPass, pUser->m_szBankPass ) )
		{
			// 비밀번호를 확인 하였으므로 은행을 열수 잇게 해줌
			pUser->m_bBank = TRUE;
			pUser->AddconfirmBankPass( 1 );
		}
		else
		{
			// 다시 입력하라고 알려줌
			// 패스워드가 틀렸음
			pUser->AddconfirmBankPass( 0 );
		}
		pUser->Unlock( theLineFile );	// unlock1
	}
}

void CDPSrvr::OnSfxHit( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	int idSfxHit;
	int nMagicPower;
	DWORD dwAtkFlags, dwSkill;
	OBJID idAttacker;
	int	nParam;
	int	nDmgCnt;	// 일반적으론 0, 지속데미지의 경우 첫빵이후는 1이상이 넘어온다. 이경우는 데미지의 10%만 준다.
	float fDmgAngle, fDmgPower;

	PSfxHit pSfxHit		= NULL;
	CMover* pAttacker	= NULL;

	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1

#ifdef __ON_ERROR
	int nOnError	= 0;
	DWORD dwState, dwStateFlag;
	CMover* pErrorMover		= NULL;

	try
	{
#endif	// __ON_ERROR

	ar >> idSfxHit >> nMagicPower >> dwSkill >> idAttacker >> nDmgCnt >> fDmgAngle >> fDmgPower;		// idAttacker가 NULL_ID면 어태커를 dpidUser로 한다.

#ifdef __ON_ERROR
	nOnError	= 1;
#endif	// __ON_ERROR
//	CMclAutoLock	Lock( prj.m_AddRemoveLock );	// 2004/05/25

	if( idAttacker == NULL_ID )
		pAttacker = g_UserMng.GetUser( dpidCache, dpidUser );
	else
		pAttacker = prj.GetMover( idAttacker );

#ifdef __ON_ERROR
	nOnError	= 2;
#endif	// __ON_ERROR

	if( IsValidObj( (CObj*)pAttacker ) ) 
	{
#ifdef __ON_ERROR
	nOnError	= 3;
#endif	// __ON_ERROR
		pSfxHit		= pAttacker->m_sfxHitArray.GetSfxHit( idSfxHit );
		if( pSfxHit ) 
		{
#ifdef __ON_ERROR
			nOnError	= 4;
#endif	// __ON_ERROR
			CMover* pTarget	= prj.GetMover( pSfxHit->objid );
			if( IsInvalidObj( pTarget ) )			// 이미 없어진 타겟이면 
			{
				pAttacker->Lock( theLineFile );	// lock2
				pAttacker->m_sfxHitArray.RemoveSfxHit( idSfxHit, TRUE );		// SfxHit 없애줌.
				pAttacker->Unlock( theLineFile );	// unlock2
				prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
				return;
			}
#ifdef __ON_ERROR
			nOnError	= 5;
#endif	// __ON_ERROR

			BOOL bAble	= TRUE;

			if( !g_eLocal.GetState( EVE_STEAL ) )
			{
				if( pAttacker->IsSteal( pTarget ) )	// pTarget을 스틸한거면 데미지 주지 않음.
					bAble = FALSE;
			}
#ifdef __ON_ERROR
			nOnError	= 6;
#endif	// __ON_ERROR리
			
			if( bAble )
			{
				pTarget->Lock( theLineFile );	// lock3
#ifdef __ON_ERROR
				pErrorMover		= pTarget;
				nOnError	= 7;
				dwState		= pTarget->m_pActMover->GetState();
				dwStateFlag		= pTarget->m_pActMover->GetStateFlag();
#endif	// __ON_ERROR
//				nParam = nMagicPower;
//				if( dwSkill != NULL_ID )	// 스킬발사체인경우. 파라메터 세팅
//					nParam	|= (dwSkill << 16);
				nParam = pTarget->m_pActMover->MakeParamDamage( nMagicPower, (int)dwSkill, nDmgCnt );
				if( pTarget->IsLive() )
				{
#ifdef __NEWATTACK0922
					//몬스터가 원거리 발사체를 경우도 공격성공률을 적용하여 계산한다.
					if( pSfxHit->dwAtkFlags & AF_GENERIC )
					{						
						if( pAttacker->GetAttackResult( pTarget, 0 ) == FALSE )
							pSfxHit->dwAtkFlags = AF_MISS;
					}
#endif // __NEWATTACK0922

#ifdef __XSKILL1216
					if( IsSkillAttack(pSfxHit->dwAtkFlags) )
					{
						// 스킬 효과를 적용.(내부에 데미지도 포함되어 있다)
						LPSKILL pSkill = pAttacker->GetSkill( dwSkill );		// 공격자의 스킬레벨을 알기 위해...
						if( pSkill )
						{
							ItemProp *pSkillProp;
							AddSkillProp *pAddSkillProp;
							BOOL bSuccess = pAttacker->GetSkillProp( &pSkillProp, &pAddSkillProp, dwSkill, pSkill->dwLevel, "OnSfxHit" );
							if( bSuccess )
								pAttacker->DoApplySkill( pTarget, pSkillProp, pAddSkillProp, nParam );
							

//							ItemProp* pSkillProp = prj.GetSkillProp( dwSkill );		// 스킬의 프로퍼티꺼냄
//							if pSkillProp )
//							{
//								AddSkillProp* pAddSkillProp = prj.GetAddSkillProp( pSkillProp->dwSubDefine, pSkill->dwLevel );
//								if( pAddSkillProp )
//								{
//									pAttacker->DoApplySkill( pTarget, pSkillProp, pAddSkillProp, nParam );
//										
//								}
//							}
						} else
							Error( "OnSfxHit : skill=%d를 가지지 않음", dwSkill );
					} else
						pTarget->m_pActMover->SendDamage( pSfxHit->dwAtkFlags, pAttacker->GetId(), nParam );
#else // xSkill1216
					// 데미지 주고
					pTarget->m_pActMover->SendDamage( pSfxHit->dwAtkFlags, pAttacker->GetId(), nParam );
#endif // not xSkill1216
//#ifdef __XUZHU
//					if( pAttacker->IsPlayer() )
//						((CUser *)pAttacker)->AddCorrReq( pTarget );	// 요청한 클라에게 선택된 오브젝트의 정보를 보냄.
//#endif
					if( fDmgPower )		// 밀리는 속성이 있는거면.
						AngleToVectorXZ( &pTarget->m_pActMover->m_vDeltaE, fDmgAngle, fDmgPower );   

				}
				pTarget->Unlock( theLineFile );	// unlock3
#ifdef __ON_ERROR
				pErrorMover		= NULL;
#endif	// __ON_ERROR
			}
#ifdef __ON_ERROR
			nOnError	= 8;
#endif	// __ON_ERROR
			BOOL bForce = FALSE;
			if( pTarget->IsDie() )
				bForce = TRUE;

			pAttacker->Lock( theLineFile );
			pAttacker->m_sfxHitArray.RemoveSfxHit( idSfxHit, bForce );	// 데미지를 주지 않았더라도 이건 해줘야 한다.
			pAttacker->Unlock( theLineFile );
		}
//		else
//		{
//			Message( "CDPSrvr::OnSfxHit:%s SfxID(%d)를 꺼내는데 실패함 %d %d %d", pAttacker->GetName(), idSfxHit, nMagicPower, dwSkill, nDmgCnt );
//		}
	}
#ifdef __ON_ERROR
	}
	catch( ... )
	{
		if( pErrorMover )
		{
			pErrorMover->Unlock( theLineFile );	// unlock3
			if( pSfxHit && pAttacker )
			{
				WriteError( "OnSfxHit(): %d, %d, %d, %d, %s, %08x, %08x, %s, %08x, %08x, %08x, %08x, %x",
					pSfxHit->dwAtkFlags,
					dwSkill,
					idAttacker,
					pErrorMover->GetId(),
					pAttacker->GetName(),
					pAttacker->m_pActMover->GetState(),
					pAttacker->m_pActMover->GetStateFlag(),
					pErrorMover->GetName(),
					dwState,
					dwStateFlag,
					pErrorMover->m_pActMover->GetState(),
					pErrorMover->m_pActMover->GetStateFlag(),
					pErrorMover->m_pModel );
			}
		}
	}
#endif	// __ON_ERROR

	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
}

void CDPSrvr::OnSfxID( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	OBJID	idTarget;
	int	  idSfxHit;
	DWORD	dwType,	dwSkill;
	int		nMaxDmgCnt;
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( (CObj*)pUser ) )
	{
		ar >> idTarget >> idSfxHit >> dwType >> dwSkill >> nMaxDmgCnt;
		pUser->Lock( theLineFile );	// lock
		int nRet = pUser->m_sfxHitArray.Add( idSfxHit, idTarget, dwType, dwSkill, nMaxDmgCnt );		// 클라로부터 받은 idSfx를 어레이에 추가시켜둠.
		if( nRet == -1 )
			Message( "CDPSrvr::OnSfxID:%s가 Add를 실패함 %d", pUser->GetName(), dwSkill );
		pUser->Unlock( theLineFile );	// unlock
		// 이건 주위유저들에게 날려줄 필요 없다.
		//		g_UserMng.AddUseSkill( (CMover*)pUser, wType, wId, objid, idSfxHit );
	}
}

// 공격이 빗나가서 저절로 없어졌을때 삭제 명령.
void CDPSrvr::OnSfxClear( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	OBJID	idMover = NULL_ID;
	int	  idSfxHit;

	ar >> idSfxHit;
#ifdef __XRANGECLEAR
	ar >> idMover;
#endif

	CMover *pMover;

	prj.m_AddRemoveLock.Enter( theLineFile );
	
	if( idMover == NULL_ID )
		pMover = g_UserMng.GetUser( dpidCache, dpidUser );
	else
		pMover = prj.GetMover( idMover );

	if( IsValidObj( pMover ) )
	{
		pMover->Lock( theLineFile );
		pMover->m_sfxHitArray.RemoveSfxHit( idSfxHit, TRUE );
		pMover->Unlock( theLineFile );
	}

	prj.m_AddRemoveLock.Leave( theLineFile );
}


void CDPSrvr::OnMeleeAttack( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	DWORD dwAtkMsg;
	OBJID objid;
	int nParam2, nParam3;
	ar >> dwAtkMsg >> objid >> nParam2 >> nParam3;

	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( (CObj*)pUser ) )
	{
#ifdef __DEADLOCK__
		if( pUser->GetIndex() == 0 )
		{
			WriteError( "PACKETTYPE_MELEE_ATTACK" );
			return;
		}
#endif	// __DEADLOCK__

//		CMclAutoLock	Lock( prj.m_AddRemoveLock );
		prj.m_AddRemoveLock.Enter( theLineFile );	// lock1

		CMover* pTargetObj	= prj.GetMover( objid );
		if( IsValidObj( (CObj*)pTargetObj ) )
		{
//			if( pUser->IsPosAttrDif( pTargetObj ) )
//			{
//				prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
//				return;
//			}
			pUser->Lock( theLineFile );	// lock2
			int nRet = pUser->SendActMsg( (OBJMSG)dwAtkMsg, objid, nParam2, nParam3 );
			if( nRet == 0 )
				pUser->m_pActMover->m_qMeleeAtkMsg.AddTail( (OBJMSG)dwAtkMsg, objid, nParam2, nParam3 );
			pUser->Unlock( theLineFile );	// unlock2

			if( nRet != -2 )	// -2는 명령 완전 무시.
			{
//				g_DPCoreClient.SendMeleeAttack( pUser, dwAtkMsg, objid, nParam2, nParam3 );
				g_UserMng.AddMeleeAttack( pUser, dwAtkMsg, objid, nParam2, nParam3 );
			}
		}

		prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
	}
}

void CDPSrvr::OnMeleeAttack2( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	DWORD dwAtkMsg;
	OBJID objid;
	int nParam2, nParam3;
	ar >> dwAtkMsg >> objid >> nParam2 >> nParam3;
	
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( (CObj*)pUser ) )
	{
#ifdef __DEADLOCK__
		if( pUser->GetIndex() == 0 )
		{
			WriteError( "PACKETTYPE_MELEE_ATTACK2" );
			return;
		}
#endif	// __DEADLOCK__
//		CMclAutoLock	Lock( prj.m_AddRemoveLock );
		prj.m_AddRemoveLock.Enter( theLineFile );	// lock1

		CMover* pTargetObj	= prj.GetMover( objid );
		if( IsValidObj( (CObj*)pTargetObj ) )
		{			
			pUser->Lock( theLineFile );	// lock2
			int nRet = pUser->SendActMsg( (OBJMSG)dwAtkMsg, objid, nParam2, nParam3 );
#ifdef __BUGFIX_MELEEATTACK1108
			if( nRet == 0 )
				pUser->m_pActMover->m_qMeleeAtkMsg.AddTail( (OBJMSG)dwAtkMsg, objid, nParam2, nParam3 );
#endif	// __BUGFIX_MELEEATTACK1108
			pUser->Unlock( theLineFile );	// unlock2
			
			if( nRet != -2 )	// -2는 명령 완전 무시.
				g_UserMng.AddMeleeAttack2( pUser, dwAtkMsg, objid, nParam2, nParam3 );
		}

		prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
	}
}


void CDPSrvr::OnMagicAttack( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	DWORD dwAtkMsg;
	OBJID objid;
	int nParam2, nParam3, nMagicPower, idSfxHit;
	ar >> dwAtkMsg >> objid >> nParam2 >> nParam3 >> nMagicPower >> idSfxHit;

#ifdef __ACROBAT_0504
	nParam2 = 0;		//  m_qMagicAtkMsg에서 nParam2가 0이면 range attack으로 간주된다.
#endif

	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( (CObj*)pUser ) )
	{
//		CMclAutoLock	Lock( prj.m_AddRemoveLock );
		prj.m_AddRemoveLock.Enter( theLineFile );	// lock1

		CMover* pTargetObj	= prj.GetMover( objid );

		if( IsValidObj( (CObj*)pTargetObj ) ) {
//			if( pUser->IsPosAttrDif( pTargetObj ) )
//			{
//				prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
//				return;
//			}

			pUser->Lock( theLineFile );	// lock2
			int nRet = pUser->DoAttackMagic( pTargetObj, nMagicPower, idSfxHit );
			if( nRet == 0 )
				pUser->m_pActMover->m_qMagicAtkMsg.AddTail( (OBJMSG)dwAtkMsg, objid, nParam2, nParam3, nMagicPower, idSfxHit );
			pUser->Unlock( theLineFile );	// unlock2

//			if( nRet != -2 )
//				g_DPCoreClient.SendMagicAttack( pUser, OBJMSG_ATK_MAGIC1, objid, 0, 0, nMagicPower, idSfxHit );
		}

		prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
	}
}

void CDPSrvr::OnRangeAttack( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{	
#ifdef __ACROBAT_0504
	
	DWORD dwAtkMsg;
	OBJID objid;
	DWORD dwItemID;
	int idSfxHit;

	ar >> dwAtkMsg >> objid >> dwItemID >> idSfxHit;

	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( (CObj*)pUser ) )
	{
		CMclAutoLock	Lock( prj.m_AddRemoveLock );

		CMover* pTargetObj	= prj.GetMover( objid );

		if( IsValidObj( (CObj*)pTargetObj ) ) 
		{
			pUser->Lock( theLineFile );		// lock2
			if( pUser->DoAttackRange( pTargetObj, dwItemID, idSfxHit ) == 0 )
				pUser->m_pActMover->m_qMagicAtkMsg.AddTail( (OBJMSG)dwAtkMsg, objid, 1, dwItemID, 0, idSfxHit );
			pUser->Unlock( theLineFile );	// unlock2
		}
	}
#endif //__ACROBAT_0504
}

void CDPSrvr::OnTeleSkill(CAr& ar, DPID dpidCache, DPID dpidUser, LPBYTE, u_long)
{
    D3DXVECTOR3 destination;
    ar >> destination;
    if (ar.IsOverrun()) return;
    CMclAutoLock lock(prj.m_AddRemoveLock);
    CUser* user = g_UserMng.GetUser(dpidCache, dpidUser);
    if (!IsValidObj(user)) return;
    CMclAutoLock userLock(user->m_AccessLock);
    if (user->m_bBlinkPermit) user->TryAuthorizedBlink(destination);
    else user->QueueBlinkIfCasting(destination);
}

void CDPSrvr::OnUseSkill( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	WORD wType, wId;
	OBJID objid;
	int	 nUseType = 0;
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( (CObj*)pUser ) )
	{
		if( pUser->m_fVending )
		{
			// #
			return;
		}

		ar >> wType >> wId >> objid >> nUseType;
        if (ar.IsOverrun()) return;
		prj.m_AddRemoveLock.Enter( theLineFile );
		pUser->Lock( theLineFile );	// lock
        pUser->m_bPendingBlink = FALSE;
        pUser->m_bBlinkPermit = FALSE;
		BOOL fSuccess	= pUser->DoUseSkill( wType, wId, objid, (SKILLUSETYPE)nUseType );
		pUser->Unlock( theLineFile );	// unlock
		prj.m_AddRemoveLock.Leave( theLineFile );
//		g_UserMng.AddUseSkill( (CMover*)pUser, wType, wId, objid );	// DoUseSkill내부에서 전송했음.
		if( TRUE == fSuccess )
		{
//			g_DPCoreClient.SendUseSkill( (CMover*)pUser, wType, wId, objid, nUseType );	// 이건 안쪽으로 옮길필요가?.
		}
		else	// 서버에서 UseSkill을 실패하면 그것을 그 클라한테 알려줘야 한다.
		{
			pUser->AddHdr( GETID( pUser ), SNAPSHOTTYPE_CLEAR_USESKILL );
		}
	}
}

void CDPSrvr::OnSetTarget( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	OBJID idTarget;
	BYTE bClear;
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( (CObj*)pUser ) )
	{
		ar >> idTarget >> bClear;	// idTarget은 MOVER라고 가정하자.
		prj.m_AddRemoveLock.Enter( theLineFile );

		if( bClear == 2 )		// 2 : 타겟잡은놈을 기억.
			pUser->m_idSetTarget = idTarget;
		if( bClear < 2 )		// 0 / 1 : 타겟잡은놈에게 나를 기록 / 타겟잡은놈에게서 나를 지움.
		{
			CMover *pTarget = prj.GetMover( idTarget );		// 타겟의 포인터
			if( IsValidObj( pTarget ) )
			{
				pTarget->Lock( theLineFile );	// lock
				if( bClear )	// 타겟이 해제됬�?
				{
					if( pTarget->m_idTargeter == pUser->GetId() )	// 자기가 잡았던 타겟만 자기가 풀수있다.
					{
						pTarget->m_idTargeter = NULL_ID;
//0819					pTarget->m_idAttacker = NULL_ID;		// 타겟은 풀어도 어태커는 여전히 가지고 있어야 한다.
					}
				}
				else
				{
					if( pTarget->m_idTargeter == NULL_ID )			// 타겟잡은 사람이 없을때만 타게터를 박을 수 있다. 0819
						pTarget->m_idTargeter = pUser->GetId();		// pUser가 타겟을 잡았다.
				}

				pTarget->Unlock( theLineFile );	// unlock
			}
		}
		prj.m_AddRemoveLock.Leave( theLineFile );
	}
}

/*
BOOL CDPSrvr::Parse( CUser* pUser, LPCSTR lpChat )
{
static	\
	char	lpCommand[512][1024], lpString[1024], lpPhrase[1024];

//	parse
	char* lpCmdLine		= (char*)lpChat;
	StringTrimLeft( lpCmdLine );	// mov ptr
	StringTrimRight( lpCmdLine );	// '\0'
	
//	Phrase
	int l	= StringFind( lpCmdLine, '%' );
	int r	= StringReverseFind( lpCmdLine, '%' );

	lpPhrase[0]		= '\0';
	if( l != r && lpCmdLine[0] == '-' )
	{
		strncpy( lpPhrase, lpCmdLine + l + 1, r - l - 1 );
		lpPhrase[r - l - 1]	= '\0';
	}

	u_long uCmdSize		= 0;
	char* lptmp		= lpCmdLine;
	BOOL bPhrase		= FALSE;
	int i;

//	Command
	while( 1 )
	{
		i	= StringFind( lptmp, ' ' );
		if( i < 0 )
		{
			if( *lptmp == '%' )
				bPhrase		= TRUE;
			if( !bPhrase )
				strcpy( lpCommand[uCmdSize++], lptmp );
			if( bPhrase && lptmp[strlen( lptmp ) - 1] == '%' )
			{
				strcpy( lpCommand[uCmdSize++], lpPhrase );
				bPhrase		= FALSE;
			}
			break;
		}
		else
		{
			strncpy( lpString, lptmp, i );
			lpString[i]	= '\0';
			if( *lptmp == '%' )
				bPhrase		= TRUE;
			if( !bPhrase )
				strcpy( lpCommand[uCmdSize++], lpString );
			lptmp	+= i;
			StringTrimLeft( lptmp );
			if( bPhrase && lpString[strlen( lpString ) - 1] == '%' && StringFind( lptmp, '%' ) < 0 )
			{
				strcpy( lpCommand[uCmdSize++], lpPhrase );
				bPhrase		= FALSE;
			}
		}
	}

	if( !uCmdSize || lpCmdLine[0] != '-' )
		return FALSE;

//	process
	if( !strcmp( lpCommand[0], "-w" ) )
	{
		if( uCmdSize == 4 )
		{
			TCHAR lpszWorld[64];
			int x, z;

			strcpy( lpszWorld, lpCommand[1] );
			x	= atoi( lpCommand[2] );
			z	= atoi( lpCommand[3] );
			
			pUser->Replace( lpszWorld, D3DXVECTOR3( (FLOAT)x, 0, (FLOAT)z ) );
		}
	}

	else if( !strcmp( lpCommand[0], "-nw" ) )
	{
		if( uCmdSize == 5 )
		{
			OBJID objid;
			TCHAR lpszWorld[64];
			int x, z;

			objid	= atoi( lpCommand[1] );
			strcpy( lpszWorld, lpCommand[2] );
			x	= atoi( lpCommand[3] );
			z	= atoi( lpCommand[4] );

			CMclAutoLock	Lock( prj.m_AddRemoveLock );

			CMover* pMover	= prj.GetMover( objid );
			if( IsValidObj( (CObj*)pMover ) && pMover->IsPlayer() == FALSE ) 
			{
				pMover->Replace( lpszWorld, D3DXVECTOR3( (FLOAT)x, 0, (FLOAT)z ), pUser->m_dpidCache );
			}
		}
	}

	else if( !strcmp( lpCommand[0], "-n" ) )
	{
		if(  uCmdSize == 3 )
		{
			DWORD dwObjIndex	= atoi( lpCommand[1] );
			int num		= atoi( lpCommand[2] );

			int i = 0;
for( i = 0; i < num; i++ )
			{
				CObj* pObj	= CreateObj( NULL, OT_MOVER, dwObjIndex );
				pObj->SetPos( pUser->GetPos() );
				pObj->InitMotion( pObj->m_dwMotion );
				pObj->UpdateLocalMatrix();
				pUser->GetWorld()->AddObj( pObj, TRUE );
			}
		}
		return TRUE;
	}
	else if( !strcmp( lpCommand[0], "-i" ) )
	{
		if( uCmdSize == 2 )
		{
			int nIndex	= atoi( lpCommand[1] );

//			CMclAutoLock	Lock( prj.m_AddRemoveLock );

			ItemProp* pItemProp		= prj.GetItemProp( nIndex );
			if( pItemProp ) {
				pUser->CreateItem( pItemProp->dwItemKind1, NULL_ID, (DWORD)nIndex, 0x01 );
			}
			return TRUE;
		}
	}
	return FALSE;
}
*/	

/*
inline void CDPSrvr::DeliverBuffer( CCtrl *pCtrl, LPBYTE lpBuf, u_long uBufSize )
{
#ifdef __EH
	return;
#endif	// __EH

	chASSERT( pCtrl );

	NEARBY( pCtrl, nWorldSrvr );
	if( nWorldSrvr > 0 )
		g_DPCoreClient.Deliver( pCtrl->GetId(), lpBuf, uBufSize, (WORD)nWorldSrvr );
}
*/
/*  - CCtrl로 옮겨짐
inline BOOL CDPSrvr::IsPosAttrDif( CCtrl* pCtrl, CWorld* pWorld, D3DXVECTOR3 & vPos )
{
	int nPosAttr	= pCtrl->GetPosAttr();
	if( nPosAttr < 0 || nPosAttr != pWorld->GetPosAttr( vPos ) )
		return TRUE;
	return FALSE;
}

inline BOOL CDPSrvr::IsPosAttrDif( CCtrl* pCtrl1, CCtrl* pCtrl2 )
{
	int nPosAttr	= pCtrl1->GetPosAttr();
	if( nPosAttr < 0 || nPosAttr != pCtrl2->GetPosAttr() )
		return TRUE;
	return FALSE;
}
*/
void CDPSrvr::OnSnapshot( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	BYTE c, nHdr;
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( (CObj*)pUser ) )
	{
		ar >> c;
		while( c-- )
		{
			ar >> nHdr;
			switch( nHdr )
			{
				case SNAPSHOTTYPE_DESTPOS:	OnPlayerDestPos( ar, pUser );	break;
				default:
					{
						// handler not found
						ASSERT( 0 );
						break;
					}
			}
		}
		//DeliverBuffer( pUser, lpBuf, uBufSize );
	}
}

void CDPSrvr::OnPlayerPos( CAr & ar, CUser* pUser )
{
	D3DXVECTOR3 vPos, vDelta;
	ar >> vPos >> vDelta;

//	CMclAutoLock	Lock( pUser->m_AccessLock );
	pUser->Lock( theLineFile );	// lock1
	pUser->SetPos( vPos );
	pUser->m_pActMover->m_vDelta	= vDelta;
	pUser->Unlock( theLineFile );	// unlock1
}

void CDPSrvr::OnPlayerDestPos( CAr & ar, CUser* pUser )
{
	//TRACE( "OnPlayerDestPos()\n" );
	D3DXVECTOR3 vPos;
	BYTE fForward;
#ifdef __J0520
	VECTOR v1;
	ar.Read( &v1, sizeof(VECTOR) );
	vPos.x	= (float)v1.x / 100.0f;		vPos.y	= (float)v1.y / 100.0f;		vPos.z	= (float)v1.z / 100.0f;
	fForward	= (BOOL)(v1.r != 0);
#else	// __J0520
	ar >> vPos >> fForward;
#endif	// __J0520

#ifdef __BUGFIX_BOT0415
	FLOAT d;
	ar >> d;
	D3DXVECTOR3 vOut	= pUser->GetPos() - vPos;
	FLOAT d1	= D3DXVec3LengthSq( &vOut );
	if( fabs( (double)d1-d ) > 100 )
	{
		pUser->ClearDest();
		pUser->ClearDestAngle();
		memset( &pUser->m_CorrAction, 0, sizeof(CORR_ACTION) );
		g_UserMng.AddSetPos( pUser, pUser->GetPos() );
		return;
	}
#endif	// __BUGFIX_BOT0415

	bool bForward = (fForward != 0);

	pUser->Lock( theLineFile );	// lock
	pUser->m_pActMover->DefaultSet();
	pUser->BehaviorActionForceSet();	// 명령이 행동 명령이면 강제 동기하고, 무빙 명령이면 무시한다.
	pUser->SetDestPos( vPos, bForward );
	pUser->Unlock( theLineFile );	// unlock
#ifdef __J0520
	g_UserMng.AddSetDestPos( pUser, v1 );
#else	// __J0520
	g_UserMng.AddSetDestPos( pUser, vPos, bForward );
#endif	// __J0520
}

void CDPSrvr::OnPlayerDestAngle( CAr & ar, CUser* pUser )
{
	float fDestAngle;
	BYTE fLeft;
	ar >> fDestAngle >> fLeft;

	pUser->Lock( theLineFile );	// lock
	pUser->SetDestAngle( fDestAngle, (bool)(fLeft != 0) );
	pUser->Unlock( theLineFile );	// unlock
	g_UserMng.AddSetDestAngle( pUser, fDestAngle, fLeft );
}

void CDPSrvr::OnModifyMode(CAr& ar, DPID dpidCache, DPID dpidUser, LPBYTE, u_long)
{
    DWORD mode;
    BYTE add;
    u_long claimedActor;
    ar >> mode >> add >> claimedActor;
    if (ar.IsOverrun() || add > 1) return;
    CUser* user = g_UserMng.GetUser(dpidCache, dpidUser);
    if (!IsValidObj(user) || !user->IsAuthHigher(AUTH_GAMEMASTER) ||
        claimedActor != user->m_idPlayer) return;
    CMclAutoLock lock(user->m_AccessLock);
    if (add) user->m_dwMode |= mode;
    else user->m_dwMode &= ~mode;
    g_UserMng.AddModifyMode(user);
}


void CDPSrvr::OnSummonPlayer(CAr&, DPID, DPID, LPBYTE, u_long)
{
    // Administrative relocation now arrives on the authenticated Core link.
    // A client echo never establishes permission to choose a destination.
}


void CDPSrvr::OnTeleportPlayer(CAr&, DPID, DPID, LPBYTE, u_long)
{
    // The target World supplies the position directly to Core; no client echo.
}


void CDPSrvr::OnExpUp( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( TRUE == IsValidObj( (CObj*)pUser ) ) {
		DWORD ChackAuthorizy = (DWORD)AUTH_GAMEMASTER;
		if( ChackAuthorizy <= pUser->m_dwAuthorization )
		{
			EXPINTEGER nExp;
			ar >> nExp;

			pUser->Lock( theLineFile );	// lock
			if( pUser->AddExperience( nExp ) )
			{
				g_UserMng.AddSetLevel( pUser, (short)pUser->GetLevel() );
//				g_DPCoreClient.SendSetGrowthLearningPoint( (CMover*)pUser, pUser->m_nRemainGP, pUser->m_nRemainLP );
				pUser->AddSetGrowthLearningPoint( pUser->m_nRemainGP, pUser->m_nRemainLP );
#ifdef __NEWGUILD
				if( pUser->m_idGuild != 0 )
					g_DPCoreClient.SendGuildChangeJobLevel( (CUser*)pUser );
#endif // __NEWGUILD
			}
//			g_DPCoreClient.SendSetExperience( (CMover*)pUser, (DWORD)pUser->m_nExp1, (DWORD)pUser->m_nExp2, (WORD)pUser->m_nLevel );
			pUser->AddSetExperience( pUser->GetExp1(), pUser->GetExp2(), (WORD)pUser->m_nLevel );
			pUser->Unlock( theLineFile );	// unlock
		}
	}
}

void	CDPSrvr::OnChangeJob( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	int nJob;
	BOOL bGamma = TRUE;
	ar >> nJob;
#ifdef __S050524_SM_ITEM
	ar >> bGamma;
#endif // __S050524_SM_ITEM

	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( TRUE == IsValidObj( ( CObj* )pUser ) )
	{
		pUser->Lock( theLineFile );	// lock
		if( bGamma )
		{			
#ifdef __11_MONTH_JOB_PRO
			if( pUser->IsBaseJob() )	// 1차 전직
#else // __11_MONTH_JOB_PRO
			if( FALSE == pUser->IsExpert() )
#endif // __11_MONTH_JOB_PRO
			{
				if( pUser->GetLevel() != MAX_JOB_LEVEL )
				{
					pUser->AddDefinedText( TID_GAME_CHGJOBLEVEL15 ); // "레벨 15가 되야 전직할수 있습니다"
					pUser->Unlock( theLineFile );	// unlock
					return;
				}			
				
				if( pUser->AddChangeJob( nJob ) )
				{
					( (CUser*)pUser )->AddSetChangeJob( nJob );
					g_UserMng.AddNearSetChangeJob( (CMover*)pUser, nJob, &pUser->m_aJobSkill[MAX_JOB_SKILL] );
					g_dpDBClient.SendLogLevelUp( (CUser*)pUser, 4 );
					g_DPCoreClient.SendPartyMemberJob( (CUser*)pUser );
					g_DPCoreClient.SendFriendChangeJob( (CUser*)pUser );
#ifdef __NEWGUILD
					if( pUser->m_idGuild != 0 )
						g_DPCoreClient.SendGuildChangeJobLevel( (CUser*)pUser );
#endif // __NEWGUILD
					pUser->Unlock( theLineFile );	// unlock
					return;
				}
				
			}
#ifdef __11_MONTH_JOB_PRO
			else
			if( pUser->IsExpert() )
			{
				if( pUser->GetLevel() < MAX_JOB_LEVEL + MAX_EXP_LEVEL )
				{
					pUser->AddDefinedText( TID_LIMIT_CHANGEJOBLEVEL, "" );	// 60레벨이 되야 전직을 할수 있습니다
					pUser->Unlock( theLineFile );	// unlock
					return;
				}
				
				if( pUser->AddChangeJob( nJob ) )
				{
					( (CUser*)pUser )->AddSetChangeJob( nJob );
					g_UserMng.AddNearSetChangeJob( (CMover*)pUser, nJob, &pUser->m_aJobSkill[MAX_JOB_SKILL] );
					g_dpDBClient.SendLogLevelUp( (CUser*)pUser, 4 );
					g_DPCoreClient.SendPartyMemberJob( (CUser*)pUser );
					g_DPCoreClient.SendFriendChangeJob( (CUser*)pUser );
#ifdef __NEWGUILD
					if( pUser->m_idGuild != 0 )
						g_DPCoreClient.SendGuildChangeJobLevel( (CUser*)pUser );
#endif // __NEWGUILD
					pUser->Unlock( theLineFile );	// unlock
					return;
				}
			}
#endif // __11_MONTH_JOB_PRO
		}
		else
		{
#ifdef __S050524_SM_ITEM
			CItemElem* pItemElem = pUser->m_Inventory.GetAtItemId( II_SYS_SYS_SCR_CHACLA );
			if( pItemElem == NULL || pUser->IsBaseJob() || pUser->GetJob() == nJob ) 
			{	// 인벤토리에 아이템이 없거나 방랑자거나 같은 직업을 바구려면 리턴
				pUser->Unlock( theLineFile );	// unlock
				return;
			}
			if( pUser->IsExpert() )
			{
				if( JOB_VAGRANT == nJob || MAX_EXPERT <= nJob)	// Expert 계열이 아니면 리턴
				{
					pUser->Unlock( theLineFile );	// unlock
					return;
				}
			}
			else
			{
				if( nJob < MAX_EXPERT || MAX_PROFESSIONAL <= nJob )	// Pro 계열이 아니면 리턴
				{
					pUser->Unlock( theLineFile );	// unlock
					return;
				}
			}

			for( DWORD dwParts = 0; dwParts < MAX_HUMAN_PARTS; dwParts++ )
			{
				if( dwParts == PARTS_HEAD || dwParts == PARTS_HAIR || dwParts == PARTS_RIDE )
					continue;
#ifdef __VOPTEQUIP
				CItemElem* pArmor	= pUser->m_Inventory.GetEquip( dwParts );
				if( pArmor )
				{
					pUser->Unlock( theLineFile );	// unlock
					return;
				}
#else	// __VOPTEQUIP
				DWORD dwId	= pUser->m_adwEquipment[dwParts];
				if( dwId != NULL_ID )
				{
					CItemElem* pArmor	= pUser->m_Inventory.GetAtId( dwId );
					if( pArmor )
					{
						pUser->Unlock( theLineFile );	// unlock
						return;
					}
				}
#endif	// __VOPTEQUIP
			}

			pUser->InitLevel( nJob, pUser->GetLevel(), FALSE );
			ItemProp* pItemProp = pItemElem->GetProp();
			if( pItemProp && pItemProp->dwSfxObj3 != -1 )
				g_UserMng.AddCreateSfxObj((CMover *)pUser, pItemElem->GetProp()->dwSfxObj3, pUser->GetPos().x, pUser->GetPos().y, pUser->GetPos().z);
			pUser->AddDefinedText( TID_GAME_CHANGECLASS, "%s", prj.m_aJob[pUser->GetJob()].szName );
			
			// 상용화 아이템 사용 로그 삽입
#ifdef __CHARGEDITEM0728
			g_dpDBClient.SendLogSMItemUse( "1", pUser, pItemElem, pItemProp );
#endif // __CHARGEDITEM0728
			
			pUser->RemoveItem( (BYTE)pItemElem->m_dwItemType, (BYTE)pItemElem->m_dwObjId, 1 );
#endif // __S050524_SM_ITEM
		}
		pUser->Unlock( theLineFile );	// unlock
	}
}

void	CDPSrvr::OnLogItem( LogItemInfo & info, CItemElem* pItemElem, int nItemCount )
{
	if( pItemElem != NULL )
	{
#ifdef __S0909_UPGRADEITEM_LOG
		info.ItemNo = pItemElem->m_dwSerialNumber;
		info.ItemName = pItemElem->GetProp()->szName;
		info.itemNumber = nItemCount;
#ifdef __S0910_NEWITEM_LOG
		info.nItemResist = pItemElem->m_bItemResist;
		info.nResistAbilityOption = pItemElem->m_nResistAbilityOption;
		info.nAbilityOption = pItemElem->GetAbilityOption();
		info.Negudo = int((float)pItemElem->m_nHitPoint * 100 / (float)pItemElem->GetProp()->dwEndurance );
#endif // __S0910_NEWITEM_LOG
#endif // __S0909_UPGRADEITEM_LOG
	}

	BEFORESENDDUAL( ar, PACKETTYPE_LOG_ALLITEM, DPID_UNKNOWN, DPID_UNKNOWN );
	ar.WriteString( info.Action );
	ar.WriteString( info.SendName );
	ar.WriteString( info.RecvName );
	ar << info.WorldId;
	ar << info.Gold;
	ar << info.Gold2;
	ar << info.ItemNo; // 아이템 고유번호
	ar << info.Negudo; // 내구도 
	
	ar.WriteString( info.ItemName );
	ar << info.itemNumber;
	ar << info.nAbilityOption;
	ar << info.Gold_1;
	
#ifdef __S0910_NEWITEM_LOG
	ar << info.nSlot;
	ar << info.nSlot1;
	ar << info.nItemResist;
	ar << info.nResistAbilityOption;
#endif // __S0910_NEWITEM_LOG
	
	GETBLOCK( ar, lpBlock, nBlockSize );
	g_dpDBClient.Send( lpBlock, nBlockSize, DPID_SERVERPLAYER );
}
/*
void	CDPSrvr::OnLogItem( const char *Action, const char *SendName, const char *RecvName, DWORD WorldId, DWORD Gold, DWORD Gold2, DWORD ItemNo, DWORD Negudo, char *ItemName, DWORD itemNumber, int nAbilityOption, DWORD Gold_1 )
{
	BEFORESENDDUAL( ar, PACKETTYPE_LOG_ALLITEM, DPID_UNKNOWN, DPID_UNKNOWN );
	ar.WriteString( Action );
	ar.WriteString( SendName );
	ar.WriteString( RecvName );
	ar << WorldId;
	ar << Gold;
	ar << Gold2;
	ar << ItemNo; // 아이템 고유번호
	ar << Negudo; // 내구도 
	
	ar.WriteString( ItemName );
	ar << itemNumber;
	ar << nAbilityOption;
	ar << Gold_1;
	
	GETBLOCK( ar, lpBlock, nBlockSize );
	g_dpDBClient.Send( lpBlock, nBlockSize, DPID_SERVERPLAYER );
}
*/

void CDPSrvr::OnPVendorOpen( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	if( uBufSize > 55 )	// 4 + 4 + 48 - 1		= 55
		return;

	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( (CObj*)pUser ) )
	{
		if( pUser->m_pActMover->IsFly() )
			return;
		if( *pUser->m_szPVendor == '\0' )
		{
			if( pUser->m_fVending == TRUE )	//
			{
				prj.m_AddRemoveLock.Enter( theLineFile );	// lock1

#ifdef __S0920_CHATTING
				g_ChattingMng.NewChattingRoom( pUser->m_idPlayer );
				CChatting * pChatting	= g_ChattingMng.GetChttingRoom( pUser->m_idPlayer );
#endif // __S0920_CHATTING
				
				pUser->Lock( theLineFile );	// lock
				ar.ReadString( pUser->m_szPVendor, sizeof( pUser->m_szPVendor ) );	// 48
				g_UserMng.AddPVendorOpen( pUser );
#ifdef __S0920_CHATTING
				if( pChatting )
				{
#ifdef __S0113_CLOSECHATTINGROOM
					pChatting->m_bState		= TRUE;
#endif // __S0113_CLOSECHATTINGROOM
					if( pChatting->AddChattingMember( pUser->m_idPlayer ) )
						pUser->m_idChatting		= pUser->m_idPlayer;
					pUser->AddNewChatting( pChatting );
				}
#endif // __S0920_CHATTING
				pUser->Unlock( theLineFile );	// unlock

				prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
			}
			else
			{
//				
			}
		}
	}
}

void CDPSrvr::OnPVendorClose( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( (CObj*)pUser ) )
	{
		OBJID objidVendor;
		ar >> objidVendor;
		if( pUser->GetId() == objidVendor )
		{
			pUser->Lock( theLineFile );	// lock
			pUser->CloseVd();
			pUser->Unlock( theLineFile );	// unlock
			g_UserMng.AddPVendorClose( pUser );
#ifdef __S0920_CHATTING
			prj.m_AddRemoveLock.Enter( theLineFile );	// lock1

			CChatting* pChatting = g_ChattingMng.GetChttingRoom( pUser->m_idChatting );
			if( pChatting )
			{
				CUser * pUserBuf;
				int i = 0;
for( i = 0 ; i < pChatting->GetChattingMember() ; ++i )
				{
					pUserBuf	= (CUser*)prj.GetUserByID( pChatting->m_idMember[i] );
					if( pUserBuf )
					{
						// 채팅방이 없어짐
						pUserBuf->AddDeleteChatting();
						pUserBuf->m_idChatting	= 0;
					}
				}
			}
			g_ChattingMng.DeleteChattingRoom( pUser->m_idPlayer );

			prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1

			pUser->m_idChatting		= 0;
#endif // __S0920_CHATTING
		}
		else
		{
			if( pUser->m_pVendor )
			{
				pUser->m_pVendor	= NULL;
				pUser->AddPVendorClose( objidVendor );
#ifdef __S0920_CHATTING
				prj.m_AddRemoveLock.Enter( theLineFile );	// lock1

				CChatting* pChatting	= g_ChattingMng.GetChttingRoom( pUser->m_idChatting );
				if( pChatting )
				{
					CUser * pUserBuf;
					int i = 0;
for( i = 0 ; i < pChatting->GetChattingMember() ; ++i )
					{
						pUserBuf = (CUser*)prj.GetUserByID( pChatting->m_idMember[i] );
						if( pUserBuf )
						{
							// 채팅에서 나감
							pUserBuf->AddRemoveChatting( pUser->m_idPlayer );
						}
					}
					pChatting->RemoveChattingMember( pUser->m_idPlayer );
					pUser->m_idChatting		= 0;
				}

				prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
#endif // __S0920_CHATTING
			}
		}
	}	
}

void CDPSrvr::OnBuyPVendorItem( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	OBJID objidVendor;
	BYTE nItem;
	DWORD dwItemId;
	short nNum;

	ar >> objidVendor >> nItem >> dwItemId >> nNum;

	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( (CObj*)pUser ) )
	{
//		CMclAutoLock	Lock( prj.m_AddRemoveLock );
		prj.m_AddRemoveLock.Enter( theLineFile );	// lock1

		CUser* pPVendor		= prj.GetUser( objidVendor );
		if( IsValidObj( (CObj*)pPVendor ) )
		{
			pPVendor->Lock( theLineFile );	// lock2
			if( *pPVendor->m_szPVendor == '\0' )
			{
//
			}
			else
			{
				if( nItem < MAX_VENDITEM )
				{
					CItemBase* pItemBase	= pPVendor->m_apItemVd[nItem];
					if( pItemBase &&
						pItemBase->m_dwItemId == dwItemId &&
						pItemBase->m_nVend > 0 )
					{
						if( nNum < 1 )
							nNum = 1;
						if( nNum > pItemBase->m_nVend )
							nNum = (short)pItemBase->m_nVend;
						if( pItemBase->m_nCost > 0 && ( pUser->GetGold() < ( nNum * pItemBase->m_nCost ) ) )
							nNum = (short)( pUser->GetGold() / pItemBase->m_nCost );
						if( nNum == 0 )
						{
							pUser->AddDefinedText( TID_GAME_LACKMONEY, "" );
							pPVendor->Unlock( theLineFile );	// unlock2
							prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
							return;
						}
						BOOL f;
						if( pItemBase->m_dwItemType == ITYPE_ITEM )
						{
							CItemElem* pItemElem	= (CItemElem*)pItemBase;
							CItemElem itemElem	= *pItemElem;
							itemElem.m_nItemNum		= nNum;
							itemElem.m_nVend	= 0;
							f	= pUser->CreateItem( &itemElem );
						}
						else
						{
							f	= pUser->CreateItem( pItemBase );
						}
						if( f )
						{
							if( pItemBase->m_dwItemType == ITYPE_ITEM )
							{
								CItemElem* pItemElem	= (CItemElem*)pItemBase;
								LogItemInfo aLogItem;
								aLogItem.Action = "Z";
								aLogItem.SendName = pUser->GetName();
								aLogItem.RecvName = pPVendor->GetName();
								aLogItem.WorldId = pUser->GetWorld()->GetID();
								aLogItem.Gold = pUser->GetGold();
								aLogItem.Gold2 = pUser->GetGold() -( pItemBase->m_nCost * nNum );
								aLogItem.ItemNo = pItemElem->m_dwSerialNumber;
								aLogItem.ItemName = pItemElem->GetProp()->szName;
								aLogItem.itemNumber = nNum;
								aLogItem.nAbilityOption = pItemElem->GetAbilityOption();
								aLogItem.Gold_1 = pPVendor->GetGold();
#ifdef __S0910_NEWITEM_LOG
								aLogItem.nItemResist = pItemElem->m_bItemResist;
								aLogItem.nResistAbilityOption = pItemElem->m_nResistAbilityOption;
								aLogItem.Negudo = int((float)pItemElem->m_nHitPoint * 100 / (float)pItemElem->GetProp()->dwEndurance );
#endif // __S0910_NEWITEM_LOG
								OnLogItem( aLogItem );
								aLogItem.Action = "X";
								aLogItem.SendName = pPVendor->GetName();
								aLogItem.RecvName = pUser->GetName();
								aLogItem.WorldId = pPVendor->GetWorld()->GetID();
								aLogItem.Gold = pPVendor->GetGold();
								aLogItem.Gold2 = pPVendor->GetGold() + ( pItemBase->m_nCost * nNum );
								aLogItem.Gold_1 = pUser->GetGold();
								OnLogItem( aLogItem );
//								OnLogItem( "Z", pUser->GetName(), pPVendor->GetName(), pUser->GetWorld()->GetID(), pUser->GetGold(), pUser->GetGold() -( pItemBase->m_nCost * nNum ),  pItemElem->m_dwSerialNumber, (DWORD)0, (char*)pItemElem->GetProp()->szName, nNum, pItemElem->m_nAbilityOption, pPVendor->GetGold() );
//								OnLogItem( "X", pPVendor->GetName(), pUser->GetName(), pPVendor->GetWorld()->GetID(), pPVendor->GetGold(), pPVendor->GetGold() + ( pItemBase->m_nCost * nNum ),  pItemElem->m_dwSerialNumber, (DWORD)0, (char*)pItemElem->GetProp()->szName, nNum, pItemElem->m_nAbilityOption, pUser->GetGold() );
							}
							pUser->AddGold( -( pItemBase->m_nCost * nNum ) );
							pPVendor->AddGold( pItemBase->m_nCost * nNum );

							pItemBase->m_nVend	-= nNum;
							if( pItemBase->m_nVend <= 0 )
								pPVendor->m_apItemVd[nItem]		= NULL;
							g_UserMng.AddPVendorItemNum( pPVendor, nItem, pItemBase->m_nVend );
#ifdef __ITEMNUM1025
							pPVendor->RemoveItem( (BYTE)pItemBase->m_dwItemType, (BYTE)pItemBase->m_dwObjId, nNum );
#else	// __ITEMNUM1025
							pPVendor->RemoveItem( (BYTE)pItemBase->m_dwItemType, (BYTE)pItemBase->m_dwObjId, (BYTE)nNum, TRUE );
#endif	// __ITEMNUM1025
						}
						else
						{
							pUser->AddDefinedText( TID_GAME_LACKSPACE, "" );
						}
					}
					else
					{
//						
					}
				}
			}
			pPVendor->Unlock( theLineFile );		// unlock2
		}

		prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
	}
}

void CDPSrvr::OnQueryPVendorItem( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( (CObj*)pUser ) )
	{
		if( pUser->m_pTrader )
			return;
		if( pUser->m_pVendor )
			return;
		if( pUser->m_pActMover->IsFly() )
			return;
		OBJID objidVendor;
		ar >> objidVendor;
//		CMclAutoLock	Lock( prj.m_AddRemoveLock );
		prj.m_AddRemoveLock.Enter( theLineFile );	// lock1

		CUser* pPVendor	= prj.GetUser( objidVendor );
		if( IsValidObj( (CObj*)pPVendor ) )
		{
#ifdef __S0113_CLOSECHATTINGROOM
			BOOL bChatting = TRUE;
			CChatting* pChatting = g_ChattingMng.GetChttingRoom( pPVendor->m_idChatting );
			if( pChatting )
			{
				bChatting = pChatting->m_bState;
			}
#endif // __S0113_CLOSECHATTINGROOM
			pPVendor->Lock( theLineFile );	// lock2
			if( *pPVendor->m_szPVendor != '\0' )
			{
				pUser->m_pVendor	= pPVendor;
#ifdef __S0113_CLOSECHATTINGROOM
				pUser->AddPVendorItem( pPVendor, bChatting );
#else // __S0113_CLOSECHATTINGROOM
				pUser->AddPVendorItem( pPVendor );
#endif // __S0113_CLOSECHATTINGROOM
			}
			else
			{
				// 
			}
			pPVendor->Unlock( theLineFile );	// unlock2
		}

		prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
	}
}

void CDPSrvr::OnUnregisterPVendorItem( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( (CObj*)pUser ) )
	{
		if( pUser->m_pTrader != NULL )
			return;
		if( pUser->m_pVendor != NULL )
			return;
		if( *pUser->m_szPVendor != '\0' )
			return;
		BYTE iIndex;
		ar >> iIndex;
		if( iIndex >= MAX_VENDITEM )
			return;

		pUser->Lock( theLineFile );
		CItemBase* pItemBase	= pUser->m_apItemVd[iIndex];
		if( pItemBase )
		{
			pItemBase->m_nVend	= 0;
			pItemBase->m_nCost	= 0;
			pUser->m_apItemVd[iIndex]	= 0;
			pUser->AddUnregisterPVendorItem( iIndex );
		}
		pUser->Unlock( theLineFile );
	}
}

void CDPSrvr::OnRegisterPVendorItem( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( (CObj*)pUser ) )
	{
		if( pUser->m_pTrader != NULL )
			return;
		if( pUser->m_pVendor != NULL )
			return;
		if( *pUser->m_szPVendor != '\0' )
			return;

		BYTE iIndex, nType, nId;
		short nNum;
		int nCost;
		ar >> iIndex >> nType >> nId >> nNum >> nCost;
		if( iIndex >= MAX_VENDITEM )	// .masq//: SEC-08
			return;

		pUser->Lock( theLineFile );	// lock

		CItemBase* pItemBase	= pUser->GetItemId( nType, nId );
		if( pItemBase && pItemBase->m_nVend == 0 )
		{
			if( pItemBase->GetProp()->dwItemKind3 == IK3_QUEST )
			{
#ifdef __JAPAN__
				if( pItemBase->GetProp()->dwID != II_SYS_SYS_QUE_REDSOCKS )
				{
					pUser->Unlock( theLineFile );	// unlock1
					return;
				}
#else //__JAPAN__
				pUser->Unlock( theLineFile );	// unlock1
				return;
#endif //__JAPAN__
			}

			if( pItemBase->GetProp()->dwItemKind3 == IK3_EVENTMAIN )
			{
				pUser->Unlock( theLineFile );	// unlock
				return;
			}

#ifdef __S0701
			if( pItemBase->GetProp()->dwItemKind3 == IK3_CLOAK  && ((CItemElem*)pItemBase)->m_idGuild != 0 )
			{
				pUser->Unlock( theLineFile );	// unlock
				return;
			}
#endif // __S0701

#ifdef __EVE_FLY0621
			if( pItemBase->m_dwItemId == II_RID_RID_BOR_EVEINSHOVER || pItemBase->m_dwItemId == II_RID_RID_BOR_LADOLF )
			{
				pUser->Unlock( theLineFile );	// unlock
				return;
			}
#endif // __EVE_FLY0621

			if( pItemBase->m_dwItemType == ITYPE_ITEM )
			{
				if( pUser->m_Inventory.IsEquip( pItemBase->m_dwObjId ) )
				{
					//
					pUser->Unlock( theLineFile );	// unlock
					return;
				}
				CItemElem* pItemElem	= (CItemElem*)pItemBase;
				if( nNum < 1 )	nNum	= 1;
				if( nNum > pItemElem->m_nItemNum )
					nNum	= pItemElem->m_nItemNum;
			}
			if( nCost < 0 )	nCost	= 0;

			ItemProp* pItemProp	= pItemBase->GetProp();
			if( (DWORD)nCost > pItemProp->dwCost * 100 )
			{
				pUser->Unlock( theLineFile );
				return;
			}

			pUser->m_fVending	= TRUE;
			pUser->m_apItemVd[iIndex]	= pItemBase;
			pItemBase->m_nVend	= nNum;
			pItemBase->m_nCost	= nCost;
			pUser->AddRegisterPVendorItem( iIndex, nType, nId, nNum, nCost );
		}

		pUser->Unlock( theLineFile );	// unlock
	}
}

#ifdef __J0324
void CDPSrvr::OnMotion( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( (CObj*)pUser ) )
	{
#ifdef __DEADLOCK__
		if( pUser->GetIndex() == 0 )
		{
			WriteError( "PACKETTYPE_MOTION" );
			return;
		}
#endif	// __DEADLOCK__
		DWORD dwMsg;
		ar >> dwMsg;

		pUser->Lock( theLineFile );
		if( pUser->SendActMsg( (OBJMSG)dwMsg ) == 1 )
		{
			pUser->ClearDest();
			pUser->ClearDestAngle();
			memset( &pUser->m_CorrAction, 0, sizeof(CORR_ACTION) );
//
			g_UserMng.AddMotion( pUser, dwMsg );
		}
		else
//			g_UserMng.AddMotion( pUser, OBJMSG_NONE );
			pUser->AddMotionError();
		pUser->Unlock( theLineFile );
	}
}
#endif	// __J0324

#ifdef __J0323
void CDPSrvr::OnRepairItem( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( (CObj*)pUser ) )
	{
		BYTE c, nId;
		ar >> c;

		if( c == 0 )
			return;

		CItemElem* apItemRepair[MAX_REPAIRINGITEM];
		int		anRepair[MAX_REPAIRINGITEM];
		memset( anRepair, 0, sizeof(int) * MAX_REPAIRINGITEM );

		CItemElem* pItemElem;
		int nCost	= 0;
		int i = 0;
		for( i = 0; i < c; i++ )
		{
			apItemRepair[i]		= NULL;
			ar >> nId;
			pItemElem	= pUser->m_Inventory.GetAtId( nId );
			if( pItemElem )
			{
				ItemProp* pItemProp	= pItemElem->GetProp();
				if( pItemProp )
				{
					if( pItemProp->dwItemKind2 >= IK2_WEAPON_HAND && pItemProp->dwItemKind2 <= IK2_ARMORETC )
					{
						int nRepair	= 100 - ( ( pItemElem->m_nHitPoint * 100 ) / pItemProp->dwEndurance );
						if( nRepair == 0 )
							continue;
						nCost	+= nRepair * ( pItemProp->dwCost / 1000 + 1 );
						apItemRepair[i]		= pItemElem;
						anRepair[i]		= nRepair;
					}
				}
			}
		}

		if( pUser->GetGold() < nCost )
		{
			return;
		}

		for( i = 0; i < c; i++ )
		{
			if( apItemRepair[i] )
			{
				pUser->UpdateItem( ITYPE_ITEM, (BYTE)apItemRepair[i]->m_dwObjId, UI_HP, apItemRepair[i]->GetProp()->dwEndurance );
				pUser->UpdateItem( ITYPE_ITEM, (BYTE)apItemRepair[i]->m_dwObjId, UI_RN, apItemRepair[i]->m_nRepairNumber + anRepair[i] );
			}
		}
		pUser->AddGold( -nCost );
		pUser->AddDefinedText( TID_GAME_REPAIRITEM );
	}
}
#endif	// __J0323

void CDPSrvr::OnSetHair( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	BYTE nHair, nR, nG, nB;
	int nCost;
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( (CObj*)pUser ) )
	{
		ar >> nHair >> nR >> nG >> nB;// >> nCost;
		nCost	= CMover::GetHairCost( (CMover*)pUser, nR, nG, nB, nHair );
		pUser->Lock( theLineFile );	// lock
		if( pUser->GetGold() < nCost )
		{
			pUser->Unlock( theLineFile );	// unlock
			pUser->AddDefinedText( TID_GAME_LACKMONEY, "" );
			return;
		}

		pUser->SetHair( nHair );
		float r, g, b;
		r	= (float)nR / 255.0f;
		g	= (float)nG / 255.0f;
		b	= (float)nB / 255.0f;
		pUser->SetHairColor( r, g, b );
		pUser->AddGold( -( nCost ) );
		pUser->Unlock( theLineFile );	// unlock
		g_UserMng.AddSetHair( pUser, nHair, nR, nG, nB );
	}
}

void CDPSrvr::OnBlock( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	BYTE nGu;
	u_long uidPlayerTo, uidPlayerFrom;
	char szNameTo[MAX_NAME] = {0,};
	char szNameFrom[MAX_NAME] = {0,};
	ar >> nGu;
	ar.ReadString( szNameTo, sizeof( szNameTo ) );
	ar.ReadString( szNameFrom, sizeof( szNameFrom ) );

//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1

	uidPlayerTo = prj.GetPlayerID( szNameTo );
	uidPlayerFrom = prj.GetPlayerID( szNameFrom );

	if( uidPlayerTo > 0 && uidPlayerFrom > 0 )
		g_DPCoreClient.SendBlock( nGu, uidPlayerTo, szNameTo, uidPlayerFrom );

	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
}

void CDPSrvr::OnSkillFlag( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	int nSkill;
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( (CObj*)pUser ) )
	{
		ar >> nSkill;
		LPSKILL pSkill = pUser->GetSkill( nSkill );
		if( pSkill )
		{
			pSkill->bStop  = !(pSkill->bStop);
			pUser->AddSkillFlag( nSkill, pSkill->bStop );
		}
	}	
}

DWORD WhatEleCard( DWORD dwLV, DWORD dwItemType )
{
	switch( dwItemType )
	{
		case SAI79::FIRE:
			return ( dwLV <= 4 ) ? II_GEN_MAT_ELE_TOUCH: II_GEN_MAT_ELE_FLAME;
		case SAI79::WATER:
			return ( dwLV <= 4 ) ? II_GEN_MAT_ELE_LAKE: II_GEN_MAT_ELE_RIVER;
		case SAI79::ELECTRICITY:
			return ( dwLV <= 4 ) ? II_GEN_MAT_ELE_VOLTAGE: II_GEN_MAT_ELE_GENERATOR;
		case SAI79::EARTH:
			return ( dwLV <= 4 ) ? II_GEN_MAT_ELE_STONE: II_GEN_MAT_ELE_DESERT;
		case SAI79::WIND:
			return ( dwLV <= 4 ) ? II_GEN_MAT_ELE_GALE: II_GEN_MAT_ELE_CYCLON;
		default:
			return 0;
	}
}

/*
DWORD GetPiercingPrcent( DWORD dwObjid, DWORD dwlV )
{
	switch( dwlV )
	{
		case 1:
			( dwObjid == II_GEN_MAT_DIE_EIGHT ) ? 
	}
}
*/
void CDPSrvr::OnPiercingSize( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize)
{
#ifdef __PIERCING_SM_TIME
	DWORD dwId1, dwId2, dwId3;
	
	ar >> dwId1;
	ar >> dwId2;
	ar >> dwId3;
	
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( (CObj*)pUser ) )
	{
		// 인벤토리에 있는지 장착되어 있는지 확인을 해야 함
		pUser->Lock( theLineFile );	// lock1
		
		CItemElem* pItemElem0	= pUser->m_Inventory.GetAtId( dwId1 );
		CItemElem* pItemElem1	= pUser->m_Inventory.GetAtId( dwId2 );
		CItemElem* pItemElem2	= pUser->m_Inventory.GetAtId( dwId3 );
		
		if( !pItemElem0 || !pItemElem1 )
		{
			pUser->Unlock( theLineFile );
			return;
		}
		// 슈트가 아니면 피어싱 불가능
		if( pItemElem0->GetProp()->dwItemKind3 != IK3_SUIT )
		{
			pUser->AddDefinedText( TID_PIERCING_POSSIBLE_ITEM, "" );
			pUser->Unlock( theLineFile );	// unlock1
			return;
		}

		if( pItemElem1->GetProp()->dwItemKind3 != IK3_PIERDICE )
		{
			pUser->AddDefinedText( TID_UPGRADE_ERROR_WRONGUPLEVEL , "" );			
			pUser->Unlock( theLineFile );	// unlock1
			return;					
		}
		
		
		if( pItemElem0->m_piercingInfo.nPiercedSize >= MAX_PIERCING )
		{
			pUser->AddDefinedText( TID_PIERCING_POSSIBLE, "" );
			pUser->Unlock( theLineFile );	// unlock1
			return;
		}
		
		// 피어싱에 필요한 주사위가 아니면 불가능
		if( pItemElem1->GetProp()->dwID != II_GEN_MAT_DIE_EIGHT && pItemElem1->GetProp()->dwID != II_GEN_MAT_DIE_TEN )
		{
			pUser->AddDefinedText( TID_SBEVE_NOTUSEITEM , "" );
			pUser->Unlock( theLineFile );	// unlock1
			return;
		}
		
		// 상용아이템이 아니면 불가능
#ifdef __PIERCING_SM_TIME
		if( pItemElem2 != NULL && pItemElem2->m_bCharged != 1 )
#else // __PIERCING_SM_TIME
	#ifdef __S1201_NEW_SM_CODE
		if( pItemElem2 != NULL && pItemElem2->GetProp()->bCharged != 1 )
	#else // __S1201_NEW_SM_CODE
		if( pItemElem2 != NULL && pItemElem2->GetProp()->dwItemKind1 != IK1_CHARGED )
	#endif // __S1201_NEW_SM_CODE
#endif // __PIERCING_SM_TIME
		{
			pUser->AddDefinedText( TID_SBEVE_NOTUSEITEM , "" );
			pUser->Unlock( theLineFile );	// unlock1
			return;
		}
		
		int n8DicePersent[4] = { 80, 50, 20, 5 };
		int n10DicePersent[4] = { 85, 55, 25, 10 };
		
		int nPersent = 0;
		if( pItemElem1->GetProp()->dwID == II_GEN_MAT_DIE_EIGHT )
		{
			nPersent = n8DicePersent[pItemElem0->m_piercingInfo.nPiercedSize];
		}
		else
		if( pItemElem1->GetProp()->dwID == II_GEN_MAT_DIE_TEN )
		{
			nPersent = n10DicePersent[pItemElem0->m_piercingInfo.nPiercedSize];
		}
		
		//상용아이템 사용시 확률 올려준다.
		// nPersent += ??;
		
		// 실패
		if( xRandom( 100 ) > nPersent )
		{
			// 상용아이템사용시에는 삭제안함~~
			pUser->RemoveItem( ITYPE_ITEM, dwId1, (short)1 );
		}
		else
			// 성공
		{
			// 피어싱을 한다~
			//pItemElem0->m_piercingInfo.nPiercedSize++;
			//pItemElem0->m_piercingInfo.adwItemId[MAX_PIERCING]
			pUser->UpdateItem( ITYPE_ITEM, (BYTE)pItemElem0->m_dwObjId, UI_PIERCING_SIZE, pItemElem0->m_piercingInfo.nPiercedSize + 1 );
			//			pUser->UpdateItem( ITYPE_ITEM, (BYTE)pItemElem0->m_dwObjId, UI_PIERCING, MAKELONG( 위치 , 카드아이디 ) );
		}
		
		// 다이스와 유료아이템 삭제한다.
		pUser->RemoveItem( ITYPE_ITEM, dwId2, (short)1 );
		
		if( dwId3 != NULL_ID )
			pUser->RemoveItem( ITYPE_ITEM, dwId3, (short)1 );
		
		pUser->Unlock( theLineFile );	// unlock1		
	}
#endif //__PIERCING_SM_TIME
}
	
void CDPSrvr::OnPiercing( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize)
{
#ifdef __PIERCING_SM_TIME
	DWORD dwId1, dwId2;
	
	ar >> dwId1;
	ar >> dwId2;
	
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( (CObj*)pUser ) )
	{
		// 인벤토리에 있는지 장착되어 있는지 확인을 해야 함
		pUser->Lock( theLineFile );	// lock1
		
		CItemElem* pItemElem0	= pUser->m_Inventory.GetAtId( dwId1 );
		CItemElem* pItemElem1	= pUser->m_Inventory.GetAtId( dwId2 );
		
		if( !pItemElem0 || !pItemElem1 )
		{
			pUser->Unlock( theLineFile );
			return;
		}

		if( pUser->m_Inventory.IsEquip( dwId1 ) )
		{
			pUser->AddDefinedText( TID_GAME_EQUIPPUT , "" );
			pUser->Unlock( theLineFile );	// unlock1
			return;
		}			

		if( pItemElem1->GetProp()->dwItemKind3 != IK3_SOCKETCARD )
		{
			pUser->AddDefinedText( TID_UPGRADE_ERROR_WRONGUPLEVEL , "" );			
			pUser->Unlock( theLineFile );	// unlock1
			return;					
		}
		
		// 총 피어싱된수와 전체 수를 비교한다.
		PIERCINGINFO piercinginfo = pItemElem1->m_piercingInfo;
		int nSize = piercinginfo.nPiercedSize;
		
		int nCount = 0;
		int j = 0;
	for( j = 0; j < nSize; j++ )
		{
			if( piercinginfo.adwItemId[j] != 0 )
				nCount++;
		}
		
		// 빈곳이 없으면 중단
		if( nCount == nSize )
		{
			//pUser->AddDefinedText(  TID_PIERCING_POSSIBLE_ITEM, "" );
			pUser->Unlock( theLineFile );	// unlock1
			return;
		}
				
		if( pItemElem0->GetProp()->dwItemKind3 != IK3_SUIT )
		{
			pUser->AddDefinedText(  TID_PIERCING_POSSIBLE_ITEM, "" );
			pUser->Unlock( theLineFile );	// unlock1
			return;
		}
		
		if( pUser->Pierce( pItemElem0, pItemElem1->m_dwItemId ) )
		{
			// 아이템 박기 성공~

			// 재료 아이템 삭제
			pUser->RemoveItem( ITYPE_ITEM, dwId2, (short)1 );		
		}
		else
		{
		}

		pUser->Unlock( theLineFile );
	}
#endif //__PIERCING_SM_TIME
}


void CDPSrvr::OnEnchant( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize)
{
#ifdef __YENCHANT_0608
	DWORD dwItemId, dwItemMaterialId;
	
	ar >> dwItemId;
	ar >> dwItemMaterialId;

	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( (CObj*)pUser ) )
	{
		// 인벤토리에 있는지 장착되어 있는지 확인을 해야 함
		pUser->Lock( theLineFile );	// lock1
		
		CItemElem* pItemElem0	= pUser->m_Inventory.GetAtId( dwItemId );
		CItemElem* pItemElem1	= pUser->m_Inventory.GetAtId( dwItemMaterialId );
		
		if( !pItemElem0 || !pItemElem1 )
		{
			pUser->Unlock( theLineFile );	// unlock1
			return;			
		}

		if( pItemElem0->m_nResistSMItemId != 0 ) // 상용화 아이템 적용중이면 불가능
		{
			pUser->AddDefinedText( TID_GAME_NOTUPGRADE , "" );
			pUser->Unlock( theLineFile );	// unlock1
			return;
		}

		if( pUser->m_Inventory.IsEquip( dwItemId ) )
		{
			pUser->AddDefinedText( TID_GAME_EQUIPPUT , "" );
			pUser->Unlock( theLineFile );	// unlock1
			return;
		}	
		
		if( pItemElem1->GetProp()->dwItemKind3 != IK3_ELECARD && pItemElem1->GetProp()->dwItemKind3 != IK3_DICE )
		{
			pUser->AddDefinedText( TID_UPGRADE_ERROR_WRONGUPLEVEL , "" );			
			pUser->Unlock( theLineFile );	// unlock1
			return;					
		}
				
		int nLevDown = 5;
		int nPersent[10] = { 90, 80, 70, 55, 45, 35, 25, 15, 10, 5 };
		
		int*  pAbilityOption = NULL;
		
		// 속성제련은 슈트와, 무기에만 적용
		if( pItemElem1->GetProp()->dwItemKind3 == IK3_ELECARD )
		{
			pAbilityOption = &(pItemElem0->m_nResistAbilityOption);

			if( pAbilityOption == NULL )
			{
				pUser->Unlock( theLineFile );	// unlock1
				return;
			}

			if( pItemElem0->GetProp()->dwItemKind3 == IK3_SUIT ||
				pItemElem0->GetProp()->dwItemKind2 == IK2_WEAPON_MAGIC ||
				pItemElem0->GetProp()->dwItemKind2 == IK2_WEAPON_DIRECT )
			{
				
			}			
			else
			{
				pUser->AddDefinedText( TID_UPGRADE_ERROR_NOELEUPGRADE , "" );			
				pUser->Unlock( theLineFile );	// unlock1
				return;								
			}

			DWORD dwReqCard = WhatEleCard( *pAbilityOption, pItemElem1->GetProp()->eItemType );

			if( pItemElem1->GetProp()->dwID != dwReqCard )
			{
				pUser->AddDefinedText( TID_UPGRADE_ERROR_WRONGUPLEVEL , "" );			
				pUser->Unlock( theLineFile );	// unlock1
				return;					
			}
		}
		else
		// 일반제련은 방어구, 무기
		if( pItemElem1->GetProp()->dwItemKind3 == IK3_DICE )
		{
			pAbilityOption = pItemElem0->GetAbilityOptionPtr();

			if( pAbilityOption == NULL )
			{
				pUser->Unlock( theLineFile );	// unlock1
				return;
			}

			if( pItemElem0->GetProp()->dwItemKind2 == IK2_ARMOR ||
				pItemElem0->GetProp()->dwItemKind2 == IK2_WEAPON_MAGIC ||
				pItemElem0->GetProp()->dwItemKind2 == IK2_WEAPON_DIRECT ||
				pItemElem0->GetProp()->dwItemKind2 == IK2_ARMORETC )
			{

			}
			else
			{
				pUser->AddDefinedText( TID_UPGRADE_CANCLE , "" );			
				pUser->Unlock( theLineFile );	// unlock1
				return;												
			}

			if( *pAbilityOption <= 4 )
			{
				if( pItemElem1->GetProp()->dwID != II_GEN_MAT_DIE_FOUR )
				{
					pUser->AddDefinedText( TID_UPGRADE_ERROR_WRONGUPLEVEL , "" );			
					pUser->Unlock( theLineFile );	// unlock1
					return;					
				}
			}
			else
			{
				if( pItemElem1->GetProp()->dwID != II_GEN_MAT_DIE_SIX )
				{
					pUser->AddDefinedText( TID_UPGRADE_ERROR_WRONGUPLEVEL , "" );			
					pUser->Unlock( theLineFile );	// unlock1
					return;					
				}
			}
		}	
		

		if( *pAbilityOption >= 10 )
		{
			pUser->AddDefinedText( TID_UPGRADE_MAXOVER , "" );			
			pUser->Unlock( theLineFile );	// unlock1
			return;
		}

		// 해당 아이템의 속성, 일반 레벨을 얻어 확율을 꺼낸다.
		// 실패
		if( xRandom( 100 ) > nPersent[*pAbilityOption] )
		{
			// 실패
			// 메세지 출력
			pUser->AddDefinedText( TID_UPGRADE_FAIL, "" );
			pUser->AddPlaySound( SND_INF_UPGRADEFAIL );
			g_UserMng.AddCreateSfxObj((CMover *)pUser, XI_GEN_MONSTER_SPAWN01, pUser->GetPos().x, pUser->GetPos().y, pUser->GetPos().z);

			// 렙따 상황이면 랩따를...
			if( *pAbilityOption >= nLevDown )
			{
				if( pItemElem1->GetProp()->dwItemKind3 == IK3_ELECARD )
				{
					pUser->UpdateItem( ITYPE_ITEM, (BYTE)pItemElem0->m_dwObjId, UI_RAO,  xRandom( pItemElem0->m_nResistAbilityOption+1 ) );
				}
				else
				// 주사위
				if( pItemElem1->GetProp()->dwItemKind3 == IK3_DICE )
				{
					pUser->UpdateItem( ITYPE_ITEM, (BYTE)pItemElem0->m_dwObjId, UI_AO,  xRandom( pItemElem0->GetAbilityOption()+1 ) );
				}
			}
		}
		else
		// 성공
		{
			pUser->AddDefinedText( TID_UPGRADE_SUCCEEFUL, "" );
			pUser->AddPlaySound( SND_INF_UPGRADESUCCESS );
			g_UserMng.AddCreateSfxObj((CMover *)pUser, XI_GEN_CURE01, pUser->GetPos().x, pUser->GetPos().y, pUser->GetPos().z);
			
			if( pItemElem1->GetProp()->dwItemKind3 == IK3_ELECARD )
			{
				pUser->UpdateItem( ITYPE_ITEM, (BYTE)pItemElem0->m_dwObjId, UI_IR,  pItemElem1->GetProp()->eItemType );
				pUser->UpdateItem( ITYPE_ITEM, (BYTE)pItemElem0->m_dwObjId, UI_RAO,  pItemElem0->m_nResistAbilityOption+1 );
			}
			else
			// 주사위
			if( pItemElem1->GetProp()->dwItemKind3 == IK3_DICE )
			{
				pUser->UpdateItem( ITYPE_ITEM, (BYTE)pItemElem0->m_dwObjId, UI_AO,  pItemElem0->GetAbilityOption()+1 );
			}
		}

		// 제련아템 삭제 - 성공이던, 실패던...
		pUser->RemoveItem( ITYPE_ITEM, dwItemMaterialId, (short)1 );
		
		
		

		
		
		pUser->Unlock( theLineFile );	// unlock1
	}	
#endif //__YENCHANT_0608
}
	
#ifdef __UPGRADEBASE
void CDPSrvr::OnUpgradeBase( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize)
{
	DWORD dwItemId0, dwItemId1, dwItemId2, dwItemId3, dwItemId4, dwItemId5;
	DWORD dwItemCount2, dwItemCount3, dwItemCount4, dwItemCount5;	//

	ar >> dwItemId0;
	ar >> dwItemId1;
	ar >> dwItemId2 >> dwItemCount2;
	ar >> dwItemId3 >> dwItemCount3;
	ar >> dwItemId4 >> dwItemCount4;
	ar >> dwItemId5 >> dwItemCount5;

	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( (CObj*)pUser ) )
	{
		// 인벤토리에 있는지 장착되어 있는지 확인을 해야 함
		pUser->Lock( theLineFile );	// lock1
		
		// 인벤토리에 있는지 검사
		CItemElem* pItemElem0	= pUser->m_Inventory.GetAtId( dwItemId0 );
		CItemElem* pItemElem1	= pUser->m_Inventory.GetAtId( dwItemId1 );
		CItemElem* pItemElem2	= pUser->m_Inventory.GetAtId( dwItemId2 );
		CItemElem* pItemElem3	= pUser->m_Inventory.GetAtId( dwItemId3 );
		CItemElem* pItemElem4	= pUser->m_Inventory.GetAtId( dwItemId4 );
		CItemElem* pItemElem5	= pUser->m_Inventory.GetAtId( dwItemId5 );
		
		if( NULL == pItemElem0 || NULL == pItemElem1 )
		{
			pUser->AddDefinedText( TID_GAME_EQUIPPUT , "" );
			pUser->Unlock( theLineFile );	// unlock1
			return;
		}
		
#ifdef __S1201_NEW_SM_CODE
		if( pItemElem0->m_nResistSMItemId != 0 ) // 상용화 아이템 적용중이면 불가능
		{
			pUser->AddDefinedText( TID_GAME_NOTUPGRADE , "" );
			pUser->Unlock( theLineFile );	// unlock1
			return;
		}
#endif // __S1201_NEW_SM_CODE
		
		// 장착되어 있는지 검사
		if( pUser->m_Inventory.IsEquip( dwItemId0 ) )
		{
			pUser->AddDefinedText( TID_GAME_EQUIPPUT , "" );
			pUser->Unlock( theLineFile );	// unlock1
			return;
		}

		if( pUser->m_Inventory.IsEquip( dwItemId1 ) )
		{
			pUser->AddDefinedText( TID_GAME_EQUIPPUT , "" );
			pUser->Unlock( theLineFile );	// unlock1
			return;
		}


		if( pItemElem2 && pUser->m_Inventory.IsEquip( dwItemId2 ) )
		{
			pUser->AddDefinedText( TID_GAME_EQUIPPUT , "" );
			pUser->Unlock( theLineFile );	// unlock1
			return;
		}

		if( pItemElem3 && pUser->m_Inventory.IsEquip( dwItemId3 ) )
		{
			pUser->AddDefinedText( TID_GAME_EQUIPPUT , "" );
			pUser->Unlock( theLineFile );	// unlock1
			return;
		}
		
		if( pItemElem4 && pUser->m_Inventory.IsEquip( dwItemId4 ) )
		{
			pUser->AddDefinedText( TID_GAME_EQUIPPUT , "" );
			pUser->Unlock( theLineFile );	// unlock1
			return;
		}

		if( pItemElem5 && pUser->m_Inventory.IsEquip( dwItemId5 ) )
		{
			pUser->AddDefinedText( TID_GAME_EQUIPPUT , "" );
			pUser->Unlock( theLineFile );	// unlock1
			return;
		}
		
		// 조합할 아이템의 종류와 개수가 맞는지 검사
		int nNeedRes[3][10] = {
			{ 10, 20, 40,  70, 110, 160, 220, 290,  37, 460 },
			{ 20, 40, 80, 140, 220, 320, 440, 580, 740, 920 },
			{ 2000, 4000, 6000, 8000, 10000, 12000, 14000, 16000, 18000, 20000 }
		};
		
#ifdef __THAILAND_SUCESS_PERSENT
		float fSucessPersent[5][10] = {
			{ 100.0f, 90.0f, 80.0f,  0.0f,  0.0f,  0.0f,  0.0f,  0.0f,  0.0f, 0.0f },
			{  0.0f, 100.0f, 90.0f, 60.0f, 30.0f,  0.0f,  0.0f,  0.0f,  0.0f, 0.0f },
			{  0.0f,  0.0f,  0.0f,  70.0f, 50.0f, 20.0f, 10.0f,  0.0f,  0.0f, 0.0f },
			{  0.0f,  0.0f,  0.0f,   0.0f,  0.0f, 60.0f, 40.0f, 20.0f, 10.0f, 0.0f },
			{  0.0f,  0.0f,  0.0f,   0.0f,  0.0f,  0.0f,  0.0f, 50.0f, 25.0f, 5.0f }
		};
#else //__THAILAND_SUCESS_PERSENT
		float fSucessPersent[5][10] = {
			{ 80.0f, 50.0f, 20.0f,  0.0f,  0.0f,  0.0f,  0.0f,  0.0f,  0.0f, 0.0f },
			{  0.0f, 70.0f, 50.0f, 20.0f, 10.0f,  0.0f,  0.0f,  0.0f,  0.0f, 0.0f },
			{  0.0f,  0.0f,  0.0f, 60.0f, 40.0f, 20.0f, 10.0f,  0.0f,  0.0f, 0.0f },
			{  0.0f,  0.0f,  0.0f,  0.0f,  0.0f, 60.0f, 40.0f, 20.0f, 10.0f, 0.0f },
			{  0.0f,  0.0f,  0.0f,  0.0f,  0.0f,  0.0f,  0.0f, 50.0f, 25.0f, 5.0f }
		};
#endif //__THAILAND_SUCESS_PERSENT
		
		int*  pAbilityOption = NULL;

		if( pItemElem1->GetProp()->dwItemKind3 == IK3_ELECARD )
		{
			pAbilityOption = &(pItemElem0->m_nResistAbilityOption);

			/*
			if( prj.m_nLanguage == LANG_CHI || prj.m_nLanguage == LANG_TWN )
			{
				fSucessPersent[0][0] = fSucessPersent[0][1] = fSucessPersent[0][2] = 100.0f;
				fSucessPersent[1][0] = fSucessPersent[1][1] = fSucessPersent[1][2] = 0.0f;
				fSucessPersent[2][0] = fSucessPersent[2][1] = fSucessPersent[2][2] = 0.0f;
				fSucessPersent[3][0] = fSucessPersent[3][1] = fSucessPersent[3][2] = 0.0f;
				fSucessPersent[4][0] = fSucessPersent[4][1] = fSucessPersent[4][2] = 0.0f;
				
				fSucessPersent[0][3] = fSucessPersent[0][4] = 0.0f;
				fSucessPersent[1][3] = fSucessPersent[1][4] = 44.0f;
				fSucessPersent[2][3] = fSucessPersent[2][4] = 0.0f;
				fSucessPersent[3][3] = fSucessPersent[3][4] = 0.0f;
				fSucessPersent[4][3] = fSucessPersent[4][4] = 0.0f;
				
				fSucessPersent[0][5] = fSucessPersent[0][6] = 0.0f;
				fSucessPersent[1][5] = fSucessPersent[1][6] = 0.0f;
				fSucessPersent[2][5] = fSucessPersent[2][6] = 44.0f;
				fSucessPersent[3][5] = fSucessPersent[3][6] = 0.0f;
				fSucessPersent[4][5] = fSucessPersent[4][6] = 0.0f;
				
				fSucessPersent[0][7] = fSucessPersent[0][8] = 0.0f;
				fSucessPersent[1][7] = fSucessPersent[1][8] = 0.0f;
				fSucessPersent[2][7] = fSucessPersent[2][8] = 0.0f;
				fSucessPersent[3][7] = fSucessPersent[3][8] = 44.0f;
				fSucessPersent[4][7] = fSucessPersent[4][8] = 0.0f;
				
				fSucessPersent[0][9] = 0.0f;
				fSucessPersent[1][9] = 0.0f;
				fSucessPersent[2][9] = 0.0f;
				fSucessPersent[3][9] = 0.0f;
				fSucessPersent[4][9] = 44.0f;
			}
			*/
		}
		else
		{
			if( pItemElem1->GetProp()->dwItemKind3 == IK3_DICE )
			{
				pAbilityOption = pItemElem0->GetAbilityOptionPtr();

				/*
				if( prj.m_nLanguage == LANG_CHI || prj.m_nLanguage == LANG_TWN )
				{
					fSucessPersent[0][0] = fSucessPersent[0][1] = fSucessPersent[0][2] = 100.0f;
					fSucessPersent[1][0] = fSucessPersent[1][1] = fSucessPersent[1][2] = 0.0f;
					fSucessPersent[2][0] = fSucessPersent[2][1] = fSucessPersent[2][2] = 0.0f;
					fSucessPersent[3][0] = fSucessPersent[3][1] = fSucessPersent[3][2] = 0.0f;
					fSucessPersent[4][0] = fSucessPersent[4][1] = fSucessPersent[4][2] = 0.0f;
					
					fSucessPersent[0][3] = fSucessPersent[0][4] = 0.0f;
					fSucessPersent[1][3] = fSucessPersent[1][4] = 44.0f;
					fSucessPersent[2][3] = fSucessPersent[2][4] = 0.0f;
					fSucessPersent[3][3] = fSucessPersent[3][4] = 0.0f;
					fSucessPersent[4][3] = fSucessPersent[4][4] = 0.0f;
					
					fSucessPersent[0][5] = fSucessPersent[0][6] = 0.0f;
					fSucessPersent[1][5] = fSucessPersent[1][6] = 0.0f;
					fSucessPersent[2][5] = fSucessPersent[2][6] = 33.0f;
					fSucessPersent[3][5] = fSucessPersent[3][6] = 0.0f;
					fSucessPersent[4][5] = fSucessPersent[4][6] = 0.0f;
					
					fSucessPersent[0][7] = fSucessPersent[0][8] = 0.0f;
					fSucessPersent[1][7] = fSucessPersent[1][8] = 0.0f;
					fSucessPersent[2][7] = fSucessPersent[2][8] = 0.0f;
					fSucessPersent[3][7] = fSucessPersent[3][8] = 22.0f;
					fSucessPersent[4][7] = fSucessPersent[4][8] = 0.0f;
					
					fSucessPersent[0][9] = 0.0f;
					fSucessPersent[1][9] = 0.0f;
					fSucessPersent[2][9] = 0.0f;
					fSucessPersent[3][9] = 0.0f;
					fSucessPersent[4][9] = 11.0f;
				}
				*/
			}
		}

		if( pAbilityOption == NULL )
		{
			pUser->Unlock( theLineFile );	// unlock1
			return;
		}
		
		int nGold = nNeedRes[2][*pAbilityOption];
		if( pUser->GetGold() < nGold )
		{
			pUser->AddDefinedText( TID_UPGRADE_ERROR_NOMONEY, "" );
			pUser->Unlock( theLineFile );	// unlock1
			return;
		}

		// 페냐 감소
		pUser->AddGold( -nGold );
		

		// 페냐 감소 로그 남김
#ifdef __S0909_UPGRADEITEM_LOG
		LogItemInfo aLogItem;
		aLogItem.Action = "N";
		aLogItem.SendName = pUser->GetName();
		aLogItem.RecvName = "UPGRADEITEM";
		aLogItem.WorldId = pUser->GetWorld()->GetID();
		aLogItem.Gold = pUser->GetGold() + nNeedRes[2][*pAbilityOption];
		aLogItem.Gold2 = pUser->GetGold();
		aLogItem.ItemName = "SEED";
		aLogItem.itemNumber = nNeedRes[2][*pAbilityOption];
		OnLogItem( aLogItem );
		aLogItem.Gold = pUser->GetGold();
		aLogItem.Gold2 = pUser->GetGold();
#endif // __S0909_UPGRADEITEM_LOG
		
		// 재련 성공, 실패 판단 
		float fResult = fSucessPersent[pItemElem1->GetProp()->dwItemLV-1][*pAbilityOption];

		if( xRandom( 100 ) > fResult )
		{
			// 실패
			// 메세지 출력
			pUser->AddDefinedText( TID_UPGRADE_FAIL, "" );
			pUser->AddPlaySound( SND_INF_UPGRADEFAIL );
		#ifdef __N_UPGRADE_EFFECT041021
			g_UserMng.AddCreateSfxObj((CMover *)pUser, XI_GEN_MONSTER_SPAWN01, pUser->GetPos().x, pUser->GetPos().y, pUser->GetPos().z);
		#endif//__N_UPGRADE_EFFECT041021
			
#ifdef __UPGRADEBASE_EX
			/*
			// 중국과 대만 분리작업필요!!..
			if( prj.m_nLanguage == LANG_CHI || prj.m_nLanguage == LANG_TWN )
			{
				if( pItemElem1->GetProp()->dwItemLV >= 2 )
				{
					if( fResult )
					{
#ifdef __S0909_UPGRADEITEM_LOG
						aLogItem.Action = "L";
						OnLogItem( aLogItem, pItemElem0, 1 );				
#endif // __S0909_UPGRADEITEM_LOG
#ifdef __ITEMNUM1025
						pUser->RemoveItem( ITYPE_ITEM, (BYTE)pItemElem0->m_dwObjId, 1 );
#else	// __ITEMNUM1025
						pUser->RemoveItem( ITYPE_ITEM, (BYTE)pItemElem0->m_dwObjId, 1, TRUE );
#endif	// __ITEMNUM1025
					}
				}
			}
			else
			*/
			{
				// 아이템 1렙다
				if( pItemElem1->GetProp()->dwItemLV == 2 )
				{
					if( fResult )
					{
						if( pItemElem1->GetProp()->dwItemKind3 == IK3_ELECARD )
						{
							pUser->UpdateItem( ITYPE_ITEM, (BYTE)pItemElem0->m_dwObjId, UI_RAO,  *pAbilityOption-1 );

							if( *pAbilityOption == 0 )
								pUser->UpdateItem( ITYPE_ITEM, (BYTE)pItemElem0->m_dwObjId, UI_IR,  SAI79::NO_PROP );						

	#ifdef __S0909_UPGRADEITEM_LOG
							aLogItem.Action = "J";
							OnLogItem( aLogItem, pItemElem0, pItemElem0->m_nItemNum );				
	#endif // __S0909_UPGRADEITEM_LOG
						}
						else
						if( pItemElem1->GetProp()->dwItemKind3 == IK3_DICE )
						{
							pUser->UpdateItem( ITYPE_ITEM, (BYTE)pItemElem0->m_dwObjId, UI_AO,  *pAbilityOption-1 );
	#ifdef __S0909_UPGRADEITEM_LOG
							aLogItem.Action = "F";
							OnLogItem( aLogItem, pItemElem0, pItemElem0->m_nItemNum );				
	#endif // __S0909_UPGRADEITEM_LOG
						}
					}
				}
				else
				// 아이템 2렙다
				if( pItemElem1->GetProp()->dwItemLV == 3 )
				{
					if( fResult )
					{
						if( pItemElem1->GetProp()->dwItemKind3 == IK3_ELECARD )
						{
							pUser->UpdateItem( ITYPE_ITEM, (BYTE)pItemElem0->m_dwObjId, UI_RAO,  *pAbilityOption-2 );

							if( *pAbilityOption == 0 )
								pUser->UpdateItem( ITYPE_ITEM, (BYTE)pItemElem0->m_dwObjId, UI_IR,  SAI79::NO_PROP );												
	#ifdef __S0909_UPGRADEITEM_LOG
							aLogItem.Action = "J";
							OnLogItem( aLogItem, pItemElem0, pItemElem0->m_nItemNum );				
	#endif // __S0909_UPGRADEITEM_LOG
						}
						else
						if( pItemElem1->GetProp()->dwItemKind3 == IK3_DICE )
						{
							pUser->UpdateItem( ITYPE_ITEM, (BYTE)pItemElem0->m_dwObjId, UI_AO,  *pAbilityOption-2 );
	#ifdef __S0909_UPGRADEITEM_LOG
							aLogItem.Action = "F";
							OnLogItem( aLogItem, pItemElem0, pItemElem0->m_nItemNum );				
	#endif // __S0909_UPGRADEITEM_LOG
						}
					}
				}
				else
				// 아이템 삭제
				if( pItemElem1->GetProp()->dwItemLV > 3 )
				{
					if( fResult )
					{
	#ifdef __S0909_UPGRADEITEM_LOG
						aLogItem.Action = "L";
						OnLogItem( aLogItem, pItemElem0, 1 );				
	#endif // __S0909_UPGRADEITEM_LOG
#ifdef __ITEMNUM1025
						pUser->RemoveItem( ITYPE_ITEM, (BYTE)pItemElem0->m_dwObjId, 1 );
#else	// __ITEMNUM1025
						pUser->RemoveItem( ITYPE_ITEM, (BYTE)pItemElem0->m_dwObjId, 1, TRUE );
#endif	// __ITEMNUM1025
					}
				}
#ifdef __S0909_UPGRADEITEM_LOG
				else
				{
					if( fResult )
					{
						if( pItemElem1->GetProp()->dwItemKind3 == IK3_ELECARD )
						{
							aLogItem.Action = "J";
							OnLogItem( aLogItem, pItemElem0, pItemElem0->m_nItemNum );				
						}
						else
						if( pItemElem1->GetProp()->dwItemKind3 == IK3_DICE )
						{
							aLogItem.Action = "F";
							OnLogItem( aLogItem, pItemElem0, pItemElem0->m_nItemNum );				
						}
					}
				}
#endif // __S0909_UPGRADEITEM_LOG
			}

			// 보조석 삭제
			if( pItemElem2 )
			{
#ifdef __S0909_UPGRADEITEM_LOG
				aLogItem.Action = "N";
				OnLogItem( aLogItem, pItemElem2, dwItemCount2 );
#endif // __S0909_UPGRADEITEM_LOG
#ifdef __ITEMNUM1025
				pUser->RemoveItem( ITYPE_ITEM, (BYTE)dwItemId2, (short)dwItemCount2 );
#else	// __ITEMNUM1025
				pUser->RemoveItem( ITYPE_ITEM, (BYTE)dwItemId2, (BYTE)dwItemCount2, TRUE );
#endif	// __ITEMNUM1025
			}
			if( pItemElem3 )
			{
#ifdef __S0909_UPGRADEITEM_LOG
				aLogItem.Action = "N";
				OnLogItem( aLogItem, pItemElem3, dwItemCount3 );				
#endif // __S0909_UPGRADEITEM_LOG
#ifdef __ITEMNUM1025
				pUser->RemoveItem( ITYPE_ITEM, (BYTE)dwItemId3, (short)dwItemCount3 );
#else	// __ITEMNUM1025
				pUser->RemoveItem( ITYPE_ITEM, (BYTE)dwItemId3, (BYTE)dwItemCount3, TRUE );			
#endif	// __ITEMNUM1025
			}
			if( pItemElem4 )
			{
#ifdef __S0909_UPGRADEITEM_LOG
				aLogItem.Action = "N";
				OnLogItem( aLogItem, pItemElem4, dwItemCount4 );				
#endif // __S0909_UPGRADEITEM_LOG
#ifdef __ITEMNUM1025
				pUser->RemoveItem( ITYPE_ITEM, (BYTE)dwItemId4, (short)dwItemCount4 );
#else	// __ITEMNUM1025
				pUser->RemoveItem( ITYPE_ITEM, (BYTE)dwItemId4, (BYTE)dwItemCount4, TRUE );			
#endif	// __ITEMNUM1025
			}
			if( pItemElem5 )
			{
#ifdef __S0909_UPGRADEITEM_LOG
				aLogItem.Action = "N";
				OnLogItem( aLogItem, pItemElem5, dwItemCount5 );				
#endif // __S0909_UPGRADEITEM_LOG
#ifdef __ITEMNUM1025
				pUser->RemoveItem( ITYPE_ITEM, (BYTE)dwItemId5, (short)dwItemCount5 );
#else	// __ITEMNUM1025
				pUser->RemoveItem( ITYPE_ITEM, (BYTE)dwItemId5, (BYTE)dwItemCount5, TRUE );			
#endif	// __ITEMNUM1025
			}
				
#else // __UPGRADEBASE_EX
			// 재련 +아이템 랩다있음 4~6레벨 1다운, 7레벨부터 2다운
			if( *pAbilityOption >= 4 && *pAbilityOption <= 6 )
			{
				if( pItemElem1->GetProp()->dwItemKind3 == IK3_ELECARD )
					pUser->UpdateItem( ITYPE_ITEM, pItemElem0->m_dwObjId, UI_RAO,  *pAbilityOption-1 );
				else
				if( pItemElem1->GetProp()->dwItemKind3 == IK3_DICE )
					pUser->UpdateItem( ITYPE_ITEM, pItemElem0->m_dwObjId, UI_AO,  *pAbilityOption-1 );

				// 보조석 삭제 
				/*
				if( pItemElem2->m_nItemNum >= nNeedRes[0][*pAbilityOption-1] )
					pUser->RemoveItem( ITYPE_ITEM, dwItemId2, nNeedRes[0][*pAbilityOption+1], TRUE );
				
				if( pItemElem3->m_nItemNum >= nNeedRes[0][*pAbilityOption-1] )
					pUser->RemoveItem( ITYPE_ITEM, dwItemId3, nNeedRes[0][*pAbilityOption+1], TRUE );			
				*/
#ifdef __ITEMNUM1025
				if( pItemElem2 )
					pUser->RemoveItem( ITYPE_ITEM, dwItemId2, (short)dwItemCount2 );
				if( pItemElem3 )
					pUser->RemoveItem( ITYPE_ITEM, dwItemId3, (short)dwItemCount3 );
				if( pItemElem4 )
					pUser->RemoveItem( ITYPE_ITEM, dwItemId4, (short)dwItemCount4 );
				if( pItemElem5 )
					pUser->RemoveItem( ITYPE_ITEM, dwItemId5, (short)dwItemCount5 );
#else	// __ITEMNUM1025
				if( pItemElem2 )
					pUser->RemoveItem( ITYPE_ITEM, dwItemId2, dwItemCount2, TRUE );
				if( pItemElem3 )
					pUser->RemoveItem( ITYPE_ITEM, dwItemId3, dwItemCount3, TRUE );
				if( pItemElem4 )
					pUser->RemoveItem( ITYPE_ITEM, dwItemId4, dwItemCount4, TRUE );
				if( pItemElem5 )
					pUser->RemoveItem( ITYPE_ITEM, dwItemId5, dwItemCount5, TRUE );
#endif	// __ITEMNUM1025
			}
			else
			if( *pAbilityOption >= 7 )
			{
				if( pItemElem1->GetProp()->dwItemKind3 == IK3_ELECARD )
					pUser->UpdateItem( ITYPE_ITEM, pItemElem0->m_dwObjId, UI_RAO,  *pAbilityOption-2 );
				else
				if( pItemElem1->GetProp()->dwItemKind3 == IK3_DICE )
					pUser->UpdateItem( ITYPE_ITEM, pItemElem0->m_dwObjId, UI_AO,  *pAbilityOption-2 );

				// 보조석 삭제
				/*
				if( pItemElem2->m_nItemNum >= nNeedRes[0][*pAbilityOption-1] )
					pUser->RemoveItem( ITYPE_ITEM, dwItemId2, nNeedRes[0][*pAbilityOption+2], TRUE );
				
				if( pItemElem3->m_nItemNum >= nNeedRes[0][*pAbilityOption-1] )
					pUser->RemoveItem( ITYPE_ITEM, dwItemId3, nNeedRes[0][*pAbilityOption+2], TRUE );				
				*/
#ifdef __ITEMNUM1025
				if( pItemElem2 )
					pUser->RemoveItem( ITYPE_ITEM, dwItemId2, (short)dwItemCount2 );
				if( pItemElem3 )
					pUser->RemoveItem( ITYPE_ITEM, dwItemId3, (short)dwItemCount3 );
				if( pItemElem4 )
					pUser->RemoveItem( ITYPE_ITEM, dwItemId4, (short)dwItemCount4 );
				if( pItemElem5 )
					pUser->RemoveItem( ITYPE_ITEM, dwItemId5, (short)dwItemCount5 );
#else	// __ITEMNUM1025
				if( pItemElem2 )
					pUser->RemoveItem( ITYPE_ITEM, dwItemId2, dwItemCount2, TRUE );
				if( pItemElem3 )
					pUser->RemoveItem( ITYPE_ITEM, dwItemId3, dwItemCount3, TRUE );
				if( pItemElem4 )
					pUser->RemoveItem( ITYPE_ITEM, dwItemId4, dwItemCount4, TRUE );
				if( pItemElem5 )
					pUser->RemoveItem( ITYPE_ITEM, dwItemId5, dwItemCount5, TRUE );
#endif	// __ITEMNUM1025
			}
			else
			{
				// 보조석 삭제
				/*
				if( pItemElem2->m_nItemNum >= nNeedRes[0][*pAbilityOption] )
					pUser->RemoveItem( ITYPE_ITEM, dwItemId2, nNeedRes[0][*pAbilityOption], TRUE );
				
				if( pItemElem3->m_nItemNum >= nNeedRes[0][*pAbilityOption] )
					pUser->RemoveItem( ITYPE_ITEM, dwItemId3, nNeedRes[0][*pAbilityOption], TRUE );		
				*/
#ifdef __ITEMNUM1025
				if( pItemElem2 )
					pUser->RemoveItem( ITYPE_ITEM, dwItemId2, (short)dwItemCount2 );
				if( pItemElem3 )
					pUser->RemoveItem( ITYPE_ITEM, dwItemId3, (short)dwItemCount3 );
				if( pItemElem4 )
					pUser->RemoveItem( ITYPE_ITEM, dwItemId4, (short)dwItemCount4 );
				if( pItemElem5 )
					pUser->RemoveItem( ITYPE_ITEM, dwItemId5, (short)dwItemCount5 );
#else	// __ITEMNUM1025
				if( pItemElem2 )
					pUser->RemoveItem( ITYPE_ITEM, dwItemId2, dwItemCount2, TRUE );
				if( pItemElem3 )
					pUser->RemoveItem( ITYPE_ITEM, dwItemId3, dwItemCount3, TRUE );
				if( pItemElem4 )
					pUser->RemoveItem( ITYPE_ITEM, dwItemId4, dwItemCount4, TRUE );
				if( pItemElem5 )
					pUser->RemoveItem( ITYPE_ITEM, dwItemId5, dwItemCount5, TRUE );
#endif	// __ITEMNUM1025
			}
#endif //__UPGRADEBASE_EX
		}
		else
		{
			// 성공
			pUser->AddDefinedText( TID_UPGRADE_SUCCEEFUL, "" );
			pUser->AddPlaySound( SND_INF_UPGRADESUCCESS );
		#ifdef __N_UPGRADE_EFFECT041021
			g_UserMng.AddCreateSfxObj((CMover *)pUser, XI_GEN_CURE01, pUser->GetPos().x, pUser->GetPos().y, pUser->GetPos().z);
		#endif//__N_UPGRADE_EFFECT041021
			
			if( pItemElem1->GetProp()->dwItemKind3 == IK3_ELECARD )
			{
				pUser->UpdateItem( ITYPE_ITEM, (BYTE)pItemElem0->m_dwObjId, UI_IR,  pItemElem1->GetProp()->eItemType );
				pUser->UpdateItem( ITYPE_ITEM, (BYTE)pItemElem0->m_dwObjId, UI_RAO,  pItemElem0->m_nResistAbilityOption+1 );
#ifdef __S0909_UPGRADEITEM_LOG
				aLogItem.Action = "O";
				OnLogItem( aLogItem, pItemElem0, pItemElem0->m_nItemNum );				
#endif // __S0909_UPGRADEITEM_LOG
			}
			else
			// 주사위
			if( pItemElem1->GetProp()->dwItemKind3 == IK3_DICE )
			{
				pUser->UpdateItem( ITYPE_ITEM, (BYTE)pItemElem0->m_dwObjId, UI_AO,  pItemElem0->GetAbilityOption()+1 );
#ifdef __S0909_UPGRADEITEM_LOG
				aLogItem.Action = "H";
				OnLogItem( aLogItem, pItemElem0, pItemElem0->m_nItemNum );				
#endif // __S0909_UPGRADEITEM_LOG
			}
			// 보조석 삭제
			/*
			if( pItemElem2->m_nItemNum >= nNeedRes[0][*pAbilityOption-1] )
				pUser->RemoveItem( ITYPE_ITEM, dwItemId2, nNeedRes[0][*pAbilityOption-1], TRUE );
			
			if( pItemElem3->m_nItemNum >= nNeedRes[0][*pAbilityOption-1] )
				pUser->RemoveItem( ITYPE_ITEM, dwItemId3, nNeedRes[0][*pAbilityOption-1], TRUE );
			*/

			if( pItemElem2 )
			{
#ifdef __S0909_UPGRADEITEM_LOG
				aLogItem.Action = "N";
				OnLogItem( aLogItem, pItemElem2, dwItemCount2 );				
#endif // __S0909_UPGRADEITEM_LOG
#ifdef __ITEMNUM1025
				pUser->RemoveItem( ITYPE_ITEM, (BYTE)dwItemId2, (short)dwItemCount2 );
#else	// __ITEMNUM1025
				pUser->RemoveItem( ITYPE_ITEM, (BYTE)dwItemId2, (BYTE)dwItemCount2, TRUE );
#endif	// __ITEMNUM1025
			}
			if( pItemElem3 )
			{
#ifdef __S0909_UPGRADEITEM_LOG
				aLogItem.Action = "N";
				OnLogItem( aLogItem, pItemElem3, dwItemCount3 );				
#endif // __S0909_UPGRADEITEM_LOG
#ifdef __ITEMNUM1025
				pUser->RemoveItem( ITYPE_ITEM, (BYTE)dwItemId3, (short)dwItemCount3 );
#else	// __ITEMNUM1025
				pUser->RemoveItem( ITYPE_ITEM, (BYTE)dwItemId3, (BYTE)dwItemCount3, TRUE );			
#endif	// __ITEMNUM1025
			}
			if( pItemElem4 )
			{
#ifdef __S0909_UPGRADEITEM_LOG
				aLogItem.Action = "N";
				OnLogItem( aLogItem, pItemElem4, dwItemCount4 );				
#endif // __S0909_UPGRADEITEM_LOG
#ifdef __ITEMNUM1025
				pUser->RemoveItem( ITYPE_ITEM, (BYTE)dwItemId4, (short)dwItemCount4 );
#else	// __ITEMNUM1025
				pUser->RemoveItem( ITYPE_ITEM, (BYTE)dwItemId4, (BYTE)dwItemCount4, TRUE );			
#endif	// __ITEMNUM1025
			}
			if( pItemElem5 )
			{
#ifdef __S0909_UPGRADEITEM_LOG
				aLogItem.Action = "N";
				OnLogItem( aLogItem, pItemElem5, dwItemCount5 );						
#endif // __S0909_UPGRADEITEM_LOG
#ifdef __ITEMNUM1025
				pUser->RemoveItem( ITYPE_ITEM, (BYTE)dwItemId5, (short)dwItemCount5 );
#else	// __ITEMNUM1025
				pUser->RemoveItem( ITYPE_ITEM, (BYTE)dwItemId5, (BYTE)dwItemCount5, TRUE );
#endif	// __ITEMNUM1025
			}
		}
		
#ifdef __S0909_UPGRADEITEM_LOG
		aLogItem.Action = "N";
		OnLogItem( aLogItem, pItemElem1, 1 );				
#endif // __S0909_UPGRADEITEM_LOG
#ifdef __ITEMNUM1025
		pUser->RemoveItem( ITYPE_ITEM, (BYTE)dwItemId1, (short)1 );
#else	// __ITEMNUM1025
		pUser->RemoveItem( ITYPE_ITEM, (BYTE)dwItemId1, (BYTE)1, TRUE );
#endif	// __ITEMNUM1025

		pUser->Unlock( theLineFile );	// unlock1
	}	
}
#endif // __UPGRADEBASE

#ifdef __S1201_NEW_SM_CODE
void CDPSrvr::OnCommercialElem( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	DWORD dwItemId0, dwItemId1;
	ar >> dwItemId0 >> dwItemId1;

	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( (CObj*)pUser ) )
	{
		// 인벤토리에 있는지 장착되어 있는지 확인을 해야 함
		pUser->Lock( theLineFile );	// lock1
		// 인벤토리에 있는지 검사
		CItemElem* pItemElem0	= pUser->m_Inventory.GetAtId( dwItemId0 );
		CItemElem* pItemElem1	= pUser->m_Inventory.GetAtId( dwItemId1 );

		if( NULL == pItemElem0 || NULL == pItemElem1 || pItemElem0->GetProp()->nLog >=2 || pItemElem1->GetProp()->nLog >=2 )
		{
			pUser->Unlock( theLineFile );	// unlock1
			return;
		}

		if( pUser->m_Inventory.IsEquip( dwItemId0 ) || pUser->m_Inventory.IsEquip( dwItemId1 ) )
		{
			pUser->AddDefinedText( TID_GAME_EQUIPPUT , "" );
			pUser->Unlock( theLineFile );	// unlock1
			return;
		}

		// 방어구(슈트만), 무기류가 아니면 제련불가능
		if( !( ( pItemElem0->GetProp()->dwItemKind2 == IK2_WEAPON_MAGIC ||
			pItemElem0->GetProp()->dwItemKind2 == IK2_WEAPON_DIRECT ) ||
			( ( pItemElem0->GetProp()->dwItemKind2 == IK2_ARMOR || pItemElem0->GetProp()->dwItemKind2 == IK2_ARMORETC ) 
			&& pItemElem0->GetProp()->dwItemKind3 == IK3_SUIT )
			) )		
		{
			pUser->Unlock( theLineFile );	// unlock1
			return;			
		}

		if( pItemElem0->m_nResistSMItemId != 0 ) // 이미적용한 아이템이면 불가능
		{
			pUser->Unlock( theLineFile );	// unlock1
			return;	
		}

		BOOL bResistDelete = FALSE;

		if( pItemElem1->GetProp()->dwItemKind2 == IK2_SYSTEM )
		{
			// 속성 공격력 추가
			if( pItemElem1->m_dwItemId == II_CHR_SYS_SCR_FIREASTONE ||
				pItemElem1->m_dwItemId == II_CHR_SYS_SCR_WATEILSTONE ||
				pItemElem1->m_dwItemId == II_CHR_SYS_SCR_WINDYOSTONE ||
				pItemElem1->m_dwItemId == II_CHR_SYS_SCR_LIGHTINESTONE ||
				pItemElem1->m_dwItemId == II_CHR_SYS_SCR_EARTHYSTONE ) 
				
			{
				if( pItemElem0->GetProp()->dwItemKind2 == IK2_ARMOR ||
					pItemElem0->GetProp()->dwItemKind2 == IK2_ARMORETC )
				{
					pUser->Unlock( theLineFile );	// unlock1
					return;	
				}
			}
			else // 속성 방어력 추가
			if(	pItemElem1->m_dwItemId == II_CHR_SYS_SCR_DEFIREASTONE ||
				pItemElem1->m_dwItemId == II_CHR_SYS_SCR_DEWATEILSTONE ||
				pItemElem1->m_dwItemId == II_CHR_SYS_SCR_DEWINDYOSTONE ||
				pItemElem1->m_dwItemId == II_CHR_SYS_SCR_DELIGHTINESTONE ||
				pItemElem1->m_dwItemId == II_CHR_SYS_SCR_DEEARTHYSTONE )
			{
				if( pItemElem0->GetProp()->dwItemKind2 == IK2_WEAPON_MAGIC ||
					pItemElem0->GetProp()->dwItemKind2 == IK2_WEAPON_DIRECT )
				{
					pUser->Unlock( theLineFile );	// unlock1
					return;	
				}
			}
			else // 속성 제거
			if( pItemElem1->m_dwItemId == II_CHR_SYS_SCR_TINEINEDSTONE )
			{
				if( pItemElem0->GetAbilityOption() <= 0 )
				{
					pUser->Unlock( theLineFile );	// unlock1
					return;	
				}
				pItemElem0->m_bItemResist = SAI79::NO_PROP;
				pItemElem0->m_nResistAbilityOption = 0;
				bResistDelete = TRUE;
			}
			else
			{
				pUser->Unlock( theLineFile );	// unlock1
				return;	
			}
		}
		else 
		{
			pUser->Unlock( theLineFile );	// unlock1
			return;	
		}

		// 성공
		
		if( bResistDelete )
		{
			pUser->AddCommercialElem( pItemElem0->m_dwObjId, 9999 );
		}
		else
		{
			pItemElem0->m_nResistSMItemId = pItemElem1->m_dwItemId;
		}
		
		// 로그
		g_dpDBClient.SendLogSMItemUse( "5", pUser, pItemElem1, pItemElem1->GetProp() );
		LogItemInfo aLogItem;
		aLogItem.Action = "5";
		aLogItem.SendName = pUser->GetName();
		aLogItem.RecvName = pUser->GetName();
		aLogItem.WorldId = pUser->GetWorld()->GetID();
		aLogItem.Gold = pUser->GetGold();
		aLogItem.Gold2 = pUser->GetGold();
		aLogItem.ItemNo = pItemElem0->m_dwSerialNumber;
		aLogItem.ItemName = pItemElem0->GetProp()->szName;
		aLogItem.itemNumber = pItemElem0->m_nItemNum;
		aLogItem.nAbilityOption = pItemElem0->GetAbilityOption();
#ifdef __S0910_NEWITEM_LOG
		aLogItem.nItemResist = pItemElem0->m_bItemResist;
		aLogItem.nResistAbilityOption = pItemElem0->m_nResistAbilityOption;
		aLogItem.Negudo = int((float)pItemElem0->m_nHitPoint * 100 / (float)pItemElem0->GetProp()->dwEndurance );
#endif // __S0910_NEWITEM_LOG		
		OnLogItem( aLogItem );

#ifdef __ITEMNUM1025
		pUser->RemoveItem( ITYPE_ITEM, (BYTE)dwItemId1, (short)1 );
#else	// __ITEMNUM1025
		pUser->RemoveItem( ITYPE_ITEM, (BYTE)dwItemId1, (BYTE)1, TRUE );
#endif	// __ITEMNUM1025
		
		pUser->Unlock( theLineFile );	// unlock1

		g_UserMng.AddCreateSfxObj((CMover *)pUser, XI_SYS_EXPAN01, pUser->GetPos().x, pUser->GetPos().y, pUser->GetPos().z);
		pUser->AddCommercialElem( pItemElem0->m_dwObjId, pItemElem0->m_nResistSMItemId );
		
	}
}
#endif // __S1201_NEW_SM_CODE



#if defined(__NEWGUILD) && defined(__H0621_GUILDRANK__)
void CDPSrvr::OnRequestGuildRank( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CTime		tm			= CTime::GetCurrentTime();
	CTimeSpan	tm_update	= tm - CGuildRank::Instance()->m_UpdateTime;

	DWORD	ver;
	
	//	버젼 정보를 받는다.
	ar >> ver;

	// 갱신된지 하루가 지났는지 체크
	if ( tm_update.GetHours() >= 24 )
	{
		// TRANS 서버에게 다시 랭크 정보를 갱신할 것을 요청한다.
		g_dpDBClient.UpdateGuildRanking();
	}
	else
	{
		// 랭크 정보 버젼이 다를 경우엔 랭크 정보를 보내게 된다.
		if ( CGuildRank::Instance()->m_Version != ver )
		{
			// 랭킹 정보를 보낸다.
			CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
			if( IsValidObj( (CObj*)pUser ) )
			{
				pUser->SendGuildRank();
			}
		}
	}
}
#endif

#ifdef __CHARGEDITEM0728
void CDPSrvr::OnBuyingInfo( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	BUYING_INFO2 bi2;
	ar.Read( (void*)&bi2, sizeof(BUYING_INFO2) );

	CWorld* pWorld;
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );

	DWORD sn	= 0;
	if( IsValidObj( (CObj*)pUser ) && ( pWorld = pUser->GetWorld() ) )
	{
//		ItemProp* pItemProp	= prj.GetItemProp( bi2.szItem );
		bi2.dwRetVal	= 0;
//		if( pItemProp )
//		{
			CItemElem itemElem;
			itemElem.m_dwItemId		= bi2.dwItemId;
			itemElem.m_nItemNum		= (short)bi2.dwItemNum;
//			itemElem.m_dwItemId		= pItemProp->dwID;
			pUser->Lock( theLineFile );
			BYTE nId;
			bi2.dwRetVal	= pUser->CreateItem( &itemElem, &nId );
			g_dpDBClient.SavePlayer( pUser, pWorld->GetID(), pUser->GetPos() );
			pUser->Unlock( theLineFile );

			if( bi2.dwRetVal )
			{
				CItemElem* pItemElem	= pUser->m_Inventory.GetAtId( nId );
				if( pItemElem )
				{
					sn	= pItemElem->m_dwSerialNumber;
#ifdef __PIERCING_SM_TIME
					pItemElem->m_bCharged	= TRUE;
#endif // __PIERCING_SM_TIME
				}
			}
//		}
	}
	g_dpDBClient.SendBuyingInfo( &bi2, sn );
//	FILEOUT( "buyinginfo.txt", "dwServerIndex = %d\tdwPlayerId = %d\tdwItemId = %d\tdwItemNum = %d\n", 
	//	bi2.dwServerIndex, bi2.dwPlayerId, bi2.dwItemId, bi2.dwItemNum );
	static char lpOutputString[260]	= { 0, };
	sprintf( lpOutputString, "dwServerIndex = %d\tdwPlayerId = %d\tdwItemId = %d\tdwItemNum = %d",
		bi2.dwServerIndex, bi2.dwPlayerId, bi2.dwItemId, bi2.dwItemNum );		
}
#endif	// __CHARGEDITEM0728

#ifdef __S0920_CHATTING 
void CDPSrvr::OnEnterChattingRoom( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	u_long uidChattingRoom;
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( pUser ) )
	{
		BOOL bChatting = FALSE;
		if( pUser->m_idChatting == 0 )
		{
			ar >> uidChattingRoom;

			prj.m_AddRemoveLock.Enter( theLineFile );	// lock1

			CChatting* pChatting = g_ChattingMng.GetChttingRoom( uidChattingRoom );
			if( pChatting )
			{
				if( pChatting->AddChattingMember( pUser->m_idPlayer ) )
				{
					CUser*			pUsertmp;
					pUser->m_idChatting = uidChattingRoom;

					int i = 0;
for( i = 0 ; i < pChatting->GetChattingMember() - 1 ; ++i )
					{
						pUsertmp	= (CUser*)prj.GetUserByID( pChatting->m_idMember[i] );
						if( IsValidObj( pUsertmp ) )
							pUsertmp->AddEnterChatting( pUser );
					}

					pUser->AddNewChatting( pChatting );
				}
				else
				{
					bChatting	= TRUE;
				}
			}

			prj.m_AddRemoveLock.Leave( theLineFile );
		}
		else
		{
			bChatting	= TRUE;
		}

		if( bChatting )
		{
			// 채팅방에 들어가 있음..
		}
	}
}

void CDPSrvr::OnChatting( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	static	TCHAR	sChat[1024];
	
	if( uBufSize > 1031 )	// 4 + 4 + 1024 - 1		= 1031
		return;

	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( pUser ) )
	{
		ar.ReadString( sChat, sizeof( sChat ) );

		prj.m_AddRemoveLock.Enter( theLineFile );	// lock1

		CChatting* pChatting = g_ChattingMng.GetChttingRoom( pUser->m_idChatting );
		if( pChatting )
		{
			int nFind = pChatting->FindChattingMember( pUser->m_idPlayer );
			if( nFind != -1 )
			{
				CUser* pUsertmp;
				int i = 0;
for( i = 0 ; i < pChatting->GetChattingMember() ; ++i )
				{
					pUsertmp	= (CUser*)prj.GetUserByID( pChatting->m_idMember[i] );
					if( IsValidObj( pUsertmp ) )
						pUsertmp->AddChatting( pUser->m_idPlayer, sChat );
				}
			}
			else
			{
				// 채팅멤버가 아님
				pUser->m_idChatting = 0;
				pUser->AddDeleteChatting();
			}
		}
		else
		{
			// 채팅방이 없음.
			pUser->m_idChatting = 0;
			pUser->AddDeleteChatting();
		}

		prj.m_AddRemoveLock.Leave( theLineFile );
	}
}

#ifdef __S0113_CLOSECHATTINGROOM
void CDPSrvr::OnOpenChattingRoom( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( pUser ) )
	{
		prj.m_AddRemoveLock.Enter( theLineFile );	// lock1

		CChatting* pChatting	= g_ChattingMng.GetChttingRoom( pUser->m_idChatting );
		if( pChatting )
		{
			pChatting->m_bState		= TRUE;
			CUser* pUsertmp;
			int i = 0;
for( i = 0 ; i < pChatting->GetChattingMember() ; ++i )
			{
				pUsertmp	= (CUser*)prj.GetUserByID( pChatting->m_idMember[i] );
				if( IsValidObj( pUsertmp ) && pUser->m_idPlayer != pUsertmp->m_idPlayer )
					pUsertmp->AddChttingRoomState( pChatting->m_bState );
			}
		}

		prj.m_AddRemoveLock.Leave( theLineFile );	
	}
}

void CDPSrvr::OnCloseChattingRoom( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( pUser ) )
	{
		prj.m_AddRemoveLock.Enter( theLineFile );	// lock1

		CChatting* pChatting = g_ChattingMng.GetChttingRoom( pUser->m_idChatting );
		if( pChatting )
		{
			pChatting->m_bState = FALSE;
			CUser*			pUsertmp;
			
			int i = 0;
for( i = 0 ; i < pChatting->GetChattingMember() ; ++i )
			{
				pUsertmp	= (CUser*)prj.GetUserByID( pChatting->m_idMember[i] );
				if( IsValidObj( pUsertmp ) && pUser->m_idPlayer != pUsertmp->m_idPlayer )
				{
					pUsertmp->AddChttingRoomState( pChatting->m_bState );
				}						
			}
		}

		prj.m_AddRemoveLock.Leave( theLineFile );
	}
}
#endif // __S0113_CLOSECHATTINGROOM
#endif // __S0920_CHATTING

void CDPSrvr::OnCommonPlace( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( pUser ) )
	{
		BYTE nType;
		ar >> nType;

		switch( nType )
		{
		case COMMONPLACE_ACTION:
			int adf = 0;
			break;
		}
	}
}

#ifdef __BUGFIX_ROLLBACK1207
void CDPSrvr::QueryDestroyPlayer( DPID dpidCache, DPID dpidUser, DWORD dwAuthKey )
{
	BEFORESENDSOLE( ar, PACKETTYPE_QUERY_DESTROY_PLAYER, dpidUser );
	ar << dwAuthKey;
	SEND( ar, this, dpidCache );
}
#endif	// __BUGFIX_ROLLBACK1207

#ifdef __N_NAVIMARKING_050105
void CDPSrvr::OnSetNaviPoint( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser	=	g_UserMng.GetUser( dpidCache, dpidUser );

	if( IsValidObj( (CObj*)pUser ) )
	{
		prj.m_AddRemoveLock.Enter( theLineFile );
		NaviPoint nv;
		OBJID objidTarget;
		ar >> nv.Pos/* >>nv.On*/ >> objidTarget;
		if( objidTarget == NULL_ID )
		{
			g_PartyMng.m_AddRemoveLock.Enter( theLineFile );
			CParty* pParty	= g_PartyMng.GetParty( pUser->m_idparty );
			if( pParty )
			{
				int i = 0;
for( i = 0 ; i < pParty->GetSizeofMember() ; ++i )
				{
					CUser* pUsertmp = (CUser *)prj.GetUserByID( pParty->GetPlayerId( i ) );
					if( IsValidObj( pUsertmp ) )
					{
						pUsertmp->AddSetNaviPoint( nv, pUser->GetId(), pUser->GetName( TRUE ) );
					}
				}
			}
			g_PartyMng.m_AddRemoveLock.Leave( theLineFile );
		}
		else
		{
			CUser* pUsertmp	= prj.GetUser( objidTarget );
			if( IsValidObj( (CObj*)pUsertmp ) )
			{
				pUser->AddSetNaviPoint( nv, pUser->GetId(), pUser->GetName( TRUE ) );
				pUsertmp->AddSetNaviPoint( nv, pUser->GetId(), pUser->GetName( TRUE ) );
			}
		}
		prj.m_AddRemoveLock.Leave( theLineFile );
	}
}
#endif	// __N_NAVIMARKING_050105

void CDPSrvr::OnGameMasterWhisper( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser	=	g_UserMng.GetUser( dpidCache, dpidUser );
	
	if( IsValidObj( (CObj*)pUser ) )
	{	
		CHAR	sPlayerFrom[32], lpString[260], szChat[1024];
		ar.ReadString( sPlayerFrom, sizeof( sPlayerFrom ) );
		ar.ReadString( lpString, sizeof( lpString ) );
		sprintf( szChat, "%s -> %s", sPlayerFrom, lpString );
		g_dpDBClient.SendLogGamemaChat( pUser, szChat );
	}
}

#ifdef __S0114_RELOADPRO
void CDPSrvr::SendReloadProject( DPID dpidCache, DPID dpidUser )
{
	BEFORESENDSOLE( ar1, PACKETTYPE_RELOAD_PROJECT, dpidUser );
	SEND( ar1, &g_DPSrvr, dpidCache );
}
#endif // __S0114_RELOADPRO


#ifdef __NPP_050308 
void CDPSrvr::OnRecoverChaoMode( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser	=	g_UserMng.GetUser( dpidCache, dpidUser );
	if( !IsValidObj( pUser ) )
		return;

	pUser->SetRecoverMode();

	if( pUser->IsChaotic() )
	{	
		KarmaProp* pKarmaProp = prj.GetKarmaProp(pUser->m_nRecoverChao_Slaughter);
		
		if( pKarmaProp )
		{
			CArray<int, int> arry;
			arry.Add(II_SYS_SYS_VIR_PENALTYSTR);
			arry.Add(II_SYS_SYS_VIR_PENALTYSTA);
			arry.Add(II_SYS_SYS_VIR_PENALTYDEX);
			arry.Add(II_SYS_SYS_VIR_PENALTYINT);

			pUser->Lock( theLineFile );	// lock
			int i = 0;
for( i=0; i<pKarmaProp->nStatLimitNum; i++ )
			{
				int nPop = xRandom( 0, arry.GetSize() );
				// 0번만(!i) 이펙트 나오게... 꽁수..ㅡㅡ;
				pUser->DoUseItemVirtual(arry.GetAt(nPop), !i );
				arry.RemoveAt(nPop);
			}
			
			pUser->Unlock( theLineFile );	// unlock
		}
	}	
}

// 현상금 걸기 패킷 
void CDPSrvr::OnNWWantedGold( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser	=	g_UserMng.GetUser( dpidCache, dpidUser );
	if( !IsValidObj( pUser ) )
		return;

	int		nGold;
	char	szMsg[WANTED_MSG_MAX + 1];

	ar >> nGold;
	ar.ReadString( szMsg, sizeof( szMsg ) );

	if( pUser->m_idMurderer == 0 )		// 나를 죽인자가 없었으면 현상금을 걸 수 없다.
	{
//		pUser->AddDefinedText( TID_PK_REWARD_NO, "" );	
		return;
	}

	if( szMsg[0] == '\0' )
		return;
	
	if( strlen(szMsg) > WANTED_MSG_MAX )
		return;

	if( nGold < MIN_INPUT_REWARD || nGold > MAX_INPUT_REWARD )			// 현상금은 최소 1000패냐에서 최대 2억 패냐까지 걸 수 있다. 
		return;

	int nTax = MulDiv( nGold, 10, 100 );					// 건 현상금의 10%는 수수료로 지급된다. 

	if( pUser->GetGold() >= (nGold + nTax) ) 
		pUser->AddGold(  -(nGold + nTax) );
	else
		return;
	
	LPCSTR lpszPlayer = prj.GetPlayerString( pUser->m_idMurderer );
	if( lpszPlayer == NULL )
		lpszPlayer = "";

	g_DPCoreClient.SendWCWantedGold( lpszPlayer, pUser->m_idMurderer, nGold, szMsg );
}


// 현상금 리스트 요청 패킷
void CDPSrvr::OnNWWantedList( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser	=	g_UserMng.GetUser( dpidCache, dpidUser );
	if( !IsValidObj( pUser ) )
		return;

	{
		BEFORESENDSOLE( out, PACKETTYPE_WN_WANTED_LIST, dpidUser );

		CWantedListSnapshot& wantedListSnapshot = CWantedListSnapshot::GetInstance();
		wantedListSnapshot.Write( out );

		SEND( out, this, dpidCache );
	}
}

void CDPSrvr::OnNWWantedName( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser	=	g_UserMng.GetUser( dpidCache, dpidUser );
	if( !IsValidObj( pUser ) )
		return;

	LPCSTR lpszPlayer = "";

	if( pUser->m_idMurderer )		
	{
		lpszPlayer = prj.GetPlayerString( pUser->m_idMurderer );
		if( lpszPlayer == NULL )
			lpszPlayer = "";
	}
	
	{
		BEFORESENDSOLE( ar, PACKETTYPE_WN_WANTED_NAME, dpidUser );
		ar.WriteString( lpszPlayer );
		SEND( ar, this, dpidCache );
	}
}


// 현상범 자세한정보 요청 패킷 
void CDPSrvr::OnNWWantedInfo( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser	=	g_UserMng.GetUser( dpidCache, dpidUser );
	if( !IsValidObj( pUser ) )
		return;

	char szPlayer[64];
	ar.ReadString( szPlayer, sizeof( szPlayer ) );

	CWantedListSnapshot& wantedListSnapshot = CWantedListSnapshot::GetInstance();
	int nIndex = wantedListSnapshot.GetPlayerIndex( szPlayer );
	if( nIndex < 0 )
		return;

	prj.m_AddRemoveLock.Enter( theLineFile );
	{
		int nGold = REQ_WANTED_GOLD;
		if( pUser->GetGold() >= nGold ) 
		{
			D3DXVECTOR3 vPos( 0.0f, 0.0f, 0.0f );		// 현상범의 위치 
			BYTE		byOnline = 0;					// 1 이면 online
			DWORD		dwWorldID = 0;
			LPCTSTR		lpszWorld = "";

			u_long idPlayer = prj.GetPlayerID( szPlayer );
			CUser* pTarget	= g_UserMng.GetUserByPlayerID( idPlayer );	
			if( IsValidObj(pTarget) && pTarget->GetWorld() )
			{
				vPos      = pTarget->GetPos();
				byOnline  = 1;
				dwWorldID = pTarget->GetWorld()->GetID();
				lpszWorld = pTarget->GetWorld()->m_szWorldName;

				pUser->AddGold( -nGold );
			}

			pUser->AddWantedInfo( vPos, byOnline, dwWorldID, lpszWorld );
		} 
		else
		{
			pUser->AddDefinedText( TID_GAME_LACKMONEY, "" );	// 인벤에 돈이부족
		}
	}
	prj.m_AddRemoveLock.Leave( theLineFile );
}

void CDPSrvr::OnReqLeave( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser = g_UserMng.GetUser( dpidCache, dpidUser );
	if( !IsValidObj( pUser ) )
		return;

	if( pUser->m_dwLeavePenatyTime == 0 )	// 페널티 타임을 세팅한 적이 없는가?
		pUser->m_dwLeavePenatyTime = ::timeGetTime() + TIMEWAIT_CLOSE * 1000;	//  세팅 

}

#ifdef __S0504_FLY
void CDPSrvr::OnStateMode( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	DWORD dwStateMode;
	BYTE nFlag;
	ar >> dwStateMode;
	ar >> nFlag;
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj(pUser) )
	{	
		pUser->Lock( theLineFile );	// lock1
		if( pUser->IsStateMode( dwStateMode ) )
		{
			if( nFlag == STATEMODE_BASEMOTION_CANCEL )
			{
				pUser->SetStateNotMode( STATE_BASEMOTION_MODE, STATEMODE_BASEMOTION_CANCEL );
				pUser->m_nReadyTime = 0;
				pUser->m_dwUseItemId = 0;
			}
		}
		pUser->Unlock( theLineFile );	// unlock1
	}
}
#endif // __S0504_FLY

// 부활취소
void CDPSrvr::OnResurrectionCancel( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj(pUser) && pUser->m_Resurrection_Data.bUseing )
	{	
		prj.m_AddRemoveLock.Enter( theLineFile );	// lock1
		pUser->m_Resurrection_Data.bUseing = FALSE;
		prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
	}
}
// 사용자가 OK하면 부활을 쓰게 한다
void CDPSrvr::OnResurrectionOK( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );

	// 서버에서 부활모드인가??
	if( IsValidObj(pUser) && pUser->m_Resurrection_Data.bUseing )
	{	
		prj.m_AddRemoveLock.Enter( theLineFile );	// lock1
		
		// 부활 SFX효과
		g_UserMng.AddCreateSfxObj( pUser, XI_SKILL_ASS_HEAL_RESURRECTION01 );

		// 부활하기
		g_UserMng.AddHdr( pUser, SNAPSHOTTYPE_RESURRECTION );
		pUser->m_pActMover->SendActMsg( OBJMSG_RESURRECTION );
		pUser->m_Resurrection_Data.bUseing = FALSE;
		
		// 약간의 에너지를 채워주자
		if( pUser->GetType() == OT_MOVER )	// 타겟이 무버일때만.
		{
			RESURRECTION_DATA Data = ((CMover *)pUser)->m_Resurrection_Data;
		
			CUser* pSrc	= (CUser*)prj.GetUserByID( Data.dwPlayerID );

			if( IsValidObj(pSrc) )
			{
				pUser->ApplyParam( (CMover *)pSrc, Data.pSkillProp, Data.pAddSkillProp, TRUE , 0 );

				int nSkillIdx = pSrc->GetSkillIdx( Data.pSkillProp->dwID );
				if( nSkillIdx >= 0 )
				{
					pSrc->IncSkillExp( 0, nSkillIdx );			// skill exp
				}
			}				

			if( Data.pAddSkillProp->dwDestParam2 == DST_RECOVERY_EXP )
				pUser->SubDieDecExp(TRUE, Data.pAddSkillProp->nAdjParamVal2 );	// 부활이 되면서 겸치가 조금 깎임.			
		}
		
		prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
	}
}

void CDPSrvr::OnChangeMode( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	int nFlag;
	DWORD dwMode;
	ar >> dwMode;
	ar >> nFlag;
	
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj(pUser) )
	{	
		switch( nFlag )
		{
		case 0:	// 자동 PK ON
			pUser->SetMode( FREEPK_MODE );
			break;
		case 1:	// 자동 PK OFF
			pUser->SetNotMode( FREEPK_MODE );
			break;
		case 2:	// 자동 PVP ON
			pUser->SetMode( PVPCONFIRM_MODE );
			break;
		case 3:	// 자동 PVP OFF
			pUser->SetNotMode( PVPCONFIRM_MODE );
			break;
		}
		g_UserMng.AddModifyMode( pUser );
	}
}

#endif // __NPP_050308 

#ifdef __J0519
void CDPSrvr::OnQuerySetPlayerName( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	DWORD dwData;
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( (CObj*)pUser ) )
	{
		ar >> dwData;
		char lpszPlayer[MAX_PLAYER]	= { 0, };
		ar.ReadString( lpszPlayer, sizeof( lpszPlayer ) );


		WORD wId	= LOWORD( dwData );
		WORD wMode	= HIWORD( dwData );
		if( (short)wId >= 0 )
		{
			CItemElem* pItemElem	= (CItemElem*)pUser->GetItemId( ITYPE_ITEM, wId );
			if( pItemElem && pItemElem->m_bOnQuerying == FALSE )
			{
				pItemElem->m_bOnQuerying	= TRUE;
				g_dpDBClient.SendQuerySetPlayerName( pUser->m_idPlayer, lpszPlayer, dwData );
				OutputDebugString( "WORLDSERVER.EXE\t//PACKETTYPE_QUERYSETPLAYERNAME" );
			}
		}
		else
		{
			OutputDebugString( "WORLDSERVER.EXE\t//PACKETTYPE_QUERYSETPLAYERNAME" );
			g_dpDBClient.SendQuerySetPlayerName( pUser->m_idPlayer, lpszPlayer, dwData );
		}
	}
}
#endif	// __J0519

#ifdef __J0524
void CDPSrvr::OnQuerySetGuildName( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	BYTE nId;
	char lpszGuild[MAX_G_NAME]	= { 0, };

	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( (CObj*)pUser ) )
	{
		ar >> nId;
		ar.ReadString( lpszGuild, sizeof( lpszGuild ) );
		CItemElem* pItemElem	= (CItemElem*)pUser->GetItemId( ITYPE_ITEM, nId );
		if( pItemElem && pItemElem->m_bOnQuerying == FALSE )
		{
			pItemElem->m_bOnQuerying	= TRUE;
			g_DPCoreClient.SendQuerySetGuildName( pUser->m_idPlayer, pUser->m_idGuild, lpszGuild, nId );
		}
	}
}
#endif	// __J0524

void CDPSrvr::PutCreateItemLog( CUser* pUser, CItemElem* pItemElem, const char* action, const char* recv )
{
	LogItemInfo logitem;
	logitem.Action		= action;
	logitem.SendName = pUser->GetName();
	logitem.RecvName = recv;
	logitem.WorldId = pUser->GetWorld()->GetID();
	logitem.Gold = pUser->GetGold();
	logitem.Gold2 = 0;
	logitem.ItemNo = pItemElem->m_dwSerialNumber;
	logitem.ItemName = pItemElem->GetProp()->szName;
	logitem.itemNumber = pItemElem->m_nItemNum;
	logitem.nAbilityOption = 0;
	logitem.Gold_1 = 0;
#ifdef __S0910_NEWITEM_LOG
	logitem.nItemResist = pItemElem->m_bItemResist;
	logitem.nResistAbilityOption = pItemElem->m_nResistAbilityOption;
	logitem.Negudo		= 100;
#endif // __S0910_NEWITEM_LOG
	OnLogItem( logitem );
}

// 클라로부터 탈출요청이 들어옴
void CDPSrvr::OnDoEscape( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( (CObj*)pUser ) )
	{
		pUser->Lock( theLineFile );	// lock

#ifdef __YESCAPE_MOTION
		ItemProp* pItemProp = prj.GetItemProp( II_CHR_SYS_SCR_ESCAPEBLINKWING );
		if( pItemProp )
		{
			if( !pUser->IsSMMode( SM_ESCAPE ) )
			{
				pUser->DoUseItemVirtual( II_CHR_SYS_SCR_ESCAPEBLINKWING, FALSE );
			}
			else
			{
				pUser->AddDefinedText( TID_GAME_STILLNOTUSE );
			}
			
		}
#endif // __YESCAPE_MOTION
		pUser->Unlock( theLineFile );
		return;
	}
}
// V5 player view cells are level 0: LinkMap.cpp g_table[0]=32 and
// Init's m_nVisibilityRange[0]=2. Recheck current cells as well as interest
// membership, so a not-yet-pruned stale view entry cannot expose remote gear.
static BOOL EquipmentQueryInView(CUser* requester,CUser* target)
{
    if (requester==target) return TRUE;
    D3DXVECTOR3 a=requester->GetPos(),b=target->GetPos();
    if (!FlyffRequestValidation::Finite(a.x) || !FlyffRequestValidation::Finite(a.z) ||
        !FlyffRequestValidation::Finite(b.x) || !FlyffRequestValidation::Finite(b.z) ||
        !requester->GetWorld()->VecInWorld(a) || !target->GetWorld()->VecInWorld(b)) return FALSE;
    if (abs((int)(a.x/32.0f)-(int)(b.x/32.0f))>2 ||
        abs((int)(a.z/32.0f)-(int)(b.z/32.0f))>2) return FALSE;
    CCtrl* visible=NULL;
    CMclAutoLock view(requester->m_2pc.m_AddRemoveLock);
    return requester->m_2pc.Lookup(target->GetId(),visible) && visible==(CCtrl*)target;
}

void CDPSrvr::OnQueryEquip(CAr& ar,DPID cache,DPID userId,LPBYTE,u_long)
{
    OBJID id; ar >> id;
    if (ar.IsOverrun() || ar.GetRemaining()!=0) return;
    CMclAutoLock lock(prj.m_AddRemoveLock);
    CUser* requester=g_UserMng.GetUser(cache,userId);
    CUser* target=prj.GetUser(id);
    if (!IsValidObj(requester)) return;
    if (!IsValidObj(target) || !target->IsPlayer() || !requester->GetWorld() ||
        target->GetWorld()!=requester->GetWorld() ||
        g_UserMng.GetUser(target->m_dpidCache,target->m_dpidUser)!=target ||
        !EquipmentQueryInView(requester,target) ||
        (target->IsMode(TRANSPARENT_MODE) && requester->m_dwAuthorization<AUTH_GAMEMASTER))
    { requester->AddText("ERROR Equipment: player is not nearby or visible."); return; }
    if (target->IsMode(EQUIP_DENIAL_MODE) && requester->m_dwAuthorization<AUTH_GAMEMASTER)
    { requester->AddText("ERROR Equipment: this player does not allow equipment inspection."); return; }
    CMclAutoLock targetLock(target->m_AccessLock);
    requester->AddQueryEquip(target);
}

void CDPSrvr::OnQueryEquipSetting(CAr& ar,DPID cache,DPID userId,LPBYTE,u_long)
{
    BOOL allow; ar >> allow;
    if (ar.IsOverrun() || ar.GetRemaining()!=0 || (allow!=FALSE && allow!=TRUE)) return;
    CMclAutoLock lock(prj.m_AddRemoveLock);
    CUser* requester=g_UserMng.GetUser(cache,userId);
    if (!IsValidObj(requester)) return;
    CMclAutoLock userLock(requester->m_AccessLock);
    if (allow) requester->m_dwMode&=~EQUIP_DENIAL_MODE;
    else requester->m_dwMode|=EQUIP_DENIAL_MODE;
    g_UserMng.AddModifyMode(requester);
}
