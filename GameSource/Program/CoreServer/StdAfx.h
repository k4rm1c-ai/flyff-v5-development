// stdafx.h : include file for standard system include files,
//  or project specific include files that are used frequently, but
//      are changed infrequently
//

#if !defined(AFX_STDAFX_H__A9DB83DB_A9FD_11D0_BFD1_444553540000__INCLUDED_)
#define AFX_STDAFX_H__A9DB83DB_A9FD_11D0_BFD1_444553540000__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#define WIN32_LEAN_AND_MEAN		// Exclude rarely-used stuff from Windows headers

#define	_WIN32_WINNT	0x0A00
#define	WINVER		0x0A00

#define __CORESERVER

#include <afxwin.h>
#include <mmsystem.h>
#include <d3dx9math.h>

#pragma warning(disable:4786)
#include <map>
#include <list>
#include <vector>
#include <string>
using	namespace	std;

#include "Compile.h"

#if defined(__THAILAND__)
#	include "VersionCommon_Thai.h"
#elif defined(__JAPAN__)
#include "VersionCommon_Jpn.h"
//#	include "VersionCommon.h"
#elif defined (__TAIWAN__)
#include "VersionCommon_Twn.h"
//#	include "VersionCommon.h"
#else
#	include "VersionCommon.h"
#endif

#include "DefineCommon.h"
#include "CmnHdr.h"
#include "chassert.h"
#include "DXUtil.h"
#include "Data.h"
#include "file.h"
#include "vutil.h"
#include "Scanner.h"
#include "projectcmn.h"
#include "Timer.h"
#include "d3dfont.h"
#include "DefineJob.h"
#include "DefineNeuz.h"
#include "DefineObj.h"
#include "authorization.h"
#include "debug.h"
#include "xutil.h"
//#include "exceptionhandler.h"
#include "tickcount.h"
#include "buyinginfo.h"

extern	CTickCount	g_TickCount;
extern	CGameTimer	g_GameTimer;

#ifdef __DBL_PARTYEXP
extern	BOOL	s_bDblPartyExp;
#endif	// __DBL_PARTYEXP

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_STDAFX_H__A9DB83DB_A9FD_11D0_BFD1_444553540000__INCLUDED_)
