// MakeMapView.cpp : implementation of the CMakeMapView class
//

#include "stdafx.h"
#include "MakeMap.h"

#include "MakeMapDoc.h"
#include "MakeMapView.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CMakeMapView

IMPLEMENT_DYNCREATE(CMakeMapView, CView)

BEGIN_MESSAGE_MAP(CMakeMapView, CView)
	//{{AFX_MSG_MAP(CMakeMapView)
	ON_COMMAND(ID_FILE_OPEN, OnFileOpen)
	ON_WM_SIZE()
	ON_WM_LBUTTONDOWN()
	ON_WM_LBUTTONUP()
	ON_WM_MOUSEMOVE()
	//}}AFX_MSG_MAP
	// Standard printing commands
	ON_COMMAND(ID_FILE_PRINT, CView::OnFilePrint)
	ON_COMMAND(ID_FILE_PRINT_DIRECT, CView::OnFilePrint)
	ON_COMMAND(ID_FILE_PRINT_PREVIEW, CView::OnFilePrintPreview)
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CMakeMapView construction/destruction

CMakeMapView::CMakeMapView()
{
	// TODO: add construction code here
    m_d3dEnumeration.AppUsesDepthBuffer = TRUE;
	m_hwndRenderWindow = NULL;
	m_hwndRenderFullScreen = NULL;
	//m_pProperties = NULL;
	//m_dwWndId = 100;
	//g_pMainFrame->m_pDaisyView = this;
	m_bDrag = FALSE;
	ZeroMemory( &m_image, sizeof( m_image ) );
	//ZeroMemory( &m_imageSmall, sizeof( m_imageSmall ) );

	m_nWidth = 30;
	m_nHeight = 30;
}

CMakeMapView::~CMakeMapView()
{
	SAFE_DELETE( m_image.lpData );
}

BOOL CMakeMapView::PreCreateWindow(CREATESTRUCT& cs)
{
	// TODO: Modify the Window class or styles here by modifying
	//  the CREATESTRUCT cs

	return CView::PreCreateWindow(cs);
}

/////////////////////////////////////////////////////////////////////////////
// CMakeMapView drawing

void CMakeMapView::OnDraw(CDC* pDC)
{
	CMakeMapDoc* pDoc = GetDocument();
	ASSERT_VALID(pDoc);
	// TODO: add draw code for native data here
	CheckForLostFullscreen();
	RenderScene();
}

/////////////////////////////////////////////////////////////////////////////
// CMakeMapView printing

BOOL CMakeMapView::OnPreparePrinting(CPrintInfo* pInfo)
{
	// default preparation
	return DoPreparePrinting(pInfo);
}

void CMakeMapView::OnBeginPrinting(CDC* /*pDC*/, CPrintInfo* /*pInfo*/)
{
	// TODO: add extra initialization before printing
}

void CMakeMapView::OnEndPrinting(CDC* /*pDC*/, CPrintInfo* /*pInfo*/)
{
	// TODO: add cleanup after printing
}

/////////////////////////////////////////////////////////////////////////////
// CMakeMapView diagnostics

#ifdef _DEBUG
void CMakeMapView::AssertValid() const
{
	CView::AssertValid();
}

void CMakeMapView::Dump(CDumpContext& dc) const
{
	CView::Dump(dc);
}

CMakeMapDoc* CMakeMapView::GetDocument() // non-debug version is inline
{
	ASSERT(m_pDocument->IsKindOf(RUNTIME_CLASS(CMakeMapDoc)));
	return (CMakeMapDoc*)m_pDocument;
}
#endif //_DEBUG

/////////////////////////////////////////////////////////////////////////////
// CMakeMapView message handlers
/////////////////////////////////////////////////////////////////////////////
// CMakeMapView message handlers

HRESULT CMakeMapView::ConfirmDevice( D3DCAPS9* pCaps, DWORD dwBehavior, 
		D3DFORMAT adapterFormat, D3DFORMAT backBufferFormat )
{
	// 스키닝 코드 
    // This sample wants mixed vertex processing rather than hardware
    // vertex processing so it can fallback to sw processing if the 
    // device supports fewer than three matrices when skinning.
    //if( dwBehavior & D3DCREATE_HARDWARE_VERTEXPROCESSING )
      //  return E_FAIL;

    //if( pCaps->RasterCaps & D3DPRASTERCAPS_FOGVERTEX )
      //
	return S_OK;

    return E_FAIL;
}
HRESULT CMakeMapView::CheckForLostFullscreen()
{
    HRESULT hr;

    if( m_bWindowed )
        return S_OK;

    if( FAILED( hr = m_pd3dDevice->TestCooperativeLevel() ) )
        ForceWindowed();

    return S_OK;
}
HRESULT CMakeMapView::OneTimeSceneInit()
{
    HRESULT hr;
    return S_OK;
}
BOOL CMakeMapView::CreateDevice() 
{
	m_hwndRenderWindow = CView::GetSafeHwnd();
	
	// Note that for the MFC samples, the device window and focus window
	// are not the same.
	CD3DApplication::m_hWnd = m_hwndRenderWindow;
	CD3DApplication::m_hWndFocus = NULL;//m_hwndRenderFullScreen;
	CD3DApplication::Create( AfxGetInstanceHandle() );
	
	// Update UI, and device's fog parameters
	//OnVertexFog();
	//UpdateUIForDeviceCapabilites();
	//SetFogParameters();
	
	//if( m_bFrameMoving )
	{
		DXUtil_Timer( TIMER_RESET );
		SetTimer( 1, 1, NULL );
	}
	// 자동 세이브 타이머 설정 5분 
	//SetTimer(2,1000*60*5,NULL);
	//	SetTimer( 2, 1000 * 60 * 1, NULL );
	return TRUE;
}

HRESULT CMakeMapView::InitDeviceObjects()
{
    HRESULT hr;

/*
//	CWndBase::m_Theme.LoadTheme( m_pd3dDevice, _T("Default.thm") );
//	CWndBase::m_Theme.InitDeviceObjects( m_pd3dDevice );

	m_WndMng.m_pApp = this;
	m_WndMng.m_pTheme = &CWndBase::m_Theme;
	m_WndMng.m_pFont = CWndBase::m_Theme.m_pFontText;
	m_WndMng.Initialize();
	m_WndMng.Create( WBS_NOFRAME | WBS_MANAGER | WBS_NODRAWFRAME, m_rcWindowClient, &m_WndMng, 100 );
	m_WndMng.InitDeviceObjects();

	m_2DRender.InitDeviceObjects( m_pd3dDevice );
//	m_2DRender.m_pFont = CWndBase::m_Theme.m_pFontText;

//	CWndBase::m_bEdit = TRUE;
*/
	m_pFont = new CD3DFont( _T("gulim"), 9 );//, D3DFONT_BOLD );
	
	m_2DRender.InitDeviceObjects( m_pd3dDevice );
	m_pFont->InitDeviceObjects( m_pd3dDevice );
	m_2DRender.SetFont( m_pFont );
	
    return S_OK;
}
HRESULT CMakeMapView::RestoreDeviceObjects()
{
    HRESULT hr;
	//CWndBase::m_Theme.RestoreDeviceObjects();
	//m_WndMng.RestoreDeviceObjects(  );
	m_2DRender.RestoreDeviceObjects(&m_d3dsdBackBuffer);
	m_pFont->RestoreDeviceObjects();

    return S_OK;
}
HRESULT CMakeMapView::FrameMove()
{
    HRESULT hr;
//	Invalidate( FALSE );
    return S_OK;
}
HRESULT CMakeMapView::Render()
{
	m_pd3dDevice->Clear( 0, NULL, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, 0xffffffff, 1.0f, 0);
	if( m_strFileName.IsEmpty() == FALSE )
	{
		// Begin the scene
		if( SUCCEEDED( m_pd3dDevice->BeginScene( ) ) )
		{

			//m_pd3dDevice->SetTextureStageState( 0, D3DTSS_MINFILTER, D3DTEXF_POINT );
			//m_pd3dDevice->SetTextureStageState( 0, D3DTSS_MAGFILTER, D3DTEXF_POINT );
			m_pd3dDevice->SetSamplerState( 0, D3DSAMP_MINFILTER, D3DTEXF_POINT );		
			m_pd3dDevice->SetSamplerState( 0, D3DSAMP_MAGFILTER, D3DTEXF_POINT );		

			m_2DRender.RenderTexture( CPoint( 0, 0), &m_texSmall );

			m_pd3dDevice->SetRenderState( D3DRS_ALPHABLENDENABLE,   TRUE );
			m_pd3dDevice->SetRenderState( D3DRS_ALPHABLENDENABLE,   TRUE );
			m_pd3dDevice->SetRenderState( D3DRS_SRCBLEND,  D3DBLEND_SRCALPHA );
			m_pd3dDevice->SetRenderState( D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA );

			CString string;
			int i = 0;
for( i = 0; i < m_nWidth; i++ )
			{
				m_2DRender.RenderLine( CPoint( i * 16, 0 ) ,CPoint( i * 16, m_nHeight * 16 ), 0xff808080 );
				string.Format( "%d", i );
				m_2DRender.TextOut( i * 16, m_nHeight * 16, string, 0xff000000 );
			}
			for( i = 0; i < m_nHeight; i++ )
			{
				m_2DRender.RenderLine( CPoint( 0, i * 16 ) ,CPoint( m_nWidth * 16, i * 16 ), 0xff808080 );
				string.Format( "%d", ( m_nHeight - 1 ) - i );
				m_2DRender.TextOut( m_nWidth * 16, i * 16, string, 0xff000000 );
			}
			i += 1;
			m_2DRender.TextOut( 0, i * 16, m_strFileName, 0xff000000 );
			i += 1;

			if( m_bDrag )
			{
				CRect rect = m_rect;
				rect.NormalizeRect();
				rect.left = rect.left / 16 * 16;
				rect.top  = rect.top / 16 * 16;
				rect.right = rect.right / 16 * 16 + 16;
				rect.bottom = rect.bottom / 16 * 16 + 16;
				
				m_2DRender.RenderFillRect( rect, 0x80a0a0a0 );
					//.RenderLine( CPoint( 0, i * 16 ) ,CPoint( 30 * 16, i * 16), 0xff808080 );

				rect = m_rect;
				rect.NormalizeRect();
				rect.top /= 16;
				rect.bottom /= 16;
				rect.left /= 16;
				rect.right /= 16;
				rect.top = ( m_nHeight - 1 ) - rect.bottom;
				rect.bottom = ( m_nWidth - 1 ) - rect.bottom;
				//rect.right --;
				///rect.bottom --;
				CString string;
				string.Format( "left = %d, top = %d, right = %d, bottom = %d", rect.left, rect.top, rect.right, rect.bottom );
				m_2DRender.TextOut( 0, i * 16, string, 0xff000000 );
			}
	//		m_WndMng.PaintRoot( &m_2DRender );
			// End the scene.
			m_pd3dDevice->EndScene();
		}
	}
	return S_OK;
}
HRESULT CMakeMapView::InvalidateDeviceObjects()
{
    HRESULT hr;
	/*
	CWndBase::m_Theme.InvalidateDeviceObjects();
	m_WndMng.InvalidateDeviceObjects(  );
	m_2DRender.InvalidateDeviceObjects();
	*/
	m_2DRender.InvalidateDeviceObjects();
	m_pFont->InvalidateDeviceObjects();
    return S_OK;
}
HRESULT CMakeMapView::DeleteDeviceObjects()
{
    HRESULT hr;
	/*
	CWndBase::m_Theme.DeleteDeviceObjects();
	m_WndMng.RestoreDeviceObjects();
	m_2DRender.DeleteDeviceObjects();
	CWndBase::FreeTileTexture();
	*/
	m_2DRender.DeleteDeviceObjects();
	m_pFont->DeleteDeviceObjects();
    return S_OK;
}
HRESULT CMakeMapView::FinalCleanup()
{
    HRESULT hr;
    return S_OK;
}
HRESULT CMakeMapView::AdjustWindowForChange()
{
    if( m_bWindowed )
    {
        ::ShowWindow( m_hwndRenderFullScreen, SW_HIDE );
        CD3DApplication::m_hWnd = m_hwndRenderWindow;
    }
    else
    {
        if( ::IsIconic( m_hwndRenderFullScreen ) )
            ::ShowWindow( m_hwndRenderFullScreen, SW_RESTORE );
        ::ShowWindow( m_hwndRenderFullScreen, SW_SHOW );
        CD3DApplication::m_hWnd = m_hwndRenderFullScreen;
    }
    return S_OK;
}

void CMakeMapView::OnFileOpen() 
{
	CFileDialog dlg(TRUE, NULL, NULL, OFN_FILEMUSTEXIST | OFN_HIDEREADONLY, 
		"Bitmap file (*.bmp)|*.bmp||");
	if( dlg.DoModal() != IDOK ) 
		return;
	m_strFileName = dlg.GetPathName();


	TCHAR path[ 128 ], drive[ 64 ], dir[ 64 ], name[ 64 ], ext[ 64 ];
	TCHAR szPathName[ 128 ];

	_splitpath( m_strFileName, drive, dir, name, ext );
	strcpy( szPathName, name );
	strcat( szPathName, "_Small" );
	strcat( szPathName, ".bmp" );

	m_texSmall.LoadTexture( m_pd3dDevice, szPathName, 0, TRUE );

	LoadBMP( m_strFileName, &m_image );

	m_nWidth = m_image.size.cx / 256;
	m_nHeight = m_image.size.cy / 256;

	Invalidate( FALSE );
}

void CMakeMapView::OnInitialUpdate() 
{
	CView::OnInitialUpdate();
	
	// TODO: Add your specialized code here and/or call the base class
	CreateDevice() 	;
	
}

void CMakeMapView::OnSize(UINT nType, int cx, int cy) 
{
	CView::OnSize(nType, cx, cy);
	
	
	// TODO: Add your message handler code here
	HRESULT hr;
	if( m_bActive && m_bWindowed )
	{
		RECT rcClientOld;
		rcClientOld = m_rcWindowClient;
		
		// Update window properties
		CView::GetWindowRect(&m_rcWindowBounds );
		CView::GetClientRect(&m_rcWindowClient );
		
		if( rcClientOld.right - rcClientOld.left !=
			m_rcWindowClient.right - m_rcWindowClient.left ||
			rcClientOld.bottom - rcClientOld.top !=
			m_rcWindowClient.bottom - m_rcWindowClient.top)
		{
			// A new window size will require a new backbuffer
			// size, so the 3D structures must be changed accordingly.
			//	m_bReady = FALSE;
			//Pause( TRUE );
			
			m_d3dpp.BackBufferWidth  = m_rcWindowClient.right - m_rcWindowClient.left;
			m_d3dpp.BackBufferHeight = m_rcWindowClient.bottom - m_rcWindowClient.top;
			
			// Resize the 3D environment
			if( FAILED( hr = Reset3DEnvironment() ) ) //Resize3DEnvironment() ) )
			{
				//DisplayErrorMsg( D3DAPPERR_RESIZEFAILED, MSGERR_APPMUSTEXIT );
				return;
			}
			//Pause( FALSE );
			//m_bReady = TRUE;
		}
	}	
	//m_WndMng.SetWndRect( CRect( 0, 0, cx, cy ) );
}

LRESULT CMakeMapView::WindowProc(UINT message, WPARAM wParam, LPARAM lParam) 
{
	// TODO: Add your specialized code here and/or call the base class
	return CView::WindowProc( message, wParam, lParam );
	
//	return CView::WindowProc(message, wParam, lParam);
}

void CMakeMapView::OnLButtonDown(UINT nFlags, CPoint point) 
{
	// TODO: Add your message handler code here and/or call default
	m_rect.SetRect( point.x, point.y, point.x, point.y );

	CRect rect;
	rect.SetRect( 0, 0, m_nWidth * 16, m_nHeight * 16 );
	if( rect.PtInRect( point ) == FALSE )
		return;
	m_bDrag = TRUE;
	SetCapture();
	Invalidate( FALSE );
	// Operations
	CView::OnLButtonDown(nFlags, point);
}
void CMakeMapView::OnLButtonUp(UINT nFlags, CPoint point) 
{
	// TODO: Add your message handler code here and/or call default
	ReleaseCapture();
	if( m_bDrag ) 
	{
		m_bDrag = FALSE;	
		Invalidate( FALSE );
		if( m_image.lpData == NULL )
			return;

		CRect rect = m_rect;
		rect.NormalizeRect();
		rect.left = rect.left / 16;
		rect.top  = rect.top / 16;
		rect.right = rect.right / 16 + 1;
		rect.bottom = rect.bottom / 16 + 1;
		CTexture texture;
		texture.CreateTexture( m_pd3dDevice, 256, 256, 0, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED );
		int i = 0;

		for( int yy = rect.top; yy < rect.bottom; yy++ )
		{
			for( int xx = rect.left; xx < rect.right; xx++ )
			{
				DWORD dwOff = ( ( yy * 256 ) * m_image.size.cx ) + ( xx * 256 );
				LPBYTE lpData = m_image.lpData + ( dwOff * 3 );
				D3DLOCKED_RECT rectLock;
				texture.m_pTexture->LockRect( 0, &rectLock, 0, 0 );
				
				for( int y = 0; y < 256; y++ )
				{
					for( int x = 0; x < 256; x++)
					{
						DWORD dwSrcOffset = ( ( y * m_image.size.cx + x ) * 3 );
						BYTE byData3 = lpData[ dwSrcOffset + 0 ];
						BYTE byData2 = lpData[ dwSrcOffset + 1 ];
						BYTE byData1 = lpData[ dwSrcOffset + 2 ];
						DWORD dwOffset = ( 256 * y + x );
						((DWORD *)rectLock.pBits)[ dwOffset ] = D3DCOLOR_ARGB( 255, byData1, byData2, byData3 );
						
					}
				}
				texture.m_pTexture->UnlockRect( 0 );

				TCHAR path[ 128 ], drive[ 64 ], dir[ 64 ], name[ 64 ], ext[ 64 ];
				_splitpath( m_strFileName, drive, dir, name, ext );
				CString strFileName;
				strFileName.Format( "%s%02d-%02d.dds", name, xx, ( m_nHeight - 1 ) - yy );
				
				D3DXSaveTextureToFile( strFileName, D3DXIFF_DDS, texture.m_pTexture, NULL );
			}
		}
		
		//IMAGE image;
		//LoadBMP2( m_strFileName, &image );
	}
	CView::OnLButtonUp(nFlags, point);
}

void CMakeMapView::OnMouseMove(UINT nFlags, CPoint point) 
{
	// TODO: Add your message handler code here and/or call default
	
	if( m_bDrag )
	{
		Invalidate( FALSE );

		CRect rect;
		rect.SetRect( 0, 0, m_nWidth * 16, m_nHeight * 16 );
		if( rect.PtInRect( point ) == FALSE )
			return;

		m_rect.right = point.x;
		m_rect.bottom = point.y;
	
	}
	CView::OnMouseMove(nFlags, point);
}
