// BillingPeer.h: interface for the CBillingPeer class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_BILLINGPEER_H__180A7E20_77A0_4A5B_838D_4D874EB3B324__INCLUDED_)
#define AFX_BILLINGPEER_H__180A7E20_77A0_4A5B_838D_4D874EB3B324__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "NeuzPeerClasses.h"


using namespace sai79;

class CBillingPeer : public CNeuzPeerClasses  
{
private:
	static char m_szIP[16];
	
public:
	CBillingPeer( HWND hWnd=NULL );
	virtual ~CBillingPeer();
	
	virtual VOID					OnConnect(PDPNMSG_CONNECT_COMPLETE p_Message);
	virtual BOOL					Progress(LPCTSTR p_Data);
	virtual CPeer*					AllocPeer();

	static void						SetHostAddress( const char* szHostAddress );
	static const char*				GetHostAddress();
};

#endif // !defined(AFX_BILLINGPEER_H__180A7E20_77A0_4A5B_838D_4D874EB3B324__INCLUDED_)
