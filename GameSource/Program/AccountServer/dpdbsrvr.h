#ifndef __DPDBSRVR_H__
#define	__DPDBSRVR_H__

#include "dpmng.h"
#include "msghdr.h"

#undef	theClass
#define theClass	CDPDBSrvr
#undef theParameters
#define theParameters	CAr & ar, DPID dpid, LPBYTE lpBuf, u_long uBufSize

class CAccount;

class CDPDBSrvr : public CDPMng<CBuffer>
{
public:
//	Constructions
	CDPDBSrvr();
	virtual	~CDPDBSrvr();

//	Overrides
	virtual void	SysMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID dpId );
	virtual void	UserMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID dpId );

// Operations
	void	SendOneHourNotify( CAccount* pAccount );
	void	SendPlayerCount( void );
	void	OnRemoveConnection( DPID dpid );
	void	SendCloseExistingConnection( const char*lpszAccount, LONG lError, DWORD authKey );
	void	SendFail( long lError, const char* lpszAccount, DPID dpid, DWORD authKey, DPID client );
	void	SendBuyingInfo( PBUYING_INFO2 pbi2 );
	void	SendLogSMItem( );
	
#ifdef __S0114_RELOADPRO
	void	SendReloadAccount();
#endif // __S0114_RELOADPRO

//	Handlers
	USES_PFNENTRIES;
	void	OnAddConnection( CAr & ar, DPID dpid, LPBYTE lpBuf, u_long uBufSize );
	void	OnRemoveAccount( CAr & ar, DPID dpid, LPBYTE lpBuf, u_long uBufSize );
	void	OnGetPlayerList( CAr & ar, DPID dpid, LPBYTE lpBuf, u_long uBufSize );
	void	OnJoin( CAr & ar, DPID dpid, LPBYTE lpBuf, u_long uBufSize );
	void	OnRemoveAllAccounts( CAr & ar, DPID dpid, LPBYTE lpBuf, u_long uBufSize );
#ifdef __CHARGEDITEM0728
	void	OnBuyingInfo( CAr & ar, DPID dpid, LPBYTE lpBuf, u_long uBufSize );
#endif	// __CHARGEDITEM0728
#ifdef __SERVERBATTLE0828
	void	OnOpenBattleServer( CAr & ar, DPID dpid, LPBYTE lpBuf, u_long uBufSize );
	void	OnCloseBattleServer( CAr & ar, DPID dpid, LPBYTE lpBuf, u_long uBufSize );
#endif	// __SERVERBATTLE0828
#ifdef __S0114_RELOADPRO
	void	OnCompleteReloadProject( CAr & ar, DPID dpid, LPBYTE lpBuf, u_long uBufSize );
#endif // __S0114_RELOADPRO
};

#endif	// __DPDBSRVR_H__