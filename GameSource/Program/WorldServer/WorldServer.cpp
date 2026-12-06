/* WorldServer.cpp : Defines the entry point for the application. */

#include "StdAfx.h"
#include "Resource.h"
#include "GlobalTime.h"
#include "DPSrvr.h"
#include "DPCoreClient.h"
#include "DPDatabaseClient.h"
#include "User.h"
#include "WorldMng.h"
#include "MyTrace.h"
#include "ThreadMng.h"
#include "Fvs2TestProfile236.h"
#ifdef __VOICE_CONTROL_V1
extern bool StartVoiceWorldControl();
extern void StopVoiceWorldControl();
#endif
//#include "MySplashWnd.h"

#ifdef __NEWGUILD
#include "guild.h"
extern	CGuildMng	g_GuildMng;
#ifdef __GUILDWAR
#include "guildwar.h"
extern	CGuildWarMng	g_GuildWarMng;
#endif	// __GUILDWAR
#endif	// __NEWGUILD
#include "party.h"
extern	CPartyMng	g_PartyMng;
#ifdef __S0920_CHATTING
#include "Chatting.h"
extern	CChattingMng	g_ChattingMng;
#endif // __S0920_CHATTING

//#include "..\_AMX\srun.h"

#define MAX_LOADSTRING 100

//#ifdef _DEBUG
//#define new new( __FILE__, __LINE__ )
//#endif

HINSTANCE	hInst;	// current instance
TCHAR	szTitle[MAX_LOADSTRING];	// The title bar text
TCHAR	szWindowClass[MAX_LOADSTRING];	// The title bar text
ATOM	MyRegisterClass(HINSTANCE hInstance);
LRESULT	CALLBACK	WndProc(HWND, UINT, WPARAM, LPARAM);

//ULONG	g_uKey;
char	g_szCoreAddr[16];
extern	char	g_szDBAddr[16];
HWND	hMainWnd;

extern	char	s_sHeartbeat[32];

BOOL	InitInstance(HINSTANCE, int);
BOOL	Script( LPCSTR lpszFileName );
void	ExitInstance( void );

extern	CDPSrvr		g_DPSrvr;
extern	CDPCoreClient	g_DPCoreClient;
extern	CDPDatabaseClient	g_dpDBClient;
extern	CUserMng	g_UserMng;
extern	CWorldMng	g_WorldMng;
extern	CMyTrace	g_MyTrace;
extern	CThreadMng	g_ThreadMng;

int APIENTRY WinMain(HINSTANCE hInstance,
                     HINSTANCE hPrevInstance,
                     LPSTR     lpCmdLine,
                     int       nCmdShow)
{
#if defined(__FV5_TEST_FVS2_236) || defined(__FV5_FINAL_FVS2)
    if (!Fvs2TestProfile236::AllowedExecutable()) {
        OutputDebugStringA("FVS2 profile refused startup.\n");
        return ERROR_ACCESS_DENIED;
    }
#endif
	// Initialize global strings
	LoadString(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
	LoadString(hInstance, IDC_WORLDSERVER, szWindowClass, MAX_LOADSTRING);
	MyRegisterClass(hInstance);

	// Perform application initialization:
	if (!InitInstance (hInstance, nCmdShow))
	{
		ExitInstance();
		return FALSE;
	}
/*
	CSkipTimer timer( 1000.0f / 60.0f );

	MSG msg;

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
			if( timer.IsOver() )
			{
				FrameMove();
			}
		}
	}
*/
	MSG msg;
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
	wcex.hIcon			= LoadIcon(hInstance, (LPCTSTR)IDI_WORLDSERVER);
	wcex.hCursor		= LoadCursor(NULL, IDC_ARROW);
	wcex.hbrBackground	= (HBRUSH)(COLOR_WINDOW+1);
	wcex.lpszMenuName	= (LPCSTR)IDC_WORLDSERVER;
	wcex.lpszClassName	= szWindowClass;
	wcex.hIconSm		= LoadIcon(wcex.hInstance, (LPCTSTR)IDI_SMALL);

	return RegisterClassEx(&wcex);
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
	int wmId, wmEvent;
	PAINTSTRUCT ps;
	HDC hdc;
	HANDLE hTimer;
	
	switch (message) 
	{
		case WM_CREATE:
//			hTimer = ( HANDLE )SetTimer( hWnd, 1, 1000 * 60 * 60, NULL ); // 한 시간마다 기록
			break;
		case WM_TIMER:
			{
/*
				g_dpDBClient.SaveConcurrentUserNumber( g_UserMng.GetCount() ); // 현재 접속자 수 기록
				//CMclAutoLock Lock( g_WorldMng.m_AddRemoveLock );
				CWorld* pWorld = g_WorldMng.GetFirstActive();
				while( pWorld )
				{
					g_dpDBClient.SaveConcurrentFieldUserNumber( pWorld->m_lpszWorld, pWorld->m_cbUser );
					pWorld	= pWorld->nextptr;
				}
*/
				break;
			}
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
		case WM_PAINT:
			hdc = BeginPaint(hWnd, &ps);
			g_MyTrace.Paint( hdc );
			EndPaint(hWnd, &ps);
			break;
		case WM_LBUTTONDOWN:
			g_ThreadMng.ToggleProfiling();
			break;
		case WM_DESTROY:
			PostQuitMessage(0);
			break;
		default:
			return DefWindowProc(hWnd, message, wParam, lParam);
   }
   return 0;
}

// float point 에러가 exception을 내게 한다.
void EnableFloatException()
{
//#ifdef _DEBUG	
	int cw = _controlfp( 0, 0 );
//	cw &= ~(EM_OVERFLOW|EM_UNDERFLOW|EM_INEXACT|EM_ZERODIVIDE|EM_DENORMAL);
	cw &= ~(EM_OVERFLOW|EM_UNDERFLOW|EM_ZERODIVIDE|EM_DENORMAL);
	_controlfp( cw, MCW_EM );
//#endif
}

BOOL InitInstance(HINSTANCE hInstance, int nCmdShow)
{
    // Set up the highest resolution timer we can manage 
/*	TIMECAPS tc; 
	UINT nPeriod;
	if( TIMERR_NOERROR == timeGetDevCaps(&tc, sizeof(tc)) ) 
		nPeriod = tc.wPeriodMin;
	else
		nPeriod = 1;  
	timeBeginPeriod( nPeriod ); 
*/

//	afxCurrentInstanceHandle	= hInstance;

//	CMySplashWnd splashWnd( IDB_BITMAP_SPLASH );
//	splashWnd.Create();
	HWND hWnd;

	hInst = hInstance; // Store instance handle in our global variable

	hMainWnd	= hWnd	= CreateWindow(szWindowClass, szTitle, WS_OVERLAPPEDWINDOW,
		CW_USEDEFAULT, 0, CW_USEDEFAULT, 0, NULL, NULL, hInstance, NULL);

	int x = 480, y = 0;
	SetWindowPos( hWnd, NULL, x, y, 800, 416, SWP_SHOWWINDOW );

	if (!hWnd)
	{
		return FALSE;
	}
	
//	SetTimer( hMainWnd, 0, 180000, NULL );

	g_MyTrace.Initialize( hWnd, /*"Monotype Corsiva"*/"SquireD"/*"exocet"*//*"plazadreg"*/, RGB( 0x00, 0x00, 0x00 ), RGB( 0xff, 0xff, 0xff ) );
	CTime time	= CTime::GetCurrentTime();
//	g_MyTrace.Add( 0, FALSE, "%s", time.Format( "%Y/%m/%d %H:%M:%S" ) );
	g_MyTrace.Add( CMyTrace::Key( "headline" ), FALSE, "%s", time.Format( "%Y/%m/%d %H:%M:%S" ) );
	g_MyTrace.AddLine( '_' );
	g_MyTrace.Add( CMyTrace::Key( "status" ), FALSE, "Loading" );

	ShowWindow(hWnd, nCmdShow);
	UpdateWindow(hWnd);

#ifndef _DEBUG
	InitEH();
#endif	// _DEBUG

	EnableFloatException();

	if( InitializeNetLib() == FALSE )
		return FALSE;
	
	xSRand( timeGetTime()  );	// 속도를 요하는 랜덤은 xRandom()을 쓰도록...

#ifdef __ENABLE_AMX041116
	char* szFunctions[] = { 
		"GetAttackResult", 
		"GetCriticalProbability", 
		"GetDamageBase",
		"IsBlocking",
		"CalcDefense"
	};

	if( !Init_AMX( "Worldserver.amx", 5, szFunctions ) )
	{
		AfxMessageBox( "ERROR Worldserver.amx", MB_ICONSTOP );
		return FALSE;
	}
#endif // __ENABLE_AMX041116


#ifdef __IDC
    const char* channelIni="..\\script\\WorldServer.ini";
#else
    const char* channelIni="WorldServer.ini";
#endif
    DWORD expectedKey=0;
    int expectedPK=-1;
#ifdef __FV5_FINAL_FVS2
    char channel[32]={0};
    DWORD channelLength=GetEnvironmentVariableA("FV5_ORIGINAL_CHANNEL",channel,sizeof(channel));
    if(channelLength>=sizeof(channel))return FALSE;
    if(channelLength){
        if(strcmp(channel,"Iblis")==0){channelIni="WorldServer.ini";expectedKey=301;expectedPK=1;}
        else if(strcmp(channel,"Bubble")==0){channelIni="WorldServer.Bubble.ini";expectedKey=101;expectedPK=0;}
        else if(strcmp(channel,"Shade")==0){channelIni="WorldServer.Shade.ini";expectedKey=201;expectedPK=0;}
        else {WriteError("Unknown Original channel selection");return FALSE;}
    }
#endif
    if(Script(channelIni)==TRUE)
	{
#ifdef __FV5_FINAL_FVS2
        if(expectedKey && (g_uKey!=expectedKey ||
            g_eLocal.GetState(EVE_PK)!=(BYTE)expectedPK ||
            g_eLocal.GetState(EVE_PKCOST)!=(BYTE)expectedPK)) {
            WriteError("Original channel key/PK configuration mismatch");
            return FALSE;
        }
#endif
#ifdef __VOICE_CONTROL_V1
        // Existing relay supports one authenticated control connection.
        // Preserve Iblis voice; normal channels never compete for that pipe.
        if(g_uKey==301) StartVoiceWorldControl();
#endif
        WriteLog("CHANNEL_MODE_V1 key=%lu pk=%u pkcost=%u adult=%u",
            (unsigned long)g_uKey,(unsigned int)g_eLocal.GetState(EVE_PK),
            (unsigned int)g_eLocal.GetState(EVE_PKCOST),(unsigned int)g_eLocal.GetState(EVE_18));
		if( FALSE == g_DPSrvr.StartServer( (u_short)( g_uKey + PN_WORLDSRVR ) ) )
		{
			AfxMessageBox( "Can't start server." );
			return FALSE;
		}


#ifdef __NEWGUILD
		if( FALSE == g_DPCoreClient.Run( g_szCoreAddr, PN_CORESRVR + 0, g_uKey ) )
		{
			AfxMessageBox( "Can't connect to core server." );
			return FALSE;
		}
		
		if( FALSE == g_dpDBClient.ConnectToServer( g_szDBAddr, PN_DBSRVR_1 ) )
		{
			AfxMessageBox( "Can't connect to database server." );
			return FALSE;
		}
		if ( g_eLocal.GetState( ENABLE_GUILD_INVENTORY ) )
		{
			// 1. TRANS 서버에게 GUILD 창고를 쿼리하라는 패킷을 보낸다.
			g_dpDBClient.SendQueryGuildBank();
		}
#ifdef __GUILDQUEST0826
		if( g_eLocal.GetState( EVE_WORMON ) )
		{
			g_dpDBClient.SendQueryGuildQuest();
		}
#endif	// __GUILDQUEST0826
#else
		if( FALSE == g_dpDBClient.ConnectToServer( g_szDBAddr, PN_DBSRVR_1 ) )
		{
			AfxMessageBox( "Can't connect to database server." );
			return FALSE;
		}
		if( FALSE == g_DPCoreClient.Run( g_szCoreAddr, PN_CORESRVR + 0, g_uKey ) )
		{
			AfxMessageBox( "Can't connect to core server" );
			return FALSE;
		}
#endif




		g_ThreadMng.Run();

#ifdef __NEWGUILD
		if( g_eLocal.GetState( ENABLE_GUILD_INVENTORY ) )
		{
			if( !g_GuildMng.CreateWorkers() )
			{
				ASSERT( 0 );
				return FALSE;
			}
		}
#ifdef __GUILDWAR
		if( g_eLocal.GetState( EVE_GUILDWAR ) )
		{
			if( !g_GuildWarMng.CreateWorker() )
			{
				AfxMessageBox( "War's worker thread creation failed" );
				return FALSE;
			}
		}
#endif	// __GUILDWAR
#endif // __NEWGUILD

#ifdef __SCHOOL0701
		if( g_eLocal.GetState( EVE_SCHOOL ) )
		{
#ifdef __IDC
			if( !CEveSchool::GetInstance()->LoadPos( "..\\script\\school.txt" ) )	//
#else	// __IDC
			if( !CEveSchool::GetInstance()->LoadPos( "school.txt" ) )
#endif	// __IDC
			{
				AfxMessageBox( "school.txt not found" );
				return FALSE;
			}
		}
#endif	// __SCHOOL0701

		TCHAR lpString[64];
		g_MyTrace.GetText( CMyTrace::Key( "headline" ), lpString );
		_stprintf( lpString, "%s #%02d", lpString, g_uKey );
		g_MyTrace.Add( CMyTrace::Key( "headline" ), FALSE, "%s", lpString );

		return TRUE;
	}
	else
	{
		char szBuffer[300] = {0,};
		char szDir[255] = {0,};
		GetCurrentDirectory( 255, szDir );
		sprintf_s(szBuffer,sizeof(szBuffer),"WorldServer startup failed: %s (configuration or project resources)",channelIni);
		AfxMessageBox( szBuffer );
		return FALSE;
	}
}

void ExitInstance( void )
{
#ifdef __VOICE_CONTROL_V1
    StopVoiceWorldControl();
#endif
	KillTimer( hMainWnd, 0 );

	g_ThreadMng.Cleanup();

#ifdef __NEWGUILD
	if( g_eLocal.GetState( ENABLE_GUILD_INVENTORY ) )
	{
		g_GuildMng.CloseWorkers();
	}
#ifdef __GUILDWAR
	if( g_eLocal.GetState( EVE_GUILDWAR ) )
	{
		g_GuildWarMng.CloseWorker();
	}
#endif	// __GUILDWAR
#endif // __NEWGUILD

	g_DPSrvr.DeleteDPObject();
	g_DPCoreClient.DeleteDPObject();
    g_UserMng.WaitForExpSaveAcceptance();
	g_dpDBClient.DeleteDPObject();

	g_WorldMng.Free();

	SAFE_DELETE( CUser::m_pPool );	// 512
	SAFE_DELETE( CMover::m_pPool );		// 512
	SAFE_DELETE( CActionMover::m_pPool );	// 1024
	SAFE_DELETE( CAIHuman::m_pPool );	// 512
	SAFE_DELETE( CAIMonster::m_pPool );	//	512
	SAFE_DELETE( CItem::m_pPool );	// 512
	g_PartyMng.Clear();
	SAFE_DELETE( CParty::m_pPool );
#ifdef __S0920_CHATTING
	g_ChattingMng.Clear();
	SAFE_DELETE( CChatting::m_pPool );
#endif // __S0920_CHATTING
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

#ifdef __ENABLE_AMX041116
	Exit_AMX();		
#endif

	UninitializeNetLib();
}

BOOL Script( LPCSTR lpszFileName )
{
	*s_sHeartbeat	= '\0';
	CSystemInfo si;
	s_lWorker	= si.dwNumberOfProcessors;

	g_eLocal.SetState( EVE_RESPAWN, 1 );

	CScanner s;

	if( s.Load( lpszFileName ) )
	{
		s.GetToken();
		while( s.tok != FINISHED )
		{
			if( s.Token == "ResourceFolder" )
			{
				s.GetToken();
				if( !SetCurrentDirectory( s.Token ) )
				{
					g_MyTrace.Add( CMyTrace::Key( "status" ), FALSE, "Folder not found, %s", s.Token );
					return FALSE;
				}
			}
			else if( s.Token == "Key" )
			{
				g_uKey		= (DWORD)s.GetNumber();
#ifdef __MSVR
				g_uIdofMulti	= g_uKey / 100;
#endif	// __MSVR
			}
			else if( s.Token == "Core" )
			{
				s.GetToken();
				strcpy( g_szCoreAddr, s.Token );
			}
			else if( s.Token == "DB" )
			{
				s.GetToken();
				strcpy( g_szDBAddr, s.Token );
			}

			else if( s.Token == "Heartbeat" )
			{
				s.GetToken();
				strcpy( s_sHeartbeat, s.Token );
			}

//			else if( s.Token == "Proc" )
//			{
//				s_lWorker	= (long)s.GetNumber();
//			}

			else if( s.Token == "18" )
			{
				g_eLocal.SetState( EVE_18, 1 );
			}
			else if( s.Token == "PK" )
			{
				g_eLocal.SetState( EVE_PK, 1 );
			}
			else if( s.Token == "PKCOST" )
			{
				g_eLocal.SetState( EVE_PKCOST, 1 );
			}
			else if( s.Token == "STEAL" )
			{
				g_eLocal.SetState( EVE_STEAL, 1 );				
			}
			else if( s.Token == "TEST" )
			{
#ifndef __VCONSTANT
				g_fX3	= 4;
#endif
			}
#ifdef __Y0329
			else if( s.Token == "LANG" )
			{
				prj.m_nLanguage	= s.GetNumber();
			}
#endif	// __Y0329
#ifdef __NEWGUILD
			else if (s.Token == "GUILDBANK")
			{
				g_eLocal.SetState( ENABLE_GUILD_INVENTORY, 1 );
			}
#ifdef __GUILDWAR
			else if( s.Token == "GUILDWAR" )
			{
				g_eLocal.SetState( EVE_GUILDWAR, 1 );
			}
#endif	// __GUILDWAR
#endif
#ifdef	__SCHOOL0701
			else if( s.Token == "SCHOOL" )
			{
				g_eLocal.SetState( EVE_SCHOOL, 1 );
			}
#endif // __SCHOOL0701
#ifdef __GUILDQUEST0826
			else if( s.Token == "WORMON" )
			{
				g_eLocal.SetState( EVE_WORMON, 1 );
			}
#endif	// __GUILDQUEST0826
			else if( s.Token == "respawn" )
			{
				g_eLocal.SetState( EVE_RESPAWN, (BYTE)s.GetNumber() );
			}
			s.GetToken();
		}

		if( !prj.OpenProject( "Masquerade.prj" ) ) 
		{
			g_MyTrace.Add( CMyTrace::Key( "status" ), FALSE, "Fail to open project" );
			return FALSE;
		}
		else 
		{
			prj.ProtectPropMover();
#ifdef __Y0329
			char szLang[MAX_PATH]	= { 0, };
			switch( prj.m_nLanguage )
			{
				case 0:	sprintf( szLang, "Korean" );	break;
				case 1:	sprintf( szLang, "English" );	break;
				case 2:	sprintf( szLang, "Japanese" );	break;
				case 3:	sprintf( szLang, "Chinese" );	break;
				case 4:	sprintf( szLang, "Thailand" );	break;
				default:	break;
			}
			g_MyTrace.Add( CMyTrace::Key( "lang" ), TRUE, szLang );
#endif	// __Y0329
			g_MyTrace.Add( CMyTrace::Key( "status" ), FALSE, "Ready" );
			return TRUE;
		}
	}

	g_MyTrace.Add( CMyTrace::Key( "status" ), FALSE, "Fail to open file, %s", lpszFileName );
	return FALSE;
}