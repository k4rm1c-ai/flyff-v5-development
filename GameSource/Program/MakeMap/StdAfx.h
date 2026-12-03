// stdafx.h : include file for standard system include files,
//  or project specific include files that are used frequently, but
//      are changed infrequently
//

#if !defined(AFX_STDAFX_H__E53F08CB_6318_407E_BAD1_A843E8A797F8__INCLUDED_)
#define AFX_STDAFX_H__E53F08CB_6318_407E_BAD1_A843E8A797F8__INCLUDED_

#define _MULTI_LANGUAGE_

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
#include <mmsystem.h>   

// STL
#pragma warning(disable:4786)
#include <vector>
#include <list>
#include <map>
#include <string>
#include <queue>

using namespace std;

typedef map< DWORD, void* > CMapDWordToPtr;
typedef CMapDWordToPtr::value_type MapDWordToPtrType;
typedef CMapDWordToPtr::iterator MapDWordToPtrItor;
typedef map< string, void* > CMapStrToPtr;
typedef CMapStrToPtr::value_type MapStrToPtrType;
typedef CMapStrToPtr::iterator MapStrToPtrItor;
typedef vector< string > CStrArray;

// DirectX or 3D Core
#include <D3D9.h>
//#define __D3DRM_H__ // 이걸 넣어주면 qedit.h에서 d3drm.h 를 읽지 않는다. 이걸 읽으면 컴파일 오류난다. 이유는 모름.
//#include <qedit.h> 
#include <dxerr9.h>
//#include <dsound.h>
//#include <dshow.h>
#include "dxutil.h"
#include "d3denumeration.h" 
#include "d3dsettings.h"
#include "d3dapp.h" 
//#include "d3dfile.h"
#include "d3dfont.h"
//#include "d3dutil.h"
#include "vutil.h"
#include "xutil.h"
#include "timer.h"
#include "file.h"
#include "scanner.h"
#include "2DRender.h"

#define __NONE_CUSTOM_CURSOR
//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_STDAFX_H__E53F08CB_6318_407E_BAD1_A843E8A797F8__INCLUDED_)
