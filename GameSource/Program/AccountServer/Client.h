// Client.h: interface for the CClient class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_CLIENT_H__D7971AA0_04E3_4368_9C95_F5AFD5898366__INCLUDED_)
#define AFX_CLIENT_H__D7971AA0_04E3_4368_9C95_F5AFD5898366__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "NeuzPeerClasses.h"
using namespace sai79;

class CClient : public CPeer  
{
public:
	CClient(CNeuzPeerClasses* p_NeuzPeerClasses);
	virtual ~CClient();

	virtual HRESULT			OnCreate(PDPNMSG_CREATE_PLAYER p_Message);
	virtual HRESULT			OnDestroy(PDPNMSG_DESTROY_PLAYER p_Message);
};

#endif // !defined(AFX_CLIENT_H__D7971AA0_04E3_4368_9C95_F5AFD5898366__INCLUDED_)
