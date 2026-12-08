#include "stdafx.h"
#include "MonsterCollectionSummonV1.h"
extern int g_nMoonEventKind;
extern DWORD g_dwMoonEventEndTick;
extern void SetMoonEventKind( int kind );
extern void ResetMoonVisual();
#include "defineText.h"
#include "defineSound.h"
#include "defineItem.h"
#include "defineSkill.h"
#include "appdefine.h"
#include "dploginclient.h"
#include "dpCertified.h"
#include "dpclient.h"
#include "SkillRedistributionNativeV1.h"
#include "MsgHdr.h"
#include "AntiCheatClientGlue.h"	// anti-cheat phase 2
#include "dialogmsg.h"
#include "misc.h"
#include "defineObj.h" 
//#include "WndMessage.h"
#include "wndmessenger.h"
#include "WndQuest.h" 
#include "mover.h"
#include "Ship.h"
#include "Sfx.h"

#include "..\_UnhandledException\ExceptionHandler.h"
#include "wndvendor.h"

#include "..\_Network\ErrorCode.h"

#ifdef __DUNGEON_1118
#include "CommonCtrl.h"
#endif //__DUNGEON_1118


#ifdef __SCHOOL0701
#include "eveschool.h"
#endif	// __SCHOOL0701

#ifdef __INSTANCE_DUNGEON
#include "serverdesc.h"
#endif	// __INSTANCE_DUNGEON

#ifdef __DUNGEON_1118
#include "yUtil.h"
extern CFLASH g_Flash;
#endif //__DUNGEON_1118


BOOL	s_f	= FALSE;

extern	CDPCertified	g_dpCertified;
extern	CDPLoginClient	g_dpLoginClient;

#include "party.h"
extern	CParty g_Party;
//extern	CPartyMng	g_PartyMng;
#include "wndpartyconfirm.h"

#include "WndDuelConfirm.h"

#include "Environment.h"
extern	CEnvironment	g_Environment;

#ifdef __NEWGUILD
#include "guild.h"
#include "guildwar.h"
#include "Wndguildvote.h"
extern	CGuildMng	g_GuildMng;
extern	CGuildWarMng	g_GuildWarMng;
#endif	// __NEWGUILD

#ifdef __S0920_CHATTING
#include "Chatting.h"
extern	CChatting g_Chatting;
#endif // __S0920_CHATTING

#include "WndFriendConfirm.h"

#include "WndPartyChangeTroup.h"
#include "WndElementChangeV1.h"
#include "WndGuildName.h"
#include "GuildRenameTransactionV1.h"
#include "WndMessageBox.h"

BOOL fJoin	= FALSE;

CDPClient::CDPClient()
{
    m_collectionStatus=MonsterCollectionV1::MakeStatus(MonsterCollectionV1::Empty(0),0,0);
    m_looterStatus=LooterPetSettingsV1::Status{};m_looterHidden=false;
	m_expBoxMarkerActive=FALSE; m_expBoxMarkerWorld=0; m_expBoxMarkerOwner=0; m_expBoxMarkerPos=D3DXVECTOR3(0,0,0);
#ifdef __VOICE_CONTROL_V1
    ZeroMemory(m_voiceBindToken,sizeof(m_voiceBindToken));
    m_voiceBindLifetimeMs=0; m_voiceBindAvailable=FALSE;
#endif

	BEGIN_MSG;
	ON_MSG( PACKETTYPE_JOIN, &CDPClient::OnJoin );
	ON_MSG( PACKETTYPE_SNAPSHOT, &CDPClient::OnSnapshot );
	ON_MSG( PACKETTYPE_REPLACE, &CDPClient::OnReplace );
	ON_MSG( PACKETTYPE_ERROR, &CDPClient::OnError );
	ON_MSG( PACKETTYPE_WHISPER, &CDPClient::OnWhisper );
	ON_MSG( PACKETTYPE_MESSENGER_TYPING, &CDPClient::OnMessengerTyping );
#ifdef __VOICE_CONTROL_V1
    ON_MSG(PACKETTYPE_VOICE_BIND_GRANT_V1,&CDPClient::OnVoiceBindGrant);
#endif
	ON_MSG( PACKETTYPE_SAY, &CDPClient::OnSay );
	ON_MSG( PACKETTYPE_GMSAY, &CDPClient::OnGMSay );
	ON_MSG( PACKETTYPE_GETPLAYERADDR, &CDPClient::OnGetPlayerAddr );
	ON_MSG( PACKETTYPE_GETPLAYERCOUNT, &CDPClient::OnGetPlayerCount );
	ON_MSG( PACKETTYPE_GETCOREPLAYER, &CDPClient::OnGetCorePlayer );
	ON_MSG( PACKETTYPE_SYSTEM, &CDPClient::OnSystem );
	ON_MSG( PACKETTYPE_EXP_BOX_MARKER_V1, &CDPClient::OnExpBoxMarker );
    ON_MSG(PACKETTYPE_EXP_BOX_COLLECTION_V1,&CDPClient::OnExpBoxCollection);
	ON_MSG( PACKETTYPE_DEFINEDTEXT, &CDPClient::OnDefinedText );
	ON_MSG( PACKETTYPE_GET_CLOCK, &CDPClient::OnGetClock );
	ON_MSG( PACKETTYPE_ADDFRIENDJOIN, &CDPClient::OnFriendJoin );
	ON_MSG( PACKETTYPE_ADDFRIENDLOGOUT, &CDPClient::OnFriendLogOut );
	ON_MSG( PACKETTYPE_FRIENDNOINTERCEPT, &CDPClient::OnFriendNoIntercept );
	ON_MSG( PACKETTYPE_FRIENDINTERCEPTSTATE, &CDPClient::OnFriendIntercept );
	ON_MSG( PACKETTYPE_GETFRIENDSTATE, &CDPClient::OnGetFriendState );
	ON_MSG( PACKETTYPE_SETFRIENDSTATE, &CDPClient::OnSetFriendState );
	ON_MSG( PACKETTYPE_ONEFRIEMDSTATE, &CDPClient::OnOneFriendState );
	
#ifdef __S1012_SHOPCOST
	ON_MSG( PACKETTYPE_GAMERATE, &CDPClient::OnGameRate );
#endif // __S1012_SHOPCOST

	ON_MSG( PACKETTYPE_ERRORPARTY, &CDPClient::OnErrorParty );
#ifdef __NEWGUILD
	ON_MSG( PACKETTYPE_GUILD, &CDPClient::OnGuild );
	ON_MSG( PACKETTYPE_ADD_GUILD_MEMBER, &CDPClient::OnAddGuildMember );
	ON_MSG( PACKETTYPE_REMOVE_GUILD_MEMBER, &CDPClient::OnRemoveGuildMember );
	ON_MSG( PACKETTYPE_GUILD_CHAT, &CDPClient::OnGuildChat );
	ON_MSG( PACKETTYPE_GUILD_MEMBER_LEVEL, &CDPClient::OnGuildMemberLv );

#ifdef __ADDNEWGUILD
	ON_MSG( PACKETTYPE_GUILD_CLASS, &CDPClient::OnGuildClass );
	ON_MSG( PACKETTYPE_GUILD_NICKNAME, &CDPClient::OnGuildNickName );
#endif // __ADDNEWGUILD
	ON_MSG( PACKETTYPE_GUILD_GAMELOGIN, &CDPClient::OnGuildMemberLogin );
	ON_MSG( PACKETTYPE_GUILD_GAMEJOIN, &CDPClient::OnGuldMyGameJoin );
	ON_MSG( PACKETTYPE_GUILD_SETNAME, &CDPClient::OnGuildSetName );
	ON_MSG( PACKETTYPE_GUILD_ERROR, &CDPClient::OnGuildError );
	// war
#ifdef __GUILDWAR
	ON_MSG( PACKETTYPE_DECL_GUILD_WAR, &CDPClient::OnDeclWar );
	ON_MSG( PACKETTYPE_ACPT_GUILD_WAR, &CDPClient::OnAcptWar );
	ON_MSG( PACKETTYPE_WAR_DEAD, &CDPClient::OnWarDead );
	ON_MSG( PACKETTYPE_WAR_END, &CDPClient::OnWarEnd );
	ON_MSG( PACKETTYPE_SURRENDER, &CDPClient::OnSurrender );
	ON_MSG( PACKETTYPE_QUERY_TRUCE, &CDPClient::OnQueryTruce );
#endif	// __GUILDWAR
#endif	// __NEWGUILD

#ifdef __S0114_RELOADPRO
	ON_MSG( PACKETTYPE_RELOAD_PROJECT, &CDPClient::OnReloadProject );
#endif // __S0114_RELOADPRO

#if defined(__NEWGUILD) && defined(__H0621_GUILDRANK__)
	ON_MSG( PACKETTYPE_REQUEST_GUILD_RANKING, &CDPClient::OnGuildRank );
#endif

	ON_MSG( PACKETTYPE_ADDFRIENDNAMEREQEST, &CDPClient::OnAddFriendNameReqest );
	ON_MSG( PACKETTYPE_ADDFRIENDNAMENOTFOUND, &CDPClient::OnAddFriendNotConnect );
	ON_MSG( PACKETTYPE_REMOVEFRIENDSTATE, &CDPClient::OnRemoveFriendState );
	ON_MSG( PACKETTYPE_BLOCK, &CDPClient::OnBlock );
	ON_MSG( PACKETTYPE_INSERTTAG_RESULT, &CDPClient::OnTagResult );

#ifdef __KEEP_ALIVE1116
	ON_MSG( PACKETTYPE_KEEP_ALIVE, &CDPClient::OnKeepAlive );
#endif	// __KEEP_ALIVE1116

#ifdef __EVE_NEWYEAR
	ON_MSG( PACKETTYPE_NEWYEAR, &CDPClient::OnNewYear );
#endif	// __EVE_NEWYEAR

#ifdef __NPP_050308
	ON_MSG( PACKETTYPE_WN_WANTED_LIST, &CDPClient::OnWantedList );
	ON_MSG( PACKETTYPE_WN_WANTED_NAME, &CDPClient::OnWantedName );
#endif // __NPP_050308

#ifdef __J0519
	ON_MSG( PACKETTYPE_QUERYSETPLAYERNAME, &CDPClient::OnSetPlayerName );
#endif	// __J0519

#ifdef __J0601
	ON_MSG( PACKETTYPE_SNOOP, &CDPClient::OnSnoop );
#endif	// __J0601

	memset( (void*)&m_ss, 0, sizeof(SNAPSHOT) );

#ifdef __J0518
	memset( (void*)&m_pa, 0, sizeof(PLAYERANGLE) );
#endif	// __J0518
	
#ifdef __NEWGUILD
	m_nMaxLoginGuild = 0;
	memset( m_uLoginPlayerIdGuild, 0, sizeof(m_uLoginPlayerIdGuild) );
	memset( m_uLoginGuildMulti, 0, sizeof(m_uLoginGuildMulti) );
#endif // __NEWGUILD

#ifdef __DUMP0920
	m_pDump	= NULL;
	m_nDumpSize		= 0;
#endif	// __DUMP0920

#ifdef __EVE_NEWYEAR
	m_nCountdown	= 0;
#endif	// __EVE_NEWYEAR
}

CDPClient::~CDPClient()
{
#ifdef __VOICE_CONTROL_V1
    m_voiceRelay.Stop();
#endif 

}

void CDPClient::SysMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID idFrom )
{
	switch( lpMsg->dwType )
	{
		case DPSYS_DESTROYPLAYERORGROUP:
			{
				m_fConn		= FALSE;
                ResetMoonVisual();
    g_Environment.ResetVisual();
                m_collectionStatus=MonsterCollectionV1::MakeStatus(MonsterCollectionV1::Empty(0),0,0);
    m_looterStatus=LooterPetSettingsV1::Status{};m_looterHidden=false;
                if(g_pPlayer){g_pPlayer->m_collectionPetObject=NULL_ID;g_pPlayer->m_collectionClientBonus=0;}
				if( s_f )
					g_WndMng.OpenMessageBox( _T( prj.GetText(TID_DIAG_0017) ) );
  				    //g_WndMng.OpenMessageBox( _T( "비정상적인 클럭이 감지되어 접속 해제 되었습니다. 고객님의 PC를 점검해 주십시오.  문의사항은 홈페이지 E-mail 문의를 이용해 주시기 바랍니다." ) );
//				else
//					g_WndMng.OpenMessageBox( _T( prj.GetText(TID_DIAG_0023) ) );
				    //g_WndMng.OpenMessageBox( _T( "서버로부터 접속이 해제되었습니다." ) );
				s_f		= FALSE;

				if( g_pPlayer && g_pPlayer->IsAuthHigher( AUTH_GAMEMASTER ) )
				{
					CTime time;
					time = CTime::GetCurrentTime();
					FILEOUT( "DisconnectLog.txt", 
						"Day %d, Hour %d, Min %d, Sec %d \n", 
						time.GetDay() ,
						time.GetHour(),
						time.GetMinute(),
						time.GetSecond()
						);
				}
				break;
			}
//		case DPSYS_SESSIONLOST:
	}
}

void CDPClient::UserMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID idFrom )
{
#ifdef __DUMP0920
	m_pDump	= (BYTE*)lpMsg;
	m_nDumpSize	= dwMsgSize;
#endif	// __DUMP0920

#ifdef __J
	CTime t	= CTime::GetCurrentTime();
	if( g_timeProcessed.GetSecond() != t.GetSecond() )
	{
		g_lBytesProcessed	= 0;
		g_timeProcessed		= t;
	}
	g_lBytesProcessed	+=	dwMsgSize;
#endif	// __J

	CAr ar( (LPBYTE)lpMsg, dwMsgSize );
	GETTYPE( ar );
	void ( theClass::*pfn )( theParameters )	=	GetHandler( dw );
	
	if( pfn ) {
		( this->*( pfn ) )( ar );
	}
	else {
/*
		switch( dw ) {
			default:
				TRACE( "Handler not found(%08x)\n", dw );
				break;
		}
*/
	}
#ifdef __DUMP0920
	m_pDump	= NULL;
	m_nDumpSize	= 0;
#endif	// __DUMP0920
}

BOOL CDPClient::Connect( LPSTR lpszAddr, USHORT uPort )
{
    ResetMoonVisual();
    g_Environment.ResetVisual();
    m_collectionStatus=MonsterCollectionV1::MakeStatus(MonsterCollectionV1::Empty(0),0,0);
    m_looterStatus=LooterPetSettingsV1::Status{};m_looterHidden=false;
	if( g_dpLoginClient.IsConnected() && CreateDPObject( TRUE /*Single threaded*/ ) == TRUE )
	{
		InitConnection( (LPVOID)lpszAddr, uPort );
#ifdef __CRC
		return ( m_fConn = JoinSession( NULL, CSock::crcWrite ) );
#else	// __CRC
		return ( m_fConn = JoinSession( NULL ) );
#endif	// __CRC
	}
	return ( m_fConn = FALSE );
}

BYTE g_hdr, g_Prev;

/*------------------------------------------------------------------------------------------------------------------------------------------------------------*/
// Receiver
// Native confirmation window, using the existing V5 message-box layout.
class CWndPartySummonConfirmV1 : public CWndMessageBox
{
    CDPClient* m_client;
    ULONGLONG m_token;
    CString m_message;
public:
    CWndPartySummonConfirmV1(CDPClient* client,ULONGLONG token,LPCTSTR message):
        m_client(client),m_token(token),m_message(message){}
    BOOL Initialize(CWndBase* parent=NULL,DWORD=0){
        return CWndMessageBox::Initialize(m_message,parent,MB_OKCANCEL);
    }
    BOOL OnChildNotify(UINT message,UINT id,LRESULT* result){
        if(message==WNM_CLICKED && (id==IDOK || id==IDCANCEL)){
            if(m_token){m_client->SendPartySummonReplyV1(m_token,id==IDOK);m_token=0;}
            Destroy();return TRUE;
        }
        return CWndMessageBox::OnChildNotify(message,id,result);
    }
};

void CDPClient::OnSnapshot( CAr & ar )
{
	OBJID objid, objidPlayer;
	short cb;
	BYTE hdr, prev	= 0x00;

	ar >> objidPlayer >> cb;
	if( ar.IsOverrun() || cb < 0 || (u_int)cb > ar.GetRemaining() / (sizeof(OBJID) + sizeof(BYTE)) )
	{ ar.OnOverrun( NULL, 0 ); return; }

	for( short entry = 0; entry < cb; ++entry )
	{
		ar >> objid >> hdr;
		if( ar.IsOverrun() ) return;

		g_hdr = hdr;
		switch( hdr )
		{
			case SNAPSHOTTYPE_MOVERMOVED:	OnMoverMoved( objid, ar );	break;
			case SNAPSHOTTYPE_MOVERBEHAVIOR:		OnMoverBehavior( objid, ar );	break;
			case SNAPSHOTTYPE_MOVERMOVED2:	OnMoverMoved2( objid, ar );	break;
			case SNAPSHOTTYPE_MOVERBEHAVIOR2:		OnMoverBehavior2( objid, ar );	break;
			case SNAPSHOTTYPE_MOVERANGLE:		OnMoverAngle( objid, ar );	break;
			case SNAPSHOTTYPE_CREATESFXOBJ:		OnCreateSfxObj( objid, ar );	break;
			case SNAPSHOTTYPE_CREATESFXALLOW:	OnCreateSfxAllow( objid, ar );	break;
			case SNAPSHOTTYPE_DEFINEDTEXT:	OnDefinedText( ar );	break;
			case SNAPSHOTTYPE_DEFINEDTEXT1: OnDefinedText1( ar );	break;
			case SNAPSHOTTYPE_GAMETIMER:	OnGameTimer( ar );	break;
			case SNAPSHOTTYPE_ADDGAMEJOIN:	OnGameJoin( ar ); break;
			case SNAPSHOTTYPE_TASKBAR:		OnTaskBar( ar ); break;
			case SNAPSHOTTYPE_ERRORPARTY:	OnErrorParty( ar ); break;
			case SNAPSHOTTYPE_PARTYMEMBER:	OnAddPartyMember( ar ); break;
			case SNAPSHOTTYPE_PARTYREQEST: OnPartyRequest( ar ); break;
			case SNAPSHOTTYPE_PARTYREQESTCANCEL: OnPartyRequestCancel( ar ); break;
			case SNAPSHOTTYPE_PARTYEXP: OnPartyExpLevel( ar ); break;
			case SNAPSHOTTYPE_PARTYMEMBERJOB: OnPartyMemberJob( ar ); break;
			case SNAPSHOTTYPE_PARTYMEMBERLEVEL: OnPartyMemberLevel( ar ); break;
			case SNAPSHOTTYPE_PARTYCHANGETROUP: OnPartyChangeTroup( ar ); break;
			case SNAPSHOTTYPE_PARTYCHANGENAME: OnPartyChangeName( ar ); break;
			case SNAPSHOTTYPE_PARTYSKILL_CALL:	OnPartySkillCall( objid, ar ); break;
			case SNAPSHOTTYPE_PARTYSKILL_BLITZ:	OnPartySkillBlitz( ar ); break;
			case SNAPSHOTTYPE_PARTYSKILL_RETREAT:	OnPartySkillRetreat( objid ); break;
			case SNAPSHOTTYPE_PARTYSKILL_SPHERECIRCLE:	OnPartySkillSphereCircle( objid ); break;
			case SNAPSHOTTYPE_SETPARTYMODE:	OnSetPartyMode( ar ); break;
			case SNAPSHOTTYPE_PARTYCHANGEITEMMODE: OnPartyChangeItemMode( ar ); break;
			case SNAPSHOTTYPE_PARTYCHANGEEXPMODE: OnPartyChangeExpMode( ar ); break;
			case SNAPSHOTTYPE_ENVIRONMENT: OnEnvironment( ar ); break;
			case SNAPSHOTTYPE_ENVIRONMENTSNOW: OnEnvironmentSnow( ar ); break;
			case SNAPSHOTTYPE_ENVIRONMENTRAIN: OnEnvironmentRain( ar ); break;
			case SNAPSHOTTYPE_ENVIRONMENTALL: OnEnvironmentAll( ar ); break;
			case SNAPSHOTTYPE_PARTYCHAT: OnPartyChat( ar ); break;
			case SNAPSHOTTYPE_PVENDOR_OPEN:	OnPVendorOpen( objid, ar );	break;
			case SNAPSHOTTYPE_PVENDOR_CLOSE:		OnPVendorClose( objid, ar );	break;
			case SNAPSHOTTYPE_REGISTER_PVENDOR_ITEM:	OnRegisterPVendorItem( objid, ar );	break;
#ifdef __DUNGEON_1118
			case SNAPSHOTTYPE_DOAPPLYUSESKILL:	OnDoApplySkill( objid, ar ); break;
			case SNAPSHOTTYPE_COMMONSKILL:	OnCommonSkill( objid, ar ); break;
#endif //__DUNGEON_1118
			case SNAPSHOTTYPE_UNREGISTER_PVENDOR_ITEM:	OnUnregisterPVendorItem( objid, ar );	break;
			case SNAPSHOTTYPE_PVENDOR_ITEM:				OnPVendorItem( objid, ar );		break;
			case SNAPSHOTTYPE_PVENDOR_ITEM_NUM:			OnPVendorItemNum( objid, ar );	break;
			case SNAPSHOTTYPE_SET_HAIR:					OnSetHair( objid, ar );	break;
			case SNAPSHOTTYPE_ADDPARTYNAME:				OnMyPartyName( ar ); break;
			case SNAPSHOTTYPE_SET_PARTY_MEMBER_PARAM:	OnSetPartyMemberParam( ar );	break;
			case SNAPSHOTTYPE_ADDFRIENDGAMEJOIN: OnFriendGameJoin( ar ); break;
			case SNAPSHOTTYPE_ADDFRIEND: OnAddFriend( ar ); break;
			case SNAPSHOTTYPE_ADDFRIENDREQEST: OnAddFriendReqest( ar ); break;
			case SNAPSHOTTYPE_ADDFRIENDCANCEL: OnAddFriendCancel( ar ); break;
			case SNAPSHOTTYPE_ADDGETFRIENDNAME: OnGetFriendName( ar ); break;
			case SNAPSHOTTYPE_REMOVEFRIEND:	OnRemoveFriend( ar ); break;
			case SNAPSHOTTYPE_ADDFRIENDERROR: OnAddFriendError( ar ); break;
			case SNAPSHOTTYPE_ADDFRIENDCHANGEJOB: OnFriendChangeJob( ar ); break;
			case SNAPSHOTTYPE_SKILLFLAG:	OnSkillFlag( ar ); break;
			case SNAPSHOTTYPE_SETSKILLSTATE:	OnSetSkillState( ar ); break;
			case SNAPSHOTTYPE_ADDPARTYCHANGELEADER: OnPartyChangeLeader( ar ); break;
#ifdef __J0204
			case SNAPSHOTTYPE_FLYFF_EVENT:	OnFlyffEvent( ar );	break;
			case SNAPSHOTTYPE_SET_LOCAL_EVENT:	OnSetLocalEvent( ar );	break;
#ifdef __S1012_SHOPCOST
			case SNAPSHOTTYPE_GAMERATE:	OnGameRate( ar ); break;
#endif // __S1012_SHOPCOST

#ifdef __S1108_BACK_END_SYSTEM
			case SNAPSHOTTYPE_MONSTERPROP:	OnMonsterProp( ar ); break;
			case SNAPSHOTTYPE_GMCHAT:		OnGMChat( ar ); break;
#endif // __S1108_BACK_END_SYSTEM

#ifdef __S1020_CHANGEFACE
			case SNAPSHOTTYPE_CHANGEFACE: OnChangeFace( ar ); break;
#endif // __S1020_CHANGEFACE


#endif	// __J0204
#ifdef __SM_CODE_0729
			case SNAPSHOTTYPE_SM_MODE:	OnSMMode( ar ); break;
			case SNAPSHOTTYPE_SM_MODE_ALL:	OnSMModeAll( ar ); break;
#ifdef __S1201_NEW_SM_CODE
			case SNAPSHOTTYPE_RESISTSMMODE: OnResistSMMode( ar ); break;
			case SNAPSHOTTYPE_COMMERCIALELEM: OnCommercialElem( ar ); break;
#endif // __S1201_NEW_SM_CODE
#endif // __SM_CODE_0729
			case SNAPSHOTTYPE_MOVERFOCUS: OnMoverFocus( ar ); break;
			case SNAPSHOTTYPE_PARTYMAPINFO: OnPartyMapInfo( ar ); break;
#ifdef __NPP_050308
			case SNAPSHOTTYPE_DUELCOUNT: OnDuelCount( ar ); break;
#endif // __NPP_050308
			case SNAPSHOTTYPE_DUELREQUEST: OnDuelRequest( ar ); break;
			case SNAPSHOTTYPE_DUELSTART: OnDuelStart( ar ); break;
			case SNAPSHOTTYPE_DUELNO: OnDuelNo( ar ); break;
			case SNAPSHOTTYPE_DUELCANCEL: OnDuelCancel( ar ); break;
			case SNAPSHOTTYPE_DUELPARTYREQUEST: OnDuelPartyRequest( ar ); break;
			case SNAPSHOTTYPE_DUELPARTYSTART:	OnDuelPartyStart( ar ); break;
			case SNAPSHOTTYPE_DUELPARTYNO:		OnDuelPartyNo( ar ); break;
			case SNAPSHOTTYPE_DUELPARTYCANCEL:	OnDuelPartyCancel( ar ); break;
			case SNAPSHOTTYPE_DUELPARTYRESULT:	OnDuelPartyResult( ar ); break;
#ifdef __J0703
			case SNAPSHOTTYPE_MOVERCORR:	OnMoverCorr( objid, ar );	break;
			case SNAPSHOTTYPE_MOVERCORR2:	OnMoverCorr2( objid, ar );	break;
#endif	// __J0703
			case SNAPSHOTTYPE_QUERYGETPOS:	OnQueryGetPos( ar );	break;
			case SNAPSHOTTYPE_GETPOS:	OnGetPos( objid, ar );	break;
#ifdef __J0309
			case SNAPSHOTTYPE_QUERYGETDESTOBJ:	OnQueryGetDestObj( ar );	break;
			case SNAPSHOTTYPE_GETDESTOBJ:	OnGetDestObj( objid, ar );	break;
#endif	// __J0309
			case SNAPSHOTTYPE_MOVERDEATH:	OnMoverDeath( objid, ar );	break;
			case SNAPSHOTTYPE_ADD_OBJ:	OnAddObj( objid, ar );	break;
			case SNAPSHOTTYPE_DEL_OBJ:	OnRemoveObj( objid );	break;
			case SNAPSHOTTYPE_CHAT:		OnChat( objid, ar );	break;
#ifdef __S0420
			case SNAPSHOTTYPE_EVENTMESSAGE:		OnEventMessage( objid, ar ); break;
#endif // __S0420
			case SNAPSHOTTYPE_ACTMSG:	OnActMsg( objid, ar );	break;
			case SNAPSHOTTYPE_SHIP_ACTMSG:	OnShipActMsg( objid, ar );	break;
			case SNAPSHOTTYPE_DAMAGE:	OnDamage( objid, ar );	break;
			case SNAPSHOTTYPE_CREATEITEM:	OnCreateItem( objid, ar );	break;
			case SNAPSHOTTYPE_MOVEITEM:		OnMoveItem( ar );	break;
			case SNAPSHOTTYPE_SYNCITEM:		OnSyncItem( objid, ar );	break;
			case SNAPSHOTTYPE_DOEQUIP:	OnDoEquip( objid, ar );	break;
            case SNAPSHOTTYPE_PARTY_SUMMON_INVITE_V1:
        {
            DWORD leader=0,party=0;ULONGLONG token=0;
            ar>>leader>>party;ar.Read(&token,sizeof(token));
            if(!ar.IsOverrun() && token && g_pPlayer && objid==g_pPlayer->GetId() &&
               g_Party.GetSizeofMember()>1 && g_Party.GetSizeofMember()<=MAX_PTMEMBER_SIZE &&
               g_Party.m_uPartyId==party && g_Party.GetPlayerId(0)==leader &&
               g_pPlayer->m_idPlayer!=leader){
                CString message;
                message.Format("Party leader %.19s invites you to teleport to their location. Accept within 60 seconds?",g_Party.m_aMember[0].m_szName);
                if(!g_WndMng.m_pWndMessageBox)
                    g_WndMng.OpenCustomBox(NULL,new CWndPartySummonConfirmV1(this,token,message));
                else SendPartySummonReplyV1(token,false);
            }
            break;
        }
        case SNAPSHOTTYPE_ELEMENT_CHANGE_V1:
            {
                int part=-1,option=0;DWORD item=0;ar>>part>>item>>option;
                if(!ar.IsOverrun()&&ElementChangeV1::Part(part)){
#ifdef __XOPT0617
                    CMover* mover=prj.GetMover(objid);
                    if(IsValidObj(mover)&&!mover->IsActiveMover()&&mover->m_adwEquipment[part]==item)
                        mover->m_anEquipOption[part]=option;
#endif
                }
                break;
            }
			case SNAPSHOTTYPE_TRADE:	OnTrade( objid, ar );	break;
			case SNAPSHOTTYPE_CONFIRMTRADE: OnConfirmTrade( objid, ar ); break;
			case SNAPSHOTTYPE_CONFIRMTRADECANCEL: OnConfirmTradeCancel( objid, ar ); break;
			case SNAPSHOTTYPE_TRADEPUT:		OnTradePut( objid, ar );	break;
			case SNAPSHOTTYPE_TRADEPULL:	OnTradePull( objid, ar );	break;
			case SNAPSHOTTYPE_TRADEPUTGOLD:		OnTradePutGold( objid, ar );	break;
			case SNAPSHOTTYPE_TRADECLEARGOLD:	OnTradeClearGold( objid );	break;
			case SNAPSHOTTYPE_TRADECANCEL:	OnTradeCancel( objid, ar );		break;
			case SNAPSHOTTYPE_TRADEOK :		OnTradeOk( objid, ar );		break;
			case SNAPSHOTTYPE_TRADECONSENT:		OnTradeConsent();	break;
			case SNAPSHOTTYPE_TRADELASTCONFIRM:	OnTradelastConfirm();	break;
			case SNAPSHOTTYPE_TRADELASTCONFIRMOK: OnTradelastConfirmOk( objid, ar ); break;

#ifdef __GUILDQUEST0826
			case SNAPSHOTTYPE_SETGUILDQUEST:	OnSetGuildQuest( ar );	break;
			case SNAPSHOTTYPE_REMOVEGUILDQUEST:	OnRemoveGuildQuest( ar );	break;
#endif	// __GUILDQUEST0826
			case SNAPSHOTTYPE_SETQUEST:	OnSetQuest( objid, ar );		break;

#ifndef __V050322_CACHEQUEST
//{{AFX
			case SNAPSHOTTYPE_SCRIPT_REMOVEQUEST:	OnScriptRemoveQuest( objid, ar );	break;
//}}AFX
#endif
			case SNAPSHOTTYPE_OPENSHOPWND:	OnOpenShopWnd( objid, ar );		break;
			case SNAPSHOTTYPE_PUTITEMBANK:	OnPutItemBank( objid, ar );		break;
			case SNAPSHOTTYPE_GETITEMBANK:	OnGetItemBank( objid, ar );		break;
			case SNAPSHOTTYPE_PUTGOLDBANK:	OnPutGoldBank( objid, ar );		break;
			case SNAPSHOTTYPE_MOVEBANKITEM:	OnMoveBankItem( objid, ar );	break;
			case SNAPSHOTTYPE_UPDATE_BANKITEM: OnUpdateBankItem( objid, ar );	break;
			case SNAPSHOTTYPE_BANKISFULL:	OnErrorBankIsFull( objid, ar ); break;
			case SNAPSHOTTYPE_BANKWINDOW:	OnBankWindow( objid, ar ); break;
#ifdef __YIMPOWER_WEAPON
			case SNAPSHOTTYPE_REMOVESKILLINFULENCE: OnRemoveSkillInfluence( objid, ar ); break;
#endif// __YIMPOWER_WEAPON
			case SNAPSHOTTYPE_REMOVEALLSKILLINFULENCE: OnRemoveAllSkillInfluence( objid, ar ); break;				
#ifdef __NEWGUILD
			case SNAPSHOTTYPE_GUILD_BANK_WND:	OnGuildBankWindow( objid, ar ); break;
			case SNAPSHOTTYPE_PUTITEMGUILDBANK:	OnPutItemGuildBank( objid, ar ); break;
			case SNAPSHOTTYPE_GETITEMGUILDBANK: OnGetItemGuildBank( objid, ar ); break;
#endif	// __NEWGUILD
			case SNAPSHOTTYPE_CHANGEBANKPASS: OnChangeBankPass( objid, ar ); break;
			case SNAPSHOTTYPE_CONFIRMBANKPASS: OnConfirmBankPass( objid, ar ); break;
			case SNAPSHOTTYPE_QUERYPLAYERSTRING:	OnQueryPlayerString( ar );	break;
#ifdef	__NEWGUILD
			case SNAPSHOTTYPE_GUILD_INVITE:	OnGuildInvite( ar );	break;
			case SNAPSHOTTYPE_SET_GUILD:	OnSetGuild( objid, ar );	break;
			case SNAPSHOTTYPE_CREATE_GUILD:	OnCreateGuild( ar );	break;
			case SNAPSHOTTYPE_DESTROY_GUILD:	OnDestroyGuild( ar );	break;
			case SNAPSHOTTYPE_GUILD:			OnGuild( ar );	break;
			case SNAPSHOTTYPE_ALL_GUILDS:		OnAllGuilds( ar );	break;
//			case SNAPSHOTTYPE_GUILD_LOGO:		OnGuildLogo( objid, ar ); break;
			case SNAPSHOTTYPE_GUILD_LOGO:		OnGuildLogo( ar ); break;
			case SNAPSHOTTYPE_GUILD_CONTRIBUTION:		OnGuildContribution( ar ); break;
			case SNAPSHOTTYPE_GUILD_NOTICE:		OnGuildNotice( ar ); break;
			case SNAPSHOTTYPE_GUILD_AUTHORITY:	OnGuildAuthority( ar ); break;
			case SNAPSHOTTYPE_GUILD_PENYA:		OnGuildPenya( ar ); break;
			case SNAPSHOTTYPE_GUILD_REAL_PENYA:	OnGuildRealPenya( ar ); break;
			case SNAPSHOTTYPE_GUILD_CHANGEJOBLEVEL: OnGuildChangeJobLevel( ar ); break;
//			case SNAPSHOTTYPE_GUILD_SETNAME: OnGuildSetName( ar ); break;
			case SNAPSHOTTYPE_GUILD_ADDVOTE:	OnGuildAddVote( ar ); break;
			case SNAPSHOTTYPE_GUILD_MODIFYVOTE: OnGuildModifyVote( ar ); break;
#ifdef __GUILDWAR
			case SNAPSHOTTYPE_SET_WAR:	OnSetWar( objid, ar );	break;
			case SNAPSHOTTYPE_WAR:	OnWar( ar );	break;
#endif	// __GUILDWAR
#else // __NEWGUILD				
#endif	// __NEWGUILD
#ifdef __N_NAVIMARKING_050105
			case SNAPSHOTTYPE_SETNAVIPOINT: OnSetNaviPoint( objid, ar );	break;
#endif	// __N_NAVIMARKING_050105

#if defined(__NEWGUILD) && defined(__H0621_GUILDRANK__)
			case SNAPSHOTTYPE_REQUEST_GUILDRANK:	OnRequestGuildRank( ar );	break;
#endif

			case SNAPSHOTTYPE_VENDOR:	OnVendor( objid, ar );	break;
			case SNAPSHOTTYPE_UPDATE_VENDOR:	OnUpdateVendor( objid, ar );	break;
			case SNAPSHOTTYPE_UPDATE_ITEM:	OnUpdateItem( objid, ar );	break;
			case SNAPSHOTTYPE_QUERYEQUIP: OnQueryEquip( objid, ar ); break;
			case SNAPSHOTTYPE_SETDESTPARAM:		OnSetDestParam( objid, ar );	break;
			case SNAPSHOTTYPE_RESETDESTPARAM:	OnResetDestParam( objid, ar );	break;
			case SNAPSHOTTYPE_SETPOINTPARAM:	OnSetPointParam( objid, ar );	break;
			case SNAPSHOTTYPE_SETSCALE:		OnSetScale( objid, ar );	break;
			case SNAPSHOTTYPE_TEXT:        OnText( ar ); break;
            case SNAPSHOTTYPE_LOOTER_PET_STATUS_V1:
            {
                LooterPetSettingsV1::Status status{};
                ar.Read(&status,sizeof(status));
                if(ar.IsOverrun())return;
                if(g_pPlayer&&objid==g_pPlayer->GetId()&&
                   LooterPetSettingsV1::ValidStatus(status,g_pPlayer->m_idPlayer))
                {
                    const bool sound=(status.flags&4)&&m_looterStatus.owner==status.owner&&
                        (status.items>m_looterStatus.items||status.penya>m_looterStatus.penya);
                    m_looterStatus=status;
                    if(sound)PLAYSND(SND_INF_GROUNDPICKUP);
                }
                break;
            }
            case SNAPSHOTTYPE_MONSTER_COLLECTION_V1:
            {
                MonsterCollectionV1::PetStatusV1 status={};
                ar.Read(&status,sizeof(status));
                if(ar.IsOverrun())return;
                if(g_pPlayer && objid==g_pPlayer->GetId() &&
                    MonsterCollectionV1::AcceptStatus(m_collectionStatus,status,g_pPlayer->m_idPlayer))
                {
                    m_collectionStatus=status;
                    g_pPlayer->m_collectionPetObject=status.petObject?status.petObject:NULL_ID;
                    g_pPlayer->m_collectionClientBonus=status.bonus;
                }
                break;
            }
            case SNAPSHOTTYPE_UPGRADE_ATTEMPT_V1:
            {
                DWORD request=0; BYTE outcome=0; ar >> request >> outcome;
                if(!ar.IsOverrun() && request) {
#ifdef __UPGRADEBASE
                    CWndUpgradeBase* upgrade=(CWndUpgradeBase*)g_WndMng.GetWndBase(APP_TEST);
                    if(upgrade && !upgrade->IsDestroy()) upgrade->OnAttemptFinished(request,outcome);
#endif
#ifdef __PIERCING_SM_TIME
                    CWndPiercing* piercing=(CWndPiercing*)g_WndMng.GetWndBase(APP_PIERCING);
                    if(piercing && !piercing->IsDestroy()) piercing->OnAttemptFinished(request,outcome);
#endif
                }
                break;
            }
			case SNAPSHOTTYPE_SETPOS:	OnSetPos( objid, ar );	break;
			case SNAPSHOTTYPE_ANTICHEAT:	AntiCheatClient_OnSnapshot( ar );	break;
			case SNAPSHOTTYPE_SETPOSANGLE:	OnSetPosAngle( objid, ar );	break;
			case SNAPSHOTTYPE_REPLACE:	OnReplace( ar );	break;
			case SNAPSHOTTYPE_SETEXPERIENCE:	OnSetExperience( objid, ar );	break;
			case SNAPSHOTTYPE_SETFXP:	OnSetFxp( objid, ar );	break;
			case SNAPSHOTTYPE_SETLEVEL:	OnSetLevel( objid, ar );	break;
			case SNAPSHOTTYPE_SETFLIGHTLEVEL:	OnSetFlightLevel( objid, ar );	break;
			case SNAPSHOTTYPE_SETSKILLEXP:	OnSetSkillExp( objid, ar );	break;
			case SNAPSHOTTYPE_SETSKILLLEVEL:	OnSetSkillLevel( objid, ar );	break;
			case SNAPSHOTTYPE_DESTPOS:	OnSetDestPos( objid, ar );	break;
			case SNAPSHOTTYPE_MOVINGACTMSG:	OnMovingActMsg( objid, ar );	break;
			case SNAPSHOTTYPE_DESTANGLE:	OnSetDestAngle( objid, ar );	break;
			case SNAPSHOTTYPE_SETMOVEPATTERN:	OnSetMovePattern( objid, ar );	break;
			case SNAPSHOTTYPE_MELEE_ATTACK:		OnMeleeAttack( objid, ar );	break;
			case SNAPSHOTTYPE_MELEE_ATTACK2:	OnMeleeAttack2( objid, ar );	break;
			case SNAPSHOTTYPE_MAGIC_ATTACK:		OnMagicAttack( objid, ar );	 break;
			case SNAPSHOTTYPE_RANGE_ATTACK:		OnRangeAttack( objid, ar );	break;
			case SNAPSHOTTYPE_SP_ATTACK:		OnAttackSP( objid, ar );	break;
			case SNAPSHOTTYPE_MOVERSETDESTOBJ: OnMoverSetDestObj( objid, ar );	break;
			case SNAPSHOTTYPE_SHOUT:	OnShout( ar );	break;
			case SNAPSHOTTYPE_PLAYMUSIC:	OnPlayMusic( ar );	break;
			case SNAPSHOTTYPE_PLAYSOUND:	OnPlaySound( ar );	break;
			case SNAPSHOTTYPE_REVIVAL:	OnRevival( objid );	break;
			case SNAPSHOTTYPE_REVIVAL_TO_LODESTAR:	OnRevivalLodestar( objid );	break;	
			case SNAPSHOTTYPE_REVIVAL_TO_LODELIGHT:	OnRevivalLodelight( objid );	break;
			case SNAPSHOTTYPE_USESKILL:	OnUseSkill( objid, ar );	break;
			case SNAPSHOTTYPE_SET_STAT_LEVEL:	OnSetStatLevel( objid, ar );	break;
			case SNAPSHOTTYPE_SET_JOB_LEVEL:	OnSetJobLevel( objid, ar );	break;
			case SNAPSHOTTYPE_SET_GROWTH_LEARNING_POINT:	OnSetGrowthLearningPoint( objid, ar );	break;
			case SNAPSHOTTYPE_SET_JOB_SKILL:		OnSetChangeJob( objid, ar ); break;
			case SNAPSHOTTYPE_SET_NEAR_JOB_SKILL:   OnSetNearChangeJob( objid, ar ); break;
			case SNAPSHOTTYPE_MODIFYMODE:	OnModifyMode( objid, ar );	break;
#ifdef __S0504_FLY
			case SNAPSHOTTYPE_STATEMODE: 	OnStateMode( objid, ar );	break;
#endif // __S0504_FLY
			case SNAPSHOTTYPE_RETURNSAY:	OnReturnSay( objid, ar ); break;
			case SNAPSHOTTYPE_CLEAR_USESKILL:	OnClearUseSkill( objid );	break;
			case SNAPSHOTTYPE_CRIME:	OnCrime( objid );	break;
			case SNAPSHOTTYPE_SET_SLAUGHTER_POINT:	OnSetSlaughterPoint( objid, ar );	break;
			case SNAPSHOTTYPE_SETFAME:	OnSetFame( objid, ar );	break;
			case SNAPSHOTTYPE_SETFUEL:	OnSetFuel( objid, ar );	break;
			case SNAPSHOTTYPE_RESURRECTION:		OnResurrection( objid );	break;
			case SNAPSHOTTYPE_TRADEPUTERROR:	OnTradePutError( objid, ar );	break;	
			case SNAPSHOTTYPE_CORRREQ:		OnCorrReq( objid, ar );	break;
			case SNAPSHOTTYPE_DISGUISE:		OnDisguise( objid, ar );	break;
			case SNAPSHOTTYPE_NODISGUISE:		OnNoDisguise( objid, ar );	break;	
			case SNAPSHOTTYPE_SETSTATE:		OnSetState( ar ); break;
			case SNAPSHOTTYPE_CMDSETSKILLLEVEL:		OnCmdSetSkillLevel( ar ); break;
#ifdef __XCOLLECT0705
			case SNAPSHOTTYPE_DO_COLLECT:		OnDoCollect( objid, ar ); break;
			case SNAPSHOTTYPE_STOP_COLLECT:		OnStopCollect( objid, ar );	break;
#endif
			case SNAPSHOTTYPE_ACTIVESKILL:		OnCreateSkillEffect( objid, ar );	break;
			case SNAPSHOTTYPE_SETSTUN:			OnSetStun( objid, ar );	break;
			case SNAPSHOTTYPE_SENDACTMSG:		OnSendActMsg( objid, ar );	break;
			case SNAPSHOTTYPE_PUSHPOWER:		OnPushPower( objid, ar );	break;
			case SNAPSHOTTYPE_DO_ESCAPE:		OnEscape( objid, ar );	break;
				
				
#ifdef __J0324
			case SNAPSHOTTYPE_MOTION:	OnMotion( objid, ar );	break;
#endif	// __J0324
			case SNAPSHOTTYPE_RUNSCRIPTFUNC:	OnRunScriptFunc( objid, ar );	break;
			case SNAPSHOTTYPE_TAG:				OnTag( objid, ar ); break;
#ifdef __SCHOOL0701
			case SNAPSHOTTYPE_SCHOOL_REPORT:	OnSchoolReport( ar );	break;
#endif	// __SCHOOL0701
#ifdef __CHARGEDITEM0728
			case SNAPSHOTTYPE_SEX_CHANGE:	OnSexChange( objid, ar );	break;
#endif	// __CHARGEDITEM0728
				
#ifdef __S0920_CHATTING
			case SNAPSHOTTYPE_CHATTING: OnChatting( objid, ar ); break;
#endif // __S0920_CHATTING

#ifdef __V050322_CACHEQUEST
			case SNAPSHOTTYPE_REMOVEQUEST: OnRemoveQuest( ar ); break;
#else
//{{AFX
#ifdef __S1001_QUESTCANCEL
			case SNAPSHOTTYPE_QUESTCANCEL: OnQuestCancel( ar ); break;
#endif // __S1001_QUESTCANCEL
//}}AFX
#endif
			case SNAPSHOTTYPE_INITSKILLPOINT: OnInitSkillPoint( ar ); break;
			case SNAPSHOTTYPE_DOUSESKILLPOINT: OnDoUseSkillPoint( ar ); break;

#ifdef __DUNGEON_1118
			case SNAPSHOTTYPE_COMMONPlACE: OnCommonPlace( objid, ar ); break;
#endif //__DUNGEON_1118
			case SNAPSHOTTYPE_RESETBUFFSKILL:	OnResetBuffSkill( objid, ar );	break;
#ifdef __NPP_050308
			case SNAPSHOTTYPE_RESURRECTION_MESSAGE:	OnResurrectionMessage();	break;
			case SNAPSHOTTYPE_END_RECOVERMODE:	OnEndRecoverMode( objid, ar );	break;
			case SNAPSHOTTYPE_SETDUEL:	OnSetDuel( objid, ar );	break;
			case SNAPSHOTTYPE_UPDATE_PLAYER_ENEMY: OnUpdatePlayerEnemy( objid, ar ); break;
			case SNAPSHOTTYPE_WANTED_INFO: OnWantedInfo( ar ); break;
#endif	// __NPP_050308
#ifdef __V050322_CACHEQUEST
			case SNAPSHOTTYPE_WORLDMSG: OnWorldMsg( objid, ar );	break;
#endif				
            case SNAPSHOTTYPE_BLUE_MOON:
            {
                BOOL kind = 0; DWORD seconds = 0;
                ar >> kind >> seconds;
                if( !ar.IsOverrun() && kind >= 0 && kind <= 2 && seconds <= 7200 )
                {
                    if( g_nMoonEventKind != kind )
                        WriteLog( "Moon event state kind=%d remaining=%lu", (int)kind, (unsigned long)seconds );
                    g_dwMoonEventEndTick = GetTickCount() + seconds * 1000u;
                    SetMoonEventKind(seconds?(int)kind:0);
                }
                break;
            }
#ifdef __J0601
			case SNAPSHOTTYPE_SNOOP:	OnSnoop( ar );	break;
#endif	// __J0601
			default:
				{
					ar.OnOverrun( NULL, 0 );
					return;
				}
		}
		if( ar.IsOverrun() ) return;
		prev	= hdr;
		g_Prev = prev;
	}
}
#ifdef __V050322_CACHEQUEST
void CDPClient::OnWorldMsg( OBJID objid, CAr & ar )
{
	static CHAR	lpString[260];
	ar.ReadString( lpString );
	g_WndMng.PutString( lpString, NULL, 0xffff99cc, CHATSTY_GAME );

}
#endif
void CDPClient::OnJoin( CAr & ar )
{
    m_collectionStatus=MonsterCollectionV1::MakeStatus(MonsterCollectionV1::Empty(0),0,0);
    m_looterStatus=LooterPetSettingsV1::Status{};m_looterHidden=false;
    if(g_pPlayer)
    {g_pPlayer->m_collectionPetObject=NULL_ID;g_pPlayer->m_collectionClientBonus=0;}
#ifdef __VOICE_CONTROL_V1
    ZeroMemory(m_voiceBindToken,sizeof(m_voiceBindToken));
    m_voiceBindLifetimeMs=0; m_voiceBindAvailable=FALSE;
    m_voiceRelay.Stop();
#endif
	m_expBoxMarkerActive=FALSE; m_expBoxMarkerWorld=0; m_expBoxMarkerOwner=0;
    m_expBoxCollection.Reset();
	// ata2k - (2)시간 해제
#ifdef __LOGIN_DISCONNECT
	g_Neuz.m_dwTimeOutDis = 0xffffffff;
#endif

	ConnectLog( "OnJoin" );
	CWndBase* pWndBase	= g_WndMng.GetWndBase( APP_SELECT_CHAR );
	if( pWndBase )
		( (CWndSelectChar*)pWndBase )->Destroy();
	g_WndMng.CloseMessageBox();

	fJoin	= TRUE;
	OnSnapshot( ar );
	fJoin	= FALSE;
	ConnectLog( "OnJoin finish" );
	
}

#ifdef __KEEP_ALIVE1116
void CDPClient::OnKeepAlive( CAr & ar )
{
	BEFORESENDSOLE( ar2, PACKETTYPE_KEEP_ALIVE, DPID_UNKNOWN );
	SEND( ar2, this, DPID_SERVERPLAYER );
}
#endif	// __KEEP_ALIVE1116

void CDPClient::OnGetClock( CAr & ar )
{
	BYTE fsETbaseOfClient;
	ar >> fsETbaseOfClient;

//	time_t tClient	= timeGetTime();
	DWORD tClient	= timeGetTime();
	BEFORESENDSOLE( ar2, PACKETTYPE_GET_CLOCK, DPID_UNKNOWN );
	ar2 << fsETbaseOfClient << tClient;
	SEND( ar2, this, DPID_SERVERPLAYER );
}

void CDPClient::OnError( CAr & ar )
{
	LONG lError;
	ar >> lError;
	switch( lError )
	{
	case ERROR_INVALID_CLOCK:
		{
			g_dpLoginClient.Destroy( TRUE );
			s_f		= TRUE;
			//				g_WndMng.OpenMessageBox( _T( "비정상적인 클럭이 감지되어 접속 해제 되었습니다. 고객님의 PC를 점검해 주십시오.  문의사항은 홈페이지 E-mail 문의를 이용해 주시기 바랍니다." ) );
			break;
		}
	default:
		break;
	}
}


void CDPClient::OnAddObj( OBJID objid, CAr & ar )
{
static	\
DWORD	dwObjType, dwObjIndex;

	CObj::SetMethod( g_pPlayer ? METHOD_EXCLUDE_ITEM : METHOD_NONE );

	dwObjType	= 0;
	ar >> (BYTE &)dwObjType >> dwObjIndex;

	CObj* pObj	= (CObj*)prj.GetCtrl( objid );
	if( pObj != NULL )
	{
		CWorld* pWorld	= pObj->GetWorld();
		if( pWorld )
		{
			// waste it
			CObj* pObjtmp	= CreateObj( g_Neuz.m_pd3dDevice, dwObjType, dwObjIndex, dwObjType != OT_MOVER );
			pObjtmp->Serialize( ar );
			( (CCtrl*)pObjtmp )->SetId( NULL_ID );
			delete pObjtmp;

			// cancel deletion
			int i = 0;
for( i = 0; i < pWorld->m_nDeleteObjs; i++ )
			{
				if( pObj == pWorld->m_apDeleteObjs[i] )
				{
					pObj->SetDelete( FALSE );
					memmove( &pWorld->m_apDeleteObjs[i], &pWorld->m_apDeleteObjs[i+1], sizeof(CObj*)*(pWorld->m_nDeleteObjs-i-1) );
					pWorld->m_nDeleteObjs--;
					break;
				}
			}
			return;
		}
		else
		{
			delete pObj;
			pObj	= (CCtrl*)CreateObj( g_Neuz.m_pd3dDevice, dwObjType, dwObjIndex, dwObjType != OT_MOVER );
			pObj->Serialize( ar );

			if( dwObjType == OT_MOVER )
			{
				if( ( (CMover*)pObj )->IsPlayer() )
				{
#ifdef __PARTS
					//( (CMover*)pObj )->RedoEquip( CMover::GetActiveMover()? TRUE: FALSE );
					( (CMover*)pObj )->RedoEquip( FALSE );
#endif
#ifdef __NEWGUILD
					if( NULL == prj.GetPlayerString( ( (CMover*)pObj )->m_idPlayer ) )
						prj.SetPlayerID( ( (CMover*)pObj )->m_idPlayer, ( (CMover*)pObj )->GetName() );
#endif	// __NEWGUILD
				}
				else 
				{	
					// npc
					if( g_pPlayer )
					{
						D3DXVECTOR3 vTemp	=pObj->GetPos() - g_pPlayer->GetPos();
						if( vTemp.x*vTemp.x + vTemp.z*vTemp.z < 32*32 )
							CreateSfx( g_Neuz.m_pd3dDevice, XI_GEN_MONSTER_SPAWN01, pObj->GetPos(), ( (CMover*)pObj )->GetId() );
					}
				}

				if( !CMover::GetActiveMover() )
				{
					ConnectLog( "Player Set 1" );
					CMover::SetActiveObj( pObj );
//					g_WndMng.OpenField();
					g_WndMng.SetPlayer( g_pPlayer = (CMover*)pObj );
					g_WndMng.OpenField();
					ConnectLog( "OpenField end 1" );
					InitFST();
#ifdef __REPLACE1213
					if( g_Neuz.m_lti.bLoad )
					{
						g_Neuz.m_lti.bLoad	= FALSE;
						SetEvent( g_Neuz.m_lti.hFinishLoading );
						WaitForSingleObject( g_Neuz.m_lti.hWait, INFINITE );
					}
#endif	// __REPLACE1213

#ifdef __DUNGEON_1118
					g_Neuz.m_bTexLoadAlpha = TRUE;
#endif //__DUNGEON_1118
					
				}
				CMover* pPlayer	= (CMover*)pObj;
//				pPlayer->m_pActMover->UpdateState();	//
				if( pPlayer->m_pActMover->IsFly() ) 
				{
					CModel* pModel	= prj.m_modelMng.LoadModel( D3DDEVICE, OT_ITEM, pPlayer->GetRideItemIdx() );
					pPlayer->SetRide( pModel, pPlayer->GetRideItemIdx() );
				}
			}
			pObj->UpdateLocalMatrix();
		}
	}
	else
	{
		pObj	= (CCtrl*)CreateObj( g_Neuz.m_pd3dDevice, dwObjType, dwObjIndex, dwObjType != OT_MOVER );
		if( pObj == NULL )
		{
			CString string;
			string.Format( "CreateObj Error: Type = %d, Index = %d", dwObjType, dwObjIndex );
			ADDERRORMSG( string );
		}
		pObj->Serialize( ar );

		if( dwObjType == OT_MOVER )
		{
			TRACE( "%s Add\n", ( (CMover*)pObj )->GetName() );
			if( ( (CMover*)pObj )->IsPlayer() )
			{
				/*
				( (CModelObject*)pObj->m_pModel )->OpenMesh( "item_WpnSpear.mes", PARTS_RWEAPON );
				( (CModelObject*)pObj->m_pModel )->RestoreDeviceObjects();
				( (CModelObject *)pObj->m_pModel)->SetParent( PARTS_RWEAPON, BONE_RHAND );
				CModelObject *pMesh = new CModelObject;
				pMesh->InitDeviceObjects( g_Neuz.m_pd3dDevice );
				pMesh->LoadModel( "ride_besom.mes" );
				pMesh->RestoreDeviceObjects();
				( (CMover*)pObj )->SetRide( pMesh );
				*/
#ifdef __PARTS
				( (CMover*)pObj )->RedoEquip( CMover::GetActiveMover() != NULL );
#endif
#ifdef __NEWGUILD
				if( NULL == prj.GetPlayerString( ( (CMover*)pObj )->m_idPlayer ) )
					prj.SetPlayerID( ( (CMover*)pObj )->m_idPlayer, ( (CMover*)pObj )->GetName() );
#endif	// __NEWGUILD
			}
			else 
			{
#ifdef __VOPTEQUIP

				( (CMover*)pObj )->RedoEquip( TRUE );
#endif
				// npc
				if( !fJoin ) 
				{
					if( g_pPlayer )
					{
						D3DXVECTOR3 vTemp	=pObj->GetPos() - g_pPlayer->GetPos();
						if( vTemp.x*vTemp.x + vTemp.z*vTemp.z < 32*32 )
							CreateSfx( g_Neuz.m_pd3dDevice, XI_GEN_MONSTER_SPAWN01, pObj->GetPos(), ( (CMover*)pObj )->GetId() );
					}
				}
			}

			if( !CMover::GetActiveMover() )
			{
				ConnectLog( "Player Set 2" );
				/*
				( (CModelObject*)pObj->m_pModel )->OpenMesh( "item_WpnSpear.mes", PARTS_RWEAPON );
				( (CModelObject*)pObj->m_pModel )->RestoreDeviceObjects();
				( (CModelObject *)pObj->m_pModel)->SetParent( PARTS_RWEAPON, BONE_RHAND );
				*/
				CMover::SetActiveObj( pObj );	;
//				g_WndMng.OpenField();
				g_WndMng.SetPlayer( g_pPlayer = (CMover*)pObj );
				g_WndMng.OpenField();
				ConnectLog( "OpenField end 2" );
				InitFST();
#ifdef __REPLACE1213
				if( g_Neuz.m_lti.bLoad )
				{
					g_Neuz.m_lti.bLoad	= FALSE;
					SetEvent( g_Neuz.m_lti.hFinishLoading );
					WaitForSingleObject( g_Neuz.m_lti.hWait, INFINITE );
				}
#endif	// __REPLACE1213

#ifdef __DUNGEON_1118
				g_Neuz.m_bTexLoadAlpha = TRUE;
#endif //__DUNGEON_1118
				
			}
			if( ( (CMover*)pObj )->IsNPC() && ( (CMover*)pObj )->GetProp()->dwClass == RANK_BOSS )
			{
				D3DXVECTOR3 vDist = pObj->GetPos() - g_pPlayer->GetPos();
				FLOAT fLength = D3DXVec3Length( &vDist );
				if( fLength < 30 )
				{
					PlayMusic( BGM_IN_BOSS, 1 );
					LockMusic();
					CWndWorld* pWndWorld = (CWndWorld*)g_WndMng.GetWndBase( APP_WORLD );
					g_Caption1.RemoveAll();
					g_Caption1.AddCaption( prj.GetText(TID_GAME_BIGMONSTER), pWndWorld->m_pFontAPITitle );
//					g_Caption1.AddCaption( "거대 몬스터 출현!!", CWndBase::m_Theme.m_pFontCaption );
				}
			}
			CMover* pPlayer	= (CMover*)pObj;
//			pPlayer->m_pActMover->UpdateState();	// 의미 없음
			if( pPlayer->m_pActMover->IsFly() ) {
				CModel* pModel	= prj.m_modelMng.LoadModel( D3DDEVICE, OT_ITEM, pPlayer->GetRideItemIdx() );
				pPlayer->SetRide( pModel, pPlayer->GetRideItemIdx() );
				
				ItemProp *pItemProp = prj.GetItemProp( pPlayer->GetRideItemIdx() );	// 빗자루 프로퍼티.
				if( pItemProp )
				{
					if( pPlayer->m_nFuel == -1 )		// 초기값이면
						pPlayer->m_nFuel = (int)(pItemProp->dwFFuelReMax * 0.2f);	// 빗자루 최대 연료량을 세팅.
					// -1일때만 세팅해야지 연료를 반쯤 쓰다가 빗자루를 바꿔도 새로 세팅 되지 않는다.
				}
			}
			/**/
			//pPlayer->InitProp();
		}
		pObj->UpdateLocalMatrix();
	}

#ifdef __YSMOOTH_OBJ
	DWORD dwType = pObj->GetType();
	if( dwType == OT_MOVER )
	{
		pObj->m_bSmooth = TRUE;
	}
#endif //__YSMOOTH_OBJ	
	
	
	
	
	
	g_WorldMng.Get()->AddObj( pObj, TRUE );
	if( pObj->GetType() == OT_MOVER && *( (CMover*)pObj )->m_szPVendor != '\0' )
	{
		char lpszMessage[ 11 + MAX_VENDORNAME]	= { 0, };
		CString str;
		//str.Format( prj.GetText(TID_GAME_PERSONVENDOR), ( (CMover*)pObj )->m_szPVendor );
//		strcpy( lpszMessage, str.GetBuffer(0) );
		sprintf( lpszMessage, prj.GetText(TID_GAME_PERSONVENDOR), ( (CMover*)pObj )->m_szPVendor );

		g_DialogMsg.AddVendorMessage( pObj, lpszMessage, 0xffffffff );

	}
	if( pObj->GetType() == OT_MOVER )
	{
		CMover *pMover = (CMover *)pObj;

#ifdef __SSKILLBUFF_0825
		if( pMover->IsPlayer() )
		{
			if( g_pPlayer->m_idDuelParty && g_pPlayer->m_idDuelParty == pMover->m_idparty )
			{
#ifdef __NPP_050308
				pMover->RenderFlag( ENEMY_PVP_PARTY );
#else // __NPP_050308
				CSfx *pSfx = CreateSfx( D3DDEVICE, XI_GEN_PVP_FLAG01, pMover->GetPos(), pMover->GetId(), D3DXVECTOR3(0,0,0), NULL_ID, -1 );
				if( pSfx )
				{
					pSfx->SetScale( D3DXVECTOR3(1.5f, 1.5f, 1.5f) );
					pMover->m_dwFlag |= MVRF_WARMARK;
				}
#endif // __NPP_050308
				pMover->m_nDuel = 2;
				pMover->m_idDuelParty = g_Party.m_uPartyId;
			}

#ifndef __XINFL1005
			int j = 0;
	for( j = 0 ; j < MAX_SKILLINFLUENCE ; ++j )
			{
				if( 0 < pMover->m_SkillState.m_aSkillInfluence[j].nCount )
				{
					pMover->m_SkillState.m_aSkillInfluence[j].nCount *= MAX_SKIP_FRAME;
				}
			}			
#endif	// not xInfl1005

#ifdef __S0504_FLY
			if( pMover->IsStateMode( STATE_BASEMOTION_MODE ) )
			{
				if( pMover->m_dwUseItemId != 0 )
				{
					ItemProp* pItemProp = prj.GetItemProp( pMover->m_dwUseItemId );
					if( pItemProp )
					{
						CreateItemReadySfx( D3DDEVICE, pItemProp->dwSfxObj, pMover->GetPos(), pMover->GetId(), 
							pMover->GetPos(), pMover->GetId(), -1 ); 
					}					
				}
			}
#endif // __S0504_FLY
		}
#else // __SSKILLBUFF_0825
		if( pMover->IsPlayer() && g_pPlayer->m_idDuelParty && g_pPlayer->m_idDuelParty == pMover->m_idparty )		// 플레이어가 추가됐을때 듀얼상대면 그에따른 세팅함.
		{
#ifdef __XDUELPARTY0531
			// 결투상대라는 sfx를 머리위에 띄워줌.
#ifdef __NPP_050308
			pMover->RanderFlag( ENEMY_PVP_PARTY );
#else // __NPP_050308
			CSfx *pSfx = CreateSfx( D3DDEVICE, XI_GEN_PVP_FLAG01, pMover->GetPos(), pMover->GetId(), D3DXVECTOR3(0,0,0), NULL_ID, -1 );
			if( pSfx )
			{
				pSfx->SetScale( D3DXVECTOR3(1.5f, 1.5f, 1.5f) );
				pMover->m_dwFlag |= MVRF_WARMARK;
			}
#endif // __NPP_050308
#endif
			pMover->m_nDuel = 2;
			pMover->m_idDuelParty = g_Party.m_uPartyId;
		}
#endif // __SSKILLBUFF_0825
		
		// 최초 한번 충돌검사 해줘보자.
//#ifdef __XBOSS1
//		D3DXVECTOR3 vPos = pMover->GetPos();
//		pMover->m_pActMover->ProcessAction( &vPos, 0 );		// 4767-83 최적화 필요, 원인 분석
//		pMover->m_pActMover->ProcessCollision( &vPos );
		
		// 바로 땅위에서 생성된거면.
//		if( pMover->m_pActMover->m_bGround == 1 )
//		{
//		}
//#endif // xBoss1
	} // OT_MOVER
#ifdef __XITEMDROP0908
	if( pObj->GetType() == OT_ITEM )
	{
		CItem *pItem = (CItem *)pObj;
		if( pItem )
		{
			CWorld *pWorld = g_WorldMng.Get();
			D3DXVECTOR3 vPos = pObj->GetPos();
			D3DXVECTOR3 vPosOrig = vPos;			// 오리지날 좌표
			vPos.y += 1.0f;
			FLOAT fGroundY = pWorld->GetFullHeight( vPos );		// 아이템이 생성된 곳의 좌표의 높이 구함.

			if( pItem->m_pModel )
			{
				float fHeight = pItem->m_pModel->GetMaxHeight();	
				if( fHeight < 0 )
				{
					Message( "OnAddObj Height < 0 -%d", pItem->GetIndex() );
					fHeight = -fHeight;
				}
				fGroundY += (fHeight / 2.0f);
				fGroundY += 0.12f;
//				fGroundY += 0.25f;
			}
			
			// 지면의 높이와 생성된 아이템의 높이차가 1미터 이하일때만 떨어지는 효과
			// 공중에서 생성된 아이템은 해당안된다. 비행몹 죽였을때 나오는 아이템 같은.
			if( fabs(fGroundY - vPosOrig.y) < 1.0f )	
			{
				pObj->SetPos( vPos );
				D3DXVECTOR3 vDelta;
				FLOAT fAngXZ = (float)xRandom(360);
//				AngleToVector( &vDelta, fAngXZ, 100.0f, 0.15f );
				vDelta.x = vDelta.z = 0;
				vDelta.y = 0.15f;
				pItem->SetDelta( fGroundY, vDelta );
				TRACE( "(DROP %5.2f %5.2f %5.2f %5.2f %5.2f) ", pObj->GetPos().y, fGroundY, vDelta.x, vDelta.y, vDelta.z );
			}
		}
	}
#endif // xItemDrop0908
}

char szBuf[1024];
char szChat[1024];

void CDPClient::OnChat( OBJID objid, CAr & ar )
{
	ar.ReadString( szBuf );
	CMover* pMover	= prj.GetMover( objid );
	if( IsValidObj( pMover ) ) 
	{
	#ifdef __YEMOTICON_0223
		if( strlen( szBuf ) && ( szBuf[ 0 ] == '/' || szBuf[ 0 ] == '!' ) )
			g_DialogMsg.AddMessage( pMover, szBuf );
	#else //__YEMOTICON_0223
		if( strlen( szBuf ) && szBuf[ 0 ] == '!'  )
			g_DialogMsg.AddMessage( pMover, szBuf );
	#endif //__YEMOTICON_0223
		else
		{
			int nTextId = -1;
			sprintf( szChat, "%s : %s", pMover->GetName( TRUE ), szBuf );
			g_WndMng.PutString( (LPCTSTR)szChat, pMover, 0xffffffff, CHATSTY_GENERAL );
		}
	}
}

#ifdef __S0420
void CDPClient::OnEventMessage( OBJID objid, CAr & ar )
{
	int nFlag;
	DWORD dwItemID;
	ar.ReadString( szBuf );
	ar >> nFlag;
	ar >> dwItemID;

	CMover* pMover = prj.GetMover( objid );
	if( IsValidObj( pMover ) )
	{
		CString strString;
		strString = szBuf;
		D3DXVECTOR3 vPos = pMover->GetPos();
		vPos.y += pMover->m_pModel->GetMaxHeight();

		switch( nFlag )
		{
		case 0: // 꽝 이벤트 상품권
			{
				CSfx *pSfx = CreateSfx( g_Neuz.m_pd3dDevice, XI_EVE_EVENT_FAIL, vPos);	// 이벤트 꽝 이펙트.
				if( pSfx )
					pSfx->SetScale( D3DXVECTOR3(1.0f, 1.0f, 1.0f) );
			}
			break;
		case 1:
			{
				CSfx *pSfx = NULL;
				switch( dwItemID )
				{
				case II_SYS_SYS_EVE_0504M1NOTEBOOK:
					pSfx = CreateSfx( g_Neuz.m_pd3dDevice, XI_EVE_EVENT_NOTEBOOK, vPos );	// 이벤트 이펙트.
					break;
				case II_SYS_SYS_EVE_0504M2DCAMARA:
					pSfx = CreateSfx( g_Neuz.m_pd3dDevice, XI_EVE_EVENT_DCAMARA, vPos );	// 이벤트 이펙트.
					break;
				case II_SYS_SYS_EVE_0504M3AIRSHIP:
					pSfx = CreateSfx( g_Neuz.m_pd3dDevice, XI_EVE_EVENT_AIRSHIP, vPos );	// 이벤트 이펙트.
					break;
				case II_SYS_SYS_EVE_0504M4USBFANLIGHT:
					pSfx = CreateSfx( g_Neuz.m_pd3dDevice, XI_EVE_EVENT_USBFANLIGHT, vPos );	// 이벤트 이펙트.
					break;
				case II_SYS_SYS_EVE_0504M5BALLOON:
					pSfx = CreateSfx( g_Neuz.m_pd3dDevice, XI_EVE_EVENT_BALLOON, vPos );	// 이벤트 이펙트.
					break;
				case II_SYS_SYS_EVE_0504M6GIFTTICKET:
					pSfx = CreateSfx( g_Neuz.m_pd3dDevice, XI_EVE_EVENT_GIFTTICKET, vPos );	// 이벤트 이펙트.
					break;
				case II_SYS_SYS_EVE_0504M7MOVIETICKET:
					pSfx = CreateSfx( g_Neuz.m_pd3dDevice, XI_EVE_EVENT_MOVIETICKET, vPos );	// 이벤트 이펙트.
					break;
				case II_SYS_SYS_EVE_0504M8OST:
					pSfx = CreateSfx( g_Neuz.m_pd3dDevice, XI_EVE_EVENT_OST, vPos );	// 이벤트 이펙트.
					break;
				default:
					break;
				}
				
				if( pSfx )
					pSfx->SetScale( D3DXVECTOR3(1.5f, 1.5f, 1.5f) );
				
				if( g_pPlayer == pMover )
					g_WndMng.PutString( strString, NULL, 0xff0000 );
			}
			break;
		case 2:		// 획득 이벤트 아이템
			{
				g_WndMng.PutString( strString, pMover, 0xffffffff );
				if( g_pPlayer == pMover )
				{
					CSfx *pSfx = CreateSfx( g_Neuz.m_pd3dDevice, XI_EVE_EVENT_WIN, vPos);	// 이벤트 꽝 이펙트.
					if( pSfx )
						pSfx->SetScale( D3DXVECTOR3(1.0f, 1.0f, 1.0f) );
				}
			}
			break;
		case 3:		// 아이뎀 추가시 실패
			{
				if( g_pPlayer == pMover )
					g_WndMng.PutString( prj.GetText( TID_GAME_LACKSPACE ), NULL, prj.GetTextColor( TID_GAME_LACKSPACE ) ); //0xff0000 );
			}
			break;
		}
	}
}
#endif // __S0420

void CDPClient::OnText( CAr & ar )
{
static	\
TCHAR	szText[MAX_PATH/*260*/];

	ar.ReadString( szText );
	const bool piercingSuccess=_tcsncmp(szText,_T("Piercing successful ("),_countof(_T("Piercing successful ("))-1)==0;
    g_WndMng.PutString(szText,NULL,piercingSuccess?0xff28c850:0xffff0000);
}

void CDPClient::OnRemoveObj( OBJID objid )
{
	CCtrl* pCtrl	= prj.GetCtrl( objid );
	if( IsValidObj( pCtrl ) ) 
	{
//#ifdef __BUGFIX_DIALOGMSG1112
//		g_DialogMsg.ClearMessage( (CObj*)pCtrl );
//#endif	// __BUGFIX_DIALOGMSG1112

		if( pCtrl->GetWorld() != NULL ) 
		{
			if( pCtrl->GetType() == OT_MOVER )
				TRACE( "%s Remove\n", ( (CMover*)pCtrl )->GetName() );

			if( pCtrl == g_pPlayer->m_pVendor )
			{
				if( pCtrl->GetType() == OT_MOVER )
				{
					CMover* pVendor	= (CMover*)pCtrl;
					if( pVendor->IsPlayer() )
					{
						CWndVendor* pWndVendor	= (CWndVendor*)g_WndMng.GetWndBase( APP_VENDOREX );
						if( pWndVendor )
						{
							g_pPlayer->m_pVendor	= NULL;
							pWndVendor->Destroy();
						}
					}
					else
					{
						CWndShop* pWndShop	= (CWndShop*)g_WndMng.GetWndBase( APP_SHOP_ );
						if( pWndShop )
							pWndShop->Destroy();
					}
				}
			}
			
			if( pCtrl == g_pPlayer->m_pTrader )
			{
				g_pPlayer->OnTradeRemoveUser();
				CWndTrade* pWndTrade	= (CWndTrade*)g_WndMng.GetWndBase( APP_TRADE );
				if( pWndTrade )
					pWndTrade->Destroy();

				CWndConfirmTrade* pWndConfirmTrade = (CWndConfirmTrade*)g_WndMng.GetApplet( APP_CONFIRM_TRADE );
				if( pWndConfirmTrade )
					pWndConfirmTrade->Destroy();

				CWndTradeConfirm* pWndTradeConfirm = (CWndTradeConfirm*)g_WndMng.GetWndBase( APP_TRADE_CONFIRM );
				if( pWndTradeConfirm )
				{
					pWndTradeConfirm->Destroy();
				}
				SAFE_DELETE( g_WndMng.m_pWndTradeGold );
			}
			
			// 이 루틴은 못탈수 있다구함 - 현민씨가...
			if( pCtrl == g_pShip )
			{
				g_pShip	= NULL;
			}
			pCtrl->Delete();
		}
		else 
		{
			SAFE_DELETE( pCtrl );
		}
	}
	else {

	}
}

void CDPClient::OnActMsg( OBJID objid, CAr & ar )
{
	DWORD dwMsg;
	int nParam1, nParam2;
	ar >> dwMsg >> nParam1 >> nParam2;

	CMover* pMover	= prj.GetMover( objid );
	if( IsValidObj( (CObj*)pMover ) )
	{
		pMover->SendActMsg( (OBJMSG)dwMsg, nParam1, nParam2 );
	}
}

void CDPClient::OnShipActMsg( OBJID objid, CAr & ar )
{
	DWORD dwMsg;
	int nParam1, nParam2;
	OBJID idShip;
	ar >> dwMsg >> nParam1 >> nParam2 >> idShip;
	
	CMover* pMover	= prj.GetMover( objid );
	if( IsValidObj( pMover ) )
	{
		CShip *pShip = prj.GetShip( idShip );		// pMover가 타고 있는 배.
		if( IsValidObj( pShip ) )
		{
			pShip->SendActMsg( (OBJMSG)dwMsg, nParam1, nParam2 );
		}
	}
//		if( idShip != pShip->GetId() )
//			Error( "OnShipActMsg : 서버로부터 온 배의 아이디(%d)와 클라의 아이디(%d)가 다르다", idShip, pShip->GetId() );
		
}

void CDPClient::OnDamage( OBJID objid, CAr & ar )
{
	OBJID objidAttacker;
	DWORD dwHit;
	ar >> objidAttacker >> dwHit;
	DWORD dwAtkFlags;
	ar >> dwAtkFlags;

	CMover* pMover	= prj.GetMover( objid );	// 데미지 받는 대상.
//	CMover* pAttacker	= prj.GetMover( objidAttacker );
	CCtrl*	pAttacker = prj.GetCtrl( objidAttacker );

	D3DXVECTOR3 vPos;
	FLOAT		fAngle;
//#ifdef __XUZHU
	if( dwAtkFlags & AF_FLYING )
	{
		ar >> vPos;
		ar >> fAngle;

		if( IsValidObj(pMover) )
		{
			pMover->SetPos( vPos );
			pMover->SetAngle( fAngle );
		}
	}
//#endif
	
	if( IsInvalidObj( pAttacker ) )
		return;
	
#ifdef __XUZHU
	if( pAttacker->GetType() == OT_MOVER )
	{
		if( IsValidObj(pAttacker) && ((CMover *)pAttacker)->IsActiveMover() )
		{
			CObj *pTarget = pAttacker->GetWorld()->GetObjFocus();
			if( pTarget != pMover )
			{
				int a = 0;
			}
		} else
		{
			int a = 0;
		}
	}
#endif

	if( IsValidObj( pMover ) )
	{
		pMover->SetHitPoint( -dwHit );
		if( pMover->m_nHitPoint == 0 )		// hp가 비동기 난거같다.  죽었을땐 이리로 날아오지 않는다 원래.
			pMover->m_nHitPoint = 1;		// 그래서 일단 1로 해줌.
		if( pMover->m_pActMover->IsSit() )		// 앉아있다가 맞으면 앉기해제 한다.
			pMover->m_pActMover->ResetState( OBJSTA_MOVE_ALL );
		
		// 맞는놈이 플레이어거나 / 때리는놈이 플레이어일때만 데미지정보를 보여줌.
		CObj* pObj = g_pPlayer->GetWorld()->GetObjFocus();
		
#ifdef __YDAMAGE_RENDER
		// 옵션에서 모든데미지 표시체크가 되었다면 
		if( g_Option.m_bDamageRender )
		{
			// 반경 30미터안에 있는 넘들만 표시
			if( g_pPlayer->IsRangeObj( pMover->GetPos(), 30 ) )
				goto g_PASS;
		}
		else
#endif //__YDAMAGE_RENDER
		{
			if(g_pPlayer->IsAuthHigher( AUTH_GAMEMASTER ) && pObj )
			{
				if( pObj == (CObj*)pMover || pMover->IsActiveMover() || ( pAttacker->GetType() == OT_MOVER && ((CMover *)pAttacker)->IsActiveMover() ) ) 
				{
					goto g_PASS;
				}
			}
		}

		if( pMover->IsActiveMover() || ( pAttacker->GetType() == OT_MOVER && ((CMover *)pAttacker)->IsActiveMover() ) ) 
		{
g_PASS:
	#ifdef __S0504_FLY			
			// 시전중이라면 캔슬시킴
			if( g_pPlayer->IsStateMode( STATE_BASEMOTION_MODE ) && ( pMover == g_pPlayer || pAttacker == g_pPlayer ) )
			{
				SendStateModeCancel( STATE_BASEMOTION_MODE, STATEMODE_BASEMOTION_CANCEL );
			}
	#endif // __S0504_FLY	
		
	#ifdef __NEWATTACK0922
			if( dwAtkFlags & AF_BLOCKING )		// 블록일 때 
			{
				D3DXVECTOR3 vPos = pMover->GetPos();
				vPos.y += 1.5f;
				CSfx *pSfx = CreateSfx( g_Neuz.m_pd3dDevice, XI_HIT_HITBLOCK01, vPos );
				if( pSfx )
					pSfx->SetScale( D3DXVECTOR3( 2.0f, 2.0f, 2.0f ) );
			}
			
	#endif // __NEWATTACK0922
			if( dwAtkFlags & AF_PARRY )
			{
				D3DXVECTOR3 vPos = pMover->GetPos();
				vPos.y += 1.5f;
				CSfx *pSfx = CreateSfx( g_Neuz.m_pd3dDevice, XI_HIT_PARRY01, vPos );
				if( pSfx )
					pSfx->SetScale( D3DXVECTOR3( 2.0f, 2.0f, 2.0f ) );
			}
			else
			if( dwAtkFlags & AF_RESIST )
			{
				if( dwHit == 0 )
				{
					D3DXVECTOR3 vPos = pMover->GetPos();
					vPos.y += 1.5f;
					CSfx *pSfx = CreateSfx( g_Neuz.m_pd3dDevice, XI_HIT_MISS01, vPos );
					if( pSfx )
						pSfx->SetScale( D3DXVECTOR3( 2.0f, 2.0f, 2.0f ) );
				}
				else
					g_DamageNumMng.AddNumber( pMover->GetPos(), dwHit, ( pMover->IsActiveMover()? 0 : 1 ) );
			}
			else
#ifdef __X1207
			if( dwAtkFlags & AF_MISS )		// 
#else
			if( dwAtkFlags & AF_MISS || dwHit == 0 )		// 
#endif
			{
				D3DXVECTOR3 vPos = pMover->GetPos();
				vPos.y += 1.5f;
				CSfx *pSfx = CreateSfx( g_Neuz.m_pd3dDevice, XI_HIT_MISS01, vPos );
				if( pSfx )
					pSfx->SetScale( D3DXVECTOR3( 2.0f, 2.0f, 2.0f ) );
//				g_DamageNumMng.AddNumber( pMover->GetPos(), 0, 4 );
			}
			else
			{
				if( dwAtkFlags & AF_CRITICAL )		// 크리티컬일때
				{
					D3DXVECTOR3 vPos = pMover->GetPos();
					vPos.y += 1.5f;
					CSfx *pSfx = CreateSfx( g_Neuz.m_pd3dDevice, XI_HIT_CRITICAL01, vPos );
					if( pSfx )
						pSfx->SetScale( D3DXVECTOR3( 3.0f, 3.0f, 3.0f ) );
				}

				g_DamageNumMng.AddNumber( pMover->GetPos(), dwHit, ( pMover->IsActiveMover()? 0 : 1 ) );
			}
		}

		if( pAttacker->GetType() == OT_MOVER )
		{
			if( IsValidObj( pAttacker ) )
			{
				if( dwAtkFlags & AF_CRITICAL )
				{
					ItemProp *pItemProp = ((CMover *)pAttacker)->GetActiveHandItemProp();
					if( pItemProp && pItemProp->dwSndAttack2 != NULL_ID )
						PLAYSND( pItemProp->dwSndAttack2, &pAttacker->GetPos() );
				}
				
				if( dwAtkFlags & AF_FLYING )
				{
					pMover->m_pActMover->SetState( OBJSTA_DMG_ALL, OBJSTA_DMG_FLY );
					pMover->SetMotion( MTI_DMGFLY, ANILOOP_CONT );
					if( pAttacker )
					{
						((CMover *)pAttacker)->m_pActMover->SendActMsg( OBJMSG_STOP );		// 어태커는 날려보낸 후엔 일단 서자.
						pMover->m_pActMover->DoDamageFly( pAttacker->GetAngle(), 145.0f, 0.18f );	// 어태커가 보는쪽으로 날려보냄.
					}
				}
			} else
			// 어태커가 유효하지 않다고 나오는 경우 서버로 이사실을 알림.
			{
				if( pMover->IsActiveMover() )
				{
					SendError( FE_INVALIDATTACKER, (int)objidAttacker );
					SendCorrReq( objidAttacker );		// 어태커의 좌표를 보정함.
				}
			}
		}
	} // IsValid( pMover )
}

void CDPClient::OnMoverDeath( OBJID objid, CAr & ar )
{
	DWORD dwMsg;
	OBJID objidAttacker;
	ar >> objidAttacker >> dwMsg;
	CMover* pMover	= prj.GetMover( objid );
	if( IsValidObj( (CObj*)pMover ) )
	{
		int nHitPoint	= pMover->GetHitPoint();
		pMover->SetHitPoint( -nHitPoint );
		CMover* pAttacker	= prj.GetMover( objidAttacker );

		if( g_pPlayer == pMover )
		{
			g_Neuz.m_camera.EndKillCam();
			if( IsValidObj( pAttacker ) && pAttacker != pMover &&
				pAttacker->GetWorld() == pMover->GetWorld() )
				g_Neuz.m_camera.BeginKillCam( objidAttacker, pMover->GetWorld() );
			if( g_WndMng.m_pWndWorld )
				g_WndMng.m_pWndWorld->SetDeathFadePacketState( pMover->m_idPlayer, true );
			WriteLog( "B111 death killer=%lu followed=%d", (unsigned long)objidAttacker, g_Neuz.m_camera.IsKillCam() ? 1 : 0 );
			pMover->GetWorld()->SetObjFocus( NULL );
#ifdef __NPP_050308
			SAFE_DELETE( g_WndMng.m_pWndDuelConfirm );
			SAFE_DELETE( g_WndMng.m_pWndPenaltyPK );
			( (CWndWorld *)g_WndMng.m_pWndWorld )->SetLastTarget( NULL_ID );
#endif // __NPP_050308
		}
		else
		if( pAttacker && g_pPlayer == pAttacker )
		{
			pAttacker->GetWorld()->SetObjFocus( NULL );
#ifdef __NPP_050308
			( (CWndWorld *)g_WndMng.m_pWndWorld )->SetLastTarget( NULL_ID );
#endif	// __NPP_050308
		}
		
//		if( IsValidObj( (CObj*)pAttacker ) )
		// pAttacker가 없을수도있다.
		{
			if( pAttacker )
			{
//				if( pMover->IsActiveMover() )
					if( pAttacker->IsPlayer() )		// pMover를 죽인놈이 유저면
					{
						pMover->m_idMurderer = pAttacker->m_idPlayer;	// pMover의 머더러에 그놈 아이디를 넣음.
						pMover->m_tmDead = g_tmCurrent; //SEC1 * 60 * 10;				// 피케이 당했을때 시간을 설정.
					}

				if( pMover->IsActiveMover() || pAttacker->IsActiveMover() )
					g_DamageNumMng.AddNumber( pMover->GetPos(), nHitPoint, ( pMover->IsActiveMover()? 0 : 1 ) );
				pAttacker->m_pActMover->SetObjHit( NULL_ID );
				pAttacker->ClearDestObj();
			}
			pMover->SendActMsg( OBJMSG_DIE, dwMsg, (int)pAttacker );
			if( pMover->IsActiveMover() ) 
			{
				PlayMusic( BGM_IN_DEATH );
				g_WndMng.PutString( prj.GetText( TID_GAME_DEATH ), NULL, prj.GetTextColor( TID_GAME_DEATH ) );

#ifdef __SCHOOL0722
				if( g_eLocal.GetState( EVE_SCHOOL ) )
				{
					SendHdr( PACKETTYPE_REVIVAL_TO_LODESTAR );
				}
				else
				{
					if( NULL == g_WndMng.m_pWndRevival )		// 부활창 띄움
					{
						g_WndMng.m_pWndRevival	= new CWndRevival;
						g_WndMng.m_pWndRevival->Initialize( &g_WndMng, 0 );
					}
				}
#else	// __SCHOOL0722
				if( NULL == g_WndMng.m_pWndRevival )		// 부활창 띄움
				{
					g_WndMng.m_pWndRevival	= new CWndRevival;
					g_WndMng.m_pWndRevival->Initialize( &g_WndMng, 0 );
				}
#endif	// __SCHOOL0722

#ifdef __YGUIDESYSTEM0923
				CWndWorld* pWndWorld = (CWndWorld*)g_WndMng.GetWndBase( APP_WORLD );
				
				if( pWndWorld ) 
					pWndWorld->m_pWndGuideSystem->SendGuideMessage(APP_DEATH_FIELD);
#endif //__YGUIDESYSTEM0923						

				((CWndWorld*)g_WndMng.m_pWndWorld)->m_bAutoAttack = FALSE;		// g_pPlayer가 죽었으면 오토어택 해제시킴
			}
			CWndWorld* pWndWorld	= (CWndWorld*)g_WndMng.GetWndBase( APP_WORLD );
			if( pWndWorld )
			{
				if( pMover->IsActiveMover() || pWndWorld->m_objidTracking == pMover->GetId() )
					pWndWorld->m_objidTracking	= NULL_ID;
			}
		}
	}
}
#ifdef __V050322_CACHEQUEST
/*
void CDPClient::UpdateQuestItemText( CMover* pMover, int nItemIdx, BOOL bRemove )
{
	// 퀘스트 아이템과 일치하는게 들어오면 매시지 출력 
	if( pMover->IsActiveMover() )
	{
		CString strTemp;
		BOOL bResult = FALSE;
		int i = 0;
for( i = 0; i < pMover->m_nQuestSize; i++ )
		{
			LPQUEST lpQuest = (LPQUEST) &pMover->m_aQuest[ i ];
			QuestProp* pQuestProp = (QuestProp*)prj.m_aPropQuest.GetAt( lpQuest->m_wId );
			// 아이템 갯수 
			int j = 0;
	for( j = 0; j < 4; j++ )
			{
				if( pQuestProp->m_nEndCondItemIdx[ j ] == nItemIdx  )
				{
					if( bRemove == FALSE )
					{
						ItemProp* pItemProp = prj.GetItemProp( pQuestProp->m_nEndCondItemIdx[ j ] );
						int nNum = g_pPlayer->GetItemNum( pQuestProp->m_nEndCondItemIdx[ j ] );
						strTemp.Format( GETTEXT( TID_QUEST_ITEM ), pItemProp->szName, nNum, pQuestProp->m_nEndCondItemNum[ j ] );
						g_WndMng.PutString( strTemp );
					}
					bResult = TRUE;
				}
			}
		}
		if( bResult )
		{
			CWndQuest* pWndQuest = (CWndQuest*)g_WndMng.GetApplet( APP_QUEST );
			if( pWndQuest ) 
				pWndQuest->UpdateText();
		}
	}
}
*/
#endif
void CDPClient::OnCreateItem( OBJID objid, CAr & ar )
{
	CItemElem itemElem;
	CCardElem cardElem;
	CCubeElem cubeElem;

	BYTE nItemType, pnId[MAX_INVENTORY], nCount;
#ifdef __ITEMNUM1025
	short pnNum[MAX_INVENTORY];
#else	// __ITEMNUM1025
	 BYTE pnNum[MAX_INVENTORY];
#endif	// __ITEMNUM1025
	
	ar >> nItemType;

	switch( nItemType )
	{
		case ITYPE_ITEM:	itemElem.Serialize( ar );	break;
		case ITYPE_CARD:	cardElem.Serialize( ar );	break;
		case ITYPE_CUBE:	cubeElem.Serialize( ar );	break;
	}
    ar >> nCount;
    if(ar.IsOverrun()||nCount>MAX_INVENTORY){ar.OnOverrun(NULL,0);return;}
    ar.Read((void*)pnId,sizeof(BYTE)*nCount);
#ifdef __ITEMNUM1025
	ar.Read( (void*)pnNum, sizeof(short) * nCount );
#else	// __ITEMNUM1025
	ar.Read( (void*)pnNum, sizeof(BYTE) * nCount );
#endif	// __ITEMNUM1025

    if(ar.IsOverrun())return;
    CMover* pMover=prj.GetMover(objid);
	if( IsValidObj( (CObj*)pMover ) )
	{
		switch( nItemType )
		{
			case ITYPE_ITEM:
				{
					int i = 0;
for( i = 0; i < nCount; i++ )
					{
                        if(pnId[i]>=pMover->m_Inventory.GetMax()||pnNum[i]<=0)continue;
                        CItemElem* existing=pMover->m_Inventory.GetAtId(pnId[i]);
                        if(existing&&!existing->IsEmpty()&&existing->m_dwItemId==itemElem.m_dwItemId){
                            // Native Add merges counts without changing the old stack identity.
                            existing->m_nItemNum=pnNum[i];
                            if(!existing->m_pTexture)existing->SetTexture();
                        }else{
                            itemElem.m_nItemNum=pnNum[i];
                            pMover->m_Inventory.SetAtId(pnId[i],&itemElem);
                            CItemElem* created=pMover->m_Inventory.GetAtId(pnId[i]);
                            if(created&&!created->m_pTexture)created->SetTexture();
                        }
					}
					break;
				}
#ifndef __OPTIMIZEMOVERITEM1203
			case ITYPE_CARD:
				{
					int i = 0;
for( i = 0; i < nCount; i++ )
						pMover->m_Card.SetAtId( pnId[i], &cardElem );
					break;
				}
			case ITYPE_CUBE:
				{
					int i = 0;
for( i = 0; i < nCount; i++ )
						pMover->m_Cube.SetAtId( pnId[i], &cubeElem );
					break;
				}
#endif	// __OPTIMIZEMOVERITEM1203
		}
#ifdef __V050322_CACHEQUEST
		CWndQuest* pWndQuest = (CWndQuest*)g_WndMng.GetApplet( APP_QUEST );
		if( pWndQuest )  pWndQuest->UpdateText();
#endif // __V050322_CACHEQUEST
	}
}

void CDPClient::OnMoveItem( CAr & ar )
{
	BYTE nItemType, nSrcIndex, nDestIndex;
	ar >> nItemType >> nSrcIndex >> nDestIndex;
    if(ar.IsOverrun())return;

	if( g_pPlayer )
	{
		switch( nItemType )
		{
			case ITYPE_ITEM:	g_pPlayer->m_Inventory.Swap( nSrcIndex, nDestIndex );		break;
#ifndef __OPTIMIZEMOVERITEM1203
			case ITYPE_CARD:	g_pPlayer->m_Card.Swap( nSrcIndex, nDestIndex );	break;
			case ITYPE_CUBE:	g_pPlayer->m_Cube.Swap( nSrcIndex, nDestIndex );	break;
#endif	// __OPTIMIZEMOVERITEM1203
		}
	}
}

void CDPClient::OnSyncItem( OBJID objid, CAr & ar )
{
	CMover* pMover	= prj.GetMover( objid );
	if( IsValidObj( (CObj*)pMover ) )
	{
		pMover->m_Inventory.Serialize( ar );
#ifndef __OPTIMIZEMOVERITEM1203
		pMover->m_Card.Serialize( ar );
		pMover->m_Cube.Serialize( ar );
#endif	// __OPTIMIZEMOVERITEM1203
#ifdef __SSVRBANK
		int i = 0;
for( i = 0 ; i < 3 ; ++i )
		{
			pMover->m_Bank[i].Serialize( ar );
		}
#else // __SSVRBANK
		pMover->m_Bank.Serialize( ar );
#endif // __SSVRBANK
		
		if( pMover == g_pPlayer )
			ar.Read( pMover->m_adwEquipment, sizeof(DWORD) * MAX_HUMAN_PARTS );
	}
}

void CDPClient::OnSetPos( OBJID objid, CAr & ar )
{
	CWorld* pWorld;
	D3DXVECTOR3 vPos;
	ar >> vPos;
    if(ar.IsOverrun())return;

	CCtrl* pCtrl	= prj.GetCtrl( objid );
	if(IsValidObj((CObj*)pCtrl)&&(pWorld=pCtrl->GetWorld())&&pWorld->VecInWorld(vPos))
	{
		if( pCtrl->IsActiveObj() )
		{
#ifndef __BUGFIX_DIALOGMSG1112
			g_DialogMsg.ClearAllMessage( );
#endif	// __BUGFIX_DIALOGMSG1112
			pWorld->SetObjFocus( NULL );
			pWorld->RemoveObj( pCtrl );
			pWorld->ReadWorld( vPos, TRUE );
			pCtrl->SetPos( vPos );
			pWorld->AddObj( pCtrl );
			pWorld->m_pCamera->m_vPos = vPos;
		}
		else 
		{
			if( pCtrl == pWorld->GetObjFocus() )
			{
				pWorld->SetObjFocus( NULL );
			}
//			pWorld->ReadWorld( vPos, FALSE );		// 타 캐릭터까지 리드 월드를 하더라 이것땜에 블링크윙 쓰면 멈추는 현상생김.
			pCtrl->SetPos( vPos );
			if( pCtrl->GetType() == OT_SHIP )		// 배의 경우 
				pCtrl->UpdateLocalMatrix();			// 매트릭스 갱신.
		}
#ifdef __ONLINE
		if( pCtrl->GetType() == OT_MOVER )
			pCtrl->InitInterpolation();
#endif	// __ONLINE
	}
}

void CDPClient::OnSetPosAngle( OBJID objid, CAr & ar )
{
	CWorld* pWorld;
	D3DXVECTOR3 vPos;
	FLOAT fAngle;
	ar >> vPos >> fAngle;
	
	CCtrl* pCtrl	= prj.GetCtrl( objid );
	if( IsValidObj( (CObj*)pCtrl ) && ( pWorld = pCtrl->GetWorld() ) )
	{
		D3DXVECTOR3 vDist = pCtrl->GetPos() - vPos;
		FLOAT fLenSq = D3DXVec3Length( &vDist );
		if( fLenSq > 1.0f * 1.0f )
		{
			pCtrl->SetPos( vPos );
			pCtrl->SetAngle( fAngle );
			if( pCtrl->GetType() == OT_SHIP )		// 배의 경우 
				pCtrl->UpdateLocalMatrix();			// 매트릭스 갱신.
		}
	}
}


void CDPClient::OnReplace( CAr & ar )
{
	DWORD dwWorldID;
	D3DXVECTOR3 vPos;

	ar >> dwWorldID;
	ar >> vPos;

#ifdef __INSTANCE_DUNGEON
	if( dwWorldID > 1000 )
		dwWorldID	/= 1000;
#endif	// __INSTANCE_DUNGEON
    LPWORLD descriptor=g_WorldMng.GetWorldStruct(dwWorldID);
    if(ar.IsOverrun()||!descriptor||!descriptor->IsValid()||!WorldPositionV1::ValidSaveLocation(dwWorldID,vPos.x,vPos.y,vPos.z))return;
    m_expBoxCollection.Reset();
#ifdef __VOICE_CONTROL_V1
    ZeroMemory(m_voiceBindToken,sizeof(m_voiceBindToken));
    m_voiceBindLifetimeMs=0; m_voiceBindAvailable=FALSE;
    m_voiceRelay.Stop();
#endif

// 맵(던전) 로딩시 이미지 출력
#ifdef __DUNGEON_1118
	g_Neuz.m_bTexLoad = TRUE;
	g_Neuz.m_nTexAlpha = 255;
	if(SUCCEEDED(g_Neuz.m_pd3dDevice->BeginScene()))
	{
		// render
		g_Neuz.m_TexLoading.m_size = CSize(FULLSCREEN_WIDTH, FULLSCREEN_HEIGHT);
		g_Neuz.m_2DRender.RenderTexture( CPoint(0,0), &g_Neuz.m_TexLoading, g_Neuz.m_nTexAlpha );
	}
	g_Neuz.m_pd3dDevice->EndScene();
	g_Neuz.m_pd3dDevice->Present( NULL, NULL, NULL, NULL );
#endif //__DUNGEON_1118
	

#ifdef __REPLACE1213
	SetEvent( g_Neuz.m_lti.hStartLoading );
#endif	// __REPLACE1213
//	Clear
	CMover::SetActiveObj( NULL );	
	g_WndMng.SetPlayer( g_pPlayer = NULL );
	g_DialogMsg.ClearAllMessage();
	
	CWndWorld* pWndWorld = (CWndWorld*)g_WndMng.GetWndBase( APP_WORLD );
	pWndWorld->m_dwIdBgmMusic = 0;
	StopMusic();
	g_WorldMng.Open( g_Neuz.m_pd3dDevice, dwWorldID );
	g_WorldMng.Get()->RestoreDeviceObjects( g_Neuz.m_pd3dDevice );
	g_WorldMng.Get()->SetCamera( &g_Neuz.m_camera );
	g_Neuz.m_camera.Transform( D3DDEVICE, g_WorldMng.Get() );
	g_Neuz.m_camera.Reset();
	g_WorldMng.Get()->ReadWorld( vPos );
#ifdef __REPLACE1213
	g_Neuz.m_lti.bLoad	= TRUE;
	Sleep( 0 );
//	SetEvent( g_Neuz.m_lti.hFinishLoading );
//	WaitForSingleObject( g_Neuz.m_lti.hWait, INFINITE );
#endif	// __REPLACE1213
}

void CDPClient::OnDoEquip( OBJID objid, CAr & ar )
{
	BYTE nId, fEquip;
	DWORD dwItemId;
	int		nOption;
	DWORD	idGuild;
	int		nPart = 0;
	
#ifdef __NEWGUILD
	ar >> nId >> dwItemId >> nOption >> idGuild >> fEquip;
#else
	ar >> nId >> dwItemId >> nOption >> fEquip;
#endif
#ifdef __XDUALEQUIP
	ar >> nPart;
#endif

	CMover* pPlayer	= prj.GetMover( objid );
	if( IsValidObj( (CObj*)pPlayer ) )
	{
		if( pPlayer->IsActiveMover() )
		{
			CItemElem* pItemElem	= pPlayer->m_Inventory.GetAtId( nId );
			ASSERT( pItemElem );
				
				pPlayer->DoEquip( pItemElem, fEquip, nPart ); 
				if( g_pBipedMesh )
					CMover::UpdateParts( pPlayer->GetSex(), pPlayer->m_dwSkinSet, pPlayer->m_dwFace, pPlayer->m_dwHairMesh, pPlayer->m_dwHeadMesh, pPlayer->m_adwEquipment, g_pBipedMesh, &pPlayer->m_Inventory );
		}
		else
		{
			pPlayer->DoFakeEquip( dwItemId, nOption, fEquip, nPart, NULL );
		}
	}
}

void CDPClient::OnTrade( OBJID objid, CAr & ar )
{
	CMover* pTrader	= prj.GetMover( objid );
	ASSERT( pTrader );

	if( IsValidObj( (CObj*)pTrader ) )
	{
		u_long uidPlayer;
		ar >> uidPlayer;
		pTrader->m_Inventory.Serialize( ar );
#ifndef __OPTIMIZEMOVERITEM1203
		pTrader->m_Card.Serialize( ar );
		pTrader->m_Cube.Serialize( ar );
#endif	// __OPTIMIZEMOVERITEM1203

//		ar.Read( pTrader->m_adwEquipment, sizeof(DWORD) * MAX_HUMAN_PARTS );

		if( g_pPlayer->m_idPlayer != uidPlayer )
		{
			CItemBase* pItemBase;
			int i = 0;
for( i = 0; i < MAX_INVENTORY; i++ )
			{
				pItemBase	= pTrader->m_Inventory.GetAtId( i );
				if( pItemBase )
					pItemBase->m_pTexture	= CWndItemCtrl::m_textureMng.AddTexture( g_Neuz.m_pd3dDevice, MakePath( DIR_ITEM, pItemBase->GetProp()->szIcon ), 0xffff00ff );
#ifndef __OPTIMIZEMOVERITEM1203
				pItemBase	= pTrader->m_Card.GetAtId( i );
				if( pItemBase )
					pItemBase->m_pTexture	= CWndItemCtrl::m_textureMng.AddTexture( g_Neuz.m_pd3dDevice, MakePath( DIR_ITEM, pItemBase->GetProp()->szIcon ), 0xffff00ff );
				pItemBase	= pTrader->m_Cube.GetAtId( i );
				if( pItemBase )
					pItemBase->m_pTexture	= CWndItemCtrl::m_textureMng.AddTexture( g_Neuz.m_pd3dDevice, MakePath( DIR_ITEM, pItemBase->GetProp()->szIcon ), 0xffff00ff );
#endif	// __OPTIMIZEMOVERITEM1203
			}
			
			g_pPlayer->m_pTrader	= pTrader;
			pTrader->m_pTrader	= g_pPlayer;
			
#ifdef __Y0128
			g_WndMng.CreateApplet( APP_INVENTORY );
#endif				
			
			//		g_WndMng.ObjectExecutor( SHORTCUT_APPLET, APP_TRADE );
			g_WndMng.CreateApplet( APP_TRADE );
		}
		else
		{
			CItemBase* pItemBase;
			int i = 0;
for( i = 0; i < MAX_INVENTORY; i++ )
			{
				pItemBase	= pTrader->m_Inventory.GetAtId( i );
				if( pItemBase )
					pItemBase->m_pTexture	= CWndItemCtrl::m_textureMng.AddTexture( g_Neuz.m_pd3dDevice, MakePath( DIR_ITEM, pItemBase->GetProp()->szIcon ), 0xffff00ff );
#ifndef __OPTIMIZEMOVERITEM1203
				pItemBase	= pTrader->m_Card.GetAtId( i );
				if( pItemBase )
					pItemBase->m_pTexture	= CWndItemCtrl::m_textureMng.AddTexture( g_Neuz.m_pd3dDevice, MakePath( DIR_ITEM, pItemBase->GetProp()->szIcon ), 0xffff00ff );
				pItemBase	= pTrader->m_Cube.GetAtId( i );
				if( pItemBase )
					pItemBase->m_pTexture	= CWndItemCtrl::m_textureMng.AddTexture( g_Neuz.m_pd3dDevice, MakePath( DIR_ITEM, pItemBase->GetProp()->szIcon ), 0xffff00ff );
#endif	// __OPTIMIZEMOVERITEM1203
			}
			
			g_pPlayer->m_pTrader	= pTrader;
			pTrader->m_pTrader	= g_pPlayer;
			
#ifdef __Y0128
			g_WndMng.CreateApplet( APP_INVENTORY );
#endif			
			//		g_WndMng.ObjectExecutor( SHORTCUT_APPLET, APP_TRADE );
			g_WndMng.CreateApplet( APP_TRADE );
		}
	}
}

void CDPClient::OnConfirmTrade( OBJID objid, CAr & ar )
{
	CMover* pTrader	= prj.GetMover( objid );
	if( pTrader != NULL )
	{ 
		// 신청하는 형태의 매시지 박스는 여러개가 날아올 수 있고, 내 의지와는 관계가 없다.
		// 이런 경우 CWndDuelConfirm::OnChildNotify에서 윈도를 닫을 때 Destroy( TRUE )로 해서
		// 메모리에서 완전히 파괴하도록 한다. 안하면 리크로 남던지, ALT+ENTER, ALT+TAB할 때 다운됨.
		//SAFE_DELETE( g_WndMng.m_pWndConfirmTrade );
		if( g_Option.m_bTrade == FALSE )
		{
			SendBlock( 3, g_pPlayer->GetName(), pTrader->GetName() );
			return;
		}

		CWndBase* pWndBaseBuf = g_WndMng.GetWndBase( APP_REPAIR );
		
		if( pWndBaseBuf )
		{
			SendBlock( 4, g_pPlayer->GetName(), pTrader->GetName() );
			return;
		}
		
#ifdef __S0603
		pWndBaseBuf = g_WndMng.GetWndBase( APP_TRADE );
		if( pWndBaseBuf )
		{
			SendBlock( 5, g_pPlayer->GetName(), pTrader->GetName() );
			return;
		}

		pWndBaseBuf = g_WndMng.GetWndBase( APP_CONFIRM_TRADE );
		if( pWndBaseBuf )
		{
			SendBlock( 5, g_pPlayer->GetName(), pTrader->GetName() );
			return;
		}

	#ifndef __THAI_0525VER
		pWndBaseBuf = g_WndMng.GetWndBase( APP_GUILD_BANK );
		if( pWndBaseBuf )
		{
			SendBlock( 8, g_pPlayer->GetName(), pTrader->GetName() );
			return;
		}
	#endif//__THAI_0525VER
#endif // __S0603
		g_WndMng.m_pWndConfirmTrade = new CWndConfirmTrade;
		g_WndMng.m_pWndConfirmTrade->Initialize( NULL, APP_CONFIRM_TRADE );			
		g_WndMng.m_pWndConfirmTrade->OnSetName( pTrader->GetName(), objid );
	}
}

void CDPClient::OnConfirmTradeCancel( OBJID objid, CAr & ar )
{
	g_WndMng.PutString( prj.GetText( TID_GAME_TRADECANCEL ), NULL, prj.GetTextColor( TID_GAME_TRADECANCEL  ) );
}

void CDPClient::OnTradePut( OBJID objid, CAr & ar )
{
	BYTE i, nItemType, nId;
#ifdef __ITEMNUM1025
	short nItemNum;
#else	// __ITEMNUM1025
	BYTE nItemNum;
#endif	// __ITEMNUM1025
	
	ar >> i >> nItemType >> nId >> nItemNum;

	if( g_pPlayer->m_pTrader && g_pPlayer->m_pTrader->m_pTrader == g_pPlayer )
	{
		CMover* pPlayer		= ( objid == g_pPlayer->GetId() ? g_pPlayer : g_pPlayer->m_pTrader );
		CItemBase* pItemBase	= pPlayer->GetItemId( nItemType, nId );
		if( pItemBase )
		{
			pPlayer->m_apTrade[i]	= pItemBase;
			pItemBase->m_nTrade		= nItemNum;
		}
	}
}

void CDPClient::OnTradePutError( OBJID objid, CAr & ar )
{
	g_WndMng.OpenMessageBox( _T( prj.GetText(TID_DIAG_0054) ) );
//	g_WndMng.OpenMessageBox( "확인이 되었으므로 더이상 거래목록를 추가나 제거할수가 없습니다." );
}

void CDPClient::OnTradePull( OBJID objid, CAr & ar )
{
	BYTE i;
	ar >> i;

	if( g_pPlayer->m_pTrader && g_pPlayer->m_pTrader->m_pTrader == g_pPlayer )
	{
		CMover* pPlayer		= ( objid == g_pPlayer->GetId() ? g_pPlayer : g_pPlayer->m_pTrader );
		CItemBase* pItemBase	= pPlayer->m_apTrade[i];
		if( pItemBase && pItemBase->m_nTrade )
		{
			pItemBase->m_nTrade		= FALSE;
			pPlayer->m_apTrade[i]	= NULL;
		}
	}
}

void CDPClient::OnTradePutGold( OBJID objid, CAr & ar )
{
	DWORD dwGold;
	ar >> dwGold;

	CMover* pTrader		= g_pPlayer->m_pTrader;
	ASSERT( pTrader );

	CWndTrade* pWndTrade	= (CWndTrade*)g_WndMng.GetApplet( APP_TRADE );
	if( pWndTrade )
	{
		if( g_pPlayer->GetId() == objid )
			g_pPlayer->m_dwTradeGold	= pWndTrade->m_nGoldI	= dwGold;
		else
			pTrader->m_dwTradeGold	= pWndTrade->m_nGoldYou	= dwGold;
	}
}

void CDPClient::OnTradeClearGold( OBJID objid )
{
	CMover* pTrader		= g_pPlayer->m_pTrader;
	ASSERT( pTrader );

	CWndTrade* pWndTrade	= (CWndTrade*)g_WndMng.GetApplet( APP_TRADE );
	if( pWndTrade )
	{
		if( g_pPlayer->GetId() == objid )
			g_pPlayer->m_dwTradeGold	= pWndTrade->m_nGoldI	= 0;
		else
			pTrader->m_dwTradeGold	= pWndTrade->m_nGoldYou		= 0;
	}
}


void CDPClient::SendTradeOk( void )	
{	
	SendHdr( PACKETTYPE_TRADEOK );	
}

void	CDPClient::SendTradeClearGold( void )
{	
	SendHdr( PACKETTYPE_TRADECLEARGOLD );	
}

void CDPClient::OnTradeCancel( OBJID objid, CAr & ar )
{
	int nMode;
	u_long uidPlayer;
	ar >> uidPlayer;
	ar >> nMode;
	
	CWndTrade* pWndTrade	= (CWndTrade*)g_WndMng.GetApplet( APP_TRADE );
	if( pWndTrade )
		pWndTrade->DoCancel();

	if( nMode )
	{
		if( uidPlayer != g_pPlayer->m_idPlayer )
			g_WndMng.OpenMessageBox( _T( prj.GetText(TID_DIAG_0002) ) );
//			g_WndMng.OpenMessageBox( "거래 거절상태입니다." );
	}
	else
	{
		g_WndMng.OpenMessageBox( _T( prj.GetText(TID_DIAG_0003) ) );
//		g_WndMng.OpenMessageBox( "거래가 취소 되었습니다." );
		CWndTradeConfirm* pWndTradeConfirm = (CWndTradeConfirm*)g_WndMng.GetWndBase( APP_TRADE_CONFIRM );
		if( pWndTradeConfirm )
		{
			pWndTradeConfirm->Destroy();
		}
	}

	SAFE_DELETE( g_WndMng.m_pWndTradeGold );
}

void CDPClient::OnTradelastConfirmOk( OBJID objid, CAr & ar )
{
	if( objid == g_pPlayer->GetId() )
	{
		CWndTradeConfirm* pWndTradeConfirm = (CWndTradeConfirm*)g_WndMng.GetWndBase( APP_TRADE_CONFIRM );
		if( pWndTradeConfirm )
		{
			pWndTradeConfirm->bMsg = TRUE;
			//CString str = "승인을 할동안 기다려 주십시요";
			CString str = prj.GetText(TID_GAME_WAITCOMFIRM);
			CWndStatic* pWndStatic = (CWndStatic*)pWndTradeConfirm->GetDlgItem( WIDC_STATIC1 );
			pWndStatic->SetTitle( str );
			CWndButton * pWndButtonOk = (CWndButton*)pWndTradeConfirm->GetDlgItem( WIDC_YES );
			pWndButtonOk->SetVisible( FALSE );
			CWndButton * pWndButtonNO = (CWndButton*)pWndTradeConfirm->GetDlgItem( WIDC_NO );
			pWndButtonNO->SetVisible( FALSE );
		}
	}
	else
	{
		if( g_pPlayer->m_pTrader )
		{
			CString str;
			// 여기서는 다른 메세지가 나와 야 함
			// 최종 확인 을 누르셨습니다. 등등
			//str += "님 최종 확인 을 누르셨습니다.";
			str.Format( prj.GetText(TID_GAME_FINALCOMFIRM), g_pPlayer->m_pTrader->GetName() );
			//str.Format( prj.GetText( TID_GAME_TRADEACCPET ), g_pPlayer->m_pTrader->GetName() );
			g_WndMng.PutString( str, NULL, prj.GetTextColor( TID_GAME_TRADEACCPET ) );
		}
	}
}

void CDPClient::OnTradeOk( OBJID objid, CAr & ar )
{
	CWndTrade* pWndTrade	= (CWndTrade*)g_WndMng.GetApplet( APP_TRADE );
	if( pWndTrade )
	{
		CWndButton* pWndOkI = (CWndButton*)pWndTrade->GetDlgItem( WIDC_OK_I );
		CWndButton* pWndOkYou= (CWndButton*)pWndTrade->GetDlgItem( WIDC_OK_YOU );
		if( objid == g_pPlayer->GetId() )
		{

			pWndOkI->SetCheck( TRUE );
			pWndOkI->EnableWindow( FALSE );
			g_pPlayer->m_bTradeOk	= TRUE;
		}
		else
		{
			pWndOkYou->SetCheck( TRUE );
			pWndOkYou->EnableWindow( FALSE );
			if( g_pPlayer->m_pTrader )
			{
				g_pPlayer->m_pTrader->m_bTradeOk	= TRUE;
				//g_WndMng.PutString( "상대방이 거래를 확인하였습니다.", NULL, 0xffffff00 );

				CString str;
				str.Format( prj.GetText( TID_GAME_TRADEACCPET ), g_pPlayer->m_pTrader->GetName() );
				g_WndMng.PutString( str, NULL, prj.GetTextColor( TID_GAME_TRADEACCPET ) );
			}
		}
	}
}

void CDPClient::OnTradeConsent( void )
{
	CMover* pTrader;
	pTrader		= g_pPlayer->m_pTrader;

	if( pTrader )
	{
#ifdef __OPTIMIZEMOVERITEM1203
		int cbI	= 0, cbYou	= 0;
		CItemContainer<CItemElem> a( ITYPE_ITEM, MAX_TRADE );
#else	// __OPTIMIZEMOVERITEM1203
		int acbI[3], acbYou[3];
		memset( acbI, 0, sizeof(acbI) );
		memset( acbYou, 0, sizeof(acbYou) );
		CItemContainer<CItemElem> a( ITYPE_ITEM, MAX_TRADE );
		CItemContainer<CCardElem> b( ITYPE_CARD, MAX_TRADE );
		CItemContainer<CCubeElem> c( ITYPE_CUBE, MAX_TRADE );
#endif	// __OPTIMIZEMOVERITEM1203
				
		CItemBase* pItemBase;
		int i = 0;
for( i = 0; i < MAX_TRADE; i++ )
		{
			if( pItemBase = g_pPlayer->m_apTrade[i] )
			{
				g_pPlayer->m_apTrade[i]	= NULL;
				if( pItemBase->m_dwItemType == ITYPE_ITEM ) {
					CItemElem* pItemElem = ( CItemElem* )pItemBase;
					if( pItemElem->GetProp()->dwPackMax > 1 )
					{
						int nTradeNum = pItemElem->m_nItemNum - pItemBase->m_nTrade;
						pItemElem->m_nItemNum = pItemBase->m_nTrade;
						a.Add( pItemElem );
						pItemElem->m_nItemNum = nTradeNum;
						pItemElem->m_nTrade	= 0;
						if( nTradeNum == 0 )
							g_pPlayer->m_Inventory.RemoveAtId( pItemBase->m_dwObjId );	// 제거
					}
					else
					{
						a.Add( pItemElem );
						g_pPlayer->m_Inventory.RemoveAtId( pItemBase->m_dwObjId );
					}
				}
#ifndef __OPTIMIZEMOVERITEM1203
				else if( pItemBase->m_dwItemType == ITYPE_CARD )
				{
					b.Add( (CCardElem*)pItemBase );
					g_pPlayer->m_Card.RemoveAtId( pItemBase->m_dwObjId );
				}
				else if( pItemBase->m_dwItemType == ITYPE_CUBE )
				{
					c.Add( (CCubeElem*)pItemBase );
					g_pPlayer->m_Cube.RemoveAtId( pItemBase->m_dwObjId );
				}
#endif	// __OPTIMIZEMOVERITEM1203
			}
		}
			
		for( i = 0; i < MAX_TRADE; i++ )
		{
			if( pItemBase = pTrader->m_apTrade[i] )
			{
				pTrader->m_apTrade[i]	= NULL;
				if( pItemBase->m_dwItemType == ITYPE_ITEM ) {
					CItemElem* pItemElem = ( CItemElem* )pItemBase;
					if( pItemElem->GetProp()->dwPackMax > 1 )
					{
						int nTradeNum = pItemElem->m_nItemNum - pItemBase->m_nTrade;
						pItemElem->m_nItemNum = pItemBase->m_nTrade;
						g_pPlayer->m_Inventory.Add( pItemElem );
						pItemElem->m_nItemNum = nTradeNum;
						pItemElem->m_nTrade	= 0;
						if( nTradeNum == 0 )
							pTrader->m_Inventory.RemoveAtId( pItemBase->m_dwObjId );	// 제거
					}
					else
					{
						g_pPlayer->m_Inventory.Add( pItemElem );
						pTrader->m_Inventory.RemoveAtId( pItemBase->m_dwObjId );
					}
				}
#ifndef __OPTIMIZEMOVERITEM1203
				else if( pItemBase->m_dwItemType == ITYPE_CARD )
				{
					g_pPlayer->m_Card.Add( (CCardElem*)pItemBase );
					pTrader->m_Card.RemoveAtId( pItemBase->m_dwObjId );
				}
				else if( pItemBase->m_dwItemType == ITYPE_CUBE )
				{
					g_pPlayer->m_Cube.Add( (CCubeElem*)pItemBase );
					pTrader->m_Cube.RemoveAtId( pItemBase->m_dwObjId );
				}
#endif	// __OPTIMIZEMOVERITEM1203
			}
		}

#ifdef __OPTIMIZEMOVERITEM1203
		cbI		= a.GetCount();
		for( i = 0; i < cbI; i++ )
		{
			pItemBase	= a.GetAtId( i );
			pTrader->m_Inventory.Add( (CItemElem*)pItemBase );
		}
#else	// __OPTIMIZEMOVERITEM1203
		acbI[ITYPE_ITEM]		= a.GetCount();
		acbI[ITYPE_CARD]		= b.GetCount();
		acbI[ITYPE_CUBE]		= c.GetCount();
		for( i = 0; i < acbI[ITYPE_ITEM]; i++ )
		{
			pItemBase	= a.GetAtId( i );
			pTrader->m_Inventory.Add( (CItemElem*)pItemBase );
		}
		for( i = 0; i < acbI[ITYPE_CARD]; i++ )
		{
			pItemBase	= b.GetAtId( i );
			pTrader->m_Card.Add( (CCardElem*)pItemBase );
		}
		for( i = 0; i < acbI[ITYPE_CUBE]; i++ )
		{
			pItemBase	= c.GetAtId( i );
			pTrader->m_Cube.Add( (CCubeElem*)pItemBase );
		}
#endif	// __OPTIMIZEMOVERITEM1203
		
//		g_pPlayer->m_dwGold		+= pTrader->m_dwTradeGold;
//		pTrader->m_dwGold	+= g_pPlayer->m_dwTradeGold;
//		g_pPlayer->m_dwGold		-= g_pPlayer->m_dwTradeGold;
//		pTrader->m_dwGold	-= pTrader->m_dwTradeGold;
		g_pPlayer->AddGold( pTrader->m_dwTradeGold, FALSE );
		pTrader->AddGold( g_pPlayer->m_dwTradeGold, FALSE );
		g_pPlayer->AddGold( -g_pPlayer->m_dwTradeGold, FALSE );
		pTrader->AddGold( -pTrader->m_dwTradeGold, FALSE );

		// Clear
		g_pPlayer->m_dwTradeGold	= pTrader->m_dwTradeGold	= 0;
		g_pPlayer->m_pTrader	= pTrader->m_pTrader	= NULL;
		g_pPlayer->m_bTradeOk	= pTrader->m_bTradeOk	= FALSE;
		
		CWndTrade* pWndTrade	= (CWndTrade*)g_WndMng.GetApplet( APP_TRADE );
		if( pWndTrade )
		{
			pWndTrade->Destroy();
		}

		CWndTradeConfirm* pWndTradeConfirm = (CWndTradeConfirm*)g_WndMng.GetWndBase( APP_TRADE_CONFIRM );
		if( pWndTradeConfirm )
		{
			pWndTradeConfirm->Destroy();
		}
	}
}

void CDPClient::OnTradelastConfirm( void )
{
	g_WndMng.m_pWndTradeConfirm = new CWndTradeConfirm;
	g_WndMng.m_pWndTradeConfirm->Initialize( NULL, APP_TRADE_CONFIRM );

	CWndTrade* pWndTrade	= (CWndTrade*)g_WndMng.GetApplet( APP_TRADE );
	if( pWndTrade )
	{
		CWndButton* pWndOkI = (CWndButton*)pWndTrade->GetDlgItem( WIDC_OK_I );
		CWndButton* pWndOkYou= (CWndButton*)pWndTrade->GetDlgItem( WIDC_OK_YOU );
		pWndOkI->SetCheck( TRUE );
		pWndOkI->EnableWindow( FALSE );
		pWndOkYou->SetCheck( TRUE );
		pWndOkYou->EnableWindow( FALSE );
	}
}


void CDPClient::OnOpenShopWnd( OBJID objid, CAr & ar )
{
	CMover* pVendor	= prj.GetMover( objid );
	if( IsValidObj( (CObj*)pVendor ) )
	{
		int i = 0;
for( i = 0; i < MAX_VENDOR_INVENTORY_TAB; i++ )
			pVendor->m_ShopInventory[i]->Serialize( ar );

		SAFE_DELETE( g_WndMng.m_pWndShop );
		g_WndMng.m_pWndShop		= new CWndShop;
		g_pPlayer->m_pVendor	= g_WndMng.m_pWndShop->m_pMover	= pVendor;
		//CWndBase* pWndWorld		= g_WndMng.GetApplet( APP_WORLD );

#ifdef __Y0128
		g_WndMng.CreateApplet( APP_INVENTORY );
#endif

		g_WndMng.m_pWndShop->Initialize( NULL, APP_SHOP_ );
	}
	else
	{
#ifdef __SHOPINVENTORY1201
		CItemContainer<CItemElem> dump( ITYPE_ITEM, MAX_VENDOR_INVENTORY );
#else	// __SHOPINVENTORY1201
		CItemContainer<CItemElem> dump( ITYPE_ITEM, MAX_INVENTORY );
#endif	// __SHOPINVENTORY1201
		int i = 0;
for( i = 0; i < MAX_VENDOR_INVENTORY_TAB; i++ )
			dump.Serialize( ar );	// waste
	}
}

#ifdef __SSVRBANK
void CDPClient::OnPutItemBank( OBJID objid, CAr & ar )
{
	CItemElem itemElem;
	BYTE nSlot;
	ar >> nSlot;
	itemElem.Serialize( ar );
	g_pPlayer->m_Bank[nSlot].Add( &itemElem );
}
#else // __SSVRBANK
void CDPClient::OnPutItemBank( OBJID objid, CAr & ar )
{
	CItemElem itemElem;
	itemElem.Serialize( ar );
	g_pPlayer->m_Bank.Add( &itemElem );
}
#endif // __SSVRBANK

#ifdef __NEWGUILD
void CDPClient::OnPutItemGuildBank(OBJID objid, CAr & ar )
{
	BYTE mode = 0;
	ar >> mode;
	
	CItemElem itemElem;
//	ar.Read( &itemElem, sizeof(CItemElem));
	itemElem.Serialize( ar );
	g_pPlayer->GetGuild()->m_GuildBank.Add( &itemElem );
}

void CDPClient::OnGetItemGuildBank( OBJID objid, CAr & ar )
{
	BYTE mode = 0;
	ar >> mode;

	switch ( mode )
	{
	case	GUILD_PENYA_MINE_UPDATE:
		{
			DWORD	Gold = 0;
			u_long	playerID;
			BYTE	cbCloak;

			ar >> Gold;
			ar >> playerID;
			ar >> cbCloak;

			//g_pPlayer->m_dwGold += Gold;
			g_pPlayer->AddGold( Gold, FALSE );

			if (g_pPlayer->GetGuild()->m_nGoldGuild > Gold)
				g_pPlayer->GetGuild()->m_nGoldGuild -= Gold;
			else
				g_pPlayer->GetGuild()->m_nGoldGuild = 0;

			if( cbCloak != 1 )
			{
				//망토를 사지 않은 경우 공헌도를 하락시킨다.
				g_pPlayer->GetGuild()->DecrementMemberContribution( playerID, Gold, 0 );
			}
			UpdateGuildWnd();

		}
		break;
	case	GUILD_PENYA_ALL_UPDATE:
		{
			DWORD	Gold = 0;
			u_long	playerID;
			BYTE	cbCloak;

			ar >> Gold;
			ar >> playerID;
			ar >> cbCloak;

			if (g_pPlayer->GetGuild()->m_nGoldGuild > Gold)
				g_pPlayer->GetGuild()->m_nGoldGuild -= Gold;
			else
				g_pPlayer->GetGuild()->m_nGoldGuild = 0;

			if( cbCloak != 1 )
			{
				//망토를 사지 않은 경우 공헌도를 하락시킨다.
				g_pPlayer->GetGuild()->DecrementMemberContribution( playerID, Gold, 0 );
			}
			UpdateGuildWnd();
		}
		break;

	case	GUILD_ITEM_MINE_UPDATE:
		{
			CItemElem itemElem;
			itemElem.Serialize( ar );
		
			CItemElem* pTempElem = g_pPlayer->GetGuild()->m_GuildBank.GetAtId(static_cast<CItemBase*>(&itemElem)->m_dwObjId);
			if (pTempElem)
			{
				g_pPlayer->m_Inventory.Add( &itemElem );
				
				if (pTempElem->m_nItemNum > itemElem.m_nItemNum )
					pTempElem->m_nItemNum -= itemElem.m_nItemNum;
				else
					g_pPlayer->GetGuild()->m_GuildBank.RemoveAtId( static_cast<CItemBase*>(&itemElem)->m_dwObjId );
			}
		}
		break;
	case	GUILD_ITEM_ALL_UPDATE:
		{
			CItemElem itemElem;
			itemElem.Serialize( ar );
			
			CItemElem* pTempElem = g_pPlayer->GetGuild()->m_GuildBank.GetAtId(static_cast<CItemBase*>(&itemElem)->m_dwObjId);
			if (pTempElem)
			{
				if (pTempElem->m_nItemNum > itemElem.m_nItemNum )
					pTempElem->m_nItemNum -= itemElem.m_nItemNum;
				else
					g_pPlayer->GetGuild()->m_GuildBank.RemoveAtId( static_cast<CItemBase*>(&itemElem)->m_dwObjId );
			}
		}
		break;
	}
}

#endif

void CDPClient::OnGetItemBank( OBJID objid, CAr & ar )
{
	CItemElem itemElem;
	itemElem.Serialize( ar );
	g_pPlayer->m_Inventory.Add( &itemElem );
}

#ifdef __SSVRBANK
void CDPClient::OnUpdateBankItem( OBJID objid, CAr & ar )
{
	CHAR cParam;
	BYTE nSlot, nId;
	DWORD dwValue;
	
	ar >> nSlot >> nId >> cParam >> dwValue;
	
	if( g_pPlayer)
	{
		g_pPlayer->UpdateItemBank( nSlot, nId, cParam, dwValue );
	}
}
void CDPClient::OnPutGoldBank( OBJID objid, CAr & ar )
{
	BYTE nSlot;
	DWORD dwGold;

	ar >> nSlot;
	ar >> dwGold >> g_pPlayer->m_dwGoldBank[nSlot];
	g_pPlayer->SetGold( dwGold );
}
void CDPClient::OnMoveBankItem( OBJID objid, CAr & ar )
{
}
#else // __SSVRBANK
void CDPClient::OnUpdateBankItem( OBJID objid, CAr & ar )
{
	CHAR cParam;
	BYTE nId;
	DWORD dwValue;
	
	ar >> nId >> cParam >> dwValue;
	
	if( g_pPlayer)
	{
		g_pPlayer->UpdateItemBank( nId, cParam, dwValue );
	}
}
void CDPClient::OnPutGoldBank( OBJID objid, CAr & ar )
{
	DWORD dwGold;

	ar >> dwGold >> g_pPlayer->m_dwGoldBank;
	g_pPlayer->SetGold( dwGold );
}

void CDPClient::OnMoveBankItem( OBJID objid, CAr & ar )
{
	BYTE nSrcIndex, nDestIndex;
	ar >> nSrcIndex >> nDestIndex;
	
	if( g_pPlayer )
	{
		g_pPlayer->m_Bank.Swap( nSrcIndex, nDestIndex );
	}
}
#endif // __SSVRBANK

void CDPClient::OnErrorBankIsFull( OBJID objid, CAr & ar )
{
	//g_WndMng.PutString( "꽉차서 넣을수가 없습니다", NULL, 0xffffff00 );
	g_WndMng.PutString( prj.GetText( TID_GAME_SLOTFULL ), NULL, prj.GetTextColor( TID_GAME_SLOTFULL ) );
}

void CDPClient::OnBankWindow( OBJID objid, CAr & ar )
{
	int nMode;
	ar >> nMode;

	SAFE_DELETE( g_WndMng.m_pWndBank );
	SAFE_DELETE( g_WndMng.m_pWndConfirmBank );
	SAFE_DELETE( g_WndMng.m_pWndBankPassword );
	if( nMode ) // 확인창
	{
		g_WndMng.m_pWndConfirmBank = new CWndConfirmBank;
		g_WndMng.m_pWndConfirmBank->Initialize( NULL, APP_CONFIRM_BANK );
	}
	else // 변경창
	{
		g_WndMng.m_pWndBankPassword = new CWndBankPassword;
		g_WndMng.m_pWndBankPassword->SetBankPassword( 0 );
		g_WndMng.m_pWndBankPassword->Initialize( NULL, APP_BANK_PASSWORD );
	}
}

#ifdef __NEWGUILD
void CDPClient::OnGuildBankWindow( OBJID objid, CAr & ar )
{
	int nMode;
	ar >> nMode;

	switch(nMode) 
	{
	case 0:
		{
			SAFE_DELETE( g_WndMng.m_pWndGuildBank );
			g_WndMng.m_pWndGuildBank = new CWndGuildBank;
			
			int nGuildGold = 0;
			ar >> nGuildGold;

			g_pPlayer->GetGuild()->m_nGoldGuild = nGuildGold;
			g_pPlayer->GetGuild()->m_GuildBank.Serialize(ar);

			g_WndMng.CreateApplet( APP_INVENTORY );
			
			g_WndMng.m_pWndGuildBank->Initialize(NULL, APP_GUILD_BANK);
		}
		break;
	default:
		break;
	}
}
#endif

void CDPClient::OnChangeBankPass( OBJID objid, CAr & ar )
{
	int nMode;
	ar >> nMode;
	if(ar.IsOverrun() || (nMode!=0 && nMode!=1)) { ar.OnOverrun(NULL,0); return; }

	SAFE_DELETE( g_WndMng.m_pWndBank );
	SAFE_DELETE( g_WndMng.m_pWndConfirmBank );
	SAFE_DELETE( g_WndMng.m_pWndBankPassword );
	if( nMode ) // 패스워드가 바꿨음..
	{
		g_WndMng.m_pWndConfirmBank = new CWndConfirmBank;
		g_WndMng.m_pWndConfirmBank->Initialize( NULL, APP_CONFIRM_BANK );
	}
	else	// 암호가 틀려서 못 바꿈
	{
		g_WndMng.m_pWndBankPassword = new CWndBankPassword;
		g_WndMng.m_pWndBankPassword->SetBankPassword( 1 );
		g_WndMng.m_pWndBankPassword->Initialize( NULL, APP_BANK_PASSWORD );				

		g_WndMng.OpenMessageBox( _T( prj.GetText(TID_DIAG_0028) ) );
//		g_WndMng.OpenMessageBox( "암호가 틀렸습니다. 다시 입력해주세요" );
	}
}

void CDPClient::OnConfirmBankPass( OBJID objid, CAr & ar )
{
	int nMode;
	ar >> nMode;
	
	SAFE_DELETE( g_WndMng.m_pWndBank );
	SAFE_DELETE( g_WndMng.m_pWndConfirmBank );
	SAFE_DELETE( g_WndMng.m_pWndBankPassword );
	if( nMode ) // 패스워드 확인 됬�?
	{
#ifdef __Y0128
		g_WndMng.CreateApplet( APP_INVENTORY );
#endif
		
		g_WndMng.m_pWndBank = new CWndBank;
#ifdef __SSVRBANK
		g_WndMng.m_pWndBank->Initialize( &g_WndMng, APP_COMMON_BANK );
#else // __SSVRBANK
		g_WndMng.m_pWndBank->Initialize( &g_WndMng, APP_BANK );
#endif // __SSVRBANK
	}
	else	// 암호가 틀려서 못 바꿈
	{
		g_WndMng.m_pWndConfirmBank = new CWndConfirmBank;
		g_WndMng.m_pWndConfirmBank->Initialize( NULL, APP_CONFIRM_BANK );			
		
		g_WndMng.OpenMessageBox( _T( prj.GetText(TID_DIAG_0028) ) );
//		g_WndMng.OpenMessageBox( "암호가 틀렸습니다. 다시 입력해주세요" );
	}
}

void CDPClient::OnVendor( OBJID objid, CAr & ar )
{
	CMover* pVendor	= prj.GetMover( objid );
	if( IsValidObj( (CObj*)pVendor ) )
	{
		int i = 0;
for( i = 0; i < MAX_VENDOR_INVENTORY_TAB; i++ )
			pVendor->m_ShopInventory[i]->Serialize( ar );
		// release
	}
	else
	{
#ifdef __SHOPINVENTORY1201
		CItemContainer<CItemElem> dump( ITYPE_ITEM, MAX_VENDOR_INVENTORY );
#else	// __SHOPINVENTORY1201
		CItemContainer<CItemElem> dump( ITYPE_ITEM, MAX_INVENTORY );
#endif	// __SHOPINVENTORY1201
		int i = 0;
for( i = 0; i < MAX_VENDOR_INVENTORY_TAB; i++ )
			dump.Serialize( ar );	// waste
	}
}



void CDPClient::OnUpdateVendor( OBJID objid, CAr & ar )
{
	CHAR cTab;
	BYTE nId;
#ifdef __ITEMNUM1025
	short nNum;
#else	// __ITEMNUM1025
	BYTE nNum;
#endif	// __ITEMNUM1025

	ar >> cTab >> nId >> nNum;

	CMover* pVendor	= prj.GetMover( objid );
	if( IsValidObj( (CObj*)pVendor ) )
	{
		CItemElem* pItemElem
				= pVendor->m_ShopInventory[cTab]->GetAtId( nId );
		if( pItemElem )
		{
			if( nNum == 0 )
			{
				pVendor->m_ShopInventory[cTab]->RemoveAtId( nId );
			}
			else
			{
				if( pItemElem )
					pItemElem->m_nItemNum	= nNum;
			}

			CWndShop* pWndShop	= (CWndShop*)g_WndMng.GetApplet( APP_SHOP_ );
			if( pWndShop )
			{
				if( pWndShop->m_pWndConfirmSell->m_pItemElem == pItemElem )
					SAFE_DELETE( pWndShop->m_pWndConfirmSell );
			}
		}
	}
}

void CDPClient::OnUpdateItem( OBJID objid, CAr & ar )
{
	CHAR cType, cParam;
	BYTE nId;
	DWORD dwValue;

	ar >> cType >> nId >> cParam >> dwValue;

	CMover* pMover	= prj.GetMover( objid );
	if( IsValidObj( (CObj*)pMover ) == FALSE )
		return;

#if defined(__ITEMCOOLTIME_VER2_050308)
	CMover* pPlayer	= CMover::GetActiveMover();
	if( !pPlayer ) 
		return;

	if( pMover == pPlayer )
	{
		CItemBase* pItemBase	= pPlayer->GetItemId( cType, nId );
		if( !pItemBase )	
			return;

		ItemProp* pItemProp		= pItemBase->GetProp();
		if( !pItemProp )	
			return;

		DWORD dwGroup = g_pPlayer->m_cooltimeMgr.GetGroup( pItemProp );
		if( dwGroup )
			pPlayer->m_cooltimeMgr.SetTime( dwGroup, pItemProp->GetCoolTime() );	
	}
#endif 

	pMover->UpdateItem( cType, nId, cParam, dwValue );
#ifdef __V050322_CACHEQUEST
	CWndQuest* pWndQuest = (CWndQuest*)g_WndMng.GetApplet( APP_QUEST );
	if( pWndQuest )  
		pWndQuest->UpdateText();
#endif // __V050322_CACHEQUEST

}


void CDPClient::OnSetDestParam( OBJID objid, CAr & ar )
{
	int nDstParameter, nAdjParameterValue, nChgParameterValue;
	ar >> nDstParameter >> nAdjParameterValue >> nChgParameterValue;

	CMover* pMover	= prj.GetMover( objid );
	if( TRUE == IsValidObj( (CObj*)pMover ) )
	{
		pMover->SetDestParam( nDstParameter, nAdjParameterValue, nChgParameterValue );
	}
}

void CDPClient::OnResetDestParam( OBJID objid, CAr & ar )
{
	int nDstParameter, nAdjParameterValue;
	ar >> nDstParameter >> nAdjParameterValue;

	CMover* pMover	= prj.GetMover( objid );
	if( TRUE == IsValidObj( (CObj*)pMover ) )
	{
		pMover->ResetDestParam( nDstParameter, nAdjParameterValue, 0 );
	}
}

void CDPClient::OnSetPointParam( OBJID objid, CAr & ar )
{
	int nDstParameter, nValue;
	ar >> nDstParameter >> nValue;

	CMover* pMover	= prj.GetMover( objid );
	if( TRUE == IsValidObj( (CObj*)pMover ) )
	{
		pMover->SetPointParam( nDstParameter, nValue );
	}
}

// objid를 부활시킴.
void CDPClient::OnResurrection( OBJID objid )
{
	CMover* pMover	= prj.GetMover( objid );
	if( IsValidObj( pMover ) )
	{
		if( pMover == g_pPlayer )
		{
			g_Neuz.m_camera.EndKillCam();
			if( g_WndMng.m_pWndWorld ) g_WndMng.m_pWndWorld->SetDeathFadePacketState( pMover->m_idPlayer, false );
		}
		pMover->m_pActMover->SendActMsg( OBJMSG_RESURRECTION );	// 부활모드로 전환.
		if( g_WndMng.m_pWndRevival && pMover->IsActiveMover() )		// 주인공 캐릭일경우 부활창이 떠있으면 
		{
			g_WndMng.m_pWndRevival->Destroy();	// 없앤다.
		}
/*
#ifdef __NPP_050308
		SLAUGHTER_GRADE grade = prj.GetSlaughterGrade(pMover->m_nSlaughter);
		if( pMover->IsActiveMover() && grade == SLAUGHTER_CHAOTIC && !pMover->IsMode(RECOVERCHAO_MODE) )
		{
			if( g_WndMng.m_pWndRecoverChao == NULL )
			{
				g_WndMng.m_pWndRecoverChao = new CWndRecoverChao;
				g_WndMng.m_pWndRecoverChao->Initialize( );
			}		
		}
#endif //__NPP_050308
*/
	}
}

void CDPClient::OnResurrectionMessage()
{
#ifdef __NPP_050308
	if( g_WndMng.m_pWndResurrectionConfirm == NULL )
	{
		g_WndMng.m_pWndResurrectionConfirm = new CWndResurrectionConfirm;
		g_WndMng.m_pWndResurrectionConfirm->Initialize();
	}
#endif //__NPP_050308
}


void CDPClient::OnSetLevel( OBJID objid, CAr & ar )
{
	WORD wLevel;
	ar >> wLevel;

	CMover* pMover	= prj.GetMover( objid );
	if( IsValidObj( (CObj*)pMover ) )
	{
		if( (int)wLevel > pMover->m_nLevel )	// 레벨업 된상황이면 
		{
#ifdef __Y0216
			if( pMover->m_pActMover && ( pMover->m_pActMover->IsState( OBJSTA_STAND ) || pMover->m_pActMover->IsState( OBJSTA_STAND2 )) )
				pMover->SetMotion( MTI_LEVELUP, ANILOOP_1PLAY, MOP_FIXED );
#endif
			CreateSfx( g_Neuz.m_pd3dDevice, XI_GEN_LEVEL_UP01, pMover->GetPos(), pMover->GetId() );	// 레벨업 이펙트.
		}

		pMover->m_nLevel	= (int)wLevel;
//		DLGMESSAGE( pMover, _T( "Level up!!!" ), 0xffffffff );
	}
}

void CDPClient::OnSetFlightLevel( OBJID objid, CAr & ar )
{
	WORD wFlightLv;
	ar >> wFlightLv;
	
	CMover* pMover	= prj.GetMover( objid );
	if( IsValidObj( (CObj*)pMover ) )
	{
		if( (int)wFlightLv > pMover->m_nFlightLv )	// 레벨업 된상황이면 
		{
			CreateSfx( g_Neuz.m_pd3dDevice, XI_GEN_LEVEL_UP01, pMover->GetPos(), pMover->GetId() );	// 레벨업 이펙트.
		}
		
		pMover->m_nFlightLv	= (int)wFlightLv;
	}
}


void CDPClient::OnSetExperience( OBJID objid, CAr & ar )
{
	EXPINTEGER nExp1, nExp2, nDeathExp;
	WORD wLevel, wDeathLevel;
	ar >> nExp1 >> nExp2 >> wLevel >> nDeathExp >> wDeathLevel;

	CMover* pMover	= prj.GetMover( objid );
	if( IsValidObj( (CObj*)pMover ) )
	{
		pMover->SetExperience( nExp1, nExp2, (int)wLevel );
		if( nDeathExp != static_cast<EXPINTEGER>( -1 ) )
			pMover->m_nDeathExp		= nDeathExp;
		if( wDeathLevel != 0xffff )
			pMover->m_nDeathLevel = wDeathLevel;
	}
}

void CDPClient::OnSetFxp( OBJID objid, CAr & ar )
{
	WORD wFxp, wFlightLv;
	ar >> wFxp >> wFlightLv;
	
	CMover* pMover	= prj.GetMover( objid );
	if( IsValidObj( (CObj*)pMover ) )
	{
		pMover->SetFxp( (int)wFxp, (int)wFlightLv );
	}
}

void CDPClient::OnSetSkillLevel( OBJID objid, CAr & ar )
{
	DWORD dwSkill, dwLevel;
	ar >> dwSkill >> dwLevel;
}

void CDPClient::OnSetSkillExp( OBJID objid, CAr & ar )
{
	int nType, nId;
	EXPINTEGER nExp2;
	DWORD dwExp;
	ar >> nType >> nId >> nExp2 >> dwExp;
	CMover* pMover	= prj.GetMover( objid );	// local player
	if( IsValidObj( (CObj*)pMover ) )
	{
		pMover->m_nExp2		= nExp2;
		LPSKILL pSkill	= &pMover->m_aJobSkill[nId];
		pSkill->dwExp	= dwExp;

		if( pSkill->dwExp >= prj.m_aExpSkill[pSkill->dwLevel+1] )
		{
			pSkill->dwExp	= 0;
			pSkill->dwLevel++;

			ItemProp* pSkillProp = prj.GetSkillProp( pSkill->dwSkill );
			if( pSkillProp == NULL )
				return;

			if( pSkill->dwLevel > pSkillProp->dwExpertMax ) // 렙업을 최대로 하여 렙업을 할수 없음.
			{
				pSkill->dwLevel = pSkillProp->dwAbilityMax;
				pSkill->dwExp = 0;
				return;
			}				

			pMover->PutLvUpSkillName_2( pSkill->dwSkill );
		}
	}
}

void CDPClient::OnRevival( OBJID objid )
{
	CMover* pMover	= prj.GetMover( objid );
	if( IsValidObj( (CObj*)pMover ) )
	{
		if( pMover == g_pPlayer )
		{
			g_Neuz.m_camera.EndKillCam();
			if( g_WndMng.m_pWndWorld ) g_WndMng.m_pWndWorld->SetDeathFadePacketState( pMover->m_idPlayer, false );
		}
		pMover->m_pActMover->ClearState();

		int nRate;
		int nLevel	= pMover->GetLevel();
		if( nLevel == 1 )	nRate	= 8;
		else if( nLevel == 2 )	nRate	= 6;
		else if( nLevel <= 5 )	nRate	= 5;
		else if( nLevel <= 10 )	nRate	= 4;
		else if( nLevel <= 15 )	nRate	= 3;
		else	nRate	= 3;

		pMover->SetHitPoint( pMover->GetMaxHitPoint() * nRate / 10 );
		int nVal	= pMover->GetMaxManaPoint() * nRate / 10;
		if( pMover->GetManaPoint() < nVal )
			pMover->SetManaPoint( nVal );
		nVal	= pMover->GetMaxFatiguePoint() * nRate / 10;
		if( pMover->GetFatiguePoint() < nVal )
			pMover->SetFatiguePoint( nVal );
	}
}

void CDPClient::OnRevivalLodestar( OBJID objid )
{
	CMover* pMover	= prj.GetMover( objid );
	if( IsValidObj( (CObj*)pMover ) )
	{
		if( pMover == g_pPlayer )
		{
			g_Neuz.m_camera.EndKillCam();
			if( g_WndMng.m_pWndWorld ) g_WndMng.m_pWndWorld->SetDeathFadePacketState( pMover->m_idPlayer, false );
		}
		pMover->m_pActMover->ClearState();

		int nRate;
		int nLevel	= pMover->GetLevel();
		if( nLevel == 1 )	nRate	= 8;
		else if( nLevel == 2 )	nRate	= 6;
		else if( nLevel <= 5 )	nRate	= 5;
		else if( nLevel <= 10 )	nRate	= 4;
		else if( nLevel <= 15 )	nRate	= 3;
		else	nRate	= 3;

		pMover->SetHitPoint( pMover->GetMaxHitPoint() * nRate / 10 );
		int nVal	= pMover->GetMaxManaPoint() * nRate / 10;
		if( pMover->GetManaPoint() < nVal )
			pMover->SetManaPoint( nVal );
		nVal	= pMover->GetMaxFatiguePoint() * nRate / 10;
		if( pMover->GetFatiguePoint() < nVal )
			pMover->SetFatiguePoint( nVal );
/*
#ifdef __NPP_050308
		SLAUGHTER_GRADE grade = prj.GetSlaughterGrade(pMover->m_nSlaughter);
		if( pMover->IsActiveMover() && grade == SLAUGHTER_CHAOTIC && !pMover->IsMode(RECOVERCHAO_MODE) )
		{
			if( g_WndMng.m_pWndRecoverChao == NULL )
			{
				g_WndMng.m_pWndRecoverChao = new CWndRecoverChao;
				g_WndMng.m_pWndRecoverChao->Initialize();
			}		
		}
#endif //__NPP_050308
*/
	}
}

void CDPClient::OnRevivalLodelight( OBJID objid )
{
	CMover* pMover	= prj.GetMover( objid );
	if( IsValidObj( (CObj*)pMover ) )
	{
		if( pMover == g_pPlayer )
		{
			g_Neuz.m_camera.EndKillCam();
			if( g_WndMng.m_pWndWorld ) g_WndMng.m_pWndWorld->SetDeathFadePacketState( pMover->m_idPlayer, false );
		}
		pMover->m_pActMover->ClearState();
		pMover->SetHitPoint( pMover->GetMaxHitPoint() / 5 );
/*
#ifdef __NPP_050308
		SLAUGHTER_GRADE grade = prj.GetSlaughterGrade(pMover->m_nSlaughter);
		if( pMover->IsActiveMover() && grade == SLAUGHTER_CHAOTIC && !pMover->IsMode(RECOVERCHAO_MODE) )
		{
			if( g_WndMng.m_pWndRecoverChao == NULL )
			{
				g_WndMng.m_pWndRecoverChao = new CWndRecoverChao;
				g_WndMng.m_pWndRecoverChao->Initialize( );
			}		
		}
#endif //__NPP_050308
*/
	}
}

void CDPClient::OnSetGrowthLearningPoint( OBJID objid, CAr & ar )
{
	long nRemainGP, nRemainLP;
	ar >> nRemainGP >> nRemainLP;

	CMover* pMover	= prj.GetMover( objid );
	if( IsValidObj( (CObj*)pMover ) )
	{
		pMover->m_nRemainGP	= nRemainGP;
		pMover->m_nRemainLP	= nRemainLP;
	}
}

void CDPClient::OnSetStatLevel( OBJID objid, CAr & ar )
{
	CHAR chID;
	long nValue, nRemainGP;
	ar >> chID >> nValue >> nRemainGP;

	CMover* pMover	= prj.GetMover( objid );

	LPCTSTR lpString	= NULL;
	DWORD dwColor	= 0;

	if( IsValidObj( (CObj*)pMover ) )
	{
		switch( chID )
		{
			case 100:
				pMover->SetStr( nValue );
				lpString	= prj.GetText( TID_GAME_STRUP );
				dwColor		= prj.GetTextColor( TID_GAME_STRUP );
				break;
			case 101:
				pMover->SetSta( nValue );
				lpString	= prj.GetText( TID_GAME_STAUP );
				dwColor		= prj.GetTextColor( TID_GAME_STAUP );
				break;
			case 102:
				pMover->SetDex( nValue );
				lpString	= prj.GetText( TID_GAME_DEXUP );
				dwColor		= prj.GetTextColor( TID_GAME_DEXUP );
				break;
			case 103:
				pMover->SetInt( nValue );
				lpString	= prj.GetText( TID_GAME_INTUP );
				dwColor		= prj.GetTextColor( TID_GAME_INTUP );
				break;
		}
		pMover->m_nRemainGP	= nRemainGP;
		CWndBase* pWndBase	= g_WndMng.GetWndBase( APP_CHARACTER );
		if( pWndBase ) {
			( (CWndCharacter*)pWndBase )->m_wndStateDetail.m_fWaitingConfirm	= FALSE;
		}
		g_WndMng.PutString( lpString, NULL, dwColor );
	}
}

void CDPClient::OnSetJobLevel( OBJID objid, CAr & ar )
{
	CHAR chID;
	long nValue, nRemainLP;
	ar >> chID >> nValue >> nRemainLP;

	CMover* pMover	= prj.GetMover( objid );
	if( IsValidObj( (CObj*)pMover ) )
	{
		DWORD dwOldJobLv	= pMover->m_aJobLv[chID];
		pMover->m_aJobLv[chID]	= nValue;
		pMover->m_nRemainLP	= nRemainLP;
		CWndBase* pWndBase	= g_WndMng.GetWndBase( APP_CHARACTER );
		if( pWndBase ) {
			( (CWndCharacter*)pWndBase )->m_wndPvp.m_fWaitingConfirm	= FALSE;
		}

		LPCTSTR lpString	= prj.GetText( TID_GAME_JOBLVLUP );
		DWORD dwColor	= prj.GetTextColor( TID_GAME_JOBLVLUP );
		g_WndMng.PutString( lpString, NULL, dwColor );

//		TID_GAME_REAPSKILL^%1
		if( chID == pMover->GetJob() )
		{
			int nNumOfJobSkill	= prj.m_aJobSkillNum[pMover->GetJob()];
			int	nPos	= prj.m_aJobSkillNum[JOB_VAGRANT];
			if( FALSE == pMover->IsExpert() )	// pro
				nPos	+= prj.m_aJobSkillNum[pMover->GetJobBase()];
			int i = 0;
for( i = nPos; i < ( nPos + nNumOfJobSkill ); i++ )
			{
				LPSKILL pSkill	= pMover->GetSkill( 0, i );
				if( pSkill )
				{
					DWORD dwReqDisLv	= pSkill->GetProp()->dwReqDisLV;
					if( dwOldJobLv < dwReqDisLv && (DWORD)nValue >= dwReqDisLv )
					{
						CString str;
						str.Format( prj.GetText( TID_GAME_REAPSKILL ), pSkill->GetProp()->szName );
						g_WndMng.PutString( (LPCTSTR)str, NULL, prj.GetTextColor( TID_GAME_REAPSKILL ) );
					}
				}
			}
		}

		CWndSkillTreeEx* pSkillTree = (CWndSkillTreeEx*)g_WndMng.GetWndBase( APP_SKILL );
		
		if( pSkillTree )
			pSkillTree->InitItem(g_pPlayer->GetJob(), g_pPlayer->m_aJobSkill );
	}
}

void CDPClient::OnSetChangeJob( OBJID objid, CAr & ar )
{
	int nJob;
	CMover* pMover = prj.GetMover( objid );
	if( IsValidObj( (CObj*)pMover ) )
	{
		ar >> nJob;
		pMover->m_nJob = nJob;

		int i = 0;
for( i = MAX_JOB_SKILL; i < MAX_SKILL_JOB; i++ )
		{
			pMover->m_aJobSkill[ i ].dwSkill = NULL_ID;
			pMover->m_aJobSkill[ i ].dwLevel = 1;
		}

		ar.Read( (void*)&pMover->m_aJobSkill[ 0 ], sizeof(SKILL) *  ( MAX_JOB_SKILL + MAX_EXPERT_SKILL + MAX_PRO_SKILL ) );
		
		ar.Read( (void*)pMover->m_aJobLv, sizeof(DWORD) * MAX_JOB );
 
		CWndSkillTreeEx* pSkillTree = (CWndSkillTreeEx*)g_WndMng.GetWndBase( APP_SKILL );

		if( pSkillTree )
			pSkillTree->InitItem(g_pPlayer->GetJob(), g_pPlayer->m_aJobSkill );
		
		if( pMover->IsActiveMover() )
		{

#ifdef __Y0216
			if( pMover->m_pActMover && ( pMover->m_pActMover->IsState( OBJSTA_STAND ) || pMover->m_pActMover->IsState( OBJSTA_STAND2 )) )
				pMover->SetMotion( MTI_LEVELUP, ANILOOP_1PLAY, MOP_FIXED );
#endif
			CreateSfx(g_Neuz.m_pd3dDevice,XI_GEN_LEVEL_UP01,pMover->GetPos(),pMover->GetId());
			PlayMusic( BGM_IN_LEVELUP );
			CString str;
			str.Format( prj.GetText( TID_EVE_CHGJOB ), pMover->GetJobString() );
			g_WndMng.PutString( (LPCTSTR)str, NULL, prj.GetTextColor( TID_EVE_CHGJOB ) );

#ifdef __YGUIDESYSTEM0923
			CWndWorld* pWndWorld = (CWndWorld*)g_WndMng.GetWndBase( APP_WORLD );
			
			if( pWndWorld ) 
			{
				pWndWorld->m_pWndGuideSystem->ChangeModel( pMover->GetJob() );
				pWndWorld->m_pWndGuideSystem->SetAni( pMover->GetJob(), CWndGuideSystem::ANI_IDLE );
				pWndWorld->m_pWndGuideSystem->SendGuideMessage(APP_SKILL_AFTERJOB);
			}
#endif //__YGUIDESYSTEM0923
//			if( TRUE == pMover->IsExpert() )
//				g_WndMng.PutString( prj.GetText( TID_GAME_FLYLVLUP ), NULL, prj.GetTextColor( TID_GAME_FLYLVLUP ) );
		}			
	}
	else
	{
		ar >> nJob;
		CMover TempMover;

		TempMover.m_nJob = nJob;
		if( TempMover.IsExpert() )
			ar.Read( (void*)&TempMover.m_aJobSkill[ MAX_JOB_SKILL ], sizeof(SKILL) *  ( MAX_EXPERT_SKILL ) );
		else
			ar.Read( (void*)&TempMover.m_aJobSkill[ MAX_EXPERT_SKILL ], sizeof(SKILL) *  ( MAX_PRO_SKILL ) );

		ar.Read( (void*)TempMover.m_aJobLv, sizeof(DWORD) * MAX_JOB );
	}
}

void CDPClient::OnSetNearChangeJob( OBJID objid, CAr & ar )
{
	int nJob;
	CMover* pMover = prj.GetMover( objid );
	if( IsValidObj( (CObj*)pMover ) )
	{
		ar >> nJob;
		pMover->m_nJob = nJob;

		if( pMover->IsExpert() )
			ar.Read( (void*)&pMover->m_aJobSkill[ MAX_JOB_SKILL ], sizeof(SKILL) *  ( MAX_EXPERT_SKILL ) );
		else
			ar.Read( (void*)&pMover->m_aJobSkill[ MAX_EXPERT_SKILL ], sizeof(SKILL) *  ( MAX_PRO_SKILL ) );

		CreateSfx(g_Neuz.m_pd3dDevice,XI_GEN_LEVEL_UP01,pMover->GetPos(),pMover->GetId());

#ifdef __Y0216
		if( pMover->m_pActMover && ( pMover->m_pActMover->IsState( OBJSTA_STAND ) || pMover->m_pActMover->IsState( OBJSTA_STAND2 )) )
			pMover->SetMotion( MTI_LEVELUP, ANILOOP_1PLAY,  MOP_FIXED );
#endif
		
	}
	else
	{
		ar >> nJob;
		CMover TempMover;

		TempMover.m_nJob = nJob;
		if( TempMover.IsExpert() )
			ar.Read( (void*)&TempMover.m_aJobSkill[ MAX_JOB_SKILL ], sizeof(SKILL) *  ( MAX_EXPERT_SKILL ) );
		else
			ar.Read( (void*)&TempMover.m_aJobSkill[ MAX_EXPERT_SKILL ], sizeof(SKILL) *  ( MAX_PRO_SKILL ) );

	}
}

void CDPClient::OnSetDestPos( OBJID objid, CAr & ar )
{
//	TRACE( "OnSetDestPos()\n" );
	D3DXVECTOR3 vPos;
	BYTE fForward;
#ifdef __J0520
	VECTOR v1 = {0};
	ar.Read( &v1, sizeof(VECTOR) );
	vPos.x	= (float)v1.x / 100.0f;		vPos.y	= (float)v1.y / 100.0f;		vPos.z	= (float)v1.z / 100.0f;
	fForward	= (BOOL)v1.r;
#else	// __J0520
	ar >> vPos >> fForward;
#endif	// __J0520

	if( ar.IsOverrun() ) return;
	CMover* pMover	= prj.GetMover( objid );
	if(IsValidObj(pMover)&&pMover->m_pActMover&&pMover->GetWorld()&&pMover->GetWorld()->VecInWorld(vPos))
	{
		pMover->m_pActMover->DefaultSet();
		pMover->BehaviorActionForceSet();	// 명령이 행동 명령이면 강제 동기하고, 무빙 명령이면 무시한다.
		pMover->SetDestPos( vPos, (fForward != 0), FALSE );
	}
}

void CDPClient::OnSetDestAngle( OBJID objid, CAr & ar )
{
	float fDestAngle;
	BYTE fLeft;
	ar >> fDestAngle >> fLeft;
    if(ar.IsOverrun()||!_finite((double)fDestAngle)||fLeft>1)return;

	CMover* pMover	= prj.GetMover( objid );
	if( IsValidObj( (CObj*)pMover ) )
		pMover->SetDestAngle( fDestAngle, (fLeft != 0) );
}

void CDPClient::OnSetMovePattern( OBJID objid, CAr & ar )
{
	FLOAT fAngle, fAngleX;
	D3DXVECTOR3 vPos;
	int		nPattern;
	
	ar >> nPattern >> vPos >> fAngle >> fAngleX;
	
	CMover* pMover	= prj.GetMover( objid );
	if( IsValidObj( pMover ) )
	{
#ifdef __XFLYAI0524		
		pMover->SetMovePattern( nPattern );
#endif
		pMover->SetPos( vPos );
		pMover->SetAngle( fAngle );
		pMover->SetAngleX( fAngleX );
#ifdef __XUZHU
		DWORD dwColor = xRand();
		g_WndMng.PutString( "Move pattern complete.", NULL, dwColor );
#endif
	}
}

void CDPClient::OnMovingActMsg( OBJID objid, CAr & ar )
{
	D3DXVECTOR3 vPos;
	BYTE fMoving, fForward;
	DWORD dwMsg;
	int nParam1, nParam2;
	float fAngle;
	ar >> vPos >> fAngle >> fMoving >> fForward >> dwMsg >> nParam1 >> nParam2;

	CMover* pMover	= prj.GetMover( objid );
	if( IsValidObj( (CObj*)pMover ) )
		pMover->AddMovingActMsg( vPos, fAngle, fMoving, fForward, dwMsg, nParam1, nParam2 );
}

void CDPClient::OnMeleeAttack( OBJID objid, CAr & ar )
{
	DWORD dwAtkMsg;
	OBJID id;
	int	nParam2, nParam3;
	ar >> dwAtkMsg >> id >> nParam2 >> nParam3;

	CMover* pMover	= prj.GetMover( objid );
	if( IsValidObj( (CObj*)pMover ) )
	{
		if( pMover->SendActMsg( (OBJMSG)dwAtkMsg, id, nParam2, nParam3 ) == 0 )
			pMover->m_pActMover->m_qMeleeAtkMsg.AddTail( (OBJMSG)dwAtkMsg, id, nParam2, nParam3 );
	}
}

void CDPClient::OnMeleeAttack2( OBJID objid, CAr & ar )
{
	DWORD dwAtkMsg;
	OBJID id;
	int	nParam2, nParam3;
	ar >> dwAtkMsg >> id >> nParam2 >> nParam3;
	
	CMover* pMover	= prj.GetMover( objid );
	if( IsValidObj( (CObj*)pMover ) )
	{
		if( pMover->SendActMsg( (OBJMSG)dwAtkMsg, id, nParam2, nParam3 ) == 0 )
		{
#ifdef __BUGFIX_MELEEATTACK1108
			pMover->m_pActMover->m_qMeleeAtkMsg.AddTail( (OBJMSG)dwAtkMsg, id, nParam2, nParam3 );
#endif	// __BUGFIX_MELEEATTACK1108
		}
	}
}


void CDPClient::OnMagicAttack( OBJID objid, CAr & ar )
{
	DWORD dwAtkMsg;
	OBJID id;
	int	nParam2, nParam3, nMagicPower, idSfxHit;
	ar >> dwAtkMsg >> id >> nParam2 >> nParam3 >> nMagicPower >> idSfxHit;

	CMover* pMover	= prj.GetMover( objid );
	if( IsValidObj( pMover ) )
	{
		CCtrl* pTarget		= prj.GetCtrl( id );
		if( IsValidObj( pTarget ) ) 
		{
			if( pMover->DoAttackMagic( pTarget, nMagicPower, idSfxHit ) == 0 )
				pMover->m_pActMover->m_qMagicAtkMsg.AddTail( (OBJMSG)dwAtkMsg, id, nParam2, nParam3, nMagicPower, idSfxHit );
		}
	}
}

void CDPClient::OnRangeAttack( OBJID objid, CAr & ar )
{
	DWORD dwAtkMsg;
	OBJID id;
	int nParam2, nPower;
	int	idSfxHit;
	DWORD dwItemID;

	ar >> dwAtkMsg >> id >> nParam2 >> nPower >> idSfxHit;
	dwItemID = nParam2;	// NULL_ID나 0이 올수 있음.
	CMover* pMover	= prj.GetMover( objid );
	CMover* pTarget = prj.GetMover( id );
#ifdef	__ACROBAT_0504
	if( IsValidObj( pMover ) )
	{
		if( IsValidObj( pTarget ) ) 
		{
			if( pMover->DoAttackRange( pTarget, dwItemID, idSfxHit ) == 0 )
				pMover->m_pActMover->m_qMagicAtkMsg.AddTail( (OBJMSG)dwAtkMsg, id, 1, dwItemID, 0, idSfxHit );
		}
	}
#else	// !__ACROBAT_0504
	if( IsValidObj( pMover ) ) 
	{
		pMover->DoAttackRange( pTarget, dwItemID, idSfxHit );
	}
#endif //!__ACROBAT_0504
}

void CDPClient::OnAttackSP( OBJID objid, CAr & ar )
{
	DWORD dwAtkMsg;
	OBJID id;
	int nParam2, nParam3;
	DWORD dwItemID;
	
	ar >> dwAtkMsg >> id >> nParam2 >> nParam3;
	dwItemID = nParam2;	// NULL_ID나 0이 올수 있음.
	CMover* pMover	= prj.GetMover( objid );
	CMover* pTarget = prj.GetMover( id );
	if( IsValidObj( pMover ) ) 
	{
		pMover->DoAttackSP( pTarget, dwItemID );
	}
}

void CDPClient::OnUseSkill( OBJID objid, CAr & ar )
{
	OBJID id;
	int nUseType = 0;
	int nCastingTime = 0;
#ifdef __OPTIMIZETHAI0805
	DWORD dwSkill, dwLevel;
	ar >> dwSkill >> dwLevel;
#else	// __OPTIMIZETHAI0805
	WORD wType, wIdx;
	ar >> wType >> wIdx;
#endif	// __OPTIMIZETHAI0805
	ar >> id >> nUseType >> nCastingTime;
	CMover* pMover	= prj.GetMover( objid );
	if( IsValidObj( (CObj*)pMover ) )
	{
		pMover->m_dwReqFlag &= (~REQ_USESKILL);	// 응답 받았음.
#ifdef __OPTIMIZETHAI0805
		pMover->DoUseSkill( 0, -1, id, (SKILLUSETYPE)nUseType, nCastingTime, dwSkill, dwLevel );
#else	// __OPTIMIZETHAI0805
		pMover->DoUseSkill( wType, wIdx, id, (SKILLUSETYPE)nUseType, nCastingTime );
#endif	// __OPTIMIZETHAI0805
	}
}

void CDPClient::OnClearUseSkill( OBJID objid )
{
	CMover *pMover = prj.GetMover( objid );
	if( IsInvalidObj(pMover) )	return;

	pMover->m_dwReqFlag &= (~REQ_USESKILL);	// 응답 받았음.
	if( pMover->IsActiveMover() )		// g_pPlayer일경우 
	{
		CWndTaskBar* pTaskBar = g_WndMng.m_pWndTaskBar;
		pTaskBar->m_nExecute = 0;		// 실제 스킬바 사용중으로 전환.
		g_WndMng.m_pWndWorld->SetNextSkill( NEXTSKILL_NONE );
	}
}

void CDPClient::OnCrime( OBJID objid )
{
	CMover *pMover = prj.GetMover( objid );
	if( IsInvalidObj(pMover) )	return;
	
	pMover->m_tmCrime = timeGetTime();
}

void CDPClient::OnSetSlaughterPoint( OBJID objid, CAr & ar )
{
	int nVal;
	int nNumKill;
	ar >> nVal >> nNumKill;
	
	CMover* pPlayer	= prj.GetMover( objid );
	if( IsValidObj( (CObj*)pPlayer ) ) 
	{
		pPlayer->m_nSlaughter = nVal;
		pPlayer->m_nNumKill = nNumKill;
#ifdef __NPP_050308
		KarmaProp* pProp = prj.GetKarmaProp( g_pPlayer->m_nSlaughter );
		if( pProp )
		{
			if( pProp->nGrade == -6 )					
			{
				if( g_WndMng.m_pWndShop )
					g_WndMng.m_pWndShop->Destroy();
				SendCloseShopWnd();
				g_WndMng.PutString( prj.GetText( TID_PK_MARKETNOUSE ), NULL, prj.GetTextColor( TID_PK_MARKETNOUSE ) );	// 사신은 상점을 이용할수 업습니다
			}
		}
#endif // __NPP_050308
#ifdef __V050322_CACHEQUEST
		CWndQuest* pWndQuest = (CWndQuest*)g_WndMng.GetApplet( APP_QUEST );
		if( pWndQuest )  pWndQuest->UpdateText();
#endif // __V050322_CACHEQUEST
	}
}

void CDPClient::OnSetFame( OBJID objid, CAr & ar )
{
	int nFame;
	ar >> nFame;
	
	CMover* pPlayer	= prj.GetMover( objid );
	if( IsValidObj( (CObj*)pPlayer ) ) 
	{
		pPlayer->m_nFame = nFame;
	}
}

void CDPClient::OnSetFuel( OBJID objid, CAr & ar )
{
	int nFuel;
	int	tmAccFuel;
	ar >> nFuel >> tmAccFuel;
	
	CMover* pPlayer	= prj.GetMover( objid );
	if( IsValidObj( (CObj*)pPlayer ) ) 
	{
		pPlayer->m_nFuel = nFuel;
		if( nFuel == 0 )	// 연료가 없으면 제자리에 멈춤
			pPlayer->SendActMsg( OBJMSG_ACC_STOP );	
		pPlayer->m_tmAccFuel = tmAccFuel;
	}
}


void CDPClient::OnCreateSfxObj( OBJID objid, CAr & ar )
{
	DWORD dwSfxObj;
	float	x, y, z;
	ar >> dwSfxObj >> x >> y >> z;

	D3DXVECTOR3 vWorld( x, y, z );		// 이 좌표가 지정되어 있다면 여기다 sfx를 생성.
	D3DXVECTOR3 vPos;

	CCtrl* pObj	= prj.GetCtrl( objid );
	if( IsValidObj( (CObj*)pObj ) ) 
	{
		OBJID idObj = pObj->GetId();
		if( x || y || z )		// 절대좌표가 있으면 그곳을 생성 위치로 한다.
		{
			idObj = NULL_ID;
			vPos = vWorld;
		}
		else
			vPos = pObj->GetPos();	// 없으면 오브젝트 좌표로 한다.
#ifdef __XSKILL1216
		CreateSfx( g_Neuz.m_pd3dDevice, dwSfxObj, vPos, idObj, vPos, idObj );
#else
		CreateSfx( g_Neuz.m_pd3dDevice, dwSfxObj, vPos, idObj );
#endif
	}
}

void CDPClient::OnCreateSfxAllow( OBJID objid, CAr & ar )
{
	TRACE( "ON RANGE ATTACK\n" );
	DWORD dwSfxObjAllow;
	DWORD dwSfxObjHit;
	D3DXVECTOR3 v3DestPos;
	int   idTarget;
	ar >> dwSfxObjAllow >> dwSfxObjHit >> v3DestPos.x >> v3DestPos.y >> v3DestPos.z >> idTarget;
	
	CCtrl* pObj	= prj.GetCtrl( objid );
	if( IsValidObj( (CObj*)pObj ) ) 
	{
		CMover* pHit = prj.GetMover( idTarget );	// 타겟의 포인터를 얻어냄.
		
		if( IsInvalidObj(pHit) )	
			return;						

		CMover* pMover = (CMover*)pObj;

		D3DXVECTOR3 vPosDest = pHit->GetPos() + D3DXVECTOR3( 0.0f, 1.0f, 0.0f ); // 발사 지점을 임의로 올려준다. 땜빵 
		D3DXVECTOR3 vPosSrc  = pMover->GetPos() + D3DXVECTOR3( 0.0f, 1.0f, 0.0f ); // 발사 지점을 임의로 올려준다. 땜빵 

		CSfx* pSfx = NULL;

		pSfx = pMover->CreateSfxArrow( dwSfxObjAllow, dwSfxObjHit, vPosDest, idTarget );
	}
}


void CDPClient::OnDefinedText( CAr & ar )
{
	TCHAR lpString[1024], argv[32][256], *pargv[32];
	int argc	= 0;

	DWORD dwText;
	ar >> dwText;
	ar.ReadString( lpString );

	if( dwText == TID_GAME_REAPMONEY )
	{
		//예외처리: 돈 문자열에 ','가 들어가서 CScanner로 작업하기 원할치 않다.
		CString rString;
		AfxExtractSubString( rString, lpString, 0, ' ' );
		strcpy( argv[0], rString );
		AfxExtractSubString( rString, lpString, 1, ' ' );
		strcpy( argv[1], rString );
		argc = 2;
	}
	else
	{
		CScanner s( lpString );
		s.GetToken();
		while( s.tok != FINISHED )
		{
			_tcscpy( argv[argc], s.Token );
			argc++;
			s.GetToken();
		}
	}

	int i = 0;
for( i = 0; i < argc; i++ )
	{
		pargv[ i ] = argv[ i ];
	}

	CString string;
	string.FormatV( prj.GetText( dwText ), (va_list) pargv );
	g_WndMng.PutString( (LPCTSTR)string, NULL, prj.GetTextColor( dwText ) );
}

void CDPClient::OnDefinedText1( CAr & ar )
{
	DWORD dwText;
	ar >> dwText;

	//if( dwText == TID_EVE_REAPITEM )
	//{
	//g_pPlayer->GetItemNum( )
	//	itoa( 10, pargv[ i ], 10 );
	//}
#ifdef __J0323
	if( dwText == TID_GAME_REPAIRITEM )
	{
	}
#endif	// __J0323
	CString strText	= GETTEXT( dwText );
	
	DWORD dwColor	= prj.GetTextColor( dwText );
	g_WndMng.PutString( (LPCTSTR)strText, NULL, dwColor );
}

void CDPClient::OnGameTimer( CAr & ar )
{
	double dCurrentTime;
	ar >> dCurrentTime;

	g_GameTimer.SetCurrentTime( dCurrentTime );

	int i = 0;
for( i = 0 ; i < MAX_SKILL ; i++ )
	{
		g_WndMng.m_dwSkillTime[i] = 0;
	}
	
}

void CDPClient::OnGameJoin( CAr & ar )
{
	ar >> g_WndMng.m_dwSavePlayerTime;
//	dwSavePlayerTime /= 60;
	CString strMessage;
//	strMessage.Format( prj.GetText( TID_GAME_TOOLTIP_PLAYTIME ), dwSavePlayerTime / 60, dwSavePlayerTime % 60 );
//	g_WndMng.PutString( strMessage, NULL, 0xff0000 );
	int i = 0;
for( i = 0; i < g_pPlayer->m_nQuestSize; i++ )
	{
		if( g_pPlayer->m_aQuest[ i ].m_wId != 0xffff && g_pPlayer->m_aQuest[ i ].m_wId != 0xff )
		{
			if( g_pPlayer->m_aQuest[ i ].m_nState != 14 )
			{
				QuestProp * pQestProp = prj.m_aPropQuest.GetAt( g_pPlayer->m_aQuest[ i ].m_wId );
				if( pQestProp )
				{
					strMessage.Format( prj.GetText(  TID_GAME_TOOLTIP_ROLEQUEST ) , pQestProp->m_szTitle );
					g_WndMng.PutString( strMessage, NULL, 0xffff0000 );
				}
			}
		}
	}
	strMessage.Format( prj.GetText( TID_GAME_TOOLTIP_PRELEVEL ) , g_pPlayer->GetLevel() );
	g_WndMng.PutString( strMessage, NULL, 0xffff0000 );	
}

void CDPClient::OnTaskBar( CAr & ar )
{
	g_WndMng.m_pWndTaskBar->Serialize( ar );
}

void CDPClient::OnErrorParty( CAr & ar )
{
	DWORD dw;
	ar >> dw;
	switch( dw ) {
	case ERROR_NOLEADER:
		{
				g_WndMng.PutString( prj.GetText( TID_GAME_PARTYNOINVATE ), NULL, prj.GetTextColor( TID_GAME_PARTYNOINVATE ) );
				//g_WndMng.PutString( "단장이 아니라 극단에 추가 할수 없습니다.", NULL, 0xff99cc00 );
		}
		break;
	case ERROR_FULLPARTY:
		{
			CString szMessageBuf=prj.GetText(TID_GAME_FULLPARTY3);
        g_WndMng.PutString( szMessageBuf, NULL, 0xff99cc00 );
		}
		break;
	case ERROR_NOPARTY:
		{
			g_WndMng.PutString( prj.GetText( TID_GAME_NOPARTY ), NULL, prj.GetTextColor( TID_GAME_NOPARTY ) );
			//g_WndMng.PutString( "극단이 없습니다", NULL, 0xff99cc00 );
		}
		break;
	case ERROR_DIFFRENTPARTY:
		{
			g_WndMng.PutString( prj.GetText( TID_GAME_DIFFRENTPARTY ), NULL, prj.GetTextColor( TID_GAME_DIFFRENTPARTY ) );
			//g_WndMng.PutString( "극단에 포함시킬수 없음.", NULL, 0xff99cc00 );
		}
		break;
	case ERROR_DIFFERNTUSERNAME:
		{
			/*
			CWndPartyChangeName *pWndPartyChangeName = new CWndPartyChangeName;
			pWndPartyChangeName->Initialize();
			*/
			SAFE_DELETE( g_WndMng.m_pWndPartyChangeName );
			g_WndMng.m_pWndPartyChangeName = new CWndPartyChangeName;
			g_WndMng.m_pWndPartyChangeName->Initialize();
			g_WndMng.OpenMessageBox( _T( prj.GetText(TID_DIAG_0033) ) );
//			g_WndMng.OpenMessageBox( _T( "이미 다른사람이 사용하는 극단명입니다. 다시 입력해주세요" ) );
		}
		break;
	case ERROR_NOTPARTYPOINT:
		{
			g_WndMng.OpenMessageBox( _T( prj.GetText(TID_DIAG_0046) ) );
//			g_WndMng.OpenMessageBox( _T( "파티 포인트가 모자라 사용할수 없습니다" ) );
		}
		break;
	case ERROR_NOTPARTYSKILL:
		{
			g_WndMng.OpenMessageBox( _T( prj.GetText(TID_DIAG_0019) ) );
//			g_WndMng.OpenMessageBox( _T( "사용한 스킬은 배우지를 못했습니다." ) );
		}
		break;
	case ERROR_NOTTARGET:
		{
			DWORD dwSkill;
			ar >> dwSkill;
			if( dwSkill == ST_BLITZ )
			{
				ItemProp * pItemProp  = prj.GetPartySkill( ST_BLITZ );
				g_WndMng.m_dwSkillTime[ST_BLITZ] = timeGetTime();	// + pItemProp->dwCircleTime;
			}
			else if( dwSkill == ST_SPHERECIRCLE )
			{
				ItemProp * pItemProp  = prj.GetPartySkill( ST_SPHERECIRCLE );
				g_WndMng.m_dwSkillTime[ST_SPHERECIRCLE] = timeGetTime();	// + pItemProp->dwCircleTime;
				 
			}
			g_WndMng.PutString( prj.GetText( TID_GAME_NOTTARGET ), NULL, prj.GetTextColor( TID_GAME_NOTTARGET ) );
			//g_WndMng.PutString( "타겟이 안잡혀 있거나 몬스터가 아니어서 사용할수 없습니다.", NULL, 0xffff0000 );
		}
		break;
	case ERROR_SAMLEADER:
			g_WndMng.PutString( prj.GetText( TID_GAME_PARTY_ALREADYMASTER ), NULL, prj.GetTextColor( TID_GAME_PARTY_ALREADYMASTER ) ); // "이미 단장을 하고 입니다"
		break;
#ifdef __XDUELPARTY0531		
	case ERROR_NOTMAMBER:
			g_WndMng.PutString( prj.GetText( TID_GAME_PARTYNOTEXMEMBER ), NULL, prj.GetTextColor( TID_GAME_PARTYNOTEXMEMBER ) ); // "극단에 단원이 없습니다"
		break;
#endif //__XDUELPARTY0531
	default:
		break;
	}
}

void CDPClient::OnAddPartyMember( CAr & ar )
{
	u_long uLeaderId = g_Party.m_aMember[0].m_uPlayerId;
	u_long uPlayerId;
	int nSizeofMember;
	ar >> uPlayerId;
	ar >> nSizeofMember;
    if(ar.IsOverrun()||!g_pPlayer||nSizeofMember<0||nSizeofMember>MAX_PTMEMBER_SIZE)return;
	char lpszPlayer[MAX_PLAYER]	= { 0, };
	int nOldSize	= g_Party.GetSizeofMember();
	
	if( nOldSize > nSizeofMember ) // 탈퇴 했을시 이름가져오기
	{
		int i	= g_Party.FindMember( uPlayerId );
		if( i != -1 )
			strcpy( lpszPlayer, g_Party.m_aMember[i].m_szName );
	}

	if( nSizeofMember != 0 )
	{
		g_Party.Serialize( ar );
        if(ar.IsOverrun()||g_Party.GetSizeofMember()!=nSizeofMember)return;

		if( nOldSize < nSizeofMember ) // 참가 했을시 이름가져오기
		{
			int i	= g_Party.FindMember( uPlayerId );
			if( i != -1 )
				strcpy( lpszPlayer, g_Party.m_aMember[i].m_szName );
		}

		CString sMessage;
		if( nOldSize == 0 && nSizeofMember == 2 )	// new
		{
			if( g_Party.IsLeader( g_pPlayer->m_idPlayer ) )	// leader
			{
				//sMessage	= "극단을 생성하였습니다.";
				//g_WndMng.PutString( sMessage, NULL, 0xff99cc00 );
				g_WndMng.PutString( prj.GetText(TID_GAME_PARTYCREATE), NULL, prj.GetTextColor(TID_GAME_PARTYCREATE) );

				//sMessage = g_Party.m_aMember[1].m_szName;
				//sMessage += "님이 극단에 참가하였습니다";
				sMessage.Format( prj.GetText(TID_GAME_PARTYJOIN1), g_Party.m_aMember[1].m_szName );
			}
			else	// member
			{
				//sMessage = g_Party.m_aMember[0].m_szName;
				//sMessage += "님의 극단에 참가했습니다";
				sMessage.Format( prj.GetText(TID_GAME_PARTYJOIN2), g_Party.m_aMember[0].m_szName );
			}

			int i = 0;
for( i = 0 ; i < g_Party.GetSizeofMember()-1 ; i++ )
			{
				u_long idPlayer = g_Party.GetPlayerId( i );
				CMover* pMover  = prj.GetUserByID( idPlayer );
				
				if( !IsValidObj(pMover) )
					continue;

				if( pMover->m_pActMover && ( pMover->m_pActMover->IsState( OBJSTA_STAND ) || pMover->m_pActMover->IsState( OBJSTA_STAND2 )) )
				{
					if( !pMover->m_pActMover->IsFly() && !pMover->m_pActMover->IsDie() )
					{
						int Motion_Array[3] = { MTI_ACCLAIM, MTI_CLAPDOWN, 	MTI_CLAPUP };	
						
						pMover->SetMotion( Motion_Array[xRandom(3)], ANILOOP_1PLAY, MOP_FIXED );
					}
				}
			}
			PlayMusic( BGM_IN_FITUP );
		}
		else if( nOldSize < nSizeofMember )	// add
		{
			//sMessage	= lpszPlayer;
			//sMessage += "님이 극단에 참가하였습니다";
			sMessage.Format( prj.GetText(TID_GAME_PARTYJOIN1), lpszPlayer );

			int i = 0;
for( i = 0 ; i < g_Party.GetSizeofMember()-1 ; i++ )
			{
				u_long idPlayer = g_Party.GetPlayerId( i );
				CMover* pMover  = prj.GetUserByID( idPlayer );
				
				if( !IsValidObj(pMover) )
					continue;
				
				if( pMover->m_pActMover && ( pMover->m_pActMover->IsState( OBJSTA_STAND ) || pMover->m_pActMover->IsState( OBJSTA_STAND2 )) )
				{
					if( !pMover->m_pActMover->IsFly() && !pMover->m_pActMover->IsDie() )
					{
						int Motion_Array[3] = { MTI_ACCLAIM, MTI_CLAPDOWN, 	MTI_CLAPUP };	
					
						pMover->SetMotion( Motion_Array[xRandom(3)], ANILOOP_1PLAY, MOP_FIXED );
					}
				}
			}
		}
		else if( nOldSize > nSizeofMember )	// remove
		{
			//sMessage	= lpszPlayer;
			//sMessage	+= "님이 극단에서 탈퇴하였습니다";
			sMessage.Format( prj.GetText(TID_GAME_PARTYREMOVE), lpszPlayer );
		}
		g_WndMng.PutString( sMessage, NULL, 0xff99cc00 );

		if( g_Party.m_idDuelParty )	// 파티멤버에 합류했는데 듀얼중이면 그정보를 기록.
		{
			g_pPlayer->m_idDuelParty = g_Party.m_idDuelParty;	
			g_pPlayer->m_nDuel = 2;
		}
	}
	else
	{
		g_Party.InitParty();
		g_pPlayer->m_idparty = 0;
		if( g_pPlayer->m_idPlayer == uPlayerId )
			g_WndMng.PutString( prj.GetText(TID_GAME_PARTYEXIT), NULL, prj.GetTextColor(TID_GAME_PARTYEXIT) );
			//g_WndMng.PutString( "극단에서 탈퇴하였습니다.", NULL, 0xff99cc00 );
		else
			g_WndMng.PutString( prj.GetText(TID_GAME_PARTYDESTROY), NULL, prj.GetTextColor(TID_GAME_PARTYDESTROY) );
			//g_WndMng.PutString( "극단이 해체 되었습니다.", NULL, 0xff99cc00 );
	}

	if( uLeaderId != g_Party.m_aMember[0].m_uPlayerId )
	{
		int i = 0;
for( i = 0 ; i < MAX_SKILL ; i++ )
		{
			g_WndMng.m_dwSkillTime[i] = 0;
		}
	}
#ifdef __S0609
	else
	{
		
	}
#endif // __S0609
}

void CDPClient::OnPartyRequest( CAr & ar )
{
	u_long uLeader, uMember;

	BOOL bTroup;
	LONG nLeaderLevel, nMemberLevel, nLeaderJob, nMemberJob;
	BYTE byLeaderSex, byMemberSex;
	char szLeaderName[MAX_NAME] = {0,};
	ar >> uLeader >> nLeaderLevel >> nLeaderJob >> byLeaderSex;
	ar >> uMember >> nMemberLevel >> nMemberJob >> byMemberSex;
	ar.ReadString( szLeaderName );
	ar >> bTroup;
	
	if( g_Option.m_bParty == FALSE )
	{
		SendPartyMemberCancle( uLeader, uMember, 3 );
		return;
	}

	CWndBase* pWndBaseBuf = g_WndMng.GetWndBase( APP_PARTY_CONFIRM );
	
	if( pWndBaseBuf )
	{
		SendBlock( 7, g_pPlayer->GetName(), szLeaderName );
		return;
	}

	g_WndMng.m_pWndPartyConfirm = new CWndPartyConfirm;
	g_WndMng.m_pWndPartyConfirm->SetMember( uLeader, nLeaderLevel, nLeaderJob, byLeaderSex, uMember, nMemberLevel, nMemberJob, byMemberSex, szLeaderName, bTroup );
	g_WndMng.m_pWndPartyConfirm->Initialize();
}

void CDPClient::OnPartyRequestCancel( CAr & ar )
{
	int nMode;
	// 0 : 참여 거부
	// 1 : 이미 다른극단에 포함되어 있음
	u_long uLeader, uMember;
	
	ar >> uLeader >> uMember;
	ar >> nMode;

	CString sMessage;
	switch( nMode ) {
	case 0:
		{
			CMover *pMember = prj.GetUserByID( uMember );
			if( IsValidObj( (CObj*)pMember ) )
			{
				//sMessage = pMember->GetName();
				//sMessage += " 님이 극단 참여를 거부하였습니다.";
				sMessage.Format( prj.GetText(TID_GAME_PARTYFAILINVATE), pMember->GetName() );
			}
			break;
		}
	case 1:
		{
			CMover *pMember = prj.GetUserByID( uMember );
			if( IsValidObj( (CObj*)pMember ) )
			{
				//sMessage = pMember->GetName();
				if( g_Party.FindMember( uMember ) == -1 )
				{
					//sMessage += " 님은 이미 다른극단에 포함되어 있습니다.";
					sMessage.Format( prj.GetText(TID_GAME_PARTYOTHER), pMember->GetName() );
				}
				else
				{
					//sMessage += " 님은 이미 극단에 포함되어 있습니다.";
					sMessage.Format( prj.GetText(TID_GAME_PARTYEXISTCHR), pMember->GetName() );
				}
			}
			break;
		}
	case 2:
		{
			sMessage = prj.GetText(TID_GAME_PARTYFAILENTER);//"극단 참여에 실패하였습니다.";
			break;
		}
	case 3:
		{
			CMover *pMember = prj.GetUserByID( uMember );
			if( IsValidObj( (CObj*)pMember ) )
			{
				//pMember->GetName();
				//sMessage = pMember->GetName();
				//sMessage += " 님은 극단 참여 거부상태입니다.";
				sMessage.Format( prj.GetText(TID_GAME_PARTYDENY), pMember->GetName() );
			}
			break;
		}
	case 4:
		{
			sMessage = prj.GetText(TID_GAME_PARTYINVATEOTHERSVR);//"다른서버에 있어서 참여 시킬수가 없습니다";
			break;
		}
	default:
		break;
	}

/*	if( nMode != 2)
	{
		CMover *pMember = prj.GetUserByID( uMember );
		pMember->GetName();
		sMessage = pMember->GetName();
		if( nMode )
		{
			if( g_Party.FindMember( uMember ) == -1 )
			{
				sMessage += " 님은 이미 다른극단에 포함되어 있습니다.";
			}
			else
			{
				sMessage += " 님은 이미 극단에 포함되어 있습니다.";
			}
			
		}
		else
		{
			sMessage += " 님이 극단 참여를 거부하였습니다.";
		}
	}
	else
	{
		sMessage = "극단 참여에 실패하였습니다.";
	}
*/
	g_WndMng.PutString( sMessage, NULL, 0xff99cc00 );
}

#ifdef __NPP_050308
void CDPClient::OnDuelCount( CAr & ar )
{
	int nCount;
	ar >> nCount;	
	g_Neuz.m_nPVPCount = nCount;
	g_Neuz.m_dwPVPTime = GetTickCount();
}
#endif // __NPP_050308

void CDPClient::OnDuelRequest( CAr & ar )
{
	u_long uidSrc, uidDst;
	ar >> uidSrc >> uidDst;
	
	// 신청하는 형태의 매시지 박스는 여러개가 날아올 수 있고, 내 의지와는 관계가 없다.
	// 이런 경우 CWndDuelConfirm::OnChildNotify에서 윈도를 닫을 때 Destroy( TRUE )로 해서
	// 메모리에서 완전히 파괴하도록 한다. 안하면 리크로 남던지, ALT+ENTER, ALT+TAB할 때 다운됨.
	CMover *pOffer = prj.GetUserByID( uidSrc );	// 신청자의 포인터 받아옴
	if( IsValidObj(pOffer) && pOffer->IsDie() == FALSE )
	{
		SAFE_DELETE( g_WndMng.m_pWndDuelConfirm );
		g_WndMng.m_pWndDuelConfirm = new CWndDuelConfirm;
		strcpy( g_WndMng.m_pWndDuelConfirm->m_szSrc, pOffer->GetName() );		// 듀얼 신청자의 이름을 넣음.
		g_WndMng.m_pWndDuelConfirm->m_idSrc = pOffer->GetId();				// 듀얼 신청자의 아이디를 넣음.
		g_WndMng.m_pWndDuelConfirm->Initialize();
	}
//	pDuelConfirm->SetMember( uidSrc, uidDst );
}

// 듀얼 시작!
void CDPClient::OnDuelStart( CAr & ar )
{
	int nFlag = 0;
	u_long uidTarget;
	ar >> uidTarget;
	
#ifdef __NPP_050308
	ar >> nFlag;
#endif // __NPP_050308
	
	CString str;
	CMover *pTarget = prj.GetUserByID( uidTarget );		// 듀얼 대상자의 포인터
	if( IsValidObj(pTarget) )
	{
#ifdef __NPP_050308
		switch( nFlag )
		{
		case 0:
			{
				g_pPlayer->m_nDuel = 1;		// 듀얼시작을 표시
				g_pPlayer->m_idDuelOther = pTarget->GetId();	// 듀얼 상대의 아이디 기록해둠.
				pTarget->m_nDuel = 1;						// 듀얼상대방에도 정보 기록함.
				pTarget->m_idDuelOther = g_pPlayer->GetId();
				g_pPlayer->m_nDuelState = 104;
				pTarget->RenderFlag( ENEMY_PVP );
			}
			break;
		case 1:
			{
				g_pPlayer->m_nDuelState = 1;
				str.Format( prj.GetText( TID_GAME_DUELSTART ), pTarget->GetName() );
				g_WndMng.PutString( str, NULL, prj.GetTextColor( TID_GAME_DUELSTART ) );			
			}
			break;
		case 2:
			{
				g_pPlayer->ClearDuel();
				pTarget->ClearDuel();
			}
			break;
		}
#else // __NPP_050308
		g_pPlayer->m_nDuel = 1;		// 듀얼시작을 표시
		g_pPlayer->m_idDuelOther = pTarget->GetId();	// 듀얼 상대의 아이디 기록해둠.
		pTarget->m_nDuel = 1;						// 듀얼상대방에도 정보 기록함.
		pTarget->m_idDuelOther = g_pPlayer->GetId();
		TRACE( "m_nDuel		= 1		// OnDuelStart\n" );
		
		str.Format( prj.GetText( TID_GAME_DUELSTART ), pTarget->GetName() );
		g_WndMng.PutString( str, NULL, prj.GetTextColor( TID_GAME_DUELSTART ) );
#endif // __NPP_050308
	}
}

// idTarget이 듀얼을 거절했음
void CDPClient::OnDuelNo( CAr & ar )
{
	OBJID	idTarget;
	ar >> idTarget;
	
	CMover *pTarget = prj.GetMover( idTarget );		// 듀얼 대상자의 포인터
	if( IsValidObj( pTarget ) )
	{
		CString str;
		//str = pTarget->GetName();
		//str += "님이 듀얼신청을 거절했습니다";
		//g_WndMng.PutString( str, NULL, 0xff99cc00 );

		str.Format( prj.GetText( TID_GAME_DUELNO ), pTarget->GetName() );
		g_WndMng.PutString( str, NULL, prj.GetTextColor( TID_GAME_DUELNO ) );
	}
}

// 듀얼중 취소시킴.
void CDPClient::OnDuelCancel( CAr & ar )
{
	OBJID	idTarget;
	ar >> idTarget;
	
	CMover *pMover1 = g_pPlayer;		// 결투자 1
	CMover *pTarget = prj.GetMover( idTarget );		// 결투자 2
	if( IsValidObj(pMover1) )
	{
		pMover1->ClearDuel();
#ifdef __BUGFIX_DUEL050407
		TRACE( "m_nDuel		= 0		// OnDuelCancel\n" );
#endif	// __BUGFIX_DUEL050407
	}
	if( IsValidObj(pTarget) )
		pTarget->ClearDuel();

	g_WndMng.PutString( prj.GetText(TID_GAME_DUELCANCEL), NULL, prj.GetTextColor(TID_GAME_DUELCANCEL) );
}

// 파티 듀열------------------------------------------------------------
void CDPClient::OnDuelPartyRequest( CAr & ar )
{
	u_long uidSrc, uidDst;
	ar >> uidSrc >> uidDst;
	
	// 신청하는 형태의 매시지 박스는 여러개가 날아올 수 있고, 내 의지와는 관계가 없다.
	// 이런 경우 CWndDuelConfirm::OnChildNotify에서 윈도를 닫을 때 Destroy( TRUE )로 해서
	// 메모리에서 완전히 파괴하도록 한다. 안하면 리크로 남던지, ALT+ENTER, ALT+TAB할 때 다운됨.
	CMover *pOffer = prj.GetUserByID( uidSrc );	// 신청자의 포인터 받아옴
	if( IsValidObj(pOffer) && pOffer->IsDie() == FALSE )
	{
		SAFE_DELETE( g_WndMng.m_pWndDuelConfirm );
		g_WndMng.m_pWndDuelConfirm = new CWndDuelConfirm;
		strcpy( g_WndMng.m_pWndDuelConfirm->m_szSrc, pOffer->GetName() );		// 듀얼 신청자의 이름을 넣음.
		g_WndMng.m_pWndDuelConfirm->m_idSrc = pOffer->GetId();				// 듀얼 신청자의 아이디를 넣음.
		g_WndMng.m_pWndDuelConfirm->m_bDuelParty = TRUE;	// 창은 같은걸 공유한다.
		g_WndMng.m_pWndDuelConfirm->Initialize();
	}
	
	
	//	pDuelConfirm->SetMember( uidSrc, uidDst );
}

// 듀얼 시작!
void CDPClient::OnDuelPartyStart( CAr & ar )
{
//	u_long idDstParty;
//	ar >> idDstParty;
	int		nMax, i;
	OBJID	pDstMembers[ MAX_PTMEMBER_SIZE ];
	u_long	idDstParty;
	TCHAR	szPartyName[ 64 ];
	memset( szPartyName, 0, sizeof(szPartyName) );
	ar >> nMax;
	ar >> idDstParty;
	ar.ReadString( szPartyName );		// 상대방 파티 이름.
	for( i = 0; i < nMax; i ++ )
		ar >> pDstMembers[i];

	int nFlag = 0;
#ifdef __NPP_050308
	ar >> nFlag;
#endif // __NPP_050308

	// 결투상대 파티를 받으면 그 멤버들의 CMover를 조사해서 m_idparty에 값을 세팅해주자.
	CMover *pMember;
	for( i = 0; i < nMax; i ++ )
	{
		pMember = prj.GetMover( pDstMembers[i] );
		if( IsValidObj( pMember ) )
		{
			pMember->m_idparty = idDstParty;
			pMember->m_nDuel = 2;
			pMember->m_idDuelParty = g_Party.m_uPartyId;		// 내 파티id를 상대 파티원들에게 심어주고 듀얼시작 알림.

#ifdef __NPP_050308
			if( nFlag == 1 )
			{
				pMember->m_nDuelState = 1;
			}
			else if( nFlag == 0 )
			{
				// 결투상대라는 sfx를 머리위에 띄워줌. - 같은 코드가 OnAddObj()에도 있다.
				pMember->RenderFlag( ENEMY_PVP_PARTY );
				pMember->m_nDuelState = 104;
			}
#else // __NPP_050308
#ifdef __XDUELPARTY0531
			// 결투상대라는 sfx를 머리위에 띄워줌. - 같은 코드가 OnAddObj()에도 있다.
			CSfx *pSfx = CreateSfx( D3DDEVICE, XI_GEN_PVP_FLAG01, pMember->GetPos(), pMember->GetId(), D3DXVECTOR3(0,0,0), NULL_ID, -1 );
			if( pSfx )
			{
				pSfx->SetScale( D3DXVECTOR3(1.5f, 1.5f, 1.5f) );
				pMember->m_dwFlag |= MVRF_WARMARK;
			}
#endif	 // __XDUELPARTY0531
#endif // __NPP_050308
			
		}
	}
	g_pPlayer->m_idparty = g_Party.m_uPartyId;
	g_pPlayer->m_nDuel = 2;						// g_pPlayer도 듀얼 시작됨을 세팅
	g_pPlayer->m_idDuelParty = idDstParty;
	
	g_Party.m_idDuelParty = idDstParty;			// g_pPlayer의 파티에도 세팅.
#ifdef __NPP_050308
	if( nFlag == 1 )
	{
		g_pPlayer->m_nDuelState = 1;
		CString str;
		str.Format( prj.GetText( TID_GAME_PDSTART ), szPartyName );
		g_WndMng.PutString( str, NULL, prj.GetTextColor( TID_GAME_PDSTART ) );	
	}
	else if( nFlag == 0 )
	{
		g_pPlayer->m_nDuelState = 104;
	}
#else // __NPP_050308
	//CString str = szPartyName;
	//str += " 극단과의 듀얼이 시작되었습니다!";
	//g_WndMng.PutString( str, NULL, 0xff99cc00 );
	CString str;
	str.Format( prj.GetText(TID_GAME_PDSTART), szPartyName );
	g_WndMng.PutString( str, NULL, prj.GetTextColor(TID_GAME_PDSTART) );
#endif // __NPP_050308
}

// idTarget이 듀얼을 거절했음
void CDPClient::OnDuelPartyNo( CAr & ar )
{
	OBJID	idTarget;
	ar >> idTarget;
	
	CMover *pTarget = prj.GetMover( idTarget );		// 듀얼 대상자의 포인터
	if( IsValidObj( pTarget ) )
	{
		//CString str;
		//str = pTarget->GetName();
		//str += "님이 듀얼신청을 거절했습니다";
		//g_WndMng.PutString( str, NULL, 0xff99cc00 );
		
		CString str;
		str.Format( prj.GetText(TID_GAME_DUELNO), pTarget->GetName() );
		g_WndMng.PutString( str, NULL, prj.GetTextColor(TID_GAME_DUELNO) );
	}
}

// 듀얼중 취소시킴.
void CDPClient::OnDuelPartyCancel( CAr & ar )
{
#ifdef __NPP_050308
	int		i, nSize;
	u_long	uPlayerID;
	CMover	*pOtherMember;
	ar >> nSize;		// 상대파티원 수
	for( i = 0; i < nSize; i ++ )
	{
		ar >> uPlayerID;
		pOtherMember = prj.GetUserByID( uPlayerID );		// 상대파티원 유저아이디로 CMover를 꺼냄
		if( IsValidObj( pOtherMember ) )
		{
			pOtherMember->ClearDuelParty();			// 여기 클라이언트의 상대파티원 CMover에도 값을 클리어시킴.
		}
	}
#else // __NPP_050308
	OBJID	idTarget;
	ar >> idTarget;
#endif // __NPP_050308
	g_pPlayer->ClearDuelParty();
	g_Party.m_idDuelParty = 0;

	g_WndMng.PutString( prj.GetText(TID_GAME_PDCANCEL), NULL, prj.GetTextColor(TID_GAME_PDCANCEL) );
	
}

void CDPClient::OnDuelPartyResult( CAr & ar )
{
	BOOL	bWin;
	ar >> bWin;

	// 클라에도 파티원들과 상대파티원들에게 듀얼끝났다고 세팅해야한다.
	//	g_Party.FindMember
#ifdef __XDUELPARTY0531
	int		i, nSize;
	u_long	uPlayerID;
	CMover	*pOtherMember;
	ar >> nSize;		// 상대파티원 수
	for( i = 0; i < nSize; i ++ )
	{
		ar >> uPlayerID;
		pOtherMember = prj.GetUserByID( uPlayerID );		// 상대파티원 유저아이디로 CMover를 꺼냄
		if( IsValidObj( pOtherMember ) )
		{
			pOtherMember->ClearDuelParty();			// 여기 클라이언트의 상대파티원 CMover에도 값을 클리어시킴.
		}
	}
#endif	

	g_pPlayer->ClearDuelParty();
	g_Party.m_idDuelParty = 0;

	CString str;
	if( bWin )
	{
		//str = "극단듀얼에서 승리했습니다.";
		//g_WndMng.PutString( str, NULL, D3DCOLOR_ARGB( 255, 0, 255, 0 ) );
		g_WndMng.PutString( prj.GetText(TID_GAME_PDVICTORY), NULL, prj.GetTextColor(TID_GAME_PDVICTORY) );
	} else
	{
		//str = "극단듀얼에서 패배했습니다.";
		//g_WndMng.PutString( str, NULL, D3DCOLOR_ARGB( 255, 255, 64, 64 ) );
		g_WndMng.PutString( prj.GetText(TID_GAME_PDLOSE), NULL, prj.GetTextColor(TID_GAME_PDLOSE) );
	}
}


void CDPClient::OnPartyExpLevel( CAr & ar )
{
	int nLevel;
	ar >> g_Party.m_nExp >> nLevel >> g_Party.m_nPoint;
	if( nLevel > g_Party.m_nLevel )
	{
#ifdef __S050524_SM_ITEM
		if( nLevel == MAX_PARTYLEVEL )
			g_WndMng.PutString( prj.GetText(TID_GAME_TROUPEUP), NULL, prj.GetTextColor(TID_GAME_TROUPEUP) );
		else
#endif // __S050524_SM_ITEM
			g_WndMng.PutString( prj.GetText(TID_GAME_PARTYLUP), NULL, prj.GetTextColor(TID_GAME_PARTYLUP) ); // "극단의 레벨이 올랐습니다."
	}
	g_Party.m_nLevel = nLevel;	
}

void CDPClient::OnPartyChangeLeader( CAr  & ar )
{
	u_long uidChangeLeader;
	ar >> uidChangeLeader;
    if(ar.IsOverrun()||!g_Party.IsMember(uidChangeLeader))return;
	g_Party.ChangeLeader( uidChangeLeader );

	int i = 0;
for( i = 0 ; i < MAX_SKILL ; i++ )
	{
		g_WndMng.m_dwSkillTime[i] = 0;
	}
}

void CDPClient::OnSetPartyMode( CAr & ar )
{
	/*
		#define ST_CALL                            1
		#define ST_BLITZ                           2
		#define ST_RETREAT                         3
		#define ST_SCOUT                           4
		#define ST_SPHERECIRCLE                    5
		#define ST_LINKATTACK                      6
		#define ST_FORTUNECIRCLE                   7
		#define ST_STRETCHING                      8
		#define ST_GIFTBOX                         9
	 */
	int nMode;
    BOOL bOnOff;
    DWORD duration=0;
    LONG point=0;
    ar >> nMode >> bOnOff >> duration;
	if( bOnOff == TRUE )
	{
		ar >> point;
	}
	if(ar.IsOverrun()||!PartyScrollPortV1::ValidModeDuration(nMode,duration)||(bOnOff!=TRUE&&bOnOff!=FALSE)||(bOnOff?(duration==0):(duration!=0)))return;
    const bool wasActive=g_Party.m_nModeTime[nMode]!=0;
    if(bOnOff)g_Party.m_nPoint=point;
    g_Party.SetPartyMode(nMode,bOnOff?duration:0);
    // This fifth mode is a range entitlement, not an active skill/SFX.
    if(nMode==PARTY_PARSKILL_MODE)return;
    if(!IsValidObj(g_pPlayer))return;
	CString csBufString;

	ItemProp* pItemProp = NULL;

	switch( nMode ) {
	case PARTY_LINKATTACK_MODE:
		{
			pItemProp = prj.GetPartySkill( ST_LINKATTACK );
            if(!pItemProp)break;
            if(bOnOff&&wasActive)break;
			
			if( bOnOff )
			{			
				if( g_Party.IsLeader( g_pPlayer->m_idPlayer ) )
				{
					D3DXVECTOR3 v = g_pPlayer->GetPos();
					
					CSfx *pSfx = CreateSfx( g_Neuz.m_pd3dDevice, pItemProp->dwSfxObj, v, NULL_ID, D3DXVECTOR3(0,0,0), g_pPlayer->GetId() );	// 머리위에 sfx생성.

					if( pSfx )
						pSfx->SetScale( D3DXVECTOR3(0.8f, 0.8f, 0.8f) );
				}
				else
				{
					u_long idPlayer = g_Party.GetPlayerId( 0 );
					CMover* pMover = prj.GetUserByID( idPlayer );
					
					if( !IsValidObj(pMover) )
						break;
					
					D3DXVECTOR3 v = pMover->GetPos();
					
					CSfx *pSfx = CreateSfx( g_Neuz.m_pd3dDevice, pItemProp->dwSfxObj, v, pMover->GetId() );	// 머리위에 sfx생성.
					
					if( pSfx )
						pSfx->SetScale( D3DXVECTOR3(0.8f, 0.8f, 0.8f) );
					
				}
			}

			csBufString = pItemProp->szName;
		}
		break;
	case PARTY_FORTUNECIRCLE_MODE:
		{
			pItemProp = prj.GetPartySkill( ST_FORTUNECIRCLE );
            if(!pItemProp)break;
            if(bOnOff&&wasActive)break;

			if( bOnOff )
			{

				if( g_Party.IsLeader( g_pPlayer->m_idPlayer ) )
				{
					D3DXVECTOR3 v = g_pPlayer->GetPos();
					
					CSfx *pSfx = CreateSfx( g_Neuz.m_pd3dDevice, pItemProp->dwSfxObj, v, NULL_ID, D3DXVECTOR3(0,0,0), g_pPlayer->GetId() );	// 머리위에 sfx생성.
					
					if( pSfx )
						pSfx->SetScale( D3DXVECTOR3(0.7f, 0.7f, 0.7f) );
				}
				else
				{
					u_long idPlayer = g_Party.GetPlayerId( 0 );
					CMover* pMover = prj.GetUserByID( idPlayer );
					
					if( !IsValidObj(pMover) )
						break;
					
					D3DXVECTOR3 v = pMover->GetPos();
					
					CSfx *pSfx = CreateSfx( g_Neuz.m_pd3dDevice, pItemProp->dwSfxObj, v, pMover->GetId() );	// 머리위에 sfx생성.
					
					if( pSfx )
						pSfx->SetScale( D3DXVECTOR3(0.7f, 0.7f, 0.7f) );
				}
			}

			csBufString = pItemProp->szName;
		}
		break;
	case PARTY_STRETCHING_MODE:
		{
			pItemProp = prj.GetPartySkill( ST_STRETCHING );
            if(!pItemProp)break;
            if(bOnOff&&wasActive)break;
			
			// 단원들이 앉아있는 상태이면 SFX생성
			int i = 0;
for( i = 0 ; i < g_Party.GetSizeofMember() ; i++ )
			{
				u_long idPlayer = g_Party.GetPlayerId( i );
				CMover* pPlayerMover = prj.GetUserByID( idPlayer );
				
				if( !IsValidObj(pPlayerMover) )
					continue;

				if( pPlayerMover->m_pActMover->IsSit() )
				{
					D3DXVECTOR3 v = pPlayerMover->GetPos();
					
					CSfx *pSfx = CreateSfx( g_Neuz.m_pd3dDevice, pItemProp->dwSfxObj, v, pPlayerMover->GetId() );	// 머리위에 sfx생성.
					
					if( pSfx )
						pSfx->SetScale( D3DXVECTOR3(1.0f, 1.0f, 1.0f) );
				}
			}
			
			// 앉아있는 상태가 아니면 앉기 메세지 날림
			// CActionMover::ProcessState1 에서 생성시킴

			csBufString = pItemProp->szName;

			if( bOnOff )
			{
				// 이메세지가 오면 앉게 하면 됨
				if( g_pPlayer->m_pActMover->IsStateFlag( OBJSTAF_SIT ) ) 
				{	// 앉아있는 상태일때
/*					if( g_pPlayer->SendActMsg( OBJMSG_STANDUP ) == 1 ) {		// 서라 
						g_pPlayer->ClearDest();
#ifdef __J0823
						ClearPlayerDestPos();
#endif	// __J0823
						SendPlayerBehavior();
					}
*/
				}
				else {														// 앉은상태가 아닐땐
#ifdef __J0324
					if( FALSE == g_pPlayer->m_pActMover->IsActJump() &&
						FALSE == g_pPlayer->m_pActMover->IsActAttack() && 
						FALSE == g_pPlayer->m_pActMover->IsActDamage() &&
						FALSE == g_pPlayer->m_pActMover->IsAction() &&
						!( g_pPlayer->m_dwReqFlag & REQ_USESKILL ) )
					{
						g_pPlayer->ClearDest();
#ifdef __J0823
						ClearPlayerDestPos();
#endif	// __J0823
						SendMotion( OBJMSG_SITDOWN );
					}
#else	// __J0324
					if( g_pPlayer->SendActMsg( OBJMSG_SITDOWN ) == 1 ) {		// 앉아라
						g_pPlayer->ClearDest();
#ifdef __J0823
						ClearPlayerDestPos();
#endif	// __J0823
						SendPlayerBehavior();
					}
#endif	// __J0324
				}
			}
		}
		break;
	case PARTY_GIFTBOX_MODE:
		{
			pItemProp = prj.GetPartySkill( ST_GIFTBOX );
            if(!pItemProp)break;
            if(bOnOff&&wasActive)break;

			if( bOnOff )
			{
				if( g_Party.IsLeader( g_pPlayer->m_idPlayer ) )
				{
					D3DXVECTOR3 v = g_pPlayer->GetPos();

					CSfx *pSfx = CreateSfx( g_Neuz.m_pd3dDevice, pItemProp->dwSfxObj, v, g_pPlayer->GetId() );	// 머리위에 sfx생성.
					
					if( pSfx )
						pSfx->SetScale( D3DXVECTOR3(1.0f, 1.0f, 1.0f) );
				}
				else
				{
					u_long idPlayer = g_Party.GetPlayerId( 0 );
					CMover* pMover = prj.GetUserByID( idPlayer );
					
					if( !IsValidObj(pMover) )
						break;
					
					D3DXVECTOR3 v = pMover->GetPos();
					
					CSfx *pSfx = CreateSfx( g_Neuz.m_pd3dDevice, pItemProp->dwSfxObj, v, pMover->GetId() );	// 머리위에 sfx생성.
					
					if( pSfx )
						pSfx->SetScale( D3DXVECTOR3(1.0f, 1.0f, 1.0f) );
				}
			}

			csBufString = pItemProp->szName;
		}
		break;
	default:
		break;
	}

	CString str;

	if( pItemProp )
	{
		if( bOnOff )
		{
			CWndWorld *pWndWorld = (CWndWorld *)g_WndMng.m_pWndWorld;
            if(!pWndWorld)return;
#ifdef __XITEMBUFF
			pWndWorld->m_SkillState.Set( BUFF_SKILL, pItemProp->dwID, 1, duration );
#else
			pWndWorld->m_SkillState.Set( pItemProp->dwID, 1, duration );
#endif
			
			str.Format( prj.GetText( TID_GAME_TROUPESKILLUSE ), pItemProp->szName );
			g_WndMng.PutString( (LPCTSTR)str, NULL, prj.GetTextColor( TID_GAME_TROUPESKILLUSE ) );
		}
		else
		{
			str.Format( prj.GetText( TID_GAME_TROUPESKILLSTOP ), pItemProp->szName );
			g_WndMng.PutString( (LPCTSTR)str, NULL, prj.GetTextColor( TID_GAME_TROUPESKILLSTOP ) );
		}
	}
}

void CDPClient::OnPartyChangeItemMode( CAr & ar )
{
    int mode=0;ar>>mode;
    if(!ar.IsOverrun()&&PartyGuildLifecycleV1::ItemMode(mode))g_Party.m_nTroupeShareItem=mode;
}

void CDPClient::OnPartyChangeExpMode( CAr & ar )
{
    int mode=0;ar>>mode;
    if(!ar.IsOverrun()&&PartyGuildLifecycleV1::ExpMode(mode))g_Party.m_nTroupsShareExp=mode;
}

void CDPClient::OnPartyMemberJob( CAr & ar )
{
	int MemberIndex;
	ar >> MemberIndex;
    LONG value=0;ar>>value;
    if(!ar.IsOverrun()&&PartyGuildLifecycleV1::Index(MemberIndex,g_Party.GetSizeofMember(),MAX_PTMEMBER_SIZE))g_Party.m_aMember[MemberIndex].m_nJob=value;
}

void CDPClient::OnPartyMemberLevel( CAr & ar )
{
	int MemberIndex;
	ar >> MemberIndex;
    LONG value=0;ar>>value;
    if(!ar.IsOverrun()&&PartyGuildLifecycleV1::Index(MemberIndex,g_Party.GetSizeofMember(),MAX_PTMEMBER_SIZE))g_Party.m_aMember[MemberIndex].m_nLevel=value;
}

void CDPClient::OnPartyChangeName( CAr & ar )
{
	BOOL	bNoName = FALSE;
	TCHAR	sParty[33]={0};		
	ar.ReadString( sParty, _countof(sParty) );
	if(ar.IsOverrun() || !g_pPlayer)return;
	
	if( 0 != strlen( sParty ) )
	{
		if( 0 != strcmp( sParty, prj.GetText(TID_GAME_PARTY_NAME) ) )
		{
			strcpy( g_Party.m_sParty, sParty );
			CString str;
			str.Format( prj.GetText(TID_GAME_PARTY), g_Party.m_sParty );
			g_WndMng.PutString( str, NULL, prj.GetTextColor(TID_GAME_PARTY));
			if( g_Party.IsLeader( g_pPlayer->m_idPlayer ) )
			{
				strcpy( g_pPlayer->m_szPartyName , g_Party.m_sParty );
			}
		}
		else
		{
			bNoName = TRUE;
		}
	}
	else
	{
		bNoName = TRUE;
	}


	if( bNoName && g_Party.IsLeader( g_pPlayer->m_idPlayer ) )
	{
		SAFE_DELETE( g_WndMng.m_pWndPartyChangeName );
		g_WndMng.m_pWndPartyChangeName = new CWndPartyChangeName;
		g_WndMng.m_pWndPartyChangeName->Initialize( );		
	}
	
	

	//char szMessage[256] = {0,};
	//sprintf( szMessage, "극단이름이 %s로 변경되었습니다.", g_Party.m_sParty );
	//g_WndMng.PutString( szMessage, NULL, 0xff99cc00 );
}

void CDPClient::OnPartyChangeTroup( CAr & ar )
{
	BOOL	bNoName = FALSE;
	TCHAR	sParty[33]={0};		
	ar.ReadString( sParty, _countof(sParty) );
	if(ar.IsOverrun() || !g_pPlayer)return;

	g_Party.m_nKindTroup = 1;
	g_WndMng.PutString( prj.GetText(TID_GAME_PARTYCHANGE), NULL, prj.GetTextColor(TID_GAME_PARTYCHANGE)); //순회극단으로 변경되었습니다.

	int i = 0;
for( i = 0 ; i < g_Party.GetSizeofMember() ; i++ )
	{
		u_long idPlayer = g_Party.GetPlayerId( i );
		CMover* pMover  = prj.GetUserByID( idPlayer );
		
		if( !IsValidObj(pMover) )
			continue;
		
		if( pMover->m_pActMover && ( pMover->m_pActMover->IsState( OBJSTA_STAND ) || pMover->m_pActMover->IsState( OBJSTA_STAND2 )) )
		{
			if( !pMover->m_pActMover->IsFly() && !pMover->m_pActMover->IsDie() )
			{
				int Motion_Array[3] = { MTI_ACCLAIM, MTI_CLAPDOWN, 	MTI_CLAPUP };	
				
				pMover->SetMotion( Motion_Array[xRandom(3)], ANILOOP_1PLAY, MOP_FIXED );
			}
		}
	}
	PlayMusic( BGM_IN_FITUP );
	
	if( 0 != strlen( sParty ) )
	{
		strcpy( g_Party.m_sParty, sParty );
	}

	for( i = 0 ; i < MAX_SKILL ; i++ )
	{
		g_WndMng.m_dwSkillTime[i] = 0;
	}
}

void CDPClient::OnSetPartyMemberParam( CAr & ar )
{
	u_long idMember;
	BYTE nParam;
	int nVal;
	ar >> idMember >> nParam >> nVal;
	switch( nParam )
	{
		case PP_REMOVE:
			{
				int i	= g_Party.FindMember( idMember );
				if( i >= 0 )
					g_Party.m_aMember[i].m_bRemove	= (BOOL)nVal;
				
				if( nVal == 1 && i == 0 )
				{
					bool fRemoveParty	= true;
					int j = 0;
	for( j = 1; j < g_Party.m_nSizeofMember; j++ )
					{
						if( g_Party.m_aMember[j].m_bRemove == FALSE )
						{
							fRemoveParty	= false;
							g_Party.SwapPartyMember( 0, j );
							// swap
							break;
						}
					}
					if( fRemoveParty )
						g_Party.InitParty();
				}
				break;
			}
	}
}

void CDPClient::OnPartySkillCall( OBJID objid, CAr & ar )
{
	D3DXVECTOR3	vLeader;
	ar >> vLeader;
	
	CMover *pMover = CMover::GetActiveMover();
	if( IsInvalidObj(pMover) )	return;
	
	D3DXVECTOR3 v = pMover->GetPos();
	v.y += pMover->m_pModel->GetMaxHeight();;

	ItemProp* pItemProp = prj.GetPartySkill( ST_CALL );
	
	if( g_Party.IsLeader( g_pPlayer->m_idPlayer ) )
	{
		/*
			#define ST_CALL                            1
			#define ST_BLITZ                           2
			#define ST_RETREAT                         3
			#define ST_SCOUT                           4
			#define ST_SPHERECIRCLE                    5
			#define ST_LINKATTACK                      6
			#define ST_FORTUNECIRCLE                   7
			#define ST_STRETCHING                      8
			#define ST_GIFTBOX                         9
		 */
		CSfx *pSfx = CreateSfx( g_Neuz.m_pd3dDevice, pItemProp->dwSfxObj2, v, objid );	// 머리위에 sfx생성.
	
		if( pSfx )
			pSfx->SetScale( D3DXVECTOR3(1.1f, 1.1f, 1.1f) );
	}
	else
	{
		// 단장 머리 표시하기
		u_long idPlayer      = g_Party.GetPlayerId( 0 );
		CMover* pLeaderMover = prj.GetUserByID( idPlayer );
		
		if( IsValidObj(pLeaderMover) )
		{
			D3DXVECTOR3 v = pLeaderMover->GetPos();
			
			CSfx *pSfx = CreateSfx( g_Neuz.m_pd3dDevice, pItemProp->dwSfxObj2, v, pLeaderMover->GetId() );	// 머리위에 sfx생성.
			
			if( pSfx )
				pSfx->SetScale( D3DXVECTOR3(1.1f, 1.1f, 1.1f) );
		}
		
		// 단원 표시하기
		CSfx *pSfx2 = CreateSfx( g_Neuz.m_pd3dDevice, pItemProp->dwSfxObj, v, objid );	// 머리위에 sfx생성.
		if( pSfx2 )
		{
			pSfx2->SetScale( D3DXVECTOR3(1.1f, 1.1f, 1.1f) );

			float xDist = vLeader.x - v.x;
			float zDist = vLeader.z - v.z;
			float fr = (float)atan2( xDist, zDist );
			float fa = D3DXToDegree(fr);
			//fa += 90.0f;

			pSfx2->SetAngle( fa );
		}
	}
}

void CDPClient::OnPartySkillBlitz( CAr & ar )
{
	OBJID idTarget;
	ar >> idTarget;
	
	CMover *pTarget = prj.GetMover( idTarget );
	if( IsInvalidObj(pTarget) )	return;
	
	D3DXVECTOR3 v = pTarget->GetPos();
	v.y += pTarget->m_pModel->GetMaxHeight();;
	
	OBJID tagetID= pTarget->GetId();

	ItemProp* pItemProp = prj.GetPartySkill( ST_BLITZ );
	
	CSfx *pSfx = CreateSfx( g_Neuz.m_pd3dDevice, pItemProp->dwSfxObj, v, NULL_ID, D3DXVECTOR3(0,0,0), tagetID );	// 머리위에 sfx생성.

	if( pSfx )
		pSfx->SetScale( D3DXVECTOR3(1.0f, 1.0f, 1.0f) );
}


void CDPClient::OnPartySkillRetreat( OBJID objid )
{
	CMover *pMover = CMover::GetActiveMover();
	if( IsInvalidObj(pMover) )	return;

	ItemProp* pItemProp = prj.GetPartySkill( ST_RETREAT );
	
	int i = 0;
for( i = 0 ; i < g_Party.GetSizeofMember() ; i++ )
	{
		u_long idPlayer = g_Party.GetPlayerId( i );
		CMover* pPlayerMover = prj.GetUserByID( idPlayer );

		if( !IsValidObj(pPlayerMover) )
			continue;

		D3DXVECTOR3 v = pPlayerMover->GetPos();
		
		CSfx *pSfx = CreateSfx( g_Neuz.m_pd3dDevice, pItemProp->dwSfxObj, v, pPlayerMover->GetId() );	// 머리위에 sfx생성.

		if( pSfx )
			pSfx->SetScale( D3DXVECTOR3(1.0f, 1.0f, 1.0f) );
	}
}

// 1회타격에 한해서 크리티컬 발동확률을 높인다.
void CDPClient::OnPartySkillSphereCircle( OBJID objid )
{
	CMover *pMover = CMover::GetActiveMover();
	if( IsInvalidObj(pMover) )	return;

//	pMover->m_dwFlag |= MVRF_CRITICAL;

	CMover *pTarget = prj.GetMover( objid );
	
	if( IsInvalidObj(pTarget) )	return;

	D3DXVECTOR3 v = pTarget->GetPos();
	
	ItemProp* pItemProp = prj.GetPartySkill( ST_SPHERECIRCLE );
	
	CMover* pLeader	= g_Party.GetLeader();
	if( IsValidObj( (CObj*)pLeader ) )
	{
		CSfx *pSfx = CreateSfx( g_Neuz.m_pd3dDevice, pItemProp->dwSfxObj, v, pLeader->GetId(), D3DXVECTOR3(0,0,0) );	// 머리위에 sfx생성.
		
		if( pSfx )
			pSfx->SetScale( D3DXVECTOR3(1.0f, 1.0f, 1.0f) );
	}
}

void CDPClient::OnEnvironment(CAr& ar){g_Environment.Serialize(ar);}
void CDPClient::OnEnvironmentSnow(CAr& ar)
{
    BOOL on=FALSE;ar>>on;
    if(!ar.IsOverrun())g_Environment.SetKind(on?WeatherClimateV1::Snowy:WeatherClimateV1::Sunny);
}
void CDPClient::OnEnvironmentRain(CAr& ar)
{
    BOOL on=FALSE;ar>>on;
    if(!ar.IsOverrun())g_Environment.SetKind(on?WeatherClimateV1::Rainy:WeatherClimateV1::Sunny);
}
void CDPClient::OnEnvironmentAll(CAr& ar){g_Environment.Serialize(ar);}

void CDPClient::OnPartyChat( CAr & ar )
{
static	\
	CHAR	lpName[32], lpString[260];
#ifdef __YDIALOGBOX_COLOR0309
	OBJID objid;
	ar >> objid;
#endif // __YDIALOGBOX_COLOR0309
	ar.ReadString( lpName );
	ar.ReadString( lpString );

	CString str;
	str.Format( "[%s] %s", lpName, lpString );
	g_WndMng.PutString( str, NULL, 0xff99cc00, CHATSTY_PARTY );

#ifdef __YDIALOGBOX_COLOR0309
	CMover* pMover	= prj.GetMover( objid );
	if( IsValidObj( pMover ) ) 
	{
		if( strlen( lpString ) )
			g_DialogMsg.AddMessage( pMover, lpString, 0xfffffff, CHAT_PARTY );
	}
#endif //__YDIALOGBOX_COLOR0309	
}

void CDPClient::OnMyPartyName( CAr & ar )
{
	ar.ReadString( g_pPlayer->m_szPartyName );
}

#ifdef __SM_CODE_0729
void CDPClient::OnSMMode( CAr & ar )
{
	int nType;
	DWORD dwTime;
	ar >> nType;
	ar >> dwTime;
	
	if( nType < 0 || SM_MAX <= nType )
	{
		LPCTSTR szErr = Message( "CDPClient::OnSMMode %d", nType );
		ADDERRORMSG( szErr );
		return;		// 일단 안팅기게 리턴
	}

	if( g_pPlayer == NULL )
	{
		LPCTSTR szErr = Message( "CDPClient::OnSMMode Player NULL" );
		ADDERRORMSG( szErr );
		return;
	}

	g_pPlayer->m_dwSMTime[nType] = dwTime;

#ifdef __SSVRBANK
	if( nType == SM_BANK15 || nType == SM_BANK30 )
	{
		CWndBase* pWndBase	= g_WndMng.GetWndBase( APP_COMMON_BANK );
		if( pWndBase )
		{
			( (CWndBank*)pWndBase )->ReSetBank();
		}
	}
#endif // __SSVRBANK
	
#ifdef __S1201_NEW_SM_CODE
	if( nType == SM_RESIST_ATTACK_LEFT || nType == SM_RESIST_ATTACK_RIGHT )
	{
		BYTE nfind = 0;
		if( nType == SM_RESIST_ATTACK_LEFT )
			nfind = g_pPlayer->m_nAttackResistLeft;
		else
			nfind = g_pPlayer->m_nAttackResistRight;
		
		switch( nfind )
		{
		case SAI79::FIRE:
			g_AddSMMode.dwSMItemID[nType] = II_CHR_SYS_SCR_FIREASTONE;
			break;
		case SAI79::WATER:
			g_AddSMMode.dwSMItemID[nType] = II_CHR_SYS_SCR_WATEILSTONE;
			break;
		case SAI79::WIND:
			g_AddSMMode.dwSMItemID[nType] = II_CHR_SYS_SCR_WINDYOSTONE;
			break;
		case SAI79::ELECTRICITY:
			g_AddSMMode.dwSMItemID[nType] = II_CHR_SYS_SCR_LIGHTINESTONE;
			break;
		case SAI79::EARTH:
			g_AddSMMode.dwSMItemID[nType] = II_CHR_SYS_SCR_EARTHYSTONE;
			break;
		}
	}
	else if( nType == SM_RESIST_DEFENSE )
	{
		switch( g_pPlayer->m_nDefenseResist )
		{
		case SAI79::FIRE:
			g_AddSMMode.dwSMItemID[nType] = II_CHR_SYS_SCR_DEFIREASTONE;
			break;
		case SAI79::WATER:
			g_AddSMMode.dwSMItemID[nType] = II_CHR_SYS_SCR_DEWATEILSTONE;
			break;
		case SAI79::WIND:
			g_AddSMMode.dwSMItemID[nType] = II_CHR_SYS_SCR_DEWINDYOSTONE;
			break;
		case SAI79::ELECTRICITY:
			g_AddSMMode.dwSMItemID[nType] = II_CHR_SYS_SCR_DELIGHTINESTONE;
			break;
		case SAI79::EARTH:
			g_AddSMMode.dwSMItemID[nType] = II_CHR_SYS_SCR_DEEARTHYSTONE;
			break;
		}
	}
#endif // __S1201_NEW_SM_CODE
}

void CDPClient::OnSMModeAll( CAr & ar )
{
	short nCount;
	ar >> nCount;

	DWORD dwTime;
	int	nType;
	int i = 0;
for( i = 0 ; i < nCount; ++i )
	{
		ar >> nType;
		ar >> dwTime;

		if( nType < 0 || SM_MAX <= nType )
		{
			LPCTSTR szErr = Message( "CDPClient::OnSMModeAll %d", nType );
			ADDERRORMSG( szErr );
			int *p = NULL;
			*p = 1;
		}
		
		if( g_pPlayer == NULL )
		{
			LPCTSTR szErr = Message( "CDPClient::OnSMModeAll Player NULL" );
			ADDERRORMSG( szErr );
			int *p = NULL;
			*p = 1;
		}

		g_pPlayer->m_dwSMTime[nType] = dwTime;

#ifdef __S1201_NEW_SM_CODE
		if( nType == SM_RESIST_ATTACK_LEFT || nType == SM_RESIST_ATTACK_RIGHT )
		{
			BYTE nfind;
			if( nType == SM_RESIST_ATTACK_LEFT )
				nfind = g_pPlayer->m_nAttackResistLeft;
			else
				nfind = g_pPlayer->m_nAttackResistRight;

			switch( nfind )
			{
			case SAI79::FIRE:
				g_AddSMMode.dwSMItemID[nType] = II_CHR_SYS_SCR_FIREASTONE;
				break;
			case SAI79::WATER:
				g_AddSMMode.dwSMItemID[nType] = II_CHR_SYS_SCR_WATEILSTONE;
				break;
			case SAI79::WIND:
				g_AddSMMode.dwSMItemID[nType] = II_CHR_SYS_SCR_WINDYOSTONE;
				break;
			case SAI79::ELECTRICITY:
				g_AddSMMode.dwSMItemID[nType] = II_CHR_SYS_SCR_LIGHTINESTONE;
				break;
			case SAI79::EARTH:
				g_AddSMMode.dwSMItemID[nType] = II_CHR_SYS_SCR_EARTHYSTONE;
				break;
			}
		}
		else if( nType == SM_RESIST_DEFENSE )
		{
			switch( g_pPlayer->m_nDefenseResist )
			{
			case SAI79::FIRE:
				g_AddSMMode.dwSMItemID[nType] = II_CHR_SYS_SCR_DEFIREASTONE;
				break;
			case SAI79::WATER:
				g_AddSMMode.dwSMItemID[nType] = II_CHR_SYS_SCR_DEWATEILSTONE;
				break;
			case SAI79::WIND:
				g_AddSMMode.dwSMItemID[nType] = II_CHR_SYS_SCR_DEWINDYOSTONE;
				break;
			case SAI79::ELECTRICITY:
				g_AddSMMode.dwSMItemID[nType] = II_CHR_SYS_SCR_DELIGHTINESTONE;
				break;
			case SAI79::EARTH:
				g_AddSMMode.dwSMItemID[nType] = II_CHR_SYS_SCR_DEEARTHYSTONE;
				break;
			}
		}
#endif // __S1201_NEW_SM_CODE
	}

#ifdef __SSVRBANK
	if( 0 < g_pPlayer->m_dwSMTime[SM_BANK15] || 0 < g_pPlayer->m_dwSMTime[SM_BANK30] )
	{
		CWndBase* pWndBase	= g_WndMng.GetWndBase( APP_COMMON_BANK );
		if( pWndBase )
		{
			( (CWndBank*)pWndBase )->ReSetBank();
		}
	}
#endif // __SSVRBANK
}

#ifdef __S1201_NEW_SM_CODE
void CDPClient::OnResistSMMode( CAr & ar )
{
	BYTE nAttackResistLeft, nAttackResistRight, nDefenseResist;
	ar >> nAttackResistLeft;
	ar >> nAttackResistRight;
	ar >> nDefenseResist;

	if( g_pPlayer == NULL )
	{
		LPCTSTR szErr = Message( "CDPClient::OnSMMode Player NULL" );
		ADDERRORMSG( szErr );
		return;
	}
	g_pPlayer->m_nAttackResistLeft = nAttackResistLeft;
	g_pPlayer->m_nAttackResistRight = nAttackResistRight;
	g_pPlayer->m_nDefenseResist = nDefenseResist;

	switch( g_pPlayer->m_nAttackResistLeft )
	{
	case SAI79::FIRE:
		g_AddSMMode.dwSMItemID[SM_RESIST_ATTACK_LEFT] = II_CHR_SYS_SCR_FIREASTONE;
		break;
	case SAI79::WATER:
		g_AddSMMode.dwSMItemID[SM_RESIST_ATTACK_LEFT] = II_CHR_SYS_SCR_WATEILSTONE;
		break;
	case SAI79::WIND:
		g_AddSMMode.dwSMItemID[SM_RESIST_ATTACK_LEFT] = II_CHR_SYS_SCR_WINDYOSTONE;
		break;
	case SAI79::ELECTRICITY:
		g_AddSMMode.dwSMItemID[SM_RESIST_ATTACK_LEFT] = II_CHR_SYS_SCR_LIGHTINESTONE;
		break;
	case SAI79::EARTH:
		g_AddSMMode.dwSMItemID[SM_RESIST_ATTACK_LEFT] = II_CHR_SYS_SCR_EARTHYSTONE;
		break;
	}

	switch( g_pPlayer->m_nAttackResistRight )
	{
	case SAI79::FIRE:
		g_AddSMMode.dwSMItemID[SM_RESIST_ATTACK_RIGHT] = II_CHR_SYS_SCR_FIREASTONE;
		break;
	case SAI79::WATER:
		g_AddSMMode.dwSMItemID[SM_RESIST_ATTACK_RIGHT] = II_CHR_SYS_SCR_WATEILSTONE;
		break;
	case SAI79::WIND:
		g_AddSMMode.dwSMItemID[SM_RESIST_ATTACK_RIGHT] = II_CHR_SYS_SCR_WINDYOSTONE;
		break;
	case SAI79::ELECTRICITY:
		g_AddSMMode.dwSMItemID[SM_RESIST_ATTACK_RIGHT] = II_CHR_SYS_SCR_LIGHTINESTONE;
		break;
	case SAI79::EARTH:
		g_AddSMMode.dwSMItemID[SM_RESIST_ATTACK_RIGHT] = II_CHR_SYS_SCR_EARTHYSTONE;
		break;
	}
	
	switch( g_pPlayer->m_nDefenseResist )
	{
	case SAI79::FIRE:
		g_AddSMMode.dwSMItemID[SM_RESIST_DEFENSE] = II_CHR_SYS_SCR_DEFIREASTONE;
		break;
	case SAI79::WATER:
		g_AddSMMode.dwSMItemID[SM_RESIST_DEFENSE] = II_CHR_SYS_SCR_DEWATEILSTONE;
		break;
	case SAI79::WIND:
		g_AddSMMode.dwSMItemID[SM_RESIST_DEFENSE] = II_CHR_SYS_SCR_DEWINDYOSTONE;
		break;
	case SAI79::ELECTRICITY:
		g_AddSMMode.dwSMItemID[SM_RESIST_DEFENSE] = II_CHR_SYS_SCR_DELIGHTINESTONE;
		break;
	case SAI79::EARTH:
		g_AddSMMode.dwSMItemID[SM_RESIST_DEFENSE] = II_CHR_SYS_SCR_DEEARTHYSTONE;
		break;
	}
}

void CDPClient::OnCommercialElem( CAr & ar )
{
	DWORD dwItemId;
	int nSmItemId;
	ar >> dwItemId;
	ar >> nSmItemId;

	CItemElem* pItemElem	= g_pPlayer->m_Inventory.GetAtId( dwItemId );
	if( NULL != pItemElem )
	{
		if( nSmItemId == 9999 )
		{
			pItemElem->m_bItemResist = SAI79::NO_PROP;
			pItemElem->m_nResistAbilityOption = 0;
			
			g_WndMng.PutString( prj.GetText( TID_GAME_REMOVEELEMENT ), NULL, prj.GetTextColor( TID_GAME_REMOVEELEMENT ) );
		}
		else
		{
			pItemElem->m_nResistSMItemId = nSmItemId;
/*			if( nSmItemId == 0 )
				g_WndMng.PutString( "유료화 적용이 해제 되었습니다", NULL, 0xffffff99 );
			else
				g_WndMng.PutString( "유료화 아이템이 설정 되었습니다", NULL, 0xffffff99 );
*/		}
	}	
}
#endif // __S1201_NEW_SM_CODE
#endif // __SM_CODE_0729

void CDPClient::OnMoverFocus( CAr & ar )
{
	u_long uidPlayer;
	DWORD dwGold;
	ar >> uidPlayer;
	ar >> dwGold;
	CMover* pMover = prj.GetUserByID( uidPlayer );
	if( pMover )
	{
		//pMover->m_dwGold = dwGold;
		pMover->SetGold( dwGold );
	}
}

void CDPClient::OnPartyMapInfo( CAr & ar )
{
	int nPartyIndex;
	D3DXVECTOR3 vPos;

	ar >> nPartyIndex;
	ar >> vPos;

	if(ar.IsOverrun() || nPartyIndex<0 || nPartyIndex>=MAX_PTMEMBER_SIZE ||
       nPartyIndex>=g_Party.GetSizeofMember() || !_finite(vPos.x) || !_finite(vPos.y) || !_finite(vPos.z))return;
    g_Party.SetPos( nPartyIndex, vPos );
}

#ifdef __J0204
void CDPClient::OnFlyffEvent( CAr & ar )
{
	g_eLocal.Serialize( ar );
	WriteLog("CHANNEL_EVENT_V1 pk=%u pkcost=%u adult=%u",(unsigned int)g_eLocal.GetState(EVE_PK),(unsigned int)g_eLocal.GetState(EVE_PKCOST),(unsigned int)g_eLocal.GetState(EVE_18));
	int i = 0;
for( i = 0; i < MAX_EVENT; i++ )
	{
		BYTE nState	= g_eLocal.GetState( i );
		if( nState != 0 )
		{
			switch( i )
			{
				case EVE_0401A:
					{
						g_WndMng.PutString( "The Defend Dokdo 100% Drop Rate event is in progress.", NULL, 0xffffff99 );
						g_WndMng.PutString( "The Defend Dokdo 100% Drop Rate event is in progress.", NULL, 0xffccffcc );
						break;
					}
#ifdef __SCHOOL0701
				case EVE_SCHOOL_BATTLE:
					{
						g_WndMng.PutString( "The School Competition event is in progress.", NULL, 0xffffff99 );
						g_WndMng.PutString( "The School Competition event is in progress.", NULL, 0xffccffcc );
						break;
					}
#endif	// __SCHOOL0701
			}
		}
	}
}

void CDPClient::OnSetLocalEvent( CAr & ar )
{
	short id;
	BYTE nState;
	ar >> id >> nState;

	g_eLocal.SetState( id, nState );
	switch( id )
	{
		case EVE_0401A:
			{
				if( nState == 0 )
				{
					g_WndMng.PutString( "The Defend Dokdo 100% Drop Rate event has ended.", NULL, 0xffffff99 );
					g_WndMng.PutString( "The Defend Dokdo 100% Drop Rate event has ended.", NULL, 0xffccffcc );
				}
				else
				{
					g_WndMng.PutString( "The Defend Dokdo 100% Drop Rate event has started.", NULL, 0xffffff99 );
					g_WndMng.PutString( "The Defend Dokdo 100% Drop Rate event has started.", NULL, 0xffccffcc );
				}
				break;
			}
#ifdef __SCHOOL0701
		case EVE_SCHOOL_BATTLE:
			{
				if( nState == SBS_READY )
				{
					g_Caption1.RemoveAll();
#ifdef __THAILAND__
					CWndWorld* pWndWorld	= (CWndWorld*)g_WndMng.GetWndBase( APP_WORLD );
					if( pWndWorld )
						g_Caption1.AddCaption( prj.GetText( TID_SBEVE_SBREADY ), pWndWorld->m_pFontAPITitle );
#else	// __THAILAND__
					g_WndMng.PutString( prj.GetText( TID_SBEVE_SBREADY ), NULL, 0xffffff99 );
					g_WndMng.PutString( prj.GetText( TID_SBEVE_SBREADY ), NULL, prj.GetTextColor( TID_SBEVE_SBREADY ) );
#endif	// __THAILAND__
				}
#ifdef __SCHOOL0719
				else if( nState == SBS_START )
				{
					g_Caption1.RemoveAll();
#ifdef __THAILAND__
					CWndWorld* pWndWorld	= (CWndWorld*)g_WndMng.GetWndBase( APP_WORLD );
					if( pWndWorld )
						g_Caption1.AddCaption( prj.GetText( TID_SBEVE_SBMOVE ), pWndWorld->m_pFontAPITitle );
#else	// __THAILAND__
					g_WndMng.PutString( prj.GetText( TID_SBEVE_SBMOVE ), NULL, 0xffffff99 );
					g_WndMng.PutString( prj.GetText( TID_SBEVE_SBMOVE ), NULL, prj.GetTextColor( TID_SBEVE_SBMOVE ) );
#endif	// __THAILAND__
				}
				else if( nState == SBS_START2 )
				{
					g_Caption1.RemoveAll();
#ifdef __THAILAND__
					CWndWorld* pWndWorld	= (CWndWorld*)g_WndMng.GetWndBase( APP_WORLD );
					if( pWndWorld )
						g_Caption1.AddCaption( prj.GetText( TID_SBEVE_SBBATTLE ), pWndWorld->m_pFontAPITitle );
#else	// __THAILAND__
					g_WndMng.PutString( prj.GetText( TID_SBEVE_SBBATTLE ), NULL, 0xffffff99 );
					g_WndMng.PutString( prj.GetText( TID_SBEVE_SBBATTLE ), NULL, prj.GetTextColor( TID_SBEVE_SBBATTLE ) );
#endif	// __THAILAND__
				}
#else	// __SCHOOL0719
				else if( nState == SBS_START )
				{
					g_Caption1.RemoveAll();
					g_WndMng.PutString( prj.GetText( TID_SBEVE_SBSTART ), NULL, 0xffffff99 );
					g_WndMng.PutString( prj.GetText( TID_SBEVE_SBSTART ), NULL, prj.GetTextColor( TID_SBEVE_SBSTART ) );
				}
#endif	// __SCHOOL0719
				else if( nState == SBS_END )
				{
					g_Caption1.RemoveAll();
					g_WndMng.PutString( prj.GetText( TID_SBEVE_SBEND ), NULL, 0xffffff99 );
					g_WndMng.PutString( prj.GetText( TID_SBEVE_SBEND ), NULL, prj.GetTextColor( TID_SBEVE_SBEND ) );
				}
				break;
			}
#endif	// __SCHOOL0701
	}
}
#endif	// __J0204


#ifdef __S1012_SHOPCOST
void CDPClient::OnGameRate( CAr & ar )
{
	BYTE nFlag;
	FLOAT fRate;
	ar >> fRate;
	ar >> nFlag;

	char chMessage[128] = {0,};
	BOOL bMessage = FALSE;
	switch( nFlag )
	{
	case GAME_RATE_SHOPCOST:
		{
			prj.m_fShopCost = fRate;
			if( g_pPlayer->IsAuthHigher( AUTH_GAMEMASTER ) )
			{
				sprintf( chMessage, "Set ShopCost (0.5 ~ 2.0) : %f", prj.m_fShopCost );
				bMessage = TRUE;
			}
		}
		break;
	case GAME_RATE_ITEMDROP:
		{
			prj.m_fItemDropRate = fRate;
			if( g_pPlayer->IsAuthHigher( AUTH_GAMEMASTER ) )
			{
				sprintf( chMessage, "Set ItemDropRate (0.1 ~ 20.0) : %f", prj.m_fItemDropRate );
				bMessage = TRUE;
			}
		}
		break;
	case GAME_RATE_GOLDDROP:
		{
			prj.m_fGoldDropRate = fRate;
			if( g_pPlayer->IsAuthHigher( AUTH_GAMEMASTER ) )
			{
				sprintf( chMessage, "Set GoldDropRate (0.1 ~ 5.0) : %f", prj.m_fGoldDropRate );
				bMessage = TRUE;
			}
		}
		break;
	case GAME_RATE_MONSTEREXP:
		{
			prj.m_fMonsterExpRate = fRate;
			if( g_pPlayer->IsAuthHigher( AUTH_GAMEMASTER ) )
			{
				sprintf( chMessage, "Set MonsterExpRate (0.1 ~ 5.0) : %f", prj.m_fMonsterExpRate );
				bMessage = TRUE;
			}
		}
		break;
	case GAME_RATE_MONSTERHIT:
		{
			prj.m_fMonsterHitRate = fRate;
			if( g_pPlayer->IsAuthHigher( AUTH_GAMEMASTER ) )
			{
				sprintf( chMessage, "Set MonsterHitRate (0.1 ~ 5.0) : %f", prj.m_fMonsterHitRate );
				bMessage = TRUE;
			}
		}
		break;
	case GAME_RATE_X3:
		{
			prj.m_fItemDropRate = fRate;
			prj.m_fGoldDropRate = fRate;
			prj.m_fMonsterExpRate = fRate;
			if( g_pPlayer->IsAuthHigher( AUTH_GAMEMASTER ) )
			{
				sprintf( chMessage, prj.GetText(TID_GAME_APPLYGAMEENI), (int)fRate );
				bMessage = TRUE;
			}
		}
		break;
#ifdef __S1108_BACK_END_SYSTEM
	case GAME_RATE_REBIRTH:
		{
			prj.m_fMonsterRebirthRate = fRate;
			if( g_pPlayer->IsAuthHigher( AUTH_GAMEMASTER ) )
			{
				sprintf( chMessage, "Set Monster Rebirth Rate (0.1 ~ 5.0) : %f", prj.m_fMonsterRebirthRate );
				bMessage = TRUE;
			}
		}
		break;
	case GAME_RATE_HITPOINT:
		{
			prj.m_fMonsterHitpointRate = fRate;
			if( g_pPlayer->IsAuthHigher( AUTH_GAMEMASTER ) )
			{
				sprintf( chMessage, "Set Monster Hitpoint Rate (0.1 ~ 5.0) : %f", prj.m_fMonsterHitpointRate );
				bMessage = TRUE;
			}
		}
		break;
	case GAME_RATE_AGGRESSIVE:
		{
			prj.m_fMonsterAggressiveRate = fRate;
			if( g_pPlayer->IsAuthHigher( AUTH_GAMEMASTER ) )
			{
				sprintf( chMessage, "Set Monster Aggressive Rate (0.1 ~ 5.0) : %f", prj.m_fMonsterAggressiveRate );
				bMessage = TRUE;
			}
		}
		break;
	case GAME_RATE_RESPAWN:
		{
			prj.m_fMonsterRespawnRate = fRate;
			if( g_pPlayer->IsAuthHigher( AUTH_GAMEMASTER ) )
			{
				sprintf( chMessage, "Set Monster Aggressive Rate (0.1 ~ 5.0) : %f", prj.m_fMonsterRespawnRate );
				bMessage = TRUE;
			}
		}
		break;
#endif // __S1108_BACK_END_SYSTEM
	}

	if( bMessage )
	{
		g_WndMng.PutString( chMessage, NULL, 0xffff0000, CHATSTY_GENERAL );		
	}
}
#endif // __S1012_SHOPCOST

#ifdef __S1108_BACK_END_SYSTEM
void CDPClient::OnMonsterProp( CAr & ar )
{
	char	szMonsterName[32];
	int		nHitPoint;
	int		nAttackPower;
	int		nDefence;
	int		nExp;
	int		nItemDrop;
	int		nPenya;
	
	int		nMonsterPropSize;
	
	prj.m_nAddMonsterPropSize = 0;
	prj.m_nRemoveMonsterPropSize = 0;
	
	ar >> nMonsterPropSize;
	int i = 0;
for( i = 0 ; i < nMonsterPropSize ; ++i )
	{
		ar.ReadString( szMonsterName );
		ar >> nHitPoint;
		ar >> nAttackPower;
		ar >> nDefence;
		ar >> nExp;
		ar >> nItemDrop;
		ar >> nPenya;
		
		MoverProp* pMoverProp	= NULL;
		pMoverProp	= prj.GetMoverProp( szMonsterName );
		if( pMoverProp )
		{
			pMoverProp->m_fHitPoint_Rate = (float)nHitPoint / 100.0f;
			pMoverProp->m_fAttackPower_Rate = (float)nAttackPower / 100.0f;
			pMoverProp->m_fDefence_Rate = (float)nDefence / 100.0f;
			pMoverProp->m_fExp_Rate = (float)nExp / 100.0f;
			pMoverProp->m_fItemDrop_Rate = (float)nItemDrop / 100.0f;
			pMoverProp->m_fPenya_Rate = (float)nPenya / 100.0f;
			pMoverProp->m_bRate = TRUE;
			
			MONSTER_PROP MonsterProp;
			strcpy( MonsterProp.szMonsterName, szMonsterName );
			MonsterProp.nHitPoint = nHitPoint;
			MonsterProp.nAttackPower = nAttackPower;
			MonsterProp.nDefence = nDefence;
			MonsterProp.nExp = nExp;
			MonsterProp.nItemDrop = nItemDrop;
			MonsterProp.nPenya = nPenya;
			prj.AddMonsterProp( MonsterProp );
		}
	} 
	
	int	nRemovePropSize;
	ar >> nRemovePropSize;
	for( i = 0 ; i < nRemovePropSize ; ++i )
	{
		ar.ReadString( szMonsterName );
		MoverProp* pMoverProp	= NULL;
		pMoverProp	= prj.GetMoverProp( szMonsterName );
		if( pMoverProp )
		{
			pMoverProp->m_fHitPoint_Rate = 1.0f;
			pMoverProp->m_fAttackPower_Rate = 1.0f;
			pMoverProp->m_fDefence_Rate = 1.0f;
			pMoverProp->m_fExp_Rate = 1.0f;
			pMoverProp->m_fItemDrop_Rate = 1.0f;
			pMoverProp->m_fPenya_Rate = 1.0f;
			pMoverProp->m_bRate = FALSE;
			prj.RemoveMonsterProp( szMonsterName );
		}
	}
}

void CDPClient::OnGMChat( CAr & ar )
{
	int nSize;
	char chMessage[256];
	CString str;
	ar >> nSize;
	int i = 0;
for( i = 0 ; i < nSize ; ++i )
	{
		ar.ReadString( chMessage );
		str.Format( prj.GetText(TID_ADMIN_ANNOUNCE), chMessage );
		g_WndMng.PutString( str, NULL, prj.GetTextColor(TID_ADMIN_ANNOUNCE), CHATSTY_SYSTEM );
	}
}
#endif // __S1108_BACK_END_SYSTEM

#ifdef __S1020_CHANGEFACE
void CDPClient::OnChangeFace( CAr & ar )
{
	u_long uidPlayer;
	DWORD dwFace;
	
	ar >> uidPlayer >> dwFace;

	CMover* pMover = prj.GetUserByID( uidPlayer );
	
	if( IsValidObj( pMover ) )
	{
		pMover->m_dwHeadMesh = dwFace;
		if( g_pPlayer == pMover )
		{
			CMover::UpdateParts( pMover->GetSex(), pMover->m_dwSkinSet, pMover->m_dwFace, pMover->m_dwHairMesh, pMover->m_dwHeadMesh, pMover->m_adwEquipment, (CModelObject*)pMover->m_pModel, &pMover->m_Inventory );		
			CMover::UpdateParts( pMover->GetSex(), pMover->m_dwSkinSet, pMover->m_dwFace, pMover->m_dwHairMesh, pMover->m_dwHeadMesh, pMover->m_adwEquipment, g_pBipedMesh, &pMover->m_Inventory );		
//			char szMsgBuf[256];
			g_WndMng.PutDefinedString( TID_CHANGEFACE_FOUR, "%d", dwFace );
//			sprintf( szMsgBuf, "Change Face %d", dwFace );
//			g_WndMng.PutString( szMsgBuf );
		}
		else
		{
			CMover::UpdateParts( pMover->GetSex(), pMover->m_dwSkinSet, pMover->m_dwFace, pMover->m_dwHairMesh, pMover->m_dwHeadMesh, pMover->m_adwEquipment, (CModelObject*)pMover->m_pModel, NULL );		
		}

	}		
}
#endif // __S1020_CHANGEFACE

void CDPClient::OnFriendGameJoin( CAr & ar )
{
	g_WndMng.m_Messenger.Clear();
	g_WndMng.m_Messenger.Serialize( ar );
	g_WndMng.m_bConnect = TRUE;
#ifdef __SDEBUG
	g_WndMng.m_timerMessenger.Set( SEC( 10 ) );
#else // __SDEBUG
	g_WndMng.m_timerMessenger.Set( MIN( 5 ) );
#endif // __SDEBUG	
	if( g_WndMng.m_Messenger.m_aFriend.size() )
	{
		SendGetFriendName();
		SendGetFriendState();
	}

	CWndMessenger* pWndMessenger = (CWndMessenger*)g_WndMng.GetWndBase( APP_MESSENGER_ );
	if( pWndMessenger )
	{
		pWndMessenger->m_wndFriend.SetScrollBar();
	}
}

void CDPClient::OnAddFriend( CAr & ar )
{
	u_long uidPlayer;
	BYTE nSex;
	char lpName[33];
	LONG nJob;

	ar >> uidPlayer;
	ar >> nJob;
	ar >> nSex;
	ar.ReadString( lpName );

//	g_WndMng.m_Messenger.m_dwMyState = FRS_ONLINE;
	g_WndMng.m_Messenger.AddFriend( uidPlayer, nJob, nSex, lpName );
	SendGetFriendState();
//	g_WndMng.AddFriend( pFocusMover->m_szName, pFocusMover->m_idPlayer 0, FALSE );////Add( lpFriend );
}

void CDPClient::OnRemoveFriend( CAr & ar )
{
	u_long uidPlayer;
	ar >> uidPlayer;
	g_WndMng.m_Messenger.RemoveFriend( uidPlayer );
}


void CDPClient::OnAddFriendReqest( CAr & ar )
{
	char szLeaderName[MAX_NAME] = {0,};
	u_long uLeaderid;
	LONG nLeaderJob;
	BYTE nLeaderSex;
	ar >> uLeaderid;
	ar >> nLeaderSex;
	ar >> nLeaderJob;
	ar.ReadString( szLeaderName );
	
	/*
	CWndFriendConFirm* pFriendConfirm=new CWndFriendConFirm;
	pFriendConfirm->Initialize();
	pFriendConfirm->SetMember( uLeaderid, g_pPlayer->m_idPlayer, nLeaderSex );
	*/
	// 신청하는 형태의 매시지 박스는 여러개가 날아올 수 있고, 내 의지와는 관계가 없다.
	// 이런 경우 CWndDuelConfirm::OnChildNotify에서 윈도를 닫을 때 Destroy( TRUE )로 해서
	// 메모리에서 완전히 파괴하도록 한다. 안하면 리크로 남던지, ALT+ENTER, ALT+TAB할 때 다운됨.
	//SAFE_DELETE( g_WndMng.m_pWndFriendConfirm );

	if( g_Option.m_bMessenger == FALSE )
	{
		SendBlock( 2, g_pPlayer->GetName(), szLeaderName );
		return;
	}

	CWndBase* pWndBaseBuf = g_WndMng.GetWndBase( APP_FRIEND_CONFIRM );
	
	if( pWndBaseBuf )
	{
		SendBlock( 6, g_pPlayer->GetName(), szLeaderName );
		return;
	}

	g_WndMng.m_pWndFriendConfirm = new CWndFriendConFirm;
	g_WndMng.m_pWndFriendConfirm->Initialize();
	g_WndMng.m_pWndFriendConfirm->SetMember( uLeaderid, g_pPlayer->m_idPlayer, nLeaderJob, nLeaderSex, szLeaderName );
}

void CDPClient::OnAddFriendCancel( CAr & ar )
{
	//g_WndMng.PutString( "메신저 추가를 거절하였습니다.", NULL, 0xffffff00 );
	g_WndMng.PutString( prj.GetText(TID_GAME_MSGDENYINVATE), NULL, prj.GetTextColor(TID_GAME_MSGDENYINVATE));
}

void CDPClient::OnAddFriendError( CAr & ar )
{
	char szName[64] = {0,};
	BYTE nError;
	ar >> nError;
	ar.ReadString( szName );
	CString szMessage;
	if( nError == 1 )
		szMessage.Format( prj.GetText(TID_DIAG_0059), szName );// += "님은 이미 메신저에 추가 되어 있습니다";
	else if( nError == 2 )
		szMessage.Format( prj.GetText(TID_DIAG_0060), szName );// += " 이름을 가지고 있는 사용자가 없습니다";

	g_WndMng.OpenMessageBox( szMessage );
}

void CDPClient::OnAddFriendNotConnect( CAr & ar )
{
	char szName[64] = {0,};
	ar.ReadString( szName );
	CString szMessage;
	szMessage.Format( prj.GetText(TID_DIAG_0061), szName );
//	szMessage += "님은 접속되어 있지 않습니다";
	g_WndMng.OpenMessageBox( szMessage );
}

void CDPClient::OnRemoveFriendState( CAr & ar )
{
	u_long uRemoveid;
	ar >> uRemoveid;
	LPFRIEND pFriend = g_WndMng.m_Messenger.GetFriend( uRemoveid );
	if( pFriend )
	{
		pFriend->dwState = FRS_OFFLINE;
	}
}

void CDPClient::OnFriendJoin( CAr & ar )
{
	// 친구들 중에 로그인을 하여서 알려주는 것임
	// stat값을 바꿔줘야함
	u_long uidPlayer;
	DWORD dwMessengerState;

	ar >> uidPlayer;
	ar >> dwMessengerState;

	u_long uIdofMulti;
	ar >> uIdofMulti;

	LPFRIEND pFriend = g_WndMng.m_Messenger.GetFriend( uidPlayer );
	if( pFriend )
	{
		if( pFriend->dwState == FRS_OFFLINEBLOCK )
		{
			pFriend->dwState = FRS_BLOCK;
		}
		else
		{
			pFriend->dwState = dwMessengerState;
		}


		pFriend->m_uIdofMulti = uIdofMulti;

		if( g_Option.m_bMessengerJoin && pFriend->dwState != FRS_OFFLINE )
		{
			CWndInstantMsg* pWndInstantMsg = g_WndMng.OpenInstantMsg( pFriend->szName );
			if( pWndInstantMsg )
				pWndInstantMsg->AddMessageJoin( pFriend->szName );		
		}
	}
	else
	{
		// 나오면 안되는것
	}

}

void CDPClient::OnFriendLogOut( CAr & ar )
{
	// 친구들 중에 로그아웃을 하여서 알려주는 것임
	// stat값을 바꿔줘야함
	u_long uidPlayer;
	ar >> uidPlayer;
	LPFRIEND pFriend = g_WndMng.m_Messenger.GetFriend( uidPlayer );
	if( pFriend )
	{
		if( pFriend->dwState == FRS_BLOCK )
		{
			pFriend->dwState = FRS_OFFLINEBLOCK;
		}
		else
		{
			pFriend->dwState = FRS_OFFLINE;
		}	
	}
//	CWndInstantMsg* pWndInstantMsg = g_WndMng.OpenInstantMsg( pFriend->szName );
//	if( pWndInstantMsg )
//		pWndInstantMsg->AddMessageJoin( pFriend->szName );
}

void CDPClient::OnFriendNoIntercept( CAr & ar )
{
	u_long uidPlayer;
	int state;
	ar >> uidPlayer;
	ar >> state;
	LPFRIEND pFriend = g_WndMng.m_Messenger.GetFriend( uidPlayer );
	if( pFriend )
	{
		if( pFriend->dwState != FRS_OFFLINEBLOCK )
			pFriend->dwState = state;
		else
			pFriend->dwState = FRS_OFFLINE;
	}
}

void CDPClient::OnFriendIntercept( CAr & ar )
{
	u_long uidPlayer, uidFriend;
	ar >> uidPlayer >> uidFriend;
	if( g_pPlayer )
	{
		if( g_pPlayer->m_idPlayer == uidPlayer )
		{
			// 차단한넘
			LPFRIEND pFriend = g_WndMng.m_Messenger.GetFriend( uidFriend );
			if( pFriend )
			{
				if( pFriend->dwState == FRS_OFFLINE )
				{
					pFriend->dwState = FRS_OFFLINEBLOCK;
				}
				else
				{
					pFriend->dwState = FRS_BLOCK;
				}
			}
		}
		else
		{
			// 차단당한넘
			LPFRIEND pFriend = g_WndMng.m_Messenger.GetFriend( uidPlayer );
			if( pFriend )
			{
				if( pFriend->dwState != FRS_BLOCK )
				{
					pFriend->dwState = 1;
				}
				else
				{
					pFriend->dwState = FRS_OFFLINEBLOCK;
				}
			}
		}
	}
}

void CDPClient::OnGetFriendName( CAr & ar )
{
	int nCount;
	u_long uidPlayer;
	char szName[65];
	ar >> nCount;
	int i = 0;
for( i = 0 ; i < nCount ; i++ )
	{
		memset( szName, 0, sizeof( szName ) );
		ar >> uidPlayer;
		ar.ReadString(szName);
		LPFRIEND pFriend = g_WndMng.m_Messenger.GetFriend( uidPlayer );
		if( pFriend )
			strcpy( pFriend->szName, szName );
	}
}

void CDPClient::OnGetFriendState( CAr & ar )
{
	int nCount;
	int nCountBlock;
	u_long uidPlayer;
	u_long uIdofMulti;
	DWORD dwState;
	ar >> nCount;
	ar >> nCountBlock;
	int i = 0;
for( i = 0 ; i < nCount ; ++i )
	{
		ar >> uidPlayer;
		ar >> dwState;
		ar >> uIdofMulti;
		LPFRIEND pFriend = g_WndMng.m_Messenger.GetFriend( uidPlayer );
		
		if( pFriend )
		{
			pFriend->dwState	= dwState;
			pFriend->m_uIdofMulti	= uIdofMulti;
		}
	}
	for( i = 0 ; i < nCountBlock ; ++i )
	{
		ar >> uidPlayer;
		ar >> dwState;
		ar >> uIdofMulti;
		LPFRIEND pFriend = g_WndMng.m_Messenger.GetFriend( uidPlayer );
		if( pFriend )
		{
			pFriend->dwState	= dwState;
			pFriend->m_uIdofMulti	= uIdofMulti;
		}
	}
}

void CDPClient::OnSetFriendState( CAr & ar )
{
	u_long uidPlayer;
	DWORD dwState;
	ar >> uidPlayer;
	ar >> dwState;

	if( g_pPlayer )
	{
		if( g_pPlayer->m_idPlayer == uidPlayer )
		{
			g_WndMng.m_Messenger.m_dwMyState = dwState;
		}
		else
		{
			LPFRIEND pFriend = g_WndMng.m_Messenger.GetFriend( uidPlayer );
			if( pFriend )
			{
				pFriend->dwState = dwState;
			}
		}
	}
}

void CDPClient::OnFriendChangeJob( CAr & ar )
{
	u_long uidPlayer;
	int nJob;
	ar >> uidPlayer >> nJob;
	LPFRIEND pFriend = g_WndMng.m_Messenger.GetFriend( uidPlayer );
	if( pFriend )
	{
		pFriend->nJob = nJob;
	}	
}

void CDPClient::OnOneFriendState( CAr & ar )
{
	u_long uidPlayer;
	DWORD dwState;
	ar >> uidPlayer >> dwState;
	LPFRIEND pFriend = g_WndMng.m_Messenger.GetFriend( uidPlayer );
	if( pFriend )
	{
		pFriend->dwState = dwState;
	}
}

void CDPClient::OnBlock( CAr & ar )
{
	BYTE nGu;
	char szName[MAX_NAME] = {0,};
	ar >> nGu;
	ar.ReadString( szName );
	
	CString szMessage;
	if( nGu == 1 )
	{
		CWndMessage* pWndMessage =	g_WndMng.GetMessage( szName );
		if( pWndMessage ) 
		{
			pWndMessage->Destroy();
		}
		szMessage.Format( prj.GetText(TID_GAME_MSGCHATDENY ), szName );
		g_WndMng.PutString( szMessage, NULL, prj.GetTextColor(TID_GAME_MSGCHATDENY ));
	}
	else
	if( nGu == 2 )
	{
		szMessage.Format( prj.GetText(TID_GAME_MSGDENY), szName );
		g_WndMng.PutString( szMessage, NULL, prj.GetTextColor(TID_GAME_MSGDENY));
	}
	else
	if( nGu == 3 )
	{
		szMessage.Format( prj.GetText(TID_GAME_TRADEDENY), szName );
		g_WndMng.PutString( szMessage, NULL, prj.GetTextColor(TID_GAME_TRADEDENY));
	}
	else
	if( nGu == 4 )
	{
		szMessage.Format( prj.GetText(TID_GAME_REPAIR_NOTTRADE), szName );
		g_WndMng.PutString( szMessage, NULL, prj.GetTextColor(TID_GAME_TRADEDENY));
	}
#ifdef __S0603
	else
	if( nGu == 5 )
	{
		// 이미 거래 신청
#ifndef __THAI_0525VER
		g_WndMng.PutString( prj.GetText( TID_GAME_YETTRADE ), NULL, prj.GetTextColor( TID_GAME_YETTRADE ) );		
#endif//__THAI_0525VER
	}
	else
	if( nGu == 6 )
	{
		// 이미 친구 참가 신청
#ifndef __THAI_0525VER
		g_WndMng.PutString( prj.GetText( TID_GAME_YETFRIEND ), NULL, prj.GetTextColor( TID_GAME_YETFRIEND ) );		
#endif//__THAI_0525VER
	}
	else
	if( nGu == 7 )
	{
		// 이미 극단 참가 신청
#ifndef __THAI_0525VER
		g_WndMng.PutString( prj.GetText( TID_GAME_YETPARTY ), NULL, prj.GetTextColor( TID_GAME_YETPARTY ) );		
#endif//__THAI_0525VER
	}
	else
	if( nGu == 8 )
	{
		// 길드창고 이용중
		g_WndMng.PutString( prj.GetText( TID_GAME_TRADELIMITPC ), NULL, prj.GetTextColor( TID_GAME_TRADELIMITPC ) );		
	}
#endif // __S0603
}

void CDPClient::OnTagResult( CAr & ar )
{
	BYTE cbResult;
	ar >> cbResult;
	// 결과: 0 - 실패(20개 초과의 경우), 1 - 성공 
	if( cbResult == 0 )
	{
		g_WndMng.PutString( prj.GetText( TID_GAME_MESSFULLNOTE ), NULL, prj.GetTextColor( TID_GAME_MESSFULLNOTE ) );	
	}
	else
	if( cbResult == 1 )
	{
		g_WndMng.PutString( prj.GetText( TID_GAME_MESSSENTNOET ), NULL, prj.GetTextColor( TID_GAME_MESSSENTNOET ) );	
	}
}

#ifdef __GUILDQUEST0826
void CDPClient::OnSetGuildQuest( CAr & ar )
{
	int nQuestId, nState;
	ar >> nQuestId >> nState;
	CMover* pPlayer;

	if( pPlayer = CMover::GetActiveMover() )
	{
		CGuild* pGuild	= pPlayer->GetGuild();
		if( pGuild )
		{
			TRACE( "SNAPSHOTTYPE_SETGUILDQUEST\n" );
			pGuild->SetQuest( nQuestId, nState );
		}
	}
}

void CDPClient::OnRemoveGuildQuest( CAr & ar )
{
	int nQuestId;
	ar >> nQuestId;
	
	CMover* pPlayer;
	
	if( pPlayer = CMover::GetActiveMover() )
	{
		CGuild* pGuild	= pPlayer->GetGuild();
		if( pGuild )
		{
			TRACE( "SNAPSHOTTYPE_REMOVEGUILDQUEST\n" );
			pGuild->RemoveQuest( nQuestId );
		}
	}
}
#endif	// __GUILDQUEST0826


void CDPClient::OnSetQuest( OBJID objid, CAr & ar )
{
#ifdef __V050322_CACHEQUEST
	QUEST quest;
	memset( &quest, 0, sizeof(quest) );
	ar.Read( &quest, sizeof( quest ) );
	if( ar.IsOverrun() ) return;
	
	CString strTemp;
	CMover* pMover	= prj.GetMover( objid );
	if( IsValidObj( (CObj*)pMover ) && pMover->IsActiveMover() )
	{
		CWndQuest* pWndQuest = (CWndQuest*)g_WndMng.GetApplet( APP_QUEST );
		CWndWorld* pWndWorld	= (CWndWorld*)g_WndMng.GetWndBase( APP_WORLD );

		LPQUEST lpCurQuest = pMover->GetQuest( quest.m_wId );
		QuestProp* pQuestProp = prj.m_aPropQuest.GetAt( quest.m_wId );
		// 기존 내용 수정 
		if( lpCurQuest && quest.m_nState != QS_END )
		{
			// 시간 출력 
			if( lpCurQuest->m_wTime != quest.m_wTime )
			{
				strTemp.Format( GETTEXT( TID_QUEST_LIMIT_TIME ), quest.m_wTime );
				g_WndMng.PutString( strTemp );
				if( quest.m_wTime  )
					g_CapTime.SetTime( quest.m_wTime, pWndWorld->m_pFontAPITime );
				else
				{
					g_WndMng.PutString( GETTEXT( TID_QUEST_LIMIT_TIMEOUT ) );
					g_WndMng.PutString( GETTEXT( TID_QUEST_FAILURE ) ); 
					SendRemoveQuest( quest.m_wId );
				}
			}
			// 정찰 지역 
			if( lpCurQuest->m_bPatrol != quest.m_bPatrol )
			{
				strTemp.Format( GETTEXT( TID_QUEST_PATROL  ), pQuestProp->m_szPatrolZoneName );
				g_WndMng.PutString( strTemp );
			}
			// 사냥 갯수 
			int i = 0;
for( i = 0; i < 2; i++ )
			{
				if( lpCurQuest->m_nKillNPCNum[ i ] != quest.m_nKillNPCNum[ i ] )
				{
					MoverProp* pMoverProp = prj.GetMoverProp( pQuestProp->m_nEndCondKillNPCIdx[ i ] );
					strTemp.Format( GETTEXT( TID_QUEST_KILL_NPC ), pMoverProp->szName, quest.m_nKillNPCNum[ i ], pQuestProp->m_nEndCondKillNPCNum[ i ] );
					g_WndMng.PutString( strTemp );
				}		
			}
			// 대화하기 
			if( lpCurQuest->m_bDialog != quest.m_bDialog )
			{
				LPCHARACTER lpCharacter = prj.GetCharacter( pQuestProp->m_szEndCondDlgCharKey );
				strTemp.Format( GETTEXT( TID_QUEST_DIALOG ), lpCharacter->m_strName );
				g_WndMng.PutString( strTemp );
			}
			pMover->SetQuest( &quest );
			if( pWndQuest )
				pWndQuest->UpdateText(); 
		}
		// 신규 추가 
		else
		{
			pMover->SetQuest( &quest );
			if( pWndQuest )
				pWndQuest->Update( quest.m_wId ); 
		}

		//if( nQuestIdx == 1 ) 
		//{
		//QuestProp* pQuestProp = prj.m_aPropQuest.GetAt( quest.m_wId );
		if( pQuestProp )
		{
#ifdef __V050322_CACHEQUEST // VHOME
			QuestState* pQuestState = pQuestProp->m_questState[ quest.m_nState ];
#else // __V050322_CACHEQUEST
			QuestState* pQuestState = &pQuestProp->m_questState[ quest.m_nState ];
#endif //__V050322_CACHEQUEST
			if( quest.m_nState == 1 )
				g_WndMng.PutDefinedString( TID_EVE_STARTJOB1, ""  );
				//g_WndMng.PutString( prj.GetText( TID_EVE_STARTJOB1 ), NULL, prj.GetTextColor( TID_EVE_STARTJOB1 ) );
			else 
			if( quest.m_nState == QS_END ) // VHOME
				g_WndMng.PutDefinedString( TID_EVE_ENDJOB1, ""  );
				//g_WndMng.PutString( prj.GetText( TID_EVE_ENDJOB1 ), NULL, prj.GetTextColor( TID_EVE_ENDJOB1 ) );
		}
		//}
	}
#else // __V050322_CACHEQUEST
	int nQuestIdx, nState;
	ar >> nQuestIdx >> nState;
	CMover* pMover	= prj.GetMover( objid );
	if( pMover->IsActiveMover() && IsValidObj( (CObj*)pMover ) )
	{
		pMover->SetQuest( nQuestIdx, nState );
		//if( nQuestIdx == 1 ) 
		//{
		QuestProp* pQuestProp = prj.m_aPropQuest.GetAt( nQuestIdx );
		if( pQuestProp )
		{
			QuestState* pQuestState = &pQuestProp->m_questState[ nState ];
			if( nState == 1 )
				g_WndMng.PutDefinedString( TID_EVE_STARTJOB1, ""  );
				//g_WndMng.PutString( prj.GetText( TID_EVE_STARTJOB1 ), NULL, prj.GetTextColor( TID_EVE_STARTJOB1 ) );
			else 
			if( nState == 14 )
				g_WndMng.PutDefinedString( TID_EVE_ENDJOB1, ""  );
				//g_WndMng.PutString( prj.GetText( TID_EVE_ENDJOB1 ), NULL, prj.GetTextColor( TID_EVE_ENDJOB1 ) );
		}
		//}
		CWndQuest* pWndQuest = (CWndQuest*)g_WndMng.GetApplet( APP_QUEST );
		if( pWndQuest )
			pWndQuest->Update(); 
	}
#endif // __V050322_CACHEQUEST
}
#ifndef __V050322_CACHEQUEST
//{{AFX
void CDPClient::]( OBJID objid, CAr & ar )
{
	int nQuestId;
	ar >> nQuestId;
	CMover* pMover	= prj.GetMover( objid );
	if( pMover->IsActiveMover() && IsValidObj( (CObj*)pMover ) )
	{
		pMover->RemoveQuest( nQuestId );
		CWndQuest* pWndQuest = (CWndQuest*)g_WndMng.GetApplet( APP_QUEST );
		if( pWndQuest )
			pWndQuest->Update(); 
	}
}
//}}AFX
#endif
void CDPClient::OnMoverSetDestObj( OBJID objid, CAr & ar )
{
	CMover* pMover	= prj.GetMover( objid );
	float fRange;
	ar >> objid >> fRange;
    if(ar.IsOverrun()||!WorldPositionV1::ValidRange(fRange))return;

	CCtrl* pCtrl	= prj.GetCtrl( objid );
	if(IsValidObj(pMover)&&IsValidObj(pCtrl)&&pMover->GetWorld()&&pCtrl->GetWorld()==pMover->GetWorld())
		pMover->SetDestObj( objid, fRange );
}

const	int	nRevision	= 35;

void CDPClient::OnMoverMoved( OBJID objid, CAr & ar )
{
	TRACE( "OnMoverMoved()\n" );
	D3DXVECTOR3 v, vd;
	float f;
	DWORD dwState, dwStateFlag, dwMotion	= 0;
	int nMotionEx	= 0, nLoop;
	DWORD dwMotionOption;
	__int64 nTickCount;

#ifdef __J0520
	VECTOR v1 = {0}, v2 = {0};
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

	if( ar.IsOverrun() ) return;
	CMover* pMover	= prj.GetMover( objid );
	if(IsValidObj(pMover)&&pMover->m_pActMover&&pMover->GetWorld()&&
       pMover->GetWorld()->VecInWorld(v)&&WorldPositionV1::Finite(vd.x,vd.y,vd.z)&&
       _finite((double)f)) {
		if( pMover->m_pActMover->IsFly() )		return;
		int delay	= (int)( (float)g_TickCount.GetOffset( nTickCount ) / 16.6667f );
		// 2
		// 3
			TRACE( "d = %d\n", delay );
			delay	-= nRevision;	// an accidental error

			if( delay >= MAX_CORR_SIZE_45 ) {
				pMover->ActionForceSet( v, vd, f, dwState, dwStateFlag, dwMotion, nMotionEx, nLoop, dwMotionOption );
			}
			else {
				if( pMover->m_pActMover->IsStateFlag( OBJSTAF_FLY ) || dwStateFlag & OBJSTAF_FLY ) {
					pMover->ActionForceSet( v, vd, f, dwState, dwStateFlag, dwMotion, nMotionEx, nLoop, dwMotionOption );
				}
				else {
					pMover->m_pActMover->DefaultSet();

					int nRemnant	= (int)( MAX_CORR_SIZE_45 - delay );
					pMover->m_uRemnantCorrFrm	= nRemnant;
					D3DXVECTOR3 d	= v - pMover->GetPos();
					float fLength	= D3DXVec3Length( &d );
					float fSpeed	= ( fLength / (float)nRemnant ) + 0.005f;

//					pMover->SetDestParam( DST_SPEED, 0, (int)( pMover->m_pActMover->IsStateFlag( OBJSTAF_WALK )? fSpeed*4.0f: fSpeed ) * 10000, FALSE );
					pMover->m_fCrrSpd	= pMover->m_pActMover->IsStateFlag( OBJSTAF_WALK )? fSpeed*4.0f: fSpeed;

					pMover->m_CorrAction.v	= v;
					pMover->m_CorrAction.vd		= vd;
					pMover->m_CorrAction.f	= f;
					pMover->m_CorrAction.dwState	= dwState;
					pMover->m_CorrAction.dwStateFlag	= dwStateFlag;
					pMover->m_CorrAction.dwMotion	= dwMotion;
					pMover->m_CorrAction.nMotionEx	= nMotionEx;
					pMover->m_CorrAction.nLoop	= nLoop;
					pMover->m_CorrAction.dwMotionOption	= dwMotionOption;
					pMover->m_CorrAction.fBehavior	= FALSE;
					pMover->m_CorrAction.fValid	= TRUE;

					DWORD dwTurnState	= dwState & OBJSTA_TURN_ALL;
					if( pMover->m_pActMover->GetMoveState() == OBJSTA_STAND && ( dwState & OBJSTA_MOVE_ALL ) == OBJSTA_STAND && dwTurnState != 0 ) {
						pMover->SetDestAngle( f, ( dwTurnState == OBJSTA_LTURN )? 1: 0 );
					}
					else {
						pMover->ClearDestAngle();
						pMover->SendActMsg( OBJMSG_STOP_TURN );
						pMover->SetDestPos( v, ( dwState & OBJSTA_MOVE_ALL ) != OBJSTA_BMOVE );
					}
				}
			}
	}
}

void CDPClient::OnMoverBehavior( OBJID objid, CAr & ar )
{
	TRACE( "OnMoverBehavior()\n" );
	D3DXVECTOR3 v, vd;
	float f;
	DWORD dwState, dwStateFlag, dwMotion	= 0;
	int nMotionEx	= 0, nLoop;
	DWORD dwMotionOption;
	__int64 nTickCount;

#ifdef __J0520
	VECTOR v1 = {0}, v2 = {0};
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

	if( ar.IsOverrun() ) return;
	CMover* pMover	= prj.GetMover( objid );
	if(IsValidObj(pMover)&&pMover->m_pActMover&&pMover->GetWorld()&&
       pMover->GetWorld()->VecInWorld(v)&&WorldPositionV1::Finite(vd.x,vd.y,vd.z)&&
       _finite((double)f)) {
		if( pMover->m_pActMover->IsFly() )		return;
		int delay	= (int)( (float)g_TickCount.GetOffset( nTickCount ) / 16.6667f );
		TRACE( "d = %d\n", delay );
		delay	-= nRevision;	// an accidental error

		if( !pMover->IsEmptyDestPos() && pMover->m_CorrAction.fValid == FALSE ) {
//			D3DXVECTOR3 vTmp	= pMover->GetDestPos();
			memset( &pMover->m_CorrAction, 0, sizeof(CORR_ACTION) );
			pMover->ActionForceSet( v, vd, f, dwState, dwStateFlag, dwMotion, nMotionEx, nLoop, dwMotionOption );
//			pMover->SetDestPos( vTmp );
		}
		else
		{
			if( delay >= MAX_CORR_SIZE_45 ) {
				pMover->ActionForceSet( v, vd, f, dwState, dwStateFlag, dwMotion, nMotionEx, nLoop, dwMotionOption );
			}
			else {
				pMover->m_pActMover->DefaultSet();

				int nRemnant	= (int)( MAX_CORR_SIZE_45 - delay );
				pMover->m_uRemnantCorrFrm	= nRemnant;
				D3DXVECTOR3 d	= v - pMover->GetPos();
				float fLength	= D3DXVec3Length( &d );
				float fSpeed	= ( fLength / (float)nRemnant ) + 0.005f;

//				pMover->SetDestParam( DST_SPEED, 0, (int)( pMover->m_pActMover->IsStateFlag( OBJSTAF_WALK )? fSpeed*4.0f: fSpeed ) * 10000, FALSE );
				pMover->m_fCrrSpd	= pMover->m_pActMover->IsStateFlag( OBJSTAF_WALK )? fSpeed*4.0f: fSpeed;

				pMover->m_CorrAction.v	= v;
				pMover->m_CorrAction.vd		= vd;
				pMover->m_CorrAction.f	= f;
				pMover->m_CorrAction.dwState	= dwState;
				pMover->m_CorrAction.dwStateFlag	= dwStateFlag;
				pMover->m_CorrAction.dwMotion	= dwMotion;
				pMover->m_CorrAction.nMotionEx	= nMotionEx;
				pMover->m_CorrAction.nLoop	= nLoop;
				pMover->m_CorrAction.dwMotionOption	= dwMotionOption;
				pMover->m_CorrAction.fBehavior	= TRUE;
				pMover->m_CorrAction.fValid	= TRUE;

				pMover->ClearDestAngle();
				pMover->SetDestPos( v );
			}
		}
	}
}

void CDPClient::OnMoverMoved2( OBJID objid, CAr & ar )
{
	TRACE( "OnMoverMoved2()\n" );
	D3DXVECTOR3 v, vd;
	float f, fAngleX, fAccPower, fTurnAngle;
	DWORD dwState, dwStateFlag, dwMotion	= 0;
	int nMotionEx	= 0, nLoop;
	DWORD dwMotionOption;
	__int64 nTickCount;
	BYTE nFrame;

#ifdef __J0520
	VECTOR v1 = {0}, v2 = {0};
	FVPACK fvp = {0};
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

	if( ar.IsOverrun() ) return;
	CMover* pMover	= prj.GetMover( objid );
	if(IsValidObj(pMover)&&pMover->m_pActMover&&pMover->GetWorld()&&
       pMover->GetWorld()->VecInWorld(v)&&WorldPositionV1::Finite(vd.x,vd.y,vd.z)&&
       _finite((double)f)&&WorldPositionV1::Finite(fAngleX,fAccPower,fTurnAngle)) {
		if( pMover->m_pActMover->IsFly() == FALSE )		return;
		// 2
		// 3
		int delay	= (int)( (float)g_TickCount.GetOffset( nTickCount ) / 16.6667f );
		TRACE( "d = %d\n", delay );
//		delay	-= ( nRevision * 2);	// an accidental error

		if( delay >= nFrame ) {
			pMover->ActionForceSet2( v, vd, f, fAngleX, fAccPower, fTurnAngle, dwState, dwStateFlag, dwMotion, nMotionEx, nLoop, dwMotionOption );
		}
		else
		{
			if( dwState & OBJSTA_STAND )
			{
				D3DXVECTOR3 v1	= v - pMover->GetPos();
				if( D3DXVec3LengthSq( &v1 ) > 0.01 )
				{
					D3DXVECTOR3 vDestPos	= v;
					float fmov	= GetDegree( vDestPos, pMover->GetPos() );
					float fdiff	= fabs( fmov - f );
					if( fdiff > 90.0f && fdiff < 270.0f )
					{
						pMover->ActionForceSet2( v, vd, f, fAngleX, fAccPower, fTurnAngle, dwState, dwStateFlag, dwMotion, nMotionEx, nLoop, dwMotionOption );
						return;
					}
				}
			}

			pMover->m_pActMover->DefaultSet();

			pMover->m_CorrAction.v	= v;
			pMover->m_CorrAction.vd		= vd;
			pMover->m_CorrAction.f	= f;
			pMover->m_CorrAction.dwState	= dwState;
			pMover->m_CorrAction.dwStateFlag	= dwStateFlag;
			pMover->m_CorrAction.dwMotion	= dwMotion;
			pMover->m_CorrAction.nMotionEx	= nMotionEx;
			pMover->m_CorrAction.nLoop	= nLoop;
			pMover->m_CorrAction.dwMotionOption	= dwMotionOption;
			pMover->m_CorrAction.fAngleX	= fAngleX;
			pMover->m_CorrAction.fAccPower	= fAccPower;
			pMover->m_CorrAction.fTurnAngle	= fTurnAngle;
			pMover->m_CorrAction.fBehavior	= FALSE;
			pMover->m_CorrAction.fValid	= TRUE;

			DWORD dwTurnState	= dwState & OBJSTA_TURN_ALL;
			DWORD dwLookState	= dwState & OBJSTA_LOOK_ALL;

			bool fLook	= false;
			 if( ( dwState & OBJSTA_MOVE_ALL ) == OBJSTA_STAND && pMover->m_pActMover->GetLookState() == 0 && dwLookState != 0 )
			 {
				 fLook	= true;
				pMover->SendActMsg( dwLookState == OBJSTA_LOOKUP? OBJMSG_LOOKUP: OBJMSG_LOOKDOWN );
			 }
			 else if( ( dwState & OBJSTA_MOVE_ALL ) == OBJSTA_STAND && pMover->m_pActMover->GetLookState() != 0 && dwLookState == 0 )
			 {
				 fLook	= true;
				pMover->SendActMsg( OBJMSG_STOP_LOOK );
			 }

			if( ( dwState & OBJSTA_MOVE_ALL ) == OBJSTA_STAND && pMover->m_pActMover->GetTurnState() == 0 && dwTurnState != 0 )
			{
				pMover->SetDestAngle( f, ( dwTurnState == OBJSTA_LTURN )? 1: 0 );
			}
			else if( ( dwState & OBJSTA_MOVE_ALL ) == OBJSTA_STAND && pMover->m_pActMover->GetTurnState() != 0 && dwTurnState == 0 )
			{
				pMover->ClearDestAngle();
				pMover->SendActMsg( OBJMSG_STOP_TURN );
				pMover->SetAngle( f );
			}
			else {
				if( fLook == true )
					return;

				pMover->ClearDestAngle();
//				int nRemnant	= (int)( ( nFrame ) - delay );
				int nRemnant	= (int)nFrame;
				pMover->m_uRemnantCorrFrm	= nRemnant;
				pMover->SetDestPos( v );
			}
//			pMover->ActionForceSet2( v, vd, f, fAngleX, fAccPower, fTurnAngle, dwState, dwStateFlag, dwMotion, nMotionEx, nLoop, dwMotionOption );
		}
	}
}

void CDPClient::OnMoverBehavior2( OBJID objid, CAr & ar )
{
	D3DXVECTOR3 v, vd;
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

	if( ar.IsOverrun() ) return;
	CMover* pMover	= prj.GetMover( objid );


	int delay	= (int)( (float)g_TickCount.GetOffset( nTickCount ) / 16.6667f );

	TRACE( "d = %d\n", delay );
	delay	-= ( nRevision * 2 );	// an accidental error

	if(IsValidObj(pMover)&&pMover->m_pActMover&&pMover->GetWorld()&&
       pMover->GetWorld()->VecInWorld(v)&&WorldPositionV1::Finite(vd.x,vd.y,vd.z)&&
       _finite((double)f)&&WorldPositionV1::Finite(fAngleX,fAccPower,fTurnAngle)) {
		if( pMover->m_pActMover->IsFly() == FALSE )		return;
		if( dwStateFlag & OBJSTAF_FLY ) {
			if( delay >= MAX_CORR_SIZE_150 ) {
				pMover->ActionForceSet2( v, vd, f, fAngleX, fAccPower, fTurnAngle, dwState, dwStateFlag, dwMotion, nMotionEx, nLoop, dwMotionOption );
			}
			else {
				pMover->m_pActMover->DefaultSet();

				pMover->m_CorrAction.v	= v;
				pMover->m_CorrAction.vd		= vd;
				pMover->m_CorrAction.f	= f;
				pMover->m_CorrAction.dwState	= dwState;
				pMover->m_CorrAction.dwStateFlag	= dwStateFlag;
				pMover->m_CorrAction.dwMotion	= dwMotion;
				pMover->m_CorrAction.nMotionEx	= nMotionEx;
				pMover->m_CorrAction.nLoop	= nLoop;
				pMover->m_CorrAction.dwMotionOption	= dwMotionOption;
				pMover->m_CorrAction.fAngleX	= fAngleX;
				pMover->m_CorrAction.fAccPower	= fAccPower;
				pMover->m_CorrAction.fTurnAngle	= fTurnAngle;
				pMover->m_CorrAction.fBehavior	= TRUE;
				pMover->m_CorrAction.fValid	= TRUE;
				pMover->ClearDestAngle();

				int nRemnant	= (int)( MAX_CORR_SIZE_150 - delay );
				pMover->m_uRemnantCorrFrm	= nRemnant;
				pMover->SetDestPos( v );
			}
		}
		else 
		{
			if( pMover->IsActiveMover() )
				g_Neuz.m_camera.Lock();
			pMover->ActionForceSet2( v, vd, f, fAngleX, fAccPower, fTurnAngle, dwState, dwStateFlag, dwMotion, nMotionEx, nLoop, dwMotionOption );
		}
	}
}

void CDPClient::OnMoverAngle( OBJID objid, CAr & ar )
{
#ifdef __J0518
	D3DXVECTOR3 v, vd;
	float f, fAngleX, fAccPower, fTurnAngle;
	__int64 nTickCount;

#ifdef __J0520
	VECTOR v1 = {0}, v2 = {0};
	FVPACK fvp = {0};
	ar.Read( &v1, sizeof(VECTOR) );
	ar.Read( &v2, sizeof(VECTOR) );
	v.x		= (float)v1.x / 100.0f;	v.y		= (float)v1.y / 100.0f;		v.z		= (float)v1.z / 100.0f;
	vd.x	= (float)v2.x / 100.0f;	vd.y	= (float)v2.y / 100.0f;		vd.z	= (float)v2.z / 100.0f;
	ar.Read( &fvp, sizeof(FVPACK) );
	f	= (float)fvp.f;		fAngleX		= (float)fvp.fAngleX;	fAccPower	= (float)fvp.fAccPower / 100.0f;	fTurnAngle	= (float)fvp.fTurnAngle / 1000000.0f;
	ar >> nTickCount;
#else	// __J0520
	ar >> v >> vd >> f >> fAngleX >> fAccPower >> fTurnAngle;
	ar >> nTickCount;
#endif	// __J0520

	if(ar.IsOverrun()||!WorldPositionV1::Finite(vd.x,vd.y,vd.z)||
       !_finite((double)f)||!WorldPositionV1::Finite(fAngleX,fAccPower,fTurnAngle))return;
	CMover* pMover	= prj.GetMover( objid );
	if(IsValidObj(pMover)&&pMover->m_pActMover&&pMover->GetWorld()&&pMover->GetWorld()->VecInWorld(v))
	{
		if( pMover->m_pActMover->IsFly() == FALSE )		return;
		int delay	= (int)( (float)g_TickCount.GetOffset( nTickCount ) / 16.6667f );
		TRACE( "d = %d\n", delay );

//		if( delay >= MAX_CORR_SIZE_150 )
//		{
//			pMover->HalfForceSet( v, vd, f, fAngleX, fAccPower, fTurnAngle );
//		}
//		else
		{
			pMover->m_pActMover->DefaultSet();

			pMover->m_CorrAction.v	= v;
			pMover->m_CorrAction.vd		= vd;
			pMover->m_CorrAction.f	= f;
			pMover->m_CorrAction.fAngleX	= fAngleX;
			pMover->m_CorrAction.fAccPower	= fAccPower;
			pMover->m_CorrAction.fTurnAngle	= fTurnAngle;
			pMover->m_CorrAction.fBehavior	= FALSE;
			pMover->m_CorrAction.fValid	= TRUE;
			pMover->m_CorrAction.fHalf	= TRUE;

			pMover->ClearDestAngle();
			pMover->m_uRemnantCorrFrm	= MAX_CORR_SIZE_150;// - delay;
			pMover->SetDestPos( v );
		}
	}
#else	// __J0518
	float f, fAngleX;
	
	ar >> f >> fAngleX;
	
	if(ar.IsOverrun()||!_finite((double)f)||!_finite((double)fAngleX))return;
	CMover* pMover	= prj.GetMover( objid );
	
	
	if(IsValidObj(pMover)&&pMover->m_pActMover)
	{
		pMover->SetAngle( f );
		if( pMover->m_pActMover->IsFly() )		// 지상모드에선 XAngle를 바꾸면 안된다. 
			pMover->SetAngleX( fAngleX );
	}
#endif	// not __J0518
}


#ifdef __J0703
void CDPClient::OnMoverCorr( OBJID objid, CAr & ar )
{
//	TRACE( "OnMoverCorr()\n" );
	D3DXVECTOR3 v, vd;
	float f;
	DWORD dwState, dwStateFlag, dwMotion;
	int nMotionEx, nLoop;
	DWORD dwMotionOption;
	__int64 nTickCount;

#ifdef __J0520
	VECTOR v1 = {0}, v2 = {0};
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

	if( ar.IsOverrun() ) return;
	CMover* pMover	= prj.GetMover( objid );
	if(IsValidObj(pMover)&&pMover->m_pActMover&&pMover->GetWorld()&&
       pMover->GetWorld()->VecInWorld(v)&&WorldPositionV1::Finite(vd.x,vd.y,vd.z)&&
       _finite((double)f)) {
		if( pMover->m_pActMover->IsFly() )		return;
		//		pMover->ClearDest();
		pMover->ClearDestPos();
		pMover->ClearDestAngle();
		memset( &pMover->m_CorrAction, 0, sizeof(CORR_ACTION) );
		OBJID objidDest	= pMover->GetDestId();
		pMover->ActionForceSet( v, vd, f, dwState, dwStateFlag, dwMotion, nMotionEx, nLoop, dwMotionOption );
		pMover->SetDestObj( objidDest );
	}
}

void CDPClient::OnMoverCorr2( OBJID objid, CAr & ar )
{
//	TRACE( "OnMoverCorr2()\n" );
	D3DXVECTOR3 v, vd;
	float f, fAngleX, fAccPower, fTurnAngle;
	DWORD dwState, dwStateFlag, dwMotion;
	int nMotionEx, nLoop;
	DWORD dwMotionOption;
	__int64 nTickCount;

#ifdef __J0520
	VECTOR v1 = {0}, v2 = {0};
	FVPACK fvp = {0};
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

	if( ar.IsOverrun() ) return;
	CMover* pMover	= prj.GetMover( objid );
	if(IsValidObj(pMover)&&pMover->m_pActMover&&pMover->GetWorld()&&
       pMover->GetWorld()->VecInWorld(v)&&WorldPositionV1::Finite(vd.x,vd.y,vd.z)&&
       _finite((double)f)&&WorldPositionV1::Finite(fAngleX,fAccPower,fTurnAngle)) {
		if( pMover->m_pActMover->IsFly() == FALSE )		return;
		//		pMover->ClearDest();
		pMover->ClearDestPos();
		pMover->ClearDestAngle();
		memset( &pMover->m_CorrAction, 0, sizeof(CORR_ACTION) );
		pMover->ActionForceSet2( v, vd, f, fAngleX, fAccPower, fTurnAngle, dwState, dwStateFlag, dwMotion, nMotionEx, nLoop, dwMotionOption );
	}
}

#endif	// __J0703

#ifdef __J0309
void CDPClient::OnQueryGetDestObj( CAr & ar )
{
//	TRACE( "SNAPSHOTTYPE_QUERYGETDESTOBJ\n" );

	OBJID objid;
	ar >> objid;
    if(ar.IsOverrun())return;
	if( g_pPlayer && !g_pPlayer->IsEmptyDestObj() )
		SendGetDestObj( objid, g_pPlayer->GetDestId() );
}

void CDPClient::OnGetDestObj( OBJID objid, CAr & ar )
{
//	TRACE( "SNAPSHOTTYPE_GETDESTOBJ\n" );

	OBJID objidDest;
	FLOAT fRange = 0;
	ar >> objidDest;
#ifdef __XBOSS1
	ar >> fRange;
#endif
	
    if(ar.IsOverrun()||!WorldPositionV1::ValidRange(fRange))return;
	CMover* pMover	= prj.GetMover( objid );
    CCtrl* target=objidDest==NULL_ID?NULL:prj.GetCtrl(objidDest);
    if(IsValidObj(target)&&IsValidObj(pMover)&&target->GetWorld()!=pMover->GetWorld())return;
	if( IsValidObj( (CObj*)pMover ) )
		pMover->SetDestObj( objidDest, fRange );
}
#endif	// __J0309

void CDPClient::OnQueryGetPos( CAr & ar )
{
	OBJID objid;
	ar >> objid;
    if(ar.IsOverrun())return;

	if( NULL != g_pPlayer )
		SendGetPos( g_pPlayer->GetPos(), g_pPlayer->GetAngle(), objid );
}

void CDPClient::OnGetPos( OBJID objid, CAr & ar )
{
	D3DXVECTOR3 vPos;
	float fAngle;
	
	ar >> vPos >> fAngle;
    if(ar.IsOverrun()||!_finite((double)fAngle))return;
	CMover* pMover	= prj.GetMover( objid );
	if(IsValidObj(pMover)&&pMover->GetWorld()&&pMover->GetWorld()->VecInWorld(vPos))
	{
		pMover->SetPos( vPos );
        if(pMover->GetPos()!=vPos)return;
		pMover->SetAngle( fAngle );

		pMover->m_fWaitQueryGetPos	= FALSE;
		
		if( FALSE == pMover->IsEmptyDestPos() )
			pMover->SetDestPos( pMover->GetDestPos(), pMover->m_bForward, FALSE );
	}
}

#ifdef __NPP_050308 

// 현상범의 리스트를 요청하면 그 응답으로 
void CDPClient::OnWantedName( CAr & ar )		
{
	char szName[64];
	ar.ReadString( szName );

	if( szName[0] != '\0' )
	{
		SAFE_DELETE( g_WndMng.m_pReWanted );
		g_WndMng.m_pReWanted = new CWndReWanted;
		g_WndMng.m_pReWanted->SetWantedName( szName );
		g_WndMng.m_pReWanted->Initialize( &g_WndMng, APP_REWARD_INPUT );
	}
	else
	{
//		g_WndMng.OpenMessageBox( "PK를 당한적이 없거나, PK를 한 플레이어가 삭제되었습니다." );
		g_WndMng.OpenMessageBox( prj.GetText( TID_PK_REWARD_NO2 ) );
	}
}

// 현상범의 리스트를 요청하면 그 응답으로 
void CDPClient::OnWantedList( CAr & ar )		
{
	int nCount;						// 리스트의 갯수 
	long lTime;

	WANTED_ENTRY	entry;

	ar >> lTime;
	ar >> nCount;	
	
	ASSERT( g_WndMng.m_pWanted == NULL );
	g_WndMng.m_pWanted = new CWndWanted;

	CWndWanted* pWndWanted	= g_WndMng.m_pWanted;

	if( pWndWanted )
	{		
		pWndWanted->Init( (time_t)lTime );

		int i = 0;
for( i=0; i<nCount; i++ )
		{
			ar.ReadString( entry.szPlayer );
			ar >> entry.nGold;
			ar >> entry.nEnd;
			ar.ReadString( entry.szMsg );

			pWndWanted->InsertWanted( entry.szPlayer, entry.nGold, entry.nEnd, entry.szMsg );
		}
	}

	g_WndMng.m_pWanted->Initialize( &g_WndMng, APP_WANTED );				
}

#endif // __NPP_050308 







// Sender
#ifdef __MSVR
void CDPClient::SendJoin( BYTE nSlot, DWORD dwWorldID, CMover* pMover, CMessenger* pMessenger, u_long uIdofMulti )
#else	// __MSVR
void CDPClient::SendJoin( BYTE nSlot, DWORD dwWorldID, const D3DXVECTOR3 & vPos, u_long uKey, LPCTSTR lpszPlayer, u_long idParty )
#endif	// __MSVR
{
	ConnectLog( "WorldMng Open" );
	g_WorldMng.Open( g_Neuz.m_pd3dDevice, dwWorldID );
	g_WorldMng()->RestoreDeviceObjects( g_Neuz.m_pd3dDevice );
	g_WorldMng()->SetCamera( &g_Neuz.m_camera );
	g_Neuz.m_camera.Transform( D3DDEVICE, g_WorldMng.Get() );
	g_Neuz.m_camera.Reset();
	ConnectLog( "WorldMng Read" );
	g_WorldMng()->ReadWorld( pMover->GetPos() );

	ConnectLog( "Send Join" );
	
	BEFORESENDSOLE( ar, PACKETTYPE_JOIN, DPID_UNKNOWN );
	ar << dwWorldID;
	ar << pMover->GetPos();
	ar << pMover->m_idPlayer;
	ar << g_Neuz.m_dwAuthKey;
	ar << pMover->m_idparty;
#ifdef __NEWGUILD
	ar << pMover->m_idGuild;
#ifdef __GUILDWAR
	ar << pMover->m_idWar;
#endif	// __GUILDWAR
#endif	// __NEWGUILD
#ifdef __MSVR
	ar << uIdofMulti;
#endif	// __MSVR
	pMessenger->Serialize( ar );
	
	ar.WriteString( pMover->GetName() );
	ar.WriteString( g_Neuz.m_szAccount );
	ar.WriteString( g_Neuz.m_szPassword );
	ar << nSlot;

	SEND( ar, this, DPID_SERVERPLAYER );
}

#ifdef __VOICE_CONTROL_V1
void CDPClient::SendVoiceOptIn(BOOL enabled)
{
    if(!g_pPlayer) return;
    if(!enabled) {
        m_voiceRelay.Stop();
        ZeroMemory(m_voiceBindToken,sizeof(m_voiceBindToken));
        m_voiceBindAvailable=FALSE; m_voiceBindLifetimeMs=0;
    }
    BEFORESENDSOLE(ar,PACKETTYPE_VOICE_OPT_IN_V1,DPID_UNKNOWN);
    ar << static_cast<BYTE>(enabled ? 1 : 0);
    SEND(ar,this,DPID_SERVERPLAYER);
}
#endif
void CDPClient::SendMessengerTyping( LPCSTR target, BOOL active )
{
    if( !target || !target[0] || strlen(target) >= MAX_NAME ) return;
    BEFORESENDSOLE( ar, PACKETTYPE_MESSENGER_TYPING, DPID_UNKNOWN );
    ar.WriteString( target );
    ar << (BYTE)( active ? 1 : 0 );
    SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendChat( LPCSTR lpszChat )
{
	BEFORESENDSOLE( ar, PACKETTYPE_CHAT, DPID_UNKNOWN );
	ar.WriteString( lpszChat );
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendActMsg( CMover* pMover, DWORD dwMsg, int nParam1, int nParam2 )
{
	SendSnapshot( TRUE );

	BEFORESENDSOLE( ar, PACKETTYPE_ACTMSG, DPID_UNKNOWN );
	ar << dwMsg << nParam1 << nParam2;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendError( int nCode, int nData )
{
	BEFORESENDSOLE( ar, PACKETTYPE_ERRORCODE, DPID_UNKNOWN );
	ar << nCode << nData;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendShipActMsg( CShip *pShip, DWORD dwMsg, int nParam1, int nParam2 )
{
	OBJID	idShip = pShip->GetId();
	BEFORESENDSOLE( ar, PACKETTYPE_SHIP_ACTMSG, DPID_UNKNOWN );
	ar << dwMsg << nParam1 << nParam2 << idShip;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendDoEquip( CItemElem* pItemElem, int nPart, BOOL bResult )
{
#ifdef __S1201_NEW_SM_CODE
	// nPart 가 -1 이면 입히는 것임
	if( bResult && 
		( nPart == PARTS_LWEAPON || nPart == PARTS_RWEAPON || nPart == PARTS_UPPER_BODY ) )
	{
		CItemElem* pItemElemParts = g_pPlayer->m_Inventory.GetEquip( nPart );
		if( pItemElemParts && pItemElemParts->m_nResistSMItemId != 0 )
		{
			// 물어봐야 함
			SAFE_DELETE( g_WndMng.m_pRemoveElem );
			g_WndMng.m_pRemoveElem = new CWndRemoveElem;
			g_WndMng.m_pRemoveElem->Initialize( &g_WndMng, APP_REMOVE_ELEM );
			g_WndMng.m_pRemoveElem->OnSetItem( 2, 0, 0, nPart, pItemElem );
			return;
		}
		
	}
#endif // __S1201_NEW_SM_CODE

#ifdef __S0504_FLY
	if( g_pPlayer->IsUseItemReadyTime( pItemElem->GetProp(), pItemElem->m_dwObjId ) == FALSE )
		return;
#endif // __S0504_FLY

#ifdef __ACROBAT_0504
	if( pItemElem->GetProp()->dwParts == PARTS_RWEAPON )
	{
		CItemElem* pItemElemWepon = g_pPlayer->m_Inventory.GetEquip( PARTS_RWEAPON	);
		if( pItemElemWepon && pItemElemWepon->GetProp()->dwItemKind3 == IK3_BOW ) // 장착되어있는것이 활이면
		{
			if( pItemElem->GetProp()->dwItemKind3 != IK3_BOW )	// 장착되어있는것이 보우면 안벗겨두 됨
			{
				CItemElem* pItemElemBullet = g_pPlayer->m_Inventory.GetEquip( PARTS_BULLET );	
				if( pItemElemBullet && pItemElemBullet->GetProp()->dwItemKind3 == IK3_ARROW )
				{
					BEFORESENDSOLE( ar, PACKETTYPE_DOEQUIP, DPID_UNKNOWN );
					ar << pItemElemBullet->m_dwObjId;
#ifdef __XDUALEQUIP
					ar << PARTS_BULLET;
#endif
					SEND( ar, this, DPID_SERVERPLAYER );
				}			
			}
		}
	}
#endif // __ACROBAT_0504
	
	BEFORESENDSOLE( ar, PACKETTYPE_DOEQUIP, DPID_UNKNOWN );
	ar << pItemElem->m_dwObjId;
#ifdef __XDUALEQUIP
	ar << nPart;
#endif
	SEND( ar, this, DPID_SERVERPLAYER );
}
/*
void CDPClient::SendDoEquip( BYTE nId )
{
	BEFORESENDSOLE( ar, PACKETTYPE_DOEQUIP, DPID_UNKNOWN );
	ar << nId;
	SEND( ar, this, DPID_SERVERPLAYER );
}
*/
void CDPClient::SendMoveItem( BYTE nItemType, BYTE nSrcIndex, BYTE nDestIndex )
{
	BEFORESENDSOLE( ar, PACKETTYPE_MOVEITEM, DPID_UNKNOWN );
	ar << nItemType << nSrcIndex << nDestIndex;	// 3/12
	SEND( ar, this, DPID_SERVERPLAYER );
}
void CDPClient::SendMoveBankItem( BYTE nSrcIndex, BYTE nDestIndex )
{
	BEFORESENDSOLE( ar, PACKETTYPE_MOVEBANKITEM, DPID_UNKNOWN );
	ar << nSrcIndex << nDestIndex;	// 3/12
	SEND( ar, this, DPID_SERVERPLAYER );
}

#ifdef __ITEMNUM1025
void CDPClient::SendDropItem( DWORD dwItemType, DWORD dwItemId, short nITemNum, const D3DXVECTOR3 & vPos )
#else	// __ITEMNUM1025
void CDPClient::SendDropItem( DWORD dwItemType, DWORD dwItemId, BYTE nITemNum, const D3DXVECTOR3 & vPos )
#endif	// __ITEMNUM1025
{
/*
D3DXVECTOR3* D3DXVec3Normalize(
  D3DXVECTOR3* pOut,
  CONST D3DXVECTOR3* pV
); 
*/
//	D3DXVECTOR3 vOut, v	= vPos - vPlayerPos;	// 이것은 CWndWorld::OnDropIcon에서 미리 계산해서 오게 했기에 삭제.
//	D3DXVec3Normalize( &vOut, &v );
//	v	= vPlayerPos + vOut;
	if( g_WndMng.m_pWndDialog )
	{
		//g_WndMng.PutString( "대화중에는 아이템을 버릴수가 없어요", NULL, 0xffffff00 );
		g_WndMng.PutString( prj.GetText( TID_GAME_DIALOGNODROPITEM ), NULL, prj.GetTextColor( TID_GAME_DIALOGNODROPITEM ) );
		return;
	}

	BEFORESENDSOLE( ar, PACKETTYPE_DROPITEM, DPID_UNKNOWN );
	ar << dwItemType << dwItemId << nITemNum << vPos;		// 14/20
	SEND( ar, this, DPID_SERVERPLAYER );

	CWndWorld* pWndWorld	= (CWndWorld*)g_WndMng.GetWndBase( APP_WORLD );
	if( pWndWorld )
		pWndWorld->m_dwDropTime	= GetTickCount();
}

void CDPClient::SendDeleteUndroppableItem( DWORD dwObjId, DWORD dwItemId, DWORD dwCount )
{
	BEFORESENDSOLE( ar, PACKETTYPE_DELETE_UNDROPPABLE_ITEM, DPID_UNKNOWN );
	ar << dwObjId << dwItemId << dwCount;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendDropGold( DWORD dwGold, const D3DXVECTOR3 & vPlayerPos, const D3DXVECTOR3 & vPos )
{
	D3DXVECTOR3 vOut, v	= vPos - vPlayerPos;
	D3DXVec3Normalize( &vOut, &v );
	v	= vPlayerPos + vOut;

	BEFORESENDSOLE( ar, PACKETTYPE_DROPGOLD, DPID_UNKNOWN );
	ar << dwGold << v;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendTrade( CMover* pTrader )
{
	if( IsValidObj( pTrader )/**/ && pTrader->GetType() == OT_MOVER && ( (CMover*)pTrader )->IsPlayer() )
	{
		BEFORESENDSOLE( ar, PACKETTYPE_TRADE, DPID_UNKNOWN );
		ar << pTrader->GetId();
		SEND( ar, this, DPID_SERVERPLAYER );
	}
}

void CDPClient::SendConfirmTrade( CMover* pTrader )
{
	if( IsValidObj( pTrader )/**/ && pTrader->GetType() == OT_MOVER && ( (CMover*)pTrader )->IsPlayer() )
	{
		BEFORESENDSOLE( ar, PACKETTYPE_CONFIRMTRADE, DPID_UNKNOWN );
		ar << pTrader->GetId();
		SEND( ar, this, DPID_SERVERPLAYER );
	}
}

void CDPClient::SendConfirmTradeCancel( OBJID objid )
{
	BEFORESENDSOLE( ar, PACKETTYPE_CONFIRMTRADECANCEL, DPID_UNKNOWN );
	ar << objid;
	SEND( ar, this, DPID_SERVERPLAYER );
}

#ifdef __ITEMNUM1025
void CDPClient::SendTradePut( BYTE i, BYTE nItemType, BYTE nId, short ItemNum )
#else	// __ITEMNUM1025
void CDPClient::SendTradePut( BYTE i, BYTE nItemType, BYTE nId, BYTE ItemNum )
#endif	// __ITEMNUM1025
{
	BEFORESENDSOLE( ar, PACKETTYPE_TRADEPUT, DPID_UNKNOWN );
	ar << i << nItemType << nId << ItemNum;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendTradePull( int i )
{
	BEFORESENDSOLE( ar, PACKETTYPE_TRADEPULL, DPID_UNKNOWN );
	ar << (BYTE)i;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendTradePutGold( DWORD dwGold )
{
	BEFORESENDSOLE( ar, PACKETTYPE_TRADEPUTGOLD, DPID_UNKNOWN );
	ar << dwGold;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendTradeCancel( int nMode )
{
	BEFORESENDSOLE( ar, PACKETTYPE_TRADECANCEL, DPID_UNKNOWN );
	ar << nMode;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendTradeConfirm()
{
	BEFORESENDSOLE( ar, PACKETTYPE_TRADECONFIRM, DPID_UNKNOWN );
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendMessageNote( u_long uidTo, LPSTR strMessage )
{
	BEFORESENDSOLE( ar, PACKETTYPE_SENDTAG, DPID_UNKNOWN );
	ar << uidTo;
	ar.WriteString( strMessage );
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendPartySkillUse( int nSkill )
{
	BEFORESENDSOLE( ar, PACKETTYPE_PARTYSKILLUSE, DPID_UNKNOWN );
	ar << g_pPlayer->m_idPlayer << nSkill;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendChangeShareItem( int nItemMode )
{
	BEFORESENDSOLE( ar, PACKETTYPE_PARTYCHANGEITEMMODE, DPID_UNKNOWN );
	ar << g_pPlayer->m_idPlayer << nItemMode;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendChangeShareExp( int nExpMode )
{
	BEFORESENDSOLE( ar, PACKETTYPE_PARTYCHANGEEXPMODE, DPID_UNKNOWN );
	ar << g_pPlayer->m_idPlayer << nExpMode;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendPartyMemberRequest( CMover* pLeader, u_long uMemberId, BOOL bTroup )
{
	BEFORESENDSOLE( ar, PACKETTYPE_MEMBERREQUEST, DPID_UNKNOWN );
	ar << pLeader->m_idPlayer << uMemberId << (BOOL)FALSE;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendPartyMemberCancle( u_long uLeader, u_long uMember, int nMode )
{
	BEFORESENDSOLE( ar, PACKETTYPE_MEMBERREQUESTCANCLE, DPID_UNKNOWN );
	ar << uLeader << uMember << nMode;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendAddPartyMemberSkill( u_long uLeader, LONG nLLevel, LONG nLJob, DWORD dwLSex, u_long uMember, LONG nMLevel, LONG nMJob, DWORD dwMSex )
{
	BEFORESENDSOLE( ar, PACKETTYPE_ADDPARTYMEMBERSKILL, DPID_UNKNOWN );
	ar << uLeader << nLLevel << nLJob << dwLSex;
	ar << uMember << nMLevel << nMJob << dwMSex;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendAddPartyMember( u_long uLeader, LONG nLLevel, LONG nLJob, DWORD dwLSex, u_long uMember, LONG nMLevel, LONG nMJob, DWORD dwMSex )
{
	BEFORESENDSOLE( ar, PACKETTYPE_ADDPARTYMEMBER, DPID_UNKNOWN );
	ar << uLeader << nLLevel << nLJob << dwLSex;
	ar << uMember << nMLevel << nMJob << dwMSex;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendRemovePartyMember( u_long LeaderId, u_long MemberId )
{
	BEFORESENDSOLE( ar, PACKETTYPE_REMOVEPARTYMEMBER, DPID_UNKNOWN );
	ar << LeaderId << MemberId;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendChangeTroup( BOOL bSendName, const char * szPartyName )
{
	BEFORESENDSOLE( ar, PACKETTYPE_CHANGETROUP, DPID_UNKNOWN );
	ar << g_pPlayer->m_idPlayer;
	ar << bSendName;
	if( bSendName )
	{
		ar.WriteString( szPartyName );
	}
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendChangePartyName( const char * szPartyName )
{
	BEFORESENDSOLE( ar, PACKETTYPE_CHANPARTYNAME, DPID_UNKNOWN );
	ar << g_pPlayer->m_idPlayer;
	ar.WriteString( szPartyName );
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendPartyChangeLeader( u_long uLeaderId, u_long uChangerLeaderid )
{
	BEFORESENDSOLE( ar, PACKETTYPE_PARTYCHANGELEADER, DPID_UNKNOWN );
	ar << uLeaderId;
	ar << uChangerLeaderid;
	SEND( ar, this, DPID_SERVERPLAYER );
}

// pSrc : 듀얼 신청자
// pDst : 듀얼 타겟
void CDPClient::SendDuelRequest( CMover* pSrc, CMover* pDst )
{
	BEFORESENDSOLE( ar, PACKETTYPE_DUELREQUEST, DPID_UNKNOWN );
	ar << pSrc->m_idPlayer << pDst->m_idPlayer;
	SEND( ar, this, DPID_SERVERPLAYER );
}

// 듀얼시작을 알림
void CDPClient::SendDuelYes( CMover* pSrc, CMover* pDst )
{
	BEFORESENDSOLE( ar, PACKETTYPE_DUELYES, DPID_UNKNOWN );
	ar << pSrc->m_idPlayer << pDst->m_idPlayer;
	SEND( ar, this, DPID_SERVERPLAYER );
}

// 신청자에게 듀얼신청을 거부한다는걸 알림.
void CDPClient::SendDuelNo( CMover* pSrc )
{
	BEFORESENDSOLE( ar, PACKETTYPE_DUELNO, DPID_UNKNOWN );
	ar << pSrc->m_idPlayer;
	SEND( ar, this, DPID_SERVERPLAYER );
}

/// 파티 듀얼.
// pSrc : 듀얼 신청자
// pDst : 듀얼 타겟
void CDPClient::SendDuelPartyRequest( CMover* pSrc, CMover* pDst )
{
	BEFORESENDSOLE( ar, PACKETTYPE_DUELPARTYREQUEST, DPID_UNKNOWN );
	ar << pSrc->m_idPlayer << pDst->m_idPlayer;
	SEND( ar, this, DPID_SERVERPLAYER );
}

// 듀얼시작을 알림
void CDPClient::SendDuelPartyYes( CMover* pSrc, CMover* pDst )
{
	BEFORESENDSOLE( ar, PACKETTYPE_DUELPARTYYES, DPID_UNKNOWN );
	ar << pSrc->m_idPlayer << pDst->m_idPlayer;
	SEND( ar, this, DPID_SERVERPLAYER );
}

// 신청자에게 듀얼신청을 거부한다는걸 알림.
void CDPClient::SendDuelPartyNo( CMover* pSrc )
{
	BEFORESENDSOLE( ar, PACKETTYPE_DUELPARTYNO, DPID_UNKNOWN );
	ar << pSrc->m_idPlayer;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendMoverFocus( u_long uidPlayer )
{
	BEFORESENDSOLE( ar, PACKETTYPE_MOVERFOCOUS, DPID_UNKNOWN );
	ar << uidPlayer;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendScriptDialogReq( OBJID objid, LPCTSTR lpKey, int nGlobal1, int nGlobal2, int nGlobal3, int nGlobal4 )
{
	BEFORESENDSOLE( ar, PACKETTYPE_SCRIPTDLG, DPID_UNKNOWN );
	ar << objid;
	ar.WriteString( ( lpKey ? lpKey : _T( "" ) ) );
	ar << nGlobal1 << nGlobal2 << nGlobal3 << nGlobal4;
	SEND( ar, this, DPID_SERVERPLAYER );
}
void CDPClient::SendOpenShopWnd( OBJID objid )
{
	BEFORESENDSOLE( ar, PACKETTYPE_OPENSHOPWND, DPID_UNKNOWN );
	ar << objid;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendCloseShopWnd( void )
{
	ASSERT( g_pPlayer );
	g_pPlayer->m_pVendor	= NULL;
	SendHdr( PACKETTYPE_CLOSESHOPWND );
}
void CDPClient::SendOpenBnakWnd( void )
{
	BEFORESENDSOLE( ar, PACKETTYPE_OPENBANKWND, DPID_UNKNOWN );
	SEND( ar, this, DPID_SERVERPLAYER );
}
#ifdef __NEWGUILD
void CDPClient::SendOpenGuildBankWnd()
{
	BEFORESENDSOLE( ar, PACKETTYPE_GUILD_BANK_WND, DPID_UNKNOWN );
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendCloseGuildBankWnd()
{
	BEFORESENDSOLE( ar, PACKETTYPE_GUILD_BANK_WND_CLOSE, DPID_UNKNOWN );
	SEND( ar, this, DPID_SERVERPLAYER );
}
#endif

void CDPClient::SendChangeBankPass( const char *szLastPass, const char *szNewPass )
{
	BEFORESENDSOLE( ar, PACKETTYPE_CHANGEBANKPASS, DPID_UNKNOWN );
	ar.WriteString( szLastPass );
	ar.WriteString( szNewPass );
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendConfirmBank( const char *szPass )
{
	BEFORESENDSOLE( ar, PACKETTYPE_CONFIRMBANK, DPID_UNKNOWN );
	ar.WriteString( szPass );
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendCloseBankWnd( void )
{
	BEFORESENDSOLE( ar, PACKETTYPE_CLOSEBANKWND, DPID_UNKNOWN );
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendDoUseSkillPoint( SKILL aJobSkill[], LPSKILL pSkillBonus, int nActiveCount )
{
	BEFORESENDSOLE( ar, PACKETTYPE_DOUSESKILLPOINT, DPID_UNKNOWN );

	int i = 0;
for( i = MAX_JOB_SKILL; i < MAX_SKILL_JOB; i++ ) 
	{
		LPSKILL lpSkill;
		lpSkill = &aJobSkill[ i ];

		ItemProp*     pSkillProp;

		if( lpSkill->dwSkill != NULL_ID )
			pSkillProp    = prj.GetSkillProp( lpSkill->dwSkill );
		
		
		ar << lpSkill->dwSkill << lpSkill->dwLevel;
	}

	SKILL SkillBonus;
	memset( &SkillBonus, 0, sizeof(SKILL) );

	if( pSkillBonus == NULL )
	{
		SkillBonus.dwSkill = -1;
	}
	else
	{
		SkillBonus = *pSkillBonus;
	}
		
	ar << SkillBonus.dwSkill << SkillBonus.dwExp << SkillBonus.dwLevel << nActiveCount;
	
	SEND( ar, this, DPID_SERVERPLAYER );
}

#ifdef __S0504_FLY
void CDPClient::SendStateModeCancel( DWORD dwStateMode, BYTE nFlag )
{
	BEFORESENDSOLE( ar, PACKETTYPE_STATEMODE, DPID_UNKNOWN );
	ar << dwStateMode;
	ar << nFlag;
	SEND( ar, this, DPID_SERVERPLAYER );
}
#endif // __S0504_FLY

#ifdef __SSVRBANK
#ifdef __ITEMNUM1025
void CDPClient::SendPutItemBank( BYTE nSlot, BYTE nId, short ItemNum )
#else	// __ITEMNUM1025
void CDPClient::SendPutItemBank( BYTE nSlot, BYTE nId, BYTE ItemNum )
#endif	// __ITEMNUM1025
{
    if(!g_pPlayer||nSlot>=3||!g_pPlayer->m_idPlayerBank[nSlot])
    {g_WndMng.PutString("Bank transfer requires an existing character.",NULL,0xffffff00);return;}
	BEFORESENDSOLE( ar, PACKETTYPE_PUTITEMBACK, DPID_UNKNOWN );
	ar << nSlot << nId << ItemNum;
	SEND( ar, this, DPID_SERVERPLAYER );
}

#ifdef __ITEMNUM1025
void CDPClient::SendPutItemBankToBank( BYTE nPutSlot, BYTE nSlot, BYTE nId, short ItemNum )
#else	// __ITEMNUM1025
void CDPClient::SendPutItemBankToBank( BYTE nPutSlot, BYTE nSlot, BYTE nId, BYTE ItemNum )
#endif	// __ITEMNUM1025
{
    if(!g_pPlayer||nSlot>=3||!g_pPlayer->m_idPlayerBank[nSlot]||nPutSlot>=3||nPutSlot==nSlot||!g_pPlayer->m_idPlayerBank[nPutSlot])
    {g_WndMng.PutString("Bank transfer requires an existing character.",NULL,0xffffff00);return;}
	BEFORESENDSOLE( ar, PACKETTYPE_PUTBACKTOBANK, DPID_UNKNOWN );
	BYTE nFlag = 1;
	ar << nFlag<< nPutSlot << nSlot << nId << ItemNum;
	SEND( ar, this, DPID_SERVERPLAYER );
}
void CDPClient::SendPutGoldBankToBank( BYTE nPutSlot, BYTE nSlot, DWORD dwGold )
{
    if(!g_pPlayer||nSlot>=3||!g_pPlayer->m_idPlayerBank[nSlot]||nPutSlot>=3||nPutSlot==nSlot||!g_pPlayer->m_idPlayerBank[nPutSlot])
    {g_WndMng.PutString("Bank transfer requires an existing character.",NULL,0xffffff00);return;}
	BEFORESENDSOLE( ar, PACKETTYPE_PUTBACKTOBANK, DPID_UNKNOWN );
	BYTE nFlag = 0;
	ar << nFlag << nPutSlot << nSlot << dwGold;
	SEND( ar, this, DPID_SERVERPLAYER );	
}
#else // __SSVRBANK
#ifdef __ITEMNUM1025
void CDPClient::SendPutItemBank( BYTE nId, short ItemNum )
#else	// __ITEMNUM1025
void CDPClient::SendPutItemBank( BYTE nId, BYTE ItemNum )
#endif	// __ITEMNUM1025
{
	BEFORESENDSOLE( ar, PACKETTYPE_PUTITEMBACK, DPID_UNKNOWN );
	ar << nId << ItemNum;
	SEND( ar, this, DPID_SERVERPLAYER );
}
#endif // __SSVRBANK
#ifdef __NEWGUILD
//#ifdef __ITEMNUM1025
//void CDPClient::SendPutItemGuildBank( BYTE nId, short ItemNum, BYTE p_Mode )
//#else	// __ITEMNUM1025
void CDPClient::SendPutItemGuildBank( BYTE nId, DWORD ItemNum, BYTE p_Mode )
//#endif	// __ITEMNUM1025
{
	BEFORESENDSOLE( ar, PACKETTYPE_PUTITEMGUILDBANK, DPID_UNKNOWN );
	ar << nId << ItemNum << p_Mode;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendGetItemGuildBank( BYTE nId, DWORD ItemNum, BYTE p_Mode )
{
	BEFORESENDSOLE( ar, PACKETTYPE_GETITEMGUILDBANK, DPID_UNKNOWN );
	ar << nId << ItemNum << p_Mode;
	SEND( ar, this, DPID_SERVERPLAYER );
}

#endif


#ifdef __SSVRBANK
void CDPClient::SendPutGoldBank( BYTE nSlot, DWORD dwGold )
{
    if(!g_pPlayer||nSlot>=3||!g_pPlayer->m_idPlayerBank[nSlot])
    {g_WndMng.PutString("Bank transfer requires an existing character.",NULL,0xffffff00);return;}
	BEFORESENDSOLE( ar, PACKETTYPE_PUTGOLDBACK, DPID_UNKNOWN );
	ar << nSlot << dwGold;
	SEND( ar, this, DPID_SERVERPLAYER );	
}

#ifdef __ITEMNUM1025
void CDPClient::SendGetItemBank( BYTE nSlot, BYTE nId, short ItemNum )
#else	// __ITEMNUM1025
void CDPClient::SendGetItemBank( BYTE nSlot, BYTE nId, BYTE ItemNum )
#endif	// __ITEMNUM1025
{
    if(!g_pPlayer||nSlot>=3||!g_pPlayer->m_idPlayerBank[nSlot])
    {g_WndMng.PutString("Bank transfer requires an existing character.",NULL,0xffffff00);return;}
	BEFORESENDSOLE( ar, PACKETTYPE_GETITEMBACK, DPID_UNKNOWN );
	ar << nSlot << nId << ItemNum;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendGetGoldBank( BYTE nSlot, DWORD dwGold )
{
    if(!g_pPlayer||nSlot>=3||!g_pPlayer->m_idPlayerBank[nSlot])
    {g_WndMng.PutString("Bank transfer requires an existing character.",NULL,0xffffff00);return;}
	BEFORESENDSOLE( ar, PACKETTYPE_GETGOLDBACK, DPID_UNKNOWN );
	ar << nSlot << dwGold;
	SEND( ar, this, DPID_SERVERPLAYER );	
}

#else // __SSVRBANK
void CDPClient::SendPutGoldBank( DWORD dwGold )
{
	BEFORESENDSOLE( ar, PACKETTYPE_PUTGOLDBACK, DPID_UNKNOWN );
	ar << dwGold;
	SEND( ar, this, DPID_SERVERPLAYER );	
}

#ifdef __ITEMNUM1025
void CDPClient::SendGetItemBank( BYTE nId, short ItemNum )
#else	// __ITEMNUM1025
void CDPClient::SendGetItemBank( BYTE nId, BYTE ItemNum )
#endif	// __ITEMNUM1025
{
	BEFORESENDSOLE( ar, PACKETTYPE_GETITEMBACK, DPID_UNKNOWN );
	ar << nId << ItemNum;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendGetGoldBank( DWORD dwGold )
{
	BEFORESENDSOLE( ar, PACKETTYPE_GETGOLDBACK, DPID_UNKNOWN );
	ar << dwGold;
	SEND( ar, this, DPID_SERVERPLAYER );	
}

#endif // __SSVRBANK

#ifdef __ITEMNUM1025
void CDPClient::SendBuyItem( CHAR cTab, BYTE nId, short nNum, DWORD dwItemId )
#else	// __ITEMNUM1025
void CDPClient::SendBuyItem( CHAR cTab, BYTE nId, BYTE nNum, DWORD dwItemId )
#endif	// __ITEMNUM1025
{
	BEFORESENDSOLE( ar, PACKETTYPE_BUYITEM, DPID_UNKNOWN );
	ar << cTab << nId << nNum << dwItemId;
	SEND( ar, this, DPID_SERVERPLAYER );
}

#ifdef __ITEMNUM1025
void CDPClient::SendSellItem( BYTE nId, short nNum )
#else	// __ITEMNUM1025
void CDPClient::SendSellItem( BYTE nId, BYTE nNum )
#endif	// __ITEMNUM1025
{
	BEFORESENDSOLE( ar, PACKETTYPE_SELLITEM, DPID_UNKNOWN );
	ar << nId << nNum;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendMeleeAttack( OBJMSG dwAtkMsg, OBJID objid, int nParam2, int nParam3 )
{
	BEFORESENDSOLE( ar, PACKETTYPE_MELEE_ATTACK, DPID_UNKNOWN );
	ar << dwAtkMsg << objid << nParam2 << nParam3/* f */;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendMeleeAttack2( OBJMSG dwAtkMsg, OBJID objid, int nParam2, int nParam3 )
{
	BEFORESENDSOLE( ar, PACKETTYPE_MELEE_ATTACK2, DPID_UNKNOWN );
	ar << dwAtkMsg << objid << nParam2 << nParam3/* f */;
	SEND( ar, this, DPID_SERVERPLAYER );
}


void CDPClient::SendMagicAttack( OBJMSG dwAtkMsg, OBJID objid, int nParam2, int nParam3, int nMagicPower, int idSfxHit )
{
	BEFORESENDSOLE( ar, PACKETTYPE_MAGIC_ATTACK, DPID_UNKNOWN );
	ar << dwAtkMsg << objid << nParam2 << nParam3 << nMagicPower << idSfxHit;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendRangeAttack( OBJMSG dwAtkMsg, OBJID objid, DWORD dwItemID, int idSfxHit )
{
	BEFORESENDSOLE( ar, PACKETTYPE_RANGE_ATTACK, DPID_UNKNOWN );
	ar << dwAtkMsg << objid << dwItemID << idSfxHit;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendUseSkill( WORD wType, WORD wId, OBJID objid, int nUseSkill )
{
	BEFORESENDSOLE( ar, PACKETTYPE_USESKILL, DPID_UNKNOWN );
	ar << wType << wId << objid << nUseSkill;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendTeleSkill( OBJID objid, D3DXVECTOR3 vPos )
{
	BEFORESENDSOLE( ar, PACKETTYPE_TELESKILL, DPID_UNKNOWN );
	ar << vPos;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendSfxID( OBJID idTarget, int idSfxHit, DWORD dwType, DWORD dwSkill, int nMaxDmgCnt )
{
	if( nMaxDmgCnt <= 0 )
		nMaxDmgCnt = 1;
	BEFORESENDSOLE( ar, PACKETTYPE_SFX_ID, DPID_UNKNOWN );
	ar << idTarget << idSfxHit << dwType << dwSkill << nMaxDmgCnt;
	SEND( ar, this, DPID_SERVERPLAYER );
}

// idTaget에게 g_pPlayer가 타겟을 잡았다는것을 알림.
void CDPClient::SendSetTarget( OBJID idTarget, BYTE bClear )
{
	BEFORESENDSOLE( ar, PACKETTYPE_SETTARGET, DPID_UNKNOWN );
	ar << idTarget << bClear;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendIncStatLevel( CHAR chID )
{
	BEFORESENDSOLE( ar, PACKETTYPE_INC_STAT_LEVEL, DPID_UNKNOWN );
	ar << chID;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendIncJobLevel( CHAR chID )
{
	BEFORESENDSOLE( ar, PACKETTYPE_INC_JOB_LEVEL, DPID_UNKNOWN );
	ar << chID;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendExp( EXPINTEGER nExp )
{
	BEFORESENDSOLE( ar, PACKETTYPE_SEND_TO_SERVER_EXP, DPID_UNKNOWN );
	ar << nExp;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendChangeJob( int nJob, BOOL bGama )
{
	BEFORESENDSOLE( ar, PACKETTYPE_SEND_TO_SERVER_CHANGEJOB, DPID_UNKNOWN );
	ar << nJob;
#ifdef __S050524_SM_ITEM
	ar << bGama;
#endif // __S050524_SM_ITEM
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendCorrReq( CObj *pObj )
{
	CMover *pMover = NULL;
	if( pObj )
	{
		if( pObj->GetType() == OT_MOVER )
			pMover = (CMover *)pObj;	// 선택한 오브젝트를 요청한다.
		else
			return;
	} else
	{
		pMover = g_pPlayer;				// 선택되어 있지 않다면 플레이어를 요청한다.
	}

	BEFORESENDSOLE( ar, PACKETTYPE_CORR_REQ, DPID_UNKNOWN );
	ar << pMover->GetId();
	SEND( ar, this, DPID_SERVERPLAYER );
	
//	SendHdr( PACKETTYPE_CORR_REQ );
}

void CDPClient::SendCorrReq( OBJID idObj )
{
	BEFORESENDSOLE( ar, PACKETTYPE_CORR_REQ, DPID_UNKNOWN );
	ar << idObj;
	SEND( ar, this, DPID_SERVERPLAYER );
}


#ifdef __J0324
void CDPClient::OnMotion( OBJID objid, CAr & ar )
{
	DWORD dwMsg;
	ar >> dwMsg;
	CMover* pMover	= prj.GetMover( objid );
	if( IsValidObj( pMover ) )
	{
		pMover->m_dwReqFlag		&= ~REQ_MOTION;
		if( (OBJMSG)dwMsg != OBJMSG_NONE )
		{
			pMover->ClearDest();
			pMover->ClearDestAngle();
			memset( &pMover->m_CorrAction, 0, sizeof(CORR_ACTION) );

			if( pMover->IsActiveMover() )
				if( g_WndMng.m_pWndWorld )
					g_WndMng.m_pWndWorld->SetNextSkill( NEXTSKILL_NONE );
//
			pMover->SendActMsg( (OBJMSG)dwMsg, 0, 0, 1 );
		}
	}
}
#endif	// __J0324

void CDPClient::OnCorrReq( OBJID objid, CAr & ar )
{
//	OBJID idObj;
	D3DXVECTOR3 vPos;
	OBJID idAttacker;
	ar >> vPos >> idAttacker;
    if(ar.IsOverrun())return;
	
	CMover *pMover = prj.GetMover( objid );
	if(IsValidObj(pMover)&&pMover->GetWorld()&&pMover->GetWorld()->VecInWorld(vPos)) 
	{
		pMover->SetPos( vPos );
        if(pMover->GetPos()!=vPos)return;
		pMover->m_idAttacker = idAttacker;
	}
}

void CDPClient::SendScriptRemoveAllItem( DWORD dwItemId )
{
	BEFORESENDSOLE( ar, PACKETTYPE_SCRIPT_REMOVE_ALL_ITEM, DPID_UNKNOWN );
	ar << dwItemId;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendScriptEquipItem( DWORD dwItemId, int nOption )
{
	BEFORESENDSOLE( ar, PACKETTYPE_SCRIPT_EQUIP_ITEM, DPID_UNKNOWN );
	ar << dwItemId << nOption;
	SEND( ar, this, DPID_SERVERPLAYER );
}

//{{AFX
void CDPClient::SendScriptCreateItem( BYTE nItemType, DWORD dwItemId, short nNum, int nOption )
{
	BEFORESENDSOLE( ar, PACKETTYPE_SCRIPT_CREATE_ITEM, DPID_UNKNOWN );
	ar << nItemType << dwItemId << nNum << nOption;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendScriptAddGold( int nGold )
{
	BEFORESENDSOLE( ar, PACKETTYPE_SCRIPT_ADD_GOLD, DPID_UNKNOWN );
	ar << nGold;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendScriptRemoveQuest( int nQuestId )
{
	BEFORESENDSOLE( ar, PACKETTYPE_SCRIPT_REMOVE_QUEST, DPID_UNKNOWN );
	ar << nQuestId;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendSetQuest( int nQuestIdx, int nState )
{
	BEFORESENDSOLE( ar, PACKETTYPE_SETQUEST, DPID_UNKNOWN );
	ar << nQuestIdx << nState;
	SEND( ar, this, DPID_SERVERPLAYER );
}
void CDPClient::SendScriptAddExp( int nExp )
{
	BEFORESENDSOLE( ar, PACKETTYPE_SCRIPT_ADD_EXP, DPID_UNKNOWN );
	ar << nExp;
	SEND( ar, this, DPID_SERVERPLAYER );
}

#ifdef __J0103
void CDPClient::SendScriptRemoveGold( int nGold )
{
	BEFORESENDSOLE( ar, PACKETTYPE_SCRIPT_REMOVE_GOLD, DPID_UNKNOWN );
	ar << nGold;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendScriptTransPxp( int nRate )
{
	BEFORESENDSOLE( ar, PACKETTYPE_SCRIPT_TRANS_PXP, DPID_UNKNOWN );
	ar << nRate;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendScriptTransPenya( int nGold )
{
	BEFORESENDSOLE( ar, PACKETTYPE_SCRIPT_TRANS_PENYA, DPID_UNKNOWN );
	ar << nGold;
	SEND( ar, this, DPID_SERVERPLAYER );
}
#endif	// __J0103
//}}AFX

void CDPClient::SendPlayerMoved( void )
{
	CMover* pPlayer	= CMover::GetActiveMover();
	if( pPlayer ) {
		D3DXVECTOR3 v, vd;
		float f;
		pPlayer->m_pActMover->PresupposePos( &v, &vd, &f, MAX_CORR_SIZE_45 );

		DWORD dwMotion	= pPlayer->m_dwMotion;
//		if( pPlayer->m_pActMover->IsStateFlag( OBJSTAF_COMBAT ) ) {
//			ItemProp* pItemProp	= pPlayer->GetActiveHandItemProp();
//			switch( pItemProp->dwItemKind3 )
//			{
//				case IK3_SWD:	dwMotion	-= 100;	break;
//				case IK3_WAND:	dwMotion	-= 100;	break;
//				default:	dwMotion	-= 100;	break;
//			}
//		}

		BEFORESENDSOLE( ar, PACKETTYPE_PLAYERMOVED, DPID_UNKNOWN );

#ifdef __J0520
		// 46
		VECTOR v1 = {0}, v2 = {0};
		v1.x	= v.x * 100;	v1.y	= v.y * 100;	v1.z	= v.z * 100;
		v2.x	= vd.x * 100;	v2.y	= vd.y * 100;	v2.z	= vd.z * 100;
		ar.Write( &v1, sizeof(VECTOR) );	// 8
		ar.Write( &v2, sizeof(VECTOR) );	// 8
		short nf	= (short)f;
		ar << nf;	// 2
		ar << pPlayer->m_pActMover->GetState() << pPlayer->m_pActMover->GetStateFlag();	// 8
		ar << (short)dwMotion << (short)pPlayer->m_pActMover->m_nMotionEx;	// 4
		ar << pPlayer->m_pModel->m_nLoop << pPlayer->m_dwMotionOption; //(BOOL)0		// 8
		ar << g_TickCount.GetTickCount();	// 8
#else	// __J0520
		// 60
		ar << v << vd << f;		// 28
		ar << pPlayer->m_pActMover->GetState() << pPlayer->m_pActMover->GetStateFlag();		// 8
		ar << dwMotion << pPlayer->m_pActMover->m_nMotionEx;	// 8
		ar << pPlayer->m_pModel->m_nLoop << pPlayer->m_dwMotionOption; //(BOOL)0	// 8
		ar << g_TickCount.GetTickCount();	// 8
#endif	// __J0520

#ifdef __BUGFIX_BOT0415
		D3DXVECTOR3 vOut	= pPlayer->GetPos() - v;
		FLOAT d		= D3DXVec3LengthSq( &vOut );
		ar << d;
#endif	// __BUGFIX_BOT0415

		SEND( ar, this, DPID_SERVERPLAYER );
	}
}

void CDPClient::SendPlayerBehavior( void )
{
	CMover* pPlayer	= CMover::GetActiveMover();
	if( pPlayer ) {
		D3DXVECTOR3 vd, v	= pPlayer->GetPos();
		vd	= pPlayer->m_pActMover->m_vDelta;
		float f	= pPlayer->GetAngle();

		DWORD dwMotion	= pPlayer->m_dwMotion;
//		if( pPlayer->m_pActMover->IsStateFlag( OBJSTAF_COMBAT ) ) {
//			ItemProp* pItemProp	= pPlayer->GetActiveHandItemProp();
//			switch( pItemProp->dwItemKind3 )
//			{
//				case IK3_SWD:	dwMotion	-= 100;	break;
//				case IK3_WAND:	dwMotion	-= 100;	break;
//				default:	dwMotion	-= 100;	break;
//			}
//		}

		BEFORESENDSOLE( ar, PACKETTYPE_PLAYERBEHAVIOR, DPID_UNKNOWN );

#ifdef __J0520
		VECTOR v1 = {0}, v2 = {0};
		v1.x	= v.x * 100;	v1.y	= v.y * 100;	v1.z	= v.z * 100;
		v2.x	= vd.x * 100;	v2.y	= vd.y * 100;	v2.z	= vd.z * 100;
		ar.Write( &v1, sizeof(VECTOR) );
		ar.Write( &v2, sizeof(VECTOR) );
		short nf	= (short)f;
		ar << nf;
		ar << pPlayer->m_pActMover->GetState() << pPlayer->m_pActMover->GetStateFlag();
		ar << (short)dwMotion << (short)pPlayer->m_pActMover->m_nMotionEx;
		ar << pPlayer->m_pModel->m_nLoop << pPlayer->m_dwMotionOption; //(BOOL)0
		ar << g_TickCount.GetTickCount();
#else	// __J0520
		ar << v << vd << f;
		ar << pPlayer->m_pActMover->GetState() << pPlayer->m_pActMover->GetStateFlag();
		ar << dwMotion << pPlayer->m_pActMover->m_nMotionEx;
		ar << pPlayer->m_pModel->m_nLoop << pPlayer->m_dwMotionOption;	//(BOOL)0
		ar << g_TickCount.GetTickCount();
#endif	// __J0520

		SEND( ar, this, DPID_SERVERPLAYER );
	}
}

void CDPClient::SendPlayerMoved2( BYTE nFrame )
{
#ifdef __J0518
	PostPlayerAngle( FALSE );	//
#endif	// __J0518

//	static int i = 0;
//	TRACE( "SendPlayerMoved2, %d\n", ++i );
	CMover* pPlayer	= CMover::GetActiveMover();
	if( pPlayer ) {
		D3DXVECTOR3 v, vd;
		float f, fAngleX, fAccPower;
		pPlayer->m_pActMover->PresupposePos2( &v, &vd, &f, &fAngleX, &fAccPower, nFrame );

		DWORD dwMotion	= pPlayer->m_dwMotion;
//		if( pPlayer->m_pActMover->IsStateFlag( OBJSTAF_COMBAT ) ) {
//			ItemProp* pItemProp	= pPlayer->GetActiveHandItemProp();
//			switch( pItemProp->dwItemKind3 )
//			{
//				case IK3_SWD:	dwMotion	-= 100;	break;
///				case IK3_WAND:	dwMotion	-= 100;	break;
//				default:	dwMotion	-= 100;	break;
//			}
//		}

		BEFORESENDSOLE( ar, PACKETTYPE_PLAYERMOVED2, DPID_UNKNOWN );

#ifdef __J0520
		// 53
		VECTOR v1 = {0}, v2 = {0};
		FVPACK fvp = {0};
		v1.x	= v.x * 100;	v1.y	= v.y * 100;	v1.z	= v.z * 100;
		v2.x	= vd.x * 100;	v2.y	= vd.y * 100;	v2.z	= vd.z * 100;
		fvp.f	= f;	fvp.fAngleX		= fAngleX;	fvp.fAccPower	= fAccPower * 100;	fvp.fTurnAngle	= pPlayer->m_pActMover->m_fTurnAngle * 1000000;
		ar.Write( &v1, sizeof(VECTOR) );	// 8
		ar.Write( &v2, sizeof(VECTOR) );	// 8
		ar.Write( &fvp, sizeof(FVPACK) );	// 8
		ar << pPlayer->m_pActMover->GetState() << pPlayer->m_pActMover->GetStateFlag();	// 8
		ar << (short)dwMotion << (short)pPlayer->m_pActMover->m_nMotionEx;	// 4
		ar << pPlayer->m_pModel->m_nLoop << pPlayer->m_dwMotionOption;		//(BOOL)0	// 8
		ar << g_TickCount.GetTickCount();	// 8
		ar << nFrame;	// 1
#else	// __J0520
		// 73
		ar << v << vd << f << fAngleX << fAccPower << pPlayer->m_pActMover->m_fTurnAngle;	// 40
		ar << pPlayer->m_pActMover->GetState() << pPlayer->m_pActMover->GetStateFlag();	// 8
		ar << dwMotion << pPlayer->m_pActMover->m_nMotionEx;	// 8
		ar << pPlayer->m_pModel->m_nLoop << pPlayer->m_dwMotionOption;		//(BOOL)0	// 8
		ar << g_TickCount.GetTickCount();	// 8
		ar << nFrame;	// 1
#endif	// __J0520

#ifdef __BUGFIX_BOT0415
		D3DXVECTOR3 vOut	= pPlayer->GetPos() - v;
		FLOAT d		= D3DXVec3LengthSq( &vOut );
		ar << d;
#endif	// __BUGFIX_BOT0415

		SEND( ar, this, DPID_SERVERPLAYER );
	}
}

void CDPClient::SendPlayerBehavior2( void )
{
#ifdef __J0518
	PostPlayerAngle( FALSE );	//
#endif	// __J0518

	CMover* pPlayer	= CMover::GetActiveMover();
	if( pPlayer ) {
		D3DXVECTOR3 vd, v	= pPlayer->GetPos();
		vd	= pPlayer->m_pActMover->m_vDelta;
		float f		= pPlayer->GetAngle();
		float fAngleX	= pPlayer->GetAngleX();
		float fAccPower	= pPlayer->m_pActMover->m_fAccPower;
		float fTurnAngle	= pPlayer->m_pActMover->m_fTurnAngle;

		DWORD dwMotion	= pPlayer->m_dwMotion;
//		if( pPlayer->m_pActMover->IsStateFlag( OBJSTAF_COMBAT ) ) {
//			ItemProp* pItemProp	= pPlayer->GetActiveHandItemProp();
///			switch( pItemProp->dwItemKind3 )
//			{
//				case IK3_SWD:	dwMotion	-= 100;	break;
//				case IK3_WAND:	dwMotion	-= 100;	break;
//				default:	dwMotion	-= 100;	break;
//			}
//		}

		BEFORESENDSOLE( ar, PACKETTYPE_PLAYERBEHAVIOR2, DPID_UNKNOWN );

		ar << v << vd << f << fAngleX << fAccPower << fTurnAngle;
		ar << pPlayer->m_pActMover->GetState() << pPlayer->m_pActMover->GetStateFlag();
		ar << dwMotion << pPlayer->m_pActMover->m_nMotionEx;
		ar << pPlayer->m_pModel->m_nLoop << pPlayer->m_dwMotionOption;	//(BOOL)0
		ar << g_TickCount.GetTickCount();

		SEND( ar, this, DPID_SERVERPLAYER );
	}
}

void CDPClient::SendPlayerAngle( void )
{
	CMover* pPlayer	= CMover::GetActiveMover();
	if( pPlayer ) 
	{
		float f		= pPlayer->GetAngle();
		float fAngleX	= pPlayer->GetAngleX();
		
		BEFORESENDSOLE( ar, PACKETTYPE_PLAYERANGLE, DPID_UNKNOWN );
		
		ar << f << fAngleX;
		
		SEND( ar, this, DPID_SERVERPLAYER );
	}
}


int		g_nItemDelay = 0;		// 땜빵.

void CDPClient::SendDoUseItem( DWORD dwItemId, OBJID objid, int nPart, BOOL bResult )
{
	CMover* pPlayer	= CMover::GetActiveMover();
	if( !pPlayer ) 
		return;

	if( pPlayer->IsDie() )	
		return;

	WORD dwType	= LOWORD( dwItemId );
	WORD dwId	= HIWORD( dwItemId );
	CItemBase* pItemBase	= pPlayer->GetItemId( dwType, dwId );
	if( !pItemBase )	
		return;

	ItemProp* pItemProp		= pItemBase->GetProp();
	if( !pItemProp )	
		return;

    if(dwType==ITYPE_ITEM&&pItemProp->dwID==GuildRenameTransactionV1::ScrollItem){
        CWndGuildName::OpenRename((CItemElem*)pItemBase);return;
    }
    if(dwType==ITYPE_ITEM&&pItemProp->dwID==II_SYS_SYS_SCR_SOKCHANG){
        CWndElementChangeV1::Open((CItemElem*)pItemBase);return;
    }

#ifdef __ITEMCOOLTIME_VER2_050308
	DWORD dwGroup = pPlayer->m_cooltimeMgr.GetGroup( pItemProp );
	if( dwGroup )
	{
		const DWORD dwMargin = 0;  
		if( pPlayer->m_cooltimeMgr.CanUse( dwGroup, dwMargin) == FALSE )
		{
			g_WndMng.PutString( prj.GetText( TID_GAME_ATTENTIONCOOLTIME ), NULL, prj.GetTextColor( TID_GAME_ATTENTIONCOOLTIME ) );
			return;
		}
	}
#endif // __ITEMCOOLTIME_VER2_050308

#ifndef __Y0128
	if( dwType == ITYPE_ITEM && pItemProp->dwItemKind2 == IK2_RIDING )
	{
		if( pPlayer->m_pActMover->IsFly() ) {
			if( pPlayer->SendActMsg( OBJMSG_MODE_GROUND ) == 1 ) {
				SendPlayerBehavior2();
				return;
			}
		}
		else
		{
			PlayMusic( BGM_EVENT01 );
			CWndWorld* pWndWorld	= (CWndWorld*)g_WndMng.GetWndBase( APP_WORLD );
			if( pWndWorld )
				pWndWorld->m_objidTracking	= NULL_ID;
		}
	}
#endif	// __Y0128
	
#ifdef __S0504_FLY
	if( g_pPlayer->IsUseItemReadyTime( pItemProp, ((CItemElem*)pItemBase)->m_dwObjId ) == FALSE )
		return;
#endif // __S0504_FLY
	
#ifdef __S1201_NEW_SM_CODE
	if( bResult )
	{
		CItemElem *pItemElemOld = NULL;
		if( nPart == PARTS_LWEAPON || nPart == PARTS_RWEAPON || nPart == PARTS_UPPER_BODY )
		{
			pItemElemOld = g_pPlayer->m_Inventory.GetEquip( nPart );
		}
		
		if( pItemElemOld != NULL )
		{
			if( pItemElemOld->m_nResistSMItemId != 0 )
			{
				// 물어봐야 함
				SAFE_DELETE( g_WndMng.m_pRemoveElem );
				g_WndMng.m_pRemoveElem = new CWndRemoveElem;
				g_WndMng.m_pRemoveElem->Initialize( &g_WndMng, APP_REMOVE_ELEM );
				g_WndMng.m_pRemoveElem->OnSetItem( 1, dwItemId, objid, nPart, NULL );
				return;
			}
		}
	}
#endif // __S1201_NEW_SM_CODE
	
#ifdef __NPP_050308
	if( pItemProp->dwItemKind2 == IK2_BLINKWING	&& g_pPlayer->GetWorld()->m_dwWorldID == WI_WORLD_KEBARAS )
	{
		char szMessege[128] = {0,};
		sprintf( szMessege, prj.GetText(TID_PK_BLINK_NO), g_pPlayer->GetWorld()->m_szWorldName );
		g_WndMng.PutString( szMessege, NULL, prj.GetTextColor(TID_PK_BLINK_NO) );
		return;
	}
#endif // __NPP_050308

#ifdef __J0519
	if( pItemProp->dwID == II_SYS_SYS_SCR_CHANAM )
	{
		if( !g_WndMng.m_pWndChangeName )
		{
			g_WndMng.m_pWndChangeName		= new CWndChangeName;
			g_WndMng.m_pWndChangeName->Initialize( &g_WndMng, 0 );
		}
		g_WndMng.m_pWndChangeName->SetData( pItemBase->m_dwObjId, 0 );
		return;
	}
#endif	// __J0519

#ifdef __ACROBAT_0504
	if( pItemBase->GetProp()->dwParts == PARTS_RWEAPON )
	{
		CItemElem* pItemElemWepon = g_pPlayer->m_Inventory.GetEquip( PARTS_RWEAPON	);
		if( pItemElemWepon && pItemElemWepon->GetProp()->dwItemKind3 == IK3_BOW ) // 장착되어있는것이 활이면
		{
			if( pItemBase->GetProp()->dwItemKind3 != IK3_BOW )	// 장착되어있는것이 보우면 안벗겨두 됨
			{
				CItemElem* pItemElemBullet = g_pPlayer->m_Inventory.GetEquip( PARTS_BULLET );	
				if( pItemElemBullet && pItemElemBullet->GetProp()->dwItemKind3 == IK3_ARROW )
				{
					BEFORESENDSOLE( ar, PACKETTYPE_DOUSEITEM, DPID_UNKNOWN );
					ar << MAKELONG( ITYPE_ITEM, pItemElemBullet->m_dwObjId );
					ar << pItemElemBullet->m_dwObjId;
#ifdef __XDUALEQUIP
					ar << PARTS_BULLET;
#endif
					SEND( ar, this, DPID_SERVERPLAYER );
				}			
			}
		}
	}
#endif // __ACROBAT_0504

	BEFORESENDSOLE( ar, PACKETTYPE_DOUSEITEM, DPID_UNKNOWN );
	ar << dwItemId << objid;
#ifdef __XDUALEQUIP
	ar << nPart;
#endif
	SEND( ar, this, DPID_SERVERPLAYER );
	g_nItemDelay = 60;

	// 쿨타임 아이템이면 사용시각은 서버에서 ACK받고 기록한다.
}

#ifdef __J0703
void CDPClient::SendPlayerCorr( void )
{
	CMover* pPlayer	= CMover::GetActiveMover();
	if( pPlayer ) {
		D3DXVECTOR3 vd, v	= pPlayer->GetPos();
		vd	= pPlayer->m_pActMover->m_vDelta;
		float f	= pPlayer->GetAngle();

		DWORD dwMotion	= pPlayer->m_dwMotion;
//		if( pPlayer->m_pActMover->IsStateFlag( OBJSTAF_COMBAT ) ) {
//			ItemProp* pItemProp	= pPlayer->GetActiveHandItemProp();
//			switch( pItemProp->dwItemKind3 )
//			{
//				case IK3_SWD:	dwMotion	-= 100;	break;
//				case IK3_WAND:	dwMotion	-= 100;	break;
//				default:	dwMotion	-= 100;	break;
//			}
//		}

		BEFORESENDSOLE( ar, PACKETTYPE_PLAYERCORR, DPID_UNKNOWN );

#ifdef __J0520
		VECTOR v1 = {0}, v2 = {0};
		v1.x	= v.x * 100;	v1.y	= v.y * 100;	v1.z	= v.z * 100;
		v2.x	= vd.x * 100;	v2.y	= vd.y * 100;	v2.z	= vd.z * 100;
		ar.Write( &v1, sizeof(VECTOR) );	// 8
		ar.Write( &v2, sizeof(VECTOR) );	// 8
		short nf	= (short)f;
		ar << nf;	// 2
		ar << pPlayer->m_pActMover->GetState() << pPlayer->m_pActMover->GetStateFlag();	// 8
		ar << (short)dwMotion << (short)pPlayer->m_pActMover->m_nMotionEx;	// 4
#else	// __J0520
		ar << v << vd << f;
		ar << pPlayer->m_pActMover->GetState() << pPlayer->m_pActMover->GetStateFlag();
		ar << dwMotion << pPlayer->m_pActMover->m_nMotionEx;
#endif	// __J0520
		ar << pPlayer->m_pModel->m_nLoop << pPlayer->m_dwMotionOption;	//(BOOL)0
		ar << g_TickCount.GetTickCount();

		SEND( ar, this, DPID_SERVERPLAYER );
	}
}

void CDPClient::SendPlayerCorr2( void )
{
	CMover* pPlayer	= CMover::GetActiveMover();
	if( pPlayer ) {
		D3DXVECTOR3 vd, v	= pPlayer->GetPos();
		vd	= pPlayer->m_pActMover->m_vDelta;
		float f		= pPlayer->GetAngle();
		float fAngleX	= pPlayer->m_pActMover->m_fTurnAngle;
		float fAccPower	= pPlayer->m_pActMover->m_fAccPower;
		float fTurnAngle	= pPlayer->m_pActMover->m_fTurnAngle;

		DWORD dwMotion	= pPlayer->m_dwMotion;
//		if( pPlayer->m_pActMover->IsStateFlag( OBJSTAF_COMBAT ) ) {
//			ItemProp* pItemProp	= pPlayer->GetActiveHandItemProp();
//			switch( pItemProp->dwItemKind3 )
//			{
//				case IK3_SWD:	dwMotion	-= 100;	break;
//				case IK3_WAND:	dwMotion	-= 100;	break;
//				default:	dwMotion	-= 100;	break;
//			}
//		}

		BEFORESENDSOLE( ar, PACKETTYPE_PLAYERCORR2, DPID_UNKNOWN );

#ifdef __J0520
		VECTOR v1 = {0}, v2 = {0};
		FVPACK fvp = {0};
		v1.x	= v.x * 100;	v1.y	= v.y * 100;	v1.z	= v.z * 100;
		v2.x	= vd.x * 100;	v2.y	= vd.y * 100;	v2.z	= vd.z * 100;
		fvp.f	= f;	fvp.fAngleX		= fAngleX;	fvp.fAccPower	= fAccPower * 100;	fvp.fTurnAngle	= pPlayer->m_pActMover->m_fTurnAngle * 1000000;
		ar.Write( &v1, sizeof(VECTOR) );	// 8
		ar.Write( &v2, sizeof(VECTOR) );	// 8
		ar.Write( &fvp, sizeof(FVPACK) );	// 8
		ar << pPlayer->m_pActMover->GetState() << pPlayer->m_pActMover->GetStateFlag();	// 8
		ar << (short)dwMotion << (short)pPlayer->m_pActMover->m_nMotionEx;	// 4
#else	// __J0520
		ar << v << vd << f << fAngleX << fAccPower << fTurnAngle;
		ar << pPlayer->m_pActMover->GetState() << pPlayer->m_pActMover->GetStateFlag();
		ar << dwMotion << pPlayer->m_pActMover->m_nMotionEx;
#endif	// __J0520
		ar << pPlayer->m_pModel->m_nLoop << pPlayer->m_dwMotionOption;	//(BOOL)0
		ar << g_TickCount.GetTickCount();

		SEND( ar, this, DPID_SERVERPLAYER );
	}
}
#endif	// __J0703

void CDPClient::SendPlayerDestObj( OBJID objid, float fRange )
{
	CMover* pPlayer	= CMover::GetActiveMover();
	if( IsValidObj( (CObj*)pPlayer ) )
	{
		BEFORESENDSOLE( ar, PACKETTYPE_PLAYERSETDESTOBJ, DPID_UNKNOWN );
		ar << objid << fRange;
#ifdef __BUGFIX_BOT0415
		FLOAT d	= 0.0f;
		CCtrl* pCtrl	= prj.GetCtrl( objid );
		if( IsValidObj( (CObj*)pCtrl ) )
		{
			D3DXVECTOR3 vOut	= pPlayer->GetPos() - pCtrl->GetPos();
			d	= D3DXVec3LengthSq( &vOut );
		}
		ar << d;
#endif	// __BUGFIX_BOT0415
		SEND( ar, this, DPID_SERVERPLAYER );
	}
}

#ifdef __J0309
void CDPClient::SendQueryGetDestObj( CMover* pMover )
{
	BEFORESENDSOLE( ar, PACKETTYPE_QUERYGETDESTOBJ, DPID_UNKNOWN );
	ar << pMover->GetId();
//	TRACE( "ID:%d\n", pMover->GetId() );
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendGetDestObj( OBJID objid, OBJID objidDest )
{
	BEFORESENDSOLE( ar, PACKETTYPE_GETDESTOBJ, DPID_UNKNOWN );
	ar << objid << objidDest;
	SEND( ar, this, DPID_SERVERPLAYER );
}
#endif	// __J0309
void CDPClient::SendQueryGetPos( CMover* pMover )
{
	if( FALSE == pMover->m_fWaitQueryGetPos )
	{
		pMover->m_fWaitQueryGetPos	= TRUE;
		BEFORESENDSOLE( ar, PACKETTYPE_QUERYGETPOS, DPID_UNKNOWN );
		ar << pMover->GetId();
		SEND( ar, this, DPID_SERVERPLAYER );
	}
}

void CDPClient::SendGetPos( const D3DXVECTOR3 & vPos, float fAngle, OBJID objid )
{
	BEFORESENDSOLE( ar, PACKETTYPE_GETPOS, DPID_UNKNOWN );
	ar << vPos << fAngle << objid;
	SEND( ar, this, DPID_SERVERPLAYER );
}


void CDPClient::SendSkillTaskBar( void )
{
	BEFORESENDSOLE( ar, PACKETTYPE_SKILLTASKBAR, DPID_UNKNOWN );
	int nCount	= 0;
	u_long uOffset	= ar.GetOffset();
	ar << nCount;
	int i = 0;
for( i = 0 ; i < MAX_SLOT_QUEUE ; i++ )
	{
		ar << (BYTE)i << g_WndMng.m_pWndTaskBar->m_aSlotQueue[i].m_dwShortcut << g_WndMng.m_pWndTaskBar->m_aSlotQueue[i].m_dwId << g_WndMng.m_pWndTaskBar->m_aSlotQueue[i].m_dwType;
		ar << g_WndMng.m_pWndTaskBar->m_aSlotQueue[i].m_dwIndex << g_WndMng.m_pWndTaskBar->m_aSlotQueue[i].m_dwUserId << g_WndMng.m_pWndTaskBar->m_aSlotQueue[i].m_dwData;
	}
	nCount = MAX_SLOT_QUEUE;
	int nBufSize1;
	LPBYTE lpBuf1	= ar.GetBuffer( &nBufSize1 );
	*(UNALIGNED int*)( lpBuf1 + uOffset )	= nCount;
	
	SEND( ar, this, DPID_SERVERPLAYER );
}
void CDPClient::SendRemoveAppletTaskBar( BYTE nIndex )
{
	BEFORESENDSOLE( ar, PACKETTYPE_REMOVEAPPLETTASKBAR, DPID_UNKNOWN );
	ar << nIndex;
	SEND( ar, this, DPID_SERVERPLAYER );	
}
void CDPClient::SendAddAppletTaskBar( BYTE nIndex, LPSHORTCUT pAppletShortcut )
{
	BEFORESENDSOLE( ar, PACKETTYPE_ADDAPPLETTASKBAR, DPID_UNKNOWN );
	ar << nIndex;
	ar << pAppletShortcut->m_dwShortcut << pAppletShortcut->m_dwId << pAppletShortcut->m_dwType;
	ar << pAppletShortcut->m_dwIndex << pAppletShortcut->m_dwUserId << pAppletShortcut->m_dwData;
	if( pAppletShortcut->m_dwShortcut == SHORTCUT_CHAT )
	{
		ar.WriteString( pAppletShortcut->m_szString );
	}
	SEND( ar, this, DPID_SERVERPLAYER );
}
void CDPClient::SendRemoveItemTaskBar( BYTE nSlotIndex, BYTE nIndex )
{
	BEFORESENDSOLE( ar, PACKETTYPE_REMOVEITEMTASKBAR, DPID_UNKNOWN );
	ar << nSlotIndex << nIndex;
	SEND( ar, this, DPID_SERVERPLAYER );
}
void CDPClient::SendAddItemTaskBar( BYTE nSlotIndex, BYTE nIndex, LPSHORTCUT pItemShortcut )
{
	BEFORESENDSOLE( ar, PACKETTYPE_ADDITEMTASKBAR, DPID_UNKNOWN );
	ar << nSlotIndex << nIndex;
	ar << pItemShortcut->m_dwShortcut << pItemShortcut->m_dwId << pItemShortcut->m_dwType;
	ar << pItemShortcut->m_dwIndex << pItemShortcut->m_dwUserId << pItemShortcut->m_dwData ;
	if( pItemShortcut->m_dwShortcut == SHORTCUT_CHAT )
	{
		ar.WriteString( pItemShortcut->m_szString );
	}
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendAddFriend( u_long uidPlayer, LONG nJob, BYTE nSex )
{
	if( g_pPlayer == NULL )
		return;

	BEFORESENDSOLE( ar, PACKETTYPE_ADDFRIEND, DPID_UNKNOWN );
	ar << uidPlayer << g_pPlayer->m_idPlayer;
	ar << nSex << g_pPlayer->GetSex();
	ar << nJob << g_pPlayer->m_nJob;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendAddFriendReqest( u_long uidPlayer )
{
	if( g_pPlayer == NULL )
		return;

	BEFORESENDSOLE( ar, PACKETTYPE_ADDFRIENDREQEST, DPID_UNKNOWN );
	ar << g_pPlayer->m_idPlayer << uidPlayer;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendAddFriendNameReqest( const char* szName )
{
	BEFORESENDSOLE( ar, PACKETTYPE_ADDFRIENDNAMEREQEST, DPID_UNKNOWN );
	ar << g_pPlayer->m_idPlayer;
	ar.WriteString(szName);
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendMessengerSearch( const char* szName )
{
	BEFORESENDSOLE( ar, PACKETTYPE_MESSENGER_SEARCH, DPID_UNKNOWN );
	ar.WriteString( szName );
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendFriendCancel( u_long uidLeader, u_long uidMember )
{
	BEFORESENDSOLE( ar, PACKETTYPE_ADDFRIENDCANCEL, DPID_UNKNOWN );
	ar << uidLeader << uidMember;
	SEND( ar, this, DPID_SERVERPLAYER );
}
void CDPClient::SendGetFriendName()
{
	BEFORESENDSOLE( ar, PACKETTYPE_GETFRIENDNAME, DPID_UNKNOWN );
	// 여기는 친구의 이름을 가지고 오는 루틴이다.
	int nCount	= 0;
	u_long uOffset	= ar.GetOffset();
	ar << nCount;
		
	for( C2FriendPtr::iterator i = g_WndMng.m_Messenger.m_aFriend.begin() ; i != g_WndMng.m_Messenger.m_aFriend.end() ; i++ )
	{
		LPFRIEND lpFriend = (LPFRIEND)i->second;

		if( 0 == strlen( lpFriend->szName ) )
		{
			CMover* pObjMember = prj.GetUserByID( lpFriend->dwUserId );
			if( pObjMember )
			{
				strcpy( lpFriend->szName, pObjMember->GetName() );
			}
			else
			{
				++nCount;
				ar << lpFriend->dwUserId;
			}
		}	
	}

	int nBufSize1;
	LPBYTE lpBuf1	= ar.GetBuffer( &nBufSize1 );
	*(UNALIGNED int*)( lpBuf1 + uOffset )	= nCount;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendGetFriendState()
{
	BEFORESENDSOLE( ar, PACKETTYPE_GETFRIENDSTATE, DPID_UNKNOWN );

	ar << g_pPlayer->m_idPlayer;
	
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendSetState( int state ) // 상태 바꾸기
{
	BEFORESENDSOLE( ar, PACKETTYPE_SETFRIENDSTATE, DPID_UNKNOWN );
	
	ar << g_pPlayer->m_idPlayer;
	ar << state;	
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendFriendInterceptState( u_long uidPlayer )  // 차단
{
	BEFORESENDSOLE( ar, PACKETTYPE_FRIENDINTERCEPTSTATE, DPID_UNKNOWN );
	ar << g_pPlayer->m_idPlayer;
	ar << uidPlayer;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendRemoveFriend( u_long uidPlayer )
{
	BEFORESENDSOLE( ar, PACKETTYPE_REMOVEFRIEND, DPID_UNKNOWN );
	ar << g_pPlayer->m_idPlayer;
	ar << uidPlayer;
	SEND( ar, this, DPID_SERVERPLAYER );	
}

void CDPClient::SendBlock( BYTE Gu, const char *szName, const char *szFrom )
{
	BEFORESENDSOLE( ar, PACKETTYPE_BLOCK, DPID_UNKNOWN );
	ar << Gu;
	ar.WriteString( szName );
	ar.WriteString( szFrom );
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendSkillFlag( int nSkill )
{
	BEFORESENDSOLE( ar, PACKETTYPE_SKILLFLAG, DPID_UNKNOWN );
	ar << nSkill;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::PutPlayerDestPos( CONST D3DXVECTOR3 & vPos, bool bForward, BYTE f )
{
	m_ss.playerdestpos.fValid	= TRUE;
	m_ss.playerdestpos.vPos		= vPos;
#ifdef __BUGFIX_BOT0415
	FLOAT d		= 0;
	CMover* pPlayer	= CMover::GetActiveMover();
	if( IsValidObj( (CObj*)pPlayer ) )
	{
		D3DXVECTOR3 vOut	= pPlayer->GetPos() - vPos;
		FLOAT d		= D3DXVec3LengthSq( &vOut );
	}
	m_ss.playerdestpos.d	= d;
#endif	// __BUGFIX_BOT0415
	m_ss.playerdestpos.fForward	= (bForward ? 1 : 0);
	if( f )	m_ss.uFrameMove		= 1;
}

void CDPClient::PutPlayerDestAngle( float fAngle, BYTE fLeft, BYTE f )
{
	m_ss.playerdestangle.fValid	= TRUE;
	m_ss.playerdestangle.fLeft	= fLeft;
	m_ss.playerdestangle.fAngle	= fAngle;
	if( f )	m_ss.uFrameMove		= 1;
}

void CDPClient::ClearPlayerDestPos( void )
{
	memset( &m_ss.playerdestpos, 0, sizeof(PLAYERDESTPOS) );
}

void CDPClient::SendSnapshot( BOOL fUnconditional )
{
	m_ss.uFrameMove++;
	if( fUnconditional || m_ss.uFrameMove % 30 == 0 )	// 5 / 1
	{
		BEFORESENDSOLE( ar, PACKETTYPE_SNAPSHOT, DPID_UNKNOWN );

		u_long uOffset	= ar.GetOffset();
		BYTE c	= 0;
		ar << c;	// reserve

		if( m_ss.playerdestpos.fValid == TRUE )
		{
			ar << SNAPSHOTTYPE_DESTPOS;
#ifdef __J0520
			VECTOR v1 = {0};
			v1.x	= m_ss.playerdestpos.vPos.x * 100;
			v1.y	= m_ss.playerdestpos.vPos.y * 100;
			v1.z	= m_ss.playerdestpos.vPos.z * 100;
			v1.r	= m_ss.playerdestpos.fForward;
			ar.Write( &v1, sizeof(VECTOR) );	// 8
#else	// __J0520
			ar << m_ss.playerdestpos.vPos;	// 12
			ar << m_ss.playerdestpos.fForward;	// 1
#endif	// __J0520
#ifdef __BUGFIX_BOT0415
			ar << m_ss.playerdestpos.d;
#endif	// __BUGFIX_BOT0415
			m_ss.playerdestpos.fValid	= FALSE;
			c++;
		}

		if( c > 0 )
		{
			BYTE* lpBuf		= ar.GetBuffer( &nBufSize );
			*( lpBuf + uOffset )	= c;
			Send( (LPVOID)lpBuf, nBufSize, DPID_SERVERPLAYER );
		}

		m_ss.uFrameMove		= 0;
	}
}

void CDPClient::SendSfxHit( int idSfxHit, int nMagicPower, DWORD dwSkill, OBJID idAttacker, 
						    int nDmgCnt, float fDmgAngle, float fDmgPower )
{
	BEFORESENDSOLE( ar, PACKETTYPE_SFX_HIT, DPID_UNKNOWN );
	ar << idSfxHit << nMagicPower << dwSkill << idAttacker << nDmgCnt << fDmgAngle << fDmgPower;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendSfxClear( int idSfxHit, OBJID idMover )
{
	BEFORESENDSOLE( ar, PACKETTYPE_SFX_CLEAR, DPID_UNKNOWN );
	ar << idSfxHit;
#ifdef __XRANGECLEAR
	ar << idMover;
#endif
	
	SEND( ar, this, DPID_SERVERPLAYER );
}
#ifdef __V050322_CACHEQUEST
void CDPClient::SendRemoveQuest( DWORD dwQuest )
{
	BEFORESENDSOLE( ar, PACKETTYPE_REMOVEQUEST, DPID_UNKNOWN );
	ar << dwQuest;
	SEND( ar, this, DPID_SERVERPLAYER );
}
#else
//{{AFX
void CDPClient::SendQuestCancel( DWORD dwQuestCancel )
{
	BEFORESENDSOLE( ar, PACKETTYPE_QUESTCANCEL, DPID_UNKNOWN );
	ar << dwQuestCancel;
	SEND( ar, this, DPID_SERVERPLAYER );
}
//}}AFX
#endif
void CDPClient::SendHdr( DWORD dwHdr )
{
	BEFORESENDSOLE( ar, dwHdr, DPID_UNKNOWN );
	SEND( ar, this, DPID_SERVERPLAYER );
}
void CDPClient::SendScriptReplace( DWORD dwWorld, D3DXVECTOR3 vPos )
{
	BEFORESENDSOLE( ar, PACKETTYPE_SCRIPT_REPLACE, DPID_UNKNOWN );
	ar << dwWorld << vPos;
	SEND( ar, this, DPID_SERVERPLAYER );
}
void CDPClient::SendScriptReplaceKey( DWORD dwWorld, LPCSTR lpszKey )
{
	BEFORESENDSOLE( ar, PACKETTYPE_SCRIPT_REPLACE_KEY, DPID_UNKNOWN );
	ar << dwWorld;
	ar.WriteString( lpszKey );
	SEND( ar, this, DPID_SERVERPLAYER );
}

///////////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////

void CDPClient::OnShout( CAr & ar )
{
static	\
CHAR	lpszPlayer[32], lpString[260];

#ifdef __YDIALOGBOX_COLOR0309
	OBJID objid;
	ar >> objid;
#endif // __YDIALOGBOX_COLOR0309
	ar.ReadString( lpszPlayer );
	ar.ReadString( lpString );

	if( g_Option.m_bShout )
	{
		CString str;
		str.Format( "[%s] %s", lpszPlayer, lpString );
		g_WndMng.PutString( str, NULL, 0xffff99cc, CHATSTY_SHOUT );
		if( g_pPlayer && g_pPlayer->m_dwAuthorization >= AUTH_GAMEMASTER )
			FILEOUT( "CHAT.LOG", (LPCSTR)str );

#ifdef __YDIALOGBOX_COLOR0309
		CMover* pMover	= prj.GetMover( objid );
		if( IsValidObj( pMover ) ) 
		{
			if( strlen( lpString ) )
				g_DialogMsg.AddMessage( pMover, lpString, 0xfffffff, CHAT_SHOUT );
		}
#endif //__YDIALOGBOX_COLOR0309
	}
}

void CDPClient::OnPlayMusic( CAr & ar )
{
	u_long idmusic;
	ar >> idmusic;
	TRACE( "OnPlayMusic, %d\n", idmusic );
}

void CDPClient::OnPlaySound( CAr & ar )
{
	char szSound[MAX_PATH]	= { 0, };
	u_long idsound;
#ifdef __VSND
	BYTE nType;
	ar >> nType;
	if( nType == 0 )
	{
		ar >> idsound;
		PLAYSND( idsound );
	}
	else if( nType == 1 )
	{
		ar.ReadString( szSound );

		CString str = szSound;

		// 임시방편...고쳐야함..
		//if( str.FindOneOf("vocnpc") != -1 && g_Option.m_nLanguage == LANG_JAP ) 
		{
			if( g_pPlayer )//&& g_pPlayer->m_dwAuthorization >= AUTH_GAMEMASTER )
			{
				if( g_Option.m_bVoice )
				{
					PLAYSND( szSound, NULL, TRUE );
				}
			}
		}
	}
#else	// __VSND
	ar >> idsound;
	PLAYSND( idsound );
#endif	// __VSND
}

#ifdef __VOICE_CONTROL_V1
void CDPClient::OnVoiceBindGrant(CAr& ar)
{
    DWORD character=0,lifetime=0; BYTE token[16]={0};
    ar >> character; ar.Read(token,sizeof(token)); ar >> lifetime;
    if(ar.IsOverrun() || ar.GetRemaining()!=0 || !g_pPlayer ||
       character!=g_pPlayer->m_idPlayer || lifetime==0 || lifetime>30000)
        return;
    CopyMemory(m_voiceBindToken,token,sizeof(token));
    m_voiceBindLifetimeMs=lifetime;
    m_voiceBindAvailable=TRUE;
    char modulePath[MAX_PATH]={0};
    if(!GetModuleFileNameA(NULL,modulePath,MAX_PATH)) { SendVoiceOptIn(FALSE);return; }
    char* slash=strrchr(modulePath,'\\');
    if(!slash) { SendVoiceOptIn(FALSE);return; }
    *(slash+1)=0;
    const std::string root(modulePath);
    const std::string ini=root+"VoiceRelay.ini";
    char host[256]={0},port[16]={0},serverName[256]={0},caFile[MAX_PATH]={0};
    GetPrivateProfileStringA("Voice","Host","",host,sizeof(host),ini.c_str());
    GetPrivateProfileStringA("Voice","Port","",port,sizeof(port),ini.c_str());
    GetPrivateProfileStringA("Voice","ServerName","",serverName,sizeof(serverName),ini.c_str());
    GetPrivateProfileStringA("Voice","CaFile","",caFile,sizeof(caFile),ini.c_str());
    if(!host[0] || !port[0] || !serverName[0] || !caFile[0]) {
        SendVoiceOptIn(FALSE);return;
    }
    VoiceNeuzRelayWorker::Config config;
    config.host=host;config.port=port;config.serverName=serverName;
    config.caFile=caFile;
    if(config.caFile.find(':')==std::string::npos &&
       config.caFile[0]!='\\' && config.caFile[0]!='/')
        config.caFile=root+config.caFile;
    config.character=character;
    CopyMemory(config.token.data(),token,sizeof(token));
    if(!m_voiceRelay.Start(config)) SendVoiceOptIn(FALSE);
    SecureZeroMemory(config.token.data(),config.token.size());
    ZeroMemory(m_voiceBindToken,sizeof(m_voiceBindToken));
    ZeroMemory(token,sizeof(token));
}
void CDPClient::SetVoicePartyMode(BOOL party)
{
    m_voiceRelay.SetPartyMode(party!=FALSE);
}
void CDPClient::SetVoicePushToTalk(BOOL held)
{
    m_voiceRelay.SetPushToTalk(held!=FALSE);
}
void CDPClient::SetVoiceMuted(DWORD character,BOOL mute)
{
    if(character) m_voiceRelay.SetMuted(character,mute!=FALSE);
}
BOOL CDPClient::IsVoicePartyMode() const { return m_voiceRelay.IsPartyMode()?TRUE:FALSE; }
VoiceNeuzRelayWorker::State CDPClient::GetVoiceState() const
{
    return m_voiceRelay.GetState();
}
#endif
void CDPClient::OnMessengerTyping( CAr & ar )
{
    char sender[MAX_NAME] = {0}; BYTE active = 0; u_long senderId = 0;
    ar.ReadString( sender, sizeof(sender) );
    ar >> senderId >> active;
    if( ar.IsOverrun() || ar.GetRemaining() != 0 || active > 1 || !g_pPlayer || !g_Option.m_bSay ) return;
    LPFRIEND friendInfo = g_WndMng.m_Messenger.GetFriend( senderId );
    if( friendInfo && ( friendInfo->dwState == FRS_BLOCK || friendInfo->dwState == FRS_OFFLINEBLOCK ) ) return;
    CWndMessage* message = g_WndMng.GetMessage( sender );
    // Show an incoming friend's typing state in the private conversation.
    if( !message && active && friendInfo ) message = g_WndMng.OpenMessage( sender );
    if( message ) message->SetRemoteTyping( active != 0 );
}

void CDPClient::OnWhisper( CAr & ar )
{
	if( g_pPlayer == NULL )
		return;
static	\
CHAR	sPlayerFrom[32], sPlayerTo[32], lpString[260];
	int nSearch;
	u_long idFrom, idTo;

	ar.ReadString( sPlayerFrom );
	ar.ReadString( sPlayerTo );		//
	ar.ReadString( lpString );
	ar >> idFrom >> idTo;
	ar >> nSearch;

	LPFRIEND pFriend;
	BOOL bchack = FALSE;
	if( strcmp( sPlayerFrom, g_pPlayer->GetName() ) == 0 )
	{
		pFriend = g_WndMng.m_Messenger.GetFriend( idTo );
		bchack = TRUE;
	}
	else
	{
		pFriend = g_WndMng.m_Messenger.GetFriend( idFrom );
	}

	if( pFriend && ( pFriend->dwState == FRS_BLOCK || pFriend->dwState == FRS_OFFLINEBLOCK ) )
	{
		if( bchack )
		{
			CString szMessage;
			if( pFriend->dwState == FRS_BLOCK || pFriend->dwState == FRS_OFFLINEBLOCK )
			{
				szMessage.Format( prj.GetText(TID_GAME_MSGBLOCKCHR), sPlayerTo );  //szMessage += "님은 차단되어 있어 메세지를 보낼수 없습니다";
			}
			else
			{
				szMessage = prj.GetText(TID_GAME_NOTLOGIN);                               //szMessage += "님은 접속되어 있지 않습니다";
			}
			g_WndMng.PutString( szMessage, NULL, prj.GetTextColor(TID_GAME_NOTLOGIN) );
			CWndMessage* pWndMessage =	g_WndMng.GetMessage( sPlayerTo );
			if( pWndMessage )
			{
				CWndEdit* pWndText = (CWndEdit*)pWndMessage->GetDlgItem( WIDC_EDIT );
				CWndButton* pWndSend = (CWndButton*)pWndMessage->GetDlgItem( WIDC_SEND );
				if( pWndText && pWndSend )
				{
					pWndSend->EnableWindow( FALSE );
					pWndText->SetVisible( FALSE );
				}
			}
		}
		return;
	}

	if( nSearch )
	{
		//wsprintf( lpString, "접속중이 아닙니다." );.
		//g_WndMng.PutString( lpString, NULL, 0xffffff00 );

		g_WndMng.PutString( prj.GetText( TID_GAME_NOTLOGIN ), NULL, prj.GetTextColor( TID_GAME_NOTLOGIN ) );
		
		return;
	}
	
	TRACE( "OnWhisper, %s - %s\n", sPlayerFrom, lpString );

	// 속삭임
	CString str;
	if( strcmp( g_pPlayer->GetName(), sPlayerFrom ) == 0 )
	{
		str.Format( "-> [%s] %s", sPlayerTo, lpString );
	}
	else
	{
		str.Format( "<- [%s] %s", sPlayerFrom, lpString );
		if( g_pPlayer->IsAuthHigher( AUTH_LOGCHATTING ) )
		{
			BEFORESENDSOLE( ar1, PACKETTYPE_LOG_GAMEMASTER_CHAT, DPID_UNKNOWN );
			ar1.WriteString( sPlayerFrom );
			ar1.WriteString( lpString );
			SEND( ar1, this, DPID_SERVERPLAYER );
		}		
	}
	g_WndMng.PutString( str, NULL, 0xffffff00, CHATSTY_WHISPER );
}

void CDPClient::OnSay( CAr & ar )
{
	if( g_pPlayer == NULL )
		return;
static	\
CHAR	sPlayerFrom[32], sPlayerTo[32], lpString[260];
	int nSearch;
	u_long idFrom, idTo;

	ar.ReadString( sPlayerFrom );
	ar.ReadString( sPlayerTo );		//
	ar.ReadString( lpString );
	ar >> idFrom >> idTo;
	ar >> nSearch;

	LPFRIEND pFriend;
	BOOL bchack = FALSE;
	if( strcmp( sPlayerFrom, g_pPlayer->GetName() ) == 0 )
	{
		pFriend = g_WndMng.m_Messenger.GetFriend( idTo );
		bchack = TRUE;
	}
	else
	{
		pFriend = g_WndMng.m_Messenger.GetFriend( idFrom );
	}

	if( pFriend && ( pFriend->dwState == FRS_BLOCK || pFriend->dwState == FRS_OFFLINEBLOCK ) )
	{
		if( bchack )
		{
			CString szMessage;
			if( pFriend->dwState == FRS_BLOCK || pFriend->dwState == FRS_OFFLINEBLOCK )
			{
				szMessage.Format( prj.GetText(TID_GAME_MSGBLOCKCHR), sPlayerTo );  //szMessage += "님은 차단되어 있어 메세지를 보낼수 없습니다";
			}
			else
			{
				szMessage = prj.GetText(TID_GAME_NOTLOGIN);                               //szMessage += "님은 접속되어 있지 않습니다";
			}
			g_WndMng.PutString( szMessage, NULL, prj.GetTextColor(TID_GAME_NOTLOGIN) );
			CWndMessage* pWndMessage =	g_WndMng.GetMessage( sPlayerTo );
			if( pWndMessage )
			{
				CWndEdit* pWndText = (CWndEdit*)pWndMessage->GetDlgItem( WIDC_EDIT );
				CWndButton* pWndSend = (CWndButton*)pWndMessage->GetDlgItem( WIDC_SEND );
				if( pWndText && pWndSend )
				{
					pWndSend->EnableWindow( FALSE );
					pWndText->SetVisible( FALSE );
				}
			}
		}
		return;
	}

	if( nSearch )
	{
		//wsprintf( lpString, "접속중이 아닙니다." );.
		//g_WndMng.PutString( lpString, NULL, 0xffffff00 );

		g_WndMng.PutString( prj.GetText( TID_GAME_NOTLOGIN ), NULL, prj.GetTextColor( TID_GAME_NOTLOGIN ) );
		
		return;
	}
	
	TRACE( "OnSay, %s - %s\n", sPlayerFrom, lpString );

#ifndef __MESSENGER
	// 귓속말 
	CString str;
	str.Format( "[%s] %s", sPlayerFrom, lpString );
	g_WndMng.PutString( str, NULL, 0xffffff00, CHATSTY_SAY );
#else
	CString strFrom = sPlayerFrom;
	CString strTo = sPlayerTo;
	// 내가 보낸 메시지일 경우 
	if( strcmp( sPlayerFrom, g_pPlayer->GetName() ) == 0 )
	{
		strFrom = sPlayerTo;
		strTo = sPlayerFrom;
		CWndMessage* pWndMessage =	g_WndMng.GetMessage( strFrom );
		if( pWndMessage ) 
			pWndMessage->AddMessage( sPlayerFrom, lpString );
		else
		{
			pWndMessage = g_WndMng.OpenMessage( strFrom );
			if( pWndMessage == NULL )
			{
				char szText[512];
				sprintf( szText, "OnSay : pWndMessage가 NULL %s %s %s", strFrom, strTo, lpString );
				ADDERRORMSG( szText );
			}
				
			pWndMessage->AddMessage( strTo, lpString );
		}
	}
	else
	{	 
		if( 1 ) //g_pPlayer->IsAuthHigher( AUTH_GAMEMASTER ) == FALSE )
		{
			if( g_Option.m_bSay == FALSE )
			{
				SendBlock( 1, g_pPlayer->GetName(), sPlayerFrom );
				return;
			}

			CWndMessage* pWndMessage = g_WndMng.GetMessage( strFrom );
			if( !pWndMessage ) pWndMessage = g_WndMng.OpenMessage( strFrom );
			if( pWndMessage ) pWndMessage->AddMessage( sPlayerFrom, lpString );
		}
		else
		{
			// 귓속말 
			CString str;
			str.Format( "[%s] %s", sPlayerFrom, lpString );
			g_WndMng.PutString( str, NULL, 0xffffff00 );		
		}
	}
#endif	
}

void CDPClient::OnGMSay( CAr & ar )
{
static	\
CHAR	sPlayerFrom[32], sPlayerTo[32], lpString[260];

	ar.ReadString( sPlayerFrom );
	ar.ReadString( sPlayerTo );		//
	ar.ReadString( lpString );

	TRACE( "OnSay, %s - %s\n", sPlayerFrom, lpString );
	// 귓속말 
	CString str;
	str.Format( "[%s] %s", sPlayerFrom, lpString );
	g_WndMng.PutString( str, NULL, 0xffffff00 );
}

void CDPClient::OnGetPlayerAddr( CAr & ar )
{
static	\
CHAR	lpszPlayer[32], lpAddr[16];

	ar.ReadString( lpszPlayer );
	ar.ReadString( lpAddr );
	TRACE( "OnGetPlayerAddr, %s/%s\n", lpszPlayer, lpAddr );
	CString str;
	str.Format( "[IP] %s : %s", lpszPlayer, lpAddr );
	g_WndMng.PutString( str, NULL, 0xff0000ff );
	// ip addr
}

void CDPClient::OnGetPlayerCount( CAr & ar )
{
	u_short	uCount;
	ar >> uCount;
	TRACE( "OnGetPlayerCount, %d\n", uCount );

	CString str;
	//str.Format( "[월드동접] %d", uCount);

	str.Format( prj.GetText(TID_ADMIN_WORLDCOUNT), uCount );
	g_WndMng.PutString( str, NULL, prj.GetTextColor(TID_ADMIN_WORLDCOUNT), CHATSTY_GENERAL );

	// 월드 동접자 
}

void CDPClient::OnGetCorePlayer( CAr & ar )
{
static	\
CHAR	lpszPlayer[64];
	u_long uCount;

	ar >> uCount;
	// 전체 
	TRACE( "OnGetCorePlayer, %d\n", uCount );
	TRACE( "--------------------------------------------------------------------------------\n" );
	for( u_short i = 0; i < uCount; i++ )
	{
		ar.ReadString( lpszPlayer );
		TRACE( "%s\n", lpszPlayer );
		CString str;
		str.Format( "%s", lpszPlayer);

		g_WndMng.PutString( str, NULL, 0xffffff80, CHATSTY_GENERAL );
	}
	TRACE( "--------------------------------------------------------------------------------\n" );
}

void CDPClient::SendExpBoxCollectionCancel()
{
    if(!m_expBoxCollection.active) return;
    BEFORESENDSOLE(ar,PACKETTYPE_EXP_BOX_COLLECTION_CANCEL_V1,DPID_UNKNOWN);
    ar << (OBJID)m_expBoxCollection.object;
    ar.Write(&m_expBoxCollection.event,sizeof(m_expBoxCollection.event));
    m_expBoxCollection.Reset();
    SEND(ar,this,DPID_SERVERPLAYER);
}

void CDPClient::OnExpBoxCollection(CAr& ar)
{
    DWORD owner=0,remaining=0; OBJID id=0; ULONGLONG event=0;
    ar >> owner >> id; ar.Read(&event,sizeof(event)); ar >> remaining;
    if(ar.IsOverrun() || ar.GetRemaining()!=0 || !g_pPlayer ||
       owner!=g_pPlayer->m_idPlayer || !id || !event ||
       remaining>ExpBoxCollectionV1::DURATION_MS) return;
    if(!remaining)
    {
        if(m_expBoxCollection.Matches(id,event)) m_expBoxCollection.Reset();
        return;
    }
    CCtrl* box=prj.GetCtrl(id);
    if(!IsValidObj(box) || box->GetType()!=OT_CTRL || box->GetIndex()!=CI_EXPBOX) return;
    if(m_expBoxCollection.Matches(id,event)) return;
    m_expBoxCollection.Reset();
    m_expBoxCollection.Begin(id,event,GetTickCount()-(ExpBoxCollectionV1::DURATION_MS-remaining));
}

void CDPClient::OnExpBoxMarker(CAr & ar)
{
    DWORD owner=0,world=0; BOOL active=FALSE; D3DXVECTOR3 pos(0,0,0);
    ar >> owner >> active >> world >> pos;
    if(ar.IsOverrun()||ar.GetRemaining()!=0||!owner||(active!=FALSE&&active!=TRUE))return;
    if(g_pPlayer&&owner!=g_pPlayer->m_idPlayer)return;
    if(active&&!WorldPositionV1::ValidSaveLocation(world,pos.x,pos.y,pos.z))return;
    m_expBoxMarkerActive=active; m_expBoxMarkerWorld=active ? world : 0; m_expBoxMarkerOwner=active ? owner : 0;
    m_expBoxMarkerPos=active ? pos : D3DXVECTOR3(0,0,0);
    if(!active) m_expBoxCollection.Reset();
}

void CDPClient::OnSystem( CAr & ar )
{
static	\
CHAR	lpString[260];
	// 운영자 
	ar.ReadString( lpString );
	TRACE( "OnSystem, %s\n", lpString );

	CString str;
	//str.Format( "[알림] %s", lpString);
	//g_WndMng.PutString( str, NULL, 0xffffff99 );

	str.Format( prj.GetText(TID_ADMIN_ANNOUNCE), lpString );
	g_WndMng.PutString( str, NULL, prj.GetTextColor(TID_ADMIN_ANNOUNCE), CHATSTY_SYSTEM );
	CWndWorld* pWndWorld = (CWndWorld*)g_WndMng.GetWndBase( APP_WORLD );
	if( pWndWorld )
		g_Caption1.AddCaption( str, pWndWorld->m_pFontAPITitle );
}

void CDPClient::OnModifyMode( OBJID objid, CAr & ar )
{
	DWORD dwMode;
	ar >> dwMode;

	CMover* pPlayer	= prj.GetMover( objid );
	if( IsValidObj( (CObj*)pPlayer ) ) {
		pPlayer->m_dwMode	= dwMode;
		if( pPlayer->IsActiveMover() && g_pPlayer->IsAuthHigher( AUTH_GAMEMASTER ) ) // 여기서 나면 출력
		{
			CString str;
			if( pPlayer->m_dwMode & MATCHLESS_MODE )
			{
				str += prj.GetText(TID_ADMIN_IMMORTAL);//"무적 ";
			}
			if( pPlayer->m_dwMode & MATCHLESS2_MODE )
			{
				str += prj.GetText(TID_ADMIN_IMMORTALHALF);//"반무적 ";
			}
			if( pPlayer->IsMode( TRANSPARENT_MODE ) )
			{
				str += prj.GetText(TID_ADMIN_INVISIBLE);//"투명 ";
			}
#ifdef __SCHOOL0701
			if( pPlayer->IsMode( OBSERVE_MODE ) )
			{
				str += "관전";
			}
			if( pPlayer->IsMode( ITEM_MODE ) )
			{
				str += "아이템";
			}
			if( pPlayer->IsMode( ATTACK_MODE ) )
			{
				str += "공격";
			}
			if( pPlayer->IsMode( COMMUNITY_MODE ) )
			{
				str += "커뮤니티";
			}
#endif // __SCHOOL0701
			if( pPlayer->m_dwMode & ONEKILL_MODE )
			{
				str += prj.GetText(TID_ADMIN_MIGHTY);//"초필 ";
			}
#ifdef __SE0722
			if( pPlayer->IsMode( SAYTALK_MODE ) )
			{
				str += "귓속말할수 없는";
			}
			if( pPlayer->IsMode( TALK_MODE ) )
			{
				str += "채팅할수 없는";
			}
			if( pPlayer->IsMode( SHOUTTALK_MODE ) )
			{
				str += "외치기할수 없는";
			}
#else // __SE0722
			if( pPlayer->m_dwMode & DONTALK_MODE )
			{
				str += prj.GetText(TID_ADMIN_NOTALK);//"말할수 없는 ";
			}
#endif // __SE0722
			if( pPlayer->m_dwMode & DONMOVE_MODE )
			{
				str += prj.GetText(TID_ADMIN_NOMOVING);//"움직일수 없는 ";
			}
			if( pPlayer->IsMode( FREEPK_MODE ) )
			{
				str += "PK모드";
			}
			if( pPlayer->IsMode( PVPCONFIRM_MODE ) )
			{
				str += "PVP모드";				
			}
			if( pPlayer->m_dwMode != 0 )
			{
				str += prj.GetText(TID_ADMIN_STATE);//"상태 ";
			}
			else
			{
				str += prj.GetText(TID_ADMIN_NORMAL);//"평민 상태";
			}

			g_WndMng.PutString( str, NULL, prj.GetTextColor(TID_ADMIN_NORMAL) );
		}
//		if( pPlayer->IsActiveMover() )
//		{
//		}
	}
}

#ifdef __S0504_FLY
void CDPClient::OnStateMode( OBJID objid, CAr & ar )
{
	DWORD dwStateMode, dwOldStateMode;
	BYTE nFlag;
	OBJID dwItemId;
	ar >> dwStateMode;
	ar >> nFlag;
	if( nFlag == STATEMODE_BASEMOTION_ON )
	{
		ar >> dwItemId;
	}
	
	CMover* pPlayer	= prj.GetMover( objid );
	if( IsValidObj( (CObj*)pPlayer ) )
	{
		if( nFlag == STATEMODE_BASEMOTION_ON )
		{
			ItemProp* pItemProp = prj.GetItemProp( dwItemId );
			if( pItemProp )
			{
				CreateItemReadySfx( D3DDEVICE, pItemProp->dwSfxObj, pPlayer->GetPos(), pPlayer->GetId(), 
					pPlayer->GetPos(), pPlayer->GetId(), -1 ); 
			}
		}

		dwOldStateMode = pPlayer->m_dwStateMode;
		pPlayer->m_dwStateMode	= dwStateMode;
		if( pPlayer->IsActiveMover() ) // 여기서 나면 출력
		{
			CString strMessage;	// 메세지 처리
			switch( nFlag )
			{
			case STATEMODE_BASEMOTION_ON:
				{
					g_pPlayer->m_nReadyTime = 0;
					g_pPlayer->m_dwUseItemId = dwItemId;
					g_pPlayer->m_nReadyTime = timeGetTime();
//					strMessage.Format( "수정해야함 : 시전시작 = %d", timeGetTime() );
//					g_WndMng.PutString( strMessage, NULL, prj.GetTextColor( TID_GAME_PARTYNOINVATE ) );	
					if( g_pPlayer->m_pActMover->IsState( OBJSTA_STAND ) == FALSE )
					{
						SendStateModeCancel( STATE_BASEMOTION_MODE, STATEMODE_BASEMOTION_CANCEL );
					}
				}
				break;
			case STATEMODE_BASEMOTION_OFF:
				{
					g_pPlayer->m_nReadyTime = 0;
//					strMessage.Format( "수정해야함 : 시전끝 = %d", timeGetTime() );
//					g_WndMng.PutString( strMessage, NULL, prj.GetTextColor( TID_GAME_PARTYNOINVATE ) );
				}
				break;
			case STATEMODE_BASEMOTION_CANCEL:
				{
					g_pPlayer->m_nReadyTime = 0;
//					strMessage.Format( "수정해야함 : 시전취소 = %d", timeGetTime() );
//					g_WndMng.PutString( strMessage, NULL, prj.GetTextColor( TID_GAME_PARTYNOINVATE ) );
				}
				break;
			}
		}
	}
}
#endif // __S0504_FLY

void CDPClient::OnReturnSay( OBJID objid, CAr & ar )
{
	int ReturnFlag;
	CHAR	lpString[260];
	
	ar >> ReturnFlag;
	ar.ReadString( lpString );
	CMover* pPlayer = prj.GetMover( objid );
	if( IsValidObj( (CObj*)pPlayer ) )
	{
		CString Str;
		if( ReturnFlag == 1 )				// 보낸데이터
		{
			Str.Format( "[%s] %s", pPlayer->GetName(), lpString );
		}
		else if( ReturnFlag == 2 )			// 자기자신
		{
			//Str += "자기자신에게는 보낼수가 없습니다";
			Str += prj.GetText(TID_GAME_MSGNOTTRANSELF);
		}
		else								// 찾을수가 없음
		{
			//Str.Format( "[%s]님은 존재하지 않는 ID입니다", lpString );
			Str.Format( prj.GetText(TID_GAME_MSGNOTEXIST), lpString );
		}
		//g_WndMng.PutString( Str, NULL, 0xffffff00 );
		g_WndMng.PutString( Str, NULL, prj.GetTextColor(TID_GAME_MSGNOTEXIST) );
	}
}

#ifdef __NEWGUILD
void CDPClient::SendGuildInvite( OBJID objid )
{
	BEFORESENDSOLE( ar, PACKETTYPE_GUILD_INVITE, DPID_UNKNOWN );
	ar << objid;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendIgnoreGuildInvite( u_long idPlayer )
{
	BEFORESENDSOLE( ar, PACKETTYPE_IGNORE_GUILD_INVITE, DPID_UNKNOWN );
	ar << idPlayer;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendCreateGuild( const char* szGuild )
{
	BEFORESENDSOLE( ar, PACKETTYPE_CREATE_GUILD, DPID_UNKNOWN );
	ar.WriteString( szGuild );
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendDestroyGuild( u_long idPlayer )
{
	BEFORESENDSOLE( ar, PACKETTYPE_DESTROY_GUILD, DPID_UNKNOWN );
	ar << idPlayer;
	SEND( ar, this, DPID_SERVERPLAYER );
}

//void CDPClient::SendAddGuildMember( u_long idMaster, u_long idPlayer )
void CDPClient::SendAddGuildMember( u_long idMaster, const GUILD_MEMBER_INFO & info )
{
	BEFORESENDSOLE( ar, PACKETTYPE_ADD_GUILD_MEMBER, DPID_UNKNOWN );
	ar << idMaster;// << idPlayer;
	ar.Write( &info, sizeof(GUILD_MEMBER_INFO) );
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendRemoveGuildMember( u_long idMaster, u_long idPlayer )
{
	BEFORESENDSOLE( ar, PACKETTYPE_REMOVE_GUILD_MEMBER, DPID_UNKNOWN );
	ar << idMaster << idPlayer;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::OnCreateGuild( CAr & ar )
{
	u_long idPlayer, idGuild;
	char szGuild[MAX_G_NAME];
	char lpszPlayer[MAX_PLAYER];
	ar >> idPlayer >> idGuild;
	ar.ReadString(lpszPlayer,sizeof(lpszPlayer));
	ar.ReadString(szGuild,sizeof(szGuild));
    if(ar.IsOverrun())return;

	if( NULL == prj.GetPlayerString( idPlayer ) )
		prj.SetPlayerID( idPlayer, lpszPlayer );

	CGuild* pGuild	= new CGuild;
	pGuild->m_idGuild	= idGuild;
	lstrcpyn(pGuild->m_szGuild,szGuild,_countof(pGuild->m_szGuild));
	pGuild->m_idMaster		= idPlayer;
	pGuild->m_adwPower[ GUD_MASTER ] = 0x000000FF;
	idGuild		= g_GuildMng.AddGuild( pGuild );
	if( idGuild > 0 )
	{
		CGuildMember* pMember	= new CGuildMember;
		pMember->m_idPlayer	= idPlayer;
		pMember->m_nMemberLv	= GUD_MASTER;
		if( pGuild->AddMember( pMember ) )
		{
			CMover* pMover	= prj.GetUserByID( idPlayer );
			if( pMover )
			{
				pMover->m_idGuild	= idGuild;
				if( pMover->IsActiveMover() )
				{
					// CWndX
				}
			}
			CGuild* pGuild	= g_GuildMng.GetGuild( idGuild );
			if( pGuild )
			{
				CString str;
				str.Format( prj.GetText( TID_GAME_COMCREATE ), lpszPlayer, pGuild->m_szGuild );
				g_WndMng.PutString( (LPCTSTR)str, NULL, prj.GetTextColor( TID_GAME_COMCREATE ) );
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
}

void CDPClient::OnDestroyGuild( CAr & ar )
{
	char lpszPlayer[MAX_PLAYER];
	u_long idGuild;
	ar.ReadString( lpszPlayer );
	ar >> idGuild;

	CGuild* pGuild	= g_GuildMng.GetGuild( idGuild );
	if( pGuild )
	{
		CString str;
		str.Format( prj.GetText( TID_GAME_COMDISMESS ), lpszPlayer, pGuild->m_szGuild );
		g_WndMng.PutString( (LPCTSTR)str, NULL, prj.GetTextColor( TID_GAME_COMDISMESS ) );
		g_GuildMng.RemoveGuild( idGuild );

		CWndGuild* pWndGuild = (CWndGuild*)g_WndMng.GetWndBase( APP_GUILD );
		if( pWndGuild )
		{
			pWndGuild->m_WndGuildTabApp.UpdateData();
			pWndGuild->m_WndGuildTabInfo.UpdateData();
			pWndGuild->m_WndGuildTabMember.UpdateData();
			pWndGuild->m_WndGuildTabWar.UpdateData();
		}
	}
}

void CDPClient::OnGuild( CAr & ar )
{
	u_long idGuild;
	ar >> idGuild;
    CGuild* pGuild=g_GuildMng.ReadGuild(ar,idGuild);
    if(!pGuild||ar.IsOverrun())return;

	CGuildMember* pGuildMember;
	int i = 0;
for( i = 0 ; i < m_nMaxLoginGuild ; ++i )
	{
		pGuildMember = pGuild->GetMember( m_uLoginPlayerIdGuild[ i ] );
		if( pGuildMember )
		{
			pGuildMember->m_nLogin = 1;
			pGuildMember->m_nMultiNo = m_uLoginGuildMulti[ i ];
		}
	}
	
	CWndGuild* pWndGuild = (CWndGuild*)g_WndMng.GetWndBase( APP_GUILD );
	if( pWndGuild )
	{
		pWndGuild->m_WndGuildTabApp.UpdateData();
		pWndGuild->m_WndGuildTabInfo.UpdateData();
		pWndGuild->m_WndGuildTabMember.UpdateData();
		pWndGuild->m_WndGuildTabWar.UpdateData();
	}

	if( pGuild )
	{
		CGuildMember* pMember;
		for( map<u_long, CGuildMember*>::iterator i = pGuild->m_mapPMember.begin(); i != pGuild->m_mapPMember.end(); ++i )
		{
			pMember		= i->second;
			
			LPCSTR pszPlayer	= prj.GetPlayerString( pMember->m_idPlayer );
			if( pszPlayer == NULL )
				SendQueryPlayerString( pMember->m_idPlayer, QPS_GUILD_MEMBER );
		}
	}
	
}


void CDPClient::OnSetGuild( OBJID objid, CAr & ar )
{
	u_long idGuild;
	ar >> idGuild;

	CMover* pMover	= prj.GetMover( objid );
	if( IsValidObj( pMover ) ) 
	{
		u_long idGuildOld		= pMover->m_idGuild;
		pMover->m_idGuild	= idGuild;
		if( g_pPlayer && g_pPlayer->GetId() == objid )
		{
			if( idGuild == 0 )
			{
				CGuild* pGuild	= g_GuildMng.GetGuild( idGuildOld );
				if( pGuild )
				{
					CString str;
					str.Format( prj.GetText( TID_GAME_COMLEAVE ), pGuild->m_szGuild );
					g_WndMng.PutString( (LPCTSTR)str, NULL, prj.GetTextColor( TID_GAME_COMLEAVE ) );
				}
			}
			else
			{
				CGuild* pGuild	= g_GuildMng.GetGuild( idGuild );
				if( pGuild )
				{
					PlayMusic( BGM_IN_COMPANY, 1 );
					CString str;
					str.Format( prj.GetText( TID_GAME_COMACCEPT ), pGuild->m_szGuild );
					g_WndMng.PutString( (LPCTSTR)str, NULL, prj.GetTextColor( TID_GAME_COMACCEPT ) );
					
					CWndGuild* pWndGuild = (CWndGuild*)g_WndMng.GetWndBase( APP_GUILD );
					if( pWndGuild )
					{
						pWndGuild->m_WndGuildTabApp.UpdateData();
						pWndGuild->m_WndGuildTabInfo.UpdateData();
						pWndGuild->m_WndGuildTabMember.UpdateData();
						pWndGuild->m_WndGuildTabWar.UpdateData();
					}
				}
			}
//			CWndX
		}
	}
}

void CDPClient::OnAddGuildMember( CAr & ar )
{
//	u_long idPlayer, idGuild;
	u_long idGuild;
	GUILD_MEMBER_INFO info;
	memset(&info, 0, sizeof(info));
	char lpszPlayer[MAX_PLAYER];
//	ar >> idPlayer >> idGuild;
	ar.Read( &info, sizeof(GUILD_MEMBER_INFO) );
	ar >> idGuild;
	ar.ReadString( lpszPlayer );
	if( ar.IsOverrun() ) return;

	if( NULL == prj.GetPlayerString( info.idPlayer ) )
		prj.SetPlayerID( info.idPlayer, lpszPlayer );

	CGuild* pGuild	= g_GuildMng.GetGuild( idGuild );
	if( pGuild )
	{
		CGuildMember* pMember	= new CGuildMember;
		pMember->m_idPlayer	= info.idPlayer;
		pMember->m_nLevel	= info.nLevel;
		pMember->m_nJob		= info.nJob;
		pMember->m_dwSex	= info.dwSex;
		pMember->m_nMultiNo		= info.nMultiNo;
		pMember->m_nMemberLv	= GUD_ROOKIE;
		pMember->m_nLogin	= 1;
		if( pGuild->AddMember( pMember ) )
		{
			CString str;
			str.Format( prj.GetText( TID_GAME_COMACCEPTWELCOME ), lpszPlayer );
			g_WndMng.PutString( (LPCTSTR)str, NULL, prj.GetTextColor( TID_GAME_COMACCEPTWELCOME ) );
//			CWndX
		}
		
		CWndGuild* pWndGuild = (CWndGuild*)g_WndMng.GetWndBase( APP_GUILD );
		if( pWndGuild )
		{
			pWndGuild->m_WndGuildTabInfo.UpdateData();
			pWndGuild->m_WndGuildTabMember.UpdateData();
		}
		
	}
}

void CDPClient::OnRemoveGuildMember( CAr & ar )
{
	u_long idPlayer, idGuild;
	ar >> idPlayer >> idGuild;
	CGuild* pGuild	= g_GuildMng.GetGuild( idGuild );
	if( pGuild )
	{
		if( pGuild->RemoveMember( idPlayer ) )
		{
			LPCSTR lpszPlayer	= prj.GetPlayerString( idPlayer );
			if( lpszPlayer )
			{
				CString str;
				str.Format( prj.GetText( TID_GAME_COMLEAVEBYE ), lpszPlayer );
				g_WndMng.PutString( (LPCTSTR)str, NULL, prj.GetTextColor( TID_GAME_COMLEAVEBYE ) );
			}
//			CWndX
			
			CWndGuild* pWndGuild = (CWndGuild*)g_WndMng.GetWndBase( APP_GUILD );
			if( pWndGuild )
			{
				pWndGuild->m_WndGuildTabApp.UpdateData();
				pWndGuild->m_WndGuildTabInfo.UpdateData();
				pWndGuild->m_WndGuildTabMember.UpdateData();
				pWndGuild->m_WndGuildTabWar.UpdateData();
			}
		}
	}
}

void CDPClient::OnGuildChat( CAr & ar )
{
	char sChat[1024];
	char sPlayer[MAX_PLAYER]	= { 0, };
#ifdef __YDIALOGBOX_COLOR0309
	OBJID objid;
	ar >> objid;
#endif // __YDIALOGBOX_COLOR0309
	
	ar.ReadString( sPlayer );
	ar.ReadString( sChat );

	CString str;
	str.Format( "[%s][%s] %s", prj.GetText(TID_GUILD_CHAT), sPlayer, sChat );
	g_WndMng.PutString( str, NULL, prj.GetTextColor( TID_GUILD_CHAT ), CHATSTY_GUILD );
	
#ifdef __YDIALOGBOX_COLOR0309
	CMover* pMover	= prj.GetMover( objid );
	if( IsValidObj( pMover ) ) 
	{
		if( strlen( sChat ) )
			g_DialogMsg.AddMessage( pMover, sChat, 0xfffffff, CHAT_GUILD );
	}
#endif //__YDIALOGBOX_COLOR0309
}

void CDPClient::OnGuildMemberLv( CAr & ar )
{
	u_long idPlayer;
	int nMemberLv;
	ar >> idPlayer >> nMemberLv;
    if(ar.IsOverrun()||!g_pPlayer||!PartyGuildLifecycleV1::GuildRank(nMemberLv))return;

	CGuild* pGuild	= g_pPlayer->GetGuild();
	if( pGuild && pGuild->IsMember( idPlayer ) )
	{
		TRACE( "OnGuildMemberLv\n" );
		CGuildMember* pMember	= pGuild->GetMember( idPlayer );
		
		CString str;
		if( pMember->m_nMemberLv < nMemberLv )
		{
			if( pMember->GetMover() )
				str.Format( prj.GetText(TID_GAME_GUILDMEM_APPUP),  pMember->GetMover()->GetName() );
		}
		else
		{
			if( pMember->GetMover() )
				str.Format( prj.GetText(TID_GAME_GUILDMEM_APPDOWN),  pMember->GetMover()->GetName() );
		}

		pMember->m_nMemberLv	= nMemberLv;

#ifdef __ADDNEWGUILD
		pMember->m_nClass = 0;
#endif // __ADDNEWGUILD

		CWndGuild* pWndGuild = (CWndGuild*)g_WndMng.GetWndBase( APP_GUILD );
		if( pWndGuild )
		{
			pWndGuild->m_WndGuildTabInfo.UpdateData();
			pWndGuild->m_WndGuildTabMember.UpdateData();
		}
	}
}

#ifdef __ADDNEWGUILD
void CDPClient::OnGuildClass( CAr & ar )
{
	u_long idPlayer;
	int nClass;
	ar >> idPlayer >> nClass;
    if(ar.IsOverrun()||!g_pPlayer||!idPlayer||nClass<0||nClass>2)return;
	CGuild* pGuild	= g_pPlayer->GetGuild();
	if( pGuild && pGuild->IsMember( idPlayer ) )
	{
		TRACE( "OnGuildClass\n" );
		CGuildMember* pMember	= pGuild->GetMember( idPlayer );
		
/*		CString str;
		if( pMember->m_nClass < nClass )
		{
			if( pMember->GetMover() )
				str.Format( prj.GetText(TID_GAME_GUILDMEM_APPUP),  pMember->GetMover()->GetName() );
		}
		else
		{
			if( pMember->GetMover() )
				str.Format( prj.GetText(TID_GAME_GUILDMEM_APPDOWN),  pMember->GetMover()->GetName() );
		}
		
*/		pMember->m_nClass = nClass;
		
		CWndGuild* pWndGuild = (CWndGuild*)g_WndMng.GetWndBase( APP_GUILD );
		if( pWndGuild )
		{
			pWndGuild->m_WndGuildTabInfo.UpdateData();
			pWndGuild->m_WndGuildTabMember.UpdateData();
		}
	}
}

void CDPClient::OnGuildNickName( CAr & ar )
{
	u_long idPlayer;
	char strNickName[MAX_G_NAME] = {0, };
	ar >> idPlayer;
	ar.ReadString(strNickName,sizeof(strNickName));
    if(ar.IsOverrun()||!g_pPlayer||!idPlayer)return;
	CGuild* pGuild	= g_pPlayer->GetGuild();
	if( pGuild && pGuild->IsMember( idPlayer ) )
	{
		TRACE( "OnGuildClass\n" );
		CGuildMember* pMember	= pGuild->GetMember( idPlayer );
		
/*		CString str;
		if( pMember->m_nClass < nClass )
		{
			if( pMember->GetMover() )
				str.Format( prj.GetText(TID_GAME_GUILDMEM_APPUP),  pMember->GetMover()->GetName() );
		}
		else
		{
			if( pMember->GetMover() )
				str.Format( prj.GetText(TID_GAME_GUILDMEM_APPDOWN),  pMember->GetMover()->GetName() );
		}
		
*/		
		strcpy( pMember->m_szAlias, strNickName );
		
		CWndGuild* pWndGuild = (CWndGuild*)g_WndMng.GetWndBase( APP_GUILD );
		if( pWndGuild )
		{
			pWndGuild->m_WndGuildTabInfo.UpdateData();
			pWndGuild->m_WndGuildTabMember.UpdateData();
		}
	}	
}
#endif // __ADDNEWGUILD

void CDPClient::OnGuildMemberLogin( CAr & ar )
{
	BYTE nLogin;
	u_long uPlayerId, uMultiNo;
	ar >> nLogin >> uPlayerId >> uMultiNo;
    if(ar.IsOverrun()||nLogin>1||!uPlayerId)return;

	if( g_pPlayer )
	{
		CGuild* pGuild = g_pPlayer->GetGuild();
		if( pGuild && pGuild->IsMember( uPlayerId ) )
		{
			TRACE( "OnGuildMemberLogin\n" );
			CGuildMember* pMember	= pGuild->GetMember( uPlayerId );
			pMember->m_nLogin = nLogin;
			pMember->m_nMultiNo = uMultiNo;

			CWndGuild* pWndGuild = (CWndGuild*)g_WndMng.GetWndBase( APP_GUILD );
			if( pWndGuild )
				pWndGuild->m_WndGuildTabMember.UpdateData();
		}
	}
}

void CDPClient::OnGuldMyGameJoin( CAr & ar )
{
	int		nMaxLoginGuild;
	u_long  uLoginPlayerIdGuild[ 200 ];
	u_long  uLoginGuildMulti[ 200 ];

	nMaxLoginGuild = 0;
	memset( uLoginPlayerIdGuild, 0, sizeof(uLoginPlayerIdGuild) );
	memset( uLoginGuildMulti, 0, sizeof(uLoginGuildMulti) );

	ar >> nMaxLoginGuild;
	ar.Read( uLoginPlayerIdGuild, sizeof( u_long ) * nMaxLoginGuild );
	ar.Read( uLoginGuildMulti, sizeof( u_long ) * nMaxLoginGuild );
	BOOL bGetInfo = FALSE;
	if( g_pPlayer )
	{
		CGuild* pGuild = g_pPlayer->GetGuild();
		if( pGuild )
		{
			bGetInfo = TRUE;
			CGuildMember* pGuildMember;
			int i = 0;
for( i = 0 ; i < nMaxLoginGuild ; ++i )
			{
				pGuildMember = pGuild->GetMember( uLoginPlayerIdGuild[ i ] );
				if( pGuildMember )
				{
					pGuildMember->m_nLogin = 1;
					pGuildMember->m_nMultiNo = uLoginGuildMulti[ i ];
				}
			}

			CWndGuild* pWndGuild = (CWndGuild*)g_WndMng.GetWndBase( APP_GUILD );
			if( pWndGuild )
			{
				pWndGuild->m_WndGuildTabInfo.UpdateData();
				pWndGuild->m_WndGuildTabMember.UpdateData();
			}
		}
	}

	if( bGetInfo == FALSE )
	{
		m_nMaxLoginGuild = nMaxLoginGuild;
		memcpy( m_uLoginPlayerIdGuild, uLoginPlayerIdGuild, sizeof(uLoginPlayerIdGuild) );
		memcpy( m_uLoginGuildMulti, uLoginGuildMulti, sizeof(uLoginGuildMulti) );
	}
}

void CDPClient::OnGuildError( CAr & ar )
{
	int nError;
	ar >> nError;

	switch( nError )
	{
	case 1:
		{
			g_WndMng.PutString( prj.GetText(TID_GAME_COMOVERLAPNAME), NULL, prj.GetTextColor( TID_GAME_COMOVERLAPNAME ) );
			break;
		}
	case 2:
		{
			g_WndMng.PutString( prj.GetText(TID_GAME_GUILDONLYNUMBER), NULL, prj.GetTextColor( TID_GAME_GUILDONLYNUMBER ) );
			break;			
		}
	default:
		break;
	}
}

void CDPClient::OnGuildInvite( CAr & ar )
{
	u_long idGuild;
	ar >> idGuild;
#ifdef __GUILD0712
	u_long idMaster;
	ar >> idMaster;
#endif	// __GUILD0712

	CGuild* pGuild	= g_GuildMng.GetGuild( idGuild );
	if( pGuild )
	{
		g_WndMng.m_pWndGuildConfirm = new CWndGuildConfirm;
		g_WndMng.m_pWndGuildConfirm->Initialize( NULL, APP_GUILD_INVATE );

#ifdef __GUILD0712
		g_WndMng.m_pWndGuildConfirm->m_idMaster = idMaster;
#else	// __GUILD0712
		g_WndMng.m_pWndGuildConfirm->m_idMaster = pGuild->m_idMaster;
#endif	// __GUILD0712
//		g_WndMng.m_pWndGuildConfirm->m_idPlayer = g_pPlayer->m_idPlayer;
	}
}

void CDPClient::OnAllGuilds( CAr & ar )
{
	g_GuildMng.Serialize( ar, TRUE );
}

// 길드 멤버 호칭
void CDPClient::SendGuildMemberLv( u_long idMaster, u_long idPlayer, int nMemberLv )
{
	BEFORESENDSOLE( ar, PACKETTYPE_GUILD_MEMBER_LEVEL, DPID_UNKNOWN );
	ar << idMaster << idPlayer << nMemberLv;
	SEND( ar, this, DPID_SERVERPLAYER );
}

#ifdef __ADDNEWGUILD
void CDPClient::SendGuildClass( u_long idMaster, u_long idPlayer, BYTE nFlag )
{
	if( idMaster != idPlayer )
	{
		BEFORESENDSOLE( ar, PACKETTYPE_GUILD_CLASS, DPID_UNKNOWN );
		ar << nFlag;		// UP : 1, DOWN : 0
		ar << idMaster << idPlayer;
		SEND( ar, this, DPID_SERVERPLAYER );
	}
}

void CDPClient::SendGuildNickName( u_long idPlayer, LPCTSTR strNickName )
{
	BEFORESENDSOLE( ar, PACKETTYPE_GUILD_NICKNAME, DPID_UNKNOWN );
	ar << g_pPlayer->m_idPlayer << idPlayer;
	ar.WriteString( strNickName );
	SEND( ar, this, DPID_SERVERPLAYER );
}
#endif // __ADDNEWGUILD



// 길드로고를 변경한다.
void CDPClient::SendGuildLogo( DWORD dwLogo )
{
	BEFORESENDSOLE( ar, PACKETTYPE_NW_GUILDLOGO, DPID_UNKNOWN );
	ar << dwLogo;
	SEND( ar, this, DPID_SERVERPLAYER );
}

// 길드에 PXP나 페냐를 공헌한다.
// PXP를 공헌하는 경우 - cbPxpCount = 1, nGold = 0
// 페냐를 공헌하는 경우 - cbPxpCount = 0, nGold = 공헌량 
// 아이템을 공헌하는 경우 - cbItemFlag = 1
//void CDPClient::SendGuildContribution( BYTE cbPxpCount, int nGold, BYTE cbItemID, BYTE cbItemNum )
void CDPClient::SendGuildContribution( BYTE cbPxpCount, int nGold, BYTE cbItemFlag )
{
	ASSERT( cbPxpCount == 0 || cbPxpCount == 1 );
	ASSERT( nGold >= 0 );

	BEFORESENDSOLE( ar, PACKETTYPE_NW_GUILDCONTRIBUTION, DPID_UNKNOWN );
	ar << cbPxpCount << nGold;
#ifdef __GUILD_CONTRIBUTEITEM
//	ar << cbItemID << cbItemNum;
	ar << cbItemFlag;
#endif

	SEND( ar, this, DPID_SERVERPLAYER );
}

// 길드 공지사항을 변경한다.
void CDPClient::SendGuildNotice( const char* szNotice )
{
	ASSERT( szNotice );

	BEFORESENDSOLE( ar, PACKETTYPE_NW_GUILDNOTICE, DPID_UNKNOWN );
	ar.WriteString( szNotice );
	SEND( ar, this, DPID_SERVERPLAYER );
}

// 길드 권한설정 변경
void CDPClient::SendGuildAuthority( u_long uGuildId, DWORD dwAuthority[] )
{
	BEFORESENDSOLE( ar, PACKETTYPE_GUILD_AUTHORITY, DPID_UNKNOWN );
	ar << g_pPlayer->m_idPlayer << uGuildId;
	
	ar.Write( dwAuthority, sizeof(DWORD) * MAX_GM_LEVEL );

	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendGuilPenya( u_long uGuildId, DWORD dwType, DWORD dwSendPenya )
{
	BEFORESENDSOLE( ar, PACKETTYPE_GUILD_PENYA, DPID_UNKNOWN );
	ar << g_pPlayer->m_idPlayer << uGuildId;
	ar << dwType << dwSendPenya;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendGuildSetName( LPCTSTR szName )
{
	BEFORESENDSOLE( ar, PACKETTYPE_GUILD_SETNAME, DPID_UNKNOWN );
	ar << g_pPlayer->m_idPlayer << g_pPlayer->m_idGuild;
	ar.WriteString( szName );
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendGuildRank( DWORD nVer )
{
	BEFORESENDSOLE( ar, PACKETTYPE_REQUEST_GUILD_RANKING, DPID_UNKNOWN );
	ar << nVer;
	SEND( ar, this, DPID_SERVERPLAYER );
}

/*
// 길드로고가 변경된 경우 호출된다.
void CDPClient::OnGuildLogo( OBJID objid, CAr & ar )
{
	DWORD dwLogo;
	ar >> dwLogo;

	CMover* pMover	= prj.GetMover( objid );
	if( IsValidObj( pMover ) ) 
	{
		CGuild* pGuild	= g_GuildMng.GetGuild( pMover->m_idGuild );
		if( pGuild )
			pGuild->m_dwLogo = dwLogo;
	}
}
*/

// 길드로고가 변경된 경우 호출된다.
void CDPClient::OnGuildLogo( CAr & ar )
{
	DWORD dwLogo;
	u_long idGuild;
	ar >> idGuild >> dwLogo;

	CGuild* pGuild	= g_GuildMng.GetGuild( idGuild );
	if( pGuild == NULL )
		return;

	pGuild->m_dwLogo = dwLogo;
}

void CDPClient::UpdateGuildWnd()
{
	CWndGuild* pWndGuild = (CWndGuild*)g_WndMng.GetWndBase( APP_GUILD );
	if( pWndGuild )
	{
		pWndGuild->m_WndGuildTabInfo.UpdateData();
		pWndGuild->m_WndGuildTabMember.UpdateData();
	}	 
}

// 공헌에 의해서 공헌도와 레벨이 변경된 경우 호출된다.
void CDPClient::OnGuildContribution( CAr & ar )
{
	CONTRIBUTION_CHANGED_INFO info;
	ar >> info;

	CGuild* pGuild	= g_GuildMng.GetGuild( info.idGuild );
	if( pGuild == NULL )
		return;

	if( info.nGuildLevel > pGuild->m_nLevel )
	{
		g_WndMng.PutString( prj.GetText(TID_GAME_GUILDLEVELUP), NULL, prj.GetTextColor(TID_GAME_GUILDLEVELUP) );
		//g_WndMng.PutString( "길드의 레벨이 올랐습니다.", NULL, 0xff99cc00 );
	}
	
	pGuild->SetContribution( info );
	UpdateGuildWnd();
}

// 투표추가 응답 
void CDPClient::OnGuildAddVote( CAr & ar )
{
	VOTE_INSERTED_INFO info;
	ar >> info;

	CGuild* pGuild	= g_GuildMng.GetGuild( info.idGuild );
	if( pGuild == NULL )
		return;
	
	if( info.idVote )
	{
#ifdef __NEWGUILD
		// 투표추가 성공 
		pGuild->AddVote( info );
		
		CWndGuildVote* pWndGuildVote = (CWndGuildVote*)g_WndMng.GetWndBase( APP_GUILD_VOTE );
		if( pWndGuildVote )
		{
			CWndComboBox* pCombo = (CWndComboBox*)pWndGuildVote->GetDlgItem(WIDC_COMBOBOX1);

			pCombo->ResetContent();

			list <CGuildVote*>::iterator it = pGuild->m_votes.begin();
			
			int nIndex = -1;
			
			for ( ; it != pGuild->m_votes.end() ; ++it )
			{
				nIndex = pCombo->AddString( (*it)->GetTitle() );
				pCombo->SetItemData( nIndex, (*it)->GetID() );
			}

			pCombo->SetCurSel(nIndex);
			pWndGuildVote->SelChange( pGuild, nIndex );
		}	 
#endif
		
	}
	else
	{
		// 투표추가 에러. ( 마스터만 이 응답 패킷을 받는다. )
	}
}

// 투표삭제, 종료, 투표하기 응답 
void CDPClient::OnGuildModifyVote( CAr & ar )
{
	u_long idVote;
	BYTE cbOperation;
	BYTE cbExtra;

	ar >> idVote;
	ar >> cbOperation;
	ar >> cbExtra;

	CGuild* pGuild = g_pPlayer->GetGuild();
	if( pGuild == NULL )
		return;

	pGuild->ModifyVote( idVote, cbOperation, cbExtra );
	
	CGuildVote* pGuildVote = pGuild->FindVote( idVote );

	CWndGuildVote* pWndGuildVote = (CWndGuildVote*)g_WndMng.GetWndBase(APP_GUILD_VOTE);

	if( pWndGuildVote )
	{
		pWndGuildVote->SetCount( pGuildVote->GetVoteSelect(0).cbCount, pGuildVote->GetVoteSelect(1).cbCount, 
			pGuildVote->GetVoteSelect(2).cbCount, pGuildVote->GetVoteSelect(3).cbCount );
	}
}

// 공지사항을 변경하면 호출된다.
void CDPClient::OnGuildNotice( CAr & ar )
{
	u_long idGuild;
	char szNotice[MAX_BYTE_NOTICE];
	ar >> idGuild;
	ar.ReadString( szNotice );

	CGuild* pGuild	= g_GuildMng.GetGuild( idGuild );
	if( pGuild == NULL )
		return;

	pGuild->SetNotice( szNotice );

	// 길드의 공지사항이 업데이트 되었습니다. 길드창에서 확인해주세요.
	g_WndMng.PutString( prj.GetText( TID_GAME_GUILDNOTICEUPDATE ), NULL, prj.GetTextColor( TID_GAME_GUILDNOTICEUPDATE ) );

	CWndGuild* pWndGuild = (CWndGuild*)g_WndMng.GetWndBase( APP_GUILD );
	if( pWndGuild )
		pWndGuild->m_WndGuildTabInfo.UpdateData();
}

void CDPClient::OnGuildAuthority( CAr & ar )
{
	DWORD dwAuthority[MAX_GM_LEVEL];

	ar.Read( dwAuthority, sizeof(dwAuthority) );
    if(ar.IsOverrun()||!g_pPlayer)return;
	
	CGuild* pGuild = g_pPlayer->GetGuild();
	if( pGuild )
	{
		memcpy( pGuild->m_adwPower, dwAuthority, sizeof(pGuild->m_adwPower) );

		CWndGuild* pWndGuild = (CWndGuild*)g_WndMng.GetWndBase( APP_GUILD );
		if( pWndGuild )
			pWndGuild->m_WndGuildTabApp.UpdateData();

		g_WndMng.PutString( prj.GetText( TID_GAME_GUILDCHGWARRANT ), NULL, prj.GetTextColor( TID_GAME_GUILDCHGWARRANT ) );
	}
}

void CDPClient::OnGuildPenya( CAr & ar )
{
	DWORD dwType, dwPenya;

	ar >> dwType >> dwPenya;
    if(ar.IsOverrun()||!g_pPlayer||!PartyGuildLifecycleV1::GuildSalary(dwType,dwPenya))return;

	CGuild* pGuild = g_pPlayer->GetGuild();
	if( pGuild )
	{
		pGuild->m_adwPenya[dwType] = dwPenya;
		
		CWndGuild* pWndGuild = (CWndGuild*)g_WndMng.GetWndBase( APP_GUILD );
		if( pWndGuild )
		{
			pWndGuild->m_WndGuildTabInfo.UpdateData();
			pWndGuild->m_WndGuildTabApp.SetPenya();
		}

		g_WndMng.PutString( prj.GetText( TID_GAME_GUILDCHGPAY ), NULL, prj.GetTextColor( TID_GAME_GUILDCHGPAY ) );
	}
}

void CDPClient::OnGuildRealPenya( CAr & ar )
{
	int nGoldGuild, nType;
	ar >> nGoldGuild >> nType;
	CGuild* pGuild = g_pPlayer->GetGuild();
	if( pGuild )
	{
		pGuild->m_nGoldGuild = nGoldGuild;
		
		CWndGuild* pWndGuild = (CWndGuild*)g_WndMng.GetWndBase( APP_GUILD );
		if( pWndGuild )
		{
			pWndGuild->m_WndGuildTabInfo.UpdateData();
		}
		
		if( 0 < pGuild->m_adwPenya[ nType ] )
		{
			CString str;
			str.Format( prj.GetText( TID_GAME_GUILD_PAYTAKE ), pGuild->m_adwPenya[ nType ] );
			g_WndMng.PutString( (LPCTSTR)str, NULL, prj.GetTextColor( TID_GAME_GUILD_PAYTAKE ) );
		}
	}
}

void CDPClient::OnGuildChangeJobLevel( CAr & ar )
{
	u_long uidPlayer;
	LONG nJob, nLevel;
	ar >> uidPlayer >> nJob >> nLevel;
	CGuild* pGuild = g_pPlayer->GetGuild();
	if( pGuild )
	{
		CGuildMember* pGuildMemeber = pGuild->GetMember( uidPlayer );

		if( pGuildMemeber )
		{
			pGuildMemeber->m_nJob = nJob;
			pGuildMemeber->m_nLevel = nLevel;

			CWndGuild* pWndGuild = (CWndGuild*)g_WndMng.GetWndBase( APP_GUILD );
			if( pWndGuild )
			{
				pWndGuild->m_WndGuildTabMember.UpdateData();
			}
		}
	}
}

void CDPClient::OnGuildSetName( CAr & ar )
{
	u_long idGuild;
	char szName[ MAX_G_NAME ];
	ar >> idGuild;
	ar.ReadString(szName,sizeof(szName));
    if(ar.IsOverrun())return;

	CGuild* pGuild = g_GuildMng.GetGuild( idGuild );
	if( pGuild )
	{
		CString str;

		str.Format( prj.GetText(TID_GAME_GUILDNAMECHG), pGuild->m_szGuild, szName );

		if(!g_GuildMng.SetName(pGuild,szName))return;

		g_WndMng.PutString( str );
		
		CWndGuild* pWndGuild = (CWndGuild*)g_WndMng.GetWndBase( APP_GUILD );
		if( pWndGuild )
		{
			pWndGuild->m_WndGuildTabInfo.UpdateData();
		}
		
	}		
}

#endif	// __NEWGUILD

#if defined(__NEWGUILD) && defined(__H0621_GUILDRANK__)
void CDPClient::OnGuildRank( CAr & ar )
{
	CGuildRank::Instance()->Serialize( ar );
	// 길드 랭크를 받아오는곳

	// 받아오면 업데이트 시켜줘야 함

/*	if( g_WndMng.m_pWndRankGuild )
	{
//		SAFE_DELETE( g_WndMng.m_pWndRankGuild );
//		g_WndMng.m_pWndRankGuild = new CWndRankGuild;
		g_WndMng.m_pWndRankGuild->Initialize( &g_WndMng, APP_RANK_GUILD );
		g_WndMng.m_pWndRankGuild->m_WndRankTabBest.UpdateData();
		g_WndMng.m_pWndRankGuild->m_WndRankTabUnited.UpdateData();
		g_WndMng.m_pWndRankGuild->m_WndRankTabPenya.UpdateData();
	}
	
	if( g_WndMng.m_pWndRankInfo )
	{
		//	SAFE_DELETE( g_WndMng.m_pWndRankInfo );
		//	g_WndMng.m_pWndRankInfo = new CWndRankInfo;
		g_WndMng.m_pWndRankInfo->Initialize( &g_WndMng, APP_RANK_INFO );
		g_WndMng.m_pWndRankInfo->m_WndRankInfoTabLevel.UpdateData();
		g_WndMng.m_pWndRankInfo->m_WndRankInfoTabPlayTime.UpdateData();
	}

	if( g_WndMng.m_pWndRankWar )
	{
		//	SAFE_DELETE( g_WndMng.m_pWndRankWar );
		//	g_WndMng.m_pWndRankWar = new CWndRankWar;
		g_WndMng.m_pWndRankWar->Initialize( &g_WndMng, APP_RANK_WAR );
		g_WndMng.m_pWndRankWar->m_WndRankWarTabGiveUp.UpdateData();
		g_WndMng.m_pWndRankWar->m_WndRankWarTabLose.UpdateData();
		g_WndMng.m_pWndRankWar->m_WndRankWarTabWin.UpdateData();
	}
*/
}
#endif

void CDPClient::SendQueryPlayerString( u_long idPlayer, BYTE nQuery )
{
	BEFORESENDSOLE( ar, PACKETTYPE_QUERYPLAYERSTRING, DPID_UNKNOWN );
	ar << idPlayer << nQuery;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::OnSetState( CAr & ar )
{
	ar >> g_pPlayer->m_nStr >> g_pPlayer->m_nSta >> g_pPlayer->m_nDex >> g_pPlayer->m_nInt;
	ar >> g_pPlayer->m_nRemainLP >> g_pPlayer->m_nRemainGP;
}

void CDPClient::OnCmdSetSkillLevel( CAr & ar )
{
	DWORD dwSkill;
	DWORD dwSkillLevel;
	ar >> dwSkill >> dwSkillLevel;

	LPSKILL pSkill = g_pPlayer->GetSkill( dwSkill );
	if( pSkill )
	{
		pSkill->dwExp = 0;
		pSkill->dwLevel = dwSkillLevel;
		ItemProp* pSkillProp = prj.GetSkillProp( pSkill->dwSkill );
		if( pSkillProp )
		{
			if( dwSkillLevel == pSkillProp->dwExpertMax )
			{
				pSkill->bStop = FALSE;
			}
		}

		g_pPlayer->PutLvUpSkillName_2( dwSkill );

		CWndSkillTreeEx* pSkillTree = (CWndSkillTreeEx*)g_WndMng.GetWndBase( APP_SKILL );
		
		if( pSkillTree )
			pSkillTree->InitItem(g_pPlayer->GetJob(), g_pPlayer->m_aJobSkill );
#ifdef __V050322_CACHEQUEST
		CWndQuest* pWndQuest = (CWndQuest*)g_WndMng.GetApplet( APP_QUEST );
		if( pWndQuest )  pWndQuest->UpdateText();
#endif // __V050322_CACHEQUEST
	}
}

void CDPClient::OnQueryPlayerString( CAr & ar )
{
	u_long idPlayer;
	char lpszPlayer[MAX_PLAYER];
	BYTE nQuery;
	ar >> idPlayer;
	ar.ReadString( lpszPlayer );
	ar >> nQuery;

	if( NULL == prj.GetPlayerString( idPlayer ) )
		prj.SetPlayerID( idPlayer, lpszPlayer );
#ifdef __NEWGUILD
	if( nQuery == QPS_GUILD_MASTER )
	{
		CWndGuild* pWndGuild	= (CWndGuild*)g_WndMng.GetWndBase( APP_GUILD );

		if( pWndGuild )
		{
			CWndBase *pWndText;
			
			pWndText = pWndGuild->m_WndGuildTabInfo.GetDlgItem(WIDC_GUILDMASTER);

			pWndText->SetTitle(lpszPlayer);
		}
	}
	else if( nQuery == QPS_GUILD_MEMBER )
	{
		CWndGuild* pWndGuild	= (CWndGuild*)g_WndMng.GetWndBase( APP_GUILD );
		
		if( pWndGuild )
		{
			CMover* pMover = prj.GetUserByID(idPlayer);

			if( pMover )
			{
				CGuild* pGuild = pMover->GetGuild();

				if( pGuild )
					pWndGuild->m_WndGuildTabMember.m_nMax = pGuild->m_mapPMember.size();
			}

			int i = 0;
for( i = 0; i < pWndGuild->m_WndGuildTabMember.m_nMax; i++ )
				if( pWndGuild->m_WndGuildTabMember.m_aList[i].idPlayer == idPlayer )
					lstrcpy( pWndGuild->m_WndGuildTabMember.m_aList[i].szName, lpszPlayer );
		}
	}
#endif	// __NEWGUILD
}

void CDPClient::SendActionPoint( int nAP )
{
	BEFORESENDSOLE( ar, PACKETTYPE_SEND_TO_SERVER_AP, DPID_UNKNOWN );
	if( nAP < 0 )	nAP = 0;
	ar << nAP;
	SEND( ar, this, DPID_SERVERPLAYER );
}
void CDPClient::OnDisguise( OBJID objid, CAr & ar )
{
	DWORD dwMoverIdx;
	ar >> dwMoverIdx;

	CMover* pMover =  prj.GetMover( objid );
	if( IsInvalidObj(pMover) )		return;

#ifdef __V050322_CACHEQUEST
	if( pMover )
	{
		pMover->Disguise( D3DDEVICE, dwMoverIdx );
		CWndQuest* pWndQuest = (CWndQuest*)g_WndMng.GetApplet( APP_QUEST );
		if( pWndQuest )  pWndQuest->UpdateText();
	}
#else // __V050322_CACHEQUEST
//{{AFX
	MoverProp* pMoverProp = prj.GetMoverProp( dwMoverIdx );
	if( pMover && pMoverProp )
	{
		// 기존 모델 파괴 
		if( pMover->m_pModel && pMover->m_pModel->IsAniable() )
			SAFE_DELETE( pMover->m_pModel );
		pMover->SetTypeIndex( D3DDEVICE, OT_MOVER, pMoverProp->dwID );//
		pMover->ResetScale();
		pMover->UpdateLocalMatrix();
		pMover->m_dwMotion = pMover->m_dwMotionOld = -1;
		pMover->SetMotion( MTI_STAND );
	}
//}}AFX
#endif // __V050322_CACHEQUEST
}
void CDPClient::OnNoDisguise( OBJID objid, CAr & ar )
{
#ifdef __V050322_CACHEQUEST
	CMover* pMover =  prj.GetMover( objid );
	if( IsInvalidObj(pMover) )		return;
	if( pMover )
	{
		pMover->NoDisguise( D3DDEVICE );
		CWndQuest* pWndQuest = (CWndQuest*)g_WndMng.GetApplet( APP_QUEST );
		if( pWndQuest )  pWndQuest->UpdateText();
	}
#else // __V050322_CACHEQUEST
//{{AFX
	CMover* pMover =  prj.GetMover( objid );
	if( IsInvalidObj(pMover) )		return;
	// 이미 사람 모양이므로 해제 처리 할 필요 없음. 
	if( pMover->GetIndex() == MI_MALE || pMover->GetIndex() == MI_FEMALE )
		return;
	// 기존 모델 파괴 
	DWORD dwIndex = (pMover->GetSex() == SEX_MALE ? MI_MALE : MI_FEMALE);
	MoverProp* pMoverProp = prj.GetMoverProp( dwIndex );
	if( pMover && pMoverProp )
	{
		// 기존 모델 파괴 
		if( pMover->m_pModel && pMover->m_pModel->IsAniable() )
			SAFE_DELETE( pMover->m_pModel );
		pMover->SetTypeIndex( D3DDEVICE, OT_MOVER, dwIndex );//
		pMover->ResetScale();
		pMover->UpdateLocalMatrix();
		pMover->m_dwMotion = pMover->m_dwMotionOld = -1;
		pMover->SetMotion( MTI_STAND );
		pMover->RedoEquip( !pMover->IsActiveMover() );
	}
//}}AFX
#endif // __V050322_CACHEQUEST
}

void CDPClient::SendPVendorOpen( const char* szVendor )
{
	BEFORESENDSOLE( ar, PACKETTYPE_PVENDOR_OPEN, DPID_UNKNOWN );
	ar.WriteString( szVendor );
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendUnregisterPVendorItem( BYTE iIndex )
{
	BEFORESENDSOLE( ar, PACKETTYPE_UNREGISTER_PVENDOR_ITEM, DPID_UNKNOWN );
	ar << iIndex;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendPVendorClose( OBJID objidVendor )
{
	BEFORESENDSOLE( ar, PACKETTYPE_PVENDOR_CLOSE, DPID_UNKNOWN );
	ar << objidVendor;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendRegisterPVendorItem( BYTE iIndex, BYTE nType, BYTE nId, short nNum, int nCost )
{
	BEFORESENDSOLE( ar, PACKETTYPE_REGISTER_PVENDOR_ITEM, DPID_UNKNOWN );
	ar << iIndex << nType << nId << nNum << nCost;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendQueryPVendorItem( OBJID objidVendor )
{
	BEFORESENDSOLE( ar, PACKETTYPE_QUERY_PVENDOR_ITEM, DPID_UNKNOWN );
	ar << objidVendor;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendBuyPVendorItem( OBJID objidVendor, BYTE nItem, DWORD dwItemId, short nNum )
{
	BEFORESENDSOLE( ar, PACKETTYPE_BUY_PVENDOR_ITEM, DPID_UNKNOWN );
	ar << objidVendor << nItem << dwItemId << nNum;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::OnPVendorOpen( OBJID objid, CAr & ar )
{
	char szPVendor[MAX_VENDORNAME]	= { 0, };
	ar.ReadString( szPVendor );
	CMover* pMover	= prj.GetMover( objid );
	if( IsValidObj( (CObj*)pMover ) )
	{
		strcpy( pMover->m_szPVendor, szPVendor );
		char lpszMessage[ 11 + MAX_VENDORNAME]	= { 0, };

		sprintf( lpszMessage, prj.GetText(TID_GAME_PERSONVENDOR), szPVendor );
		//sprintf( lpszMessage, "[개인상점] %s", szPVendor );

		g_DialogMsg.AddVendorMessage( pMover, lpszMessage, 0xffffffff );
		CWndVendor* pVendor = (CWndVendor*)g_WndMng.GetWndBase(APP_VENDOREX);

		if( pVendor )
		{
			if( pMover->IsActiveMover() )
			{
				CWndEdit* pWndEdit	= (CWndEdit*)pVendor->GetDlgItem( WIDC_EDIT1 );
				pWndEdit->EnableWindow(FALSE);

//				if( g_pPlayer && g_pPlayer->m_pVendor && g_pPlayer != g_pPlayer->m_pVendor )
				SendEnterChattingRoom( pMover->m_idPlayer );
				
				if( pVendor->m_pwndVenderMessage == NULL )
				{
#ifdef __S0113_CLOSECHATTINGROOM
					g_Chatting.m_bState = TRUE;
#endif // __S0113_CLOSECHATTINGROOM
					SAFE_DELETE( pVendor->m_pwndVenderMessage );
					pVendor->m_pwndVenderMessage = new CWndVendorMessage;
					pVendor->m_pwndVenderMessage->Initialize( );
					
					// 개인상점창이 채팅창 보다 앞에 나오게 한다.(기획상)
					pVendor->SetFocus();
				}
			}
		}
	}
}

void CDPClient::OnPVendorClose( OBJID objid, CAr & ar )
{
	BYTE f;
	ar >> f;
	CMover* pMover	= prj.GetMover( objid );
	if( IsValidObj( (CObj*)pMover ) )
	{
		if( pMover == CMover::GetActiveMover()->m_pVendor )
		{
			CMover::GetActiveMover()->m_pVendor	= NULL;
			CWndVendor* pWndVendor	= (CWndVendor*)g_WndMng.GetWndBase( APP_VENDOREX );
			
			if( pWndVendor )
				pWndVendor->Destroy();
		}
		pMover->CloseVd( f );
		if( f )
		{
			g_DialogMsg.RemoveVendorMessage( pMover );
		}
	}
}

void CDPClient::OnUnregisterPVendorItem( OBJID objid, CAr & ar )
{
	BYTE iIndex;
	ar >> iIndex;
	CMover* pMover	= prj.GetMover( objid );
	if( IsValidObj( (CObj*)pMover ) && pMover->IsActiveMover() )
	{
		CItemBase* pItemBase	= pMover->m_apItemVd[iIndex];
		if( pItemBase )
		{
			pItemBase->m_nVend	= 0;
			pItemBase->m_nCost	= 0;
			pMover->m_apItemVd[iIndex]	= NULL;
		}
	}
}

void CDPClient::OnRegisterPVendorItem( OBJID objid, CAr & ar )
{
	BYTE iIndex, nType, nId;
	short nNum;
	int nCost;
	ar >> iIndex >> nType >> nId >> nNum >> nCost;

	CMover* pMover	= prj.GetMover( objid );
	if( IsValidObj( (CObj*)pMover ) && pMover->IsActiveMover() )
	{
		pMover->m_fVending	= TRUE;
		CItemBase* pItemBase	= pMover->GetItemId( nType, nId );
		if( pItemBase )
		{
			pMover->m_apItemVd[iIndex]	= pItemBase;
			pItemBase->m_nVend	= nNum;
			pItemBase->m_nCost	= nCost;
		}
	}
}

void CDPClient::OnPVendorItemNum( OBJID objid, CAr & ar )
{
	BYTE nItem;
	short nVend;
	ar >> nItem >> nVend;
	CMover* pPVendor	= prj.GetMover( objid );
	if( IsValidObj( (CObj*)pPVendor ) )
	{
		CItemBase* pItemBase	= pPVendor->m_apItemVd[nItem];
		if( pItemBase )
		{
			pItemBase->m_nVend	= nVend;
			if( nVend == 0 )
			{
				if( FALSE == pPVendor->IsActiveMover() )
					SAFE_DELETE( pPVendor->m_apItemVd[nItem] );
				pPVendor->m_apItemVd[nItem]		= NULL;
			}
		}
	}
}

void CDPClient::OnPVendorItem( OBJID objid, CAr & ar )
{
	CItemBase* apItemVd[MAX_VENDITEM];
	BYTE bOption = 0;
	ZeroMemory( (void*)apItemVd, sizeof(apItemVd) );

	BYTE nVendorItem, nType, iIndex;
	ar >> nVendorItem;
	int i = 0;
for( i = 0; i < nVendorItem; i++ )
	{
		ar >> iIndex >> nType;
		switch( nType )
		{
			case ITYPE_ITEM:
				{
					apItemVd[iIndex]	= (CItemBase*)new CItemElem;
					( (CItemElem*)apItemVd[iIndex] )->SetAbilityOption(	0 );
					apItemVd[iIndex]->m_nVend	= 0;
#ifdef __J0326
					ar >> ( (CItemElem*)apItemVd[iIndex] )->m_nHitPoint;
#endif	// __J0326
					ar >> bOption;
					( (CItemElem*)apItemVd[iIndex] )->SetAbilityOption( (int)bOption );
//				ar >> (BYTE &)( (CItemElem*)apItemVd[iIndex] )->m_nAbilityOption;
#ifdef __YATTR_TIP
					( (CItemElem*)apItemVd[iIndex] )->m_bItemResist	=
					( (CItemElem*)apItemVd[iIndex] )->m_nResistAbilityOption	= 0;
					ar >> (BYTE &)( (CItemElem*)apItemVd[iIndex] )->m_bItemResist;
					ar >> (BYTE &)( (CItemElem*)apItemVd[iIndex] )->m_nResistAbilityOption;
#endif //__YATTR_TIP
#ifdef __ITEMNUM1025
					short nVend	= 0;
					ar >> nVend;
					apItemVd[iIndex]->m_nVend	= (int)nVend;
#else	// __ITEMNUM1025
					ar >> (BYTE &)apItemVd[iIndex]->m_nVend;
#endif	// __ITEMNUM1025
					break;
				}
			case ITYPE_CARD:	apItemVd[iIndex]	= (CItemBase*)new CCardElem;	break;
			case ITYPE_CUBE:	apItemVd[iIndex]	= (CItemBase*)new CCubeElem;	break;
		}
		apItemVd[iIndex]->m_dwItemType	= nType;
		apItemVd[iIndex]->m_dwItemId	= apItemVd[iIndex]->m_dwObjId	= apItemVd[iIndex]->m_nCost	= 0;
		ar >> apItemVd[iIndex]->m_dwItemId;
		apItemVd[iIndex]->SetTexture();
		
		ar >> (BYTE &)apItemVd[iIndex]->m_dwObjId;
		ar >> apItemVd[iIndex]->m_nCost;
	}

#ifdef __S0113_CLOSECHATTINGROOM
	ar >> g_Chatting.m_bState;
#endif // __S0113_CLOSECHATTINGROOM
	CMover* pPVendor	= prj.GetMover( objid );
	if( IsValidObj( (CObj*)pPVendor ) && pPVendor->IsPlayer() )
	{
		CMover::GetActiveMover()->m_pVendor	= pPVendor;
		memcpy( (void*)pPVendor->m_apItemVd, apItemVd, sizeof(apItemVd) );

		CWndVendor* pWndVendor	= (CWndVendor*)g_WndMng.CreateApplet( APP_VENDOREX );
		
		if( pWndVendor )
		{
//			if( g_pPlayer->m_pVendor && g_pPlayer != g_pPlayer->m_pVendor )
//				SendEnterChattingRoom( g_pPlayer->m_pVendor->m_idPlayer );
			SendEnterChattingRoom( pPVendor->m_idPlayer );

#ifdef __S0113_CLOSECHATTINGROOM
			if( pWndVendor->m_pwndVenderMessage == NULL && g_Chatting.m_bState )
#else // __S0113_CLOSECHATTINGROOM
			if( pWndVendor->m_pwndVenderMessage == NULL )
#endif // __S0113_CLOSECHATTINGROOM
			{
				SAFE_DELETE( pWndVendor->m_pwndVenderMessage );
				pWndVendor->m_pwndVenderMessage = new CWndVendorMessage;
				pWndVendor->m_pwndVenderMessage->Initialize( );
			}
		}	
		
		if( pWndVendor )
			pWndVendor->SetVendor( pPVendor );
	}
	else
	{
		int i = 0;
for( i = 0; i < MAX_VENDITEM; i++ )
			SAFE_DELETE( apItemVd[i] );
	}
}

void CDPClient::OnAddFriendNameReqest( CAr & ar )
{
	u_long uLeader, uMember;
	LONG nLeaderJob;
	BYTE nLeaderSex;
	char szLeaderName[64] = {0,};
	ar >> uLeader >> uMember;
	ar >> nLeaderJob >> nLeaderSex;
	ar.ReadString( szLeaderName );


	if( g_pPlayer == NULL )
		return;

	if( g_Option.m_bMessenger == FALSE )
	{
		SendBlock( 2, g_pPlayer->GetName(), szLeaderName );
		return;
	}

	g_WndMng.m_pWndFriendConfirm = new CWndFriendConFirm;
	g_WndMng.m_pWndFriendConfirm->Initialize();
	g_WndMng.m_pWndFriendConfirm->SetMember( uLeader, g_pPlayer->m_idPlayer, nLeaderJob, nLeaderSex, szLeaderName );
}

void CDPClient::SendSetHair( BYTE nHair, float r, float g, float b )//, int nCost )
{
	BYTE nR, nG, nB;
	nR	= (BYTE)( r * 255.0f );
	nG	= (BYTE)( g * 255.0f );
	nB	= (BYTE)( b * 255.0f );
	BEFORESENDSOLE( ar, PACKETTYPE_SET_HAIR, DPID_UNKNOWN );
	ar << nHair << nR << nG << nB;	// << nCost;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::OnSetHair( OBJID objid, CAr & ar )
{
	BYTE nHair, nR, nG, nB;
	ar >> nHair >> nR >> nG >> nB;
	CMover* pMover	= prj.GetMover( objid );
	if( IsValidObj( (CObj*)pMover ) && pMover->IsPlayer() )
	{
		pMover->SetHair( nHair );
		float r, g, b;
		r	= (float)nR / 255.0f;
		g	= (float)nG / 255.0f;
		b	= (float)nB / 255.0f;

		pMover->SetHairColor( r, g, b );
		
		if( g_pPlayer )
		{
			if( g_pPlayer == pMover )
			{
				if( g_pBipedMesh )
					CMover::UpdateParts( g_pPlayer->GetSex(), g_pPlayer->m_dwSkinSet, g_pPlayer->m_dwFace, g_pPlayer->m_dwHairMesh, g_pPlayer->m_dwHeadMesh, g_pPlayer->m_adwEquipment, g_pBipedMesh, &g_pPlayer->m_Inventory );
			}
		}

	}
}

void CDPClient::OnSkillFlag( CAr & ar )
{
	int nSkill;
	BOOL bFlag;
	ar >> nSkill;
	ar >> bFlag;
	
	LPSKILL pSkill = g_pPlayer->GetSkill( nSkill );
	if( pSkill )
	{
		pSkill->bStop = bFlag;
	}
}

void CDPClient::OnSetSkillState( CAr & ar )
{
#ifdef __XITEMBUFF
	WORD wType, wID;
	DWORD dwLevel, dwTime;
	OBJID	idTarget;
	ar >> idTarget >> wType >> wID >> dwLevel >> dwTime;
#else
	DWORD dwSkill, dwLevel, dwTime;
	OBJID	idTarget;
	ar >> idTarget >> dwSkill >> dwLevel >> dwTime;
#endif

	CMover *pTarget = prj.GetMover( idTarget );
#ifdef __XITEMBUFF
	if( IsValidObj( pTarget ) )
		pTarget->m_SkillState.Set( wType, wID, dwLevel, dwTime );
#else
	if( IsValidObj( pTarget ) )
		pTarget->m_SkillState.Set( dwSkill, dwLevel, dwTime );
#endif
	
}

void CDPClient::SendCreateGuildCloak( void )
{
//	BEFORESENDSOLE( ar, PACKETTYPE_CREATE_GUILDCLOAK, DPID_UNKNOWN );
//	ar << pMover->GetId();
//	SEND( ar, this, DPID_SERVERPLAYER );
	
	SendHdr( PACKETTYPE_CREATE_GUILDCLOAK );
}


#ifdef __J0324
void CDPClient::SendMotion( DWORD dwMotion )
{
	if( g_pPlayer->m_dwReqFlag & REQ_MOTION )
		return;

	g_pPlayer->m_dwReqFlag	|= REQ_MOTION;

	BEFORESENDSOLE( ar, PACKETTYPE_MOTION, DPID_UNKNOWN );
	ar << dwMotion;
	SEND( ar, this, DPID_SERVERPLAYER );
}
#endif	// __J0324

#ifdef __J0323
void CDPClient::SendRepairItem( DWORD* pdwIdRepair )
{
	CMover* pMover	= CMover::GetActiveMover();
	if( pMover )
	{
		BEFORESENDSOLE( ar, PACKETTYPE_REPAIRITEM, DPID_UNKNOWN );
		u_long uOffset	= ar.GetOffset();
		BYTE c	= 0;
		ar << c;

		int i = 0;
for( i = 0; i < MAX_REPAIRINGITEM; i++ )
		{
//			if( pMover->m_adwIdRepair[i] != NULL_ID )
			if( pdwIdRepair[i] != NULL_ID )
			{
				CItemElem* pItemElem = g_pPlayer->m_Inventory.GetAtId( pdwIdRepair[i] );
				if( pItemElem )
				{
					ItemProp* pItemProp	= pItemElem->GetProp();
					if( pItemProp && pItemElem->m_nHitPoint < pItemProp->dwEndurance )
					{
						ar << (BYTE)pdwIdRepair[i];
						c++;
					}
				}
//				ar << (BYTE)pMover->m_adwIdRepair[i];
			}
		}

		if( c > 0 )
		{
			BYTE* lpBuf		= ar.GetBuffer( &nBufSize );
			*( lpBuf + uOffset )	= c;
			Send( (LPVOID)lpBuf, nBufSize, DPID_SERVERPLAYER );
		}
		else
		{
			//수리할것이 없습니다.
			g_WndMng.PutString( prj.GetText( TID_GAME_REPAIR_NO ), NULL, prj.GetTextColor( TID_GAME_REPAIR_NO ) );
		}
	}
}
#endif	// __J0323

void CDPClient::OnTag( OBJID objid, CAr & ar )
{
	g_Neuz.m_nTagCount = 0;
	short m_nCount;
	ar >> m_nCount;
	g_Neuz.m_nTagCount = m_nCount;
	
	int i = 0;
for( i = 0 ; i < g_Neuz.m_nTagCount ; i++ )
	{
		ar.ReadString( g_Neuz.m_strTagName[ i ] );
		ar >> g_Neuz.m_dwtegDate[ i ];
		ar.ReadString( g_Neuz.m_strTagMessage[ i ] );
	}

	if( 0 < g_Neuz.m_nTagCount )
	{
		CString str;
		str.Format( prj.GetText( TID_GAME_MESSNEWNOTE ), g_Neuz.m_nTagCount );
		g_WndMng.PutString( (LPCTSTR)str, NULL, prj.GetTextColor( TID_GAME_MESSNEWNOTE ) );
	}
}

void CDPClient::OnRunScriptFunc( OBJID objid, CAr & ar )
{
	CWndDialog* pWndDialog	= (CWndDialog*)g_WndMng.GetWndBase( APP_DIALOG );
	CMover *pMover = prj.GetMover( objid );

	RunScriptFunc	rsf;
	WORD wFuncType;
	ar >> wFuncType;
	switch ( wFuncType )
	{
		case FUNCTYPE_ADDKEY:
			{
				ar.ReadString( rsf.lpszVal1 );
				ar.ReadString( rsf.lpszVal2 );
				ar >> rsf.dwVal1;
				ar >> rsf.dwVal2;
				if( pWndDialog )
					pWndDialog->AddKeyButton( rsf.lpszVal1, rsf.lpszVal2, rsf.dwVal1, rsf.dwVal2 );
				break;
			}
		case FUNCTYPE_REMOVEKEY:
			{
				ar.ReadString( rsf.lpszVal1 );
				if( pWndDialog )
					pWndDialog->RemoveKeyButton( rsf.lpszVal1 );
				break;
			}
		case FUNCTYPE_REMOVEALLKEY:
			{
				if( pWndDialog )
					pWndDialog->RemoveAllKeyButton();
				break;
			}
		case FUNCTYPE_ADDANSWER:
			{
				ar.ReadString( rsf.lpszVal1 );
				ar.ReadString( rsf.lpszVal2 );
				ar >> rsf.dwVal1;
				ar >> rsf.dwVal2;
				if( pWndDialog )
					pWndDialog->AddAnswerButton( rsf.lpszVal1, rsf.lpszVal2, rsf.dwVal1, rsf.dwVal2 );
				break;
			}
		case FUNCTYPE_SAY:
			{
				ar.ReadString( rsf.lpszVal1 );
				ar >> rsf.dwVal2; // quest
				if( pWndDialog )
					pWndDialog->Say( rsf.lpszVal1, rsf.dwVal2 );
				TRACE( "FUNCTYPE_SAY, %s\n", rsf.lpszVal1 );
				break;
			}
/*
#ifdef __V050322_CACHEQUEST
		case FUNCTYPE_SAYQUEST:
			{
				ar.ReadString( rsf.lpszVal1 );
				ar >> rsf.dwVal2; // quest
				if( pWndDialog )
					pWndDialog->SayQuest( rsf.lpszVal1, rsf.dwVal2 );
				TRACE( "FUNCTYPE_SAYQUEST, %s\n", rsf.lpszVal1 );
				break;
			}
#endif // __V050322_CACHEQUEST
*/
		case FUNCTYPE_SETMARK:
		case FUNCTYPE_GOMARK:
			{
				if( pWndDialog )
					pWndDialog->MakeKeyButton();
				break;
			}
		case FUNCTYPE_EXIT:
			{
				if( pWndDialog )
					pWndDialog->Destroy();
				break;
			}
		case FUNCTYPE_CREATEGUILD:
			{
#ifdef __NEWGUILD
				// window
#endif	// __NEWGUILD
				break;
			}
		case FUNCTYPE_DESTROYGUILD:
			{
#ifdef __NEWGUILD
				// window
#endif	// __NEWGUILD
				break;
			}
		case FUNCTYPE_ENDSAY:
			break;
		case FUNCTYPE_INITSTAT:
			{
				ar >> rsf.dwVal1;
				CMover* pMover	= CMover::GetActiveMover();
				if( IsValidObj( (CObj*)pMover ) )
				{
					pMover->SetStr( 15 );
					pMover->SetInt( 15 );
					pMover->SetDex( 15 );
					pMover->SetSta( 15 );
					pMover->m_nRemainGP	= (long)rsf.dwVal1;
				}
				break;
			}
#ifdef __S0414_INITSTAT
		case FUNCTYPE_INITSTR:
			{
				ar >> rsf.dwVal1;
				CMover* pMover	= CMover::GetActiveMover();
				if( IsValidObj( (CObj*)pMover ) )
				{
					pMover->SetStr( 15 );
					pMover->m_nRemainGP	= (long)rsf.dwVal1;
				}
				break;
			}
		case FUNCTYPE_INITSTA:
			{
				ar >> rsf.dwVal1;
				CMover* pMover	= CMover::GetActiveMover();
				if( IsValidObj( (CObj*)pMover ) )
				{
					pMover->SetSta( 15 );
					pMover->m_nRemainGP	= (long)rsf.dwVal1;
				}
				break;
			}
		case FUNCTYPE_INITDEX:
			{
				ar >> rsf.dwVal1;
				CMover* pMover	= CMover::GetActiveMover();
				if( IsValidObj( (CObj*)pMover ) )
				{
					pMover->SetDex( 15 );
					pMover->m_nRemainGP	= (long)rsf.dwVal1;
				}
				break;
			}
		case FUNCTYPE_INITINT:
			{
				ar >> rsf.dwVal1;
				CMover* pMover	= CMover::GetActiveMover();
				if( IsValidObj( (CObj*)pMover ) )
				{
					pMover->SetInt( 15 );
					pMover->m_nRemainGP	= (long)rsf.dwVal1;
				}
				break;
			}
#endif // __S0414_INITSTAT
#ifdef __SCRIPTFUNC0917
		case FUNCTYPE_SETNAVIGATOR:
			{
				ar >> rsf.dwVal1;
				ar >> rsf.vPos;
				if( g_WndMng.m_pWndWorld )
				{
					g_WndMng.m_pWndWorld->m_stnv.dwWorldId	= rsf.dwVal1;
					g_WndMng.m_pWndWorld->m_stnv.vPos	= rsf.vPos;
				}
				break;
			}
		case FUNCTYPE_REMOVENAVIGATOR:
			{
				if( g_WndMng.m_pWndWorld )
				{
					g_WndMng.m_pWndWorld->m_stnv.dwWorldId	= 0;
//					g_WndMng.m_pWndWorld->m_stnv.vPos	= D3DXVECTOR3( 0, 0, 0 );
				}
				break;
			}
#endif	// __SCRIPTFUNC0917
#ifdef __J0519
		case FUNCTYPE_QUERYSETPLAYERNAME:
			{
				if( NULL == g_WndMng.m_pWndChangeName )
				{
					g_WndMng.m_pWndChangeName		= new CWndChangeName;
					g_WndMng.m_pWndChangeName->Initialize( &g_WndMng, 0 );
				}
				g_WndMng.m_pWndChangeName->SetData( 0xffff, 1 );
				break;
			}
#endif	// __J0519
#ifdef __J0524
		case FUNCTYPE_QUERYSETGUILDNAME:
		{
			// Open
			break;
		}
#endif	// __J0524
		default:
			break;
	}
}

#ifdef __J0518
void CDPClient::PostPlayerAngle( BOOL f )
{
	m_pa.fValid		= f;
}

void CDPClient::FlushPlayerAngle( void )
{
	if( m_pa.fValid && ( ++m_pa.nCounter % 30 ) == 0 )
	{
//		static	int	i	= 0;
//		TRACE( "FlushPlayerAngle(): %d\n", ++i );
		m_pa.fValid		= FALSE;
		CMover* pPlayer	= CMover::GetActiveMover();
		if( pPlayer )
		{
			if( FALSE == pPlayer->m_pActMover->IsFly() )
				return;
			D3DXVECTOR3 v, vd;
			float f, fAngleX, fAccPower;
			pPlayer->m_pActMover->PresupposePos2( &v, &vd, &f, &fAngleX, &fAccPower, MAX_CORR_SIZE_150 );

			TRACE( "%f\t%f\n", pPlayer->GetAngleX(), fAngleX );
			
			BEFORESENDSOLE( ar, PACKETTYPE_PLAYERANGLE, DPID_UNKNOWN );
#ifdef __J0520
			// 32
			VECTOR v1 = {0}, v2 = {0};
			FVPACK fvp = {0};
			v1.x	= v.x * 100;	v1.y	= v.y * 100;	v1.z	= v.z * 100;
			v2.x	= vd.x * 100;	v2.y	= vd.y * 100;	v2.z	= vd.z * 100;
			fvp.f	= f;	fvp.fAngleX		= fAngleX;	fvp.fAccPower	= fAccPower * 100;	fvp.fTurnAngle	= pPlayer->m_pActMover->m_fTurnAngle * 1000000;
			ar.Write( &v1, sizeof(VECTOR) );	// 8
			ar.Write( &v2, sizeof(VECTOR) );	// 8
			ar.Write( &fvp, sizeof(FVPACK) );	// 8
			ar << g_TickCount.GetTickCount();	// 8
#else	// __J0520
			// 48
			ar << v << vd << f << fAngleX << fAccPower << pPlayer->m_pActMover->m_fTurnAngle;
			ar << g_TickCount.GetTickCount();	//
#endif	// __J0520
#ifdef __BUGFIX_BOT0415
			D3DXVECTOR3 vOut	= pPlayer->GetPos() - v;
			FLOAT d		= D3DXVec3LengthSq( &vOut );
			ar << d;
#endif	// __BUGFIX_BOT0415
			SEND( ar, this, DPID_SERVERPLAYER );
		}
	}
}
#endif	// __J0518


#ifdef __NEWGUILD

// 길드투표를 입력한다.
// szTitle: 제목 
// szQuestion: 질문내용 
// szSelections: 4지선다의 내용 
void CDPClient::SendAddVote( const char* szTitle, const char* szQuestion, const char* szSelections[] )
{
	ASSERT( szTitle );
	ASSERT( szQuestion );
	ASSERT( szSelections );

	BEFORESENDSOLE( ar, PACKETTYPE_NC_ADDVOTE, DPID_UNKNOWN );
	CMover* pMover	= CMover::GetActiveMover();
	ar << pMover->m_idGuild;
	ar << pMover->m_idPlayer;

	ar.WriteString( szTitle );
	ar.WriteString( szQuestion );
	int i = 0;
for( i=0; i<4; ++i )
	{
		ar.WriteString( szSelections[i] );
	}
	SEND( ar, this, DPID_SERVERPLAYER );
}

// idVote - 투표를 취소한다.
void CDPClient::SendRemoveVote( u_long idVote )
{
	ASSERT( idVote );
	
	BEFORESENDSOLE( ar, PACKETTYPE_NC_REMOVEVOTE, DPID_UNKNOWN );
	CMover* pMover	= CMover::GetActiveMover();
	ar << pMover->m_idGuild;
	ar << pMover->m_idPlayer;
	ar << idVote;
	SEND( ar, this, DPID_SERVERPLAYER );
}


// idVote - 투표를 종료시킨다.
void CDPClient::SendCloseVote( u_long idVote )
{
	ASSERT( idVote );

	BEFORESENDSOLE( ar, PACKETTYPE_NC_CLOSEVOTE, DPID_UNKNOWN );
	CMover* pMover	= CMover::GetActiveMover();
	ar << pMover->m_idGuild;
	ar << pMover->m_idPlayer;
	ar << idVote;
	SEND( ar, this, DPID_SERVERPLAYER );
}

// idVote - 투표를한다.
// cbSelection - 투표 선택 
void CDPClient::SendCastVote( u_long idVote, BYTE cbSelection )
{
	ASSERT( idVote );
	ASSERT( cbSelection < 4 );

	BEFORESENDSOLE( ar, PACKETTYPE_NC_CASTVOTE, DPID_UNKNOWN );
	CMover* pMover	= CMover::GetActiveMover();
	ar << pMover->m_idGuild;
	ar << pMover->m_idPlayer;
	ar << idVote;
	ar << cbSelection;
	SEND( ar, this, DPID_SERVERPLAYER );
}
#endif	// __NEWGUILD

#ifdef __SCHOOL0701
void CDPClient::OnSchoolReport( CAr & ar )
{
	SCHOOL_ENTRY school[MAX_SCHOOL];
	ar.Read( school, sizeof(SCHOOL_ENTRY) * MAX_SCHOOL );
#ifdef __SCHOOL0719
	short nElapse;
	ar >> nElapse;
#endif	// __SCHOOL0719

	switch( g_eLocal.GetState( EVE_SCHOOL_BATTLE ) )
	{
#ifndef __SCHOOL0719
//{{AFX
		case SBS_READY:
			{
				// TID_SBEVE_SBSTAY		// 대전 참여자: 학교이름: %s / 참여자 수: %d
				int i = 0;
for( i = 0; i < MAX_SCHOOL; i++ )
				{
					if( lstrlen( school[i].lpName ) > 0 )
					{
						TRACE( "%s\t%d\n", school[i].lpName, school[i].nSize );
						char sReport[260]	= { 0, };
						sprintf( sReport, prj.GetText( TID_SBEVE_SBSTAY ), school[i].lpName, school[i].nSize );
						g_WndMng.PutString( sReport, NULL, 0xffffff99 );
						g_WndMng.PutString( sReport, NULL, prj.GetTextColor( TID_SBEVE_SBSTAY ) );
					}
				}
				break;
			}
		case SBS_START:
			{
				// TID_SBEVE_SBREALTIME		// 현재 생존자: 학교이름: %s / 생존자 수: %d
				int i = 0;
for( i = 0; i < MAX_SCHOOL; i++ )
				{
					if( lstrlen( school[i].lpName ) > 0 )
					{
						TRACE( "%s\t%d\n", school[i].lpName, school[i].nSurvivor );
						char sReport[260]	= { 0, };
						sprintf( sReport, prj.GetText( TID_SBEVE_SBREALTIME ), school[i].lpName, school[i].nSurvivor );
						g_WndMng.PutString( sReport, NULL, 0xffffff99 );
						g_WndMng.PutString( sReport, NULL, prj.GetTextColor( TID_SBEVE_SBREALTIME ) );
					}
				}
				break;
			}
//}}AFX
#endif	// __SCHOOL0719
		case SBS_END:
			{
				int i = 0;
for( i = 0; i < MAX_SCHOOL; i++ )
				{
					if( lstrlen( school[i].lpName ) > 0 && school[i].nSurvivor > 0 )
					{
						TRACE( "%d\t%s\t%d\n", i, school[i].lpName, school[i].nSurvivor );
						char sReport[260]	= { 0, };
						sprintf( sReport, prj.GetText( TID_SBEVE_SBRESULT ), i + 1, school[i].lpName, school[i].nSurvivor );
						g_WndMng.PutString( sReport, NULL, 0xffffff99 );
						g_WndMng.PutString( sReport, NULL, prj.GetTextColor( TID_SBEVE_SBRESULT ) );
					}
				}
				break;
			}
#ifdef __SCHOOL0719
		default:
			{
				int i = 0;
for( i = 0; i < MAX_SCHOOL; i++ )
				{
					if( school[i].nSurvivor )
					{
						/*
						경기 시작 후 시간	학교 이름	생존자	사망자
						경기 시간 %d 분 경과 현재 상황	%s	%d 명	%s 명
						Text ID	TID_SBEVE_SBREALTIME
						*/
						TRACE( "%d\t%s\t%d\t%d\n", nElapse, school[i].lpName, school[i].nSurvivor, school[i].nDead );
						char sReport[260]	= { 0, };
						sprintf( sReport, prj.GetText( TID_SBEVE_SBREALTIME ), nElapse, school[i].lpName, school[i].nSurvivor, school[i].nDead );
						g_WndMng.PutString( sReport, NULL, 0xffffff99 );
						g_WndMng.PutString( sReport, NULL, prj.GetTextColor( TID_SBEVE_SBREALTIME ) );
					}
				}
				break;
			}
#endif	// __SCHOOL0719
	}
}
#endif	// __SCHOOL0701

#ifdef __V050322_CACHEQUEST
void CDPClient::OnRemoveQuest( CAr & ar )
{
	int nRemoveType;
	DWORD dwQuestCancelID;
	ar >> nRemoveType >> dwQuestCancelID;
	if( nRemoveType == 0 )
	{
		//LPQUEST lpQuest = g_pPlayer->GetQuest( dwQuestCancelID );
		QuestProp * pQuestPorp = prj.m_aPropQuest.GetAt( dwQuestCancelID );//lpQuest->m_wId );

		CString str;
		str.Format( prj.GetText(TID_GAME_REMOVEQUEST), pQuestPorp->m_szTitle );
		g_WndMng.PutString( str, NULL, prj.GetTextColor( TID_GAME_REMOVEQUEST ) );

		g_pPlayer->RemoveQuest( dwQuestCancelID );
	}
	else
	if( nRemoveType == 1 )
		g_pPlayer->RemoveAllQuest();
	else
	if( nRemoveType == 2 )
		g_pPlayer->RemoveCompleteQuest();

	CWndQuest* pWndQuest = (CWndQuest*)g_WndMng.GetApplet( APP_QUEST );
	if( pWndQuest )
	{
		pWndQuest->Update();	
	}
}
#else
//{{AFX
#ifdef __S1001_QUESTCANCEL
void CDPClient::OnQuestCancel( CAr & ar )
{
	DWORD dwQuestCancelID;
	ar >> dwQuestCancelID;
	LPQUEST lpQuest = g_pPlayer->GetQuest( dwQuestCancelID );
	if( lpQuest )
	{
		QuestProp * pQuestPorp = prj.m_aPropQuest.GetAt( lpQuest->m_wId );

		CString str;
		str.Format( prj.GetText(TID_GAME_REMOVEQUEST), pQuestPorp->m_szTitle );
		g_WndMng.PutString( str, NULL, prj.GetTextColor( TID_GAME_REMOVEQUEST ) );

		g_pPlayer->RemoveQuest( dwQuestCancelID );
		CWndQuest* pWndQuest = (CWndQuest*)g_WndMng.GetApplet( APP_QUEST );
		if( pWndQuest )
		{
			pWndQuest->Update();	
		}
	}
#endif
}
//}}AFX
#endif // __S1001_QUESTCANCEL

void CDPClient::OnInitSkillPoint( CAr & ar )
{
	DWORD dwSkillPoint;
	ar >> dwSkillPoint;
    if(ar.IsOverrun() || !g_pPlayer)return;
	g_pPlayer->m_dwSkillPoint = dwSkillPoint;
	int i = 0;
for( i = MAX_JOB_SKILL ; i < MAX_SKILL_JOB ; ++i )
	{
		LPSKILL pSkill = (LPSKILL)&g_pPlayer->m_aJobSkill[ i ];
		if( pSkill != NULL )
		{
			pSkill->dwLevel = 1;
			pSkill->dwExp = 0;
		}
	}
    if(g_pPlayer->IsPro() && dwSkillPoint)
    {
        CWndSkillTreeEx* tree=(CWndSkillTreeEx*)g_WndMng.GetWndBase(APP_SKILL);
        if(tree){CString title;title.Format("Skills - %lu PXP left",(unsigned long)dwSkillPoint);tree->SetTitle(title);}
        g_WndMng.PutString("Open Skill Tree and double-click a class skill to spend refunded PXP.");
    }
#ifdef __S050524_SM_ITEM
	g_WndMng.PutString( prj.GetText(TID_GAME_RECCURENCE), NULL, prj.GetTextColor(TID_GAME_RECCURENCE) );
#endif // __S050524_SM_ITEM
}

void CDPClient::OnDoUseSkillPoint( CAr & ar )
{
	if( g_pPlayer == NULL )
		return;

	int nActiveCount = 0;
	SKILL aJobSkill [ MAX_SKILL_JOB ] = { 0 };
	SKILL aJobSkillBonus;
	memset( &aJobSkillBonus, 0, sizeof(SKILL) );
	aJobSkillBonus.dwExp = -1;
	
	int i = 0;
for( i = MAX_JOB_SKILL; i < MAX_SKILL_JOB; i++ ) 
		ar >> aJobSkill[i].dwSkill >> aJobSkill[i].dwLevel;
	
	ar >> aJobSkillBonus.dwSkill >> aJobSkillBonus.dwExp >> aJobSkillBonus.dwLevel >> nActiveCount;
    if(ar.IsOverrun())return;
    if(nActiveCount==SkillRedistributionV1::Incremental)
    {
        const int slot=SkillRedistributionV1::ChangedSlot(g_pPlayer->m_aJobSkill,aJobSkill,
            MAX_JOB_SKILL,MAX_SKILL_JOB,aJobSkillBonus.dwSkill);
        if(slot<MAX_JOB_SKILL || !g_pPlayer->IsPro() ||
            aJobSkillBonus.dwExp>g_pPlayer->m_dwSkillPoint || aJobSkillBonus.dwLevel!=0)return;
        g_pPlayer->m_aJobSkill[slot].dwLevel=aJobSkill[slot].dwLevel;
        g_pPlayer->m_aJobSkill[slot].dwExp=aJobSkillBonus.dwLevel;
        g_pPlayer->m_dwSkillPoint=aJobSkillBonus.dwExp;
        CWndSkillTreeEx* tree=(CWndSkillTreeEx*)g_WndMng.GetWndBase(APP_SKILL);
        if(tree)
        {
            CString title;
            if(g_pPlayer->m_dwSkillPoint)title.Format("Skills - %lu PXP left",(unsigned long)g_pPlayer->m_dwSkillPoint);
            else title="Skills";
            tree->SetTitle(title);
        }
        CString message;message.Format("Skill level increased. Remaining PXP: %lu.",(unsigned long)g_pPlayer->m_dwSkillPoint);
        g_WndMng.PutString(message);
        return;
    }

	// 스킬 레벨 셋팅
	for( i = MAX_JOB_SKILL; i < MAX_SKILL_JOB; i++ ) 
	{		
		LPSKILL lpSkill;
		
		lpSkill = &(g_pPlayer->m_aJobSkill[i]);
		
		if( lpSkill->dwSkill != NULL_ID )
		{
			if( lpSkill->dwSkill == aJobSkill[i].dwSkill )
				lpSkill->dwLevel = aJobSkill[i].dwLevel;
			
			//보너스 스킬 검사하여 셋팅
			if( aJobSkillBonus.dwSkill != -1 )
			//if( nActiveCount > 1 )
			{
				if( aJobSkillBonus.dwExp != NULL_ID )
				{
					if( lpSkill->dwSkill == aJobSkillBonus.dwSkill )
					{
						lpSkill->dwLevel++;
					}
				}
			}
		}
	}	

	g_pPlayer->m_dwSkillPoint = 0;

	CWndSkillTreeEx* pSkillTree = (CWndSkillTreeEx*)g_WndMng.GetWndBase( APP_SKILL );
	
	if( pSkillTree )
	{
		CWndWorld* pWndWorld = (CWndWorld*)g_WndMng.GetWndBase( APP_WORLD );
		if( pWndWorld )
			SAFE_DELETE( pWndWorld->m_pWndReSkillPoint_Text );

		pSkillTree->InitItem(g_pPlayer->GetJob(), g_pPlayer->m_aJobSkill );
		pSkillTree->EnableWindow(TRUE);
	}			
	
	g_WndMng.PutString( prj.GetText(TID_RESKILLPOINT_FINISH), NULL, prj.GetTextColor(TID_RESKILLPOINT_FINISH) );
}

#ifdef __UPGRADEBASE
void CDPClient::SendUpgradeBase( DWORD dwItemId0, DWORD dwItemId1, 
								 DWORD dwItemId2, DWORD dwItemCount2, 
								 DWORD dwItemId3, DWORD dwItemCount3, 
								 DWORD dwItemId4, DWORD dwItemCount4,
								 DWORD dwItemId5, DWORD dwItemCount5, DWORD dwProtectId, DWORD request )
{
	BEFORESENDSOLE( ar, PACKETTYPE_UPGRADEBASE, DPID_UNKNOWN );
	ar << dwItemId0;
	ar << dwItemId1;
	ar << dwItemId2 << dwItemCount2;
	ar << dwItemId3 << dwItemCount3;
	ar << dwItemId4 << dwItemCount4;
	ar << dwItemId5 << dwItemCount5;
	ar << dwProtectId << request;
	SEND( ar, this, DPID_SERVERPLAYER );
}

#endif //__UPGRADEBASE

void CDPClient::SendEnchant( OBJID objid, OBJID objMaterialId )
{
	BEFORESENDSOLE( ar, PACKETTYPE_ENCHANT, DPID_UNKNOWN );
	ar << objid;
	ar << objMaterialId;
	SEND( ar, this, DPID_SERVERPLAYER );
}

// 피어싱한 아템에 적용
void CDPClient::SendUpgradeNpcOpen(OBJID npcId,BYTE mode)
{
    BEFORESENDSOLE(ar,PACKETTYPE_UPGRADE_NPC_OPEN_V1,DPID_UNKNOWN);
    ar << npcId << mode;
    SEND(ar,this,DPID_SERVERPLAYER);
}

void CDPClient::SendPiercingRemoveV1(OBJID item,DWORD itemId,DWORD serial,int slot,DWORD card,DWORD request)
{
    BEFORESENDSOLE(ar,PACKETTYPE_PIERCINGREMOVE_V1,DPID_UNKNOWN);
    ar << item << itemId << serial << slot << card << request;
    SEND(ar,this,DPID_SERVERPLAYER);
}

bool CDPClient::IsOwnLooterPet(CMover* pet) const
{
    // Online movers do not initialize m_dwAIInterface from their resource.
    // Bind the actual non-player mover to the server-issued owner/object IDs.
    if(!IsValidObj(g_pPlayer)||!IsValidObj(pet)||pet==g_pPlayer||pet->IsPlayer()||
       !g_pPlayer->GetWorld()||pet->GetWorld()!=g_pPlayer->GetWorld()||
       !LooterPetSettingsV1::ValidStatus(m_looterStatus,g_pPlayer->m_idPlayer)||
       !m_looterStatus.pet||pet->GetId()!=m_looterStatus.pet)return false;
    MoverProp* prop=pet->GetProp();
    return prop&&prop->dwAI==AII_PET;
}
bool CDPClient::IsHiddenLooterPet(CMover* pet) const
{
    return m_looterHidden&&IsOwnLooterPet(pet);
}
void CDPClient::SetLooterPetHidden(bool hidden)
{
    m_looterHidden=hidden;
    CMover* pet=prj.GetMover(m_looterStatus.pet);
    const bool active=IsOwnLooterPet(pet);
    if(hidden&&active)
    {
        CWorld* world=g_pPlayer->GetWorld();
        if(world->GetObjFocus()==pet)world->SetObjFocus(NULL);
        if(CObj::m_pObjHighlight==pet)CObj::m_pObjHighlight=NULL;
    }
    g_WndMng.PutString(hidden?(active?"Your looter pet is hidden (still looting). Use /showpet to show it.":
             "Pet visibility set to hidden for the next active pet."):
             "Your looter pet is visible.",NULL,0xffeeeeee);
}
void CDPClient::SendLooterPetControlV1(OBJID pet,BYTE action,BYTE value)
{
    if(!g_pPlayer||!pet||pet==NULL_ID)return;
    BEFORESENDSOLE(ar,PACKETTYPE_LOOTER_PET_CONTROL_V1,DPID_UNKNOWN);
    ar<<pet<<action<<value;
    SEND(ar,this,DPID_SERVERPLAYER);
}

void CDPClient::SendPartySummonReplyV1(ULONGLONG token,bool accepted)
{
    if(!token)return;
    BEFORESENDSOLE(ar,PACKETTYPE_PARTY_SUMMON_REPLY_V1,DPID_UNKNOWN);
    ar.Write(&token,sizeof(token));ar<<(BYTE)(accepted?1:0);
    SEND(ar,this,DPID_SERVERPLAYER);
}
void CDPClient::SendGuildRenameV1(DWORD slot,DWORD serial,DWORD guild,const char* previous,const char* desired)
{
    if(!GuildRenameTransactionV1::ItemRouteEnabled||!m_fConn||!IsValidObj(g_pPlayer)||
        !guild||slot>=GuildRenameTransactionV1::PhysicalSlots||!serial||
        !previous||!previous[0]||GuildRenameTransactionV1::Length(previous,48)>=48||
        !GuildRenameTransactionV1::NewName(desired)||GuildRenameTransactionV1::SameName(previous,desired))return;
    BEFORESENDSOLE(ar,PACKETTYPE_QUERYSETGUILDNAME,DPID_UNKNOWN);
    ar << (DWORD)0x314e5247 << slot << serial << guild;
    ar.WriteString(previous);ar.WriteString(desired);
    SEND(ar,this,DPID_SERVERPLAYER);
}
void CDPClient::SendElementChangeV1(DWORD scroll,DWORD scrollSerial,DWORD target,DWORD targetItem,DWORD targetSerial,int part,int oldElement,int oldLevel,int desired)
{
    BEFORESENDSOLE(ar,PACKETTYPE_ELEMENT_CHANGE_V1,DPID_UNKNOWN);
    ar<<scroll<<scrollSerial<<target<<targetItem<<targetSerial<<part<<oldElement<<oldLevel<<desired;
    SEND(ar,this,DPID_SERVERPLAYER);
}

void CDPClient::SendPiercing( OBJID objid1, OBJID objid2, DWORD request )
{
	BEFORESENDSOLE( ar, PACKETTYPE_PIERCING, DPID_UNKNOWN );
	ar << objid1;
	ar << objid2;
	ar << request;
	SEND( ar, this, DPID_SERVERPLAYER );
}

// 피어싱(뚫음)
void CDPClient::SendPiercingSize( OBJID objid1, OBJID objid2, OBJID objid3, DWORD request )
{
	BEFORESENDSOLE( ar, PACKETTYPE_PIERCING_SIZE, DPID_UNKNOWN );
	ar << objid1;
	ar << objid2;
	ar << objid3;
	ar << request;
	SEND( ar, this, DPID_SERVERPLAYER );
}

#ifdef __S1201_NEW_SM_CODE
void CDPClient::SendCommercialElem( DWORD dwItemId, DWORD dwItemId1 )
{
	BEFORESENDSOLE( ar, PACKETTYPE_COMMERCIALELEM, DPID_UNKNOWN );
	ar << dwItemId;
	ar << dwItemId1;
	SEND( ar, this, DPID_SERVERPLAYER );
}
#endif // __S1201_NEW_SM_CODE

#ifdef __XCOLLECT0705
// pObj를 채집할꺼라고 서버로 보냄.
void	CDPClient::SendDoCollect( CObj *pObj )
{
	if( IsInvalidObj(pObj) )	return;
	if( pObj->GetType() != OT_MOVER )	return;

	CMover *pTarget = (CMover *)pObj;
	if( pTarget->IsPlayer() || pTarget->IsLive() )		// 플레이어를 대상으로 했거나 살아있는놈이면 실패.
		return;
	
	BEFORESENDSOLE( ar, PACKETTYPE_DO_COLLECT, DPID_UNKNOWN );
	ar << pTarget->GetId();
	SEND( ar, this, DPID_SERVERPLAYER );
	
}

// objid가 채집을 시작하라고 클라에서 받음.
void	CDPClient::OnDoCollect( OBJID objid, CAr & ar )
{
	OBJID idTarget;
	ar >> idTarget;
	
	CMover *pPlayer = prj.GetMover( objid );
	if( IsValidObj( pPlayer ) ) 
	{
		CMover *pTarget = prj.GetMover( idTarget );
		if( IsValidObj( pTarget ) )
			pPlayer->DoCollect( pTarget );
	}
}

// objid의 채집이 끝남.
void	CDPClient::OnStopCollect( OBJID objid, CAr & ar )
{
	CMover *pPlayer = prj.GetMover( objid );
	if( IsValidObj( pPlayer ) ) 
	{
		pPlayer->m_pActMover->ResetState( OBJSTA_ACTION_ALL );
#ifdef __XUZHU
		g_WndMng.PutString( "Collection stopped." );
#endif
	}
}

#endif // xCollect075




// 액티브 스킬 발동.
void	CDPClient::OnCreateSkillEffect( OBJID objid, CAr & ar )
{
	OBJID idTarget;
	DWORD dwSkill, dwLevel;
	ar >> idTarget >> dwSkill >> dwLevel;
	
	CMover *pAttacker = prj.GetMover( objid );		// 액티브 스킬 발동자.
	if( IsValidObj( pAttacker ) ) 
	{
#ifdef __XSKILL0425
		Message( "OnCreateSkillEffect : 누가 이걸 불렀으....%d %d", dwSkill, dwLevel );
#else
		pAttacker->CreateSkillEffect( idTarget, (int)dwSkill, dwLevel );
#endif
	}
}

// objid가 스턴에 걸림.
void	CDPClient::OnSetStun( OBJID objid, CAr & ar )
{
	DWORD tmMaxTime;
	ar >> tmMaxTime;
	
	CMover *pMover = prj.GetMover( objid );		// 
	if( IsValidObj( pMover ) ) 
	{
		if( tmMaxTime > 0 )
			pMover->SetStun( TRUE, tmMaxTime );
		else
			pMover->SetStun( FALSE );
			
	}
}

// objid의 SendActMsg를 수행
void	CDPClient::OnSendActMsg( OBJID objid, CAr & ar )
{
	int nParam1, nParam2, nParam3;
	OBJMSG dwMsg;
	BOOL	bFly;
	ar >> nParam1;	dwMsg = (OBJMSG)nParam1;
	ar >> bFly;
	ar >> nParam1 >> nParam2 >> nParam3;
	
	CMover *pMover = prj.GetMover( objid );		// 
	if( IsValidObj( pMover ) ) 
	{
		if( bFly == FALSE )
			pMover->m_pActMover->ProcessActMsg1( pMover, dwMsg, nParam1, nParam2, nParam3, 1 );
		else
			pMover->m_pActMover->ProcessActMsg2( pMover, dwMsg, nParam1, nParam2, nParam3, 1 );
	}
}


#if defined(__NEWGUILD) && defined(__H0621_GUILDRANK__)
void	CDPClient::OnRequestGuildRank( CAr & ar )
{
	CGuildRank::Instance()->Serialize( ar );
}
#endif

#ifdef __CHARGEDITEM0728
void CDPClient::OnSexChange( OBJID objid, CAr & ar )
{
	u_short uIndex;
	ar >> uIndex;
	CMover* pMover	= prj.GetMover( objid );
	if( IsValidObj( (CObj*)pMover ) )
	{
		pMover->SetSex( (uIndex==MI_MALE) ? SEX_MALE : SEX_FEMALE );
		if( pMover->m_pModel && pMover->m_pModel->IsAniable() )
			SAFE_DELETE( pMover->m_pModel );
		pMover->SetTypeIndex( D3DDEVICE, OT_MOVER, (DWORD)uIndex );
		pMover->ResetScale();
		pMover->UpdateLocalMatrix();
		pMover->m_dwMotion = pMover->m_dwMotionOld = -1;
		pMover->SetMotion( MTI_STAND );
		pMover->UpdateParts( !pMover->IsActiveMover() );
		if( pMover->IsActiveMover() && g_pBipedMesh )
			CMover::UpdateParts( pMover->GetSex(), pMover->m_dwSkinSet, pMover->m_dwFace, pMover->m_dwHairMesh, pMover->m_dwHeadMesh, pMover->m_adwEquipment, g_pBipedMesh, &pMover->m_Inventory );
	}
}
#endif	// __CHARGEDITEM0728

void CDPClient::OnRemoveSkillInfluence( OBJID objid, CAr & ar )
{
#ifdef __XITEMBUFF
	WORD	wType, wID;
	ar >> wType >> wID;
#else
	DWORD dwSkillInfluence;
	ar >> dwSkillInfluence;
#endif
	
	CMover* pMover	= prj.GetMover( objid );
	if( IsValidObj( (CObj*)pMover ) )
	{
#ifdef __XITEMBUFF
		pMover->m_SkillState.RemoveSkillInfluence( wType, wID );
#else
		pMover->m_SkillState.RemoveSkillInfluence( dwSkillInfluence );
#endif
	}
}

void CDPClient::OnRemoveAllSkillInfluence( OBJID objid, CAr & ar )
{
	CMover* pMover	= prj.GetMover( objid );
	if( IsValidObj( (CObj*)pMover ) )
	{
		pMover->m_SkillState.RemoveAllSkillInfluence();
	}
}


void CDPClient::OnSetScale( OBJID objid, CAr & ar )
{
	float fScalePerscale;
	ar >> fScalePerscale;
	
	CMover* pMover	= prj.GetMover( objid );
	if( TRUE == IsValidObj( pMover ) )
	{
		FLOAT fScale = pMover->m_pModel->m_pModelElem->m_fScale;		// mdlDyna에 있던 scale값이 100%
		fScale *= fScalePerscale;										// 줄어듬.
		pMover->m_fDestScale = fScale;
		pMover->m_fDestScaleSlerp = 1.0f;
	}
}

#ifdef __S0920_CHATTING
void CDPClient::SendEnterChattingRoom( u_long uidChatting )
{
	BEFORESENDSOLE( ar, PACKETTYPE_ENTERCHTTING, DPID_UNKNOWN );
	ar << uidChatting;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendChatting( char * pszChat )
{
	BEFORESENDSOLE( ar, PACKETTYPE_CHATTING, DPID_UNKNOWN );
	ar.WriteString( pszChat );
	SEND( ar, this, DPID_SERVERPLAYER );
}

#ifdef __S0113_CLOSECHATTINGROOM
void CDPClient::SendOpenChattingRoom()
{
	BEFORESENDSOLE( ar, PACKETTYPE_OPENCHATTINGROOM, DPID_UNKNOWN );
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendCloseChattingRoom()
{
	BEFORESENDSOLE( ar, PACKETTYPE_CLOSECHATTINGROOM, DPID_UNKNOWN );
	SEND( ar, this, DPID_SERVERPLAYER );
}
#endif // __S0113_CLOSECHATTINGROOM

void CDPClient::OnChatting( OBJID objid, CAr & ar )
{
	BYTE nType;
	ar >> nType;

	u_long uidPlayer;
	TCHAR szName[MAX_NAME] = {0,};

	switch( nType )
	{
	case CHATTING_NEWCHATTING:
		{
			g_Chatting.m_nSizeofMember = 0;
			int nSize;
			ar >> nSize;
			int i = 0;
for( i = 0 ; i < nSize ; ++i )
			{
				ar >> uidPlayer;
				ar.ReadString( szName );
				g_Chatting.AddChattingMember( uidPlayer, szName );
			}
		}		
		break;
	case CHATTING_ENTERMEMBER:
		{
			ar >> uidPlayer;
			ar.ReadString( szName );
			g_Chatting.AddChattingMember( uidPlayer, szName );

			CWndVendor* pWndVendor = (CWndVendor*)g_WndMng.GetWndBase(APP_VENDOREX);
			
			if(pWndVendor)
			{
				int i = 0;
for( i = 0 ; i < g_Chatting.GetChattingMember() ; ++i )
				{
					if( uidPlayer == g_Chatting.m_idMember[i] )
					{
						if( pWndVendor->m_pwndVenderMessage )
							pWndVendor->m_pwndVenderMessage->AddChattingMemver( g_Chatting.m_szName[i] );
					}
				}
			}				
		}
		break;
	case CHATTING_DELETECHATTING:
		{
			g_Chatting.m_nSizeofMember = 0;
		}
		break;
	case CHATTING_REMOVEMEMBER:
		{
			ar >> uidPlayer;

			CWndVendor* pWndVendor = (CWndVendor*)g_WndMng.GetWndBase(APP_VENDOREX);
			
			if(pWndVendor)
			{
				int i = 0;
for( i = 0 ; i < g_Chatting.GetChattingMember() ; ++i )
				{
					if( uidPlayer == g_Chatting.m_idMember[i] )
					{
						if( pWndVendor->m_pwndVenderMessage )
							pWndVendor->m_pwndVenderMessage->RemoveChattingMemver( g_Chatting.m_szName[i] );
					}
				}
			}		
			
			g_Chatting.RemoveChattingMember( uidPlayer );
		}
		break;
	case CHATTING_CHATTING:
		{
			static	TCHAR	sChat[1024];

			ar >> uidPlayer;
			ar.ReadString( sChat );
			
			CWndVendor* pWndVendor = (CWndVendor*)g_WndMng.GetWndBase(APP_VENDOREX);

			if(pWndVendor)
			{
				int i = 0;
for( i = 0 ; i < g_Chatting.GetChattingMember() ; ++i )
				{
					if( uidPlayer == g_Chatting.m_idMember[i] )
					{
						if( pWndVendor->m_pwndVenderMessage )
							pWndVendor->m_pwndVenderMessage->AddMessage( g_Chatting.m_szName[i], sChat );
					}
				}
				
			}
			// 채팅 
		}
		break;
#ifdef __S0113_CLOSECHATTINGROOM
	case CHATTING_CHATTINGROOMSTATE:
		{
			BOOL bState;
			ar >> bState;
			g_Chatting.m_bState = bState;
			if( bState == FALSE )
			{
				CWndVendor* pVendor = (CWndVendor*)g_WndMng.GetWndBase(APP_VENDOREX);
				if( pVendor )
				{
					if( pVendor->m_pwndVenderMessage != NULL )					
						SAFE_DELETE( pVendor->m_pwndVenderMessage );
				}
			}
		}
		break;
#endif // __S0113_CLOSECHATTINGROOM
	}
}
#endif // __S0920_CHATTING

void CDPClient::SendCommandPlace( BYTE nType )
{
	BEFORESENDSOLE( ar, PACKETTYPE_COMMONPLACE, DPID_UNKNOWN );
	ar << nType;
	SEND( ar, this, DPID_SERVERPLAYER );
}

#ifdef __DUNGEON_1118
void CDPClient::OnCommonPlace( OBJID objid, CAr & ar )
{
	BYTE nType;

	ar >> nType;

	CCommonCtrl* pObj	= (CCommonCtrl*)prj.GetCtrl( objid );

	if( pObj != NULL )
	{
		switch( nType )
		{
		case COMMONPLACE_ACTION:
			pObj->SetActionPlay(); 
			break;
		case COMMONPLACE_ALPHA:
			pObj->m_bAlpha = TRUE;
			break;
		}
	}
}


void CDPClient::OnDoApplySkill( OBJID objid, CAr & ar )
{
	OBJID idTarget;
	DWORD dwSkill, dwLevel;
	ar >> idTarget >> dwSkill >> dwLevel;

	CCtrl* pCtrl	= prj.GetCtrl( objid );
	if( IsValidObj( (CObj*)pCtrl ) )
	{
		ItemProp *pSkillProp;
		AddSkillProp *pAddSkillProp;

		g_pPlayer->GetSkillProp( &pSkillProp, &pAddSkillProp, dwSkill, dwLevel, "OnDoApplySkill" );
/*		ItemProp* pSkill = prj.GetSkillProp(dwSkill);

		if(pSkill == NULL )
			return;

		AddSkillProp* pAddSkill = prj.GetAddSkillProp(pSkill->dwSubDefine, dwLevel);

		if( pAddSkill == NULL )
			return;*/

		CCtrl* pCtrlTarget	= prj.GetCtrl( idTarget );

		if( IsValidObj( (CObj*)pCtrlTarget ) )
		{
			if( pCtrlTarget->GetType() == OT_MOVER )
			{
				pCtrl->DoApplySkill( pCtrlTarget, pSkillProp, pAddSkillProp );
			}
		}
	}
	else
	{

	}
}

void CDPClient::OnCommonSkill( OBJID objid, CAr & ar )
{
	DWORD dwSkill, dwLevel;
	ar >> dwSkill >> dwLevel;
	
	CMover* pMover	= prj.GetMover( objid );
	if( IsValidObj( (CObj*)pMover ) )
	{
		ItemProp* pSkill = prj.GetSkillProp(dwSkill);
		
		if(pSkill == NULL )
			return;
		
		AddSkillProp* pAddSkill = prj.GetAddSkillProp(pSkill->dwSubDefine, dwLevel);
		
		if( pAddSkill == NULL )
			return;

		g_Flash.SetTime( pAddSkill->dwCircleTime, pAddSkill->dwSkillTime, TRUE );
	}
}


#endif //__DUNGEON_1118

#ifdef __S0114_RELOADPRO
void	CDPClient::OnReloadProject( CAr & ar )
{
	g_WndMng.CloseMessageBox();
	g_WndMng.OpenMessageBox( _T( prj.GetText(TID_DB_INSPECTION) ) );
	g_dpLoginClient.DeleteDPObject();

	CWndSelectChar* pWndSelectChar 
		= (CWndSelectChar*)g_WndMng.GetWndBase( APP_SELECT_CHAR );
	if( pWndSelectChar )
	{
		pWndSelectChar->Destroy();
	}
	g_dpCertified.SendCertify( g_Neuz.m_szAccount, g_Neuz.m_szPassword );
#ifdef __USE_NPROTECT
	npgl.Send( (LPCSTR)g_Neuz.m_szAccount );
#endif	// __USE_NPROTECT
	g_WndMng.ObjectExecutor( SHORTCUT_APPLET, APP_LOGIN );
}
#endif // __S0114_RELOADPRO

// Mover를 밀게 하다.
void	CDPClient::OnPushPower( OBJID objid, CAr & ar )
{
	D3DXVECTOR3 vPos;
	FLOAT fAngle, fPushAngle, fPower;
	ar >> vPos;	
	ar >> fAngle;
	ar >> fPushAngle >> fPower;
	
	CMover *pMover = prj.GetMover( objid );		// 
	if( IsValidObj( pMover ) ) 
	{
		pMover->SetPos( vPos );			// 동기화땜에 서버랑 좌표를 일단 맞춤.
		pMover->SetAngle( fAngle );
		AngleToVectorXZ( &pMover->m_pActMover->m_vDeltaE, fPushAngle, fPower );	// 밀리는 힘 설정.
	}
}

// 버프스킬 리셋
void	CDPClient::OnResetBuffSkill( OBJID objid, CAr & ar )
{
	CMover *pPlayer = prj.GetMover( objid );
	if( IsValidObj( pPlayer ) ) 
	{
		pPlayer->m_SkillState.Reset();
	}
}

#ifdef __N_NAVIMARKING_050105
void CDPClient::OnSetNaviPoint( OBJID objid, CAr & ar )
{
	NaviPoint nv;
//	nv.On	= FALSE;
	ar >> nv.Pos;// >> nv.On;

	memset( nv.Name, 0, sizeof( nv.Name ) );
	ar.ReadString( nv.Name );

	nv.objid = objid;
	//	이 시간은 네비게이터에 남아 있는 시간으로 디파인이나 파일로 뺄수도 있을듯하지만 우선 하드 코딩이닷
	nv.Time = 200;
	int tChk = 0;
	for ( int i = 0 ; i < g_pPlayer->m_vOtherPoint.size() ; i++)
	{
		if ( g_pPlayer->m_vOtherPoint[i].objid == nv.objid )
		{
			tChk = 1;
			memcpy( &g_pPlayer->m_vOtherPoint[i], (void *)&nv, sizeof(NaviPoint) );
			break;
		}
	}

	if ( g_pPlayer->m_vOtherPoint.size() < 10 && tChk == 0 )
		g_pPlayer->m_vOtherPoint.push_back( nv );
}

void CDPClient::SendSetNaviPoint( const D3DXVECTOR3 & Pos/*, BOOL On*/, OBJID objidTarget )
{
	BEFORESENDSOLE( ar, PACKETTYPE_SETNAVIPOINT, DPID_UNKNOWN );
	ar << Pos /*<< On*/ << objidTarget;
	SEND( ar, this, DPID_SERVERPLAYER );
}
#endif	// __N_NAVIMARKING_050105

#ifdef __NPP_050308 
// 카오극복을 위한 시련모드 설정을 요청한다.
void CDPClient::SendRecoverChaoMode()
{
	SendHdr( PACKETTYPE_NW_RECOVERCHAO_MODE );
	g_pPlayer->SetRecoverMode();
}

// 현상금 걸기 패킷 
// dwGold: 걸 현상금 
void CDPClient::SendWantedGold( int nGold, LPCTSTR szMsg )
{
	BEFORESENDSOLE( ar, PACKETTYPE_NW_WANTED_GOLD, DPID_UNKNOWN );
	ar << nGold;
	ar.WriteString( szMsg );
	SEND( ar, this, DPID_SERVERPLAYER );
}

// 현상금 리스트 요청 패킷
void CDPClient::SendWantedList()
{
	SendHdr( PACKETTYPE_NW_WANTED_LIST );
}

// 현상범이름 요청 
void CDPClient::SendWantedName()
{
	SendHdr( PACKETTYPE_NW_WANTED_NAME );
}

// 현상범 자세한정보 요청 패킷 
void CDPClient::SendWantedInfo( LPCTSTR szPlayer )
{
	BEFORESENDSOLE( ar, PACKETTYPE_NW_WANTED_INFO, DPID_UNKNOWN );
	ar.WriteString( szPlayer );
	SEND( ar, this, DPID_SERVERPLAYER );
}

// 시련모드가 종료되면 알려준다.
void CDPClient::OnEndRecoverMode( OBJID objid, CAr & ar )
{
	CMover *pPlayer = prj.GetMover( objid );
	if( IsValidObj( pPlayer ) ) 
	{
		pPlayer->SetNotMode( RECOVERCHAO_MODE );

		// 사운드와 이펙트 효과 넣으면 좋겠다..ata2k
	}
}

// 접속 종료시도를 알린다. 
// ( 이 패킷을 보내면, 서버에서 10초후에 접속을 끊는다. )
void CDPClient::SendReqLeave()
{
	SendHdr( PACKETTYPE_REQ_LEAVE );
}

void CDPClient::SendResurrectionOK()
{
	BEFORESENDSOLE( ar, PACKETTYPE_RESURRECTION_OK, DPID_UNKNOWN );
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendResurrectionCancel()
{
	BEFORESENDSOLE( ar, PACKETTYPE_RESURRECTION_CANCEL, DPID_UNKNOWN );
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::SendChangePKPVPMode( DWORD dwMode, int nFlag )
{
	BEFORESENDSOLE( ar, PACKETTYPE_MODE, DPID_UNKNOWN );
	ar << dwMode;
	ar << nFlag;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::OnSetDuel( OBJID objid, CAr & ar )
{
	TRACE( "SNAPSHOTTYPE_SETDUEL\n" );
	int nDuel, nDuelState;
	OBJID idDuelOther;
	OBJID dwObjid;
	u_long idDuelParty;
	
	ar >> dwObjid >> nDuel >> nDuelState >> idDuelOther >> idDuelParty;

	CMover *pPlayer = prj.GetMover( dwObjid );
	if( IsValidObj( pPlayer ) )
	{
		if( pPlayer->IsActiveMover() )
		{
			if( pPlayer->m_nDuel == 1 && nDuel == 0 )	// clear
			{
				CMover* pOther	= prj.GetMover( pPlayer->m_idDuelOther );
				if( IsValidObj( (CObj*)pOther ) )
					pOther->ClearDuel();
			}
		}

		pPlayer->m_nDuel	= nDuel;
		pPlayer->m_nDuelState	= nDuelState;
		pPlayer->m_idDuelOther	= idDuelOther;
		pPlayer->m_idDuelParty	= idDuelParty;
	}
}


void CDPClient::OnUpdatePlayerEnemy( OBJID objid, CAr & ar )
{
	BYTE byType;
	OBJID dwObjid;
	ar >> byType >> dwObjid;
	if( byType == ADD_PLAYER_ENEMY )
	{
		// 적 추가
		DWORD dwLast = g_Neuz.m_NeuzEnemy.Add( dwObjid );
		
		CMover* pMover	= prj.GetMover( dwObjid );		
		if( IsValidObj( pMover ) )
		{
			if( dwLast == 0 || (GetTickCount() - dwLast) > MIN(1) )		//첫타 or 세션이 1분을 지났는가?
				pMover->RenderFlag( ENEMY_PK );
		}
	}
	else
	{
		// 적 해제( 있으면 자동으로 지워짐 )
		g_Neuz.m_NeuzEnemy.Remove( dwObjid );
	}
}


void CDPClient::OnWantedInfo( CAr & ar )
{
	D3DXVECTOR3 vPos;			// 현상범의 위치 
	BYTE		byOnline;		// if online = 1
	DWORD		dwWorldID;		// 월드번호 
	char		szWorld[32];	// 월드설명 

	ar >> vPos;
	ar >> byOnline;
	ar >> dwWorldID;		
	ar.ReadString( szWorld );

	if( byOnline )
	{
		char szBuffer[512] = { 0, };

		CWorld* pWorld = g_pPlayer->GetWorld();

		if( pWorld && dwWorldID == pWorld->GetID() )
		{
			g_WndMng.m_pWndWorld->SetRenderArrowWanted( TRUE, vPos );
//			sprintf( szBuffer, "현상범은 현재 위치(X=%.2f, Y=%.2f, Z=%.2f)에 있습니다.\n화살표는 1시간 동안 해당 좌표를 가리킵니다.(접속 종료시 사라짐)", vPos.x, vPos.y, vPos.z );
			sprintf( szBuffer, prj.GetText(TID_PK_POINT_SAME), vPos.x, vPos.y, vPos.z );
		}
		else
		{
//			sprintf( szBuffer, "현상범은 현재 %s의 위치(X=%.2f, Y=%.2f, Z=%.2f)에 있습니다.", szWorld, vPos.x, vPos.y, vPos.z );
			sprintf( szBuffer, prj.GetText(TID_PK_POINT_DIFFER), szWorld, vPos.x, vPos.y, vPos.z );
		}
		g_WndMng.OpenMessageBoxUpper( szBuffer );		
	}
	else
	{
		g_WndMng.OpenMessageBoxUpper( prj.GetText( TID_GAME_NOTLOGIN ) );
	}
}

#endif // __NPP_050308 

#ifdef __J0519
void CDPClient::SendQuerySetPlayerName( DWORD dwData, const char* lpszPlayer )
{
	BEFORESENDSOLE( ar, PACKETTYPE_QUERYSETPLAYERNAME, DPID_UNKNOWN );
	ar << dwData;
	ar.WriteString( lpszPlayer );
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPClient::OnSetPlayerName( CAr & ar )
{
	u_long idPlayer;
	char lpszPlayer[MAX_PLAYER]	= { 0, };
	ar >> idPlayer;
	ar.ReadString( lpszPlayer );

	char lpOutputString[128]	= { 0, };
	sprintf( lpOutputString, "NEUZ.EXE\t// PAKCETTYPE_QUERYSETPLAYERNAME\t// %d\t// %s", idPlayer, lpszPlayer );
	OutputDebugString( lpOutputString );


	// Message
	LPCSTR pszOld	= prj.GetPlayerString( idPlayer );
	if( pszOld )
		g_WndMng.UpdateMessage( pszOld, lpszPlayer );
	// prj
	CMover* pPlayer	= prj.GetUserByID( idPlayer );
	if( IsValidObj( (CObj*)pPlayer ) )
		pPlayer->SetName( lpszPlayer );
	prj.RemovePlayerID( idPlayer );
	prj.SetPlayerID( idPlayer, lpszPlayer );
	// Guild
	UpdateGuildWnd();
	// Messenger
	LPFRIEND pFriend	= g_WndMng.m_Messenger.GetFriend( idPlayer );
	if( pFriend )
		lstrcpy( pFriend->szName, lpszPlayer );
	// Chat
	if( g_Chatting.RemoveChattingMember( idPlayer ) )
		g_Chatting.AddChattingMember( idPlayer, lpszPlayer );

	CMover* pMover	= prj.GetUserByID( idPlayer );
	if( IsValidObj( (CObj*)pMover ) )
	{
		if( pMover->IsActiveMover() )
			g_WndMng.PutString( prj.GetText( TID_GAME_CHANGENAME ), NULL, prj.GetTextColor( TID_GAME_CHANGENAME  ) );
		CreateSfx( g_Neuz.m_pd3dDevice, XI_SYS_EXCHAN01, pMover->GetPos(), pMover->GetId(), pMover->GetPos(), pMover->GetId() );
	}
}
#endif	// __J0519

void	CDPClient::SendDoEscape( void )
{	
	SendHdr( PACKETTYPE_DO_ESCAPE );	
}

// 서버에서 탈출성공판정후 클라에서 타임스탬프 갱신.
void	CDPClient::OnEscape( OBJID objid, CAr & ar )
{
	ar >> g_tmMaxEscape;		// 서버로부터 최대 쿨타임시간을 받음.
	if( IsInvalidObj(g_pPlayer) )	return;
	
	g_tmEscape = timeGetTime();
}

#ifdef __J0601
void CDPClient::OnSnoop( CAr & ar )
{
	static char lpszString[2048]	= { 0, };
	ar.ReadString( lpszString );
	g_WndMng.PutString( lpszString, NULL, 0xffffffff, CHATSTY_GENERAL );
}
#endif	// __J0601

CDPClient	g_DPlay;
// V15 query protocol, retaining the original V5 CItemElem wire representation.
void CDPClient::SendQueryEquip( OBJID objid )
{
	BEFORESENDSOLE( ar, PACKETTYPE_QUERYEQUIP, DPID_UNKNOWN );
	ar << objid;
	SEND( ar, this, DPID_SERVERPLAYER );
}
void CDPClient::OnQueryEquip( OBJID objid, CAr& ar )
{
	CItemElem equipment[MAX_HUMAN_PARTS];
	BOOL seen[MAX_HUMAN_PARTS] = { FALSE };
	int count = 0;
	ar >> count;
	if( ar.IsOverrun() || count < 0 || count > MAX_HUMAN_PARTS )
	{ ar.OnOverrun( NULL, 0 ); return; }
	for( int index = 0; index < count; ++index )
	{
		int part = -1;
		ar >> part;
		if( ar.IsOverrun() || part < 0 || part >= MAX_HUMAN_PARTS || seen[part] )
		{ ar.OnOverrun( NULL, 0 ); return; }
		seen[part] = TRUE;
		// Validate the item prefix before the V5 loader resolves its icon texture.
		CAr prefix = ar;
		DWORD objectId = 0, itemId = 0; BYTE type = 0;
		prefix >> objectId >> itemId >> type;
		if( prefix.IsOverrun() || type != ITYPE_ITEM || !prj.GetItemProp( itemId ) )
		{ ar.OnOverrun( NULL, 0 ); return; }
		equipment[part].Serialize( ar );
		if( ar.IsOverrun() ) return;
	}
	CMover* target = prj.GetMover( objid );
	if( !IsValidObj( (CObj*)target ) || !target->IsPlayer() ) return;
	CWndQueryEquip* window = (CWndQueryEquip*)g_WndMng.CreateApplet( APP_QUERYEQUIP );
	if( window ) window->SetEquipment( objid, target->GetName(), equipment );
}
