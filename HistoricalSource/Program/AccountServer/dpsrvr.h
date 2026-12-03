#ifndef __DPSRVR_H__
#define	__DPSRVR_H__

#include "dpmng.h"
#include "msghdr.h"
#include "misc.h"
#include <map>

using	namespace	std;

#undef	theClass
#define theClass	CDPSrvr
#undef theParameters
#define theParameters	CAr & ar, DPID, DPID

#define MAX_IP 2048

typedef map<string, int>	STRING2INT;

class CDPSrvr : public CDPMng<CBuffer>
{
public:
	bool	m_bCheckAddr;		// 접속하는 account의 address를 검사해야 하는가?
	int		m_nMaxConn;
	CMclCritSec		m_csAddrPmttd;
	char	m_sAddrPmttd[128][16];
	int		m_nSizeofAddrPmttd;
	

	CMclCritSec		m_csIPCut;
	STRING2INT m_sIPCut;
	int		m_nIPCut[MAX_IP][3];
	int		m_nSizeofIPCut;
	

#ifdef __MSVR
	DWORD	m_dwSizeofServerset;
	SERVER_DESC		m_aServerset[128];
	map<u_long, LPSERVER_DESC>	m_2ServersetPtr;
#endif	// __MSVR
#ifdef __BOT1021
	char	m_szVer[32];
#endif	// __BOT1021

public:
//	Constructions
	CDPSrvr();
	virtual	~CDPSrvr();
//	Overrides
	virtual void	SysMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID idFrom );
	virtual void	UserMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID idFrom );
// Operations
	void	CloseExistingConnection( LPCTSTR lpszAccount, LONG lError );
	bool	LoadAddrPmttd( LPCTSTR lpszFileName );
#ifdef __S1025_IP_CUT
	BOOL	LoadIPCut( LPCSTR lpszFileName );
#endif // __S1025_IP_CUT
	void	DestroyPlayer( DPID dpid1, DPID dpid2 );

	void	OnAddConnection( DPID dpid );
	void	OnRemoveConnection( DPID dpid );

	void	SendServersetList( DPID dpid );
	void	SendPlayerCount( u_long uId, long lCount );

	BOOL	EnableServer( DWORD dwParent, DWORD dwID, long lEnable );
	void	SendEnableServer( u_long uId, long lEnable );
	void	OnAfterChecking( BYTE f, LPCTSTR lpszAccount, DPID dpid1, DPID dpid2, DWORD dwAuthKey, BYTE cbAccountFlag, long lTimeSpan );

	BOOL	IsABClass( LPCSTR lpszIP );
	void	GetABCClasstoString( LPCSTR lpszIP, char * lpABClass, int &nCClass );
	void	InitIPCut( void );
//	Handlers
	USES_PFNENTRIES;
	void	OnAddAccount( CAr & ar, DPID dpid1, DPID dpid2 );
	void	OnRemoveAccount( CAr & ar, DPID dpid1, DPID dpid2 );
	void	OnPing( CAr & ar, DPID dpid1, DPID dpid2 );
	void	OnCloseExistingConnection( CAr & ar, DPID dpid1, DPID dpid2 );
};

#endif	// __DPCRTFRSRVR_H__