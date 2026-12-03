// Client.cpp: implementation of the CClient class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "Client.h"
#include "BillingPeer.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[]=__FILE__;
#define new DEBUG_NEW
#endif

extern CBillingPeer*	g_peer;
//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CClient::CClient(CNeuzPeerClasses* p_NeuzPeerClasses) : CPeer(p_NeuzPeerClasses)
{

}

CClient::~CClient()
{

}

HRESULT CClient::OnCreate(PDPNMSG_CREATE_PLAYER p_Message)
{
	if ( CPeer::OnCreate(p_Message) == S_OK )
	{
		return S_OK;
	}
	
	return S_FALSE;
}

HRESULT CClient::OnDestroy(PDPNMSG_DESTROY_PLAYER p_Message)
{
	if ( CPeer::OnDestroy(p_Message) == S_OK )
	{
		::PostMessage( g_peer->m_hWnd, WM_CONNENT_BILLING, 0, 0 );
		return S_OK;
	}
	return S_FALSE;
}


