// stdafx.cpp : source file that includes just the standard includes
//	MergeMaster.pch will be the pre-compiled header
//	stdafx.obj will contain the pre-compiled type information

#include "stdafx.h"

#ifdef __CHINA
 #ifdef _DEBUG
  #pragma comment(lib, "../LIB/ScannerLIBN_debug.lib") 
 #else // DEBUG
  #pragma comment(lib, "../LIB/ScannerLIBN_release.lib") 
 #endif // not DEBUG
#endif // CHINA
FileContainer g_fv;

bool g_bOutsideMerge;
BYTE g_byEncryptionKey;
CString g_strMergeFileName;
CString g_strVersion;
CString g_strArgumentFileName;