// Certifiier.cpp : Defines the entry point for the application.
#include "stdafx.h"
#include "resource.h"
#include "dpcertifier.h"
#include "dpaccountclient.h"
#include "mytrace.h"
#include "dbmanager.h"
#ifdef __SCHOOL0701
extern	CDbManager	g_DbManager;
#endif	// __SCHOOL0701
#include "..\_unhandledexception\exceptionhandler.h"
#ifdef __CLEARDUM1105
#include "user.h"
#endif	// __CLEARDUM1105

extern	CMyTrace	g_MyTrace;

#define MAX_LOADSTRING 100

// Global Variables:
HINSTANCE hInst;	// current instance
TCHAR szTitle[MAX_LOADSTRING];	// The title bar text
TCHAR szWindowClass[MAX_LOADSTRING];	// The title bar text
HWND	hMainWnd;
char	lpConnection[16];
extern	CDPCertifier	g_dpCertifier;
extern	CDPAccountClient	g_dpAccountClient;

ATOM	MyRegisterClass(HINSTANCE hInstance);
BOOL	InitInstance(HINSTANCE, int);
void	ExitInstance( void );
BOOL	Script( LPCTSTR lpszFileName );
LRESULT	CALLBACK	WndProc(HWND, UINT, WPARAM, LPARAM);

int APIENTRY WinMain(HINSTANCE hInstance,
                     HINSTANCE hPrevInstance,
                     LPSTR     lpCmdLine,
                     int       nCmdShow)
{
	// Initialize global strings
	LoadString(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
	LoadString(hInstance, IDC_CERTIFIIER, szWindowClass, MAX_LOADSTRING);
	MyRegisterClass(hInstance);

	// Perform application initialization:
	if (!InitInstance (hInstance, nCmdShow)) 
	{
		ExitInstance();
		return FALSE;
	}

	// Main message loop:
	MSG msg;
	while (GetMessage(&msg, NULL, 0, 0)) 
	{
		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}

	ExitInstance();

	return msg.wParam;
}

ATOM MyRegisterClass(HINSTANCE hInstance)
{
	WNDCLASSEX wcex;

	wcex.cbSize = sizeof(WNDCLASSEX); 

	wcex.style			= CS_HREDRAW | CS_VREDRAW;
	wcex.lpfnWndProc	= (WNDPROC)WndProc;
	wcex.cbClsExtra		= 0;
	wcex.cbWndExtra		= 0;
	wcex.hInstance		= hInstance;
	wcex.hIcon			= LoadIcon(hInstance, (LPCTSTR)IDI_CERTIFIIER);
	wcex.hCursor		= LoadCursor(NULL, IDC_ARROW);
	wcex.hbrBackground	= (HBRUSH)(COLOR_WINDOW+1);
	wcex.lpszMenuName	= (LPCSTR)IDC_CERTIFIIER;
	wcex.lpszClassName	= szWindowClass;
	wcex.hIconSm		= LoadIcon(wcex.hInstance, (LPCTSTR)IDI_SMALL);

	return RegisterClassEx(&wcex);
}

BOOL InitInstance(HINSTANCE hInstance, int nCmdShow)
{
	HWND hWnd;

	hInst	= hInstance;	// Store instance handle in our global variable

	hMainWnd	= hWnd = CreateWindow(szWindowClass, szTitle, WS_OVERLAPPEDWINDOW,
	  CW_USEDEFAULT, 0, CW_USEDEFAULT, 0, NULL, NULL, hInstance, NULL);

	if (!hWnd)
	{
	  return FALSE;
	}

	HMENU hMenu	= GetMenu( hWnd );
	CheckMenuItem( hMenu, IDM_OPT_INTERNAL, MF_CHECKED );
	EnableMenuItem( hMenu, IDM_OPT_INTERNAL, MF_DISABLED | MF_GRAYED );
	g_fInternal	= TRUE;

	int x = 800, y = 416;
	SetWindowPos( hWnd, NULL, x, y, 400, 416, SWP_SHOWWINDOW );

	g_MyTrace.Initialize( hWnd, "SquireD", RGB( 0x00, 0x00, 0x00 ), RGB( 0xff, 0xff, 0xff ) );

	CTime time	= CTime::GetCurrentTime();
	g_MyTrace.Add( 0, FALSE, "%s", time.Format( "%Y/%m/%d %H:%M:%S" ) );
	g_MyTrace.AddLine( '\0' );

	ShowWindow(hWnd, nCmdShow);
	UpdateWindow(hWnd);

#ifndef _DEBUG
   InitEH();
#endif	// _DEBUG

	if( Script( "Certifier.ini" ) == FALSE )
		return FALSE;

#ifdef __SCHOOL0701
	g_DbManager.LoadEveSchoolAccount();
//	if( g_DbManager.LoadEveSchoolAccount() == FALSE )
//		return FALSE;
#endif	// __SCHOOL0701
	
	if( InitializeNetLib() == FALSE )
		return FALSE;

#ifdef __CRC
	if( g_dpCertifier.StartServer( PN_CERTIFIER, FALSE, CSock::crcRead ) == FALSE )
#else	// __CRC
	if( g_dpCertifier.StartServer( PN_CERTIFIER ) == FALSE )
#endif	// __CRC
		return FALSE;
	if( FALSE == g_dpAccountClient.ConnectToServer( lpConnection, PN_ACCOUNTSRVR_0 ) )
		return FALSE;

#ifdef __CLEARDUM1105
	SetTimer( hWnd, 0, SEC( 10 ), NULL );
#endif	// __CLEARDUM1105

	return TRUE;
}

void ExitInstance( void )
{
	g_dpCertifier.DeleteDPObject();
	g_dpAccountClient.DeleteDPObject();
	
	UninitializeNetLib();

#ifdef __CLEARDUM1105
	KillTimer( hMainWnd, 0 );
#endif	// __CLEARDUM1105
}

BOOL Script( LPCTSTR lpszFileName )
{
/*
AddTail( 00, "Miffy", "61.31.151.233" );
*/
	CScanner s;

	if( s.Load( lpszFileName ) )
	{
		s.GetToken();
		while( s.tok != FINISHED )
		{
			if( s.Token == ";" )
			{
				s.GetToken();
				continue;
			}
#ifndef __MSVR
			else if( s.Token == "AddTail" )
			{
				LPSERVER_DESC pSrvr
					= g_dpCertifier.m_aServerset + g_dpCertifier.m_dwSizeofServerset++;
				s.GetToken();	// (
//#ifdef __MSVR
//				pSrvr->dwParent	= s.GetNumber();
//				s.GetToken();	// ,
//#endif	// __MSVR
				pSrvr->dwID	= s.GetNumber();
				s.GetToken();	// ,
				s.GetToken();
				strcpy( pSrvr->lpName, s.Token );
				s.GetToken();	// ,
				s.GetToken();
				strcpy( pSrvr->lpAddr, s.Token );
				s.GetToken();	// )
			}
#endif	// __MSVR
			else if( s.Token == "Account" )
			{
				s.GetToken();
				strcpy( lpConnection, s.Token );
			}
			else if( s.Token == "DSN_NAME_LOGIN" )
			{
				s.GetToken();
				strcpy( DSN_NAME_LOGIN, s.Token );
			}
			else if( s.Token == "DB_ADMIN_ID_LOGIN" )
			{
				s.GetToken();
				strcpy( DB_ADMIN_ID_LOGIN, s.Token );
			}
			else if( s.Token == "DB_PWD_LOGIN" )
			{
				s.GetToken();
				strcpy( DB_ADMIN_PASS_LOGIN, s.Token );
			}
			else if( s.Token == "LIMIT" )
			{
				g_dpCertifier.SetLimitation( s.GetNumber() );
			}
			s.GetToken();
		}
		return TRUE;
	}

	TRACE( "Can't open file, %s.\n", lpszFileName );
	return FALSE;
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
	int wmId, wmEvent;
	PAINTSTRUCT ps;
	HDC hdc;
	
	switch (message) 
	{
		case WM_COMMAND:
			wmId    = LOWORD(wParam); 
			wmEvent = HIWORD(wParam); 
			// Parse the menu selections:
			switch (wmId)
			{
				case IDM_EXIT:
				   DestroyWindow(hWnd);
				   break;
				default:
				   return DefWindowProc(hWnd, message, wParam, lParam);
			}
			break;
		case WM_TIMER:
			{
				WORD wTimerID	= wParam;
				switch( wTimerID )
				{
					case 0:	// 
						{
#ifdef __CLEARDUM1105
							CUserMng::GetInstance()->ClearDum( (CDPMng*)&g_dpCertifier );
#endif // __CLEARDUM1105
							break;
						}
				}
				break;
			}
		case WM_PAINT:
			hdc = BeginPaint(hWnd, &ps);
			g_MyTrace.Paint( hdc );
			EndPaint(hWnd, &ps);
			break;
		case WM_DESTROY:
			PostQuitMessage(0);
			break;
		default:
			return DefWindowProc(hWnd, message, wParam, lParam);
   }
   return 0;
}
