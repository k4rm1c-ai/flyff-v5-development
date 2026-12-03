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
#pragma warning(disable:4786)
#pragma warning(disable:4101)		// unreferenced local variable

#pragma once   // Include this header file once per compilation unit

#define	_WIN32_WINNT	0x0A00
#define	WINVER		0x0A00

#define __WORLDSERVER

#include <afxwin.h>
#include <AFXTEMPL.H>
#include <process.h>
#include <vector>
#include <string>
#include <map>
#include <queue>
using namespace std;

typedef CMap<DWORD, DWORD, void *, void *> CMapDWordToPtr;
typedef map< string, void* > CMapStrToPtr;
typedef CMapStrToPtr::value_type MapStrToPtrType;
typedef CMapStrToPtr::iterator MapStrToPtrItor;



#include "Compile.h"

#if defined(__THAILAND__)
#	include "VersionCommon_Thai.h"
#elif defined(__JAPAN__)
#include "VersionCommon_Jpn.h"
//#	include "VersionCommon.h"
#elif defined(__TAIWAN__)
#include "VersionCommon_Twn.h"
//#	include "VersionCommon.h"
#else
#	include "VersionCommon.h"
#endif

#include "DefineCommon.h"
 
#include "CmnHdr.h"
#include "chassert.h"

#include "Authorization.h"
#include "File.h"

#include <d3d9.h>
#include <dxerr9.h>
#include <dshow.h>
#include <strmif.h>
#include <control.h>
#include <d3dx9math.h>

#include "d3dfile.h"
#include "d3dfont.h"
#include "d3dutil.h"
#include "dxutil.h"
//#include "d3denumeration.h"
//#include "d3dsettings.h"
#include "vutil.h"
#include "dsutil.h"

#include "debug.h"

// Resource
#include "Define.h"
//#include "DefineNeuz.h"
#include "DefineAttribute.h"
#include "DefineItemKind.h"
//#include "DefineObj.h" 
#include "DefineJob.h"
//#include "DefineSkill.h"
#include "DefineWorld.h"
//#include "DefineText.h"
//#include "DefineItem.h"

#include "Data.h"
#include "Timer.h"
//#include "2DRender.h"
#include "patch.h"
#include "Path.h"
#include "Scanner.h"
#include "ScriptDialog.h"
#include "Script.h"
#include "Project.h"
#include "landscape.h"
#include "XUtil.h"
#include "XUtil3d.h"

// Model
#include "Model.h"
#include "Billboard.h"
#include "Material.h"
#include "Bone.h"
#include "Object3d.h"
#include "ModelObject.h"
#include "ModelGlobal.h"
#include "ModelMng.h"

// object
#include "Obj.h"
#include "Ctrl.h"
#include "Item.h"
#include "sfxbase.h"
#include "Sfx.h"
#include "Mover.h"  
#include "Region.h"
//#include "Ship.h"
#include "Weather.h"
//#include "Light.h"
#include "World.h"

//#include "ExceptionHandler.h"

// ai
#include "..\_AIInterface\AIInterface.h"
#include "..\_AIInterface\AIMonster.h"
#include "..\_AIInterface\AIHuman.h"
#include "..\_AIInterface\Action.h"
#include "..\_AIInterface\ActionMover.h"

#include "CreateObj.h"

struct CULLINFO
{
    D3DXVECTOR3 vecFrustum[8];    // corners of the view frustum
    D3DXPLANE planeFrustum[6];    // planes of the view frustum
};
extern CULLINFO       g_cullinfo;

extern	CProject	prj;

#include "tickcount.h"
extern	CTickCount	g_TickCount;

#ifndef __VCONSTANT
extern	int g_fX3;
#endif

#ifdef __MSVR
extern	u_long	g_uIdofMulti;
#endif	// __MSVR

extern	CGameTimer	g_GameTimer;

#include "flyffevent.h"
extern	CFlyffEvent		g_eLocal;

#ifdef __SM_CODE_0729
extern ADDSMMODE	g_AddSMMode;
#endif // __SM_CODE_0729

extern	ULONG	g_uKey;

extern	long	s_lWorker;

#include "buyinginfo.h"

// Local Header Files

// TODO: reference additional headers your program requires here

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_STDAFX_H__A9DB83DB_A9FD_11D0_BFD1_444553540000__INCLUDED_)
