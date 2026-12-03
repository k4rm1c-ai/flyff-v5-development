// stdafx.h : include file for standard system include files,
//  or project specific include files that are used frequently, but
//      are changed infrequently
//

#if !defined(AFX_STDAFX_H__FA95F39F_A7C1_48C0_AF66_C438F9D2B6A6__INCLUDED_)
#define AFX_STDAFX_H__FA95F39F_A7C1_48C0_AF66_C438F9D2B6A6__INCLUDED_

#define _WIN32_WINNT 0x0A00

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#define VC_EXTRALEAN		// Exclude rarely-used stuff from Windows headers

#include <afxwin.h>         // MFC core and standard components
#include <afxext.h>         // MFC extensions
#include <afxdisp.h>        // MFC Automation classes
#include <afxdtctl.h>		// MFC support for Internet Explorer 4 Common Controls
#ifndef _AFX_NO_AFXCMN_SUPPORT
#include <afxcmn.h>			// MFC support for Windows Common Controls
#endif // _AFX_NO_AFXCMN_SUPPORT

#define __RESOURCE_TOOL
#include "..\_Common\scanner.h"
#include "..\_Common\File.h"
#include <Vector>
#include <string>
#include "..\_common\debug.h"

using namespace std;

typedef struct tagFILE_INFO
{
	CString FilePath;
	int FileSize;
}FILE_INFO;

typedef vector<FILE_INFO> FileContainer;
typedef vector<FILE_INFO>::iterator FileContainerIterator;

extern FileContainer g_fv;

extern bool g_bOutsideMerge;
extern bool g_bEncryption;
extern CString g_strMergeFileName;
extern CString g_strVersion;

#define RESOURCE_VERSION "\"V0.01\""

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_STDAFX_H__FA95F39F_A7C1_48C0_AF66_C438F9D2B6A6__INCLUDED_)
