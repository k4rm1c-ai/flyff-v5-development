#include "stdafx.h"
#include "dpaccountclient.h"
#include "dpcertifier.h"
#include "dbmanager.h"
#include "LegacyLoginIngressV1.h"

#ifdef __TRACE1027
#include "..\_UnhandledException\exceptionhandler.h"
#endif	// __TRACE1027

#ifdef __CLEARDUM1105
#include "user.h"
#endif	// __CLEARDUM1105

extern	CDPAccountClient	g_dpAccountClient;
extern	CDbManager			g_DbManager;

CLoginLimit::CLoginLimit()
{
	m_nLimitation		= INT_MAX;
	m_dwTick			= 0;
	m_nRequestPerSecond	= 0;
}

// 초당 login시도가 제한을 넘는지 체크한다.  ( true - 제한을 넘는다 )
bool CLoginLimit::Check()
{
	m_nRequestPerSecond++;
	if( GetTickCount() > m_dwTick )
	{
		m_dwTick = GetTickCount() + 1000;
		m_nRequestPerSecond = 1;
	}

	return ( m_nRequestPerSecond > m_nLimitation );
}

CDPCertifier::CDPCertifier()
{
	m_dwSizeofServerset		= 0;
#ifdef __BOT1021
	*m_szVer	= '\0';
#endif	// __BOT1021
	BEGIN_MSG;
	ON_MSG( PACKETTYPE_CERTIFY, &CDPCertifier::OnCertify );
	ON_MSG( PACKETTYPE_PING, &CDPCertifier::OnPing );
	ON_MSG( PACKETTYPE_CLOSE_EXISTING_CONNECTION, &CDPCertifier::OnCloseExistingConnection );
#ifdef __KEEP_ALIVE1116
	ON_MSG( PACKETTYPE_KEEP_ALIVE, &CDPCertifier::OnKeepAlive );
#endif	// __KEEP_ALIVE1116
}

CDPCertifier::~CDPCertifier()
{

}

void CDPCertifier::SetLimitation( int nLimit )
{
	if( nLimit > 0 )
		m_limit.SetLimitation( nLimit );
}

void CDPCertifier::SysMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID dpid )
{
	switch( lpMsg->dwType )
	{
		case DPSYS_CREATEPLAYERORGROUP:
			{
				LPDPMSG_CREATEPLAYERORGROUP lpCreatePlayer	= (LPDPMSG_CREATEPLAYERORGROUP)lpMsg;
				OnAddConnection( lpCreatePlayer->dpId );
				break;
			}
		case DPSYS_DESTROYPLAYERORGROUP:
			{
				LPDPMSG_DESTROYPLAYERORGROUP lpDestroyPlayer	= (LPDPMSG_DESTROYPLAYERORGROUP)lpMsg;
				OnRemoveConnection( lpDestroyPlayer->dpId );
				break;
			}
	}
}

void CDPCertifier::UserMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID dpid )
{
	CAr ar( (LPBYTE)lpMsg, dwMsgSize );
	
	if( dwMsgSize < 4 )
	{
		WriteError( "PACKET//0" );
		return;
	}

	GETTYPE( ar );
	void ( theClass::*pfn )( theParameters )
		=	GetHandler( dw );

#ifdef __TRACE1027
	ADDERRORSEQ( 0, dw );
#endif	// __TRACE1027

//	ASSERT( pfn );
	if( pfn )
		( this->*( pfn ) )( ar, dpid, (LPBYTE)lpMsg + sizeof(DWORD), dwMsgSize - sizeof(DWORD) );
}

void CDPCertifier::OnAddConnection( DPID dpid )
{
#ifdef __CLEARDUM1105
	CUserMng::GetInstance()->AddUser( dpid );
#endif	// __CLEARDUM1105
}

#if defined(__THAI24HOUR)
// 태국의 경우 돌아오는 22:00시까지의 남은 시간을 초단위로 보낸다.
long GetPlayLeftTime( BYTE cbAccountFlag )
{
	if( cbAccountFlag & ACCOUNT_FLAG_18 )	// 성인은 남은 22:00시에 끊기지 않기에, 시간을 알리지 않게함 
		return 0;		

	CTime cur = CTime::GetCurrentTime();
	
	CTimeSpan span; 
	if( cur.GetHour() < 22 )
	{
		CTime target( cur.GetYear(), cur.GetMonth(), cur.GetDay(), 22, 0, 0 );
		span = target - cur;
	}
	else
	{
		CTime target( cur.GetYear(), cur.GetMonth(), cur.GetDay(), 24, 0, 0 );
		span = target - cur;

		CTimeSpan ts( 0, 22, 0, 0 ); 
		span += ts;
	}

	return max( span.GetTotalSeconds(), 1 );	// 적어도 1초 이상 ( 0 과 구분하기 위해서 )
}

#endif

void CDPCertifier::SendServerList( DPID dpId, DWORD dwAuthKey, BYTE cbAccountFlag, long lTimeSpan )
{
	BEFORESEND( ar, PACKETTYPE_SRVR_LIST );
	ar << dwAuthKey;
#ifdef __18
	ar << cbAccountFlag;
#endif

#ifdef __BILLING0712	   
	ar << lTimeSpan;
#endif

#if defined(__THAI24HOUR)
	long lTimeLeft = GetPlayLeftTime( cbAccountFlag );	// 태국의 경우 돌아오는 22:00시까지의 남은 시간을 보낸다.
	ar << lTimeLeft;
#endif

	ar << m_dwSizeofServerset;
	int i = 0;
for( i = 0; i < m_dwSizeofServerset; i++ )
	{
		LPSERVER_DESC pServer = m_aServerset + i;

#ifdef __MSVR
		ar << pServer->dwParent;
#endif	// __MSVR
		ar << pServer->dwID;
		ar.WriteString( pServer->lpName );
		ar.WriteString( pServer->lpAddr );
#ifdef __18
		ar << pServer->b18;
#endif	// __18
#ifdef __MSVR
		ar << pServer->lCount;
#endif	// __MSVR
		ar << pServer->lEnable;
		ar << pServer->lMax;
		ar << pServer->bPKChannel;
	}
	SEND( ar, this, dpId );
}

void CDPCertifier::SendError( LONG lError, DPID dpId )
{
	BEFORESEND( ar, PACKETTYPE_ERROR );
	ar << lError;
	SEND( ar, this, dpId );
}

// Handlers
/*________________________________________________________________________________*/
void CDPCertifier::OnRemoveConnection( DPID dpid )
{
#ifdef __CLEARDUM1105
	CUserMng::GetInstance()->RemoveUser( dpid );
#endif	// __CLEARDUM1105
	g_dpAccountClient.SendRemoveAccount( dpid );
}

void CDPCertifier::OnCertify( CAr & ar, DPID dpid, LPBYTE lpBuf, u_long uBufSize )
{
    static_assert(sizeof(TCHAR)==1,"Legacy account packet requires ANSI");
    LegacyLoginIngressV1::Request request={};
#ifdef __BOT1021
    const bool versioned=true;
#else
    const bool versioned=false;
#endif
#ifdef __BOT1018
    const bool rejectQuote=true;
#else
    const bool rejectQuote=false;
#endif
    if(!LegacyLoginIngressV1::Parse(lpBuf,uBufSize,versioned,rejectQuote,request))
    { DestroyPlayer(dpid);return; }
#ifdef __BOT1021
    if(!LegacyLoginIngressV1::Equal(request.version,m_szVer))
    { SendError(ERROR_ILLEGAL_VER,dpid);return; }
#endif
#ifdef __LIMITLOGIN_PERSECOND_0825
    if(m_limit.Check()){DestroyPlayer(dpid);return;}
#endif
    if(!g_DbManager.QueueRequest(lpBuf,uBufSize,dpid,CERTIFY))
        SendError(ERROR_FLYFF_DB_JOB_ING,dpid);
}

void CDPCertifier::OnPing( CAr & ar, DPID dpid, LPBYTE lpBuf, u_long uBufSize )
{
	g_dpAccountClient.SendPing( dpid );
}

void CDPCertifier::OnCloseExistingConnection( CAr & ar, DPID dpid, LPBYTE lpBuf, u_long uBufSize )
{
    LegacyLoginIngressV1::Request request={};
    if(!LegacyLoginIngressV1::Parse(lpBuf,uBufSize,false,true,request))
    {DestroyPlayer(dpid);return;}
#ifdef __LIMITLOGIN_PERSECOND_0825
    if(m_limit.Check()){DestroyPlayer(dpid);return;}
#endif
    if(!g_DbManager.QueueRequest(lpBuf,uBufSize,dpid,CLOSE_EXISTING_CONNECTION))
        SendError(ERROR_FLYFF_DB_JOB_ING,dpid);
}

#ifdef __KEEP_ALIVE1116
void CDPCertifier::OnKeepAlive( CAr & ar, DPID dpid, LPBYTE lpBuf, u_long uBufSize )
{
	CUserMng* pMng	= CUserMng::GetInstance();
	CMclAutoLock	Lock( pMng->m_AddRemoveLock );
	
	CUser* pUser	= pMng->GetUser( dpid );
	if( pUser )
		pUser->m_bValid		= TRUE;
}
#endif	// __KEEP_ALIVE1116
/*________________________________________________________________________________*/
CDPCertifier	g_dpCertifier;