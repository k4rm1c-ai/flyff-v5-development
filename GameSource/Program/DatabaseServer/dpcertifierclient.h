#ifndef	__DPCERTIFIERCLIENT_H__
#define	__DPCERTIFIERCLIENT_H__

#include "dpmng.h"
#include "msghdr.h"
#include "svrmng.h"

#undef	theClass
#define theClass	CDPCertifierClient

class CDPCertifierClient : public CDPMng
{
public:
	CSvrMng		m_SvrMng;
public:
//	Constructions
	CDPCertifierClient();
	virtual	~CDPCertifierClient();
//	Overrides
	virtual	void	SysMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID idFrom );
	virtual	void	UserMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID idFrom );
//	Operations
	void	SendLeave( char* lpString );
//	Handlers
};

#endif	// __DPCERTIFIERCLIENT_H__