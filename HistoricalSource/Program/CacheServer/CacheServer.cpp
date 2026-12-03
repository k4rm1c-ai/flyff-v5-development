// CacheServer.cpp : Defines the entry point for the application.
//

#include "stdafx.h"
#include "resource.h"

#include "DPCoreClient.h"
#include "DPClient.h"
#include "DPCacheSrvr.h"
#include "MyTrace.h"
#include "player.h"
#include "..\_UnhandledException\exceptionhandler.h"

#define MAX_LOADSTRING 100

extern	CDPCoreClient	g_DPCoreClient;
extern	CDPClientArray	g_DPClientArray;
extern	CDPCacheSrvr	g_DPCacheSrvr;
extern	CMyTrace	g_MyTrace;
extern	CPlayerMng	g_PlayerMng;

// Global Variables:
HINSTANCE hInst;
TCHAR szTitle[MAX_LOADSTRING];
TCHAR szWindowClass[MAX_LOADSTRING];
char g_szCoreAddr[16];
u_short g_uCachePort	= PN_CACHESRVR;	// .masq//: client-facing port, CacheServer.ini "Port" (default 5400)
HWND	hMainWnd;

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
	LoadString(hInstance, IDC_CACHESERVER, szWindowClass, MAX_LOADSTRING);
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
	wcex.hIcon			= LoadIcon(hInstance, (LPCTSTR)IDI_CACHESERVER);
	wcex.hCursor		= LoadCursor(NULL, IDC_ARROW);
	wcex.hbrBackground	= (HBRUSH)(COLOR_WINDOW+1);
	wcex.lpszMenuName	= (LPCSTR)IDC_CACHESERVER;
	wcex.lpszClassName	= szWindowClass;
	wcex.hIconSm		= LoadIcon(wcex.hInstance, (LPCTSTR)IDI_SMALL);

	return RegisterClassEx(&wcex);
}

BOOL InitInstance(HINSTANCE hInstance, int nCmdShow)
{
	HWND hWnd;

	hInst = hInstance; // Store instance handle in our global variable

	hMainWnd	= hWnd = CreateWindow(szWindowClass, szTitle, WS_OVERLAPPEDWINDOW,
	  CW_USEDEFAULT, 0, CW_USEDEFAULT, 0, NULL, NULL, hInstance, NULL);

	if (!hWnd)
	{
	  return FALSE;
	}
#ifdef __J0723
	SetTimer( hMainWnd, 2, 30000, NULL );	// 30(s)
#endif	// __J0723
#ifndef __DEV
#ifdef __DOS1101
	SetTimer( hMainWnd, 3, SEC( 10 ), NULL );	// 10(s)
#endif	// __DOS1101
#endif	// __DEBUG

	int x = 480, y = 606;
	SetWindowPos( hWnd, NULL, x, y, 400, 416, SWP_SHOWWINDOW );

	g_MyTrace.Initialize( hWnd, "SquireD", RGB( 0x00, 0x00, 0x00 ), RGB( 0xff, 0xff, 0xff ) );

	CTime time	= CTime::GetCurrentTime();
	g_MyTrace.Add( 0, FALSE, "%s", time.Format( "%Y/%m/%d %H:%M:%S" ) );
	g_MyTrace.AddLine( '\0' );

#ifndef _DEBUG
   InitEH();
#endif	// _DEBUG

	if( !Script( "CacheServer.ini" ) )
	{
		return FALSE;
	}

	if( InitializeNetLib() == FALSE )
		return FALSE;

	if( !g_DPCoreClient.ConnectToServer( g_szCoreAddr, PN_CORESRVR + 1 ) )
		return FALSE;

#ifdef __CRC
	if( !g_DPCacheSrvr.StartServer( g_uCachePort, FALSE, CSock::crcRead ) )
#else	// __CRC
	if( !g_DPCacheSrvr.StartServer( g_uCachePort ) )
#endif	// __CRC
		return FALSE;

	g_MyTrace.AddLine( '-' );

	char lpszIpAddr[16];
	g_DPCoreClient.GetPlayerAddr( DPID_SERVERPLAYER, lpszIpAddr );

	g_MyTrace.Add( CMyTrace::Key( "main" ), FALSE, "%s", lpszIpAddr );

	g_MyTrace.AddLine( '-' );

   ShowWindow(hWnd, nCmdShow);
   UpdateWindow(hWnd);

   return TRUE;
}

void ExitInstance( void )
{
	KillTimer( hMainWnd, 0 );
#ifndef __DEV
#ifdef __DOS1101
	KillTimer( hMainWnd, 3 );
#endif	// __DOS1101
#endif	// _DEBUG

	UNLOAD_WS2_32_DLL;

	g_DPCoreClient.DeleteDPObject();
	g_DPClientArray.Free();
	g_DPCacheSrvr.DeleteDPObject();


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
							break;
						}
					case 1:
						break;
#ifdef __J0723
					case 2:
						g_PlayerMng.rEQoffsetOfClient();
						break;
#endif	// __J0723
#ifdef __DOS1101
					case 3:
						g_PlayerMng.ClearDum();
						break;
#endif	// __DOS1101
				}
				break;
			}
		case WM_PAINT:
			hdc = BeginPaint(hWnd, &ps);
//			RECT rt;
//			GetClientRect(hWnd, &rt);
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
			if( s.Token == "Core" )
			{
				s.GetToken();
				strcpy( g_szCoreAddr, s.Token );
			}
			else if( s.Token == "Port" )
			{
				int nPort	= s.GetNumber();
				if( nPort > 0 && nPort < 65536 )
					g_uCachePort	= (u_short)nPort;
			}
			s.GetToken();
		}
		return TRUE;
	}
	TRACE( "Can't open file, %s.\n", lpszFileName );
	return FALSE;
};