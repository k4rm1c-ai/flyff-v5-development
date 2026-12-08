// Neuz.cpp : Defines the entry point for the application. 
//
#include "stdafx.h"
#include "MoonVisualRestoreV1.h"
#include "WeatherAudioV1.h"
extern CEnvironment g_Environment;
#include "../../Modernization/DirectX12/neuz/Render2DBridge.h"   // DirectX 12 UI preview (-renderer=d3d12)
#include "AppDefine.h"
#include "Material.h" 
#include "DialogMsg.h"
#include "party.h"
//#include "..\_Multimedia\WriteAVI.h"
#include "../_Common/ModelObject.h" 
#include "../_Common/HwOption.h"
#include "../_UnhandledException/ExceptionHandler.h"
#include "../_Common/ParticleMng.h"
//#include "../_Common/Shader.h"
//#define __ONLINE
#include "TailEffectMng.h"
#include "Sfx.h"
#include "../_AIInterface/AIClockWorks.h"
#include "../_AIInterface/AIMonster.h"
#include "definetext.h"

#include "DPClient.h"
#include "DPLoginClient.h"
#include "dpcertified.h"
#ifdef __J0710
#include "sntp.h"
#endif	// __J0710
#ifdef __NEWGUILD
#include "guild.h"
extern	CGuildMng	g_GuildMng;
#ifdef __GUILDWAR
#include "guildwar.h"
extern	CGuildWarMng	g_GuildWarMng;
#endif	// __GUILDWAR
#endif	// __NEWGUILD

#include "resource.h"

#ifdef __S0920_CHATTING
#include "Chatting.h"
#endif // __S0920_CHATTING

#ifdef __USE_NPROTECT
	#ifndef __NPROTECT_VER
		#include "NPGameLib.h"
	#else	// __NPROTECT_VER
		#if __NPROTECT_VER == 2
			#include "NPGameLib2.h"
		#elif __NPROTECT_VER == 3
			#include "NPGameLib3.h"
		#endif	// __NPROTECT_VER
	#endif	// __NPROTECT_VER
extern	CNPGameLib	npgl;
#endif	// __USE_NPROTECT
#ifdef __CSAUTH2
//#include "..\_network\ggsrv.h"
#endif	// __CSAUTH2

//#ifdef __CHARGEDITEM0728
#if defined(__CHARGEDITEM0728) || defined(__WEB_GM_HELP1201)
#include "webbox.h"
#endif	// __CHARGEDITEM0728
 
extern	CDPClient	g_DPlay;	 
extern	CDPLoginClient	g_dpLoginClient;
extern	CDPCertified	g_dpCertified;

extern CSfxTexture      g_SfxTex;
extern CSfxMng          g_SfxMng;
extern CSfxObjMng       g_SfxObjMng;
extern CSfxMeshMng      g_SfxMeshMng;

/*
#ifdef __DUNGEON_1118
#include "yUtil.h"
extern CFLASH g_Flash;
#endif //__DUNGEON_1118
*/


#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif  

#ifdef __USE_NPROTECT
bool CALLBACK NPGameMonCallback( DWORD dwMsg, DWORD dwArg );
#endif	// __USE_NPROTECT

enum 
{
	NOTIFY_STATUS_NONE,
	NOTIFY_STATUS_45MIN,
	NOTIFY_STATUS_50MIN,
	NOTIFY_STATUS_55MIN,
	NOTIFY_STATUS_56MIN,
	NOTIFY_STATUS_57MIN,
	NOTIFY_STATUS_58MIN,
	NOTIFY_STATUS_59MIN,
};

CResFile g_file;
CString	g_strErrorMsg;

class CScreenEffect
{
	int m_nFrame;
	FLOAT m_fFrame;
public:

	CScreenEffect();
	~CScreenEffect();
	void Render( C2DRender* p2DRender );
	void Process();

	int nCount;

};
CScreenEffect g_ScreenEffect;
CScreenEffect::CScreenEffect()
{
	m_nFrame = 0;
	m_fFrame = .0f;
	nCount = 64;
}
CScreenEffect::~CScreenEffect()
{
}

void CScreenEffect::Process()
{
	if( m_fFrame < 3.13000 )
		m_fFrame += 0.03f;
	else
		m_fFrame = -1;
/*
	m_nFrame += nCount;
	nCount /= 2;
	if( m_nFrame > 512 )
		m_nFrame = 0;
		0, 0 +
		    0.5
		3.14 0 -
		        -0.5
		6.28 0 + 
		*/
}
void CScreenEffect::Render( C2DRender* p2DRender )
{
	TRACE( "%f %f\n",sin( m_fFrame ), m_fFrame );
	if( m_fFrame >= 0 )
		p2DRender->RenderFillRect( CRect( 0, 0, 1024, 768 ), D3DCOLOR_ARGB( (int)(sin( m_fFrame ) * 256), 255, 255, 255 ) );
	//if( m_nFrame < 255 )
	//	p2DRender->RenderFillRect( CRect( 0, 0, 1024, 768 ), D3DCOLOR_ARGB( m_nFrame, 255, 255, 255 ) );
	//else
	//	p2DRender->RenderFillRect( CRect( 0, 0, 1024, 768 ), D3DCOLOR_ARGB( 255 - ( m_nFrame - 255 ), 255, 255, 255 ) );
	

	return;
	/*
	// 수면 막 처리 (카메라가 물 밑으로 들어가면 화면 전면에 물텍스춰를 그려 물속에 들어간 것 처럼 보이게 하기)
	D3DXMATRIX matWorld;
	D3DXMATRIX mat, matView;
	pd3dDevice->GetTransform( D3DTS_VIEW, &matView );
	D3DXMatrixIdentity( &matWorld );
	pd3dDevice->SetTransform( D3DTS_WORLD, &matWorld );
	
	//if( m_pCamera ) 
	{
	//	LPWATERHEIGHT lpWaterHeight = GetWaterHeight( m_pCamera->m_vPos.x, m_pCamera->m_vPos.z );
	//	if( lpWaterHeight && m_pCamera->m_vPos.y < lpWaterHeight->byWaterHeight && lpWaterHeight->byWaterTexture == WTYPE_WATER )
		{
			D3DXMatrixLookAtLH( &mat, &D3DXVECTOR3(0.0f,0.0f,-1.0f), &D3DXVECTOR3(0.0f,0.0f,1.0f), &D3DXVECTOR3(0.0f,1.0f,0.0f) );
			pd3dDevice->SetTransform( D3DTS_VIEW, &mat );
			pd3dDevice->SetTextureStageState( 0, D3DTSS_COLOROP, D3DTOP_SELECTARG1 );
			pd3dDevice->SetTextureStageState( 0, D3DTSS_COLORARG1, D3DTA_TEXTURE );
			pd3dDevice->SetTextureStageState( 0, D3DTSS_COLORARG2, D3DTA_TFACTOR );
			pd3dDevice->SetTextureStageState( 0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1 );
			pd3dDevice->SetTextureStageState( 0, D3DTSS_ALPHAARG1, D3DTA_TFACTOR );
			pd3dDevice->SetTextureStageState( 1, D3DTSS_COLOROP, D3DTOP_DISABLE );
			pd3dDevice->SetTextureStageState( 1, D3DTSS_ALPHAOP, D3DTOP_DISABLE );
			pd3dDevice->SetRenderState( D3DRS_SRCBLEND, D3DBLEND_SRCALPHA );
			pd3dDevice->SetRenderState( D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA );
			//m_pd3dDevice->SetRenderState( D3DRS_ALPHATESTENABLE, FALSE );
			pd3dDevice->SetRenderState( D3DRS_ALPHABLENDENABLE, TRUE );
			pd3dDevice->SetRenderState( D3DRS_ZWRITEENABLE, FALSE );
			pd3dDevice->SetRenderState( D3DRS_ZENABLE, FALSE );
			pd3dDevice->SetRenderState( D3DRS_CULLMODE, D3DCULL_NONE );
			pd3dDevice->SetRenderState( D3DRS_TEXTUREFACTOR, D3DCOLOR_ARGB( m_nFrame, 255, 255, 255 ) );
			pd3dDevice->SetTexture( 0, NULL );// prj.m_terrainMng.GetTerrain( 20 )->m_pTexture );
			pd3dDevice->SetFVF ( D3DFVF_D3DSFXVERTEX );
			pd3dDevice->SetTextureStageState( 0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE );
			DRAWVERTEX* pVertices = new DRAWVERTEX[ 4 ];
			pVertices[ 0 ].vec = D3DXVECTOR3(-2.0f,-2.0f,1.0f);
			pVertices[ 0 ].color = 0xffffffff;
			//pVertices[ 0 ].tu1 = .0f;
			//pVertices[ 0 ].tv1 = .0f;
			pVertices[ 1 ].vec = D3DXVECTOR3(-2.0f,2.0f,1.0f);
			pVertices[ 1 ].color = 0xffffffff;
			//pVertices[ 1 ].tu1 = .0f; 
			//pVertices[ 1 ].tv1 = .0f;
			pVertices[ 2 ].vec = D3DXVECTOR3(2.0f,2.0f,1.0f);
			pVertices[ 2 ].color = 0xffffffff;
			//pVertices[ 2 ].tu1 = .0f; 
			//pVertices[ 2 ].tv1 = .0f;
			pVertices[ 3 ].vec = D3DXVECTOR3(2.0f,-2.0f,1.0f);
			pVertices[ 3 ].color = 0xffffffff;
			//pVertices[ 3 ].tu1 = .0f; 
			//pVertices[ 2 ].tv1 = .0f;
			pd3dDevice->DrawPrimitiveUP( D3DPT_TRIANGLEFAN, 2, pVertices, sizeof( DRAWVERTEX ) );
			pd3dDevice->SetTransform( D3DTS_VIEW, &matView );
			pd3dDevice->SetRenderState( D3DRS_ZWRITEENABLE, TRUE );
			pd3dDevice->SetRenderState( D3DRS_ZENABLE, TRUE );
			delete pVertices;
		}
	}
	*/
}



// 임시 
//DWORD g_dwSoundEffect;
//DWORD g_dwMusicVolume;  
TCHAR g_szAccount [128];
TCHAR g_szPassword[128];
TCHAR g_szIniFile[128];

CDamageNumMng g_DamageNumMng;
CModelObject g_Shadow;

//CTexture g_Texture;
//CDibBitmap g_bmp;

/*
void CNeuzApp::PutStringToChatWnd( LPCTSTR lpString, DWORD dwColor )
{
	CWndChat* pWndChat	= ( CWndChat*)g_WndMng.GetWndBase( APP_COMMUNICATION_CHAT );
	if( pWndChat ) {
		pWndChat->PutString( lpString, dwColor );
	}
	else {
		m_ChatString.AddString( lpString, dwColor );
		m_ChatString.AddString( "\n", dwColor );
	}
}
*/

void EnableFloatException()
{
#if defined(__INTERNALSERVER) || defined(__TESTSERVER)	
	int cw = _controlfp( 0, 0 );
	cw &= ~(EM_OVERFLOW|EM_UNDERFLOW|EM_ZERODIVIDE|EM_DENORMAL);
	_controlfp( cw, MCW_EM );
#endif // #if defined(__INTERNALSERVER) || defined(__TESTSERVER)	
}


CNeuzApp::CNeuzApp()
{
	EnableFloatException();
	
#ifdef __NPP_050308
	// Set up the highest resolution timer we can manage 
	TIMECAPS tc; 
	UINT uPeriod = (TIMERR_NOERROR == timeGetDevCaps(&tc, sizeof(tc))) ? tc.wPeriodMin : 1;  
	timeBeginPeriod( uPeriod ); 
#endif	
/*	D3DXVECTOR2	v1, v2, v3, v4;
	D3DXMATRIX	mRot;

	v1.x = -5.0f;	v1.y = -5.0f;	// 좌상
	v2.x = 5.0f;	v2.y = -5.0f;	// 우상
	v3.x = -5.0f;	v3.y = 5.0f;	// 좌하
	v4.x = 5.0f;	v4.y = 5.0f;	// 우하
	
	D3DXMatrixRotationZ( &mRot, D3DXToRadian(45) );
	D3DXVec2TransformCoord( &v1, &v1, &mRot );		// 2D좌표 회전.
	D3DXVec2TransformCoord( &v2, &v2, &mRot );		// 2D좌표 회전.
	D3DXVec2TransformCoord( &v3, &v3, &mRot );		// 2D좌표 회전.
	D3DXVec2TransformCoord( &v4, &v4, &mRot );		// 2D좌표 회전.
*/
	
#ifdef	__FULLSCREEN
 	m_bStartFullscreen = TRUE;
#endif
	
//#ifdef	__XUZHU	
//#if defined( __MASTER )
//	m_bStartFullscreen = TRUE;
//#endif
//#else
//#if defined( __MASTER ) && !defined( _DEBUG )  
//	m_bStartFullscreen = TRUE;
//#endif
//#endif
	
#ifdef __XUZHU
//	m_bStartFullscreen = TRUE;
#endif
	
    m_d3dEnumeration.AppUsesDepthBuffer = TRUE;
    m_d3dEnumeration.AppMinDepthBits = 16;
    m_d3dEnumeration.AppUsesMixedVP = TRUE;
#ifdef _DEBUG
	afxTraceEnabled = TRUE;
#endif
	
#ifdef __0001
	CHAR lpAddr[17];
	GetAddr( lpAddr );
	if( strstr( lpAddr, "61.33.151." ) == NULL && strstr( lpAddr, "192.168.0.1" ) == NULL )
	{
		AfxMessageBox( "This build is for internal testing." );
		exit( 0 );
	}
#endif	// __0001

//	LoadIniFile( "neuz.ini" );
	g_Option.Load( "neuz.ini" );

#ifdef __XUZHU
#ifdef __XGLARE
//	g_Option.m_nResWidth = 1024;
//	g_Option.m_nResHeight = 768;
	g_GameTimer.m_bFixed = TRUE;
	g_GameTimer.m_nHour = 12;		// 언제나 낮이 되도록
#endif
#endif

	// 랭귀지 세팅 ; 각각 모듈들이 독립적으로 작동할 수 있도록 변수를 따로 세팅해주다.
	CD3DApplication::m_nLanguage = g_Option.m_nLanguage;
	CWndBase::m_resMng.m_nLanguage = g_Option.m_nLanguage;
	prj.m_nLanguage = g_Option.m_nLanguage;
	// 화면 사이즈 세팅 
	FULLSCREEN_WIDTH	= g_Option.m_nResWidth;
	FULLSCREEN_HEIGHT	= g_Option.m_nResHeight;
//	m_bStartFullscreen	= g_Option.m_bStartFullScreen;

	//g_SoundMng.m_nSoundVolume = g_Option.m_nSoundEffect;
	g_SoundMng.m_nSoundVolume = -(1.0f-g_Option.m_fEffectVolume)*5000;
	SetVolume( g_Option.m_fBGMVolume );
	//SetVolume( g_Option.m_fMusicVolume );
	SetLODDetail( g_Option.m_nViewArea );
	
//	m_bStartFullscreen = FALSE;			// 임시로 창모드로만 뜨게 했다.

	g_pD3dApp = this;

	m_strWindowTitle  = _T( "FLYFF" );
//	m_bUseDepthBuffer = TRUE;
	//m_bShowCursorWhenFullscreen = TRUE;
	int nHeightTitle  = GetSystemMetrics( SM_CYSIZE);	
	int nHeightMenu   = GetSystemMetrics( SM_CYMENUSIZE);	
	//int nXEdgeSize  = GetSystemMetrics( SM_CXFRAME) +GetSystemMetrics(SM_CXBORDER);
	//int nYEdgeSize  = GetSystemMetrics( SM_CYFRAME) +GetSystemMetrics(SM_CYBORDER) ; 
	int nXEdgeSize    = GetSystemMetrics( SM_CXEDGE) * 2;
	int nYEdgeSize    = GetSystemMetrics( SM_CYEDGE) * 2; 
	int nXBorder      = GetSystemMetrics( SM_CXBORDER);
	int nYBorder      = GetSystemMetrics( SM_CYBORDER); 
	int nXEdgeSize1   = GetSystemMetrics( SM_CXSIZE);
	int nYEdgeSize1   = GetSystemMetrics( SM_CYSIZE);
	int nXBorder2     = GetSystemMetrics( SM_CXSIZEFRAME);
	int nYBorder2     = GetSystemMetrics( SM_CYSIZEFRAME );
	int nYMenu        = GetSystemMetrics( SM_CYMENU );

	m_dwCreationWidth  = FULLSCREEN_WIDTH;
	m_dwCreationHeight = FULLSCREEN_HEIGHT - nYMenu;//nHeightTitle;
	//m_bStartFullscreen = TRUE;

	m_bLButtonDown = FALSE;
	m_bRButtonDown = FALSE;
	m_nClientType = 0;
	m_bFrameSkip = TRUE;
	m_dwTempMessage = 0;
	m_bAutoJoin = FALSE;

#ifndef __NEWIPSELECT 
	_tcscpy( m_lpCertifierAddr, _T( ADDR_CERTIFIER ) );
#endif
	memset( m_lpCacheAddr, 0, sizeof(TCHAR) * 16 );

	m_szProject   [ 0 ] = 0; // 프로젝트명 
	m_szWorld     [ 0 ] = 0; // 필드명 
	m_szAccount   [ 0 ] = 0; // 어카운트
	m_szPassword  [ 0 ] = 0; // password
	m_szServer    [ 0 ] = 0; // Server   
	m_szCharacter [ 0 ] = 0; // character 
	m_szCaptureFileName[ 0 ] = 0;
	m_szHanAccount[ 0 ]	= 0;
	m_szHanPassword[ 0 ]	= 0;
	m_bCapture = FALSE;
	m_nCaptureCnt = 0;
	g_pBipedMesh = NULL;
	m_bStart = FALSE;
	m_dwSys	= 0;
	m_bQuit = FALSE;

	// xRander Seed값 생성 
	xSRand( timeGetTime()  );	// 속도를 요하는 랜덤은 xRandom()을 쓰도록...
	srand( timeGetTime() );		// c내장 rand를 쓰고 싶다면 random()을 쓰도록...
 
	_tcscpy( m_szProject, _T( "Masquerade.prj" ) ); // 프로젝트명  초기화 


	InitUPS();		// 애니메이션 타이머 초기화

#ifdef __MSVR
	m_uIdofMulti	= NULL_ID;
	m_b18Server     = FALSE;
#endif	// __MSVR
	m_dwAuthKey		= 0;
#ifdef __18
	m_cbAccountFlag	= 0X00;
#endif	// __18

	m_bDeveloper	= FALSE;
	m_bExcite		= FALSE;
#if defined(__THAI24HOUR)
	m_dwTimeLeft     = 0;
	m_nLeftTimeNotifyStatus = NOTIFY_STATUS_NONE;
#endif	// __THAI24HOUR
	
#ifdef __S0126_MOTION_AUTORUN
	m_bActiveNeuz = TRUE;
#endif // __S0126_MOTION_AUTORUN

#if __CURRENT_LANG == LANG_THA && defined(__UNITY1012 )
	*m_pszRegistryKey	= '\0';
#endif	// __CURRENT_LANG == LANG_THA//__UNITY1012
	m_bHanGame = FALSE;
}
//HRESULT CNeuzApp::ConfirmDevice( D3DCAPS9* pCaps, DWORD dwBehavior, D3DFORMAT Format )
HRESULT CNeuzApp::ConfirmDevice( D3DCAPS9* pCaps, DWORD dwBehavior,
                                          D3DFORMAT adapterFormat, D3DFORMAT backBufferFormat )
{
//	HRESULT hr;
	// 스키닝 코드 
	// This sample wants mixed vertex processing rather than hardware
	// vertex processing so it can fallback to sw processing if the 
	// device supports fewer than three matrices when skinning.
    if( dwBehavior & D3DCREATE_PUREDEVICE )
        return E_FAIL; // GetTransform doesn't work on PUREDEVICE

	if( pCaps->VertexShaderVersion < D3DVS_VERSION(1,1) )	// 버텍스쉐이더 1.1을 지원 못하는가.
	{
		g_bUsableVS = FALSE;		// 버텍스쉐이더 사용안됨.
		if( dwBehavior & D3DCREATE_HARDWARE_VERTEXPROCESSING )	// hw vp는 사용못함
			return E_FAIL;
	}
	// 그외의 경우는 모두 OK이므로 mixed가 선택될것이다.

//	else	
//	{
//		// Software vertex processing always supports vertex shaders
//		return S_OK;
//	}
    // Check that the device can blend vertices with at least two matrices
    // (Software can always do up to 4 blend matrices)
	if( (dwBehavior & D3DCREATE_HARDWARE_VERTEXPROCESSING ) ||
		(dwBehavior & D3DCREATE_MIXED_VERTEXPROCESSING ) )
	{
        if( pCaps->MaxPointSize <= 1.0f )
            return E_FAIL;
		if( pCaps->MaxVertexBlendMatrices < 2 )
			return E_FAIL;
	}

    // If this is a TnL device, make sure it supports directional lights
    if( (dwBehavior & D3DCREATE_HARDWARE_VERTEXPROCESSING ) ||
        (dwBehavior & D3DCREATE_MIXED_VERTEXPROCESSING ) )
    {
        if( !(pCaps->VertexProcessingCaps & D3DVTXPCAPS_DIRECTIONALLIGHTS ) )
            return E_FAIL;
    }

	if( pCaps->RasterCaps & D3DPRASTERCAPS_FOGVERTEX )
		return S_OK;

	return S_OK;
}


//
// 디바이스 생성후 단 한번 실행한다.
//
HRESULT CNeuzApp::OneTimeSceneInit()
{
	//g_videoCapture.InitStillGraph();
	// 사운드 초기화 
	HRESULT hr
		= g_SoundMng.Initialize( GetSafeHwnd(), DSSCL_PRIORITY, 2, 22050, 16 );

	InitMilesSound( FAILED(hr) ? FALSE : TRUE );

#ifdef __SEGHOPE	
	m_ahCursor[ CUR_ATTACK  ] = LoadCursor( m_hInstance, MAKEINTRESOURCE( IDC_CURSOR5  ) );
	m_ahCursor[ CUR_BASE    ] = LoadCursor( m_hInstance, MAKEINTRESOURCE( IDC_CURSOR5    ) );
	m_ahCursor[ CUR_CAMERA  ] = LoadCursor( m_hInstance, MAKEINTRESOURCE( IDC_CURSOR5  ) );
	m_ahCursor[ CUR_CONTROL ] = LoadCursor( m_hInstance, MAKEINTRESOURCE( IDC_CURSOR5 ) );
	m_ahCursor[ CUR_DELAY   ] = LoadCursor( m_hInstance, MAKEINTRESOURCE( IDC_CURSOR5   ) );
	m_ahCursor[ CUR_GETITEM ] = LoadCursor( m_hInstance, MAKEINTRESOURCE( IDC_CURSOR5 ) );
	m_ahCursor[ CUR_NO      ] = LoadCursor( m_hInstance, MAKEINTRESOURCE( IDC_CURSOR5      ) );
	m_ahCursor[ CUR_NPC     ] = LoadCursor( m_hInstance, MAKEINTRESOURCE( IDC_CURSOR5     ) );
	m_ahCursor[ CUR_SELECT  ] = LoadCursor( m_hInstance, MAKEINTRESOURCE( IDC_CURSOR5  ) );
	m_ahCursor[ CUR_HELP    ] = LoadCursor( m_hInstance, MAKEINTRESOURCE( IDC_CURSOR5    ) );
	m_ahCursor[ CUR_EDIT    ] = LoadCursor( m_hInstance, MAKEINTRESOURCE( IDC_CURSOR5    ) );
	m_ahCursor[ CUR_RESIZE_HORI ] = LoadCursor( m_hInstance, MAKEINTRESOURCE( IDC_CURSOR5 ) );
	m_ahCursor[ CUR_RESIZE_VERT ] = LoadCursor( m_hInstance, MAKEINTRESOURCE( IDC_CURSOR5 ) );
	m_ahCursor[ CUR_RESIZE_HV1   ] = LoadCursor( m_hInstance, MAKEINTRESOURCE( IDC_CURSOR5   ) );
	m_ahCursor[ CUR_RESIZE_HV2   ] = LoadCursor( m_hInstance, MAKEINTRESOURCE( IDC_CURSOR5   ) );
#else
	m_ahCursor[ CUR_ATTACK  ] = LoadCursor( m_hInstance, MAKEINTRESOURCE( IDC_ATTACK  ) );
	m_ahCursor[ CUR_BASE    ] = LoadCursor( m_hInstance, MAKEINTRESOURCE( IDC_BASE    ) );
	m_ahCursor[ CUR_CAMERA  ] = LoadCursor( m_hInstance, MAKEINTRESOURCE( IDC_CAMERA  ) );
	m_ahCursor[ CUR_CONTROL ] = LoadCursor( m_hInstance, MAKEINTRESOURCE( IDC_CONTROL ) );
	m_ahCursor[ CUR_DELAY   ] = LoadCursor( m_hInstance, MAKEINTRESOURCE( IDC_DELAY   ) );
	m_ahCursor[ CUR_EDIT    ] = LoadCursor( m_hInstance, MAKEINTRESOURCE( IDC_EDIT    ) );
	
	m_ahCursor[ CUR_GETITEM ] = LoadCursor( m_hInstance, MAKEINTRESOURCE( IDC_GETITEM ) );
	m_ahCursor[ CUR_HELP    ] = LoadCursor( m_hInstance, MAKEINTRESOURCE( IDC_CURSOR2    ) );
	m_ahCursor[ CUR_NO      ] = LoadCursor( m_hInstance, MAKEINTRESOURCE( IDC_CURSOR3      ) );
	m_ahCursor[ CUR_NPC     ] = LoadCursor( m_hInstance, MAKEINTRESOURCE( IDC_NPC     ) );
	m_ahCursor[ CUR_SELECT  ] = LoadCursor( m_hInstance, MAKEINTRESOURCE( IDC_SELECT  ) );

	m_ahCursor[ CUR_RESIZE_HORI ] = LoadCursor( m_hInstance, MAKEINTRESOURCE( IDC_RESIZE_HORI ) );
	m_ahCursor[ CUR_RESIZE_VERT ] = LoadCursor( m_hInstance, MAKEINTRESOURCE( IDC_RESIZE_VERT ) );
	m_ahCursor[ CUR_RESIZE_HV1   ] = LoadCursor( m_hInstance, MAKEINTRESOURCE( IDC_RESIZE_HV1   ) );
	m_ahCursor[ CUR_RESIZE_HV2   ] = LoadCursor( m_hInstance, MAKEINTRESOURCE( IDC_RESIZE_HV2   ) );

	m_ahCursor[ CUR_DOOR ] = LoadCursor( m_hInstance, MAKEINTRESOURCE( IDC_DOOR ) );
	m_ahCursor[ CUR_GATE ] = LoadCursor( m_hInstance, MAKEINTRESOURCE( IDC_GATE ) );
	m_ahCursor[ CUR_LEVER   ] = LoadCursor( m_hInstance, MAKEINTRESOURCE( IDC_LEVER   ) );
#endif
	

	CWndBase::m_hDefaultCursor = m_ahCursor[ CUR_BASE ];
	CWndEdit::m_hEditCursor = m_ahCursor[ CUR_EDIT ];

	SetMouseCursor( IDC_DELAY );

	CResFile::ScanResource( "" );
	if( !prj.OpenProject( m_szProject ) )
	{
		Error( "Required project startup failed: %s", m_szProject );
		return E_FAIL;
	}
	g_MusicMng.LoadScript( MakePath( DIR_MUSIC, _T( "default.bgm" ) ) );
	g_SoundMng.LoadScript( MakePath( DIR_CLIENT, _T( "sound.inc" ) ) );
	//CScript::m_localDef.Free();
	
#if !defined( __ONLINE )
	if( m_szWorld[ 0 ] == '\0' )
	{
		LPWORLD lpWorld = g_WorldMng.GetWorldStruct( WI_WORLD_MADRIGAL );
		//LPWORLD lpWorld = g_WorldMng.GetWorldStruct( WI_WORLD_TEST );
		_tcscpy( m_szWorld, lpWorld->m_szFileName ); // 월드명 초기화 
	}
	for(int i= 0 ; i < 5 ; i++ )
	{
	//	m_bBlock[i] = 2;
	}
	
#else
	memset( m_szWorld, 0, sizeof(TCHAR) * 64 );
#endif
	SetResourcePath();

	
	/*
#ifdef _WIN64
    SetClassLongPtr( m_hWnd, GCLP_HCURSOR, (LONG_PTR)LoadCursor( m_hInstance, MAKEINTRESOURCE( IDC_CURSOR8 ) ) );
#else
    SetClassLong( m_hWnd, GCL_HCURSOR, (LONG)LoadCursor( m_hInstance, MAKEINTRESOURCE( IDC_CURSOR8 ) ) );
#endif
*/
	return S_OK;
}  


//
// 디바이스와 비독립적인 매쉬, 폴리곤 등을 처음 초기화 하는 곳 
//

HRESULT CNeuzApp::InitDeviceObjects()
{
#ifdef __LOGIN_DISCONNECT
	m_dwTimeOutDis = 0xffffffff;
#endif
	
	m_dwTimeReSkillPoint = 0xffffffff;

#ifndef _DEBUG
	{
		CString strError;
		UINT nMem = m_pd3dDevice->GetAvailableTextureMem();
		int nVersion = LOWORD(m_d3dSettings.pWindowed_AdapterInfo->AdapterIdentifier.DriverVersion.u.LowPart);
		strError.Format( "%s, %u(%d)", m_d3dSettings.pWindowed_AdapterInfo->AdapterIdentifier.Description, nMem, nVersion );
		ADDERRORMSG_NOHEAD( strError );
	}
#endif // not debug

	/*
	if( g_file.Open( "propItem.csv", "rb" ) == TRUE )
	{
		CResFile file;
		if( file.Open( "propItem.csv", "rb" ) == TRUE )
		{
			int a = 0;
			a++;	// leftover breakpoint anchor

		}

	}
	*/
#ifdef __ONLINE
	if( InitializeNetLib() == FALSE )
		return E_FAIL;

#ifdef __J0710
//{{AFX
	SYSTEMTIME st;
	CSNTPClient	sntp;
	if( !sntp.GetServerTime( &st ) )
	{
		AfxMessageBox( "no ntp server" );
		PostQuitMessage( 0 );
	}
	g_TickCount.Start( st );
//}}AFX
#endif	// __J0710
#endif	// __ONLINE


#ifdef __YNORMAL_MAP
	if( m_d3dCaps.PixelShaderVersion < D3DPS_VERSION(1,1) )
	{
		g_dwUsablePS_Level = 0;
	}
	else
	if( m_d3dCaps.PixelShaderVersion < D3DPS_VERSION(2,0) )
	{
		g_dwUsablePS_Level = 1;
	}
	else
	{
		g_dwUsablePS_Level = 2;
	}
#endif //__YNORMAL_MAP

#ifdef __USE_NPROTECT
	CScript script;
	
	script.Load( MakePath( DIR_CLIENT, "GameGuard.inc" ) );
	
	int nLang;
	nLang = script.GetNumber();
	
	/*
	if( nLang != g_Option.m_nLanguage )
	{
		nLang = 0;
		g_Option.m_nLanguage = 0;
	}
	*/
	
	do 
	{
		script.GetLastFull();
		if( nLang == prj.m_nLanguage )
			m_strArray.Add( script.Token );
		nLang = script.GetNumber();
		
	} while( script.tok != FINISHED );
#endif
	
	if( m_d3dCaps.TextureCaps & D3DPTEXTURECAPS_SQUAREONLY )	// 정사각형의 텍스쳐만 지원하는 카드나 드라이버라면 실해못한다.
	{
		LPCTSTR msg = m_strArray.GetSize() > 12 ? (LPCTSTR)m_strArray.GetAt(12) : _T("This graphics device does not support the required non-square textures.");
		LPCTSTR title = m_strArray.GetSize() > 11 ? (LPCTSTR)m_strArray.GetAt(11) : _T("Graphics initialization");
		MessageBox( GetSafeHwnd(), msg, title, MB_OK );
		ADDERRORMSG( msg );
		return E_FAIL;
	}

	m_pd3dDevice->SetRenderState( D3DRS_ZFUNC, D3DCMP_LESSEQUAL);

	// 테마 세팅 
	CWndBase::m_Theme.LoadTheme( m_pd3dDevice, _T("Default.thm") );
	CWndBase::m_Theme.InitDeviceObjects( m_pd3dDevice );

	prj.m_modelMng.InitDeviceObjects( m_pd3dDevice );
	prj.m_terrainMng.InitDeviceObjects( m_pd3dDevice );

	//SetMouseCursor( CUR_BASE );
	//SetMouseCursor( CUR_CONTROL );
	//SetMouseCursor( CUR_GETITEM );
  
	// CWndBase 세팅 
	g_WndMng.m_pApp = this;
	g_WndMng.m_pTheme = &CWndBase::m_Theme;
	g_WndMng.m_pFont = CWndBase::m_Theme.m_pFontText;
	g_WndMng.Initialize();
	g_WndMng.InitDeviceObjects();
	CWndBase::m_hWnd = GetSafeHwnd();
	CWndBase::SetForbidTexture( m_pd3dDevice, MakePath( DIR_ICON, _T( "icon_forbid.dds" ) ) );

	// 다이얼로그 메시지 세팅 
	g_DialogMsg.InitDeviceObjects( m_pd3dDevice );

	// 2DRender 세팅 
	m_2DRender.InitDeviceObjects( m_pd3dDevice );
	m_2DRender.m_pFont = CWndBase::m_Theme.m_pFontText;

	CWorld::StaticInitDeviceObjects( m_pd3dDevice );

	memset( m_apPlayer, 0, sizeof(m_apPlayer) );

	// 데미지 이펙트 
	g_DamageNumMng.LoadTexture( m_pd3dDevice );

	g_SfxMng.InitDeviceObjects(m_pd3dDevice);
	g_SfxMeshMng.InitDeviceObjects(m_pd3dDevice);

	g_Shadow.InitDeviceObjects( m_pd3dDevice );
	g_Shadow.LoadElement( "Shadow.o3d" );

//	g_ModelGlobal.RestoreDeviceObjects( m_pd3dDevice );
	g_ParticleMng.InitDeviceObjects( m_pd3dDevice );
	
	if( g_Option.m_nTextureQuality == 2 )		// 텍스쳐 퀄리티 낮음이면 파티클 실행안됨.
		g_ParticleMng.m_bActive = FALSE;
#ifdef __IBLIS
	m_texCharIblis.LoadTexture( m_pd3dDevice, MakePath( "char\\", "char_iblis.tga" ), 0 );
#endif
#ifndef __ONLINE
	m_bStart = TRUE;
#else
	g_WndMng.OpenTitle( TRUE );
#endif

	InitFST();		// init frame skipping time
#ifdef	__PROF
	SetFrameSkip( FALSE );
#endif

#ifdef __REPLACE1213
	m_lti.bLoad	= FALSE;
	m_lti.hClose	= CreateEvent( NULL, FALSE, FALSE, NULL );
	m_lti.hStartLoading	= CreateEvent( NULL, FALSE, FALSE, NULL );
	m_lti.hFinishLoading	= CreateEvent( NULL, FALSE, FALSE, NULL );
	m_lti.hWait	= CreateEvent( NULL, FALSE, FALSE, NULL );
	DWORD dwThreadId;
	m_lti.hThread	= chBEGINTHREADEX( NULL, 0, _LoadThread, this, 0, &dwThreadId );
	ASSERT( m_lti.hThread );
#endif	// __REPLACE1213

#ifdef __USE_NPROTECT
#ifndef __NPROTECT_VER
	DWORD dwResult	= npgl.Init( GetSafeHwnd() );
#else	// __NPROTECT_VER
	#if __NPROTECT_VER >= 2
		DWORD dwResult	= npgl.Init();
	#endif	// __NPROTECT_VER
#endif	// __NPROTECT_VER

	if(dwResult != NPGAMEMON_SUCCESS )
    {
		TCHAR msg[256];
		LPCSTR lpszMsg;
		
		switch (dwResult)
		{
		case NPGAMEMON_ERROR_EXIST:
			lpszMsg	= m_strArray.GetAt(0);//"게임가드가 이미 실행 중 입니다. 재부팅 후 다시 실행해보시기 바랍니다.";
			break;
		case NPGAMEMON_ERROR_GAME_EXIST:
			lpszMsg	= m_strArray.GetAt(1);//"게임이 중복 실행되었거나 게임가드가 이미 실행 중 입니다. 게임 종료 후 다시 실행해보시기 바랍니다.";
			break;
		case NPGAMEMON_ERROR_INIT:
			lpszMsg	= m_strArray.GetAt(2);//"게임가드 초기화 에러입니다. 재부팅 후 다시 실행해보거나 충돌할 수 있는 다른 프로그램들을 종료한 후 실행해 보시기 바랍니다.";
			break;
		case NPGAMEMON_ERROR_AUTH_GAMEGUARD:
		case NPGAMEMON_ERROR_NFOUND_GG:
		case NPGAMEMON_ERROR_AUTH_INI:
		case NPGAMEMON_ERROR_NFOUND_INI:
			lpszMsg	= m_strArray.GetAt(3);//"게임가드 파일이 없거나 변조되었습니다. 게임가드 셋업 파일을 설치해보시기 바랍니다.";
			break;
		case NPGAMEMON_ERROR_CRYPTOAPI:
			lpszMsg	= m_strArray.GetAt(4);//"윈도우의 일부 시스템 파일이 손상되었습니다. 인터넷 익스플로러(IE)를 다시 설치해보시기 바랍니다.";
			break;
		case NPGAMEMON_ERROR_EXECUTE:
			lpszMsg	= m_strArray.GetAt(5);//"게임가드 실행에 실패했습니다. 게임가드 셋업 파일을 다시 설치해보시기 바랍니다.";
			break;
		case NPGAMEMON_ERROR_ILLEGAL_PRG:
			lpszMsg	= m_strArray.GetAt(6);//"불법 프로그램이 발견되었습니다. 불필요한 프로그램을 종료한 후 다시 실행해보시기 바랍니다.";
			break;
		case NPGMUP_ERROR_ABORT:
			lpszMsg	= m_strArray.GetAt(7);//"게임가드 업데이트를 취소하셨습니다. 접속이 계속 되지 않을 경우 인터넷 및 방화벽 상태를 점검해보시기 바랍니다.";
			break;
		case NPGMUP_ERROR_CONNECT:
		case NPGMUP_ERROR_DOWNCFG:
			lpszMsg	= m_strArray.GetAt(8);//"게임가드 업데이트 서버 접속에 실패하였습니다. 잠시 후 재시도 해보거나, 인터넷 및 방화벽 상태를 점검해 보시기 바랍니다.";
			break;
		case NPGMUP_ERROR_AUTH:
			lpszMsg	= m_strArray.GetAt(9);//"게임가드 업데이트를 완료하지 못 했습니다. 바이러스 검사를 해보시거나, PC 관리 프로그램을 사용하시면 설정을 조정한 후 게임을 실행해 보시기 바랍니다.";
			break;
		default:
			// 적절한 종료 메시지 출력, UI 초기화 후라면 MessageBox 대신 게임 UI를 사용해도 됨
			//wsprintf( msg, "게임가드 실행 에러 : %lu", dwResult );
			wsprintf( msg, m_strArray.GetAt(10), dwResult );
			lpszMsg = msg;
			break;
		}
		if( lpszMsg )
			MessageBox( GetSafeHwnd(), lpszMsg, "nProtect GameGuard", MB_OK );

#ifdef __NPROTECT_VER
#if __NPROTECT_VER == 3
		ExitProcess( -1 );
#endif	// __NPROTECT_VER
#endif	// __NPROTECT_VER
		return E_FAIL;
	}

#ifdef __NPROTECT_VER
	#if __NPROTECT_VER >= 2
		npgl.SetHwnd( GetSafeHwnd() );
	#endif	// __NPROTECT_VER
#endif	// __NPROTECT_VER

#endif	// __USE_NPROTECT
	
	m_TextureGauge[0].LoadTexture( m_pd3dDevice, MakePath( DIR_THEME, "GauMagChargeBG.TGA" ), 0xffff00ff, TRUE );
	m_TextureGauge[1].LoadTexture( m_pd3dDevice, MakePath( DIR_THEME, "GauMagChargeHead.TGA" ), 0xffff00ff, TRUE );
	m_TextureGauge[2].LoadTexture( m_pd3dDevice, MakePath( DIR_THEME, "GauMagChargeBody.TGA" ), 0xffff00ff, TRUE );
	m_TextureGauge[3].LoadTexture( m_pd3dDevice, MakePath( DIR_THEME, "GauMagChargeBody2.tga" ), 0xffff00ff, TRUE );
	m_TextureGauge[4].LoadTexture( m_pd3dDevice, MakePath( DIR_THEME, "GauMagChargeTail.TGA" ), 0xffff00ff, TRUE );
	
	m_TextureHPGauge[0].LoadTexture( m_pd3dDevice, MakePath( DIR_THEME, "GauPartyHpBG.TGA" ), 0xffff00ff, TRUE );
	m_TextureHPGauge[1].LoadTexture( m_pd3dDevice, MakePath( DIR_THEME, "GauPartyHp.TGA" ), 0xffff00ff, TRUE );
#ifdef __V050322_CACHEQUEST
	m_texQuestEmoticon.LoadScript( m_pd3dDevice, MakePath( DIR_ICON, "icon_QuestEmoticon.inc" ) );
#endif
#ifdef __XTURBO
	m_TextureTurboGauge[0].LoadTexture( m_pd3dDevice, MakePath( DIR_THEME, "GauAccelBG.TGA" ), 0xffff00ff, TRUE );
	m_TextureTurboGauge[1].LoadTexture( m_pd3dDevice, MakePath( DIR_THEME, "GauAccelInner.TGA" ), 0xffff00ff, TRUE );
#endif
#ifdef __S0504_FLY
	m_TextureCastingGauge[0].LoadTexture( m_pd3dDevice, MakePath( DIR_THEME, "GauAccelBG.TGA" ), 0xffff00ff, TRUE );
	m_TextureCastingGauge[1].LoadTexture( m_pd3dDevice, MakePath( DIR_THEME, "GauAccelInner.TGA" ), 0xffff00ff, TRUE );
#endif // __S0504_FLY
#ifdef __NPP_050308
	m_TexturePackPVP.LoadScript( m_pd3dDevice, MakePath( DIR_SFX, _T( "CountFight.inc" ) ) );
	m_dwPVPTime = GetTickCount();
#endif // __NPP_050308

#ifdef __DUNGEON_1118
	m_nTexAlpha		= 255;
	m_bTexLoad      = FALSE;
	m_bTexLoadAlpha = FALSE;
	
	m_TexLoading.LoadTexture( m_pd3dDevice, MakePath( "Theme\\", prj.m_nLanguage, "MapLoading.tga" ), 0xffff00ff, FALSE );
#endif //__DUNGEON_1118
	

#ifdef __YSPECULAR
	HRESULT	hr;
	LPD3DXBUFFER	pErr = NULL;

#ifdef _DEBUG
	if( FAILED(hr = D3DXCreateEffectFromFile( m_pd3dDevice, "hlsl.fx", NULL, NULL, 0, NULL, &m_pEffect, &pErr )))
#else //_DEBUG
	if( FAILED(hr = D3DXCreateEffectFromResource( D3DDEVICE, NULL, MAKEINTRESOURCE(IDR_DATA3), NULL, NULL, 0, NULL, &m_pEffect, &pErr )))
#endif //_DEBUG
	{
		MessageBox( NULL, (LPCTSTR)pErr->GetBufferPointer(), "ERROR", MB_OK );
	}
	else
	{
		m_hTechnique	= m_pEffect->GetTechniqueByName( "TShader" );
		m_hmWVP			= m_pEffect->GetParameterByName( NULL, "mWVP" );
		m_hTexDiffuse   = m_pEffect->GetParameterByName( NULL, "Tex_Diffuse" );
		m_hTexBump      = m_pEffect->GetParameterByName( NULL, "Tex_Bump" );
		m_hTexSpecular  = m_pEffect->GetParameterByName( NULL, "Tex_Specular" );
		m_hvLightDir	= m_pEffect->GetParameterByName( NULL, "vLightDir" );
		m_hvEyePos		= m_pEffect->GetParameterByName( NULL, "vEyePos" );	
		m_hvFog			= m_pEffect->GetParameterByName( NULL, "vFog" );	
//		m_hvEye			= m_pEffect->GetParameterByName( NULL, "vEye" );	
		m_hvDiffuse		= m_pEffect->GetParameterByName( NULL, "I_a" );	
		m_hvAmbient		= m_pEffect->GetParameterByName( NULL, "I_d" );			
	}
	SAFE_RELEASE( pErr );

	if( g_dwUsablePS_Level < 2 )
		g_Option.m_bSpecBump = FALSE;

#ifdef __YENV
	m_pEnvTex = NULL;
#endif //__YENV

#endif //__YSPECULAR	

	return S_OK;
}
///////////////////////////////////////////////////////
HRESULT CNeuzApp::RestoreDeviceObjects()
{
#ifdef __YSPECULAR
	if( m_pEffect != NULL )
		m_pEffect->OnResetDevice();
#ifdef __YENV
	LoadTextureFromRes( m_pd3dDevice, MakePath( DIR_MODELTEX, "LobbyCube.dds" ), &m_pEnvTex );
#endif //__YENV
#endif //#ifdef __YSPECULAR
	
    if( ( m_dwCreateFlags & D3DCREATE_SOFTWARE_VERTEXPROCESSING ) || ( m_dwCreateFlags & D3DCREATE_MIXED_VERTEXPROCESSING ) ||
        m_d3dCaps.VertexShaderVersion >= D3DVS_VERSION(1,1) )
    {
		CreateSkinningVS( m_pd3dDevice, _T("skining2.vsh") );
    }
	
	if( m_d3dCaps.RasterCaps & D3DPRASTERCAPS_DEPTHBIAS )	// d3d9.0에 새로 추가된 기능인데 이걸 지원못하는 카드가 있다. 그래서 이렇게 검사한다.
		g_ModelGlobal.m_bDepthBias = TRUE;
	if( g_Option.m_nShadow < 2 && m_d3dCaps.MaxSimultaneousTextures <= 2 )		// 실시간그림자를 세팅하고 하드웨어가 딸리면
	{
		g_Option.m_nShadow = 2;		// 실시간 그림자 기능을 끈다.
		LPCTSTR msg = m_strArray.GetSize() > 13 ? (LPCTSTR)m_strArray.GetAt(13) : _T("Shadow quality has been reduced for this graphics device.");
		LPCTSTR title = m_strArray.GetSize() > 11 ? (LPCTSTR)m_strArray.GetAt(11) : _T("Graphics settings");
		MessageBox( GetSafeHwnd(), msg, title, MB_OK );
		//MessageBox( GetSafeHwnd(), "이 그래픽카드에선 그림자 기능을 사용할 수 없습니다. 그림자 기능을 낮음으로 바꿉니다.", "안내", MB_OK );
	}
	UINT nMem = m_pd3dDevice->GetAvailableTextureMem();
	if( g_Option.m_nTextureQuality == 0 && nMem <= (1024 * 1024 * 64) )
	{
		g_Option.m_nTextureQuality = 1;		// 64메가 이하의 텍스쳐메모리에선 텍스쳐품질을 낮춘다.
		LPCTSTR msg = m_strArray.GetSize() > 15 ? (LPCTSTR)m_strArray.GetAt(15) : _T("Texture quality has been reduced because estimated texture memory is low.");
		LPCTSTR title = m_strArray.GetSize() > 14 ? (LPCTSTR)m_strArray.GetAt(14) : _T("Graphics settings");
		MessageBox( GetSafeHwnd(), msg, title, MB_OK );
		//MessageBox( GetSafeHwnd(), "사용가능한 텍스쳐 메모리가 부족해서 텍스쳐 품질을 낮춥니다.", "경고", MB_OK );
	}
	if( g_Option.m_nShadow < 2 )
	{
		if( nMem <= (1024 * 1024 * 64) )
		{
			g_Option.m_nShadow = 2;		// 64메가 이하의 텍스쳐메모리에선 그림자기능을 사용하지 못한다.
			LPCTSTR msg = m_strArray.GetSize() > 16 ? (LPCTSTR)m_strArray.GetAt(16) : _T("Shadow quality has been reduced because estimated texture memory is low.");
			LPCTSTR title = m_strArray.GetSize() > 14 ? (LPCTSTR)m_strArray.GetAt(14) : _T("Graphics settings");
			MessageBox( GetSafeHwnd(), msg, title, MB_OK );
			//MessageBox( GetSafeHwnd(), "사용가능한 텍스쳐 메모리가 부족해서 그림자 기능을 해제합니다.", "경고", MB_OK  );
		} else
		{
//			CreateShadowMap( m_pd3dDevice, m_d3dpp.BackBufferFormat );
			CreateShadowMap( m_pd3dDevice, D3DFMT_R5G6B5 );
		}
	}
#ifdef __XGLARE
	if( g_Option.m_nBloom == 1 )
	{
		if( m_d3dCaps.PixelShaderVersion >= D3DPS_VERSION(1,1) )
			g_Glare.Create( m_pd3dDevice, D3DFMT_R5G6B5, g_Option.m_nResWidth, g_Option.m_nResHeight - 48 );
		else
			g_Option.m_nBloom = 0;
	}
#endif 
	g_ParticleMng.RestoreDeviceObjects( m_pd3dDevice );
	g_TailEffectMng.RestoreDeviceObjects( m_pd3dDevice );

    // Initialize the particle system
//	HRESULT hr;

	extern LPDIRECT3DTEXTURE9 g_pReflectMap;
	if( FAILED( LoadTextureFromRes( m_pd3dDevice, MakePath( DIR_MODELTEX, "etc_reflect.tga" ), &g_pReflectMap ) ) )
	{
		Error( "etc_Reflect.tga 텍스쳐 못읽음" );
	}

	g_ModelGlobal.RestoreDeviceObjects( m_pd3dDevice );

	m_pd3dDevice->SetRenderState( D3DRS_SHADEMODE,   D3DSHADE_GOURAUD ); 
	CWndBase::m_Theme.RestoreDeviceObjects();

	g_WndMng.RestoreDeviceObjects();
	// A native resize changes both the backbuffer and the UI layout. The
	// root rectangle alone does not resize its child world or taskbar panels.
	if( m_bWindowed )
	{
		const CRect oldViewport = g_WndMng.GetWndRect();
		const CRect newViewport = GetDeviceRect();
		if( oldViewport != newViewport )
		{
			g_WndMng.SetWndRect( newViewport );
			g_WndMng.AlighWindow( oldViewport, newViewport );
			CRect worldViewport = newViewport;
			if( g_WndMng.m_pWndTaskBar )
			{
				CRect taskbarRect = g_WndMng.m_pWndTaskBar->GetWindowRect( TRUE );
				// The taskbar is created before the world window. Keep the world
				// out of its strip or the world paints over the taskbar.
				switch( g_WndMng.m_pWndTaskBar->m_nPosition )
				{
				case TASKBAR_TOP:
					taskbarRect.OffsetRect( newViewport.left - taskbarRect.left,
						newViewport.top - taskbarRect.top );
					taskbarRect.right = newViewport.right;
					worldViewport.top = taskbarRect.bottom;
					break;
				case TASKBAR_BOTTOM:
					taskbarRect.OffsetRect( newViewport.left - taskbarRect.left,
						newViewport.bottom - taskbarRect.bottom );
					taskbarRect.right = newViewport.right;
					worldViewport.bottom = taskbarRect.top;
					break;
				case TASKBAR_LEFT:
					taskbarRect.OffsetRect( newViewport.left - taskbarRect.left,
						newViewport.top - taskbarRect.top );
					taskbarRect.bottom = newViewport.bottom;
					worldViewport.left = taskbarRect.right;
					break;
				case TASKBAR_RIGHT:
					taskbarRect.OffsetRect( newViewport.right - taskbarRect.right,
						newViewport.top - taskbarRect.top );
					taskbarRect.bottom = newViewport.bottom;
					worldViewport.right = taskbarRect.left;
					break;
				}
				g_WndMng.m_pWndTaskBar->SetWndRect( taskbarRect );
			}
			g_WndMng.m_rectLayout = worldViewport;
			if( g_WndMng.m_pWndWorld )
				g_WndMng.m_pWndWorld->SetWndRect( worldViewport );
		}
	}
	if( m_pd3dDevice )
	{
		m_2DRender.RestoreDeviceObjects(&m_d3dsdBackBuffer);
	//	m_StrTexture.RestoreDeviceObjects();
		if( g_WorldMng.Get() )
			g_WorldMng.Get()->RestoreDeviceObjects( m_pd3dDevice );
		CWorld::StaticRestoreDeviceObjects( m_pd3dDevice );
		prj.m_modelMng.RestoreDeviceObjects(m_pd3dDevice);
		prj.m_terrainMng.RestoreDeviceObjects();
	}
	if( g_pBipedMesh )
		g_pBipedMesh->RestoreDeviceObjects();	

	g_SfxMng.RestoreDeviceObjects();
	g_SfxMeshMng.RestoreDeviceObjects();
	
	g_DamageNumMng.RestoreDeviceObjects();
	g_DialogMsg.RestoreDeviceObjects();
	return S_OK;
}

///////////////////////////////////////////////////
HRESULT CNeuzApp::InvalidateDeviceObjects()
{
#ifdef __YSPECULAR
	if( m_pEffect != NULL )
		m_pEffect->OnLostDevice();

#ifdef __YENV
	SAFE_RELEASE(m_pEnvTex);	
#endif //__YENV

#endif //#ifdef __YSPECULAR	

#ifdef __XGLARE
	g_Glare.DeleteDeviceObjects();
#endif 
	DeleteShadowMap( m_pd3dDevice );
	DeleteVertexShader( m_pd3dDevice );
	CWndBase::m_Theme.InvalidateDeviceObjects();
	if( g_WorldMng.Get() )
		g_WorldMng.Get()->InvalidateDeviceObjects();
	CWorld::StaticInvalidateDeviceObjects();
	g_WndMng.InvalidateDeviceObjects();
	prj.m_modelMng.InvalidateDeviceObjects();
	prj.m_terrainMng.InvalidateDeviceObjects();
	m_2DRender.InvalidateDeviceObjects();
	if( g_pBipedMesh )
		g_pBipedMesh->InvalidateDeviceObjects();

//m_StrTexture.InvalidateDeviceObjects();
	g_SfxMng.InvalidateDeviceObjects();
	g_SfxMeshMng.InvalidateDeviceObjects();
	
	extern LPDIRECT3DTEXTURE9 g_pReflectMap;
	SAFE_RELEASE( g_pReflectMap	);

//	g_Particle.InvalidateDeviceObjects();
//	g_Particle2.InvalidateDeviceObjects();
	g_ParticleMng.InvalidateDeviceObjects();
	g_TailEffectMng.InvalidateDeviceObjects();

	g_ModelGlobal.InvalidateDeviceObjects( m_pd3dDevice );

	g_DamageNumMng.InvalidateDeviceObjects();
	g_DialogMsg.InvalidateDeviceObjects();
	
	return S_OK;
}


///////////////////////////////////////////////////////
HRESULT CNeuzApp::DeleteDeviceObjects()
{
#ifdef __YSPECULAR
	SAFE_RELEASE(m_pEffect);
#endif //#ifdef __YSPECULAR
	

#ifdef __XGLARE
	g_Glare.DeleteDeviceObjects();
#endif

	CWndBase::m_Theme.DeleteDeviceObjects();
	g_WndMng.DestroyApplet();
	g_WndMng.Free();
	if( g_WorldMng.Get() )
		g_WorldMng.Get()->DeleteDeviceObjects();
	g_WorldMng.Free();
	CWorld::StaticDeleteDeviceObjects();
	g_WndMng.DeleteDeviceObjects();
	prj.m_modelMng.DeleteDeviceObjects();
	prj.m_terrainMng.DeleteDeviceObjects();
	m_2DRender.DeleteDeviceObjects();
	g_DamageNumMng.DeleteDeviceObjects();
	g_DialogMsg.DeleteDeviceObjects();
	if( g_pBipedMesh )
		g_pBipedMesh->DeleteDeviceObjects();

	g_TextureMng.DeleteDeviceObjects();

	SAFE_DELETE( g_pBipedMesh );		// g_Object3DMng가 파괴되기전에 부를것

//	// 여기서 이것을 따로 불러준 이유는 게임종료시에 Release되지 않은 수를 판정할때 
//	// g_Object3DMng의 파괴자가 늦게 발동되어 누락되기 때문이다.  그래서 여기서 먼저 파괴시켜준다.  결과는 같다.
//	// Destroy를 다른데서 호출하지 말것!
	 g_Object3DMng.DeleteDeviceObjects();
	//m_StrTexture.DeleteDeviceObjects();
#ifdef __PROF
	g_Prof.Show( m_fFPS );
#endif
	if( g_strErrorMsg.IsEmpty() == FALSE )
		Error( "%s", (LPCTSTR)g_strErrorMsg );

	g_SfxMng.DeleteDeviceObjects();
	g_SfxTex.DeleteAll();
	g_SfxObjMng.RemoveAll();
	g_SfxMeshMng.DeleteAll();

	g_Object3DMng.Destroy();	
	CWndNeuz::FreeTileTexture();
#ifdef __IBLIS
	m_texCharIblis.DeleteDeviceObjects();
#endif

#ifdef __Y0325
	m_TextureGauge[0].DeleteDeviceObjects();
	m_TextureGauge[1].DeleteDeviceObjects();
	m_TextureGauge[2].DeleteDeviceObjects();
	m_TextureGauge[3].DeleteDeviceObjects();
	m_TextureGauge[4].DeleteDeviceObjects();

	m_TextureHPGauge[0].DeleteDeviceObjects();
	m_TextureHPGauge[1].DeleteDeviceObjects();
#endif
	
#ifdef __XTURBO
	m_TextureTurboGauge[0].DeleteDeviceObjects();
	m_TextureTurboGauge[1].DeleteDeviceObjects();
#endif
#ifdef __S0504_FLY
	m_TextureCastingGauge[0].DeleteDeviceObjects();
	m_TextureCastingGauge[1].DeleteDeviceObjects();	
#endif // __S0504_FLY

#ifdef __NPP_050308
	m_TexturePackPVP.DeleteDeviceObjects();
#endif // __NPP_050308
	
#ifdef __DUNGEON_1118
	m_TexLoading.DeleteDeviceObjects();
#endif //__DUNGEON_1118

#ifdef __V050322_CACHEQUEST	
	m_texQuestEmoticon.DeleteDeviceObjects();
#endif // __V050322_CACHEQUEST
		return S_OK;
}
// 
// 종료하기 전 객체를 파괴하는 곳
//
HRESULT CNeuzApp::FinalCleanup()
{
	// 다시 알트탭 되게
	::SystemParametersInfo (SPI_SCREENSAVERRUNNING, FALSE, NULL, 0);		// 95, 98, Me면 API를 쓴다.
	
	int i = 0;
for( i = 0; i < 5; i++ )
	{
		if( m_apPlayer[i] )
			m_apPlayer[i]->m_pModel = NULL; 
		SAFE_DELETE( m_apPlayer[i] );
	}
	g_dpCertified.DeleteDPObject();
	g_dpLoginClient.DeleteDPObject();
	g_DPlay.DeleteDPObject();

	/*
	g_dpCertified.DeleteDPObject();
	g_dpLoginClient.DeleteDPObject();
	g_DPlay.DeleteDPObject();
	g_WndMng.DestroyApplet();
	g_Object3DMng.Destroy();	
*/	
	SAFE_DELETE( CParty::m_pPool );
#ifdef __S0920_CHATTING
	SAFE_DELETE( CChatting::m_pPool );
#endif // __S0920_CHATTING
#ifdef __NEWGUILD
#ifdef __GUILDWAR
	g_GuildWarMng.Clear();
#endif	// __GUILDWAR
	g_GuildMng.Clear();
	SAFE_DELETE( CGuildMember::sm_pPool );
	SAFE_DELETE( CGuild::sm_pPool );
#endif	// __NEWGUILD

//	pool
	SAFE_DELETE( CMover::m_pPool );
	SAFE_DELETE( CActionMover::m_pPool );
	SAFE_DELETE( CAIHuman::m_pPool );
	SAFE_DELETE( CAIMonster::m_pPool );
	SAFE_DELETE( CAIClockWorks::m_pPool );
	SAFE_DELETE( CItem::m_pPool );
	SAFE_DELETE( CDamageNum::m_pPool );
	SAFE_DELETE( CSfxGenMoveMark::m_pPool );
	SAFE_DELETE( CSfxGenWaterCircle::m_pPool );
	SAFE_DELETE( CSfxGenNormalDmg01::m_pPool );
	SAFE_DELETE( CSfxModel::m_pPool );
	SAFE_DELETE( CSfxGenRainCircle::m_pPool );
	

	UninitializeNetLib();

	CWndNeuz::FreeTileTexture();

	WeatherAudioV1::Clear();
	CResFile::FreeResource();

	UnInitMilesSound();

#ifdef __REPLACE1213
	SetEvent( m_lti.hFinishLoading );
	CLOSE_THREAD( m_lti.hThread, m_lti.hClose );
	CLOSE_HANDLE( m_lti.hStartLoading );
	CLOSE_HANDLE( m_lti.hFinishLoading );
	CLOSE_HANDLE( m_lti.hWait );
#endif	// __REPLACE1213
	
	g_Option.Save( "neuz.ini" );
 	return S_OK;
}

/*
#include "..\_multimedia\writeAvi.h"
CAVIFile avi( _T( "Capture\\test.avi" ) );
HRESULT CNeuzApp::CaptureBitmap()
{


	IDirect3DSurface8* pDestSurface;
	m_pd3dDevice->GetBackBuffer( 0, D3DBACKBUFFER_TYPE_MONO, &pDestSurface );
	RECT  rcSource[] = {  0,  0,  1024,  768 };
	POINT ptDest[]   = {  0,  0 };





	D3DLOCKED_RECT lockedRect;
	CRect rectIn ( 0, 0, m_d3dsdBackBuffer.Width, m_d3dsdBackBuffer.Height );//cb.bih.biWidth, abs(cb.bih.biHeight) );
	D3DVIEWPORT9 viewport;
	m_pd3dDevice->GetViewport( &viewport );
	//LPBYTE lpData = new BYTE[ viewport.Width * viewport.Height * 3 ];D3DLOCK_DISCARD 

	if( pDestSurface->LockRect( &lockedRect, rectIn, D3DLOCK_READONLY  ) == D3D_OK )// Lock
	{
	//	LPDWORD pWord = (LPDWORD)lockedRect.pBits;
	//	memcpy( bmp.GetData(), pWord, viewport.Width * viewport.Height * 4 );

		//
		//LPWORD pWord = (LPWORD)lockedRect.pBits;

		//for(int y = 0; y < viewport.Height; y++ )
		//{
		//	for(int x = 0; x < viewport.Width; x++)
		//	{
		///		WORD wData = pWord[ y * viewport.Width + x ]; 
		//		// 16 bit color
		//		BYTE byData1 = ( wData & 0xf800 ) >> 8;
		//		BYTE byData2 = ( wData & 0x07e0 ) >> 3;
		//		BYTE byData3 = ( wData & 0x001f ) << 3 ;
		//		DWORD dwOffset = ( y * viewport.Width + x ) * 3;
		//		lpData[ dwOffset + 0 ] = byData3;
		//		lpData[ dwOffset + 1 ] = byData2;
		//		lpData[ dwOffset + 2 ] = byData1;
		//	}
		//}
		//
		


			LPDWORD pWord = (LPDWORD)lockedRect.pBits;
			memcpy( g_bmp.GetData(), pWord, viewport.Width * viewport.Height * 4 );

		pDestSurface->UnlockRect();

	}
	pDestSurface->Release();
	avi.AddFrame( g_bmp );
	//SAFE_DELETE( lpData );
	return S_OK;


	/*
	IDirect3DSurface8* pDestSurface;
	m_pd3dDevice->GetBackBuffer( 0, D3DBACKBUFFER_TYPE_MONO, &pDestSurface );
	D3DLOCKED_RECT lockedRect;
	CRect rectIn ( 0, 0, m_d3dsdBackBuffer.Width, m_d3dsdBackBuffer.Height );//cb.bih.biWidth, abs(cb.bih.biHeight) );

	D3DVIEWPORT9 viewport;
	m_pd3dDevice->GetViewport( &viewport );
	LPBYTE lpData = new BYTE[ viewport.Width * viewport.Height * 3 ];
	ZeroMemory( lpData, viewport.Width * viewport.Height * 3 );
	if( pDestSurface->LockRect( &lockedRect, rectIn, 0 ) == D3D_OK )// Lock
	{
		
		LPWORD pWord = (LPWORD)lockedRect.pBits;
		for(int y = 0; y < viewport.Height; y++ )
		{
			for(int x = 0; x < viewport.Width; x++)
			{
				WORD wData = pWord[ y * viewport.Width + x ]; 
				// 16 bit color
				BYTE byData1 = ( wData & 0xf800 ) >> 8;
				BYTE byData2 = ( wData & 0x07e0 ) >> 3;
				BYTE byData3 = ( wData & 0x001f ) << 3 ;
				DWORD dwOffset = ( y * viewport.Width + x ) * 3;
				lpData[ dwOffset + 0 ] = byData3;
				lpData[ dwOffset + 1 ] = byData2;
				lpData[ dwOffset + 2 ] = byData1;
			}
		}
		pDestSurface->UnlockRect();

		TCHAR szFileName[ 128 ];
		_stprintf( szFileName, _T( "Capture\\%s%06d.bmp" ), m_szCaptureFileName, m_nCaptureCnt );
//	SaveBMP( szFileName, (LPBYTE)lockedRect.pBits, CSize( viewport.Width, viewport.Height ) );
		delete lpData;
		m_nCaptureCnt++;

	}
	pDestSurface->Release();

	return S_OK;
}
*/
// 
// 화면을 랜더링 한다. (출력)
//
#ifdef __IBLIS
CPoint m_ptIblisPos(750,-450);
int m_nIblishPos = 1;
FLOAT m_fIblisBound = 0;
#endif
#ifdef __VCINEMASCOPE
int m_nCinemaScopeCnt = -100;
#endif
HRESULT CNeuzApp::Render()
{
#ifdef __REPLACE1213
	if( m_lti.bLoad )
		return S_OK;
#endif	// __REPALCE1213

	if(m_bActive == FALSE && !m_bSizePreviewRendering)
		return S_FALSE;
	// Clear the viewport
	m_pd3dDevice->Clear(0, NULL, D3DCLEAR_ZBUFFER | D3DCLEAR_TARGET, CWndBase::m_Theme.m_d3dcBackground, 1.0f, 0 ) ;
	if( Render2DBridge::Active() ) Render2DBridge::Clear( CWndBase::m_Theme.m_d3dcBackground );

	//pd3dDevice->Clear(0, NULL, D3DCLEAR_ZBUFFER | D3DCLEAR_TARGET, D3DCOLOR_ARGB( 255, 90, 146, 222 ), 1.0f, 0 ) ;
	//m_pd3dDevice->Clear(0, NULL, D3DCLEAR_ZBUFFER | D3DCLEAR_TARGET, D3DCOLOR_ARGB( 255, 255, 255, 255 ), 1.0f, 0 ) ;
	//m_pd3dDevice->Clear(0, NULL, D3DCLEAR_ZBUFFER | D3DCLEAR_TARGET, D3DCOLOR_ARGB( 255, 0, 0, 0 ), 1.0f, 0 ) ;
	// Begin the scene
	
	if( g_Option.m_nShadow < 2 )		// 높음/중간 만 쉐도우 맵을 만든다.
	{
		CHECK1();
		void RenderShadowMap( LPDIRECT3DDEVICE9 pd3dDevice, CObj **pList, int nMax );
		if( g_pPlayer )
		{
			CWorld *pWorld = g_pPlayer->GetWorld();
			RenderShadowMap( m_pd3dDevice, pWorld->m_aobjCull, pWorld->m_nObjCullSize );
		}
		CHECK2( " Render ShadowMap" );
	}

#ifdef __XGLARE
	// 뽀샤시 옵션이 켜져있으면 렌더타겟에 게임화면을 렌더함.
	if( g_Option.m_nBloom )
	{
		CWorld* pWorld = g_WorldMng.Get();
		if( pWorld && g_pPlayer && g_Glare.m_bActive )
		{
			pWorld->Projection( m_pd3dDevice, g_Glare.m_Src.m_nWidth, g_Glare.m_Src.m_nHeight );
			pWorld->SetCamera( &m_camera );
			g_Glare.m_Src.BeginScene();
			DWORD dwColor = CWorld::GetDiffuseColor();
			m_2DRender.m_pd3dDevice->Clear(0, NULL, D3DCLEAR_ZBUFFER | D3DCLEAR_TARGET, dwColor /*D3DCOLOR_ARGB( 255, 255, 255, 255 )*/, 1.0f, 0 ) ;
			pWorld->RenderBase( m_pd3dDevice, g_WndMng.m_Theme.m_pFontWorld );		// 지형과 오브젝트를 미리 렌더링 해둠.
			g_Glare.m_Src.EndScene();

			g_Glare.Blur( m_pd3dDevice );		// m_Src를 m_Surface[0]에 블러함.
			
		}
	}
#endif // xGlare

	CHECK1();
	if(SUCCEEDED(m_pd3dDevice->BeginScene()))
	{
		CHECK2( "Begin" );
		g_nRenderCnt ++;

		CHECK1();
		g_WndMng.PaintRoot(&m_2DRender);
#ifdef __VCINEMASCOPE
		CRect rect = g_WndMng.GetWndRect();

		CWndDialog* pWndDialog = (CWndDialog*)g_WndMng.GetWndBase( APP_DIALOG );
//		m_nCinemaScopeCnt = 0;
		if( pWndDialog )
		{
			m_2DRender.RenderFillRect( CRect( 0, 0   + m_nCinemaScopeCnt, rect.Width(), 100  + m_nCinemaScopeCnt ), 0xff000000 );
			m_2DRender.RenderFillRect( CRect( 0, 100 + m_nCinemaScopeCnt, rect.Width(), 150 + m_nCinemaScopeCnt ), 0xff000000, 0xff000000, 0x00000000, 0x00000000 );

			m_2DRender.RenderFillRect( CRect( 0, rect.Height() - 100 - m_nCinemaScopeCnt, rect.Width(), rect.Height()      - m_nCinemaScopeCnt ), 0xff000000 );
			m_2DRender.RenderFillRect( CRect( 0, rect.Height() - 150 - m_nCinemaScopeCnt, rect.Width(), rect.Height() - 100 - m_nCinemaScopeCnt ), 0x00000000, 0x00000000, 0xff000000, 0xff000000 );

		}
#endif
		CHECK2( "Render WndMng" );
		
		if( g_WndMng.m_pWndWorld )
			g_WndMng.m_pWndWorld->RenderFocusArrow( CPoint(0,0) );

		// 드래그 아이템 
		if(	CWndBase::m_GlobalShortcut.IsEmpty() == FALSE )
		{
			GET_CLIENT_POINT( GetSafeHwnd(), point );
			if( CWndBase::m_GlobalShortcut.m_pTexture )
				CWndBase::m_GlobalShortcut.m_pTexture->Render( &m_2DRender, CPoint( point.x - 16, point.y - 16 ) );
			else
			{
				int nHeight = m_2DRender.m_pFont->GetMaxHeight() / 2;
				m_2DRender.TextOut( point.x - nHeight , point.y - nHeight, CWndBase::m_GlobalShortcut.m_szString );
			}
		}

		// 툴립 관련 
		g_toolTip.Paint(&m_2DRender);
		m_pd3dDevice->SetRenderState( D3DRS_ZWRITEENABLE, TRUE );

#ifdef __IBLIS
		if( m_ptIblisPos.y < 400 )
		{
			m_ptIblisPos.y += m_nIblishPos;
			m_nIblishPos++;
		}
		m_fIblisBound += 0.05f;
		if( m_fIblisBound >= 3.14159 * 2 )
			m_fIblisBound = 0;
		
//		m_texCharIblis.Render( &m_2DRender, CPoint( m_ptIblisPos.x, m_ptIblisPos.y + ( sin( m_fIblisBound ) * 50 ) ) );
#endif


#ifdef __PROF
//		CHECK1();
//		m_2DRender.TextOut( 600, 120, g_Prof.m_szResult, D3DCOLOR_ARGB( 255, 255, 255, 255 ) );
//		CHECK2( "Prof Text" );
#endif		

#ifdef __DUNGEON_1118
		// 맵이동간에 이미지 로딩출력
		if( m_bTexLoad && m_bTexLoadAlpha )
		{
			m_nTexAlpha -= 6.0f;

			if( m_nTexAlpha < 0 )
			{
				m_nTexAlpha	   = 0;
				m_bTexLoad     = FALSE;
				m_bTexLoadAlpha  = FALSE;
			}

			m_TexLoading.m_size = CSize(FULLSCREEN_WIDTH, FULLSCREEN_HEIGHT);
			m_2DRender.RenderTexture( CPoint(0,0), &m_TexLoading, m_nTexAlpha );
		}
#endif //#ifdef __DUNGEON_1118
			

		CHECK1();
		m_pd3dDevice->EndScene();
		CHECK2( "End" );
	}
#ifdef __XGLARE
	if( g_pPlayer )
	{
		CWorld *pWorld = g_pPlayer->GetWorld();
//		g_Glare.Blur( m_pd3dDevice );
	}
	
//#ifdef __XUZHU
	//#ifdef _DEBUG	
	//	RenderShadowMapInfo( m_pd3dDevice );		// 
#ifdef __XGLARE
//	m_pd3dDevice->BeginScene();
//	if( g_Option.m_nBloom )
//		g_Glare.RenderGlareEffect( m_pd3dDevice );
//		g_Glare.m_Src.RenderNormal( m_pd3dDevice );
	
//	m_pd3dDevice->EndScene();
#endif
	//#endif
//#endif
	
#endif


	return S_OK;
}


void CNeuzApp::DoStart()
{
#ifndef __ONLINE
	if( m_bStart )
	{
//#ifdef __VAMPYRE_TITLE
		g_WndMng.OpenTitle( TRUE );
/*#else
		g_WndMng.OpenField();
		PLAYER player;
		_tcscpy( player.m_szName, _T( "가브리엘라" ) );
		player.m_bySkinSet = 0;//SKINSET_01;
		player.m_byFace = 0;//SKINSET_01;
		player.m_byHairMesh = 0;//HAIRMESH_01;
		player.m_byHairColor = 0;
		player.m_byHeadMesh = 0;//HAIRMESH_01;
#ifdef	__XUZHU
		player.m_bySex = SEX_FEMALE;
		player.m_byJob = JOB_VAGRANT;
//		player.m_byJob = JOB_MAGICIAN;
#else
		player.m_bySex = SEX_FEMALE;
		player.m_byJob = JOB_VAGRANT;
#endif
		player.m_byCostume = 0;
		PlayerSetting( &player );
//#endif
*/
		m_bStart = FALSE;
	}
#endif
}

// 플레이 가능 시간 세팅 
void CNeuzApp::SetLeftTime( long lTimeLeft )
{
#if defined(__THAI24HOUR)
	m_dwTimeLeft = lTimeLeft * 1000;
	m_dwCurTick = timeGetTime();
#endif
}

void CNeuzApp::NotifyLeftMinute( UINT type, int nMin )
{
#if defined(__THAI24HOUR)
	if( type == m_nLeftTimeNotifyStatus )
		return;

	m_nLeftTimeNotifyStatus = type;

	char szBuffer[256];
	sprintf( szBuffer, prj.GetText(TID_GAME_REMAINPLAYTIMEMIN), nMin );
	g_WndMng.OpenMessageBox( szBuffer );
#endif
}

// 태국의 경우 플레이 가능 시간을 표시해 준다.
void CNeuzApp::NotifyLeftTime()
{
#if defined(__THAI24HOUR)

	if( m_dwTimeLeft == 0 )
		return;

	DWORD dw = timeGetTime() - m_dwCurTick;
	if( dw > 1000 ) 
	{
		m_dwCurTick = timeGetTime();

		if( m_dwTimeLeft >= dw )
			m_dwTimeLeft -= dw;
		else
		{
			m_dwTimeLeft = 0;								// 0초는 표시하지 않는다.
			return;
		}

		long lLeftTime = ( m_dwTimeLeft + 500 ) / 1000;		// + 500반올림 
		if( lLeftTime <= 10 )			// 10초 이하 
		{
			char szBuffer[256];
			sprintf( szBuffer, prj.GetText(TID_GAME_REMAINPLAYTIMESEC), lLeftTime );
			//g_WndMng.OpenMessageBox( szBuffer );
			g_WndMng.PutString( szBuffer );
		}
		else if( lLeftTime <= 60 * 15 )	// 15분 이하 
		{
			TRACE("lLeftTime:%d\n", lLeftTime);
			switch( lLeftTime )
			{
			case 60 * 1:
				NotifyLeftMinute( NOTIFY_STATUS_59MIN, 1 );
				break;
			case 60 * 2:
				NotifyLeftMinute( NOTIFY_STATUS_58MIN, 2 );
				break;
			case 60 * 3:
				NotifyLeftMinute( NOTIFY_STATUS_57MIN, 3 );
				break;
			case 60 * 4:
				NotifyLeftMinute( NOTIFY_STATUS_56MIN, 4 );
				break;
			case 60 * 5:
				NotifyLeftMinute( NOTIFY_STATUS_55MIN, 5 );
				break;
			case 60 * 10:
				NotifyLeftMinute( NOTIFY_STATUS_50MIN, 10 );
				break;
			case 60 * 15:
				NotifyLeftMinute( NOTIFY_STATUS_45MIN, 15 );
				break;
			}
		}
	}
#endif
}

//
// Frame을 움직인다. 기존의 Process와 같은 역할 
//
extern int		g_nItemDelay;		// 땜빵.
int g_nMoonEventKind = 0;
int g_nMoonVisualKind = 0;
DWORD g_dwMoonEventEndTick = 0;
static DWORD g_dwMoonVisualChangeTick = 0;
static float g_fMoonVisualFrom = 0.0f;
static float g_fMoonVisualTo = 0.0f;

float GetMoonVisualBlend()
{
    const DWORD elapsed = GetTickCount() - g_dwMoonVisualChangeTick;
    return MoonVisualRestoreV1::Blend(g_fMoonVisualFrom,g_fMoonVisualTo,elapsed);
}

void SetMoonEventKind( int kind )
{
    if( kind == g_nMoonEventKind ) return;
    g_fMoonVisualFrom = GetMoonVisualBlend();
    g_fMoonVisualTo = kind ? 1.0f : 0.0f;
    g_dwMoonVisualChangeTick = GetTickCount();
    if( kind )
    {
        g_nMoonVisualKind = kind;
    }
    g_nMoonEventKind = kind;
}

DWORD g_dwMoonVisualEpoch=0;
void ResetMoonVisual()
{
    ++g_dwMoonVisualEpoch;
    g_nMoonEventKind=g_nMoonVisualKind=0;
    g_dwMoonEventEndTick=0;
    g_fMoonVisualFrom=g_fMoonVisualTo=0.0f;
    g_dwMoonVisualChangeTick=GetTickCount();
}

HRESULT CNeuzApp::FrameMove()
{
#ifdef __VOICE_CONTROL_V1
    g_DPlay.SetVoicePushToTalk(g_pPlayer && GetForegroundWindow()==GetSafeHwnd() &&
        (GetAsyncKeyState(VK_RCONTROL)&0x8000));
    SetMusicOutputSuppressed(GetForegroundWindow()!=GetSafeHwnd() ||
        g_DPlay.GetVoiceState()==VoiceNeuzRelayWorker::Active);
#else
    SetMusicOutputSuppressed(GetForegroundWindow()!=GetSafeHwnd());
#endif
    // Reflect the active character in the native window title; reset on logout.
    static CString previousWindowTitle;
    CString windowTitle = _T("FLYFF");
    if( g_pPlayer && g_pPlayer->GetName() && g_pPlayer->GetName()[0] )
    {
        windowTitle += _T(" - ");
        windowTitle += g_pPlayer->GetName();
    }
    if( windowTitle != previousWindowTitle )
    {
        ::SetWindowText( GetSafeHwnd(), windowTitle );
        previousWindowTitle = windowTitle;
    }
//	if( CObject3D::IsAnimateFile( MakePath(DIR_MODEL, "Obj_MaFlHo01.o3d") ) )
//	{
//		int a = 0;
//	}

#ifdef __VCINEMASCOPE
	CWndDialog* pWndDialog = (CWndDialog*)g_WndMng.GetWndBase( APP_DIALOG );

	if( pWndDialog )
	{
		if( m_nCinemaScopeCnt < 0 )
			m_nCinemaScopeCnt += 2;
	}
	else
		m_nCinemaScopeCnt = -150;
#endif

	if( g_nItemDelay > 0 )
		g_nItemDelay --;
	g_tmCurrent = timeGetTime();		// 전역으로 사용할 현재 시간.
	g_nProcessCnt ++;
    // Local visual timeout only; the server remains authoritative for rates.
    if(MoonVisualRestoreV1::Expired(g_nMoonEventKind,GetTickCount(),g_dwMoonEventEndTick))
        SetMoonEventKind(0);
	if( GetMoonVisualBlend() > 0.5f || g_GameTimer.m_nHour >= 21 || g_GameTimer.m_nHour <= 6 )
		::SetNight( TRUE );
	else
		::SetNight( FALSE );

	DoStart();

	NotifyLeftTime();

#ifdef __ONLINE
//	recv
	CHECK1();
	g_DPlay.ReceiveMessage();
	g_DPlay.SendSnapshot();

#ifdef __J0518
	g_DPlay.FlushPlayerAngle();
#endif	// __J0518
	g_dpLoginClient.ReceiveMessage();
	g_dpCertified.ReceiveMessage();
	CHECK2( "Receive" );
#endif	// __ONLINE


//	return S_OK;
#ifdef __ONLINE
	if( m_dwTempMessage )
	{
		CWndBase* pWndBase;
		if( m_timerConnect.TimeOut() )
		{
			m_dwTempMessage = 0;
			pWndBase = g_WndMng.GetWndBase( APP_SELECT_CHAR );
			if( pWndBase )
			{
				((CWndSelectChar*)pWndBase)->Connected();
				goto NEXT;
			}
		}
	}
#else
	// 임시로 서버로부터 연결 메시지가 날아온 것 처럼 처리
	if( m_dwTempMessage )
	{
		if( m_timerConnect.TimeOut() )
		{
			CWndBase* pWndBase;
			m_dwTempMessage = 0;
			pWndBase = g_WndMng.GetWndBase( APP_LOGIN );
			if( pWndBase )
			{
				((CWndLogin*)pWndBase)->Connected( 0 );
				goto NEXT;
			}
			pWndBase = g_WndMng.GetWndBase( APP_SELECT_SERVER );
			if( pWndBase )
			{
				((CWndSelectServer*)pWndBase)->Connected();
				goto NEXT;
			}
			pWndBase = g_WndMng.GetWndBase( APP_SELECT_CHAR );
			if( pWndBase )
			{
				((CWndSelectChar*)pWndBase)->Connected();
				goto NEXT;
			}
			pWndBase = g_WndMng.GetWndBase( APP_CREATE_CHAR );
			if( pWndBase )
			{
				((CWndCreateChar*)pWndBase)->Connected();
				goto NEXT;
			}
		}
	}
#endif
	if( g_pBipedMesh )
		g_pBipedMesh->FrameMove();
	//CWndBase::m_Theme.m_bNudeSkin = g_WndMng.IsTitle(); 
	g_WndMng.Process(); // 실제적인 월드와 캐릭터 컨트롤 인터페이스는 CWndWorld::Process가 처리함 

NEXT:
	if( g_WndMng.IsTitle() == TRUE )
		CWndBase::m_Theme.FrameMove();
	GET_CLIENT_POINT( GetSafeHwnd(), point );
	g_toolTip.Process( point, &m_2DRender );
	g_DamageNumMng.Process();
	g_GameTimer.Compute();
	ProcessFadeMusic();
    {
        CWorld* w=g_pPlayer?g_pPlayer->GetWorld():NULL;
        bool outdoors=w!=NULL && !g_WndMng.IsTitle();
#ifdef __DUNGEON_1118
        if(w&&w->m_bIsIndoor)outdoors=false;
#endif
        WeatherAudioV1::Update(GetSafeHwnd(),outdoors,g_Environment.Visual(),g_Environment.Kind(),
            g_nMoonVisualKind,GetMoonVisualBlend(),g_Option.m_fEffectVolume,g_Option.m_fBGMVolume);
    }
	CalcUPS();
	g_Object3DMng.Process();
	g_ScreenEffect.Process();

#ifdef __CLIENT
    D3DXVECTOR3 vEmitterPostion( 0.0f, 0.0f, 0.f );
//	g_Particle.Update();
//	g_Particle2.Update2();
	g_ParticleMng.Process();
	g_TailEffectMng.Process();

//*	
//#ifdef __CHARGEDITEM0728
#if defined(__CHARGEDITEM0728) || defined(__WEB_GM_HELP1201)
	if( g_WndMng.GetWndBase(APP_WEBBOX) )
	{
//#ifdef __MAINSERVER
			CWebBox::GetInstance()->Process( GetSafeHwnd(), m_hInstance
				, m_szAccount
				, CMover::GetActiveMover()? CMover::GetActiveMover()->m_idPlayer: 0
				, m_dwSys );
//#endif
	}
/**/
#endif//__CHARGEDITEM0728

#endif //__CLIENT
	
	if( m_bQuit )
	{
		if( g_pPlayer == NULL )
		{
			::PostMessage( g_Neuz.GetSafeHwnd(), WM_CLOSE, TRUE, 0 );
		}
		else
		if( m_timerQuit.IsTimeOut() )
		{
			::PostMessage( g_Neuz.GetSafeHwnd(), WM_CLOSE, TRUE, 0 );
		}
	}
	return S_OK;
}
#ifndef __ONLINE
// for client
#include "defineObj.h"
void CNeuzApp::PlayerSetting( LPPLAYER lpPlayer )
{
	// 플레이어 세팅 
	// 기본 정보 세팅
	g_pPlayer = new CMover;
	CObj::SetActiveObj( g_pPlayer );
	g_pPlayer->m_bPlayer = TRUE;
	//_tcscpy( g_pPlayer->m_szName, lpPlayer->m_szName );
	g_pPlayer->SetSex( lpPlayer->m_bySex );
	g_pPlayer->m_dwSkinSet = lpPlayer->m_bySkinSet;
	g_pPlayer->m_dwHairMesh = lpPlayer->m_byHairMesh;
	g_pPlayer->m_dwHairColor = lpPlayer->m_byHairColor;
	g_pPlayer->m_dwHeadMesh = lpPlayer->m_byHeadMesh;
	g_pPlayer->m_nJob = lpPlayer->m_byJob;

	g_pPlayer->m_pActMover->ClearState();
	g_pPlayer->m_nHitPoint = 100;

	if( g_pPlayer->GetSex() == SEX_FEMALE )
#ifdef __PROMOTION
		g_pPlayer->SetIndex( m_pd3dDevice, MI_FEMALETEST, TRUE );
#else
		g_pPlayer->SetIndex( m_pd3dDevice, MI_FEMALE, TRUE );
#endif
	else
		g_pPlayer->SetIndex( m_pd3dDevice, MI_MALE, TRUE );
	g_pPlayer->SetMotion( 0 );

	// 아이템 추가 
	int i = 0;
for( i = 0; i < MAX_BEGINITEM; i++ )
	{
		LPBEGINITEM lpBeginItem = &prj.m_jobItem[ lpPlayer->m_byJob ].beginItem[ i ];
		if( lpBeginItem->dwItemId != NULL_ID )
		{
			switch( lpBeginItem->dwItemType )
			{
				case ITYPE_ITEM:
					{
						CItemElem itemElem;
						itemElem.m_dwItemId		= lpBeginItem->dwItemId;
						itemElem.m_nItemNum		= lpBeginItem->dwNum;
						g_pPlayer->AddItem( &itemElem );
						break;
					}
				case ITYPE_CARD:
					{
						CCardElem cardElem;
						cardElem.m_dwItemId		= lpBeginItem->dwItemId;
						g_pPlayer->AddItem( &cardElem );
						break;
					}
				case ITYPE_CUBE:
					{
						CCubeElem cubeElem;
						cubeElem.m_dwItemId		= lpBeginItem->dwItemId;
						g_pPlayer->AddItem( &cubeElem );
						break;
					}
			}
		}
	}
	CItemElem* pItemElem;
	for( i = 0; i < MAX_BEGINEQUIP; i++ )
	{
		DWORD dwEquip = prj.m_jobItem[ lpPlayer->m_byJob ].adwMale[ i ][ lpPlayer->m_bySex ];
		if( dwEquip != NULL_ID )
		{
			ItemProp* pItemProp = prj.GetItemProp( dwEquip );
//			원래는 배열을 선언해야 하지만(anId, anNum),
//			장비의 경우 합쳐지는 것이 없으므로 하나만 선언해 포인터를 넘긴다.
			BYTE nId, nCount;
#ifdef __ITEMNUM1025
			short nNum;
#else	// __ITEMNUM1025
			BYTE nNum;
#endif	// __ITEMNUM1025
			//BYTE anId[32], anNum[32], nCount;
			CItemElem itemElem;
			itemElem.m_dwItemId		= dwEquip;
			itemElem.m_nItemNum		= 1;
			g_pPlayer->m_Inventory.Add( &itemElem, &nId, &nNum, &nCount );
			pItemElem	= (CItemElem*)g_pPlayer->GetItemId( ITYPE_ITEM, (DWORD)nId );
			g_pPlayer->DoEquip( pItemElem, TRUE );
		}
	}
	g_pPlayer->UpdateParts();
	// 맵을 오픈 
	g_WorldMng.Open( m_pd3dDevice, m_szWorld );
	//g_WorldMng()->m_dwWorldID = WI_WORLD_MADRIGAL;
	g_WorldMng()->RestoreDeviceObjects( m_pd3dDevice );
	// 플레이어를 중심으로 맵 읽기        
	g_WorldMng()->SetCamera( &m_camera );

#ifdef	__XUZHUPOS
	{
	g_pPlayer->m_Inventory.Add( II_RID_RID_STI_BROOM, 1 );
	g_pPlayer->m_Inventory.Add( II_ARM_ARM_SHI_BUCKLER, 1 );
	g_pPlayer->m_Inventory.Add( II_WEA_WAN_GLASS, 1 );
	g_pPlayer->m_Inventory.Add( II_WEA_SWO_WOODEN, 1 );
//	pItemElem->m_nItemNum = 1;
	}
	//	g_pPlayer->SetPos( D3DXVECTOR3( 139.0f, 33.262f, 101.0f ) );	// 속도 테스트용
	LPREGIONELEM lpRegionElem =	g_WorldMng()->GetRandomBeginPos();
	g_pPlayer->SetPos( lpRegionElem->m_vPos );
//	g_pPlayer->SetPos( D3DXVECTOR3(3000.0f, 0, 1550.0f) );
	g_WorldMng()->ReadWorld( g_pPlayer->GetPos() );

//	g_pPlayer->SetPos( D3DXVECTOR3( 2940.780f, 27.262f, 2709.340f ) );	// 속도 테스트용
//	g_pPlayer->SetPos( D3DXVECTOR3( 2556.0f, 8.0f, 2570.340f ) );	// 충돌 테스트용
//	g_pPlayer->SetPos( D3DXVECTOR3( 3006.0f, 26.0f, 2758.340f ) );	// 충돌 테스트용
	g_pPlayer->SetAngle( 292 );
	g_Grp3D.SetDevice( m_pd3dDevice );
#else
	// 좌표 세팅 
//#if MPU == 4
	//LPREGIONELEM lpRegionElem =	g_WorldMng()->GetBeginPos();
	LPREGIONELEM lpRegionElem =	g_WorldMng()->GetRandomBeginPos();
	g_pPlayer->SetPos( lpRegionElem->m_vPos );
	//g_pPlayer->SetPos( D3DXVECTOR3( 512.0f * 20, 0, 512.0f * 20) );
	g_pPlayer->m_dwAuthorization = AUTH_ADMINISTRATOR;
	g_WorldMng()->ReadWorld( g_pPlayer->GetPos() );

	//g_pPlayer->SetPos( D3DXVECTOR3( 80.0f, 10.0f, 80.0f ) );
	//g_pPlayer->SetPos( D3DXVECTOR3( 2521.0f, 10.0f, 2620.0f ) );
//#else
//	g_pPlayer->SetPos( D3DXVECTOR3( 250.0f, 10.0f, 250.0f ) );
//#endif
#endif
	// 플레이어 추가 ( 반드시 맵을 읽은 후에 추가가 되어야 한다. )
	g_WorldMng()->AddObj( g_pPlayer, TRUE ); 
	StopMusic();
	//PlayMusic( BGM_TOWN1 );
	//CWndWorld* pWndWorld = (CWndWorld*)g_WndMng.GetWndBase( APP_WORLD );
	//if( pWndWorld ) 
	{
		//pWndWorld->Projection( D3DDEVICE );
		m_camera.m_vPos = g_pPlayer->GetPos();
		//m_camera.m_vPos2 = g_pPlayer->GetPos();
		m_camera.Process( D3DDEVICE );
		m_camera.Transform( D3DDEVICE, g_WorldMng.Get() );
		if( g_pPlayer && g_pPlayer->m_pActMover->IsFly() )
			m_camera.Unlock();
		else
			m_camera.Lock();
		g_Neuz.m_camera.Reset();
		
	}
}
#endif 

#ifdef __USE_NPROTECT
bool CALLBACK NPGameMonCallback( DWORD dwMsg, DWORD dwArg )
{
	if( g_Neuz.m_strArray.GetSize() == 0 )
		return false;

	bool bAppExit	= false;

	TCHAR msg[128];
	LPCTSTR lpszMsg	= NULL;

	switch (dwMsg)
	{
#ifdef __CSAUTH2
		case NPGAMEMON_CHECK_CSAUTH2:
			{
				GG_AUTH_DATA AuthData;
				memcpy( &AuthData, (PVOID)dwArg, sizeof(GG_AUTH_DATA) );
				// 서버로 인증 패킷을 전송
				BEFORESENDSOLE( ar, PACKETTYPE_AUTHQUERY, DPID_UNKNOWN );
				ar.Write( (void*)&AuthData, sizeof(GG_AUTH_DATA) );
				SEND( ar, &g_dpLoginClient, DPID_SERVERPLAYER );
				return true;
			}
#endif	// __CSAUTH2
		case NPGAMEMON_COMM_ERROR:
		case NPGAMEMON_COMM_CLOSE:
			bAppExit	= true;
			return false;
		case NPGAMEMON_INIT_ERROR:
			bAppExit	= true;
			wsprintf( msg, g_Neuz.m_strArray.GetAt(17), dwArg );
			//wsprintf( msg, "게임가드 초기화 에러 : %lu", dwArg );
			lpszMsg	= msg;
			break;
		case NPGAMEMON_SPEEDHACK:
			bAppExit	= true;
			lpszMsg	= g_Neuz.m_strArray.GetAt(18);
			//lpszMsg	= "스피드핵이 감지되었습니다.";
			break;
		case NPGAMEMON_GAMEHACK_KILLED:
			bAppExit = true;
			lpszMsg	= g_Neuz.m_strArray.GetAt(19);
			//lpszMsg	= "게임핵이 발견되었습니다.";
			break;
		case NPGAMEMON_GAMEHACK_DETECT:
			bAppExit = true;
			lpszMsg = g_Neuz.m_strArray.GetAt(20);
			//lpszMsg = "게임핵이 발견되었습니다.";
			break;
		case NPGAMEMON_GAMEHACK_DOUBT:
			bAppExit = true;
			lpszMsg = g_Neuz.m_strArray.GetAt(21);
			//lpszMsg = "게임이나 게임가드가 변조되었습니다.";
			break;
	}
	if (lpszMsg)
		MessageBox( g_Neuz.GetSafeHwnd(), lpszMsg, "nProtect GameGuard", MB_OK );

	if (bAppExit)
	{
#ifndef __NPROTECT_VER
		PostMessage( g_Neuz.GetSafeHwnd(), WM_CLOSE, TRUE, 0 );
#else	// __NPROTECT_VER
#if	__NPROTECT_VER == 3
		ExitProcess( -1 );
#elif __NPROTECT_VER == 2
		PostMessage( g_Neuz.GetSafeHwnd(), WM_CLOSE, TRUE, 0 );
#endif	// __NPROTECT_VER
#endif	// __NPROTECT_VER
		return false;
	}

    return true;
}
#endif	// __USE_NPROTECT

#ifdef __REPLACE1213
UINT CNeuzApp::_LoadThread( LPVOID pParam )
{
	CNeuzApp* pApp	= (CNeuzApp*)pParam;
	pApp->LoadThread();
	return 0;
}

void CNeuzApp::LoadThread( void )
{
	HANDLE lpHandles[2];
	lpHandles[0]	= m_lti.hClose;
	lpHandles[1]	= m_lti.hStartLoading;

	while( WaitForMultipleObjects( 2, lpHandles, FALSE, INFINITE ) != WAIT_OBJECT_0 )
	{
		while( WaitForSingleObject( m_lti.hFinishLoading, 0 ) == WAIT_TIMEOUT )
		{
			HRESULT hr;
//			hr = m_pd3dDevice->Clear(0, NULL, D3DCLEAR_ZBUFFER | D3DCLEAR_TARGET, CWndBase::m_Theme.m_d3dcBackground, 1.0f, 0 ) ;

			static int i, j;

			TRACE( "Render0, %d\n", ++i );
			if(SUCCEEDED(m_pd3dDevice->BeginScene()))
			{
				// render
				BOOL bFlag = m_2DRender.RenderTexture( CPoint(0,0), &m_TexLoading, m_nTexAlpha );
				TRACE( "Render1, %d Success, %d\n ", ++j, bFlag );
			}
			hr = m_pd3dDevice->EndScene();

			hr = m_pd3dDevice->Present( NULL, NULL, NULL, NULL );
			
		}
		SetEvent( m_lti.hWait );
		TRACE( "Thread Exit - CNeuzApp::LoadThread()\n" );
	}
}
#endif	// __REPLACE1213