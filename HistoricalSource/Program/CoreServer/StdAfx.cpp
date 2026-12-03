// stdafx.cpp : source file that includes just the standard includes
//	CoreServer.pch will be the pre-compiled header
//	stdafx.obj will contain the pre-compiled type information

#include "stdafx.h"

// TODO: reference any additional headers you need in STDAFX.H
// and not in this file
#ifdef __CHINA
 #ifdef _DEBUG
  #pragma comment(lib, "../LIB/EtcO_debug.lib") 
 #else // DEBUG
  #pragma comment(lib, "../LIB/EtcO_release.lib") 
 #endif // not DEBUG
#endif // CHINA



CTickCount	g_TickCount;
CGameTimer	g_GameTimer;

#ifdef __DBL_PARTYEXP
BOOL	s_bDblPartyExp	= TRUE;
#endif	// __DBL_PARTYEXP

//.,..\..\..\..\resource,..\..\..\_Network\Net\Include,..\..\..\_Network\Misc\Include,..\..\..\_Network\Mcl\Include,..\..\..\_network,..\..\..\_DirectX,..\..\..\_Common,..\..\..\_Interface,..\..\..\_unhandledexception
