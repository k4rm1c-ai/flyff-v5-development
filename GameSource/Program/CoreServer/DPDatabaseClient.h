#ifndef __DPDATABASECLIENT_H__
#define	__DPDATABASECLIENT_H__

#include "DPMng.h"
#include "msghdr.h"
#include "misc.h"
#include "guild.h"

#undef	theClass
#define theClass	CDPDatabaseClient
#undef theParameters
#define theParameters	CAr & ar


class CDPDatabaseClient : public CDPMng
{
public:
//	Constructions
	CDPDatabaseClient();
	virtual	~CDPDatabaseClient();
//	Operations
	virtual void	SysMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID dpId );
	virtual void	UserMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID dpId );

#ifdef __NEWGUILD
//	void	SendCreateGuild( u_long idPlayer, u_long idGuild, const char* szGuild );
	void	SendCreateGuild( GUILD_MEMBER_INFO* info, int nSize, u_long idGuild, const char* szGuild );
	void	SendDestroyGuild( u_long idGuild, u_long idMaster );
	void	SendAddGuildMember( u_long idPlayer, u_long idGuild, u_long DoidPlayer );
	void	SendRemoveGuildMember( u_long idPlayer, u_long idGuild, u_long DoidPlayer );
	void	SendGuildMemberLv( u_long idPlayer, int nMemberLv );
	
#ifdef __ADDNEWGUILD
	void	SendGuildClass( u_long idPlayer, int nClass );
	void	SendGuildNickName( u_long idPlayer, LPCTSTR strNickName );
#endif // __ADDNEWGUILD
	
	void	SendGuildLogo( u_long idGuild, DWORD dwLogo );
	void	SendGuildContribution( CONTRIBUTION_CHANGED_INFO & info );
	void	SendGuildNotice( u_long idGuild, LPCTSTR szNotice );
	void	SendGuildAuthority( u_long idGuild, DWORD adwAuthority[] );
	void	SendGuildPenya( u_long idGuild, DWORD adwPenya[] );
	void	SendGuildSetName( u_long uidGuild, char * szName, u_long owner );

	void	OnAddVoteResult( CAr & ar );

	void	SendAddVote( u_long idGuild, const char* szTitle, 
		                 const char* szQuestion, char szSelections[4][MAX_BYTE_VOTESELECT] );
	void	SendRemoveVote( u_long idVote );
	void	SendCloseVote( u_long idVote );
	void	SendCastVote( u_long idVote, BYTE cbSelection );

#ifdef __GUILDWAR
	void	SendAcptWar( u_long idWar, u_long idDecl, u_long idAcpt );
#ifdef __SL0722
	void	SendWarEnd( u_long idWar, u_long idDecl, u_long idAcpt, int nWptDecl, int nWptAcpt, int nType, CTime Time, int nWinPointDecl, int nWinPointAcpt, int nGetPointDecl, int nGetPointAcpt );
#else // __SL0722
	void	SendWarEnd( u_long idWar, u_long idDecl, u_long idAcpt, int nWptDecl, int nWptAcpt, int nType );
#endif // __SL0722
	void	SendSurrender( u_long idWar, u_long idPlayer, u_long idGuild );
	void	SendWarDead( u_long idWar, u_long idGuild );
	void	SendWarMasterAbsent( u_long idWar, u_long idGuild );
#endif	// __GUILDWAR
#endif	// __NEWGUILD

#ifdef __J0601
	void	SendSnoopGuild( u_long idGuild, u_long idPlayer, const char* lpszChat );
#endif	// __J0601
	
#if defined(__NEWGUILD) && defined(__H0621_GUILDRANK__)
	void	OnUpdateGuildRankFinish( CAr & ar );
#endif

	void	SendRemoveFriend( u_long uidPlayer, u_long uidFriend );
	void	SendAddPartyName( u_long uidPlayer, const char * sParty );
	void	SendTag( u_long idFrom, u_long idTo, LPCTSTR lpszString );
	void	SendCTWanted( BYTE byReqType, u_long idPlayer, int nGold, long nEnd, LPCTSTR szMsg );

	USES_PFNENTRIES;
	void	OnPartyName( CAr & ar );
	void	OnGlobalData( CAr & ar );
	void	OnInsertTagResult( CAr & ar );
#ifdef __GUILD0712
	void	OnDelPlayer( CAr & ar );
#endif	// __GUILD0712
	
#ifdef __ADDNEWGUILD
	void	OnGuildMemberTime( CAr & ar );
    void OnGuildRejoinResetV1(CAr& ar);
    void OnGuildRenameCommittedV1(CAr& ar);
    void OnGuildInitialNameResultV1(CAr& ar);
    std::map<DWORD,ULONGLONG> m_guildRenamePublication;
#endif // __ADDNEWGUILD

#ifdef __CHARGEDITEM0728
	void	OnBuyingInfo( CAr & ar );
#endif	// __CHARGEDITEM0728

	void	OnTCList( CAr & ar );

#ifdef __J0519
	void	OnSetPlayerName( CAr & ar );
#endif	// __J0519
};


#endif	// __DPDATABASECLIENT_H__