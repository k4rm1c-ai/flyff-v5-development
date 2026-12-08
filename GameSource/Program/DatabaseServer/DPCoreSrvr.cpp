#include "stdafx.h"
#include "GuildRejoinTransactionV1.h"
#include "GuildRenameTransactionV1.h"
#ifdef __CHARGEDITEM0728
#include "dpaccountclient.h"
extern	CDPAccountClient	g_dpAccountClient;
#endif	// __CHARGEDITEM0728
#include "dpcoresrvr.h"
#ifdef __NEWGUILD
#include "guild.h"
extern	CGuildMng	g_GuildMng;
#ifdef __GUILDWAR
#include "guildwar.h"
extern	CGuildWarMng	g_GuildWarMng;
#endif	// __GUILDWAR
#endif	// __NEWGUILD

#include "project.h"
extern	CProject	prj;

CDPCoreSrvr::CDPCoreSrvr()
{
	BEGIN_MSG;
	ON_MSG( PACKETTYPE_REMOVEFRIEND, &CDPCoreSrvr::OnRemoveFriend );
	ON_MSG( PACKETTYPE_ADDPARTYNAME, &CDPCoreSrvr::OnAddPartyName );
	ON_MSG( PACKETTYPE_TAG, &CDPCoreSrvr::OnTag );

#ifdef __NEWGUILD
	ON_MSG( PACKETTYPE_CREATE_GUILD, &CDPCoreSrvr::OnCreateGuild );
	ON_MSG( PACKETTYPE_DESTROY_GUILD, &CDPCoreSrvr::OnDestroyGuild );
	ON_MSG( PACKETTYPE_ADD_GUILD_MEMBER, &CDPCoreSrvr::OnAddGuildMember );
	ON_MSG( PACKETTYPE_REMOVE_GUILD_MEMBER, &CDPCoreSrvr::OnRemoveGuildMember );
	ON_MSG( PACKETTYPE_CD_GUILD_LOGO, &CDPCoreSrvr::OnGuildLogo );
	ON_MSG( PACKETTYPE_CD_GUILD_NOTICE, &CDPCoreSrvr::OnGuildNotice );
	ON_MSG( PACKETTYPE_GUILD_AUTHORITY, &CDPCoreSrvr::OnGuildAuthority );
	ON_MSG( PACKETTYPE_GUILD_PENYA, &CDPCoreSrvr::OnGuildPenya );
	ON_MSG( PACKETTYPE_GUILD_SETNAME, &CDPCoreSrvr::OnGuildSetName );
	ON_MSG( PACKETTYPE_GUILD_MEMBER_LEVEL, &CDPCoreSrvr::OnGuildMemberLv );
#ifdef __ADDNEWGUILD
	ON_MSG( PACKETTYPE_GUILD_CLASS, &CDPCoreSrvr::OnGuildClass );
	ON_MSG( PACKETTYPE_GUILD_NICKNAME, &CDPCoreSrvr::OnGuildNickName );
#endif // __ADDNEWGUILD
#ifdef __GUILDWAR
	ON_MSG( PACKETTYPE_ACPT_GUILD_WAR, &CDPCoreSrvr::OnAcptWar );
	ON_MSG( PACKETTYPE_WAR_END, &CDPCoreSrvr::OnWarEnd );
	ON_MSG( PACKETTYPE_SURRENDER, &CDPCoreSrvr::OnSurrender );
	ON_MSG( PACKETTYPE_WAR_DEAD, &CDPCoreSrvr::OnWarDead );
	ON_MSG( PACKETTYPE_WAR_MASTER_ABSENT, &CDPCoreSrvr::OnWarMasterAbsent );
#endif	// __GUILDWAR
	ON_MSG( PACKETTYPE_CD_ADDVOTE , &CDPCoreSrvr::OnAddVote );
	ON_MSG( PACKETTYPE_CD_REMOVEVOTE, &CDPCoreSrvr::OnRemoveVote );
	ON_MSG( PACKETTYPE_CD_CLOSEVOTE	, &CDPCoreSrvr::OnCloseVote );
	ON_MSG( PACKETTYPE_CD_CASTVOTE	, &CDPCoreSrvr::OnCastVote );
#endif	// __NEWGUILD

#ifdef __NPP_050308
	ON_MSG( PACKETTYPE_CT_WANTED	, &CDPCoreSrvr::OnWanted );
#endif // __NPP_050308

#ifdef __J0601
	ON_MSG( PACKETTYPE_SETSNOOPGUILD, &CDPCoreSrvr::OnSnoopGuild );
#endif	// __J0601
}

CDPCoreSrvr::~CDPCoreSrvr()
{

}

void CDPCoreSrvr::SysMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID dpid )
{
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
}

void CDPCoreSrvr::UserMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID dpid )
{
	CAr ar( (LPBYTE)lpMsg, dwMsgSize );
	GETTYPE( ar );
	void ( theClass::*pfn )( theParameters )
		=	GetHandler( dw );
	//	ASSERT( pfn );
	if( pfn )
		( this->*( pfn ) )( ar, (LPBYTE)lpMsg + sizeof(DWORD), dwMsgSize - sizeof(DWORD) );
}

void CDPCoreSrvr::OnAddConnection( DPID dpid )
{
	SendPartyName( dpid );
	BEFORESEND( ar, PACKETTYPE_GLOBAL_DATA );
#ifdef __NEWGUILD
	g_DbManager.OpenGuild();
	g_GuildMng.Serialize( ar, FALSE );
	CGuildTable::GetInstance().Serialize( ar );
#ifdef __GUILDWAR
	g_GuildWarMng.Serialize( ar );
#endif	// __GUILDWAR
#endif	// __NEWGUILD
	ar.Write( (const void*)prj.m_aExpParty, sizeof(prj.m_aExpParty) );

#if defined( __NPP_050308 ) && defined(__INTERNALSERVER )
	g_DbManager.OpenWanted( ar );	
#endif // __NPP_050308

	SEND( ar, this, dpid );
}

void CDPCoreSrvr::OnRemoveConnection( DPID dpid )
{

}

void CDPCoreSrvr::SendPartyName( DPID dpid )
{
	BEFORESEND( ar, PACKETTYPE_PARTYNAME );

	ar << (u_long)g_DbManager.m_2PartyNamePtr.size();
	for( ULONG2STRING::iterator i = g_DbManager.m_2PartyNamePtr.begin(); i != g_DbManager.m_2PartyNamePtr.end(); ++i )
	{
		ar << (*i).first;
		ar.WriteString( (*i).second.data() );
	}
	SEND( ar, this, dpid );
}

#ifdef __NEWGUILD
void CDPCoreSrvr::OnCreateGuild( CAr & ar, LPBYTE lpBuf, u_long uBufSize )
{
	TRACE( "OnCreateGuild\n" );
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus		= g_DbManager.m_pDbIOData->Alloc();
	DB_COPY_PACKET( lpDbOverlappedPlus, lpBuf, uBufSize );
	lpDbOverlappedPlus->uBufSize	= uBufSize;
	lpDbOverlappedPlus->nQueryMode	= CREATE_GUILD;
	PostQueuedCompletionStatus( g_DbManager.m_hIOCPGuild, 1, NULL, &lpDbOverlappedPlus->Overlapped );
}

void CDPCoreSrvr::OnDestroyGuild( CAr & ar, LPBYTE lpBuf, u_long uBufSize )
{
	TRACE( "OnDestroyGuild\n" );
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus		= g_DbManager.m_pDbIOData->Alloc();
	DB_COPY_PACKET( lpDbOverlappedPlus, lpBuf, uBufSize );
	lpDbOverlappedPlus->uBufSize	= uBufSize;
	lpDbOverlappedPlus->nQueryMode	= DESTROY_GUILD;
	PostQueuedCompletionStatus( g_DbManager.m_hIOCPGuild, 1, NULL, &lpDbOverlappedPlus->Overlapped );
}

void CDPCoreSrvr::OnAddGuildMember( CAr & ar, LPBYTE lpBuf, u_long uBufSize )
{
	TRACE( "OnAddGuildMember\n" );
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus		= g_DbManager.m_pDbIOData->Alloc();
	DB_COPY_PACKET( lpDbOverlappedPlus, lpBuf, uBufSize );
	lpDbOverlappedPlus->uBufSize	= uBufSize;
	lpDbOverlappedPlus->nQueryMode	= ADD_GUILD_MEMBER;
	PostQueuedCompletionStatus( g_DbManager.m_hIOCPGuild, 1, NULL, &lpDbOverlappedPlus->Overlapped );
}

void CDPCoreSrvr::OnRemoveGuildMember( CAr & ar, LPBYTE lpBuf, u_long uBufSize )
{
	TRACE( "OnRemoveGuildMember\n" );
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus		= g_DbManager.m_pDbIOData->Alloc();
	DB_COPY_PACKET( lpDbOverlappedPlus, lpBuf, uBufSize );
	lpDbOverlappedPlus->uBufSize	= uBufSize;
	lpDbOverlappedPlus->nQueryMode	= REMOVE_GUILD_MEMBER;
	PostQueuedCompletionStatus( g_DbManager.m_hIOCPGuild, 1, NULL, &lpDbOverlappedPlus->Overlapped );
}

void CDPCoreSrvr::OnGuildMemberLv( CAr & ar, LPBYTE lpBuf, u_long uBufSize )
{
	TRACE( "OnGuildMemberLv\n" );
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus		= g_DbManager.m_pDbIOData->Alloc();
	DB_COPY_PACKET( lpDbOverlappedPlus, lpBuf, uBufSize );
	lpDbOverlappedPlus->uBufSize	= uBufSize;
	lpDbOverlappedPlus->nQueryMode	= UPDATE_GUILD_MEMBER_LEVEL;
	PostQueuedCompletionStatus( g_DbManager.m_hIOCPGuild, 1, NULL, &lpDbOverlappedPlus->Overlapped );
}

#ifdef __ADDNEWGUILD
void CDPCoreSrvr::OnGuildClass( CAr & ar, LPBYTE lpBuf, u_long uBufSize )
{
	TRACE( "OnGuildClass\n" );
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus		= g_DbManager.m_pDbIOData->Alloc();
	DB_COPY_PACKET( lpDbOverlappedPlus, lpBuf, uBufSize );
	lpDbOverlappedPlus->uBufSize	= uBufSize;
	lpDbOverlappedPlus->nQueryMode	= UPDATE_GUILD_CLASS;
	PostQueuedCompletionStatus( g_DbManager.m_hIOCPGuild, 1, NULL, &lpDbOverlappedPlus->Overlapped );
}
void CDPCoreSrvr::OnGuildNickName( CAr & ar, LPBYTE lpBuf, u_long uBufSize )
{
	TRACE( "OnGuildNickName\n" );
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus		= g_DbManager.m_pDbIOData->Alloc();
	DB_COPY_PACKET( lpDbOverlappedPlus, lpBuf, uBufSize );
	lpDbOverlappedPlus->uBufSize	= uBufSize;
	lpDbOverlappedPlus->nQueryMode	= UPDATE_GUILD_NICKNAME;
	PostQueuedCompletionStatus( g_DbManager.m_hIOCPGuild, 1, NULL, &lpDbOverlappedPlus->Overlapped );
}
#endif // __ADDNEWGUILD

void CDPCoreSrvr::OnGuildLogo( CAr & ar, LPBYTE lpBuf, u_long uBufSize )
{
	TRACE( "D CDPCoreSrvr::OnGuildLogo\n" );
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus		= g_DbManager.m_pDbIOData->Alloc();
	DB_COPY_PACKET( lpDbOverlappedPlus, lpBuf, uBufSize );
	lpDbOverlappedPlus->uBufSize	= uBufSize;
	lpDbOverlappedPlus->nQueryMode	= UPDATE_GUILD_LOGO;
	PostQueuedCompletionStatus( g_DbManager.m_hIOCPGuild, 1, NULL, &lpDbOverlappedPlus->Overlapped );
}


void CDPCoreSrvr::OnGuildNotice( CAr & ar, LPBYTE lpBuf, u_long uBufSize )
{
	TRACE( "D CDPCoreSrvr::OnGuildNotice\n" );
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus		= g_DbManager.m_pDbIOData->Alloc();
	DB_COPY_PACKET( lpDbOverlappedPlus, lpBuf, uBufSize );
	lpDbOverlappedPlus->uBufSize	= uBufSize;
	lpDbOverlappedPlus->nQueryMode	= UPDATE_GUILD_NOTICE;
	PostQueuedCompletionStatus( g_DbManager.m_hIOCPGuild, 1, NULL, &lpDbOverlappedPlus->Overlapped );
}


void CDPCoreSrvr::OnAddVote( CAr & ar, LPBYTE lpBuf, u_long uBufSize )
{
	TRACE( "recv PACKETTYPE_CD_ADDVOTE\n" );
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus		= g_DbManager.m_pDbIOData->Alloc();
	DB_COPY_PACKET( lpDbOverlappedPlus, lpBuf, uBufSize );
	lpDbOverlappedPlus->uBufSize	= uBufSize;
	lpDbOverlappedPlus->nQueryMode	= ADD_GUILD_VOTE;
	PostQueuedCompletionStatus( g_DbManager.m_hIOCPGuild, 1, NULL, &lpDbOverlappedPlus->Overlapped );
}

void CDPCoreSrvr::OnRemoveVote( CAr & ar, LPBYTE lpBuf, u_long uBufSize )
{
	TRACE( "recv PACKETTYPE_CD_REMOVEVOTE\n" );
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus		= g_DbManager.m_pDbIOData->Alloc();
	DB_COPY_PACKET( lpDbOverlappedPlus, lpBuf, uBufSize );
	lpDbOverlappedPlus->uBufSize	= uBufSize;
	lpDbOverlappedPlus->nQueryMode	= REMOVE_GUILD_VOTE;
	PostQueuedCompletionStatus( g_DbManager.m_hIOCPGuild, 1, NULL, &lpDbOverlappedPlus->Overlapped );
}

void CDPCoreSrvr::OnCloseVote( CAr & ar, LPBYTE lpBuf, u_long uBufSize )
{
	TRACE( "recv PACKETTYPE_CD_CLOSEVOTE\n" );
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus		= g_DbManager.m_pDbIOData->Alloc();
	DB_COPY_PACKET( lpDbOverlappedPlus, lpBuf, uBufSize );
	lpDbOverlappedPlus->uBufSize	= uBufSize;
	lpDbOverlappedPlus->nQueryMode	= CLOSE_GUILD_VOTE;
	PostQueuedCompletionStatus( g_DbManager.m_hIOCPGuild, 1, NULL, &lpDbOverlappedPlus->Overlapped );
}

void CDPCoreSrvr::OnCastVote( CAr & ar, LPBYTE lpBuf, u_long uBufSize )
{
	TRACE( "recv PACKETTYPE_CD_CASTVOTE\n" );
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus		= g_DbManager.m_pDbIOData->Alloc();
	DB_COPY_PACKET( lpDbOverlappedPlus, lpBuf, uBufSize );
	lpDbOverlappedPlus->uBufSize	= uBufSize;
	lpDbOverlappedPlus->nQueryMode	= CAST_GUILD_VOTE;
	PostQueuedCompletionStatus( g_DbManager.m_hIOCPGuild, 1, NULL, &lpDbOverlappedPlus->Overlapped );
}

// 투표입력의 결과
void CDPCoreSrvr::SendAddVoteResult( VOTE_INSERTED_INFO & info )
{
	BEFORESEND( ar, PACKETTYPE_DC_ADDVOTERESULT );
	ar << info;
	SEND( ar, this, DPID_ALLPLAYERS );
}


void CDPCoreSrvr::OnGuildAuthority( CAr & ar, LPBYTE lpBuf, u_long uBufSize )
{
	TRACE( "D CDPCoreSrvr::OnGuildAuthority\n" );
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus		= g_DbManager.m_pDbIOData->Alloc();
	DB_COPY_PACKET( lpDbOverlappedPlus, lpBuf, uBufSize );
	lpDbOverlappedPlus->uBufSize	= uBufSize;
	lpDbOverlappedPlus->nQueryMode	= UPDATE_GUILD_AUTHORITY;
	PostQueuedCompletionStatus( g_DbManager.m_hIOCPGuild, 1, NULL, &lpDbOverlappedPlus->Overlapped );
}

void CDPCoreSrvr::OnGuildPenya( CAr & ar, LPBYTE lpBuf, u_long uBufSize )
{
	TRACE( "D CDPCoreSrvr::OnGuildPenya\n" );
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus		= g_DbManager.m_pDbIOData->Alloc();
	DB_COPY_PACKET( lpDbOverlappedPlus, lpBuf, uBufSize );
	lpDbOverlappedPlus->uBufSize	= uBufSize;
	lpDbOverlappedPlus->nQueryMode	= UPDATE_GUILD_PENYA;
	PostQueuedCompletionStatus( g_DbManager.m_hIOCPGuild, 1, NULL, &lpDbOverlappedPlus->Overlapped );
}

void CDPCoreSrvr::OnGuildSetName( CAr & ar, LPBYTE lpBuf, u_long uBufSize )
{
	TRACE( "D CDPCoreSrvr::OnGuildSetName\n" );
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus		= g_DbManager.m_pDbIOData->Alloc();
	DB_COPY_PACKET( lpDbOverlappedPlus, lpBuf, uBufSize );
	lpDbOverlappedPlus->uBufSize	= uBufSize;
	lpDbOverlappedPlus->nQueryMode	= GUILD_SETNAME;
	PostQueuedCompletionStatus( g_DbManager.m_hIOCPGuild, 1, NULL, &lpDbOverlappedPlus->Overlapped );
}

#ifdef __GUILDWAR
void CDPCoreSrvr::OnAcptWar( CAr & ar, LPBYTE lpBuf, u_long uBufSize )
{
	TRACE( "recv PACKETTYPE_ACPT_GUILD_WAR\n" );
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus		= g_DbManager.m_pDbIOData->Alloc();
	DB_COPY_PACKET( lpDbOverlappedPlus, lpBuf, uBufSize );
	lpDbOverlappedPlus->uBufSize	= uBufSize;
	lpDbOverlappedPlus->nQueryMode	= ACPT_GUILD_WAR;
	PostQueuedCompletionStatus( g_DbManager.m_hIOCPGuild, 1, NULL, &lpDbOverlappedPlus->Overlapped );
}

void CDPCoreSrvr::OnWarEnd( CAr & ar, LPBYTE lpBuf, u_long uBufSize )
{
	TRACE( "recv PACKETTYPE_WAR_END\n" );
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus		= g_DbManager.m_pDbIOData->Alloc();
	DB_COPY_PACKET( lpDbOverlappedPlus, lpBuf, uBufSize );
	lpDbOverlappedPlus->uBufSize	= uBufSize;
	lpDbOverlappedPlus->nQueryMode	= WAR_END;
	PostQueuedCompletionStatus( g_DbManager.m_hIOCPGuild, 1, NULL, &lpDbOverlappedPlus->Overlapped );
}

void CDPCoreSrvr::OnSurrender( CAr & ar, LPBYTE lpBuf, u_long uBufSize )
{
	TRACE( "recv PACKETTYPE_SURRENDER\n" );
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus		= g_DbManager.m_pDbIOData->Alloc();
	DB_COPY_PACKET( lpDbOverlappedPlus, lpBuf, uBufSize );
	lpDbOverlappedPlus->uBufSize	= uBufSize;
	lpDbOverlappedPlus->nQueryMode	= SURRENDER;
	PostQueuedCompletionStatus( g_DbManager.m_hIOCPGuild, 1, NULL, &lpDbOverlappedPlus->Overlapped );
}

void CDPCoreSrvr::OnWarDead( CAr & ar, LPBYTE lpBuf, u_long uBufSize )
{
	TRACE( "recv PACKETTYPE_WAR_DEAD\n" );
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus		= g_DbManager.m_pDbIOData->Alloc();
	DB_COPY_PACKET( lpDbOverlappedPlus, lpBuf, uBufSize );
	lpDbOverlappedPlus->uBufSize	= uBufSize;
	lpDbOverlappedPlus->nQueryMode	= WAR_DEAD;
	PostQueuedCompletionStatus( g_DbManager.m_hIOCPGuild, 1, NULL, &lpDbOverlappedPlus->Overlapped );
}

void CDPCoreSrvr::OnWarMasterAbsent( CAr & ar, LPBYTE lpBuf, u_long uBufSize )
{
	TRACE( "recv PACKETTYPE_WAR_MASTER_ABSENT\n" );
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus		= g_DbManager.m_pDbIOData->Alloc();
	DB_COPY_PACKET( lpDbOverlappedPlus, lpBuf, uBufSize );
	lpDbOverlappedPlus->uBufSize	= uBufSize;
	lpDbOverlappedPlus->nQueryMode	= WAR_MASTER_ABSENT;
	PostQueuedCompletionStatus( g_DbManager.m_hIOCPGuild, 1, NULL, &lpDbOverlappedPlus->Overlapped );
}
#endif	// __GUILDWAR
#endif	// __NEWGUILD

void CDPCoreSrvr::OnRemoveFriend( CAr & ar, LPBYTE lpBuf, u_long uBufSize )
{
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus		= g_DbManager.m_pDbIOData->Alloc();
	DB_COPY_PACKET( lpDbOverlappedPlus, lpBuf, uBufSize );
	lpDbOverlappedPlus->uBufSize	= uBufSize;
	lpDbOverlappedPlus->nQueryMode	= REMOVE_FRIEND;
	PostQueuedCompletionStatus( g_DbManager.m_hIOCPPut, 1, NULL, &lpDbOverlappedPlus->Overlapped );
}

void CDPCoreSrvr::OnAddPartyName( CAr & ar, LPBYTE lpBuf, u_long uBufSize )
{
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus		= g_DbManager.m_pDbIOData->Alloc();
	DB_COPY_PACKET( lpDbOverlappedPlus, lpBuf, uBufSize );
	lpDbOverlappedPlus->uBufSize	= uBufSize;
	lpDbOverlappedPlus->nQueryMode	= ADD_PARTYNAME;
	PostQueuedCompletionStatus( g_DbManager.m_hIOCPPut, 1, NULL, &lpDbOverlappedPlus->Overlapped );
}


void CDPCoreSrvr::OnTag( CAr & ar, LPBYTE lpBuf, u_long uBufSize )
{
	TRACE("CDPCoreSrvr::OnTag\n");

	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus		= g_DbManager.m_pDbIOData->Alloc();
	DB_COPY_PACKET( lpDbOverlappedPlus, lpBuf, uBufSize );
	lpDbOverlappedPlus->uBufSize	= uBufSize;
	lpDbOverlappedPlus->nQueryMode	= INSERT_TAG;
	PostQueuedCompletionStatus( g_DbManager.m_hIOCPPut, 1, NULL, &lpDbOverlappedPlus->Overlapped );
}

void CDPCoreSrvr::SendTagResult( u_long idFrom, BYTE cbResult )
{
	BEFORESEND( ar, PACKETTYPE_INSERTTAG_RESULT );
	ar << idFrom;
	ar << cbResult;
	SEND( ar, this, DPID_ALLPLAYERS );
}

#ifdef __GUILD0712
void CDPCoreSrvr::SendDelPlayer( u_long idPlayer, u_long idGuild )
{
	BEFORESEND( ar, PACKETTYPE_DEL_PLAYER );
	ar << idPlayer << idGuild;
	SEND( ar, this, DPID_ALLPLAYERS );
}
#endif	// __GUILD0712

#ifdef __ADDNEWGUILD
void CDPCoreSrvr::SendGuildRejoinResetV1(DWORD owner,const char (&expiry)[13])
{
    if(!owner||!GuildRejoinTransactionV1::Minute(expiry))return;
    BEFORESEND(ar,PACKETTYPE_GUILD_REJOIN_RESET_V1);
    ar << owner;ar.Write(expiry,13);SEND(ar,this,DPID_ALLPLAYERS);
}
void CDPCoreSrvr::SendGuildInitialNameResultV1(DWORD guild,DWORD owner,DWORD outcome,const char* name)
{
    if(!guild||!owner||(outcome!=1&&outcome!=3)||!GameNamePolicyV1::Valid(name))return;
    BEFORESEND(ar,PACKETTYPE_GUILD_INITIAL_NAME_RESULT_V1);
    ar<<guild<<owner<<outcome;ar.WriteString(name);SEND(ar,this,DPID_ALLPLAYERS);
}
void CDPCoreSrvr::SendGuildRenameCommittedV1(DWORD guild,ULONGLONG publication,const char* previous,const char* desired)
{
    if(!guild||!publication||!GuildRenameTransactionV1::OldName(previous)||
        !GuildRenameTransactionV1::NewName(desired)||GuildRenameTransactionV1::SameName(previous,desired))return;
    BEFORESEND(ar,PACKETTYPE_GUILD_RENAME_COMMITTED_V1);
    ar<<guild;ar.Write(&publication,sizeof(publication));ar.WriteString(previous);ar.WriteString(desired);
    SEND(ar,this,DPID_ALLPLAYERS);
}
void CDPCoreSrvr::SendMemberTime( u_long idPlayer, LPCTSTR tGuildMember )
{
	BEFORESEND( ar, PACKETTYPE_GUILD_MEMBERTIME );
	ar << idPlayer;
	ar.WriteString( tGuildMember );
	SEND( ar, this, DPID_ALLPLAYERS );
}
#endif // __ADDNEWGUILD

#ifdef __CHARGEDITEM0728
void CDPCoreSrvr::SendBuyingInfo( PBUYING_INFO2 pbi2 )	// 3
{
	BEFORESEND( ar, PACKETTYPE_BUYING_INFO );
	ar.Write( pbi2, sizeof(BUYING_INFO2) );
	SEND( ar, this, DPID_ALLPLAYERS );
}
#endif	// __CHARGEDITEM0728



#ifdef __NPP_050308
// 현상금시스템 관련 요청처리 
void CDPCoreSrvr::OnWanted( CAr & ar, LPBYTE lpBuf, u_long uBufSize )
{
	TRACE( "recv PACKETTYPE_CD_CASTVOTE\n" );

	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus		= g_DbManager.m_pDbIOData->Alloc();
	DB_COPY_PACKET( lpDbOverlappedPlus, lpBuf, uBufSize );
	lpDbOverlappedPlus->uBufSize	= uBufSize;
	lpDbOverlappedPlus->nQueryMode	= WANTED_OP;
	PostQueuedCompletionStatus( g_DbManager.m_hIOCPGuild, 1, NULL, &lpDbOverlappedPlus->Overlapped );
}
#endif // __NPP_050308

#ifdef __J0519
void CDPCoreSrvr::SendSetPlayerName( u_long idPlayer, const char* lpszPlayer, DWORD dwData, BOOL f )
{
	BEFORESEND( ar, PACKETTYPE_QUERYSETPLAYERNAME );
	ar << idPlayer;
	ar.WriteString( lpszPlayer );
	ar << dwData << f;
	SEND( ar, this, DPID_ALLPLAYERS );
}
#endif	// __J0519

#ifdef __J0601
void CDPCoreSrvr::OnSnoopGuild( CAr & ar, LPBYTE lpBuf, u_long uBufSize )
{
	u_long idGuild;
	char lpszChat[1024]		= { 0, };
	ar >> idGuild;
	ar.ReadString( lpszChat );

	TRACE( "recv PACKETTYPE_SETSNOOPGUILD\n" );

	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus		= g_DbManager.m_pDbIOData->Alloc();
	DB_COPY_PACKET( lpDbOverlappedPlus, lpBuf, uBufSize );
	lpDbOverlappedPlus->uBufSize	= uBufSize;
	lpDbOverlappedPlus->nQueryMode	= QM_SNOOPGUILD;
	PostQueuedCompletionStatus( g_DbManager.m_hIOCPPut, 1, NULL, &lpDbOverlappedPlus->Overlapped );
}
#endif	// __J0601

CDPCoreSrvr		g_dpCoreSrvr;