// stdafx.cpp : source file that includes just the standard includes
//	WorldServer.pch will be the pre-compiled header
//	stdafx.obj will contain the pre-compiled type information

#include "stdafx.h"

// TODO: reference any additional headers you need in STDAFX.H
// and not in this file
#ifdef __CHINA
#ifdef _DEBUG
#pragma comment(lib, "../LIB/3DCoreW_debug.lib") 
//#pragma comment(lib, "../LIB/FileIOW_debug.lib") 
#pragma comment(lib, "../LIB/LandscapeW_debug.lib") 
#pragma comment(lib, "../LIB/ScannerLIBW_debug.lib") 
#pragma comment(lib, "../LIB/ScriptLIBW_debug.lib") 
#pragma comment(lib, "../LIB/WorldW_debug.lib")  
#pragma comment(lib, "../LIB/ObjectW_debug.lib") 
#pragma comment(lib, "../LIB/SfxW_debug.lib") 
#pragma comment(lib, "../LIB/EtcW_debug.lib") 
#else // DEBUG
#pragma comment(lib, "../LIB/3DCoreW_release.lib") 
//#pragma comment(lib, "../LIB/FileIOW_release.lib") 
#pragma comment(lib, "../LIB/LandscapeW_release.lib") 
#pragma comment(lib, "../LIB/ScannerLIBW_release.lib") 
#pragma comment(lib, "../LIB/ScriptLIBW_release.lib") 
#pragma comment(lib, "../LIB/WorldW_release.lib") 
#pragma comment(lib, "../LIB/ObjectW_release.lib") 
#pragma comment(lib, "../LIB/SfxW_release.lib") 
#pragma comment(lib, "../LIB/ExceptionW_release.lib") 
#pragma comment(lib, "../LIB/EtcW_release.lib") 
#endif // not DEBUG
#endif // CHINA


char	g_szDBAddr[16];
CULLINFO      g_cullinfo;
CProject	prj;
CTickCount	g_TickCount;
int	 g_fX3	= 1;

#ifdef __MSVR
u_long	g_uIdofMulti;
#endif	// __MSVR

char	s_sHeartbeat[32];

CGameTimer	g_GameTimer;
CFlyffEvent		g_eLocal;

#ifdef __SM_CODE_0729
ADDSMMODE	g_AddSMMode;
#endif // __SM_CODE_0729

long	s_lWorker	= 0;

ULONG	g_uKey;