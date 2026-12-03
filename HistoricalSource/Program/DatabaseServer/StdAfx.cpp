// stdafx.cpp : source file that includes just the standard includes
//	DatabaseServer.pch will be the pre-compiled header
//	stdafx.obj will contain the pre-compiled type information

#include "stdafx.h"

#ifdef __CHINA
 #ifdef _DEBUG
  #pragma comment(lib, "../LIB/EtcD_debug.lib") 
 #else // DEBUG
  #pragma comment(lib, "../LIB/EtcD_release.lib") 
 #endif // not DEBUG
#endif // CHINA


//.,..\..\..\..\resource,..\..\..\_Network\Net\Include,..\..\..\_Network\Misc\Include,..\..\..\_Network\Mcl\Include,..\..\..\_network,..\..\..\_DirectX,..\..\..\_Common,..\..\..\_database,..\..\..\_messenger,..\..\..\_Interface,..\..\..\_unhandledexception

HWND	hMainWnd;
HINSTANCE hInst;	// current instance

APP_INFO	g_appInfo;

#ifdef __J0413
char	DSN_NAME_CHARACTER01[260];
char	DB_ADMIN_ID_CHARACTER01[260];
char	DB_ADMIN_PASS_CHARACTER01[260]	= DB_ADMIN_PASS_CHARACTER01_DEFAULT;
#endif	// __J0413

#ifdef __J0427
char	DSN_NAME_LOG[260];
char	DB_ADMIN_ID_LOG[260];
char	DB_ADMIN_PASS_LOG[260]	= DB_ADMIN_PASS_LOG_DEFAULT;
#endif	// __J0427

#ifdef __S1108_BACK_END_SYSTEM
char	DSN_NAME_BACKSYSTEM[260];
char	DB_ADMIN_ID_BACKSYSTEM[260];
char	DB_ADMIN_PASS_BACKSYSTEM[260]	= DB_ADMIN_PASS_BACKSYSTEM_DEFAULT;
#endif // __S1108_BACK_END_SYSTEM
// TODO: reference any additional headers you need in STDAFX.H
// and not in this file
