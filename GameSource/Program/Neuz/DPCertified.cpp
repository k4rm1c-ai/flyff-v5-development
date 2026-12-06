#include "stdafx.h"
#include "defineText.h"
#include "AppDefine.h"

#include "dpcertified.h"
#include "wndbase.h"
#include "wndcloseexistingconnection.h"

#ifdef __CRYPTPW
#include <wincrypt.h>
#endif	// __CRTYPTPW

BOOL bRecvList	= FALSE;

CDPCertified::CDPCertified()
{
	m_bDestroy	= FALSE;
	BEGIN_MSG;
	ON_MSG( PACKETTYPE_SRVR_LIST, &CDPCertified::OnSrvrList );
	ON_MSG( PACKETTYPE_ERROR, &CDPCertified::OnError );
	ON_MSG( PACKETTYPE_RETRY_CERT, &CDPCertified::OnRetry );
#ifdef __KEEP_ALIVE1116
	ON_MSG( PACKETTYPE_KEEP_ALIVE, &CDPCertified::OnKeepAlive );
#endif	// __KEEP_ALIVE1116
	m_timer.Set( MIN( 1 ) );
}

CDPCertified::~CDPCertified()
{

}

void CDPCertified::SysMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID dpId )
{
	switch( lpMsg->dwType )
	{
		case DPSYS_CREATEPLAYERORGROUP:
			m_fConn		= TRUE;
			bRecvList	= FALSE;
			break;
		case DPSYS_DESTROYPLAYERORGROUP:
			m_fConn		= FALSE;
			if( !bRecvList )
			{
				g_WndMng.CloseMessageBox();
				g_WndMng.OpenMessageBox( prj.GetText(TID_DIAG_0023) );

				CWndLogin* pWndLogin	= (CWndLogin*)g_WndMng.GetWndBase( APP_LOGIN );
				if( pWndLogin )
					pWndLogin->GetDlgItem( WIDC_OK )->EnableWindow( TRUE );
			}
			break;
	}
}

void CDPCertified::UserMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID dpId )
{
	CAr ar( (LPBYTE)lpMsg, dwMsgSize );

	GETTYPE( ar );
	
	void ( theClass::*pfn )( theParameters )	=	GetHandler( dw );

	if( pfn ) {
		( this->*( pfn ) )( ar );
	}
	else {
		/*
		switch( dw ) {
			default:
				TRACE( "Handler not found(%08x)\n", dw );
				break;
		}
		*/
	}
}

void CDPCertified::SendNewAccount( LPCSTR lpszAccount, LPCSTR lpszpw )
{
	BEFORESEND( ar, PACKETTYPE_NEW_ACCOUNT );
	ar.WriteString( lpszAccount );
	ar.WriteString( lpszpw );
	SEND( ar, this, DPID_SERVERPLAYER );
}

#ifdef __CRYPTPW
void CDPCertified::md5( char* out, const char* in )
{
	HCRYPTPROV hCryptProv;
	HCRYPTHASH hHash;
	BYTE bHash[0x7f];
	DWORD dwHashLen	= 16;	// The MD5 algorithm always returns 16 bytes.
	DWORD cbContent		= lstrlen( in );
	BYTE* pbContent		= (BYTE*)in;
	*out	= '\0';
	
	if( CryptAcquireContext( &hCryptProv, 
		NULL, NULL, PROV_RSA_FULL, CRYPT_VERIFYCONTEXT | CRYPT_MACHINE_KEYSET ) )
	{
		if( CryptCreateHash( hCryptProv,
			CALG_MD5,	// algorithm identifier definitions see: wincrypt.h
			0, 0, &hHash ) )
		{
			if( CryptHashData( hHash, pbContent, cbContent, 0 ) )
			{
				if( CryptGetHashParam( hHash, HP_HASHVAL, bHash, &dwHashLen, 0 ) )
				{
					// Make a string version of the numeric digest value
					char tmp[4];
					int i = 0;
for( i = 0; i < 16; i++ )
					{
						sprintf( tmp, "%02x", bHash[i] );
						strcat( out, tmp );
					}
				}
			}
		}
    }
	CryptDestroyHash( hHash );
	CryptReleaseContext( hCryptProv, 0 );
}
#endif	// __CRYPTPW

#ifdef __CRYPTPW
void CDPCertified::SendCertify( LPCSTR lpszAccount, LPCSTR lpszpw, BOOL bEncrypt )
#else	// __CRYPTPW
void CDPCertified::SendCertify( LPCSTR lpszAccount, LPCSTR lpszpw )
#endif	// __CRYPTPW
{
	g_Neuz.m_dwTimeOutDis = GetTickCount() + SEC( 10 );

	CString strAccount	= lpszAccount;
	strAccount.TrimLeft();	strAccount.TrimRight();		// TRIM
//	_tcscpy( g_Neuz.m_szAccount, lpszAccount );
	_tcscpy( g_Neuz.m_szAccount, (LPCSTR)strAccount );
#ifdef __CRYPTPW
	if( bEncrypt )
	{
	#if __CURRENT_LANG == LANG_JAP
		// "chanho_park"
		char tmp[MAX_PASSWORD+11];
		sprintf( tmp, "chanho_park%s", lpszpw );
		md5( g_Neuz.m_szPassword, tmp );
	#elif __CURRENT_LANG == LANG_CHI || __CURRENT_LANG == LANG_TWN	// __CURRENT_LANG
		// lumyamy
		char tmp[MAX_PASSWORD+7];
		sprintf( tmp, "lumyamy%s", lpszpw );
		md5( g_Neuz.m_szPassword, tmp );
	#endif	// __CURRENT_LANG
	}
	else
		_tcscpy( g_Neuz.m_szPassword, lpszpw );
#else	// __CRYPTPW
	_tcscpy( g_Neuz.m_szPassword, lpszpw );
#endif	// __CRYPTPW
	_tcslwr( g_Neuz.m_szAccount );
//	_tcslwr( g_Neuz.m_szPassword );

	BEFORESEND( ar, PACKETTYPE_CERTIFY );
#ifdef __BOT1021
	ar.WriteString( MSG_VER );
	
	TRACE( "MSG_VER : %s\n", MSG_VER );
#endif	// __BOT1021
	if( g_Neuz.m_bHanGame )
	{
//		ar.WriteString( g_Neuz.m_szHanAccount );
//		ar.WriteString( g_Neuz.m_szHanPassword );
#ifdef __JAPAN__
		ar.WriteString( g_Neuz.m_szHanAccount );
		_tcscpy( g_Neuz.m_szAccount, g_Neuz.m_szHanAccount );
//		ar.WriteString( g_Neuz.m_szHanPassword );
		char out[MAX_PASSWORD]	= { 0, };
		char in[MAX_PASSWORD+11] = { 0, };
		strcpy( in, "chanho_park" );
		strcat( in, g_Neuz.m_szHanPassword );
		CDPCertified::md5( out, in );
		ar.WriteString( out );
#else	// __JAPAN__
		ar.WriteString( lpszAccount );
	#ifdef __CRYPTPW
		ar.WriteString( g_Neuz.m_szPassword );	
	#else	// __CRYPTPW
		ar.WriteString( lpszpw );
	#endif	// __CRYPTPW
#endif	// __JAPAN__
	}
	else
	{
		ar.WriteString( lpszAccount );
#ifdef __CRYPTPW
		ar.WriteString( g_Neuz.m_szPassword );	
#else	// __CRYPTPW
		ar.WriteString( lpszpw );
#endif	// __CRYPTPW
	}
	SEND( ar, this, DPID_SERVERPLAYER );
}
/*
#ifdef __MSVR
void CDPCertified::SendsELsrvr( DWORD dwIdOfServer, u_long uIdofMulti )
#else	// __MSVR
void CDPCertified::SendsELsrvr( DWORD dwIdOfServer )
#endif	// __MSVR
{
	BEFORESEND( ar, PACKETTYPE_JOIN );
	ar << dwIdOfServer;
#ifdef __MSVR
	ar << uIdofMulti;
#endif	// __MSVR
	SEND( ar, this, DPID_SERVERPLAYER );
}
*/
void CDPCertified::SendCloseExistingConnection( const char* lpszAccount, const char* lpszpw )
{
	BEFORESEND( ar, PACKETTYPE_CLOSE_EXISTING_CONNECTION );
	ar.WriteString( lpszAccount );
	ar.WriteString( lpszpw );
	SEND( ar, this, DPID_SERVERPLAYER );
}

/*________________________________________________________________________________*/
//	Handlers
void CDPCertified::OnSrvrList( CAr & ar )
{
	bRecvList	= TRUE;

	ar >> g_Neuz.m_dwAuthKey;
#if defined(__18) // || defined(__THAI24HOUR)
	ar >> g_Neuz.m_cbAccountFlag;
#endif	

	long lTimeSpan = 0;
#ifdef __BILLING0712
	// 결재가 1일 미만 남은경우, 유저가 로그인 할때 몇시간 몇분 남았습니다 라는 메세지를 보여주는 것
	ar >> lTimeSpan;
#endif 

#if defined(__THAI24HOUR)
	long	lTimeLeft;	
	ar >> lTimeLeft;		// 태국의 경우 돌아오는 22:00시까지의 남은 시간을 받는다.
	g_Neuz.SetLeftTime( lTimeLeft );
#endif

	ar >> m_dwSizeofServerset;
	LPSERVER_DESC pServer;
	int i = 0;
for( i = 0; i < m_dwSizeofServerset; i++ )
	{
		pServer		= m_aServerset + i;
#ifdef __MSVR
		ar >> pServer->dwParent;
#endif	// __MSVR
		ar >> pServer->dwID;
		ar.ReadString( pServer->lpName );
		ar.ReadString( pServer->lpAddr );
#ifdef __18
		ar >> pServer->b18;
#endif	// __18
#ifdef __MSVR
		ar >> pServer->lCount;
#endif	// __MSVR
		ar >> pServer->lEnable;
#ifdef __J0108
		ar >> pServer->lMax;
#endif	// __J0108
		ar >> pServer->bPKChannel;
	}

	CWndBase* pWndBase	= g_WndMng.GetWndBase( APP_LOGIN );
	if( pWndBase )
		( (CWndLogin*)pWndBase )->Connected( lTimeSpan );
}

void CDPCertified::OnRetry( CAr & ar )
{
	SendCertify( g_Neuz.m_szAccount, g_Neuz.m_szPassword );
}

// 서버인덱스를 가지고 서버의 이름을  얻는다.
// nServerIndex - 서버 ListBox에서 선택한 행의 번호 ( 0부터 시작 )
LPCTSTR CDPCertified::GetServerName( int nServerIndex )
{
	int nCount = 0;		// 서버셋의 count
	int i = 0;
for( i = 0; i < m_dwSizeofServerset; i++ )
	{
		if( m_aServerset[i].dwParent == NULL_ID )
		{
			if( nCount++ == nServerIndex )	 // nServerIndex(=서버인덱스)는 서버셋의 인덱스와 같은 의미 
			{
				return m_aServerset[i].lpName;
			}
		}
	}
	return "Unknown";
}

void CDPCertified::OnError( CAr & ar )
{
	LONG lError;
	ar >> lError;

	switch( lError )
	{
		// no error
		case NOERR_REGISTER_ACCOUNT:	// 500L
			{
				g_WndMng.CloseMessageBox();
				TRACE( "NOERR_REGISTER_ACCOUNT\n" );

				Destroy( TRUE );
				break;
			}
		case NOERR_LOGIN:				// 501L
			{
				CWndBase* pWndBase = g_WndMng.GetWndBase( APP_LOGIN );
				if( pWndBase )
					((CWndLogin*)pWndBase)->Connected( 0 );
				break;
			}

#ifdef __BOT1021
		case ERROR_ILLEGAL_VER:
			{
				g_WndMng.CloseMessageBox();
				g_WndMng.OpenMessageBox( _T( prj.GetText(TID_DIAG_0035) ) );
				break;
			}
#endif	// __BOT1021

		case ERROR_ACCOUNT_EXISTS:	// 100L
			{
				g_WndMng.CloseMessageBox();
				g_WndMng.OpenMessageBox( _T( prj.GetText(TID_DIAG_0032) ) );
				//g_WndMng.OpenMessageBox( _T( "이미 같은 이름의 계정이 있습니다." ) );
				break;
			}
		case ERROR_FLYFF_PASSWORD:	// 120L
			{
				g_WndMng.CloseMessageBox();
				g_WndMng.OpenMessageBox( _T( prj.GetText(TID_DIAG_0016) ) );
				//g_WndMng.OpenMessageBox( _T( "비밀 번호가 틀립니다." ) );
				
				CWndLogin* pWndLogin	= (CWndLogin*)g_WndMng.GetWndBase( APP_LOGIN );
				if( pWndLogin )
					pWndLogin->GetDlgItem( WIDC_OK )->EnableWindow( TRUE );
				break;
			}
		case ERROR_FLYFF_ACCOUNT:		// 121L
			{
				g_WndMng.CloseMessageBox();
				g_WndMng.OpenMessageBox( _T( prj.GetText(TID_DIAG_0038) ) );
				//g_WndMng.OpenMessageBox( _T( "잘못된 계정입니다." ) );
				
				CWndLogin* pWndLogin	= (CWndLogin*)g_WndMng.GetWndBase( APP_LOGIN );
				if( pWndLogin )
					pWndLogin->GetDlgItem( WIDC_OK )->EnableWindow( TRUE );
				break;
			}
		case ERROR_DUPLICATE_ACCOUNT:		// 103L
			{
				g_WndMng.CloseMessageBox();
				g_WndMng.m_pWndCloseExistingConnection	= new CWndCloseExistingConnection;
				g_WndMng.m_pWndCloseExistingConnection->Initialize();
				break;
			}
		case ERROR_OVERFLOW:			// 108L
			{
				g_WndMng.CloseMessageBox();
				g_WndMng.OpenMessageBox( _T( prj.GetText(TID_DIAG_0041) ) );
				//g_WndMng.OpenMessageBox( _T( "접속자가 너무 많습니다." ) );

				CWndLogin* pWndLogin	= (CWndLogin*)g_WndMng.GetWndBase( APP_LOGIN );
				if( pWndLogin )
					pWndLogin->GetDlgItem( WIDC_OK )->EnableWindow( TRUE );

				Destroy( TRUE );
				break;
			}
		case ERROR_EXTERNAL_ADDR:		// 109L
			{
				g_WndMng.CloseMessageBox();
				g_WndMng.OpenMessageBox( _T( prj.GetText(TID_DIAG_0053) ) );
				//g_WndMng.OpenMessageBox( _T( "현재 서비스중이 아닙니다." ) );

				CWndLogin* pWndLogin	= (CWndLogin*)g_WndMng.GetWndBase( APP_LOGIN );
				if( pWndLogin )
					pWndLogin->GetDlgItem( WIDC_OK )->EnableWindow( TRUE );

				Destroy( TRUE );
				break;
			}
		case ERROR_BLOCKGOLD_ACCOUNT:	// 119L
			{
				g_WndMng.CloseMessageBox();
				g_WndMng.OpenMessageBox( _T( prj.GetText(TID_DIAG_0015) ) );
				//g_WndMng.OpenMessageBox( _T( "블럭된 계정입니다." ) );
				
				CWndLogin* pWndLogin	= (CWndLogin*)g_WndMng.GetWndBase( APP_LOGIN );
				if( pWndLogin )
					pWndLogin->GetDlgItem( WIDC_OK )->EnableWindow( TRUE );
				break;		
			}
		case ERROR_FLYFF_AUTH:	// 122L
			{
				g_WndMng.CloseMessageBox();
				g_WndMng.OpenMessageBox( _T( prj.GetText(TID_DIAG_0026) ) );
				//g_WndMng.OpenMessageBox( _T( "실명인증후 게임접속이 가능합니다 www.flyff.com으로 접속해주십시오" ) );
				
				CWndLogin* pWndLogin	= (CWndLogin*)g_WndMng.GetWndBase( APP_LOGIN );
				if( pWndLogin )
					pWndLogin->GetDlgItem( WIDC_OK )->EnableWindow( TRUE );
				break;		
			}
		case ERROR_FLYFF_PERMIT:		// 123L
			{
				g_WndMng.CloseMessageBox();
				g_WndMng.OpenMessageBox( _T( prj.GetText(TID_DIAG_0050) ) );
				//g_WndMng.OpenMessageBox( _T( "프리프는 12세 이상 이용가 이므로 게임접속을 할수 없습니다." ) );
				
				CWndLogin* pWndLogin	= (CWndLogin*)g_WndMng.GetWndBase( APP_LOGIN );
				if( pWndLogin )
					pWndLogin->GetDlgItem( WIDC_OK )->EnableWindow( TRUE );
				break;		
			}
		case ERROR_FLYFF_NEED_AGREEMENT:	// 124L
			{
				g_WndMng.CloseMessageBox();
				g_WndMng.OpenMessageBox( _T( prj.GetText(TID_DIAG_0001) ) );
				//g_WndMng.OpenMessageBox( _T( "14세 미만 가입자 분들은 부모님 동의서를 보내주셔야 게임 접속이 가능합니다. www.flyff.com 으로 접속하셔서 확인해 주세요." ) );
				
				CWndLogin* pWndLogin	= (CWndLogin*)g_WndMng.GetWndBase( APP_LOGIN );
				if( pWndLogin )
					pWndLogin->GetDlgItem( WIDC_OK )->EnableWindow( TRUE );
				break;		
			}
		case ERROR_FLYFF_NO_MEMBERSHIP:		// 125L	
			{
				g_WndMng.CloseMessageBox();
				g_WndMng.OpenMessageBox( _T( prj.GetText(TID_GAME_ACCOUNTWEBRETIRE) ) );
				//g_WndMng.OpenMessageBox( _T( "웹에서 탈퇴한 계정입니다. www.flyff.com 으로 접속하셔서 확인해 주세요." ) );
				
				CWndLogin* pWndLogin	= (CWndLogin*)g_WndMng.GetWndBase( APP_LOGIN );
				if( pWndLogin )
					pWndLogin->GetDlgItem( WIDC_OK )->EnableWindow( TRUE );
				break;		
			}
		case ERROR_BILLING_INFO_FAILED:			// 빌링 정보 없음
			{
				OutputDebugString( "ERROR_BILLING_INFO_FAILED\n");

				g_WndMng.CloseMessageBox();				
				g_WndMng.OpenMessageBox( prj.GetText(TID_DIAG_NOCHARGING) );	// 빌링 정보 없음
				
				CWndLogin* pWndLogin	= (CWndLogin*)g_WndMng.GetWndBase( APP_LOGIN );
				if( pWndLogin )
					pWndLogin->GetDlgItem( WIDC_OK )->EnableWindow( TRUE );
				break;		
			}
		case ERROR_BILLING_DATABASE_ERROR:		// 빌링 DB 에러 
			{
				OutputDebugString( "ERROR_BILLING_DATABASE_ERROR\n");

				g_WndMng.CloseMessageBox();
				g_WndMng.OpenMessageBox( prj.GetText(TID_DIAG_DBERROR1) );	// 빌링서버오류: DB 에러
				
				CWndLogin* pWndLogin	= (CWndLogin*)g_WndMng.GetWndBase( APP_LOGIN );
				if( pWndLogin )
					pWndLogin->GetDlgItem( WIDC_OK )->EnableWindow( TRUE );
				break;		
			}
		case ERROR_BILLING_TIME_OVER:			// 빌링 사용시간 만료 
			{
				OutputDebugString( "ERROR_BILLING_TIME_OVER\n");
				
				g_WndMng.CloseMessageBox();
				g_WndMng.OpenMessageBox( prj.GetText(TID_DIAG_EXPIRY) );	// 빌링 사용시간 만료
				
				CWndLogin* pWndLogin	= (CWndLogin*)g_WndMng.GetWndBase( APP_LOGIN );
				if( pWndLogin )
					pWndLogin->GetDlgItem( WIDC_OK )->EnableWindow( TRUE );
				break;		
			}
		case ERROR_BILLING_OTHER_ERROR:			// 빌링 기타 다른 에러 
			{
				OutputDebugString( "ERROR_BILLING_OTHER_ERROR\n");

				g_WndMng.CloseMessageBox();
				g_WndMng.OpenMessageBox( prj.GetText(TID_DIAG_DBERROR2) ); // "빌링서버오류:빌링 기타 다른 에러"
				
				CWndLogin* pWndLogin	= (CWndLogin*)g_WndMng.GetWndBase( APP_LOGIN );
				if( pWndLogin )
					pWndLogin->GetDlgItem( WIDC_OK )->EnableWindow( TRUE );
				break;		
			}
		case ERROR_BILLING_DISCONNECTED:
			{
				OutputDebugString( "ERROR_BILLING_DISCONNECTED\n");

				g_WndMng.CloseMessageBox();
				g_WndMng.OpenMessageBox( prj.GetText(TID_DIAG_DBERROR2) ); // "빌링서버오류:서버 접속 해제"
				
				CWndLogin* pWndLogin	= (CWndLogin*)g_WndMng.GetWndBase( APP_LOGIN );
				if( pWndLogin )
					pWndLogin->GetDlgItem( WIDC_OK )->EnableWindow( TRUE );			
				break;		
			}
		case ERROR_TOO_LATE_PLAY:	// 131L
			{
				g_WndMng.CloseMessageBox();
				g_WndMng.OpenMessageBox( prj.GetText(TID_GAME_LIMITCONNECTION) );	// 너무 늦게 플레이 할 수 없다.
				
				CWndLogin* pWndLogin	= (CWndLogin*)g_WndMng.GetWndBase( APP_LOGIN );
				if( pWndLogin )
					pWndLogin->GetDlgItem( WIDC_OK )->EnableWindow( TRUE );
				break;
			}
#ifdef __S1025_IP_CUT
		case ERROR_IP_CUT:	// 132L
			{
				g_WndMng.CloseMessageBox();
				g_WndMng.OpenMessageBox( prj.GetText(TID_GAME_OTHERCOUNTRY) );	// IP_CUT
				
				CWndLogin* pWndLogin	= (CWndLogin*)g_WndMng.GetWndBase( APP_LOGIN );
				if( pWndLogin )
					pWndLogin->GetDlgItem( WIDC_OK )->EnableWindow( TRUE );
				break;
			}
#endif // __S1025_IP_CUT
#ifdef __S0114_RELOADPRO
		case ERROR_FLYFF_DB_JOB_ING:	// 133L
			{
				g_WndMng.CloseMessageBox();
				g_WndMng.OpenMessageBox( _T( prj.GetText(TID_DB_INSPECTION) ) );
				
				CWndLogin* pWndLogin	= (CWndLogin*)g_WndMng.GetWndBase( APP_LOGIN );
				if( pWndLogin )
					pWndLogin->GetDlgItem( WIDC_OK )->EnableWindow( TRUE );
				break;
			}
#endif // __S0114_RELOADPRO
	}
}

#ifdef __KEEP_ALIVE1116
void CDPCertified::OnKeepAlive( CAr & ar )
{
	BEFORESENDSOLE( ar2, PACKETTYPE_KEEP_ALIVE, DPID_UNKNOWN );
	SEND( ar2, this, DPID_SERVERPLAYER );
}
#endif	// __KEEP_ALIVE1116
/*________________________________________________________________________________*/

CDPCertified	g_dpCertified;