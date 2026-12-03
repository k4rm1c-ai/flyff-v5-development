// CoreServer.cpp : Defines the entry point for the application.
//

#include "stdafx.h"
#include "resource.h"

#include "dpcoresrvr.h"
#include "dpcachesrvr.h"
#include "dploginsrvr.h"
#include "msghdr.h"
#include "MyTrace.h"
#include "..\_UnhandledException\ExceptionHandler.h"

#include "dpdatabaseclient.h"
extern	CDPDatabaseClient g_dpDatabaseClient;

#ifdef __NEWGUILD
#include "guild.h"
extern	CGuildMng	g_GuildMng;
#ifdef __GUILDWAR
#include "guildwar.h"
extern	CGuildWarMng	g_GuildWarMng;
#endif	// __GUILDWAR
#endif	// __NEWGUILD

extern	CDPCoreSrvr		g_dpCoreSrvr;
extern	CDPCacheSrvr	g_DPCacheSrvr;
extern	CDPLoginSrvr	g_dpLoginSrvr;
extern	CMyTrace	g_MyTrace;

#include "party.h"
extern	CPartyMng	g_PartyMng;

#include "Environment.h"
extern	CEnvironment	g_Environment;

#include "player.h"
extern	CPlayerMng	g_PlayerMng;

/////////////////////////////////////////////////////////////
#define			MAX_LOADSTRING	100
const WORD		TIMER_ID_DEFAULT = 100;
const WORD		TIMER_ID_WANTED  = 200;
#ifdef __INTERNALSERVER
	const UINT g_uWantedElapse = SEC( 30 );
#else
	const UINT g_uWantedElapse = MIN( 10 );
#endif //__INTERNALSERVER

/////////////////////////////////////////////////////////////
HINSTANCE	hInst;
HWND		hMainWnd;
TCHAR		szTitle[MAX_LOADSTRING];
TCHAR		szWindowClass[MAX_LOADSTRING];
DWORD		g_dwSys;
DWORD		g_dwId;
CHAR		szCertifierAddr[16];
CHAR		szDataBaseAddr[16];


ATOM				MyRegisterClass(HINSTANCE hInstance);
LRESULT	CALLBACK	WndProc(HWND, UINT, WPARAM, LPARAM);
BOOL				InitInstance(HINSTANCE, int);
void				ExitInstance( void );
BOOL				Script( LPCSTR lpszFileName );
void				OnTimer( WORD wTimerID );

/////////////////////////////////////////////////////////////
int APIENTRY WinMain(HINSTANCE hInstance,
                     HINSTANCE hPrevInstance,
                     LPSTR     lpCmdLine,
                     int       nCmdShow)
{
	// Initialize global strings
	LoadString(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
	LoadString(hInstance, IDC_CORESERVER, szWindowClass, MAX_LOADSTRING);
	MyRegisterClass(hInstance);

	// Perform application initialization:
	if (!InitInstance (hInstance, nCmdShow)) 
	{
		return FALSE;
	}

	MSG msg;

	while (GetMessage(&msg, NULL, 0, 0)) 
	{
		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}

	ExitInstance();

	return msg.wParam;

/*
	while( TRUE )
	{
		// Look for messages, if none are found then 
		// update the state and display it
		if( PeekMessage( &msg, NULL, 0, 0, PM_NOREMOVE ) )
		{
			if( 0 == GetMessage(&msg, NULL, 0, 0 ) )
			{
				// WM_QUIT was posted, so exit
				ExitInstance();
				return (int)msg.wParam;
			}
			
			// Translate and dispatch the message
			TranslateMessage( &msg ); 
			DispatchMessage( &msg );
        }
		else
		{
			// Move the sprites, blt them to the back buffer, then 
			// flip or blt the back buffer to the primary buffer
		}
	}
*/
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
	wcex.hIcon			= LoadIcon(hInstance, (LPCTSTR)IDI_CORESERVER);
	wcex.hCursor		= LoadCursor(NULL, IDC_ARROW);
//	wcex.hbrBackground	= (HBRUSH)(COLOR_WINDOW+1);
	wcex.hbrBackground	= (HBRUSH)COLOR_MENUTEXT;
	wcex.lpszMenuName	= (LPCSTR)IDC_CORESERVER;
	wcex.lpszClassName	= szWindowClass;
	wcex.hIconSm		= LoadIcon(wcex.hInstance, (LPCTSTR)IDI_SMALL);

	return RegisterClassEx(&wcex);
}

BOOL InitInstance(HINSTANCE hInstance, int nCmdShow)
{
	HWND hWnd;

   hInst = hInstance; // Store instance handle in our global variable

	hMainWnd	= hWnd	=
		CreateWindow(szWindowClass, szTitle, WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, 0, CW_USEDEFAULT, 0, NULL, NULL, hInstance, NULL);

   if (!hWnd)
   {
      return FALSE;
   }

	int x = 0, y = 416;
	SetWindowPos( hWnd, NULL, x, y, 400, 416, SWP_SHOWWINDOW );

	g_GameTimer.Compute();
	SetTimer( hWnd, TIMER_ID_DEFAULT, 1000, NULL );

#if defined(__NPP_050308) && !defined(__INTERNALSERVER)
	SetTimer( hWnd, TIMER_ID_WANTED, g_uWantedElapse, NULL );
#endif

	g_MyTrace.Initialize( hWnd, "SquireD", RGB( 0xff, 0xff, 0xff ), RGB( 0x00, 0x00, 0x00 ) );

	CTime time	= CTime::GetCurrentTime();
	g_MyTrace.Add( 0, FALSE, "%s", time.Format( "%Y/%m/%d %H:%M:%S" ) );
	g_MyTrace.AddLine( '\0' );

#ifndef _DEBUG
//	InitEH();
#endif	// _DEBUG

#ifdef __J1121
	g_TickCount.Start();
#endif	// __J1121

	if( !Script( "CoreServer.ini" ) )
	{
		return FALSE;
	}
	
	if( InitializeNetLib() == FALSE )
		return FALSE;

	if( !g_dpCoreSrvr.StartServer( PN_CORESRVR + 0 ) )
		return FALSE;

	if( !g_DPCacheSrvr.StartServer( PN_CORESRVR + 1 ) )
		return FALSE;

	if( !g_dpLoginSrvr.StartServer( PN_CORESRVR + 2 ) )
		return FALSE;

	if( !g_dpDatabaseClient.ConnectToServer( szDataBaseAddr, PN_DBSRVR_2, FALSE ) )
	{
		Message( "Not TransServer Connect" );
		return FALSE;
	}

	if( !g_PartyMng.CreateWorkers() )
	{
		assert( 0 );
	}
	if( !g_Environment.CreateWorkers() )
	{
		assert( 0 );
	}

   ShowWindow(hWnd, nCmdShow);
   UpdateWindow(hWnd);

   return TRUE;
}

void ExitInstance( void )
{
	KillTimer( hMainWnd, TIMER_ID_DEFAULT );
#if defined(__NPP_050308) && !defined(__INTERNALSERVER)
	KillTimer( hMainWnd, TIMER_ID_WANTED );
#endif

	g_dpCoreSrvr.DeleteDPObject();
	g_DPCacheSrvr.DeleteDPObject();
	g_dpLoginSrvr.DeleteDPObject();
	g_dpDatabaseClient.DeleteDPObject();

	g_PlayerMng.Free();

	SAFE_DELETE( CParty::m_pPool );
	SAFE_DELETE( CPlayer::m_pPool );
#ifdef __NEWGUILD
#ifdef __GUILDWAR
	g_GuildMng.m_AddRemoveLock.Enter( theLineFile );
	g_GuildWarMng.Clear();
	g_GuildMng.m_AddRemoveLock.Leave( theLineFile );
#endif	// __GUILDWAR
	g_GuildMng.Clear();
	SAFE_DELETE( CGuildMember::sm_pPool );
	SAFE_DELETE( CGuild::sm_pPool );
#endif	// __NEWGUILD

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
				default:
				   return DefWindowProc(hWnd, message, wParam, lParam);
			}
			break;
		case WM_TIMER:
			{
				OnTimer( wParam ); // wTimerID = wParam 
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

void OnTimer( WORD wTimerID )
{
	if( wTimerID == TIMER_ID_DEFAULT )
	{
		g_GameTimer.Compute();
        {
            CMclAutoLock players( g_PlayerMng.m_AddRemoveLock );
            const DWORD now = GetTickCount();
            for( ULONG2PTR::iterator it = g_PlayerMng.m_ulong2.begin(); it != g_PlayerMng.m_ulong2.end(); ++it )
                if( it->second && it->second->dpidCache != DPID_UNKNOWN )
                    it->second->RefreshAutoAFK( now );
        }

	#ifdef __EVE_NEWYEAR
		static BOOL s_bCountdown	= FALSE;
		CTime tmCur		= CTime::GetCurrentTime();
	#ifdef __TAIWAN_TEST_SERVER__
		if( !s_bCountdown && tmCur > CTime( 2004, 12, 25, 18, 58, 59 ) && tmCur < CTime( 2004, 12, 25, 19, 0, 0 ) )
	#else	// __TAIWAN_TEST_SERVER__
		if( !s_bCountdown && tmCur > CTime( 2004, 12, 31, 23, 58, 59 ) && tmCur < CTime( 2005, 1, 1, 0, 0, 0 ) )
	#endif	// __TAIWAN_TEST_SERVER__
		{
			s_bCountdown	= TRUE;
			g_DPCacheSrvr.SendHdr( PACKETTYPE_NEWYEAR, DPID_ALLPLAYERS, DPID_ALLPLAYERS );
		}
	#endif	// __EVE_NEWYEAR

		return;
	}

#if defined(__NPP_050308) && !defined(__INTERNALSERVER)
	if( wTimerID == TIMER_ID_WANTED )	// 현상금 처리 
	{
		g_dpCoreSrvr.SendCWWantedList();	// 현상금 리스트를 보낸다.
		return;
	}
#endif // __NPP_050308
}

BOOL Script( LPCSTR lpszFileName )
{
	CScanner s;
	CServerDesc* pServer;
	POINT topLeft;
	SIZE	size;

#ifdef __S0420
	g_dpCoreSrvr.m_nMaxReNewEventItem = 0;
	CScanner script;
	if( script.Load("0504Event_LevelUp_RealItemList.txt") )
	{
		script.GetToken();
		CString BufStr = script.Token;	
		int bufLevel = script.GetNumber();
		int nPercent = 0;
		while( script.tok != FINISHED )
		{	
			strcpy( g_dpCoreSrvr.m_aReNewEventItem[ g_dpCoreSrvr.m_nMaxReNewEventItem ].strTime, BufStr );
			g_dpCoreSrvr.m_aReNewEventItem[ g_dpCoreSrvr.m_nMaxReNewEventItem ].nLevel = bufLevel;
			int nTotalPercent = 0;
			int i = 0;
for( i = 0 ; i < MAX_REALITEM ; i++ )
			{ 
				g_dpCoreSrvr.m_aReNewEventItem[g_dpCoreSrvr.m_nMaxReNewEventItem].nRealitem[i] = script.GetNumber();
				g_dpCoreSrvr.m_aReNewEventItem[g_dpCoreSrvr.m_nMaxReNewEventItem].nRealitemCount[i] = script.GetNumber();
				g_dpCoreSrvr.m_aReNewEventItem[g_dpCoreSrvr.m_nMaxReNewEventItem].nSendRealitemCount[i] = 0;
#ifdef __S0512
				nPercent = script.GetFloat() * 100;
				g_dpCoreSrvr.m_aReNewEventItem[g_dpCoreSrvr.m_nMaxReNewEventItem].nPercent[i] = nPercent;
#else // __S0512
				nTotalPercent += script.GetFloat() * 100;
				if( nTotalPercent > 10000 )
				{
					AfxMessageBox( "Real Event Percent 100 orverflow" );
				}
				g_dpCoreSrvr.m_aReNewEventItem[g_dpCoreSrvr.m_nMaxReNewEventItem].nPercent[i] = nTotalPercent;
#endif // __S0512
				
				script.GetToken();
				BufStr = script.Token;
				bufLevel = script.GetNumber();
				if( bufLevel != g_dpCoreSrvr.m_aReNewEventItem[ g_dpCoreSrvr.m_nMaxReNewEventItem ].nLevel )
				{
					break;
				}
			}
			g_dpCoreSrvr.m_aReNewEventItem[g_dpCoreSrvr.m_nMaxReNewEventItem].nNextIndex = g_dpCoreSrvr.m_nMaxReNewEventItem + 1;
			++g_dpCoreSrvr.m_nMaxReNewEventItem;
		} 
	}
	else
	{
		AfxMessageBox( "0504Event_LevelUp_RealItemList.txt Not Found" );
	}

	CScanner script1;
	if( script1.Load("complete.txt") )
	{
		int nRealItemIndex = 0;
		int nRealItmeCount = 0;
		script1.GetToken();
		while( script1.tok != FINISHED )
		{
			nRealItemIndex = script1.GetNumber();
			nRealItmeCount = script1.GetNumber();
			script1.GetToken();
			script1.GetToken();
			++g_dpCoreSrvr.m_aReNewEventItem[nRealItemIndex].nSendRealitemCount[nRealItmeCount];
		}
	}
	else
	{
		CFile Filebuf;
		Filebuf.Open( "complete.txt", CFile::modeCreate );
		Filebuf.Close();
	}

#endif // __S0420

	if( s.Load( lpszFileName ) )
	{
		g_MyTrace.AddLine( '-' );

		s.GetToken();

		while( s.tok != FINISHED )
		{
			if( s.Token == "Sys" )
			{
				g_dwSys	= s.GetNumber();
			}
			else if( s.Token ==  "dwId" )
			{
				g_dwId = s.GetNumber();
			}
			else if( s.Token == "Database" )
			{
				s.GetToken();
				strcpy( szDataBaseAddr, s.Token );
			}
			else if( s.Token == "Certifier" )
			{
				s.GetToken();
				strcpy( szCertifierAddr, s.Token );
			}
			else
			{
				pServer		= new CServerDesc;
#ifdef __MSVR
				u_long uKey	= (u_long)_ttoi( s.Token );
				pServer->SetKey( uKey );
#else	// __MSVR
				pServer->m_uKey		= (ULONG)_ttoi( s.Token );
#endif	// __MSVR

				if( s.GetToken() == DELIMITER )
				{
					while( s.GetToken() != DELIMITER )
					{
						CJurisdiction* pJurisdiction	= new CJurisdiction;
						pJurisdiction->m_dwWorldID	= (DWORD)_ttoi( s.Token );
						topLeft.x	= s.GetNumber();	topLeft.y	= s.GetNumber();
						size.cx		= s.GetNumber();	size.cy		= s.GetNumber();
						pJurisdiction->m_rect.SetRect( topLeft.x, topLeft.y, topLeft.x + size.cx, topLeft.y + size.cy );
						pJurisdiction->m_wLeft	= s.GetNumber();	pJurisdiction->m_wRight		= s.GetNumber();
						pServer->m_lspJurisdiction.push_back( pJurisdiction );
					}
				}
#ifdef __MSVR
				g_dpCoreSrvr.m_apSleepServer.SetAt( pServer->GetKey(), pServer );
				g_MyTrace.Add( pServer->GetKey(), TRUE, "%04d", pServer->GetKey() );
#else	// __MSVR
				g_dpCoreSrvr.m_apSleepServer.SetAt( pServer->m_uKey, pServer );
				g_MyTrace.Add( pServer->m_uKey, TRUE, "%02d", pServer->m_uKey );
#endif	// __MSVR
			}
			s.GetToken();
		}
		g_MyTrace.AddLine( '-' );

		return TRUE;
	}

	TRACE( "Can't open file, %s.\n", lpszFileName );
	return FALSE;
}