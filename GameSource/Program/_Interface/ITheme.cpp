// Theme.cpp: implementation of the CWndBase class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "../../Modernization/DirectX12/neuz/Render2DBridge.h"   // DirectX 12 UI preview (-renderer=d3d12)
//#include  "version.h"
#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

char		g_szVersion[128];	// file scope global
//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CTheme::CTheme()
{
	m_pVBTexture = NULL;
	m_pVBGauge = NULL;
	m_bNudeSkin = FALSE;
	//m_pActiveDesktop = NULL;
	//m_pd3dsdBackBuffer = NULL;
	m_pd3dDevice =NULL;

	m_pFontStatus = NULL;

//	m_pFontAPICaption = NULL;
//	m_pFontAPITitle = NULL; 
}
CTheme::~CTheme()
{
	DeleteTheme();
}
BOOL CTheme::LoadTheme( LPDIRECT3DDEVICE9 pd3dDevice, LPCTSTR lpszFileName)
{
	m_pd3dDevice = pd3dDevice;

	//DeleteTheme();

	CScanner scanner;
	if(scanner.Load( MakePath( DIR_THEME, lpszFileName ) )==FALSE)
		return FALSE;

	scanner.GetToken(); // subject or FINISHED
	while(scanner.tok!=FINISHED)
	{
		if( scanner.Token == "m_d3dcBackground" )
		{
			scanner.GetToken();
			m_d3dcBackground = scanner.GetHex();
		}
		else
		if( scanner.Token == "m_texWallPaper" )
		{
			scanner.GetToken();
			scanner.GetToken();

			/*
			CString strDir = "Theme\\";
			
			switch( CWndBase::m_resMng.m_nLanguage )
			{
				case LANG_KOR:
					strDir += "Korean\\";
					break;
				case LANG_ENG:
					strDir += "English\\";
					break;
				case LANG_JAP:
					strDir += "Japanese\\";
					break;
				case LANG_CHI:
					strDir += "Chinese\\";
					break;
				case LANG_THA:
					strDir += "Thailand\\";
					break;
				case LANG_TWN:
					strDir += "Taiwan\\";
					break;
			}
			
			m_texWallPaper.LoadTexture( m_pd3dDevice, MakePath( strDir, scanner.token ), 0xff0000 );
			*/
#ifndef __DAISY
			m_texWallPaper.LoadTexture( m_pd3dDevice, MakePath( "Theme\\", prj.m_nLanguage, scanner.token ), 0xff0000 );
#endif
			m_texWndPaper.LoadTexture( m_pd3dDevice, MakePath( DIR_THEME, "WindField.bmp" ), 0xff0000 );
			//m_texWndPaper.LoadTexture( m_pd3dDevice, MakePath( DIR_THEME, "바람부는 들판2.bmp" ), 0xff0000 );
			//m_texWndPaper.LoadTexture( m_pd3dDevice, MakePath( DIR_THEME, "BD1Fcentertile2.tga" ), 0xff0000 );
			//m_texWndPaper.LoadTexture( m_pd3dDevice, MakePath( DIR_THEME, "붉은 꽃.bmp" ), 0xff0000 );
			//m_texWndPaper.LoadTexture( m_pd3dDevice, MakePath( DIR_THEME, "비누 방울.bmp" ), 0xff0000 );
		}	
		else
		if( scanner.Token == "m_dwWallPaperType" )
		{
			scanner.GetToken();
			m_dwWallPaperType = scanner.GetNumber();
		}
		scanner.GetToken();
	}
#ifndef __DAISY
	if( g_Option.m_nLanguage == LANG_KOR )
#endif
	{
		CD3DFont* pFont;
		// 폰트 로드 생성 
		pFont = new CD3DFont( _T("gulim"), 9 );//, D3DFONT_BOLD );
		//pFont->m_nOutLine = 3;
		m_mapFont.SetAt( _T( "gulim9"), pFont );
		
		pFont = new CD3DFont( _T("gulim"), 8 );//, D3DFONT_BOLD );
		//pFont->m_nOutLine = 3;
		m_mapFont.SetAt( _T( "gulim8"), pFont );
		
		pFont = new CD3DFont( _T("Arial Black"), 9);//, D3DFONT_BOLD );
		//pFont = new CD3DFont( _T("gulim"), 9 );//, D3DFONT_BOLD );
		pFont->m_nOutLine = 2;
		pFont->m_dwColor = 0xffffffff;
		pFont->m_dwBgColor = D3DCOLOR_ARGB( 255, 217, 91, 51);
		m_mapFont.SetAt( _T( "Arial Black9"), pFont );
		
		pFont = new CD3DFont( _T("Arial Black"), 9);//, D3DFONT_BOLD );
		//pFont = new CD3DFont( _T("gulim"), 9 );//, D3DFONT_BOLD );
		pFont->m_nOutLine = 2;
		pFont->m_dwColor = 0xffffffff;
		pFont->m_dwBgColor = D3DCOLOR_ARGB( 255, 60, 60, 60 );
		m_mapFont.SetAt( _T( "FontWorld"), pFont );
		
		pFont = new CD3DFont( _T("가을체"), 15 );//, D3DFONT_BOLD );
		pFont->m_nOutLine = 2;
		pFont->m_dwColor = D3DCOLOR_ARGB( 255, 255, 255, 255);
		pFont->m_dwBgColor = D3DCOLOR_ARGB( 255, 40, 100, 220 );
		pFont->m_dwFlags = D3DFONT_FILTERED;
		m_mapFont.SetAt( _T( "gulim20"), pFont );

		/*
		m_pFontAPICaption = new CD3DFontAPI( _T("휴먼매직체"), rectClient.Width() / 50 );//, D3DFONT_BOLD );
		m_pFontAPICaption->m_nOutLine = 2;
		m_pFontAPICaption->m_dwColor = D3DCOLOR_ARGB( 255, 255, 255, 255);
		m_pFontAPICaption->m_dwBgColor = D3DCOLOR_ARGB( 255, 40, 100, 220 );
		m_pFontAPICaption->m_dwFlags = D3DFONT_FILTERED;
		m_pFontAPICaption->InitDeviceObjects( m_pApp->m_pd3dDevice );

		m_pFontAPITitle = new CD3DFontAPI( _T("휴먼매직체"), rectClient.Width() / 20 );//, D3DFONT_BOLD );
		m_pFontAPITitle->m_nOutLine = 2;
		m_pFontAPITitle->m_dwColor = D3DCOLOR_ARGB( 255, 255, 255, 255);
		m_pFontAPITitle->m_dwBgColor = D3DCOLOR_ARGB( 255, 40, 100, 220 );
		m_pFontAPITitle->m_dwFlags = D3DFONT_FILTERED;
		m_pFontAPITitle->InitDeviceObjects( m_pApp->m_pd3dDevice );
		*/
	}
#ifndef __DAISY
	else	
	if( g_Option.m_nLanguage == LANG_JAP )
	{
		CD3DFont* pFont;
		// 폰트 로드 생성 
		pFont = new CD3DFont( _T("MS Gothic"), 9 );//, D3DFONT_BOLD );
		//pFont->m_nOutLine = 3;
		m_mapFont.SetAt( _T( "gulim9"), pFont );
		
		pFont = new CD3DFont( _T("MS Gothic"), 8 );//, D3DFONT_BOLD );
		//pFont->m_nOutLine = 3;
		m_mapFont.SetAt( _T( "gulim8"), pFont );
		
		pFont = new CD3DFont( _T("MS Gothic"), 9);//, D3DFONT_BOLD );
		pFont->m_nOutLine = 2;
		pFont->m_dwColor = 0xffffffff;
		pFont->m_dwBgColor = D3DCOLOR_ARGB( 255, 217, 91, 51);
		m_mapFont.SetAt( _T( "Arial Black9"), pFont );
		
		pFont = new CD3DFont( _T("MS Gothic"), 9);//, D3DFONT_BOLD );
		pFont->m_nOutLine = 2;
		pFont->m_dwColor = 0xffffffff;
		pFont->m_dwBgColor = D3DCOLOR_ARGB( 255, 60, 60, 60 );
		m_mapFont.SetAt( _T( "FontWorld"), pFont );
		
		pFont = new CD3DFont( _T("MS Gothic"), 15 );//, D3DFONT_BOLD );
		pFont->m_nOutLine = 2;
		pFont->m_dwColor = D3DCOLOR_ARGB( 255, 255, 255, 255);
		pFont->m_dwBgColor = D3DCOLOR_ARGB( 255, 40, 100, 220 );
		pFont->m_dwFlags = D3DFONT_FILTERED;
		m_mapFont.SetAt( _T( "gulim20"), pFont );

		/*
		m_pFontAPICaption = new CD3DFontAPI( _T("휴먼매직체"), rectClient.Width() / 50 );//, D3DFONT_BOLD );
		m_pFontAPICaption->m_nOutLine = 2;
		m_pFontAPICaption->m_dwColor = D3DCOLOR_ARGB( 255, 255, 255, 255);
		m_pFontAPICaption->m_dwBgColor = D3DCOLOR_ARGB( 255, 40, 100, 220 );
		m_pFontAPICaption->m_dwFlags = D3DFONT_FILTERED;
		m_pFontAPICaption->InitDeviceObjects( m_pApp->m_pd3dDevice );

		m_pFontAPITitle = new CD3DFontAPI( _T("휴먼매직체"), rectClient.Width() / 20 );//, D3DFONT_BOLD );
		m_pFontAPITitle->m_nOutLine = 2;
		m_pFontAPITitle->m_dwColor = D3DCOLOR_ARGB( 255, 255, 255, 255);
		m_pFontAPITitle->m_dwBgColor = D3DCOLOR_ARGB( 255, 40, 100, 220 );
		m_pFontAPITitle->m_dwFlags = D3DFONT_FILTERED;
		m_pFontAPITitle->InitDeviceObjects( m_pApp->m_pd3dDevice );
		*/
	}
#endif
#ifndef __DAISY
	else	
	if( g_Option.m_nLanguage == LANG_THA )
	{
		CD3DFont* pFont;
		// 폰트 로드 생성 
		pFont = new CD3DFont( _T("MS Sans Serif"), 9 );//, D3DFONT_BOLD );
		//pFont->m_nOutLine = 3;
		m_mapFont.SetAt( _T( "gulim9"), pFont );
		
		pFont = new CD3DFont( _T("MS Sans Serif"), 8 );//, D3DFONT_BOLD );
		//pFont->m_nOutLine = 3;
		m_mapFont.SetAt( _T( "gulim8"), pFont );
		
		pFont = new CD3DFont( _T("MS Sans Serif"), 9);//, D3DFONT_BOLD );
		pFont->m_nOutLine = 2;
		pFont->m_dwColor = 0xffffffff;
		pFont->m_dwBgColor = D3DCOLOR_ARGB( 255, 217, 91, 51);
		m_mapFont.SetAt( _T( "Arial Black9"), pFont );
		
		pFont = new CD3DFont( _T("MS Sans Serif"), 9);//, D3DFONT_BOLD );
		pFont->m_nOutLine = 2;
		pFont->m_dwColor = 0xffffffff;
		pFont->m_dwBgColor = D3DCOLOR_ARGB( 255, 60, 60, 60 );
		m_mapFont.SetAt( _T( "FontWorld"), pFont );
		
		pFont = new CD3DFont( _T("MS Sans Serif"), 13 );//, D3DFONT_BOLD );
		pFont->m_nOutLine = 2;
		pFont->m_dwColor = D3DCOLOR_ARGB( 255, 255, 255, 255);
		pFont->m_dwBgColor = D3DCOLOR_ARGB( 255, 40, 100, 250 );
		pFont->m_dwFlags = D3DFONT_FILTERED;
		m_mapFont.SetAt( _T( "gulim20"), pFont );

		/*
		m_pFontAPICaption = new CD3DFontAPI( _T("휴먼매직체"), rectClient.Width() / 50 );//, D3DFONT_BOLD );
		m_pFontAPICaption->m_nOutLine = 2;
		m_pFontAPICaption->m_dwColor = D3DCOLOR_ARGB( 255, 255, 255, 255);
		m_pFontAPICaption->m_dwBgColor = D3DCOLOR_ARGB( 255, 40, 100, 220 );
		m_pFontAPICaption->m_dwFlags = D3DFONT_FILTERED;
		m_pFontAPICaption->InitDeviceObjects( m_pApp->m_pd3dDevice );

		m_pFontAPITitle = new CD3DFontAPI( _T("휴먼매직체"), rectClient.Width() / 20 );//, D3DFONT_BOLD );
		m_pFontAPITitle->m_nOutLine = 2;
		m_pFontAPITitle->m_dwColor = D3DCOLOR_ARGB( 255, 255, 255, 255);
		m_pFontAPITitle->m_dwBgColor = D3DCOLOR_ARGB( 255, 40, 100, 220 );
		m_pFontAPITitle->m_dwFlags = D3DFONT_FILTERED;
		m_pFontAPITitle->InitDeviceObjects( m_pApp->m_pd3dDevice );

  */
	}
#endif
#ifndef __DAISY
	else
	if( g_Option.m_nLanguage == LANG_TWN )
	{
		CD3DFont* pFont;
		// 폰트 로드 생성 
		pFont = new CD3DFont( _T("MingLiU"), 9 );//, D3DFONT_BOLD );
		//pFont->m_nOutLine = 3;
		m_mapFont.SetAt( _T( "gulim9"), pFont );
		
		pFont = new CD3DFont( _T("MingLiU"), 8 );//, D3DFONT_BOLD );
		//pFont->m_nOutLine = 3;
		m_mapFont.SetAt( _T( "gulim8"), pFont );
		
		pFont = new CD3DFont( _T("MingLiU"), 9);//, D3DFONT_BOLD );
		pFont->m_nOutLine = 2;
		pFont->m_dwColor = 0xffffffff;
		pFont->m_dwBgColor = D3DCOLOR_ARGB( 255, 217, 91, 51);
		m_mapFont.SetAt( _T( "Arial Black9"), pFont );
		
		pFont = new CD3DFont( _T("MingLiU"), 9);//, D3DFONT_BOLD );
		pFont->m_nOutLine = 2;
		pFont->m_dwColor = 0xffffffff;
		pFont->m_dwBgColor = D3DCOLOR_ARGB( 255, 60, 60, 60 );
		m_mapFont.SetAt( _T( "FontWorld"), pFont );
		
		pFont = new CD3DFont( _T("MingLiU"), 13 );//, D3DFONT_BOLD );
		pFont->m_nOutLine = 2;
		pFont->m_dwColor = D3DCOLOR_ARGB( 255, 255, 255, 255);
		pFont->m_dwBgColor = D3DCOLOR_ARGB( 255, 40, 100, 250 );
		pFont->m_dwFlags = D3DFONT_FILTERED;
		m_mapFont.SetAt( _T( "gulim20"), pFont );
	}			
	else	
	if( g_Option.m_nLanguage == LANG_CHI )
	{
		CD3DFont* pFont;
		// 폰트 로드 생성 
		pFont = new CD3DFont( _T("MingLiU"), 9 );//, D3DFONT_BOLD );
		//pFont->m_nOutLine = 3;
		m_mapFont.SetAt( _T( "gulim9"), pFont );
		
		pFont = new CD3DFont( _T("MingLiU"), 8 );//, D3DFONT_BOLD );
		//pFont->m_nOutLine = 3;
		m_mapFont.SetAt( _T( "gulim8"), pFont );
		
		pFont = new CD3DFont( _T("MingLiU"), 9);//, D3DFONT_BOLD );
		pFont->m_nOutLine = 2;
		pFont->m_dwColor = 0xffffffff;
		pFont->m_dwBgColor = D3DCOLOR_ARGB( 255, 217, 91, 51);
		m_mapFont.SetAt( _T( "Arial Black9"), pFont );
		
		pFont = new CD3DFont( _T("MingLiU"), 9);//, D3DFONT_BOLD );
		pFont->m_nOutLine = 2;
		pFont->m_dwColor = 0xffffffff;
		pFont->m_dwBgColor = D3DCOLOR_ARGB( 255, 60, 60, 60 );
		m_mapFont.SetAt( _T( "FontWorld"), pFont );
		
		pFont = new CD3DFont( _T("MingLiU"), 13 );//, D3DFONT_BOLD );
		pFont->m_nOutLine = 2;
		pFont->m_dwColor = D3DCOLOR_ARGB( 255, 255, 255, 255);
		pFont->m_dwBgColor = D3DCOLOR_ARGB( 255, 40, 100, 250 );
		pFont->m_dwFlags = D3DFONT_FILTERED;
		m_mapFont.SetAt( _T( "gulim20"), pFont );

		/*
		m_pFontAPICaption = new CD3DFontAPI( _T("휴먼매직체"), rectClient.Width() / 50 );//, D3DFONT_BOLD );
		m_pFontAPICaption->m_nOutLine = 2;
		m_pFontAPICaption->m_dwColor = D3DCOLOR_ARGB( 255, 255, 255, 255);
		m_pFontAPICaption->m_dwBgColor = D3DCOLOR_ARGB( 255, 40, 100, 220 );
		m_pFontAPICaption->m_dwFlags = D3DFONT_FILTERED;
		m_pFontAPICaption->InitDeviceObjects( m_pApp->m_pd3dDevice );

		m_pFontAPITitle = new CD3DFontAPI( _T("휴먼매직체"), rectClient.Width() / 20 );//, D3DFONT_BOLD );
		m_pFontAPITitle->m_nOutLine = 2;
		m_pFontAPITitle->m_dwColor = D3DCOLOR_ARGB( 255, 255, 255, 255);
		m_pFontAPITitle->m_dwBgColor = D3DCOLOR_ARGB( 255, 40, 100, 220 );
		m_pFontAPITitle->m_dwFlags = D3DFONT_FILTERED;
		m_pFontAPITitle->InitDeviceObjects( m_pApp->m_pd3dDevice );
		*/
	}
#endif
#ifndef __DAISY
	else	
	if( g_Option.m_nLanguage == LANG_ENG )
	{
		CD3DFont* pFont;
		// 폰트 로드 생성 
		pFont = new CD3DFont( _T("Arial"), 9 );//, D3DFONT_BOLD );
		//pFont->m_nOutLine = 3;
		m_mapFont.SetAt( _T( "gulim9"), pFont );
		
		pFont = new CD3DFont( _T("Arial"), 8 );//, D3DFONT_BOLD );
		//pFont->m_nOutLine = 3;
		m_mapFont.SetAt( _T( "gulim8"), pFont );
		
		pFont = new CD3DFont( _T("Arial"), 9);//, D3DFONT_BOLD );
		pFont->m_nOutLine = 2;
		pFont->m_dwColor = 0xffffffff;
		pFont->m_dwBgColor = D3DCOLOR_ARGB( 255, 217, 91, 51);
		m_mapFont.SetAt( _T( "Arial Black9"), pFont );
		
		pFont = new CD3DFont( _T("Arial"), 9);//, D3DFONT_BOLD );
		pFont->m_nOutLine = 2;
		pFont->m_dwColor = 0xffffffff;
		pFont->m_dwBgColor = D3DCOLOR_ARGB( 255, 60, 60, 60 );
		m_mapFont.SetAt( _T( "FontWorld"), pFont );
		
		pFont = new CD3DFont( _T("Arial"), 15 );//, D3DFONT_BOLD );
		pFont->m_nOutLine = 2;
		pFont->m_dwColor = D3DCOLOR_ARGB( 255, 255, 255, 255);
		pFont->m_dwBgColor = D3DCOLOR_ARGB( 255, 40, 100, 220 );
		pFont->m_dwFlags = D3DFONT_FILTERED;
		m_mapFont.SetAt( _T( "gulim20"), pFont );
	}
#endif
		
#ifndef __DAISY
	SetVersion( g_Option.m_nLanguage ); 
#endif
		//
	// 폰트 세팅 
	m_mapFont.Lookup( _T("gulim9"), (void*&)m_pFontChat );
	m_mapFont.Lookup( _T("gulim9"), (void*&)m_pFontText );
	m_mapFont.Lookup( _T("gulim8"), (void*&)m_pFontStatus );
	m_mapFont.Lookup( _T("Arial Black9"), (void*&)m_pFontWndTitle );
	m_mapFont.Lookup( _T("FontWorld"), (void*&)m_pFontWorld );
	m_mapFont.Lookup( _T("gulim20"), (void*&)m_pFontCaption );

	return TRUE;
}
BOOL CTheme::SaveTheme(LPCTSTR lpszFileName)
{
	return TRUE;
}
void CTheme::DeleteTheme()
{
	DeleteDeviceObjects();
} 
HRESULT CTheme::InitDeviceObjects( LPDIRECT3DDEVICE9 pd3dDevice )
{
	m_pd3dDevice = pd3dDevice;
	POSITION pos = m_mapFont.GetStartPosition();
	CString strFont; CD3DFont* pFont;
	while(pos)
	{
		m_mapFont.GetNextAssoc( pos, strFont, (void*&)pFont );
		pFont->InitDeviceObjects( pd3dDevice );
	}
//	g_mesh.InitDeviceObjects( m_pd3dDevice );
	//g_mesh.OpenMesh( _T("obj_rideferriswheel.mes") );

//	g_mesh.OpenMesh( _T("obj_starship.mes") );
	
	return TRUE;//m_pFontGameTitle->InitDeviceObjects( pd3dDevice );
}
HRESULT CTheme::InvalidateDeviceObjects()
{
#ifdef __YDEBUG
	m_texWallPaper.Invalidate();
	m_texWndPaper.Invalidate();
#endif //__YDEBUG

	HRESULT h = S_OK;
    SAFE_RELEASE( m_pVBTexture );
	SAFE_RELEASE( m_pVBGauge );
	//g_mesh.InvalidateDeviceObjects();
	POSITION pos = m_mapFont.GetStartPosition();
	CString strFont; CD3DFont* pFont;
	while(pos)
	{
		m_mapFont.GetNextAssoc( pos, strFont, (void*&)pFont );
		pFont->InvalidateDeviceObjects();
	}
	return h;
}
HRESULT CTheme::DeleteDeviceObjects()
{
	HRESULT h = S_OK;
	m_texWallPaper.DeleteDeviceObjects();
	m_texWndPaper.DeleteDeviceObjects();
	//g_mesh.DeleteDeviceObjects();
	POSITION pos = m_mapFont.GetStartPosition();
	CString strFont; CD3DFont* pFont;
	while(pos)
	{
		m_mapFont.GetNextAssoc( pos, strFont, (void*&)pFont );
		pFont->DeleteDeviceObjects();
		SAFE_DELETE( pFont );
	}
	m_mapFont.RemoveAll();
	return h;
}
HRESULT CTheme::RestoreDeviceObjects( )
{
#ifdef __YDEBUG
	m_texWallPaper.SetInvalidate(m_pd3dDevice);
	m_texWndPaper.SetInvalidate(m_pd3dDevice);
#endif //__YDEBUG
	
	if( m_pVBTexture ) 
		return S_OK;
	//g_mesh.RestoreDeviceObjects();
	POSITION pos = m_mapFont.GetStartPosition();
	CString strFont; CD3DFont* pFont;
	while(pos)
	{
		m_mapFont.GetNextAssoc( pos, strFont, (void*&)pFont );
		pFont->RestoreDeviceObjects();
	}
	HRESULT hr = S_OK;
	m_pd3dDevice->CreateVertexBuffer( sizeof(TEXTUREVERTEX)*24, D3DUSAGE_WRITEONLY| D3DUSAGE_DYNAMIC, D3DFVF_TEXTUREVERTEX, D3DPOOL_SYSTEMMEM, &m_pVBTexture      , NULL);
	m_pd3dDevice->CreateVertexBuffer( sizeof(DRAWVERTEX)*42, D3DUSAGE_WRITEONLY| D3DUSAGE_DYNAMIC, D3DFVF_DRAWVERTEX, D3DPOOL_SYSTEMMEM, &m_pVBGauge       , NULL );
	return hr;
}
HRESULT CTheme::FrameMove()
{
	//g_mesh.FrameMove();
	return S_OK;
}
void CTheme::RenderTitle( C2DRender* p2DRender )
{
}
void CTheme::RenderDesktop( C2DRender* p2DRender )
{
	CTexture texture
		= m_texWallPaper;
	texture.SetAutoFree( FALSE );
	p2DRender->m_pd3dDevice->SetRenderState( D3DRS_ZWRITEENABLE, FALSE );
	CRect rectWindow = p2DRender->m_clipRect;
	if( Render2DBridge::Active() && ( m_dwWallPaperType == WPT_STRETCH || m_dwWallPaperType == WPT_CENTER ||
	                                  m_dwWallPaperType == WPT_CENTERSTRETCH || m_dwWallPaperType == WPT_TILE ) )
		Render2DBridge::Clear( m_d3dcBackground );   // each branch below clears the D3D9 target first
	if( m_dwWallPaperType == WPT_STRETCH ) // 전체 늘리기 
	{
		texture.m_size.cx = rectWindow.Width();
		texture.m_size.cy = rectWindow.Height();
		p2DRender->m_pd3dDevice->Clear(0, NULL,  D3DCLEAR_TARGET, m_d3dcBackground, 1.0f, 0 ) ;
		p2DRender->RenderTexture( CPoint( 0, 0 ), &texture );
	}
	else
	if( m_dwWallPaperType == WPT_CENTER ) // 중앙 정렬 
	{
		CPoint pt( ( rectWindow.Width() / 2 ) - ( texture.m_size.cx / 2 ), ( rectWindow.Height() / 2 ) - ( texture.m_size.cy / 2 ) );
		p2DRender->m_pd3dDevice->Clear(0, NULL,  D3DCLEAR_TARGET, m_d3dcBackground, 1.0f, 0 ) ;
		p2DRender->RenderTexture( pt, &texture );
	}
	else
	if( m_dwWallPaperType == WPT_CENTERSTRETCH ) // 중앙 늘리기  
	{
		if(( (int) rectWindow.Width() - texture.m_size.cx ) < ( (int)rectWindow.Height() - texture.m_size.cy ) )
		{
			// texture.m_size.cx : m_pd3dsdBackBuffer->Width = texture.m_size.cy : y;
			texture.m_size.cy = rectWindow.Width() * texture.m_size.cy / texture.m_size.cx;
			texture.m_size.cx = rectWindow.Width();
		}
		else
		{
			// texture.m_size.cy : m_pd3dsdBackBuffer->Height = texture.m_size.cx : x;
			texture.m_size.cx = rectWindow.Height() * texture.m_size.cx / texture.m_size.cy;
			texture.m_size.cy = rectWindow.Height();
		}

		CPoint pt( ( rectWindow.Width() / 2 ) - ( texture.m_size.cx / 2 ), ( rectWindow.Height() / 2 ) - ( texture.m_size.cy / 2 ) );
		p2DRender->m_pd3dDevice->Clear(0, NULL,  D3DCLEAR_TARGET, m_d3dcBackground, 1.0f, 0 ) ;
		p2DRender->RenderTexture( pt, &texture );
	}
	else
	if( m_dwWallPaperType == WPT_TILE ) // 타일 정렬 
	{
		FLOAT fu = (FLOAT)rectWindow.Width()  / texture.m_size.cx;
		FLOAT fv = (FLOAT)rectWindow.Height() / texture.m_size.cy;
		texture.m_size.cx = rectWindow.Width();
		texture.m_size.cy = rectWindow.Height();
		texture.m_fuLT = 0.0f; texture.m_fvLT = 0.0f;
		texture.m_fuRT = fu  ; texture.m_fvRT = 0.0f;
		texture.m_fuLB = 0.0f; texture.m_fvLB = fv  ;
		texture.m_fuRB = fu  ; texture.m_fvRB = fv  ;
		p2DRender->m_pd3dDevice->Clear(0, NULL,  D3DCLEAR_TARGET, m_d3dcBackground, 1.0f, 0 ) ;
		p2DRender->RenderTexture( CPoint( 0, 0), &texture );
	}
	p2DRender->m_pd3dDevice->SetRenderState( D3DRS_ALPHABLENDENABLE, TRUE );
	p2DRender->m_pd3dDevice->SetRenderState( D3DRS_CULLMODE, D3DCULL_NONE );
	p2DRender->TextOut(  1, 1, "Version", 0xffffffff  );
	p2DRender->TextOut( 50, 1, g_szVersion, 0xffffffff  );
}
//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

void CTheme::GradationRect( C2DRender* p2DRender, CRect* pRect, DWORD dwColor1t, DWORD dwColor1b, DWORD dwColor2b, int nMidPercent )
{
	int nFirstHeight = pRect->Height() * nMidPercent / 100;
	
	CRect rect1 = *pRect; rect1.bottom = rect1.top + nFirstHeight;
	CRect rect2 = *pRect; rect2.top    = rect2.top + nFirstHeight;

	p2DRender->RenderFillRect( rect1, dwColor1t, dwColor1t, dwColor1b, dwColor1b );
	p2DRender->RenderFillRect( rect2, dwColor1b, dwColor1b, dwColor2b, dwColor2b );
}
void CTheme::RenderWndBaseTitleBar( C2DRender* p2DRender, CRect* pRect, LPCTSTR lpszTitle, DWORD dwColor  )
{
	//DWORD dwColor1 = D3DCOLOR_ARGB( 250, 255, 255, 255 );//D3DCOLOR_ARGB( 255, 130, 130, 230 );//
	//DWORD dwColor2 = D3DCOLOR_ARGB( 50,    0,   0,  00 );//D3DCOLOR_ARGB( 255,  50,  50, 100 );//
	//DWORD dwColor3 = D3DCOLOR_ARGB( 200, 150, 150, 150 );//D3DCOLOR_ARGB( 255, 180, 180, 220 );//
	DWORD dwColor1 = D3DCOLOR_ARGB( 255, 255, 255, 255 );//D3DCOLOR_ARGB( 255, 130, 130, 230 );//
	DWORD dwColor2 = D3DCOLOR_ARGB( 255,  150, 150, 150 );//D3DCOLOR_ARGB( 255,  50,  50, 100 );//
	DWORD dwColor3 = D3DCOLOR_ARGB( 255, 230, 230, 230 );//D3DCOLOR_ARGB( 255, 180, 180, 220 );//

	GradationRect( p2DRender, pRect, dwColor1 ,dwColor2, dwColor3 );
	//p2DRender->RenderLine( CPoint( pRect->left, pRect->top ), CPoint( pRect->right, pRect->top ), dwColor3 );

	p2DRender->TextOut( 17, 7, lpszTitle, dwColor);
	//p2DRender->TextOut( 16, 6, lpszTitle, 0xffffffff);


}
void CTheme::RenderWndBaseFrame( C2DRender* p2DRender, CRect* pRect )
{
	//DWORD dwColor1 = D3DCOLOR_ARGB( 100,   0,   0,   0 );//D3DCOLOR_ARGB( 255,  50,  50, 100 );//
	//DWORD dwColor2 = D3DCOLOR_ARGB( 100,  80,  80,  80 );//D3DCOLOR_ARGB( 255, 180, 180, 220 );//
	//DWORD dwColor3 = D3DCOLOR_ARGB( 150, 160, 160, 160 );//D3DCOLOR_ARGB( 255, 180, 180, 220 );//
	//DWORD dwColor4 = D3DCOLOR_ARGB( 100,   0,   0,   0 );//D3DCOLOR_ARGB( 255,  50,  50, 150 );//
	DWORD dwColor1 = D3DCOLOR_ARGB( 255,   0,   0,   0 );//D3DCOLOR_ARGB( 255,  50,  50, 100 );//
	DWORD dwColor2 = D3DCOLOR_ARGB( 255,  80,  80,  80 );//D3DCOLOR_ARGB( 255, 180, 180, 220 );//
	DWORD dwColor3 = D3DCOLOR_ARGB( 255, 160, 160, 160 );//D3DCOLOR_ARGB( 255, 180, 180, 220 );//
	DWORD dwColor4 = D3DCOLOR_ARGB( 255,   0,   0,   0 );//D3DCOLOR_ARGB( 255,  50,  50, 150 );//

	//CRect rectTemp = *pRect;
	//rectTemp.DeflateRect(2,2);
	//rectTemp.bottom = 20;
	if( m_bNudeSkin == FALSE )
	{
		CTexture texture
			= m_texWndPaper;
		texture.SetAutoFree( FALSE );

		FLOAT fu, fv;


	//	p2DRender->RenderTexture( CPoint( 0, 0), &texture, 0 );

		//////////////////////////////////

		CRect rect, rectOrg = *pRect;
		rectOrg += p2DRender->m_ptOrigin;
		
		
		TEXTUREVERTEX* pVertices;
		m_pVBTexture->Lock( 0, sizeof(TEXTUREVERTEX) * 24, (void**) &pVertices, 0 );
		TEXTUREVERTEX aBridgeVertices[ 24 ];
		if( Render2DBridge::Active() ) pVertices = aBridgeVertices;   // DirectX 12 UI preview: same vertices, drawn below

		// horizon

		rect.SetRect( rectOrg.left, rectOrg.top, rectOrg.right, rectOrg.top + 16 + 4 );
		fu = (FLOAT)rect.Width()  / texture.m_size.cx;
		fv = (FLOAT)rect.Height() / texture.m_size.cy;
		texture.m_size.cx = rect.Width();
		texture.m_size.cy = rect.Height();
		texture.m_fuLT = 0.0f; texture.m_fvLT = 0.0f;
		texture.m_fuRT = fu  ; texture.m_fvRT = 0.0f;
		texture.m_fuLB = 0.0f; texture.m_fvLB = fv  ;
		texture.m_fuRB = fu  ; texture.m_fvRB = fv  ;

		SetTextureVertex( pVertices, (FLOAT)rect.left,  (FLOAT)rect.top,    texture. m_fuLT + 0.000001f, texture.m_fvLT + 0.000001f ); pVertices++;
		SetTextureVertex( pVertices, (FLOAT)rect.right, (FLOAT)rect.top,    texture. m_fuRT + 0.000001f, texture.m_fvRT + 0.000001f ); pVertices++;
		SetTextureVertex( pVertices, (FLOAT)rect.left,  (FLOAT)rect.bottom ,texture. m_fuLB + 0.000001f, texture.m_fvLB + 0.000001f ); pVertices++;

		SetTextureVertex( pVertices, (FLOAT)rect.right,  (FLOAT)rect.top,    texture. m_fuRT + 0.000001f, texture.m_fvRT + 0.000001f ); pVertices++;
		SetTextureVertex( pVertices, (FLOAT)rect.left,   (FLOAT)rect.bottom, texture. m_fuLB + 0.000001f, texture.m_fvLB + 0.000001f ); pVertices++;
		SetTextureVertex( pVertices, (FLOAT)rect.right,  (FLOAT)rect.bottom ,texture. m_fuRB + 0.000001f, texture.m_fvRB + 0.000001f ); pVertices++;
		
		//pVertices->x = (FLOAT)rect.left ; pVertices->y = (FLOAT)rect.top   ; pVertices->z = 0.0f; pVertices->rhw = 1.0f; pVertices->u = texture.m_fuLT + 0.000001f; pVertices->v = texture.m_fvLT + 0.000001f; pVertices++;
		//pVertices->x = (FLOAT)rect.right; pVertices->y = (FLOAT)rect.top   ; pVertices->z = 0.0f; pVertices->rhw = 1.0f; pVertices->u = texture.m_fuRT + 0.000001f; pVertices->v = texture.m_fvRT + 0.000001f; pVertices++;
		//pVertices->x = (FLOAT)rect.left ; pVertices->y = (FLOAT)rect.bottom; pVertices->z = 0.0f; pVertices->rhw = 1.0f; pVertices->u = texture.m_fuLB + 0.000001f; pVertices->v = texture.m_fvLB + 0.000001f; pVertices++;

		//pVertices->x = (FLOAT)rect.right; pVertices->y = (FLOAT)rect.top   ; pVertices->z = 0.0f; pVertices->rhw = 1.0f; pVertices->u = texture.m_fuRT + 0.000001f; pVertices->v = texture.m_fvRT + 0.000001f; pVertices++;
		//pVertices->x = (FLOAT)rect.left ; pVertices->y = (FLOAT)rect.bottom; pVertices->z = 0.0f; pVertices->rhw = 1.0f; pVertices->u = texture.m_fuLB + 0.000001f; pVertices->v = texture.m_fvLB + 0.000001f; pVertices++;
		//pVertices->x = (FLOAT)rect.right; pVertices->y = (FLOAT)rect.bottom; pVertices->z = 0.0f; pVertices->rhw = 1.0f; pVertices->u = texture.m_fuRB + 0.000001f; pVertices->v = texture.m_fvRB + 0.000001f; pVertices++;

		texture	= m_texWndPaper;
		texture.SetAutoFree( FALSE );
		rect.SetRect( rectOrg.left, rectOrg.bottom - 4, rectOrg.right, rectOrg.bottom );
		fu = (FLOAT)rect.Width()  / texture.m_size.cx;
		fv = (FLOAT)rect.Height() / texture.m_size.cy;
		texture.m_size.cx = rect.Width();
		texture.m_size.cy = rect.Height();
		texture.m_fuLT = 0.0f; texture.m_fvLT = 0.0f;
		texture.m_fuRT = fu  ; texture.m_fvRT = 0.0f;
		texture.m_fuLB = 0.0f; texture.m_fvLB = fv  ;
		texture.m_fuRB = fu  ; texture.m_fvRB = fv  ;

		SetTextureVertex( pVertices, (FLOAT)rect.left,  (FLOAT)rect.top,    texture. m_fuLT + 0.000001f, texture.m_fvLT + 0.000001f ); pVertices++;
		SetTextureVertex( pVertices, (FLOAT)rect.right, (FLOAT)rect.top,    texture. m_fuRT + 0.000001f, texture.m_fvRT + 0.000001f ); pVertices++;
		SetTextureVertex( pVertices, (FLOAT)rect.left,  (FLOAT)rect.bottom ,texture. m_fuLB + 0.000001f, texture.m_fvLB + 0.000001f ); pVertices++;
		
		SetTextureVertex( pVertices, (FLOAT)rect.right,  (FLOAT)rect.top,    texture. m_fuRT + 0.000001f, texture.m_fvRT + 0.000001f ); pVertices++;
		SetTextureVertex( pVertices, (FLOAT)rect.left,   (FLOAT)rect.bottom, texture. m_fuLB + 0.000001f, texture.m_fvLB + 0.000001f ); pVertices++;
		SetTextureVertex( pVertices, (FLOAT)rect.right,  (FLOAT)rect.bottom ,texture. m_fuRB + 0.000001f, texture.m_fvRB + 0.000001f ); pVertices++;
		
		//pVertices->x = (FLOAT)rect.left ; pVertices->y = (FLOAT)rect.top   ; pVertices->z = 0.0f; pVertices->rhw = 1.0f; pVertices->u = texture.m_fuLT + 0.000001f; pVertices->v = texture.m_fvLT + 0.000001f; pVertices++;
		//pVertices->x = (FLOAT)rect.right; pVertices->y = (FLOAT)rect.top   ; pVertices->z = 0.0f; pVertices->rhw = 1.0f; pVertices->u = texture.m_fuRT + 0.000001f; pVertices->v = texture.m_fvRT + 0.000001f; pVertices++;
		//pVertices->x = (FLOAT)rect.left ; pVertices->y = (FLOAT)rect.bottom; pVertices->z = 0.0f; pVertices->rhw = 1.0f; pVertices->u = texture.m_fuLB + 0.000001f; pVertices->v = texture.m_fvLB + 0.000001f; pVertices++;

		//pVertices->x = (FLOAT)rect.right; pVertices->y = (FLOAT)rect.top   ; pVertices->z = 0.0f; pVertices->rhw = 1.0f; pVertices->u = texture.m_fuRT + 0.000001f; pVertices->v = texture.m_fvRT + 0.000001f; pVertices++;
		//pVertices->x = (FLOAT)rect.left ; pVertices->y = (FLOAT)rect.bottom; pVertices->z = 0.0f; pVertices->rhw = 1.0f; pVertices->u = texture.m_fuLB + 0.000001f; pVertices->v = texture.m_fvLB + 0.000001f; pVertices++;
		//pVertices->x = (FLOAT)rect.right; pVertices->y = (FLOAT)rect.bottom; pVertices->z = 0.0f; pVertices->rhw = 1.0f; pVertices->u = texture.m_fuRB + 0.000001f; pVertices->v = texture.m_fvRB + 0.000001f; pVertices++;

		// vertical
		texture	= m_texWndPaper;
		texture.SetAutoFree( FALSE );
		rect.SetRect( rectOrg.left, rectOrg.top + 16 + 4, rectOrg.left + 4, rectOrg.bottom - 4 );
		fu = (FLOAT)rect.Width()  / texture.m_size.cx;
		fv = (FLOAT)rect.Height() / texture.m_size.cy;
		texture.m_size.cx = rect.Width();
		texture.m_size.cy = rect.Height();
		texture.m_fuLT = 0.0f; texture.m_fvLT = 0.0f;
		texture.m_fuRT = fu  ; texture.m_fvRT = 0.0f;
		texture.m_fuLB = 0.0f; texture.m_fvLB = fv  ;
		texture.m_fuRB = fu  ; texture.m_fvRB = fv  ;

		SetTextureVertex( pVertices, (FLOAT)rect.left,  (FLOAT)rect.top,    texture. m_fuLT + 0.000001f, texture.m_fvLT + 0.000001f ); pVertices++;
		SetTextureVertex( pVertices, (FLOAT)rect.right, (FLOAT)rect.top,    texture. m_fuRT + 0.000001f, texture.m_fvRT + 0.000001f ); pVertices++;
		SetTextureVertex( pVertices, (FLOAT)rect.left,  (FLOAT)rect.bottom ,texture. m_fuLB + 0.000001f, texture.m_fvLB + 0.000001f ); pVertices++;
		
		SetTextureVertex( pVertices, (FLOAT)rect.right,  (FLOAT)rect.top,    texture. m_fuRT + 0.000001f, texture.m_fvRT + 0.000001f ); pVertices++;
		SetTextureVertex( pVertices, (FLOAT)rect.left,   (FLOAT)rect.bottom, texture. m_fuLB + 0.000001f, texture.m_fvLB + 0.000001f ); pVertices++;
		SetTextureVertex( pVertices, (FLOAT)rect.right,  (FLOAT)rect.bottom ,texture. m_fuRB + 0.000001f, texture.m_fvRB + 0.000001f ); pVertices++;
		
		//pVertices->x = (FLOAT)rect.left ; pVertices->y = (FLOAT)rect.top   ; pVertices->z = 0.0f; pVertices->rhw = 1.0f; pVertices->u = texture.m_fuLT + 0.000001f; pVertices->v = texture.m_fvLT + 0.000001f; pVertices++;
		//pVertices->x = (FLOAT)rect.right; pVertices->y = (FLOAT)rect.top   ; pVertices->z = 0.0f; pVertices->rhw = 1.0f; pVertices->u = texture.m_fuRT + 0.000001f; pVertices->v = texture.m_fvRT + 0.000001f; pVertices++;
		//pVertices->x = (FLOAT)rect.left ; pVertices->y = (FLOAT)rect.bottom; pVertices->z = 0.0f; pVertices->rhw = 1.0f; pVertices->u = texture.m_fuLB + 0.000001f; pVertices->v = texture.m_fvLB + 0.000001f; pVertices++;

		//pVertices->x = (FLOAT)rect.right; pVertices->y = (FLOAT)rect.top   ; pVertices->z = 0.0f; pVertices->rhw = 1.0f; pVertices->u = texture.m_fuRT + 0.000001f; pVertices->v = texture.m_fvRT + 0.000001f; pVertices++;
		//pVertices->x = (FLOAT)rect.left ; pVertices->y = (FLOAT)rect.bottom; pVertices->z = 0.0f; pVertices->rhw = 1.0f; pVertices->u = texture.m_fuLB + 0.000001f; pVertices->v = texture.m_fvLB + 0.000001f; pVertices++;
		//pVertices->x = (FLOAT)rect.right; pVertices->y = (FLOAT)rect.bottom; pVertices->z = 0.0f; pVertices->rhw = 1.0f; pVertices->u = texture.m_fuRB + 0.000001f; pVertices->v = texture.m_fvRB + 0.000001f; pVertices++;

		texture	= m_texWndPaper;
		texture.SetAutoFree( FALSE );
		rect.SetRect( rectOrg.right - 4, rectOrg.top + 16 + 4, rectOrg.right, rectOrg.bottom - 4 );
		fu = (FLOAT)rect.Width()  / texture.m_size.cx;
		fv = (FLOAT)rect.Height() / texture.m_size.cy;
		texture.m_size.cx = rect.Width();
		texture.m_size.cy = rect.Height();
		texture.m_fuLT = 0.0f; texture.m_fvLT = 0.0f;
		texture.m_fuRT = fu  ; texture.m_fvRT = 0.0f;
		texture.m_fuLB = 0.0f; texture.m_fvLB = fv  ;
		texture.m_fuRB = fu  ; texture.m_fvRB = fv  ;


		SetTextureVertex( pVertices, (FLOAT)rect.left,  (FLOAT)rect.top,    texture. m_fuLT + 0.000001f, texture.m_fvLT + 0.000001f ); pVertices++;
		SetTextureVertex( pVertices, (FLOAT)rect.right, (FLOAT)rect.top,    texture. m_fuRT + 0.000001f, texture.m_fvRT + 0.000001f ); pVertices++;
		SetTextureVertex( pVertices, (FLOAT)rect.left,  (FLOAT)rect.bottom ,texture. m_fuLB + 0.000001f, texture.m_fvLB + 0.000001f ); pVertices++;
		
		SetTextureVertex( pVertices, (FLOAT)rect.right,  (FLOAT)rect.top,    texture. m_fuRT + 0.000001f, texture.m_fvRT + 0.000001f ); pVertices++;
		SetTextureVertex( pVertices, (FLOAT)rect.left,   (FLOAT)rect.bottom, texture. m_fuLB + 0.000001f, texture.m_fvLB + 0.000001f ); pVertices++;
		SetTextureVertex( pVertices, (FLOAT)rect.right,  (FLOAT)rect.bottom ,texture. m_fuRB + 0.000001f, texture.m_fvRB + 0.000001f ); pVertices++;

		//pVertices->x = (FLOAT)rect.left ; pVertices->y = (FLOAT)rect.top   ; pVertices->z = 0.0f; pVertices->rhw = 1.0f; pVertices->u = texture.m_fuLT + 0.000001f; pVertices->v = texture.m_fvLT + 0.000001f; pVertices++;
		//pVertices->x = (FLOAT)rect.right; pVertices->y = (FLOAT)rect.top   ; pVertices->z = 0.0f; pVertices->rhw = 1.0f; pVertices->u = texture.m_fuRT + 0.000001f; pVertices->v = texture.m_fvRT + 0.000001f; pVertices++;
		//pVertices->x = (FLOAT)rect.left ; pVertices->y = (FLOAT)rect.bottom; pVertices->z = 0.0f; pVertices->rhw = 1.0f; pVertices->u = texture.m_fuLB + 0.000001f; pVertices->v = texture.m_fvLB + 0.000001f; pVertices++;

		//pVertices->x = (FLOAT)rect.right; pVertices->y = (FLOAT)rect.top   ; pVertices->z = 0.0f; pVertices->rhw = 1.0f; pVertices->u = texture.m_fuRT + 0.000001f; pVertices->v = texture.m_fvRT + 0.000001f; pVertices++;
		//pVertices->x = (FLOAT)rect.left ; pVertices->y = (FLOAT)rect.bottom; pVertices->z = 0.0f; pVertices->rhw = 1.0f; pVertices->u = texture.m_fuLB + 0.000001f; pVertices->v = texture.m_fvLB + 0.000001f; pVertices++;
		//pVertices->x = (FLOAT)rect.right; pVertices->y = (FLOAT)rect.bottom; pVertices->z = 0.0f; pVertices->rhw = 1.0f; pVertices->u = texture.m_fuRB + 0.000001f; pVertices->v = texture.m_fvRB + 0.000001f; pVertices++;

		if( Render2DBridge::Active() )
		{
			FlyffRender::Material2D m = Render2DBridge::TextureTimesFactorAlpha( 255 );
			m.alphaOp = FlyffRender::TexOp::SelectArg1;   // ALPHAOP SELECTARG1 / TEXTURE as set below
			Render2DBridge::Draw( texture.m_pTexture, m, D3DPT_TRIANGLELIST, 8, aBridgeVertices, sizeof( TEXTUREVERTEX ), D3DFVF_TEXTUREVERTEX );
		}
		m_pVBTexture->Unlock(); 

		
		//p2DRender->m_pd3dDevice->SetTextureStageState( 0, D3DTSS_ADDRESSU, 1 );
		//p2DRender->m_pd3dDevice->SetTextureStageState( 0, D3DTSS_ADDRESSV, 1 );
		//p2DRender->m_pd3dDevice->SetTextureStageState( 0, D3DTSS_MINFILTER, D3DTEXF_NONE );
		//p2DRender->m_pd3dDevice->SetTextureStageState( 0, D3DTSS_MAGFILTER, D3DTEXF_NONE );
		p2DRender->m_pd3dDevice->SetTextureStageState( 0, D3DTSS_ALPHAOP,   D3DTOP_SELECTARG1 );
		p2DRender->m_pd3dDevice->SetTextureStageState( 0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE );
		p2DRender->m_pd3dDevice->SetTexture( 0, texture.m_pTexture );
		p2DRender->m_pd3dDevice->SetFVF( D3DFVF_TEXTUREVERTEX );
		p2DRender->m_pd3dDevice->SetStreamSource( 0, m_pVBTexture, 0,sizeof( TEXTUREVERTEX ) );
		p2DRender->m_pd3dDevice->DrawPrimitive( D3DPT_TRIANGLELIST, 0, 8);

	//
	}
	///////////////////////////////////////////////
//return;
	// 테두리 박스 
	p2DRender->RenderRoundRect( *pRect, dwColor1 );
	pRect->DeflateRect(1,1);
	p2DRender->RenderRoundRect( *pRect, dwColor3 );
	pRect->DeflateRect(1,1);
	p2DRender->RenderRect( *pRect, 0xffffffff );
	pRect->DeflateRect(1,1);
	p2DRender->RenderRect( *pRect, dwColor3 );


	/*
	p2DRender->RenderRoundRect( *pRect, dwColor1 );
	pRect->DeflateRect(1,1);
	p2DRender->RenderRoundRect( *pRect, dwColor2 );
	pRect->DeflateRect(1,1);
	p2DRender->RenderRoundRect( *pRect, dwColor3 );
	pRect->DeflateRect(1,1);
	p2DRender->RenderRoundRect( *pRect, dwColor4 );
	*/
}
void CTheme::RenderEdge( C2DRender* p2DRender, CRect* pRect, BOOL bClient )
{
	DWORD dwColor1 = D3DCOLOR_ARGB( 100, 0, 0,  0 );//D3DCOLOR_TEMP( 255,   0,   0,  50 );//
	DWORD dwColor2 = D3DCOLOR_ARGB( 255, 240, 240,  240 );//D3DCOLOR_TEMP( 255,  80,  80, 120 );//
	DWORD dwColor3 = D3DCOLOR_ARGB( 100, 200, 200,  200 );//D3DCOLOR_TEMP( 255,  80,  80, 120 );//

	if( bClient )
		p2DRender->RenderFillRect ( *pRect, dwColor1 );
	p2DRender->RenderRoundRect( *pRect, dwColor2 );
	pRect->DeflateRect( 1 , 1 );
	p2DRender->RenderRect( *pRect, dwColor2 );
	pRect->DeflateRect( 1 , 1 );
	p2DRender->RenderRect( *pRect, dwColor3 );

}
void CTheme::RenderWndBaseBkgr( C2DRender* p2DRender, CRect* pRect  )
{
	if( m_bNudeSkin  == FALSE )
	{
		// 테두리 박스 
		DWORD dwColor1t = D3DCOLOR_ARGB( 155, 100, 100, 100 );//D3DCOLOR_ARGB( 255, 250, 250, 255 );//
		DWORD dwColor1b = D3DCOLOR_ARGB( 155,  70,  70,  70 );//D3DCOLOR_ARGB( 255, 200, 200, 210 );//
		DWORD dwColor2b = D3DCOLOR_ARGB( 155,  43,  73, 45 );//D3DCOLOR_ARGB( 255, 143, 173, 245 );//
		//adationRect( p2DRender, pRect, dwColor1t, dwColor1b, dwColor2b ); 

		CTexture texture
			= m_texWndPaper;
		texture.SetAutoFree( FALSE );

		FLOAT fu = (FLOAT)pRect->Width()  / texture.m_size.cx;
		FLOAT fv = (FLOAT)pRect->Height() / texture.m_size.cy;
		texture.m_size.cx = pRect->Width();
		texture.m_size.cy = pRect->Height();
		texture.m_fuLT = 0.0f; texture.m_fvLT = 0.0f;
		texture.m_fuRT = fu  ; texture.m_fvRT = 0.0f;
		texture.m_fuLB = 0.0f; texture.m_fvLB = fv  ;
		texture.m_fuRB = fu  ; texture.m_fvRB = fv  ;
		p2DRender->RenderTexture( CPoint( 0, 0), &texture );
	//	p2DRender->RenderFillRect( *pRect, 0xa0ffffff );
	}
	else
	{
		p2DRender->m_pd3dDevice->SetRenderState( D3DRS_ALPHABLENDENABLE, TRUE );
		p2DRender->RenderFillRect( *pRect, D3DCOLOR_ARGB( 100, 0, 0, 0 ) );
	}
}
void CTheme::RenderWndEditFrame( C2DRender* p2DRender, CRect* pRect  )
{
	DWORD dwColor1 = D3DCOLOR_ARGB( 255, 255, 255, 255 );//D3DCOLOR_ARGB(255,200,200,250);//
	DWORD dwColor2 = D3DCOLOR_ARGB( 255, 200, 200, 200 );//D3DCOLOR_ARGB(255,150,150,200);//

	p2DRender->RenderRoundRect( *pRect, dwColor1 );
	pRect->DeflateRect(1,1);
	p2DRender->RenderFillRect( *pRect, dwColor2 );
}
void CTheme::RenderWndTextFrame( C2DRender* p2DRender, CRect* pRect  )
{
	//DWORD dwColor1 = D3DCOLOR_ARGB(  88,  50,  50,  50 );//D3DCOLOR_ARGB( 255,   0,   0,  50 );//
	DWORD dwColor1 = D3DCOLOR_ARGB( CWndBase::m_nAlpha - 32, 255,255,255 );//D3DCOLOR_ARGB( 255,   0,   0,  50 );//
	DWORD dwColor2 = D3DCOLOR_ARGB( CWndBase::m_nAlpha - 32, 226,198,181 );//D3DCOLOR_ARGB( 255,  80,  80, 120 );//

	p2DRender->RenderFillRect ( *pRect, dwColor1 );
	p2DRender->RenderRoundRect( *pRect, dwColor2 );

}
//////////////////////////

DWORD CTheme::GetButtonFontColor( CWndButton* pWndButton  )
{
	if( pWndButton->IsWindowEnabled() )
	{
		if( pWndButton->IsHighLight() )
			return pWndButton->GetHighLightColor();
		return pWndButton->IsPush() ? pWndButton->GetPushColor() : pWndButton->GetFontColor();
	}
	return pWndButton->GetDisableColor();
}
POINT CTheme::GetButtonTextPos( C2DRender* p2DRender, CWndButton* pWndButton  )
{
	if( ! ( pWndButton->GetStyle() & WBS_NOCENTER ) )
		return pWndButton->GetStrCenter( p2DRender, pWndButton->GetTitle() );
	return CPoint( 0, 0);
}
void CTheme::RenderWndButton( C2DRender* p2DRender, CWndButton* pWndButton  )
{
	int   nCheck      = pWndButton->GetCheck();
	BOOL  bHighLight  = pWndButton->IsHighLight();
	BOOL  bEnable     = pWndButton->IsWindowEnabled();
	BOOL  bPush       = pWndButton->IsPush();
	DWORD dwColor     = GetButtonFontColor( pWndButton );
	POINT pt          = GetButtonTextPos( p2DRender, pWndButton );

//#ifdef __NEWINTERFACE
	if( pWndButton->m_pTexture )
	{
		RenderWndButton_4Texture( p2DRender, pWndButton );
		return;
	}
	if( nCheck )
	{
		dwColor = D3DCOLOR_ARGB( 0, 0, 0, 0);

	}
	//DWORD dwColor1 = ( bHighLight ?	D3DCOLOR_ARGB( 255, 200, 200, 250 ) : D3DCOLOR_ARGB( 255, 150, 150, 250 ) );
	//DWORD dwColor2 = ( bHighLight ?	D3DCOLOR_ARGB( 255, 130, 130, 200 ) : D3DCOLOR_ARGB( 255,  30,  30, 100 ) );
	//DWORD dwColor1 = ( bHighLight ?	D3DCOLOR_ARGB( 100, 100, 100, 150 ) : D3DCOLOR_ARGB( 200,  200,  200, 200 ) );
	//DWORD dwColor2 = ( bHighLight ?	D3DCOLOR_ARGB(  55,  30,  30, 100 ) : D3DCOLOR_ARGB(  55,   0,   0,  00 ) );


	//DWORD dwColor1 = D3DCOLOR_ARGB( 250, 255, 255, 255 );//D3DCOLOR_ARGB( 255, 130, 130, 230 );//
	//DWORD dwColor2 = D3DCOLOR_ARGB( 50,    0,   0,  00 );//D3DCOLOR_ARGB( 255,  50,  50, 100 );//
	//DWORD dwColor3 = D3DCOLOR_ARGB( 200, 150, 150, 150 );//D3DCOLOR_ARGB( 255, 180, 180, 220 );//

	DWORD dwColor1 = ( bPush ?	D3DCOLOR_ARGB( 255,   100, 255, 255 ) : D3DCOLOR_ARGB( 250, 255, 255, 255 ) );
	DWORD dwColor2 = ( bPush ?	D3DCOLOR_ARGB(  50,     0,   0,   0 ) : D3DCOLOR_ARGB(  50,   0,   0,   0 ) );
	DWORD dwColor3 = ( bPush ?	D3DCOLOR_ARGB( 200,     0, 150, 150 ) : D3DCOLOR_ARGB( 200, 150, 150, 150 ) );

//	DWORD dwColor  = ( bHighLight ? D3DCOLOR_ARGB( 250, 0, 255, 255 ) : D3DCOLOR_ARGB( 250, 255, 255, 255 ) );

	//p2DRender->TextOut( 17, 7, lpszTitle, 0xff000000);
	//p2DRender->TextOut( 16, 6, lpszTitle, 0xffffffff);

	p2DRender->TextOut( pt.x+1, pt.y+1, pWndButton->GetTitle(), 0xff000000 );
	p2DRender->TextOut( pt.x, pt.y, pWndButton->GetTitle(), dwColor );

//	if( pWndButton->IsWndStyle( WBS_NODRAWFRAME ) )
//		return;

	CRect rect = pWndButton->GetClientRect();
	rect.DeflateRect( 2, 2);
	GradationRect( p2DRender, &rect, dwColor1 ,dwColor2, dwColor3 );
	p2DRender->RenderLine( CPoint( rect.left, rect.top ), CPoint( rect.right, rect.top ), dwColor3 );

	//CRect rect = pWndButton->GetClientRect();
	rect.InflateRect(1,1);
	p2DRender->RenderRoundRect( rect, D3DCOLOR_ARGB(  155, 200, 200, 200 ) );
	rect.InflateRect(1,1);
	p2DRender->RenderRoundRect( rect, D3DCOLOR_ARGB(  155,  50,  50,  50 ) );
/*
	if( bPush )
		p2DRender->RenderFillRect( rect, dwColor2, dwColor2, dwColor1, dwColor1 );
	else
		p2DRender->RenderFillRect( rect, dwColor1, dwColor1, dwColor2, dwColor2 );
*/
}
void CTheme::RenderWndButton_4Texture( C2DRender* p2DRender, CWndButton* pWndButton  )
{
	int   nCheck      = pWndButton->GetCheck();
	BOOL  bHighLight  = pWndButton->IsHighLight();
	BOOL  bEnable     = pWndButton->IsWindowEnabled();
	BOOL  bPush       = pWndButton->IsPush();
	DWORD dwColor     = GetButtonFontColor( pWndButton );
//	POINT pt          = GetButtonTextPos( p2DRender, pWndButton );

	if( pWndButton->m_pTexture == FALSE )
		return;
	
	CTexture* pTexture = pWndButton->m_pTexture;
	CSize sizeOld = pTexture->m_size;
	pTexture->m_size.cx /= 4;
	
	if( bEnable == FALSE )
	{
		pTexture->m_fuLT = ( (FLOAT) pTexture->m_size.cx / pTexture->m_sizePitch.cx ) * 3.0f;
		pTexture->m_fvLT = 0.0f;

		pTexture->m_fuRT = ( (FLOAT) pTexture->m_size.cx / pTexture->m_sizePitch.cx ) * 4.0f;
		pTexture->m_fvRT = 0.0f;

		pTexture->m_fuLB = ( (FLOAT) pTexture->m_size.cx / pTexture->m_sizePitch.cx ) * 3.0f;
		pTexture->m_fvLB = (FLOAT) pTexture->m_size.cy / pTexture->m_sizePitch.cy;

		pTexture->m_fuRB = ( (FLOAT) pTexture->m_size.cx / pTexture->m_sizePitch.cx ) * 4.0f;
		pTexture->m_fvRB = (FLOAT) pTexture->m_size.cy / pTexture->m_sizePitch.cy;
	}
	else
	if( bPush == FALSE && nCheck == 0)
	{
		if( bHighLight )
		{
			pTexture->m_fuLT = 0.0f;
			pTexture->m_fvLT = 0.0f;
			
			pTexture->m_fuRT = (FLOAT) pTexture->m_size.cx / pTexture->m_sizePitch.cx;
			pTexture->m_fvRT = 0.0f;
			
			pTexture->m_fuLB = 0.0f;
			pTexture->m_fvLB = (FLOAT) pTexture->m_size.cy / pTexture->m_sizePitch.cy;
			
			pTexture->m_fuRB = (FLOAT) pTexture->m_size.cx / pTexture->m_sizePitch.cx;
			pTexture->m_fvRB = (FLOAT) pTexture->m_size.cy / pTexture->m_sizePitch.cy;
		}
		else
		{
			pTexture->m_fuLT = ( (FLOAT) pTexture->m_size.cx / pTexture->m_sizePitch.cx ) * 1.0f;
			pTexture->m_fvLT = 0.0f;
			
			pTexture->m_fuRT = ( (FLOAT) pTexture->m_size.cx / pTexture->m_sizePitch.cx ) * 2.0f;
			pTexture->m_fvRT = 0.0f;
			
			pTexture->m_fuLB = ( (FLOAT) pTexture->m_size.cx / pTexture->m_sizePitch.cx ) * 1.0f;
			pTexture->m_fvLB = ( (FLOAT) pTexture->m_size.cy / pTexture->m_sizePitch.cy );
			
			pTexture->m_fuRB = ( (FLOAT) pTexture->m_size.cx / pTexture->m_sizePitch.cx ) * 2.0f;
			pTexture->m_fvRB = (FLOAT) pTexture->m_size.cy / pTexture->m_sizePitch.cy;
		}
	}
	else
	{

		pTexture->m_fuLT = ( (FLOAT) pTexture->m_size.cx / pTexture->m_sizePitch.cx ) * 2.0f;
		pTexture->m_fvLT = 0.0f;

		pTexture->m_fuRT = ( (FLOAT) pTexture->m_size.cx / pTexture->m_sizePitch.cx ) * 3.0f;
		pTexture->m_fvRT = 0.0f;

		pTexture->m_fuLB = ( (FLOAT) pTexture->m_size.cx / pTexture->m_sizePitch.cx ) * 2.0f;
		pTexture->m_fvLB = ( (FLOAT) pTexture->m_size.cy / pTexture->m_sizePitch.cy );

		pTexture->m_fuRB = ( (FLOAT) pTexture->m_size.cx / pTexture->m_sizePitch.cx ) * 3.0f;
		pTexture->m_fvRB = (FLOAT) pTexture->m_size.cy / pTexture->m_sizePitch.cy;

	}
	pTexture->Render( p2DRender, CPoint( 0, 0 ), pWndButton->m_nAlphaCount );
	pTexture->m_size = sizeOld;
}

void CTheme::RenderWndButton_6Texture( C2DRender* p2DRender, CWndButton* pWndButton  )
{
	int   nCheck      = pWndButton->GetCheck();
	BOOL  bHighLight  = pWndButton->IsHighLight();
	BOOL  bEnable     = pWndButton->IsWindowEnabled();
	BOOL  bPush       = pWndButton->IsPush();
	DWORD dwColor     = GetButtonFontColor( pWndButton );
//	POINT pt          = GetButtonTextPos( p2DRender, pWndButton );

	if( pWndButton->m_pTexture )
	{
		CTexture* pTexture = pWndButton->m_pTexture;
		CSize sizeOld = pTexture->m_size;
		pTexture->m_size.cx /= 6;
		
		if( bEnable == FALSE )
		{
			if( bPush == FALSE && nCheck == 0 ) 
			{
				pTexture->m_fuLT = ( (FLOAT) pTexture->m_size.cx / pTexture->m_sizePitch.cx ) * 4.0f;
				pTexture->m_fvLT = 0.0f;

				pTexture->m_fuRT = ( (FLOAT) pTexture->m_size.cx / pTexture->m_sizePitch.cx ) * 5.0f;
				pTexture->m_fvRT = 0.0f;

				pTexture->m_fuLB = ( (FLOAT) pTexture->m_size.cx / pTexture->m_sizePitch.cx ) * 4.0f;
				pTexture->m_fvLB = (FLOAT) pTexture->m_size.cy / pTexture->m_sizePitch.cy;

				pTexture->m_fuRB = ( (FLOAT) pTexture->m_size.cx / pTexture->m_sizePitch.cx ) * 5.0f;
				pTexture->m_fvRB = (FLOAT) pTexture->m_size.cy / pTexture->m_sizePitch.cy;
			}
			else
			{
				pTexture->m_fuLT = ( (FLOAT) pTexture->m_size.cx / pTexture->m_sizePitch.cx ) * 5.0f;
				pTexture->m_fvLT = 0.0f;

				pTexture->m_fuRT = ( (FLOAT) pTexture->m_size.cx / pTexture->m_sizePitch.cx ) * 6.0f;
				pTexture->m_fvRT = 0.0f;

				pTexture->m_fuLB = ( (FLOAT) pTexture->m_size.cx / pTexture->m_sizePitch.cx ) * 5.0f;
				pTexture->m_fvLB = (FLOAT) pTexture->m_size.cy / pTexture->m_sizePitch.cy;

				pTexture->m_fuRB = ( (FLOAT) pTexture->m_size.cx / pTexture->m_sizePitch.cx ) * 6.0f;
				pTexture->m_fvRB = (FLOAT) pTexture->m_size.cy / pTexture->m_sizePitch.cy;
			}
		}
		else
		if( bPush == FALSE && nCheck == 0 )
		{
			if( bHighLight )
			{
				pTexture->m_fuLT = 0.0f;
				pTexture->m_fvLT = 0.0f;
				
				pTexture->m_fuRT = (FLOAT) pTexture->m_size.cx / (FLOAT)pTexture->m_sizePitch.cx;
				pTexture->m_fvRT = 0.0f;
				
				pTexture->m_fuLB = 0.0f;
				pTexture->m_fvLB = (FLOAT) pTexture->m_size.cy / (FLOAT)pTexture->m_sizePitch.cy;
				
				pTexture->m_fuRB = (FLOAT) pTexture->m_size.cx / (FLOAT)pTexture->m_sizePitch.cx;
				pTexture->m_fvRB = (FLOAT) pTexture->m_size.cy / (FLOAT)pTexture->m_sizePitch.cy;
			}
			else
			{
				pTexture->m_fuLT = ( (FLOAT) pTexture->m_size.cx / pTexture->m_sizePitch.cx ) * 1.0f;
				pTexture->m_fvLT = 0.0f;
				
				pTexture->m_fuRT = ( (FLOAT) pTexture->m_size.cx / pTexture->m_sizePitch.cx ) * 2.0f;
				pTexture->m_fvRT = 0.0f;
				
				pTexture->m_fuLB = ( (FLOAT) pTexture->m_size.cx / pTexture->m_sizePitch.cx ) * 1.0f;
				pTexture->m_fvLB = ( (FLOAT) pTexture->m_size.cy / pTexture->m_sizePitch.cy );
				
				pTexture->m_fuRB = ( (FLOAT) pTexture->m_size.cx / pTexture->m_sizePitch.cx ) * 2.0f;
				pTexture->m_fvRB = (FLOAT) pTexture->m_size.cy / pTexture->m_sizePitch.cy;
			}
		}
		else
		{
			if( bHighLight )
			{
				pTexture->m_fuLT = ( (FLOAT) pTexture->m_size.cx / pTexture->m_sizePitch.cx ) * 2.0f;
				pTexture->m_fvLT = 0.0f;

				pTexture->m_fuRT = ( (FLOAT) pTexture->m_size.cx / pTexture->m_sizePitch.cx ) * 3.0f;
				pTexture->m_fvRT = 0.0f;

				pTexture->m_fuLB = ( (FLOAT) pTexture->m_size.cx / pTexture->m_sizePitch.cx ) * 2.0f;
				pTexture->m_fvLB = ( (FLOAT) pTexture->m_size.cy / pTexture->m_sizePitch.cy );

				pTexture->m_fuRB = ( (FLOAT) pTexture->m_size.cx / pTexture->m_sizePitch.cx ) * 3.0f;
				pTexture->m_fvRB = (FLOAT) pTexture->m_size.cy / pTexture->m_sizePitch.cy;
			}
			else
			{
				pTexture->m_fuLT = ( (FLOAT) pTexture->m_size.cx / pTexture->m_sizePitch.cx ) * 3.0f;
				pTexture->m_fvLT = 0.0f;

				pTexture->m_fuRT = ( (FLOAT) pTexture->m_size.cx / pTexture->m_sizePitch.cx ) * 4.0f;
				pTexture->m_fvRT = 0.0f;

				pTexture->m_fuLB = ( (FLOAT) pTexture->m_size.cx / pTexture->m_sizePitch.cx ) * 3.0f;
				pTexture->m_fvLB = ( (FLOAT) pTexture->m_size.cy / pTexture->m_sizePitch.cy );

				pTexture->m_fuRB = ( (FLOAT) pTexture->m_size.cx / pTexture->m_sizePitch.cx ) * 4.0f;
				pTexture->m_fvRB = (FLOAT) pTexture->m_size.cy / pTexture->m_sizePitch.cy;
			}
		}
		pTexture->Render( p2DRender, CPoint( 0, 0 ), pWndButton->m_nAlphaCount );
		pTexture->m_size = sizeOld;
	}

}

void CTheme::RenderWndButtonCheck( C2DRender* p2DRender, CWndButton* pWndButton  )
{
	int nFontHeight = pWndButton->GetFontHeight();
	DWORD dwColor = GetButtonFontColor( pWndButton );
	if( pWndButton->m_pTexture ) // pWndButton->IsWndStyle( WBS_PUSHLIKE ) )
	{
		RenderWndButton_6Texture( p2DRender, pWndButton );
		p2DRender->TextOut( pWndButton->m_pTexture->m_size.cx / 6 + 2, p2DRender->m_clipRect.Height() / 2 - nFontHeight / 2, pWndButton->GetTitle(), dwColor );
	}
	else
	{
		BOOL  bHighLight  = pWndButton->IsHighLight();
		BOOL  bEnable     = pWndButton->IsWindowEnabled();
		BOOL  bPush       = pWndButton->IsPush();
//		POINT pt          = GetButtonTextPos( p2DRender, pWndButton );

		int nFontColor = p2DRender->GetTextColor();

		p2DRender->RenderRect( CRect( 0, 0, 10, 10 ), dwColor );
		if( pWndButton->GetCheck() ) 
		{
			p2DRender->RenderLine( CPoint( 2,  2), CPoint( 5, 8), dwColor );
			p2DRender->RenderLine( CPoint( 2,  2), CPoint( 6, 8), dwColor );
			p2DRender->RenderLine( CPoint( 5,  8), CPoint( 8, 3), dwColor );
		}
		p2DRender->TextOut( nFontHeight + 5, 0, pWndButton->GetTitle(), dwColor );
	}
}
void CTheme::RenderWndButtonRadio( C2DRender* p2DRender, CWndButton* pWndButton  )
{
	BOOL  bHighLight  = pWndButton->IsHighLight();
	BOOL  bEnable     = pWndButton->IsWindowEnabled();
	BOOL  bPush       = pWndButton->IsPush();
	DWORD dwColor     = GetButtonFontColor( pWndButton );
//	POINT pt          = GetButtonTextPos( p2DRender, pWndButton );

	int nFontHeight = pWndButton->GetFontHeight();
	int nFontColor = p2DRender->GetTextColor();
	if( pWndButton->m_pTexture ) // pWndButton->IsWndStyle( WBS_PUSHLIKE ) )
	{
		RenderWndButton_6Texture( p2DRender, pWndButton );
		p2DRender->TextOut( pWndButton->m_pTexture->m_size.cx / 6 + 2, p2DRender->m_clipRect.Height() / 2 - nFontHeight / 2, pWndButton->GetTitle(), dwColor );
	}
	else
	{
		CRect rect( 0, 0, 10, 10 );
		
		p2DRender->RenderRoundRect( rect, dwColor );
		if( pWndButton->GetCheck() ) 
		{
			rect.DeflateRect( 2, 2, 2, 2 );
			p2DRender->RenderFillRect( rect, dwColor );
		}
		p2DRender->TextOut( nFontHeight + 5, 0, pWndButton->GetTitle(), dwColor );
	}
		/*
		if(m_bCheck && m_bEnable == TRUE)
			;//p2DRender->PaintImage(lpRadioBitmap2,CPtSz(1,1,14,14),0);
		else
			;//p2DRender->PaintImage(lpRadioBitmap1,CPtSz(1,1,14,14),0);
		p2DRender->TextOut( nFontHeight, 0, m_strTitle );
		*/

}
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

void CTheme::RenderWndButtonText( C2DRender* p2DRender, CWndButton* pWndButton  )
{
	BOOL  bHighLight  = pWndButton->IsHighLight();
	BOOL  bEnable     = pWndButton->IsWindowEnabled();
	BOOL  bPush       = pWndButton->IsPush();
	DWORD dwColor     = GetButtonFontColor( pWndButton );
	POINT pt          = GetButtonTextPos( p2DRender, pWndButton );

	p2DRender->TextOut( pt.x, pt.y, pWndButton->GetTitle(), dwColor);
}

void CTheme::RenderWndTaskBar( C2DRender* p2DRender, CRect* pRect )
{
	CRect rect = *pRect;

	CTexture texture
		= m_texWndPaper;
	texture.SetAutoFree( FALSE );

	FLOAT fu = (FLOAT)pRect->Width()  / texture.m_size.cx;
	FLOAT fv = (FLOAT)pRect->Height() / texture.m_size.cy;
	texture.m_size.cx = pRect->Width();
	texture.m_size.cy = pRect->Height();
	texture.m_fuLT = 0.0f; texture.m_fvLT = 0.0f;
	texture.m_fuRT = fu  ; texture.m_fvRT = 0.0f;
	texture.m_fuLB = 0.0f; texture.m_fvLB = fv  ;
	texture.m_fuRB = fu  ; texture.m_fvRB = fv  ;
	p2DRender->RenderTexture( CPoint( 0, 0), &texture );

	// 테두리 박스 
	/*
	DWORD dwColor1t = D3DCOLOR_ARGB( 255,  91, 104, 205 );
	DWORD dwColor2t = D3DCOLOR_ARGB( 255, 116, 128, 220 );
	DWORD dwColor3t = D3DCOLOR_ARGB( 255, 143, 173, 245 );
	DWORD dwColor1b = D3DCOLOR_ARGB( 255,  41, 104, 155 );
	DWORD dwColor2b = D3DCOLOR_ARGB( 255,  66,  78, 170 );
	DWORD dwColor3b = D3DCOLOR_ARGB( 255,   3,  33, 105 );
*/
	DWORD dwColor0 = D3DCOLOR_ARGB( 150, 100, 100, 100 );
	DWORD dwColor1 = D3DCOLOR_ARGB( 250, 255, 255, 255 );//D3DCOLOR_ARGB( 255, 130, 130, 230 );//
	DWORD dwColor2 = D3DCOLOR_ARGB( 50,    0,   0,  00 );//D3DCOLOR_ARGB( 255,  50,  50, 100 );//
	DWORD dwColor3 = D3DCOLOR_ARGB( 200, 150, 150, 150 );//D3DCOLOR_ARGB( 255, 180, 180, 220 );//

	//DWORD dwColor1 = D3DCOLOR_ARGB( 100,   0,   0,   0 );
	//DWORD dwColor2 = D3DCOLOR_ARGB( 150, 255, 255, 255 );
	//DWORD dwColor3 = D3DCOLOR_ARGB( 100,  00,  00,  00 );

	GradationRect( p2DRender, &rect, dwColor1 ,dwColor2, dwColor3, 40 );
	//p2DRender->RenderLine( CPoint( rect.left, rect.top ), CPoint( rect.right, rect.top ), dwColor3);
	
	rect = *pRect;//GetWindowRect();
	rect.DeflateRect( 3, 3);
	rect.left = 65;
	//rect.right = 240;
	rect.right -= 90;
	//p2DRender->RenderRoundRect( rect, dwColor0 );
	rect.DeflateRect( 1, 1);

//	rect = *pRect;//GetWindowRect();
	int i = 0;
for( i = 0; i < rect.Width() / 32; i++ )
		;//p2DRender->RenderTriangle( CPoint( rect.left+ 16 + i * 32, 3 ), CPoint( rect.left + 3 + i * 32, 32 - 3 ), CPoint( rect.left + 32 - 3 + i * 32, 32 - 3 ), D3DCOLOR_ARGB( 100, 200, 170, 170 ) );

	//GradationRect( p2DRender, &rect, dwColor3 ,dwColor2, dwColor1, 80 );
}
void CTheme::RenderWndMenuTask( C2DRender* p2DRender, CRect* pRect )
{
}
void CTheme::RenderWndMenu( C2DRender* p2DRender, CRect* pRect )
{
	RenderWndBaseFrame( p2DRender, pRect );
	/*
	CRect rect = *pRect;
	// 테두리 박스 
	p2DRender->RenderRoundRect( rect, D3DCOLOR_ARGB( 155, 100, 100, 200 ) );
	rect.DeflateRect(1,1);
	p2DRender->RenderRoundRect( rect, D3DCOLOR_ARGB( 155, 180, 180, 220 ) );
	rect.DeflateRect(1,1);
	p2DRender->RenderRoundRect( rect, D3DCOLOR_ARGB( 155, 180, 180, 220 ) );
	rect.DeflateRect(1,1);
	p2DRender->RenderRoundRect( rect, D3DCOLOR_ARGB( 155, 50, 50, 150 ) );
	*/
}
void CTheme::RenderWndMenuItem( C2DRender* p2DRender, CWndButton* pWndButton )
{
}
BOOL CTheme::MakeGaugeVertex( LPDIRECT3DDEVICE9 pd3dDevice, CRect* pRect, DWORD dwColor, LPDIRECT3DVERTEXBUFFER9 pVB, CTexture* pTexture )
{
	CPoint pt = pRect->TopLeft();
	CPoint ptCenter = pTexture->m_ptCenter;
	pt -= ptCenter;

	///////////////////////////////////////////////////////////////
	int nTexWidth = ( pTexture->m_size.cx ) / 3;
	int nTexHeight = pTexture->m_size.cy;

	FLOAT left   = pt.x;
	FLOAT top    = pt.y;
	FLOAT right  = pt.x + nTexWidth;//( pTexture->m_size.cx );
	FLOAT bottom = pt.y + nTexHeight;//( pTexture->m_size.cy );

	int nWidth = ( pRect->Width() / nTexWidth );// - 2;

	// 기본 패턴으로 완성될 수 있는건 2이다. 2보다 작으면 이미지가 깨질 수 있으니 리턴.
	if( nWidth < 2 )
		return FALSE;
	
	int nTileNum = 3;
	int nVertexNum = 3 * 6;
	
	TEXTUREVERTEX2* pVertices,* pVertices_;
	HRESULT hr = pVB->Lock( 0, sizeof(TEXTUREVERTEX2) * nVertexNum, (void**) &pVertices_, D3DLOCK_DISCARD );
	if(hr != D3D_OK) return FALSE;
	{
		SIZE size = pTexture->m_size;//
		SIZE sizePitch = pTexture->m_sizePitch;//
		size.cx /= 3;
		
		pVertices = pVertices_;
		int i = 0;
for( i = 0; i < nVertexNum; i++ )
		{
			pVertices->vec.z = 0;
			pVertices->rhw = 1.0f;
			pVertices->color = dwColor;
			pVertices++;
		}
		pVertices = pVertices_;

		left   = pt.x;
		right  = pt.x + nTexWidth;
			
		pVertices->vec.x = (FLOAT)left - 0.5f;
		pVertices->vec.y = (FLOAT)top - 0.5f;
		pVertices->u = 0.0f;
		pVertices->v = 0.0f;
		pVertices++;

		pVertices->vec.x = (FLOAT)right - 0.5f;
		pVertices->vec.y = (FLOAT)top - 0.5f;
		pVertices->u = (FLOAT)size.cx / sizePitch.cx;
		pVertices->v = 0.0f;
		pVertices++;

		pVertices->vec.x = (FLOAT)left - 0.5f;
		pVertices->vec.y = (FLOAT)bottom - 0.5f;
		pVertices->u = 0.0f;
		pVertices->v = (FLOAT)size.cy / sizePitch.cy;
		pVertices++;

		pVertices->vec.x = (FLOAT)right - 0.5f;
		pVertices->vec.y = (FLOAT)top - 0.5f;
		pVertices->u = (FLOAT)size.cx / sizePitch.cx;
		pVertices->v = 0.0f;
		pVertices++;
		
		pVertices->vec.x = (FLOAT)left - 0.5f;
		pVertices->vec.y = (FLOAT)bottom - 0.5f;
		pVertices->u = 0.0f;
		pVertices->v = (FLOAT)size.cy / sizePitch.cy;
		pVertices++;
		
		pVertices->vec.x = (FLOAT)right - 0.5f;
		pVertices->vec.y = (FLOAT)bottom - 0.5f;
		pVertices->u = (FLOAT)size.cx / sizePitch.cx;
		pVertices->v = (FLOAT)size.cy / sizePitch.cy;
		pVertices++;

		//////////////////////////////////
		
		left   = pt.x + nTexWidth;
		right  = pt.x + nTexWidth + ( ( nWidth - 2 ) * nTexWidth );
		
		pVertices->vec.x = (FLOAT)left - 0.5f;
		pVertices->vec.y = (FLOAT)top - 0.5f;
		pVertices->u = ( (FLOAT)size.cx / sizePitch.cx ) * 1.0f;
		pVertices->v = 0.0f;
		pVertices++;
		
		pVertices->vec.x = (FLOAT)right - 0.5f;
		pVertices->vec.y = (FLOAT)top - 0.5f;
		pVertices->u = ( (FLOAT)size.cx / sizePitch.cx ) * 2.0f;
		pVertices->v = 0.0f;
		pVertices++;
		
		pVertices->vec.x = (FLOAT)left - 0.5f;
		pVertices->vec.y = (FLOAT)bottom - 0.5f;
		pVertices->u = ( (FLOAT)size.cx / sizePitch.cx ) * 1.0f;
		pVertices->v = ( (FLOAT)size.cy / sizePitch.cy ) * 1.0f;
		pVertices++;
		
		pVertices->vec.x = (FLOAT)right - 0.5f;
		pVertices->vec.y = (FLOAT)top - 0.5f;
		pVertices->u = ( (FLOAT)size.cx / sizePitch.cx ) * 2.0f;
		pVertices->v = 0.0f;
		pVertices++;
		
		pVertices->vec.x = (FLOAT)left - 0.5f;
		pVertices->vec.y = (FLOAT)bottom - 0.5f;
		pVertices->u = ( (FLOAT)size.cx / sizePitch.cx ) * 1.0f;
		pVertices->v = ( (FLOAT)size.cy / sizePitch.cy ) * 1.0f;
		pVertices++;
		
		pVertices->vec.x = (FLOAT)right - 0.5f;
		pVertices->vec.y = (FLOAT)bottom - 0.5f;
		pVertices->u = ( (FLOAT)size.cx / sizePitch.cx ) * 2.0f;
		pVertices->v = ( (FLOAT)size.cy / sizePitch.cy ) * 1.0f;
		pVertices++;

		//////////////////////////////////
		left   = pt.x + ( ( nWidth - 1 ) * nTexWidth );
		right  = pt.x + ( ( nWidth ) * nTexWidth );

		pVertices->vec.x = (FLOAT)left - 0.5f;
		pVertices->vec.y = (FLOAT)top - 0.5f;
		pVertices->u = ( (FLOAT)size.cx / sizePitch.cx ) * 2.0f;
		pVertices->v = 0.0f;//(FLOAT)size.cy / sizePitch.cy;
		pVertices++;
		
		pVertices->vec.x = (FLOAT)right - 0.5f;
		pVertices->vec.y = (FLOAT)top - 0.5f;
		pVertices->u = ( (FLOAT)size.cx / sizePitch.cx ) * 3.0f;
		pVertices->v = 0.0f;
		pVertices++;
		
		pVertices->vec.x = (FLOAT)left - 0.5f;
		pVertices->vec.y = (FLOAT)bottom - 0.5f;
		pVertices->u = ( (FLOAT)size.cx / sizePitch.cx ) * 2.0f;
		pVertices->v = ( (FLOAT)size.cy / sizePitch.cy ) * 1.0f;
		pVertices++;
		
		pVertices->vec.x = (FLOAT)right - 0.5f;
		pVertices->vec.y = (FLOAT)top - 0.5f;
		pVertices->u = ( (FLOAT)size.cx / sizePitch.cx ) * 3.0f;
		pVertices->v = 0.0f;
		pVertices++;
		
		pVertices->vec.x = (FLOAT)left - 0.5f;
		pVertices->vec.y = (FLOAT)bottom - 0.5f;
		pVertices->u = ( (FLOAT)size.cx / sizePitch.cx ) * 2.0f;
		pVertices->v = ( (FLOAT)size.cy / sizePitch.cy ) * 1.0f;
		pVertices++;
		
		pVertices->vec.x = (FLOAT)right - 0.5f;
		pVertices->vec.y = (FLOAT)bottom - 0.5f;
		pVertices->u = ( (FLOAT)size.cx / sizePitch.cx ) * 3.0f;
		pVertices->v = ( (FLOAT)size.cy / sizePitch.cy ) * 1.0f;
		pVertices++;

	}
	pVB->Unlock(); 
	return TRUE;
}				
void CTheme::RenderGauge( LPDIRECT3DDEVICE9 pd3dDevice, LPDIRECT3DVERTEXBUFFER9 pVB, CTexture* pTexture )
{
	///////////////////////////////////////////////////////////////

	pd3dDevice->SetSamplerState( 0, D3DSAMP_ADDRESSU, 1 );
	pd3dDevice->SetSamplerState( 0, D3DSAMP_ADDRESSV, 1 );
	pd3dDevice->SetSamplerState( 0, D3DSAMP_MINFILTER, D3DTEXF_POINT );		
	pd3dDevice->SetSamplerState( 0, D3DSAMP_MAGFILTER, D3DTEXF_POINT );		
	pd3dDevice->SetSamplerState( 0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR );		
	pd3dDevice->SetSamplerState( 0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR );		

	pd3dDevice->SetRenderState( D3DRS_CULLMODE, D3DCULL_NONE );	
	pd3dDevice->SetRenderState( D3DRS_ALPHABLENDENABLE, TRUE );

	pd3dDevice->SetRenderState( D3DRS_TEXTUREFACTOR, D3DCOLOR_ARGB( 255, 0, 0, 0 ) );
	pd3dDevice->SetTextureStageState( 0, D3DTSS_COLOROP,   D3DTOP_SELECTARG1 );
	pd3dDevice->SetTextureStageState( 0, D3DTSS_COLORARG1, D3DTA_TEXTURE );
	pd3dDevice->SetTextureStageState( 0, D3DTSS_ALPHAOP,   D3DTOP_MODULATE );
	pd3dDevice->SetTextureStageState( 0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE );
	pd3dDevice->SetTextureStageState( 0, D3DTSS_ALPHAARG2, D3DTA_TFACTOR  );

	//pd3dDevice->SetRenderState( D3DRS_ALPHATESTENABLE,  TRUE );
	//pd3dDevice->SetRenderState( D3DRS_ALPHAREF,         0x08 );
	//pd3dDevice->SetRenderState( D3DRS_ALPHAFUNC,  D3DCMP_GREATEREQUAL );
	//pd3dDevice->SetRenderState( D3DRS_FILLMODE,   D3DFILL_SOLID );
	//pd3dDevice->SetRenderState( D3DRS_CULLMODE,   D3DCULL_CCW );
	//pd3dDevice->SetRenderState( D3DRS_STENCILENABLE,    FALSE );
	//pd3dDevice->SetRenderState( D3DRS_CLIPPING,         TRUE );
	//pd3dDevice->SetRenderState( D3DRS_CLIPPLANEENABLE,  FALSE );
	//pd3dDevice->SetRenderState( D3DRS_VERTEXBLEND,      D3DVBF_DISABLE );
	//pd3dDevice->SetRenderState( D3DRS_INDEXEDVERTEXBLENDENABLE, FALSE );
	//pd3dDevice->SetRenderState( D3DRS_FOGENABLE,        FALSE );
	//pd3dDevice->SetRenderState( D3DRS_COLORWRITEENABLE,
	//	D3DCOLORWRITEENABLE_RED  | D3DCOLORWRITEENABLE_GREEN |
	//	D3DCOLORWRITEENABLE_BLUE | D3DCOLORWRITEENABLE_ALPHA );
	pd3dDevice->SetTextureStageState( 0, D3DTSS_COLOROP,   D3DTOP_MODULATE );
	pd3dDevice->SetTextureStageState( 0, D3DTSS_COLORARG1, D3DTA_TEXTURE );
	pd3dDevice->SetTextureStageState( 0, D3DTSS_COLORARG2, D3DTA_DIFFUSE );
	pd3dDevice->SetTextureStageState( 0, D3DTSS_ALPHAOP,   D3DTOP_MODULATE );
	pd3dDevice->SetTextureStageState( 0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE );
	pd3dDevice->SetTextureStageState( 0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE );
	//pd3dDevice->SetTextureStageState( 0, D3DTSS_TEXCOORDINDEX, 0 );
	//pd3dDevice->SetTextureStageState( 0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE );
	pd3dDevice->SetTextureStageState( 1, D3DTSS_COLOROP,   D3DTOP_DISABLE );
	pd3dDevice->SetTextureStageState( 1, D3DTSS_ALPHAOP,   D3DTOP_DISABLE );
	//pd3dDevice->SetSamplerState( 0, D3DSAMP_MINFILTER, D3DTEXF_POINT );
	//pd3dDevice->SetSamplerState( 0, D3DSAMP_MAGFILTER, D3DTEXF_POINT );
	//pd3dDevice->SetSamplerState( 0, D3DSAMP_MIPFILTER, D3DTEXF_NONE );
	
	int nVertexNum = 3 * 6;
	pd3dDevice->SetVertexShader( NULL );
	pd3dDevice->SetTexture( 0, pTexture->m_pTexture );
	pd3dDevice->SetFVF( D3DFVF_TEXTUREVERTEX2 );
	pd3dDevice->SetStreamSource( 0, pVB, 0,sizeof( TEXTUREVERTEX2 ) );
	pd3dDevice->DrawPrimitive( D3DPT_TRIANGLELIST, 0, nVertexNum / 3 );
}				

void CTheme::RenderGauge( C2DRender* p2DRender, CRect* pRect, DWORD dwColor, LPDIRECT3DVERTEXBUFFER9 pVB, CTexture* pTexture )
{
//	pTexture = &m_texGauEmptyNormal;
    LPDIRECT3DDEVICE9 pd3dDevice = p2DRender->m_pd3dDevice; 
	CPoint pt = pRect->TopLeft();
	pt += p2DRender->m_ptOrigin;
	CPoint ptCenter = pTexture->m_ptCenter;
	pt -= ptCenter;

	///////////////////////////////////////////////////////////////
	int nTexWidth = ( pTexture->m_size.cx ) / 3;
	int nTexHeight = pTexture->m_size.cy;

	FLOAT left   = pt.x;
	FLOAT top    = pt.y;
	FLOAT right  = pt.x + nTexWidth;//( pTexture->m_size.cx );
	FLOAT bottom = pt.y + nTexHeight;//( pTexture->m_size.cy );

	int nWidth = ( pRect->Width() / nTexWidth );// - 2;

	// 기본 패턴으로 완성될 수 있는건 2이다. 2보다 작으면 이미지가 깨질 수 있으니 리턴.
	if( nWidth < 2 )
		return;
	
	int nTileNum = 3;
	int nVertexNum = 3 * 6;
	
	TEXTUREVERTEX2* pVertices,* pVertices_;
	HRESULT hr = pVB->Lock( 0, sizeof(TEXTUREVERTEX2) * nVertexNum, (void**) &pVertices_, D3DLOCK_DISCARD );
	if(hr != D3D_OK) return;
	{
		SIZE size = pTexture->m_size;//
		SIZE sizePitch = pTexture->m_sizePitch;//
		size.cx /= 3;
		
		pVertices = pVertices_;
		int i = 0;
for( i = 0; i < nVertexNum; i++ )
		{
			pVertices->vec.z = 0;
			pVertices->rhw = 1.0f;
			pVertices->color = dwColor;
			pVertices++;
		}
		pVertices = pVertices_;

		left   = pt.x;
		right  = pt.x + nTexWidth;
			
		pVertices->vec.x = (FLOAT)left - 0.5f;
		pVertices->vec.y = (FLOAT)top - 0.5f;
		pVertices->u = 0.0f;
		pVertices->v = 0.0f;
		pVertices++;

		pVertices->vec.x = (FLOAT)right - 0.5f;
		pVertices->vec.y = (FLOAT)top - 0.5f;
		pVertices->u = (FLOAT)size.cx / sizePitch.cx;
		pVertices->v = 0.0f;
		pVertices++;

		pVertices->vec.x = (FLOAT)left - 0.5f;
		pVertices->vec.y = (FLOAT)bottom - 0.5f;
		pVertices->u = 0.0f;
		pVertices->v = (FLOAT)size.cy / sizePitch.cy;
		pVertices++;

		pVertices->vec.x = (FLOAT)right - 0.5f;
		pVertices->vec.y = (FLOAT)top - 0.5f;
		pVertices->u = (FLOAT)size.cx / sizePitch.cx;
		pVertices->v = 0.0f;
		pVertices++;
		
		pVertices->vec.x = (FLOAT)left - 0.5f;
		pVertices->vec.y = (FLOAT)bottom - 0.5f;
		pVertices->u = 0.0f;
		pVertices->v = (FLOAT)size.cy / sizePitch.cy;
		pVertices++;
		
		pVertices->vec.x = (FLOAT)right - 0.5f;
		pVertices->vec.y = (FLOAT)bottom - 0.5f;
		pVertices->u = (FLOAT)size.cx / sizePitch.cx;
		pVertices->v = (FLOAT)size.cy / sizePitch.cy;
		pVertices++;

		//////////////////////////////////
		
		left   = pt.x + nTexWidth;
		right  = pt.x + nTexWidth + ( ( nWidth - 2 ) * nTexWidth );
		
		pVertices->vec.x = (FLOAT)left - 0.5f;
		pVertices->vec.y = (FLOAT)top - 0.5f;
		pVertices->u = ( (FLOAT)size.cx / sizePitch.cx ) * 1.0f;
		pVertices->v = 0.0f;
		pVertices++;
		
		pVertices->vec.x = (FLOAT)right - 0.5f;
		pVertices->vec.y = (FLOAT)top - 0.5f;
		pVertices->u = ( (FLOAT)size.cx / sizePitch.cx ) * 2.0f;
		pVertices->v = 0.0f;
		pVertices++;
		
		pVertices->vec.x = (FLOAT)left - 0.5f;
		pVertices->vec.y = (FLOAT)bottom - 0.5f;
		pVertices->u = ( (FLOAT)size.cx / sizePitch.cx ) * 1.0f;
		pVertices->v = ( (FLOAT)size.cy / sizePitch.cy ) * 1.0f;
		pVertices++;
		
		pVertices->vec.x = (FLOAT)right - 0.5f;
		pVertices->vec.y = (FLOAT)top - 0.5f;
		pVertices->u = ( (FLOAT)size.cx / sizePitch.cx ) * 2.0f;
		pVertices->v = 0.0f;
		pVertices++;
		
		pVertices->vec.x = (FLOAT)left - 0.5f;
		pVertices->vec.y = (FLOAT)bottom - 0.5f;
		pVertices->u = ( (FLOAT)size.cx / sizePitch.cx ) * 1.0f;
		pVertices->v = ( (FLOAT)size.cy / sizePitch.cy ) * 1.0f;
		pVertices++;
		
		pVertices->vec.x = (FLOAT)right - 0.5f;
		pVertices->vec.y = (FLOAT)bottom - 0.5f;
		pVertices->u = ( (FLOAT)size.cx / sizePitch.cx ) * 2.0f;
		pVertices->v = ( (FLOAT)size.cy / sizePitch.cy ) * 1.0f;
		pVertices++;

		//////////////////////////////////
		left   = pt.x + ( ( nWidth - 1 ) * nTexWidth );
		right  = pt.x + ( ( nWidth ) * nTexWidth );

		pVertices->vec.x = (FLOAT)left - 0.5f;
		pVertices->vec.y = (FLOAT)top - 0.5f;
		pVertices->u = ( (FLOAT)size.cx / sizePitch.cx ) * 2.0f;
		pVertices->v = 0.0f;//(FLOAT)size.cy / sizePitch.cy;
		pVertices++;
		
		pVertices->vec.x = (FLOAT)right - 0.5f;
		pVertices->vec.y = (FLOAT)top - 0.5f;
		pVertices->u = ( (FLOAT)size.cx / sizePitch.cx ) * 3.0f;
		pVertices->v = 0.0f;
		pVertices++;
		
		pVertices->vec.x = (FLOAT)left - 0.5f;
		pVertices->vec.y = (FLOAT)bottom - 0.5f;
		pVertices->u = ( (FLOAT)size.cx / sizePitch.cx ) * 2.0f;
		pVertices->v = ( (FLOAT)size.cy / sizePitch.cy ) * 1.0f;
		pVertices++;
		
		pVertices->vec.x = (FLOAT)right - 0.5f;
		pVertices->vec.y = (FLOAT)top - 0.5f;
		pVertices->u = ( (FLOAT)size.cx / sizePitch.cx ) * 3.0f;
		pVertices->v = 0.0f;
		pVertices++;
		
		pVertices->vec.x = (FLOAT)left - 0.5f;
		pVertices->vec.y = (FLOAT)bottom - 0.5f;
		pVertices->u = ( (FLOAT)size.cx / sizePitch.cx ) * 2.0f;
		pVertices->v = ( (FLOAT)size.cy / sizePitch.cy ) * 1.0f;
		pVertices++;
		
		pVertices->vec.x = (FLOAT)right - 0.5f;
		pVertices->vec.y = (FLOAT)bottom - 0.5f;
		pVertices->u = ( (FLOAT)size.cx / sizePitch.cx ) * 3.0f;
		pVertices->v = ( (FLOAT)size.cy / sizePitch.cy ) * 1.0f;
		pVertices++;

	}
	pVB->Unlock(); 

	///////////////////////////////////////////////////////////////

	pd3dDevice->SetSamplerState( 0, D3DSAMP_ADDRESSU, 1 );
	pd3dDevice->SetSamplerState( 0, D3DSAMP_ADDRESSV, 1 );
	pd3dDevice->SetSamplerState( 0, D3DSAMP_MINFILTER, D3DTEXF_POINT );		
	pd3dDevice->SetSamplerState( 0, D3DSAMP_MAGFILTER, D3DTEXF_POINT );		
	pd3dDevice->SetSamplerState( 0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR );		
	pd3dDevice->SetSamplerState( 0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR );		

	pd3dDevice->SetRenderState( D3DRS_CULLMODE, D3DCULL_NONE );	
	pd3dDevice->SetRenderState( D3DRS_ALPHABLENDENABLE, TRUE );

	pd3dDevice->SetRenderState( D3DRS_TEXTUREFACTOR, D3DCOLOR_ARGB( 255, 0, 0, 0 ) );
	pd3dDevice->SetTextureStageState( 0, D3DTSS_COLOROP,   D3DTOP_SELECTARG1 );
	pd3dDevice->SetTextureStageState( 0, D3DTSS_COLORARG1, D3DTA_TEXTURE );
	pd3dDevice->SetTextureStageState( 0, D3DTSS_ALPHAOP,   D3DTOP_MODULATE );
	pd3dDevice->SetTextureStageState( 0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE );
	pd3dDevice->SetTextureStageState( 0, D3DTSS_ALPHAARG2, D3DTA_TFACTOR  );

	//pd3dDevice->SetRenderState( D3DRS_ALPHATESTENABLE,  TRUE );
	//pd3dDevice->SetRenderState( D3DRS_ALPHAREF,         0x08 );
	//pd3dDevice->SetRenderState( D3DRS_ALPHAFUNC,  D3DCMP_GREATEREQUAL );
	//pd3dDevice->SetRenderState( D3DRS_FILLMODE,   D3DFILL_SOLID );
	//pd3dDevice->SetRenderState( D3DRS_CULLMODE,   D3DCULL_CCW );
	//pd3dDevice->SetRenderState( D3DRS_STENCILENABLE,    FALSE );
	//pd3dDevice->SetRenderState( D3DRS_CLIPPING,         TRUE );
	//pd3dDevice->SetRenderState( D3DRS_CLIPPLANEENABLE,  FALSE );
	//pd3dDevice->SetRenderState( D3DRS_VERTEXBLEND,      D3DVBF_DISABLE );
	//pd3dDevice->SetRenderState( D3DRS_INDEXEDVERTEXBLENDENABLE, FALSE );
	//pd3dDevice->SetRenderState( D3DRS_FOGENABLE,        FALSE );
	//pd3dDevice->SetRenderState( D3DRS_COLORWRITEENABLE,
	//	D3DCOLORWRITEENABLE_RED  | D3DCOLORWRITEENABLE_GREEN |
	//	D3DCOLORWRITEENABLE_BLUE | D3DCOLORWRITEENABLE_ALPHA );
	pd3dDevice->SetTextureStageState( 0, D3DTSS_COLOROP,   D3DTOP_MODULATE );
	pd3dDevice->SetTextureStageState( 0, D3DTSS_COLORARG1, D3DTA_TEXTURE );
	pd3dDevice->SetTextureStageState( 0, D3DTSS_COLORARG2, D3DTA_DIFFUSE );
	pd3dDevice->SetTextureStageState( 0, D3DTSS_ALPHAOP,   D3DTOP_MODULATE );
	pd3dDevice->SetTextureStageState( 0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE );
	pd3dDevice->SetTextureStageState( 0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE );
	//pd3dDevice->SetTextureStageState( 0, D3DTSS_TEXCOORDINDEX, 0 );
	//pd3dDevice->SetTextureStageState( 0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE );
	pd3dDevice->SetTextureStageState( 1, D3DTSS_COLOROP,   D3DTOP_DISABLE );
	pd3dDevice->SetTextureStageState( 1, D3DTSS_ALPHAOP,   D3DTOP_DISABLE );
	//pd3dDevice->SetSamplerState( 0, D3DSAMP_MINFILTER, D3DTEXF_POINT );
	//pd3dDevice->SetSamplerState( 0, D3DSAMP_MAGFILTER, D3DTEXF_POINT );
	//pd3dDevice->SetSamplerState( 0, D3DSAMP_MIPFILTER, D3DTEXF_NONE );
	
	pd3dDevice->SetVertexShader( NULL );
	pd3dDevice->SetTexture( 0, pTexture->m_pTexture );
	pd3dDevice->SetFVF( D3DFVF_TEXTUREVERTEX2 );
	pd3dDevice->SetStreamSource( 0, pVB, 0,sizeof( TEXTUREVERTEX2 ) );
	pd3dDevice->DrawPrimitive( D3DPT_TRIANGLELIST, 0, nVertexNum / 3 );
}				
/*
void CTheme::RenderWndGauge( C2DRender* p2DRender, CRect* pRect, DWORD dwColor )
{
	CRect rect = *pRect;
	rect += p2DRender->m_ptOrigin;
	DRAWVERTEX* pDrawVertices;
	HRESULT hr = m_pVBGauge->Lock( 0,sizeof(DRAWVERTEX)*42,(void**)&pDrawVertices, D3DLOCK_DISCARD );
	DWORD dwRed1   = ( dwColor & 0x00ff0000 ) >> 16;
	DWORD dwGreen1 = ( dwColor & 0x0000ff00 ) >> 8;
	DWORD dwBlue1  = ( dwColor & 0x000000ff );
	DWORD dwRed2   = dwRed1 / 2;
	DWORD dwGreen2 = dwGreen1 / 2;
	DWORD dwBlue2  = dwBlue1 / 2;
	DWORD dwAlpha1 = 255;
	DWORD dwAlpha2 = ( dwColor & 0xff000000 ) >> 24;

	// left top
	pDrawVertices->x = (FLOAT)rect.left  + 5; pDrawVertices->y = (FLOAT)rect.top     + 0; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = D3DCOLOR_ARGB( dwAlpha2, dwRed2, dwGreen2, dwBlue2 );  pDrawVertices++; // 0
	pDrawVertices->x = (FLOAT)rect.left  + 0; pDrawVertices->y = (FLOAT)rect.top     + 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = D3DCOLOR_ARGB( dwAlpha2, dwRed2, dwGreen2, dwBlue2 );  pDrawVertices++; // 1
	pDrawVertices->x = (FLOAT)rect.left  + 5; pDrawVertices->y = (FLOAT)rect.top     + 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = D3DCOLOR_ARGB( dwAlpha2, dwRed1, dwGreen1, dwBlue1 );  pDrawVertices++; // 2

	// top
	pDrawVertices->x = (FLOAT)rect.left  + 5; pDrawVertices->y = (FLOAT)rect.top     + 0; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = D3DCOLOR_ARGB( dwAlpha2, dwRed2, dwGreen2, dwBlue2 );  pDrawVertices++; // 3
	pDrawVertices->x = (FLOAT)rect.right - 5; pDrawVertices->y = (FLOAT)rect.top     + 0; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = D3DCOLOR_ARGB( dwAlpha2, dwRed2, dwGreen2, dwBlue2 );  pDrawVertices++; // 4
	pDrawVertices->x = (FLOAT)rect.left  + 5; pDrawVertices->y = (FLOAT)rect.top     + 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = D3DCOLOR_ARGB( dwAlpha2, dwRed1, dwGreen1, dwBlue1 );  pDrawVertices++; // 5
	pDrawVertices->x = (FLOAT)rect.right - 5; pDrawVertices->y = (FLOAT)rect.top     + 0; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = D3DCOLOR_ARGB( dwAlpha2, dwRed2, dwGreen2, dwBlue2 );  pDrawVertices++; // 6
	pDrawVertices->x = (FLOAT)rect.left  + 5; pDrawVertices->y = (FLOAT)rect.top     + 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = D3DCOLOR_ARGB( dwAlpha2, dwRed1, dwGreen1, dwBlue1 );  pDrawVertices++; // 7
	pDrawVertices->x = (FLOAT)rect.right - 5; pDrawVertices->y = (FLOAT)rect.top     + 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = D3DCOLOR_ARGB( dwAlpha2, dwRed1, dwGreen1, dwBlue1 );  pDrawVertices++; // 8

	// right top
	pDrawVertices->x = (FLOAT)rect.right - 5; pDrawVertices->y = (FLOAT)rect.top     - 0; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = D3DCOLOR_ARGB( dwAlpha2, dwRed2, dwGreen2, dwBlue2 );  pDrawVertices++; // 9
	pDrawVertices->x = (FLOAT)rect.right - 0; pDrawVertices->y = (FLOAT)rect.top     + 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = D3DCOLOR_ARGB( dwAlpha2, dwRed2, dwGreen2, dwBlue2 );  pDrawVertices++; // 10
	pDrawVertices->x = (FLOAT)rect.right - 5; pDrawVertices->y = (FLOAT)rect.top     + 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = D3DCOLOR_ARGB( dwAlpha2, dwRed1, dwGreen1, dwBlue1 );  pDrawVertices++; // 11

	// left

	pDrawVertices->x = (FLOAT)rect.left  + 0; pDrawVertices->y = (FLOAT)rect.top     + 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = D3DCOLOR_ARGB( dwAlpha2, dwRed2, dwGreen2, dwBlue2 );  pDrawVertices++; // 12
	pDrawVertices->x = (FLOAT)rect.left  + 0; pDrawVertices->y = (FLOAT)rect.bottom  - 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = D3DCOLOR_ARGB( dwAlpha2, dwRed2, dwGreen2, dwBlue2 );  pDrawVertices++; // 13
	pDrawVertices->x = (FLOAT)rect.left  + 5; pDrawVertices->y = (FLOAT)rect.top     + 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = D3DCOLOR_ARGB( dwAlpha2, dwRed1, dwGreen1, dwBlue1 );  pDrawVertices++; // 14
	pDrawVertices->x = (FLOAT)rect.left  + 0; pDrawVertices->y = (FLOAT)rect.bottom  - 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = D3DCOLOR_ARGB( dwAlpha2, dwRed2, dwGreen2, dwBlue2 );  pDrawVertices++; // 15
	pDrawVertices->x = (FLOAT)rect.left  + 5; pDrawVertices->y = (FLOAT)rect.top     + 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = D3DCOLOR_ARGB( dwAlpha2, dwRed1, dwGreen1, dwBlue1 );  pDrawVertices++; // 16
	pDrawVertices->x = (FLOAT)rect.left  + 5; pDrawVertices->y = (FLOAT)rect.bottom  - 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = D3DCOLOR_ARGB( dwAlpha2, dwRed2, dwGreen2, dwBlue2 );  pDrawVertices++; // 16

	// middle

	pDrawVertices->x = (FLOAT)rect.left  + 5; pDrawVertices->y = (FLOAT)rect.top     + 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = D3DCOLOR_ARGB( dwAlpha2, dwRed1, dwGreen1, dwBlue1 ); pDrawVertices++; // 12
	pDrawVertices->x = (FLOAT)rect.right - 5; pDrawVertices->y = (FLOAT)rect.top     + 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = D3DCOLOR_ARGB( dwAlpha2, dwRed1, dwGreen1, dwBlue1 ); pDrawVertices++; // 13
	pDrawVertices->x = (FLOAT)rect.left  + 5; pDrawVertices->y = (FLOAT)rect.bottom  - 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = D3DCOLOR_ARGB(     99,      0,        0,         0 ); pDrawVertices++; // 14
	pDrawVertices->x = (FLOAT)rect.right - 5; pDrawVertices->y = (FLOAT)rect.top     + 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = D3DCOLOR_ARGB( dwAlpha2, dwRed1, dwGreen1, dwBlue1 ); pDrawVertices++; // 15
	pDrawVertices->x = (FLOAT)rect.left  + 5; pDrawVertices->y = (FLOAT)rect.bottom  - 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = D3DCOLOR_ARGB(     99,      0,        0,       0   ); pDrawVertices++; // 16
	pDrawVertices->x = (FLOAT)rect.right - 5; pDrawVertices->y = (FLOAT)rect.bottom  - 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = D3DCOLOR_ARGB(     99,      0,        0,       0   ); pDrawVertices++; // 16

	// right

	pDrawVertices->x = (FLOAT)rect.right - 5; pDrawVertices->y = (FLOAT)rect.top     + 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = D3DCOLOR_ARGB( dwAlpha2, dwRed1, dwGreen1, dwBlue1 ); pDrawVertices++; // 12
	pDrawVertices->x = (FLOAT)rect.right - 5; pDrawVertices->y = (FLOAT)rect.bottom  - 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = D3DCOLOR_ARGB( dwAlpha2, dwRed2, dwGreen2, dwBlue2 ); pDrawVertices++; // 13
	pDrawVertices->x = (FLOAT)rect.right - 0; pDrawVertices->y = (FLOAT)rect.top     + 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = D3DCOLOR_ARGB( dwAlpha2, dwRed2, dwGreen2, dwBlue2 ); pDrawVertices++; // 14
	pDrawVertices->x = (FLOAT)rect.right - 5; pDrawVertices->y = (FLOAT)rect.bottom  - 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = D3DCOLOR_ARGB( dwAlpha2, dwRed1, dwGreen1, dwBlue1 ); pDrawVertices++; // 15
	pDrawVertices->x = (FLOAT)rect.right - 0; pDrawVertices->y = (FLOAT)rect.top     + 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = D3DCOLOR_ARGB( dwAlpha2, dwRed2, dwGreen2, dwBlue2 ); pDrawVertices++; // 16
	pDrawVertices->x = (FLOAT)rect.right - 0; pDrawVertices->y = (FLOAT)rect.bottom  - 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = D3DCOLOR_ARGB( dwAlpha2, dwRed2, dwGreen2, dwBlue2 ); pDrawVertices++; // 16

	// left bottom
	pDrawVertices->x = (FLOAT)rect.left  + 0; pDrawVertices->y = (FLOAT)rect.bottom  - 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = D3DCOLOR_ARGB( dwAlpha2, dwRed2, dwGreen2, dwBlue2 ); pDrawVertices++; // 0
	pDrawVertices->x = (FLOAT)rect.left  + 5; pDrawVertices->y = (FLOAT)rect.bottom  - 0; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = D3DCOLOR_ARGB( dwAlpha2, dwRed1, dwGreen1, dwBlue1 ); pDrawVertices++; // 1
	pDrawVertices->x = (FLOAT)rect.left  + 5; pDrawVertices->y = (FLOAT)rect.bottom  - 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = D3DCOLOR_ARGB( dwAlpha2, dwRed2, dwGreen2, dwBlue2 ); pDrawVertices++; // 2

	// bottom
	pDrawVertices->x = (FLOAT)rect.left  + 5; pDrawVertices->y = (FLOAT)rect.bottom  - 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = D3DCOLOR_ARGB( dwAlpha2, dwRed2, dwGreen2, dwBlue2 ); pDrawVertices++; // 12
	pDrawVertices->x = (FLOAT)rect.right - 5; pDrawVertices->y = (FLOAT)rect.bottom  - 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = D3DCOLOR_ARGB( dwAlpha2, dwRed2, dwGreen2, dwBlue2 ); pDrawVertices++; // 13
	pDrawVertices->x = (FLOAT)rect.left  + 5; pDrawVertices->y = (FLOAT)rect.bottom  - 0; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = D3DCOLOR_ARGB( dwAlpha2, dwRed1, dwGreen1, dwBlue1 ); pDrawVertices++; // 14
	pDrawVertices->x = (FLOAT)rect.right - 5; pDrawVertices->y = (FLOAT)rect.bottom  - 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = D3DCOLOR_ARGB( dwAlpha2, dwRed2, dwGreen2, dwBlue2 ); pDrawVertices++; // 15
	pDrawVertices->x = (FLOAT)rect.left  + 5; pDrawVertices->y = (FLOAT)rect.bottom  - 0; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = D3DCOLOR_ARGB( dwAlpha2, dwRed1, dwGreen1, dwBlue1 ); pDrawVertices++; // 16
	pDrawVertices->x = (FLOAT)rect.right - 5; pDrawVertices->y = (FLOAT)rect.bottom  - 0; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = D3DCOLOR_ARGB( dwAlpha2, dwRed1, dwGreen1, dwBlue1 ); pDrawVertices++; // 16

	// right bottom
	pDrawVertices->x = (FLOAT)rect.right - 0; pDrawVertices->y = (FLOAT)rect.bottom  - 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = D3DCOLOR_ARGB( dwAlpha2, dwRed2, dwGreen2, dwBlue2 ); pDrawVertices++; // 9
	pDrawVertices->x = (FLOAT)rect.right - 5; pDrawVertices->y = (FLOAT)rect.bottom  - 0; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = D3DCOLOR_ARGB( dwAlpha2, dwRed1, dwGreen1, dwBlue1 ); pDrawVertices++; // 10
	pDrawVertices->x = (FLOAT)rect.right - 5; pDrawVertices->y = (FLOAT)rect.bottom  - 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = D3DCOLOR_ARGB( dwAlpha2, dwRed2, dwGreen2, dwBlue2 ); pDrawVertices++; // 11


	m_pVBGauge->Unlock();

	p2DRender->m_pd3dDevice->SetTexture( 0, NULL );
	p2DRender->m_pd3dDevice->SetFVF( D3DFVF_DRAWVERTEX );
	p2DRender->m_pd3dDevice->SetStreamSource( 0, m_pVBGauge, 0,sizeof( DRAWVERTEX ) );
	p2DRender->m_pd3dDevice->DrawPrimitive( D3DPT_TRIANGLELIST, 0, 14 );
}
void CTheme::RenderWndGauge2( C2DRender* p2DRender, CRect* pRect, DWORD dwColor )
{
	CRect rect = *pRect;
	rect += p2DRender->m_ptOrigin;
	DRAWVERTEX* pDrawVertices;
	HRESULT hr = m_pVBGauge->Lock( 0,sizeof(DRAWVERTEX)*42,(void**)&pDrawVertices, 0 );

	// left top
	pDrawVertices->x = (FLOAT)rect.left  + 5; pDrawVertices->y = (FLOAT)rect.top     + 0; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = 0xff700000; pDrawVertices++; // 0
	pDrawVertices->x = (FLOAT)rect.left  + 0; pDrawVertices->y = (FLOAT)rect.top     + 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = 0xff700000; pDrawVertices++; // 1
	pDrawVertices->x = (FLOAT)rect.left  + 5; pDrawVertices->y = (FLOAT)rect.top     + 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = 0xffff0000; pDrawVertices++; // 2

	// top
	pDrawVertices->x = (FLOAT)rect.left  + 5; pDrawVertices->y = (FLOAT)rect.top     + 0; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = 0xff700000; pDrawVertices++; // 3
	pDrawVertices->x = (FLOAT)rect.right - 5; pDrawVertices->y = (FLOAT)rect.top     + 0; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = 0xff700000; pDrawVertices++; // 4
	pDrawVertices->x = (FLOAT)rect.left  + 5; pDrawVertices->y = (FLOAT)rect.top     + 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = 0xffff0000; pDrawVertices++; // 5
	pDrawVertices->x = (FLOAT)rect.right - 5; pDrawVertices->y = (FLOAT)rect.top     + 0; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = 0xff700000; pDrawVertices++; // 6
	pDrawVertices->x = (FLOAT)rect.left  + 5; pDrawVertices->y = (FLOAT)rect.top     + 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = 0xffff0000; pDrawVertices++; // 7
	pDrawVertices->x = (FLOAT)rect.right - 5; pDrawVertices->y = (FLOAT)rect.top     + 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = 0xffff0000; pDrawVertices++; // 8

	// right top
	pDrawVertices->x = (FLOAT)rect.right - 5; pDrawVertices->y = (FLOAT)rect.top     - 0; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = 0xff700000; pDrawVertices++; // 9
	pDrawVertices->x = (FLOAT)rect.right - 0; pDrawVertices->y = (FLOAT)rect.top     + 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = 0xff700000; pDrawVertices++; // 10
	pDrawVertices->x = (FLOAT)rect.right - 5; pDrawVertices->y = (FLOAT)rect.top     + 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = 0xffff0000; pDrawVertices++; // 11

	// left

	pDrawVertices->x = (FLOAT)rect.left  + 0; pDrawVertices->y = (FLOAT)rect.top     + 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = 0xff700000; pDrawVertices++; // 12
	pDrawVertices->x = (FLOAT)rect.left  + 0; pDrawVertices->y = (FLOAT)rect.bottom  - 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = 0xff700000; pDrawVertices++; // 13
	pDrawVertices->x = (FLOAT)rect.left  + 5; pDrawVertices->y = (FLOAT)rect.top     + 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = 0xffff0000; pDrawVertices++; // 14
	pDrawVertices->x = (FLOAT)rect.left  + 0; pDrawVertices->y = (FLOAT)rect.bottom  - 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = 0xff700000; pDrawVertices++; // 15
	pDrawVertices->x = (FLOAT)rect.left  + 5; pDrawVertices->y = (FLOAT)rect.top     + 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = 0xffff0000; pDrawVertices++; // 16
	pDrawVertices->x = (FLOAT)rect.left  + 5; pDrawVertices->y = (FLOAT)rect.bottom  - 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = 0xff700000; pDrawVertices++; // 16

	// middle

	pDrawVertices->x = (FLOAT)rect.left  + 5; pDrawVertices->y = (FLOAT)rect.top     + 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = 0xffff0000; pDrawVertices++; // 12
	pDrawVertices->x = (FLOAT)rect.right - 5; pDrawVertices->y = (FLOAT)rect.top     + 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = 0xffff0000; pDrawVertices++; // 13
	pDrawVertices->x = (FLOAT)rect.left  + 5; pDrawVertices->y = (FLOAT)rect.bottom  - 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = 0xff000000; pDrawVertices++; // 14
	pDrawVertices->x = (FLOAT)rect.right - 5; pDrawVertices->y = (FLOAT)rect.top     + 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = 0xffff0000; pDrawVertices++; // 15
	pDrawVertices->x = (FLOAT)rect.left  + 5; pDrawVertices->y = (FLOAT)rect.bottom  - 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = 0xff000000; pDrawVertices++; // 16
	pDrawVertices->x = (FLOAT)rect.right - 5; pDrawVertices->y = (FLOAT)rect.bottom  - 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = 0xff000000; pDrawVertices++; // 16

	// right

	pDrawVertices->x = (FLOAT)rect.right - 5; pDrawVertices->y = (FLOAT)rect.top     + 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = 0xffff0000; pDrawVertices++; // 12
	pDrawVertices->x = (FLOAT)rect.right - 5; pDrawVertices->y = (FLOAT)rect.bottom  - 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = 0xff700000; pDrawVertices++; // 13
	pDrawVertices->x = (FLOAT)rect.right - 0; pDrawVertices->y = (FLOAT)rect.top     + 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = 0xff700000; pDrawVertices++; // 14
	pDrawVertices->x = (FLOAT)rect.right - 5; pDrawVertices->y = (FLOAT)rect.bottom  - 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = 0xffff0000; pDrawVertices++; // 15
	pDrawVertices->x = (FLOAT)rect.right - 0; pDrawVertices->y = (FLOAT)rect.top     + 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = 0xff700000; pDrawVertices++; // 16
	pDrawVertices->x = (FLOAT)rect.right - 0; pDrawVertices->y = (FLOAT)rect.bottom  - 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = 0xff700000; pDrawVertices++; // 16

	// left bottom
	pDrawVertices->x = (FLOAT)rect.left  + 0; pDrawVertices->y = (FLOAT)rect.bottom  - 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = 0xff700000; pDrawVertices++; // 0
	pDrawVertices->x = (FLOAT)rect.left  + 5; pDrawVertices->y = (FLOAT)rect.bottom  - 0; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = 0xffff0000; pDrawVertices++; // 1
	pDrawVertices->x = (FLOAT)rect.left  + 5; pDrawVertices->y = (FLOAT)rect.bottom  - 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = 0xff700000; pDrawVertices++; // 2

	// bottom
	pDrawVertices->x = (FLOAT)rect.left  + 5; pDrawVertices->y = (FLOAT)rect.bottom  - 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = 0xff700000; pDrawVertices++; // 12
	pDrawVertices->x = (FLOAT)rect.right - 5; pDrawVertices->y = (FLOAT)rect.bottom  - 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = 0xff700000; pDrawVertices++; // 13
	pDrawVertices->x = (FLOAT)rect.left  + 5; pDrawVertices->y = (FLOAT)rect.bottom  - 0; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = 0xffff0000; pDrawVertices++; // 14
	pDrawVertices->x = (FLOAT)rect.right - 5; pDrawVertices->y = (FLOAT)rect.bottom  - 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = 0xff700000; pDrawVertices++; // 15
	pDrawVertices->x = (FLOAT)rect.left  + 5; pDrawVertices->y = (FLOAT)rect.bottom  - 0; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = 0xffff0000; pDrawVertices++; // 16
	pDrawVertices->x = (FLOAT)rect.right - 5; pDrawVertices->y = (FLOAT)rect.bottom  - 0; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = 0xffff0000; pDrawVertices++; // 16

	// right bottom
	pDrawVertices->x = (FLOAT)rect.right - 0; pDrawVertices->y = (FLOAT)rect.bottom  - 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = 0xff700000; pDrawVertices++; // 9
	pDrawVertices->x = (FLOAT)rect.right - 5; pDrawVertices->y = (FLOAT)rect.bottom  - 0; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = 0xffff0000; pDrawVertices++; // 10
	pDrawVertices->x = (FLOAT)rect.right - 5; pDrawVertices->y = (FLOAT)rect.bottom  - 5; pDrawVertices->z = 0.0f; pDrawVertices->rhw = 1.0f; pDrawVertices->color = 0xff700000; pDrawVertices++; // 11

	m_pVBGauge->Unlock();

	p2DRender->m_pd3dDevice->SetTexture( 0, NULL );
	p2DRender->m_pd3dDevice->SetFVF( D3DFVF_DRAWVERTEX );
	p2DRender->m_pd3dDevice->SetStreamSource( 0, m_pVBGauge,0, sizeof( DRAWVERTEX ) );
	p2DRender->m_pd3dDevice->DrawPrimitive( D3DPT_TRIANGLELIST, 0, 14 );
}






















*/

void CTheme::SetVersion(int Lang)
{
	switch( Lang )
	{
		case LANG_KOR:
#ifdef __TESTSERVER
			sprintf( g_szVersion, "%s %s T", __DATE__, __TIME__ );
#else
			sprintf( g_szVersion, "%s %s", __DATE__, __TIME__);
#endif
			break;
		case LANG_ENG:
			sprintf( g_szVersion, "%s %s_ENG", __DATE__, __TIME__);
			break;			
		case LANG_JAP:
			sprintf( g_szVersion, "%s %s_JPN", __DATE__, __TIME__ );
			break;			
		case LANG_CHI:
		case LANG_TWN:
			sprintf( g_szVersion, "%s %s_TWN", __DATE__, __TIME__ );
			break;			
			
		case LANG_THA:
			sprintf( g_szVersion, "%s %s_THA", __DATE__, __TIME__ );
			break;			
	}
}
