// ServerSelecter.cpp : implementation file
//

#include "stdafx.h"
#include "winmain.h"
#include "ServerSelecter.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CServerSelecter dialog


CServerSelecter::CServerSelecter(CWnd* pParent /*=NULL*/)
	: CDialog(CServerSelecter::IDD, pParent)
{
	//{{AFX_DATA_INIT(CServerSelecter)
		// NOTE: the ClassWizard will add member initialization here
	//}}AFX_DATA_INIT
}


void CServerSelecter::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CServerSelecter)
		// NOTE: the ClassWizard will add DDX and DDV calls here
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CServerSelecter, CDialog)
	//{{AFX_MSG_MAP(CServerSelecter)
		// NOTE: the ClassWizard will add message map macros here
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CServerSelecter message handlers
