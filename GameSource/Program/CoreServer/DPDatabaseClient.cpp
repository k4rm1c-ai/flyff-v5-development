#include "stdafx.h"
#include "GuildRejoinTransactionV1.h"
#include "GuildRenameTransactionV1.h"
#include "player.h"
#include "dpcachesrvr.h"
#include "DPCoreSrvr.h"
#include "dpdatabaseclient.h"


#include "party.h"
extern	CPartyMng	g_PartyMng;

#ifdef __NEWGUILD
#include "guild.h"
extern	CGuildMng			g_GuildMng;
#ifdef __GUILDWAR
#include "guildwar.h"
extern	CGuildWarMng	g_GuildWarMng;
#endif	// __GUILDWAR
#endif	// __NEWGUILD

#ifdef __NPP_050308 
#include "WantedList.h"
#endif

extern	CPlayerMng			g_PlayerMng;
extern	CDPCacheSrvr		g_DPCacheSrvr;
extern  CDPCoreSrvr			g_dpCoreSrvr;

CDPDatabaseClient::CDPDatabaseClient()
{
	BEGIN_MSG;
	ON_MSG( PACKETTYPE_PARTYNAME, &CDPDatabaseClient::OnPartyName );
	ON_MSG( PACKETTYPE_GLOBAL_DATA, &CDPDatabaseClient::OnGlobalData );
	ON_MSG( PACKETTYPE_INSERTTAG_RESULT, &CDPDatabaseClient::OnInsertTagResult );

#ifdef __NEWGUILD
	ON_MSG( PACKETTYPE_DC_ADDVOTERESULT, &CDPDatabaseClient::OnAddVoteResult );
#endif

#if defined(__NEWGUILD) && defined(__H0621_GUILDRANK__)
	ON_MSG( PACKETTYPE_UPDATE_GUILD_RANKING_END, &CDPDatabaseClient::OnUpdateGuildRankFinish );
#endif

#ifdef __GUILD0712
	ON_MSG( PACKETTYPE_DEL_PLAYER, &CDPDatabaseClient::OnDelPlayer );
#endif	// __GUILD0712

#ifdef __ADDNEWGUILD
	ON_MSG( PACKETTYPE_GUILD_MEMBERTIME, &CDPDatabaseClient::OnGuildMemberTime );
    ON_MSG(PACKETTYPE_GUILD_REJOIN_RESET_V1,&CDPDatabaseClient::OnGuildRejoinResetV1);
    ON_MSG(PACKETTYPE_GUILD_RENAME_COMMITTED_V1,&CDPDatabaseClient::OnGuildRenameCommittedV1);
    ON_MSG(PACKETTYPE_GUILD_INITIAL_NAME_RESULT_V1,&CDPDatabaseClient::OnGuildInitialNameResultV1);
#endif // __ADDNEWGUILD
#ifdef __CHARGEDITEM0728
	ON_MSG( PACKETTYPE_BUYING_INFO, &CDPDatabaseClient::OnBuyingInfo );
#endif	// __CHARGEDITEM0728

#ifdef __NPP_050308 
	ON_MSG( PACKETTYPE_TC_LIST, &CDPDatabaseClient::OnTCList );
#endif

#ifdef __J0519
	ON_MSG( PACKETTYPE_QUERYSETPLAYERNAME, &CDPDatabaseClient::OnSetPlayerName );
#endif	// __J0519
}

CDPDatabaseClient::~CDPDatabaseClient()
{

}

void CDPDatabaseClient::SysMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID dpId )
{
	switch( lpMsg->dwType )
	{
		case DPSYS_CREATEPLAYERORGROUP:
			#if defined( __NPP_050308 ) && !defined(__INTERNALSERVER )
				SendCTWanted( CT_WANTED_REQ_LIST, 0, 0, time(NULL), "" );  // 리스트 요청 
			#endif 
			break;
		case DPSYS_DESTROYPLAYERORGROUP:
			break;
	}
}

void CDPDatabaseClient::UserMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID dpId )
{
	CAr ar( (LPBYTE)lpMsg, dwMsgSize );

	GETTYPE( ar );
	
	void ( theClass::*pfn )( theParameters )	=	GetHandler( dw );

	if( pfn ) {
		( this->*( pfn ) )( ar );
	}
//	else {
//		switch( dw ) {
//			default:
//				TRACE( "Handler not found(%08x)\n", dw );
//				ASSERT( 0 );
//				break;
//		}
//	}
}

void CDPDatabaseClient::OnPartyName( CAr & ar )
{
	u_long uSize;
	u_long uidPlayer;
	char szPartyName[36];
	
	ar >> uSize;
	int i = 0;
for( i = 0 ; i < uSize ; i++ )
	{
		ar >> uidPlayer;
		ar.ReadString( szPartyName );	
		g_PartyMng.AddPartyName( uidPlayer, szPartyName );
	}
}

#ifdef __NEWGUILD
//void CDPDatabaseClient::SendCreateGuild( u_long idPlayer, u_long idGuild, const char* szGuild )
void CDPDatabaseClient::SendCreateGuild( GUILD_MEMBER_INFO* info, int nSize, u_long idGuild, const char* szGuild )
{
	BEFORESEND( ar, PACKETTYPE_CREATE_GUILD );
//	ar << idPlayer << idGuild;
	ar << nSize;
	ar.Write( info, sizeof(GUILD_MEMBER_INFO)*nSize );
	ar << idGuild;
	ar.WriteString( szGuild );
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPDatabaseClient::SendDestroyGuild( u_long idGuild, u_long idMaster )
{
	BEFORESEND( ar, PACKETTYPE_DESTROY_GUILD );
	ar << idGuild;
	ar << idMaster;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPDatabaseClient::SendAddGuildMember( u_long idPlayer, u_long idGuild, u_long DoidPlayer )
{
	BEFORESEND( ar, PACKETTYPE_ADD_GUILD_MEMBER );
	ar << idPlayer << idGuild << DoidPlayer;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPDatabaseClient::SendRemoveGuildMember( u_long idPlayer, u_long idGuild, u_long DoidPlayer )
{
	BEFORESEND( ar, PACKETTYPE_REMOVE_GUILD_MEMBER );
	ar << idPlayer << idGuild << DoidPlayer;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPDatabaseClient::SendGuildMemberLv( u_long idPlayer, int nMemberLv )
{
	BEFORESEND( ar, PACKETTYPE_GUILD_MEMBER_LEVEL );
	ar << idPlayer << nMemberLv;
	SEND( ar, this, DPID_SERVERPLAYER );
}

#ifdef __ADDNEWGUILD
void CDPDatabaseClient::SendGuildClass( u_long idPlayer, int nClass )
{
	BEFORESEND( ar, PACKETTYPE_GUILD_CLASS );
	ar << idPlayer << nClass;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPDatabaseClient::SendGuildNickName( u_long idPlayer, LPCTSTR strNickName )
{
	BEFORESEND( ar, PACKETTYPE_GUILD_NICKNAME );
	ar << idPlayer;
	ar.WriteString( strNickName );
	SEND( ar, this, DPID_SERVERPLAYER );
}
#endif // __ADDNEWGUILD

#ifdef __GUILDWAR
void CDPDatabaseClient::SendAcptWar( u_long idWar, u_long idDecl, u_long idAcpt )
{
	BEFORESEND( ar, PACKETTYPE_ACPT_GUILD_WAR );
	ar << idWar << idDecl << idAcpt;
	SEND( ar, this, DPID_SERVERPLAYER );
}

#ifdef __SL0722
void CDPDatabaseClient::SendWarEnd( u_long idWar, u_long idDecl, u_long idAcpt, int nWptDecl, int nWptAcpt, int nType, CTime Time, int nWinPointDecl, int nWinPointAcpt, int nGetPointDecl, int nGetPointAcpt )
{
	char GuildWarStartTime[15] = {0,};
	
	sprintf( GuildWarStartTime, "%s", Time.Format( "%Y%m%d%H%M%S" ) );

	BEFORESEND( ar, PACKETTYPE_WAR_END );
	ar << idWar << idDecl << idAcpt << nWptDecl << nWptAcpt << nType;
	ar.WriteString( GuildWarStartTime );
	ar << nWinPointDecl << nWinPointAcpt << nGetPointDecl << nGetPointAcpt;
	SEND( ar, this, DPID_SERVERPLAYER );
}
#else // __SL0722
void CDPDatabaseClient::SendWarEnd( u_long idWar, u_long idDecl, u_long idAcpt, int nWptDecl, int nWptAcpt, int nType )
{
	BEFORESEND( ar, PACKETTYPE_WAR_END );
	ar << idWar << idDecl << idAcpt << nWptDecl << nWptAcpt << nType;
	SEND( ar, this, DPID_SERVERPLAYER );
}
#endif // __SL0722

void CDPDatabaseClient::SendSurrender( u_long idWar, u_long idPlayer, u_long idGuild )
{
	BEFORESEND( ar, PACKETTYPE_SURRENDER );
	ar << idWar << idPlayer << idGuild;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPDatabaseClient::SendWarDead( u_long idWar, u_long idGuild )
{
	BEFORESEND( ar, PACKETTYPE_WAR_DEAD );
	ar << idWar << idGuild;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPDatabaseClient::SendWarMasterAbsent( u_long idWar, u_long idGuild )
{
	BEFORESEND( ar, PACKETTYPE_WAR_MASTER_ABSENT );
	ar << idWar << idGuild;
	SEND( ar, this, DPID_SERVERPLAYER );
}
#endif	// __GUILDWAR

void CDPDatabaseClient::SendGuildLogo( u_long idGuild, DWORD dwLogo )
{
	BEFORESEND( ar, PACKETTYPE_CD_GUILD_LOGO );
	ar << idGuild << dwLogo;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPDatabaseClient::SendGuildNotice( u_long idGuild, LPCTSTR szNotice )
{
	BEFORESEND( ar, PACKETTYPE_CD_GUILD_NOTICE );
	ar << idGuild;
	ar.WriteString( szNotice );
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPDatabaseClient::SendGuildAuthority( u_long idGuild, DWORD adwAuthority[] )
{
	BEFORESEND( ar, PACKETTYPE_GUILD_AUTHORITY );
	ar << idGuild;
	ar.Write( adwAuthority, sizeof(DWORD) * MAX_GM_LEVEL );
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPDatabaseClient::SendGuildPenya( u_long idGuild, DWORD adwPenya[] )
{
	BEFORESEND( ar, PACKETTYPE_GUILD_PENYA );
	ar << idGuild;
	ar.Write( adwPenya, sizeof(DWORD) * MAX_GM_LEVEL );
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPDatabaseClient::SendGuildSetName( u_long uidGuild, char * szName, u_long owner )
{
	BEFORESEND( ar, PACKETTYPE_GUILD_SETNAME );
	ar << uidGuild << owner;
	ar.WriteString( szName );
	SEND( ar, this, DPID_SERVERPLAYER );
}

#endif	// __NEWGUILD

void CDPDatabaseClient::SendRemoveFriend( u_long uidPlayer, u_long uidFriend )
{
	BEFORESEND( ar, PACKETTYPE_REMOVEFRIEND );
	ar << uidPlayer << uidFriend;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPDatabaseClient::SendAddPartyName( u_long uidPlayer, const char * sParty )
{
	BEFORESEND( ar, PACKETTYPE_ADDPARTYNAME );
	ar << uidPlayer;
	ar.WriteString( sParty );
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPDatabaseClient::OnGlobalData( CAr & ar )
{
#ifdef __NEWGUILD
	g_GuildMng.Serialize( ar, FALSE );
    if(ar.IsOverrun())return;
	CGuildTable::GetInstance().Serialize( ar );
#ifdef __GUILDWAR
	g_GuildWarMng.Serialize( ar );
#endif	// __GUILDWAR
#endif	// __NEWGUILD
	ar.Read( (void*)g_PartyMng.m_aExpParty, sizeof(g_PartyMng.m_aExpParty) );
	
#if defined( __NPP_050308 ) && defined(__INTERNALSERVER )	
	OnTCList( ar );		//현상금 리스트를 얻는다.
#endif // __NPP_050308
	
	extern DWORD   g_dwId;
	NotifyProcessStart( g_dwId );	
}


void CDPDatabaseClient::SendTag( u_long idFrom, u_long idTo, LPCTSTR lpszString )
{
	BEFORESEND( ar, PACKETTYPE_TAG );
	
	ar << idFrom << idTo;
	ar.WriteString( lpszString );
	
	SEND( ar, this, DPID_SERVERPLAYER );
}


void CDPDatabaseClient::OnInsertTagResult( CAr & ar )
{
	u_long idFrom;
	BYTE cbResult;

	ar >> idFrom;
	ar >> cbResult;

	CMclAutoLock	Lock( g_PlayerMng.m_AddRemoveLock );
	CPlayer* pFrom	= g_PlayerMng.GetPlayer( idFrom );

	if( pFrom == NULL)
		return;

	g_DPCacheSrvr.SendTagResult( pFrom, cbResult);
}

#ifdef __NEWGUILD

void CDPDatabaseClient::OnAddVoteResult( CAr & ar )
{
	VOTE_INSERTED_INFO	info;
	ar >> info;						

	if( info.idVote )
	{
		CMclAutoLock	Lock( g_GuildMng.m_AddRemoveLock );	
		
		CGuild* pGuild = g_GuildMng.GetGuild( info.idGuild );
		if( pGuild )
			pGuild->AddVote( info );
	}

	g_dpCoreSrvr.SendAddVoteResult( info );		// 모든 월드서버에 알린다.
}

void CDPDatabaseClient::SendAddVote( u_long idGuild, const char* szTitle, const char* szQuestion, char szSelections[4][MAX_BYTE_VOTESELECT] )
{
	BEFORESEND( ar, PACKETTYPE_CD_ADDVOTE );
	
	ar << idGuild;
	ar.WriteString( szTitle );
	ar.WriteString( szQuestion );
	for( int i=0; i<4; ++i)
		ar.WriteString( szSelections[i] );
	
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPDatabaseClient::SendRemoveVote( u_long idVote )
{
	BEFORESEND( ar, PACKETTYPE_CD_REMOVEVOTE );
	ar << idVote;
	
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPDatabaseClient::SendCloseVote( u_long idVote )
{
	BEFORESEND( ar, PACKETTYPE_CD_CLOSEVOTE );
	ar << idVote;
	
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPDatabaseClient::SendCastVote( u_long idVote, BYTE cbSelection )
{
	BEFORESEND( ar, PACKETTYPE_CD_CASTVOTE );
	ar << idVote;
	ar << cbSelection;	

	SEND( ar, this, DPID_SERVERPLAYER );
}

#endif // __NEWGUILD


#if defined(__NEWGUILD) && defined(__H0621_GUILDRANK__)
void CDPDatabaseClient::OnUpdateGuildRankFinish( CAr & ar )
{
	// 길드 랭크 정보를 시리얼라이즈 한다.
	CGuildRank* pGuildRank = CGuildRank::Instance();
	pGuildRank->Serialize( ar );

	g_DPCacheSrvr.SendUpdateGuildRank();
}
#endif	// __NEWGUILD & __H0621_GUILDRANK__

#ifdef __GUILD0712
void CDPDatabaseClient::OnDelPlayer( CAr & ar )
{
	u_long idGuild, idPlayer;
	ar >> idPlayer >> idGuild;

	CMclAutoLock	Lock( g_PlayerMng.m_AddRemoveLock );
	CMclAutoLock	Lock2( g_GuildMng.m_AddRemoveLock );
	
	CGuild* pGuild	= g_GuildMng.GetGuild( idGuild );
	
	if( NULL == pGuild )
		return;
	if( FALSE == pGuild->IsMember( idPlayer ) )
		return;
	
	if( pGuild->IsMaster( idPlayer ) )	// master
	{
		CGuildMember* pMember;
		CPlayer* pPlayer;
		for( map<u_long, CGuildMember*>::iterator i = pGuild->m_mapPMember.begin();
			i != pGuild->m_mapPMember.end(); ++i )
		{
			pMember		= i->second;
			pPlayer	= g_PlayerMng.GetPlayer( pMember->m_idPlayer );
			if( pPlayer )
			{
#ifdef __ADDNEWGUILD
				pPlayer->m_tGuildMember = CTime::GetCurrentTime();
				pPlayer->m_tGuildMember += CTimeSpan( 2, 0, 0, 0 );
#endif // __ADDNEWGUILD
				pPlayer->m_idGuild	= 0;
			}
		}
		g_GuildMng.RemoveGuild( idGuild );
		SendDestroyGuild( idGuild, idPlayer );	// databaseserver
		g_dpCoreSrvr.SendDestroyGuild( idGuild );	// worldserver
	}
	else	// member
	{
		if( pGuild->RemoveMember( idPlayer ) )
		{
			CPlayer* pPlayer;
			for( map<u_long, CGuildMember*>::iterator i = pGuild->m_mapPMember.begin();
				i != pGuild->m_mapPMember.end(); ++i )
			{
				pPlayer	= g_PlayerMng.GetPlayer( i->second->m_idPlayer );
				if( pPlayer )
					g_DPCacheSrvr.SendRemoveGuildMember( idPlayer, pGuild->m_idGuild, pPlayer );
			}
			g_dpCoreSrvr.SendRemoveGuildMember( idPlayer, idGuild );	// worldserver
			SendRemoveGuildMember( idPlayer, idGuild, pGuild->m_idMaster );		// databaseserver
		}
	}
}
#endif	// __GUILD0712

#ifdef __ADDNEWGUILD
void CDPDatabaseClient::OnGuildRejoinResetV1(CAr& ar)
{
    DWORD owner=0;char expiry[13]={};
    ar >> owner;ar.Read(expiry,13);
    if(ar.IsOverrun()||ar.GetRemaining()!=0||!owner||!GuildRejoinTransactionV1::Minute(expiry))return;
    CMclAutoLock lock(g_PlayerMng.m_AddRemoveLock);
    CPlayer* player=g_PlayerMng.GetPlayer(owner);
    if(!player||player->m_idGuild)return;
    CString current=player->m_tGuildMember.Format("%Y%m%d%H%M");
    if(strcmp((LPCTSTR)current,expiry)!=0)return;
    player->m_tGuildMember=CTime(2000,1,1,0,0,0);
    WriteLog("GUILD_REJOIN_CORE_APPLIED owner=%u",owner);
}
void CDPDatabaseClient::OnGuildInitialNameResultV1(CAr& ar)
{
    DWORD id=0,owner=0,outcome=0;char name[48]={};
    ar>>id>>owner>>outcome;ar.ReadString(name,sizeof(name));
    if(ar.IsOverrun()||ar.GetRemaining()!=0||!id||!owner||
        (outcome!=1&&outcome!=3)||!GameNamePolicyV1::Valid(name))return;
    CMclAutoLock players(g_PlayerMng.m_AddRemoveLock);
    CMclAutoLock guilds(g_GuildMng.m_AddRemoveLock);
    CGuild* guild=g_GuildMng.GetGuild(id);
    if(outcome==3){
        CPlayer* player=g_PlayerMng.GetPlayer(owner);
        if(player&&player->m_idGuild==id)g_DPCacheSrvr.RejectGuildNameV1(player);
        return;
    }
    if(!guild||strcmp(guild->m_szGuild,name)==0)return;
    if(guild->m_szGuild[0]||!g_GuildMng.SetName(guild,name)){
        WriteError("GUILD_INITIAL_NAME_CORE_PROJECTION_MISMATCH guild=%u",id);return;
    }
    g_dpCoreSrvr.SendGuildSetName(id,guild->m_szGuild);
    g_DPCacheSrvr.PublishCommittedGuildNameV1(id,guild->m_szGuild);
}
void CDPDatabaseClient::OnGuildRenameCommittedV1(CAr& ar)
{
    DWORD id=0;ULONGLONG publication=0;char previous[48]={},desired[48]={};
    ar>>id;ar.Read(&publication,sizeof(publication));ar.ReadString(previous,sizeof(previous));ar.ReadString(desired,sizeof(desired));
    if(ar.IsOverrun()||ar.GetRemaining()!=0||!id||!publication||
        !GuildRenameTransactionV1::OldName(previous)||!GuildRenameTransactionV1::NewName(desired)||
        GuildRenameTransactionV1::SameName(previous,desired))return;
    CMclAutoLock players(g_PlayerMng.m_AddRemoveLock);
    CMclAutoLock guilds(g_GuildMng.m_AddRemoveLock);
    if(m_guildRenamePublication[id]>=publication)return;
    CGuild* guild=g_GuildMng.GetGuild(id);
    if(!guild){m_guildRenamePublication[id]=publication;return;}
    if(strcmp(guild->m_szGuild,desired)==0){
        m_guildRenamePublication[id]=publication;return;
    }
    if(strcmp(guild->m_szGuild,previous)||!g_GuildMng.SetName(guild,desired)){
        WriteError("GUILD_RENAME_CORE_PROJECTION_MISMATCH guild=%u publication=%I64u",id,publication);return;
    }
    m_guildRenamePublication[id]=publication;
    // Non-item name broadcast only: the exact scroll receipt separately
    // handles inventory consumption in the authenticated owner session.
    g_dpCoreSrvr.SendGuildSetName(id,guild->m_szGuild);
    g_DPCacheSrvr.PublishCommittedGuildNameV1(id,guild->m_szGuild);
    WriteLog("GUILD_RENAME_CORE_APPLIED guild=%u publication=%I64u",id,publication);
}
void CDPDatabaseClient::OnGuildMemberTime( CAr & ar )
{
	u_long idPlayer;
	char GuildMemberTime[15] = {0,};
	ar >> idPlayer;
	ar.ReadString( GuildMemberTime );		

	char cYear[5] = {0,};
	char cMonth[3] = {0,};
	char cDay[3] = {0,};
	char cHour[3] = {0,};
	char cMin[3] = {0,};
	
	strncpy(cYear, GuildMemberTime, 4);
	strncpy(cMonth, GuildMemberTime + 4, 2 );
	strncpy(cDay, GuildMemberTime + 6, 2 );
	strncpy(cHour, GuildMemberTime + 8, 2 );
	strncpy(cMin, GuildMemberTime + 10, 2 );
	
	CTime tGuildMember( atoi(cYear), atoi(cMonth), atoi(cDay), atoi(cHour), atoi(cMin), 0 );

	CMclAutoLock	Lock( g_PlayerMng.m_AddRemoveLock );

	CPlayer* pPlayer	= g_PlayerMng.GetPlayer( idPlayer );
	if( pPlayer )
	{
		pPlayer->m_tGuildMember = tGuildMember;
	}	
}
#endif // __ADDNEWGUILD

#ifdef __CHARGEDITEM0728
void CDPDatabaseClient::OnBuyingInfo( CAr & ar )
{
	OutputDebugString( "CORESERVER.EXE\t// recv from trans" );

	BUYING_INFO2 bi2;
	memset( &bi2, 0, sizeof(bi2) );
	ar.Read( (void*)&bi2, sizeof(BUYING_INFO2) );
	if( ar.IsOverrun() ) return;

	CMclAutoLock	Lock( g_PlayerMng.m_AddRemoveLock );
	CPlayer* pPlayer	= g_PlayerMng.GetPlayer( bi2.dwPlayerId );
	if( pPlayer )
		g_DPCacheSrvr.SendBuyingInfo( &bi2, pPlayer );
}
#endif	// __CHARGEDITEM0728

#ifdef __NPP_050308 

// 현상금시스템 관련 요청 
void CDPDatabaseClient::SendCTWanted( BYTE byReqType, u_long idPlayer, int nGold, long nEnd, LPCTSTR szMsg )
{
	BEFORESEND( ar, PACKETTYPE_CT_WANTED );
	ar << byReqType;
	ar << idPlayer;
	ar << nGold;
	ar << nEnd;
	ar.WriteString( szMsg );
	SEND( ar, this, DPID_SERVERPLAYER );
}

// 현상금 리스트 
void CDPDatabaseClient::OnTCList( CAr & ar )
{
	CWantedList& wantedList = CWantedList::GetInstance();
	wantedList.Read( ar );
}

#endif // __NPP_050308

#ifdef __J0519
void CDPDatabaseClient::OnSetPlayerName( CAr & ar )
{
	OutputDebugString( "CORESERVER.EXE\tPACKETTYPE_QUERYSETPLAYERNAME" );
	u_long idPlayer;
	char lpszPlayer[MAX_PLAYER]	= { 0, };
	DWORD dwData;
	BOOL f;
	ar >> idPlayer;
	ar.ReadString( lpszPlayer );
	ar >>dwData >> f;
	if( f )
	{
		CMclAutoLock	Lock( g_PlayerMng.m_AddRemoveLock );
		CPlayer* pPlayer	= g_PlayerMng.GetPlayer( idPlayer );
		if( pPlayer )
		{
			g_PlayerMng.m_str2.erase( pPlayer->lpszPlayer );
			lstrcpy( pPlayer->lpszPlayer, lpszPlayer );
			g_PlayerMng.m_str2.insert( map<string, CPlayer*>::value_type( pPlayer->lpszPlayer, pPlayer ) );
		}
#ifdef __NPP_050308
		CWantedList::GetInstance().Rename( idPlayer, lpszPlayer );
#endif	// __NPP_050308
		g_DPCacheSrvr.SendSetPlayerName( idPlayer, lpszPlayer );
	}
	g_dpCoreSrvr.SendSetPlayerName( idPlayer, lpszPlayer, dwData, f );
}
#endif	// __J0519

#ifdef __J0601
void CDPDatabaseClient::SendSnoopGuild( u_long idGuild, u_long idPlayer, const char* lpszChat )
{
	BEFORESEND( ar, PACKETTYPE_SETSNOOPGUILD );
	ar  << idGuild << idPlayer;
	ar.WriteString( lpszChat );
	SEND( ar, this, DPID_SERVERPLAYER );
}
#endif	// __J0601

CDPDatabaseClient	g_dpDatabaseClient;