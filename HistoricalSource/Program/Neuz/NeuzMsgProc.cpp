#include "stdafx.h"
#include "defineText.h"
#include "AppDefine.h"
//#ifdef __CHARGEDITEM0728
#if defined(__CHARGEDITEM0728) || defined(__WEB_GM_HELP1201)
#include "webbox.h"
#endif //#ifdef __CHARGEDITEM0728
#include <winuser.h>

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

HANDLE g_hMutex = NULL;


class AA
{
public:
	AA() { }
	~AA() 
	{
		
		CC(); 
	}
	virtual void CC() {
		
	}
	void Pro()
	{
		CC();
	}
	
};
class BB : public AA
{
public:
	BB() { }
	~BB() { }
	virtual void CC() {

	}
};

HHOOK	g_hHook;
LRESULT CALLBACK LowLevelKeyboardProc (INT nCode, WPARAM wParam, LPARAM lParam)
{
    // By returning a non-zero value from the hook procedure, the
    // message does not get passed to the target window
    KBDLLHOOKSTRUCT *pkbhs = (KBDLLHOOKSTRUCT *) lParam;
    BOOL bControlKeyDown = 0;
	
    switch (nCode)
    {
	case HC_ACTION:
        {
            // Check to see if the CTRL key is pressed
            bControlKeyDown = GetAsyncKeyState (VK_CONTROL) >> ((sizeof(SHORT) * 8) - 1);
            
            // Disable CTRL+ESC
            if (pkbhs->vkCode == VK_ESCAPE && bControlKeyDown)
                return 1;
			
            // Disable ALT+TAB
#ifndef _DEBUG
#ifndef __XALTTAB
			if (pkbhs->vkCode == VK_TAB && pkbhs->flags & LLKHF_ALTDOWN)
				return 1;
#endif // not xAltTab
#endif
			
            // Disable ALT+ESC
            if (pkbhs->vkCode == VK_ESCAPE && pkbhs->flags & LLKHF_ALTDOWN)
                return 1;
			if( pkbhs->vkCode == VK_LWIN || pkbhs->vkCode == VK_RWIN )
				return 1;
			
            break;
        }
		
	default:
		break;
    }
    return CallNextHookEx (g_hHook, nCode, wParam, lParam);
}

int APIENTRY WinMain( HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow )
{
#ifdef _MULTI_LANGUAGE_
	SetCodePage( g_Option.m_nLanguage );
#endif //_MULTI_LANGUAGE_

	// ALT-TAB 막는 부분이다
#ifndef _DEBUG	
	OSVERSIONINFO versionInformation;
	versionInformation.dwOSVersionInfoSize = sizeof(OSVERSIONINFO);
	BOOL b = GetVersionEx( &versionInformation );
	
	if( b )
	{
		if( versionInformation.dwPlatformId == VER_PLATFORM_WIN32_NT )		// NT계열이면 키보드를 후킹하고

//		if( 1 )
		{
			g_hHook = SetWindowsHookEx(WH_KEYBOARD_LL, (HOOKPROC)::LowLevelKeyboardProc, hInstance, 0);
			if( g_hHook == NULL )
			{
				DWORD dwErr = GetLastError();
				int a = 0;
			}
		} else
		{
			UINT nPreviousState;
			
			// Disables task switching
			BOOL bRet = ::SystemParametersInfo (SPI_SCREENSAVERRUNNING, 1, &nPreviousState, 0);		// 95, 98, Me면 API를 쓴다.
//			Message( "%d", bRet );
		}
	}
#endif	
	{
		LPCTSTR szName = GetCPUInfo();
		ADDERRORMSG_NOHEAD( szName );
	}
	
	
//	BB* b = new BB;
//	b->Pro();
//	delete b;
//	CString str;
//	str.Format( "%s","a");

//	CHAR c = 0x7f;
//	int a = iscntrl( c );



	// Init the common control dll 
	//InitCommonControls();
	// single demo.wld
	// online mudra.brj 
	TCHAR szArg1[64]; szArg1[0] = 0;
	TCHAR szArg2[64]; szArg2[0] = 0;
	TCHAR szArg3[64]; szArg3[0] = 0; 
	TCHAR szArg4[64]; szArg4[0] = 0;
	TCHAR szArg5[64]; szArg5[0] = 0;
	TCHAR szArg6[64]; szArg6[0] = 0;

	// szArg1 : sunkist, szArg2 : 도메인, szArg3 : ID, szArg4 : Pass
	_stscanf( lpCmdLine, "%s %s %s %s", szArg1, szArg2, szArg3, szArg4, szArg5 );
	
// Multiple client instances are allowed. Keep the legacy cleanup handle null;
// no single-instance mutex is acquired.


// 릴리즈에 온라인이면 패치를 통해서만 실행한다.
//#if !defined( _DEBUG ) && defined( __ONLINE )
	if( strcmpi( szArg1, _T( "qlord" ) ) == 0 )
	{
		g_Neuz.m_bDeveloper	= TRUE;
	}
	else if(strcmpi( szArg1, _T( "excite" ) ) == 0 )
	{
		g_Neuz.m_bExcite	= TRUE;
	}
	else
	{
#	ifdef __MASTER
		if( strcmpi( szArg1, _T( "sunkist" ) ) )
		{
			return 0;
		}
		if( !lstrcmpi( szArg2, _T( "hangame.co.jp" ) ) )
		{
			g_Neuz.m_bHanGame = TRUE;
			lstrcpy( g_Neuz.m_szHanAccount, szArg3 );
			_tcslwr( g_Neuz.m_szHanAccount );
			lstrcpy( g_Neuz.m_szHanPassword, szArg4 );
		}
		szArg1[0] = 0;
#if __CURRENT_LANG == LANG_JAP
		szArg2[0] = 0;
		szArg3[0] = 0;
		szArg4[0] = 0;
		szArg5[0] = 0;
#endif	// __CURRENT_LANG == LANG_JAP
#	endif	// __MASTER
	}	
#ifdef __UNITY1012
	lstrcpy( g_Neuz.m_lpCertifierAddr, ADDR_CERTIFIER );
#if __CURRENT_LANG == LANG_THA
#ifdef __APPPATH
	lstrcpy( g_Neuz.m_pszRegistryKey, RK_THAIMAIN );
#endif	// __APPPATH
#endif	// LANG_THA
	if( strcmpi( szArg2, _T( "-t" ) ) == 0 )
	{
		lstrcpy( g_Neuz.m_lpCertifierAddr, ADDR_TESTCERTIFIER );
#if __CURRENT_LANG == LANG_THA
		lstrcpy( g_Neuz.m_pszRegistryKey, RK_THAITEST );
#endif	// LANG_THA
	}
#if __CURRENT_LANG == LANG_THA
	if( strcmpi( szArg2, _T( "-m" ) ) == 0 )
	{
		lstrcpy( g_Neuz.m_lpCertifierAddr, ADDR_MEDIACERTIFIER );
		lstrcpy( g_Neuz.m_pszRegistryKey, RK_THAIMEDIA );
	}
#endif	// LANG_THA
#else	// __UNITY1012

	if( strcmpi( szArg1, _T( "secom" ) ) == 0 )
	{	
		CScanner scanner;
		if( scanner.Load( "ServerIPList.txt" ) == FALSE )
			_tcscpy( g_Neuz.m_lpCertifierAddr, _T( ADDR_CERTIFIER ) );
		else
		{
			CStringArray strArray;
			scanner.GetToken();
			while( scanner.tok != FINISHED )
			{
				strArray.Add( scanner.token );
				scanner.GetToken();
			} 
			CString strIP = strArray.GetAt( atoi( szArg2 ) );
			_tcscpy( g_Neuz.m_lpCertifierAddr, strIP );
		}
	}
	else
	{
		_tcscpy( g_Neuz.m_lpCertifierAddr, _T( ADDR_CERTIFIER ) );
		if( !strcmp( szArg1, _T( "direct" ) ) )
		{
			g_Neuz.m_nClientType = CLIENTTYPE_ONLINE;
			_tcscpy( g_Neuz.m_lpCertifierAddr, szArg2 );
			_tcscpy( g_Neuz.m_szAccount, szArg3 );
			_tcscpy( g_Neuz.m_szPassword, szArg4 );
			_tcscpy( g_Neuz.m_szServer, szArg5 );
			_tcscpy( g_Neuz.m_szCharacter, szArg6 );
			if( _tcslen( g_Neuz.m_szAccount ) && _tcslen( g_Neuz.m_szPassword ) && _tcslen(  g_Neuz.m_szServer ) && _tcslen(  g_Neuz.m_szCharacter ) )
				g_Neuz.m_bAutoJoin = TRUE;
		}
		else
		if( !strcmp( szArg1, _T( "connect" ) ) )
		{
			g_Neuz.m_nClientType = CLIENTTYPE_ONLINE;
			_tcscpy( g_Neuz.m_szAccount, szArg2 );
			_tcscpy( g_Neuz.m_szPassword, szArg3 );
			_tcscpy( g_Neuz.m_szServer, szArg4 );
			_tcscpy( g_Neuz.m_szCharacter, szArg5 );
			if( _tcslen( g_Neuz.m_szAccount ) && _tcslen( g_Neuz.m_szPassword ) && _tcslen(  g_Neuz.m_szServer ) && _tcslen(  g_Neuz.m_szCharacter ) )
				g_Neuz.m_bAutoJoin = TRUE;
		}
		else
		{
			g_Neuz.m_nClientType = CLIENTTYPE_SINGLE;
			if( szArg1[0] )
				_tcscpy( g_Neuz.m_szWorld, szArg1 );
		}
	}
#endif	// __UNITY1012
	

#ifdef __H1207_IPSET__
	if ( lstrlen(g_Option.m_IPAddress) > 2 )
		lstrcpy( g_Neuz.m_lpCertifierAddr, g_Option.m_IPAddress );
#endif


	if( FAILED( g_Neuz.Create( hInstance ) ) )
		return 0;
	//g_Neuz.m_hCursor = LoadCursor( hInstance, MAKEINTRESOURCE( IDC_CURSOR8 ) );
//	D3DUtil_SetDeviceCursor( g_Neuz.m_pd3dDevice, g_Neuz.m_hCursor, FALSE );
	//return 1;

	if ( g_Neuz.m_bExcite == FALSE )
	{
#ifdef __MASTER
	// 마스터 버젼일 경우 레지스트리에서 실행 Path를 얻어 지정한다.
	CRegKey rKey;
	DWORD dwLength = 256;
	TCHAR szData[ 256 ];

#if __CURRENT_LANG == LANG_THA && defined(__UNITY1012 )
	if ( rKey.Open( HKEY_LOCAL_MACHINE, g_Neuz.m_pszRegistryKey ) == ERROR_SUCCESS ) 
#else	// LANG_THA//__UNITY1012

#ifdef __THAI_MEDIA	
	if ( rKey.Open( HKEY_LOCAL_MACHINE, "SOFTWARE\\Aeonsoft\\FlyffThaiMedia") == ERROR_SUCCESS ) 
#else //__THAI_MEDIA	
#ifdef __APPPATH
	#if  __CURRENT_LANG == LANG_JAP
	if ( rKey.Open( HKEY_LOCAL_MACHINE, "SOFTWARE\\Aeonsoft\\FlyffJapan") == ERROR_SUCCESS ) 
	#elif __CURRENT_LANG == LANG_KOR
	if ( rKey.Open( HKEY_LOCAL_MACHINE, "SOFTWARE\\Aeonsoft\\Flyff") == ERROR_SUCCESS ) // default korean
	#elif __CURRENT_LANG == LANG_THA
	if ( rKey.Open( HKEY_LOCAL_MACHINE, "SOFTWARE\\Aeonsoft\\FlyffThai") == ERROR_SUCCESS ) // default korean
	#elif __CURRENT_LANG == LANG_CHI
	if ( rKey.Open( HKEY_LOCAL_MACHINE, "SOFTWARE\\Aeonsoft\\FlyffTaiwan") == ERROR_SUCCESS ) // default korean
	#elif __CURRENT_LANG == LANG_TWN
	if ( rKey.Open( HKEY_LOCAL_MACHINE, "SOFTWARE\\Aeonsoft\\FlyffTaiwan") == ERROR_SUCCESS ) // default korean
	#endif
#else // __APPPATH
	#if __CURRENT_LANG == LANG_JAP
	#elif __CURRENT_LANG == LANG_KOR
	if ( rKey.Open( HKEY_LOCAL_MACHINE, "SOFTWARE\\Aeonsoft\\Flyff Test") == ERROR_SUCCESS ) 
	#elif __CURRENT_LANG == LANG_THA
	if ( rKey.Open( HKEY_LOCAL_MACHINE, "SOFTWARE\\Aeonsoft\\FlyffThaiTest") == ERROR_SUCCESS ) 
	#endif
#endif // __APPPATH
#endif //__THAI_MEDIA

#endif	// LANG_THA//__UNITY1012
	{
		rKey.QueryValue( szData, "App Path", &dwLength );
		SetCurrentDirectory( szData );
		rKey.Close();
	}
#endif
	}
	return g_Neuz.Run();
}

//
// 윈도 매시지 처리부
//
#ifdef __Y0615_KEYPUSH
int g_nOldVirtKey = 0;
#endif //__Y0615_KEYPUSH

LRESULT CNeuzApp::MsgProc( HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam )
{
	CWndEdit* pWndEdit = CWndEdit::GetWndEditCtrl();
	if( pWndEdit )
	{
		if( !( ( msg == WM_KEYDOWN || msg == WM_KEYUP ) && wParam == VK_ESCAPE ) )
		{
			if( pWndEdit->IsYouMessage( msg, wParam, lParam ) )	
				return 0;
			if( ( msg == WM_KEYDOWN || msg == WM_KEYUP ) && wParam != VK_RETURN )
				return 0;
		}
	}
	else
	{
		if( msg >= WM_IME_SETCONTEXT && msg <= WM_IME_KEYUP ) // 모든 IME 매시지는 스킵 
			return 0;

		//EnableModeChange( FALSE ); 
		if( CWndEdit::m_hIMCBackup == NULL )
		{
			CWndEdit::m_hIMCBackup = ::ImmAssociateContext( CWndEdit::m_hWnd, NULL );
		}
		//TRACE( "SetAlphaNumeric 이전 \n" );
		CWndEdit::SetAlphaNumeric();
		//TRACE( "SetAlphaNumeric 이후  \n" );
	}
	GET_CLIENT_POINT( GetSafeHwnd(), point);
	g_WndMng.WindowRootProc( msg, wParam, lParam );

	switch( msg )
	{
//	case WM_SYSKEYDOWN:
//		if( (int)wParam == VK_MENU )
//			return 0;
//		break;
	case WM_KEYDOWN:
		{
		#ifdef __NPP_050308
			if( g_WndMng.m_pLogOutWaitting ) // 종료중이면 키보드 입력 불가
				break;
		#endif //__NPP_050308
			
			if( KillWindow( wParam ) )
			{
				break;
			}
			CWndChat* pWndChat = (CWndChat*) g_WndMng.GetApplet( APP_COMMUNICATION_CHAT );
			int nVirtKey = (int) wParam;    // virtual-key code 
			int lKeyData = lParam;    
			if( pWndChat ) 
			{
				switch(nVirtKey)
				{
					case VK_RETURN:
						if( pWndChat && pWndEdit == NULL )
						{
							pWndChat->SetFocus();
							CWndEditChat* pWndEdit = &pWndChat->m_wndEdit;
							pWndEdit->SetFocus();
						}
						else
						{
							//CWndWorld* pWndWorld = (CWndWorld*)g_WndMng.GetApplet( APP_WORLD );
							//if( pWndWorld ) pWndWorld->SetFocus();
							//else g_WndMng.SetFocus();
						}
						break;
				}
			}
			CWndWorld* pWndWorld = (CWndWorld*)g_WndMng.GetApplet( APP_WORLD );
			if( pWndWorld && pWndWorld->IsFocusWnd() == FALSE )
				pWndWorld->OnKeyDown( nVirtKey, 0, 0 );
#ifdef __Y0615_KEYPUSH
			BOOL  bFlag = FALSE;
			DWORD dwHotkey[9] = { 0x70, 0x71, 0x72, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78 };

			int i = 0;
for( i=0; i<9; i++ )
			{
				if( dwHotkey[i] == nVirtKey )
				{
					bFlag = TRUE;
					break;
				}
			}

			if(bFlag)
			{
				if( g_nOldVirtKey == nVirtKey )
					g_bKeyTable[ nVirtKey ] = FALSE;
				else
				{
					g_bKeyTable[ nVirtKey ] = TRUE;
					g_nOldVirtKey = nVirtKey;
				}				
			}
			else
				g_bKeyTable[ nVirtKey ] = TRUE;
			
#else
			g_bKeyTable[ nVirtKey ] = TRUE;
#endif //__Y0615_KEYPUSH

			g_WndMng.SetMessengerAutoState();
		}
		break;
	case WM_KEYUP:
		{
			int nVirtKey = (int) wParam;    // virtual-key code 
			int lKeyData = lParam;    
			CWndWorld* pWndWorld = (CWndWorld*)g_WndMng.GetApplet( APP_WORLD );
			if( pWndWorld && pWndWorld->IsFocusWnd() == FALSE )
				pWndWorld->OnKeyUp( nVirtKey, 0, 0 );
			g_bKeyTable[ nVirtKey ] = FALSE;

#ifdef __Y0615_KEYPUSH
			BOOL  bFlag = FALSE;
			DWORD dwHotkey[9] = { 0x70, 0x71, 0x72, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78 };
			
			int i = 0;
for( i=0; i<9 ; i++ )
			{
				if( dwHotkey[i] == nVirtKey )
				{
					g_nOldVirtKey = 0;
					break;
				}
			}
#endif //__Y0615_KEYPUSH
			
			g_WndMng.SetMessengerAutoState();	
		}
		break;
	case WM_LBUTTONDOWN:
		{
			g_WndMng.SetMessengerAutoState();
		}
		break;
	case WM_RBUTTONDOWN:
		{
			g_WndMng.SetMessengerAutoState();
		}
		break;
	case WM_LBUTTONUP:
		{ 
			g_WndMng.SetMessengerAutoState();
		}
		break;
	case WM_LBUTTONDBLCLK:
		{ 
			g_WndMng.SetMessengerAutoState();
		}
		break;
	case WM_RBUTTONUP:
		{
			g_WndMng.SetMessengerAutoState();
		}
		break;
	case WM_MOUSEMOVE:
		{
			g_WndMng.SetMessengerAutoState();
		}
		break;
	case WM_MOUSEWHEEL:
		{
			g_WndMng.SetMessengerAutoState();		
		}
		break;
	case WM_CLOSE:
		{
			g_Neuz.m_bQuit = TRUE;
			if( wParam == FALSE )
			{
				if( g_pPlayer )
				{
#ifdef __NPP_050308
					// 바로 종료
					//g_Neuz.m_timerQuit.Set( SEC( 0 ) );		
#else //__NPP_050308					
					if( g_pPlayer->EndMotion() )
						g_Neuz.m_timerQuit.Set( SEC( 3 ) );		
#endif //__NPP_050308
					
#ifndef __NPP_050308
#ifndef __XUZHU					
					g_WndMng.OpenMessageBoxUpper( _T( prj.GetText(TID_DIAG_0040) ) );
//					g_WndMng.OpenMessageBox( "접속을 종료 중입니다. 잠시만 기다리십시오." );
					g_WndMng.m_pWndMessageBoxUpper->m_wndButton1.EnableWindow(FALSE);
					g_WndMng.m_Messenger.Clear();
#endif //__XUZHU
#endif //__NPP_050308
					g_WndMng.m_bConnect = FALSE;
					StopMusic();
					return 1;
				}
			}
		}
		break;
	case WM_LOGOUT:
		{
			//g_Neuz.m_bQuit = TRUE;
			//if( wParam == FALSE )
			{
			//	if( g_pPlayer )
				{
					if( g_pPlayer )
					{
#ifdef __NPP_050308
						// 바로 종료
						//g_Neuz.m_timerQuit.Set( SEC( 3 ) );		
#else //__NPP_050308					
						if( g_pPlayer->EndMotion() )
							g_Neuz.m_timerQuit.Set( SEC( 3 ) );		
#endif //__NPP_050308
					}
					
					g_WndMng.OpenTitle();
					g_WndMng.m_bConnect = FALSE;
					return 1;
				}
			}
		}
		break;
		
	case WM_MOVE:
		{
//#ifdef __CHARGEDITEM0728
#if defined(__CHARGEDITEM0728) || defined(__WEB_GM_HELP1201)
			CWebBox* pWebBox	= CWebBox::GetInstance();

			if( pWebBox && pWebBox->m_hDlg )
				::SendMessage( pWebBox->m_hDlg, WM_INITDIALOG, 0, 0 );
#endif //#ifdef __CHARGEDITEM0728			
		}
		break;

	case WM_COMMAND:
		break;
		/*
	case WM_MUSICPLAY:
		g_Music.Play();
		break;
	case WM_MUSICTHREADEND:
		TRACE("WM_MUSICTHREADEND 1 \n");
		//g_Music.ok_play();
		//g_Music.no_stop();
		g_Music.Stop();
		TRACE("WM_MUSICTHREADEND 2 \n");
		PostMessage( GetSafeHwnd(), WM_MUSICPLAY, 0, 0 ); //g_Music.Play();
		TRACE("WM_MUSICTHREADEND 3 \n");
		break;
		*/
#ifdef __S0126_MOTION_AUTORUN
	case WM_ACTIVATE:
		m_bActiveNeuz = TRUE;
		if( LOWORD(wParam) == WA_INACTIVE )
		{
			m_bActiveNeuz = FALSE;
		}
#endif // __S0126_MOTION_AUTORUN
		break;
	}
	return CD3DApplication::MsgProc( hWnd, msg, wParam, lParam );
}

BOOL CNeuzApp::KillWindow( int wParam )
{
	CWndStateConfirm* pWndStateConfirm = (CWndStateConfirm*)g_WndMng.GetWndBase( APP_STATE_CONFIRM );
	if( pWndStateConfirm )
	{
		if( wParam == VK_RETURN )
		{
			pWndStateConfirm->SendYes();
		}
		else if( wParam == VK_ESCAPE )
		{
			CWndBase* pWndBase	= g_WndMng.GetWndBase( APP_CHARACTER );
			if( pWndBase ) {
				( (CWndCharacter*)pWndBase )->m_wndStateDetail.m_fWaitingConfirm	= FALSE;
			}
			pWndStateConfirm->Destroy();
		}
		return TRUE;
	}

	return FALSE;
}
