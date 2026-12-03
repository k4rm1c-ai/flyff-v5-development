// stdafx.cpp : source file that includes just the standard includes
//	BetaPatchClient.pch will be the pre-compiled header
//	stdafx.obj will contain the pre-compiled type information

#include "stdafx.h"


#ifdef __CHINA
 #ifdef _DEBUG
  #pragma comment(lib, "../LIB/EtcPC_debug.lib") 
 #else // DEBUG
  #pragma comment(lib, "../LIB/EtcPC_release.lib") 
 #endif // not DEBUG
#endif // CHINA
