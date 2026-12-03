// stdafx.cpp : source file that includes just the standard includes
//	AccountServer.pch will be the pre-compiled header
//	stdafx.obj will contain the pre-compiled type information

#include "stdafx.h"

// TODO: reference any additional headers you need in STDAFX.H
// and not in this file

#ifdef __CHINA
#ifdef _DEBUG
#pragma comment(lib, "../LIB/EtcA_debug.lib") 
#else // DEBUG
#pragma comment(lib, "../LIB/ExceptionA_release.lib") 
#pragma comment(lib, "../LIB/EtcA_release.lib") 
#endif // not DEBUG
#endif // CHINA


char	DSN_NAME_LOG[256];
char	DB_ADMIN_ID_LOG[256];
char	DB_ADMIN_PASS_LOG[256]	= DB_ADMIN_PASS_LOG_DEFAULT;

char	DSN_NAME_LOGIN[256];
char	DB_ADMIN_ID_LOGIN[256];
char	DB_ADMIN_PASS_LOGIN[256]	= DB_ADMIN_PASS_LOGIN_DEFAULT;

char	DSN_NAME_BILLING[256];
char	DB_ADMIN_ID_BILLING[256];

