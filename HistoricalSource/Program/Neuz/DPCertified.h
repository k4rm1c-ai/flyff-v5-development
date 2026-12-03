#ifndef __DPCERTIFIED_H__
#define	__DPCERTIFIED_H__

#include "dpmng.h"
#include "msghdr.h"
#include "misc.h"

#undef	theClass
#define theClass	CDPCertified
#undef theParameters
#define theParameters	CAr & ar

class CDPCertified : public CDPMng
{
private:
	BOOL	m_bDestroy;
	BOOL	m_fConn;
	CTimer	m_timer;
public:
	DWORD	m_dwSizeofServerset;
	SERVER_DESC		m_aServerset[128];
public:
//	Constructions
	CDPCertified();
	virtual	~CDPCertified();
//	Overrides
	virtual void	SysMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID dpId );
	virtual void	UserMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID dpId );
//	Operations
	void	Destroy( BOOL bDestroy );
	BOOL	IsDestroyed( void );
	BOOL	IsConnected( void );
	void	Ping( void );
	void	SendNewAccount( LPCSTR lpszAccount, LPCSTR lpszpw );
	LPCTSTR GetServerName( int nServerIndex );

#ifdef __CRYPTPW
	void	SendCertify( LPCSTR lpszAccount, LPCSTR lpszpw, BOOL bEncrypt = FALSE );
#else	// __CRYPTPW
	void	SendCertify( LPCSTR lpszAccount, LPCSTR lpszpw );
#endif	// __CRYPTPW
#ifdef __CRYPTPW
public:
	static void	md5( char* out, const char* in );
public:
#endif	// __CRYPTPW

	void	SendHdr( DWORD dwHdr );
	void	SendCloseExistingConnection( const char* lpszAccount, const char* lpszpw );

	USES_PFNENTRIES;

	// Handlers
	void	OnSrvrList( CAr & ar );
	void	OnError( CAr & ar );
	void	OnRetry( CAr & ar );
#ifdef __KEEP_ALIVE1116
	void	OnKeepAlive( CAr & ar );
#endif	// __KEEP_ALIVE1116
};

inline void CDPCertified::Destroy( BOOL bDestroy )
	{	m_bDestroy	= bDestroy;	}
inline BOOL CDPCertified::IsDestroyed( void )
	{	return( m_bDestroy );	}
inline void CDPCertified::SendHdr( DWORD dwHdr )
{
	BEFORESEND( ar, dwHdr );
	SEND( ar, this, DPID_SERVERPLAYER );
}
inline void CDPCertified::Ping( void )
{
	if( m_timer.IsTimeOut() ) {
		m_timer.Reset();
		SendHdr( PACKETTYPE_PING );
	}

	if( m_bDestroy ) {
		DeleteDPObject();
		m_bDestroy	= FALSE;
	}
}

inline BOOL CDPCertified::IsConnected( void )
	{	return( m_fConn );	}

#endif	// __DPCERTIFIED_H__