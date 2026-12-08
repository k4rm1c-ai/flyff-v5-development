#ifndef __DPDATABASESRVR_H__
#define __DPDATABASESRVR_H__

#pragma once

#include "DPMng.h"
#include "MsgHdr.h"
#include "ExpBoxClaim174.h"

#undef	theClass
#define theClass	CDPDatabaseSrvr
#undef	theParameters
#define theParameters	CAr & ar, DPID, DPID, DPID, LPBYTE lpBuf, u_long uBufSize

class CDPDatabaseSrvr : public CDPMng
{
public:
//	Constructions
	CDPDatabaseSrvr();
	virtual	~CDPDatabaseSrvr();
//	Overrides
	virtual void	SysMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID idFrom );
	virtual void	UserMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID idFrom );
//	Operations
	void	SendAllPlayerID( DPID dpId );
	void	SendPlayerID( u_long idPlayer, const CHAR* lpszPlayer );
	void	SendRemovePlayerID( u_long idPlayer );
	void	SendHdr( DWORD dwHdr, DPID dpid );

#if defined(__NEWGUILD) && defined(__H0621_GUILDRANK__)
	void	SendUpdateGuildRankFinish();
#endif
	void	SendBaseGameSetting( BOOL bFirst, DPID dpid );
	void	SendMonsterRespawnSetting( int nRemoveSize, int nRemoveRespawn[], DPID dpid );
	void	SendMonsterPropSetting( BOOL bFirst, DPID dpid );
	void	SendGMChat( int nCount );
	void SendSaveReceiptV3(DPID dpid,DPID dpidCache,DPID dpidUser,DWORD owner,ULONGLONG revision,ULONGLONG expAfter,ULONGLONG sessionId,BOOL accepted,const BYTE saveId[16]);
	void SendSaveCommitV3(DPID dpid,DPID dpidCache,DPID dpidUser,DWORD owner,ULONGLONG revision,ULONGLONG expAfter,ULONGLONG sessionId,DWORD outcome,LONGLONG currentRevision,LONGLONG currentExp,const BYTE saveId[16],ULONGLONG deathDeadline,BYTE guildRejoinOutcome=0);
    void ApplyGuildRejoinCacheV1(DWORD owner,DWORD slot,DWORD serial,DWORD count,DWORD itemId=26203);
    void SendExpBoxClaimResultV1(DPID dpid,DPID dpidCache,DPID dpidUser,const ExpBoxClaim174::Result& result);
    void SendPkGroundResultV1(DPID route,DPID cache,DPID user,const BYTE eventId[16],const BYTE claimId[16],DWORD kind,DWORD outcome,ULONGLONG revision,BOOL committed,BOOL retired);

	// 나중에 USES_PFNENTRIES; 밑으로 옮기자 
	void	OnSaveConcurrentUserNumber( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize );
	
	USES_PFNENTRIES;
//	Handlers
	void	OnRemoveConnection( DPID dpid );
	void	OnJoin( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize );
	void	OnSavePlayer( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize );
	void OnSavePlayerTagged( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize );
	void OnSavePlayerV3( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize );
	void OnSavePlayerTaggedV3( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize );
    void OnPkGroundDrop179(CAr& ar,DPID dpid,DPID dpidCache,DPID dpidUser,LPBYTE lpBuf,u_long uBufSize);
    void OnPkGroundClaim180(CAr& ar,DPID dpid,DPID dpidCache,DPID dpidUser,LPBYTE lpBuf,u_long uBufSize);
    void OnPkGroundRecover180(CAr& ar,DPID dpid,DPID dpidCache,DPID dpidUser,LPBYTE lpBuf,u_long uBufSize);
	void HandleSavePlayer( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize, BOOL tagged, BOOL fenced, BOOL guildRejoin=FALSE, BOOL guildRename=FALSE );
    void OnSavePlayerGuildRejoinV1(CAr& ar,DPID dpid,DPID dpidCache,DPID dpidUser,LPBYTE lpBuf,u_long uBufSize);
    void OnSavePlayerGuildRenameV1(CAr& ar,DPID dpid,DPID dpidCache,DPID dpidUser,LPBYTE lpBuf,u_long uBufSize);
    void OnSaveDeliveryRelease(CAr& ar,DPID dpid,DPID cache,DPID user,LPBYTE,u_long);
//
	void	OnLogItem( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize );
	void	OnLogQuest( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize );

	void	OnLogPlayConnect( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize );
	void	OnLogPlayDeath( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize );
	void	OnLogLevelUp( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize );
	void	OnLogServerDeath( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize );
	void	OnLogUniqueItem( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize );
	void	OnChangeBankPass( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize );
	void	OnGammaChat( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize );
#ifdef __J0315
	void	OnFrequency( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize );
#endif	// __J0315
	void	OnLogPkPvp( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize );

#ifdef __SCHOOL0701
	void	OnLogSchool( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize );
#endif // __SCHOOL0701
	
#ifdef __NEWGUILD
	// WorldServer에게 길드창고를 쿼리하라는 패킷을 받고 쿼리를 진행하는 함수
	void	OnQueryGuildBank( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize );
	void	OnGuildBankUpdate( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize );
	void	OnGuildRealPay( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize );
	void	OnGuildContribution( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize );
#endif

#if defined(__NEWGUILD) && defined(__H0621_GUILDRANK__)
	void	OnUpdateGuildRanking( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize );
#ifdef __H0809_GUILDRANK__
	void	OnUpdateGuildRankingDB( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize );
#endif // __H0809_GUILDRANK__
#endif

#ifdef __SCHOOL0701
	void	OnSchoolReport( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize );
#endif	// __SCHOOL0701
#ifdef __CHARGEDITEM0728
	void	OnBuyingInfo( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize );
#endif	// __CHARGEDITEM0728
#ifdef	__SERVERBATTLE0828
	void	OnOpenBattleServer( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize );
	void	OnCloseBattleServer( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize );
//	void	OnJoinBattleServer( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize );
#endif	// __SERVERBATTLE0828

#ifdef __GUILDQUEST0826
	void	OnQueryGuildQuest( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize );
	void	OnInsertGuildQuest( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize );
	void	OnUpdateGuildQuest( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize );
#ifdef __REMOVEGUILDQUEST0302
	void	OnDeleteGuildQuest( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize );
#endif	// __REMOVEGUILDQUEST0302
#endif	// __GUILDQUEST0826

#ifdef __J0519
	void	OnQuerySetPlayerName( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize );
#endif	// __J0519
};

#endif	// __DPDATABASESRVR_H__