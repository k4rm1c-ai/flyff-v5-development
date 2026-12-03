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
#define _WIN32_WINNT 0x0A00
   
// Windows or Standard        
#include <afxwin.h>      
#include <AFXTEMPL.H>        // MFC Automation classes  
#include <winuser.h>    
#include <basetsd.h>  
#include <memory.h>  
#include <mmsystem.h>   
#include <string.h>   
#include <stdio.h>  
#include <tchar.h>  
#include <time.h> 
#include <stdlib.h>

typedef CMap<DWORD, DWORD, void *, void *> CMapDWordToPtr;  

// STL 
#pragma warning(disable:4786)
#include <vector>
#include <list>
#include <map>
#include <string> 
#include <queue>

using namespace std;

typedef map< string, void* > CMapStrToPtr;
typedef CMapStrToPtr::value_type MapStrToPtrType;
typedef CMapStrToPtr::iterator MapStrToPtrItor;


  
// Version header ; 버전 관리를 의한 정의들. 각자 작업한다.
#define		__CLIENT

#include "NeuzVersion.h" 

// exception handler관련 
#define		ADDR_ACCUMULATOR	"211.33.142.133"		
#if	!defined(_DEBUG) 
	#define		__TRANSFER_ERROR_TEXT
#endif
     
#if		defined(__THAILAND__)

#	include "VersionCommon_Thai.h"

#elif	defined(__JAPAN__)

#	include "VersionCommon_Jpn.h"
//#	include "VersionCommon.h"

#elif	defined(__TAIWAN__)

#	include "VersionCommon_Twn.h"
//# include "VersionCommon.h"

#else

#	include "VersionCommon.h"

#endif

#include "DefineCommon.h"
#include "Resource.h"    


/*
// MFC
#define _MSC_VER 1200
#define __AFX_H__
#include "MFC.H"
#include "Str.h"
#include "Map.h"
#include "Array.h"
#include "FILE.H"
*/
// DirectX or 3D Core
#include <D3D9.h>
//#define __D3DRM_H__ // 이걸 넣어주면 qedit.h에서 d3drm.h 를 읽지 않는다. 이걸 읽으면 컴파일 오류난다. 이유는 모름.
//#include <qedit.h> 
#include <dxerr9.h>
#include <dsound.h>
#include <dshow.h>
#include "dxutil.h"
#include "d3denumeration.h" 
#include "d3dsettings.h"
#include "d3dapp.h" 
#include "vutil.h"
#include "d3dfont.h"
#include "d3dutil.h"
#include "DSUtil.h"

// Network
#include "CmnHdr.h"
#include "File.h"
#include "chassert.h"

// Resource
#include "misc.h"
#include "define.h"
//#include "defineNeuz.h"
#include "defineAttribute.h"
#include "defineItemKind.h"
//#include "defineQuest.h"		// 빌드타임을 줄이기위해 이것들은 stdafx.h에다 넣지 마시오.
//#include "defineText.h"
//#include "defineObj.h"		
//#include "defineItem.h"
//#include "defineSkill.h"
#include "defineJob.h"
#include "defineWorld.h"
//#include "defineSound.h"

#include "WndStyle.h"

// MultiMedia
#include <atlbase.h> 
//#include <strmif.h>
//#include <streams.h>
//#include "VideoCapture.h"
//#include "..\_Multimedia\MP3\Music.h"
//#include "..\_Multimedia\WaveStream\sound.h"

// Common
#include "Data.h"
#include "Timer.h"
#include "Scanner.h"
#include "ScriptDialog.h"
#include "Script.h"
#include "2DRender.h"
#include "SkyBox.h"
#include "patch.h"
#include "Project.h"
#include "path.h"
#include "landscape.h"
//nclude "Field.h"
//#include "xUtil.h"
#include "xUtil3D.h"
#include "Graphic3D.h"
#include "Debug.h"
#include "Hotkey.h"
#include "Music.h"
#include "HwOption.h"
#include "Messenger.h"

#include "yUtil.h"

// Model
#include "Model.h"
#include "Billboard.h"
#include "Material.h"
#include "Bone.h"
#include "Object3D.h"
#include "ModelObject.h"
//#include "ModelGlobal.h"
#include "ModelMng.h"



// object
#include "Obj.h"
#include "Ctrl.h"
#include "Item.h"
#include "sfxbase.h"
//#include "Sfx.h"
#include "Mover.h"   
#include "Region.h"
//#include "Ship.h"
#include "Weather.h"
#include "Camera.h"
#include "Light.h"
#include "World.h"
#include "WorldMng.h"

// AI
/*
#include "..\_AIInterface\FuSMclass.h"
#include "..\_AIInterface\FuSMstate.h"
#include "..\_AIInterface\FSMclass.h"
#include "..\_AIInterface\FSMstate.h"
*/
#include "..\_AIInterface\AIInterface.h"
//#include "..\_AIInterface\AIMonster.h"
#include "..\_AIInterface\AIHuman.h"
//#include "..\_AIInterface\Action.h"
//#include "..\_AIInterface\ActionMover.h"

#include "CreateObj.h"
#include "authorization.h"

// Interface

#include "EditString.h"      // CString을 확장한 CEditString
#include "ToolTip.h"         // 툴팁 
//#include "ResData.h"           // 윈도 고유 ID 모음 
#include "ITheme.h"          // 인터페이스의 색상, 스킨, 폰트 따위의 정의 클레스 
#include "WndBase.h"         // 윈도의 기본 클래스, 기타 각종 콘트롤 (버튼, 스크롤바 등등) 
#include "WndControl.h"      // 윈도 각종 콘트롤 (버튼, 스크롤바 등등)
#include "wndEditCtrl.h"     // 에디트 콘트롤, IME, 문자 입력
#include "WndItemCtrl.h"     // 윈도 각종 콘트롤 (버튼, 스크롤바 등등)
#include "WndSkillCtrl.h"     // 윈도 각종 콘트롤 (버튼, 스크롤바 등등)
#include "WndTradeCtrl.h"     // 윈도 각종 콘트롤 (버튼, 스크롤바 등등)
#include "WndNeuz.h"         // Neuz 형태의 윈도 출력 기본 클래스 
#include "WndMessageBox.h"   // 매시지 박스, 경고, 종료 등등 
#ifdef	__YGUIDESYSTEM0923   // 자동 도움말
#include "WndGuideSystem.h"
#endif //__YGUIDESYSTEM0923

#ifdef __11_MONTH_JOB_PRO
#include "WndReSkillPoint.h"
#endif //__11_MONTH_JOB_PRO


#include "WndTitle.h"        // Title의 윈도 클래스 (Login, Character List 등등)
#include "WndTaskBar.h"      // 태스크 바 클래스 관련, 매뉴 등등 
#include "WndField.h"        // Field의 윈도 클래스 (상태, 인벤토리 등등)
#include "WndCommunication.h"// Field의 윈도 클래스 (상태, 인벤토리 등등)
#include "WndOption.h"       // Option 관련 
#include "WndOptionGame.h"	 // 게임 옵션
#include "WndDialog.h"       // 대화  
#include "WndShop.h"         // 상점 
//#include "WndBank.h"		 // 은행 / 창고

//#include "WndRepairItem.h"	 // 수리창
#include "WndMessengerSearch.h" // 메신저 검색창
#include "WndManager.h"      // 윈도 매니저 
//#include "WndDebugInfo.h"    // 디버그 창 
//#include "WndAdmin.h"        // 운영자 매뉴 
#include "WndWorld.h"        // 월드 윈도 
//#include "WndHelp.h"         // 핼프 윈도 
//#include "WndHelp.h"         // 핼프 윈도 

#ifdef __NEWGUILD
#include "WndGuild.h"			// 길드 윈도
#include "WndRankGuild.h"		// 길드 랭킹
#include "WndRankInfo.h"
#include "WndRankWar.h"
#include "WndGuildVote.h"         // 길드투표 윈도
#endif

#ifdef __UPGRADEBASE
#include "WndUpgradeBase.h"         // 재련윈도
#endif

#ifdef __YCLOTH
#include "cloth.h"
#endif


#include "DialogMsg.h"

// Application
#include "Neuz.h"
/*
#ifdef	__WORLDSERVER
#define	PLAYSND(A,B)	/##/
#else
#define	PLAYSND(A,B)	g_Sound.Play(A,B)
#endif
*/

// Extern
//extern C2DRender     g_2DRender    ; // 2D 출력을 위한 클래스, T&L을 거치지 않는 2차원 평면 폴리곤 
//extern CVideoCapture g_videoCapture; // 비디오 캡춰 클래스 
//extern CMusic        g_Music       ; // 사운드 이펙트 출력 클래스 
//extern CTheme        g_Theme       ; // 테마 클레스. 윈도 칼라, 폰트 칼라, 폰트 모양, 스킨 등의 정보를 담고 있다.
//extern CWaveStream	 g_WaveStream  ;
extern BYTE             g_bKeyTable[256]; // 키 입력 테이블 
extern BYTE             g_bKeyTable2[256]; // 키 입력 테이블 (키 에지검사용)
extern CNeuzApp         g_Neuz        ; // 어플리케이션 클래스, DX3D 프레임 워크 
extern CToolTip         g_toolTip     ; // 툴팁 출력 
//extern CTheme           g_pTheme      ; // 테마 클레스. 윈도 칼라, 폰트 칼라, 폰트 모양, 스킨 등의 정보를 담고 있다.
extern CMover*          g_pPlayer     ; // 플레이어 객체 
//extern CShip*			g_pShip		;   // 플레이어가 조종하는 비공정.
extern CHotkey          g_Hotkey      ; // 단축키 클레스 
extern CWorldMng	    g_WorldMng    ;
extern CProject         prj;
extern CModelObject*    g_pBipedMesh;
extern CD3DApplication* g_pD3dApp;
extern DWORD            g_nRenderedLandTries;
extern CGameTimer       g_GameTimer;
extern const JOB              g_job[ MAX_JOB ];
extern DWORD		g_tmEscape;
extern DWORD		g_tmMaxEscape;

struct CULLINFO
{
    D3DXVECTOR3 vecFrustum[8];    // corners of the view frustum
    D3DXPLANE planeFrustum[6];    // planes of the view frustum
};
extern CULLINFO       g_cullinfo;

// override define 
#ifdef __CLIENT
#define D3DDEVICE   g_Neuz.m_pd3dDevice
#define DLGMESSAGE( pMover, szText, dwColor ) g_DialogMsg.AddMessage( pMover, szText, dwColor )
	#ifdef _DEBUG
	#define DLGMESSAGE_DBG( pMover, szText, dwColor ) g_DialogMsg.AddMessage( pMover, szText, dwColor )
	#else
	#define DLGMESSAGE_DBG( pMover, szText, dwColor ) /**/
	#endif
#else
#define D3DDEVICE   NULL
#define DLGMESSAGE( pMover, szText, dwColor ) /**/
#define DLGMESSAGE_DBG( pMover, szText, dwColor ) /**/
#endif

#include "tickcount.h"
extern	CTickCount	g_TickCount;

#ifdef __J
extern	CTime	g_timeRecvd;
extern	long	g_lBytesRecvd;
extern	CTime	g_timeProcessed;
extern	long	g_lBytesProcessed;
#endif	// __J

#include "flyffevent.h"
extern CFlyffEvent		g_eLocal; 

#ifdef __SM_CODE_0729
extern ADDSMMODE	g_AddSMMode;
#endif // __SM_CODE_0729




////////////////////////////////////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// End Extern 
////////////////////////////////////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////////////////////////////

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_STDAFX_H__A9DB83DB_A9FD_11D0_BFD1_444553540000__INCLUDED_)
