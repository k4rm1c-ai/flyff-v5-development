#include "stdafx.h"
#include "dpcertifier.h"
#include "dpaccountclient.h"

#ifdef __TRACE1027
#include "..\_UnhandledException\exceptionhandler.h"
#endif	// __TRACE1027

#ifdef __CLEARDUM1105
#include "user.h"
#endif	// __CLEARDUM1105

extern	CDPCertifier	g_dpCertifier;

CDPAccountClient::CDPAccountClient()
{
	BEGIN_MSG;
	ON_MSG( PACKETTYPE_ADD_ACCOUNT, &CDPAccountClient::OnAddAccount );
	ON_MSG( PACKETTYPE_DESTROY_PLAYER, &CDPAccountClient::OnDestroyPlayer );
#ifdef __MSVR
	ON_MSG( PACKETTYPE_SRVR_LIST, &CDPAccountClient::OnServersetList );
	ON_MSG( PACKETTYPE_PLAYER_COUNT, &CDPAccountClient::OnPlayerCount );
#endif	// __MSVR
	ON_MSG( PACKETTYPE_ENABLE_SERVER, &CDPAccountClient::OnEnableServer );
}

CDPAccountClient::~CDPAccountClient()
{
}

void CDPAccountClient::SysMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID idFrom )
{
	switch( lpMsg->dwType )
	{
		case DPSYS_DESTROYPLAYERORGROUP:
		case DPSYS_SESSIONLOST:
			break;
	}
}

void CDPAccountClient::UserMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID idFrom )
{
	static size_t	nSize	= sizeof(DPID);

	LPBYTE lpBuf	= (LPBYTE)lpMsg + nSize;
	ULONG	uBufSize	= dwMsgSize - nSize;
	DPID dpid2	= *(UNALIGNED LPDPID)lpMsg;

	CAr ar( lpBuf, uBufSize );
	GETTYPE( ar );

#ifdef __TRACE1027
	ADDERRORSEQ( 1, dw );
#endif	// __TRACE1027

	void ( theClass::*pfn )( theParameters )	=	GetHandler( dw );
//	ASSERT( pfn );
	if( pfn )
		( this->*( pfn ) )( ar, dpid2 );
}

void CDPAccountClient::SendAddAccount( char* lpAddr, LPCTSTR lpszAccount, BYTE cbAccountFlag, DPID idFrom, int fCheck )
{
	BEFORESENDSOLE( ar, PACKETTYPE_ADD_ACCOUNT, idFrom );
	ar.WriteString( lpAddr );
	ar.WriteString( lpszAccount );
	ar << cbAccountFlag;

#ifdef __BILLING0712
	ar << fCheck;
#endif//__BILLING0712

	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPAccountClient::SendRemoveAccount( DPID idFrom )
{
	BEFORESENDSOLE( ar, PACKETTYPE_REMOVE_ACCOUNT, idFrom );
	SEND( ar, this, DPID_SERVERPLAYER );
}

#ifdef __MSVR
void CDPAccountClient::SendRoute( DWORD dwIdofServer, u_long uIdofMulti, DPID idFrom )
#else	// __MSVR
void CDPAccountClient::SendRoute( DWORD dwIdofServer, DPID idFrom )
#endif	// __MSVR
{
	BEFORESENDSOLE( ar, PACKETTYPE_ROUTE, idFrom );
	ar << dwIdofServer;
#ifdef __MSVR
	ar << uIdofMulti;
#endif	// __MSVR
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPAccountClient::SendPing( DPID idFrom )
{
	BEFORESENDSOLE( ar, PACKETTYPE_PING, idFrom );
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPAccountClient::SendCloseExistingConnection( const char* lpszAccount )
{
	BEFORESENDSOLE( ar, PACKETTYPE_CLOSE_EXISTING_CONNECTION, DPID_UNKNOWN );
	ar.WriteString( lpszAccount );
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPAccountClient::OnAddAccount( CAr & ar, DPID dpid )
{
	BYTE	cbResult;
	DWORD	dwAuthKey = 0;
	BYTE	cbAccountFlag = 0;
	long	lTimeSpan = 0;

	ar >> cbResult;
	ar >> dwAuthKey;
	ar >> cbAccountFlag;

#ifdef __BILLING0712
	ar >> lTimeSpan;
#endif

	switch( cbResult )
	{
		case ACCOUNT_DUPLIACTE:					// 중복 에러
			g_dpCertifier.SendError( ERROR_DUPLICATE_ACCOUNT, dpid );
			break;
		case ACCOUNT_CHECK_OK:					// 성공
			{
#			ifdef __CLEARDUM1105
				CUser* pUser	= CUserMng::GetInstance()->GetUser( dpid );
				if( pUser )
					pUser->m_dwTick	= 0xffffffff;
#			endif	// __CLEARDUM1105
				g_dpCertifier.SendServerList( dpid, dwAuthKey, cbAccountFlag, lTimeSpan );
				break;
			}
		case ACCOUNT_EXTERNAL_ADDR:				// 허용되지 않는 주소 
			g_dpCertifier.SendError( ERROR_EXTERNAL_ADDR, dpid );
			break;
		case ACCOUNT_OVERFLOW:					// 인원초과
			g_dpCertifier.SendError( ERROR_OVERFLOW, dpid );
			break;
		case ACCOUNT_BILLING_INFO_FAILED:		// 빌링 정보 없음
			g_dpCertifier.SendError( ERROR_BILLING_INFO_FAILED, dpid );
			break;
		case ACCOUNT_BILLING_DATABASE_ERROR:	// 빌링 DB 에러 
			g_dpCertifier.SendError( ERROR_BILLING_DATABASE_ERROR, dpid );
			break;
		case ACCOUNT_BILLING_TIME_OVER:			// 빌링 사용시간 만료 
			g_dpCertifier.SendError( ERROR_BILLING_TIME_OVER, dpid );
			break;
		case ACCOUNT_BILLING_OTHER_ERROR:		// 빌링 기타 다른 에러 
			g_dpCertifier.SendError( ERROR_BILLING_OTHER_ERROR, dpid );
			break;
		case ACCOUNT_BILLING_DISCONNECTED:
			g_dpCertifier.SendError( ERROR_BILLING_DISCONNECTED, dpid );
			break;
		case ACCOUNT_IPCUT_ADDR:
			g_dpCertifier.SendError( ERROR_IP_CUT, dpid );
			break;
		default:
			Error("CDPAccountClient::OnAddAccount result:%d ", cbResult );
		#ifdef __CLEARDUM1105
			CUser* pUser	= CUserMng::GetInstance()->GetUser( dpid );
			if( pUser )
				Error("account: %s", pUser->m_pszAccount );
		#endif // __CLEARDUM1105
			break;
	}
}

void CDPAccountClient::OnDestroyPlayer( CAr & ar, DPID dpid )
{
	g_dpCertifier.DestroyPlayer( dpid );
}

#ifdef __MSVR
void CDPAccountClient::OnServersetList( CAr & ar, DPID dpid )
{
#ifdef __BOT1021
	ar.ReadString( g_dpCertifier.m_szVer );
#endif	// __BOT1021
	ar >> g_dpCertifier.m_dwSizeofServerset;
	LPSERVER_DESC pServer;

	int i = 0;
for( i = 0; i < g_dpCertifier.m_dwSizeofServerset; i++ )
	{
		pServer		= g_dpCertifier.m_aServerset + i;
		ar >> pServer->dwParent;
		ar >> pServer->dwID;
		ar.ReadString( pServer->lpName );
		ar.ReadString( pServer->lpAddr );
#ifdef __18
		ar >> pServer->b18;
#endif	// __18
		ar >> pServer->lCount;
		ar >> pServer->lEnable;
		ar >> pServer->lMax;
		ar >> pServer->bPKChannel;

//		if( pServer->dwParent != NULL_ID )
		{
			u_long uId	= pServer->dwParent * 100 + pServer->dwID;
			g_dpCertifier.m_2ServersetPtr.insert( map<u_long, LPSERVER_DESC>::value_type( uId, pServer ) );
		}
	}
}

void CDPAccountClient::OnPlayerCount( CAr & ar, DPID dpid )
{
	u_long uId;
	long lCount;
	ar >> uId >> lCount;

	map<u_long, LPSERVER_DESC>::iterator i2	= g_dpCertifier.m_2ServersetPtr.find( uId );
	if( i2 != g_dpCertifier.m_2ServersetPtr.end() )
		InterlockedExchange( &i2->second->lCount, lCount );
}
#endif	// __MSVR

void CDPAccountClient::OnEnableServer( CAr & ar, DPID dpid )
{
	u_long uId;
	long lEnable;
	ar >> uId >> lEnable;

	map<u_long, LPSERVER_DESC>::iterator i2	= g_dpCertifier.m_2ServersetPtr.find( uId );
	if( i2 != g_dpCertifier.m_2ServersetPtr.end() )
		InterlockedExchange( &i2->second->lEnable, lEnable );
}

CDPAccountClient	g_dpAccountClient;