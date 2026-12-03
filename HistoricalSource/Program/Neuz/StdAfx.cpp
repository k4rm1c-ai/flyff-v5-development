// stdafx.cpp : source file that includes just the standard includes
//	Neuz.pch will be the pre-compiled header
//	stdafx.obj will contain the pre-compiled type information

#include "stdafx.h"  

#include "Ship.h"
// TODO: reference any additional headers you need in STDAFX.H
// and not in this file

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

#ifdef __CHINA
#ifdef _DEBUG
 #pragma comment(lib, "../LIB/3DCoreN_debug.lib") 
 #pragma comment(lib, "../LIB/WndBaseN_debug.lib") 
// #pragma comment(lib, "../LIB/FileION_debug.lib")  
 #pragma comment(lib, "../LIB/LandscapeN_debug.lib") 
 #pragma comment(lib, "../LIB/ScannerLIBN_debug.lib") 
 #pragma comment(lib, "../LIB/ScriptLIBN_debug.lib") 
 #pragma comment(lib, "../LIB/ResManagerLIBN_debug.lib") 
 #pragma comment(lib, "../LIB/WorldN_debug.lib") 
 #pragma comment(lib, "../LIB/Sfx_debug.lib") 
 #pragma comment(lib, "../LIB/ObjectN_debug.lib") 
 #pragma comment(lib, "../LIB/WndContents_debug.lib") 
 #pragma comment(lib, "../LIB/EtcN_debug.lib") 
#else // DEBUG
 #pragma comment(lib, "../LIB/3DCoreN_release.lib") 
 #pragma comment(lib, "../LIB/WndBaseN_release.lib") 
// #pragma comment(lib, "../LIB/FileION_release.lib") 
 #pragma comment(lib, "../LIB/LandscapeN_release.lib") 
 #pragma comment(lib, "../LIB/ScannerLIBN_release.lib") 
 #pragma comment(lib, "../LIB/ScriptLIBN_release.lib") 
 #pragma comment(lib, "../LIB/ResManagerLIBN_release.lib")   
 #pragma comment(lib, "../LIB/WorldN_release.lib") 
 #pragma comment(lib, "../LIB/Sfx_release.lib") 
 #pragma comment(lib, "../LIB/ObjectN_release.lib") 
 #pragma comment(lib, "../LIB/WndContents_release.lib") 
 #pragma comment(lib, "../LIB/ExceptionN_release.lib")  
 #pragma comment(lib, "../LIB/EtcN_release.lib")   
#endif // not DEBUG
#endif // CHINA
//C2DRender     g_2DRender      ;
//CVideoCapture g_videoCapture;
//CTheme        g_Theme         ; // 테마 클레스. 윈도 칼라, 폰트 칼라, 폰트 모양, 스킨 등의 정보를 담고 있다.
//FuSMclass     g_FuSMclass     ;

CProject         prj;
CWorldMng  	     g_WorldMng;
CToolTip         g_toolTip       ;
CULLINFO         g_cullinfo      ;
CHotkey          g_Hotkey        ;
CMover*          g_pPlayer       ;
CShip*			g_pShip			;		// 플레이어가 조종 하는 비공정.
BYTE             g_bKeyTable[256]; // 키 입력 테이블 
BYTE             g_bKeyTable2[256]; // 키 입력 테이블( 키 엣지 검사 )
CModelObject*    g_pBipedMesh    ;
CD3DApplication* g_pD3dApp       ; 
DWORD            g_nRenderedLandTries;
//CMusicMng        g_MusicMng;
CGameTimer       g_GameTimer;

CTickCount	g_TickCount;
DWORD		g_tmEscape = 0;
DWORD		g_tmMaxEscape = 0;

#ifdef __J
CTime	g_timeRecvd	= CTime::GetCurrentTime();
long	g_lBytesRecvd	= 0;
CTime	g_timeProcessed	= CTime::GetCurrentTime();
long	g_lBytesProcessed	= 0;
#endif	// __J

CFlyffEvent		g_eLocal;
#ifdef __SM_CODE_0729
ADDSMMODE	g_AddSMMode;
#endif // __SM_CODE_0729

CNeuzApp         g_Neuz          ; // 맨 마지막에