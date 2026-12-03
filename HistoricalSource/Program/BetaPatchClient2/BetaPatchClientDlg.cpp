// BetaPatchClientDlg.cpp : implementation file
//

#include "stdafx.h"

#include "BetaPatchClient.h"
#include "HttpDownload.h"
#include "Picture.h"
#include "BetaPatchClientDlg.h"
#include "PatchManager.h"
#include "..\_Common\HwOption.h"
#include "DlgOption.h"

extern	CPatchManager g_PatchManager;

CBetaPatchClientDlg *g_pDlg;

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif


/////////////////////////////////////////////////////////////////////////////
// CBetaPatchClientDlg dialog

CBetaPatchClientDlg::CBetaPatchClientDlg(CWnd* pParent /*=NULL*/)
	: CDialog(CBetaPatchClientDlg::IDD, pParent)
{
	m_pHttpDownload		= NULL;
	m_nState			= STATE_WAIT_PATCHLISTFILE;
	m_bClose			= FALSE;
	m_pHttpDownload	    = new CHttpDownload( this );

	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
}

void CBetaPatchClientDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CBetaPatchClientDlg)
	DDX_Control(pDX, IDC_BUTTON_START, m_Button_Start);
	DDX_Control(pDX, IDC_FILEPROGRESS, m_File_Progress);
	DDX_Control(pDX, IDC_TOTALPROGRESS, m_Total_Progress);
	DDX_Control(pDX, IDC_FILE_NUMBER, m_Static_FileNumber);
	DDX_Control(pDX, IDC_DOWN_SPEED, m_Static_DownSpeed);
	DDX_Control(pDX, IDC_CURRENT_STATE, m_Static_CurrentState);
	DDX_Control(pDX, IDC_MASQUERADEVERSION, m_Static_MasqueradeVersion);
	DDX_Control(pDX, IDC_HOME, m_Static_HomeLink);
	DDX_Control(pDX, IDC_OPTION, m_Button_Option);
	DDX_Control(pDX, IDC_EXIT, m_Button_Exit);
	//}}AFX_DATA_MAP
}

BEGIN_MESSAGE_MAP(CBetaPatchClientDlg, CDialog)
	//{{AFX_MSG_MAP(CBetaPatchClientDlg)
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()
	ON_WM_DESTROY()
	ON_BN_CLICKED(IDC_EXIT, OnExit)
	ON_BN_CLICKED(IDC_OPTION, OnOption)
	ON_WM_NCHITTEST()
	ON_MESSAGE( WM_HTTPDOWNLOAD_THREAD_FINISHED, OnHttpDownloadThreadFinished )
	ON_MESSAGE( WM_HTTPDOWNLOAD_FAIL_TO, OnHttpDownloadFail )
	ON_BN_CLICKED(IDC_BUTTON_START, OnButtonStart)
	ON_WM_ERASEBKGND()
	ON_WM_CTLCOLOR()
	ON_WM_CLOSE()
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CBetaPatchClientDlg message handlers

BOOL CBetaPatchClientDlg::OnEraseBkgnd(CDC* pDC) 
{
	m_pic.Render( pDC );
	return TRUE;
}

HBRUSH CBetaPatchClientDlg::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor) 
{
	HBRUSH hbr = CDialog::OnCtlColor(pDC, pWnd, nCtlColor);

	if (CTLCOLOR_STATIC == nCtlColor)
	{
		HBITMAP hPic = m_pic.GetBitmap();
		if( hPic )
		{
			CRect rtStatic;
			CRect rtBitmap;
			
			pWnd->GetClientRect( rtStatic );		
			pWnd->GetWindowRect( rtBitmap );
			ScreenToClient( rtBitmap );

			HDC hMemdc=CreateCompatibleDC( pDC->m_hDC );
			HBITMAP hOldBmp=(HBITMAP)SelectObject(hMemdc, hPic );
			BitBlt( pDC->m_hDC, 0, 0, rtStatic.Width(), rtStatic.Height(), hMemdc, rtBitmap.left, rtBitmap.top, SRCCOPY );
			SelectObject(hMemdc,hOldBmp);
			DeleteDC(hMemdc);

			return (HBRUSH)GetStockObject(NULL_BRUSH);
		}
	}

	return hbr;
}

BOOL CBetaPatchClientDlg::OnInitDialog()
{
	CDialog::OnInitDialog();
	SetWindowText("FLYFF");

	SetIcon(m_hIcon, TRUE);			// Set big icon
	SetIcon(m_hIcon, FALSE);		// Set small icon
	if( InitControls() == FALSE )
		return TRUE;

	m_pHttpDownload->SetServer( PATCHSEVER_URL );

	m_Static_CurrentState.SetText("Searching For Patch List");
	SetPatchVersionString( PATCH_VERSION );
	
	g_PatchManager.EnqueueFILE( "\\list.txt", false, 0, NULL );  
	m_nState = STATE_WAIT_PATCHLISTFILE;
	m_pHttpDownload->BeginDownload( &g_PatchManager );

//  for test
//	m_nState = STATE_WAIT_PATCHLISTFILE;
//	PostMessage( WM_HTTPDOWNLOAD_THREAD_FINISHED );
	return TRUE;	  // return TRUE  unless you set the focus to a control
}

// If you add a minimize button to your dialog, you will need the code below
//  to draw the icon.  For MFC applications using the document/view model,
//  this is automatically done for you by the framework.
void CBetaPatchClientDlg::OnPaint() 
{
	if (IsIconic())
	{
		CPaintDC dc(this); // device context for painting

		SendMessage(WM_ICONERASEBKGND, (WPARAM) dc.GetSafeHdc(), 0);

		// Center icon in client rectangle
		int cxIcon = GetSystemMetrics(SM_CXICON);
		int cyIcon = GetSystemMetrics(SM_CYICON);
		CRect rect;
		GetClientRect(&rect);
		int x = (rect.Width() - cxIcon + 1) / 2;
		int y = (rect.Height() - cyIcon + 1) / 2;

		// Draw the icon
		dc.DrawIcon(x, y, m_hIcon);
	}
	else
	{
#ifdef __JAPAN
		CPaintDC dc(this); // device context for painting
		CDC MemDC;
		if( MemDC.CreateCompatibleDC(&dc) )
		{
			CBitmap *pOldBitmap=(CBitmap*)MemDC.SelectObject(m_bmpchr[1]);
			BITMAP bm;
			
			m_bmpchr[1].GetBitmap( &bm );
			dc.BitBlt(20,47+60,bm.bmWidth,bm.bmHeight,&MemDC,0,0 ,SRCPAINT);
			pOldBitmap=(CBitmap*)MemDC.SelectObject(&m_bmpchr[0]);

			m_bmpchr[0].GetBitmap( &bm );
			dc.BitBlt(20,50+60,bm.bmWidth,bm.bmHeight,&MemDC,0,0,SRCAND);
			MemDC.SelectObject(pOldBitmap);
		}
#endif // __JAPAN		
		CDialog::OnPaint();
	}
}

// The system calls this to obtain the cursor to display while the user drags
//  the minimized window.
HCURSOR CBetaPatchClientDlg::OnQueryDragIcon()
{
	return (HCURSOR) m_hIcon;
}


void CBetaPatchClientDlg::OnDestroy() 
{
	if( m_pHttpDownload )
	{
		delete m_pHttpDownload;
		m_pHttpDownload = NULL;
	}

	CDialog::OnDestroy();
}

void CBetaPatchClientDlg::OnOption() 
{
	char szPath[MAX_PATH];
	sprintf( szPath, "%s\\%s", g_PatchManager.GetCurrentLocalDirectory(), "neuz.ini" );

	try
	{
		g_Option.Load( szPath );
	}
	catch( ... )
	{
		g_Option.Init();
		g_Option.Save( szPath );
		return;
	}

	CDlgOption dlg;

	dlg.m_nResWidth		= g_Option.m_nResWidth;
	dlg.m_nResHeight	= g_Option.m_nResHeight;
	dlg.m_nTexQual		= g_Option.m_nTextureQuality;
	dlg.m_nViewArea		= g_Option.m_nViewArea;
	dlg.m_nObjectDetail	= g_Option.m_nObjectDetail;
	dlg.m_nShadow		= g_Option.m_nShadow;

	if( dlg.DoModal() == IDOK )
	{
		g_Option.m_nResWidth       = dlg.m_nResWidth;
		g_Option.m_nResHeight      = dlg.m_nResHeight;
		g_Option.m_nTextureQuality = dlg.m_nTexQual;
		g_Option.m_nViewArea	   = dlg.m_nViewArea;
		g_Option.m_nObjectDetail   = dlg.m_nObjectDetail;
		g_Option.m_nShadow		   = dlg.m_nShadow;

		g_Option.Save( szPath );
	}
}

void CBetaPatchClientDlg::OnExit() 
{
	m_bClose = TRUE;
	Sleep( 100 );
	PostQuitMessage( 0 );
}

UINT CBetaPatchClientDlg::OnNcHitTest( CPoint point )
{
	// 캡션바를 누른것 처럼 해주는 것이다.
	return HTCAPTION;
}

void CBetaPatchClientDlg::OnHttpDownloadThreadFinished( WPARAM wParam, LPARAM lParam )
{
	m_pHttpDownload->WaitForSafeToClose();

	switch( m_nState )
	{
	case STATE_WAIT_PATCHLISTFILE:
		{
			CWaitCursor cursor;
			MAKEPATCHLIST_RESULT result = g_PatchManager.MakePatchList( PATCH_VERSION );	
			switch( result )
			{
			case MAKEPATCHLIST_FILE_NOTFOUND:
				break;

			case MAKEPATCHLIST_VERSION_MISMATCH:
				g_PatchManager.EnqueueFILE( "\\NewFlyff.exe", false, 0, NULL );  
				m_nState = STATE_OLD_PATCH;
				m_pHttpDownload->BeginDownload( &g_PatchManager );
				break;
				
			case MAKEPATCHLIST_OK:
				if( g_PatchManager.GetListCount() == 0 )				// 패치 할 필요가 없다면
				{
					m_Static_CurrentState.SetText( "Patch Completed" );	// 패치 완료
					m_Button_Start.ShowWindow( SW_SHOW );
					m_File_Progress.SetPos( 100 );
					m_Total_Progress.SetPos( 100 );
				}
				else
				{
					m_Static_CurrentState.SetText( "Run..." );			// 패치할 파일들 다운로드 시작 
					m_nState = STATE_SELECTION;
					m_pHttpDownload->BeginDownload( &g_PatchManager );
				}
				break;
			}
		}
		break;

	case STATE_SELECTION:
		m_Static_CurrentState.SetText("Patch Completed");	// 패치 완료
		m_Button_Start.ShowWindow( SW_SHOW );
		m_File_Progress.SetPos( 100 );
		m_Total_Progress.SetPos( 100 );
		break;

	case STATE_OLD_PATCH:
		NewPatchClient();	// 패치 클라이언트가 다운로드 되었으니 updater로 업뎃하자.
		break;
	}
}

void CBetaPatchClientDlg::OnHttpDownloadFail( WPARAM wParam, LPARAM lParam )
{
	m_pHttpDownload->WaitForSafeToClose();
	PostQuitMessage( 0 );
}

void CBetaPatchClientDlg::OnButtonStart() 
{
	PROCESS_INFORMATION pi;
	STARTUPINFO si;
	memset( &si, 0, sizeof( STARTUPINFO ) );
	si.cb = sizeof( STARTUPINFO );

	TCHAR* szCommandLine;

#if defined(__LANG_THAI_TEST)
	szCommandLine = "Neuz.exe sunkist -t";
#elif defined(__LANG_THAI_MEDIA)
	szCommandLine = "Neuz.exe sunkist -m";
#elif defined(__HANGAME0307)
	TCHAR szBuffer[2048];
	szCommandLine = szBuffer;
	int nCount = _snprintf( szBuffer, 2047, "Neuz.exe sunkist %s", AfxGetApp()->m_lpCmdLine );
	if( nCount <= 0 )
		return;
#else
	szCommandLine = "Neuz.exe sunkist";
#endif

	if( CreateProcess( NULL, szCommandLine, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi ) )
	{
		AfxGetMainWnd()->PostMessage( WM_CLOSE );
	}
	else
	{
		char szError[256];
		wsprintf( szError, "ErrorNumber: %d Neuz.exe Run Error", GetLastError() );
		AfxMessageBox( szError );
	}				
}


BOOL CBetaPatchClientDlg::InitControls()
{
	if( m_pic.Load( IDC_BITMAP_MAIN ) )
	{
		CSize size = m_pic.GetImageSize();
		SetWindowPos( NULL, 0, 0, size.cx, size.cy, SWP_NOZORDER | SWP_NOMOVE );

		HRGN hRgn = CreateRoundRectRgn( 0, 0, size.cx, size.cy, 20, 20 );
		if( hRgn )
			::SetWindowRgn( m_hWnd, hRgn, FALSE );
	}

	int nInfoGap = 0;
	int nWeblinkGap = 0;

#if defined(__JAPAN)
	nInfoGap    = 5;
	nWeblinkGap = 35;

	srand( (unsigned)time( NULL ) );
	int nsel = rand()%4;
	
	UINT nchrarry[4] = { IDB_BITMAP_CHAR1, IDB_BITMAP_CHAR3, IDB_BITMAP_CHAR5, IDB_BITMAP_CHAR7 };
	UINT nchrarryM[4] = { IDB_BITMAP_CHAR2, IDB_BITMAP_CHAR4, IDB_BITMAP_CHAR6, IDB_BITMAP_CHAR8 };
	
	m_bmpchr[0].LoadBitmap( nchrarry[nsel] );
	m_bmpchr[1].LoadBitmap( nchrarryM[nsel] );
#endif // __JAPAN

	m_Button_Exit.SetBitmaps(IDB_BITMAP_CLOSE00, RGB(255, 0, 255), IDB_BITMAP_CLOSE01, RGB(255, 0, 255) );
	m_Button_Exit.SetAlign(CButtonST::ST_ALIGN_OVERLAP, FALSE);
	m_Button_Exit.SetPressedStyle(CButtonST::BTNST_PRESSED_LEFTRIGHT, FALSE);
	m_Button_Exit.SetColor(CButtonST::BTNST_COLOR_FG_IN, RGB(0, 0, 0));
	m_Button_Exit.SetColor(CButtonST::BTNST_COLOR_FG_OUT, RGB(0, 0, 0));
	m_Button_Exit.SizeToContent();
	m_Button_Exit.DrawTransparent(TRUE);
	m_Button_Exit.DrawBorder(FALSE, FALSE);
	m_Button_Exit.SetBtnCursor(IDC_CURSOR1);

	m_Button_Option.SetBitmaps(IDB_BITMAP_OPTION00, RGB(255, 0, 255), IDB_BITMAP_OPTION01, RGB(255, 0, 255) );
	m_Button_Option.SetAlign(CButtonST::ST_ALIGN_OVERLAP, FALSE);
	m_Button_Option.SetPressedStyle(CButtonST::BTNST_PRESSED_LEFTRIGHT, FALSE);
	m_Button_Option.SetColor(CButtonST::BTNST_COLOR_FG_IN, RGB(0, 0, 0));
	m_Button_Option.SetColor(CButtonST::BTNST_COLOR_FG_OUT, RGB(0, 0, 0));
	m_Button_Option.SizeToContent();
	m_Button_Option.DrawTransparent(TRUE);
	m_Button_Option.DrawBorder(FALSE, FALSE);
	m_Button_Option.SetBtnCursor(IDC_CURSOR1);

	m_Button_Start.SetBitmaps(IDB_BITMAP_START00, RGB(255, 0, 255), IDB_BITMAP_START01, RGB(255, 0, 255) );
	m_Button_Start.SetAlign(CButtonST::ST_ALIGN_OVERLAP, FALSE);
	m_Button_Start.SetPressedStyle(CButtonST::BTNST_PRESSED_LEFTRIGHT, FALSE);
	m_Button_Start.SetColor(CButtonST::BTNST_COLOR_FG_IN, RGB(0, 0, 0));
	m_Button_Start.SetColor(CButtonST::BTNST_COLOR_FG_OUT, RGB(0, 0, 0));
	m_Button_Start.SizeToContent();
	m_Button_Start.DrawTransparent(TRUE);
	m_Button_Start.DrawBorder(FALSE, FALSE);
	m_Button_Start.SetBtnCursor(IDC_CURSOR1);

	// static
#if defined(__LANG_THAI)
	COLORREF cr = RGB( 255, 255, 255 );

	m_Static_CurrentState.SetTextColor( cr );
	m_Static_DownSpeed.SetTextColor( cr );
	m_Static_FileNumber.SetTextColor( cr );
	m_Static_MasqueradeVersion.SetTextColor( cr );
#endif 

#ifdef	__HANGAME0307     // 한게임 대응 버젼 
	TCHAR* szText   = HOME_LINK;
	TCHAR* szURL    = HOME_LINK;
	TCHAR* szWebURL = WEB_FIRST_PAGE;

	if( AfxGetApp()->m_lpCmdLine[0] != '\0' &&
		memcmp( AfxGetApp()->m_lpCmdLine, "hangame.co.jp", 13 ) == 0 )
	{
		szText   = "http://www.hangame.co.jp";
		szURL    = "http://www.hangame.co.jp/game.asp?fo";
		szWebURL = "http://www.flyff.jp/info/news/info_list.asp?domain=hangame.co.jp";
	}
#else					// 일반버젼 
	TCHAR* szText   = HOME_LINK;
	TCHAR* szURL    = HOME_LINK;
	TCHAR* szWebURL = WEB_FIRST_PAGE;
#endif	// __HANGAME0307

	// 홈페이지 링크
	m_Static_HomeLink.SetWindowText( szText );
	m_Static_HomeLink.SetWindowPos( NULL, 290, 15+nWeblinkGap, 0, 0, SWP_NOZORDER | SWP_NOSIZE | SWP_NOREDRAW );
#if defined(__LANG_THAI)
	m_Static_HomeLink.SetColours( RGB( 255, 255, 255 ), RGB( 255, 0, 0), RGB( 0, 130, 0 ) );
#else
	m_Static_HomeLink.SetColours( RGB( 0, 0, 0), RGB( 255, 0, 0), RGB( 0, 130, 0 ) );
#endif 
	m_Static_HomeLink.SetURL( szURL );
	m_Static_HomeLink.SetUnderline( CHyperLink::ulAlways );

	//	Progress 초기화
	m_File_Progress.SetPos(0);
	m_Total_Progress.SetPos(0);

	CreateWebControl( szWebURL );

	GetDlgItem( IDC_BUTTON_START )->MoveWindow( 25, 465, 100, 20 );
	GetDlgItem( IDC_OPTION )->MoveWindow( 250, 465, 100, 20 );
	GetDlgItem( IDC_EXIT )->MoveWindow( 355, 465, 100, 20 );
	GetDlgItem( IDC_CURRENT_STATE)->MoveWindow( 25, 495, 170, 20 );
	GetDlgItem( IDC_DOWN_SPEED)->MoveWindow( 195, 495, 100, 20 );
	GetDlgItem( IDC_FILE_NUMBER)->MoveWindow( 350, 495, 100, 20 );
	GetDlgItem( IDC_FILEPROGRESS )->MoveWindow( 25, 515, 430, 20 );
	GetDlgItem( IDC_TOTALPROGRESS)->MoveWindow( 25, 540, 430, 20 );
	GetDlgItem( IDC_MASQUERADEVERSION)->MoveWindow( 25, 570-nInfoGap, 200, 20 );

	return TRUE;
}

void CBetaPatchClientDlg::NewPatchClient()
{
	STARTUPINFO si;
	memset( &si, 0, sizeof( STARTUPINFO ) );
	si.cb = sizeof( STARTUPINFO );

	PROCESS_INFORMATION pi;
	
	// 패치 클라이언트 재 실행
	if( FALSE == CreateProcess( NULL, "Updater.exe myunglang", NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi ) )
	{
		DeleteFile( "NewFlyff.exe.gz");
		DeleteFile( "NewFlyff.exe");
		AfxMessageBox( "Updater.exe file not found" );
		PostQuitMessage( 0 );
		return;
	}
	
	HWND hUpdater = NULL;
	while( hUpdater == NULL )
	{
		Sleep( 100 );
		hUpdater = ::FindWindow( "Aeonsoft", "Updater" );
	}

	pi.dwProcessId = ::GetCurrentProcessId();
	if( IDOK == AfxMessageBox(IDS_UPDATE_PATCH) )
		::SendMessage( hUpdater, SEND_PROCESSID, ( WPARAM )pi.dwProcessId, 0 );
	
	PostQuitMessage( 0 );
}

void CBetaPatchClientDlg::SetPatchVersionString( int nVersion )
{
	char szBuffer[256];
	sprintf( szBuffer, "Flyff Patch Version %.1f %s", nVersion/10.0f, VERSION_NAME );
	m_Static_MasqueradeVersion.SetText( szBuffer );
}

void CBetaPatchClientDlg::CreateWebControl( LPCTSTR szURL )
{
	// AFX_IDW_PANE_FIRST is a safe but arbitrary ID
	if (!m_wndBrowser.CreateControl(CLSID_WebBrowser, 
		                            "",
				                    WS_VISIBLE | WS_CHILD, 
									CRect(26, 263, 452, 447), 
									this, 
									AFX_IDW_PANE_FIRST))
	{
		return;
	}

	IWebBrowser2* pBrowser;
	LPUNKNOWN lpUnk = m_wndBrowser.GetControlUnknown();
	HRESULT hr = lpUnk->QueryInterface(IID_IWebBrowser2, (void**) &pBrowser);
	if (SUCCEEDED(hr))
	{
		CString strURL( szURL );
		BSTR bstrURL = strURL.AllocSysString();

		COleSafeArray vPostData;
		LPCTSTR lpszTargetFrameName = NULL;
		LPCTSTR lpszHeaders = NULL;

		pBrowser->Navigate(bstrURL,
			COleVariant((long) 0, VT_I4),
			COleVariant(lpszTargetFrameName, VT_BSTR),
			vPostData,
			COleVariant(lpszHeaders, VT_BSTR));
	}
}