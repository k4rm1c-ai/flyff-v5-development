#include "stdafx.h"
#include "WorldAttachmentV1.h"
#include "LegacyLoginIngressV1.h"
#ifdef __VOICE_CONTROL_V1
#include "..\VoiceRelay\VoiceBindToken.h"
#include "..\VoiceRelay\VoiceWorldControlWorker.h"
VoiceBindRegistry g_voiceBindRegistry;
VoiceWorldControlWorker g_voiceWorldControlWorker;
bool StartVoiceWorldControl()
{
    wchar_t pipe[256]={0},key[512]={0};
    wchar_t ini[MAX_PATH]={0};
    const DWORD length=GetCurrentDirectoryW(MAX_PATH,ini);
    if(!length || length>=MAX_PATH-16) return false;
    wcscat_s(ini,L"\\VoiceRelay.ini");
    if(!GetPrivateProfileStringW(L"Voice",L"ControlPipe",L"",pipe,256,ini) ||
       !GetPrivateProfileStringW(L"Voice",L"ProtectedKeyFile",L"",key,512,ini)) return false;
    return g_voiceWorldControlWorker.Start(pipe,key);
}
void StopVoiceWorldControl() { g_voiceWorldControlWorker.Stop(); }
#endif
#ifdef __SOCKET_V2_GAMEPLAY_READY
#include "SocketPolicy172.h"
#include "SocketInsertion174.h"
#endif
#include "PiercingResultCountV1.h"
#include "JobScrollEligibility148.h"
#include "JobScrollRefund148.h"
#include "defineText.h"
#include "defineItem.h"
#include "UpgradeInventoryV1.h"
#include "PetAibatt122.h"
#include "GuildRenameTransactionV1.h"
#include "GameNamePolicyV1.h"
#include "ElementChangeV1.h"
#include "defineWorld.h"
#include <bcrypt.h>
#pragma comment(lib,"bcrypt.lib")
#ifdef __GUILDQUEST0826
#include "guildquest.h"
#endif
#include "UpgradeAttemptV1.h"
#include "UpgradeRollV1.h"
#include "defineSkill.h"
#include "dpcoreclient.h"
#include "dpdatabaseclient.h"
#include "dpsrvr.h"
#include "SkillRedistributionNativeV1.h"
#include "definesound.h"
#include "defineObj.h"
#include "user.h"
#include "RequestValidation.h"
#include "AntiCheat.h"
#include "SocketRemovalV1.h"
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

// dwGold�� nPlus�� �� �� �� �ִ°�?
BOOL CanAdd( DWORD dwGold, int nPlus )
{
	return nPlus>0 && dwGold<=(DWORD)INT_MAX && (DWORD)nPlus<=(DWORD)INT_MAX-dwGold;
}


// Preserve float multiplication and truncation for valid shop prices.
static bool ScaleShopPrice(int& price,float rate)
{
	const float adjusted=price*rate;
	if(!FlyffRequestValidation::Finite(adjusted)||(double)adjusted>INT_MAX||(double)adjusted<INT_MIN) return false;
	price=(int)adjusted; return true;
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
	ON_MSG( PACKETTYPE_LEAVE, &CDPSrvr::OnRemoveUser );
	ON_MSG( PACKETTYPE_REPLACE, &CDPSrvr::OnReplace );
	ON_MSG( PACKETTYPE_SUMMONPLAYER, &CDPSrvr::OnSummonPlayer );
	ON_MSG( PACKETTYPE_TELEPORTPLAYER, &CDPSrvr::OnTeleportPlayer );
	ON_MSG( PACKETTYPE_CORR_REQ, &CDPSrvr::OnCorrReq );
	ON_MSG( PACKETTYPE_SCRIPTDLG, &CDPSrvr::OnScriptDialogReq );
	ON_MSG( PACKETTYPE_UPGRADE_NPC_OPEN_V1, &CDPSrvr::OnUpgradeNpcOpen );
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
#ifdef __VOICE_CONTROL_V1
    ON_MSG(PACKETTYPE_VOICE_OPT_IN_V1,&CDPSrvr::OnVoiceOptIn);
#endif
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
	ON_MSG( PACKETTYPE_ANTICHEAT_REPORT, &CDPSrvr::OnAntiCheatReport );
#ifdef __J0703
	ON_MSG( PACKETTYPE_PLAYERCORR, &CDPSrvr::OnPlayerCorr );
	ON_MSG( PACKETTYPE_PLAYERCORR2, &CDPSrvr::OnPlayerCorr2 );
#endif	// __J0703
	ON_MSG( PACKETTYPE_PLAYERSETDESTOBJ, &CDPSrvr::OnPlayerSetDestObj );
    ON_MSG(PACKETTYPE_EXP_BOX_COLLECTION_CANCEL_V1,&CDPSrvr::OnExpBoxCollectionCancel);
	ON_MSG( PACKETTYPE_TRADE, &CDPSrvr::OnTrade );
	ON_MSG( PACKETTYPE_CONFIRMTRADE, &CDPSrvr::OnConfirmTrade );
	ON_MSG( PACKETTYPE_CONFIRMTRADECANCEL, &CDPSrvr::OnConfirmTradeCancel )
	ON_MSG( PACKETTYPE_TRADECANCEL, &CDPSrvr::OnTradeCancel );
	ON_MSG( PACKETTYPE_DOUSEITEM, &CDPSrvr::OnDoUseItem );
    ON_MSG(PACKETTYPE_ELEMENT_CHANGE_V1,&CDPSrvr::OnElementChangeV1);
    ON_MSG(PACKETTYPE_PARTY_SUMMON_REPLY_V1,&CDPSrvr::OnPartySummonReplyV1);
    ON_MSG(PACKETTYPE_LOOTER_PET_CONTROL_V1,&CDPSrvr::OnLooterPetControlV1);
	ON_MSG( PACKETTYPE_TRADECONFIRM, &CDPSrvr::OnTradelastConfrim );
	ON_MSG( PACKETTYPE_MOVERFOCOUS, &CDPSrvr::OnMoverFocus );

/*________________________________________________________________________________*/
	ON_MSG( PACKETTYPE_DROPITEM, &CDPSrvr::OnDropItem );
	ON_MSG( PACKETTYPE_DELETE_UNDROPPABLE_ITEM, &CDPSrvr::OnDeleteUndroppableItem );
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
	ON_MSG( PACKETTYPE_SETTARGET, &CDPSrvr::OnSetTarget );	// Core�� ������ �ϴ��� Ȯ���� �ٰ�.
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
	ON_MSG( PACKETTYPE_MESSENGER_SEARCH, &CDPSrvr::OnMessengerSearch );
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
	ON_MSG( PACKETTYPE_NW_GUILDLOGO, &CDPSrvr::OnGuildLogo );			// �ΰ� ���� 
	ON_MSG( PACKETTYPE_NW_GUILDCONTRIBUTION, &CDPSrvr::OnGuildContribution );		// ���嵵 
	ON_MSG( PACKETTYPE_NW_GUILDNOTICE, &CDPSrvr::OnGuildNotice );		// ��������  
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
    ON_MSG(PACKETTYPE_PIERCINGREMOVE_V1,&CDPSrvr::OnPiercingRemoveV1);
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
    if(pfn && dw!=PACKETTYPE_LEAVE) {
        CUser* stale=g_UserMng.GetUser(idFrom,*(UNALIGNED LPDPID)lpMsg);
        if(stale && (stale->m_expStaleDiscard||
            (stale->GuildScrollPending()&&dw!=PACKETTYPE_PING))) pfn=NULL;
    }
    if( pfn && !AntiCheat_CheckPacket( g_UserMng.GetUser( idFrom, *(UNALIGNED LPDPID)lpMsg ), dw ) ) pfn = NULL;

	if( pfn ) {
		if( dw != PACKETTYPE_PING && dw != PACKETTYPE_PLAYERMOVED && dw != PACKETTYPE_PLAYERMOVED2 )
		{
			CUser* active = g_UserMng.GetUser( idFrom, *(UNALIGNED LPDPID)lpMsg );
			if( IsValidObj( (CObj*)active ) ) active->m_dwMessengerActivityTick = GetTickCount();
		}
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
    if(!g_UserMng.AddCache(dpid)){DestroyPlayer(dpid);return;}
	Add( dpid );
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

#include "WorldReconnectCleanupV1.h"

void CDPSrvr::OnAddUser( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE, u_long )
{
    char lpszAccount[MAX_ACCOUNT]={0},lpszpw[MAX_PASSWORD]={0},address[16]={0};
    struct Scrub {char* p;~Scrub(){SecureZeroMemory(p,MAX_PASSWORD);}} scrub={lpszpw};
    DWORD dwAuthKey=0,commandRevision=0;u_long idPlayer=0;BYTE nSlot=0;
    __int64 commandSession=0;
    ar >> dwAuthKey >> idPlayer >> nSlot;
    if(!LegacyLoginIngressV1::ReadField(ar,lpszAccount,32) ||
       !LegacyLoginIngressV1::ReadField(ar,lpszpw,32) ||
       !LegacyLoginIngressV1::ReadField(ar,address,15))return;
    ar >> commandSession >> commandRevision;
    if(ar.IsOverrun()||ar.GetRemaining()!=0||!idPlayer||idPlayer==NULL_ID||nSlot>=3||
       !WorldAttachmentV1::Valid({dwAuthKey,commandSession,commandRevision}))return;
    prj.m_AddRemoveLock.Enter(theLineFile);
    g_UserMng.m_AddRemoveLock.Enter(theLineFile);
    CUser* existing=g_UserMng.GetUser(dpidCache,dpidUser);
    CUser* owner=g_UserMng.GetUserByPlayerID(idPlayer);
    const bool pending=g_UserMng.m_expPendingDeletes.count(idPlayer)!=0;
    const WorldAttachmentV1::Identity incoming={dwAuthKey,commandSession,commandRevision};
    if(existing || owner || pending)
    {
        CUser* resident=owner?owner:existing;
        const bool exactRetry=existing && existing->m_expJoinOwner==idPlayer &&
            WorldAttachmentV1::Matches({existing->m_dwAuthKey,existing->m_commandSession,
                existing->m_commandRevision},incoming,true);
        if(exactRetry)
            WriteLog("WORLD_DUPLICATE_JOIN_ROUTE_IGNORED");
        else
        {
#ifdef __BUGFIX_ROLLBACK1207
            // V15 requests destruction of the old attachment too. Unlike
            // legacy V15, never destroy a newer or already-saving resident.
            if(resident && !resident->IsDelete())
            {
                const WorldAttachmentV1::Identity old={resident->m_dwAuthKey,
                    resident->m_commandSession,resident->m_commandRevision};
                const bool mapped=resident->m_dpidCache!=DPID_UNKNOWN &&
                    resident->m_dpidUser!=DPID_UNKNOWN &&
                    g_UserMng.GetUser(resident->m_dpidCache,resident->m_dpidUser)==resident;
                const bool departing=pending || resident->m_expLogoutPending ||
                    resident->m_dwDestroyTime!=0;
                if(WorldReconnectCleanupV1::RetireOlder(old,incoming,
                    resident->m_idPlayer==idPlayer && resident->m_expJoinOwner==idPlayer,
                    _stricmp(resident->m_playAccount.lpszAccount,lpszAccount)==0,
                    mapped,departing))
                {
                    WriteLog("WORLD_RECONNECT_OLD_ATTACHMENT_CLEANUP owner=%u",idPlayer);
                    QueryDestroyPlayer(resident->m_dpidCache,resident->m_dpidUser,
                        old.auth,old.generation,old.attachment);
                }
            }
            QueryDestroyPlayer(dpidCache,dpidUser,dwAuthKey,commandSession,commandRevision);
#endif
            WriteLog("WORLD_DUPLICATE_OWNER_JOIN_REJECTED owner=%u pending=%u",idPlayer,pending?1u:0u);
        }
    }
    else if(CUser* user=g_UserMng.AddUser(dpidCache,dpidUser))
    {
        user->m_dwAuthKey=dwAuthKey;
        lstrcpy(user->m_playAccount.lpAddr,address);
        user->m_commandSession=commandSession;
        user->m_commandRevision=commandRevision;
        BEFORESENDDUAL(out,PACKETTYPE_JOIN,dpidCache,dpidUser);
        out << dwAuthKey;
        user->m_expJoinOwner=idPlayer;
        if(user->m_expSaveNonce)
        {
            out.WriteString(lpszAccount);out.WriteString(lpszpw);out << nSlot << idPlayer;
            out.Write(&user->m_expSaveNonce,sizeof(user->m_expSaveNonce));
            SEND(out,&g_dpDBClient,DPID_SERVERPLAYER);
        }
        else
        {
#ifdef __BUGFIX_ROLLBACK1207
            QueryDestroyPlayer(dpidCache,dpidUser,dwAuthKey,commandSession,commandRevision);
#endif
            g_UserMng.RemoveUser(dpidCache,dpidUser,FALSE);
        }
    }
    g_UserMng.m_AddRemoveLock.Leave(theLineFile);
    prj.m_AddRemoveLock.Leave(theLineFile);
}

void CDPSrvr::OnRemoveUser( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE, u_long )
{
    WorldAttachmentV1::Identity incoming={};
    if(!WorldAttachmentV1::Read(ar,incoming))return;
    prj.m_AddRemoveLock.Enter(theLineFile);
    g_UserMng.m_AddRemoveLock.Enter(theLineFile);
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if(pUser && WorldAttachmentV1::Matches({pUser->m_dwAuthKey,pUser->m_commandSession,pUser->m_commandRevision},incoming,true)) 
	{
		AntiCheat_OnLeave( pUser );
		pUser->OnTradeRemoveUser();
		g_UserMng.RemoveUser( dpidCache, dpidUser, TRUE );	//	CUserMng::DestroyPlayer() -> SAFE_DELETE( pUser )
	}
	else 
	{
		WriteLog("WORLD_STALE_CACHE_LEAVE_IGNORED");
	}
    g_UserMng.m_AddRemoveLock.Leave(theLineFile);
    prj.m_AddRemoveLock.Leave(theLineFile);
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

#ifdef __VOICE_CONTROL_V1
static bool VoiceBuildState(CUser* user,VoiceControlWire140::Event& state)
{
    if(!user || !user->m_idPlayer || user->m_commandSession<=0 ||
       !user->m_commandRevision || !user->GetWorld()) return false;
    const D3DXVECTOR3 position=user->GetPos();
    if(!(position.x>=-1000000.0f && position.x<=1000000.0f &&
         position.z>=-1000000.0f && position.z<=1000000.0f)) return false;
    state.version=1;state.kind=1;state.character=user->m_idPlayer;
    state.owner=g_uKey;state.world=user->GetWorld()->GetID();
    state.party=user->m_idparty;state.revision=user->m_commandRevision;
    state.session=static_cast<uint64_t>(user->m_commandSession);
    state.xCentimeters=static_cast<int32_t>(position.x*100.0f);
    state.zCentimeters=static_cast<int32_t>(position.z*100.0f);
    return true;
}
void VoicePublishUserState(CUser* user)
{
    if(!user || !user->m_voiceOptIn) return;
    const ULONGLONG now=GetTickCount64();
    if(user->m_voiceLastPublishedParty==user->m_idparty &&
       now-user->m_voiceLastPublishedTick<500) return;
    VoiceControlWire140::Event state{};
    if(!VoiceBuildState(user,state) || !g_voiceWorldControlWorker.Publish(state)) {
        user->m_voiceOptIn=false;
        VoiceSessionKey key={user->m_idPlayer,g_uKey,
            static_cast<uint64_t>(user->m_commandSession),user->m_commandRevision};
        g_voiceBindRegistry.RevokeIfMatches(key);
        g_voiceWorldControlWorker.Revoke(key);
        return;
    }
    user->m_voiceLastPublishedTick=now;
    user->m_voiceLastPublishedParty=user->m_idparty;
}
void CDPSrvr::OnVoiceOptIn(CAr& ar,DPID dpidCache,DPID dpidUser,LPBYTE,u_long)
{
    BYTE enabled=0;
    ar >> enabled;
    if(ar.IsOverrun() || ar.GetRemaining()!=0 || enabled>1) return;
    CUser* user=g_UserMng.GetUser(dpidCache,dpidUser);
    if(!IsValidObj((CObj*)user) || !user->m_idPlayer ||
       user->m_commandSession<=0 || !user->m_commandRevision || !user->GetWorld())
        return;
    const VoiceSessionKey key={user->m_idPlayer,g_uKey,
        static_cast<uint64_t>(user->m_commandSession),user->m_commandRevision};
    if(!enabled) {
        user->m_voiceOptIn=false;
        g_voiceBindRegistry.RevokeIfMatches(key);
        g_voiceWorldControlWorker.Revoke(key);
        return;
    }
    if(g_uKey!=301){
        user->AddText("Voice chat is currently available on Iblis only.");
        return;
    }
    VoiceBindToken token{};
    if(!g_voiceBindRegistry.Issue(key,GetTickCount64(),token)) return;
    VoiceControlWire140::Event state{};
    if(!VoiceBuildState(user,state)) {
        g_voiceBindRegistry.RevokeIfMatches(key);
        return;
    }
    VoiceBindControl::Event bind{};
    bind.version=2;bind.kind=1;bind.character=key.character;
    bind.owner=key.owner;bind.revision=key.revision;bind.session=key.session;
    bind.expiresMs=token.expiresMs;
    memcpy(bind.token,token.bytes.data(),sizeof(bind.token));
    if(!g_voiceWorldControlWorker.SendPair(state,bind)) {
        g_voiceBindRegistry.RevokeIfMatches(key);
        return;
    }
    user->m_voiceOptIn=true;
    user->m_voiceLastPublishedTick=GetTickCount64();
    user->m_voiceLastPublishedParty=user->m_idparty;
    BEFORESENDSOLE(out,PACKETTYPE_VOICE_BIND_GRANT_V1,user->m_dpidUser);
    out << user->m_idPlayer;
    out.Write(token.bytes.data(),static_cast<u_int>(token.bytes.size()));
    out << static_cast<DWORD>(30000);
    SEND(out,&g_DPSrvr,user->m_dpidCache);
}
#endif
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
		if( pUser->m_dwAuthorization >= AUTH_LOGCHATTING )		// �Ϲ������� �ƴϸ� �α׳��� ��� �α׳���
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
		ar >> nPart;		// Ŭ�󿡼� ����Ŭ���ؼ� ����� �ش�������ȣ�� ���� ���ƿ´�.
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
    BYTE nItemType=0,nSrcIndex=0,nDestIndex=0;
    ar>>nItemType>>nSrcIndex>>nDestIndex;
    if(ar.IsOverrun() || ar.GetRemaining()!=0 || nItemType!=ITYPE_ITEM ||
       nSrcIndex==nDestIndex)return;

    CMclAutoLock projectLock(prj.m_AddRemoveLock);
    CUser* pUser=g_UserMng.GetUser(dpidCache,dpidUser);
    if(!IsValidObj(pUser))return;
    CMclAutoLock userLock(pUser->m_AccessLock);
    CItemContainer<CItemElem>& bag=pUser->m_Inventory;
    if(!bag.m_apItem || !bag.m_apIndex || nSrcIndex>=bag.GetSize() ||
       nDestIndex>=bag.GetSize() || nSrcIndex>=MAX_INVENTORY || nDestIndex>=MAX_INVENTORY)return;
    const DWORD src=bag.m_apIndex[nSrcIndex],dst=bag.m_apIndex[nDestIndex];
    if(src>=(DWORD)bag.GetMax() || dst>=(DWORD)bag.GetMax() || src==dst)return;
    if(bag.m_apItem[src].m_dwObjId!=src || bag.m_apItem[dst].m_dwObjId!=dst ||
       bag.m_apItem[src].m_dwObjIndex!=nSrcIndex || bag.m_apItem[dst].m_dwObjIndex!=nDestIndex)return;
    CItemElem* source=bag.GetAt(nSrcIndex);
    CItemElem* destination=bag.GetAt(nDestIndex);
    // Donor reservation checks with the native V5 slot mapping and wire format.
    if(!UpgradeInventoryV1::Usable(bag,source) ||
       (destination && !UpgradeInventoryV1::Usable(bag,destination)))return;
    bag.Swap(nSrcIndex,nDestIndex);
    pUser->AddMoveItem(nItemType,nSrcIndex,nDestIndex);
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
	if( ar.IsOverrun() || ar.GetRemaining()!=0 || !FlyffRequestValidation::Finite(vPos.x) || !FlyffRequestValidation::Finite(vPos.y) || !FlyffRequestValidation::Finite(vPos.z) ) return;

	CUser* pUser = g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj(pUser) )
		pUser->DropItem( (DWORD)dwItemType, (DWORD)dwItemId, nDropNum, vPos );
}

void CDPSrvr::OnDeleteUndroppableItem( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE, u_long uBufSize )
{
	if( uBufSize > 20 ) return;
	DWORD dwObjId = 0, dwItemId = 0, dwCount = 0;
	ar >> dwObjId >> dwItemId >> dwCount;
	if( ar.IsOverrun() || ar.GetRemaining() != 0 || dwObjId > 255 ||
		dwCount == 0 || dwCount > 32767 ) return;
	CUser* user = g_UserMng.GetUser( dpidCache, dpidUser );
	if( !IsValidObj( user ) || !user->IsDropableState( FALSE ) ||
		user->m_pTrader || user->m_pVendor || user->m_bBank ) return;
	CItemBase* base = user->GetItemId( ITYPE_ITEM, dwObjId );
	if( !base || !base->GetProp() || base->m_dwObjId != dwObjId ||
		base->m_dwItemId != dwItemId || base->m_nTrade ||
		user->m_Inventory.IsEquip( dwObjId ) ) return;
	CItemElem* item = (CItemElem*)base;
	if( item->m_nItemNum != (int)dwCount ||
		base->GetProp()->dwItemKind3 == IK3_QUEST ||
		base->GetProp()->dwItemKind3 == IK3_EVENTMAIN ||
		base->GetProp()->dwItemKind1 == IK1_CHARGED ) return;
	if( dwItemId != II_WEA_HAN_HAND &&
		prj.m_modelMng.GetModelElem( OT_ITEM, dwItemId ) ) return;
	user->RemoveItem( ITYPE_ITEM, (BYTE)dwObjId, (short)dwCount );
	WriteLog( "PERMANENT_ITEM_DELETE player=%s obj=%u item=%u count=%u",
		user->GetName(), dwObjId, dwItemId, dwCount );
}

void CDPSrvr::OnDropGold( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	DWORD dwGold;
	D3DXVECTOR3 vPos;
	ar >> dwGold >> vPos;
	if( ar.IsOverrun() || ar.GetRemaining()!=0 || !FlyffRequestValidation::Finite(vPos.x) || !FlyffRequestValidation::Finite(vPos.y) || !FlyffRequestValidation::Finite(vPos.z) ) return;

	BOOL bLimit = FALSE;
	if( dwGold > 30000 )	// 3�� ��� �̻��� ���� ����߸� �� �����ϴ�. 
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
    CMclAutoLock tradeProjectLock(prj.m_AddRemoveLock);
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
        if(!pTrader->IsPlayer() || pTrader==pUser)return;
        CMover* first=pUser->m_idPlayer<pTrader->m_idPlayer ? (CMover*)pUser : pTrader;
        CMover* second=first==pUser ? pTrader : (CMover*)pUser;
        CMclAutoLock tradeFirstLock(first->m_AccessLock);
        CMclAutoLock tradeSecondLock(second->m_AccessLock);
        // Recheck after invitation: either participant may have died.
        if (pUser->IsDie() || pTrader->IsDie()) return;

		chASSERT( pUser == pTrader->m_pTrader );

		if( pUser->m_bTradeOk == FALSE && pTrader->m_bTradeOk == FALSE )
		{
			ar >> i >> nItemType >> nId >> nItemNum;
            if (ar.IsOverrun() || ar.GetRemaining()!=0 || nItemNum < 1) return;
			if( i >= MAX_TRADE )	// .masq//: SEC-05
				return;
			CItemBase* pItemBase	= pUser->GetItemId( nItemType, nId );
			if( pItemBase == NULL || !pItemBase->GetProp() || pItemBase->m_nTrade != 0 || pItemBase->m_nVend != 0 || pUser->m_apTrade[i] != NULL ) {
				//
				return;
			}
			if( nItemType!=pItemBase->m_dwItemType )return;
            if( ITYPE_ITEM == pItemBase->m_dwItemType && !UpgradeInventoryV1::Usable(pUser->m_Inventory,(CItemElem*)pItemBase) )return;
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
			
			if(nItemNum<=0)return;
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
    CMclAutoLock tradeProjectLock(prj.m_AddRemoveLock);
	BYTE i;

	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	CMover* pTrader	= ( pUser ? pUser->m_pTrader : NULL );
	CWorld* pWorld;

	if( IsValidObj( (CObj*)pUser ) && ( pWorld = pUser->GetWorld() ) && pUser->m_bTradeOk == FALSE &&
		IsValidObj( (CObj*)pTrader ) && pTrader->GetWorld() == pWorld && pTrader->m_bTradeOk == FALSE && pTrader->m_pTrader == pUser )
	{
        if(!pTrader->IsPlayer() || pTrader==pUser)return;
        CMover* first=pUser->m_idPlayer<pTrader->m_idPlayer ? (CMover*)pUser : pTrader;
        CMover* second=first==pUser ? pTrader : (CMover*)pUser;
        CMclAutoLock tradeFirstLock(first->m_AccessLock);
        CMclAutoLock tradeSecondLock(second->m_AccessLock);
        // Recheck after invitation: either participant may have died.
        if (pUser->IsDie() || pTrader->IsDie()) return;

		ar >> i;
            if (ar.IsOverrun() || ar.GetRemaining()!=0) return;
		if( i >= MAX_TRADE )	// .masq//: SEC-05
			return;

		CItemBase* pItemBase	= pUser->m_apTrade[i];
#ifdef __OPTIMIZEMOVERITEM1203
            if(!UpgradeInventoryV1::OwnedTradeItem(pUser->m_Inventory,pItemBase))return;
#endif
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
    CMclAutoLock tradeProjectLock(prj.m_AddRemoveLock);
	DWORD dwGold;
	ar >> dwGold;
            if (ar.IsOverrun() || ar.GetRemaining()!=0 || dwGold>(DWORD)INT_MAX) return;
	
	int nGold = dwGold;
	if( nGold <= 0 )
		return;

	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	CMover* pTrader	= ( pUser ? pUser->m_pTrader : NULL );
	CWorld* pWorld;

	if( IsValidObj( (CObj*)pUser ) && ( pWorld = pUser->GetWorld() ) && pUser->m_bTradeOk == FALSE &&
		IsValidObj( (CObj*)pTrader ) && pTrader->GetWorld() == pWorld && pTrader->m_bTradeOk == FALSE && pTrader->m_pTrader == pUser )
	{
        if(!pTrader->IsPlayer() || pTrader==pUser)return;
        CMover* first=pUser->m_idPlayer<pTrader->m_idPlayer ? (CMover*)pUser : pTrader;
        CMover* second=first==pUser ? pTrader : (CMover*)pUser;
        CMclAutoLock tradeFirstLock(first->m_AccessLock);
        CMclAutoLock tradeSecondLock(second->m_AccessLock);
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
    CMclAutoLock tradeProjectLock(prj.m_AddRemoveLock);
    if(ar.IsOverrun() || ar.GetRemaining()!=0)return;
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	CMover* pTrader	= ( pUser ? pUser->m_pTrader : NULL );
	CWorld* pWorld;

	if( IsValidObj( (CObj*)pUser ) && ( pWorld = pUser->GetWorld() ) && pUser->m_bTradeOk == FALSE &&
		IsValidObj( (CObj*)pTrader ) && pTrader->GetWorld() == pWorld && pTrader->m_bTradeOk == FALSE && pTrader->m_pTrader == pUser )
	{
        if(!pTrader->IsPlayer() || pTrader==pUser)return;
        CMover* first=pUser->m_idPlayer<pTrader->m_idPlayer ? (CMover*)pUser : pTrader;
        CMover* second=first==pUser ? pTrader : (CMover*)pUser;
        CMclAutoLock tradeFirstLock(first->m_AccessLock);
        CMclAutoLock tradeSecondLock(second->m_AccessLock);
        // Recheck after invitation: either participant may have died.
        if (pUser->IsDie() || pTrader->IsDie()) return;

		pUser->m_dwTradeGold	= 0;

		pUser->AddTradeClearGold( pUser->GetId() );
		( (CUser*)pTrader )->AddTradeClearGold( pUser->GetId() );
	}
}

void CDPSrvr::OnTradeCancel( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
    CMclAutoLock tradeProjectLock(prj.m_AddRemoveLock);
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	CMover* pTrader		= ( pUser ? pUser->m_pTrader : NULL );
	CWorld* pWorld;
	if( IsValidObj( (CObj*)pUser ) && ( pWorld = pUser->GetWorld() ) &&
		IsValidObj( (CObj*)pTrader ) && pTrader->GetWorld() == pWorld && pTrader->m_pTrader == pUser )
	{
        if(!pTrader->IsPlayer() || pTrader==pUser)return;
        CMover* first=pUser->m_idPlayer<pTrader->m_idPlayer ? (CMover*)pUser : pTrader;
        CMover* second=first==pUser ? pTrader : (CMover*)pUser;
        CMclAutoLock tradeFirstLock(first->m_AccessLock);
        CMclAutoLock tradeSecondLock(second->m_AccessLock);
		int nMode;
		ar >> nMode;
            if (ar.IsOverrun() || ar.GetRemaining()!=0) return;
		
#ifdef __OPTIMIZEMOVERITEM1203
            UpgradeInventoryV1::ClearTradeOffers(pUser->m_Inventory,pUser->m_apTrade,MAX_TRADE);
            UpgradeInventoryV1::ClearTradeOffers(pTrader->m_Inventory,pTrader->m_apTrade,MAX_TRADE);
#else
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
#endif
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
    CMclAutoLock tradeProjectLock(prj.m_AddRemoveLock);
    if(ar.IsOverrun() || ar.GetRemaining()!=0)return;
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	CMover* pTrader		= ( pUser ? pUser->m_pTrader : NULL );	
	CWorld* pWorld;


	if( IsValidObj( (CObj*)pUser ) && ( pWorld = pUser->GetWorld() ) && pUser->m_bTradeOk == TRUE && 
		IsValidObj( (CObj*)pTrader ) && pTrader->GetWorld() == pWorld && pTrader->m_pTrader == pUser && pTrader->m_bTradeOk == TRUE )
	{
        if(!pTrader->IsPlayer() || pTrader==pUser)return;
        CMover* first=pUser->m_idPlayer<pTrader->m_idPlayer ? (CMover*)pUser : pTrader;
        CMover* second=first==pUser ? pTrader : (CMover*)pUser;
        CMclAutoLock tradeFirstLock(first->m_AccessLock);
        CMclAutoLock tradeSecondLock(second->m_AccessLock);
        // Recheck after invitation: either participant may have died.
        if (pUser->IsDie() || pTrader->IsDie()) return;

		int userAfter=0,traderAfter=0;
        const BOOL bGoldOK=FlyffRequestValidation::TradeGoldResult(pUser->GetGold(),pUser->m_dwTradeGold,pTrader->m_dwTradeGold,userAfter) &&
            FlyffRequestValidation::TradeGoldResult(pTrader->GetGold(),pTrader->m_dwTradeGold,pUser->m_dwTradeGold,traderAfter);

        if( pTrader->m_bTradeOkConfirm == TRUE )	// consent	// �ٸ� ����ڰ� ���� ok�� ������ ��ȯ�� �����Ǵ� ���
		{
			// pPlayer�� ���� ok�� ���� ������̰� pTrdaer�� ���� ok�� ���� ������̴�.	

			// anPlayer[3]�� player��  trader���� �� �������� ������ �����̴�. [0]�� ������, [1]�� ī��, [2]�� ť���̴�.
			// anTrader[3]�� trader�� player���� �� �������� ������ �����̴�.	"	"
#ifdef __OPTIMIZEMOVERITEM1203
            int nPlayers=0,nTraders=0,userFree=0,traderFree=0;
            const bool offersValid=
                UpgradeInventoryV1::TradeOfferSet(pUser->m_Inventory,pUser->m_apTrade,MAX_TRADE,nPlayers,userFree) &&
                UpgradeInventoryV1::TradeOfferSet(pTrader->m_Inventory,pTrader->m_apTrade,MAX_TRADE,nTraders,traderFree);
#else
#ifdef __OPTIMIZEMOVERITEM1203
			int nPlayers	= 0, nTraders	= 0;
#else	// __OPTIMIZEMOVERITEM1203
			int anPlayer[3], anTrader[3];
			memset( anPlayer, 0, sizeof(anPlayer) );	// 0���� �ʱ�ȭ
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

			// ��ȯ �� ��ŭ ������ �κ��丮 ������ ������ �ִ� ���� �˻��Ѵ�. ���ڸ��� ��ȯ �Ұ� �̹Ƿ� �� ���·� �����Ѵ�.
			#endif
            BOOL fSuccess	= TRUE;	// slow,

#ifdef __OPTIMIZEMOVERITEM1203
			if( bGoldOK == FALSE || !offersValid )
				fSuccess	= FALSE;
			else if( traderFree < nPlayers )
				fSuccess	= FALSE;
			else if( userFree < nTraders )
				fSuccess	= FALSE;
#else	// __OPTIMIZEMOVERITEM1203
            if(!bGoldOK) fSuccess=FALSE;
			else if( ( pTrader->m_Inventory.GetSize() - pTrader->m_Inventory.GetCount() < anPlayer[ITYPE_ITEM] ) ||
				( pTrader->m_Card.GetSize() - pTrader->m_Card.GetCount() < anPlayer[ITYPE_CARD] ) ||
				( pTrader->m_Cube.GetSize() - pTrader->m_Cube.GetCount() < anPlayer[ITYPE_CUBE] ) )
			{
				fSuccess	= FALSE;	// �Ұ�
			}
			else if( ( pUser->m_Inventory.GetSize() - pUser->m_Inventory.GetCount() < anTrader[ITYPE_ITEM] ) ||
				( pUser->m_Card.GetSize() - pUser->m_Card.GetCount() < anTrader[ITYPE_CARD] ) ||
				( pUser->m_Cube.GetSize() - pUser->m_Cube.GetCount() < anTrader[ITYPE_CUBE] ) )
			{
				fSuccess	= FALSE;	// �Ұ�
			}
#endif	// __OPTIMIZEMOVERITEM1203
			else
			{
				// ����
#ifdef __OPTIMIZEMOVERITEM1203
				CItemContainer<CItemElem> u( ITYPE_ITEM, MAX_TRADE );
#else	// __OPTIMIZEMOVERITEM1203
				CItemContainer<CItemElem> u( ITYPE_ITEM, MAX_TRADE );
				CItemContainer<CCardElem> v( ITYPE_CARD, MAX_TRADE );
				CItemContainer<CCubeElem> w( ITYPE_CUBE, MAX_TRADE );
#endif	// __OPTIMIZEMOVERITEM1203
/*
				<Ʈ���̵� �α� - ����� ��>
				pUser->m_szName		= ����� 1
				pTrader->m_szName	= ����� 2
				pUser->GetWorld()->GetID()	= ���
				pItemBase->GetProp()	= ������ ����,

	ACTION + ĳ����1 + ĳ����2 + ��� + �õ�1 + �õ�2 + �ܾ�1 + �ܾ�2 +
	�����۰���1 + �����۰���2 + ( �����۰�����ȣ + �������̸� + ���� )1 + .... + ( �����۰�����ȣ + �������̸� + ���� )2 + .....

*/
				// Ʈ���̵� �α׸� ����
				BEFORESENDDUAL( ar, PACKETTYPE_LOG_ALLITEM, DPID_UNKNOWN, DPID_UNKNOWN );
				ar.WriteString( "T" );
				ar.WriteString( pTrader->GetName() );
				ar.WriteString( pUser->GetName() );
				ar << pUser->GetWorld()->GetID();

				// ���� Ʈ���̵�
				pUser->SetGold(userAfter);
                pTrader->SetGold(traderAfter);

				ar << pTrader->m_dwTradeGold << pUser->m_dwTradeGold;
				ar << pTrader->GetGold() << pUser->GetGold();
				
				u_long uSize1	= 0;
				u_long uOffset1	= ar.GetOffset();
				ar << (DWORD)0;
				u_long uSize2	= 0;
				u_long uOffset2	= ar.GetOffset();
				ar << (DWORD)0;

				// �ӽ÷� �������� ���� �� �ִ� CItemContainer���� u, v, w�� pUser�� Ʈ���̵�  �� �� �������� �־� ����, pUser�� ���� �ش� �������� �����Ѵ�.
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
									pUser->m_Inventory.RemoveAtId( pItemBase->m_dwObjId );	// ����
							}
							else
							{
								// !! �������� ������ �������� �Ϻ� (��: ��10 �� ��4���� Ʈ���̵�)�� �� �����Ƿ� �ΰ� �ڵ尡 �ʿ��ϴ�. ������ ��°�θ� ������.
								u.Add( pItemElem );	// �ӽ� ���ۿ� �߰�
								pUser->m_Inventory.RemoveAtId( pItemBase->m_dwObjId );	// ����
							}
						}
#					ifndef __OPTIMIZEMOVERITEM1203
						// ī�峪 ť��� ������ �����Ƿ� �Ʒ��� ó�������� ����ϴ�.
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
				
//				pTrader�� pUser���� �� �����۵�,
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
									pTrader->m_Inventory.RemoveAtId( pItemBase->m_dwObjId );	// ����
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
								
								pUser->m_Inventory.Add( pItemElem );	// pUser�� pTrader�� �� �������� �߰�
								pTrader->m_Inventory.RemoveAtId( pItemBase->m_dwObjId );	// pTrader�� ������ ����
							}
/*
//							( (CItemElem*)pItemBase )->m_nItemNum	= ����
							uSize1++;
							ar << (DWORD)0;		// ������ ���� ��ȣ
							ar.WriteString( pItemBase->GetItemText() );
							ar << ( (CItemElem*)pItemBase )->m_nItemNum;
							// !! ���� ���������� ������ ������ ���� ������ �ʿ��ϴ�. ����� ��°�θ� �����ϴ�.
							pUser->m_Inventory.Add( (CItemElem*)pItemBase );	// pUser�� pTrader�� �� �������� �߰�
							pTrader->m_Inventory.RemoveAtId( pItemBase->m_dwObjId );	// pTrader�� ������ ����
*/						}
#					ifndef __OPTIMIZEMOVERITEM1203
						// ���� ���� ���� ī�� ť��� ������ �����Ƿ� �Ʒ��� ó���� ����ϴ�.
						else if( pItemBase->m_dwItemType == ITYPE_CARD )
						{
//							ī��, ť��� ������ ����.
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

				// ������ anPlayer�� ���� ������ ���� anPlayer���� �ٸ� �� �ִ�. �ֳ��ϸ�, u.Add()�� ���� �߰��� ��ġ�� �������� ������ �������� �����̴�.
#			ifdef __OPTIMIZEMOVERITEM1203
				nPlayers	= u.GetCount();
#			else	// __OPTIMIZEMOVERITEM1203
				anPlayer[ITYPE_ITEM]	= u.GetCount();
				anPlayer[ITYPE_CARD]	= v.GetCount();
				anPlayer[ITYPE_CUBE]	= w.GetCount();
#			endif	// __OPTIMIZEMOVERITEM1203

//				pUser�� pTrader���� �� �����۵�,
				// ������ ������ ���� ������ ó�� �Ǿ��ٸ�, ���� ó���� Ư���� �� �� �ʿ� ���� �� �ϴ�.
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

//				�� Ʈ���̵�,
//				pUser->m_dwTradeGold	= pUser�� �� ��,
//				pTrader->m_dwTradeGold	= pTrader�� �ص�,

				GETBLOCK( ar, lpBlock, nBlockSize );
				*(UNALIGNED u_long*)( lpBlock + uOffset1 )	= uSize1;
				*(UNALIGNED u_long*)( lpBlock + uOffset2 )	= uSize2;
				
				g_dpDBClient.Send( lpBlock, nBlockSize, DPID_SERVERPLAYER );
				
				pUser->AddTradeConsent();	// !! Ŭ���̾�Ʈ�� ��ȯ ���� �Ǿ����� �˸���. �̸� ���� Neuz�� CDPClient::OnTradeConsent������ ������ ��޵� ������ ���� ó���� �־�� �Ѵ�.
				( (CUser*)pTrader )->AddTradeConsent();

//				g_DPCoreClient.SendTradeOk( pUser, (CUser*)pTrader );
			}

			if( !fSuccess )		// �κ��丮�� ������ ��� ������ ��� ���� ��Ų��.
			{
				// cancel
#ifdef __OPTIMIZEMOVERITEM1203
            UpgradeInventoryV1::ClearTradeOffers(pUser->m_Inventory,pUser->m_apTrade,MAX_TRADE);
            UpgradeInventoryV1::ClearTradeOffers(pTrader->m_Inventory,pTrader->m_apTrade,MAX_TRADE);
#else
				int i = 0;
for( i = 0; i < MAX_TRADE; i++ )
				{
					// !! �̰����� ������ ���� �Ƹ��� ������ ���� ó���� ���� pUser->m_apTrade[i]->m_????(Ʈ���̵����� ������ ��Ÿ���� ����)�� ���� 0(�ʱ�ȭ) ���־�� �Ѵٴ� ���̴�.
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
#endif
				
//				g_DPCoreClient.SendTradeCancel( pUser );

				pUser->AddTradeCancel( NULL_ID, pUser->m_idPlayer );	// !! ��ȯ�� ��� �Ǿ����� Ŭ���̾�Ʈ�� �˸��� �̸� �޴� CDPClient::OnTradeCancel()������ ���� ���� Ʈ���̵� ���� ������ ������ �ʱ�ȭ �ؾ� �Ѵ�.
				( (CUser*)pTrader )->AddTradeCancel( NULL_ID, pUser->m_idPlayer );
			}

			pUser->m_dwTradeGold	= pTrader->m_dwTradeGold	= 0;	// Ʈ���̵� ���� �� �ʱ�ȭ
			pUser->m_pTrader	= pTrader->m_pTrader	= NULL;		// Ʈ���̵� ��뿡 ���� �ʱ�ȭ
			pUser->m_bTradeOkConfirm =  pTrader->m_bTradeOkConfirm = pUser->m_bTradeOk	= pTrader->m_bTradeOk	= FALSE;
		}
		else	// Ok	// ���� ���� ok ��ư�� ���� ���
		{
			pUser->m_bTradeOkConfirm	= TRUE;		// ���� ok�� �������� ǥ��
			pUser->AddTradelastConfirmOk( pUser->GetId() );	// Ŭ�� ������ ok�� �������� ǥ���ϰ� �Ѵ�.
			( (CUser*)pTrader )->AddTradelastConfirmOk( pUser->GetId() );	// Ŭ�� ������ ok�� �������� ǥ���ϰ� �Ѵ�.
		}	}		
}

// ����ڰ� ok ��ư�� ������ ��
void CDPSrvr::OnTradeOk( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
    CMclAutoLock tradeProjectLock(prj.m_AddRemoveLock);
    if(ar.IsOverrun() || ar.GetRemaining()!=0)return;
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	CMover* pTrader		= ( pUser ? pUser->m_pTrader : NULL );
	CWorld* pWorld;
	if( IsValidObj( (CObj*)pUser ) && ( pWorld = pUser->GetWorld() ) && pUser->m_bTradeOk == FALSE &&
		IsValidObj( (CObj*)pTrader ) && pTrader->GetWorld() == pWorld && pTrader->m_pTrader == pUser )
	{
        if(!pTrader->IsPlayer() || pTrader==pUser)return;
        CMover* first=pUser->m_idPlayer<pTrader->m_idPlayer ? (CMover*)pUser : pTrader;
        CMover* second=first==pUser ? pTrader : (CMover*)pUser;
        CMclAutoLock tradeFirstLock(first->m_AccessLock);
        CMclAutoLock tradeSecondLock(second->m_AccessLock);
        // Recheck after invitation: either participant may have died.
        if (pUser->IsDie() || pTrader->IsDie()) return;

//		if( pUser->IsPosAttrDif( pTrader ) ) {
//			//
//			return;
//		}
		if( pTrader->m_bTradeOk == TRUE )	// consent	// �ٸ� ����ڰ� ���� ok�� ������ ��ȯ�� �����Ǵ� ���
		{
			pUser->m_bTradeOk = TRUE;
			( (CUser*)pUser )->AddTradelastConfirm();
			( (CUser*)pTrader )->AddTradelastConfirm();
		}
		else	// Ok	// ���� ���� ok ��ư�� ���� ���
		{
			pUser->m_bTradeOk	= TRUE;		// ���� ok�� �������� ǥ��
			pUser->AddTradeOk( pUser->GetId() );	// Ŭ�� ������ ok�� �������� ǥ���ϰ� �Ѵ�.
			( (CUser*)pTrader )->AddTradeOk( pUser->GetId() );	// Ŭ�� ������ ok�� �������� ǥ���ϰ� �Ѵ�.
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
        if (ar.IsOverrun() || !WorldAttachmentV1::Valid({commandAuth,commandSession,commandRevision})) return;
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
			if(!pUser) { prj.m_AddRemoveLock.Leave(theLineFile); return; }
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
			if(!ar.IsOverrun()) pUser->RedoEquip( FALSE );
			if(ar.IsOverrun() || !g_UserMng.AddPlayer(pUser,dwWorldID))
			{
#ifdef __BUGFIX_ROLLBACK1207
				QueryDestroyPlayer(dpidCache,dpidUser,commandAuth,commandSession,commandRevision);
#endif
				g_UserMng.RemoveUser(dpidCache,dpidUser,FALSE);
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
		if(!pMover) return;

		CObj::LockMethod( METHOD_NONE, __LINE__, __FILE__  );
		pMover->Serialize( ar );
		CObj::UnlockMethod( __LINE__, __FILE__ );
		pMover->SetId( NULL_ID );
		pMover->SetPos( vPos );
//		pMover->m_pActMover->UpdateState();
		if(ar.IsOverrun() || !g_WorldMng.AddObj((CObj*)pMover,dwWorldID,TRUE)) { SAFE_DELETE(pMover); }
	}
}
static BOOL UpgradeNpcEligible(CUser* user,OBJID npcId,BYTE mode)
{
    if(!user || !user->GetWorld() || (mode!=1 && mode!=2 && mode!=3 && mode!=SocketRemovalV1::NpcMode)) return FALSE;
    CMclAutoLock objectLock(prj.m_AddRemoveLock);
    CMover* npc=prj.GetMover(npcId);
    if(!IsValidObj(npc) || !npc->IsNPC() || npc->GetWorld()!=user->GetWorld()) return FALSE;
    LPCHARACTER character=npc->GetCharacter();
    if(!character)return FALSE;
    const bool boboko=SocketRemovalV1::IsBoboko(npc->m_szCharacterKey);
    if(mode==SocketRemovalV1::NpcMode && !boboko)return FALSE;
    if(mode==2 && boboko)return FALSE;
    const int menu=mode==1?MMI_UPGRADE:mode==3?MMI_CHANGEELEM:MMI_PIERCING;
    if(!character->m_abMoverMenu[menu])return FALSE;
    D3DXVECTOR3 delta=npc->GetPos()-user->GetPos();
    return D3DXVec3LengthSq(&delta)<=20.0f*20.0f;
}

static BOOL UpgradeNpcSessionValid(CUser* user,BYTE mode)
{
    if(!user || user->m_upgradeNpcMode!=mode || user->m_upgradeNpcId==NULL_ID ||
       (DWORD)(GetTickCount()-user->m_upgradeNpcOpenedAt)>10*60*1000) return FALSE;
    if(!UpgradeNpcEligible(user,user->m_upgradeNpcId,mode)) return FALSE;
    user->m_upgradeNpcOpenedAt=GetTickCount();
    return TRUE;
}

void CDPSrvr::OnUpgradeNpcOpen(CAr & ar,DPID dpidCache,DPID dpidUser,LPBYTE,u_long)
{
    OBJID npcId=NULL_ID; BYTE mode=0; ar >> npcId >> mode;
    CUser* user=g_UserMng.GetUser(dpidCache,dpidUser);
    if(!user) return;
    user->m_upgradeNpcId=NULL_ID; user->m_upgradeNpcMode=0; user->m_upgradeNpcOpenedAt=0;
    if(ar.IsOverrun() || ar.GetRemaining()!=0 || !UpgradeNpcEligible(user,npcId,mode)) return;
    user->m_upgradeNpcId=npcId; user->m_upgradeNpcMode=mode; user->m_upgradeNpcOpenedAt=GetTickCount();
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
				// ����Ʈ ���� ��ȭ�� �´� Ű�� ���� ��ȭ ���� �÷��� �����ϰ� ����Ʈ ������ Ŭ���̾�Ʈ�� �����ش�.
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
		if( pUser->m_pActMover->IsDie() == FALSE )		// Ȥ�ó� �������� �ι������� ���� �ִ°� ���� �ھƵ�.
			return;
		
		pUser->Lock( theLineFile );	// lock1
		CItemElem* pItemElem = pUser->m_Inventory.GetAtItemId( II_SYS_SYS_SCR_RESURRECTION );
        if(pItemElem&&g_dpDBClient.IsPkItemReserved179(pUser->m_idPlayer,
            pItemElem->m_dwObjId,pItemElem->m_dwSerialNumber))
        {
            pUser->Unlock(theLineFile);
            pUser->AddText("Please wait for the reserved resurrection scroll's item-drop save.");
            return;
        }
		if( pItemElem != NULL )
		{
			pUser->m_nDead = PROCESS_COUNT * 5;		// ���� �� 5�ʰ��� ����
			float fRate = pUser->SubDieDecExp();		// �׾ ��Ȱ�ϸ� ��ġ ����,.
			pUser->m_pActMover->ClearState();
			
			pUser->SetHitPoint( (int)(pUser->GetMaxHitPoint() * fRate) );	// hp ȸ��
			
			int nVal	= (int)(pUser->GetMaxManaPoint() * fRate);			// mp ȸ��
			if( pUser->GetManaPoint() < nVal )
				pUser->SetManaPoint( nVal );
			
			nVal	= (int)(pUser->GetMaxFatiguePoint() * fRate);			// fp ȸ��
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
			
			// ���ȭ ������ ��� �α� ����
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
		if( pUser->m_pActMover->IsDie() == FALSE )		// Ȥ�ó� �������� �ι������� ���� �ִ°� ���� �ھƵ�.
		{
			//Message( "RevivalLodeStar : %s ���� �ʾҴµ� ���� Lv=%d Exp=%d", pUser->GetName(), pUser->GetLevel(), pUser->GetExp1() );
			// �̸��� ������ ��찡 �����. ������ �̹� �ѹ� ���� ���Դٰ� �� �ɸ����� �ε彺Ÿ�� �� ������ �����°� �ƴѰ� �ʹ�.
			return;
		}

		pUser->Lock( theLineFile );	// lock1
		
		g_dpDBClient.SendLogLevelUp( (CMover*)pUser, 9 );	// �ε彺Ÿ�� ��Ȱ �α�

		pUser->m_nDead = PROCESS_COUNT * 5;		// ���� �� 5�ʰ��� ����
		float fRate = pUser->SubDieDecExp();		// �׾ ��Ȱ�ϸ� ��ġ ����,.
		pUser->m_pActMover->ClearState();

		pUser->SetHitPoint( (int)(pUser->GetMaxHitPoint() * fRate) );	// hp ȸ��
		
		int nVal	= (int)(pUser->GetMaxManaPoint() * fRate);			// mp ȸ��
		if( pUser->GetManaPoint() < nVal )
			pUser->SetManaPoint( nVal );
		
		nVal	= (int)(pUser->GetMaxFatiguePoint() * fRate);			// fp ȸ��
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
        if(!pUser->GetWorld()||pUser->IsDie()||
           !pUser->GetWorld()->VecInWorld(pUser->GetPos()))return;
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
		g_dpDBClient.SendLogLevelUp( pUser, 3 );	// ��(����)���� ��(�α�_������ DB)
	}
}

void CDPSrvr::OnCorrReq( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );		// ��������κ��� ���ƿ°ų�.
	if( TRUE == IsValidObj( (CObj*)pUser ) )
	{
		OBJID idObj;
		ar >> idObj;
        if(ar.IsOverrun()||!pUser->GetWorld())return;

		prj.m_AddRemoveLock.Enter( theLineFile );
		CMover *pMover = prj.GetMover( idObj );	// ���õ� ������Ʈ�� ������
		if(IsValidObj(pMover)&&pMover->GetWorld()==pUser->GetWorld())
		{
			pUser->AddCorrReq( pMover );	// ��û�� Ŭ�󿡰� ���õ� ������Ʈ�� ������ ����.
		}
		prj.m_AddRemoveLock.Leave( theLineFile );
			
//		g_UserMng.AddSetPos( pUser, pUser->GetPos() );
	}
}

void CDPSrvr::OnCreateGuildCloak( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );		// ��������κ��� ���ƿ°ų�.
	if( TRUE == IsValidObj( (CObj*)pUser ) )
	{
#ifdef __NEWGUILD
		prj.m_AddRemoveLock.Enter( theLineFile );

		// 1. User Lock�� �Ǵ�.
		pUser->Lock( theLineFile );


		// 2. Guild Lock�� �Ǵ�. (���� ���� �Ǿ�� �� : ���� GuildLockǮ�� UserLock Ǯ�����)
		g_GuildMng.m_AddRemoveLock.Enter( theLineFile );

		CGuild *pGuild = pUser->GetGuild();
		if( pGuild == NULL )
		{
			g_GuildMng.m_AddRemoveLock.Leave( theLineFile );
			pUser->Unlock( theLineFile );
			prj.m_AddRemoveLock.Leave( theLineFile );
			return;
		}
		
		
		if( pGuild->m_dwLogo == 0 ||							//  �ΰ��� �����Ǿ� ���� �ʰų�
			pGuild->IsMaster( pUser->m_idPlayer ) == FALSE )	// �����Ͱ� �ƴϰų�
		{
			if( pGuild->m_dwLogo == 0 )
			{
				// �αװ� �������� �ʾƼ� ������
				pUser->AddDefinedText( TID_GAME_GUILDSETTINGLOGO, "" );
			}
			else
			{
				// �����Ͱ� �ƴϹǷ� ������� ����.
				pUser->AddDefinedText( TID_GAME_GUILDONLYMASTERLOGO, "" );
			}
			// 3. ���� ���йǷ� ��� Lock�� �����ϰ� �����ؾ� �Ѵ�. (���� ����)
			g_GuildMng.m_AddRemoveLock.Leave( theLineFile );
			pUser->Unlock( theLineFile );
			prj.m_AddRemoveLock.Leave( theLineFile );
			return;
		}

		// ���â���� ���並 ���� ������ ������� üũ�Ѵ�. ���� ��� ���並 ��� â���� �������̴�. �ƴ϶�� �ּ�ó�� ���ּ���
		if ( MAX_BANK <= pGuild->m_GuildBank.GetCount() )
		{
			// 3. ���� ���йǷ� ��� Lock�� �����ϰ� �����ؾ� �Ѵ�. (���� ����)
			g_GuildMng.m_AddRemoveLock.Leave( theLineFile );
			pUser->Unlock( theLineFile );
			prj.m_AddRemoveLock.Leave( theLineFile );
			pUser->AddDefinedText( TID_GAME_GUILDBANKFULL, "" );		// ���â���� ��á����~
			return;
		}

		// �κ��丮�� ���並 ���� ������ ������� üũ�Ѵ�. ���� ��� ���並 �ڽ��� �κ��丮�� ���� ���̴�. �ƴ϶�� �ּ�ó�� ���ּ���
		/*
		if ( MAX_BANK <= pUser->m_Inventory.GetCount() )
		{
			// 3. ���� ���йǷ� ��� Lock�� �����ϰ� �����ؾ� �Ѵ�. (���� ����)
			g_GuildMng.m_AddRemoveLock.Leave( theLineFile );
			pUser->Unlock( theLineFile );
			// �ΰ��� �������� �ʾҽ��ϴ�. �޽��� ������ .
			return;
		}//*/
		

//		if( ���â���� ���� ����ϳ�? )
		if ( pGuild->m_nGoldGuild >= 10000 )	 // �ϴ� �ð��� �����Ƿ� ������ ���� 
		{
			pGuild->m_nGoldGuild -= 10000;


			// ���â������ �� �����ϰ�		- Ȳġȯ
			// ��� ���並 ���â���� ������Ŵ.
			// �ϴ� â���� ������ �κ��� ����.
			BYTE nId;
			CItemElem itemElem;
			if( pGuild->m_dwLogo == 999 )	// Ŀ���� �ΰ��� �����Ǿ� ������.
				itemElem.m_dwItemId	= II_ARM_S_CLO_CLO_BLANK;		// Ŀ���ҿ� ��¥ �������.
			else
				itemElem.m_dwItemId	= II_ARM_S_CLO_CLO_SYSCLOAK01 + (pGuild->m_dwLogo - 1);
			itemElem.m_nItemNum		= 1;
			// ��� ���̵� ���信 ����. Ŭ�󿡼� ���ڸ� ������� Ŀ���� ���並 �д´�.
			// Ŀ���� ���䰡 �ƴѰ��� �̹�ȣ�� ����̸��� �����ش�.
			itemElem.m_idGuild	= pGuild->m_idGuild;			
			
		
			// �� �κ��� �κ��丮�� ���� �������� �߰��ϴ� �κ��ӵ�.....
			// �κ��丮�� �߰��ϰ� �����ôٸ� �� �κ��� �ּ��� �����Ͽ� �ֽʽÿ�...
			/*
			BOOL bRet = pUser->CreateItem( &itemElem, &nId );
			if( bRet == TRUE )
			{
				// ���䰡 ����� ������ �޽��� Ŭ��� ������ ..
				pUser->AddDefinedText( TID_GAME_GUILDCREATECLOAK, "" );		// ���â���� ���� ����!
			}
			//*/

			// �� �κ��� ��� â���� ���� �������� �߰��ϴ� �κ��ӵ�....

			// a. ��û�� Ŭ�󿡰� ���â�� ��İ� �Ҹ�Ǿ����� �˸���.
			// b. ���� ���� ������ �ִ� ���� ������ Ŭ���̾�Ʈ���� ��İ� �Ҹ�Ǿ����� �˸���.
			// c. �ٸ� ��Ƽ�����¿� �ִ� ���� ������ Ŭ���̾�Ʈ���� ��İ� �Ҹ�Ǿ����� �˸���.
#ifdef __SL0722
			DWORD dwSerialNumber	= xRand();
			itemElem.m_dwSerialNumber = dwSerialNumber;
#endif // __SL0722
			pUser->AddPutItemGuildBank( &itemElem );
			pGuild->m_GuildBank.Add( &itemElem );
			g_UserMng.AddPutItemElem( pUser, &itemElem );
			
			
			// �ڽ��� �������� ������ ���鼭 �����並 �缭 10000��İ� �Ҹ�Ǿ��ٰ� �˷��ش�.
			// ���� �������� ��û�� Ŭ���̾�Ʈ���Ե� �޽����� �Բ� ������.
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
					pUsertmp->AddGetGoldGuildBank( 10000, 2, pMember->m_idPlayer, 1 );	// 2�� ������Ʈ �ؾ��� Ŭ���̰�
				}
			}
			
			// �� ��Ƽ�� �������� �� ��ƾ�� ��� 10000��İ� �Ҹ���� �˷����Ƿ� DPCoreClient�� ĳ�ü����� ��û�Ͽ� 
			// ��� ��Ƽ�¿� 10000��İ� �Ҹ�Ǿ��ٰ� �˸���. ���� ������ �� ��Ƽ�� ������ �� �޽����� �����ؾ� �Ѵ�. ( �����ϰ� �س����� �� �ɷ��� -_- )
			g_DPCoreClient.SendGuildMsgControl_Bank_Penya( pUser, 10000, 2, 1 ); 	// 2�� ������Ʈ �ؾ��� �ٸ� ���弭���� Ŭ���̾�Ʈ
			
#ifdef __SL0722
			UpdateGuildBank(pGuild, GUILD_CLOAK, 0, pUser->m_idPlayer, &itemElem, 10000, 1 ); // 0�� ��� ��ĸ� ������Ʈ �Ѵٴ� ���̴�.(���� ������ ������Ʈ������ -_-)
#else // __SL0722
			UpdateGuildBank(pGuild, GUILD_CLOAK, 0, pUser->m_idPlayer, itemElem.m_dwItemId, 10000 ); // 0�� ��� ��ĸ� ������Ʈ �Ѵٴ� ���̴�.(���� ������ ������Ʈ������ -_-)
#endif // __SL0722
			
			pUser->AddDefinedText( TID_GAME_GUILDCREATECLOAK, "" );
		} 
		else
			pUser->AddDefinedText( TID_GAME_GUILDNEEDGOLD, "" );		// ���â���� ���� ����!


		// ���� ������ �����Ͽ����Ƿ� ��� Lock�� �����ϰ� �۾��� ������. (���� ����)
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
        if(ar.IsOverrun()||!pUser->GetWorld())return;

//		CMclAutoLock	Lock( prj.m_AddRemoveLock );
		prj.m_AddRemoveLock.Enter( theLineFile );	// lock1

		CMover* pMover	= prj.GetMover( objid );
		if(IsValidObj(pMover)&&pMover->GetWorld()==pUser->GetWorld())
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
        if(ar.IsOverrun()||!pUser->GetWorld())return;
        if(objidDest!=NULL_ID){CCtrl* dest=prj.GetCtrl(objidDest);
            if(!IsValidObj(dest)||dest->GetWorld()!=pUser->GetWorld())return;}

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
			if(IsValidObj(ptr)&&ptr->GetWorld()==pUser->GetWorld())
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
        if(ar.IsOverrun()||!pUser->GetWorld())return;

//		CMclAutoLock	Lock( prj.m_AddRemoveLock );
		prj.m_AddRemoveLock.Enter( theLineFile );	// lock1

		CMover* pMover	= prj.GetMover( objid );
		if(IsValidObj(pMover)&&pMover->GetWorld()==pUser->GetWorld())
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
        if(ar.IsOverrun()||!pUser->GetWorld()||!pUser->GetWorld()->VecInWorld(vPos)||!_finite((double)fAngle))return;

		if( NULL_ID == objid )
		{
            if(!AntiCheat_CheckMove(pUser,vPos))return;
			pUser->Lock( theLineFile );	// lock2
			
			pUser->SetPos( vPos );
            if(pUser->GetPos()!=vPos){pUser->Unlock(theLineFile);return;}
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
			if(IsValidObj(ptr)&&ptr->GetWorld()==pUser->GetWorld())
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
						//����Ʈ�� ���ڶ� ��ų������Ҽ� �����ϴ�.
					}
				}
				else
				{
					//�� ��ų�� ������� ���߽��ϴ�.
				}
#endif // __PARTYDEBUG
			}
		}
		else
		{
			// ������ �ƴϰų� ��ȸ�ش��� �ƴϴ�.
		}
	}
	else
	{
		// ��Ƽ�� �� ����~ �������� ���°�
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
    if(ar.IsOverrun() || ar.GetRemaining()!=0 || !uLeaderid || !uMemberid || uLeaderid==uMemberid)return;
    bTroup=FALSE;

//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1

	CUser* pUser = g_UserMng.GetUserByPlayerID( uMemberid );
	CUser* pLeaderUser = g_UserMng.GetUserByPlayerID( uLeaderid );
					
	if( IsValidObj( (CObj*)pLeaderUser ) && IsValidObj( (CObj*)pUser ) && g_UserMng.GetUser(dpidCache,dpidUser)==pLeaderUser )
	{
#ifdef __XDUELPARTY0531
		if( pLeaderUser->m_nDuel == 2 )
		{
			// �ش� ����߿� ��û ���Դ�.
			pLeaderUser->AddDefinedText( TID_GAME_PPVP_ADDPARTY, "" );
		} else
#endif
		{
			if( 0 < (CMover*)pUser->GetPartyId() )	// �̹� ��Ƽ�� ������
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
	ar >> uLeaderid >> nSkill;
    if(ar.IsOverrun()||ar.GetRemaining()!=0||nSkill<ST_CALL||nSkill>ST_GIFTBOX)return;	// uLeaderid	( x )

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
				// ģ����� �Ҳ��� ���
				pMember->AddFriendReqest( uLeaderid, pLeader->m_nJob, (BYTE)pLeader->GetSex(), pLeader->GetName() );
			}
		}
		else
		{
			// �̹� ģ���� ��ϵǾ� ����
		}
		pLeader->Unlock( theLineFile );	// unlock2
	}

	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
}

void CDPSrvr::OnMessengerSearch( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE, u_long uBufSize )
{
    CUser* pUser = g_UserMng.GetUser( dpidCache, dpidUser );
    if( !IsValidObj( (CObj*)pUser ) || uBufSize > 64 ) return;
    char name[MAX_NAME] = { 0 };
    if( !ar.ReadString( name, sizeof(name) ) || ar.IsOverrun() || ar.GetRemaining() != 0 ) return;
    const size_t length = strlen( name );
    if( !length || length >= MAX_NAME ) return;
    for( size_t i = 0; i < length; ++i )
        if( (unsigned char)name[i] < 32 || name[i] == '/' || name[i] == '\\' ) return;
    const DWORD now = GetTickCount();
    if( pUser->m_dwLastMessengerSearchTick && now - pUser->m_dwLastMessengerSearchTick < 2000 )
    { pUser->AddText( "Search User: please wait before searching again." ); return; }
    pUser->m_dwLastMessengerSearchTick = now;
    // Read-only exact-name lookup. Do not expose online location or friend visibility.
    const u_long found = prj.GetPlayerID( name );
    pUser->AddText( found ? "Search User: character found." : "Search User: no character with that exact name." );
}

void CDPSrvr::OnAddFriendNameReqest( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	// �ٸ� ��Ƽ������ �ִ� ĳ���� �߰� ��Ű���� �ھ�� ������ �Ѵ�.
	// �̸����� ���Ƿ� ���忡�� idPlayer�� �ٲ㼭 ����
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
			// �� �̸��� ������ �մ� ĳ���� ����.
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
			// ģ����� �Ҳ��� ���
			pMember->AddFriendReqest( uLeaderid, nLeaderSex );
		}
		else
		{
			pLeader->Unlock();	// unlock
			// �̹� ģ���� ��ϵǾ� ����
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
	// ���⼭ �����̸��� ã�Ƽ� �ٽ� ������
	// ������ ��� �ϸ� �α��ε� ���� ������ �̸��� �˾Ƴ��� �ִ�����
	// �ٽú�����~ ���ϱ� ���� ��������~
}

void CDPSrvr::OnActionPoint( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( (CObj*)pUser ) )
	{
		int nAP;
		ar >> nAP;
		if( ar.IsOverrun() || ar.GetRemaining() != 0 ) return;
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
					// ���۽� ������ ������ ����Ʈ ������ ���� ������Ų��.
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
// �ΰ� ���� 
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

// ���嵵 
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
			pUser->AddDefinedText( TID_GAME_GUILDNOTENGGOLD, "" );	// �κ��� ���̺���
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

// ��������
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
			pUser->AddDefinedText( TID_PK_PARTY_LIMIT, "" );	// ������Ƽ��
			prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
			return;
		}

		if( pUser->IsPVPInspection( pDstUser, 1 ) )
		{
			if( pDstUser->IsMode( PVPCONFIRM_MODE ) )
			{
				pUser->AddDefinedText( TID_PK_MODE_REJECT, "" );	// PVP���� ����Դϴ�
			}
			else
			{
				pDstUser->AddDuelRequest( uidSrc, uidDst );
			}
		}
#else // __NPP_050308
//{{AFX
#ifdef __GUILDWAR
		if( pUser->m_idWar || pDstUser->m_idWar )	// �����߿� ��� ����.
		{
			if( g_eLocal.GetState( EVE_GUILDWAR ) )
				pUser->AddDefinedText( TID_GAME_GUILDWARERRORDUEL, "" );	// �����߿� ��� ���Դ�.
		} 
		else
#endif // GUILDWAR
		{
			if( pDstUser->m_nDuel == 0 )	// ������� �ƴҶ��� ��û�� ����.
			{
#ifndef __NPP_050308
#ifdef __BUGFIX_DUEL050407
				if( pUser->IsFly() || pDstUser->IsFly() )
					pUser->AddText( "You cannot request a duel while either player is flying." );
				else
#endif	// __BUGFIX_DUEL050407
#endif	// __NPP_050308
					pDstUser->AddDuelRequest( uidSrc, uidDst );		// ����뿡�� idSrc�� ��û�Ѱ��� �˸�.
			}
			else
			{
				pUser->AddDefinedText( TID_GAME_ALREADYDUEL, "" );	// �׳��� �̹� �����
			}
		}
//}}AFX
#endif // __NPP_050308
	}
	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
}

// ���¶��� ����.  ��ĳ���Ϳ��� �����϶�� ������� ��.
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
			pSrc->AddDefinedText( TID_PK_PARTY_LIMIT, "" );	// ������Ƽ��
			pDst->AddDefinedText( TID_PK_PARTY_LIMIT, "" );	// ������Ƽ��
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
			pSrc->AddDuelStart( uidDst );	// ���� ���濡 ���� ���̵� �����ָ� �ȴ�.
			pDst->AddDuelStart( uidSrc );
			pSrc->m_timerEndDuel.Reset();
			pDst->m_timerEndDuel.Reset();
			pSrc->SetPosChanged( TRUE );
			pDst->SetPosChanged( TRUE );
		}
#else // __NPP_050308
//{{AFX
		if( pSrc->m_nDuel )		// pSrc�� �̹� ������̶��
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
			pDst->AddText( "You cannot request a duel while either player is flying." );
		}
#endif	// __BUGFIX_DUEL050407
		else
		{
			pSrc->m_nDuel = 1;
			pSrc->m_idDuelOther = pDst->GetId();
			pDst->m_nDuel = 1;
			pDst->m_idDuelOther = pSrc->GetId();
			pSrc->AddDuelStart( uidDst );	// ���� ���濡 ���� ���̵� �����ָ� �ȴ�.
			pDst->AddDuelStart( uidSrc );
		}
//}}AFX
#endif // __NPP_050308
	}

	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
}

// pUser�� ��� ��û�� �ź��ߴ�. pSrc���� �˷��� �Ѵ�.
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
			pSrc->AddDuelNo( pUser->GetId() );	// pSrc���� pUser�� �ź��ߴٴ°� �˸�.

		prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
	}
}

// ��Ƽ��� ----------------------------------------------------------------
// Src�� Dst���� ���� ���ڰ� ��û�ؿԴ�.
void CDPSrvr::OnDuelPartyRequest( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	u_long uidSrc, uidDst;
	ar >> uidSrc >> uidDst;
	
//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1
	
	CUser* pSrcUser	= g_UserMng.GetUser( dpidCache, dpidUser );	// ��û�� ����.
	CUser* pDstUser	= g_UserMng.GetUserByPlayerID( uidDst );	// ��� ����
	if( IsValidObj( pDstUser ) && IsValidObj( pSrcUser ) )
	{
#ifdef __NPP_050308
		if( pDstUser->IsMode( PVPCONFIRM_MODE ) )
		{
			pSrcUser->AddDefinedText( TID_PK_MODE_REJECT, "" );	// PVP���� ����Դϴ�
		}
		else
		{
			if( pSrcUser->IsPVPInspection( pDstUser, 2 ) )
			{
				g_PartyMng.Lock( theLineFile );	// lock2
				CParty* pSrcParty = g_PartyMng.GetParty( pSrcUser->m_idparty );		// ��û���� ��Ƽ����
				if( pSrcParty == NULL || pSrcParty->IsLeader( pSrcUser->m_idPlayer ) == FALSE )
				{
					pSrcUser->AddDefinedText( TID_PK_NO_IPARTYLEADER, "" );	// ��Ƽ���� �ƴմϴ�
					g_PartyMng.Unlock( theLineFile );	// unlock2
					prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
					return;
				}
				CParty *pDstParty = g_PartyMng.GetParty( pDstUser->m_idparty );		// �����޴����� ��Ƽ����.
				if( pDstParty == NULL || pDstParty->IsLeader( pDstUser->m_idPlayer ) == FALSE )
				{
					pSrcUser->AddDefinedText( TID_PK_NO_UPARTYLEADER, "" );		// ������ ��Ƽ���� �ƴմϴ�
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
		if( pSrcUser->m_idWar || pDstUser->m_idWar )	// �����߿� ��� ����.
		{
			if( g_eLocal.GetState( EVE_GUILDWAR ) )
				pSrcUser->AddDefinedText( TID_GAME_GUILDWARERRORDUEL, "" );	// �����߿� ��� ���Դ�.
		} 
		else
#endif // GUILDWAR
			
		if( pSrcUser->m_idparty )
		{
			g_PartyMng.Lock( theLineFile );	// lock2
			CParty* pSrcParty = g_PartyMng.GetParty( pSrcUser->m_idparty );		// ����� ��Ƽ ����.
			if( !pSrcParty->IsLeader( pSrcUser->m_idPlayer ) )	// ��û�ڰ� �ش��� �ƴϸ�
			{
				pSrcUser->AddDefinedText( TID_PARTY_PVPERROR, "" );	// ����� �ش����� �ƴϿ�.
				g_PartyMng.Unlock( theLineFile );	// unlock2
				prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
				return;
			}
			g_PartyMng.Unlock( theLineFile );	// unlock2
			
			if( pDstUser->m_nDuel == 0 )
			{
				if( pDstUser->m_idparty )	// �ϴ� ��밡 �ش��� �ִ°�.
				{
					if( pDstUser->m_idparty != pSrcUser->m_idparty )
					{
						g_PartyMng.Lock( theLineFile );	// lock2
						CParty* pParty = g_PartyMng.GetParty( pDstUser->m_idparty );		// ����� ��Ƽ ����.
						if( pParty && pParty->IsMember( pDstUser->m_idPlayer ) )
						{
							if( pParty->IsLeader( pDstUser->m_idPlayer ) )	// ��밡 �������� Ȯ��.
							{
								// ��뿡�� ����.
								pDstUser->AddDuelPartyRequest( uidSrc, uidDst );

							} else
								pSrcUser->AddDefinedText( TID_GAME_NOTPARTYLEADER, "" );	// �׳��� �ش����� �ƴϿ�.
						} else
							Error( "CDPSrvr::OnDuelPartyRequest : ��Ƽ �б� ���� %d %s", pDstUser->m_idparty, pDstUser->GetName() );
						g_PartyMng.Unlock( theLineFile );	// unlock2
					} else
						pSrcUser->AddDefinedText( TID_GAME_SAMEPARTY, "" );	// �׳��� �ʶ� ���� ��Ƽ��.
				} else
					pSrcUser->AddDefinedText( TID_GAME_HAVENOTPARTY, "" );	// �׳��� ��Ƽ���� �ƴϿ�.
			} else
				pSrcUser->AddDefinedText( TID_GAME_ALREADYDUEL, "" );	// �׳��� ������̿�.
		} else
			pSrcUser->AddDefinedText( TID_GAME_NOPARTY, "" );	// ����� ��Ƽ�� ����.
//}}AFX
#endif // __NPP_050308
	}

	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
}

// ��Ƽ���¶��� ����.  ��� ���� ��Ƽ���鿡�� ����� ���۵��� �˸�.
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
			CParty* pSrcParty = g_PartyMng.GetParty( pSrc->m_idparty );		// ��û���� ��Ƽ����
			if( pSrcParty == NULL || pSrcParty->IsLeader( pSrc->m_idPlayer ) == FALSE )
			{
				Error( "CDPSrvr::OnDuelPartyYes : ��û�� ��Ƽ �б� ���� %d %s", pSrc->m_idparty, pSrc->GetName() );
				g_PartyMng.Unlock( theLineFile );	// unlock2
				prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
				return;
			}
			CParty *pDstParty = g_PartyMng.GetParty( pDst->m_idparty );		// �����޴����� ��Ƽ����.
			//			if( pDstParty == NULL || pDstParty->IsMember( pDst->m_idPlayer ) == FALSE )
			if( pDstParty == NULL || pDstParty->IsLeader( pDst->m_idPlayer ) == FALSE )
			{
				Error( "CDPSrvr::OnDuelPartyYes : ��� ��Ƽ �б� ���� %d %s", pDst->m_idparty, pDst->GetName() );
				g_PartyMng.Unlock( theLineFile );	// unlock2
				prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
				return;
			}

			pSrc->m_timerEndDuel.Reset();
			pDst->m_timerEndDuel.Reset();
			pSrc->SetPosChanged( TRUE );	// UpdateRegionAttr
			pDst->SetPosChanged( TRUE );

			g_DPCoreClient.SendSetPartyDuel( pSrcParty->m_uPartyId, pDstParty->m_uPartyId, TRUE );

			pSrcParty->DoDuelPartyStart( pDstParty );		// �����Ƽ�� ������ ���۵ƴٴ°� ����.
			pDstParty->DoDuelPartyStart( pSrcParty );		// �����Ƽ�� ������ ���۵ƴٴ°� ����.
			
			g_PartyMng.Unlock( theLineFile );	// unlock2
		}
#else // __NPP_050308
//{{AFX
		if( pSrc->m_nDuel )		// pSrc�� �̹� ������̶��
		{
			pDst->AddDefinedText( TID_GAME_ALREADYDUEL, "" );
		} else
		if( pDst->m_nDuel )
		{
			pSrc->AddDefinedText( TID_GAME_ALREADYDUEL, "" );
		} else
		{
			g_PartyMng.Lock( theLineFile );	// lock2
			CParty* pSrcParty = g_PartyMng.GetParty( pSrc->m_idparty );		// ��û���� ��Ƽ����.
//			if( pSrcParty == NULL || pSrcParty->IsMember( pSrc->m_idPlayer ) == FALSE )
			if( pSrcParty == NULL || pSrcParty->IsLeader( pSrc->m_idPlayer ) == FALSE )
			{
				Error( "CDPSrvr::OnDuelPartyYes : ��û�� ��Ƽ �б� ���� %d %s", pSrc->m_idparty, pSrc->GetName() );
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
					if( pMember->GetLevel() <= 14 )		// ������� ����14���ϰ� �ִ��� �˻�.
					{
						pSrc->AddDefinedText( TID_GAME_PPVP_OWNLOWLVPARTY, "" );	// ����� �شܿ� 14�����̸��� �ִ�.
						g_PartyMng.Unlock( theLineFile );	// unlock2
						prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
						return;		// �� ����.
					}
				}
			}

#endif	//__XDUELPARTY0531
			CParty *pDstParty = g_PartyMng.GetParty( pDst->m_idparty );		// �����޴����� ��Ƽ����.
//			if( pDstParty == NULL || pDstParty->IsMember( pDst->m_idPlayer ) == FALSE )
			if( pDstParty == NULL || pDstParty->IsLeader( pDst->m_idPlayer ) == FALSE )
			{
				Error( "CDPSrvr::OnDuelPartyYes : ��� ��Ƽ �б� ���� %d %s", pDst->m_idparty, pDst->GetName() );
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
					if( pMember->GetLevel() <= 14 )		// ��������� ����14���ϰ� �ִ��� �˻�.
					{
						pSrc->AddDefinedText( TID_GAME_PPVP_THERELOWLVPARTY, "" );	// ��� �شܿ� 14�����̸��� �ִ�.
						g_PartyMng.Unlock( theLineFile );	// unlock2
						prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
						return;		// �� ����.
					}
				}
			}
			
#endif	//__XDUELPARTY0531
			
			pSrcParty->DoDuelPartyStart( pDstParty );		// �����Ƽ�� ������ ���۵ƴٴ°� ����.
			pDstParty->DoDuelPartyStart( pSrcParty );		// �����Ƽ�� ������ ���۵ƴٴ°� ����.

			g_PartyMng.Unlock( theLineFile );	// unlock2
		}
//}}AFX
#endif // __NPP_050308
	}

	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
}

// pUser�� ��� ��û�� �ź��ߴ�. pSrc���� �˷��� �Ѵ�.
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
			pSrc->AddDuelPartyNo( pUser->GetId() );		// pSrc���� pUser�� �ź��ߴٴ°� �˸�.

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
        if (!AntiCheat_CheckMove(pUser, v)) return;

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

	if( pUser->m_pActMover->IsFly() )	return;		// ��������ε� �Ϸ� ���Դٸ� ��ҽ�Ű��.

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
        if (!AntiCheat_CheckMove(pUser, v)) return;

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
#ifdef __VOICE_CONTROL_V1
    VoicePublishUserState(pUser);
#endif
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
            !FlyffRequestValidation::Finite(f) || !WorldPositionV1::Finite(fAngleX,fAccPower,fTurnAngle) || !pUser->GetWorld()->VecInWorld(v)) return;
        if (!AntiCheat_CheckMove(pUser, v)) return;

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
            !FlyffRequestValidation::Finite(f) || !WorldPositionV1::Finite(fAngleX,fAccPower,fTurnAngle) || !pUser->GetWorld()->VecInWorld(v)) return;
        if (!AntiCheat_CheckMove(pUser, v)) return;

    if (ar.IsOverrun()) return;
#ifdef _DEBUG
		if( dwStateFlag & OBJSTAF_ACC )	
		{
			int a = 0;
		}
#endif

		if( pUser->m_pActMover->IsFly() == FALSE )	return;	// ������°� �ƴѵ� �̸��� ���Դٸ� ���.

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
#ifdef __VOICE_CONTROL_V1
        VoicePublishUserState(pUser);
#endif
	}
}

// Ŭ��κ��� �ö�� ������ ����.
// ���� ������ ���.
// Anti-cheat phase 2: client integrity report (all logic in AntiCheat.cpp).
void CDPSrvr::OnAntiCheatReport( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE, u_long )
{
	CUser* pUser = g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( pUser ) )
		AntiCheat_OnReport( pUser, ar );
}

void CDPSrvr::OnPlayerAngle( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );

	if(IsValidObj(pUser)&&pUser->m_pActMover&&pUser->GetWorld())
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
		VECTOR v1={}, v2={};
		FVPACK fvp={};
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
        if(ar.IsOverrun()||!pUser->GetWorld()->VecInWorld(v)||
           !WorldPositionV1::Finite(vd.x,vd.y,vd.z)||!_finite((double)f)||
           !WorldPositionV1::Finite(fAngleX,fAccPower,fTurnAngle))return;

#ifdef __BUGFIX_BOT0415
		FLOAT d;
		ar >> d;
        if(ar.IsOverrun()||!_finite((double)d))return;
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

		if( ar.IsOverrun() || !AntiCheat_CheckMove( pUser, v ) ) return;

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
        if(ar.IsOverrun()||!_finite((double)f)||!_finite((double)fAngleX))return;

		pUser->Lock( theLineFile );	// lock
		pUser->SetAngle( f );
		pUser->SetAngleX( fAngleX );
		pUser->Unlock( theLineFile );	// unlock

		g_UserMng.AddMoverAngle( pUser, f, fAngleX );
#endif	// not __J0518
	}
}

void CDPSrvr::OnExpBoxCollectionCancel(CAr& ar,DPID dpidCache,DPID dpidUser,LPBYTE lpBuf,u_long uBufSize)
{
    OBJID id=0; ULONGLONG event=0;
    ar >> id; ar.Read(&event,sizeof(event));
    if(ar.IsOverrun() || ar.GetRemaining()!=0 || !id || !event) return;
    CUser* user=g_UserMng.GetUser(dpidCache,dpidUser);
    if(IsValidObj(user)) user->CancelExpBoxCollection(id,event);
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

        if(ar.IsOverrun()||!pUser->GetWorld()||!pUser->m_pActMover||
           !WorldPositionV1::ValidRange(fRange))return;
#ifdef __BUGFIX_BOT0415
        if(!_finite((double)d))return;
#endif
		CCtrl* pCtrl;
//		CMclAutoLock	Lock( prj.m_AddRemoveLock );
		prj.m_AddRemoveLock.Enter( theLineFile );	// lock1

		pCtrl	= prj.GetCtrl( objid );
		if(IsValidObj((CObj*)pCtrl)&&pCtrl->GetWorld()==pUser->GetWorld()&&
           pUser->GetWorld()->VecInWorld(pCtrl->GetPos()))
		{
			if( pCtrl->GetType()==OT_CTRL && pCtrl->GetIndex()==CI_EXPBOX )
			{
				CCommonCtrl* box=(CCommonCtrl*)pCtrl;
                if(box->m_expBoxOwner!=pUser->m_idPlayer || pUser->IsExpBoxCollecting(objid))
                { prj.m_AddRemoveLock.Leave(theLineFile); return; }
                // Donor collection begins at arrival, never on the click.
                // Do not accept a client-selected remote collection radius.
                fRange=0.0f;
			}
            if(pCtrl->GetType()==OT_ITEM&&((CItem*)pCtrl)->IsPkLedgerGround())
            {
                // Same authoritative reach as V5 CMD_SetUseItem: on foot
                // use native object contact; flight uses its 20-unit reach.
                fRange=pUser->IsFly()?20.0f:0.0f;
            }

#ifdef __BUGFIX_BOT0415
			D3DXVECTOR3 vOut	= pUser->GetPos() - pCtrl->GetPos();
			FLOAT d1	= D3DXVec3LengthSq( &vOut );
			if( fabs( (double)d1-d ) > 100 )
			{
				pUser->ClearDest();
				pUser->ClearDestAngle();
				memset( &pUser->m_CorrAction, 0, sizeof(CORR_ACTION) );
				g_UserMng.AddSetPos( pUser, pUser->GetPos() );
                prj.m_AddRemoveLock.Leave(theLineFile);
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

namespace {
bool ScrollMutationReady(CUser* user)
{
    return IsValidObj(user)&&user->GetWorld()&&!user->IsDie()&&
        user->m_expStateReady&&!user->m_expStaleDiscard&&!user->m_expLogoutPending&&
        !user->m_expPendingClaim.active&&!g_dpDBClient.HasPkReservation179(user->m_idPlayer)&&
        !g_dpDBClient.HasPkClaim180(user->m_idPlayer)&&user->m_Inventory.m_apItem&&
        !user->m_pTrader&&!user->m_pVendor&&!user->m_fVending;
}
}
namespace {
const DWORD PartySummonLifetime=60000;
bool PartySummonReady(CUser* user)
{
    if(!IsValidObj(user) || !user->m_pActMover || !ScrollMutationReady(user) ||
       !user->m_expSaveNonce || user->m_expAwaitingReceipt || user->m_expAwaitingCommit ||
       user->m_bBank || user->m_bGuildBank || user->m_nDuelState ||
       user->IsFly() || user->IsCopy() || user->m_pActMover->IsActAttack() ||
       (user->m_nAtkCnt && user->m_nAtkCnt<SEC1*5))return false;
    // V15 same-map summon. For the V5 beta, restrict to the ordinary
    // overworld: no dungeon, guild-war, event, or channel bypass.
    CWorld* world=user->GetWorld();
    if(world->GetID()!=WI_WORLD_MADRIGAL || !world->VecInWorld(user->GetPos()))return false;
#ifdef __GUILDQUEST0826
    if(CGuildQuestProcessor::GetInstance()->PtInQuestRect(user->GetPos())!=-1)return false;
#endif
    return true;
}
void BeginPartySummon(DPID cache,DPID userId,WORD slot)
{
    CMclAutoLock projectLock(prj.m_AddRemoveLock);
    CUser* leader=g_UserMng.GetUser(cache,userId);
    if(!IsValidObj(leader))return;
    CMclAutoLock userLock(leader->m_AccessLock);
    if(!PartySummonReady(leader) || slot>=(DWORD)leader->m_Inventory.GetMax()){
        leader->AddText("Party summon is unavailable in your current state. No scroll was consumed.");return;
    }
    CItemElem* scroll=leader->m_Inventory.GetAtId(slot);
    if(!UpgradeInventoryV1::Usable(leader->m_Inventory,scroll) ||
       scroll->m_dwItemId!=II_SYS_SYS_SCR_PARTYSUMMON)return;
    const DWORD now=GetTickCount();
    if(leader->m_partySummonActiveToken && FlyffRequestValidation::Fresh(now,leader->m_partySummonActiveTick,PartySummonLifetime)){
        leader->AddText("Your previous party summon is still active. No scroll was consumed.");return;
    }
    CMclAutoLock partyLock(g_PartyMng.m_AddRemoveLock);
    CParty* party=g_PartyMng.GetParty(leader->m_idparty);
    if(!party || party->GetSizeofMember()<2 || party->GetSizeofMember()>MAX_PTMEMBER_SIZE ||
       !party->IsLeader(leader->m_idPlayer) || party->m_aMember[0].m_bRemove){
        leader->AddText("Only the party leader can summon party members. No scroll was consumed.");return;
    }
    CUser* recipients[MAX_PTMEMBER_SIZE];int count=0;
    for(int i=1;i<party->GetSizeofMember();++i){
        if(party->m_aMember[i].m_bRemove)continue;
        CUser* member=g_UserMng.GetUserByPlayerID(party->GetPlayerId(i));
        if(PartySummonReady(member) && member!=leader && member->m_idparty==leader->m_idparty &&
           member->GetWorld()==leader->GetWorld())recipients[count++]=member;
    }
    if(!count){leader->AddText("No eligible party members are in your world. No scroll was consumed.");return;}
    ULONGLONG token=0;
    if(!BCRYPT_SUCCESS(BCryptGenRandom(NULL,(PUCHAR)&token,sizeof(token),BCRYPT_USE_SYSTEM_PREFERRED_RNG)) || !token)return;
    leader->UpdateItem(ITYPE_ITEM,(BYTE)slot,UI_NUM,scroll->m_nItemNum-1);
    leader->m_partySummonActiveToken=token;
    leader->m_partySummonActiveTick=now;
    // Follow the existing party scroll save route; acceptance waits for its receipt.
    g_dpDBClient.SavePlayer(leader,leader->GetWorld()->GetID(),leader->GetPos());
    for(int i=0;i<count;++i){
        CUser* member=recipients[i];
        member->m_partySummonToken=token;
        member->m_partySummonLeaderNonce=leader->m_expSaveNonce;
        member->m_partySummonLeader=leader->m_idPlayer;
        member->m_partySummonParty=leader->m_idparty;
        member->m_partySummonWorld=leader->GetWorld()->GetID();
        member->m_partySummonTick=now;
        member->AddPartySummonInvite(leader->m_idPlayer,leader->m_idparty,token);
    }
    leader->AddText("Party summon invitation sent. Members have 60 seconds to accept.");
}
}
void CDPSrvr::OnLooterPetControlV1(CAr& ar,DPID cache,DPID userId,LPBYTE,u_long)
{
    DWORD petId=0;BYTE action=0,value=0;
    ar>>petId>>action>>value;
    if(ar.IsOverrun()||ar.GetRemaining()!=0||!LooterPetSettingsV1::ValidAction(action,value))return;
    CMclAutoLock projectLock(prj.m_AddRemoveLock);
    CUser* user=g_UserMng.GetUser(cache,userId);
    if(!IsValidObj(user)||!user->IsPlayer()||!user->GetWorld())return;
    CMclAutoLock userLock(user->m_AccessLock);
    if(!user->m_expStateReady||user->m_expStaleDiscard||user->m_expLogoutPending||
       user->m_dpidCache==DPID_UNKNOWN||user->m_idLooterPet!=petId)return;
    CMover* pet=prj.GetMover(petId);
    if(!IsOwnedOriginalLooterPet129(pet,user->GetId())||pet->GetWorld()!=user->GetWorld())return;
    const DWORD now=GetTickCount();
    if(user->m_looterControlTick&&uint32_t(now-user->m_looterControlTick)<150)return;
    user->m_looterControlTick=now?now:1;
    using namespace LooterPetSettingsV1;
    if(action==Dismiss){DismissOwnedLooterPet129(user);return;}
    char text[192]={};
    if(action==ShowStats)
    {
        sprintf_s(text,sizeof(text),"Pet session loot (before party sharing): %I64u items, %I64u Penya.",
            (unsigned long long)user->m_looterStats.items,(unsigned long long)user->m_looterStats.penya);
        user->AddText(text);return;
    }
    if(!Apply(user->m_looterSettings,action,value))return;
    const auto& settings=user->m_looterSettings;
    switch(action)
    {
    case ToggleCategory:sprintf_s(text,sizeof(text),"Pet %s: %s.",CategoryName(value),
        (settings.mask&(1u<<value))?"enabled":"disabled");break;
    case SetPriority:sprintf_s(text,sizeof(text),"Pet loot priority: %s.",PriorityName(settings.priority));break;
    case ToggleFollow:sprintf_s(text,sizeof(text),"Pet mode: %s.",settings.followOnly?"Follow only":"Looting");break;
    case ToggleResume:sprintf_s(text,sizeof(text),"Pet automatic resummon: %s.",settings.autoResume?"enabled":"disabled");break;
    case ToggleFeedback:sprintf_s(text,sizeof(text),"Pet pickup sound: %s.",settings.feedback?"enabled":"disabled");break;
    case Reset:strcpy_s(text,"Pet settings reset to defaults.");break;
    }
    user->AddText(text);
}

void CDPSrvr::OnPartySummonReplyV1(CAr& ar,DPID cache,DPID userId,LPBYTE,u_long)
{
    ULONGLONG token=0;BYTE accepted=0;
    ar.Read(&token,sizeof(token));ar>>accepted;
    if(ar.IsOverrun() || ar.GetRemaining()!=0 || !token || accepted>1)return;
    CMclAutoLock projectLock(prj.m_AddRemoveLock);
    CUser* user=g_UserMng.GetUser(cache,userId);
    if(!IsValidObj(user))return;
    CMclAutoLock userLock(user->m_AccessLock);
    if(token!=user->m_partySummonToken)return;
    const DWORD now=GetTickCount();
    if(!FlyffRequestValidation::Fresh(now,user->m_partySummonTick,PartySummonLifetime)){
        user->m_partySummonToken=0;user->AddText("Party summon invitation expired.");return;
    }
    if(!accepted){user->m_partySummonToken=0;return;}
    CMclAutoLock partyLock(g_PartyMng.m_AddRemoveLock);
    CUser* leader=g_UserMng.GetUserByPlayerID(user->m_partySummonLeader);
    CParty* party=g_PartyMng.GetParty(user->m_idparty);
    if(!PartySummonReady(user) || !PartySummonReady(leader) || user==leader ||
       !party || party->GetSizeofMember()<2 || party->GetSizeofMember()>MAX_PTMEMBER_SIZE ||
       user->m_idparty!=user->m_partySummonParty || leader->m_idparty!=user->m_idparty ||
       !party->IsLeader(leader->m_idPlayer) || party->m_aMember[0].m_bRemove ||
       leader->m_expSaveNonce!=user->m_partySummonLeaderNonce ||
       leader->m_partySummonActiveToken!=token ||
       !FlyffRequestValidation::Fresh(now,leader->m_partySummonActiveTick,PartySummonLifetime) ||
       user->GetWorld()!=leader->GetWorld() || user->GetWorld()->GetID()!=user->m_partySummonWorld){
        user->m_partySummonToken=0;user->AddText("Party summon is no longer available.");return;
    }
    const int member=party->FindMember(user->m_idPlayer);
    if(member<=0 || member>=party->GetSizeofMember() || party->m_aMember[member].m_bRemove){
        user->m_partySummonToken=0;return;
    }
    // Same native deferred movement path used by /summon. No GM command,
    // privileged route, or client-supplied destination is involved.
    D3DXVECTOR3 destination=leader->GetPos();
    user->m_partySummonToken=0;
#ifdef __MSVR
    BOOL queued=user->Replace(g_uIdofMulti,leader->GetWorld()->GetID(),destination);
#else
    BOOL queued=user->Replace(leader->GetWorld()->GetID(),destination);
#endif
    if(queued){user->AddText("Party summon accepted.");leader->AddText("A party member accepted your summon.");}
    else user->AddText("Party summon could not be queued.");
}

void CDPSrvr::OnElementChangeV1(CAr& ar,DPID dpidCache,DPID dpidUser,LPBYTE,u_long)
{
    DWORD scrollId,scrollSerial,targetId,targetItem,targetSerial;
    int part,oldElement,oldLevel,desired;
    ar>>scrollId>>scrollSerial>>targetId>>targetItem>>targetSerial>>part>>oldElement>>oldLevel>>desired;
    if(ar.IsOverrun()||ar.GetRemaining()!=0||scrollId==targetId||scrollId>255||targetId>255||
       !ElementChangeV1::TargetPart(part)||!ScrollPortV1::CanChange(oldElement,desired,oldLevel,true,true,false))return;
    CUser* user=g_UserMng.GetUser(dpidCache,dpidUser);
    if(!IsValidObj(user))return;
    user->Lock(theLineFile);
    if(!ScrollMutationReady(user)||scrollId>=(DWORD)user->m_Inventory.GetMax()||
       targetId>=(DWORD)user->m_Inventory.GetMax()){
        user->Unlock(theLineFile);return;
    }
    CItemElem* scroll=user->m_Inventory.GetAtId(scrollId);
    CItemElem* target=user->m_Inventory.GetAtId(targetId);
    if(!UpgradeInventoryV1::Usable(user->m_Inventory,scroll)||
       scroll->m_dwItemId!=II_SYS_SYS_SCR_SOKCHANG||scroll->m_dwSerialNumber!=scrollSerial||
       !ElementChangeV1::Eligible(user,target,part,desired)||
       target->m_dwItemId!=targetItem||target->m_dwSerialNumber!=targetSerial||
       target->m_bItemResist!=oldElement||target->m_nResistAbilityOption!=oldLevel){
        user->AddText("Element change rejected. Select an eligible elemental item and reopen the scroll.");
        user->Unlock(theLineFile);return;
    }
    // Only the element changes. Preserve level, serial, sockets, random stats,
    // durability, equipment slot, item identity and all other item properties.
    user->UpdateItem(ITYPE_ITEM,(BYTE)targetId,UI_IR,(DWORD)desired);
    user->UpdateItem(ITYPE_ITEM,(BYTE)scrollId,UI_NUM,scroll->m_nItemNum-1);
    if(ElementChangeV1::Part(part))g_UserMng.AddElementChangedV1(user,part,targetItem,target->GetAttrOption());
    user->AddPlaySound(SND_INF_UPGRADESUCCESS);
    if(!user->IsMode(TRANSPARENT_MODE))
        g_UserMng.AddCreateSfxObj(user,XI_INT_SUCCESS,user->GetPos().x,user->GetPos().y,user->GetPos().z);
    CString text;text.Format("Element changed to %s +%d.",ScrollPortV1::ElementName(desired),oldLevel);
    user->AddText(text);
    g_dpDBClient.SavePlayer(user,user->GetWorld()->GetID(),user->GetPos());
    WriteLog("ELEMENT_CHANGE_V1 owner=%u item=%u old=%d new=%d level=%d",user->m_idPlayer,targetItem,oldElement,desired,oldLevel);
    user->Unlock(theLineFile);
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
        WORD dwId=HIWORD(dwItemId);
        if(ar.GetRemaining()!=0||dwId>=(DWORD)pUser->m_Inventory.GetMax())return;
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
        if(dwID==GuildRenameTransactionV1::ScrollItem){
            pUser->AddText("Open the Guild Name Change scroll dialog to choose a name. No item was consumed.");
            return;
        }
        if(dwID==GuildRejoinTransactionV1::ScrollItem){
            if(LOWORD(dwItemId)==ITYPE_ITEM&&pUser->GetWorld())
                g_dpDBClient.SavePlayer(pUser,pUser->GetWorld()->GetID(),pUser->GetPos(),
                    FALSE,NULL,NULL,dwId);
            return;
        }
        if(dwID==II_SYS_SYS_SCR_PARTYSUMMON){
            if(LOWORD(dwItemId)==ITYPE_ITEM)BeginPartySummon(dpidCache,dpidUser,dwId);
            return;
        }

        pUser->Lock(theLineFile);
        #ifdef __SM_CODE_0729
    // These are timed party benefits, not generic skill or inventory grants.
    struct PartyScroll {DWORD id;int slot;DWORD seconds;int group;};
    static const PartyScroll partyScrolls[]={
        {II_CHR_SYS_SCR_PSKILLFULL1,SM_PARTYSKILL1,86400,1},
        {II_SYS_SYS_SCR_SUPERLEADERPARTY,SM_PARTYBLESS,7200,2},
        {II_SYS_SYS_SCR_PARTYEXPUP01_01,SM_PARTYEXP1,86400,3},
        {II_SYS_SYS_SCR_PARTYEXPUP01,SM_PARTYEXP7,604800,3},
        {II_SYS_SYS_SCR_PARTYEXPUP02,SM_PARTYEXP15,1296000,3},
        {II_SYS_SYS_SCR_PARTYSKILLUP01_01,SM_PARTYEXTEND1,86400,4},
        {II_SYS_SYS_SCR_PARTYSKILLUP01,SM_PARTYEXTEND7,604800,4},
        {II_SYS_SYS_SCR_PARTYSKILLUP02,SM_PARTYEXTEND15,1296000,4},
        {II_CHR_SYS_SCR_PSKILLFULL15,SM_PARTYSKILL15,1296000,1},
        {II_CHR_SYS_SCR_PSKILLFULL30,SM_PARTYSKILL30,2592000,1}
    };
    for(unsigned i=0;i<sizeof(partyScrolls)/sizeof(partyScrolls[0]);++i){
        const PartyScroll& entry=partyScrolls[i];
        if(entry.id!=dwID)continue;
        CItemElem* scroll=dwId<(DWORD)pUser->m_Inventory.GetMax()?pUser->m_Inventory.GetAtId(dwId):NULL;
        if(LOWORD(dwItemId)!=ITYPE_ITEM||!ScrollMutationReady(pUser)||
           scroll!=pItemElem||!UpgradeInventoryV1::Usable(pUser->m_Inventory,scroll)||scroll->m_dwItemId!=dwID){
            pUser->Unlock(theLineFile);return;
        }
        if(entry.group==2){
            bool leader=false;
            {
                CMclAutoLock lock(g_PartyMng.m_AddRemoveLock);
                CParty* party=g_PartyMng.GetParty(pUser->m_idparty);
                leader=party&&party->GetSizeofMember()>0&&party->IsLeader(pUser->m_idPlayer);
            }
            if(!leader){
                pUser->AddText("Only the party leader can use this blessing. No scroll was consumed.");
                pUser->Unlock(theLineFile);return;
            }
        }
        for(unsigned k=0;k<sizeof(partyScrolls)/sizeof(partyScrolls[0]);++k){
            if(partyScrolls[k].group==entry.group&&pUser->IsSMMode(partyScrolls[k].slot)){
                pUser->AddText("A party scroll of this type is already active. No scroll was consumed.");
                pUser->Unlock(theLineFile);return;
            }
        }
        if(pUser->SetSMMode(entry.slot,entry.seconds)){
            pUser->UpdateItem(ITYPE_ITEM,(BYTE)dwId,UI_NUM,scroll->m_nItemNum-1);
            pUser->AddText("Party scroll activated.");
            g_dpDBClient.SavePlayer(pUser,pUser->GetWorld()->GetID(),pUser->GetPos());
        }
        pUser->Unlock(theLineFile);return;
    }
#endif
    if(dwID==II_SYS_SYS_SCR_AMPESS||dwID==II_SYS_SYS_SCR_AMPEM||dwID==II_SYS_SYS_SCR_SOKCHANG) {
            CItemElem* scroll=dwId<(DWORD)pUser->m_Inventory.GetMax()?pUser->m_Inventory.GetAtId(dwId):NULL;
            if(LOWORD(dwItemId)!=ITYPE_ITEM||!ScrollMutationReady(pUser)||
               scroll!=pItemElem||!UpgradeInventoryV1::Usable(pUser->m_Inventory,scroll)||scroll->m_dwItemId!=dwID) {
                pUser->Unlock(theLineFile);return;
            }
            if(dwID==II_SYS_SYS_SCR_SOKCHANG) {
                // The scroll must be submitted with its selected equipment identity.
                pUser->AddText("Open the Element Change scroll, place an eligible unequipped item in the slot, and select an element.");
                pUser->Unlock(theLineFile);return;
            }
#ifdef __SM_CODE_0729
            const bool em=dwID==II_SYS_SYS_SCR_AMPEM;
        const int first=em?SM_AMP_EM_1:SM_AMP_ES_S_1;
        const int free=ScrollPortV1::NextAmpSlot(pUser->m_dwSMTime+SM_AMP_ES_S_1,
            pUser->m_dwSMTime+SM_AMP_EM_1,em);
            if(free<0) {
                const bool mixed=ScrollPortV1::ActiveAmpSlots(pUser->m_dwSMTime+(em?SM_AMP_ES_S_1:SM_AMP_EM_1))!=0;
                pUser->AddText(mixed?"EM and ES cannot be used together. No scroll was consumed.":
                    (em?"Maximum one Amplification EM effect. No scroll was consumed.":"Maximum three Amplification ES (S) effects. No scroll was consumed."));
                pUser->Unlock(theLineFile);return;
            }
            if(!pUser->SetSMMode(first+free,ScrollPortV1::AmpDurationSeconds)) {
                pUser->Unlock(theLineFile);return;
            }
            pUser->UpdateItem(ITYPE_ITEM,(BYTE)dwId,UI_NUM,scroll->m_nItemNum-1);
            if(!pUser->IsMode(TRANSPARENT_MODE))
                g_UserMng.AddCreateSfxObj(pUser,XI_SYS_EXPAN01,pUser->GetPos().x,pUser->GetPos().y,pUser->GetPos().z);
            const int esCount=ScrollPortV1::ActiveAmpSlots(pUser->m_dwSMTime+SM_AMP_ES_S_1);
            const int emCount=ScrollPortV1::ActiveAmpSlots(pUser->m_dwSMTime+SM_AMP_EM_1);
            CString text;text.Format("Amplification %s: %.1fx monster EXP.",em?"EM":"ES (S)",
                ScrollPortV1::CombinedExpFactor(esCount,emCount));
            pUser->AddText(text);
            g_dpDBClient.SavePlayer(pUser,pUser->GetWorld()->GetID(),pUser->GetPos());
            WriteLog("AMPLIFICATION_STACK_V2 type=%s stack=%d duration=%d",em?"EM":"ES",free+1,ScrollPortV1::AmpDurationSeconds);
#endif
            pUser->Unlock(theLineFile);return;
        }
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
		if(ar.IsOverrun()||!pUser->GetWorld()||!pUser->m_pActMover||
           !pUser->GetWorld()->VecInWorld(v)||!WorldPositionV1::Finite(vd.x,vd.y,vd.z)||
           !_finite((double)f)||!AntiCheat_CheckMove(pUser,v))return;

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
		if(ar.IsOverrun()||!pUser->GetWorld()||!pUser->m_pActMover||
           !pUser->GetWorld()->VecInWorld(v)||!WorldPositionV1::Finite(vd.x,vd.y,vd.z)||
           !_finite((double)f)||!WorldPositionV1::Finite(fAngleX,fAccPower,fTurnAngle)||!AntiCheat_CheckMove(pUser,v))return;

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
		if( pUser->m_pActMover->IsDie() == FALSE )		// Ȥ�ó� �������� �ι������� ���� �ִ°� ���� �ھƵ�.
		{
//			Message( "RevivalLodelight : %s ���� �ʾҴµ� ���� Lv=%d Exp=%d", pUser->GetName(), pUser->GetLevel(), pUser->GetExp1() );
			// �̸��� ������ ��찡 �����. ������ �̹� �ѹ� ���� ���Դٰ� �� �ɸ����� �ε彺Ÿ�� �� ������ �����°� �ƴѰ� �ʹ�.
			return;
		}
		
		DWORD dwWorldId;
		D3DXVECTOR3 vPos;

        CWorld* markedWorld=g_WorldMng.GetWorld(pUser->m_idMarkingWorld);
        if(!markedWorld||!markedWorld->VecInWorld(pUser->m_vMarkingPos))
		{
//			loadstar
			pUser->Lock( theLineFile );	// lock

			g_dpDBClient.SendLogLevelUp( (CMover*)pUser, 9 );		// �ε彺Ÿ�� ��Ȱ �α�

			pUser->m_nDead = PROCESS_COUNT * 5;		// ���� �� 5�ʰ��� ����
			float fRate		= pUser->SubDieDecExp();	// �׾ ��Ȱ�ϸ� ����ġ ����.
			pUser->m_pActMover->ClearState();
			pUser->SetHitPoint( (int)(pUser->GetMaxHitPoint() * fRate) );	// hp ȸ��
			
			int nVal	= (int)(pUser->GetMaxManaPoint() * fRate);			// mp ȸ��
			if( pUser->GetManaPoint() < nVal )
				pUser->SetManaPoint( nVal );

			nVal	= (int)(pUser->GetMaxFatiguePoint() * fRate);			// fp ȸ��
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

			g_dpDBClient.SendLogLevelUp( (CMover*)pUser, 8 ); // �ε����Ʈ�� ��Ȱ �α�

			pUser->m_nDead = PROCESS_COUNT * 5;		// ���� �� 5�ʰ��� ����
			pUser->SubDieDecExp();	// �׾ ��Ȱ�ϸ� ����ġ ����.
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
        if(ar.IsOverrun() || ar.GetRemaining()!=0 || !pUser->GetWorld() || pUser->IsDie())return;
		
//		CMclAutoLock	Lock( prj.m_AddRemoveLock );
		prj.m_AddRemoveLock.Enter( theLineFile );	// lock1

		CMover* pVendor		= prj.GetMover( objid );
		if( IsValidObj( (CObj*)pVendor ) && pVendor->IsNPC() && pVendor->GetWorld()==pUser->GetWorld() && pUser->m_pVendor == NULL )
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

			if( pUser->m_bBank || pUser->m_bGuildBank )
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
	if( ar.IsOverrun() || ar.GetRemaining()!=0 || nNum < 1 )
		return;
	if( cTab < 0 || cTab >= MAX_VENDOR_INVENTORY_TAB )	// .masq//: SEC-07
		return;

	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( (CObj*)pUser ) &&
		IsValidObj( (CObj*)pUser->m_pVendor ) )
	{
//		CMclAutoLock	Lock( pUser->m_AccessLock );
		pUser->Lock( theLineFile );	// lock1
        if(!pUser->GetWorld() || pUser->IsDie() || pUser->m_pTrader || pUser->m_bBank ||
           pUser->m_bGuildBank || pUser->m_fVending || !IsValidObj(pUser->m_pVendor) ||
           !pUser->m_pVendor->IsNPC() || pUser->m_pVendor->GetWorld()!=pUser->GetWorld())
        { pUser->Unlock(theLineFile); return; }

		CMover* pVendor	= pUser->m_pVendor;		
		if( pVendor->m_ShopInventory[cTab] == NULL )	// .masq//: SEC-07
		{
			pUser->Unlock( theLineFile );
			return;
		}
		CItemElem* pItemElem = pVendor->m_ShopInventory[cTab]->GetAtId( nId );

		if( NULL == pItemElem || !pItemElem->GetProp() || pItemElem->m_nItemNum<=0 )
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

		if(pItemElem->GetCost()>(DWORD)INT_MAX) { pUser->Unlock(theLineFile); return; }
		int nCost = (int)pItemElem->GetCost();

#ifdef __S1012_SHOPCOST
		if(!ScaleShopPrice(nCost,prj.m_fShopCost)) { pUser->Unlock(theLineFile); return; }
#endif // __S1012_SHOPCOST
		
#ifdef __NPP_050308
		// ������ ���� �������� ����
		KarmaProp* pProp = prj.GetKarmaProp( pUser->m_nSlaughter );
		if( pProp )
		{
			if( pProp->nGrade == -6 )
			{
				Error( "Shop Buy ���" );
				pUser->Unlock( theLineFile );	// unlock1
				return;
			}

			if( pProp->fDiscountRate != 0 )
			{
				if(!ScaleShopPrice(nCost,pProp->fDiscountRate)) { pUser->Unlock(theLineFile); return; }
			}
		}
#else // __NPP_050308
		if( pUser->IsChaotic() )		// ���� �÷��̾�� ������ �� ���.
			nCost = (int)(nCost * 1.8f);
#endif // __NPP_050308

		if( nCost <= 0 )
			nCost = 1;
		
		int nGold	     = pUser->GetGold();
		if(nGold<0) { pUser->Unlock(theLineFile); return; }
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
	if( ar.IsOverrun() || ar.GetRemaining()!=0 || nNum < 1 )
		return;

	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( (CObj*)pUser ) &&
		IsValidObj( (CObj*)pUser->m_pVendor ) )
	{

//		CMclAutoLock Lock( pUser->m_AccessLock );
		pUser->Lock( theLineFile );	// lock1
        if(!pUser->GetWorld() || pUser->IsDie() || pUser->m_pTrader || pUser->m_bBank ||
           pUser->m_bGuildBank || pUser->m_fVending || !IsValidObj(pUser->m_pVendor) ||
           !pUser->m_pVendor->IsNPC() || pUser->m_pVendor->GetWorld()!=pUser->GetWorld())
        { pUser->Unlock(theLineFile); return; }

		CItemElem* pItemElem = pUser->m_Inventory.GetAtId( nId );		
		if( NULL == pItemElem || !pItemElem->GetProp() || pItemElem->m_nItemNum<=0 || pItemElem->m_nTrade || pItemElem->m_nVend )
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
		
        if(!UpgradeInventoryV1::Usable(pUser->m_Inventory,pItemElem)) { pUser->Unlock(theLineFile); return; }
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


		if(pItemElem->GetCost()>(DWORD)INT_MAX) { pUser->Unlock(theLineFile); return; }
		int nCost	= (int)pItemElem->GetCost() / 4;

#ifdef __NPP_050308
		KarmaProp* pProp = prj.GetKarmaProp( pUser->m_nSlaughter );
		if( pProp )
		{
			if( pProp->nGrade == -6 )
			{
				Error( "Shop Sell ���" );
				pUser->Unlock( theLineFile );	// unlock1
				return;
			}

			if( pProp->fSellPenaltyRate != 0.0f )
			{
				if(!ScaleShopPrice(nCost,pProp->fSellPenaltyRate)) { pUser->Unlock(theLineFile); return; }
			}
		}
#endif // __NPP_050308
		if( nCost < 1 )	
			nCost = 1;

		const long long value=(long long)nCost*nNum;
		if(value<=0||value>INT_MAX||!CanAdd(pUser->GetGold(),(int)value)) { pUser->Unlock(theLineFile); return; }
		const int total=(int)value;
		LogItemInfo aLogItem;
		aLogItem.Action = "S";
		aLogItem.SendName = pUser->GetName();
		aLogItem.RecvName = pUser->m_pVendor->GetName();
		aLogItem.WorldId = pUser->GetWorld()->GetID();
		aLogItem.Gold = pUser->GetGold();
		aLogItem.Gold2 = pUser->GetGold() + total;
		aLogItem.ItemNo = pItemElem->m_dwSerialNumber;
		aLogItem.ItemName = pItemElem->GetProp()->szName;
		aLogItem.itemNumber = nNum;
		aLogItem.nAbilityOption = pItemElem->GetAbilityOption();
#ifdef __S0910_NEWITEM_LOG
		aLogItem.nItemResist = pItemElem->m_bItemResist;
		aLogItem.nResistAbilityOption = pItemElem->m_nResistAbilityOption;
		aLogItem.Negudo = int((float)pItemElem->m_nHitPoint * 100 / (float)pItemElem->GetProp()->dwEndurance );
#endif // __S0910_NEWITEM_LOG
		if(!pUser->AddGold(total)) { pUser->Unlock(theLineFile); return; }
		OnLogItem(aLogItem);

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
	// �н����� ����â�� �������� �н����� Ȯ��â�� ������������ �˷��ش�
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	
	if( IsValidObj( (CObj*)pUser ) )
	{
//		CMclAutoLock	Lock( pUser->m_AccessLock );
		pUser->Lock( theLineFile );	// lock1
		if( 0 == strcmp( pUser->m_szBankPass, "0000") )
		{
			// ����â�� ����� ��
			pUser->AddBankWindow( 0 );
		}
		else
		{
			// Ȯ��â�� ����� ��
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
		pUser->Lock(theLineFile);
		pUser->m_bBank = FALSE;
		pUser->Unlock(theLineFile);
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
        if(ar.IsOverrun() || ar.GetRemaining()!=0)return;
        if(nActiveCount==SkillRedistributionV1::Incremental)
        {
            pUser->Lock(theLineFile);
            const int slot=SkillRedistributionV1::ChangedSlot(pUser->m_aJobSkill,aJobSkill,
                MAX_JOB_SKILL,MAX_SKILL_JOB,aJobSkillBonus.dwSkill);
            DWORD cost=0;
            // The proposed array and the bonus fields carry the exact old
            // pool and skill progress, so replayed/stale clicks cannot spend.
            if(slot<MAX_JOB_SKILL || !pUser->IsPro() || !pUser->GetWorld() ||
                !pUser->m_expStateReady || pUser->m_expStaleDiscard || pUser->m_expLogoutPending ||
                pUser->m_expPendingClaim.active || g_dpDBClient.HasPkReservation179(pUser->m_idPlayer) ||
                g_dpDBClient.HasPkClaim180(pUser->m_idPlayer) ||
                aJobSkillBonus.dwExp!=pUser->m_dwSkillPoint ||
                aJobSkillBonus.dwLevel!=pUser->m_aJobSkill[slot].dwExp ||
                !SkillRedistributionV1::Preview(pUser,slot,cost))
            {
                pUser->Unlock(theLineFile);pUser->AddDefinedText(TID_RESKILLPOINT_ERROR);return;
            }
            SKILL& skill=pUser->m_aJobSkill[slot];
            pUser->m_dwSkillPoint-=cost;
            ++skill.dwLevel;skill.dwExp=0;
            SKILL result=skill;
            result.dwExp=pUser->m_dwSkillPoint;
            result.dwLevel=skill.dwExp;
            g_dpDBClient.SavePlayer(pUser,pUser->GetWorld()->GetID(),pUser->GetPos());
            pUser->AddDoUseSkillPoint(pUser->m_aJobSkill,&result,SkillRedistributionV1::Incremental);
            WriteLog("SKILL_REDISTRIBUTION_V1 owner=%u skill=%u level=%u cost=%u remaining=%u",
                pUser->m_idPlayer,skill.dwSkill,skill.dwLevel,cost,pUser->m_dwSkillPoint);
            pUser->Unlock(theLineFile);return;
        }
        // Keep native first-job allocation separate. Do not permit its
        // full-array/bonus route to bypass the second-job step checks.
        if(!pUser->IsExpert() || nActiveCount<0 || !pUser->m_dwSkillPoint)return;
        for(int index=MAX_JOB_SKILL;index<MAX_SKILL_JOB;++index)
        {
            if(aJobSkill[index].dwSkill!=pUser->m_aJobSkill[index].dwSkill)return;
            if(aJobSkill[index].dwSkill==NULL_ID)continue;
            const ItemProp* prop=prj.GetSkillProp(aJobSkill[index].dwSkill);
            if(!prop || aJobSkill[index].dwLevel<1 ||
                aJobSkill[index].dwLevel>=MAX_EXPSKILL ||
                aJobSkill[index].dwLevel>prop->dwExpertMax)return;
        }
        if(aJobSkillBonus.dwSkill!=NULL_ID && aJobSkillBonus.dwExp!=NULL_ID)
        {
            bool valid=false;
            for(int index=MAX_JOB_SKILL;index<MAX_SKILL_JOB;++index)
                if(aJobSkill[index].dwSkill==aJobSkillBonus.dwSkill)
                {
                    const ItemProp* prop=prj.GetSkillProp(aJobSkill[index].dwSkill);
                    valid=prop && aJobSkill[index].dwLevel<prop->dwExpertMax &&
                        aJobSkill[index].dwLevel<MAX_EXPSKILL-1;
                    break;
                }
            if(!valid)return;
        }
		ItemProp*     pSkillProp;
		ULONGLONG nSkillPxp=0;
		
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
							{
                            const ULONGLONG term=(ULONGLONG)prj.m_aExpSkill[j]*pAddSkillProp->dwSkillExp;
                            if(nSkillPxp>pUser->m_dwSkillPoint || term>pUser->m_dwSkillPoint-nSkillPxp)return;
                            nSkillPxp+=term;
                        }
					}
				}
			}
		}

		// ��ų�� ��й� �ϱ�
		if( (pUser->m_dwSkillPoint) == (nSkillPxp+aJobSkillBonus.dwExp) )
		{
			pUser->Lock( theLineFile );

			// ��ų ���� ����
			for( i = MAX_JOB_SKILL; i < MAX_SKILL_JOB; i++ ) 
			{		
				LPSKILL lpSkill;
				
				lpSkill = &(pUser->m_aJobSkill[i]);

				if( lpSkill->dwSkill != NULL_ID )
				{
					if( lpSkill->dwSkill == aJobSkill[i].dwSkill )
						lpSkill->dwLevel = aJobSkill[i].dwLevel;

					//���ʽ� ��ų �˻��Ͽ� ����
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
	if( ar.IsOverrun() || !FlyffRequestValidation::BankTransferHeader(nFlag,nPutSlot,nSlot) )	// .masq//: SEC-06
		return;

	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( (CObj*)pUser ) )
	{
		pUser->Lock( theLineFile ); // lock1
        if(!pUser->GetWorld() || pUser->IsDie() || !pUser->m_bBank || pUser->m_pTrader ||
           pUser->m_pVendor || pUser->m_fVending || pUser->m_bGuildBank)
        { pUser->Unlock(theLineFile); return; }
		
	if(!pUser->m_idPlayerBank[nPutSlot]||!pUser->m_idPlayerBank[nSlot])
        {pUser->AddText("Bank transfer requires an existing character in both tabs.");pUser->Unlock(theLineFile);return;}
    #ifdef __S1105_BANKOPEN
		if( pUser->m_idPlayerBank[nPutSlot] != 0 && pUser->m_idPlayerBank[nSlot] != 0 )
	#else // __S1105_BANKOPEN
		if( pUser->m_idPlayerBank[nPutSlot] != 0 && pUser->m_idPlayerBank[nSlot] != 0 && ( pUser->IsSMMode( SM_BANK15 ) || pUser->IsSMMode( SM_BANK30 ) ) )
	#endif // __S1105_BANKOPEN
		{
			if( nFlag == 1 )	// Item
			{
				ar >> nId >> nItemNum;
                if(ar.IsOverrun() || ar.GetRemaining()!=0 || nItemNum<=0) { pUser->Unlock(theLineFile); return; }
				CItemElem* pItemElem	= pUser->m_Bank[nPutSlot].GetAtId( nId );
				if( !UpgradeInventoryV1::Usable(pUser->m_Bank[nPutSlot],pItemElem) )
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
					if(!pUser->m_Bank[nSlot].Add(&itemElem)) { pUser->AddBankIsFull(); pUser->Unlock(theLineFile); return; }
                    pUser->AddPutItemBank(nSlot,&itemElem);
					pUser->UpdateItemBank( nPutSlot, nId, UI_NUM, pItemElem->m_nItemNum - nItemNum );		// ���࿡ ����� ����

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
					// ������ ������ �� ����. �޼��� ó��
					pUser->AddBankIsFull();
				}
			}
			else		// Gold
			{
				 ar >> dwGold;
                if(ar.IsOverrun() || ar.GetRemaining()!=0) { pUser->Unlock(theLineFile); return; }
                int nGold=0;
                if( FlyffRequestValidation::BankGoldTransfer(pUser->m_dwGoldBank[nPutSlot],pUser->m_dwGoldBank[nSlot],dwGold,nGold) )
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
	if( ar.IsOverrun() || ar.GetRemaining()!=0 || nSlot >= 3 || nItemNum<=0 )	// .masq//: SEC-06
		return;

	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( (CObj*)pUser ) )
	{
		pUser->Lock( theLineFile ); // lock1
		if(!pUser->GetWorld()||pUser->IsDie()||!pUser->m_bBank||pUser->m_pTrader||pUser->m_pVendor||pUser->m_fVending||pUser->m_bGuildBank) { pUser->Unlock(theLineFile); return; }

#ifdef __S1105_BANKOPEN
		if( pUser->m_idPlayerBank[nSlot] != 0 )
#else // __S1105_BANKOPEN
		if( pUser->m_nSlot == nSlot || ( pUser->m_idPlayerBank[nSlot] != 0 && ( pUser->IsSMMode( SM_BANK15 ) || pUser->IsSMMode( SM_BANK30 ) ) ) )
#endif // __S1105_BANKOPEN
		{
			CItemElem* pItemElem	= pUser->m_Inventory.GetAtId( nId );

			if( pItemElem == NULL|| !pItemElem->GetProp() || pItemElem->m_nItemNum<=0 || pItemElem->m_nTrade || pItemElem->m_nVend )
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
			
            if(!UpgradeInventoryV1::Usable(pUser->m_Inventory,pItemElem)) { pUser->Unlock(theLineFile); return; }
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
				if(!pUser->m_Bank[nSlot].Add(&itemElem)) { pUser->AddBankIsFull(); pUser->Unlock(theLineFile); return; }
				pUser->AddPutItemBank(nSlot,&itemElem);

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
				// ������ ������ �� ����. �޼��� ó��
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
			// ������ ������ �� ����. �޼��� ó��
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
		if( ar.IsOverrun() || ar.GetRemaining()!=0 || mode!=1 || nItemNum==0 || !pUser->m_bGuildBank || pUser->m_pTrader || pUser->m_pVendor || pUser->m_fVending || pUser->m_bBank )
		{ pUser->Unlock(theLineFile); return; }
		if (mode == 0) // ���â������ Gold�� ������ �����ϴ�.
		{
			pUser->Unlock( theLineFile );	// unlock1
			return;
		}

		CItemElem* pItemElem	= pUser->m_Inventory.GetAtId( nId );
		
		if( NULL == pItemElem || !pItemElem->GetProp() || pItemElem->m_nItemNum<=0 || pItemElem->m_nTrade || pItemElem->m_nVend )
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
	//	GUILD BANK ��ü �ҷ����� ex ) GUILD_BANK_STR 'S1',@im_idGuild,@iserverindex GUILD_BANK_STR 'S1','000000','01'  
	//	GUILD BANK �����ϱ� ex ) GUILD_BANK_STR 'U1',@im_idGuild,@iserverindex,@im_nGoldGuild,@im_apIndex,@im_dwObjIndex,@im_GuildBank GUILD_BANK_STR 'U1','000001','01',0,'$','$','$' 
			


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

				//	TRANS������ Item Update������ ������.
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
				pUser->AddDefinedText( TID_GAME_GUILDBANKFULL, "" );		// ���â���� ��á����~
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
		if( ar.IsOverrun() || ar.GetRemaining()!=0 || mode>1 || dwItemNum==0 || !pUser->m_bGuildBank || pUser->m_pTrader || pUser->m_pVendor || pUser->m_fVending || pUser->m_bBank )
		{ pUser->Unlock(theLineFile); prj.m_AddRemoveLock.Leave(theLineFile); return; }
		if (mode == 0) // Gold�� ���â������ ������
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
				pUser->AddGetGoldGuildBank( nGold, 0, pUser->m_idPlayer, 0 );	// 0�� ������Ʈ ��Ų Ŭ�󿡰� 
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
						pUsertmp->AddGetGoldGuildBank( nGold, 2, pUser->m_idPlayer, 0 );	// 2�� ������Ʈ �ؾ��� Ŭ���̰�
					}
				}

				g_DPCoreClient.SendGuildMsgControl_Bank_Penya( pUser, nGold, 2, 0 ); 	// 2�� ������Ʈ �ؾ��� �ٸ� ���弭���� Ŭ���̾�Ʈ
			}
			//	Core ������ �� ������ ������Ʈ �Ǿ����� �˸���.
			g_GuildMng.m_AddRemoveLock.Leave( theLineFile );
		}
		else if (mode == 1) // �������� ���â������ ������
		{
			g_GuildMng.m_AddRemoveLock.Enter( theLineFile );

			CGuild*			pGuild = pUser->GetGuild();
			if (pGuild && pGuild->IsGetItem(pUser->m_idPlayer))
			{
				CItemElem* pItemElem	= pGuild->m_GuildBank.GetAtId( nId );
				
				if( NULL == pItemElem || !pItemElem->GetProp() || pItemElem->m_nItemNum<=0 )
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
				
					// Ŭ���̾�Ʈ���� �������� �κ��丮�� �߰����� �˸���.
					pUser->AddGetItemGuildBank( &itemElem );
					// �ڽ��� ������ ��� Ŭ���̾�Ʈ���� �˷��ش�.
					g_UserMng.AddGetItemElem( pUser, &itemElem );
				}
				else
				{
					// ������ ������ �� ����. �޼��� ó��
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
		if( ar.IsOverrun() || ar.GetRemaining()!=0 || nSrcIndex==nDestIndex ) return;
		
		//		CMclAutoLock	Lock( pUser->m_AccessLock );
		pUser->Lock( theLineFile );	// lock1
		if( !pUser->m_bGuildBank || pUser->m_pTrader || pUser->m_pVendor || pUser->m_fVending || pUser->m_bBank ) { pUser->Unlock(theLineFile); return; }
		g_GuildMng.m_AddRemoveLock.Enter( theLineFile );
		
		// ��� â���� �������� �����Ѵ�.
		CGuild* pGuild = pUser->GetGuild();
		if ( pGuild && nSrcIndex<pGuild->m_GuildBank.m_dwIndexNum && nDestIndex<pGuild->m_GuildBank.m_dwIndexNum )
		{
			pGuild->m_GuildBank.Swap( nSrcIndex, nDestIndex );

			// ��� Ŭ���̾�Ʈ���� ���â������ �������� �̵������� �˷��ش�.

			// ���â���� ������Ʈ�Ѵ�.
			UpdateGuildBank(pGuild, 4); // 4���� �������� ���ҵȰ���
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
		ar << cbUpdate;	// ����� ������ĸ� �����ؾ��ϴ°�? 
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
		if(!pUser->GetWorld()||pUser->IsDie()||!pUser->m_bBank||pUser->m_pTrader||pUser->m_pVendor||pUser->m_fVending||pUser->m_bGuildBank) { pUser->Unlock(theLineFile); return; }

		ar >> nSlot >> nId >> nItemNum;
		if( ar.IsOverrun() || ar.GetRemaining()!=0 || nSlot >= 3 || nItemNum<=0 )	// .masq//: SEC-06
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
			
			if( !UpgradeInventoryV1::Usable(pUser->m_Bank[nSlot],pItemElem) )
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
				if(!pUser->m_Inventory.Add(&itemElem)) { pUser->AddBankIsFull(); pUser->Unlock(theLineFile); return; }
				pUser->AddGetItemBank(&itemElem);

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
				pUser->UpdateItemBank( nSlot, nId, UI_NUM, pItemElem->m_nItemNum - nItemNum );		// ���࿡ ����� ����
			}
			else
			{
				// ������ ������ �� ����. �޼��� ó��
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
	if( ar.IsOverrun() || ar.GetRemaining()!=0 || nSlot >= 3 || dwGold>(DWORD)INT_MAX )	// .masq//: SEC-06
		return;
	
	int nGold = dwGold;
	if( nGold <= 0 )
		return;

	if( IsValidObj( (CObj*)pUser ) )
	{
		//		CMclAutoLock	Lock( pUser->m_AccessLock );
		pUser->Lock( theLineFile );	// lock1
		if(!pUser->GetWorld()||pUser->IsDie()||!pUser->m_bBank||pUser->m_pTrader||pUser->m_pVendor||pUser->m_fVending||pUser->m_bGuildBank) { pUser->Unlock(theLineFile); return; }
		
	#ifdef __S1105_BANKOPEN
		if( pUser->m_idPlayerBank[nSlot] != 0 )
	#else // __S1105_BANKOPEN
		if( pUser->m_nSlot == nSlot || ( pUser->m_idPlayerBank[nSlot] != 0 && ( pUser->IsSMMode( SM_BANK15 ) || pUser->IsSMMode( SM_BANK30 ) ) ) )
	#endif // __S1105_BANKOPEN
		{
			if( nGold > pUser->GetGold() )
				nGold = pUser->GetGold();
			
			// ���൷�� overflow���� �ʰ� �Ѵ�.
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
				
				if(!pUser->AddGold(-nGold,FALSE)) { pUser->Unlock(theLineFile); return; }
				pUser->m_dwGoldBank[nSlot] += nGold;
				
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
	if( ar.IsOverrun() || ar.GetRemaining()!=0 || nSlot >= 3 || dwGold>(DWORD)INT_MAX )	// .masq//: SEC-06
		return;

	int nGold = dwGold;		
	if( nGold <= 0 )
		return;

	if( IsValidObj( (CObj*)pUser ) )
	{
		//		CMclAutoLock	Lock( pUser->m_AccessLock );
		pUser->Lock( theLineFile );	// lock1
		if(!pUser->GetWorld()||pUser->IsDie()||!pUser->m_bBank||pUser->m_pTrader||pUser->m_pVendor||pUser->m_fVending||pUser->m_bGuildBank) { pUser->Unlock(theLineFile); return; }
		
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
				if(!pUser->AddGold(nGold,FALSE)) { pUser->Unlock(theLineFile); return; }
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
			// ������ ������ �� ����. �޼��� ó��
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

		if( ar.IsOverrun() || ar.GetRemaining()!=0 || strlen( szLastPass ) > 4 || strlen( szNewPass ) != 4 ||	// .masq//: SEC-09 new password is exactly 4 digits
			szNewPass[0] < '0' || szNewPass[0] > '9' || szNewPass[1] < '0' || szNewPass[1] > '9' || szNewPass[2] < '0' || szNewPass[2] > '9' || szNewPass[3] < '0' || szNewPass[3] > '9' )
		{
			WriteError("Invalid bank password change request");
			return;
		}

//		CMclAutoLock	Lock( pUser->m_AccessLock );
		pUser->Lock( theLineFile );	// lock1
		// ���⼭ ��й�ȣ Ȯ���۾�
		if( 0 == strcmp( szLastPass, pUser->m_szBankPass ) )
		{
			// �н����尡 �ٲ����Ƿ� DB�� Ŭ���̾�Ʈ�� �� �م��ٰ� ������
//			strncpy( pUser->m_szBankPass, szNewPass, 4 );
			if(g_dpDBClient.SendChangeBankPass(pUser->GetName(),szNewPass,pUser->m_idPlayer))
			{
				strcpy_s(pUser->m_szBankPass,szNewPass);
				pUser->AddChangeBankPass(1); // transport acceptance, not SQL acknowledgement
			}
			else
			{
				WriteError("Bank password change could not be sent");
				pUser->AddChangeBankPass(0);
			}
		}
		else
		{
			// �ٽ� �Է��϶�� �˷���
			// �н����尡 Ʋ����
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
		// ���⼭ ��й�ȣ Ȯ���۾�
		if(!ar.ReadString(szPass,sizeof(szPass))||ar.IsOverrun()||ar.GetRemaining()!=0) return;

		pUser->Lock( theLineFile );	// lock1
		if(pUser->m_pVendor||pUser->m_pTrader||pUser->m_fVending||pUser->m_bGuildBank) { pUser->Unlock(theLineFile); return; }
		if( 0 == strcmp( szPass, pUser->m_szBankPass ) )
		{
			// ��й�ȣ�� Ȯ�� �Ͽ����Ƿ� ������ ���� �հ� ����
			pUser->m_bBank = TRUE;
			pUser->AddconfirmBankPass( 1 );
		}
		else
		{
			// �ٽ� �Է��϶�� �˷���
			// �н����尡 Ʋ����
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
	int	nDmgCnt;	// �Ϲ������� 0, ���ӵ������� ��� ù�����Ĵ� 1�̻��� �Ѿ�´�. �̰��� �������� 10%�� �ش�.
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

	ar >> idSfxHit >> nMagicPower >> dwSkill >> idAttacker >> nDmgCnt >> fDmgAngle >> fDmgPower;		// idAttacker�� NULL_ID�� ����Ŀ�� dpidUser�� �Ѵ�.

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
			if( IsInvalidObj( pTarget ) )			// �̹� ������ Ÿ���̸� 
			{
				pAttacker->Lock( theLineFile );	// lock2
				pAttacker->m_sfxHitArray.RemoveSfxHit( idSfxHit, TRUE );		// SfxHit ������.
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
				if( pAttacker->IsSteal( pTarget ) )	// pTarget�� ��ƿ�ѰŸ� ������ ���� ����.
					bAble = FALSE;
			}
#ifdef __ON_ERROR
			nOnError	= 6;
#endif	// __ON_ERROR��
			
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
//				if( dwSkill != NULL_ID )	// ��ų�߻�ü�ΰ��. �Ķ���� ����
//					nParam	|= (dwSkill << 16);
				nParam = pTarget->m_pActMover->MakeParamDamage( nMagicPower, (int)dwSkill, nDmgCnt );
				if( pTarget->IsLive() )
				{
#ifdef __NEWATTACK0922
					//���Ͱ� ���Ÿ� �߻�ü�� ��쵵 ���ݼ������� �����Ͽ� ����Ѵ�.
					if( pSfxHit->dwAtkFlags & AF_GENERIC )
					{						
						if( pAttacker->GetAttackResult( pTarget, 0 ) == FALSE )
							pSfxHit->dwAtkFlags = AF_MISS;
					}
#endif // __NEWATTACK0922

#ifdef __XSKILL1216
					if( IsSkillAttack(pSfxHit->dwAtkFlags) )
					{
						// ��ų ȿ���� ����.(���ο� �������� ���ԵǾ� �ִ�)
						LPSKILL pSkill = pAttacker->GetSkill( dwSkill );		// �������� ��ų������ �˱� ����...
						if( pSkill )
						{
							ItemProp *pSkillProp;
							AddSkillProp *pAddSkillProp;
							BOOL bSuccess = pAttacker->GetSkillProp( &pSkillProp, &pAddSkillProp, dwSkill, pAttacker->GetEffectiveSkillLevel(pSkill), "OnSfxHit" );
							if( bSuccess )
								pAttacker->DoApplySkill( pTarget, pSkillProp, pAddSkillProp, nParam );
							

//							ItemProp* pSkillProp = prj.GetSkillProp( dwSkill );		// ��ų�� ������Ƽ����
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
							Error( "OnSfxHit : skill=%d�� ������ ����", dwSkill );
					} else
						pTarget->m_pActMover->SendDamage( pSfxHit->dwAtkFlags, pAttacker->GetId(), nParam );
#else // xSkill1216
					// ������ �ְ�
					pTarget->m_pActMover->SendDamage( pSfxHit->dwAtkFlags, pAttacker->GetId(), nParam );
#endif // not xSkill1216
//#ifdef __XUZHU
//					if( pAttacker->IsPlayer() )
//						((CUser *)pAttacker)->AddCorrReq( pTarget );	// ��û�� Ŭ�󿡰� ���õ� ������Ʈ�� ������ ����.
//#endif
					if( fDmgPower )		// �и��� �Ӽ��� �ִ°Ÿ�.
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
			pAttacker->m_sfxHitArray.RemoveSfxHit( idSfxHit, bForce );	// �������� ���� �ʾҴ��� �̰� ����� �Ѵ�.
			pAttacker->Unlock( theLineFile );
		}
//		else
//		{
//			Message( "CDPSrvr::OnSfxHit:%s SfxID(%d)�� �����µ� ������ %d %d %d", pAttacker->GetName(), idSfxHit, nMagicPower, dwSkill, nDmgCnt );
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
		int nRet = pUser->m_sfxHitArray.Add( idSfxHit, idTarget, dwType, dwSkill, nMaxDmgCnt );		// Ŭ��κ��� ���� idSfx�� ��̿� �߰����ѵ�.
		if( nRet == -1 )
			Message( "CDPSrvr::OnSfxID:%s�� Add�� ������ %d", pUser->GetName(), dwSkill );
		pUser->Unlock( theLineFile );	// unlock
		// �̰� ���������鿡�� ������ �ʿ� ����.
		//		g_UserMng.AddUseSkill( (CMover*)pUser, wType, wId, objid, idSfxHit );
	}
}

// ������ �������� ������ ���������� ���� ����.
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


// Combat against a monster is Leveling even before EXP is earned.
static void NoteMessengerMonsterAttack( CUser* user, CMover* target )
{
    if( !user || !target || !target->IsNPC() || target->IsDie() ) return;
    MoverProp* prop = target->GetProp();
    if( !prop || prop->dwClass == RANK_MATERIAL ) return;
    const DWORD now = GetTickCount();
    user->m_dwMessengerLevelingTick = now;
    user->m_dwMessengerActivityTick = now;
}

void CDPSrvr::OnMeleeAttack( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	DWORD dwAtkMsg;
	OBJID objid;
	int nParam2, nParam3;
	ar >> dwAtkMsg >> objid >> nParam2 >> nParam3;
	if( ar.IsOverrun() || ar.GetRemaining()!=0 ) return;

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
		if( IsValidObj( (CObj*)pTargetObj ) && AntiCheat_CheckAttack( pUser, pTargetObj, FALSE ) )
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

			if( nRet != -2 )	// -2�� ���� ���� ����.
			{
//				g_DPCoreClient.SendMeleeAttack( pUser, dwAtkMsg, objid, nParam2, nParam3 );
				if( nRet >= 0 ) NoteMessengerMonsterAttack( pUser, pTargetObj );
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
	if( ar.IsOverrun() || ar.GetRemaining()!=0 ) return;
	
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
		if( IsValidObj( (CObj*)pTargetObj ) && AntiCheat_CheckAttack( pUser, pTargetObj, FALSE ) )
		{			
			pUser->Lock( theLineFile );	// lock2
			int nRet = pUser->SendActMsg( (OBJMSG)dwAtkMsg, objid, nParam2, nParam3 );
#ifdef __BUGFIX_MELEEATTACK1108
			if( nRet == 0 )
				pUser->m_pActMover->m_qMeleeAtkMsg.AddTail( (OBJMSG)dwAtkMsg, objid, nParam2, nParam3 );
#endif	// __BUGFIX_MELEEATTACK1108
			pUser->Unlock( theLineFile );	// unlock2
			
			if( nRet != -2 )	// -2�� ���� ���� ����.
				if( nRet >= 0 ) NoteMessengerMonsterAttack( pUser, pTargetObj );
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
	if( ar.IsOverrun() || ar.GetRemaining()!=0 ) return;

#ifdef __ACROBAT_0504
	nParam2 = 0;		//  m_qMagicAtkMsg���� nParam2�� 0�̸� range attack���� ���ֵȴ�.
#endif

	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( (CObj*)pUser ) )
	{
//		CMclAutoLock	Lock( prj.m_AddRemoveLock );
		prj.m_AddRemoveLock.Enter( theLineFile );	// lock1

		CMover* pTargetObj	= prj.GetMover( objid );

		if( IsValidObj( (CObj*)pTargetObj ) && AntiCheat_CheckAttack( pUser, pTargetObj, TRUE ) ) {
//			if( pUser->IsPosAttrDif( pTargetObj ) )
//			{
//				prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
//				return;
//			}

			pUser->Lock( theLineFile );	// lock2
			int nRet = pUser->DoAttackMagic( pTargetObj, nMagicPower, idSfxHit );
			if( nRet == 0 )
				pUser->m_pActMover->m_qMagicAtkMsg.AddTail( (OBJMSG)dwAtkMsg, objid, nParam2, nParam3, nMagicPower, idSfxHit );
			if( nRet >= 0 ) NoteMessengerMonsterAttack( pUser, pTargetObj );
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
	if( ar.IsOverrun() || ar.GetRemaining()!=0 ) return;

	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( (CObj*)pUser ) )
	{
		CMclAutoLock	Lock( prj.m_AddRemoveLock );

		CMover* pTargetObj	= prj.GetMover( objid );

		if( IsValidObj( (CObj*)pTargetObj ) && AntiCheat_CheckAttack( pUser, pTargetObj, TRUE ) ) 
		{
			pUser->Lock( theLineFile );		// lock2
			int nRet = pUser->DoAttackRange( pTargetObj, dwItemID, idSfxHit );
			if( nRet == 0 )
				pUser->m_pActMover->m_qMagicAtkMsg.AddTail( (OBJMSG)dwAtkMsg, objid, 1, dwItemID, 0, idSfxHit );
			if( nRet >= 0 ) NoteMessengerMonsterAttack( pUser, pTargetObj );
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
//		g_UserMng.AddUseSkill( (CMover*)pUser, wType, wId, objid );	// DoUseSkill���ο��� ��������.
		if( TRUE == fSuccess )
		{
//			g_DPCoreClient.SendUseSkill( (CMover*)pUser, wType, wId, objid, nUseType );	// �̰� �������� �ű��ʿ䰡?.
		}
		else	// �������� UseSkill�� �����ϸ� �װ��� �� Ŭ������ �˷���� �Ѵ�.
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
		ar >> idTarget >> bClear;	// idTarget�� MOVER��� ��������.
		prj.m_AddRemoveLock.Enter( theLineFile );

		if( bClear == 2 )		// 2 : Ÿ���������� ���.
			pUser->m_idSetTarget = idTarget;
		if( bClear < 2 )		// 0 / 1 : Ÿ�������𿡰� ���� ��� / Ÿ�������𿡰Լ� ���� ����.
		{
			CMover *pTarget = prj.GetMover( idTarget );		// Ÿ���� ������
			if( IsValidObj( pTarget ) )
			{
				pTarget->Lock( theLineFile );	// lock
				if( bClear )	// Ÿ���� ������?
				{
					if( pTarget->m_idTargeter == pUser->GetId() )	// �ڱⰡ ��Ҵ� Ÿ�ٸ� �ڱⰡ Ǯ���ִ�.
					{
						pTarget->m_idTargeter = NULL_ID;
//0819					pTarget->m_idAttacker = NULL_ID;		// Ÿ���� Ǯ� ����Ŀ�� ������ ������ �־�� �Ѵ�.
					}
				}
				else
				{
					if( pTarget->m_idTargeter == NULL_ID )			// Ÿ������ ����� �������� Ÿ���͸� ���� �� �ִ�. 0819
						pTarget->m_idTargeter = pUser->GetId();		// pUser�� Ÿ���� ��Ҵ�.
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
/*  - CCtrl�� �Ű���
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
    if(ar.IsOverrun()||!IsValidObj(pUser)||!pUser->GetWorld()||!pUser->m_pActMover||
       !pUser->GetWorld()->VecInWorld(vPos)||!WorldPositionV1::Finite(vDelta.x,vDelta.y,vDelta.z)||
       !AntiCheat_CheckMove(pUser,vPos))return;

//	CMclAutoLock	Lock( pUser->m_AccessLock );
	pUser->Lock( theLineFile );	// lock1
	pUser->SetPos( vPos );
	if(pUser->GetPos()==vPos)pUser->m_pActMover->m_vDelta	= vDelta;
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
    if(ar.IsOverrun()||!IsValidObj(pUser)||!pUser->GetWorld()||!pUser->m_pActMover||
       !pUser->GetWorld()->VecInWorld(vPos))return;
#ifdef __BUGFIX_BOT0415
	FLOAT d;
	ar >> d;
    if(ar.IsOverrun()||!_finite((double)d))return;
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
	pUser->BehaviorActionForceSet();	// ������ �ൿ �����̸� ���� �����ϰ�, ���� �����̸� �����Ѵ�.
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
    if(ar.IsOverrun()||!IsValidObj(pUser)||!_finite((double)fDestAngle)||fLeft>1)return;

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

static bool PreviewJobScrollRefund( CUser* pUser, DWORD& total )
{
    total=pUser->m_dwSkillPoint;
    if( !JobScrollRefund148::FitsSqlInt(total) ) return false;
    for( int i=MAX_JOB_SKILL; i<MAX_SKILL_JOB; ++i )
    {
        const SKILL* skill=&pUser->m_aJobSkill[i];
        if( skill->dwSkill==NULL_ID ) continue;
        if( skill->dwLevel<1 || skill->dwLevel>=MAX_EXPSKILL ) return false;
        ItemProp* prop=prj.GetSkillProp( skill->dwSkill );
        if( !prop ) return false;
        const int ownerJob=( i<MAX_JOB_SKILL+MAX_EXPERT_SKILL ) ?
            ( pUser->IsExpert() ? pUser->GetJob() : pUser->GetJobBase() ) :
            ( pUser->IsPro() ? pUser->GetJob() : -1 );
        if( ownerJob<JOB_MERCENARY || ownerJob>=MAX_JOB ||
            prop->dwItemKind2!=(DWORD)ownerJob ) return false;
        for( DWORD level=1; level<skill->dwLevel; ++level )
        {
            AddSkillProp* add=prj.GetAddSkillProp( prop->dwSubDefine, level );
            if( !add ) return false;
            DWORD units=prj.m_aExpSkill[level+1] ? prj.m_aExpSkill[level+1] : 1;
            if( !JobScrollRefund148::Add( total, units, add->dwSkillExp ) ) return false;
        }
        AddSkillProp* add=prj.GetAddSkillProp( prop->dwSubDefine, skill->dwLevel );
        if( !add || !JobScrollRefund148::Add( total, skill->dwExp, add->dwSkillExp ) ) return false;
    }
    return true;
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
			if( pUser->IsBaseJob() )	// 1�� ����
#else // __11_MONTH_JOB_PRO
			if( FALSE == pUser->IsExpert() )
#endif // __11_MONTH_JOB_PRO
			{
				if( pUser->GetLevel() != MAX_JOB_LEVEL )
				{
					pUser->AddDefinedText( TID_GAME_CHGJOBLEVEL15 ); // "���� 15�� �Ǿ� �����Ҽ� �ֽ��ϴ�"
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
					pUser->AddDefinedText( TID_LIMIT_CHANGEJOBLEVEL, "" );	// 60������ �Ǿ� ������ �Ҽ� �ֽ��ϴ�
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
			if( !pUser->GetWorld() || ( pItemElem && !pItemElem->GetProp() ) ||
				!JobScrollEligibility148::Allow( pItemElem != NULL,
				pItemElem ? pItemElem->m_nItemNum : 0,
				pUser->IsExpert() != FALSE, pUser->IsPro() != FALSE,
				pUser->GetJob(), nJob, pUser->GetLevel() ) )
			{
				pUser->Unlock( theLineFile );
				return;
			}

            const DWORD skillPoolBefore=pUser->m_dwSkillPoint;
			DWORD refundedSkillPool=0;
			if( !PreviewJobScrollRefund( pUser, refundedSkillPool ) )
			{
				pUser->AddDefinedText( TID_RESKILLPOINT_ERROR );
				pUser->Unlock( theLineFile );
				return;
			}
            // Keep scroll and all gear intact if validation/capacity fails.
            if(pUser->IsDie() || pUser->IsFly() || pUser->m_pTrader ||
               pUser->m_pVendor || pUser->m_bBank ||
               pItemElem->m_nTrade || pItemElem->m_nVend ||
               !pUser->m_expStateReady || pUser->m_expAwaitingReceipt || pUser->m_expAwaitingCommit ||
               g_dpDBClient.HasPkReservation179(pUser->m_idPlayer) ||
               g_dpDBClient.HasPkClaim180(pUser->m_idPlayer)) {
                pUser->AddText("Land, close trade or bank, and finish pending saves before changing jobs.");
                pUser->Unlock(theLineFile);return;
            }
            int required=0;
            for(int part=0;part<MAX_HUMAN_PARTS;++part) {
                if(part==PARTS_HEAD || part==PARTS_HAIR)continue;
                CItemElem* gear=pUser->GetEquipItem(part);
                if(!gear)continue;
                ItemProp* prop=gear->GetProp();
                if(!prop || gear->m_nItemNum<1 || gear->m_nTrade || gear->m_nVend ||
                   !pUser->IsUnEquipAble(prop) ||
                   (prop->dwParts!=(DWORD)part && prop->dwPartsub!=(DWORD)part &&
                    !(part==PARTS_LWEAPON && prop->dwParts==PARTS_RWEAPON && prop->dwHanded==HD_ONE))) {
                    pUser->AddText("An equipped item cannot be safely removed.");
                    pUser->Unlock(theLineFile);return;
                }
                ++required;
            }
            int freeSlots=pUser->m_Inventory.GetEmptyCount();
            if(required>freeSlots) {
                pUser->AddDefinedText(TID_GAME_LACKSPACE,"");
                pUser->Unlock(theLineFile);return;
            }
            // Left weapon first avoids the native right-hand swap during
            // dual-wield unequip. The native routine preserves each item ID,
            // serial, socket payload and inventory slot mapping.
            int removed=0;
            for(int pass=-1;pass<MAX_HUMAN_PARTS;++pass) {
                int part=(pass<0)?PARTS_LWEAPON:pass;
                if((pass>=0 && part==PARTS_LWEAPON) || part==PARTS_HEAD || part==PARTS_HAIR)continue;
                CItemElem* gear=pUser->GetEquipItem(part);
                if(!gear)continue;
                const DWORD id=gear->m_dwObjId,itemId=gear->m_dwItemId;
                const int option=gear->GetAttrOption();
                if(!pUser->DoEquip(gear,FALSE,part)) {
                    WriteLog("JOB_SCROLL_UNEQUIP_V1 aborted required=%d removed=%d",required,removed);
                    pUser->AddText("Job change cancelled. No scroll was consumed.");
                    pUser->Unlock(theLineFile);return;
                }
                g_UserMng.AddDoEquip(pUser,part,(BYTE)id,itemId,option,FALSE);
                ++removed;
            }
            WriteLog("JOB_SCROLL_UNEQUIP_V1 required=%d removed=%d free=%d",required,removed,freeSlots);
            pUser->InitLevel( nJob, pUser->GetLevel(), FALSE );
            pUser->m_dwSkillPoint=refundedSkillPool;
			pUser->AddInitSkillExp();
            WriteLog("JOB_SCROLL_REFUND_V1 owner=%u job=%d unspent=%lu refunded=%lu available=%lu",
                pUser->m_idPlayer,pUser->GetJob(),(unsigned long)skillPoolBefore,
                (unsigned long)(refundedSkillPool-skillPoolBefore),(unsigned long)refundedSkillPool);
            char refundMessage[128];
            sprintf_s(refundMessage,sizeof(refundMessage),"Skill points refunded: %lu. Available for redistribution: %lu.",
                (unsigned long)(refundedSkillPool-skillPoolBefore),(unsigned long)refundedSkillPool);
            pUser->AddText(refundMessage);
			ItemProp* pItemProp = pItemElem->GetProp();
			if( pItemProp && pItemProp->dwSfxObj3 != -1 )
				g_UserMng.AddCreateSfxObj((CMover *)pUser, pItemElem->GetProp()->dwSfxObj3, pUser->GetPos().x, pUser->GetPos().y, pUser->GetPos().z);
			pUser->AddDefinedText( TID_GAME_CHANGECLASS, "%s", prj.m_aJob[pUser->GetJob()].szName );
			
			// ���ȭ ������ ��� �α� ����
#ifdef __CHARGEDITEM0728
			g_dpDBClient.SendLogSMItemUse( "1", pUser, pItemElem, pItemProp );
#endif // __CHARGEDITEM0728
			
			const BYTE itemType=(BYTE)pItemElem->m_dwItemType;
			const BYTE itemObject=(BYTE)pItemElem->m_dwObjId;
			pUser->RemoveItem( itemType, itemObject, 1 );
			g_dpDBClient.SavePlayer( pUser, pUser->GetWorld()->GetID(), pUser->GetPos() );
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
	ar << info.ItemNo; // ������ ������ȣ
	ar << info.Negudo; // ������ 
	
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
	ar << ItemNo; // ������ ������ȣ
	ar << Negudo; // ������ 
	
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
						// ä�ù��� ������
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
							// ä�ÿ��� ����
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
	if(ar.IsOverrun()||ar.GetRemaining()!=0||nNum<=0||nItem>=MAX_VENDITEM) return;

	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( (CObj*)pUser ) )
	{
//		CMclAutoLock	Lock( prj.m_AddRemoveLock );
		prj.m_AddRemoveLock.Enter( theLineFile );	// lock1

		CUser* pPVendor		= prj.GetUser( objidVendor );
		if( IsValidObj( (CObj*)pPVendor ) && pPVendor!=pUser && pUser->m_pVendor==pPVendor && pUser->GetWorld() && pUser->GetWorld()==pPVendor->GetWorld() )
		{
			CMclAutoLock buyerLock(pUser->m_AccessLock);
			pPVendor->Lock( theLineFile );	// lock2
			if( !*pPVendor->m_szPVendor || pUser->m_pTrader || pUser->m_bBank || pUser->m_bGuildBank || pUser->m_fVending )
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
						if(pItemBase->m_nCost<0 || pUser->GetGold()<0 || !pItemBase->GetProp() || (pItemBase->m_dwItemType==ITYPE_ITEM && ((CItemElem*)pItemBase)->m_nItemNum<nNum))
						{ pPVendor->Unlock(theLineFile); prj.m_AddRemoveLock.Leave(theLineFile); return; }
						if( pItemBase->m_nCost > 0 && ( pUser->GetGold() < ( (long long)nNum * pItemBase->m_nCost ) ) )
							nNum = (short)( pUser->GetGold() / pItemBase->m_nCost );
						if( nNum <= 0 || (pItemBase->m_nCost>0 && !CanAdd(pPVendor->GetGold(),(int)((long long)nNum*pItemBase->m_nCost))) )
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
		if( ar.IsOverrun() || ar.GetRemaining()!=0 || iIndex >= MAX_VENDITEM )	// .masq//: SEC-08
			return;

		pUser->Lock( theLineFile );	// lock
		if(pUser->m_apItemVd[iIndex]||pUser->m_pTrader||pUser->m_pVendor||pUser->m_bBank||pUser->m_bGuildBank||*pUser->m_szPVendor) { pUser->Unlock(theLineFile); return; }

		CItemBase* pItemBase	= pUser->GetItemId( nType, nId );
		if( pItemBase && pItemBase->GetProp() && pItemBase->m_nVend == 0 )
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
			if( nNum<=0 || (unsigned long long)nCost > (unsigned long long)pItemProp->dwCost * 100 )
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

		if( ar.IsOverrun() || c == 0 || c > MAX_REPAIRINGITEM || ar.GetRemaining() != c )
			return;

		// Validate the complete list before touching inventory or currency.
		bool seen[256] = { false };
		CItemElem* apItemRepair[MAX_REPAIRINGITEM];
		int		anRepair[MAX_REPAIRINGITEM];
		memset( anRepair, 0, sizeof(int) * MAX_REPAIRINGITEM );

		CItemElem* pItemElem;
		long long nCost = 0;
		int i = 0;
		for( i = 0; i < c; i++ )
		{
			apItemRepair[i]		= NULL;
			ar >> nId;
			if( ar.IsOverrun() || seen[nId] )
				return;
			seen[nId] = true;
			pItemElem	= pUser->m_Inventory.GetAtId( nId );
			if( pItemElem )
			{
				ItemProp* pItemProp	= pItemElem->GetProp();
				if( pItemProp )
				{
					if( pItemProp->dwItemKind2 >= IK2_WEAPON_HAND && pItemProp->dwItemKind2 <= IK2_ARMORETC )
					{
						if( pItemProp->dwEndurance == 0 || pItemProp->dwEndurance > INT_MAX || pItemElem->m_nHitPoint < 0 || (DWORD)pItemElem->m_nHitPoint > pItemProp->dwEndurance )
							return;
						int nRepair = 100 - (int)(( (long long)pItemElem->m_nHitPoint * 100 ) / pItemProp->dwEndurance);
						if( nRepair == 0 )
							continue;
						nCost += (long long)nRepair * ( pItemProp->dwCost / 1000 + 1 );
						if( nCost > INT_MAX )
							return;
						apItemRepair[i]		= pItemElem;
						anRepair[i]		= nRepair;
					}
				}
			}
		}

		if( pUser->GetGold() < nCost || !pUser->AddGold( -(int)nCost ) )
			return;

		for( i = 0; i < c; i++ )
		{
			if( apItemRepair[i] )
			{
				pUser->UpdateItem( ITYPE_ITEM, (BYTE)apItemRepair[i]->m_dwObjId, UI_HP, apItemRepair[i]->GetProp()->dwEndurance );
				pUser->UpdateItem( ITYPE_ITEM, (BYTE)apItemRepair[i]->m_dwObjId, UI_RN, apItemRepair[i]->m_nRepairNumber + anRepair[i] );
			}
		}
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
class ScopedUpgradeReplyV1 {
    CUser* user;
    DWORD request;
    BYTE outcome;
public:
    ScopedUpgradeReplyV1(CUser* u,DWORD id):user(u),request(id),outcome(UpgradeAttemptV1::RESULT_REJECTED){}
    // Called under the user lock, before any side effects.
    bool Accept() {
        if(!request) return true; // preserve the old non-applet socket path
        if(!UpgradeAttemptV1::IsNew(request,user->m_lastNpcUpgradeRequest)) return false;
        user->m_lastNpcUpgradeRequest=request;return true;
    }
    void Complete(bool success) { outcome=success?UpgradeAttemptV1::RESULT_SUCCESS:UpgradeAttemptV1::RESULT_FAILURE; }
    ~ScopedUpgradeReplyV1() {
        if(!request || !user || user->IsDelete())return;
        user->m_Snapshot.Lock(theLineFile);
        ++user->m_Snapshot.cb;
        user->m_Snapshot.ar << NULL_ID << SNAPSHOTTYPE_UPGRADE_ATTEMPT_V1 << request << outcome;
        user->m_Snapshot.Unlock(theLineFile);
    }
};
static bool ReadUpgradeRequestV1(CAr& ar,DWORD& request) {
    request=0;
    if(ar.IsOverrun())return false;
    if(ar.GetRemaining()==0)return true;
    if(ar.GetRemaining()!=sizeof(DWORD))return false;
    ar >> request;return !ar.IsOverrun() && ar.GetRemaining()==0;
}
static void SendUpgradeResult139( CUser* pUser, BOOL bSuccess, int nTarget, int nKind, int nElement, int nFilled )
{
    const char* pszElement = "Unknown";
    switch( nElement )
    {
    case SAI79::FIRE: pszElement = "Fire"; break;
    case SAI79::WATER: pszElement = "Water"; break;
    case SAI79::WIND: pszElement = "Wind"; break;
    case SAI79::ELECTRICITY: pszElement = "Electric"; break;
    case SAI79::EARTH: pszElement = "Earth"; break;
    }
    char szText[128];
    if( nKind == 2 )
        sprintf_s( szText, sizeof(szText), "Piercing %s (%d/%d)", bSuccess ? "successful" : "failed", nFilled, nTarget );
    else if( nKind == 1 )
        sprintf_s( szText, sizeof(szText), "Element upgrade %s (+%d %s)", bSuccess ? "successful" : "failed", nTarget, pszElement );
    else
        sprintf_s( szText, sizeof(szText), "Upgrade %s (+%d)", bSuccess ? "successful" : "failed", nTarget );
    pUser->AddText( szText );
}

void CDPSrvr::OnPiercingSize( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize)
{
#ifdef __PIERCING_SM_TIME
	DWORD dwId1, dwId2, dwId3;
	
	ar >> dwId1;
	ar >> dwId2;
	ar >> dwId3;
    DWORD request=0;
    if(!ReadUpgradeRequestV1(ar,request)) return;
    CUser* pUser=g_UserMng.GetUser(dpidCache,dpidUser);
    if(!IsValidObj(pUser)) return;
    ScopedUpgradeReplyV1 reply(pUser,request);
    if(dwId1==dwId2 || (dwId3!=NULL_ID && (dwId3==dwId1 || dwId3==dwId2)) || !pUser->GetWorld())return;
    if(UpgradeNpcSessionValid(pUser,2))
    {
        pUser->Lock(theLineFile);
        if(!reply.Accept()){pUser->Unlock(theLineFile);return;}
        if(!pUser->m_Inventory.m_apItem){pUser->Unlock(theLineFile);return;}
		
		CItemElem* pItemElem0	= pUser->m_Inventory.GetAtId( dwId1 );
		CItemElem* pItemElem1	= pUser->m_Inventory.GetAtId( dwId2 );
		CItemElem* pItemElem2	= pUser->m_Inventory.GetAtId( dwId3 );
		
		if( !pItemElem0 || !pItemElem1 ||
			( dwId3 != NULL_ID && !pItemElem2 ) ||
			pItemElem0->m_nItemNum < 1 || pItemElem1->m_nItemNum < 1 ||
			( pItemElem2 && pItemElem2->m_nItemNum < 1 ) ||
			pUser->m_Inventory.IsEquip( dwId1 ) ||
			pUser->m_Inventory.IsEquip( dwId2 ) ||
			( pItemElem2 && pUser->m_Inventory.IsEquip( dwId3 ) ) )
		{
			pUser->Unlock( theLineFile );
			return;
		}
		// ��Ʈ�� �ƴϸ� �Ǿ�� �Ұ���
		#ifdef __SOCKET_V2_GAMEPLAY_READY
        if(!pItemElem0->GetProp() || !pItemElem1->GetProp() || (pItemElem2 && !pItemElem2->GetProp()))
        { pUser->Unlock(theLineFile); return; }
        const ItemProp* targetProp = pItemElem0->GetProp();
        const int socketCapacity = SocketPolicy172::Capacity(targetProp->dwItemKind3, targetProp->dwHanded, targetProp->dwParts);
        if(socketCapacity == 0 || socketCapacity > MAX_PIERCING)
#else
        if( pItemElem0->GetProp()->dwItemKind3 != IK3_SUIT )
#endif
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
		
		
		if( pItemElem0->m_piercingInfo.nPiercedSize < 0 ||
			#ifdef __SOCKET_V2_GAMEPLAY_READY
            pItemElem0->m_piercingInfo.nPiercedSize >= socketCapacity )
#else
            pItemElem0->m_piercingInfo.nPiercedSize >= 4 )
#endif
		{
			pUser->AddDefinedText( TID_PIERCING_POSSIBLE, "" );
			pUser->Unlock( theLineFile );	// unlock1
			return;
		}
		
		// �Ǿ�̿� �ʿ��� �ֻ����� �ƴϸ� �Ұ���
		if( pItemElem1->GetProp()->dwID != II_GEN_MAT_DIE_EIGHT && pItemElem1->GetProp()->dwID != II_GEN_MAT_DIE_TEN )
		{
			pUser->AddDefinedText( TID_SBEVE_NOTUSEITEM , "" );
			pUser->Unlock( theLineFile );	// unlock1
			return;
		}
		
		// ���������� �ƴϸ� �Ұ���
#ifdef __PIERCING_SM_TIME
		if( pItemElem2 != NULL && !UpgradeRecipeV1::PiercingProtection(pItemElem2->GetProp()->dwID) )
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
		
		#ifndef __SOCKET_V2_GAMEPLAY_READY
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
		
		//�������� ���� Ȯ�� �÷��ش�.
		#else
        int nPersent = 0;
        const int dice = pItemElem1->GetProp()->dwID == II_GEN_MAT_DIE_EIGHT ? 8 : 10;
        if(!SocketPolicy172::ChanceBasisPoints(dice, socketCapacity, pItemElem0->m_piercingInfo.nPiercedSize, nPersent))
        { pUser->Unlock(theLineFile); return; }
#endif
        // nPersent += ??;
		
		// ����
		int piercingFee=0;
        if(!UpgradeRecipeV1::PiercingFee(pItemElem0->GetProp()->dwItemRare,pItemElem0->GetProp()->dwItemLV,pItemElem0->m_piercingInfo.nPiercedSize,piercingFee)) {
            pUser->AddText("No valid piercing fee for this item or socket level.");
            pUser->Unlock(theLineFile);return;
        }
        if(pUser->GetGold()<piercingFee) {
            pUser->AddDefinedText(TID_UPGRADE_ERROR_NOMONEY,"");
            pUser->Unlock(theLineFile);return;
        }
        const int nPiercedBefore=pItemElem0->m_piercingInfo.nPiercedSize;
        const DWORD protectionItem=pItemElem2?pItemElem2->m_dwItemId:0;
#ifdef __SOCKET_V2_GAMEPLAY_READY
        const int chanceUnits=SocketPolicy172::ProtectedUnits(nPersent,protectionItem==II_SYS_SYS_SCR_PIEPROT2);
#else
        const int chanceUnits=UpgradeRecipeV1::ChanceQuarterUnits(nPersent,protectionItem)*100;
#endif
        unsigned int roll=0,lossRoll=0;
        if(chanceUnits<1 || chanceUnits>40000 || !UpgradeRollV1::Uniform(40000,roll)){
            pUser->AddText("Piercing temporarily unavailable. No items or Penya consumed.");
            pUser->Unlock(theLineFile);return;
        }
        const bool success=roll<(unsigned)chanceUnits;
        const bool canLose=!pItemElem2 && nPiercedBefore>=2 &&
            pItemElem0->m_piercingInfo.adwItemId[nPiercedBefore-1]==0;
        if(!success && canLose && !UpgradeRollV1::Uniform(2,lossRoll)){
            pUser->AddText("Piercing temporarily unavailable. No items or Penya consumed.");
            pUser->Unlock(theLineFile);return;
        }
        pUser->AddGold(-piercingFee);
        pUser->m_dwMessengerUpgradeTick=GetTickCount();
        if(!success)
		{
			// �������ۻ��ÿ��� ��������~~

			// A failed slot attempt keeps the item. From slot two onward an unprotected attempt may lose one slot.
			if(canLose && lossRoll==0)
				pUser->UpdateItem( ITYPE_ITEM, (BYTE)pItemElem0->m_dwObjId, UI_PIERCING_SIZE, nPiercedBefore - 1 );
            reply.Complete(false);
            SendUpgradeResult139(pUser,FALSE,pItemElem0->m_piercingInfo.nPiercedSize,2,0,
                PiercingResultCountV1::Filled(pItemElem0->m_piercingInfo.adwItemId,pItemElem0->m_piercingInfo.nPiercedSize));
		}
		else
			// ����
		{
			// �Ǿ���� �Ѵ�~
			//pItemElem0->m_piercingInfo.nPiercedSize++;
			//pItemElem0->m_piercingInfo.adwItemId[MAX_PIERCING]
			pUser->UpdateItem( ITYPE_ITEM, (BYTE)pItemElem0->m_dwObjId, UI_PIERCING_SIZE, pItemElem0->m_piercingInfo.nPiercedSize + 1 );
            reply.Complete(true);
            SendUpgradeResult139(pUser,TRUE,pItemElem0->m_piercingInfo.nPiercedSize,2,0,
                PiercingResultCountV1::Filled(pItemElem0->m_piercingInfo.adwItemId,pItemElem0->m_piercingInfo.nPiercedSize));
			//			pUser->UpdateItem( ITYPE_ITEM, (BYTE)pItemElem0->m_dwObjId, UI_PIERCING, MAKELONG( ��ġ , ī����̵� ) );
		}
		
		// ���̽��� ��������� �����Ѵ�.
        WriteLog("PIERCING_ROLL_V3 owner=%u item=%lu from=%d base_rate=%d chance_units=%d roll=%u roll_bound=40000 protection_item=%lu success=%u result=%d",
            pUser->m_idPlayer,(unsigned long)pItemElem0->m_dwItemId,nPiercedBefore,nPersent,chanceUnits,
            roll,(unsigned long)protectionItem,success?1u:0u,pItemElem0->m_piercingInfo.nPiercedSize);
		pUser->RemoveItem( ITYPE_ITEM, dwId2, (short)1 );
		
		if( dwId3 != NULL_ID )
			pUser->RemoveItem( ITYPE_ITEM, dwId3, (short)1 );
		
		g_dpDBClient.SavePlayer( pUser, pUser->GetWorld()->GetID(), pUser->GetPos() );
		pUser->Unlock( theLineFile );	// unlock1		
	}
#endif //__PIERCING_SM_TIME
}
	
void CDPSrvr::OnPiercingRemoveV1(CAr& ar,DPID dpidCache,DPID dpidUser,LPBYTE,u_long)
{
#if defined(__PIERCING_SM_TIME) && defined(__SOCKET_V2_GAMEPLAY_READY)
    OBJID itemId=NULL_ID;DWORD expectedItem=0,serial=0,card=0,request=0;int slot=-1;
    ar >> itemId >> expectedItem >> serial >> slot >> card >> request;
    if(ar.IsOverrun() || ar.GetRemaining()!=0 || !request || !expectedItem || !card)return;
    CUser* user=g_UserMng.GetUser(dpidCache,dpidUser);
    if(!IsValidObj(user))return;
    ScopedUpgradeReplyV1 reply(user,request);
    if(!UpgradeNpcSessionValid(user,(BYTE)SocketRemovalV1::NpcMode))return;
    user->Lock(theLineFile);
    if(!reply.Accept() || !user->GetWorld() || user->IsDie() ||
        !user->m_expStateReady || user->m_expStaleDiscard || user->m_expLogoutPending ||
        user->m_expPendingClaim.active || g_dpDBClient.HasPkReservation179(user->m_idPlayer) ||
        g_dpDBClient.HasPkClaim180(user->m_idPlayer) || !user->m_Inventory.m_apItem ||
        itemId>=(DWORD)user->m_Inventory.GetMax() || itemId>255)
    {user->Unlock(theLineFile);return;}
    CItemElem* item=user->m_Inventory.GetAtId(itemId);
    if(!UpgradeInventoryV1::Usable(user->m_Inventory,item) ||
       item->m_dwItemId!=expectedItem || item->m_dwSerialNumber!=serial ||
       slot<0 || slot>=MAX_PIERCING)
    {user->Unlock(theLineFile);return;}
    const ItemProp* prop=item->GetProp();
    const int capacity=SocketPolicy172::Capacity(prop->dwItemKind3,prop->dwHanded,prop->dwParts);
    if(!SocketRemovalV1::CanRemove(capacity,MAX_PIERCING,item->m_piercingInfo.nPiercedSize,
           slot,item->m_piercingInfo.adwItemId[slot],card,user->GetGold()))
    {user->Unlock(theLineFile);return;}
    // Preserve the original socket count; the donor consumes the card.
    user->UpdateItem(ITYPE_ITEM,(BYTE)itemId,UI_PIERCING,MAKELONG(slot,0));
    user->AddGold(-SocketRemovalV1::Fee);
    g_dpDBClient.SavePlayer(user,user->GetWorld()->GetID(),user->GetPos());
    WriteLog("SOCKET_REMOVE_V1 owner=%u item=%u serial=%u slot=%d card=%u fee=%d",
        user->m_idPlayer,expectedItem,serial,slot,card,SocketRemovalV1::Fee);
    reply.Complete(true);
    user->Unlock(theLineFile);
#endif
}

void CDPSrvr::OnPiercing( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize)
{
#ifdef __PIERCING_SM_TIME
	DWORD dwId1, dwId2;
	
	ar >> dwId1;
	ar >> dwId2;
    DWORD request=0;
    if(!ReadUpgradeRequestV1(ar,request)) return;
    CUser* pUser=g_UserMng.GetUser(dpidCache,dpidUser);
    if(!IsValidObj(pUser)) return;
    ScopedUpgradeReplyV1 reply(pUser,request);
    if(dwId1==dwId2 || !pUser->GetWorld())return;
#ifdef __SOCKET_V2_GAMEPLAY_READY
    // Direct insertion only accepts the exact modern request/receipt
    // packet. Legacy no-request callers must still have a valid NPC
    // session. OnPiercingSize retains its independent NPC-only gate.
    if(request || UpgradeNpcSessionValid(pUser,2))
#else
    if(UpgradeNpcSessionValid(pUser,2))
#endif
    {
        pUser->Lock(theLineFile);
        if(!reply.Accept()){pUser->Unlock(theLineFile);return;}
        if(!pUser->m_Inventory.m_apItem ||
           dwId1>=(DWORD)pUser->m_Inventory.GetMax() || dwId2>=(DWORD)pUser->m_Inventory.GetMax() ||
           !pUser->m_expStateReady || pUser->m_expStaleDiscard || pUser->m_expPendingClaim.active ||
           g_dpDBClient.HasPkReservation179(pUser->m_idPlayer) || g_dpDBClient.HasPkClaim180(pUser->m_idPlayer))
        {pUser->Unlock(theLineFile);return;}
		
		CItemElem* pItemElem0	= pUser->m_Inventory.GetAtId( dwId1 );
		CItemElem* pItemElem1	= pUser->m_Inventory.GetAtId( dwId2 );
		
		if(!UpgradeInventoryV1::Usable(pUser->m_Inventory,pItemElem0) || !UpgradeInventoryV1::Usable(pUser->m_Inventory,pItemElem1))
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

		#ifdef __SOCKET_V2_GAMEPLAY_READY
        if(!pItemElem0->GetProp() || !pItemElem1->GetProp() || pItemElem1->m_nItemNum <= 0 ||
           !SocketInsertion174::Accept(pItemElem0->GetProp()->dwItemKind3,
              pItemElem0->GetProp()->dwHanded, pItemElem0->GetProp()->dwParts,
              pItemElem1->GetProp()->dwItemKind3, pItemElem0->m_piercingInfo.nPiercedSize, MAX_PIERCING))
#else
        if( pItemElem1->GetProp()->dwItemKind3 != IK3_SOCKETCARD )
#endif
		{
			pUser->AddDefinedText( TID_UPGRADE_ERROR_WRONGUPLEVEL , "" );			
			pUser->Unlock( theLineFile );	// unlock1
			return;					
		}
		
		// �� �Ǿ�̵ȼ��� ��ü ���� ���Ѵ�.
		PIERCINGINFO piercinginfo = pItemElem0->m_piercingInfo;
		int nSize = piercinginfo.nPiercedSize;
		if( nSize <= 0 || nSize > MAX_PIERCING )
		{
			pUser->Unlock( theLineFile );
			return;
		}
		
		int nCount = 0;
		int j = 0;
	for( j = 0; j < nSize; j++ )
		{
			if( piercinginfo.adwItemId[j] != 0 )
				nCount++;
		}
		
		// ����� ������ �ߴ�
		if( nCount == nSize )
		{
			//pUser->AddDefinedText(  TID_PIERCING_POSSIBLE_ITEM, "" );
			pUser->Unlock( theLineFile );	// unlock1
			return;
		}
				
		#ifndef __SOCKET_V2_GAMEPLAY_READY
		if( pItemElem0->GetProp()->dwItemKind3 != IK3_SUIT )
		{
			pUser->AddDefinedText(  TID_PIERCING_POSSIBLE_ITEM, "" );
			pUser->Unlock( theLineFile );	// unlock1
			return;
		}
		
#endif // __SOCKET_V2_GAMEPLAY_READY
		if( pUser->Pierce( pItemElem0, pItemElem1->m_dwItemId ) )
		{
			pUser->m_dwMessengerUpgradeTick = GetTickCount();
			// ������ �ڱ� ����~

			// ��� ������ ����
			pUser->RemoveItem( ITYPE_ITEM, dwId2, (short)1 );
            g_dpDBClient.SavePlayer(pUser,pUser->GetWorld()->GetID(),pUser->GetPos());
            reply.Complete(true);		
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
	if( ar.IsOverrun() || dwItemId == dwItemMaterialId )
		return;

	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( (CObj*)pUser ) && UpgradeNpcSessionValid(pUser,3) )
	{
		// �κ��丮�� �ִ��� �����Ǿ� �ִ��� Ȯ���� �ؾ� ��
		pUser->Lock( theLineFile );	// lock1
		
		CItemElem* pItemElem0	= pUser->m_Inventory.GetAtId( dwItemId );
		CItemElem* pItemElem1	= pUser->m_Inventory.GetAtId( dwItemMaterialId );
		
		if( !pItemElem0 || !pItemElem1 )
		{
			pUser->Unlock( theLineFile );	// unlock1
			return;			
		}

		if( pItemElem0->m_nResistSMItemId != 0 ) // ���ȭ ������ �������̸� �Ұ���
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
		
		// �Ӽ������� ��Ʈ��, ���⿡�� ����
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

			if( *pAbilityOption < 0 || *pAbilityOption >= 10 )
			{
				pUser->Unlock( theLineFile );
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
		// �Ϲ������� ��, ����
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
		

		if( *pAbilityOption < 0 || *pAbilityOption >= 10 )
		{
			pUser->AddDefinedText( TID_UPGRADE_MAXOVER , "" );			
			pUser->Unlock( theLineFile );	// unlock1
			return;
		}

		// �ش� �������� �Ӽ�, �Ϲ� ������ ��� Ȯ���� ������.
		// ����
		if( xRandom( 100 ) > nPersent[*pAbilityOption] )
		{
			// ����
			// �޼��� ���
			SendUpgradeResult139( pUser, FALSE, *pAbilityOption + 1,
				pItemElem1->GetProp()->dwItemKind3 == IK3_ELECARD ? 1 : 0,
				pItemElem1->GetProp()->eItemType, 0 );
			pUser->AddPlaySound( SND_INF_UPGRADEFAIL );
			g_UserMng.AddCreateSfxObj((CMover *)pUser, XI_GEN_MONSTER_SPAWN01, pUser->GetPos().x, pUser->GetPos().y, pUser->GetPos().z);

			// ���� ��Ȳ�̸� ������...
			if( *pAbilityOption >= nLevDown )
			{
				if( pItemElem1->GetProp()->dwItemKind3 == IK3_ELECARD )
				{
					pUser->UpdateItem( ITYPE_ITEM, (BYTE)pItemElem0->m_dwObjId, UI_RAO,  xRandom( pItemElem0->m_nResistAbilityOption+1 ) );
				}
				else
				// �ֻ���
				if( pItemElem1->GetProp()->dwItemKind3 == IK3_DICE )
				{
					pUser->UpdateItem( ITYPE_ITEM, (BYTE)pItemElem0->m_dwObjId, UI_AO,  xRandom( pItemElem0->GetAbilityOption()+1 ) );
				}
			}
		}
		else
		// ����
		{
			SendUpgradeResult139( pUser, TRUE, *pAbilityOption + 1,
				pItemElem1->GetProp()->dwItemKind3 == IK3_ELECARD ? 1 : 0,
				pItemElem1->GetProp()->eItemType, 0 );
			pUser->AddPlaySound( SND_INF_UPGRADESUCCESS );
			g_UserMng.AddCreateSfxObj((CMover *)pUser, XI_GEN_CURE01, pUser->GetPos().x, pUser->GetPos().y, pUser->GetPos().z);
			
			if( pItemElem1->GetProp()->dwItemKind3 == IK3_ELECARD )
			{
				pUser->UpdateItem( ITYPE_ITEM, (BYTE)pItemElem0->m_dwObjId, UI_IR,  pItemElem1->GetProp()->eItemType );
				pUser->UpdateItem( ITYPE_ITEM, (BYTE)pItemElem0->m_dwObjId, UI_RAO,  pItemElem0->m_nResistAbilityOption+1 );
			}
			else
			// �ֻ���
			if( pItemElem1->GetProp()->dwItemKind3 == IK3_DICE )
			{
				pUser->UpdateItem( ITYPE_ITEM, (BYTE)pItemElem0->m_dwObjId, UI_AO,  pItemElem0->GetAbilityOption()+1 );
			}
		}

		// ���þ��� ���� - �����̴�, ���д�...
		pUser->RemoveItem( ITYPE_ITEM, dwItemMaterialId, (short)1 );
		
		
		

		
		
		pUser->Unlock( theLineFile );	// unlock1
	}	
#endif //__YENCHANT_0608
}
	
#ifdef __UPGRADEBASE
void CDPSrvr::OnUpgradeBase(CAr& ar,DPID dpidCache,DPID dpidUser,LPBYTE lpBuf,u_long uBufSize)
{
 DWORD targetId,materialId,protectId,legacyId[4],legacyCount[4];
 ar >> targetId >> materialId;
 for(int i=0;i<4;++i)ar >> legacyId[i] >> legacyCount[i];
 ar >> protectId;
 DWORD request=0;
 if(!ReadUpgradeRequestV1(ar,request)||!request)return;
 CUser* user=g_UserMng.GetUser(dpidCache,dpidUser);
 if(!IsValidObj(user))return;
 ScopedUpgradeReplyV1 reply(user,request);
 if(!user->GetWorld()||targetId==materialId||
    (protectId!=NULL_ID&&(protectId==targetId||protectId==materialId)))return;
 // Matched compact UI requests exact server-owned support allocation.
 for(int i=0;i<4;++i)if(legacyId[i]!=NULL_ID||legacyCount[i]!=0)return;
 const BYTE mode=user->m_upgradeNpcMode;
 if((mode!=UpgradeRecipeV1::NORMAL&&mode!=UpgradeRecipeV1::ELEMENT)||!UpgradeNpcSessionValid(user,mode))return;
 user->Lock(theLineFile);
 if(!reply.Accept()){user->Unlock(theLineFile);return;}
 CItemContainer<CItemElem>& bag=user->m_Inventory;
 if(!bag.m_apItem){user->Unlock(theLineFile);return;}
 CItemElem* target=bag.GetAtId(targetId),*material=bag.GetAtId(materialId);
 CItemElem* protection=protectId==NULL_ID?NULL:bag.GetAtId(protectId);
 if(!UpgradeInventoryV1::Usable(bag,target)||!UpgradeInventoryV1::Usable(bag,material)||
    (protectId!=NULL_ID&&(!UpgradeInventoryV1::Usable(bag,protection)||!UpgradeRecipeV1::Protection(protection->m_dwItemId)))){
  user->Unlock(theLineFile);return;
 }
 const bool element=mode==UpgradeRecipeV1::ELEMENT;
 const ItemProp* tp=target->GetProp(),*mp=material->GetProp();
#ifdef __S1201_NEW_SM_CODE
 if(target->m_nResistSMItemId!=0){user->AddDefinedText(TID_GAME_NOTUPGRADE,"");user->Unlock(theLineFile);return;}
#endif
 const int current=element?target->m_nResistAbilityOption:target->GetAbilityOption();
 UpgradeRecipeV1::Recipe recipe;
 if(!UpgradeRecipeV1::TargetKind(tp->dwItemKind2,tp->dwItemKind3,mode)||
    !UpgradeRecipeV1::MaterialKind(mode,mp->dwID,mp->dwItemKind3)||
    !UpgradeRecipeV1::Resolve(mode,mp->dwID,current,target->m_bItemResist,recipe)){
  user->AddDefinedText(TID_UPGRADE_ERROR_WRONGUPLEVEL,"");user->Unlock(theLineFile);return;
 }
 std::vector<UpgradeRecipeV1::Stack> stacks;
 std::vector<UpgradeRecipeV1::Allocation> plan;
 int available[2];UpgradeInventoryV1::CollectSupports(bag,recipe,stacks,available);
 if(!UpgradeRecipeV1::BuildPlan(stacks,recipe,plan)){user->AddDefinedText(TID_UPGRADE_ERROR_NOSUPSTON,"");user->Unlock(theLineFile);return;}
 if(user->GetGold()<recipe.penya){user->AddDefinedText(TID_UPGRADE_ERROR_NOMONEY,"");user->Unlock(theLineFile);return;}
 // Obtain all needed rolls before charging. A failed entropy request is
 // a rejected attempt, never a free success or an item/Penya loss.
 const DWORD protectionItem=protection?protection->m_dwItemId:0;
 const int chanceQuarter=UpgradeRecipeV1::ChanceQuarterUnits(recipe.chance,protectionItem);
 unsigned int roll=0;
 if(chanceQuarter<1||chanceQuarter>400||!UpgradeRollV1::Uniform(400,roll)){
  WriteError("UPGRADE_ROLL_V1 unavailable or invalid chance");
  user->AddText("Upgrade temporarily unavailable. No materials or Penya consumed.");
  user->Unlock(theLineFile);return;
 }
 const BOOL success=UpgradeRollV1::SucceedsQuarter(roll,chanceQuarter)?TRUE:FALSE;
 int downgradeLevel=current;
 if(!success&&!protection&&current>=5){
  unsigned int down=0;
  if(!UpgradeRollV1::Uniform((unsigned int)current+1,down)){
   WriteError("UPGRADE_ROLL_V1 downgrade roll unavailable");
   user->AddText("Upgrade temporarily unavailable. No materials or Penya consumed.");
   user->Unlock(theLineFile);return;
  }
  downgradeLevel=(int)down;
 }
 // Validate everything before consuming any Penya or items. One OK = one attempt.
 const int goldBefore=user->GetGold();
 user->m_dwMessengerUpgradeTick=GetTickCount();user->AddGold(-recipe.penya);
#ifdef __S0909_UPGRADEITEM_LOG
 LogItemInfo log;log.Action="N";log.SendName=user->GetName();log.RecvName="UPGRADEITEM";
 log.WorldId=user->GetWorld()->GetID();log.Gold=goldBefore;log.Gold2=user->GetGold();
 log.ItemName="SEED";log.itemNumber=recipe.penya;OnLogItem(log);
 log.Gold=user->GetGold();log.Gold2=user->GetGold();
#endif
 if(success){
  if(element){user->UpdateItem(ITYPE_ITEM,(BYTE)targetId,UI_IR,recipe.element);
              user->UpdateItem(ITYPE_ITEM,(BYTE)targetId,UI_RAO,recipe.target);}
  else user->UpdateItem(ITYPE_ITEM,(BYTE)targetId,UI_AO,recipe.target);
  user->AddPlaySound(SND_INF_UPGRADESUCCESS);
#ifdef __N_UPGRADE_EFFECT041021
  g_UserMng.AddCreateSfxObj((CMover*)user,XI_GEN_CURE01,user->GetPos().x,user->GetPos().y,user->GetPos().z);
#endif
#ifdef __S0909_UPGRADEITEM_LOG
  log.Action=element?"O":"H";OnLogItem(log,target,target->m_nItemNum);
#endif
 }else{
  user->AddPlaySound(SND_INF_UPGRADEFAIL);
#ifdef __N_UPGRADE_EFFECT041021
  g_UserMng.AddCreateSfxObj((CMover*)user,XI_GEN_MONSTER_SPAWN01,user->GetPos().x,user->GetPos().y,user->GetPos().z);
#endif
  // Existing reachable V5 policy: no item destruction, unprotected +5
  // or higher may drop; protected attempts preserve the current level.
  if(!protection&&current>=5&&downgradeLevel<current)
   user->UpdateItem(ITYPE_ITEM,(BYTE)targetId,element?UI_RAO:UI_AO,downgradeLevel);
 }
 // Report the actual post-attempt item level, not the attempted next level.
 const int resultingLevel=element?target->m_nResistAbilityOption:target->GetAbilityOption();
 // Local WorldServer audit: use the actual roll and resolved rate, never
 // expose random rolls to players. No account or character name is logged.
 WriteLog("UPGRADE_ROLL_V2 mode=%u item=%lu serial=%lu material=%lu from=%d target=%d base_pct=%d chance_quarter=%d roll=%u roll_bound=400 protection_item=%lu protected=%u success=%u result=%d",
          (unsigned int)mode,(unsigned long)target->m_dwItemId,(unsigned long)target->m_dwSerialNumber,
          (unsigned long)material->m_dwItemId,current,recipe.target,recipe.chance,chanceQuarter,roll,
          (unsigned long)protectionItem,protection?1u:0u,success?1u:0u,resultingLevel);
 SendUpgradeResult139(user,success,resultingLevel,element?1:0,recipe.element,0);
 for(size_t i=0;i<plan.size();++i){
#ifdef __S0909_UPGRADEITEM_LOG
  log.Action="N";OnLogItem(log,bag.GetAtId(plan[i].objectId),plan[i].count);
#endif
  user->RemoveItem(ITYPE_ITEM,(BYTE)plan[i].objectId,(short)plan[i].count);
 }
#ifdef __S0909_UPGRADEITEM_LOG
 log.Action="N";OnLogItem(log,material,1);
#endif
 user->RemoveItem(ITYPE_ITEM,(BYTE)materialId,(short)1);
 if(protection)user->RemoveItem(ITYPE_ITEM,(BYTE)protectId,(short)1);
 g_dpDBClient.SavePlayer(user,user->GetWorld()->GetID(),user->GetPos());
 reply.Complete(success!=FALSE);user->Unlock(theLineFile);
}
#endif // __UPGRADEBASE

#ifdef __S1201_NEW_SM_CODE
void CDPSrvr::OnCommercialElem( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	DWORD dwItemId0, dwItemId1;
	ar >> dwItemId0 >> dwItemId1;

	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( (CObj*)pUser ) && UpgradeNpcSessionValid(pUser,3) )
	{
		// �κ��丮�� �ִ��� �����Ǿ� �ִ��� Ȯ���� �ؾ� ��
		pUser->Lock( theLineFile );	// lock1
		// �κ��丮�� �ִ��� �˻�
		CItemElem* pItemElem0	= pUser->m_Inventory.GetAtId( dwItemId0 );
		CItemElem* pItemElem1	= pUser->m_Inventory.GetAtId( dwItemId1 );

		if( NULL == pItemElem0 || NULL == pItemElem1 || pItemElem1->GetProp()->nLog >=2 )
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

		// ��(��Ʈ��), ������� �ƴϸ� ���úҰ���
		if( !( ( pItemElem0->GetProp()->dwItemKind2 == IK2_WEAPON_MAGIC ||
			pItemElem0->GetProp()->dwItemKind2 == IK2_WEAPON_DIRECT ) ||
			( ( pItemElem0->GetProp()->dwItemKind2 == IK2_ARMOR || pItemElem0->GetProp()->dwItemKind2 == IK2_ARMORETC ) 
			&& pItemElem0->GetProp()->dwItemKind3 == IK3_SUIT )
			) )		
		{
			pUser->Unlock( theLineFile );	// unlock1
			return;			
		}

		if( pItemElem0->m_nResistSMItemId != 0 ) // �̹������� �������̸� �Ұ���
		{
			pUser->Unlock( theLineFile );	// unlock1
			return;	
		}

		BOOL bResistDelete = FALSE;

		if( pItemElem1->GetProp()->dwItemKind2 == IK2_SYSTEM )
		{
			// �Ӽ� ���ݷ� �߰�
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
			else // �Ӽ� ���� �߰�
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
			else // �Ӽ� ����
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

		// ����
		
		if( bResistDelete )
		{
			pUser->AddCommercialElem( pItemElem0->m_dwObjId, 9999 );
		}
		else
		{
			pItemElem0->m_nResistSMItemId = pItemElem1->m_dwItemId;
		}
		
		// �α�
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
	
	//	���� ������ �޴´�.
	ar >> ver;

	// ���ŵ��� �Ϸ簡 �������� üũ
	if ( tm_update.GetHours() >= 24 )
	{
		// TRANS �������� �ٽ� ��ũ ������ ������ ���� ��û�Ѵ�.
		g_dpDBClient.UpdateGuildRanking();
	}
	else
	{
		// ��ũ ���� ������ �ٸ� ��쿣 ��ũ ������ ������ �ȴ�.
		if ( CGuildRank::Instance()->m_Version != ver )
		{
			// ��ŷ ������ ������.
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
			// ä�ù濡 �� ����..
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
				// ä�ø���� �ƴ�
				pUser->m_idChatting = 0;
				pUser->AddDeleteChatting();
			}
		}
		else
		{
			// ä�ù��� ����.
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
    CMclAutoLock lock(g_UserMng.m_AddRemoveLock);
    CUser* user=g_UserMng.GetUser(dpidCache,dpidUser);
    if(user && user->m_dwAuthKey==dwAuthKey)
        QueryDestroyPlayer(dpidCache,dpidUser,dwAuthKey,user->m_commandSession,user->m_commandRevision);
}

void CDPSrvr::QueryDestroyPlayer(DPID cache,DPID user,DWORD key,__int64 generation,DWORD attachment)
{
    if(cache==DPID_UNKNOWN||user==DPID_UNKNOWN||!WorldAttachmentV1::Valid({key,generation,attachment}))return;
    BEFORESENDSOLE(ar,PACKETTYPE_QUERY_DESTROY_PLAYER,user);
    ar << key << generation << attachment;
    SEND(ar,this,cache);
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
				// 0����(!i) ����Ʈ ������... �Ǽ�..�Ѥ�;
				pUser->DoUseItemVirtual(arry.GetAt(nPop), !i );
				arry.RemoveAt(nPop);
			}
			
			pUser->Unlock( theLineFile );	// unlock
		}
	}	
}

// ����� �ɱ� ��Ŷ 
void CDPSrvr::OnNWWantedGold( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
    if(!g_eLocal.GetState(EVE_PK))return;
	CUser* pUser	=	g_UserMng.GetUser( dpidCache, dpidUser );
	if( !IsValidObj( pUser ) )
		return;

	int		nGold;
	char	szMsg[WANTED_MSG_MAX + 1];

	ar >> nGold;
	ar.ReadString( szMsg, sizeof( szMsg ) );

    if(ar.IsOverrun() || ar.GetRemaining()!=0 || !szMsg[0] ||
       nGold<MIN_INPUT_REWARD || nGold>MAX_INPUT_REWARD)return;
    pUser->Lock(theLineFile);
    const DWORD target=pUser->m_idMurderer;
    const char* name=(target && target!=NULL_ID && target!=pUser->m_idPlayer)?
        prj.GetPlayerString(target):NULL;
    if(!name || !name[0]){
        pUser->AddText("There is no valid killer to place a bounty on.");
        pUser->Unlock(theLineFile);return;
    }
    const int fee=MulDiv(nGold,10,100);
    if(pUser->GetGold()<(DWORD)(nGold+fee)){
        pUser->AddDefinedText(TID_GAME_LACKMONEY,"");
        pUser->Unlock(theLineFile);return;
    }
    if(!pUser->m_expStateReady || pUser->m_expAwaitingReceipt || pUser->m_expAwaitingCommit ||
       g_dpDBClient.HasPkReservation179(pUser->m_idPlayer) ||
       g_dpDBClient.HasPkClaim180(pUser->m_idPlayer)){
        pUser->AddText("Please finish the pending character save before placing a bounty.");
        pUser->Unlock(theLineFile);return;
    }
    pUser->AddGold(-(nGold+fee));
    g_DPCoreClient.SendWCWantedGold(name,target,nGold,szMsg,pUser->GetName());
    WriteLog("BOUNTY_FEE_V1 owner=%u target=%lu amount=%d fee=%d",
        pUser->m_idPlayer,(unsigned long)target,nGold,fee);
    pUser->Unlock(theLineFile);
}


// ����� ����Ʈ ��û ��Ŷ
void CDPSrvr::OnNWWantedList( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
    if(!g_eLocal.GetState(EVE_PK))return;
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
    if(!g_eLocal.GetState(EVE_PK))return;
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


// ����� �ڼ������� ��û ��Ŷ 
void CDPSrvr::OnNWWantedInfo( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
    if(!g_eLocal.GetState(EVE_PK))return;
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
			D3DXVECTOR3 vPos( 0.0f, 0.0f, 0.0f );		// ������� ��ġ 
			BYTE		byOnline = 0;					// 1 �̸� online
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
			pUser->AddDefinedText( TID_GAME_LACKMONEY, "" );	// �κ��� ���̺���
		}
	}
	prj.m_AddRemoveLock.Leave( theLineFile );
}

void CDPSrvr::OnReqLeave( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser = g_UserMng.GetUser( dpidCache, dpidUser );
	if( !IsValidObj( pUser ) )
		return;

	if( pUser->m_dwLeavePenatyTime == 0 )	// ���Ƽ Ÿ���� ������ ���� ���°�?
		{
		pUser->m_dwLeavePenatyTime = ::timeGetTime() + TIMEWAIT_CLOSE * 1000;
		if(!pUser->m_dwLeavePenatyTime) pUser->m_dwLeavePenatyTime=1;
	}	//  ���� 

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

// ��Ȱ���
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
// ����ڰ� OK�ϸ� ��Ȱ�� ���� �Ѵ�
void CDPSrvr::OnResurrectionOK( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );

	// �������� ��Ȱ����ΰ�??
	if( IsValidObj(pUser) && pUser->m_Resurrection_Data.bUseing )
	{	
		prj.m_AddRemoveLock.Enter( theLineFile );	// lock1
		
		// ��Ȱ SFXȿ��
		g_UserMng.AddCreateSfxObj( pUser, XI_SKILL_ASS_HEAL_RESURRECTION01 );

		// ��Ȱ�ϱ�
		g_UserMng.AddHdr( pUser, SNAPSHOTTYPE_RESURRECTION );
		pUser->m_pActMover->SendActMsg( OBJMSG_RESURRECTION );
		pUser->m_Resurrection_Data.bUseing = FALSE;
		
		// �ణ�� �������� ä������
		if( pUser->GetType() == OT_MOVER )	// Ÿ���� �����϶���.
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
				pUser->SubDieDecExp(TRUE, Data.pAddSkillProp->nAdjParamVal2 );	// ��Ȱ�� �Ǹ鼭 ��ġ�� ���� ����.			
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
		case 0:	// �ڵ� PK ON
			pUser->SetMode( FREEPK_MODE );
			break;
		case 1:	// �ڵ� PK OFF
			pUser->SetNotMode( FREEPK_MODE );
			break;
		case 2:	// �ڵ� PVP ON
			pUser->SetMode( PVPCONFIRM_MODE );
			break;
		case 3:	// �ڵ� PVP OFF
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
        ar.ReadString(lpszPlayer,sizeof(lpszPlayer));
        if(ar.IsOverrun()||ar.GetRemaining()!=0||!GameNamePolicyV1::Valid(lpszPlayer))return;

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
void CDPSrvr::OnQuerySetGuildName( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE, u_long )
{
    DWORD magic=0,slot=0,serial=0,guildId=0;
    char previous[MAX_G_NAME]={},desired[MAX_G_NAME]={};
    ar >> magic >> slot >> serial >> guildId;
    ar.ReadString(previous,sizeof(previous));ar.ReadString(desired,sizeof(desired));
    if(ar.IsOverrun()||ar.GetRemaining()!=0||magic!=0x314e5247||!serial||!guildId||
       slot>=GuildRenameTransactionV1::PhysicalSlots||
       !GuildRenameTransactionV1::OldName(previous)||!GuildRenameTransactionV1::NewName(desired)||
       GuildRenameTransactionV1::SameName(previous,desired))return;
    CUser* user=g_UserMng.GetUser(dpidCache,dpidUser);
    if(!IsValidObj(user))return;
    if(!GuildRenameTransactionV1::ItemRouteEnabled){
        user->AddText("Guild Name Change is not available in this build. No item was consumed.");return;
    }
    if(!user->GetWorld())return;
    GuildRenameTransactionV1::Intent intent={};
    intent.slot=slot;intent.serial=serial;intent.guild=guildId;
    memcpy(intent.previous,previous,strlen(previous)+1);
    memcpy(intent.desired,desired,strlen(desired)+1);
    g_dpDBClient.SavePlayer(user,user->GetWorld()->GetID(),user->GetPos(),FALSE,NULL,NULL,NULL_ID,&intent);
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

// Ŭ��κ��� Ż���û�� ����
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
    CMclAutoLock targetLock(target->m_AccessLock);
    requester->AddQueryEquip(target);
}


