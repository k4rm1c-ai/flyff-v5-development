// LoginServer.cpp : Defines the entry point for the application.
//

#include "stdafx.h"
#include "resource.h"

#include "dploginsrvr.h"
#include "dpdatabaseclient.h"
#include "dpcoreclient.h"
#include "mytrace.h"
#include "user.h"
#include "..\_UnhandledException\ExceptionHandler.h"

#ifdef __CSAUTH2
#include "ggsrv.h"
#endif	// __CSAUTH2

extern	CDPLoginSrvr	g_dpLoginSrvr;
extern	CDPDatabaseClient	g_dpDBClient;
extern	CDPCoreClient	g_dpCoreClient;
extern	CMyTrace	g_MyTrace;
extern	CUserMng	g_UserMng;


#define MAX_LOADSTRING 100

HINSTANCE hInst;	// current instance
TCHAR szTitle[MAX_LOADSTRING];	// The title bar text
TCHAR szWindowClass[MAX_LOADSTRING];	// The title bar text
HWND	hMainWnd;

extern	char	g_lpCoreAddr[16];
extern	char	g_lpDBAddr[16];
extern  char	g_szMSG_VER[];

ATOM	MyRegisterClass(HINSTANCE hInstance);
LRESULT CALLBACK	WndProc(HWND, UINT, WPARAM, LPARAM);
BOOL	InitInstance(HINSTANCE, int);
void	ExitInstance( void );
BOOL	Script( LPCSTR lpszFileName );

int APIENTRY WinMain(HINSTANCE hInstance,
                     HINSTANCE hPrevInstance,
                     LPSTR     lpCmdLine,
                     int       nCmdShow)
{
 	// TODO: Place code here.
	MSG msg;

	// Initialize global strings
	LoadString(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
	LoadString(hInstance, IDC_LOGINSERVER, szWindowClass, MAX_LOADSTRING);
	MyRegisterClass(hInstance);

	// Perform application initialization:
	if (!InitInstance (hInstance, nCmdShow)) 
	{
		return FALSE;
	}

	// Main message loop:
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
	wcex.hIcon			= LoadIcon(hInstance, (LPCTSTR)IDI_LOGINSERVER);
	wcex.hCursor		= LoadCursor(NULL, IDC_ARROW);
	wcex.hbrBackground	= (HBRUSH)(COLOR_WINDOW+1);
	wcex.lpszMenuName	= (LPCSTR)IDC_LOGINSERVER;
	wcex.lpszClassName	= szWindowClass;
	wcex.hIconSm		= LoadIcon(wcex.hInstance, (LPCTSTR)IDI_SMALL);

	return RegisterClassEx(&wcex);
}

BOOL InitInstance(HINSTANCE hInstance, int nCmdShow)
{
	if( !Script( "LoginServer.ini" ) )
		return FALSE;

	HWND hWnd;

	hInst = hInstance; // Store instance handle in our global variable

	hMainWnd	= hWnd = CreateWindow(szWindowClass, szTitle, WS_OVERLAPPEDWINDOW,
		CW_USEDEFAULT, 0, CW_USEDEFAULT, 0, NULL, NULL, hInstance, NULL);

	if (!hWnd)
	{
		return FALSE;
	}

	SetTimer( hWnd, 0, 60 * 1000, NULL );

	int x = 880, y = 606;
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

	if( InitializeNetLib() == FALSE )
		return FALSE;

#ifndef __TEST_CSAUTH2
	if( !g_dpDBClient.ConnectToServer( g_lpDBAddr, PN_DBSRVR_0 ) )
	{
		return FALSE;
	}

	if( !g_dpCoreClient.ConnectToServer( g_lpCoreAddr, PN_CORESRVR + 2 ) )
	{
		return FALSE;
	}
#ifdef __J1121
	g_dpCoreClient.QueryTickCount();	// block,
#endif	// __J1121
#endif	// __TEST_CSAUTH2

#ifdef __CRC
	if( !g_dpLoginSrvr.StartServer( PN_LOGINSRVR, FALSE, CSock::crcRead ) )
#else	// __CRC
	if( !g_dpLoginSrvr.StartServer( PN_LOGINSRVR ) )
#endif	// __CRC
		return FALSE;

#ifdef __CSAUTH2
	DWORD dw	= InitGameguardAuth( NULL, 50 );
	if( dw != 0 )
	{
		char s[128];
		sprintf( s, "InitGameguardAuth//%d", dw );
		MessageBox( hWnd, s, "", MB_OK );
		return FALSE;
	}
	SetTimer( hWnd, 1, MIN( 5 ), NULL );
#endif	// __CSAUTH2

	return TRUE;
}

void ExitInstance( void )
{
	KillTimer( hMainWnd, 0 );

#ifdef __CSAUTH2
	KillTimer( hMainWnd, 1 );
	CleanupGameguardAuth();
#endif	// __CSAUTH2

	g_dpLoginSrvr.DeleteDPObject();
	g_dpCoreClient.DeleteDPObject();
	g_dpDBClient.DeleteDPObject();
	g_UserMng.Free();
	SAFE_DELETE( CUser::m_pPool );

	UninitializeNetLib();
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
				case IDM_ABOUT:
				   break;
				case IDM_EXIT:
				   DestroyWindow(hWnd);
				   break;
				case IDM_DO_UPDATE_GAMEGUARD_AUTH_DLL:
					{
#ifdef __CSAUTH2
						AddAuthProtocol( "./ggauth01.dll" );
#endif	// __CSAUTH2
						break;
					}
				default:
				   return DefWindowProc(hWnd, message, wParam, lParam);
			}
			break;
		case WM_TIMER:
			{
				WORD wTimerID	= wParam;
				switch( wTimerID )
				{
					case 0:
						g_UserMng.DestroyAbnormalPlayer();
						break;
#ifdef __CSAUTH2
					case 1:
						g_UserMng.GetAuthQuery( &g_dpLoginSrvr );
						break;
#endif	// __CSAUTH2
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

BOOL Script( LPCSTR lpszFileName )
{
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
			else if( s.Token == "DB" )
			{
				s.GetToken();
				strcpy( g_lpDBAddr, s.Token );
			}
			else if( s.Token == "Core" )
			{
				s.GetToken();
				strcpy( g_lpCoreAddr, s.Token );
			}
			else if( s.Token == "AddCache" )
			{
				s.GetToken();	// (
				s.GetToken();	// ip
				g_dpLoginSrvr.AddCahce( s.Token );
				s.GetToken();	// )
			}
			else if( s.Token == "MSG_VER" )
			{
				s.GetToken();
				strcpy( g_szMSG_VER, s.Token );
			}
			s.GetToken();
		}

		if( g_szMSG_VER[0] == 0 )
			strcpy( g_szMSG_VER, "20040706" );
		return TRUE;
	}

	TRACE( "Can't open file, %s.\n", lpszFileName );
	return FALSE;
};