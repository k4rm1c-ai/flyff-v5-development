// BillingPeer.cpp: implementation of the CBillingPeer class.
//
//////////////////////////////////////////////////////////////////////
#include "stdafx.h"
#include "client.h"
#include "BillingPeer.h"

char CBillingPeer::m_szIP[16];
//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////


CBillingPeer::CBillingPeer(HWND hWnd) : CNeuzPeerClasses(hWnd)
{
	OnCreate();
}

CBillingPeer::~CBillingPeer()
{
	
}


CPeer* CBillingPeer::AllocPeer()
{
	return new CClient( this );
}

VOID CBillingPeer::OnConnect(PDPNMSG_CONNECT_COMPLETE p_Message)
{
	CNeuzPeerClasses::OnConnect(p_Message);
}

BOOL CBillingPeer::Progress(LPCTSTR p_Data)
{

	return CNeuzPeerClasses::Progress(p_Data);
}

void CBillingPeer::SetHostAddress( const char* szHostAddress ) 
{
	memcpy( m_szIP, szHostAddress, 16 );
}

const char* CBillingPeer::GetHostAddress() 
{
	return m_szIP;
}


