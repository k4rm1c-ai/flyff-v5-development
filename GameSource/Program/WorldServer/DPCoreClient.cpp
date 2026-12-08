#include "StdAfx.h"
#include "defineText.h"
#include "defineSkill.h"
#include "DPDatabaseClient.h"
#include "DPSrvr.h"
#include "DPCoreClient.h"
#include "User.h"
#ifdef __VOICE_CONTROL_V1
extern void VoicePublishUserState(CUser* user);
#endif
static void SetPartyAndPublishVoice(CUser* user,DWORD party)
{
    user->m_idparty=party;
#ifdef __VOICE_CONTROL_V1
    VoicePublishUserState(user);
#endif
}
#include "RequestValidation.h"
#include "GameNamePolicyV1.h"
#include "ServerDesc.h"
#include "WorldMng.h"
#include "MyTrace.h"

#ifdef __INFOCRITSECT_DEBUG__
#include "threadmng.h"
#endif	// __INFOCRITSECT_DEBUG__

#ifdef __INSTANCE_DUNGEON
#include "threadmng.h"
extern	CThreadMng	g_ThreadMng;
#endif	// __INSTANCE_DUNGEON

extern	CUserMng	g_UserMng;
extern	CWorldMng	g_WorldMng;
extern	CMyTrace	g_MyTrace;
extern	CDPSrvr		g_DPSrvr;

extern  CDPDatabaseClient	g_dpDBClient;

#include "Party.h"
extern	CPartyMng	g_PartyMng;
#include "Environment.h"
extern	CEnvironment	g_Environment;
#ifdef __NEWGUILD
#include "guild.h"
extern	CGuildMng	g_GuildMng;
#ifdef __GUILDWAR
#include "guildwar.h"
extern	CGuildWarMng	g_GuildWarMng;
#endif	// __GUILDWAR
#endif	// __NEWGUILD

#ifdef __NPP_050308
#include "WantedListSnapshot.h"
#endif

#ifdef _DEBUG
#define new new( __FILE__, __LINE__ )
#endif

#ifndef GETBLOCK
#define	GETBLOCK( ar, lpBuf, nBufSize )	\
										int nBufSize;	\
										LPBYTE lpBuf	= ar.GetBuffer( &nBufSize );
#endif	// __GETBLOCK


CDPCoreClient	g_DPCoreClient;

#ifdef __DEADLOCK__
DWORD CDPCoreClient::m_dwCurrHdr	= 0;
#endif	// __DEADLOCK__

CDPCoreClient::CDPCoreClient()
{
	BEGIN_MSG;
/*________________________________________________________________________________*/
	ON_MSG( PACKETTYPE_LOAD_WORLD, &CDPCoreClient::OnLoadWorld );
#ifdef __J1121
	ON_MSG( PACKETTYPE_QUERYTICKCOUNT, &CDPCoreClient::OnQueryTickCount );
#endif	// __J1121
	ON_MSG( PACKETTYPE_RECHARGE_IDSTACK, &CDPCoreClient::OnRecharge );
	ON_MSG( PACKETTYPE_SHOUT, &CDPCoreClient::OnShout );
	ON_MSG( PACKETTYPE_PLAYMUSIC, &CDPCoreClient::OnPlayMusic );
	ON_MSG( PACKETTYPE_PLAYSOUND, &CDPCoreClient::OnPlaySound );
/*________________________________________________________________________________*/
//	ON_MSG( PACKETTYPE_CHAT, &CDPCoreClient::OnChat );
//	ON_MSG( PACKETTYPE_DOEQUIP, &CDPCoreClient::OnDoEquip );
//	ON_MSG( PACKETTYPE_MOVEITEM, &CDPCoreClient::OnMoveItem );
//	ON_MSG( PACKETTYPE_REMOVEITEM, &CDPCoreClient::OnRemoveItem );
//	ON_MSG( PACKETTYPE_REMOVEVENDORITEM, &CDPCoreClient::OnRemoveVendorItem );
//	ON_MSG( PACKETTYPE_SNAPSHOT, &CDPCoreClient::OnSnapshot );
//	ON_MSG( PACKETTYPE_CREATEITEM, &CDPCoreClient::OnCreateItem );
//	ON_MSG( PACKETTYPE_INC_STAT_LEVEL, &CDPCoreClient::OnIncStatLevel );
//	ON_MSG( PACKETTYPE_INC_JOB_LEVEL, &CDPCoreClient::OnIncJobLevel );
//	ON_MSG( PACKETTYPE_SEND_TO_SERVER_CHANGEJOB, &CDPCoreClient::OnChangeJob );
//	ON_MSG( PACKETTYPE_SETLODELIGHT, &CDPCoreClient::OnSetLodelight );
//	ON_MSG( PACKETTYPE_REMOVEALLITEM, &CDPCoreClient::OnRemoveAllItem );
//	ON_MSG( PACKETTYPE_SETQUEST, &CDPCoreClient::OnSetQuest );
//	ON_MSG( PACKETTYPE_SCRIPT_REMOVE_QUEST, &CDPCoreClient::OnScriptRemoveQuest );
	ON_MSG( PACKETTYPE_MODIFYMODE, &CDPCoreClient::OnModifyMode );
    ON_MSG(PACKETTYPE_SUMMONPLAYER, &CDPCoreClient::OnTrustedSummonPlayer);
    ON_MSG(PACKETTYPE_GM_REMOVE_BUFF, &CDPCoreClient::OnGMRemoveBuff);
    ON_MSG(PACKETTYPE_TELEPORTPLAYER, &CDPCoreClient::OnTrustedTeleportPlayer);
    ON_MSG(PACKETTYPE_GM_COMMAND_FEEDBACK,&CDPCoreClient::OnGMCommandFeedback);
//	ON_MSG( PACKETTYPE_REVIVAL, &CDPCoreClient::OnRevival );
//	ON_MSG( PACKETTYPE_REVIVAL_TO_LODESTAR, &CDPCoreClient::OnRevivalLodestar );
//	ON_MSG( PACKETTYPE_REVIVAL_TO_LODELIGHT, &CDPCoreClient::OnRevivalLodelight );
//	ON_MSG( PACKETTYPE_OPENSHOPWND, &CDPCoreClient::OnOpenShopWnd );
//	ON_MSG( PACKETTYPE_CLOSESHOPWND, &CDPCoreClient::OnCloseShopWnd );
//	ON_MSG( PACKETTYPE_SET_GROWTH_LEARNING_POINT, &CDPCoreClient::OnSetGrowthLearningPoint );
//	ON_MSG( PACKETTYPE_PLAYERMOVED, &CDPCoreClient::OnPlayerMoved );
//	ON_MSG( PACKETTYPE_PLAYERBEHAVIOR, &CDPCoreClient::OnPlayerBehavior );
//	ON_MSG( PACKETTYPE_PLAYERMOVED2, &CDPCoreClient::OnPlayerMoved2 );
//	ON_MSG( PACKETTYPE_PLAYERBEHAVIOR2, &CDPCoreClient::OnPlayerBehavior2 );
#ifdef __J0703
//	ON_MSG( PACKETTYPE_PLAYERCORR, &CDPCoreClient::OnPlayerCorr );
//	ON_MSG( PACKETTYPE_PLAYERCORR2, &CDPCoreClient::OnPlayerCorr2 );
#endif	// __J0703
//	ON_MSG( PACKETTYPE_PLAYERSETDESTOBJ, &CDPCoreClient::OnPlayerSetDestObj );
//	ON_MSG( PACKETTYPE_MOVERDESTPOS, &CDPCoreClient::OnMoverSetDestPos );
//	ON_MSG( PACKETTYPE_TRADE, &CDPCoreClient::OnTrade );
//	ON_MSG( PACKETTYPE_TRADECANCEL, &CDPCoreClient::OnTradeCancel );
//	ON_MSG( PACKETTYPE_TRADEOK, &CDPCoreClient::OnTradeOk );
//	ON_MSG( PACKETTYPE_MELEE_ATTACK, &CDPCoreClient::OnMeleeAttack );
//	ON_MSG( PACKETTYPE_MELEE_ATTACK2, &CDPCoreClient::OnMeleeAttack2 );
//	ON_MSG( PACKETTYPE_MAGIC_ATTACK, &CDPCoreClient::OnMagicAttack );
//	ON_MSG( PACKETTYPE_RANGE_ATTACK, &CDPCoreClient::OnRangeAttack );
//	ON_MSG( PACKETTYPE_USESKILL, &CDPCoreClient::OnUseSkill );
//	ON_MSG( PACKETTYPE_DOUSEITEM, &CDPCoreClient::OnDoUseItem );

//	ON_MSG( PACKETTYPE_SKILLTASKBAR, &CDPCoreClient::OnSkillTaskBar );
//	ON_MSG( PACKETTYPE_ADDAPPLETTASKBAR, &CDPCoreClient::OnAddAppletTaskBar );
//	ON_MSG( PACKETTYPE_REMOVEAPPLETTASKBAR, &CDPCoreClient::OnRemoveAppletTaskBar );
//	ON_MSG( PACKETTYPE_ADDITEMTASKBAR, &CDPCoreClient::OnAddItemTaskBar );
//	ON_MSG( PACKETTYPE_REMOVEITEMTASKBAR, &CDPCoreClient::OnRemoveItemTaskBar );
/*________________________________________________________________________________*/
//
//	ON_MSG( PACKETTYPE_ADDOBJ, &CDPCoreClient::OnAddObj );
//	ON_MSG( PACKETTYPE_REMOVEOBJ, &CDPCoreClient::OnRemoveObj );
//	ON_MSG( PACKETTYPE_CONTROL, &CDPCoreClient::OnControl );
//	ON_MSG( PACKETTYPE_DAMAGE, &CDPCoreClient::OnDamage );
//	ON_MSG( PACKETTYPE_MOVERDEATH, &CDPCoreClient::OnMoverDeath );
//	ON_MSG( PACKETTYPE_SETEXPERIENCE, &CDPCoreClient::OnSetExperience );
//	ON_MSG( PACKETTYPE_DUPLICATE, &CDPCoreClient::OnDuplicate );
//	ON_MSG( PACKETTYPE_UNIFY, &CDPCoreClient::OnUnify );
	
	ON_MSG( PACKETTYPE_ERRORPARTY, &CDPCoreClient::OnErrorParty );
	ON_MSG( PACKETTYPE_ADDPARTYMEMBER, &CDPCoreClient::OnAddPartyMember );
	ON_MSG( PACKETTYPE_REMOVEPARTYMEMBER, &CDPCoreClient::OnRemovePartyMember );
	ON_MSG( PACKETTYPE_ADDPLAYERPARTY, &CDPCoreClient::OnAddPlayerParty );
	ON_MSG( PACKETTYPE_REMOVEPLAYERPARTY, &CDPCoreClient::OnRemovePlayerParty );
	ON_MSG( PACKETTYPE_MEMBERLEVEL, &CDPCoreClient::OnPartyMemberLevel );
	ON_MSG( PACKETTYPE_MEMBERJOB, &CDPCoreClient::OnPartyMemberJob );
	ON_MSG( PACKETTYPE_SETPARTYEXP, &CDPCoreClient::OnSetPartyExp );
	ON_MSG( PACKETTYPE_REMOVEPARTYPOINT, &CDPCoreClient::OnRemovePartyPoint );
	ON_MSG( PACKETTYPE_CHANGETROUP, &CDPCoreClient::OnPartyChangeTroup );
	ON_MSG( PACKETTYPE_CHANPARTYNAME, &CDPCoreClient::OnPartyChangeName );
	ON_MSG( PACKETTYPE_SETPARTYMODE, &CDPCoreClient::OnSetPartyMode );
	ON_MSG( PACKETTYPE_PARTYCHANGEITEMMODE, &CDPCoreClient::OnPartyChangeItemMode );
	ON_MSG( PACKETTYPE_PARTYCHANGEEXPMODE, &CDPCoreClient::OnPartyChangeExpMode );
	ON_MSG( PACKETTYPE_ADDFRIEND, &CDPCoreClient::OnAddFriend );
	ON_MSG( PACKETTYPE_REMOVEFRIEND, &CDPCoreClient::OnRemovefriend );
	ON_MSG( PACKETTYPE_ENVIRONMENTSNOW, &CDPCoreClient::OnEnvironmentSnow );
	ON_MSG( PACKETTYPE_ENVIRONMENTRAIN, &CDPCoreClient::OnEnvironmentRain );
	ON_MSG( PACKETTYPE_ENVIRONMENTALL, &CDPCoreClient::OnEnvironmentAll );
	ON_MSG( PACKETTYPE_PARTYCHAT, &CDPCoreClient::OnPartyChat );
#ifdef __NEWGUILD
	ON_MSG( PACKETTYPE_CREATE_GUILD, &CDPCoreClient::OnCreateGuild );
	ON_MSG( PACKETTYPE_DESTROY_GUILD, &CDPCoreClient::OnDestroyGuild );
	ON_MSG( PACKETTYPE_ADD_GUILD_MEMBER, &CDPCoreClient::OnAddGuildMember );
	ON_MSG( PACKETTYPE_REMOVE_GUILD_MEMBER, &CDPCoreClient::OnRemoveGuildMember );
	ON_MSG( PACKETTYPE_CW_GUILDLOGO, &CDPCoreClient::OnGuildLogoACK );
	ON_MSG( PACKETTYPE_CW_GUILDCONTRIBUTION, &CDPCoreClient::OnGuildContributionACK );
	ON_MSG( PACKETTYPE_CW_GUILDNOTICE, &CDPCoreClient::OnGuildNoticeACk );
	ON_MSG( PACKETTYPE_CW_ADDVOTERESULT, &CDPCoreClient::OnAddVoteResultACk );
	ON_MSG( PACKETTYPE_CW_MODIFYVOTE, &CDPCoreClient::OnModifyVote );
	ON_MSG( PACKETTYPE_GUILD_AUTHORITY, &CDPCoreClient::OnGuildAuthority );
	ON_MSG( PACKETTYPE_GUILD_PENYA, &CDPCoreClient::OnGuildPenya );
	ON_MSG( PACKETTYPE_GUILD_DB_REALPENYA, &CDPCoreClient::OnGuildRealPenya );
	ON_MSG( PACKETTYPE_CHANGEGUILDJOBLEVEL, &CDPCoreClient::OnChangeGuildJobLevel );
	ON_MSG( PACKETTYPE_GUILD_SETNAME, &CDPCoreClient::OnGuildSetName );
	ON_MSG( PACKETTYPE_GUILD_MSG_CONTROL, &CDPCoreClient::OnGuildMsgControl)
	ON_MSG( PACKETTYPE_GUILD_MEMBER_LEVEL, &CDPCoreClient::OnGuildMemberLv );
#ifdef __ADDNEWGUILD
	ON_MSG( PACKETTYPE_GUILD_CLASS, &CDPCoreClient::OnGuildClass );
	ON_MSG( PACKETTYPE_GUILD_NICKNAME, &CDPCoreClient::OnGuildNickName );
	ON_MSG( PACKETTYPE_GUILD_MEMBERLOGOUT, &CDPCoreClient::OnGuildMemberLogOut );
#endif // __ADDNEWGUILD
#ifdef __GUILDWAR
	ON_MSG( PACKETTYPE_ACPT_GUILD_WAR, &CDPCoreClient::OnAcptWar );
	ON_MSG( PACKETTYPE_WAR_DEAD, &CDPCoreClient::OnWarDead );
	ON_MSG( PACKETTYPE_WAR_END, &CDPCoreClient::OnWarEnd );
	ON_MSG( PACKETTYPE_SURRENDER, &CDPCoreClient::OnSurrender );
#endif	// __GUILDWAR
#endif	// __NEWGUILD

//	ON_MSG( PACKETTYPE_SETPOINTPARAM, &CDPCoreClient::OnSetPointParam );
#ifdef __S1008_BUG_MESSENGER
	ON_MSG( PACKETTYPE_FRIENDINTERCEPTSTATE, &CDPCoreClient::OnFriendInterceptState );
#endif // __S1008_BUG_MESSENGER
	ON_MSG( PACKETTYPE_SETFRIENDSTATE, &CDPCoreClient::OnSetFriendState );
	ON_MSG( PACKETTYPE_CHANGEJOB, &CDPCoreClient::OnFriendChangeJob );

#ifdef __S1012_SHOPCOST
	ON_MSG( PACKETTYPE_GAMERATE, &CDPCoreClient::OnGameRate );
	ON_MSG( PACKETTYPE_SETMONSTERRESPAWN, &CDPCoreClient::OnSetMonsterRespawn );
#endif // __S1012_SHOPCOST
	ON_MSG( PACKETTYPE_SETITEMEVENT, &CDPCoreClient::OnSetItemEvent );
	
#ifdef __S0420
	ON_MSG( PACKETTYPE_RENEWEVNET, &CDPCoreClient::OnReNewEvent );
#endif // __S0420
	ON_MSG( PACKETTYPE_PARTYCHANGELEADER, &CDPCoreClient::OnPartyChangeLeader );

#ifdef __INSTANCE_DUNGEON
	ON_MSG( PACKETTYPE_RUNEQ, &CDPCoreClient::OnRuneq );
#endif	// __INSTANCE_DUNGEON

#ifdef __NPP_050308
	ON_MSG( PACKETTYPE_CW_WANTED_LIST, &CDPCoreClient::OnCWWantedList );
	ON_MSG( PACKETTYPE_CW_WANTED_REWARD, &CDPCoreClient::OnCWWantedReward );
#endif

#ifdef __J0519
	ON_MSG( PACKETTYPE_QUERYSETPLAYERNAME, &CDPCoreClient::OnSetPlayerName );
#endif	// __J0519

#ifdef __J0601
	ON_MSG( PACKETTYPE_SETSNOOP, &CDPCoreClient::OnSetSnoop );
#endif	// __J0601

    //////////////////////////////////////////////////
	m_hWait		= WSACreateEvent();
	m_uRecharge		= 0;
}

CDPCoreClient::~CDPCoreClient()
{
	CLOSE_HANDLE( m_hWait );
}

void CDPCoreClient::SysMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID idFrom )
{

}

void CDPCoreClient::UserMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID idFrom )
{
    if (!lpMsg || dwMsgSize < 2 * sizeof(DPID) + sizeof(DWORD)) return;

#ifdef __DEADLOCK__
	ADDERRORSEQ( 15, 0 );
#endif	// __DEADLOCK__

#ifdef __INFOCRITSECT_DEBUG__
	static	CThreadDesc	td( "CDPCoreClient" );
#endif	// __INFOCRITSECT_DEBUG__

	ADDERRORTICK( 1, false );

#ifdef __ALL_PROCESS_SERIALIZE041005
	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1 
#endif
#ifdef __DEADLOCK__
	ADDERRORSEQ( 15, -1 );
#endif	// __DEADLOCK__

#ifdef __EH
	DWORD dwHdr;
	try
	{
#endif	// __EH
	CAr ar( (LPBYTE)lpMsg + sizeof(DPID) + sizeof(DPID), dwMsgSize - ( sizeof(DPID) + sizeof(DPID) ) );
	GETTYPE( ar );
#ifdef __EH
	dwHdr	= dw;
#endif	// __EH

#ifdef __DEADLOCK__
	CDPCoreClient::m_dwCurrHdr	= dw;
	ADDERRORSEQ( 15, dw );
	ADDERRORSEQ( 12, dw );
#endif	// __DEADLOCK__

	void ( theClass::*pfn )( theParameters )	=	GetHandler( dw );
	
	if( pfn ) {
		( this->*( pfn ) )( ar, *(UNALIGNED LPDPID)lpMsg, *(UNALIGNED LPDPID)( (LPBYTE)lpMsg + sizeof(DPID) ), NULL_ID );
	}
	else {
		switch( dw )
		{
			case PACKETTYPE_PASSAGE:
			{
//				TRACE( "%d bytes\n", dwMsgSize );

				DWORD objid, dwtmp;
				ar >> objid >> dwtmp;

				pfn		= GetHandler( dwtmp );
				ASSERT( pfn != NULL );
				( this->*( pfn ) )( ar, *(UNALIGNED LPDPID)lpMsg, *(UNALIGNED LPDPID)( (LPBYTE)lpMsg + sizeof(DPID) ), (OBJID)objid );
				break;
			}
			case PACKETTYPE_BROADCAST:
				{
					DWORD dwtmp;
					ar >> dwtmp;

					pfn		= GetHandler( dwtmp );
					ASSERT( pfn != NULL );
					( this->*( pfn ) )( ar, *(UNALIGNED LPDPID)lpMsg, *(UNALIGNED LPDPID)( (LPBYTE)lpMsg + sizeof(DPID) ), NULL_ID );
					break;
				}
			default:
//				TRACE( "Handler not found(%08x)\n",dw );
				Error( "Handler not found(%08x)\n",dw );
				break;
		}
	}
#ifdef __EH
	}
	catch( ... )
	{
		WriteError( "%s %d, dw = %x", __FILE__, __LINE__, dwHdr );
	}
#endif	// __EH

#ifdef __DEADLOCK__
	CDPCoreClient::m_dwCurrHdr	= 0;
	ADDERRORSEQ( 15, -2 );
#endif	// __DEADLOCK__

#ifdef __ALL_PROCESS_SERIALIZE041005
	prj.m_AddRemoveLock.Leave( theLineFile );	// lock1 
#endif
#ifdef __DEADLOCK__
	ADDERRORSEQ( 15, -3 );
#endif	// __DEADLOCK__

	ADDERRORTICK( 1, true );
}

BOOL CDPCoreClient::Run( LPSTR lpszAddr, USHORT uPort, u_long uKey )
{
	if( ConnectToServer( lpszAddr, uPort ) )
	{
		MyRegister( uKey );
		return ( WaitForSingleObject( m_hWait, INFINITE ) != WAIT_TIMEOUT );
	}
	return FALSE;
}

void CDPCoreClient::MyRegister( u_long uKey )
{
	CCtrl::m_nPrjsCtrlID	= (WORD)uKey;
	BEFORESENDDUAL( ar, PACKETTYPE_MYREG, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << uKey;
#ifdef __J1121
	 ar << (DWORD)timeGetTime();
#endif	// __J1121
	SEND( ar, this, DPID_SERVERPLAYER );
}

BOOL CDPCoreClient::CheckIdStack( void )
{
	int cbUser	= g_UserMng.GetCount();
	u_long uMax		= cbUser * 128 + 10240;
	int cbStack		= prj.m_objmap.m_idStack.GetCount();
	
	if( cbStack + m_uRecharge < uMax * 5 / 10 )	// 50%
	{
		m_uRecharge		= uMax - cbStack;
		Recharge( m_uRecharge );
		return FALSE;
	}
	return ( m_uRecharge == 0 );
}

void CDPCoreClient::Recharge( u_long uBlockSize )
{
	BEFORESENDDUAL( ar, PACKETTYPE_RECHARGE_IDSTACK, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << uBlockSize;
	SEND( ar, this, DPID_SERVERPLAYER );
}


void CDPCoreClient::SendToServer( LPBYTE lpBuffer, u_long uBufSize, DPID dpidCache, DPID dpidUser )
{
	CAr ar;
	int nBufSize;
	BYTE* lpBuf;

	ar << dpidCache << dpidUser;
	ar.Write( lpBuffer, uBufSize );	// overhead

	lpBuf	= ar.GetBuffer( &nBufSize );
	Send( (LPVOID)lpBuf, nBufSize, DPID_SERVERPLAYER );
}

#ifdef __S0420
void CDPCoreClient::SendEventRealItem( u_long uIdPlayer, int nRealItemIndex, int nRealItemCount )
{
	BEFORESENDDUAL( ar, PACKETTYPE_RENEWEVNET, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << uIdPlayer << nRealItemIndex << nRealItemCount;
	PASS( ar );
}
#endif // __S0420

void CDPCoreClient::SendPartyMemberLevel( CUser* pUser )
{
	BEFORESENDDUAL( ar, PACKETTYPE_MEMBERLEVEL, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << pUser->m_idparty << pUser->m_idPlayer << pUser->GetLevel();
	PASS( ar );
}

void CDPCoreClient::SendPartyLevel( CUser* pUser, DWORD dwLevel, DWORD dwPoint )
{
	BEFORESENDDUAL( ar, PACKETTYPE_PARTYLEVEL, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << pUser->m_idparty << pUser->m_idPlayer << dwLevel << dwPoint;	
	SEND( ar, this, DPID_SERVERPLAYER );
}


void CDPCoreClient::SendAddPartyExp( u_long uPartyId, int nMonLv,DWORD flags )
{
	//극단에 속해있으면 포인트를 올려줌( core에서는 포인터만 가지고 있고 월드에서는 포인터를 이용하여~ 극단레벨을 구함)
	BEFORESENDDUAL( ar, PACKETTYPE_ADDPARTYEXP, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << uPartyId << nMonLv << flags;
	PASS( ar );
}

void CDPCoreClient::SendRemovePartyPoint( u_long uPartyId, int nRemovePoint )
{
	if( nRemovePoint != 0 )
	{
		//극단에 속해있으면 포인트를 올려줌( core에서는 포인터만 가지고 있고 월드에서는 포인터를 이용하여~ 극단레벨을 구함)
		BEFORESENDDUAL( ar, PACKETTYPE_REMOVEPARTYPOINT, DPID_UNKNOWN, DPID_UNKNOWN );
		ar << uPartyId << nRemovePoint;
		PASS( ar );
	}
}

void CDPCoreClient::SendAddPartyMemberSkill( u_long idLeader, LONG nLeaderLevel, LONG nLeaderJob, BYTE nLeaderSex, u_long idMember, LONG nMemberLevel, LONG nMemberJob, BYTE nMemberSex, DWORD dwPoint )
{
	BEFORESENDDUAL( ar, PACKETTYPE_ADDPARTYMEMBERSKILL, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << idLeader << nLeaderLevel << nLeaderJob << nLeaderSex;
	ar << idMember << nMemberLevel << nMemberJob << nMemberSex;
	ar << dwPoint;
	PASS( ar );
}

void CDPCoreClient::SendPartyMemberJob( CUser* pUser )
{
	BEFORESENDDUAL( ar, PACKETTYPE_MEMBERJOB, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << pUser->m_idparty << pUser->m_idPlayer << pUser->GetJob();
	PASS( ar );
}

void CDPCoreClient::SendFriendChangeJob( CUser* pUser )
{
	BEFORESENDDUAL( ar, PACKETTYPE_CHANGEJOB, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << pUser->m_idPlayer << pUser->GetJob();
	PASS( ar );
}

#ifdef __S1012_SHOPCOST
void CDPCoreClient::SendGameRate( FLOAT fRate, BYTE nFlag )
{
	BEFORESENDDUAL( ar, PACKETTYPE_GAMERATE, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << fRate;
	ar << nFlag;
	PASS( ar );	
}

void CDPCoreClient::SendSetMonsterRespawn( u_long uidPlayer, DWORD dwMonsterID, DWORD dwRespawnNum, DWORD dwAttackNum, DWORD dwRect, DWORD dwRespawnTime, BOOL bFlying )
{
	BEFORESENDDUAL( ar, PACKETTYPE_SETMONSTERRESPAWN, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << uidPlayer;
	ar << dwMonsterID << dwRespawnNum << dwAttackNum << dwRect << dwRespawnTime;
	ar << bFlying;
	PASS( ar );	
}
#endif // __S1012_SHOPCOST

void CDPCoreClient::SendSetItemEvent( u_long uidPlayer, int nStartYear, int nStartMonth, int nStartDay, int nStartHour, int nEndYear, int nEndMonth, int nEndDay, int nEndHour )
{
	BEFORESENDDUAL( ar, PACKETTYPE_SETITEMEVENT, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << uidPlayer;
	ar << nStartYear << nStartMonth << nStartDay << nStartHour << nEndYear << nEndMonth << nEndDay << nEndHour;
	PASS( ar );	
}

#ifdef __NEWGUILD
void CDPCoreClient::SendGuildChangeJobLevel( CUser * pUser )
{
	BEFORESENDDUAL( ar, PACKETTYPE_CHANGEGUILDJOBLEVEL, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << pUser->m_idGuild << pUser->m_idPlayer << pUser->GetJob() << pUser->GetLevel();
	PASS( ar );
}

void CDPCoreClient::SendGuildMsgControl_Bank_Item( CUser* pUser, CItemElem* pItemElem, BYTE p_Mode )
{
	BEFORESENDDUAL( ar, PACKETTYPE_GUILD_MSG_CONTROL, DPID_UNKNOWN, DPID_UNKNOWN );

	GUILD_MSG_HEADER	Header;
	Header.HeadAMain	= p_Mode;
	Header.HeadASub		= pUser->m_idGuild;
	Header.HeadBMain	= GUILD_MSG_HEADER::GUILD_BANK;
	Header.HeadBSub		= GUILD_MSG_HEADER::ITEM;
	
	g_GuildMng.m_AddRemoveLock.Enter( theLineFile );
	
	if (pUser->GetGuild())
	{
		ar.Write(&Header, sizeof(GUILD_MSG_HEADER));
		pItemElem->Serialize( ar );
	}
	
	g_GuildMng.m_AddRemoveLock.Leave( theLineFile );
	


	
	PASS( ar );
}

void CDPCoreClient::SendGuildMsgControl_Bank_Penya( CUser* pUser, DWORD p_Penya, BYTE p_Mode, BYTE cbCloak )
{
	BEFORESENDDUAL( ar, PACKETTYPE_GUILD_MSG_CONTROL, DPID_UNKNOWN, DPID_UNKNOWN );

	GUILD_MSG_HEADER	Header;
	Header.HeadAMain	= p_Mode;
	Header.HeadASub		= pUser->m_idGuild;
	Header.HeadBMain	= GUILD_MSG_HEADER::GUILD_BANK;
	Header.HeadBSub		= GUILD_MSG_HEADER::PENYA;
	
	g_GuildMng.m_AddRemoveLock.Enter( theLineFile );
	
	if (pUser->GetGuild())
	{
		ar.Write(&Header, sizeof(GUILD_MSG_HEADER));
		ar << p_Penya;
		ar << cbCloak;
	}
	
	g_GuildMng.m_AddRemoveLock.Leave( theLineFile );

	PASS( ar );
}
/*
void CDPCoreClient::SendGuildMsgControl_Bank( CUser* pUser )
{
	BEFORESENDDUAL( ar, PACKETTYPE_GUILD_MSG_CONTROL, DPID_UNKNOWN, DPID_UNKNOWN );

	GUILD_MSG_HEADER	Header;
	Header.HeadAMain	= 2;
	Header.HeadASub		= pUser->m_idGuild;
	Header.HeadBMain	= GUILD_MSG_HEADER::GUILD_BANK;
	Header.HeadBSub		= GUILD_MSG_HEADER::PENYA |	GUILD_MSG_HEADER::ITEM;

	g_GuildMng.m_AddRemoveLock.Enter( theLineFile );

	if (pUser->GetGuild())
	{
		ar.Write(&Header, sizeof(GUILD_MSG_HEADER));
		ar << pUser->GetGuild()->m_nGoldGuild;
		pUser->GetGuild()->m_GuildBank.Serialize(ar);
	}

	g_GuildMng.m_AddRemoveLock.Leave( theLineFile );
	PASS( ar );
}
//*/
#endif // __NEWGUILD


void CDPCoreClient::SendBlock( BYTE nGu, u_long uidPlayerTo, char *szNameTo, u_long uidPlayerFrom )
{
	BEFORESENDDUAL( ar, PACKETTYPE_BLOCK, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << nGu;
	ar << uidPlayerTo << uidPlayerFrom;
	ar.WriteString( szNameTo );
	PASS( ar );
	
}

/*
void CDPCoreClient::OnAddObj( CAr & ar, DPID dw, DPID dpidUser, OBJID objid )
{
}

void CDPCoreClient::OnRemoveObj( CAr & ar, DPID, DPID, OBJID objid )
{

}

void CDPCoreClient::OnControl( CAr & ar, DPID dw, DPID dpidUser, OBJID objid )
{

}

void CDPCoreClient::OnDuplicate( CAr & ar, DPID, DPID uKey, OBJID )
{
	g_WorldMng.Duplicate( (WORD)uKey );
}

void CDPCoreClient::OnUnify( CAr & ar, DPID, DPID uKey, OBJID )
{
	g_WorldMng.Unify( (WORD)uKey );
}

void CDPCoreClient::OnDamage( CAr & ar, DPID, DPID, OBJID objid )
{

}

void CDPCoreClient::OnMoverDeath( CAr & ar, DPID, DPID, OBJID objid )
{

}

void CDPCoreClient::OnChat( CAr & ar, DPID, DPID, OBJID objid )
{

}

void CDPCoreClient::OnCreateItem( CAr & ar, DPID, DPID, OBJID objid )
{

}

void CDPCoreClient::OnRemoveItem( CAr & ar, DPID, DPID, OBJID objid )
{

}

void CDPCoreClient::OnRemoveAllItem( CAr & ar, DPID, DPID, OBJID objid )
{

}

void CDPCoreClient::OnRemoveVendorItem( CAr & ar, DPID, DPID, OBJID objid )
{

}

void CDPCoreClient::OnDoEquip( CAr & ar, DPID, DPID, OBJID objid )
{

}

void CDPCoreClient::OnMoveItem( CAr & ar, DPID, DPID, OBJID objid )
{

}

void CDPCoreClient::OnSyncItem( CAr & ar, DPID, DPID, OBJID objid )
{

}

void CDPCoreClient::OnTrade( CAr & ar, DPID, DPID, OBJID objid )
{

}

void CDPCoreClient::OnTradeCancel( CAr & ar, DPID, DPID, OBJID objid )
{

}

void CDPCoreClient::OnTradeOk( CAr & ar, DPID, DPID, OBJID objid )
{

}

void CDPCoreClient::OnMeleeAttack( CAr & ar, DPID, DPID, OBJID objid )
{

}

void CDPCoreClient::OnMeleeAttack2( CAr & ar, DPID, DPID, OBJID objid )
{

}

void CDPCoreClient::OnMagicAttack( CAr & ar, DPID, DPID, OBJID objid )
{

}

void CDPCoreClient::OnRangeAttack( CAr & ar, DPID, DPID, OBJID objid )
{

}

void CDPCoreClient::OnUseSkill( CAr & ar, DPID, DPID, OBJID objid )
{
}

void CDPCoreClient::OnDoUseItem( CAr & ar, DPID, DPID, OBJID objid )
{

}

void CDPCoreClient::OnRevival( CAr & ar, DPID, DPID, OBJID objid )
{
	CUser* pUser;
//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter();	// lock

	pUser	= prj.GetUser( objid );
	if( IsValidObj( (CObj*)pUser ) )
	{
		pUser->Lock();
		pUser->m_pActMover->ClearState();
		pUser->m_nHitPoint	= pUser->GetMaxHitPoint();
		pUser->Unlock();
		g_UserMng.AddHdr( pUser, SNAPSHOTTYPE_REVIVAL );
	}

	prj.m_AddRemoveLock.Leave();	// unlock
}

void CDPCoreClient::OnRevivalLodestar( CAr & ar, DPID, DPID, OBJID objid )
{
	CUser* pUser;
//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter();	// lock

	pUser	= prj.GetUser( objid );
	if( IsValidObj( (CObj*)pUser ) )
	{
		pUser->Lock();
		pUser->m_pActMover->ClearState();

		int nRate;
		int nLevel	= pUser->GetLevel();
		if( nLevel == 1 )	nRate	= 8;
		else if( nLevel == 2 )	nRate	= 6;
		else if( nLevel <= 5 )	nRate	= 5;
		else if( nLevel <= 10 )	nRate	= 4;
		else if( nLevel <= 15 )	nRate	= 3;
		else	nRate	= 3;

		pUser->SetHitPoint( pUser->GetMaxHitPoint() * nRate / 10 );
		int nVal	= pUser->GetMaxManaPoint() * nRate / 10;
		if( pUser->GetManaPoint() < nVal )
			pUser->SetManaPoint( nVal );
		nVal	= pUser->GetMaxFatiguePoint() * nRate / 10;
		if( pUser->GetFatiguePoint() < nVal )
			pUser->SetFatiguePoint( nVal );
		pUser->Unlock();

		g_UserMng.AddHdr( pUser, SNAPSHOTTYPE_REVIVAL_TO_LODESTAR );
	}

	prj.m_AddRemoveLock.Leave();	// unlock
}

void CDPCoreClient::OnRevivalLodelight( CAr & ar, DPID, DPID, OBJID objid )
{
	CUser* pUser;
//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter();	// lock

	pUser	= prj.GetUser( objid );
	if( IsValidObj( (CObj*)pUser ) )
	{
		pUser->Lock();
		pUser->m_pActMover->ClearState();
		pUser->SetHitPoint( pUser->GetMaxHitPoint() / 5 );
		pUser->Unlock();
		g_UserMng.AddHdr( pUser, SNAPSHOTTYPE_REVIVAL_TO_LODELIGHT );
	}

	prj.m_AddRemoveLock.Leave();	// unlock
}

void CDPCoreClient::OnSetLodelight( CAr & ar, DPID, DPID, OBJID objid )
{
	CUser* pUser;
//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter();	// lock

	pUser	= prj.GetUser( objid );
	if( IsValidObj( (CObj*)pUser ) )
	{
		pUser->Lock();
		pUser->SetMarkingPos();
		pUser->Unlock();
	}

	prj.m_AddRemoveLock.Leave();	// unlock
}

void CDPCoreClient::OnSetExperience( CAr & ar, DPID, DPID, OBJID objid )
{
	CUser* pUser;
//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter();	// lock

	pUser	= prj.GetUser( objid );
	if( IsValidObj( (CObj*)pUser ) )
	{
		DWORD dwExp1, dwExp2;
		WORD wLevel;
		ar >> dwExp1 >> dwExp2 >> wLevel;

		if( pUser->SetExperience( (int)dwExp1, (int)dwExp2, (int)wLevel ) )
		{
			g_UserMng.AddSetLevel( pUser, wLevel );
		}
	}

	prj.m_AddRemoveLock.Leave();	// unlock
}

void CDPCoreClient::OnSetFxp( CAr & ar, DPID, DPID, OBJID objid )
{
	CUser* pUser;
//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter();	// lock
	
	pUser	= prj.GetUser( objid );
	if( IsValidObj( (CObj*)pUser ) )
	{
		int nFxp;
		WORD wFlightLv;
		ar >> nFxp >> wFlightLv;
		
		if( pUser->SetFxp( (int)nFxp, (int)wFlightLv ) )
		{
			g_UserMng.AddSetFlightLevel( pUser, wFlightLv );
		}
	}

	prj.m_AddRemoveLock.Leave();	// unlock
}


void CDPCoreClient::OnSetGrowthLearningPoint( CAr & ar, DPID, DPID, OBJID objid )
{
	CMover* pMover;
//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter();	// lock

	pMover	= prj.GetMover( objid );
	if( IsValidObj( (CObj*)pMover ) )
	{
		long nRemainGP, nRemainLP;
		ar >> nRemainGP >> nRemainLP;
		pMover->Lock();
		pMover->m_nRemainGP	= nRemainGP;
		pMover->m_nRemainLP	= nRemainLP;
		pMover->Unlock();
	}

	prj.m_AddRemoveLock.Leave();	// unlock
}
*/

// Handlers
void CDPCoreClient::OnLoadWorld( CAr & ar, DPID, DPID, OBJID )
{
	CServerDesc desc;
	desc.Serialize( ar );
	g_PartyMng.Serialize( ar );
#ifdef __NEWGUILD
	g_GuildMng.Serialize( ar, FALSE );
    if(ar.IsOverrun())return;
#ifdef __GUILDWAR
	g_GuildMng.m_AddRemoveLock.Enter( theLineFile );
	g_GuildWarMng.Serialize( ar );
	g_GuildMng.m_AddRemoveLock.Leave( theLineFile );
#endif	// __GUILDWAR
#endif	// __NEWGUILD
	g_Environment.Serialize( ar );

#ifdef __S0420
//	ar.Read( prj.m_aReNewEventTime, sizeof( prj.m_aReNewEventTime ) );
#endif // __S0420
	
	for( list<CJurisdiction*>::iterator i = desc.m_lspJurisdiction.begin(); i != desc.m_lspJurisdiction.end(); ++i ) {
		g_WorldMng.Add( *i );
	}
	g_WorldMng.ReadObject();
	g_MyTrace.AddLine( '\0' );

	WSASetEvent( m_hWait );
}

void CDPCoreClient::OnRecharge( CAr & ar, DPID, DPID, OBJID )
{
	OBJID idBase;
	u_long uBlockSize;
	
	ar >> idBase >> uBlockSize;
	u_long uMax		= MAX_USER * 32 + 10240;
	if( uBlockSize > uMax )
	{
		WriteLog( "OnRecharge(): BLOCK SIZE TOO BIG, %d", uBlockSize );
		uBlockSize	= uMax;
	}
	prj.m_objmap.m_idStack.PushIdBlock( idBase, uBlockSize );
	m_uRecharge	= 0;
}

/*
void CDPCoreClient::OnMoverSetDestPos( CAr & ar, DPID, DPID, OBJID objid )
{
	TRACE( "OnMoverSetDestPos()\n" );
	CMover* pMover;
//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter();	// lock

	pMover	= prj.GetMover( objid );
	if( IsValidObj( (CObj*)pMover ) )
	{
		D3DXVECTOR3 vPos;
		BYTE fForward;
#ifdef __J0520
		VECTOR v1;
		ar.Read( &v1, sizeof(VECTOR) );
		vPos.x	= (float)v1.x / 100.0f;		vPos.y	= (float)v1.y / 100.0f;		vPos.z	= (float)v1.z / 100.0f;	
		fForward	= (BOOL)v1.r;
#else	// __J0520
		ar >> vPos >> fForward;
#endif	// __J0520

		pMover->Lock();
		pMover->m_pActMover->DefaultSet();
		pMover->BehaviorActionForceSet();
		pMover->SetDestPos( vPos, fForward );
		pMover->Unlock();

#ifdef __J0520
		g_UserMng.AddSetDestPos( pMover, v1 );
#else	// __J0520
		g_UserMng.AddSetDestPos( pMover, vPos, fForward );
#endif	// __J0520
	}

	prj.m_AddRemoveLock.Leave();	// unlock
}

void CDPCoreClient::OnPlayerSetDestObj( CAr & ar, DPID, DPID, OBJID objid )
{
	CMover* pMover;
//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter();	// lock

	pMover	= prj.GetMover( objid );

	if( TRUE == IsValidObj( (CObj*)pMover ) )
	{
		TRACE( "~~~~\n" );
		OBJID objid;
		float fRange;
		ar >> objid >> fRange;
		CCtrl* pCtrl;
		pCtrl	= prj.GetCtrl( objid );
		if( IsValidObj( (CObj*)pCtrl ) )
		{
			pMover->Lock();
			pMover->m_pActMover->DefaultSet();
			pMover->BehaviorActionForceSet();
			pMover->SetDestObj( objid, fRange );
			pMover->Unlock();

			g_UserMng.AddMoverSetDestObj( pMover, objid, fRange );
		}
	}

	prj.m_AddRemoveLock.Leave();	// unlock
}

void CDPCoreClient::OnIncStatLevel( CAr & ar, DPID, DPID, OBJID objid )
{
	CUser* pUser;
//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter();	// lock

	pUser	= prj.GetUser( objid );
	if( IsValidObj( (CObj*)pUser ) )
	{
		CHAR chID;
		ar >> chID;

		long nValue;

		pUser->Lock();

		switch( chID )
		{
			case 100:	
				pUser->IncStrLevel();
				nValue	= pUser->m_nSta;
				break;
			case 101:
				pUser->IncStaLevel();
				nValue	= pUser->m_nStr;
				break;
			case 102:
				pUser->IncDexLevel();
				nValue	= pUser->m_nDex;
				break;
			case 103:
				pUser->IncIntLevel();
				nValue	= pUser->m_nInt;
				break;
				
		}
//		pUser->AddSetStatLevel( chID, nValue, pUser->m_nRemainGP );

		pUser->Unlock();
	}

	prj.m_AddRemoveLock.Leave();	// unlock
}

void CDPCoreClient::OnIncJobLevel( CAr & ar, DPID, DPID, OBJID objid )
{
	CUser* pUser;
//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter();	// lock

	pUser	= prj.GetUser( objid );
	if( IsValidObj( (CObj*)pUser ) )
	{
		CHAR chID;
		ar >> chID;

		pUser->Lock();
		pUser->IncJobLevel( chID );
//		pUser->AddSetJobLevel( chID, pUser->GetJobLevel( chID ), pUser->m_nRemainLP );
		pUser->Unlock();
	}

	prj.m_AddRemoveLock.Leave();	// unlock
}

void CDPCoreClient::OnChangeJob( CAr & ar, DPID, DPID, OBJID objid )
{
	CUser* pUser;
//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter();	// lock

	pUser	= prj.GetUser( objid );
	if( IsValidObj( ( CObj* )pUser ) )
	{
		if( FALSE == pUser->IsExpert() )
		{
			int nJob;
			ar >> nJob;

			pUser->Lock();	// lock
			if( pUser->AddChangeJob( nJob ) )
			{
//				( (CUser*)pUser )->AddSetChangeJob( nJob );
				g_UserMng.AddNearSetChangeJob( (CMover*)pUser, nJob, &pUser->m_aJobSkill[MAX_JOB_SKILL] );
			}
			pUser->Unlock();	// unlock
		}
	}

	prj.m_AddRemoveLock.Leave();	// unlock
}

void CDPCoreClient::OnSetQuest( CAr & ar, DPID, DPID, OBJID objid )
{
	CUser* pUser;
//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter();	// lock
	
	pUser	= prj.GetUser( objid );
	if( TRUE == IsValidObj( (CObj*)pUser ) )
	{
		int nQuestIdx, nState;
		ar >> nQuestIdx >> nState;
		pUser->Lock();
		pUser->SetQuest( nQuestIdx, nState );
		pUser->Unlock();
	}

	prj.m_AddRemoveLock.Leave();	// unlock
}

void CDPCoreClient::OnScriptRemoveQuest( CAr & ar, DPID, DPID, OBJID objid )
{
	CUser* pUser;
//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter();	// lock
	
	pUser	= prj.GetUser( objid );
	if( TRUE == IsValidObj( (CObj*)pUser ) )
	{
		int nQuestId;
		ar >> nQuestId;

		pUser->Lock();
		pUser->RemoveQuest( nQuestId );
		pUser->Unlock();
	}

	prj.m_AddRemoveLock.Leave();	// unlock
}
*/

void CDPCoreClient::OnModifyMode(CAr& ar, DPID, DPID userId, OBJID)
{
    GMCommand::Context context; DWORD mode; BYTE add;
    if (!GMCommand::Read(ar,context)) return;
    ar >> mode >> add;
    if (ar.IsOverrun() || ar.GetRemaining()!=0 || context.kind!=GMCommand::MODE || add>1 ||
        (mode!=DONMOVE_MODE && mode!=DONTALK_MODE)) return;
    CMclAutoLock lock(prj.m_AddRemoveLock);
    CUser* user=(CUser*)prj.GetUserByID(context.subjectId);
    if (!IsValidObj(user) || !user->GetWorld() || user->m_idPlayer!=context.subjectId ||
        user->m_dpidUser!=userId || g_UserMng.GetUser(user->m_dpidCache,userId)!=user ||
        user->m_dwAuthKey!=context.subjectAuth || user->m_commandSession!=context.subjectSession ||
        user->m_commandRevision!=context.subjectHandoff)
    { SendGMCommandResult(context,GMCommand::UNAVAILABLE); return; }
    CMclAutoLock userLock(user->m_AccessLock);
    if (add) user->m_dwMode|=mode; else user->m_dwMode&=~mode;
    g_UserMng.AddModifyMode(user);
    SendGMCommandResult(context,GMCommand::RESULT_SUCCESS,user->m_commandRevision);
}

void CDPCoreClient::OnGMRemoveBuff(CAr& ar,DPID,DPID userId,OBJID)
{
    u_long targetId; DWORD auth,handoff; __int64 session; BYTE rebuff;
    ar >> targetId >> auth >> session >> handoff >> rebuff;
    if (ar.IsOverrun() || ar.GetRemaining()!=0 || rebuff>1) return;
    CMclAutoLock lock(prj.m_AddRemoveLock);
    CUser* target=(CUser*)prj.GetUserByID(targetId);
    if (!IsValidObj(target) || !target->GetWorld() || target->m_idPlayer!=targetId ||
        target->m_dpidUser!=userId || g_UserMng.GetUser(target->m_dpidCache,userId)!=target ||
        target->m_dwAuthKey!=auth || target->m_commandSession!=session ||
        target->m_commandRevision!=handoff) return;
    if (!rebuff) { target->m_SkillState.RemoveAllSkillInfluence(); return; }
    struct GMBuffSkill { DWORD skill; int level; };
    static const GMBuffSkill buffs[] = {
        {SI_ASS_HEAL_PATIENCE,20}, {SI_ASS_CHEER_QUICKSTEP,20},
        {SI_ASS_CHEER_HASTE,20}, {SI_ASS_CHEER_CATSREFLEX,20},
        {SI_ASS_CHEER_CANNONBALL,20}, {SI_ASS_CHEER_MENTALSIGN,20},
        {SI_ASS_CHEER_HEAPUP,20}, {SI_ASS_CHEER_BEEFUP,20},
        {SI_ASS_CHEER_ACCURACY,20}, {SI_RIN_SUP_PROTECT,10},
        {SI_RIN_SUP_HOLYGUARD,10}, {SI_RIN_SUP_SPIRITUREFORTUNE,10}
    };
    for (size_t i=0;i<sizeof(buffs)/sizeof(buffs[0]);++i) {
        if (target->m_SkillState.HasSkill(0,buffs[i].skill)) continue;
        ItemProp* prop=NULL; AddSkillProp* add=NULL;
        if (!target->GetSkillProp(&prop,&add,buffs[i].skill,buffs[i].level,"GM rebuff") || !prop || !add) continue;
        target->DoApplySkill(target,prop,add);
    }
}

void CDPCoreClient::OnTrustedSummonPlayer(CAr& ar, DPID, DPID userId, OBJID)
{
    GMCommand::Context context;
    if (!GMCommand::Read(ar,context) || ar.GetRemaining()!=0 ||
        (context.kind!=GMCommand::SUMMON && context.kind!=GMCommand::TELEPORT)) return;
    CMclAutoLock lock(prj.m_AddRemoveLock);
    BOOL selfMove=context.kind==GMCommand::TELEPORT;
    u_long id=selfMove?context.operatorId:context.subjectId;
    DWORD auth=selfMove?context.operatorAuth:context.subjectAuth;
    __int64 session=selfMove?context.operatorSession:context.subjectSession;
    DWORD handoff=selfMove?context.operatorHandoff:context.subjectHandoff;
    CUser* user=(CUser*)prj.GetUserByID(id);
    if (!IsValidObj(user) || !user->GetWorld() || user->m_idPlayer!=id ||
        user->m_dpidUser!=userId || g_UserMng.GetUser(user->m_dpidCache,userId)!=user ||
        user->m_dwAuthKey!=auth || user->m_commandSession!=session || user->m_commandRevision!=handoff)
    {
        SendGMCommandResult(context,GMCommand::UNAVAILABLE);
        return;
    }
    user->QueueGMCommandMove(context);
}

void CDPCoreClient::OnTrustedTeleportPlayer(CAr& ar, DPID, DPID userId, OBJID)
{
    u_long operatorId,recipientId; DWORD authKey,recipientRevision; __int64 recipientSession,token,session;
    ar >> operatorId >> recipientId >> authKey >> recipientSession >> recipientRevision >> token >> session;
    if (ar.IsOverrun() || ar.GetRemaining()!=0 || token<=0 || session<=0) return;
    CMclAutoLock lock(prj.m_AddRemoveLock);
    CUser* target=(CUser*)prj.GetUserByID(recipientId);
    BYTE status=GMCommand::RESULT_SUCCESS;
    if (!IsValidObj(target) || !target->GetWorld() || target->m_idPlayer!=recipientId ||
        target->m_dpidUser!=userId || g_UserMng.GetUser(target->m_dpidCache,userId)!=target ||
        target->m_dwAuthKey!=authKey || target->m_commandSession!=recipientSession ||
        target->m_commandRevision!=recipientRevision) status=GMCommand::UNAVAILABLE;
    BEFORESENDDUAL(out,PACKETTYPE_TELEPORT_RESPONSE,DPID_UNKNOWN,DPID_UNKNOWN);
    out << operatorId << recipientId << token << session << status;
    DWORD world=status==GMCommand::RESULT_SUCCESS?target->GetWorld()->GetID():0;
    D3DXVECTOR3 pos=status==GMCommand::RESULT_SUCCESS?target->GetPos():D3DXVECTOR3(0,0,0);
    out << world << pos;
#ifdef __MSVR
    out << g_uIdofMulti;
#endif
    SEND(out,this,DPID_SERVERPLAYER);
}


/*
void CDPCoreClient::OnOpenShopWnd( CAr & ar, DPID, DPID, OBJID objid )
{
	CUser* pUser;
//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter( theLineFile );	// lock
	
	pUser	= prj.GetUser( objid );
	if( IsValidObj( (CObj*)pUser ) )
	{
		OBJID objid;
		ar >> objid;
		
		CMover* pVendor		= prj.GetMover( objid );
		if( IsValidObj( (CObj*)pVendor ) && NULL == pUser->m_pVendor )
			pUser->m_pVendor	= pVendor;
	}

	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock
}

void CDPCoreClient::OnCloseShopWnd( CAr & ar, DPID, DPID, OBJID objid )
{
	CUser* pUser;
//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter();	// lock
	
	pUser	= prj.GetUser( objid );
	if( IsValidObj( (CObj*)pUser ) )
		pUser->m_pVendor	= NULL;

	prj.m_AddRemoveLock.Leave();	// unlock
}

void CDPCoreClient::OnPlayerMoved( CAr & ar, DPID, DPID, OBJID objid )
{
}

void CDPCoreClient::OnPlayerBehavior( CAr & ar, DPID, DPID, OBJID objid )
{
	TRACE( "OnPlayerBehavior()\n" );
	CUser* pUser;
//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter();	// lock
	
	pUser	= prj.GetUser( objid );

	if( TRUE == IsValidObj( (CObj*)pUser ) ) {
		D3DXVECTOR3 v, vd;
		float f;
		DWORD dwState, dwStateFlag, dwMotion	= 0;
		int nMotionEx	= 0, nLoop;
		DWORD dwMotionOption;
		__int64 nTickCount;

#ifdef __J0520
		VECTOR v1, v2;
		FVPACK fvp;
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
		ar >> nLoop >> dwMotionOption;
		ar >> nTickCount;
#else	// __J0520
		ar >> v >> vd >> f;
		ar >> dwState >> dwStateFlag;
		ar >> dwMotion >> nMotionEx;
		ar >> nLoop >> dwMotionOption;
		ar >> nTickCount;
#endif	// __J0520

		int delay	= (int)( (float)g_TickCount.GetOffset( nTickCount ) / 66.6667f );

		TRACE( "d = %d\n", delay );

		pUser->Lock();

//		if( delay >= MAX_CORR_SIZE_45 ) {
			if( !pUser->IsEmptyDest() && pUser->m_CorrAction.fValid == FALSE ) {
//				D3DXVECTOR3 vTmp	= pUser->GetDestPos();
				pUser->ActionForceSet( v, vd, f, dwState, dwStateFlag, dwMotion, nMotionEx, nLoop, dwMotionOption );
//				pUser->SetDestPos( vTmp );
			}
			else {
				pUser->ActionForceSet( v, vd, f, dwState, dwStateFlag, dwMotion, nMotionEx, nLoop, dwMotionOption );
			}
#if 0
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
#endif	// 0
		pUser->Unlock();
		// 4
#ifdef __J0520
		g_UserMng.AddMoverBehavior
			( pUser, v1, v2, f, dwState, dwStateFlag, dwMotion,  nMotionEx, nLoop, dwMotionOption, nTickCount );
#else	// __J0520
		g_UserMng.AddMoverBehavior
			( pUser, v, vd, f, dwState, dwStateFlag, dwMotion,  nMotionEx, nLoop, dwMotionOption, nTickCount );
#endif	// __J0520
	}

	prj.m_AddRemoveLock.Leave();	// unlock
}

void CDPCoreClient::OnPlayerMoved2( CAr & ar, DPID, DPID, OBJID objid )
{
	TRACE( "OnPlayerMoved2\n" );
	CUser* pUser;
//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter();	// lock
	
	pUser	= prj.GetUser( objid );

	if( TRUE == IsValidObj( (CObj*)pUser ) ) {
		D3DXVECTOR3 v, vd;
		float f, fAngleX, fAccPower, fTurnAngle;
		DWORD dwState, dwStateFlag, dwMotion	= 0;
		int nMotionEx	= 0, nLoop;
		DWORD dwMotionOption;
		__int64 nTickCount;
		BYTE nFrame;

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
		ar >> nLoop >> dwMotionOption;
		ar >> nTickCount;
#else	// __J0520
		ar >> v >> vd >> f >> fAngleX >> fAccPower >> fTurnAngle;
		ar >> dwState >> dwStateFlag;
		ar >> dwMotion >> nMotionEx;
		ar >> nLoop >> dwMotionOption;
		ar >> nTickCount;
#endif	// __J0520
		ar >> nFrame;

		pUser->Lock();
		// 1
		// 2
		// 3
//		pUser->ActionForceSet2( v, vd, f, fAngleX, fAccPower, fTurnAngle, dwState, dwStateFlag, dwMotion, nMotionEx, nLoop, dwMotionOption );
		if( false ) {	// if( nTickCount < 0 )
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
			pUser->SetDestPos( v );
		}

		pUser->Unlock();
		// 4
#ifdef __J0520
		g_UserMng.AddMoverMoved2
			( pUser, v1, v2, fvp, dwState, dwStateFlag, dwMotion,  nMotionEx, nLoop, dwMotionOption, nTickCount );
#else	// __J0520
		g_UserMng.AddMoverMoved2
			( pUser, v, vd, f, fAngleX, fAccPower, fTurnAngle, dwState, dwStateFlag, dwMotion,  nMotionEx, nLoop, dwMotionOption, nTickCount );
#endif	// __J0520
	}

	prj.m_AddRemoveLock.Leave();	// unlock
}

void CDPCoreClient::OnPlayerBehavior2( CAr & ar, DPID, DPID, OBJID objid )
{
	CUser* pUser;
//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter();	// lock
	
	pUser	= prj.GetUser( objid );

	if( TRUE == IsValidObj( (CObj*)pUser ) ) {
		D3DXVECTOR3 v, vd;
		float f, fAngleX, fAccPower, fTurnAngle;
		DWORD dwState, dwStateFlag, dwMotion	= 0;
		int nMotionEx	= 0, nLoop;
		DWORD dwMotionOption;
		__int64 nTickCount;

		ar >> v >> vd >> f >> fAngleX >> fAccPower >> fTurnAngle;
		ar >> dwState >> dwStateFlag;
		ar >> dwMotion >> nMotionEx;
		ar >> nLoop >> dwMotionOption;
		ar >> nTickCount;

		pUser->Lock();
		// 1
		// 2
		// 3
		pUser->ActionForceSet2( v, vd, f, fAngleX, fAccPower, fTurnAngle, dwState, dwStateFlag, dwMotion, nMotionEx, nLoop, dwMotionOption );
#if 0
		if( dwStateFlag & OBJSTAF_FLY ) {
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
			pUser->SetDestPos( v );
		}
		else {
			pUser->ActionForceSet2( v, vd, f, fAngleX, fAccPower, fTurnAngle, dwState, dwStateFlag, dwMotion, nMotionEx, nLoop, dwMotionOption );
		}
#endif	// 0
		pUser->Unlock();
		// 4
		g_UserMng.AddMoverBehavior2
			( pUser, v, vd, f, fAngleX, fAccPower, fTurnAngle, dwState, dwStateFlag, dwMotion,  nMotionEx, nLoop, dwMotionOption, nTickCount );
	}

	prj.m_AddRemoveLock.Leave();	// unlock
}

#ifdef __J0703
void CDPCoreClient::OnPlayerCorr( CAr & ar, DPID, DPID, OBJID objid )
{
	TRACE( "OnPlayerCorr()\n" );
	CUser* pUser;
//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter();	// lock
	
	pUser	= prj.GetUser( objid );

	if( TRUE == IsValidObj( (CObj*)pUser ) ) {
		D3DXVECTOR3 v, vd;
		float f;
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

		pUser->Lock();
		// 1
		// 2
		// 3
		pUser->ClearDest();
		pUser->ClearDestAngle();
		memset( &pUser->m_CorrAction, 0, sizeof(CORR_ACTION) );

		pUser->ActionForceSet( v, vd, f, dwState, dwStateFlag, dwMotion, nMotionEx, nLoop, dwMotionOption );

		pUser->Unlock();
		// 4
#ifdef __J0520
		g_UserMng.AddMoverCorr
			( pUser, v1, v2, f, dwState, dwStateFlag, dwMotion,  nMotionEx, nLoop, dwMotionOption, nTickCount );
#else	// __J0520
		g_UserMng.AddMoverCorr
			( pUser, v, vd, f, dwState, dwStateFlag, dwMotion,  nMotionEx, nLoop, dwMotionOption, nTickCount );
#endif	// __J0520
	}

	prj.m_AddRemoveLock.Leave();	// unlock
}

void CDPCoreClient::OnPlayerCorr2( CAr & ar, DPID, DPID, OBJID objid )
{
	TRACE( "OnPlayerCorr2()\n" );
	CUser* pUser;
//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter();	// lock
	
	pUser	= prj.GetUser( objid );

	if( TRUE == IsValidObj( (CObj*)pUser ) ) {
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

		pUser->Lock();
		// 1
		// 2
		// 3
		pUser->ClearDest();
		pUser->ClearDestAngle();
		memset( &pUser->m_CorrAction, 0, sizeof(CORR_ACTION) );

		pUser->ActionForceSet2( v, vd, f, fAngleX, fAccPower, fTurnAngle, dwState, dwStateFlag, dwMotion, nMotionEx, nLoop, dwMotionOption );

		pUser->Unlock();
		// 4
#ifdef __J0520
		g_UserMng.AddMoverCorr2
			( pUser, v1, v2, fvp, dwState, dwStateFlag, dwMotion,  nMotionEx, nLoop, dwMotionOption, nTickCount );
#else	// __J0520
		g_UserMng.AddMoverCorr2
			( pUser, v, vd, f, fAngleX, fAccPower, fTurnAngle, dwState, dwStateFlag, dwMotion,  nMotionEx, nLoop, dwMotionOption, nTickCount );
#endif	// __J0520
	}

	prj.m_AddRemoveLock.Leave();	// unlock
}
#endif	// __J0703

void CDPCoreClient::OnSkillTaskBar( CAr & ar, DPID, DPID, OBJID objid )
{
}

void CDPCoreClient::OnAddAppletTaskBar( CAr & ar, DPID, DPID, OBJID objid )
{
}

void CDPCoreClient::OnRemoveAppletTaskBar( CAr & ar, DPID, DPID, OBJID objid )
{
}

void CDPCoreClient::OnAddItemTaskBar( CAr & ar, DPID, DPID, OBJID objid )
{
}

void CDPCoreClient::OnRemoveItemTaskBar( CAr & ar, DPID, DPID, OBJID objid )
{
}

void CDPCoreClient::OnSnapshot( CAr & ar, DPID, DPID, OBJID objid )
{
	BYTE c, nHdr;
//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter();	// lock

	CUser* pUser	= prj.GetUser( objid );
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
	}

	prj.m_AddRemoveLock.Leave();	// unlock
}

void CDPCoreClient::OnPlayerPos( CAr & ar, CUser* pUser )
{
	D3DXVECTOR3 vPos, vDelta;
	
	if( IsValidObj( (CObj*)pUser ) )
	{
		ar >> vPos >> vDelta;
		pUser->Lock();
		pUser->SetPos( vPos );
		pUser->m_pActMover->m_vDelta	= vDelta;
		pUser->Unlock();
	}
}

void CDPCoreClient::OnPlayerDestPos( CAr & ar, CUser* pUser )
{
	TRACE( "OnPlayerDestPos()\n" );
	D3DXVECTOR3 vPos;
	BYTE fForward;
#ifdef __J0520
	VECTOR v1;
	ar.Read( &v1, sizeof(VECTOR) );
	vPos.x	= (float)v1.x / 100.0f;		vPos.y	= (float)v1.y / 100.0f;		vPos.z	= (float)v1.z / 100.0f;	
	fForward	= (BOOL)v1.r;
#else	// __J0520
	ar >> vPos >> fForward;
#endif	// __J0520

	pUser->Lock( theLineFile );
	pUser->m_pActMover->DefaultSet();
	pUser->BehaviorActionForceSet();
	pUser->SetDestPos( vPos, fForward );
	pUser->Unlock( theLineFile );

#ifdef __J0520
	g_UserMng.AddSetDestPos( pUser, v1 );
#else	// __J0520
	g_UserMng.AddSetDestPos( pUser, vPos, fForward );
#endif	// __J0520
}
*/

void CDPCoreClient::SendAddOperatorID( u_long uPlayerId )
{
	BEFORESENDDUAL( ar, PACKETTYPE_ADD_OPERATORID, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << uPlayerId;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPCoreClient::SendMessengerPresence( CUser* pUser, DWORD state )
{
	if( !IsValidObj( pUser ) || !pUser->m_idPlayer || pUser->m_commandSession <= 0 || !pUser->m_commandRevision ) return;
	BEFORESENDDUAL( ar, PACKETTYPE_MESSENGER_PRESENCE, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << pUser->m_idPlayer << state << pUser->m_nLevel << pUser->m_nJob
       << pUser->m_dwAuthKey << pUser->m_commandSession << pUser->m_commandRevision;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPCoreClient::SendMessengerTyping( u_long idFrom, u_long idTo, BYTE active )
{
    CMclAutoLock lock( prj.m_AddRemoveLock );
    CUser* actor = (CUser*)prj.GetUserByID( idFrom );
    if( !IsValidObj( actor ) || actor->m_commandSession <= 0 || !actor->m_commandRevision ) return;
    BEFORESENDDUAL( ar, PACKETTYPE_MESSENGER_TYPING, DPID_UNKNOWN, DPID_UNKNOWN );
    ar << idFrom << idTo << active << actor->m_dwAuthKey << actor->m_commandSession << actor->m_commandRevision;
    SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPCoreClient::SendWhisper( u_long idFrom, u_long idTo, const CHAR* lpString )
{
    CMclAutoLock lock( prj.m_AddRemoveLock );
    CUser* actor = (CUser*)prj.GetUserByID( idFrom );
    if( !IsValidObj( actor ) || !lpString || !*lpString || actor->m_commandSession <= 0 || !actor->m_commandRevision ) return;
    BEFORESENDDUAL( ar, PACKETTYPE_WHISPER, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << idFrom << idTo << actor->m_dwAuthKey << actor->m_commandSession << actor->m_commandRevision;
	ar.WriteString( lpString );
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPCoreClient::SendSay( u_long idFrom, u_long idTo, const CHAR* lpString )
{
    CMclAutoLock lock( prj.m_AddRemoveLock );
    CUser* actor = (CUser*)prj.GetUserByID( idFrom );
    if( !IsValidObj( actor ) || !lpString || !*lpString || actor->m_commandSession <= 0 || !actor->m_commandRevision ) return;
    BEFORESENDDUAL( ar, PACKETTYPE_SAY, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << idFrom << idTo << actor->m_dwAuthKey << actor->m_commandSession << actor->m_commandRevision;
	ar.WriteString( lpString );
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPCoreClient::SendModifyMode(DWORD dwMode,BYTE fAdd,u_long idFrom,u_long idTo)
{
    CMclAutoLock lock(prj.m_AddRemoveLock);
    CUser* actor=(CUser*)prj.GetUserByID(idFrom);
    if (!IsValidObj(actor)) return;
    if (actor->m_dwAuthorization<AUTH_GAMEMASTER)
    { actor->AddText("ERROR GM command: insufficient authority."); return; }
    if (actor->m_commandSession<=0 || !actor->m_commandRevision)
    { actor->NotifyGMCommandResult(GMCommand::MODE,GMCommand::UNAVAILABLE,idTo); return; }
    if ((dwMode!=DONMOVE_MODE && dwMode!=DONTALK_MODE) || fAdd>1) return;
    BEFORESENDDUAL(out,PACKETTYPE_MODIFYMODE,DPID_UNKNOWN,DPID_UNKNOWN);
    out << dwMode << fAdd << idFrom << idTo << actor->m_dwAuthKey
        << actor->m_commandSession << actor->m_commandRevision;
    SEND(out,this,DPID_SERVERPLAYER);
}

void CDPCoreClient::SendShout( CUser* pUser, const CHAR* lpString )
{
	CWorld* pWorld;
	if( !( pWorld = pUser->GetWorld() ) )
		return;
	BEFORESENDDUAL( ar, PACKETTYPE_SHOUT, DPID_UNKNOWN, DPID_UNKNOWN );
#ifdef __YDIALOGBOX_COLOR0309
	ar << GETID( pUser );
#endif // __YDIALOGBOX_COLOR0309
	ar << pUser->m_idPlayer;
#ifdef __MSVR
	ar << g_uIdofMulti;
#endif	// __MSVR
	ar << pWorld->GetID();
	ar << pUser->GetPos();
	ar.WriteString( lpString );
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPCoreClient::SendPartyChat( CUser* pUser, const CHAR* lpString )
{
	BEFORESENDDUAL( ar, PACKETTYPE_PARTYCHAT, DPID_UNKNOWN, DPID_UNKNOWN );
#ifdef __YDIALOGBOX_COLOR0309
	ar << GETID( pUser );
#endif // __YDIALOGBOX_COLOR0309
	ar << pUser->m_idPlayer;
	ar.WriteString( lpString );
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPCoreClient::SendUserPartySkill( u_long uidPlayer, int nMode, DWORD dwSkillTime, int nRemovePoint,BOOL stack )
{
    CUser* actor=g_UserMng.GetUserByPlayerID(uidPlayer);
    if(!IsValidObj(actor)||!actor->m_idparty||actor->m_commandSession<=0||!actor->m_commandRevision)return;
    BEFORESENDDUAL( ar, PACKETTYPE_PARTYSKILLUSE, DPID_UNKNOWN, DPID_UNKNOWN );
    ar << uidPlayer << nMode << dwSkillTime << nRemovePoint << stack
       << actor->m_idparty << actor->m_dwAuthKey << actor->m_commandSession << actor->m_commandRevision;
    SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPCoreClient::SendGMSay( u_long idPlayer, DWORD dwWorldID, const CHAR* lpString )
{
	BEFORESENDDUAL( ar, PACKETTYPE_GMSAY, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << idPlayer;
	ar << dwWorldID;
	ar.WriteString( lpString );
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPCoreClient::SendPlayMusic( DWORD dwWorldID, u_long idmusic )
{
	BEFORESENDDUAL( ar, PACKETTYPE_PLAYMUSIC, DPID_UNKNOWN, DPID_UNKNOWN );
#ifdef __MSVR
	ar << g_uIdofMulti;
#endif	// __MSVR
	ar << dwWorldID;
	ar << idmusic;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPCoreClient::SendPlaySound( DWORD dwWorldID, u_long idsound )
{
	BEFORESENDDUAL( ar, PACKETTYPE_PLAYSOUND, DPID_UNKNOWN, DPID_UNKNOWN );
#ifdef __MSVR
	ar << g_uIdofMulti;
#endif	// __MSVR
	ar << dwWorldID;
	ar << idsound;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPCoreClient::SendGMRemoveBuff(CUser* actor,u_long targetId,BOOL rebuff)
{
    if (!IsValidObj(actor) || actor->m_dwAuthorization<AUTH_GAMEMASTER ||
        actor->m_commandSession<=0 || !actor->m_commandRevision) return;
    BEFORESENDDUAL(out,PACKETTYPE_GM_REMOVE_BUFF,DPID_UNKNOWN,DPID_UNKNOWN);
    out << actor->m_idPlayer << targetId << actor->m_dwAuthKey
        << actor->m_commandSession << actor->m_commandRevision << (BYTE)(rebuff?1:0);
    SEND(out,this,DPID_SERVERPLAYER);
}

void CDPCoreClient::SendBatchSummon(CUser* actor,int level,int job)
{
    if (!IsValidObj(actor) || actor->m_dwAuthorization<AUTH_GAMEMASTER ||
        !actor->GetWorld() || actor->m_commandSession<=0 || !actor->m_commandRevision) return;
    BEFORESENDDUAL(out,PACKETTYPE_GM_BATCH_SUMMON,DPID_UNKNOWN,DPID_UNKNOWN);
    out << actor->m_idPlayer << level << job << actor->GetWorld()->GetID() << actor->GetPos();
#ifdef __MSVR
    out << g_uIdofMulti;
#else
    out << (u_long)0;
#endif
    out << actor->m_dwAuthKey << actor->m_commandSession << actor->m_commandRevision;
    SEND(out,this,DPID_SERVERPLAYER);
}

void CDPCoreClient::SendSummonPlayer( u_long idOperator, DWORD dwWorldID, const D3DXVECTOR3 & vPos, u_long idPlayer )
{
    CMclAutoLock lock(prj.m_AddRemoveLock);
    CUser* actor=(CUser*)prj.GetUserByID(idOperator);
    if (!IsValidObj(actor)) return;
    if (actor->m_dwAuthorization<AUTH_GAMEMASTER)
    { actor->AddText("ERROR GM command: insufficient authority."); return; }
    if (actor->m_commandSession<=0 || !actor->m_commandRevision)
    { actor->NotifyGMCommandResult(GMCommand::SUMMON,GMCommand::UNAVAILABLE,idPlayer); return; }
	BEFORESENDDUAL( ar, PACKETTYPE_SUMMONPLAYER, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << idOperator;
#ifdef __MSVR
	ar << g_uIdofMulti;
#endif	// __MSVR
	ar << dwWorldID;
	ar << vPos << idPlayer << actor->m_dwAuthKey << actor->m_commandSession << actor->m_commandRevision;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPCoreClient::SendTeleportPlayer( u_long idOperator, u_long idPlayer )
{
    CMclAutoLock lock(prj.m_AddRemoveLock);
    CUser* actor=(CUser*)prj.GetUserByID(idOperator);
    if (!IsValidObj(actor)) return;
    if (actor->m_dwAuthorization<AUTH_GAMEMASTER)
    { actor->AddText("ERROR GM command: insufficient authority."); return; }
    if (actor->m_commandSession<=0 || !actor->m_commandRevision)
    { actor->NotifyGMCommandResult(GMCommand::TELEPORT,GMCommand::UNAVAILABLE,idPlayer); return; }
	BEFORESENDDUAL( ar, PACKETTYPE_TELEPORTPLAYER, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << idOperator << idPlayer << actor->m_dwAuthKey << actor->m_commandSession << actor->m_commandRevision;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPCoreClient::SendKillPlayer(u_long idOperator,u_long idPlayer)
{
    CMclAutoLock lock(prj.m_AddRemoveLock);
    CUser* actor=(CUser*)prj.GetUserByID(idOperator);
    if (!IsValidObj(actor)) return;
    if (actor->m_dwAuthorization<AUTH_GAMEMASTER)
    { actor->AddText("ERROR GM command: insufficient authority."); return; }
    if (actor->m_commandSession<=0 || !actor->m_commandRevision)
    { actor->NotifyGMCommandResult(GMCommand::KICK,GMCommand::UNAVAILABLE,idPlayer); return; }
    BEFORESENDDUAL(out,PACKETTYPE_KILLPLAYER,DPID_UNKNOWN,DPID_UNKNOWN);
    out << idOperator << idPlayer << actor->m_dwAuthKey << actor->m_commandSession << actor->m_commandRevision;
    SEND(out,this,DPID_SERVERPLAYER);
}

void CDPCoreClient::SendGetPlayerAddr(u_long idOperator,u_long idPlayer)
{
    CMclAutoLock lock(prj.m_AddRemoveLock);
    CUser* actor=(CUser*)prj.GetUserByID(idOperator);
    if (!IsValidObj(actor)) return;
    if (actor->m_dwAuthorization<AUTH_OPERATOR)
    { actor->AddText("ERROR GM command: insufficient authority."); return; }
    if (actor->m_commandSession<=0 || !actor->m_commandRevision)
    { actor->AddText("ERROR GM query: player session is not ready."); return; }
    BEFORESENDDUAL(out,PACKETTYPE_GETPLAYERADDR,DPID_UNKNOWN,DPID_UNKNOWN);
    out << idOperator << idPlayer << actor->m_dwAuthKey << actor->m_commandSession << actor->m_commandRevision;
    SEND(out,this,DPID_SERVERPLAYER);
}

void CDPCoreClient::SendGetPlayerCount(u_long idOperator)
{
    CMclAutoLock lock(prj.m_AddRemoveLock);
    CUser* actor=(CUser*)prj.GetUserByID(idOperator);
    if (!IsValidObj(actor)) return;
    if (actor->m_dwAuthorization<AUTH_GAMEMASTER)
    { actor->AddText("ERROR GM command: insufficient authority."); return; }
    if (actor->m_commandSession<=0 || !actor->m_commandRevision)
    { actor->AddText("ERROR GM query: player session is not ready."); return; }
    BEFORESENDDUAL(out,PACKETTYPE_GETPLAYERCOUNT,DPID_UNKNOWN,DPID_UNKNOWN);
    out << idOperator << actor->m_dwAuthKey << actor->m_commandSession << actor->m_commandRevision;
    SEND(out,this,DPID_SERVERPLAYER);
}

void CDPCoreClient::SendGetCorePlayer(u_long idOperator)
{
    CMclAutoLock lock(prj.m_AddRemoveLock);
    CUser* actor=(CUser*)prj.GetUserByID(idOperator);
    if (!IsValidObj(actor)) return;
    if (actor->m_dwAuthorization<AUTH_ADMINISTRATOR)
    { actor->AddText("ERROR GM command: insufficient authority."); return; }
    if (actor->m_commandSession<=0 || !actor->m_commandRevision)
    { actor->AddText("ERROR GM query: player session is not ready."); return; }
    BEFORESENDDUAL(out,PACKETTYPE_GETCOREPLAYER,DPID_UNKNOWN,DPID_UNKNOWN);
    out << idOperator << actor->m_dwAuthKey << actor->m_commandSession << actor->m_commandRevision;
    SEND(out,this,DPID_SERVERPLAYER);
}

void CDPCoreClient::SendSystem( const CHAR* lpString )
{
	BEFORESENDDUAL( ar, PACKETTYPE_SYSTEM, DPID_UNKNOWN, DPID_UNKNOWN );
	ar.WriteString( lpString );
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPCoreClient::SendWeatherOverrideV1(int action)
{
    BEFORESENDDUAL(ar,PACKETTYPE_WEATHER_OVERRIDE_V1,DPID_UNKNOWN,DPID_UNKNOWN);
    ar << action;
    SEND(ar,this,DPID_SERVERPLAYER);
}
void CDPCoreClient::SendFallSnow( )
{
	BEFORESENDDUAL( ar, PACKETTYPE_FALLSNOW, DPID_UNKNOWN, DPID_UNKNOWN );
	SEND( ar, this, DPID_SERVERPLAYER );
}
void CDPCoreClient::SendFallRain( )
{
	BEFORESENDDUAL( ar, PACKETTYPE_FALLRAIN, DPID_UNKNOWN, DPID_UNKNOWN );
	SEND( ar, this, DPID_SERVERPLAYER );
}
void CDPCoreClient::SendStopSnow( )
{
	BEFORESENDDUAL( ar, PACKETTYPE_STOPSNOW, DPID_UNKNOWN, DPID_UNKNOWN );
	SEND( ar, this, DPID_SERVERPLAYER );
}
void CDPCoreClient::SendStopRain( )
{
	BEFORESENDDUAL( ar, PACKETTYPE_STOPRAIN, DPID_UNKNOWN, DPID_UNKNOWN );
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPCoreClient::OnShout( CAr & ar, DPID, DPID, OBJID )
{
static	\
CHAR	lpString[260];
	DWORD dwWorldID;
	u_long idPlayer;

#ifdef __YDIALOGBOX_COLOR0309
	OBJID objid;
	ar >> objid;
#endif // __YDIALOGBOX_COLOR0309
	
	ar >> idPlayer;
	ar >> dwWorldID;
	D3DXVECTOR3 vPos;
	ar >> vPos;
	ar.ReadString( lpString );

	CWorld* pWorld	= g_WorldMng.GetWorld( dwWorldID );
	LPCSTR lpszPlayer	= prj.GetPlayerString( idPlayer );

	if( lpszPlayer )
	{
		CAr arBlock;
		arBlock << NULL_ID << SNAPSHOTTYPE_SHOUT;
#ifdef __YDIALOGBOX_COLOR0309
		arBlock << objid;
#endif // __YDIALOGBOX_COLOR0309
		arBlock.WriteString( lpszPlayer );
		arBlock.WriteString( lpString );
		GETBLOCK( arBlock, lpBlock, uBlockSize );

		g_UserMng.AddBlock( pWorld, vPos, 0xff, lpBlock, uBlockSize );
	}
}

void CDPCoreClient::OnPlayMusic( CAr & ar, DPID, DPID, OBJID )
{
	DWORD dwWorldID;
	u_long idmusic;

	ar >> idmusic;
	ar >> dwWorldID;

	CWorld* pWorld	= g_WorldMng.GetWorld( dwWorldID );

	CAr arBlock;
	arBlock << NULL_ID << SNAPSHOTTYPE_PLAYMUSIC << idmusic;
	GETBLOCK( arBlock, lpBlock, uBlockSize );
	g_UserMng.AddBlock( lpBlock, uBlockSize, pWorld );
}

void CDPCoreClient::OnPlaySound( CAr & ar, DPID, DPID, OBJID )
{
	DWORD dwWorldID;
	u_long idsound;

	ar >> idsound;
	ar >> dwWorldID;

	CWorld* pWorld	= g_WorldMng.GetWorld( dwWorldID );
	CAr arBlock;
	arBlock << NULL_ID << SNAPSHOTTYPE_PLAYSOUND;
	arBlock << (BYTE)0;
	arBlock << idsound;
	GETBLOCK( arBlock, lpBlock, uBlockSize );
	g_UserMng.AddBlock( lpBlock, uBlockSize, pWorld );
}

void CDPCoreClient::OnErrorParty( CAr & ar, DPID, DPID, OBJID )
{
	DWORD dw;
	u_long uLeader;
	ar >> dw;
	ar >> uLeader;

//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1

	CUser* pUser	= (CUser*)prj.GetUserByID( uLeader );
	if( IsValidObj( (CObj*)pUser ) )
		pUser->AddSendErrorParty( dw );		

	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
}

void CDPCoreClient::OnAddPartyMember( CAr & ar, DPID, DPID, OBJID )
{
	u_long	idParty, idLeader, idMember;
	LONG nLeaderLevel, nMemberLevel, nLeaderJob, nMemberJob;
	BYTE nLeaderSex, nMemberSex;
	
	ar >> idParty;
	ar >> idLeader >> nLeaderLevel >> nLeaderJob >> nLeaderSex;
	ar >> idMember >> nMemberLevel >> nMemberJob >> nMemberSex;
	
	CParty* pParty;
//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
//	CMclAutoLock	Lock2( g_PartyMng.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1
	g_PartyMng.m_AddRemoveLock.Enter( theLineFile );	// lock2

	pParty	= g_PartyMng.GetParty( idParty );
	if( pParty )
	{
		if( TRUE == pParty->NewMember( idMember, nMemberLevel, nMemberJob, nMemberSex, (char*)prj.GetPlayerString( idMember ) ) )
		{
			if( pParty->m_nKindTroup == 1 )
			{
				ItemProp* pItemProp		= prj.GetPartySkill( ST_SCOUT );
				if( pItemProp )
					pParty->m_nPoint	-= pItemProp->dwExp;
			}
			CUser* pMember	= NULL;
			int i = 0;
for( i = 0; i < pParty->m_nSizeofMember; i++ )
			{
				pMember		= (CUser*)prj.GetUserByID( pParty->m_aMember[i].m_uPlayerId );
				if( IsValidObj( (CObj*)pMember ) )
					pMember->AddPartyMember( pParty, idMember );
			}
			if( IsValidObj( (CObj*)pMember ) )
				SetPartyAndPublishVoice(pMember,idParty);
		}
		else
		{
			// error
		}
	}
	else
	{
		if( idParty == g_PartyMng.NewParty( idLeader, nLeaderLevel, nLeaderJob, nLeaderSex, (char*)prj.GetPlayerString( idLeader ), idMember, nMemberLevel, nMemberJob, nMemberSex, (char*)prj.GetPlayerString( idMember ), idParty ) )
		{
			pParty	= g_PartyMng.GetParty( idParty );
			if( pParty )
			{
				CUser* pMember;
				int i = 0;
for( i = 0; i < pParty->m_nSizeofMember; i++ )
				{
					pMember	= g_UserMng.GetUserByPlayerID( pParty->m_aMember[i].m_uPlayerId );
					if( IsValidObj( (CObj*)pMember ) )
					{
						SetPartyAndPublishVoice(pMember,idParty);
						pMember->AddPartyMember( pParty, idMember );
					}
				}
			}
			else
			{
				// error
			}
		}
		else
		{
			// error
		}
	}

	g_PartyMng.m_AddRemoveLock.Leave( theLineFile );		// unlock2
	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
}

void CDPCoreClient::OnRemovePartyMember( CAr & ar, DPID, DPID, OBJID )
{
	u_long idParty, idLeader, idMember;
	ar >> idParty >> idLeader >> idMember;

	CParty* pParty;
//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
//	CMclAutoLock	Lock2( g_PartyMng.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1
	g_PartyMng.m_AddRemoveLock.Enter( theLineFile );	// lock2

	pParty	= g_PartyMng.GetParty( idParty );
	if( pParty )
	{
		if( pParty->DeleteMember( idMember ) )
		{
			if( pParty->GetSizeofMember() < 2 )
			{
				CUser* pMember	= g_UserMng.GetUserByPlayerID( pParty->GetPlayerId( 0 ) );
				if( IsValidObj( pMember ) )
				{
					pMember->AddPartyMember( NULL );
					SetPartyAndPublishVoice(pMember,0);
				}
				pMember	= g_UserMng.GetUserByPlayerID( idMember );	// 먼저 삭제됐던 넘의 포인터.
				if( IsValidObj( pMember ) && pMember->m_nDuel )
				{
#ifdef __WORLDSERVER
	#ifdef __NPP_050308
					CParty* pDuelParty = g_PartyMng.GetParty( pParty->m_idDuelParty );
					if( pDuelParty )
						pDuelParty->DoDuelPartyCancel( pParty );
					else
						Message( "CDPCoreClient::OnRemovePartyMember : 파티멤버 %s의 정보이상. %d %d", pMember->GetName(), pMember->m_idDuelParty, pParty->m_idDuelParty );
	#else // __NPP_050308
					pMember->AddDuelPartyCancel( pParty->m_idDuelParty );		// 각 멤버들에게 듀얼이 취소되었다고 알림.
					pMember->ClearDuelParty();
	#endif // __NPP_050308
#endif
				}
				g_PartyMng.DeleteParty( pParty->m_uPartyId );
			}
			else
			{
				// leave
				CUser* pMember;
				int i = 0;
for( i = 0; i < pParty->m_nSizeofMember; i++ )
				{
					pMember		= g_UserMng.GetUserByPlayerID( pParty->m_aMember[i].m_uPlayerId );
					if( IsValidObj( (CObj*)pMember ) )
						pMember->AddPartyMember( pParty, idMember );
				}
			}

			CUser* pRemovd	= g_UserMng.GetUserByPlayerID( idMember ); 
			if( IsValidObj( (CObj*)pRemovd ) )
			{
				SetPartyAndPublishVoice(pRemovd,0);
				pRemovd->AddPartyMember( NULL, idMember );
			}
		}
		else
		{
			// error
		}
	}
	else
	{
		// error
	}

	g_PartyMng.m_AddRemoveLock.Leave( theLineFile );	// unlock2
	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
}

void CDPCoreClient::OnAddPlayerParty( CAr & ar, DPID, DPID, OBJID )
{
	u_long idParty, idPlayer;
	ar >> idParty >> idPlayer;

	CParty* pParty;
//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
//	CMclAutoLock	Lock2( g_PartyMng.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1
	g_PartyMng.m_AddRemoveLock.Enter( theLineFile );	// lock2

	pParty	= g_PartyMng.GetParty( idParty );
	if( pParty )
	{
		int i	= pParty->FindMember( idPlayer );
		if( i < 0 )
		{
			g_PartyMng.m_AddRemoveLock.Leave( theLineFile );	// unlock2
			prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
			return;	//
		}

		pParty->m_aMember[i].m_bRemove	= FALSE;

		CUser* pMember;
		int j = 0;
	for( j = 0 ; j < pParty->m_nSizeofMember ; j++ )
		{
			pMember		= g_UserMng.GetUserByPlayerID( pParty->GetPlayerId( j ) );
			if( IsValidObj( (CObj*)pMember ) )
				pMember->AddSetPartyMemberParam( idPlayer, PP_REMOVE, 0 );
		}
	}

	g_PartyMng.m_AddRemoveLock.Leave( theLineFile );	// unlock2
	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
}

void CDPCoreClient::OnRemovePlayerParty( CAr & ar, DPID, DPID, OBJID )
{
	u_long idParty, idPlayer;
	ar >> idParty >> idPlayer;

	CParty* pParty;
//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
//	CMclAutoLock	Lock2( g_PartyMng.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1
	g_PartyMng.m_AddRemoveLock.Enter( theLineFile );	// lock2

	pParty	= g_PartyMng.GetParty( idParty );
	if( pParty )
	{
		int i	= pParty->FindMember( idPlayer );
		if( i < 0 )
		{
			g_PartyMng.m_AddRemoveLock.Leave( theLineFile );	// unlock2
			prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
			return;
		}

		pParty->m_aMember[i].m_bRemove	= TRUE;

		CUser* pMember;
		int j = 0;
		for( j = 0; j < pParty->m_nSizeofMember; j++ )
		{
			pMember		= g_UserMng.GetUserByPlayerID( pParty->GetPlayerId( j ) );
			if( IsValidObj( (CObj*)pMember ) )
				pMember->AddSetPartyMemberParam( idPlayer,PP_REMOVE, 1 );
		}

		if( i == 0 )		// 극단장이 나갈경우
		{
#ifdef __NPP_050308
			if( pParty->m_idDuelParty > 0 )
			{
				CParty* pDuelParty	= g_PartyMng.GetParty( pParty->m_idDuelParty );
				if( pDuelParty )
					pParty->DoDuelPartyCancel( pDuelParty );
			}
#endif	// __NPP_050308
			bool fRemoveParty	= true;
			for( j = 1; j < pParty->m_nSizeofMember; j++ )
			{
				if( pParty->m_aMember[j].m_bRemove == FALSE )
				{
					fRemoveParty	= false;
					pParty->SwapPartyMember( 0, j );
					// swap
					break;
				}
			}
			if( fRemoveParty )
			{
				CUser* pMember;
				int j = 0;
	for( j = 0; j < pParty->m_nSizeofMember; j++ )
				{
					pMember		= g_UserMng.GetUserByPlayerID( pParty->GetPlayerId( j ) );
					if( IsValidObj( (CObj*)pMember ) )
						SetPartyAndPublishVoice(pMember,0);
				}
				g_PartyMng.DeleteParty( pParty->m_uPartyId );
			}
//#ifdef __NPP_050308
//			else if( pParty->GetLeader()->m_nDuel == 2 )	// 듀얼중이면 단장이 나갈시 패배
//			{
//				CParty* pWinParty = g_PartyMng.GetParty( pParty->m_idDuelParty );
//				if( pWinParty )
//					pWinParty->GetLeader()->DuelResult( pParty->GetLeader() );
//			}
//#endif // __NPP_050308
		}
	}

	g_PartyMng.m_AddRemoveLock.Leave( theLineFile );	// unlock2
	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
}

void CDPCoreClient::OnPartyMemberLevel( CAr & ar, DPID, DPID, OBJID )
{
	u_long idParty, idPlayer;
	int nLevel;
	ar >> idParty >> idPlayer >> nLevel;
	
//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
//	CMclAutoLock	Lock2( g_PartyMng.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1
	g_PartyMng.m_AddRemoveLock.Enter( theLineFile );	// lock2

	CParty* pParty = g_PartyMng.GetParty( idParty );
	if( pParty )
	{
		int findIndex = pParty->FindMember( idPlayer );
		if( findIndex < 0 )
		{
			g_PartyMng.m_AddRemoveLock.Leave( theLineFile );	// unlock2
			prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
			return;	//
		}

		pParty->m_aMember[findIndex].m_nLevel = nLevel;

		int i = 0;
for( i = 0 ; i < pParty->m_nSizeofMember ; i++ )
		{
			CUser* pUser = g_UserMng.GetUserByPlayerID( pParty->m_aMember[i].m_uPlayerId );
			if( IsValidObj( (CObj*)pUser ) )
			{
//				pUser->m_idparty = pParty->m_uPartyId;
				pUser->AddPartyMemberLevel( findIndex, nLevel );
			}
		}
	}

	g_PartyMng.m_AddRemoveLock.Leave( theLineFile );	// unlock2
	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
}

void CDPCoreClient::OnPartyMemberJob( CAr & ar, DPID, DPID, OBJID )
{
	u_long idParty, idPlayer;
	int nJob;
	ar >> idParty >> idPlayer >> nJob;
	
//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
//	CMclAutoLock	Lock2( g_PartyMng.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1
	g_PartyMng.m_AddRemoveLock.Enter( theLineFile );	// lock2
	
	CParty* pParty = g_PartyMng.GetParty( idParty );
	if( pParty )
	{
		int findIndex = pParty->FindMember( idPlayer );
		if( findIndex < 0 )
		{
			g_PartyMng.m_AddRemoveLock.Leave( theLineFile );	// unlock2
			prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
			return;	//
		}

		pParty->m_aMember[findIndex].m_nJob = nJob;

		int i = 0;
for( i = 0 ; i < pParty->m_nSizeofMember ; i++ )
		{
			CUser* pUser = g_UserMng.GetUserByPlayerID( pParty->m_aMember[i].m_uPlayerId );
			if( IsValidObj( (CObj*)pUser ) )
			{
//				pUser->m_idparty = pParty->m_uPartyId;
				pUser->AddPartyMemberJob( findIndex, nJob );
			}
		}
	}

	g_PartyMng.m_AddRemoveLock.Leave( theLineFile );	// unlock2
	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
}

void CDPCoreClient::OnSetPartyMode( CAr & ar, DPID, DPID, OBJID )
{
	u_long uPartyId;
	int nMode;
	BOOL bOnOfff;
	LONG nPoint=0;
    DWORD duration=0;
	ar >> uPartyId >> nMode >> bOnOfff >> duration;
	if( bOnOfff == TRUE )
		ar >> nPoint;
    if(ar.IsOverrun()||ar.GetRemaining()!=0||!PartyScrollPortV1::ValidModeDuration(nMode,duration)||(bOnOfff!=TRUE&&bOnOfff!=FALSE)||(bOnOfff?(duration==0):(duration!=0)))return;

//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
//	CMclAutoLock	Lock2( g_PartyMng.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1
	g_PartyMng.m_AddRemoveLock.Enter( theLineFile );		// lock2
	
	CParty* pParty = g_PartyMng.GetParty( uPartyId );
	if( pParty )
	{
		if( bOnOfff == TRUE )
			pParty->m_nPoint = nPoint;
		pParty->SetPartyMode(nMode,bOnOfff?duration:0);
		
		int i = 0;
for( i = 0 ; i < pParty->m_nSizeofMember ; i++ )
		{
			CUser* pUser = g_UserMng.GetUserByPlayerID( pParty->m_aMember[i].m_uPlayerId );
			if( IsValidObj( (CObj*)pUser ) )
				pUser->AddSetPartyMode( nMode, bOnOfff, pParty->m_nPoint,duration );
		}
	}

	g_PartyMng.m_AddRemoveLock.Leave( theLineFile );	// unlock2
	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
}

void CDPCoreClient::OnPartyChangeItemMode( CAr & ar, DPID, DPID, OBJID )
{
	u_long uPartyId;
	int nMode;
	ar >> uPartyId >> nMode;
    if(ar.IsOverrun()||ar.GetRemaining()!=0||!PartyGuildLifecycleV1::ItemMode(nMode))return;
	
//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
//	CMclAutoLock	Lock2( g_PartyMng.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1
	g_PartyMng.m_AddRemoveLock.Enter( theLineFile );	// lock2
	
	CParty* pParty = g_PartyMng.GetParty( uPartyId );
	if( pParty )
	{
		pParty->m_nTroupeShareItem = nMode;

		int i = 0;
for( i = 0 ; i < pParty->m_nSizeofMember ; i++ )
		{
			CUser* pUser = g_UserMng.GetUserByPlayerID( pParty->m_aMember[i].m_uPlayerId );
			if( IsValidObj( (CObj*)pUser ) )
				pUser->AddPartyChangeItemMode( nMode );
		}
	}

	g_PartyMng.m_AddRemoveLock.Leave( theLineFile );	// unlock2
	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
}

void CDPCoreClient::OnPartyChangeExpMode( CAr & ar, DPID, DPID, OBJID )
{
	u_long uPartyId;
	int nMode;
	ar >> uPartyId >> nMode;
    if(ar.IsOverrun()||ar.GetRemaining()!=0||!PartyGuildLifecycleV1::ExpMode(nMode))return;
	
//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
//	CMclAutoLock	Lock2( g_PartyMng.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1
	g_PartyMng.m_AddRemoveLock.Enter( theLineFile );	// lock2
	
	CParty* pParty = g_PartyMng.GetParty( uPartyId );
	if( pParty )
	{
		pParty->m_nTroupsShareExp = nMode;
		
		int i = 0;
for( i = 0 ; i < pParty->m_nSizeofMember ; i++ )
		{
			CUser* pUser = g_UserMng.GetUserByPlayerID( pParty->m_aMember[i].m_uPlayerId );
			if( IsValidObj( (CObj*)pUser ) )
				pUser->AddPartyChangeExpMode( nMode );
		}
	}

	g_PartyMng.m_AddRemoveLock.Leave( theLineFile );	// unlock2
	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
}

void CDPCoreClient::OnSetPartyExp( CAr & ar, DPID, DPID, OBJID )
{
	u_long uPartyId;
	LONG nExp, nPoint, nLevel;
	ar >> uPartyId >> nExp >> nPoint >> nLevel;

//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
//	CMclAutoLock	Lock2( g_PartyMng.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1
	g_PartyMng.m_AddRemoveLock.Enter( theLineFile );	// lock2

	CParty* pParty	= g_PartyMng.GetParty( uPartyId );
	if( pParty )
	{
		pParty->m_nExp	= nExp;
		pParty->m_nPoint	= nPoint;
		pParty->m_nLevel	= nLevel;
		int i = 0;
for( i = 0; i < pParty->m_nSizeofMember; i++ )
		{
			CUser* pUser	= g_UserMng.GetUserByPlayerID( pParty->m_aMember[i].m_uPlayerId );
			if( IsValidObj( (CObj*)pUser ) )
				pUser->AddPartyExpLevel( pParty->GetExp(), pParty->GetLevel(), pParty->GetPoint() );
		}
	}
	else
	{
		// error
	}

	g_PartyMng.m_AddRemoveLock.Leave( theLineFile );	// unlock2
	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
}

void CDPCoreClient::OnRemovePartyPoint( CAr & ar, DPID, DPID, OBJID )
{
	u_long uPartyId;
	LONG nPartyPoint;
	ar >> uPartyId;
	ar >> nPartyPoint;
	
//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
//	CMclAutoLock	Lock2( g_PartyMng.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1
	g_PartyMng.m_AddRemoveLock.Enter( theLineFile );	// lock2
	
	CParty* pParty = g_PartyMng.GetParty( uPartyId );
	if( pParty )
	{
		pParty->m_nPoint = nPartyPoint;
	
		int i = 0;
for( i = 0 ; i < pParty->m_nSizeofMember ; i++ )
		{
			CUser* pUser = g_UserMng.GetUserByPlayerID( pParty->m_aMember[i].m_uPlayerId );
			if( IsValidObj( (CObj*)pUser ) )
				pUser->AddPartyExpLevel( pParty->GetExp(), pParty->GetLevel(), pParty->GetPoint() );
		}
	}
	else
	{
		// error
	}

	g_PartyMng.m_AddRemoveLock.Leave( theLineFile );	// unlock2
	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
}

void CDPCoreClient::OnPartyChangeName( CAr & ar, DPID, DPID, OBJID )
{
	u_long uidParty, uidPlayer;
	TCHAR	sParty[128];

	ar >> uidParty;	
	ar.ReadString( sParty );
	
	CParty* pParty;
//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
//	CMclAutoLock	Lock2( g_PartyMng.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1
	g_PartyMng.m_AddRemoveLock.Enter( theLineFile );	// lock2
	
	pParty	= g_PartyMng.GetParty( uidParty );
	if( pParty )
	{
		strcpy( pParty->m_sParty, sParty );
		int i = 0;
for( i = 0 ; i < pParty->m_nSizeofMember ; i++ )
		{
			CUser* pUser = g_UserMng.GetUserByPlayerID( pParty->m_aMember[i].m_uPlayerId );
			if( IsValidObj( (CObj*)pUser ) )
				pUser->AddPartyChangeName( pParty->m_sParty );
		}
	}

	g_PartyMng.m_AddRemoveLock.Leave( theLineFile );	// unlock2
	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
}

void CDPCoreClient::OnPartyChangeTroup( CAr & ar, DPID, DPID, OBJID )
{
	u_long uidParty, uidPlayer;
	TCHAR	sParty[33];		
	
	ar >> uidParty;	
	ar.ReadString( sParty );
		
	CParty* pParty;
//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
//	CMclAutoLock	Lock2( g_PartyMng.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1
	g_PartyMng.m_AddRemoveLock.Enter( theLineFile );	// lock2
	
	pParty	= g_PartyMng.GetParty( uidParty );
	if( pParty )
	{
		pParty->m_nKindTroup = 1;
		strcpy( pParty->m_sParty, sParty );
		int i = 0;
for( i = 0 ; i < pParty->m_nSizeofMember ; i++ )
		{
			CUser* pUser = g_UserMng.GetUserByPlayerID( pParty->m_aMember[i].m_uPlayerId );
			if( IsValidObj( (CObj*)pUser ) )
				pUser->AddPartyChangeTroup( pParty->m_sParty );
		}
	}

	g_PartyMng.m_AddRemoveLock.Leave( theLineFile );	// unlock2
	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
}

void CDPCoreClient::OnAddFriend( CAr & ar, DPID, DPID, OBJID )
{
	int bAdd = 0; // 0이면 추가를 아무도 안한것 1 Sender만 추가, 2 Friend만 추가, 3 : 두명다 추가됨
	u_long uidSend, uidFriend;
	BYTE nSendSex, nFriendSex;
	LONG nSendJob, nFriendJob;
	ar >> uidSend >> uidFriend;
	ar >> nSendSex >> nFriendSex;
	ar >> nSendJob >> nFriendJob;

	CUser* pSender;
	CUser* pFriend;
	
//	CMclAutoLock	Lock( prj.m_AddRemoveLock );	
	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1

	pSender = g_UserMng.GetUserByPlayerID( uidSend );
	pFriend = g_UserMng.GetUserByPlayerID( uidFriend );
	
	const char* lpszFriendPlayer	= prj.GetPlayerString( uidFriend );
	if( lpszFriendPlayer == NULL )	//
	{
		prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
		return;
	}
	char lpszFriend[MAX_PLAYER];
	strcpy( lpszFriend, lpszFriendPlayer );

	if( IsValidObj( (CObj*)pSender ) )
	{
		pSender->Lock( theLineFile );	// lock2
		
#ifdef __S0528
		if( MAX_FRIEND <= pSender->m_Messenger.GetSize() )
		{
#ifndef __THAI_0525VER
			pSender->AddDefinedText( TID_GAME_MSGMAXUSER, "" );
#endif
		}
		else
		{
#endif // __S0528
			if( pSender->m_Messenger.AddFriend( uidFriend, nFriendJob, nFriendSex ) )
			{
				pSender->m_Messenger.AddDefferntFriend( uidFriend );	
				pSender->AddAddFriend( uidFriend, nFriendJob, nFriendSex, lpszFriend );
				bAdd += 1;
			}
			else
			{
				// 
			}
#ifdef __S0528
		}
#endif // __S0528

		pSender->Unlock( theLineFile );	// unlock2
	}

	const char* lpszSendPlayer	= prj.GetPlayerString( uidSend );
	if( lpszSendPlayer == NULL )
	{
		prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
		return;
	}
	
	char lpszSend[MAX_PLAYER];
	strcpy( lpszSend, lpszSendPlayer );

	if( IsValidObj( (CObj*)pFriend ) )
	{
		pFriend->Lock( theLineFile );	// lock3

#ifdef __S0528
		if( MAX_FRIEND <= pFriend->m_Messenger.GetSize() )
		{
	#ifndef __THAI_0525VER	
			if( IsValidObj( (CObj*)pSender ) )
				pSender->AddDefinedText( TID_GAME_MSGMAXUSER, "" );
	#endif// __THAI_0525VER
		}
		else
		{
#endif // __S0528
			if( pFriend->m_Messenger.AddFriend( uidSend, nSendJob, nSendSex ) )
			{
				pFriend->m_Messenger.AddDefferntFriend( uidSend );
				pFriend->AddAddFriend( uidSend, nSendJob, nSendSex, lpszSend );
				bAdd += 2;
			}
			else
			{
			}
#ifdef __S0528
		}
#endif // __S0528

		pFriend->Unlock( theLineFile );	// unlock3
	}

#ifndef __THAI_0525VER
#ifdef	__S0528
	if( IsValidObj( (CObj*)pSender ) && strlen( lpszFriend ) && ( bAdd == 2 || bAdd == 3 ) )
		pSender->AddDefinedText( TID_GAME_MSGINVATECOM, "%s", lpszFriend );

	if( IsValidObj( (CObj*)pFriend ) && strlen( lpszSend ) && ( bAdd == 1 || bAdd == 3 )  )
		pFriend->AddDefinedText( TID_GAME_MSGINVATECOM, "%s", lpszSend );
#endif	// __S0528
#endif//__THAI_0525VER
	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
}

void CDPCoreClient::OnRemovefriend( CAr & ar, DPID, DPID, OBJID )
{
	u_long uidSend, uidFriend;
	ar >> uidSend >> uidFriend;
	
	CUser* pSender;
//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1

	pSender		= (CUser*)prj.GetUserByID( uidSend );
	if( FALSE == IsValidObj( (CObj*)pSender ) )
	{
		prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
		return;
	}

	pSender->Lock( theLineFile );	// lock2

	if( pSender->m_Messenger.RemoveFriend( uidFriend ) )
	{
		pSender->Unlock( theLineFile );	// unlock2
		pSender->AddRemoveFriend( uidFriend );

		CUser* pFriend	= g_UserMng.GetUserByPlayerID( uidFriend );
		if( IsValidObj( (CObj*)pFriend ) )
		{
			pFriend->Lock( theLineFile );	// lock3
			pFriend->m_Messenger.RemoveDifferntFriend( uidSend );
			pFriend->Unlock( theLineFile );	// unlock3
		}
	}
	else
	{
		pSender->Unlock( theLineFile );	// unlock2
	}

	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
}

#ifdef __J1121
void CDPCoreClient::OnQueryTickCount( CAr & ar, DPID, DPID, OBJID )
{
	DWORD dwTime;
	__int64 nTickCount;
	double dCurrentTime;
	ar >> dwTime >> nTickCount >> dCurrentTime;

	dwTime	= timeGetTime() - dwTime;
	nTickCount	+= ( dwTime * 5000 );	// ( dwTime / 2 ) * 10000

	g_TickCount.Start( nTickCount );
	g_GameTimer.SetCurrentTime( dCurrentTime );
}
#endif	// __J1121

void CDPCoreClient::OnEnvironmentSnow( CAr & ar, DPID, DPID, OBJID )
{
	ar >> g_Environment.m_bSnow;

	if( g_Environment.m_bSnow )
	{
		g_Environment.m_bRain = FALSE;
	}
	CAr arBlock;
	arBlock << NULL_ID << SNAPSHOTTYPE_ENVIRONMENTSNOW;
	arBlock << g_Environment.m_bSnow;
	GETBLOCK( arBlock, lpBlock, uBlockSize );
	g_UserMng.AddBlock( lpBlock, uBlockSize );
}

void CDPCoreClient::OnEnvironmentRain( CAr & ar, DPID, DPID, OBJID )
{
	ar >> g_Environment.m_bRain;

	if( g_Environment.m_bRain )
		g_Environment.m_bSnow = FALSE;

	CAr arBlock;
	arBlock << NULL_ID << SNAPSHOTTYPE_ENVIRONMENTRAIN;
	arBlock << g_Environment.m_bRain;
	GETBLOCK( arBlock, lpBlock, uBlockSize );
	g_UserMng.AddBlock( lpBlock, uBlockSize );
}

void CDPCoreClient::OnEnvironmentAll(CAr& ar,DPID,DPID,OBJID)
{
    g_Environment.Serialize(ar);
    if(ar.IsOverrun()||ar.GetRemaining()!=0)return;
    CAr arBlock;
    arBlock << NULL_ID << SNAPSHOTTYPE_ENVIRONMENTALL;
    g_Environment.Serialize(arBlock);
    GETBLOCK(arBlock,lpBlock,uBlockSize);
    g_UserMng.AddBlock(lpBlock,uBlockSize);
}

void CDPCoreClient::OnPartyChat( CAr & ar , DPID, DPID, OBJID )
{
	u_long idParty;
static	\
	CHAR	lpName[MAX_PLAYER], lpString[260], lpSnoopString[512];
	
#ifdef __YDIALOGBOX_COLOR0309
	OBJID objid;
	ar >> objid;
#endif // __YDIALOGBOX_COLOR0309
	ar >> idParty;
	ar.ReadString( lpName );
	ar.ReadString( lpString );

	CParty* pParty;
//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
//	CMclAutoLock	Lock2( g_PartyMng.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1
	g_PartyMng.m_AddRemoveLock.Enter( theLineFile );	// lock2
	
	pParty	= g_PartyMng.GetParty( idParty );
	if( pParty )
	{
		CUser* pMember	= NULL;
		int i = 0;
for( i = 0; i < pParty->m_nSizeofMember; i++ )
		{
			pMember		= (CUser*)prj.GetUserByID( pParty->m_aMember[i].m_uPlayerId );
			if( IsValidObj( (CObj*)pMember ) )
			{
#ifdef __YDIALOGBOX_COLOR0309
				pMember->AddPartyChat( lpName, lpString, objid );
#else // __YDIALOGBOX_COLOR0309
				pMember->AddPartyChat( lpName, lpString );
#endif // __YDIALOGBOX_COLOR0309
#ifdef __J0601
				if( pMember->m_idSnoop )
				{
					CUser* pSnoop		= g_UserMng.GetUserByPlayerID( pMember->m_idSnoop );
					if( IsValidObj( (CObj*)pSnoop ) )
					{
						sprintf( lpSnoopString, "[p][%s->%s] %s", lpName, pMember->GetName(), lpString );
						pSnoop->AddSnoop( lpSnoopString );
					}
				}
#endif	// __J0601
			}
		}
	}

	g_PartyMng.m_AddRemoveLock.Leave( theLineFile );	// unlock2
	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
}

#ifdef __J0103
void CDPCoreClient::SendScriptTransPxp( u_long idCompany, u_long idPlayer, int nPxp )
{
	BEFORESENDDUAL( ar, PACKETTYPE_SCRIPT_TRANS_PXP, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << idCompany << idPlayer << nPxp;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPCoreClient::SendScriptTransPenya( u_long idCompany, u_long idPlayer, int nPenya )
{
	BEFORESENDDUAL( ar, PACKETTYPE_SCRIPT_TRANS_PENYA, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << idCompany << idPlayer << nPenya;
	SEND( ar, this, DPID_SERVERPLAYER );
}
#endif	// __J0103

void CDPCoreClient::SendAddFriendNameReqest( u_long uLeaderid, LONG nLeaderJob, BYTE nLeaderSex, u_long uMember, const char * szLeaderName, const char * szMemberName )
{
	BEFORESENDDUAL( ar, PACKETTYPE_ADDFRIENDNAMEREQEST, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << uLeaderid << uMember;
	ar << nLeaderJob << nLeaderSex;
	ar.WriteString( szLeaderName );
	ar.WriteString( szMemberName );
	SEND( ar, this, DPID_SERVERPLAYER );
}

#ifdef __NEWGUILD
//void CDPCoreClient::SendCreateGuild( u_long idPlayer, const char* szGuild )
void CDPCoreClient::SendCreateGuild( GUILD_MEMBER_INFO* info, int nSize, const char* szGuild )
{
	BEFORESENDDUAL( ar, PACKETTYPE_CREATE_GUILD, DPID_UNKNOWN, DPID_UNKNOWN );
//	ar << idPlayer;
	ar << nSize;
	ar.Write( info, sizeof(GUILD_MEMBER_INFO)*nSize );
	ar.WriteString( szGuild );
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPCoreClient::SendGuildChat( CUser* pUser, const char* sChat )
{
	BEFORESENDDUAL( ar, PACKETTYPE_GUILD_CHAT, DPID_UNKNOWN, DPID_UNKNOWN );
#ifdef __YDIALOGBOX_COLOR0309
	ar << pUser->GetId();
#endif // __YDIALOGBOX_COLOR0309
	ar << pUser->m_idPlayer;
	ar.WriteString( sChat );
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPCoreClient::OnCreateGuild( CAr & ar, DPID, DPID, OBJID )
{
//	u_long idPlayer, idGuild;
	int nSize;
	GUILD_MEMBER_INFO	info[MAX_PTMEMBER_SIZE];
	u_long idGuild;
	char szGuild[MAX_G_NAME];

//	ar >> idPlayer >> idGuild;
	ar >> nSize;
	if( ar.IsOverrun() || nSize <= 0 || nSize > MAX_PTMEMBER_SIZE
        || (u_int)nSize > ar.GetRemaining() / sizeof(GUILD_MEMBER_INFO) )
    { ar.OnOverrun(NULL, 0); return; }
	ar.Read( info, sizeof(GUILD_MEMBER_INFO)*nSize );
	ar >> idGuild;
	ar.ReadString( szGuild );
	if( ar.IsOverrun() ) return;

	int	cb	= 0;
	CUser* apUser[MAX_PTMEMBER_SIZE];
//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
//	CMclAutoLock	Lock2( g_GuildMng.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1
	g_GuildMng.m_AddRemoveLock.Enter( theLineFile );	// lock2

	CGuild* pGuild	= new CGuild;
	pGuild->m_idGuild	= idGuild;
	lstrcpy( pGuild->m_szGuild, szGuild );
	pGuild->m_idMaster		= info[0].idPlayer;
	pGuild->m_adwPower[ GUD_MASTER ] = 0x000000FF;
	idGuild	= g_GuildMng.AddGuild( pGuild );
	if( idGuild > 0 )
	{
		// master
		CGuildMember* pMember	= new CGuildMember;
		pMember->m_idPlayer	= info[0].idPlayer;
		pMember->m_nMemberLv	= GUD_MASTER;
		pMember->m_nLevel	= info[0].nLevel;
		pMember->m_nJob		= info[0].nJob;
		pMember->m_dwSex	= info[0].dwSex;
		pMember->m_nMultiNo	= info[0].nMultiNo;
		pMember->m_nLogin	= 1;
		if( pGuild->AddMember( pMember ) )
		{
			CUser* pUser	= (CUser*)prj.GetUserByID( info[0].idPlayer );
			if( IsValidObj( pUser ) )
			{
				pUser->m_idGuild	= idGuild;
				apUser[cb++]	= pUser;
			}
			// member
			int i = 0;
for( i = 1; i < nSize; i++ )
			{
				pMember		= new CGuildMember;
				pMember->m_idPlayer		= info[i].idPlayer;
				pMember->m_nMemberLv	= GUD_ROOKIE;
				pMember->m_nLevel	= info[i].nLevel;
				pMember->m_nJob		= info[i].nJob;
				pMember->m_dwSex	= info[i].dwSex;
				pMember->m_nMultiNo	= info[i].nMultiNo;
				pMember->m_nLogin	= 1;
				if( pGuild->AddMember( pMember ) )
				{
					pUser	= (CUser*)prj.GetUserByID( info[i].idPlayer );
					if( IsValidObj( pUser ) )
					{
						pUser->m_idGuild	= idGuild;
						apUser[cb++]	= pUser;
					}
				}
				else
				{
					info[i].idPlayer	= 0;
					SAFE_DELETE( pMember );
				}
			}
		}
		else
		{
			SAFE_DELETE( pMember );
			g_GuildMng.RemoveGuild( idGuild );
		}
	}
	else
	{
		SAFE_DELETE( pGuild );
	}
	g_GuildMng.m_AddRemoveLock.Leave( theLineFile );	// unlock2

	if( cb > 0 )
		g_UserMng.AddCreateGuild( info[0].idPlayer, prj.GetPlayerString( info[0].idPlayer ), idGuild, szGuild );	// g_UserMng.Lock();

	g_GuildMng.m_AddRemoveLock.Enter( theLineFile );
	int i = 0;
for( i = 0; i < cb; i++ )
	{
		g_UserMng.AddSetGuild( apUser[i], idGuild );
		apUser[i]->AddMyGuild();
	}
	g_GuildMng.m_AddRemoveLock.Leave( theLineFile );

	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
}

void CDPCoreClient::OnDestroyGuild( CAr & ar, DPID, DPID, OBJID )
{
	u_long idGuild;
	ar >> idGuild;

#ifdef __S0701
	int nSize = 0;
	CUser* pUserIk3[ MAX_GM_SIZE ];
#endif // __S0701
//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1
	g_GuildMng.m_AddRemoveLock.Enter( theLineFile );	// lock2

	CGuild* pGuild	= g_GuildMng.GetGuild( idGuild );
	if( pGuild )
	{
		CUser* pUsertmp;
		CGuildMember* pMember;
		for( map<u_long, CGuildMember*>::iterator i = pGuild->m_mapPMember.begin();
		i != pGuild->m_mapPMember.end(); ++i )
		{
			pMember		= i->second;
#ifdef __S0701
			pUsertmp	= (CUser*)prj.GetUserByID( pMember->m_idPlayer );
			if( IsValidObj( pUsertmp ) )
			{
				pUsertmp->m_idGuild		= 0;
				g_UserMng.AddSetGuild( pUsertmp, 0 );
				pUserIk3[nSize] = pUsertmp;
				++nSize;				
			}
#else // __S0701
			pUsertmp	= (CUser*)prj.GetUserByID( pMember->m_idPlayer );
			if( IsValidObj( pUsertmp ) )
			{
				pUsertmp->m_idGuild		= 0;
				g_UserMng.AddSetGuild( pUsertmp, 0 );
			}					
#endif // __S0701

		}
		LPCSTR lpszPlayer	= prj.GetPlayerString( pGuild->m_idMaster );

		g_GuildMng.RemoveGuild( pGuild->m_idGuild );
		g_GuildMng.m_AddRemoveLock.Leave( theLineFile );	// unlock2

		g_UserMng.AddDestroyGuild( lpszPlayer, idGuild );	// g_UserMng.Lock();


#ifdef __S0701
		for( int cou = 0 ; cou < nSize ; ++cou )
		{
			if( IsValidObj( pUserIk3[cou] ) )
			{
				pUserIk3[cou]->Lock( theLineFile );
				pUserIk3[cou]->RemoveItemIK3( IK3_CLOAK );
#ifdef __ADDNEWGUILD
				pUserIk3[cou]->m_tGuildMember = CTime::GetCurrentTime();
				pUserIk3[cou]->m_tGuildMember += CTimeSpan( 2, 0, 0, 0 );
#endif // __ADDNEWGUILD
				pUserIk3[cou]->Unlock( theLineFile );
			}
		}	
#endif // __S0701

		prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
		return;
	}
	g_GuildMng.m_AddRemoveLock.Leave( theLineFile );	// unlock2
	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
}

void CDPCoreClient::OnAddGuildMember( CAr & ar, DPID, DPID, OBJID )
{
	u_long idPlayer, idGuild;
//	ar >> idPlayer >> idGuild;
	GUILD_MEMBER_INFO info;
	memset( &info, 0, sizeof(info) );
	ar.Read( &info, sizeof(GUILD_MEMBER_INFO) );
	ar >> idGuild;
	if( ar.IsOverrun() ) return;

//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
//	CMclAutoLock	Lock2( g_GuildMng.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1
	g_GuildMng.m_AddRemoveLock.Enter( theLineFile );	// lock2

	CGuild* pGuild	= g_GuildMng.GetGuild( idGuild );
	if( pGuild )
	{
		if( pGuild->GetSize() >= MAX_GM_SIZE )
		{
			// is full
			g_GuildMng.m_AddRemoveLock.Leave( theLineFile );	// unlock2
			prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
			return;
		}

		CGuildMember* pMember	= new CGuildMember;
		pMember->m_idPlayer	= info.idPlayer;
		pMember->m_nMemberLv	= GUD_ROOKIE;
		pMember->m_nLevel	= info.nLevel;
		pMember->m_nJob		= info.nJob;
		pMember->m_dwSex	= info.dwSex;
		pMember->m_nMultiNo	= info.nMultiNo;
		pMember->m_nLogin	= 1;
		if( pGuild->AddMember( pMember ) )
		{
			CUser* pUser	= g_UserMng.GetUserByPlayerID( info.idPlayer );
			if( IsValidObj( pUser ) )
			{
				pUser->m_idGuild	= idGuild;
				g_UserMng.AddSetGuild( pUser, idGuild );
			}
		}
		else
		{
			SAFE_DELETE( pMember );
		}
	}

	g_GuildMng.m_AddRemoveLock.Leave( theLineFile );	// unlock2
	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
}

void CDPCoreClient::OnRemoveGuildMember( CAr & ar, DPID, DPID, OBJID )
{
	u_long idPlayer, idGuild;
	ar >> idPlayer >> idGuild;

	BOOL bRemove = FALSE;
//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
//	CMclAutoLock	Lock2( g_GuildMng.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1
	g_GuildMng.m_AddRemoveLock.Enter( theLineFile );	// lock2

	CGuild* pGuild	= g_GuildMng.GetGuild( idGuild );
	CUser* pUser;
	if( pGuild )
	{
		if( pGuild->RemoveMember( idPlayer ) )
		{
			pUser	= (CUser*)prj.GetUserByID( idPlayer );
			if( IsValidObj(pUser) )
			{
				pUser->m_idGuild	= 0;
				g_UserMng.AddSetGuild( pUser, 0 );
				bRemove = TRUE;
			}
		}
	}
	g_GuildMng.m_AddRemoveLock.Leave( theLineFile );	// unlock2

#ifdef __S0701
	if( bRemove )
	{
		if( IsValidObj(pUser) )
		{
			pUser->Lock( theLineFile );
			pUser->RemoveItemIK3( IK3_CLOAK );
#ifdef __ADDNEWGUILD
			pUser->m_tGuildMember = CTime::GetCurrentTime();
			pUser->m_tGuildMember += CTimeSpan( 2, 0, 0, 0 );
#endif // __ADDNEWGUILD
			pUser->Unlock( theLineFile );			
		}
	}
#endif // __S0701
	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
}

void CDPCoreClient::OnGuildMemberLv( CAr & ar, DPID, DPID, OBJID )
{
	u_long idPlayer, idGuild;
	int nMemberLv;
	ar >> idPlayer >> nMemberLv >> idGuild;
    if(ar.IsOverrun()||ar.GetRemaining()!=0||!PartyGuildLifecycleV1::GuildRank(nMemberLv))return;
	prj.m_AddRemoveLock.Enter( theLineFile );
	g_GuildMng.m_AddRemoveLock.Enter( theLineFile );
	CGuild* pGuild	= g_GuildMng.GetGuild( idGuild );
	if( pGuild )
	{
		CGuildMember* pMember	= pGuild->GetMember( idPlayer );
		if( pMember )
		{
			pMember->m_nMemberLv	= nMemberLv;
#ifdef __ADDNEWGUILD
			pMember->m_nClass = 0;
#endif // __ADDNEWGUILD
		}
	}
	g_GuildMng.m_AddRemoveLock.Leave( theLineFile );
	prj.m_AddRemoveLock.Leave( theLineFile );
}

#ifdef __ADDNEWGUILD
void CDPCoreClient::OnGuildClass( CAr & ar, DPID, DPID, OBJID )
{
	u_long idPlayer, idGuild;
	int nClass;
	ar >> idPlayer >> nClass >> idGuild;
    if(ar.IsOverrun()||ar.GetRemaining()!=0||!idPlayer||!idGuild||nClass<0||nClass>2)return;
	prj.m_AddRemoveLock.Enter( theLineFile );
	g_GuildMng.m_AddRemoveLock.Enter( theLineFile );
	CGuild* pGuild	= g_GuildMng.GetGuild( idGuild );
	if( pGuild )
	{
		CGuildMember* pMember	= pGuild->GetMember( idPlayer );
		if( pMember )
			pMember->m_nClass	= nClass;
	}
	g_GuildMng.m_AddRemoveLock.Leave( theLineFile );
	prj.m_AddRemoveLock.Leave( theLineFile );
}

void CDPCoreClient::OnGuildNickName( CAr & ar, DPID, DPID, OBJID )
{
	u_long idPlayer, idGuild;
	char strNickName[MAX_GM_ALIAS] = {0,};
	ar >> idPlayer >> idGuild;
	ar.ReadString(strNickName,sizeof(strNickName));
    if(ar.IsOverrun()||ar.GetRemaining()!=0||!idPlayer||!idGuild)return;
	prj.m_AddRemoveLock.Enter( theLineFile );
	g_GuildMng.m_AddRemoveLock.Enter( theLineFile );
	CGuild* pGuild	= g_GuildMng.GetGuild( idGuild );
	if( pGuild )
	{
		CGuildMember* pMember	= pGuild->GetMember( idPlayer );
		if( pMember )
			strcpy( pMember->m_szAlias, strNickName );
	}
	g_GuildMng.m_AddRemoveLock.Leave( theLineFile );
	prj.m_AddRemoveLock.Leave( theLineFile );
}

void CDPCoreClient::OnGuildMemberLogOut( CAr & ar, DPID, DPID, OBJID )
{
	u_long idPlayer, idGuild;
	ar >> idGuild >> idPlayer;
	prj.m_AddRemoveLock.Enter( theLineFile );
	g_GuildMng.m_AddRemoveLock.Enter( theLineFile );
	CGuild* pGuild	= g_GuildMng.GetGuild( idGuild );
	if( pGuild )
	{
		CGuildMember* pMember	= pGuild->GetMember( idPlayer );
		if( pMember )
			pMember->m_nLogin = 0;
	}
	g_GuildMng.m_AddRemoveLock.Leave( theLineFile );
	prj.m_AddRemoveLock.Leave( theLineFile );	
}
#endif // __ADDNEWGUILD

// WAR
#ifdef __GUILDWAR
void CDPCoreClient::SendWarDead( u_long idPlayer )
{
	BEFORESENDDUAL( ar, PACKETTYPE_WAR_DEAD, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << idPlayer;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPCoreClient::SendWarMasterAbsent( u_long idWar, BOOL bDecl )
{
	BEFORESENDDUAL( ar, PACKETTYPE_WAR_MASTER_ABSENT, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << idWar << bDecl;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPCoreClient::SendWarTimeout( u_long idWar )
{
	BEFORESENDDUAL( ar, PACKETTYPE_WAR_TIMEOUT, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << idWar;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPCoreClient::OnAcptWar( CAr & ar, DPID, DPID, OBJID )
{
	u_long idWar, idDecl, idAcpt;
	ar >> idWar >> idDecl >> idAcpt;

	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1
	g_GuildMng.m_AddRemoveLock.Enter( theLineFile );	// lock2

	CGuild* pDecl	= g_GuildMng.GetGuild( idDecl );
	CGuild* pAcpt	= g_GuildMng.GetGuild( idAcpt );

	if( !pDecl || !pAcpt )
	{
		g_GuildMng.m_AddRemoveLock.Leave( theLineFile );	// unlock2
		prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
		return;
	}

	CGuildWar* pWar		= new CGuildWar;
	pWar->m_idWar	= idWar;
	pWar->m_Decl.idGuild	= pDecl->m_idGuild;
	pWar->m_Decl.nSize	= pDecl->GetSize();
	pWar->m_Acpt.idGuild	= pAcpt->m_idGuild;
	pWar->m_Acpt.nSize	= pAcpt->GetSize();
	pWar->m_nFlag	= WF_WARTIME;
	pWar->m_time	= CTime::GetCurrentTime();

	idWar	= g_GuildWarMng.AddWar( pWar );
	if( idWar > 0 )
	{
		pDecl->m_idWar	= idWar;
		pDecl->m_idEnemyGuild	= pAcpt->m_idGuild;
		pAcpt->m_idWar	= idWar;
		pAcpt->m_idEnemyGuild	= pDecl->m_idGuild;

		CUser* pUser;
		map<u_long, CGuildMember*>::iterator i;
		for( i = pDecl->m_mapPMember.begin();
			i != pDecl->m_mapPMember.end(); ++i )
		{
			pUser	= (CUser*)prj.GetUserByID( i->second->m_idPlayer );
			if( IsValidObj( pUser ) )
			{
				pUser->m_idWar	= idWar;
				g_UserMng.AddSetWar( pUser, idWar );
			}
		}
		for( i = pAcpt->m_mapPMember.begin();
			i != pAcpt->m_mapPMember.end(); ++i )
		{
			pUser	= (CUser*)prj.GetUserByID( i->second->m_idPlayer );
			if( IsValidObj( pUser ) )
			{
				pUser->m_idWar	= idWar;
				g_UserMng.AddSetWar( pUser, idWar );
			}
		}
	}
	else
	{
		Error( "OnAcptWar()" );
		SAFE_DELETE( pWar );
	}
	g_GuildMng.m_AddRemoveLock.Leave( theLineFile );	// unlock2
	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
}

void CDPCoreClient::OnSurrender( CAr & ar, DPID, DPID, OBJID )
{
	u_long idWar, idPlayer;
	BOOL bDecl;
	ar >> idWar >> idPlayer >> bDecl;

	prj.m_AddRemoveLock.Enter( theLineFile );
	g_GuildMng.m_AddRemoveLock.Enter( theLineFile );

	CGuildWar* pWar	= g_GuildWarMng.GetWar( idWar );
	if( pWar )
	{
		CGuild* pGuild;
		if( bDecl )
		{
			pWar->m_Decl.nSurrender++;
			pGuild	= g_GuildMng.GetGuild( pWar->m_Decl.idGuild );
		}
		else
		{
			pWar->m_Acpt.nSurrender++;
			pGuild	= g_GuildMng.GetGuild( pWar->m_Acpt.idGuild );
		}
		if( pGuild )
		{
			CGuildMember* pMember	= pGuild->GetMember( idPlayer );
			if( pMember )
				pMember->m_nSurrender++;
		}
		CUser* pUser	= g_UserMng.GetUserByPlayerID( idPlayer );
		if( IsValidObj( (CObj*)pUser ) )
		{
			pUser->m_idWar	= 0;
			g_UserMng.AddSetWar( pUser, 0 );
		}
	}
	g_GuildMng.m_AddRemoveLock.Leave( theLineFile );
	prj.m_AddRemoveLock.Leave( theLineFile );
}

void CDPCoreClient::OnWarDead( CAr & ar, DPID, DPID, OBJID )
{
	u_long idWar;
	BOOL bDecl;
	ar >> idWar >> bDecl;

	g_GuildMng.m_AddRemoveLock.Enter( theLineFile );
	CGuildWar* pWar	= g_GuildWarMng.GetWar( idWar );
	if( pWar )
	{
		if( bDecl )
			pWar->m_Decl.nDead++;
		else
			pWar->m_Acpt.nDead++;
	}
	g_GuildMng.m_AddRemoveLock.Leave( theLineFile );
}

void CDPCoreClient::OnWarEnd( CAr & ar, DPID, DPID, OBJID )
{
	u_long idWar;
	int nWptDecl, nWptAcpt;
	int nType;
	ar >> idWar >> nWptDecl >> nWptAcpt >> nType;
	
	prj.m_AddRemoveLock.Enter( theLineFile );
	g_GuildMng.m_AddRemoveLock.Enter( theLineFile );
	
	CGuildWar* pWar	= g_GuildWarMng.GetWar( idWar );
	if( !pWar )
	{
		g_GuildMng.m_AddRemoveLock.Leave( theLineFile );
		prj.m_AddRemoveLock.Leave( theLineFile );
		return;
	}
	CGuild* pDecl	= g_GuildMng.GetGuild( pWar->m_Decl.idGuild );
	CGuild* pAcpt	= g_GuildMng.GetGuild( pWar->m_Acpt.idGuild );
	if( !pDecl || !pAcpt )
	{
		g_GuildMng.m_AddRemoveLock.Leave( theLineFile );
		prj.m_AddRemoveLock.Leave( theLineFile );
		return;
	}
	g_GuildWarMng.Result( pWar, pDecl, pAcpt, nType, nWptDecl, nWptAcpt );
	
	g_GuildMng.m_AddRemoveLock.Leave( theLineFile );
	prj.m_AddRemoveLock.Leave( theLineFile );
}
#endif	// __GUILDWAR

void CDPCoreClient::OnGuildLogoACK( CAr & ar, DPID, DPID, OBJID )
{
/*  // 시야안의 유저에게 로고가 변경됨을 알린다.
	u_long idGuild;
	DWORD dwLogo;

	ar >> idGuild >> dwLogo;
	TRACE("PACKETTYPE_CW_GUILDLOGO - GUILD:%d LOGO:%d\n", idGuild, dwLogo);

	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1
	g_GuildMng.m_AddRemoveLock.Enter( theLineFile );	// lock2

	CGuild* pGuild	= g_GuildMng.GetGuild( idGuild );
	if( pGuild )
	{
		pGuild->SetLogo( dwLogo );

		CUser* pUsertmp;
		CGuildMember* pMember;
		for( map<u_long, CGuildMember*>::iterator i = pGuild->m_mapPMember.begin(); i != pGuild->m_mapPMember.end(); ++i )
		{
			pMember		= i->second;
			pUsertmp	= (CUser*)prj.GetUserByID( pMember->m_idPlayer );
			if( pUsertmp )
				g_UserMng.AddSetLogo( pUsertmp, dwLogo );
		}
	}
	g_GuildMng.m_AddRemoveLock.Leave( theLineFile );	// unlock2
	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
*/
	// 전체유저에게 로고가 변경됨을 알린다.
	u_long idGuild;
	DWORD dwLogo;

	ar >> idGuild >> dwLogo;
	TRACE("PACKETTYPE_CW_GUILDLOGO - GUILD:%d LOGO:%d\n", idGuild, dwLogo);

	prj.m_AddRemoveLock.Enter( theLineFile );	
	{
		g_GuildMng.m_AddRemoveLock.Enter( theLineFile );	
		{
			CGuild* pGuild	= g_GuildMng.GetGuild( idGuild );
			if( pGuild )
				pGuild->SetLogo( dwLogo );
		}
		g_GuildMng.m_AddRemoveLock.Leave( theLineFile );	

		g_UserMng.AddSetLogo( idGuild, dwLogo );	// g_UserMng와 교착 상태를 피하기 위해서 unlock된후에 한다.
	}
	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
}

void CDPCoreClient::OnGuildContributionACK( CAr & ar, DPID, DPID, OBJID )
{
	CONTRIBUTION_CHANGED_INFO info;
	ULONG uServerID;

	ar >> uServerID;
	ar >> info;

	TRACE("PACKETTYPE_CW_GUILDCONTRIBUTION GUILD:%d idPlayer:%d dwPxpCount:%d dwPenya:%d " 
          "dwGuildPxpCount:%d dwGuildPenya:%d nGuildLevel:%d\n", 
		info.idGuild, info.idPlayer, info.dwPxpCount, info.dwPenya, 
		info.dwGuildPxpCount, info.dwGuildPenya, info.nGuildLevel);

	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1
	g_GuildMng.m_AddRemoveLock.Enter( theLineFile );	// lock2

	CGuild* pGuild	= g_GuildMng.GetGuild( info.idGuild );
	if( pGuild )
	{
		if( uServerID != ::g_uKey )		// 이 메세지의 원본서버가 아닌 경우만 update
			pGuild->SetContribution( info );	

		CUser* pUser;
		CGuildMember* pMember;
		for( map<u_long, CGuildMember*>::iterator i = pGuild->m_mapPMember.begin(); i != pGuild->m_mapPMember.end(); ++i )
		{
			pMember		= i->second;
			pUser	= (CUser*)prj.GetUserByID( pMember->m_idPlayer );
		
			if( IsValidObj( pUser ) )
				pUser->AddContribution( info );
		}
	}
	g_GuildMng.m_AddRemoveLock.Leave( theLineFile );	// unlock2
	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
}

void CDPCoreClient::OnModifyVote( CAr & ar, DPID, DPID, OBJID )
{
	u_long idVote, idGuild;
	BYTE cbOperation;
	BYTE cbExtra;

	ar >> idGuild;
	ar >> idVote;
	ar >> cbOperation;
	ar >> cbExtra;

	TRACE("PACKETTYPE_CW_MODIFYVOTE guild:%d vote:%d case:%d extra:%d\n", idGuild, idVote, cbOperation, cbExtra );

	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1
	g_GuildMng.m_AddRemoveLock.Enter( theLineFile );	// lock2

	CGuild* pGuild	= g_GuildMng.GetGuild( idGuild );
	if( pGuild )
	{
		if( pGuild->ModifyVote( idVote, cbOperation, cbExtra ) )
		{
			CUser* pUser;
			CGuildMember* pMember;
			for( map<u_long, CGuildMember*>::iterator i = pGuild->m_mapPMember.begin(); i != pGuild->m_mapPMember.end(); ++i )
			{
				pMember		= i->second;
				pUser	= (CUser*)prj.GetUserByID( pMember->m_idPlayer );
				if( IsValidObj( pUser ) ) 
					pUser->AddModifyVote( idVote, cbOperation, cbExtra );
			}
		}
	}
	g_GuildMng.m_AddRemoveLock.Leave( theLineFile );	// unlock2
	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
}

void CDPCoreClient::OnAddVoteResultACk( CAr & ar, DPID, DPID, OBJID )
{
	VOTE_INSERTED_INFO	info;
	ar >> info;

	TRACE("PACKETTYPE_CW_ADDVOTERESULT - GUILD:%d VOTE:%d\n",  info.idGuild, info.idVote);
	if( info.idVote == 0 )
		return;

	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1
	g_GuildMng.m_AddRemoveLock.Enter( theLineFile );	// lock2

	CGuild* pGuild	= g_GuildMng.GetGuild( info.idGuild );
	if( pGuild )
	{
		CUser* pUser;
		if( info.idVote )
		{
			pGuild->AddVote( info );

			CGuildMember* pMember;
			for( map<u_long, CGuildMember*>::iterator i = pGuild->m_mapPMember.begin(); i != pGuild->m_mapPMember.end(); ++i )
			{
				pMember		= i->second;
				pUser	= (CUser*)prj.GetUserByID( pMember->m_idPlayer );
				if( IsValidObj( pUser ) ) 
					pUser->AddInsertedVote( info );
			}
		}
		else
		{
			// 마스터에게 실패를 알린다.
			pUser	= (CUser*)prj.GetUserByID( pGuild->m_idMaster );
			if( IsValidObj( pUser ) ) 
				pUser->AddInsertedVote( info );
		}
	}
	g_GuildMng.m_AddRemoveLock.Leave( theLineFile );	// unlock2
	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
}

void CDPCoreClient::OnGuildNoticeACk( CAr & ar, DPID, DPID, OBJID )
{
	u_long idGuild;
	char szNotice[MAX_BYTE_NOTICE];

	ar >> idGuild;
	ar.ReadString(szNotice);
	TRACE("PACKETTYPE_CW_GUILDNOTICE - GUILD:%d Notice:%s\n", idGuild, szNotice);

	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1
	g_GuildMng.m_AddRemoveLock.Enter( theLineFile );	// lock2

	CGuild* pGuild	= g_GuildMng.GetGuild( idGuild );
	if( pGuild )
	{
		pGuild->SetNotice( szNotice );

		CUser* pUser;
		CGuildMember* pMember;
		for( map<u_long, CGuildMember*>::iterator i = pGuild->m_mapPMember.begin(); i != pGuild->m_mapPMember.end(); ++i )
		{
			pMember		= i->second;
			pUser	= (CUser*)prj.GetUserByID( pMember->m_idPlayer );
			if( IsValidObj(pUser) ) 
				pUser->AddSetNotice( idGuild, szNotice );
		}
	}
	g_GuildMng.m_AddRemoveLock.Leave( theLineFile );	// unlock2
	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
}

void CDPCoreClient::OnGuildAuthority( CAr & ar, DPID, DPID, OBJID )
{
	u_long uGuildId;
	DWORD dwAuthority[MAX_GM_LEVEL];
	
	ar >> uGuildId;

	ar.Read( dwAuthority, sizeof(dwAuthority) );
    if(ar.IsOverrun()||ar.GetRemaining()!=0||false)return;

	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1
	g_GuildMng.m_AddRemoveLock.Enter( theLineFile );	// lock2

	CGuild* pGuild	= g_GuildMng.GetGuild( uGuildId );
	if( pGuild )
	{
		memcpy( pGuild->m_adwPower, dwAuthority, sizeof(dwAuthority) );

		CUser* pUser;
		CGuildMember* pMember;
		for( map<u_long, CGuildMember*>::iterator i = pGuild->m_mapPMember.begin(); i != pGuild->m_mapPMember.end(); ++i )
		{
			pMember		= i->second;
			pUser	= (CUser*)prj.GetUserByID( pMember->m_idPlayer );
			if( IsValidObj(pUser) ) 
				pUser->AddSetGuildAuthority( dwAuthority );
		}
	}
	g_GuildMng.m_AddRemoveLock.Leave( theLineFile );	// unlock2
	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
}

void CDPCoreClient::OnGuildPenya( CAr & ar, DPID, DPID, OBJID )
{
	u_long uGuildId;
	DWORD dwType, dwPenya;

	ar >> uGuildId;
	ar >> dwType >> dwPenya;
    if(ar.IsOverrun()||ar.GetRemaining()!=0||!PartyGuildLifecycleV1::GuildSalary(dwType,dwPenya))return;

	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1
	g_GuildMng.m_AddRemoveLock.Enter( theLineFile );	// lock2
	
	CGuild* pGuild	= g_GuildMng.GetGuild( uGuildId );
	if( pGuild )
	{
		pGuild->m_adwPenya[dwType] = dwPenya;
		CUser* pUser;
		CGuildMember* pMember;
		for( map<u_long, CGuildMember*>::iterator i = pGuild->m_mapPMember.begin(); i != pGuild->m_mapPMember.end(); ++i )
		{
			pMember		= i->second;
			pUser	= (CUser*)prj.GetUserByID( pMember->m_idPlayer );
			if( IsValidObj(pUser) ) 
				pUser->AddSetGuildPenya( dwType, dwPenya );
		}
	}
	g_GuildMng.m_AddRemoveLock.Leave( theLineFile );	// unlock2
	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
}

void CDPCoreClient::OnGuildRealPenya( CAr & ar, DPID, DPID, OBJID )
{
	u_long uGuildId;
	int nGoldGuild;
	ar >> uGuildId >> nGoldGuild;

	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1
	g_GuildMng.m_AddRemoveLock.Enter( theLineFile );	// lock2
	
	CGuild* pGuild	= g_GuildMng.GetGuild( uGuildId );
	if( pGuild )
	{
		if( !(g_eLocal.GetState( ENABLE_GUILD_INVENTORY )) )
		{
			pGuild->m_nGoldGuild = nGoldGuild;
		}

		CUser* pUser;
		CGuildMember* pMember;
		for( map<u_long, CGuildMember*>::iterator i = pGuild->m_mapPMember.begin(); i != pGuild->m_mapPMember.end(); ++i )
		{
			pMember		= i->second;
			pUser	= (CUser*)prj.GetUserByID( pMember->m_idPlayer );
			if( IsValidObj(pUser) ) 
			{
				pUser->AddGuildRealPenya( nGoldGuild, pMember->m_nMemberLv );
			}				
		}
	}
	g_GuildMng.m_AddRemoveLock.Leave( theLineFile );	// unlock2
	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1	
}

void CDPCoreClient::OnChangeGuildJobLevel( CAr & ar, DPID, DPID, OBJID )
{
	u_long uidGuild, uidPlayer;
	LONG nJob, nLevel;

	ar >> uidGuild >> uidPlayer >> nJob >> nLevel;
	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1
	g_GuildMng.m_AddRemoveLock.Enter( theLineFile );	// lock2
	
	CGuild* pGuild	= g_GuildMng.GetGuild( uidGuild );
	if( pGuild && pGuild->IsMember( uidPlayer ) )
	{
		CGuildMember* pMember;
		pMember = pGuild->GetMember( uidPlayer );
		if( pMember )
		{
			pMember->m_nJob = nJob;
			pMember->m_nLevel = nLevel;
		}

		CUser* pUser;
		for( map<u_long, CGuildMember*>::iterator i = pGuild->m_mapPMember.begin(); i != pGuild->m_mapPMember.end(); ++i )
		{
			pMember		= i->second;
			pUser	= (CUser*)prj.GetUserByID( pMember->m_idPlayer );
			if( IsValidObj(pUser) ) 
			{
				pUser->AddChangeGuildJobLevel( uidPlayer, nJob, nLevel );
			}				
		}
	}
	g_GuildMng.m_AddRemoveLock.Leave( theLineFile );	// unlock2
	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1	

}

void CDPCoreClient::OnGuildSetName( CAr & ar, DPID, DPID, OBJID )
{
    u_long idGuild=0;char name[MAX_G_NAME]={};
    ar>>idGuild;ar.ReadString(name,sizeof(name));
#ifdef __J0524
    u_long idPlayer=0;BYTE nId=0xff,nError=0;
    ar>>idPlayer>>nId>>nError;
#endif
    if(ar.IsOverrun()||ar.GetRemaining()!=0||!idGuild)return;
#ifdef __J0524
    // A matched candidate accepts only non-item legacy administrative
    // broadcasts. The future durable scroll receipt has its own protocol.
    if(nId!=0xff||nError!=0)return;
#endif
    CMclAutoLock project(prj.m_AddRemoveLock);
    CMclAutoLock guilds(g_GuildMng.m_AddRemoveLock);
    CGuild* guild=g_GuildMng.GetGuild(idGuild);
    if(guild&&strcmp(guild->m_szGuild,name)!=0)
        g_GuildMng.SetName(guild,name);
}

void CDPCoreClient::OnGuildMsgControl( CAr & ar, DPID, DPID, OBJID )
{
	if ( !g_eLocal.GetState( ENABLE_GUILD_INVENTORY ) )
	{
		GUILD_MSG_HEADER	Header;
		DWORD				dwPenya;
		BYTE				cbCloak;

		memset( &Header, 0, sizeof(Header) );
		ar.Read( &Header, sizeof(GUILD_MSG_HEADER));
		if( ar.IsOverrun() ) return;
		ar >> dwPenya;
		if( ar.IsOverrun() ) return;
		ar >> cbCloak;
		if( ar.IsOverrun() ) return;		// 망토의 경우 

		g_GuildMng.m_AddRemoveLock.Enter( theLineFile );	// lock2

		CGuild* pGuild	= g_GuildMng.GetGuild( Header.HeadASub );
		if( pGuild )
		{
			CGuildMember*	pMember;
			CUser*			pUsertmp;
			for( map<u_long, CGuildMember*>::iterator i = pGuild->m_mapPMember.begin();	i != pGuild->m_mapPMember.end(); ++i )
			{
				pMember		= i->second;
				pUsertmp	= (CUser*)prj.GetUserByID( pMember->m_idPlayer );
				if( IsValidObj( pUsertmp ) ) 
				{
					pUsertmp->AddGetGoldGuildBank( dwPenya, 2, pMember->m_idPlayer, cbCloak );	// 2는 업데이트 해야할 클라이게
				}
			}
		}

		g_GuildMng.m_AddRemoveLock.Leave( theLineFile );	// lock2
	}
}

// g_GuildMng의 LOCK을 외부에서 걸어야 한다.
BOOL CDPCoreClient::Contribute( CUser* pUser, DWORD dwPxpCount, DWORD dwPenya )
{
	u_long idGuild, idPlayer;
	idGuild = pUser->m_idGuild;
	idPlayer = pUser->m_idPlayer;

	CGuild* pGuild = g_GuildMng.GetGuild( idGuild );
	if( pGuild == NULL )
		return FALSE;

	CGuildMember* pGuildMember = pGuild->GetMember( idPlayer );
	if( pGuildMember == NULL )
		return FALSE;
		

	int nLastGuildLv = pGuild->m_nLevel;	// 길드 레벨업을 판단하기 위하여 저장
	if( pGuild->AddContribution( dwPxpCount, dwPenya, idPlayer ) == FALSE )
		return FALSE;




	CONTRIBUTION_CHANGED_INFO info;

	info.idGuild		= idGuild;
	info.idPlayer		= idPlayer;
	info.dwPxpCount		= dwPxpCount;
	info.dwPenya		= dwPenya;
	info.dwGuildPxpCount= pGuild->m_dwContributionPxp;
	info.dwGuildPenya	= pGuild->m_nGoldGuild;
	info.nGuildLevel	= pGuild->m_nLevel;

	if( nLastGuildLv < pGuild->m_nLevel )	// 길드 레벨업
	{
		g_dpDBClient.SendGuildContribution( info, 1, pGuildMember->m_nLevel );
	}
	else
	{
		g_dpDBClient.SendGuildContribution( info, 0, pGuildMember->m_nLevel );
	}
	

	{
		BEFORESENDDUAL( ar, PACKETTYPE_WC_GUILDCONTRIBUTION, DPID_UNKNOWN, DPID_UNKNOWN );
		ar << ::g_uKey;
		ar << info;
		SEND( ar, this, DPID_SERVERPLAYER );
	}
	return TRUE;
}

// 길드 스탯변경 요청 
BOOL CDPCoreClient::SendGuildStat( CUser* pUser, GUILD_STAT stat, DWORD data )
{
	BOOL bResult = TRUE;

	switch (stat)
	{
	case GUILD_STAT_LOGO:		// 로고 변경 
		{
			BEFORESENDDUAL( ar, PACKETTYPE_WC_GUILDLOGO, DPID_UNKNOWN, DPID_UNKNOWN );
			ar << pUser->m_idGuild << pUser->m_idPlayer << data;	
			SEND( ar, this, DPID_SERVERPLAYER );
		}
		break;

	case GUILD_STAT_PXPCOUNT:
		g_GuildMng.m_AddRemoveLock.Enter( theLineFile );	
		bResult =  Contribute( pUser, data, 0 );
		g_GuildMng.m_AddRemoveLock.Leave( theLineFile );	
		break;

	case GUILD_STAT_PENYA:
		g_GuildMng.m_AddRemoveLock.Enter( theLineFile );	
		bResult = Contribute( pUser, 0, data );
		g_GuildMng.m_AddRemoveLock.Leave( theLineFile );	
		break;

	case GUILD_STAT_NOTICE:		// 공지사항 변경 
		{
			BEFORESENDDUAL( ar, PACKETTYPE_WC_GUILDNOTICE, DPID_UNKNOWN, DPID_UNKNOWN );
			ar << pUser->m_idGuild << pUser->m_idPlayer;
			
			// 128바이트보다 큰 경우를 예방하기 위해서 버퍼에 복사한 후에 send
			char szNotice[MAX_BYTE_NOTICE];
			strncpy(szNotice, (char *)data, MAX_BYTE_NOTICE);
			szNotice[MAX_BYTE_NOTICE-1] = '\0';

			ar.WriteString(szNotice);	
			SEND( ar, this, DPID_SERVERPLAYER );
		}
		break;
	default:
		ASSERT( 0 );
	}

	return bResult;
}

void CDPCoreClient::SendGuildGetPay( u_long uGuildId, DWORD nGoldGuild )
{
	BEFORESENDDUAL( ar, PACKETTYPE_GUILD_DB_REALPENYA, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << uGuildId << nGoldGuild;
	SEND( ar, this, DPID_SERVERPLAYER );		
}
#endif	// __NEWGUILD

/*
void CDPCoreClient::OnSetPointParam( CAr & ar, DPID, DPID, OBJID objid )
{
	CUser* pUser;
//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter();	// lock
	
	pUser	= prj.GetUser( objid );
	if( IsValidObj( (CObj*)pUser ) )
	{
		int nParam, nVal;
		ar >> nParam >> nVal;
		pUser->SetPointParam( nParam, nVal );
	}

	prj.m_AddRemoveLock.Leave();	// unlock
}
*/

void CDPCoreClient::OnSetFriendState( CAr & ar, DPID, DPID, OBJID )
{
	CUser* pUser;
	u_long uidPlayer;
	DWORD dwState;
	ar >> uidPlayer >> dwState;
//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1
	
	pUser	= (CUser*)prj.GetUserByID( uidPlayer );
	if( IsValidObj( pUser ) )
		pUser->m_Messenger.m_dwMyState = dwState;

	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
}

#ifdef __S1008_BUG_MESSENGER
void CDPCoreClient::OnFriendInterceptState( CAr & ar, DPID, DPID, OBJID )
{
	u_long uidPlayer;
	u_long uidFriend;
	ar >> uidPlayer >> uidFriend;
	
	CUser* pUser, *pUserFriend;
	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1

	pUser = (CUser*)prj.GetUserByID( uidPlayer );
	pUserFriend = (CUser*)prj.GetUserByID( uidFriend );

	if( IsValidObj( pUser ) == FALSE )
	{
		prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
		return;
	}

	pUser->Lock( theLineFile );	// lock2
	LPFRIEND pFriend	= pUser->m_Messenger.GetFriend( uidFriend );
	if( pFriend )
	{
		if( pFriend->dwState == FRS_BLOCK )	// 차단상태
		{
			// 차단해제를 하려고함 :: 차단해제를 하면 그넘의 상태를 가지고 와서 나에게만 보내면 됨 : 나한테만 보내줌
			if( pUserFriend )
			{
				pFriend->dwState	= pUserFriend->m_Messenger.m_dwMyState;
			}
			else
			{
				pFriend->dwState	= FRS_OFFLINE;
			}
			
			LPFRIEND pDFriend = pUser->m_Messenger.GetDefferntFriend( uidFriend );
			if( pDFriend )
			{
				pDFriend->dwState = 0;
			}

		}
		else	// 차단해제 상태
		{
			// 차단을 하려고함 :: 나는 그넘을 블럭상태라고 나에게 보내주고 그넘에게는 나를 로그아웃이라고 함 : 나에게 보내주고 그넘한태두 보내줌
			pFriend->dwState	= FRS_BLOCK;
			LPFRIEND pDFriend = pUser->m_Messenger.GetDefferntFriend( uidFriend );
			if( pDFriend )
			{
				pDFriend->dwState = FRS_BLOCK;
			}
		}
		pFriend->bSave = TRUE;
	}
	
	pUser->Unlock( theLineFile );	// unlock2
	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
}
#endif // __S1008_BUG_MESSENGER

void CDPCoreClient::OnFriendChangeJob( CAr & ar, DPID, DPID, OBJID )
{
	u_long uFriendid[512];
	int nCountFriend = 0;
	CUser* pUser;
	u_long uidPlayer;
	int nJob;
	ar >> uidPlayer >> nJob;
//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1
	
	pUser = (CUser*)prj.GetUserByID( uidPlayer );
	if( IsValidObj( pUser ) )
	{
		pUser->Lock( theLineFile );	// lock2
		for( C2FriendPtr::iterator i = pUser->m_Messenger.m_adifferntFriend.begin() ; i != pUser->m_Messenger.m_adifferntFriend.end() ; i++ )
		{
			LPFRIEND pFriend = (LPFRIEND)i->second;
			if( pFriend )
			{
				uFriendid[nCountFriend] = pFriend->dwUserId;
				nCountFriend++;
			}
		}
		pUser->Unlock( theLineFile );	// unlock2

		int j = 0;
	for( j = 0 ; j < nCountFriend ; j++ )
		{
			CUser* pPlayFriend = (CUser*)prj.GetUserByID( uFriendid[j] );
			if( IsValidObj( pPlayFriend ) )
			{
				pPlayFriend->Lock( theLineFile );	// lock3
				LPFRIEND pFriendbuf = pPlayFriend->m_Messenger.GetFriend( uidPlayer );
				if( pFriendbuf )
				{
					pFriendbuf->bSave = TRUE;
					pFriendbuf->nJob = nJob;
				}
				pPlayFriend->Unlock( theLineFile );	// unlock3

				pPlayFriend->AddFriendChangeJob( uidPlayer, nJob );
			}
		}		
	}

	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
}

void CDPCoreClient::OnPartyChangeLeader( CAr & ar, DPID, DPID, OBJID )
{
	u_long uPartyId, idChangeLeader;
	ar >> uPartyId >> idChangeLeader;
	
	CParty* pParty;
//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
//	CMclAutoLock	Lock2( g_PartyMng.m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1
	g_PartyMng.m_AddRemoveLock.Enter( theLineFile );	// lock2

	pParty	= g_PartyMng.GetParty( uPartyId );
	if( pParty )
	{
		pParty->ChangeLeader( idChangeLeader );

		CUser* pMember;
		int i = 0;
for( i = 0; i < pParty->m_nSizeofMember; i++ )
		{
			pMember		= (CUser*)prj.GetUserByID( pParty->m_aMember[i].m_uPlayerId );
			if( IsValidObj( pMember ) )
				pMember->AddPartyChangeLeader( idChangeLeader );
		}
	}

	g_PartyMng.m_AddRemoveLock.Leave( theLineFile );	// unlock2
	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
}

#ifdef __S0420
void CDPCoreClient::OnReNewEvent( CAr & ar, DPID, DPID, OBJID )
{
}
#endif // __S0420

#ifdef __S1012_SHOPCOST
void CDPCoreClient::OnGameRate( CAr & ar, DPID, DPID, OBJID )
{
	FLOAT fRate;
	BYTE nFlag;
	ar >> fRate;
	ar >> nFlag;
	switch( nFlag )
	{
	case GAME_RATE_SHOPCOST:
		{
			prj.m_fShopCost = fRate;
		}
		break;
	case GAME_RATE_ITEMDROP:
		{
			prj.m_fItemDropRate = fRate;
		}
		break;
	case GAME_RATE_GOLDDROP:
		{
			prj.m_fGoldDropRate = fRate;
		}
		break;
	case GAME_RATE_MONSTEREXP:
		{
			prj.m_fMonsterExpRate = fRate;
		}
		break;
	case GAME_RATE_MONSTERHIT:
		{
			prj.m_fMonsterHitRate = fRate;
		}
		break;
	case GAME_RATE_X3:
		{
			prj.m_fItemDropRate = fRate;
			prj.m_fGoldDropRate = fRate;
			prj.m_fMonsterExpRate = fRate;
		}
		break;
	}
}

void CDPCoreClient::OnSetMonsterRespawn( CAr & ar, DPID, DPID, OBJID )
{
	u_long uidPlayer;
	DWORD dwMonsterID;
	DWORD dwRespawnNum;
	DWORD dwAttackNum;
	DWORD dwRect;
	DWORD dwRespawnTime;
	BOOL  bFlying;
	ar >> uidPlayer;
	ar >> dwMonsterID >> dwRespawnNum >> dwAttackNum >> dwRect >> dwRespawnTime;
	ar >> bFlying;

	D3DXVECTOR3 vPos;
	CWorld* pWorld = NULL;
	
	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1
	CUser* pUser	= (CUser*)prj.GetUserByID( uidPlayer );
	if( IsValidObj( (CObj*)pUser ) )
	{
		vPos = pUser->GetPos();
		pWorld = pUser->GetWorld();
	}
	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1


	if( pWorld != NULL )
	{
		g_WorldMng.m_AddRemoveLock.Enter( theLineFile );	// lock1
		CRespawnInfo ri;
		ri.m_dwType = OT_MOVER;
		ri.m_dwIndex = dwMonsterID;
		ri.m_cb = dwRespawnNum;
		ri.m_nActiveAttackNum = dwAttackNum;
		if( bFlying )
			ri.m_vPos = vPos;
		ri.m_rect.left = vPos.x - dwRect;
		ri.m_rect.right = vPos.x + dwRect;
		ri.m_rect.top = vPos.z - dwRect;
		ri.m_rect.bottom = vPos.z + dwRect;
		ri.m_uTime = dwRespawnTime;
		ri.m_cbTime = 0;
		
        int added;
#ifdef __V050426_REMOVERESPAWN
        added=pWorld->m_respawner.Add(ri,RESPAWNTYPE_BACKEND);
#elif defined(__S1108_BACK_END_SYSTEM)
        added=pWorld->m_respawner.Add(ri,TRUE);
#else
        added=pWorld->m_respawner.Add(ri);
#endif
        if (added<0)
        { g_WorldMng.m_AddRemoveLock.Leave(theLineFile);pUser->AddText("ERROR SetMonsterRespawn: respawn list is full or invalid.");return; }
		g_WorldMng.m_AddRemoveLock.Leave( theLineFile );	// unlock1
		
		char chMessage[512] = {0,};
		sprintf( chMessage, "Add Respwan MonsterID = %d(%d/%d) Rect(%d, %d, %d, %d) Time = %d", 
			ri.m_dwIndex, ri.m_cb, ri.m_nActiveAttackNum, ri.m_rect.left, ri.m_rect.right, ri.m_rect.top, ri.m_rect.bottom, ri.m_uTime );
		pUser->AddText( chMessage );
		
	}
}
#endif // __S1012_SHOPCOST

void CDPCoreClient::OnSetItemEvent( CAr & ar, DPID, DPID, OBJID )
{
#ifdef __S0420
	u_long uidPlayer;
	int nStartYear, nStartMonth, nStartDay, nStartHour, nEndYear, nEndMonth, nEndDay, nEndHour;
	ar >> uidPlayer;
	ar >> nStartYear >> nStartMonth >> nStartDay >> nStartHour >> nEndYear >> nEndMonth >> nEndDay >> nEndHour;

	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1
	CUser* pUser	= (CUser*)prj.GetUserByID( uidPlayer );
	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1

	if( IsValidObj( (CObj*)pUser ) )
	{
		prj.m_tReNewEventStartTime = CTime::CTime( nStartYear, nStartMonth, nStartDay, nStartHour, 0, 0 );
		prj.m_tReNewEventEndTime = CTime::CTime( nEndYear, nEndMonth, nEndDay, nEndHour, 0, 0 );
		char chMessage[512] = {0,};
		sprintf( chMessage, "SetItemEvent %d/%d/%d %d ~ %d/%d/%d %d" , 
			prj.m_tReNewEventStartTime.GetYear(), prj.m_tReNewEventStartTime.GetMonth(), prj.m_tReNewEventStartTime.GetDay(), prj.m_tReNewEventStartTime.GetHour(),
			prj.m_tReNewEventEndTime.GetYear(), prj.m_tReNewEventEndTime.GetMonth(), prj.m_tReNewEventEndTime.GetDay(), prj.m_tReNewEventEndTime.GetHour() );
		pUser->AddText( chMessage );
	}
#endif // __S0420
}

#ifdef __INSTANCE_DUNGEON
void CDPCoreClient::SendRuneq( DWORD dwWorldId, DWORD dwAddId )
{
	BEFORESENDDUAL( ar, PACKETTYPE_RUNEQ, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << dwWorldId << dwAddId;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPCoreClient::OnRuneq( CAr & ar, DPID, DPID, DPID )
{
	DWORD dwWorldId, dwAddId;
	ar >> dwWorldId >> dwAddId;
	
	g_WorldMng.m_AddRemoveLock.Enter( theLineFile );
	CWorld* pWorld	= g_WorldMng.Add( dwWorldId, dwAddId );
	pWorld->LoadObject();
	pWorld->LoadRegion();
	g_ThreadMng.AddProcessingThread( pWorld );
	SendRuneq( dwWorldId, pWorld->GetID() );
	g_WorldMng.m_AddRemoveLock.Leave( theLineFile );
}
#endif	// __INSTANCE_DUNGEON


#ifdef __NPP_050308
// 코어서버로부터 리스트를 받을 때 
void CDPCoreClient::OnCWWantedList( CAr & ar, DPID, DPID, DPID )
{
	CWantedListSnapshot& wantedListSnapshot = CWantedListSnapshot::GetInstance();
	wantedListSnapshot.Read( ar );
}

// 코어서버로 부터 현상금을 받을 때 
void CDPCoreClient::OnCWWantedReward( CAr & ar, DPID, DPID, DPID )
{
	u_long		idPlayer, idAttacker;
	__int64		nGold;
	DWORD		dwWorldID;
	D3DXVECTOR3 vPos;

	ar >> idPlayer >> idAttacker >> nGold >> dwWorldID >> vPos;

	CWorld* pWorld	= g_WorldMng.GetWorld( dwWorldID );
	if( !pWorld )
	{
		Error( "OnCWWantedReward cannot found world.\n", dwWorldID );
		return;
	}

	// raiders_test
	int nDrop = 0;
	while( nGold > 0 )
	{
		if( nGold > MAX_GOLD_REWARD )
			nDrop = MAX_GOLD_REWARD;
		else
			nDrop = nGold;
		
		nGold -= nDrop;

		CItemElem* pItemElem	= new CItemElem;
		pItemElem->m_dwItemType	= ITYPE_ITEM;
		pItemElem->m_dwItemId	= II_GOLD_REWARD;
		pItemElem->m_nItemNum	= 0;					// 보통 돈 계열에서 사용되는 변수지만 II_GOLD_REWARD는 사용하지 않는다.
		pItemElem->m_nHitPoint  = nDrop;				// II_GOLD_REWARD는 여기서 사용한다. 

		CItem* pItem			= new CItem;
		pItem->m_pItemBase		= pItemElem;
		pItem->SetIndex( D3DDEVICE, pItemElem->m_dwItemId );
		pItem->SetPos( vPos );
		pItem->SetAngle( (float)xRandom( 360 ) );

//		{
//			prj.m_AddRemoveLock.Enter( theLineFile );
//			CUser* pAttacker = g_UserMng.GetUserByPlayerID( idAttacker );
//			if( IsValidObj( pAttacker ) )
//				pItem->SetOwner( pAttacker->GetId() );	
//			prj.m_AddRemoveLock.Leave( theLineFile );
//		}

		pWorld->AddObj( pItem, TRUE );
	}
}

// 코어서버에 현상금을 누적 요청
void CDPCoreClient::SendWCWantedGold( LPCTSTR szPlayer, u_long idPlayer, int nGold, LPCTSTR szMsg, LPCTSTR szPoster )
{
	BEFORESENDDUAL( ar, PACKETTYPE_WC_WANTED_GOLD, DPID_UNKNOWN, DPID_UNKNOWN );
	ar.WriteString( szPlayer );
	ar << idPlayer << nGold;
	ar.WriteString( szMsg );
    ar.WriteString(szPoster);

	SEND( ar, this, DPID_SERVERPLAYER );
}

// 코어서버에 (현상금얻기 & 현상금 clear) 요청  
void CDPCoreClient::SendWCWantedReward( u_long idPlayer, u_long idAttacker, LPCTSTR szAttacker, DWORD dwWorldID, const D3DXVECTOR3& vPos )
{
	BEFORESENDDUAL( ar, PACKETTYPE_WC_WANTED_REWARD, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << idPlayer << idAttacker << dwWorldID << vPos;
	ar.WriteString( szAttacker );
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPCoreClient::SendSetPartyDuel( u_long idParty1, u_long idParty2, BOOL bDuel )
{
	BEFORESENDDUAL( ar, PACKETTYPE_SETPARTYDUEL, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << idParty1 << idParty2 << bDuel;
	SEND( ar, this, DPID_SERVERPLAYER );
}
#endif // __NPP_050308

#ifdef __J0519
void CDPCoreClient::OnSetPlayerName( CAr& ar, DPID, DPID, OBJID )
{
	u_long idPlayer;
	char lpszPlayer[MAX_PLAYER]	= { 0, };
	DWORD dwData;
	BOOL f;

	ar >> idPlayer;
    ar.ReadString(lpszPlayer,sizeof(lpszPlayer));
    ar>>dwData>>f;
    if(ar.IsOverrun()||ar.GetRemaining()!=0||!idPlayer||(f!=FALSE&&f!=TRUE)||
       (f&&!GameNamePolicyV1::Valid(lpszPlayer)))return;
    WORD wId	= LOWORD( dwData );
	WORD wMode	= HIWORD( dwData );

	char lpOutputString[256]	= { 0, };
	sprintf( lpOutputString, "WORLDSERVER.EXE\t// %d\t// %s\t// %08x\t// %d", idPlayer, lpszPlayer, dwData, f );
	OutputDebugString( lpOutputString );

    CMclAutoLock managerLock(g_UserMng.m_AddRemoveLock);
    prj.m_AddRemoveLock.Enter(theLineFile);
    CUser* pUser=(CUser*)prj.GetUserByID(idPlayer);
    if(!IsValidObj(pUser)){
        auto departing=g_UserMng.m_expPendingDeletes.find(idPlayer);
        if(departing!=g_UserMng.m_expPendingDeletes.end())pUser=departing->second;
    }
    if(pUser){
        pUser->Lock(theLineFile);
        if(!pUser->m_playerRenamePending||pUser->m_playerRenameData!=dwData||
           (f&&pUser->m_playerRenameDesired!=lpszPlayer)){
            pUser->Unlock(theLineFile);prj.m_AddRemoveLock.Leave(theLineFile);return;
        }
        CItemElem* reserved=wId==0xffff?NULL:pUser->m_Inventory.GetAtId(wId);
        const bool exact=reserved&&reserved->m_dwItemId==II_SYS_SYS_SCR_CHANAM&&
            reserved->m_dwSerialNumber==pUser->m_playerRenameSerial&&reserved->m_bOnQuerying&&reserved->m_nItemNum>0;
        if(f&&wId!=0xffff&&!exact){
            WriteError("PLAYER_RENAME_LOCAL_SCROLL_MISMATCH owner=%u",idPlayer);
            pUser->m_expStateReady=FALSE;
            pUser->Unlock(theLineFile);prj.m_AddRemoveLock.Leave(theLineFile);return;
        }
        if( f )
		{
			if( wMode )
			{
				pUser->SetMode( QUERYSETPLAYERNAME_MODE );
				g_UserMng.AddModifyMode( pUser );
			}
			pUser->SetName( lpszPlayer );
            if(exact){
                reserved->m_bOnQuerying=FALSE;
                pUser->UpdateItem(ITYPE_ITEM,wId,UI_NUM,reserved->m_nItemNum-1);
            }
		}
		else
		{
            if(exact)reserved->m_bOnQuerying=FALSE;
			pUser->AddDefinedText( TID_DIAG_0034 );
		}
        pUser->m_playerRenamePending=false;pUser->m_playerRenameData=0;
        pUser->m_playerRenameSerial=0;pUser->m_playerRenameDesired.clear();
        if(pUser->GetWorld()){
            pUser->m_expDirty=TRUE;pUser->m_expDirtyWorld=pUser->GetWorld()->GetID();
            pUser->m_expDirtyPos=pUser->GetPos();pUser->m_expDirtyLogout=pUser->m_expLogoutPending;
            pUser->m_expRetryTick=GetTickCount();
        }
        pUser->Unlock(theLineFile);
    }
	if( f )
	{
		char lpOutputString[128]	= { 0, };
		sprintf( lpOutputString, "WORLDSERVER.EXE\tPACKETTYPE_QUERYSETPLAYERNAME\t//%d:%s\t-%08x", idPlayer, lpszPlayer, dwData );
		OutputDebugString( lpOutputString );
//		char* lpszOldPlayer	= prj.GetPlayerString( idPlayer );
//		if( lpszOldPlayer )
//			CWantedListSnapshot::GetInstance().Rename( lpszOldPlayer, lpszPlayer );
		prj.RemovePlayerID( idPlayer );
		prj.SetPlayerID( idPlayer, lpszPlayer );
	}
	prj.m_AddRemoveLock.Leave( theLineFile );
}
#endif	// __J0519

#ifdef __J0524
void CDPCoreClient::SendQuerySetGuildName( u_long idPlayer, u_long, const char*, BYTE )
{
    CUser* actor=(CUser*)prj.GetUserByID(idPlayer);
    if(IsValidObj(actor)&&actor->m_dwAuthorization>=AUTH_GAMEMASTER)
        actor->AddText("Guild rename is excluded from this test build. No item was consumed.");
}

#endif	// __J0524

#ifdef __J0601
void CDPCoreClient::SendSetSnoop(u_long idPlayer,u_long idSnoop,BOOL bRelease)
{
    CMclAutoLock lock(prj.m_AddRemoveLock);
    CUser* actor=(CUser*)prj.GetUserByID(idSnoop);
    if (!IsValidObj(actor)) return;
    if (actor->m_dwAuthorization<AUTH_GAMEMASTER)
    { actor->AddText("ERROR GM command: insufficient authority."); return; }
    if (actor->m_commandSession<=0 || !actor->m_commandRevision)
    { actor->AddText("ERROR GM query: player session is not ready."); return; }
    BEFORESENDDUAL(out,PACKETTYPE_SETSNOOP,DPID_UNKNOWN,DPID_UNKNOWN);
    out << idPlayer << idSnoop << bRelease << actor->m_dwAuthKey << actor->m_commandSession << actor->m_commandRevision;
    SEND(out,this,DPID_SERVERPLAYER);
}

void CDPCoreClient::SendChat( u_long idPlayer1, u_long idPlayer2, const char* lpszChat )
{
	BEFORESENDDUAL( ar, PACKETTYPE_CHAT, DPID_UNKNOWN, DPID_UNKNOWN );
	ar << idPlayer1 << idPlayer2;
	ar.WriteString( lpszChat );
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPCoreClient::OnSetSnoop(CAr& ar,DPID,DPID userId,OBJID)
{
    u_long idPlayer,idSnoop; BOOL release; DWORD auth,handoff; __int64 session;
    ar >> idPlayer >> idSnoop >> release >> auth >> session >> handoff;
    if (ar.IsOverrun() || ar.GetRemaining()!=0 || (release!=FALSE && release!=TRUE)) return;
    CMclAutoLock lock(prj.m_AddRemoveLock);
    CUser* user=(CUser*)prj.GetUserByID(idPlayer);
    if (!IsValidObj(user) || !user->GetWorld() || user->m_dpidUser!=userId ||
        g_UserMng.GetUser(user->m_dpidCache,userId)!=user || user->m_dwAuthKey!=auth ||
        user->m_commandSession!=session || user->m_commandRevision!=handoff) return;
    user->m_idSnoop=release?0:idSnoop;
}


void CDPCoreClient::SendSetSnoopGuild(u_long idGuild,BOOL bRelease,u_long operatorId)
{
    CMclAutoLock lock(prj.m_AddRemoveLock);
    CUser* actor=(CUser*)prj.GetUserByID(operatorId);
    if (!IsValidObj(actor)) return;
    if (actor->m_dwAuthorization<AUTH_GAMEMASTER)
    { actor->AddText("ERROR GM command: insufficient authority."); return; }
    if (actor->m_commandSession<=0 || !actor->m_commandRevision)
    { actor->AddText("ERROR GM query: player session is not ready."); return; }
    BEFORESENDDUAL(out,PACKETTYPE_SETSNOOPGUILD,DPID_UNKNOWN,DPID_UNKNOWN);
    out << idGuild << bRelease << operatorId << actor->m_dwAuthKey << actor->m_commandSession << actor->m_commandRevision;
    SEND(out,this,DPID_SERVERPLAYER);
}
#endif	// __J0601
void CDPCoreClient::SendGMCommandResult(const GMCommand::Context& context,BYTE status,DWORD committingHandoff)
{
    if (!GMCommand::Valid(context) || status>GMCommand::REQUESTED) return;
    BEFORESENDDUAL(out,PACKETTYPE_GM_COMMAND_RESULT,DPID_UNKNOWN,DPID_UNKNOWN);
    GMCommand::Write(out,context);
    out << status << committingHandoff << ::g_uKey;
    SEND(out,this,DPID_SERVERPLAYER);
}

void CDPCoreClient::OnGMCommandFeedback(CAr& ar,DPID,DPID userId,OBJID)
{
    BYTE kind,status; __int64 request,session; u_long operatorId,subjectId; DWORD auth,handoff;
    ar >> kind >> status >> request >> operatorId >> auth >> session >> handoff >> subjectId;
    if (ar.IsOverrun() || ar.GetRemaining()!=0 || kind<GMCommand::SUMMON || kind>GMCommand::KICK ||
        status>GMCommand::REQUESTED || request<=0) return;
    CMclAutoLock lock(prj.m_AddRemoveLock);
    CUser* user=(CUser*)prj.GetUserByID(operatorId);
    if (!IsValidObj(user) || user->m_dpidUser!=userId ||
        g_UserMng.GetUser(user->m_dpidCache,userId)!=user || user->m_dwAuthKey!=auth ||
        user->m_commandSession!=session || user->m_commandRevision!=handoff ||
        request<=user->m_lastGMFeedbackRequest) return;
    user->m_lastGMFeedbackRequest=request;
    user->NotifyGMCommandResult(kind,status,subjectId);
}
