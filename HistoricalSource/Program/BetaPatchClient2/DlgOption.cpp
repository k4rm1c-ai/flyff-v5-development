// DlgOption.cpp : implementation file
//

#include "stdafx.h"
#include "BetaPatchClient.h"
#include "DlgOption.h"
#include "BetaPatchClientDlg.h"
#include "Picture.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CDlgOption dialog

CDlgOption::CDlgOption(CWnd* pParent /*=NULL*/)
	: CDialog(CDlgOption::IDD, pParent)
{
	//{{AFX_DATA_INIT(CDlgOption)
	m_nTexQual = 0;
	m_nViewArea = 0;
	m_nObjectDetail = 0;
	m_nShadow = -1;
	//}}AFX_DATA_INIT
}


void CDlgOption::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CDlgOption)
	DDX_Control(pDX, IDCANCEL, m_BtnCANCEL);
	DDX_Control(pDX, IDOK, m_BtnOK);
	DDX_Control(pDX, IDC_RES_COMBO, m_cbRes);
	DDX_Radio(pDX, IDC_TQ_RADIO1, m_nTexQual);
	DDX_Radio(pDX, IDC_VIEW_RADIO1, m_nViewArea);
	DDX_Radio(pDX, IDC_OD_RADIO1, m_nObjectDetail);
	DDX_Radio(pDX, IDC_SHD_RADIO1, m_nShadow);
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CDlgOption, CDialog)
	//{{AFX_MSG_MAP(CDlgOption)
	ON_WM_ERASEBKGND()
	ON_WM_CTLCOLOR()
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CDlgOption message handlers

//CFont m_font;
BOOL CDlgOption::OnInitDialog() 
{
	CDialog::OnInitDialog();

	LoadSkin();
	LoadButton();

	m_cbRes.AddString( "800x600" );
	m_cbRes.AddString( "1024x768" );
	m_cbRes.AddString( "1280x1024" );
	switch( m_nResWidth )
	{
	case 800:	m_cbRes.SetCurSel( 0 );		break;
	case 1024:	m_cbRes.SetCurSel( 1 );		break;
	case 1280:	m_cbRes.SetCurSel( 2 );		break;
	default:	m_cbRes.SetCurSel( 0 );		break;
	}

	bool bFont = false;

	HFONT hFont = (HFONT)::GetStockObject(DEFAULT_GUI_FONT);
	//if (hFont == NULL)
	//	hFont = (HFONT)::GetStockObject(SYSTEM_FONT);
	if( hFont )
	{
		LOGFONT lf;
		if( ::GetObject(hFont, sizeof(LOGFONT), &lf) != 0)
		{
			if( m_font.CreateFontIndirect( &lf ) )
				bFont = true;
		}
	}

	struct POSINFO
	{
		UINT nID;
		int x, y;
		int nMsgID;
	};

	POSINFO posInfos[] =  
	{
		{IDC_STATIC,       40,  55,  IDS_RESOLUTION },
		{IDC_STATIC2,      39,  209, IDS_VIEW },
		{IDC_STATIC3,      210, 209, IDS_TEXTURE },
		{IDC_STATIC4,	   39,  281, IDS_SHADOW },
		{IDC_STATIC5,      212, 281, IDS_OBJECTDETAIL },
		{IDC_VIEW_RADIO1,  28,  237, IDS_FAR },
		{IDC_VIEW_RADIO2,  75,  237, IDS_MEDIUM },
		{IDC_VIEW_RADIO3,  124, 237, IDS_NEAR },
		{IDC_TQ_RADIO1,    205, 236, IDS_HIGH },
		{IDC_TQ_RADIO2,    257, 236, IDS_MEDIUM },
		{IDC_TQ_RADIO3,    305, 236, IDS_LOW },
		{IDC_SHD_RADIO1,   28,  308, IDS_HIGH },
		{IDC_SHD_RADIO2,   81,  308, IDS_MEDIUM },
		{IDC_SHD_RADIO3,   133, 308, IDS_LOW },
		{IDC_OD_RADIO1,    205, 305, IDS_HIGH },
		{IDC_OD_RADIO2,    257, 305, IDS_MEDIUM },
		{IDC_OD_RADIO3,    306, 305, IDS_LOW },
		{IDC_RES_COMBO,	   100, 50,  -1 },
		{IDOK,             65,  105, -1 },
		{IDCANCEL,         65,  130, -1 }
	};

	CString str;
	int n = sizeof(posInfos) / sizeof(posInfos[0]);
	for( int i=0; i<n; i++)
	{
		CWnd *pWnd = GetDlgItem( posInfos[i].nID );
		if( pWnd == NULL )
			continue;
		pWnd->SetWindowPos( NULL, posInfos[i].x, posInfos[i].y, 0, 0, SWP_NOREDRAW | SWP_NOZORDER | SWP_NOSIZE );
		if( posInfos[i].nMsgID != -1 )
		{
			str.LoadString(posInfos[i].nMsgID);
			SetDlgItemText( posInfos[i].nID, str );
		}

		if( bFont )
			pWnd->SetFont( &m_font, FALSE );
	}

	UpdateData(FALSE);		// 변수에서 컨트롤로.
	
	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}

void CDlgOption::OnOK() 
{
	// TODO: Add extra validation here
	switch( m_cbRes.GetCurSel() )
	{
	case 0:	// 800x600;
		m_nResWidth = 800;	m_nResHeight = 600;	break;
	case 1:	// 1024x768
		m_nResWidth = 1024;	m_nResHeight = 768;	break;
	case 2:	// 1280x1024
		m_nResWidth = 1280;	m_nResHeight = 1024;	break;
	default:
		m_nResWidth = 800;	m_nResHeight = 600;	break;
		
	}

	UpdateData(TRUE);	// 컨트롤에서 변수.
	
	CDialog::OnOK();
}

void CDlgOption::LoadSkin()
{
	m_pic.Load( IDC_BITMAP_OPTION );
	CSize size = m_pic.GetImageSize();
	SetWindowPos( NULL, 0, 0, size.cx, size.cy, SWP_NOZORDER | SWP_NOMOVE );

	HRGN hRgn = CreateRoundRectRgn( 0, 0, size.cx, size.cy, 18, 18 );
	::SetWindowRgn( m_hWnd, hRgn, FALSE );
}

BOOL CDlgOption::OnEraseBkgnd(CDC* pDC) 
{
	m_pic.Render( pDC );
	return TRUE;
}

HBRUSH CDlgOption::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor) 
{
	HBRUSH hbr = CDialog::OnCtlColor(pDC, pWnd, nCtlColor);
	
    CBrush B;
	// TODO__
    if (nCtlColor == CTLCOLOR_STATIC ) {
        B.CreateStockObject(NULL_BRUSH);
        pDC->SetBkMode(TRANSPARENT);
		return (HBRUSH) B;
	}

	return hbr;
}

void CDlgOption::LoadButton()
{
	m_BtnOK.SetBitmaps(IDB_BITMAP_OK00, RGB(255, 0, 255), IDB_BITMAP_OK01, RGB(255, 0, 255) );
	m_BtnOK.SetAlign(CButtonST::ST_ALIGN_OVERLAP, FALSE);
	m_BtnOK.SetPressedStyle(CButtonST::BTNST_PRESSED_LEFTRIGHT, FALSE);
	m_BtnOK.SetColor(CButtonST::BTNST_COLOR_FG_IN, RGB(0, 0, 0));
	m_BtnOK.SetColor(CButtonST::BTNST_COLOR_FG_OUT, RGB(0, 0, 0));
	m_BtnOK.SizeToContent();
	m_BtnOK.DrawTransparent(TRUE);
	m_BtnOK.DrawBorder(FALSE, FALSE);
	m_BtnOK.SetBtnCursor(IDC_CURSOR1);
	
	m_BtnCANCEL.SetBitmaps(IDB_BITMAP_CANCEL00, RGB(255, 0, 255), IDB_BITMAP_CANCEL01, RGB(255, 0, 255) );
	m_BtnCANCEL.SetAlign(CButtonST::ST_ALIGN_OVERLAP, FALSE);
	m_BtnCANCEL.SetPressedStyle(CButtonST::BTNST_PRESSED_LEFTRIGHT, FALSE);
	m_BtnCANCEL.SetColor(CButtonST::BTNST_COLOR_FG_IN, RGB(0, 0, 0));
	m_BtnCANCEL.SetColor(CButtonST::BTNST_COLOR_FG_OUT, RGB(0, 0, 0));
	m_BtnCANCEL.SizeToContent();
	m_BtnCANCEL.DrawTransparent(TRUE);
	m_BtnCANCEL.DrawBorder(FALSE, FALSE);
	m_BtnCANCEL.SetBtnCursor(IDC_CURSOR1);
}

void CDlgOption::OnCancel() 
{
	CDialog::OnCancel();
}
