// MergeMaster.cpp : Defines the class behaviors for the application.
//

#include "stdafx.h"
#include "MergeMaster.h"
#include "MergeMasterDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CMergeMasterApp

BEGIN_MESSAGE_MAP(CMergeMasterApp, CWinApp)
	//{{AFX_MSG_MAP(CMergeMasterApp)
		// NOTE - the ClassWizard will add and remove mapping macros here.
		//    DO NOT EDIT what you see in these blocks of generated code!
	//}}AFX_MSG
	ON_COMMAND(ID_HELP, CWinApp::OnHelp)
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CMergeMasterApp construction

CMergeMasterApp::CMergeMasterApp()
{
	// TODO: add construction code here,
	// Place all significant initialization in InitInstance
}

/////////////////////////////////////////////////////////////////////////////
// The one and only CMergeMasterApp object

CMergeMasterApp theApp;

/////////////////////////////////////////////////////////////////////////////
// CMergeMasterApp initialization

BOOL CMergeMasterApp::InitInstance()
{
	AfxEnableControlContainer();

	// Standard initialization
	// If you are not using these features and wish to reduce the size
	//  of your final executable, you should remove from the following
	//  the specific initialization routines you do not need.

#ifdef _AFXDLL
	Enable3dControls();			// Call this when using MFC in a shared DLL
#else
	Enable3dControlsStatic();	// Call this when linking to MFC statically
#endif
	CCommandLineInfo cmdInfo;
	ParseCommandLine(cmdInfo);
	
	// 전역 변수 초기화
	g_bOutsideMerge = FALSE;
	g_fv.clear();
	g_strMergeFileName.Empty();
	g_strVersion.Empty();
	
	// 스크립트 파일이 인자로 넘어올 때
	if( cmdInfo.m_strFileName.IsEmpty() != TRUE )
	{
		g_bOutsideMerge = TRUE;
		g_strArgumentFileName = cmdInfo.m_strFileName;
	}
	CMergeMasterDlg dlg;
	m_pMainWnd = &dlg;
	int nResponse = dlg.DoModal();
	if (nResponse == IDOK)
	{
		// TODO: Place code here to handle when the dialog is
		//  dismissed with OK
	}
	else if (nResponse == IDCANCEL)
	{
		// TODO: Place code here to handle when the dialog is
		//  dismissed with Cancel
	}

	// Since the dialog has been closed, return FALSE so that we exit the
	//  application, rather than start the application's message pump.
	return FALSE;
}
