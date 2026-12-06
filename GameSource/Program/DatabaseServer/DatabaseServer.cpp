// DatabaseServer.cpp : Defines the entry point for the application.
//

#include "stdafx.h"
#include "resource.h"
#include "Fvs2TestProfile236.h"

#include "dploginsrvr.h"
#include "dpdatabasesrvr.h"
#include "dpaccountclient.h"

#include "MyTrace.h"
#include "..\_Network\Objects\Obj.h"
#include "..\_UnhandledException\exceptionhandler.h"

#ifdef __NEWGUILD
#include "guild.h"
extern	CGuildMng	g_GuildMng;
#endif	// __NEWGUILD

#ifdef __PROVIDE
#include "defineitem.h"
#endif	// __PROVIDE

#include <mmsystem.h>

extern	CDPLoginSrvr	g_dpLoginSrvr;
extern	CDPDatabaseSrvr		g_DPDBSrvr;
extern	CDPAccountClient	g_dpAccountClient;
extern	CMyTrace	g_MyTrace;
extern	CProject	prj;

#include "DPCoreSrvr.h"
extern	CDPCoreSrvr	g_dpCoreSrvr;

#define MAX_LOADSTRING 100

extern	APP_INFO	g_appInfo;

#include "dpaccountclient.h"
extern	CDPAccountClient	g_dpAccountClient;
char	lpConnection[16];

TCHAR szTitle[MAX_LOADSTRING];	// The title bar text
TCHAR szWindowClass[MAX_LOADSTRING];	// The title bar text

// Foward declarations of functions included in this code module:
ATOM	MyRegisterClass(HINSTANCE hInstance);
LRESULT CALLBACK	WndProc(HWND, UINT, WPARAM, LPARAM);
BOOL	InitInstance(HINSTANCE, int);
void	ExitInstance( void );
BOOL	Script( LPCSTR lpszFileName );


#define	TID_MEM_RELEASE		0
#define TID_RELOAD_PROJECT  1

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
#ifdef _DEBUG
	_CrtSetReportMode(_CRT_ASSERT, 0);
#endif
	MSG msg;
	// Initialize global strings
	LoadString(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
	LoadString(hInstance, IDC_DATABASESERVER, szWindowClass, MAX_LOADSTRING);
	MyRegisterClass(hInstance);

	if (!AfxWinInit(::GetModuleHandle(NULL), NULL, ::GetCommandLine(), 0))
	{
		//	cerr << "MFC failed to initialize!" << endl;
		return 1;
	}

//	AfxOleInit();

	// Perform application initialization:
	if (!InitInstance (hInstance, nCmdShow)) 
	{
		ExitInstance();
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
	wcex.hIcon			= LoadIcon(hInstance, (LPCTSTR)IDI_DATABASESERVER);
	wcex.hCursor		= LoadCursor(NULL, IDC_ARROW);
//	wcex.hbrBackground	= (HBRUSH)(COLOR_WINDOW+1);
	wcex.hbrBackground	= (HBRUSH)COLOR_MENUTEXT;
	wcex.lpszMenuName	= (LPCSTR)IDC_DATABASESERVER;
	wcex.lpszClassName	= szWindowClass;
	wcex.hIconSm		= LoadIcon(wcex.hInstance, (LPCTSTR)IDI_SMALL);

	return RegisterClassEx(&wcex);
}

BOOL InitInstance(HINSTANCE hInstance, int nCmdShow)
{
	HWND hWnd;

	hInst = hInstance; // Store instance handle in our global variable

	hMainWnd	= hWnd	= CreateWindow(szWindowClass, szTitle, WS_OVERLAPPEDWINDOW,
		CW_USEDEFAULT, 0, CW_USEDEFAULT, 0, NULL, NULL, hInstance, NULL);

	if (!hWnd)
	  return FALSE;

	// Item 시리얼 번호 생성 랜덤값 초기화
	xSRand( timeGetTime()  );	// 속도를 요하는 랜덤은 xRandom()을 쓰도록...

//	memset( &g_appInfo, 0, sizeof(APP_INFO) );	// Initialize

#ifndef _DEBUG
   InitEH();
#endif	// _DEBUG

	if( InitializeNetLib() == FALSE )
		return FALSE;

#ifdef __ENABLE_CONNECTIONPOOL0828
	if( CQuery::EnableConnectionPooling() )
		OutputDebugString( "EnableConnectionPooling\n" );
#endif

#ifdef __IDC
//	if( Script( "c:\\neurospace\\script\\databaseserver.ini" ) == FALSE )
	if( Script( "..\\script\\databaseserver.ini" ) == FALSE )	// .masq//: relative, like WorldServer (exe runs from Run\Server\Resource\)
#else	// __IDC
	if( Script( "databaseserver.ini" ) == FALSE )
#endif	// __IDC
	{
		AfxMessageBox( "Not Read databaseserver.ini", MB_OK );
		return FALSE;
	}


#ifdef __J0413
	g_DbManager.CreateDbWorkers();
#endif	// __J0413
	




#ifdef __S0114_RELOADPRO
	SetTimer( hWnd, TID_RELOAD_PROJECT, SEC( 30 ), NULL );
#endif // __S0114_RELOADPRO

#ifdef __VERIFY_PLAYER
	g_DbManager.VerifyPlayer();
	return FALSE;
#endif	// __VERIFY_PLAYER
#ifdef __PROVIDE
/*
#ifdef __EVE_WHITE_DAY
	short	cb	= 6;
	DWORD adwItemId[6]	=
		{	II_GEN_FOO_INS_LOLLIPOP,
			II_SYS_BLI_TWO_TOWNBLINKWING,
			II_SYS_BLI_BLI_FLARIS,
			II_SYS_BLI_BLI_SAINTMORNING,
			II_GEN_REF_REF_THIRD,
			II_GEN_POT_DRI_VITAL300,
		};
	DWORD	adwNum[6]	=	{	50,	5, 2, 2, 30, 30,	};
#endif	// __EVE_WHITE_DAY
*/
//	g_DbManager.Provide( adwItemId, adwNum, cb );
//	g_DbManager.Provide();
//	g_DbManager.ProvideEx();

#ifdef __MEM_RELEASE1209
	SetTimer( hWnd, TID_MEM_RELEASE, MIN( 10 ), NULL );
#endif	// __MEM_RELEASE1209

//	return FALSE;
	return TRUE;
#endif	// __PROVIDE
//______________________________________________________________________
#ifdef __CONV_SKILL
	g_DbManager.ConvSkill();
	if( MB_OK != AfxMessageBox( "Complete Skill Convert", MB_OK ) )
		return FALSE;
	return FALSE;
#endif	// __CONV_SKILL
#ifdef __CONV_SKILL_11_MONTH_JOB1
	AfxMessageBox( "Start Skill Convert 11_Month Point", MB_OK );
	g_DbManager.ConvSkill_11_MONTH_POINT();
	if( MB_OK != AfxMessageBox( "Complete Skill Convert 11_Month Point", MB_OK ) )
		return FALSE;
	return FALSE;	
#endif // __CONV_SKILL_11_MONTH_JOB1
#ifdef __CONV_SKILL_11_MONTH_JOB2
	AfxMessageBox( "Start Skill Convert 11_Month", MB_OK );
	g_DbManager.ConvSkill_11_MONTH();
	if( MB_OK != AfxMessageBox( "Complete Skill Convert 11_Month", MB_OK ) )
		return FALSE;
	return FALSE;	
#endif // __CONV_SKILL_11_MONTH_JOB2
#ifdef __CONV_SERIAL_NUMBER
	g_DbManager.SN();
	return FALSE;
#endif	// __CONV_SERIAL_NUMBER
#ifdef __CONV_SKILL_STOP
	g_DbManager.ConvSkillStop();
	if( MB_OK != AfxMessageBox( "Skill conversion completed", MB_OK ) )
		return FALSE;
#endif // __CONV_SKILL_STOP
	
#ifdef __S0707_ITEM_CONV
	if( g_DbManager.ConvItem() )	// // 아이템 프로퍼티가 바뀌었을시 사용
	{
		if( MB_OK != AfxMessageBox( "Item conversion completed", MB_OK ) )
			return FALSE;
	}
	else
	{
		if( MB_OK != AfxMessageBox( "Item conversion failed", MB_OK ) )
			return FALSE;
	}
#endif // __S0707_ITEM_CONV

#ifdef __RECOVER0816
	if( g_DbManager.RecoverCharacter() )
	{
		AfxMessageBox( "3" );
		return FALSE;
	}
	else
	{
		AfxMessageBox( "4" );
	}
#endif	// __RECOVER0816

//______________________________________________________________________


	if( !g_DbManager.OpenPlayerID() )
	{
		ASSERT( 0 );
	}

	if( !g_DbManager.GetPartyName() )
	{
		ASSERT( 0 );
	}
	
	if( !g_DbManager.SetMessenger() )
	{
		ASSERT( 0 );
	}

	if( !g_dpLoginSrvr.StartServer( PN_DBSRVR_0 ) )
	{
		return FALSE;
	}

	if( !g_DPDBSrvr.StartServer( PN_DBSRVR_1 ) )
	{
		return FALSE;
	}

	if( !g_dpCoreSrvr.StartServer( PN_DBSRVR_2 ) )
	{
		return FALSE;
	}

	if( FALSE == g_dpAccountClient.ConnectToServer( lpConnection, PN_ACCOUNTSRVR_1 ) )
		return FALSE;
	g_dpAccountClient.SendAddIdofServer( g_appInfo.dwSys );

	NotifyProcessStart( g_appInfo.dwId );	

	int x = 0, y = 0;
	SetWindowPos( hWnd, NULL, x, y, 400, 416, SWP_SHOWWINDOW );

	g_MyTrace.Initialize( hWnd, "SquireD", RGB( 0xff, 0xff, 0xff ), RGB( 0x00, 0x00, 0x00 ) );

	CTime time	= CTime::GetCurrentTime();
	g_MyTrace.Add( 0, FALSE, "%s", time.Format( "%Y/%m/%d %H:%M:%S" ) );
	g_MyTrace.AddLine( '\0' );

	ShowWindow(hWnd, nCmdShow);
	UpdateWindow(hWnd);

	return TRUE;
}

void ExitInstance( void )
{
    // Suppress notifications before closing endpoints; keep immutable jobs
    // eligible for the normal durable save drain.
    {
        CMclAutoLock deliveryLock(g_DbManager.m_csSaveDelivery);
        g_DbManager.m_saveDelivery.StopAccepting();
    }
	g_dpLoginSrvr.DeleteDPObject();
	g_DPDBSrvr.DeleteDPObject();
	g_dpAccountClient.DeleteDPObject();
	g_dpCoreSrvr.DeleteDPObject();

	g_DbManager.Clear();

#ifdef __NEWGUILD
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
				case ID_MENUITEM_ACCOUNT_CREATE:
					{
						/*
						CHAR lpString[8];
						DWORD adwEquipment[MAX_HUMAN_PARTS];
						memset( adwEquipment, 0xff, sizeof(DWORD) * MAX_HUMAN_PARTS );

						int i = 0;
for( i = 0; i < 1000; i++ )
						{
							// CREATEACCOUNT,
							{
								//itoa( i, lpString, 0x0a );
								sprintf( lpString, "%04d", i );

								CAr ar;
								ar.WriteString( lpString );
								ar.WriteString( lpString );
								int nBufSize;
								CHAR* lpBuf	= (CHAR*)ar.GetBuffer( &nBufSize );

								LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus		= g_DbManager.m_pDbIOData->Alloc();
								memset( lpDbOverlappedPlus, 0, sizeof(DB_OVERLAPPED_PLUS) );
								memcpy( lpDbOverlappedPlus->lpBuf, lpBuf, nBufSize );
								lpDbOverlappedPlus->uBufSize	= (u_long)nBufSize;
								lpDbOverlappedPlus->dpid	= DPID_UNKNOWN;
								lpDbOverlappedPlus->nQueryMode	= CREATEACCOUNT;
								PostQueuedCompletionStatus( g_DbManager.m_hDbCompletionPort, 1, NULL, &lpDbOverlappedPlus->Overlapped );
							}
						}
						for( i = 0; i < 1000; i++ )
						{
							// CREATEPLAYER,
							{
								//itoa( i, lpString, 0x0a );
								sprintf( lpString, "%04d", i );

								CAr ar;

								ar.WriteString( lpString );
								ar << (BYTE)0;
								ar.WriteString( lpString );
								ar.Write( adwEquipment, sizeof(DWORD) * MAX_HUMAN_PARTS );
								ar << (BYTE)205 << (BYTE)0 << (BYTE)0 << (BYTE)0 << (BYTE)0 << (BYTE)1 << (BYTE)0;
								int nBufSize;
								CHAR* lpBuf	= (CHAR*)ar.GetBuffer( &nBufSize );

								LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus = g_DbManager.m_pDbIOData->Alloc();
								memcpy( lpDbOverlappedPlus->lpBuf, lpBuf, nBufSize );
								lpDbOverlappedPlus->uBufSize	= (u_long)nBufSize;
								lpDbOverlappedPlus->dpid = DPID_UNKNOWN;
								lpDbOverlappedPlus->nQueryMode = CREATEPLAYER;
								PostQueuedCompletionStatus( g_DbManager.m_hDbCompletionPort, 1, NULL, &lpDbOverlappedPlus->Overlapped );
							}
						}
						*/
						break;
					}
				case IDM_TEST:
					{
						CAr ar;
						int nNum = 100;
						ar << nNum;
						int nBufSize;
						LPBYTE lpBuf	= ar.GetBuffer( &nBufSize ); 
						g_DPDBSrvr.OnSaveConcurrentUserNumber( ar, DPID_UNKNOWN, DPID_UNKNOWN, DPID_UNKNOWN, lpBuf, nBufSize );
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
#ifdef __MEM_RELEASE1209
					case TID_MEM_RELEASE:
						g_DbManager.MemRelease();
						break;
#endif	// __MEM_RELEASE1209
#ifdef __S0114_RELOADPRO
					case TID_RELOAD_PROJECT:
						g_dpAccountClient.ReloadProject();
						break;
#endif // __S0114_RELOADPRO
					default:
						break;
				}
				break;
			}
		case WM_PAINT:
			hdc = BeginPaint(hWnd, &ps);
			g_MyTrace.Paint( hdc );
			EndPaint(hWnd, &ps);
			break;
		case WM_DESTROY:
#ifdef __MEM_RELEASE1209
			KillTimer( hWnd, TID_MEM_RELEASE );
#endif // __MEM_RELEASE1209
#ifdef __S0114_RELOADPRO
			KillTimer( hWnd, TID_RELOAD_PROJECT );
#endif // __S0114_RELOADPRO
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
			if( s.Token == "ResourceFolder" )
			{
				s.GetToken();
				if( !SetCurrentDirectory( s.Token ) )
				{
					g_MyTrace.Add( CMyTrace::Key( "status" ), FALSE, "Folder not found, %s", s.Token );
					return FALSE;
				}
			}
			else if( s.Token == "Sys" )
			{
				g_appInfo.dwSys		= s.GetNumber();
			}
			else if( s.Token ==  "dwId" )
			{
				g_appInfo.dwId		= s.GetNumber();
			}
			else if( s.Token == "Account" )
			{
				s.GetToken();
				strcpy( lpConnection, s.Token );
			}
#ifdef __J0413
			else if( s.Token == "DSN_NAME_CHARACTER" )
			{
				s.GetToken();
				strcpy( DSN_NAME_CHARACTER01, s.Token );
			}
			else if( s.Token == "DB_ADMIN_ID_CHARACTER" )
			{
				s.GetToken();
				strcpy( DB_ADMIN_ID_CHARACTER01, s.Token );
			}
			else if( s.Token == "DB_PWD_CHARACTER" )
			{
				s.GetToken();
				strcpy( DB_ADMIN_PASS_CHARACTER01, s.Token );
			}
#endif	// __J0413
#ifdef __J0427
			else if( s.Token == "DSN_NAME_LOG" )
			{
				s.GetToken();
				strcpy( DSN_NAME_LOG, s.Token );
			}
			else if( s.Token == "DB_ADMIN_ID_LOG" )
			{
				s.GetToken();
				strcpy( DB_ADMIN_ID_LOG, s.Token );
			}
			else if( s.Token == "DB_PWD_LOG" )
			{
				s.GetToken();
				strcpy( DB_ADMIN_PASS_LOG, s.Token );
			}
#endif	// __J0427
#ifdef __S1108_BACK_END_SYSTEM
			else if( s.Token == "DSN_NAME_BACKSYSTEM" )
			{
				s.GetToken();
				strcpy( DSN_NAME_BACKSYSTEM, s.Token );
			}
			else if( s.Token == "DB_ADMIN_ID_BACKSYSTEM" )
			{
				s.GetToken();
				strcpy( DB_ADMIN_ID_BACKSYSTEM, s.Token );
			}
			else if( s.Token == "DB_PWD_BACKSYSTEM" )
			{
				s.GetToken();
				strcpy( DB_ADMIN_PASS_BACKSYSTEM, s.Token );
			}
			else if( s.Token == "BACKENDSYSTEM" )
			{
				prj.m_bBackEndSystem = TRUE;
			}
#endif // __S1108_BACK_END_SYSTEM
#ifdef __Y0329
			else if( s.Token == "LANG" )
			{
				prj.m_nLanguage	= s.GetNumber();
			}
#endif	// __Y0329
			else if( s.Token == "" )
			{
			}

			s.GetToken();
		}


		if( !prj.OpenProject( "masquerade.prj" ) ) {
			g_MyTrace.Add( CMyTrace::Key( "status" ), FALSE, "Fail to open project" );
			return FALSE;
		}
		else {
			g_MyTrace.Add( CMyTrace::Key( "status" ), FALSE, "Ready" );
			return TRUE;
		}
	}

	g_MyTrace.Add( CMyTrace::Key( "status" ), FALSE, "Fail to open file, %s", lpszFileName );
	return FALSE;
};
