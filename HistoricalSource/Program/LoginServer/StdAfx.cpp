// stdafx.cpp : source file that includes just the standard includes
//	LoginServer.pch will be the pre-compiled header
//	stdafx.obj will contain the pre-compiled type information

#include "stdafx.h"

// TODO: reference any additional headers you need in STDAFX.H
// and not in this file
#ifdef __CHINA
 #ifdef _DEBUG
  #pragma comment(lib, "../LIB/EtcL_debug.lib") 
 #else // DEBUG
  #pragma comment(lib, "../LIB/EtcL_release.lib") 
 #endif // not DEBUG
#endif // CHINA

//.,..\..\..\_Network\Net\Include,..\..\..\_Network\Misc\Include,..\..\..\_Network\Mcl\Include,..\..\..\_network,..\..\..\_DirectX,..\..\..\_Common,..\..\..\_unhandledexception,..\..\..\_cryptlib\include

char	g_lpCoreAddr[16];
char	g_lpDBAddr[16];
char    g_szMSG_VER[256] = "20040706";

CTickCount	g_TickCount;
