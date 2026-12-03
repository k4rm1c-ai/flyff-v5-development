#include "stdafx.h"
#ifdef __USE_NPROTECT

#ifndef __NPROTECT_VER
	#include "NPGameLib.h"
	#pragma comment( lib, "./NPGameLib.lib" )
	CNPGameLib	npgl( "FlyffTest" );
#else	// __NPROTECT_VER
	#if __NPROTECT_VER == 2
		#include "NPGameLib2.h"
		#pragma comment( lib, "./NPGameLib2.lib" )
		CNPGameLib	npgl( "Flyff" );
	#elif __NPROTECT_VER == 3
		#include "NPGameLib3.h"
		#include "timer.h"
		CTimer	s_tmnpgl( SEC( 10 ) );
		#pragma comment( lib, "./NPGameLib3.lib" )
		#if __CURRENT_LANG == LANG_CHI || __CURRENT_LANG == LANG_TWN
			CNPGameLib	npgl( "FlyffTW" );
		#elif __CURRENT_LANG == LANG_THA
			CNPGameLib	npgl( "FlyffTH" );
		#else	// __CURRENT_LANG
			CNPGameLib	npgl( "Flyff" );
		#endif	// __CURRENT_LANG
	#endif	// __NPROTECT_VER
#endif	// __NPROTECT_VER
 
#endif	// __USE_NPROTECT