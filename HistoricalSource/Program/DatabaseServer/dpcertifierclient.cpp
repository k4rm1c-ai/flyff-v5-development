#include "StdAfx.h"
#include "dploginsrvr.h"
#include "dpcertifierclient.h"

extern	CDPLoginSrvr	g_dpLoginSrvr;
extern	APP_INFO	g_appInfo;

CDPCertifierClient::CDPCertifierClient()
{

}

CDPCertifierClient::~CDPCertifierClient()
{

}

void CDPCertifierClient::SysMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID idFrom )
{
/*
	switch( lpMsg->dwType )
	{
		case DPSYS_DESTROYPLAYERORGROUP:
			{
				break;
			}
		case DPSYS_SESSIONLOST:
			{
				break;
			}
	}
*/
}

void CDPCertifierClient::UserMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID idFrom )
{
	
}

void CDPCertifierClient::SendLeave( char* lpString )
{
	BEFORESEND( ar, PACKETTYPE_LEAVE );
	ar.WriteString( lpString );
	SEND( ar, this, DPID_SERVERPLAYER );
}

CDPCertifierClient	g_dpCertifierClient;