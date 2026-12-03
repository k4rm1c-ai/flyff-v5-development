// stdafx.cpp : source file that includes just the standard includes
//	Certifiier.pch will be the pre-compiled header
//	stdafx.obj will contain the pre-compiled type information

#include "stdafx.h"

#ifdef __CHINA
 #ifdef _DEBUG
  #pragma comment(lib, "../LIB/EtcC_debug.lib") 
 #else // DEBUG
  #pragma comment(lib, "../LIB/EtcC_release.lib") 
 #endif // not DEBUG
#endif // CHINA

//.,..\..\..\_network,..\..\..\_Network\Net\Include,..\..\..\_Network\Misc\Include,..\..\..\_Network\Mcl\Include,..\..\..\_DirectX,..\..\..\_Common,..\..\..\_database,..\..\..\_unhandledexception,..\..\..\_cryptlib\include
// TODO: reference any additional headers you need in STDAFX.H
// and not in this file
BOOL	g_fInternal	= TRUE;

// Login DB credentials: defaults from compile.h, overridden by Certifier.ini (see Script() in certifier.cpp)
char	DSN_NAME_LOGIN[256]		= DSN_NAME_LOGIN_DEFAULT;
char	DB_ADMIN_ID_LOGIN[256]	= DB_ADMIN_ID_LOGIN_DEFAULT;
char	DB_ADMIN_PASS_LOGIN[256]	= DB_ADMIN_PASS_LOGIN_DEFAULT;
